#include "DemoSelectScene.h"
#include "LaneDemo.h"
#include "NightHall.h"
#include "NightLight.h"
#include "MenuUi.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/renderer.h"
#include "../system/BoxDrawer.h"
#include "../system/DebugUI.h"
#include <cmath>
#include <dinput.h>

namespace {
	const LaneDemo kDemo[] = {
		LaneDemo::StareFirst,
		LaneDemo::HearRow,
		LaneDemo::Mirror,
		LaneDemo::BreakLamp,
		LaneDemo::Paper,
		LaneDemo::Chain,
	};
	constexpr int kDemoCount = 6;
	constexpr int kMenuCount = kDemoCount + 1;

	void ConfirmMenu(int select)
	{
		if (select >= 0 && select < kDemoCount) {
			LaneDemoSelect::Set(kDemo[select]);
			SceneManager::Request("LaneScene");
			return;
		}
		LaneDemoSelect::Set(LaneDemo::None);
		SceneManager::Request("TitleScene");
	}
}

void DemoSelectScene::init()
{
	m_select = 0;
	m_timeSec = 0.0f;
	BoxDrawerInit();
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void DemoSelectScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.035f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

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
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		ConfirmMenu(kMenuCount - 1);
		return;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		ConfirmMenu(m_select);
	}
}

void DemoSelectScene::draw(uint64_t)
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();
	DrawNightHallTitle();

	const MenuPanel panel = MenuFitPanel(760.0f, 620.0f, 0.5f);
	MenuSetPanel(panel);
	ImGui::Begin("##DemoMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("DEMOS", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	MenuDrawCentered("One rule each. The door is the gold frame.", ImVec4(0.75f, 0.72f, 0.62f, 1.0f));
	ImGui::Dummy(ImVec2(0.0f, 8.0f));

	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	MenuPushButtonStyle();
	for (int i = 0; i < kDemoCount; ++i) {
		if (MenuDrawButton(LaneDemoSelect::Name(kDemo[i]), i, &m_select, pulse, 460.0f, 36.0f)) {
			ConfirmMenu(i);
		}
	}
	if (MenuDrawButton("Back", kDemoCount, &m_select, pulse, 460.0f, 36.0f)) {
		ConfirmMenu(kDemoCount);
	}
	MenuPopButtonStyle();

	ImGui::Dummy(ImVec2(0.0f, 6.0f));
	const char* hint = (m_select >= 0 && m_select < kDemoCount)
		? LaneDemoSelect::Hint(kDemo[m_select])
		: "Return to the title.";
	MenuDrawCentered(hint, ImVec4(0.70f, 0.78f, 0.90f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
}

void DemoSelectScene::dispose()
{
	m_camera.Dispose();
}
