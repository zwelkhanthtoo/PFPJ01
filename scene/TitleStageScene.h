#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/commontypes.h"

class TitleStageScene : public IScene
{
public:
	TitleStageScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	void UpdateFreeCamera(float dt);
	void DrawTunePanel();
	void ApplyCameraFromTune(float timeSec);
	void SyncPolarFromCamera();

	Camera m_camera{};
	float m_timeSec = 0.0f;
	float m_baseHeroScale = 1.0f;

	Vector3 m_freePos{};
	float m_freeYaw = 0.0f;
	float m_freePitch = 0.0f;
	bool m_flyCamera = true;

	struct Framing {
		float heroX = 6.20f;
		float heroZ = 0.35f;
		float heroFoot = -0.18f;
		float heroYaw = 0.12f;
		float heroScaleMul = 1.0f;
		float camX = -0.42f;
		float camY = 1.50f;
		float camZ = -3.15f;
		float lookatXOffset = 0.06f;
		float lookatY = 1.54f;
		float camFovDegrees = 24.0f;
		float camDrift = 0.12f;
		float orbitRadius = 6.5f;
		float orbitElevation = 0.62f;
		float orbitAzimuth = 0.78f;
		bool previewMenu = true;
		bool pauseAnim = false;
	} m_tune{};
};

REGISTER_CLASS(TitleStageScene)