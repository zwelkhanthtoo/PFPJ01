#include "DemoSelectScene.h"
#include "FrontStage.h"
#include "LaneDemo.h"
#include "MenuUi.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/DebugUI.h"
#include "../Application.h"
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
	InitFrontStage(m_camera, m_framing);
}

void DemoSelectScene::update(uint64_t deltatime)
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
		ConfirmMenu(kMenuCount - 1);
		return;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		ConfirmMenu(m_select);
	}
}

void DemoSelectScene::draw(uint64_t)
{
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##DemoMenu");
	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	MenuDrawSpacedTitle("D E M O S", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 7.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop + 72.0f));
	ImGui::TextColored(ImVec4(0.58f, 0.58f, 0.56f, 1.0f), "One rule each. The door is the gold frame.");

	float rowY = titleTop + 118.0f;
	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	for (int i = 0; i < kDemoCount; ++i) {
		if (MenuDrawCinematicRow(LaneDemoSelect::Name(kDemo[i]), i, &m_select, pulse, layout, rowY)) {
			ConfirmMenu(i);
		}
		rowY += layout.rowH;
	}
	if (MenuDrawCinematicRow("TITLE", kDemoCount, &m_select, pulse, layout, rowY)) {
		ConfirmMenu(kDemoCount);
	}

	const char* hint = (m_select >= 0 && m_select < kDemoCount)
		? LaneDemoSelect::Hint(kDemo[m_select])
		: "Return to the title.";
	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 52.0f));
	ImGui::TextColored(ImVec4(0.62f, 0.74f, 0.90f, 1.0f), "%s", hint);
	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 28.0f));
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, 1.0f), "W/S  Enter  Esc: Title");
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
}

void DemoSelectScene::dispose()
{
	m_camera.Dispose();
}
