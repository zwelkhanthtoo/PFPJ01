#pragma once
#include "../system/renderer.h"

inline LIGHT MakeMoonLight(float alert01, float noise01)
{
	LIGHT light{};
	light.Enable = TRUE;
	Vector4 dir(0.08f, -0.58f, -0.81f, 0.0f);
	dir.Normalize();
	light.Direction = dir;

	float heat = alert01 * 0.65f + noise01 * 0.28f;
	if (heat > 1.0f) {
		heat = 1.0f;
	}

	light.Diffuse = Color(
		1.25f + heat * 0.30f,
		1.32f + heat * 0.06f,
		1.65f - heat * 0.28f,
		1.0f);
	light.Ambient = Color(
		0.03f + heat * 0.02f,
		0.03f + heat * 0.01f,
		0.05f,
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
	light.Diffuse = Color(0.55f, 0.62f, 0.95f, 1.0f);
	light.Ambient = Color(0.18f, 0.20f, 0.28f, 1.0f);
	Renderer::SetLight(light);
}

inline void ApplyResultLight(bool cleared)
{
	LIGHT light = MakeMoonLight(0.0f, 0.0f);
	if (cleared) {
		light.Diffuse = Color(1.05f, 0.88f, 0.48f, 1.0f);
		light.Ambient = Color(0.24f, 0.20f, 0.10f, 1.0f);
	}
	else {
		light.Diffuse = Color(1.10f, 0.36f, 0.26f, 1.0f);
		light.Ambient = Color(0.28f, 0.10f, 0.06f, 1.0f);
	}
	Renderer::SetLight(light);
}
