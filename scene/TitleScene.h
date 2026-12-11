#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"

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
	bool m_loadNinja = false;
	Camera m_camera;
};

REGISTER_CLASS(TitleScene)