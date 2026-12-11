#include	"DevTitleScene.h"
#include	"LaneDemo.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/DebugUI.h"
#include	"../Application.h"
#include	<cmath>
#include	<dinput.h>
#include	<Windows.h>

namespace {
	const char* kMenu[] = {
		"Ship Menu",
		"Start",
		"Shadows",
		"Deaf Lane",
		"Demos",
		"World Scan",
		"Backrooms",
		"Bloom",
		"Options",
		"Credits",
		"Exit",
	};
	constexpr int kMenuCount = 11;

	void ConfirmMenu(int select)
	{
		switch (select) {
		case 0:
			SceneManager::Request("TitleScene");
			break;
		case 1:
			SceneManager::Request("DojoScene");
			break;
		case 2:
			SceneManager::Request("ShadowScene");
			break;
		case 3:
			LaneDemoSelect::Set(LaneDemo::None);
			SceneManager::Request("LaneScene");
			break;
		case 4:
			SceneManager::Request("DemoSelectScene");
			break;
		case 5:
			SceneManager::Request("WorldScanScene");
			break;
		case 6:
			SceneManager::Request("BackroomsScene");
			break;
		case 7:
			SceneManager::Request("SceneBloom");
			break;
		case 8:
			SceneManager::Request("OptionsScene");
			break;
		case 9:
			SceneManager::Request("CreditScene");
			break;
		default:
			PostQuitMessage(0);
			break;
		}
	}
}

void DevTitleScene::init()
{
	m_select = 1;
	m_timeSec = NightHallClock();
	BoxDrawerInit();
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void DevTitleScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.035f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;
	NightHallClock() = m_timeSec;

	float drift = sinf(m_timeSec * 0.12f) * 5.0f;
	m_camera.SetPosition(Vector3(drift, 8.5f, -34.0f));
	m_camera.SetLookat(Vector3(drift * 0.25f, 2.2f, 1.0f));
	m_camera.Update();

	auto& input = CInputManager::GetInstance();

	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		SceneManager::Request("TitleScene");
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

void DevTitleScene::draw(uint64_t)
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();
	DrawNightHallTitle();

	const MenuPanel panel = MenuFitPanel(640.0f, 780.0f, 0.48f);
	MenuSetPanel(panel);
	ImGui::Begin("##DevTitleMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("SHIKAKU  [DEV]", ImVec4(0.95f, 0.55f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	MenuDrawCentered("Prototype & test scenes", ImVec4(0.75f, 0.72f, 0.62f, 1.0f));
	ImGui::Dummy(ImVec2(0.0f, 8.0f));

	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	MenuPushButtonStyle();
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawButton(kMenu[i], i, &m_select, pulse, 220.0f, 34.0f)) {
			ConfirmMenu(i);
		}
	}
	MenuPopButtonStyle();

	ImGui::Dummy(ImVec2(0.0f, 8.0f));
	MenuDrawCentered("Esc: Ship menu", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void DevTitleScene::dispose()
{
	m_camera.Dispose();
}