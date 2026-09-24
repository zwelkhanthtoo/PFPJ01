#pragma once
#include <cstdint>
#include <vector>
#include "PauseMenu.h"
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/commontypes.h"

class BackroomsScene : public IScene
{
public:
	BackroomsScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	struct Solid {
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;
		float h = 1.0f;
		float d = 1.0f;
		Color col{};
		Color emit{};
	};

	struct LightFixture {
		float x = 0.0f;
		float z = 0.0f;
		float phase = 0.0f;
		bool dead = false;
		bool flicker = false;
	};

	Camera m_camera;
	std::vector<Solid> m_solids;
	std::vector<Solid> m_floors;
	std::vector<LightFixture> m_lights;
	Vector3 m_lookat{ 0.0f, 0.4f, 0.0f };
	float m_azimuth = 0.35f;
	float m_elevation = 1.05f;
	float m_radius = 62.0f;
	float m_timeSec = 0.0f;
	uint64_t m_seed = 0;
	int m_cols = 0;
	int m_rows = 0;
	PauseMenu m_pause;

	void Generate();
	void AddSolid(float x, float y, float z, float w, float h, float d, Color col, Color emit = Color(0, 0, 0, 0));
	void UpdateOverview(float dt);
	void ApplyOrbitCamera();
	void ApplyWheelZoom();
	void DrawWorld();
	void DrawHud();
};

REGISTER_CLASS(BackroomsScene)
