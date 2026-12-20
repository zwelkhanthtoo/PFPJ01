#pragma once
#include "MenuUi.h"
#include <cstring>
#include <string>

inline constexpr float kHudPi = 3.14159265f;

// What the HUD shows, copied from the scene each frame.
struct DojoHudView
{
	bool test = false;          // the real crossing, not a lesson
	bool watched = false;       // the guard can find the player: show the eye and the light
	int lesson = 0;             // 0-based
	int lessonCount = 0;
	float timeSec = 0.0f;
	float suspect = 0.0f;       // 0..1, caught at 1
	bool hidden = false;
	bool alert = false;
	bool noisy = false;
	bool dark = false;
	float light01 = 0.0f;
	bool showScan = false;
	bool scanReady = false;
	float scanRemain = 0.0f;
	float scanFill = 0.0f;
	const char* hint = nullptr; // the instruction under the hall, or nothing
	bool mistake = false;
};

// Moves a shown value toward the real one, so the gauges glide instead of jumping.
inline float HudEase(float shown, float target, float rate)
{
	return shown + (target - shown) * (1.0f - expf(-rate * ImGui::GetIO().DeltaTime));
}

// The watching eye. Shut while hidden, a slit at rest, wide open when the guard is sure.
inline void HudDrawEye(ImDrawList* dl, ImVec2 c, float open, ImU32 color)
{
	constexpr float kHalfW = 44.0f;
	constexpr float kLift = 46.0f;    // Bezier control height at full open; the lid reaches half of it
	constexpr float kIris = 14.0f;
	constexpr int kSide = 24;

	// A shut eye hangs down in a curve, so it does not read as a plain line.
	constexpr float kSag = 18.0f;
	const float shut = 1.0f - (std::min)(1.0f, open / 0.35f);
	const auto lid = [&](float x, float sign) {
		const float t = (x / kHalfW + 1.0f) * 0.5f;
		const float bow = 2.0f * t * (1.0f - t);
		return bow * (sign * kLift * open * (sign < 0.0f ? 1.0f : 0.72f) + kSag * shut);
	};

	ImVec2 top[kSide];
	ImVec2 bottom[kSide];
	ImU32 col[kSide];
	for (int i = 0; i < kSide; ++i) {
		const float x = -kHalfW + 2.0f * kHalfW * static_cast<float>(i) / (kSide - 1);
		top[i] = ImVec2(c.x + x, c.y + lid(x, -1.0f));
		bottom[i] = ImVec2(c.x + x, c.y + lid(x, 1.0f));
		col[i] = UiColor::Ink(0.72f);
	}
	UiFillStrip(dl, top, bottom, col, kSide);

	if (open > 0.04f) {
		// The lids cut the iris.
		const auto disc = [&](float radius, ImU32 fill) {
			ImVec2 a[kSide];
			ImVec2 b[kSide];
			for (int i = 0; i < kSide; ++i) {
				const float angle = kHudPi * static_cast<float>(i) / (kSide - 1);
				const float x = -radius * cosf(angle);
				const float y = radius * sinf(angle);
				a[i] = ImVec2(c.x + x, c.y + (std::max)(-y, lid(x, -1.0f)));
				b[i] = ImVec2(c.x + x, c.y + (std::min)(y, lid(x, 1.0f)));
				col[i] = fill;
			}
			UiFillStrip(dl, a, b, col, kSide);
		};
		disc(kIris, color);
		disc(kIris * 0.42f, UiColor::Ink());
	}
	dl->AddPolyline(top, kSide, color, ImDrawFlags_None, 2.5f);
	dl->AddPolyline(bottom, kSide, color, ImDrawFlags_None, 1.5f);
}

// A moon that fills with the light on the player. Full means easy to see.
inline void HudDrawMoon(ImDrawList* dl, ImVec2 c, float r, float light01, ImU32 lit)
{
	constexpr int kRows = 25;
	dl->AddCircleFilled(c, r, UiColor::Ink(0.75f), 48);
	if (light01 > 0.01f) {
		ImVec2 a[kRows];
		ImVec2 b[kRows];
		ImU32 col[kRows];
		const float k = 1.0f - 2.0f * std::clamp(light01, 0.0f, 1.0f);
		for (int i = 0; i < kRows; ++i) {
			const float angle = -kHudPi * 0.5f + kHudPi * static_cast<float>(i) / (kRows - 1);
			const float w = r * cosf(angle);
			const float y = c.y + r * sinf(angle);
			a[i] = ImVec2(c.x + w * k, y);
			b[i] = ImVec2(c.x + w, y);
			col[i] = lit;
		}
		UiFillStrip(dl, a, b, col, kRows);
	}
	dl->AddCircle(c, r + 0.5f, (lit & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 170), 48, 1.5f);
}

inline void HudDrawScan(ImDrawList* dl, ImVec2 c, float r, const DojoHudView& view)
{
	dl->AddCircleFilled(c, r, UiColor::Ink(0.75f), 48);
	dl->AddCircle(c, r, UiColor::Washi(0.22f), 48, 2.5f);
	if (view.scanReady) {
		const float wave = static_cast<float>(fmod(ImGui::GetTime(), 1.8)) / 1.8f;
		dl->AddCircle(c, r, UiColor::Scan(), 48, 2.5f);
		dl->AddCircle(c, 4.0f + (r - 6.0f) * wave, UiColor::Scan(0.8f * (1.0f - wave)), 32, 2.0f);
		dl->AddCircleFilled(c, 3.5f, UiColor::Scan(), 16);
		return;
	}
	const float start = -kHudPi * 0.5f;
	dl->PathArcTo(c, r, start, start + kHudPi * 2.0f * std::clamp(view.scanFill, 0.0f, 1.0f), 48);
	dl->PathStroke(UiColor::Scan(0.65f), ImDrawFlags_None, 2.5f);
	char remain[16];
	snprintf(remain, sizeof(remain), "%d", static_cast<int>(ceilf(view.scanRemain)));
	const ImVec2 size = UiMeasure(UiBodyFont(), 20.0f, remain);
	UiPrint(dl, UiBodyFont(), 20.0f, ImVec2(c.x - size.x * 0.5f, c.y - size.y * 0.5f), UiColor::Ash(), remain);
}

// The instruction, in the empty space right under the hall. The first line is large: what to do.
// A second line, after a line break, is the reason. It fades in when the text changes.
inline void HudDrawHint(ImDrawList* dl, const DojoHudView& view, float sw, float sh)
{
	static const char* last = nullptr;
	static double start = 0.0;
	if (view.hint != last) {
		last = view.hint;
		start = ImGui::GetTime();
	}
	if (!view.hint) {
		return;
	}
	const float in = std::clamp(static_cast<float>(ImGui::GetTime() - start) / 0.25f, 0.0f, 1.0f);

	const char* lineBreak = strchr(view.hint, '\n');
	const std::string action = lineBreak ? std::string(view.hint, lineBreak) : std::string(view.hint);
	const char* reason = lineBreak ? lineBreak + 1 : nullptr;

	ImFont* bigFont = UiHintFont();
	ImFont* smallFont = UiBodyFont();
	const float bigSize = bigFont->FontSize;
	constexpr float kReasonSize = 24.0f;
	constexpr float kPadX = 40.0f;
	constexpr float kPadY = 16.0f;
	constexpr float kGap = 12.0f;
	const float actionW = UiKeyText(nullptr, bigFont, bigSize, ImVec2(), 0, action.c_str());
	const float reasonW = reason ? UiKeyText(nullptr, smallFont, kReasonSize, ImVec2(), 0, reason) : 0.0f;
	const float half = roundf((std::max)(actionW, reasonW) * 0.5f + kPadX);
	const float height = kPadY * 2.0f + bigSize + (reason ? kGap + kReasonSize : 0.0f);

	const float cx = roundf(sw * 0.5f);
	const float y0 = roundf(sh * 0.79f - height * 0.5f + (1.0f - in) * 10.0f);
	const ImVec2 lo(cx - half, y0);
	const ImVec2 hi(cx + half, y0 + height);

	// Lighter than the night behind it, so the panel has an edge.
	dl->AddRectFilled(lo, hi, view.mistake
		? UiColor::Make(104, 20, 16, 0.96f * in)
		: UiColor::Make(34, 40, 62, 0.94f * in), 4.0f);
	dl->AddRectFilled(lo, ImVec2(lo.x + 6.0f, hi.y),
		view.mistake ? UiColor::Alarm(in) : UiColor::Scan(in), 4.0f, ImDrawFlags_RoundCornersLeft);

	UiKeyText(dl, bigFont, bigSize, ImVec2(cx - actionW * 0.5f, y0 + kPadY), UiColor::Washi(in), action.c_str(), true);
	if (reason) {
		UiKeyText(dl, smallFont, kReasonSize, ImVec2(cx - reasonW * 0.5f, y0 + kPadY + bigSize + kGap),
			UiColor::Washi(0.92f * in), reason);
	}
}

// Top left: which lesson, or the clock.
inline void HudDrawProgress(ImDrawList* dl, const DojoHudView& view, float margin)
{
	ImFont* font = UiMenuFont();
	const float size = font->FontSize;
	const float y = 26.0f;
	if (view.test) {
		char clock[32];
		const int tenths = static_cast<int>(view.timeSec * 10.0f);
		snprintf(clock, sizeof(clock), "%d:%02d.%d", tenths / 600, (tenths / 10) % 60, tenths % 10);
		UiPrint(dl, font, size, ImVec2(margin, y), UiColor::Washi(), clock);
		return;
	}
	const char* label = Tr(Words::Training);
	UiPrint(dl, font, size, ImVec2(margin, y), UiColor::Washi(), label);
	ImVec2 c(margin + UiMeasure(font, size, label).x + 26.0f, y + size * 0.5f);
	for (int i = 0; i < view.lessonCount; ++i) {
		if (i < view.lesson) {
			dl->AddNgonFilled(c, 6.0f, UiColor::Vermilion(), 4);
		}
		else if (i == view.lesson) {
			dl->AddNgonFilled(c, 8.0f, UiColor::Washi(), 4);
		}
		else {
			dl->AddNgon(c, 6.0f, UiColor::Ash(0.7f), 4, 1.5f);
		}
		c.x += 24.0f;
	}
}

// Top center: the eye and one word. The bar between them is the exact suspicion.
inline void HudDrawWatch(ImDrawList* dl, const DojoHudView& view, float sw)
{
	const Phrase* state = &Words::Unseen;
	ImU32 color = UiColor::Ash();
	float open = 0.40f + 0.60f * view.suspect;
	if (view.hidden) {
		state = &Words::Hidden;
		color = UiColor::Moon();
		open = 0.0f;
	}
	else if (view.suspect > 0.02f) {
		state = &Words::BeingWatched;
		color = view.suspect > 0.6f ? UiColor::Alarm() : UiColor::Amber();
	}
	else if (view.alert) {
		state = &Words::Alert;
		color = UiColor::Alarm();
		open = 0.75f;
	}
	else if (view.noisy) {
		state = &Words::Noise;
		color = UiColor::Amber();
		open = 0.60f;
	}
	static float shown = 0.0f;
	shown = HudEase(shown, open, 14.0f);

	const float cx = roundf(sw * 0.5f);
	HudDrawEye(dl, ImVec2(cx, 46.0f), shown, color);
	const float barY = 76.0f;
	dl->AddLine(ImVec2(cx - 60.0f, barY), ImVec2(cx + 60.0f, barY), UiColor::Washi(0.20f), 3.0f);
	if (view.suspect > 0.0f) {
		const float w = 60.0f * view.suspect;
		dl->AddLine(ImVec2(cx - w, barY), ImVec2(cx + w, barY), color, 3.0f);
	}
	const ImVec2 size = UiMeasure(UiBodyFont(), 20.0f, Tr(*state));
	UiPrint(dl, UiBodyFont(), 20.0f, ImVec2(cx - size.x * 0.5f, barY + 8.0f), color, Tr(*state));
}

inline void DrawDojoHud(const DojoHudView& view)
{
	const float sw = static_cast<float>(Application::GetWidth());
	const float sh = static_cast<float>(Application::GetHeight());
	constexpr float kMargin = 36.0f;
	constexpr float kGauge = 24.0f;
	const float gaugeY = sh - 60.0f;
	ImDrawList* dl = ImGui::GetBackgroundDrawList();
	ImFont* body = UiBodyFont();

	HudDrawProgress(dl, view, kMargin);

	if (view.watched) {
		HudDrawWatch(dl, view, sw);

		static float shownLight = 0.0f;
		shownLight = HudEase(shownLight, view.light01, 10.0f);
		const ImVec2 moon(kMargin + kGauge, gaugeY);
		const ImU32 lit = view.dark ? UiColor::Moon() : UiColor::Amber();
		HudDrawMoon(dl, moon, kGauge, shownLight, lit);
		UiPrint(dl, body, 20.0f, ImVec2(moon.x + 36.0f, moon.y - 10.0f), lit,
			Tr(view.dark ? Words::InDark : Words::InLight));
	}

	if (view.showScan) {
		const ImVec2 c(sw - kMargin - kGauge, gaugeY);
		HudDrawScan(dl, c, kGauge, view);
		const char* label = Tr(view.scanReady ? Words::ScanReady : Words::Scan);
		const float w = UiKeyText(nullptr, body, 20.0f, ImVec2(), 0, label);
		UiKeyText(dl, body, 20.0f, ImVec2(c.x - 36.0f - w, c.y - 10.0f),
			view.scanReady ? UiColor::Scan() : UiColor::Ash(), label);
	}

	HudDrawHint(dl, view, sw, sh);
}
