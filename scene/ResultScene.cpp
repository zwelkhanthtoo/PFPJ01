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
	const Phrase* kMenu[] = {
		&Words::Retry,
		&Words::BackToTitle,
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
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImFont* body = UiBodyFont();
	ImFont* menu = UiMenuFont();

	const char* heading = Tr(result.cleared ? Words::Cleared : Words::Failed);
	MenuDrawHeading(heading, layout, result.cleared ? UiColor::Washi() : UiColor::Alarm());
	UiPrint(dl, body, 20.0f, ImVec2(layout.x, layout.y + 82.0f), UiColor::Ash(),
		result.reasonWords ? Tr(*result.reasonWords) : result.reason);

	// The grade lands like a seal.
	if (result.cleared) {
		const float t = std::clamp((m_timeSec - 0.45f) / 0.18f, 0.0f, 1.0f);
		if (t > 0.0f) {
			const float scale = 1.0f + 0.9f * (1.0f - t) * (1.0f - t);
			const float half = 46.0f * scale;
			const float headingW = UiMeasure(UiTitleFont(), UiTitleFont()->FontSize, heading).x;
			const ImVec2 c(layout.x + (std::max)(330.0f, headingW + 84.0f), layout.y + 52.0f);
			dl->AddRectFilled(ImVec2(c.x - half, c.y - half), ImVec2(c.x + half, c.y + half), UiColor::Vermilion(t), 7.0f);
			dl->AddRect(
				ImVec2(c.x - half + 6.0f, c.y - half + 6.0f),
				ImVec2(c.x + half - 6.0f, c.y + half - 6.0f),
				UiColor::Washi(0.85f * t), 4.0f, ImDrawFlags_None, 2.0f);
			const char grade[2] = { result.grade, '\0' };
			const float size = 64.0f * scale;
			const ImVec2 box = UiMeasure(UiTitleFont(), size, grade);
			UiPrint(dl, UiTitleFont(), size, ImVec2(c.x - box.x * 0.5f, c.y - box.y * 0.5f), UiColor::Washi(t), grade);
		}
	}

	float y = layout.y + 138.0f;
	const auto line = [&](const Phrase& label, const char* value) {
		UiPrint(dl, body, 20.0f, ImVec2(layout.x, y + 3.0f), UiColor::Ash(), Tr(label));
		UiPrint(dl, menu, menu->FontSize, ImVec2(layout.x + 150.0f, y), UiColor::Washi(), value);
		y += 38.0f;
	};
	char value[64];
	const int hundredths = static_cast<int>(result.timeSec * 100.0f);
	snprintf(value, sizeof(value), "%d:%02d.%02d", hundredths / 6000, (hundredths / 100) % 60, hundredths % 100);
	line(Words::Time, value);
	// What the grade is made of. Only the dojo counts these.
	if (result.cleared && result.returnScene && strcmp(result.returnScene, "DojoScene") == 0) {
		snprintf(value, sizeof(value), Tr(Words::Times), result.loudSteps);
		line(Words::Noises, value);
		snprintf(value, sizeof(value), Tr(Words::Times), result.scanCount);
		line(Words::Scans, value);
		if (result.parSec > 0.0f) {
			snprintf(value, sizeof(value), Tr(Words::Seconds), result.parSec);
			line(Words::ParTime, value);
		}
	}
	if (result.lookMiss >= 0.0f) {
		snprintf(value, sizeof(value), "%.1f", result.lookMiss);
		line(Words::LookMiss, value);
	}

	float rowY = y + 26.0f;
	for (int i = 0; i < kMenuCount; ++i) {
		if (MenuDrawCinematicRow(Tr(*kMenu[i]), i, &m_select, 1.0f, layout, rowY)) {
			ConfirmMenu(i);
		}
		rowY += layout.rowH;
	}

	MenuDrawFooter(Tr(Words::ResultKeys), layout);
	ImGui::End();
}

void ResultScene::dispose()
{
	m_camera.Dispose();
}
