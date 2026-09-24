#pragma once
#include <memory>
#include "PauseMenu.h"
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/WorldScanDrawer.h"
#include "../gameobject/ninja.h"
#include "../gameobject/guard.h"

class DojoScene : public IScene 
{
public:
	DojoScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	struct StepRing {
		float x = 0.0f;
		float z = 0.0f;
		float age = 0.0f;
		bool live = false;
	};

	Camera m_camera;
	std::unique_ptr<ninja> m_ninja;
	std::unique_ptr<guard> m_guard;
	float m_timeSec = 0.0f;
	float m_camX = -12.0f;
	float m_camKick = 0.0f;
	float m_hintSec = 0.0f;
	float m_tileStand = 0.0f;
	float m_stepCool = 0.0f;
	bool m_debug = false;
	bool m_noisy = false;
	bool m_hidden = false;
	bool m_tileFired = false;
	PauseMenu m_pause;
	StepRing m_rings[5]{};
	WorldScanParams m_scan{};
	Vector3 m_scanOrigin{};
	float m_scanCool = 0.0f;
	float m_scanAge = -1.0f;
	bool m_scanLive = false;

	void CheckFinish();
	void ResolveSolid();
	void UpdateNoise(float dt);
	void UpdateScan(float dt);
	void TryCastScan();
	void SpawnStep(float x, float z);
	void DrawSet();
	void DrawScan();
	void DrawHud();
	bool OverlapPlayer(float x, float y, float z, float w, float h, float d) const;

};

REGISTER_CLASS(DojoScene)
