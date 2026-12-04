#pragma once

#include	"CommonTypes.h"

class CTexture;

void CylinderDrawerInit();
void CylinderDrawerBindSurface(CTexture* texture, float repeat);
void CylinderDrawerDraw(float radius, float hieght, Color col, float posx, float posy, float posz, bool bindInternalShader = true);
void CylinderDrawerDraw(SRT rts, Color col);
void CylinderDrawerDraw(Matrix4x4 mtx, Color col);
