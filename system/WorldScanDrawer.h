#pragma once

#include "CommonTypes.h"

struct WorldScanParams
{
	Color color = Color(0.25f, 0.95f, 1.0f, 1.0f);
	float thickness = 1.8f;
	float power = 2.2f;
	float nearPlane = 1.0f;
	float farPlane = 10000.0f;
	float interiorStrength = 0.08f;
};

void WorldScanDrawerInit();
void WorldScanDrawerDraw(float radius, float x, float y, float z, const WorldScanParams& params);
void WorldScanDrawerDispose();
