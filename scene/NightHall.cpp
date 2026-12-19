#include	"NightHall.h"
#include	"../system/BoxDrawer.h"
#include	"../system/SphereDrawer.h"
#include	"../system/renderer.h"

void DrawNightHall(bool paperScreens, bool backWall, bool roomLamps, bool skyMoon, bool floor, bool rightPole) 
{
	if (roomLamps) {
		ROOM_LAMPS lamps{};
		lamps.posIntensity[0][0] = -12.0f;
		lamps.posIntensity[0][1] = 3.80f;
		lamps.posIntensity[0][2] = 4.02f;
		lamps.posIntensity[0][3] = 1.8f;
		lamps.colorRange[0][0] = 1.00f;
		lamps.colorRange[0][1] = 0.70f;
		lamps.colorRange[0][2] = 0.30f;
		lamps.colorRange[0][3] = 12.0f;
		lamps.posIntensity[1][0] = 12.0f;
		lamps.posIntensity[1][1] = 3.80f;
		lamps.posIntensity[1][2] = 4.02f;
		lamps.posIntensity[1][3] = 1.8f;
		lamps.colorRange[1][0] = 1.00f;
		lamps.colorRange[1][1] = 0.70f;
		lamps.colorRange[1][2] = 0.30f;
		lamps.colorRange[1][3] = 12.0f;
		lamps.shojiShadow = 0.0f;
		Renderer::SetRoomLamps(lamps);
	}

	if (floor) {
		BoxDrawerDraw(
			48.0f, 0.4f, 10.0f,
			Color(0.32f, 0.26f, 0.20f, 1.0f),
			0.0f, -0.2f, 0.5f);
	}

	if (backWall) {
		BoxDrawerDraw(
			48.0f, 8.5f, 0.4f,
			Color(0.40f, 0.30f, 0.22f, 1.0f),
			0.0f, 4.2f, 4.4f);
	}

	BoxDrawerDraw(
		50.0f, 0.35f, 12.0f,
		Color(0.22f, 0.18f, 0.16f, 1.0f),
		0.0f, 8.4f, 1.0f);

	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.38f, 0.26f, 0.18f, 1.0f),
		-10.0f, 3.0f, 1.5f);
	if (rightPole) {
		BoxDrawerDraw(
			1.2f, 6.0f, 1.2f,
			Color(0.38f, 0.26f, 0.18f, 1.0f),
			10.0f, 3.0f, 1.5f);
	}

	if (roomLamps) {
		BoxDrawerDraw(
			0.85f, 0.28f, 0.22f,
			Color(0.95f, 0.72f, 0.22f, 1.0f),
			-12.0f, 3.80f, 4.02f,
			Color(0.85f, 0.48f, 0.10f, 1.0f));
		BoxDrawerDraw(
			0.85f, 0.28f, 0.22f,
			Color(0.95f, 0.72f, 0.22f, 1.0f),
			12.0f, 3.80f, 4.02f,
			Color(0.85f, 0.48f, 0.10f, 1.0f));
	}

	if (paperScreens) {
		BoxDrawerDraw(
			3.6f, 5.4f, 0.12f,
			Color(0.78f, 0.72f, 0.58f, 1.0f),
			-5.0f, 2.9f, 3.95f);
		BoxDrawerDraw(
			3.6f, 5.4f, 0.12f,
			Color(0.78f, 0.72f, 0.58f, 1.0f),
			5.0f, 2.9f, 3.95f);
	}

	BoxDrawerDraw(
		3.2f, 4.0f, 1.2f,
		Color(0.32f, 0.22f, 0.18f, 1.0f),
		-18.0f, 2.2f, 2.2f);

	if (skyMoon) {
		static bool sphereReady = false;
		if (!sphereReady) {
			SphereDrawerInit();
			sphereReady = true;
		}
		SphereDrawerDraw(
			1.2f,
			Color(0.88f, 0.86f, 0.72f, 1.0f),
			16.0f, 12.0f, 7.0f,
			Color(0.28f, 0.32f, 0.48f, 1.0f));
	}
}

void DrawNightHallTitle()
{
	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.38f, 0.26f, 0.18f, 1.0f),
		-20.0f, 3.0f, 1.5f);
	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.38f, 0.26f, 0.18f, 1.0f),
		20.0f, 3.0f, 1.5f);

	BoxDrawerDraw(
		0.4f, 0.45f, 0.4f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		-20.0f, 6.35f, 1.5f,
		Color(0.55f, 0.28f, 0.04f, 1.0f));
	BoxDrawerDraw(
		0.4f, 0.45f, 0.4f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		20.0f, 6.35f, 1.5f,
		Color(0.55f, 0.28f, 0.04f, 1.0f));

	BoxDrawerDraw(
		0.7f, 1.8f, 0.5f,
		Color(0.08f, 0.09f, 0.12f, 1.0f),
		0.0f, 1.0f, 2.6f);
}
