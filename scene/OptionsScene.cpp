#include "OptionsScene.h"
#include "FrontStage.h"
#include "MenuUi.h"
#include "../system/GameSettings.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/DebugUI.h"
#include "../system/Audio.h"
#include <cmath>
#include <dinput.h>

namespace {
	constexpr int kMenuCount = 2;

	void ConfirmMenu(int select)
	{
		if (select == 0) {
			GameSettings::Get().Reset();
			return;
		}
		SceneManager::Request("TitleScene");
	}
}

void OptionsScene::init()
{
	m_focus = 1;
	m_timeSec = 0.0f;
	InitFrontStage(m_camera, m_framing);
}

void OptionsScene::update(uint64_t deltatime)
{
	float dt = FrontDeltaSeconds(deltatime);
	m_timeSec += dt;
	UpdateFrontStage(m_camera, m_framing, m_timeSec, dt);

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		Audio::Get().Play(AudioPath::UiBack, 0.45f);
		SceneManager::Request("TitleScene");
		return;
	}
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		m_focus = (m_focus + kMenuCount - 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		m_focus = (m_focus + 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
		ConfirmMenu(m_focus);
	}
}

void OptionsScene::draw(uint64_t)
{
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##OptionsMenu");
	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	MenuDrawSpacedTitle("O P T I O N S", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 6.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}

	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop + 72.0f));
	ImGui::BeginChild("##OptionsBody", ImVec2(layout.width, 250.0f), ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground);
	ImGui::PushItemWidth(layout.width);
	MenuDrawSettings(GameSettings::Get());
	ImGui::PopItemWidth();
	ImGui::EndChild();

	float rowY = titleTop + 340.0f;
	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	const char* rows[] = { "RESET", "TITLE" };
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawCinematicRow(rows[i], i, &m_focus, pulse, layout, rowY)) {
			ConfirmMenu(i);
		}
		rowY += layout.rowH;
	}

	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 28.0f));
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, 1.0f), "W/S  Enter  Esc: Title");
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
}

void OptionsScene::dispose()
{
	m_camera.Dispose();
}
