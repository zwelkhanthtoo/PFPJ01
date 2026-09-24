#pragma once
#include "../system/imgui/imgui.h"
#include "../system/GameSettings.h"
#include "../Application.h"
#include <algorithm>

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
