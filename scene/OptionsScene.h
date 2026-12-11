#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "TitleHeroFraming.h"

class OptionsScene : public IScene
{
public:
	OptionsScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	Camera m_camera;
	TitleHeroFraming m_framing{};
	float m_timeSec = 0.0f;
	int m_focus = 0;
};

REGISTER_CLASS(OptionsScene)
