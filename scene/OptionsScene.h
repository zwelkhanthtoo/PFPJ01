#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"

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
	int m_focus = 0;
};

REGISTER_CLASS(OptionsScene)
