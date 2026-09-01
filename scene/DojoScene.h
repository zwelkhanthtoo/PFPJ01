#pragma once
#include <memory>
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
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
	bool m_paused = false;
	bool m_tileFired = false;
	int m_pauseSelect = 0;
	StepRing m_rings[5]{};

	void CheckFinish();
	void ResolveSolid();
	void UpdateNoise(float dt);
	void SpawnStep(float x, float z);
	void DrawSet();
	void DrawHud();
	void DrawPause();
	bool OverlapPlayer(float x, float y, float z, float w, float h, float d) const;

};

REGISTER_CLASS(DojoScene)
