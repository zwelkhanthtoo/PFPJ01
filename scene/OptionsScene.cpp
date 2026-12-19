#include "OptionsScene.h"
#include "FrontStage.h"
#include "MenuUi.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/Audio.h"
#include <dinput.h>

void OptionsScene::init()
{
	m_focus = 0;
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
	if (MenuSettingsInput(m_focus)) {
		SceneManager::Request("TitleScene");
	}
}

void OptionsScene::draw(uint64_t)
{
	DrawFrontStage(m_camera, m_framing);

	MenuBeginCinematic("##OptionsMenu");
	if (MenuDrawSettingsPage(m_focus, MenuCinematicLayout())) {
		SceneManager::Request("TitleScene");
	}
	ImGui::End();
}

void OptionsScene::dispose()
{
	m_camera.Dispose();
}
