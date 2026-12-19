#pragma once
#include "CommonTypes.h"

// Light in the air of the hall (moonbeams, the lantern's beam) and the glow of bright things.
// Call it after the hall and the figures are drawn and before the HUD. It reads the lamps,
// lantern and shadow maps that Renderer already has for this frame.
void HallAirInit();
void HallAirDispose();
void HallAirDraw(const Matrix4x4& view, const Matrix4x4& proj, const Vector3& eye, float timeSec);
