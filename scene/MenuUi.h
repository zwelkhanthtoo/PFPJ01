#pragma once
#include "../system/imgui/imgui.h"

inline void MenuDrawCentered(const char* text, ImVec4 color)
{
	float tw = ImGui::CalcTextSize(text).x;
	ImGui::SetCursorPosX((ImGui::GetWindowWidth() - tw) * 0.5f);
	ImGui::TextColored(color, "%s", text);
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
