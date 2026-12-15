#pragma once

#include	"CommonTypes.h"
#include	"transform.h"

void SphereDrawerInit();
void SphereDrawerDraw(
	float radius,
	Color col,
	float ex, float ey, float ez,
	Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f),
	bool bindInternalShader = true);
void SphereDrawerDraw(SRT rts, Color col, Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f));
void SphereDrawerDraw(Matrix4x4 mtx, Color col, Color emit = Color(0.0f, 0.0f, 0.0f, 0.0f));
void SphereDrawerDrawShadow(
	float radius,       // ���̔��a�ɍ��킹���e�T�C�Y
	float groundY,      // �n�ʂ� Y ����
	float ex, float ez, // �e�� XZ �ʒu�i���̈ʒu�ɍ��킹��j
	Color shadowColor   // ���Z����e�F�i��: Color(0.3f,0.3f,0.3f,1)�j
);

