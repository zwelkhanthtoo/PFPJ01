#pragma once
#include "MenuUi.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include <dinput.h>

struct PauseMenu
{
	bool open = false;
	bool options = false;
	int select = 0;
	// A scene can add one row of its own under "resume", then read extraChosen.
	const Phrase* extra = nullptr;
	bool extraChosen = false;
};

inline int PauseMenuOptionsRow(const PauseMenu& menu)
{
	return menu.extra ? 2 : 1;
}

inline void PauseMenuCloseOptions(PauseMenu& menu)
{
	menu.options = false;
	menu.select = PauseMenuOptionsRow(menu);
}

inline void PauseMenuConfirm(PauseMenu& menu, int row)
{
	if (row == 0) {
		menu.open = false;
	}
	else if (menu.extra && row == 1) {
		menu.open = false;
		menu.extraChosen = true;
	}
	else if (row == PauseMenuOptionsRow(menu)) {
		menu.options = true;
		menu.select = 0;
	}
	else {
		SceneManager::Request("TitleScene");
	}
}

inline bool PauseMenuHandleInput(PauseMenu& menu)
{
	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		Audio::Get().Play(AudioPath::UiBack, 0.45f);
		if (menu.options) {
			PauseMenuCloseOptions(menu);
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
		if (MenuSettingsInput(menu.select)) {
			PauseMenuCloseOptions(menu);
		}
		return true;
	}

	const int kCount = PauseMenuOptionsRow(menu) + 2;
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		menu.select = (menu.select + kCount - 1) % kCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		menu.select = (menu.select + 1) % kCount;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
		PauseMenuConfirm(menu, menu.select);
	}
	return true;
}

inline void PauseMenuDraw(PauseMenu& menu)
{
	if (!menu.open) {
		return;
	}

	ImGui::GetBackgroundDrawList()->AddRectFilled(
		ImVec2(0.0f, 0.0f),
		ImVec2(static_cast<float>(Application::GetWidth()), static_cast<float>(Application::GetHeight())),
		UiColor::Ink(0.62f));

	MenuBeginCinematic(menu.options ? "##PauseOptions" : "##PauseMenu");
	const CinematicMenuLayout layout = MenuCinematicLayout();

	if (menu.options) {
		if (MenuDrawSettingsPage(menu.select, layout)) {
			PauseMenuCloseOptions(menu);
		}
	}
	else {
		MenuDrawHeading(Tr(Words::Pause), layout, UiColor::Washi());
		const char* rows[4]{};
		int count = 0;
		rows[count++] = Tr(Words::Resume);
		if (menu.extra) {
			rows[count++] = Tr(*menu.extra);
		}
		rows[count++] = Tr(Words::OptionsRow);
		rows[count++] = Tr(Words::BackToTitle);
		float rowY = layout.y + 108.0f;
		int chosen = -1;
		for (int i = 0; i < count; ++i) {
			if (MenuDrawCinematicRow(rows[i], i, &menu.select, 1.0f, layout, rowY)) {
				chosen = i;
			}
			rowY += layout.rowH;
		}
		if (chosen >= 0) {
			PauseMenuConfirm(menu, chosen);
		}
		MenuDrawFooter(Tr(Words::PauseKeys), layout);
	}
	ImGui::End();
}
