#pragma once
#include "../system/CShader.h"
#include "../system/CStaticMesh.h"
#include "../system/CStaticMeshRenderer.h"
#include "../system/meshmanager.h"
#include "../system/renderer.h"
#include "../system/transform.h"
#include <algorithm>
#include <cmath>
#include <string>

struct PlayerMeshFit
{
	float scale = 1.0f;
	float minY = 0.0f;
	bool ready = false;
};

inline PlayerMeshFit& PlayerFit()
{
	static PlayerMeshFit fit;
	return fit;
}

inline void EnsurePlayerMesh()
{
	if (!ShaderManager::Contains("Shader3D")) {
		auto shader = std::make_unique<CShader>();
		shader->Create(
			"shader/vertexLightingVS.hlsl",
			"shader/vertexLightingPS.hlsl");
		ShaderManager::Register<CShader>("Shader3D", std::move(shader));
	}
	if (MeshManager::ContainsMesh("player_male")) {
		return;
	}

	auto mesh = std::make_unique<CStaticMesh>();
	mesh->Load("assets/model/male_base_mesh.fbx", "assets/model/");

	float minY = 100000.0f;
	float maxY = -100000.0f;
	for (const VERTEX_3D& vertex : mesh->GetVertices()) {
		minY = (std::min)(minY, vertex.Position.y);
		maxY = (std::max)(maxY, vertex.Position.y);
	}
	float height = maxY - minY;
	PlayerMeshFit& fit = PlayerFit();
	fit.minY = minY;
	fit.scale = (height > 0.001f) ? (1.8f / height) : 1.0f;
	fit.ready = !mesh->GetVertices().empty();

	auto renderer = std::make_unique<CStaticMeshRenderer>();
	renderer->Init(*mesh);
	MeshManager::RegisterMesh<CStaticMesh>("player_male", std::move(mesh));
	MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>("player_male", std::move(renderer));
}

inline void DrawPlayerMesh(float x, float footY, float z, float yaw, float stand = 1.0f, CShader* shaderOverride = nullptr)
{
	const PlayerMeshFit& fit = PlayerFit();
	if (!fit.ready) {
		return;
	}
	CShader* shader = shaderOverride ? shaderOverride : ShaderManager::Get<CShader>("Shader3D");
	CStaticMeshRenderer* renderer = MeshManager::getRenderer<CStaticMeshRenderer>("player_male");
	if (!shader || !renderer) {
		return;
	}

	float s = fit.scale;
	SRT srt;
	srt.pos = Vector3(x, footY - fit.minY * s * stand, z);
	srt.scale = Vector3(s, s * stand, s);
	srt.rot = Vector3(0.0f, yaw + 1.5707963f + 3.14159265f, 0.0f);
	Matrix4x4 mtx = srt.GetMatrix();
	Renderer::SetWorldMatrix(&mtx);
	shader->SetGPU();
	Renderer::DisableCulling(false);
	renderer->Draw();
	if (!shaderOverride) {
		Renderer::DisableCulling(true);
	}
}
