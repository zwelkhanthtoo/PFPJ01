#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "TitleHeroFraming.h"

class TitleScene : public IScene
{
public:
	TitleScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	int m_select = 0;
	float m_timeSec = 0.0f;
	float m_fade = 0.0f;
	bool m_loadNinja = false;
	bool m_splash = true;
	bool m_fading = false;
	float m_idleSec = 0.0f;   // seconds without input; the attract loop restarts the title
	void RestartAttract();
	Camera m_camera;
	TitleHeroFraming m_framing{};
};

REGISTER_CLASS(TitleScene)