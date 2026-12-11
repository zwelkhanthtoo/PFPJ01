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
		Audio::Get().Play(AudioPath::UiBack, 0.45f);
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
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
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

	MenuBeginCinematic(menu.options ? "##PauseOptions" : "##PauseMenu");
	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	if (menu.options) {
		MenuDrawSpacedTitle("O P T I O N S", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 6.0f);
	}
	else {
		MenuDrawSpacedTitle("P A U S E D", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 6.0f);
	}
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}

	if (menu.options) {
		ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop + 72.0f));
		ImGui::BeginChild("##PauseOptionsBody", ImVec2(layout.width, 250.0f), ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
		ImGui::PushItemWidth(layout.width);
		MenuDrawSettings(GameSettings::Get());
		ImGui::PopItemWidth();
		ImGui::EndChild();

		float rowY = titleTop + 340.0f;
		int dummy = menu.select;
		if (MenuDrawCinematicRow("RESET", 0, &dummy, 1.0f, layout, rowY)) {
			GameSettings::Get().Reset();
		}
		rowY += layout.rowH;
		if (MenuDrawCinematicRow("BACK", 1, &dummy, 1.0f, layout, rowY)) {
			menu.options = false;
			dummy = 1;
		}
		menu.select = dummy;
	}
	else {
		float rowY = titleTop + 80.0f;
		if (MenuDrawCinematicRow("RESUME", 0, &menu.select, 1.0f, layout, rowY)) {
			menu.open = false;
		}
		rowY += layout.rowH;
		if (MenuDrawCinematicRow("OPTIONS", 1, &menu.select, 1.0f, layout, rowY)) {
			menu.options = true;
			menu.select = 0;
		}
		rowY += layout.rowH;
		if (MenuDrawCinematicRow("TITLE", 2, &menu.select, 1.0f, layout, rowY)) {
			SceneManager::Request("TitleScene");
		}
	}

	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 28.0f));
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, 1.0f), "W/S  Enter  Esc");
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
}
