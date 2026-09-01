#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"

class CreditScene : public IScene 
{
public:
	CreditScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	Camera m_camera;

};

REGISTER_CLASS(CreditScene)
