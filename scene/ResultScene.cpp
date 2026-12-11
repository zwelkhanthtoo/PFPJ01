#include	"ResultScene.h"
#include	"FrontStage.h"
#include	"DojoPreload.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/RunResult.h"
#include	"../system/DebugUI.h"
#include	"../system/Audio.h"
#include	"../Application.h"
#include	<cmath>
#include	<cstring>
#include	<dinput.h>
#include	<stdio.h>

namespace {
	const char* kMenu[] = {
		"RETRY",
		"TITLE",
	};
	constexpr int kMenuCount = 2;

	void ConfirmMenu(int select)
	{
		if (select == 0) {
			const char* scene = RunResultData::Get().returnScene;
			if (!scene || !scene[0] || strcmp(scene, "DojoScene") == 0) {
				RequestDojo();
			}
			else {
				SceneManager::Request(scene);
			}
		}
		else {
			SceneManager::Request("TitleScene");
		}
	}
}

void ResultScene::init()
{
	m_select = 0;
	m_timeSec = 0.0f;
	InitFrontStage(m_camera, m_framing);
	Audio::Get().StopMusic();
	const RunResult& result = RunResultData::Get();
	if (result.cleared && result.grade != 'B') {
		Audio::Get().Play(AudioPath::Koto, 0.7f);
	}
	else {
		Audio::Get().Play(AudioPath::Hyoshigi, 0.75f);
	}
}

void ResultScene::update(uint64_t deltatime)
{
	float dt = FrontDeltaSeconds(deltatime);
	m_timeSec += dt;
	UpdateFrontStage(m_camera, m_framing, m_timeSec, dt);

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		m_select = (m_select + kMenuCount - 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		m_select = (m_select + 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		Audio::Get().Play(AudioPath::UiBack, 0.45f);
		SceneManager::Request("TitleScene");
		return;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
		ConfirmMenu(m_select);
	}
}

void ResultScene::draw(uint64_t)
{
	const RunResult& result = RunResultData::Get();
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##ResultMenu");
	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	const char* heading = "F A I L E D";
	ImVec4 headingCol(1.00f, 0.45f, 0.38f, 1.0f);
	if (result.cleared) {
		heading = "C L E A R";
		headingCol = ImVec4(0.55f, 0.92f, 0.62f, 1.0f);
	}
	else if (result.reason && (result.reason[0] == 'S' || strcmp(result.reason, reinterpret_cast<const char*>(u8"見つかった")) == 0)) {
		heading = "S P O T T E D";
	}

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	MenuDrawSpacedTitle(heading, headingCol, 6.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}

	float y = titleTop + 78.0f;
	char timeLine[64];
	sprintf_s(timeLine, "Time  %.2f sec", result.timeSec);
	ImGui::SetCursorScreenPos(ImVec2(layout.x, y));
	ImGui::TextColored(ImVec4(0.78f, 0.78f, 0.76f, 0.92f), "%s", timeLine);
	y += 32.0f;

	if (result.cleared) {
		char gradeLine[64];
		sprintf_s(gradeLine, "Grade  %c", result.grade);
		ImVec4 gradeCol(0.55f, 0.75f, 1.0f, 1.0f);
		if (result.grade == 'S') {
			gradeCol = ImVec4(0.95f, 0.86f, 0.55f, 1.0f);
		}
		else if (result.grade == 'A') {
			gradeCol = ImVec4(0.55f, 0.92f, 0.62f, 1.0f);
		}
		ImGui::SetCursorScreenPos(ImVec2(layout.x, y));
		ImGui::TextColored(gradeCol, "%s", gradeLine);
		y += 32.0f;
	}

	char reasonLine[96];
	sprintf_s(reasonLine, "Reason  %s", result.reason ? result.reason : "-");
	ImGui::SetCursorScreenPos(ImVec2(layout.x, y));
	ImGui::TextColored(ImVec4(0.78f, 0.78f, 0.76f, 0.92f), "%s", reasonLine);
	y += 32.0f;

	if (result.lookMiss >= 0.0f) {
		char missLine[64];
		sprintf_s(missLine, "Look miss  %.1f", result.lookMiss);
		ImGui::SetCursorScreenPos(ImVec2(layout.x, y));
		ImGui::TextColored(ImVec4(0.62f, 0.74f, 0.90f, 1.0f), "%s", missLine);
		y += 32.0f;
	}

	float rowY = y + 18.0f;
	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawCinematicRow(kMenu[i], i, &m_select, pulse, layout, rowY)) {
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

void ResultScene::dispose()
{
	m_camera.Dispose();
}
