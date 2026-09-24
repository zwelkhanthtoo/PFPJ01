#include "OptionsScene.h"
#include "NightHall.h"
#include "NightLight.h"
#include "MenuUi.h"
#include "../system/GameSettings.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/renderer.h"
#include "../system/BoxDrawer.h"
#include "../system/DebugUI.h"
#include "../Application.h"
#include <dinput.h>

void OptionsScene::init()
{
	BoxDrawerInit();
	m_focus = 0;
	m_camera.SetPosition(Vector3(0.0f, 10.0f, -38.0f));
	m_camera.SetLookat(Vector3(0.0f, 2.0f, 1.0f));
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void OptionsScene::update(uint64_t)
{
	Renderer::SetClearColor(0.03f, 0.035f, 0.08f);
	m_camera.Update();

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		SceneManager::Request("TitleScene");
	}
}

void OptionsScene::draw(uint64_t)
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();

	GameSettings& opt = GameSettings::Get();

	const MenuPanel panel = MenuFitPanel(640.0f, 500.0f, 0.5f);
	MenuSetPanel(panel);
	ImGui::Begin("##OptionsMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("OPTIONS", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	ImGui::Dummy(ImVec2(0.0f, 8.0f));
	MenuDrawSettings(opt);
	ImGui::Dummy(ImVec2(0.0f, 12.0f));

	int dummy = m_focus;
	MenuPushButtonStyle();
	if (MenuDrawButton("Reset defaults", 0, &dummy, 1.0f, 220.0f, 34.0f)) {
		opt.Reset();
	}
	if (MenuDrawButton("Title", 1, &dummy, 1.0f, 220.0f, 34.0f)) {
		SceneManager::Request("TitleScene");
	}
	MenuPopButtonStyle();
	m_focus = dummy;

	MenuDrawCentered("Esc    Click", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	ImGui::End();
}

void OptionsScene::dispose()
{
	m_camera.Dispose();
}
