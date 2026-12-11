#include	"DevTitleScene.h"
#include	"FrontStage.h"
#include	"DojoPreload.h"
#include	"LaneDemo.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/DebugUI.h"
#include	"../Application.h"
#include	<cmath>
#include	<dinput.h>
#include	<Windows.h>

namespace {
	const char* kMenu[] = {
		"SHIP MENU",
		"START",
		"PATROL",
		"SHADOWS",
		"DEAF LANE",
		"DEMOS",
		"WORLD SCAN",
		"BACKROOMS",
		"BLOOM",
		"OPTIONS",
		"EXIT",
	};
	constexpr int kMenuCount = 11;

	void ConfirmMenu(int select)
	{
		switch (select) {
		case 0:
			SceneManager::Request("TitleScene");
			break;
		case 1:
			RequestDojoTutorial();
			break;
		case 2:
			RequestDojoPatrol();
			break;
		case 3:
			SceneManager::Request("ShadowScene");
			break;
		case 4:
			LaneDemoSelect::Set(LaneDemo::None);
			SceneManager::Request("LaneScene");
			break;
		case 5:
			SceneManager::Request("DemoSelectScene");
			break;
		case 6:
			SceneManager::Request("WorldScanScene");
			break;
		case 7:
			SceneManager::Request("BackroomsScene");
			break;
		case 8:
			SceneManager::Request("SceneBloom");
			break;
		case 9:
			SceneManager::Request("OptionsScene");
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
	m_timeSec = 0.0f;
	InitFrontStage(m_camera, m_framing);
}

void DevTitleScene::update(uint64_t deltatime)
{
	float dt = FrontDeltaSeconds(deltatime);
	m_timeSec += dt;
	UpdateFrontStage(m_camera, m_framing, m_timeSec, dt);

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
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##DevTitleMenu");
	CinematicMenuLayout layout = MenuCinematicLayout();
	layout.y = static_cast<float>(Application::GetHeight()) * 0.08f;
	layout.rowH = 32.0f;
	const float titleTop = layout.y;

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
	MenuDrawSpacedTitle("D E V", ImVec4(0.96f, 0.96f, 0.94f, 1.0f), 7.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop + 64.0f));
	ImGui::TextColored(ImVec4(0.58f, 0.58f, 0.56f, 1.0f), "Prototype and test scenes");

	float rowY = titleTop + 104.0f;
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

void DevTitleScene::dispose()
{
	m_camera.Dispose();
}
