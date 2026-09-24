#pragma once
#include "MenuUi.h"
#include "../system/DebugUI.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include <dinput.h>

struct PauseMenu
{
	bool open = false;
	bool options = false;
	int select = 0;
};

inline void PauseMenuDrawDim()
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
	ImGui::SetNextWindowBgAlpha(0.0f);
	ImGui::Begin("##PauseDim", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoMove);
	ImGui::GetWindowDrawList()->AddRectFilled(
		ImVec2(0.0f, 0.0f),
		ImVec2(sw, sh),
		IM_COL32(4, 4, 10, 140));
	ImGui::End();
}

inline bool PauseMenuHandleInput(PauseMenu& menu)
{
	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		if (menu.options) {
			menu.options = false;
			menu.select = 1;
		}
		else {
			menu.open = !menu.open;
			menu.select = 0;
		}
		return menu.open;
	}

	if (!menu.open) {
		return false;
	}

	if (menu.options) {
		return true;
	}

	constexpr int kCount = 3;
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		menu.select = (menu.select + kCount - 1) % kCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		menu.select = (menu.select + 1) % kCount;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		if (menu.select == 0) {
			menu.open = false;
		}
		else if (menu.select == 1) {
			menu.options = true;
			menu.select = 0;
		}
		else {
			SceneManager::Request("TitleScene");
		}
	}
	return true;
}

inline void PauseMenuDraw(PauseMenu& menu)
{
	if (!menu.open) {
		return;
	}

	PauseMenuDrawDim();

	if (menu.options) {
		const MenuPanel panel = MenuFitPanel(640.0f, 500.0f, 0.5f);
		MenuSetPanel(panel);
		ImGui::Begin("##PauseOptions", nullptr,
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoMove);

		if (ImFont* titleFont = DebugUI::GetTitleFont()) {
			ImGui::PushFont(titleFont);
		}
		MenuDrawCentered("OPTIONS", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
		if (DebugUI::GetTitleFont()) {
			ImGui::PopFont();
		}

		ImGui::Dummy(ImVec2(0.0f, 8.0f));
		GameSettings& opt = GameSettings::Get();
		MenuDrawSettings(opt);
		ImGui::Dummy(ImVec2(0.0f, 8.0f));

		int dummy = menu.select;
		MenuPushButtonStyle();
		if (MenuDrawButton("Reset defaults", 0, &dummy, 1.0f, 220.0f, 34.0f)) {
			opt.Reset();
		}
		if (MenuDrawButton("Back", 1, &dummy, 1.0f, 220.0f, 34.0f)) {
			menu.options = false;
			menu.select = 1;
			dummy = 1;
		}
		MenuPopButtonStyle();
		menu.select = dummy;

		MenuDrawCentered("Esc    Click", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
		ImGui::End();
		return;
	}

	const MenuPanel panel = MenuFitPanel(480.0f, 280.0f, 0.5f);
	MenuSetPanel(panel);
	ImGui::Begin("##PauseMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("PAUSED", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	ImGui::Dummy(ImVec2(0.0f, 8.0f));
	MenuPushButtonStyle();
	if (MenuDrawButton("Resume", 0, &menu.select, 1.0f, 220.0f, 34.0f)) {
		menu.open = false;
	}
	if (MenuDrawButton("Options", 1, &menu.select, 1.0f, 220.0f, 34.0f)) {
		menu.options = true;
		menu.select = 0;
	}
	if (MenuDrawButton("Title", 2, &menu.select, 1.0f, 220.0f, 34.0f)) {
		SceneManager::Request("TitleScene");
	}
	MenuPopButtonStyle();
	MenuDrawCentered("W/S    Enter    Esc", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	ImGui::End();
}
