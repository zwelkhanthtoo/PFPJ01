#include	"TitleScene.h"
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
	constexpr int kMenuCount = 10;

	void ConfirmMenu(int select)
	{
		if (select == 0) {
			SceneManager::Request("DojoScene");
		}
		else if (select == 1) {
			SceneManager::Request("ShadowScene");
		}
		else if (select == 2) {
			LaneDemoSelect::Set(LaneDemo::None);
			SceneManager::Request("LaneScene");
		}
		else if (select == 3) {
			SceneManager::Request("DemoSelectScene");
		}
		else if (select == 4) {
			SceneManager::Request("WorldScanScene");
		}
		else if (select == 5) {
			SceneManager::Request("BackroomsScene");
		}
		else if (select == 6) {
			SceneManager::Request("SceneBloom");
		}
		else if (select == 7) {
			SceneManager::Request("OptionsScene");
		}
		else if (select == 8) {
			SceneManager::Request("CreditScene");
		}
		else if (select == 9) {
			PostQuitMessage(0);
		}
	}
}

void TitleScene::init() 
{
	m_select = 0;
	m_timeSec = NightHallClock();
	BoxDrawerInit();
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void TitleScene::update(uint64_t deltatime) 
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

void TitleScene::draw(uint64_t deltatime) 
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();
	DrawNightHallTitle();

	const MenuPanel panel = MenuFitPanel(640.0f, 780.0f, 0.48f);
	MenuSetPanel(panel);
	ImGui::Begin("##TitleMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("SHIKAKU", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	MenuDrawCentered("Infiltrate the castle. Do not be seen.", ImVec4(0.75f, 0.72f, 0.62f, 1.0f));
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
	MenuDrawCentered("W/S or UP/DOWN    Enter    Click", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void TitleScene::dispose() 
{
	m_camera.Dispose();
}
