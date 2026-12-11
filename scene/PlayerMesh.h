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
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

struct PlayerMeshFit
{
	float scale = 1.0f;
	float minY = 0.0f;
	bool ready = false;
	bool hasAnim = false;
	bool useStatic = false;
	bool usingGlb = false;
	std::unique_ptr<CAnimationMeshBlender> animMesh;
	CAnimationData animData;
	CAnimationObject animObject;
	BoneCombMatrix bindPoseBones{};
};

inline PlayerMeshFit& PlayerFit()
{
	static PlayerMeshFit fit;
	return fit;
}

namespace {
	const char* kPlayerStaticMeshId = "player_ninja";
	const char* kPlayerFbxPath = "assets/model/ninja_anim/ninja.fbx";
	const char* kPlayerOldFbxPath = "assets/model/ninja_anim/ninja_old.fbx";
	const char* kPlayerGlbPath = "assets/model/ninja_anim/ninja.glb";
	const char* kPlayerTextureDir = "assets/model/ninja_anim/";
	const char* kPlayerDiffuse = "assets/model/ninja_anim/Ch24_1001_Diffuse.png";
	const char* kPlayerAnimKey = "player_ninja";
	constexpr std::uintmax_t kPlayerMinFbxBytes = 64 * 1024;
	constexpr float kPlayerHeightM = 1.8f;
	constexpr float kPlayerFbxYaw = 1.5707963f + 3.14159265f;
	constexpr float kPlayerGlbPitch = -1.5707963f;
	constexpr float kPlayerGlbYaw = 3.14159265f;
	constexpr float kPlayerAnimFps = 30.0f;

	CShader& PlayerLitShader()
	{
		static CShader shader;
		static bool built = false;
		if (!built) {
			shader.Create("shader/playerSkinVS.hlsl", "shader/vertexLightingPS.hlsl");
			built = true;
		}
		return shader;
	}

	CShader& PlayerBlockShader()
	{
		static CShader shader;
		static bool built = false;
		if (!built) {
			shader.Create("shader/playerSkinWindowVS.hlsl", "shader/windowBlockPS.hlsl");
			built = true;
		}
		return shader;
	}

	bool PlayerFbxLooksValid(const char* path)
	{
		std::error_code ec;
		const std::uintmax_t size = std::filesystem::file_size(path, ec);
		return !ec && size >= kPlayerMinFbxBytes;
	}

	std::string PickPlayerMeshPath()
	{
		if (PlayerFbxLooksValid(kPlayerFbxPath)) {
			return kPlayerFbxPath;
		}
		if (PlayerFbxLooksValid(kPlayerOldFbxPath)) {
			return kPlayerOldFbxPath;
		}
		return kPlayerFbxPath;
	}

	void FitPlayerBounds(
		const std::vector<VERTEX_3D>& vertices,
		bool usingGlb,
		float& outMinY,
		float& outHeight)
	{
		Matrix4x4 rot = usingGlb
			? Matrix4x4::CreateFromYawPitchRoll(kPlayerGlbYaw, kPlayerGlbPitch, 0.0f)
			: Matrix4x4::Identity;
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

	bool ClipMatchesPlayer(CAnimationMeshBlender& mesh, const aiAnimation* clip)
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

	void ApplyPlayerScale(PlayerMeshFit& fit, const std::vector<VERTEX_3D>& vertices, bool usingGlb)
	{
		float height = 0.0f;
		FitPlayerBounds(vertices, usingGlb, fit.minY, height);
		fit.scale = (height > 0.001f) ? (kPlayerHeightM / height) : 1.0f;
		fit.usingGlb = usingGlb;
	}

	bool LoadPlayerStatic(PlayerMeshFit& fit)
	{
		if (MeshManager::ContainsMesh(kPlayerStaticMeshId)) {
			fit.useStatic = true;
			fit.ready = true;
			return true;
		}

		auto mesh = std::make_unique<CStaticMesh>();
		bool usingGlb = false;
		const std::string meshPath = PickPlayerMeshPath();
		mesh->Load(meshPath, kPlayerTextureDir);
		if (mesh->GetVertices().empty() &&
			meshPath != kPlayerOldFbxPath &&
			PlayerFbxLooksValid(kPlayerOldFbxPath)) {
			mesh = std::make_unique<CStaticMesh>();
			mesh->Load(kPlayerOldFbxPath, kPlayerTextureDir);
		}
		if (mesh->GetVertices().empty()) {
			usingGlb = true;
			mesh->LoadFastDisplay(kPlayerGlbPath, kPlayerTextureDir);
		}
		if (mesh->GetVertices().empty()) {
			return false;
		}

		ApplyPlayerScale(fit, mesh->GetVertices(), usingGlb);
		auto renderer = std::make_unique<CStaticMeshRenderer>();
		if (!renderer->Init(*mesh)) {
			return false;
		}
		renderer->EnsureDiffuseFromFile(kPlayerDiffuse);
		renderer->ApplyStageMaterials();
		MeshManager::RegisterMesh<CStaticMesh>(kPlayerStaticMeshId, std::move(mesh));
		MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(kPlayerStaticMeshId, std::move(renderer));
		fit.useStatic = true;
		fit.hasAnim = false;
		fit.ready = true;
		return true;
	}
}

inline void EnsurePlayerMesh()
{
	PlayerMeshFit& fit = PlayerFit();
	if (fit.ready) {
		return;
	}

	(void)PlayerLitShader();
	(void)PlayerBlockShader();

	std::string loadedPath = PickPlayerMeshPath();
	auto mesh = std::make_unique<CAnimationMeshBlender>();
	mesh->Load(loadedPath, kPlayerTextureDir);
	if (mesh->GetVertices().empty() &&
		loadedPath != kPlayerOldFbxPath &&
		PlayerFbxLooksValid(kPlayerOldFbxPath)) {
		loadedPath = kPlayerOldFbxPath;
		mesh = std::make_unique<CAnimationMeshBlender>();
		mesh->Load(loadedPath, kPlayerTextureDir);
	}
	if (mesh->GetVertices().empty()) {
		(void)LoadPlayerStatic(fit);
		return;
	}

	mesh->PrepareStageMaterials(kPlayerDiffuse);
	ApplyPlayerScale(fit, mesh->GetVertices(), false);

	fit.animData.LoadAnimation(loadedPath, kPlayerAnimKey);
	aiAnimation* clip = fit.animData.GetAnimation(kPlayerAnimKey, 0);
	fit.bindPoseBones.Create();
	fit.hasAnim = ClipMatchesPlayer(*mesh, clip);
	if (fit.hasAnim) {
		mesh->SetCurentAnimation(clip);
		mesh->SetFromAnimation(clip, true, 1.0f);
	}
	else {
		mesh->ApplyRestPose(fit.bindPoseBones);
	}

	fit.animObject.Init();
	fit.animObject.SetAnimationMesh(mesh.get());
	if (fit.hasAnim) {
		fit.animObject.Update(0.0f);
	}
	fit.animMesh = std::move(mesh);
	fit.useStatic = false;
	fit.ready = true;
}

inline void UpdatePlayerMesh(float dtSec)
{
	PlayerMeshFit& fit = PlayerFit();
	if (!fit.ready || fit.useStatic || !fit.hasAnim) {
		return;
	}
	fit.animObject.Update(dtSec * kPlayerAnimFps);
}

inline void DrawPlayerMesh(float x, float footY, float z, float yaw, float stand = 1.0f, CShader* shaderOverride = nullptr)
{
	PlayerMeshFit& fit = PlayerFit();
	if (!fit.ready) {
		return;
	}

	float s = fit.scale;
	SRT srt;
	srt.pos = Vector3(x, footY - fit.minY * s * stand, z);
	srt.scale = Vector3(s, s * stand, s);
	if (fit.usingGlb) {
		srt.rot = Vector3(kPlayerGlbPitch, yaw + kPlayerGlbYaw, 0.0f);
	}
	else {
		srt.rot = Vector3(0.0f, yaw + kPlayerFbxYaw, 0.0f);
	}
	Matrix4x4 mtx = srt.GetMatrix();
	Renderer::SetWorldMatrix(&mtx);

	CShader& shader = (shaderOverride != nullptr) ? PlayerBlockShader() : PlayerLitShader();
	shader.SetGPU();
	Renderer::DisableCulling(false);

	if (fit.useStatic) {
		CStaticMeshRenderer* renderer = MeshManager::getRenderer<CStaticMeshRenderer>(kPlayerStaticMeshId);
		if (renderer) {
			renderer->Draw();
		}
	}
	else if (fit.hasAnim) {
		fit.animObject.Draw();
	}
	else if (fit.animMesh) {
		fit.animMesh->ApplyRestPose(fit.bindPoseBones);
		fit.bindPoseBones.SetGPU();
		fit.animMesh->Draw();
	}

	if (shaderOverride == nullptr) {
		Renderer::DisableCulling(true);
	}
}
