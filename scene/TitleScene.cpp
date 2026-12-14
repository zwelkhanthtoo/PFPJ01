#include	"TitleScene.h"
#include	"FrontStage.h"
#include	"DojoPreload.h"
#include	"MenuUi.h"
#include	"TitleNinjaMesh.h"
#include	"TitleEffects.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/DebugUI.h"
#include	"../system/Audio.h"
#include	"../Application.h"
#include	<cmath>
#include	<dinput.h>
#include	<Windows.h>

namespace {
	const char* kMenu[] = {
		"START",
		"OPTIONS",
		"EXIT",
	};
	constexpr int kMenuCount = 3;
	constexpr float kSkipDelay = 0.35f;
	constexpr float kFadeDuration = 1.45f;
	constexpr float kSplashPull = 1.45f;
	constexpr float kSplashFovOpen = 9.0f;
	constexpr float kIntroDuration = 6.0f;   // Bezier camera fly-in at the start of every loop
	constexpr float kAttractIdle = 25.0f;    // no input for this long -> replay the title from the top

	bool g_menuReached = false;

	float SmoothStep(float t)
	{
		if (t < 0.0f) {
			return 0.0f;
		}
		if (t > 1.0f) {
			return 1.0f;
		}
		return t * t * (3.0f - 2.0f * t);
	}

	bool AnyPress() 
	{
		auto& input = CInputManager::GetInstance();
		for (int key = 1; key < 256; ++key) {
			if (input.IsKeyTriggered(key)) {
				return true;
			}
		}
		return input.IsMouseTriggered(CInputManager::MOUSE_LEFT);
	}

	float FadeWindow(float t, float start, float duration)
	{
		return SmoothStep((t - start) / duration);
	}

	void DrawCenteredSpaced(const char* text, float y, ImVec4 color, float letterSpace)
	{
		ImFont* font = ImGui::GetFont();
		float fontSize = ImGui::GetFontSize();
		float width = 0.0f;
		for (const char* p = text; *p; ++p) {
			char ch[2] = { *p, '\0' };
			width += font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, ch).x;
			width += (*p == ' ') ? letterSpace * 0.35f : letterSpace;
		}
		float sw = static_cast<float>(Application::GetWidth());
		float x = (sw - width) * 0.5f;
		ImDrawList* dl = ImGui::GetWindowDrawList();
		ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
		for (const char* p = text; *p; ++p) {
			char ch[2] = { *p, '\0' };
			ImVec2 sz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, ch);
			dl->AddText(font, fontSize, ImVec2(x, y), col, ch);
			x += sz.x + ((*p == ' ') ? letterSpace * 0.35f : letterSpace);
		}
	}

	void DrawSplash(float timeSec, float titleAlpha, float promptAlpha, float lift, float letterSpace)
	{
		if (titleAlpha <= 0.01f && promptAlpha <= 0.01f) {
			return;
		}
		float sw = static_cast<float>(Application::GetWidth());
		float sh = static_cast<float>(Application::GetHeight());
		ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
		ImGui::Begin("##TitleSplash", nullptr,
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoMove);

		if (ImFont* titleFont = DebugUI::GetTitleFont()) {
			ImGui::PushFont(titleFont);
		}
		float titleY = sh * 0.36f - lift;
		DrawCenteredSpaced(
			"S H I K A K U",
			titleY,
			ImVec4(0.96f, 0.96f, 0.94f, titleAlpha),
			letterSpace);
		if (DebugUI::GetTitleFont()) {
			ImGui::PopFont();
		}

		if (promptAlpha > 0.01f) {
			if (ImFont* menuFont = DebugUI::GetMenuFont()) {
				ImGui::PushFont(menuFont);
			}
			ImGui::SetCursorPosY(titleY + ImGui::GetFontSize() + 28.0f + lift * 0.35f);
			float pulse = 0.55f + 0.45f * (sinf(timeSec * 3.0f) * 0.5f + 0.5f);
			MenuDrawCentered("Click or press any key", ImVec4(0.78f, 0.76f, 0.70f, promptAlpha * pulse));
			if (DebugUI::GetMenuFont()) {
				ImGui::PopFont();
			}
		}

		ImGui::End();
	}

	void ConfirmMenu(int select)
	{
		switch (select) {
		case 0:
			RequestDojoTutorial();
			break;
		case 1:
			SceneManager::Request("OptionsScene");
			break;
		default:
			PostQuitMessage(0);
			break;
		}
	}

}

void TitleScene::init()
{
	m_select = 0;
	m_timeSec = 0.0f;
	m_fade = 0.0f;
	m_fading = false;
	m_splash = !g_menuReached;
	m_loadNinja = true;
	m_idleSec = 0.0f;
	InitFrontStage(m_camera, m_framing);
	TitleFx::Init();
	ResetTitleNinjaMenuSession();
	Audio::Get().PlayMusic(AudioPath::Title, 0.32f);
}

void TitleScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.04f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

	if (TitleNinjaHero().ready) {
		UpdateTitleNinjaMesh(dt);
	}
	TitleFx::Update(dt);

	float drift = sinf(m_timeSec * 0.07f) * m_framing.camDrift;
	float arrive = 1.0f;
	if (m_splash) {
		arrive = m_fading ? SmoothStep(m_fade) : 0.0f;
	}
	Vector3 menuPos(m_framing.camX + drift, m_framing.camY, m_framing.camZ);
	Vector3 lookat(
		m_framing.heroX + m_framing.lookatXOffset,
		m_framing.lookatY,
		m_framing.heroZ + m_framing.lookatZOffset);
	Vector3 pull = menuPos - lookat;
	pull.Normalize();
	// Splash shot, reached through a cubic Bezier fly-in that starts high above the courtyard.
	Vector3 splashPos = menuPos + pull * kSplashPull;
	float intro = SmoothStep(m_timeSec / kIntroDuration);
	Vector3 b0 = splashPos + Vector3(-4.0f, 3.4f, 4.5f);
	Vector3 b1 = splashPos + Vector3(-1.5f, 3.6f, 1.0f);
	Vector3 b2 = splashPos + Vector3(-1.8f, 0.3f, -1.4f);
	Vector3 flyPos = TitleFx::Bezier3(b0, b1, b2, splashPos, intro);
	m_camera.SetPosition(flyPos + (menuPos - flyPos) * arrive);
	m_camera.SetLookat(lookat);
	m_camera.SetFieldOfViewDegrees(m_framing.camFovDegrees + kSplashFovOpen * (1.0f - arrive));
	m_camera.Update();

	auto& input = CInputManager::GetInstance();

	// Attract loop: the title never stops on a still frame. With no input it replays from the top.
	{
		ImGuiIO& io = ImGui::GetIO();
		// Mouse movement only counts on the menu, where it moves the selection.
		bool moved = !m_splash && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f);
		bool active = AnyPress() || moved;
		m_idleSec = active ? 0.0f : m_idleSec + dt;
		if (m_idleSec >= kAttractIdle && !m_fading) {
			RestartAttract();
			return;
		}
	}
#ifdef _DEBUG
	if (input.IsKeyTriggered(DIK_F8)) {
		SceneManager::Request("TitleStageScene");
		return;
	}
	if (input.IsKeyTriggered(DIK_F9)) {
		SceneManager::Request("DevTitleScene");
		return;
	}
#endif
	if (m_splash) {
		if (m_fading) {
			m_fade += dt / kFadeDuration;
			if (m_fade >= 1.0f) {
				m_fade = 1.0f;
				m_fading = false;
				m_splash = false;
				g_menuReached = true;
			}
		}
		else if (m_timeSec >= kSkipDelay && AnyPress()) {
			m_fading = true;
			m_fade = 0.0f;
			Audio::Get().Play(AudioPath::UiOk, 0.45f);
		}
		return;
	}
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		PostQuitMessage(0);
		return;
	}
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		m_select = (m_select + kMenuCount - 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		m_select = (m_select + 1) % kMenuCount;
	}
	if (input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER)) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
		ConfirmMenu(m_select);
	}
}

void TitleScene::RestartAttract()
{
	m_timeSec = 0.0f;
	m_fade = 0.0f;
	m_fading = false;
	m_splash = true;
	m_select = 0;
	m_idleSec = 0.0f;
	g_menuReached = false;
}

void TitleScene::draw(uint64_t)
{
	DrawFrontStage(m_camera, m_framing);
	TitleFx::DrawOpaque();
	TitleFx::DrawTransparent();

	float titleIn = FadeWindow(m_timeSec, 0.05f, 0.70f);
	float promptIn = FadeWindow(m_timeSec, 0.40f, 0.45f);
	float titleOut = 1.0f;
	float promptOut = 1.0f;
	float menuT = m_splash ? 0.0f : 1.0f;
	if (m_fading) {
		titleOut = 1.0f - FadeWindow(m_fade, 0.04f, 0.40f);
		promptOut = 1.0f - FadeWindow(m_fade, 0.0f, 0.24f);
		menuT = m_fade;
	}
	float splashTitle = titleIn * titleOut;
	float splashPrompt = promptIn * promptOut;
	float lift = (1.0f - titleOut) * 42.0f;
	float splashSpace = 8.0f + (1.0f - titleOut) * 18.0f;
	if (m_splash) {
		DrawSplash(m_timeSec, splashTitle, splashPrompt, lift, splashSpace);
	}
	if (menuT <= 0.001f) {
		return;
	}

	float vignette = FadeWindow(menuT, 0.18f, 0.42f);
	float titleFade = FadeWindow(menuT, 0.28f, 0.34f);
	float lineFade = FadeWindow(menuT, 0.40f, 0.28f);
	float footFade = FadeWindow(menuT, 0.78f, 0.22f);
	MenuDrawLeftVignette(0.52f, 0.68f * vignette);
	MenuDrawRightGlow(0.35f, 0.24f * vignette);

	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
	ImGui::Begin("##TitleMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	const CinematicMenuLayout layout = MenuCinematicLayout();
	const float titleTop = layout.y + 8.0f;

	float slide = (1.0f - titleFade) * -36.0f;
	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x + slide, titleTop));
	MenuDrawSpacedTitle("S H I K A K U", ImVec4(0.96f, 0.96f, 0.94f, titleFade), 7.0f);
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x + (1.0f - lineFade) * -24.0f, titleTop + 72.0f));
	ImGui::TextColored(ImVec4(0.58f, 0.58f, 0.56f, lineFade), "Infiltrate the castle. Do not be seen.");

	float rowY = titleTop + 128.0f;
	float pulse = 0.72f + 0.28f * (sinf(m_timeSec * 4.0f) * 0.5f + 0.5f);
	for (int i = 0; i < kMenuCount; ++i) {
		float rowFade = FadeWindow(menuT, 0.46f + static_cast<float>(i) * 0.07f, 0.26f);
		CinematicMenuLayout rowLayout = layout;
		rowLayout.x += (1.0f - rowFade) * -32.0f;
		bool clicked = MenuDrawCinematicRow(kMenu[i], i, &m_select, pulse, rowLayout, rowY, rowFade);
		if (!m_fading && clicked) {
			ConfirmMenu(i);
		}
		rowY += layout.rowH;
	}

	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 48.0f));
	if (!TitleNinjaHero().ready && m_loadNinja) {
		ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, footFade), "%s", TitleNinjaLoadNote());
	}
	else if (TitleNinjaHero().ready && TitleNinjaLoadNote()[0] != '\0') {
#ifdef _DEBUG
		ImGui::TextColored(ImVec4(0.38f, 0.55f, 0.48f, 0.85f * footFade), "%s", TitleNinjaLoadNote());
#endif
	}
	else {
		ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.50f, 0.85f * footFade), "Loading ninja.fbx...");
	}

	ImGui::SetCursorScreenPos(ImVec2(layout.x, sh - 28.0f));
#ifdef _DEBUG
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, footFade), "W/S  Enter  Esc: Quit    F8: Hero editor    F9: Dev hub");
#else
	ImGui::TextColored(ImVec4(0.42f, 0.42f, 0.40f, footFade), "W/S  Enter  Esc: Quit");
#endif

	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void TitleScene::dispose()
{
	m_camera.Dispose();
}