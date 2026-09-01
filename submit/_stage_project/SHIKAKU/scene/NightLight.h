#pragma once
#include "../system/renderer.h"

inline LIGHT MakeMoonLight(float alert01, float noise01)
{
	LIGHT light{};
	light.Enable = TRUE;
	Vector4 dir(-0.48f, -0.74f, -0.47f, 0.0f);
	dir.Normalize();
	light.Direction = dir;

	float heat = alert01 * 0.65f + noise01 * 0.28f;
	if (heat > 1.0f) {
		heat = 1.0f;
	}

	light.Diffuse = Color(
		0.62f + heat * 0.40f,
		0.68f + heat * 0.10f,
		0.88f - heat * 0.28f,
		1.0f);
	light.Ambient = Color(
		0.14f + heat * 0.08f,
		0.15f + heat * 0.03f,
		0.22f - heat * 0.02f,
		1.0f);
	return light;
}

inline void ApplyMoonLight(float alert01 = 0.0f, float noise01 = 0.0f)
{
	Renderer::SetLight(MakeMoonLight(alert01, noise01));
}

inline void ApplyTitleLight()
{
	LIGHT light = MakeMoonLight(0.0f, 0.0f);
	light.Diffuse = Color(0.28f, 0.34f, 0.58f, 1.0f);
	light.Ambient = Color(0.04f, 0.045f, 0.08f, 1.0f);
	Renderer::SetLight(light);
}

inline void ApplyResultLight(bool cleared)
{
	LIGHT light = MakeMoonLight(0.0f, 0.0f);
	if (cleared) {
		light.Diffuse = Color(0.62f, 0.52f, 0.28f, 1.0f);
		light.Ambient = Color(0.10f, 0.08f, 0.04f, 1.0f);
	}
	else {
		light.Diffuse = Color(0.72f, 0.22f, 0.16f, 1.0f);
		light.Ambient = Color(0.14f, 0.04f, 0.03f, 1.0f);
	}
	Renderer::SetLight(light);
}
