#pragma once
#include "../system/BoneCombMatrix.h"
#include "../system/CAnimationData.h"
#include "../system/CAnimationMeshBlender.h"
#include "../system/CAnimationObject.h"
#include "../system/CShader.h"
#include "../system/CStaticMesh.h"
#include "../system/CStaticMeshRenderer.h"
#include "../system/meshmanager.h"
#include "../system/renderer.h"
#include "../system/transform.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

struct TitleNinjaHeroState
{
	std::unique_ptr<CAnimationMeshBlender> animMesh;
	CAnimationData animData;
	CAnimationObject animObject;
	BoneCombMatrix bindPoseBones{};
	float scale = 1.0f;
	float minY = 0.0f;
	size_t vertexCount = 0;
	int animClipIndex = -1;
	int assetVersion = 0;
	bool ready = false;
	bool attempted = false;
	bool hasAnim = false;
	bool useStaticFallback = false;
	bool usingGlb = false;
	std::string loadNote;
};

inline TitleNinjaHeroState& TitleNinjaHero()
{
	static TitleNinjaHeroState state;
	return state;
}

inline const char* TitleNinjaLoadNote()
{
	return TitleNinjaHero().loadNote.c_str();
}

namespace {
	constexpr int kTitleHeroAssetVersion = 9;
	const char* kTitleNinjaStaticMeshId = "title_ninja_static_fallback";
	const char* kTitleNinjaFbxPath = "assets/model/ninja_anim/ninja.fbx";
	const char* kTitleNinjaOldFbxPath = "assets/model/ninja_anim/ninja_old.fbx";
	const char* kTitleNinjaGlbPath = "assets/model/ninja_anim/ninja.glb";
	constexpr std::uintmax_t kMinUsableFbxBytes = 64 * 1024;
	const char* kTitleNinjaTextureDir = "assets/model/ninja_anim/";
	const char* kTitleNinjaDiffuse = "assets/model/ninja_anim/Ch24_1001_Diffuse.png";
	const char* kTitleNinjaAnimKey = "title_ninja";
	constexpr float kTargetHeightM = 3.85f;
	// Mixamo rest pose faces +Z. +90° yaw turns the chest toward the title camera.
	constexpr float kFbxYawOffset = 1.5707963f;
	constexpr float kGlbStandPitchX = -1.5707963f;
	constexpr float kGlbFaceYaw = 3.14159265f;
	constexpr float kMenuAnimFps = 30.0f;

	CShader& TitleNinjaMenuShader()
	{
		static CShader shader;
		static int builtVersion = 0;
		constexpr int kMenuShaderVersion = 4;
		if (builtVersion != kMenuShaderVersion) {
			shader.Create(
				"shader/menuHeroOneSkinVS.hlsl",
				"shader/menuHeroPS.hlsl");
			builtVersion = kMenuShaderVersion;
		}
		return shader;
	}

	void EnsureShader3D()
	{
		if (ShaderManager::Contains("Shader3D")) {
			return;
		}
		auto shader = std::make_unique<CShader>();
		shader->Create(
			"shader/vertexLightingVS.hlsl",
			"shader/vertexLightingPS.hlsl");
		ShaderManager::Register<CShader>("Shader3D", std::move(shader));
	}

	Matrix4x4 TitleNinjaBoundsRot(bool usingGlb, float yaw)
	{
		if (usingGlb) {
			return Matrix4x4::CreateFromYawPitchRoll(yaw + kGlbFaceYaw, kGlbStandPitchX, 0.0f);
		}
		return Matrix4x4::CreateFromYawPitchRoll(yaw + kFbxYawOffset, 0.0f, 0.0f);
	}

	bool TitleNinjaFbxLooksValid(const char* path)
	{
		std::error_code ec;
		const std::uintmax_t size = std::filesystem::file_size(path, ec);
		return !ec && size >= kMinUsableFbxBytes;
	}

	std::string PickTitleNinjaMeshPath()
	{
		if (TitleNinjaFbxLooksValid(kTitleNinjaFbxPath)) {
			return kTitleNinjaFbxPath;
		}
		if (TitleNinjaFbxLooksValid(kTitleNinjaOldFbxPath)) {
			return kTitleNinjaOldFbxPath;
		}
		return kTitleNinjaFbxPath;
	}

	void FitTitleNinjaHeroBounds(
		const std::vector<VERTEX_3D>& vertices,
		bool usingGlb,
		float yaw,
		float& outMinY,
		float& outHeight)
	{
		Matrix4x4 rot = TitleNinjaBoundsRot(usingGlb, yaw);
		float minY = 100000.0f;
		float maxY = -100000.0f;
		for (const VERTEX_3D& vertex : vertices) {
			Vector3 p = Vector3::Transform(vertex.Position, rot);
			minY = (std::min)(minY, p.y);
			maxY = (std::max)(maxY, p.y);
		}
		outMinY = minY;
		outHeight = maxY - minY;
	}

	aiAnimation* PickMenuClip(CAnimationData& animData, int& outClipIndex)
	{
		outClipIndex = -1;
		if (aiAnimation* clip = animData.GetAnimation(kTitleNinjaAnimKey, 0)) {
			outClipIndex = 0;
			return clip;
		}
		const aiScene* scene = animData.GetAiScene(kTitleNinjaAnimKey);
		if (scene && scene->mNumAnimations > 0) {
			outClipIndex = 0;
			return scene->mAnimations[0];
		}
		return nullptr;
	}

	bool ClipMatchesSkeleton(CAnimationMeshBlender& mesh, const aiAnimation* clip)
	{
		if (clip == nullptr || clip->mNumChannels == 0) {
			return false;
		}
		unsigned int matched = 0;
		for (unsigned int c = 0; c < clip->mNumChannels; ++c) {
			if (mesh.HasBoneChannel(clip->mChannels[c]->mNodeName.C_Str())) {
				++matched;
			}
		}
		const unsigned int required = (std::max)(1u, clip->mNumChannels / 8);
		return matched >= required;
	}

	bool LoadStaticFallback(TitleNinjaHeroState& hero)
	{
		EnsureShader3D();
		if (MeshManager::ContainsMesh(kTitleNinjaStaticMeshId)) {
			hero.useStaticFallback = true;
			hero.ready = true;
			hero.loadNote = "static cached";
			return true;
		}

		auto mesh = std::make_unique<CStaticMesh>();
		bool usingGlb = false;
		const std::string meshPath = PickTitleNinjaMeshPath();
		mesh->Load(meshPath, kTitleNinjaTextureDir);
		if (mesh->GetVertices().empty() &&
			meshPath != kTitleNinjaOldFbxPath &&
			TitleNinjaFbxLooksValid(kTitleNinjaOldFbxPath)) {
			mesh = std::make_unique<CStaticMesh>();
			mesh->Load(kTitleNinjaOldFbxPath, kTitleNinjaTextureDir);
		}
		if (mesh->GetVertices().empty()) {
			usingGlb = true;
			mesh->LoadFastDisplay(kTitleNinjaGlbPath, kTitleNinjaTextureDir);
		}
		if (mesh->GetVertices().empty()) {
			return false;
		}
		hero.usingGlb = usingGlb;
		hero.vertexCount = mesh->GetVertices().size();
		float height = 0.0f;
		FitTitleNinjaHeroBounds(mesh->GetVertices(), usingGlb, 0.0f, hero.minY, height);
		hero.scale = (height > 0.001f) ? (kTargetHeightM / height) : 1.0f;

		auto renderer = std::make_unique<CStaticMeshRenderer>();
		if (!renderer->Init(*mesh)) {
			return false;
		}
		renderer->EnsureDiffuseFromFile(kTitleNinjaDiffuse);
		renderer->ApplyMenuHeroMaterials();
		MeshManager::RegisterMesh<CStaticMesh>(kTitleNinjaStaticMeshId, std::move(mesh));
		MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(
			kTitleNinjaStaticMeshId,
			std::move(renderer));
		hero.useStaticFallback = true;
		hero.hasAnim = false;
		hero.loadNote = usingGlb ? "static glb fallback" : "static bind fallback";
		return true;
	}

	void BuildTitleSrt(
		const TitleNinjaHeroState& hero,
		float x,
		float footY,
		float z,
		float yaw,
		SRT& outSrt)
	{
		float s = hero.scale;
		outSrt.pos = Vector3(x, footY - hero.minY * s, z);
		outSrt.scale = Vector3(s, s, s);
		if (hero.useStaticFallback && hero.usingGlb) {
			outSrt.rot = Vector3(kGlbStandPitchX, yaw + kGlbFaceYaw, 0.0f);
		}
		else {
			outSrt.rot = Vector3(0.0f, yaw + kFbxYawOffset, 0.0f);
		}
	}
}

inline void ResetTitleNinjaMenuSession()
{
	TitleNinjaHeroState& hero = TitleNinjaHero();
	if (!hero.ready) {
		return;
	}
	hero.animObject.ResetPlayback();
	if (hero.animMesh && !hero.hasAnim) {
		hero.animMesh->ApplyRestPose(hero.bindPoseBones);
	}
}

inline void ReleaseTitleNinjaMesh()
{
	if (MeshManager::ContainsMesh(kTitleNinjaStaticMeshId) ||
		MeshManager::ContainsRenderer(kTitleNinjaStaticMeshId)) {
		MeshManager::ReleaseMesh(kTitleNinjaStaticMeshId);
	}
	TitleNinjaHeroState& hero = TitleNinjaHero();
	hero.animMesh.reset();
	hero.ready = false;
	hero.attempted = false;
	hero.hasAnim = false;
	hero.useStaticFallback = false;
	hero.usingGlb = false;
	hero.vertexCount = 0;
	hero.animClipIndex = -1;
	hero.assetVersion = 0;
	hero.loadNote.clear();
}

inline void EnsureTitleNinjaMesh()
{
	TitleNinjaHeroState& hero = TitleNinjaHero();
	if (hero.ready && hero.assetVersion == kTitleHeroAssetVersion) {
		return;
	}
	if (hero.assetVersion != kTitleHeroAssetVersion) {
		ReleaseTitleNinjaMesh();
	}
	if (hero.attempted) {
		return;
	}
	hero.attempted = true;
	(void)TitleNinjaMenuShader();

	std::string loadedPath = PickTitleNinjaMeshPath();
	auto mesh = std::make_unique<CAnimationMeshBlender>();
	mesh->Load(loadedPath, kTitleNinjaTextureDir);
	if (mesh->GetVertices().empty() &&
		loadedPath != kTitleNinjaOldFbxPath &&
		TitleNinjaFbxLooksValid(kTitleNinjaOldFbxPath)) {
		loadedPath = kTitleNinjaOldFbxPath;
		mesh = std::make_unique<CAnimationMeshBlender>();
		mesh->Load(loadedPath, kTitleNinjaTextureDir);
	}
	hero.vertexCount = mesh->GetVertices().size();
	if (hero.vertexCount == 0) {
		hero.loadNote = "anim load failed (check ninja.fbx size)";
		if (LoadStaticFallback(hero)) {
			hero.ready = true;
			hero.assetVersion = kTitleHeroAssetVersion;
		}
		return;
	}

	mesh->PrepareMenuHeroMaterials(kTitleNinjaDiffuse);
	float height = 0.0f;
	FitTitleNinjaHeroBounds(mesh->GetVertices(), false, 0.0f, hero.minY, height);
	hero.scale = (height > 0.001f) ? (kTargetHeightM / height) : 1.0f;

	hero.animData.LoadAnimation(loadedPath, kTitleNinjaAnimKey);
	aiAnimation* clip = PickMenuClip(hero.animData, hero.animClipIndex);
	hero.bindPoseBones.Create();
	hero.hasAnim = ClipMatchesSkeleton(*mesh, clip);
	if (hero.hasAnim) {
		mesh->SetCurentAnimation(clip);
		mesh->SetFromAnimation(clip, true, 1.0f);
	}
	else {
		mesh->ApplyRestPose(hero.bindPoseBones);
	}

	hero.animObject.Init();
	hero.animObject.SetAnimationMesh(mesh.get());
	hero.animMesh = std::move(mesh);
	hero.useStaticFallback = false;
	hero.ready = true;
	hero.assetVersion = kTitleHeroAssetVersion;

	char buf[192];
	if (hero.hasAnim) {
		sprintf_s(
			buf,
			"title idle  verts=%zu  h=%.2f  clip=%d",
			hero.vertexCount,
			height,
			hero.animClipIndex);
	}
	else if (clip != nullptr) {
		sprintf_s(buf, "title hero  verts=%zu  bind (clip mismatch)", hero.vertexCount);
	}
	else {
		sprintf_s(buf, "title hero  verts=%zu  bind (no clip in fbx)", hero.vertexCount);
	}
	hero.loadNote = buf;
}

inline void PreloadTitleNinjaMesh()
{
	EnsureTitleNinjaMesh();
}

inline void UpdateTitleNinjaMesh(float dtSec)
{
	TitleNinjaHeroState& hero = TitleNinjaHero();
	if (!hero.ready || hero.useStaticFallback) {
		return;
	}
	if (hero.hasAnim) {
		hero.animObject.Update(dtSec * kMenuAnimFps);
	}
}

inline void DrawTitleNinjaMesh(float x, float footY, float z, float yaw)
{
	const TitleNinjaHeroState& hero = TitleNinjaHero();
	if (!hero.ready) {
		return;
	}

	SRT srt;
	BuildTitleSrt(hero, x, footY, z, yaw, srt);
	Matrix4x4 mtx = srt.GetMatrix();
	Renderer::SetWorldMatrix(&mtx);
	Renderer::DisableCulling(false);

	if (hero.useStaticFallback) {
		CShader* shader = ShaderManager::Get<CShader>("Shader3D");
		CStaticMeshRenderer* renderer =
			MeshManager::getRenderer<CStaticMeshRenderer>(kTitleNinjaStaticMeshId);
		if (!shader || !renderer) {
			Renderer::DisableCulling(true);
			return;
		}
		shader->SetGPU();
		renderer->Draw();
		Renderer::DisableCulling(true);
		return;
	}

	CShader& shader = TitleNinjaMenuShader();
	shader.SetGPU();
	TitleNinjaHeroState& mutableHero = TitleNinjaHero();
	if (mutableHero.hasAnim) {
		mutableHero.animObject.Draw();
	}
	else if (mutableHero.animMesh) {
		mutableHero.animMesh->ApplyRestPose(mutableHero.bindPoseBones);
		mutableHero.bindPoseBones.SetGPU();
		mutableHero.animMesh->Draw();
	}
	Renderer::DisableCulling(true);
}