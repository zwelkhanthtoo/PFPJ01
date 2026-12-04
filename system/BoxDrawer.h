#pragma once
#include "CommonTypes.h"
#include "transform.h"

class CTexture;

void BoxDrawerInit();
void BoxDrawerBindSurface(CTexture* texture, float repeat);
void BoxDrawerDraw(
	float width, float height, float depth,
	Color col, float posx, float posy, float posz,
	Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f),
	bool bindInternalShader = true);
void BoxDrawerDraw(SRT rts, Color col, Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f));
void BoxDrawerDraw(Matrix4x4 mtx, Color col, Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f));

