#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"

class StartupScene : public IScene
{
public:
	StartupScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	float m_timeSec = 0.0f;
	Camera m_camera;
};

REGISTER_CLASS(StartupScene)
