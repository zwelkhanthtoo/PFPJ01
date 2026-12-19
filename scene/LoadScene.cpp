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
	MenuDrawHeading(Tr(Words::NowLoading), layout, UiColor::Washi());

	// One brush stroke, drawn further with every file loaded.
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImVec2 from(layout.x, layout.y + 96.0f);
	const float done = static_cast<float>(m_step) / static_cast<float>(kDojoPreloadSteps);
	dl->AddLine(
		ImVec2(from.x, from.y + 6.0f), ImVec2(from.x + layout.width, from.y + 6.0f),
		UiColor::Washi(0.18f), 2.0f);
	UiBrush(dl, from, layout.width, 12.0f, UiColor::Vermilion(), (std::min)(1.0f, done));

	MenuDrawFooter(Tr(Words::LoadKeys), layout);
	ImGui::End();
	m_shown = true;
}

void LoadScene::dispose()
{
	m_camera.Dispose();
}
