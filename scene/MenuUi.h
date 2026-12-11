#pragma once
#include "../system/imgui/imgui.h"
#include "../system/GameSettings.h"
#include "../system/Audio.h"
#include "../Application.h"
#include <algorithm>
#include <cfloat>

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

inline void MenuDrawSettings(GameSettings& opt)
{
	ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.08f, 0.10f, 0.55f));
	ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.85f, 0.70f, 0.18f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.82f, 0.80f, 0.72f, 1.0f));

	ImGui::SeparatorText("Display");
	ImGui::Checkbox("VSync", &opt.vsync);
	ImGui::Checkbox("Show on-screen hints", &opt.showHints);

	ImGui::SeparatorText("Camera");
	ImGui::SliderFloat("Mouse sensitivity", &opt.mouseSensitivity, 0.25f, 2.5f, "%.2f");
	ImGui::Checkbox("Invert look Y", &opt.invertMouseY);

	ImGui::SeparatorText("Scan skill");
	ImGui::SliderFloat("Cooldown (sec)", &opt.scanCooldown, 4.0f, 20.0f, "%.1f");
	ImGui::SliderFloat("Pulse radius", &opt.scanMaxRadius, 10.0f, 40.0f, "%.1f");

	ImGui::PopStyleColor(4);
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
	layout.y = sh * 0.15f;
	layout.width = (std::min)(400.0f, sw * 0.36f);
	layout.rowH = 38.0f;
	return layout;
}

inline void MenuDrawRightGlow(float widthFrac = 0.42f, float alpha = 0.22f)
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImDrawList* dl = ImGui::GetForegroundDrawList();
	ImU32 warm = IM_COL32(90, 110, 160, static_cast<int>(255.0f * alpha));
	ImU32 clear = IM_COL32(0, 0, 0, 0);
	float x0 = sw * (1.0f - widthFrac);
	dl->AddRectFilledMultiColor(ImVec2(x0, 0.0f), ImVec2(sw, sh), clear, warm, warm, clear);
}

inline void MenuDrawLeftVignette(float widthFrac = 0.48f, float alpha = 0.62f)
{
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	ImDrawList* dl = ImGui::GetForegroundDrawList();
	ImU32 dark = IM_COL32(4, 6, 14, static_cast<int>(255.0f * alpha));
	ImU32 clear = IM_COL32(4, 6, 14, 0);
	float w = sw * widthFrac;
	dl->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(w, sh), dark, clear, clear, dark);
}

inline void MenuBeginCinematic(const char* id)
{
	MenuDrawLeftVignette(0.52f, 0.68f);
	MenuDrawRightGlow(0.35f, 0.24f);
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

inline void MenuDrawCinematicPlate(const ImVec2& origin, float width, float height, bool selected, float fade = 1.0f)
{
	if (!selected || fade <= 0.01f) {
		return;
	}
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const float slant = 16.0f;
	const float padL = 10.0f;
	float x0 = origin.x - padL;
	float x1 = origin.x + width;
	float y0 = origin.y - 3.0f;
	float y1 = origin.y + height - 3.0f;
	int plateA = static_cast<int>(210.0f * fade);
	int barA = static_cast<int>(235.0f * fade);
	dl->AddQuadFilled(
		ImVec2(x0, y0),
		ImVec2(x1 + slant, y0),
		ImVec2(x1, y1),
		ImVec2(x0, y1),
		IM_COL32(42, 46, 52, plateA));
	dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + 3.0f, y1), IM_COL32(242, 209, 96, barA));
}

inline bool MenuDrawCinematicRow(
	const char* label,
	int index,
	int* select,
	float pulse,
	const CinematicMenuLayout& layout,
	float rowY,
	float fade = 1.0f)
{
	if (fade <= 0.01f) {
		return false;
	}
	bool selected = (select && *select == index);
	ImVec2 origin(layout.x, rowY);
	MenuDrawCinematicPlate(origin, layout.width, layout.rowH - 4.0f, selected, fade);

	ImGui::SetCursorScreenPos(ImVec2(layout.x, rowY));
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.14f, 0.10f, 0.35f * fade));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.25f, 0.20f, 0.08f, 0.45f * fade));
	if (selected) {
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 0.98f, fade));
	}
	else {
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.78f, 0.78f, 0.76f, 0.92f * fade));
	}

	bool clicked = ImGui::Button(label, ImVec2(layout.width, layout.rowH - 4.0f));
	if (select && ImGui::IsItemHovered()) {
		ImGuiIO& io = ImGui::GetIO();
		if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f) {
			*select = index;
		}
	}
	if (select) {
		static const int* lastMenu = nullptr;
		static int lastIndex = -1;
		if (lastMenu != select) {
			lastMenu = select;
			lastIndex = *select;
		}
		else if (*select != lastIndex && *select == index) {
			lastIndex = *select;
			Audio::Get().Play(AudioPath::UiMove, 0.4f);
		}
	}
	if (clicked) {
		Audio::Get().Play(AudioPath::UiOk, 0.5f);
	}

	ImGui::PopStyleColor(4);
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
