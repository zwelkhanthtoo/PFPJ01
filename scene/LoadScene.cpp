#include "LoadScene.h"
#include "DojoPreload.h"
#include "FrontStage.h"
#include "MenuUi.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/DebugUI.h"
#include "../Application.h"
#include <cmath>
#include <dinput.h>

void LoadScene::init()
{
	m_timeSec = 0.0f;
	m_step = 0;
	m_shown = false;
	InitFrontStage(m_camera, m_framing);
}

void LoadScene::update(uint64_t deltatime)
{
	float dt = FrontDeltaSeconds(deltatime);
	m_timeSec += dt;
	UpdateFrontStage(m_camera, m_framing, m_timeSec, dt);

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		SceneManager::Request("TitleScene");
		return;
	}

	if (!m_shown) {
		return;
	}
	if (!DojoPreloadStep(m_step)) {
		SceneManager::Request("DojoScene");
		return;
	}
	++m_step;
}

void LoadScene::draw(uint64_t)
{
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##Load");
	const CinematicMenuLayout layout = MenuCinematicLayout();
	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	float pulse = 0.55f + 0.45f * (sinf(m_timeSec * 3.0f) * 0.5f + 0.5f);
	ImGui::SetCursorScreenPos(ImVec2(layout.x, layout.y + 8.0f));
	ImGui::TextColored(ImVec4(0.96f, 0.96f, 0.94f, pulse), "Loading");
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
	m_shown = true;
}

void LoadScene::dispose()
{
	m_camera.Dispose();
}
