#pragma once
#include "../system/imgui/imgui.h"
#include "../system/GameSettings.h"
#include "../system/Words.h"
#include "../system/Audio.h"
#include "../system/DebugUI.h"
#include "../system/Inputmanager.h"
#include "../Application.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <dinput.h>

struct MenuPanel
{
	float x = 0.0f;
	float y = 0.0f;
	float w = 0.0f;
	float h = 0.0f;
};

inline MenuPanel MenuFitPanel(float preferW, float preferH, float yAlign = 0.5f)
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	const float margin = 20.0f;
	MenuPanel p;
	p.w = (std::min)(preferW, sw - margin * 2.0f);
	p.h = (std::min)(preferH, sh - margin * 2.0f);
	p.x = (sw - p.w) * 0.5f;
	p.y = (sh - p.h) * yAlign;
	if (p.y < margin) {
		p.y = margin;
	}
	if (p.y + p.h > sh - margin) {
		p.y = sh - margin - p.h;
	}
	return p;
}

inline void MenuSetPanel(const MenuPanel& p)
{
	ImGui::SetNextWindowPos(ImVec2(p.x, p.y), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(p.w, p.h), ImGuiCond_Always);
}

inline void MenuDrawCentered(const char* text, ImVec4 color)
{
	const float wrap = (std::max)(32.0f, ImGui::GetWindowWidth() - 16.0f);
	ImGui::PushTextWrapPos(ImGui::GetCursorStartPos().x + wrap);
	float tw = ImGui::CalcTextSize(text, nullptr, false, wrap).x;
	ImGui::SetCursorPosX((ImGui::GetWindowWidth() - tw) * 0.5f);
	ImGui::TextColored(color, "%s", text);
	ImGui::PopTextWrapPos();
}

inline void MenuPushButtonStyle()
{
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f, 8.0f));
}

inline void MenuPopButtonStyle()
{
	ImGui::PopStyleVar(2);
}

inline bool MenuDrawButton(const char* label, int index, int* select, float pulse, float btnW = 240.0f, float btnH = 42.0f, bool center = true)
{
	bool selected = (select && *select == index);
	if (selected) {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.32f, 0.08f, 0.70f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.55f, 0.42f, 0.10f, 0.85f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.70f, 0.52f, 0.12f, 0.95f));
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.88f * pulse, 0.22f, 1.0f));
	}
	else {
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.08f, 0.08f, 0.10f, 0.35f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.20f, 0.14f, 0.70f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.32f, 0.26f, 0.10f, 0.85f));
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.72f, 0.70f, 0.64f, 1.0f));
	}

	if (center) {
		const float maxW = (std::max)(80.0f, ImGui::GetWindowWidth() - 32.0f);
		btnW = (std::min)(btnW, maxW);
		ImGui::SetCursorPosX((ImGui::GetWindowWidth() - btnW) * 0.5f);
	}
	bool clicked = ImGui::Button(label, ImVec2(btnW, btnH));
	if (select && ImGui::IsItemHovered()) {
		ImGuiIO& io = ImGui::GetIO();
		if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f) {
			*select = index;
		}
	}
	ImGui::PopStyleColor(4);
	ImGui::Dummy(ImVec2(0.0f, 6.0f));
	return clicked;
}

inline const char* UiText(const char8_t* text)
{
	return reinterpret_cast<const char*>(text);
}

// One palette for every screen. Vermilion is the banner on the title. It means
// "selected" in a menu and "danger" in play. Amber is lamp light, moon is the dark.
namespace UiColor
{
	inline ImU32 Make(int r, int g, int b, float a)
	{
		return IM_COL32(r, g, b, static_cast<int>(255.0f * std::clamp(a, 0.0f, 1.0f)));
	}
	inline ImU32 Ink(float a = 1.0f) { return Make(6, 8, 16, a); }
	inline ImU32 Washi(float a = 1.0f) { return Make(240, 234, 218, a); }
	inline ImU32 Ash(float a = 1.0f) { return Make(170, 168, 162, a); }
	inline ImU32 Vermilion(float a = 1.0f) { return Make(190, 40, 30, a); }
	inline ImU32 Alarm(float a = 1.0f) { return Make(255, 120, 92, a); }
	inline ImU32 Amber(float a = 1.0f) { return Make(244, 184, 88, a); }
	inline ImU32 Moon(float a = 1.0f) { return Make(140, 168, 232, a); }
	inline ImU32 Scan(float a = 1.0f) { return Make(96, 232, 250, a); }
}

// Fills the space between two edges, with a 1 px soft border so it does not alias.
// a[i] and b[i] face each other. col[i] is the color along the strip.
inline void UiFillStrip(ImDrawList* dl, const ImVec2* a, const ImVec2* b, const ImU32* col, int count)
{
	if (count < 2) {
		return;
	}
	const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
	const int bands = 3;
	dl->PrimReserve((count - 1) * bands * 6, count * 4);
	const unsigned int base = dl->_VtxCurrentIdx;
	for (int i = 0; i < count; ++i) {
		float dx = b[i].x - a[i].x;
		float dy = b[i].y - a[i].y;
		float len = sqrtf(dx * dx + dy * dy);
		if (len > 0.001f) {
			dx /= len;
			dy /= len;
		}
		const ImU32 clear = col[i] & ~IM_COL32_A_MASK;
		dl->PrimWriteVtx(ImVec2(a[i].x - dx, a[i].y - dy), uv, clear);
		dl->PrimWriteVtx(a[i], uv, col[i]);
		dl->PrimWriteVtx(b[i], uv, col[i]);
		dl->PrimWriteVtx(ImVec2(b[i].x + dx, b[i].y + dy), uv, clear);
	}
	for (int i = 0; i + 1 < count; ++i) {
		for (int k = 0; k < bands; ++k) {
			const unsigned int p = base + i * 4 + k;
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p));
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p + 1));
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p + 5));
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p));
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p + 5));
			dl->PrimWriteIdx(static_cast<ImDrawIdx>(p + 4));
		}
	}
}

// One stroke of a loaded brush: heavy on the left, dry and split on the right.
// reveal 0..1 is how far the stroke has been drawn.
inline void UiBrush(ImDrawList* dl, ImVec2 from, float length, float height, ImU32 color, float reveal = 1.0f)
{
	if (reveal <= 0.01f || length <= 1.0f) {
		return;
	}
	constexpr int kCols = 40;
	struct Bristle {
		float top;
		float bottom;
		float reach;
	};
	const Bristle bristles[] = {
		{ 0.00f, 1.00f, 0.80f },
		{ 0.10f, 0.26f, 0.93f },
		{ 0.38f, 0.62f, 1.00f },
		{ 0.74f, 0.86f, 0.89f },
	};
	const float alpha = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFF);
	ImVec2 a[kCols];
	ImVec2 b[kCols];
	ImU32 col[kCols];
	for (const Bristle& br : bristles) {
		const float reach = length * br.reach * reveal;
		for (int i = 0; i < kCols; ++i) {
			const float t = static_cast<float>(i) / (kCols - 1);
			const float x = from.x + reach * t;
			const float wave = sinf(t * 23.0f + br.top * 9.0f) * 0.8f + sinf(t * 51.0f) * 0.5f;
			const float mouth = 1.0f - powf(1.0f - (std::min)(1.0f, t * 14.0f), 2.0f);
			const float mid = (br.top + br.bottom) * 0.5f;
			const float half = (br.bottom - br.top) * 0.5f * (0.45f + 0.55f * mouth) * (1.0f - 0.35f * t * t);
			a[i] = ImVec2(x, from.y + height * (mid - half) + wave);
			b[i] = ImVec2(x, from.y + height * (mid + half) + wave * 0.6f);
			const float fade = 1.0f - powf(t, 3.0f);
			col[i] = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * fade) << IM_COL32_A_SHIFT);
		}
		UiFillStrip(dl, a, b, col, kCols);
	}
}

inline ImFont* UiBodyFont()
{
	return ImGui::GetIO().Fonts->Fonts[0];
}

inline ImFont* UiMenuFont()
{
	return DebugUI::GetMenuFont() ? DebugUI::GetMenuFont() : UiBodyFont();
}

inline ImFont* UiTitleFont()
{
	return DebugUI::GetTitleFont() ? DebugUI::GetTitleFont() : UiBodyFont();
}

inline ImFont* UiHeroFont()
{
	return DebugUI::GetHeroFont() ? DebugUI::GetHeroFont() : UiTitleFont();
}

inline ImFont* UiHintFont()
{
	return DebugUI::GetHintFont() ? DebugUI::GetHintFont() : UiBodyFont();
}

inline ImVec2 UiMeasure(ImFont* font, float size, const char* text)
{
	return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
}

inline void UiPrint(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 color, const char* text)
{
	dl->AddText(font, size, ImVec2(roundf(pos.x), roundf(pos.y)), color, text);
}

// Text with key names in it. A name in square brackets, like [Shift], is drawn as a key cap.
// solidKey fills the cap with the text color, for keys the player must notice.
// With dl == nullptr it only measures. Returns the width.
inline float UiKeyText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 color, const char* text, bool solidKey = false)
{
	const float padX = size * 0.34f;
	const float alpha = static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
	float x = pos.x;
	const char* p = text;
	while (*p) {
		const bool key = *p == '[';
		if (key) {
			++p;
		}
		const char* end = p;
		while (*end && *end != (key ? ']' : '[')) {
			++end;
		}
		const float w = font->CalcTextSizeA(size, FLT_MAX, 0.0f, p, end).x;
		if (key) {
			if (dl) {
				const ImVec2 lo(roundf(x), roundf(pos.y - 1.0f));
				const ImVec2 hi(roundf(x + w + padX * 2.0f), roundf(pos.y + size + 3.0f));
				const ImU32 edge = (color & ~IM_COL32_A_MASK)
					| (static_cast<ImU32>(150.0f * alpha) << IM_COL32_A_SHIFT);
				dl->AddRectFilled(lo, hi, solidKey ? color : UiColor::Ink(0.55f * alpha), 3.0f);
				dl->AddRect(lo, hi, edge, 3.0f);
				dl->AddText(font, size, ImVec2(roundf(x + padX), roundf(pos.y)),
					solidKey ? UiColor::Ink(alpha) : color, p, end);
			}
			x += w + padX * 2.0f;
		}
		else {
			if (dl) {
				dl->AddText(font, size, ImVec2(roundf(x), roundf(pos.y)), color, p, end);
			}
			x += w;
		}
		p = (key && *end) ? end + 1 : end;
	}
	return x - pos.x;
}

struct CinematicMenuLayout
{
	float x = 0.0f;
	float y = 0.0f;
	float width = 380.0f;
	float rowH = 38.0f;
};

inline CinematicMenuLayout MenuCinematicLayout()
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	CinematicMenuLayout layout;
	layout.x = sw * 0.07f;
	layout.y = sh * 0.14f;
	layout.width = (std::min)(440.0f, sw * 0.36f);
	layout.rowH = 44.0f;
	return layout;
}

// The shades sit behind the menu windows. On the foreground list they covered the text.
inline void MenuDrawRightGlow(float widthFrac = 0.42f, float alpha = 0.22f)
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImDrawList* dl = ImGui::GetBackgroundDrawList();
	ImU32 cool = IM_COL32(90, 110, 160, static_cast<int>(255.0f * alpha));
	ImU32 clear = IM_COL32(90, 110, 160, 0);
	float x0 = sw * (1.0f - widthFrac);
	dl->AddRectFilledMultiColor(ImVec2(x0, 0.0f), ImVec2(sw, sh), clear, cool, cool, clear);
}

inline void MenuDrawLeftVignette(float widthFrac = 0.48f, float alpha = 0.62f)
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImDrawList* dl = ImGui::GetBackgroundDrawList();
	ImU32 dark = IM_COL32(4, 6, 14, static_cast<int>(255.0f * alpha));
	ImU32 clear = IM_COL32(4, 6, 14, 0);
	float w = sw * widthFrac;
	dl->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(w, sh), dark, clear, clear, dark);
}

inline void MenuBeginCinematic(const char* id)
{
	MenuDrawLeftVignette(0.60f, 0.80f);
	MenuDrawRightGlow(0.35f, 0.16f);
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
	ImGui::Begin(id, nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);
}

// Title font glyphs are baked from a fixed list in DebugUI.cpp. Add new heading kanji there.
inline void MenuDrawHeading(const char* text, const CinematicMenuLayout& layout, ImU32 color)
{
	ImFont* font = UiTitleFont();
	UiPrint(ImGui::GetWindowDrawList(), font, font->FontSize, ImVec2(layout.x, layout.y), color, text);
}

inline void MenuDrawFooter(const char* text, const CinematicMenuLayout& layout, float fade = 1.0f)
{
	float sh = static_cast<float>(Application::GetHeight());
	UiKeyText(
		ImGui::GetWindowDrawList(), UiBodyFont(), 18.0f,
		ImVec2(layout.x, sh - 44.0f), UiColor::Ash(0.9f * fade), text);
}

// How far the stroke on the selected row is drawn. Also plays the move sound once per change.
inline float MenuFocusReveal(const int* select)
{
	static const int* menu = nullptr;
	static int index = -1;
	static int lastFrame = -10;
	static double start = 0.0;
	const int frame = ImGui::GetFrameCount();
	const bool fresh = menu != select || frame - lastFrame > 2;
	if (fresh || index != *select) {
		if (!fresh) {
			Audio::Get().Play(AudioPath::UiMove, 0.4f);
		}
		menu = select;
		index = *select;
		start = ImGui::GetTime();
	}
	lastFrame = frame;
	const float left = 1.0f - std::clamp(static_cast<float>(ImGui::GetTime() - start) / 0.22f, 0.0f, 1.0f);
	return 1.0f - left * left * left;
}

inline void MenuHoverSelect(int index, int* select)
{
	if (select && ImGui::IsItemHovered()) {
		ImGuiIO& io = ImGui::GetIO();
		if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f) {
			*select = index;
		}
	}
}

// Brush and label of one row. Returns the text color, for a value on the same row.
inline ImU32 MenuDrawRowFace(const char* label, int index, const int* select, const CinematicMenuLayout& layout, float rowY, float fade)
{
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const bool selected = select && *select == index;
	const float h = layout.rowH - 6.0f;
	if (selected) {
		UiBrush(
			dl, ImVec2(layout.x - 14.0f, rowY), layout.width + 28.0f, h,
			UiColor::Vermilion(0.95f * fade), MenuFocusReveal(select));
	}
	ImFont* font = UiMenuFont();
	const float size = font->FontSize;
	const ImU32 col = selected ? UiColor::Washi(fade) : UiColor::Ash(0.95f * fade);
	UiPrint(dl, font, size, ImVec2(layout.x + (selected ? 8.0f : 0.0f), rowY + (h - size) * 0.5f), col, label);
	return col;
}

inline bool MenuDrawCinematicRow(
	const char* label,
	int index,
	int* select,
	float /*pulse*/,
	const CinematicMenuLayout& layout,
	float rowY,
	float fade = 1.0f)
{
	if (fade <= 0.01f) {
		return false;
	}
	ImGui::SetCursorScreenPos(ImVec2(layout.x, rowY));
	bool clicked = ImGui::InvisibleButton(label, ImVec2(layout.width, layout.rowH - 4.0f));
	MenuHoverSelect(index, select);
	MenuDrawRowFace(label, index, select, layout, rowY, fade);
	if (clicked) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
	}
	return clicked;
}

inline void MenuDrawSpacedTitle(const char* text, ImVec4 color, float letterSpace = 6.0f)
{
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 pos = ImGui::GetCursorScreenPos();
	ImFont* font = ImGui::GetFont();
	float fontSize = ImGui::GetFontSize();
	float x = pos.x;
	const char* p = text;
	while (*p) {
		char ch[2] = { *p, '\0' };
		ImVec2 sz = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, ch);
		dl->AddText(font, fontSize, ImVec2(x, pos.y), ImGui::ColorConvertFloat4ToU32(color), ch);
		x += sz.x + ((*p == ' ') ? letterSpace * 0.35f : letterSpace);
		++p;
	}
	ImGui::Dummy(ImVec2(x - pos.x, fontSize + 4.0f));
}

// ---------------------------------------------------------------------------
// Settings page, shared by the title options and the pause menu.
// Up/down picks a row, left/right changes it. The mouse works on every row.
// ---------------------------------------------------------------------------

struct MenuSetting
{
	const Phrase* label;
	bool GameSettings::* flag;
	float GameSettings::* value;
	float lo;
	float hi;
	float step;
	const Phrase* format;            // a value, or what a flag reads when on
	const Phrase* offText = nullptr;
};

// Each language is named in itself.
inline constexpr Phrase kEnglishName{ u8"English", "English" };
inline constexpr Phrase kJapaneseName{ u8"日本語", "" };

inline constexpr MenuSetting kMenuSettings[] = {
	{ &Words::Language, &GameSettings::english, nullptr, 0.0f, 0.0f, 0.0f, &kEnglishName, &kJapaneseName },
	{ &Words::Hints, &GameSettings::showHints, nullptr, 0.0f, 0.0f, 0.0f, &Words::On, &Words::Off },
	{ &Words::VSync, &GameSettings::vsync, nullptr, 0.0f, 0.0f, 0.0f, &Words::On, &Words::Off },
	{ &Words::ScanCooldown, nullptr, &GameSettings::scanCooldown, 4.0f, 20.0f, 0.5f, &Words::Seconds },
	{ &Words::ScanRange, nullptr, &GameSettings::scanMaxRadius, 10.0f, 40.0f, 1.0f, &Words::WholeNumber },
#ifdef DEV_SCENES
	// Only the dev scenes have a mouse camera.
	{ &Words::CameraSpeed, nullptr, &GameSettings::mouseSensitivity, 0.25f, 2.5f, 0.05f, &Words::TwoDecimals },
	{ &Words::CameraInvert, &GameSettings::invertMouseY, nullptr, 0.0f, 0.0f, 0.0f, &Words::On, &Words::Off },
#endif
};
inline constexpr int kMenuSettingCount = static_cast<int>(sizeof(kMenuSettings) / sizeof(kMenuSettings[0]));
inline constexpr int kMenuSettingReset = kMenuSettingCount;
inline constexpr int kMenuSettingBack = kMenuSettingCount + 1;
inline constexpr int kMenuSettingRows = kMenuSettingCount + 2;

inline void MenuSettingSet(const MenuSetting& item, float value)
{
	const float steps = roundf((value - item.lo) / item.step);
	GameSettings::Get().*item.value = std::clamp(item.lo + steps * item.step, item.lo, item.hi);
}

inline void MenuSettingToggle(const MenuSetting& item)
{
	GameSettings& opt = GameSettings::Get();
	opt.*item.flag = !(opt.*item.flag);
	if (item.flag == &GameSettings::english) {
		opt.SaveLanguage();
	}
	Audio::Get().Play(AudioPath::UiOk, 0.4f);
}

// True on the press, then repeatedly while the key stays down.
inline bool MenuKeyRepeat(int key, double& next)
{
	auto& input = CInputManager::GetInstance();
	const double now = ImGui::GetTime();
	if (input.IsKeyTriggered(key)) {
		next = now + 0.35;
		return true;
	}
	if (input.IsKeyPressed(key) && now >= next) {
		next = now + 0.05;
		return true;
	}
	return false;
}

// Returns true when the player picks "back". Esc is left to the caller.
inline bool MenuSettingsInput(int& focus)
{
	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_W) || input.IsKeyTriggered(DIK_UP)) {
		focus = (focus + kMenuSettingRows - 1) % kMenuSettingRows;
	}
	if (input.IsKeyTriggered(DIK_S) || input.IsKeyTriggered(DIK_DOWN)) {
		focus = (focus + 1) % kMenuSettingRows;
	}
	const bool enter = input.IsKeyTriggered(DIK_RETURN) || input.IsKeyTriggered(DIK_NUMPADENTER);
	if (focus < kMenuSettingCount) {
		const MenuSetting& item = kMenuSettings[focus];
		if (item.flag) {
			if (enter
				|| input.IsKeyTriggered(DIK_A) || input.IsKeyTriggered(DIK_LEFT)
				|| input.IsKeyTriggered(DIK_D) || input.IsKeyTriggered(DIK_RIGHT)) {
				MenuSettingToggle(item);
			}
			return false;
		}
		static double next[4]{};
		const int keys[4] = { DIK_A, DIK_LEFT, DIK_D, DIK_RIGHT };
		for (int i = 0; i < 4; ++i) {
			if (MenuKeyRepeat(keys[i], next[i])) {
				const float before = GameSettings::Get().*item.value;
				MenuSettingSet(item, before + (i < 2 ? -item.step : item.step));
				if (GameSettings::Get().*item.value != before) {
					Audio::Get().Play(AudioPath::UiMove, 0.25f);
				}
			}
		}
		return false;
	}
	if (!enter) {
		return false;
	}
	if (focus == kMenuSettingReset) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
		GameSettings::Get().Reset();
		return false;
	}
	Audio::Get().Play(AudioPath::UiBack, 0.45f);
	return true;
}

// Draws the page inside the current menu window. Returns true when "back" is clicked.
inline bool MenuDrawSettingsPage(int& focus, CinematicMenuLayout layout)
{
	MenuDrawHeading(Tr(Words::Options), layout, UiColor::Washi());

	GameSettings& opt = GameSettings::Get();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImFont* font = UiMenuFont();
	const float faceH = layout.rowH - 6.0f;
	layout.width = 620.0f;
	const float trackX = layout.x + 210.0f;
	const float trackW = 190.0f;
	float rowY = layout.y + 108.0f;
	for (int i = 0; i < kMenuSettingCount; ++i) {
		const MenuSetting& item = kMenuSettings[i];
		ImGui::PushID(i);
		ImGui::SetCursorScreenPos(ImVec2(layout.x, rowY));
		const bool clicked = ImGui::InvisibleButton("##setting", ImVec2(layout.width, layout.rowH - 4.0f));
		const bool held = ImGui::IsItemActive();
		MenuHoverSelect(i, &focus);
		ImGui::PopID();

		if (item.flag && clicked) {
			MenuSettingToggle(item);
		}
		if (item.value && held && ImGui::IsMousePosValid()) {
			const float startX = ImGui::GetIO().MouseClickedPos[0].x;
			if (startX >= trackX - 12.0f && startX <= trackX + trackW + 12.0f) {
				const float t = std::clamp((ImGui::GetIO().MousePos.x - trackX) / trackW, 0.0f, 1.0f);
				MenuSettingSet(item, item.lo + t * (item.hi - item.lo));
			}
		}

		const ImU32 col = MenuDrawRowFace(Tr(*item.label), i, &focus, layout, rowY, 1.0f);
		char value[32];
		if (item.flag) {
			snprintf(value, sizeof(value), "%s", Tr(opt.*item.flag ? *item.format : *item.offText));
		}
		else {
			snprintf(value, sizeof(value), Tr(*item.format), opt.*item.value);
			const float t = (opt.*item.value - item.lo) / (item.hi - item.lo);
			const float cy = roundf(rowY + faceH * 0.5f);
			dl->AddLine(ImVec2(trackX, cy), ImVec2(trackX + trackW, cy), UiColor::Washi(0.35f), 2.0f);
			dl->AddLine(ImVec2(trackX, cy), ImVec2(trackX + trackW * t, cy), col, 2.0f);
			dl->AddCircleFilled(ImVec2(trackX + trackW * t, cy), 6.0f, col);
		}
		UiPrint(dl, font, font->FontSize,
			ImVec2(trackX + trackW + 24.0f, rowY + (faceH - font->FontSize) * 0.5f), col, value);
		rowY += layout.rowH;
	}

	rowY += 18.0f;
	if (MenuDrawCinematicRow(Tr(Words::ResetSettings), kMenuSettingReset, &focus, 1.0f, layout, rowY)) {
		opt.Reset();
	}
	rowY += layout.rowH;
	const bool back = MenuDrawCinematicRow(Tr(Words::Back), kMenuSettingBack, &focus, 1.0f, layout, rowY);
	MenuDrawFooter(Tr(Words::SettingsKeys), layout);
	return back;
}
