#pragma once
#include "../system/CAnimationData.h"
#include "../system/CAnimationMeshBlender.h"
#include <filesystem>
#include <memory>
#include <string>

// The ninja file, texture and clip, read from disk once.
// The title hero and the player each copy the mesh, so their materials and poses stay separate.
struct NinjaModel
{
	CAnimationMeshBlender mesh;
	CAnimationData animData;
	bool attempted = false;
	bool ready = false;
};

inline constexpr const char* kNinjaModelAnimKey = "ninja";

inline NinjaModel& SharedNinjaModel()
{
	static NinjaModel model;
	return model;
}

inline bool EnsureNinjaModel()
{
	NinjaModel& model = SharedNinjaModel();
	if (model.attempted) {
		return model.ready;
	}
	model.attempted = true;

	const char* textureDir = "assets/model/ninja_anim/";
	const char* diffuse = "assets/model/ninja_anim/Ch24_1001_Diffuse.png";
	const char* paths[] = {
		"assets/model/ninja_anim/ninja.fbx",
		"assets/model/ninja_anim/ninja_old.fbx",
	};
	constexpr std::uintmax_t kMinFbxBytes = 64 * 1024;
	for (const char* path : paths) {
		std::error_code ec;
		const std::uintmax_t size = std::filesystem::file_size(path, ec);
		if (ec || size < kMinFbxBytes) {
			continue;
		}
		model.mesh.Load(path, textureDir);
		if (model.mesh.GetVertices().empty()) {
			continue;
		}
		model.mesh.PrepareStageMaterials(diffuse);
		model.animData.LoadAnimation(path, kNinjaModelAnimKey);
		model.ready = true;
		return true;
	}
	return false;
}
