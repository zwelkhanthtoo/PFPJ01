#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "TitleHeroFraming.h"

class LoadScene : public IScene
{
public:
	LoadScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	Camera m_camera;
	TitleHeroFraming m_framing{};
	float m_timeSec = 0.0f;
	int m_step = 0;
	bool m_shown = false;
};

REGISTER_CLASS(LoadScene)
