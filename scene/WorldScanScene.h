#pragma once
#include "PauseMenu.h"
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/WorldScanDrawer.h"

class WorldScanScene : public IScene
{
public:
	WorldScanScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	Camera m_camera;
	WorldScanParams m_scan{};
	Vector3 m_lookat{ 0.0f, 1.5f, 0.0f };
	float m_azimuth = 0.55f;
	float m_elevation = 0.42f;
	float m_radius = 38.0f;
	float m_pulseAge = -1.0f;
	float m_pulseDuration = 2.2f;
	float m_maxScanRadius = 42.0f;
	float m_scanSpeed = 1.0f;
	Vector3 m_pulseOrigin{ 0.0f, 0.0f, 0.0f };
	bool m_pulseLive = false;
	PauseMenu m_pause;

	void UpdateCamera(float dt);
	void ApplyOrbitCamera();
	void ApplyWheelZoom();
	void StartPulse();
	void DrawCourtyard();
	void DrawHud();
};

REGISTER_CLASS(WorldScanScene)
