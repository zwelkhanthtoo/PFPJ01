#pragma once

inline float& NightHallClock()
{
	static float seconds = 0.0f;
	return seconds;
}

void DrawNightHall(bool paperScreens = true, bool backWall = true, bool roomLamps = true, bool skyMoon = true, bool floor = true, bool rightPole = true);
void DrawNightHallTitle();
