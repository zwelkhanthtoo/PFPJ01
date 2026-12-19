#pragma once
#include "PlayerMesh.h"
#include "../system/CShader.h"
#include "../system/CStaticMesh.h"
#include "../system/CStaticMeshRenderer.h"
#include "../system/meshmanager.h"
#include "../system/scenemanager.h"

inline void LoadDojoMesh(const char* id, const char* file)
{
	if (MeshManager::ContainsMesh(id)) {
		return;
	}
	auto mesh = std::make_unique<CStaticMesh>();
	mesh->Load(file, "assets/model/dojo/");
	auto renderer = std::make_unique<CStaticMeshRenderer>();
	renderer->Init(*mesh);
	MeshManager::RegisterMesh<CStaticMesh>(id, std::move(mesh));
	MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(id, std::move(renderer));
}

inline void EnsureDojoShader()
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

inline bool DojoAssetsReady()
{
	const char* ids[] = {
		"dojo_ninja",
		"dojo_monk",
		"dojo_wood",
		"dojo_tile",
		"dojo_door",
	};
	for (const char* id : ids) {
		if (!MeshManager::ContainsMesh(id)) {
			return false;
		}
	}
	return PlayerFit().ready && ShaderManager::Contains("Shader3D");
}

// Number of cases in DojoPreloadStep. The loading bar divides by it.
inline constexpr int kDojoPreloadSteps = 7;

// One file or shader per call. Returns false when every step has run.
inline bool DojoPreloadStep(int step)
{
	switch (step) {
	case 0:
		EnsureDojoShader();
		return true;
	case 1:
		LoadDojoMesh("dojo_ninja", "assets/model/dojo/ninja.glb");
		return true;
	case 2:
		EnsurePlayerMesh();
		return true;
	case 3:
		LoadDojoMesh("dojo_monk", "assets/model/dojo/monk.glb");
		return true;
	case 4:
		LoadDojoMesh("dojo_wood", "assets/model/dojo/woodfloor.glb");
		return true;
	case 5:
		LoadDojoMesh("dojo_tile", "assets/model/dojo/tilefloor.glb");
		return true;
	case 6:
		LoadDojoMesh("dojo_door", "assets/model/dojo/door.glb");
		return true;
	default:
		return false;
	}
}

inline bool& DojoWantsPatrol()
{
	static bool wants = false;
	return wants;
}

inline void RequestDojo()
{
	if (DojoAssetsReady()) {
		SceneManager::Request("DojoScene");
	}
	else {
		SceneManager::Request("LoadScene");
	}
}

inline void RequestDojoTutorial()
{
	DojoWantsPatrol() = false;
	RequestDojo();
}

inline void RequestDojoPatrol()
{
	DojoWantsPatrol() = true;
	RequestDojo();
}
