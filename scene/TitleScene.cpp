#include	"TitleScene.h"
#include	"NightLight.h"
#include	"MenuUi.h"
#include	"TitleNinjaMesh.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/SphereDrawer.h"
#include	"../system/DebugUI.h"
#include	"../Application.h"
#include	<cmath>
#include	<dinput.h>
#include	<Windows.h>

namespace {
	const char* kMenu[] = {
		"START",
		"OPTIONS",
		"CREDITS",
		"EXIT",
	};
	constexpr int kMenuCount = 4;

	// ZENITH-style: menu left (~7% screen), hero in right third, facing the UI.
	constexpr float kHeroX = 6.20f;
	constexpr float kHeroZ = 0.35f;
	constexpr float kHeroFoot = -0.18f;
	constexpr float kHeroYaw = 0.12f;

	// Camera on the left (negative X), not behind the hero. Tighter than full ZENITH thigh shot:
	// headroom at top, crop at waist / midsection.
	constexpr float kCamX = -0.42f;
	constexpr float kCamY = 1.50f;
	constexpr float kCamZ = -3.15f;
	constexpr float kCamDrift = 0.12f;
	constexpr float kLookatXOffset = 0.06f;
	constexpr float kLookatY = 1.54f;
	constexpr float kCamFovDegrees = 24.0f;

	void ConfirmMenu(int select)
	{
		switch (select) {
		case 0:
			SceneManager::Request("DojoScene");
			break;
		case 1:
			SceneManager::Request("OptionsScene");
			break;
		case 2:
			SceneManager::Request("CreditScene");
			break;
		default:
			PostQuitMessage(0);
			break;
		}
	}

	void DrawTitleBackdrop()
	{
		SphereDrawerDraw(
			1.2f,
			Color(0.92f, 0.90f, 0.82f, 1.0f),
			-8.0f, 5.5f, 8.0f,
			Color(0.35f, 0.40f, 0.58f, 1.0f));

		BoxDrawerDraw(
			40.0f, 0.25f, 24.0f,
			Color(0.08f, 0.09f, 0.14f, 1.0f),
			2.0f, -0.12f, 0.0f);
	}
}

void TitleScene::init()
{
	m_select = 0;
	m_timeSec = 0.0f;
	m_loadNinja = true;
	BoxDrawerInit();
	SphereDrawerInit();
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.SetClipPlanes(0.08f, 120.0f);
	m_camera.SetFieldOfViewDegrees(kCamFovDegrees);
	m_camera.Init();
	EnsureTitleNinjaMesh();
	ResetTitleNinjaMenuSession();
}

void TitleScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.04f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

	if (TitleNinjaHero().ready) {
		UpdateTitleNinjaMesh(dt);
	}

	float drift = sinf(m_timeSec * 0.07f) * kCamDrift;
	m_camera.SetPosition(Vector3(kCamX + drift, kCamY, kCamZ));
	m_camera.SetLookat(Vector3(kHeroX + kLookatXOffset, kLookatY, kHeroZ));
	m_camera.Update();

	auto& input = CInputManager::GetInstance();
#ifdef _DEBUG
	if (input.IsKeyTriggered(DIK_F9)) {
		SceneManager::Request("DevTitleScene");
		return;
	}
#endif
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		PostQuitMessage(0);
		return;
	}
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		m_select = (m_select + kMenuCount - 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		m_select = (m_select + 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		ConfirmMenu(m_select);
	}
}

void TitleScene::draw(uint64_t)
{
	ApplyMenuProtoLight();
	m_camera.Draw();
	DrawTitleBackdrop();
	DrawTitleNinjaMesh(kHeroX, kHeroFoot, kHeroZ, kHeroYaw);

	MenuDrawLeftVignette(0.52f, 0.68f);
	MenuDrawRightGlow(0.35f, 0.24f);

	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
	ImGui::Begin("##TitleMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	MenuDrawSpacedTitle("S H I K A K U", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 7.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop + 72.0f));
	ImGui::TextColored(ImVec4(0.58f, 0.58f, 0.56f, 1.0f), "Infiltrate the castle. Do not be seen.");

	float rowY = titleTop + 128.0f;
	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawCinematicRow(kMenu[i], i, &m_select, pulse, layout, rowY)) {
			ConfirmMenu(i);
		}
		rowY += layout.rowH;
	}

	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 48.0f));
	if (!TitleNinjaHero().ready && m_loadNinja) {
		ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "%s", TitleNinjaLoadNote());
	}
	else if (TitleNinjaHero().ready && TitleNinjaLoadNote()[0] != '\0') {
#ifdef _DEBUG
		ImGui::TextColored(ImVec4(0.38f, 0.55f, 0.48f, 0.85f), "%s", TitleNinjaLoadNote());
#endif
	}
	else {
		ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.50f, 0.85f), "Loading ninja.fbx...");
	}

	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 28.0f));
#ifdef _DEBUG
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, 1.0f), "W/S  Enter  Esc: Quit    F9: Dev hub");
#else
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, 1.0f), "W/S  Enter  Esc: Quit");
#endif

	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void TitleScene::dispose()
{
	m_camera.Dispose();
}