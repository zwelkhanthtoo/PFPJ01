#include	"NightHall.h"
#include	"../system/BoxDrawer.h"

void DrawNightHall() 
{
	BoxDrawerDraw(
		48.0f, 0.4f, 10.0f,
		Color(0.16f, 0.13f, 0.11f, 1.0f),
		0.0f, -0.2f, 0.5f);

	BoxDrawerDraw(
		48.0f, 8.5f, 0.4f,
		Color(0.22f, 0.16f, 0.12f, 1.0f),
		0.0f, 4.2f, 4.4f);

	BoxDrawerDraw(
		50.0f, 0.35f, 12.0f,
		Color(0.12f, 0.09f, 0.08f, 1.0f),
		0.0f, 8.4f, 1.0f);

	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.24f, 0.14f, 0.09f, 1.0f),
		-10.0f, 3.0f, 1.5f);
	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.24f, 0.14f, 0.09f, 1.0f),
		10.0f, 3.0f, 1.5f);

	BoxDrawerDraw(
		0.4f, 0.45f, 0.4f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		-10.0f, 6.35f, 1.5f,
		Color(0.62f, 0.32f, 0.04f, 1.0f));
	BoxDrawerDraw(
		0.4f, 0.45f, 0.4f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		10.0f, 6.35f, 1.5f,
		Color(0.62f, 0.32f, 0.04f, 1.0f));

	BoxDrawerDraw(
		3.6f, 5.4f, 0.12f,
		Color(0.78f, 0.72f, 0.58f, 1.0f),
		-5.0f, 2.9f, 3.95f);
	BoxDrawerDraw(
		3.6f, 5.4f, 0.12f,
		Color(0.78f, 0.72f, 0.58f, 1.0f),
		5.0f, 2.9f, 3.95f);

	BoxDrawerDraw(
		3.2f, 4.0f, 1.2f,
		Color(0.18f, 0.12f, 0.10f, 1.0f),
		-18.0f, 2.2f, 2.2f);

	BoxDrawerDraw(
		2.4f, 2.4f, 0.4f,
		Color(0.88f, 0.86f, 0.72f, 1.0f),
		16.0f, 12.0f, 7.0f,
		Color(0.28f, 0.32f, 0.48f, 1.0f));
}

void DrawNightHallTitle()
{
	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.24f, 0.14f, 0.09f, 1.0f),
		-20.0f, 3.0f, 1.5f);
	BoxDrawerDraw(
		1.2f, 6.0f, 1.2f,
		Color(0.24f, 0.14f, 0.09f, 1.0f),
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
