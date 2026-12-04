#include	"StartupScene.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/DebugUI.h"
#include	<cmath>
#include	<dinput.h>

namespace {
	constexpr float kSkipDelay = 0.35f;

	float FadeIn(float time, float start, float duration)
	{
		float t = (time - start) / duration;
		if (t < 0.0f) {
			return 0.0f;
		}
		if (t > 1.0f) {
			return 1.0f;
		}
		return t * t * (3.0f - 2.0f * t);
	}

	bool AnyKeyTriggered()
	{
		auto& input = CInputManager::GetInstance();
		for (int key = 1; key < 256; ++key) {
			if (input.IsKeyTriggered(key)) {
				return true;
			}
		}
		return input.IsMouseTriggered(CInputManager::MOUSE_LEFT);
	}
}

void StartupScene::init()
{
	m_timeSec = 0.0f;
	BoxDrawerInit();
	m_camera.SetPosition(Vector3(0.0f, 8.5f, -34.0f));
	m_camera.SetLookat(Vector3(0.0f, 2.2f, 1.0f));
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void StartupScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.035f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;
	NightHallClock() = m_timeSec;

	float drift = sinf(m_timeSec * 0.12f) * 5.0f;
	m_camera.SetPosition(Vector3(drift, 8.5f, -34.0f));
	m_camera.SetLookat(Vector3(drift * 0.25f, 2.2f, 1.0f));
	m_camera.Update();

	if (m_timeSec >= kSkipDelay && AnyKeyTriggered()) {
		SceneManager::Request("TitleScene");
	}
}

void StartupScene::draw(uint64_t)
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();
	DrawNightHallTitle();

	const MenuPanel panel = MenuFitPanel(640.0f, 280.0f, 0.46f);
	MenuSetPanel(panel);
	ImGui::Begin("##Startup", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoMove);

	float titleAlpha = FadeIn(m_timeSec, 0.15f, 0.9f);
	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("SHIKAKU", ImVec4(0.95f, 0.82f, 0.38f, titleAlpha));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	ImGui::Dummy(ImVec2(0.0f, 16.0f));
	float promptAlpha = FadeIn(m_timeSec, 1.1f, 0.6f);
	float pulse = 0.55f + 0.45f * (sinf(m_timeSec * 3.0f) * 0.5f + 0.5f);
	MenuDrawCentered("Press any key", ImVec4(0.78f, 0.74f, 0.62f, promptAlpha * pulse));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void StartupScene::dispose()
{
	m_camera.Dispose();
}
