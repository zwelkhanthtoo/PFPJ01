#include	"ResultScene.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/RunResult.h"
#include	"../system/DebugUI.h"
#include	"../Application.h"
#include	<cmath>
#include	<dinput.h>
#include	<stdio.h>

namespace {
	const char* kMenu[] = {
		"Retry",
		"Title",
	};
	constexpr int kMenuCount = 2;

	void ConfirmMenu(int select)
	{
		if (select == 0) {
			SceneManager::Request("DojoScene");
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
	BoxDrawerInit();
	m_camera.SetPosition(Vector3(4.0f, 8.5f, -30.0f));
	m_camera.SetLookat(Vector3(4.0f, 2.0f, 1.0f));
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void ResultScene::update(uint64_t deltatime) 
{
	const RunResult& result = RunResultData::Get();
	if (result.cleared) {
		Renderer::SetClearColor(0.08f, 0.07f, 0.04f);
	}
	else {
		Renderer::SetClearColor(0.12f, 0.03f, 0.03f);
	}

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

	m_camera.Update();

	auto& input = CInputManager::GetInstance();

	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		m_select = (m_select + kMenuCount - 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		m_select = (m_select + 1) % kMenuCount;
	}

	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		SceneManager::Request("TitleScene");
		return;
	}

	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		ConfirmMenu(m_select);
	}
}

void ResultScene::draw(uint64_t deltatime) 
{
	const RunResult& result = RunResultData::Get();
	ApplyResultLight(result.cleared);

	m_camera.Draw();
	DrawNightHall();

	const float panelW = 640.0f;
	const float panelH = 400.0f;
	float panelX = (static_cast<float>(Application::GetWidth()) - panelW) * 0.5f;
	float panelY = static_cast<float>(Application::GetHeight()) * 0.40f;

	ImGui::SetNextWindowPos(ImVec2(panelX, panelY), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(panelW, panelH), ImGuiCond_Always);
	ImGui::Begin("##ResultMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	if (result.cleared) {
		MenuDrawCentered("CLEAR", ImVec4(0.40f, 1.00f, 0.50f, 1.0f));
	}
	else if (result.reason && result.reason[0] == 'S') {
		MenuDrawCentered("SPOTTED", ImVec4(1.00f, 0.35f, 0.30f, 1.0f));
	}
	else {
		MenuDrawCentered("FAILED", ImVec4(1.00f, 0.35f, 0.30f, 1.0f));
	}
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}

	char timeLine[64];
	sprintf_s(timeLine, "Time : %.2f sec", result.timeSec);
	MenuDrawCentered(timeLine, ImVec4(0.80f, 0.78f, 0.70f, 1.0f));
	char reasonLine[96];
	sprintf_s(reasonLine, "Reason : %s", result.reason ? result.reason : "-");
	MenuDrawCentered(reasonLine, ImVec4(0.80f, 0.78f, 0.70f, 1.0f));
	ImGui::Dummy(ImVec2(0.0f, 16.0f));

	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);

	MenuPushButtonStyle();
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawButton(kMenu[i], i, &m_select, pulse)) {
			ConfirmMenu(i);
		}
	}
	MenuPopButtonStyle();

	MenuDrawCentered("W/S or UP/DOWN    Enter    Click    Esc: Title", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void ResultScene::dispose() 
{
	m_camera.Dispose();
}
