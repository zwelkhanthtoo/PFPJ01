#pragma once
#include "TitleHeroFraming.h"
#include "TitleNinjaMesh.h"
#include "NightLight.h"
#include "../system/SphereDrawer.h"
#include "../system/renderer.h"
#include "../system/camera.h"
#include <cmath>

// Shared title shot: moon, menu light, hero framing, ninja. Gameplay scenes do not use this.

inline void DrawFrontBackdrop()
{
	SphereDrawerDraw(
		1.2f,
		Color(0.92f, 0.90f, 0.82f, 1.0f),
		-8.0f, 5.5f, 8.0f,
		Color(0.35f, 0.40f, 0.58f, 1.0f));
}

inline void InitFrontStage(Camera& camera, TitleHeroFraming& framing)
{
	LoadTitleHeroFraming(framing);
	SphereDrawerInit();
	camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	camera.SetClipPlanes(0.08f, 120.0f);
	camera.SetFieldOfViewDegrees(framing.camFovDegrees);
	camera.Init();
	EnsureTitleNinjaMesh();
}

inline float FrontDeltaSeconds(uint64_t deltatime)
{
	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	return dt;
}

inline void UpdateFrontStage(Camera& camera, const TitleHeroFraming& framing, float timeSec, float dtSec)
{
	Renderer::SetClearColor(0.03f, 0.04f, 0.08f);
	if (TitleNinjaHero().ready) {
		UpdateTitleNinjaMesh(dtSec);
	}
	float drift = sinf(timeSec * 0.07f) * framing.camDrift;
	camera.SetPosition(Vector3(framing.camX + drift, framing.camY, framing.camZ));
	camera.SetLookat(Vector3(
		framing.heroX + framing.lookatXOffset,
		framing.lookatY,
		framing.heroZ + framing.lookatZOffset));
	camera.SetFieldOfViewDegrees(framing.camFovDegrees);
	camera.Update();
}

inline void DrawFrontStage(Camera& camera, const TitleHeroFraming& framing)
{
	ApplyMenuProtoLight();
	camera.Draw();
	DrawFrontBackdrop();
	DrawTitleNinjaMesh(framing.heroX, framing.heroFoot, framing.heroZ, framing.heroYaw);
}
