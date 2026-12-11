#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/commontypes.h"
#include "TitleHeroFraming.h"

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
	bool m_flyCamera = false;

	TitleHeroFraming m_tune{};
	float m_heroScaleMul = 1.0f;
	float m_orbitRadius = 6.5f;
	float m_orbitElevation = 0.62f;
	float m_orbitAzimuth = 0.78f;
	bool m_previewMenu = true;
	bool m_pauseAnim = false;
	char m_saveNote[96]{};
};

REGISTER_CLASS(TitleStageScene)