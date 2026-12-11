#include "TitleStageScene.h"
#include "NightLight.h"
#include "MenuUi.h"
#include "TitleNinjaMesh.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/renderer.h"
#include "../system/SphereDrawer.h"
#include "../system/DebugUI.h"
#include "../system/CPolar3D.h"
#include "../Application.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <dinput.h>
#include <Windows.h>

namespace {
	constexpr float kPi = 3.14159265f;
}

void TitleStageScene::init()
{
	m_timeSec = 0.0f;
	m_saveNote[0] = '\0';
	if (LoadTitleHeroFraming(m_tune)) {
		snprintf(m_saveNote, sizeof(m_saveNote), "Loaded %s", kTitleHeroFile);
	}
	SphereDrawerInit();
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.SetClipPlanes(0.08f, 120.0f);
	m_camera.SetFieldOfViewDegrees(m_tune.camFovDegrees);
	m_camera.Init();

	EnsureTitleNinjaMesh();
	ResetTitleNinjaMenuSession();

	m_baseHeroScale = static_cast<float>(TitleNinjaHero().scale);
	if (m_baseHeroScale < 0.001f) {
		m_baseHeroScale = 1.0f;
	}

	Vector3 look(
		m_tune.heroX + m_tune.lookatXOffset,
		m_tune.lookatY,
		m_tune.heroZ + m_tune.lookatZOffset);
	m_camera.SetPosition(Vector3(m_tune.camX, m_tune.camY, m_tune.camZ));
	m_camera.SetLookat(look);
	m_camera.Update();

	m_freePos = m_camera.GetPosition();
	Vector3 to = m_camera.GetLookat() - m_freePos;
	const float len = to.Length();
	if (len > 0.001f) {
		m_freeYaw = atan2f(to.x, to.z);
		m_freePitch = asinf(std::clamp(to.y / len, -1.0f, 1.0f));
	}
	SyncPolarFromCamera();
}

void TitleStageScene::dispose()
{
	m_camera.Dispose();
}

void TitleStageScene::SyncPolarFromCamera()
{
	const Vector3 look(
		m_tune.heroX + m_tune.lookatXOffset,
		m_tune.lookatY,
		m_tune.heroZ + m_tune.lookatZOffset);
	const Vector3 pos = m_camera.GetPosition();
	const Vector3 dir = pos - look;
	m_orbitRadius = dir.Length();
	if (m_orbitRadius < 0.05f) {
		m_orbitRadius = 0.05f;
	}
	m_orbitElevation = std::atan2(
		std::sqrt(dir.x * dir.x + dir.z * dir.z),
		dir.y);
	m_orbitAzimuth = std::atan2(dir.x, dir.z);
}

void TitleStageScene::ApplyCameraFromTune(float timeSec)
{
	const float drift = sinf(timeSec * 0.07f) * m_tune.camDrift;
	m_camera.SetFieldOfViewDegrees(m_tune.camFovDegrees);
	m_camera.SetPosition(Vector3(m_tune.camX + drift, m_tune.camY, m_tune.camZ));
	m_camera.SetLookat(Vector3(
		m_tune.heroX + m_tune.lookatXOffset,
		m_tune.lookatY,
		m_tune.heroZ + m_tune.lookatZOffset));
	m_camera.Update();
}

void TitleStageScene::UpdateFreeCamera(float dt)
{
	auto& input = CInputManager::GetInstance();
	ImGuiIO& io = ImGui::GetIO();
	if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
		m_freeYaw += io.MouseDelta.x * 0.005f;
		m_freePitch -= io.MouseDelta.y * 0.005f;
		m_freePitch = std::clamp(m_freePitch, -1.35f, 1.35f);
	}

	float move = 10.0f * dt;
	if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
		move *= 2.5f;
	}

	const Vector3 forward(sinf(m_freeYaw), 0.0f, cosf(m_freeYaw));
	const Vector3 right(cosf(m_freeYaw), 0.0f, -sinf(m_freeYaw));
	if (input.IsKeyPressed(DIK_W)) {
		m_freePos += forward * move;
	}
	if (input.IsKeyPressed(DIK_S)) {
		m_freePos -= forward * move;
	}
	if (input.IsKeyPressed(DIK_A)) {
		m_freePos -= right * move;
	}
	if (input.IsKeyPressed(DIK_D)) {
		m_freePos += right * move;
	}
	if (input.IsKeyPressed(DIK_E)) {
		m_freePos.y += move;
	}
	if (input.IsKeyPressed(DIK_Q)) {
		m_freePos.y -= move;
	}

	const float cp = cosf(m_freePitch);
	const Vector3 lookDir(
		sinf(m_freeYaw) * cp,
		sinf(m_freePitch),
		cosf(m_freeYaw) * cp);

	m_camera.SetPosition(m_freePos);
	m_camera.SetLookat(m_freePos + lookDir);
	m_tune.camX = m_freePos.x;
	m_tune.camY = m_freePos.y;
	m_tune.camZ = m_freePos.z;
}

void TitleStageScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.03f, 0.04f, 0.08f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	if (!m_pauseAnim) {
		m_timeSec += dt;
	}

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE) || input.IsKeyTriggered(DIK_F10)) {
		SceneManager::Request("TitleScene");
		return;
	}

	if (TitleNinjaHero().ready) {
		UpdateTitleNinjaMesh(m_pauseAnim ? 0.0f : dt);
	}

	TitleNinjaHeroState& hero = TitleNinjaHero();
	if (hero.ready) {
		hero.scale = m_baseHeroScale * m_heroScaleMul;
	}

	if (m_flyCamera) {
		UpdateFreeCamera(dt);
	}
	else {
		ApplyCameraFromTune(m_timeSec);
	}

	m_camera.Update();
}

void TitleStageScene::DrawTunePanel()
{
	ImGui::TextUnformatted("Hero editor. Sliders move X/Z and turn yaw on the title camera.");
	ImGui::TextUnformatted("Fly: hold RMB + WASD/QE. Shift = faster. Esc/F10 = back to title.");
	ImGui::Separator();

	bool changed = false;
	changed |= ImGui::Checkbox("Fly camera (WASD)", &m_flyCamera);
	changed |= ImGui::Checkbox("Pause idle anim", &m_pauseAnim);
	changed |= ImGui::Checkbox("Preview menu overlay", &m_previewMenu);

	ImGui::Separator();
	ImGui::TextUnformatted("Hero");
	changed |= ImGui::SliderFloat("hero X", &m_tune.heroX, -5.0f, 12.0f, "%.2f");
	changed |= ImGui::SliderFloat("hero Z", &m_tune.heroZ, -8.0f, 8.0f, "%.2f");
	changed |= ImGui::SliderFloat("hero foot Y", &m_tune.heroFoot, -1.5f, 1.0f, "%.3f");
	changed |= ImGui::SliderFloat("hero yaw (rad)", &m_tune.heroYaw, -kPi, kPi, "%.3f");
	if (ImGui::Button("Yaw +90 deg")) {
		m_tune.heroYaw += kPi * 0.5f;
		changed = true;
	}
	ImGui::SameLine();
	if (ImGui::Button("Flip 180")) {
		m_tune.heroYaw += kPi;
		changed = true;
	}
	changed |= ImGui::SliderFloat("scale multiplier", &m_heroScaleMul, 0.35f, 2.5f, "%.2f");

	ImGui::Separator();
	ImGui::TextUnformatted("Camera (slider mode when fly off)");
	changed |= ImGui::SliderFloat("cam X", &m_tune.camX, -15.0f, 15.0f, "%.2f");
	changed |= ImGui::SliderFloat("cam Y", &m_tune.camY, -2.0f, 8.0f, "%.2f");
	changed |= ImGui::SliderFloat("cam Z", &m_tune.camZ, -20.0f, 12.0f, "%.2f");
	changed |= ImGui::SliderFloat("lookat X offset", &m_tune.lookatXOffset, -2.0f, 2.0f, "%.2f");
	changed |= ImGui::SliderFloat("lookat Z offset", &m_tune.lookatZOffset, -2.0f, 2.0f, "%.2f");
	changed |= ImGui::SliderFloat("lookat Y", &m_tune.lookatY, 0.0f, 3.5f, "%.2f");
	changed |= ImGui::SliderFloat("FOV deg", &m_tune.camFovDegrees, 12.0f, 70.0f, "%.1f");
	changed |= ImGui::SliderFloat("cam drift", &m_tune.camDrift, 0.0f, 0.5f, "%.3f");

	ImGui::Separator();
	ImGui::TextUnformatted("Orbit around lookat (disables fly until Apply orbit)");
	changed |= ImGui::SliderFloat("orbit radius", &m_orbitRadius, 0.2f, 25.0f, "%.2f");
	changed |= ImGui::SliderFloat("orbit elevation", &m_orbitElevation, -kPi, kPi, "%.3f");
	changed |= ImGui::SliderFloat("orbit azimuth", &m_orbitAzimuth, -kPi, kPi, "%.3f");
	if (ImGui::Button("Apply orbit to camera")) {
		const Vector3 target(
			m_tune.heroX + m_tune.lookatXOffset,
			m_tune.lookatY,
			m_tune.heroZ + m_tune.lookatZOffset);
		CPolor3D polar(m_orbitRadius, m_orbitElevation, m_orbitAzimuth);
		const Vector3 pos = polar.ToCartesian() + target;
		m_tune.camX = pos.x;
		m_tune.camY = pos.y;
		m_tune.camZ = pos.z;
		m_freePos = pos;
		m_camera.SetPosition(pos);
		m_camera.SetLookat(target);
		Vector3 to = target - pos;
		const float len = to.Length();
		if (len > 0.001f) {
			m_freeYaw = atan2f(to.x, to.z);
			m_freePitch = asinf(std::clamp(to.y / len, -1.0f, 1.0f));
		}
		m_flyCamera = false;
		changed = true;
	}
	ImGui::SameLine();
	if (ImGui::Button("Sync orbit from cam")) {
		SyncPolarFromCamera();
	}

	if (!m_flyCamera && changed) {
		ApplyCameraFromTune(m_timeSec);
	}
	if (changed) {
		m_saveNote[0] = '\0';
	}

	ImGui::Separator();
	char buf[640];
	sprintf_s(
		buf,
		"constexpr float kHeroX = %.2ff;\n"
		"constexpr float kHeroZ = %.2ff;\n"
		"constexpr float kHeroFoot = %.2ff;\n"
		"constexpr float kHeroYaw = %.3ff;\n"
		"constexpr float kCamX = %.2ff;\n"
		"constexpr float kCamY = %.2ff;\n"
		"constexpr float kCamZ = %.2ff;\n"
		"constexpr float kCamDrift = %.3ff;\n"
		"constexpr float kLookatXOffset = %.2ff;\n"
		"constexpr float kLookatZOffset = %.2ff;\n"
		"constexpr float kLookatY = %.2ff;\n"
		"constexpr float kCamFovDegrees = %.1ff;\n"
		"// scale: base %.3f x mul %.2f -> set kTargetHeightM in TitleNinjaMesh.h",
		m_tune.heroX,
		m_tune.heroZ,
		m_tune.heroFoot,
		m_tune.heroYaw,
		m_tune.camX,
		m_tune.camY,
		m_tune.camZ,
		m_tune.camDrift,
		m_tune.lookatXOffset,
		m_tune.lookatZOffset,
		m_tune.lookatY,
		m_tune.camFovDegrees,
		m_baseHeroScale,
		m_heroScaleMul);
	ImGui::TextUnformatted("Paste into scene/TitleScene.cpp, or Save (no rebuild):");
	ImGui::InputTextMultiline("##titleframing", buf, sizeof(buf), ImVec2(-1, 180), ImGuiInputTextFlags_ReadOnly);
	if (ImGui::Button("Save")) {
		if (SaveTitleHeroFraming(m_tune)) {
			snprintf(m_saveNote, sizeof(m_saveNote), "Saved %s", kTitleHeroFile);
		}
		else {
			snprintf(m_saveNote, sizeof(m_saveNote), "Save failed");
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy to clipboard")) {
		ImGui::SetClipboardText(buf);
	}
	if (m_saveNote[0] != '\0') {
		ImGui::TextUnformatted(m_saveNote);
	}
}

void TitleStageScene::draw(uint64_t)
{
	ApplyMenuProtoLight();
	m_camera.Draw();

	SphereDrawerDraw(
		1.2f,
		Color(0.92f, 0.90f, 0.82f, 1.0f),
		-8.0f, 5.5f, 8.0f,
		Color(0.35f, 0.40f, 0.58f, 1.0f));

	DrawTitleNinjaMesh(m_tune.heroX, m_tune.heroFoot, m_tune.heroZ, m_tune.heroYaw);

	if (m_previewMenu) {
		MenuDrawLeftVignette(0.52f, 0.68f);
		MenuDrawRightGlow(0.35f, 0.24f);

		const float sw = static_cast<float>(Application::GetWidth());
		const float sh = static_cast<float>(Application::GetHeight());
		ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(sw, sh), ImGuiCond_Always);
		ImGui::Begin("##TitleStageMenuPreview", nullptr,
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoMove);

		const CinematicMenuLayout layout = MenuCinematicLayout();
		const float titleTop = layout.y + 8.0f;
		if (ImFont* titleFont = DebugUI::GetTitleFont()) {
			ImGui::PushFont(titleFont);
		}
		ImGui::SetCursorScreenPos(ImVec2(layout.x, titleTop));
		MenuDrawSpacedTitle("S H I K A K U", ImVec4(0.96f, 0.96f, 0.94f, 0.35f), 7.0f);
		if (DebugUI::GetTitleFont()) {
			ImGui::PopFont();
		}
		ImGui::End();
	}

	ImGui::Begin("Title hero stage");
	DrawTunePanel();
	ImGui::End();
}