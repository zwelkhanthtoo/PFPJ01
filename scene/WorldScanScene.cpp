#include "WorldScanScene.h"
#include "NightLight.h"
#include "../system/BoxDrawer.h"
#include "../system/CylinderDrawer.h"
#include "../system/DebugUI.h"
#include "../system/Inputmanager.h"
#include "../system/GameSettings.h"
#include "../system/imgui/imgui.h"
#include "../system/renderer.h"
#include "../system/scenemanager.h"
#include "../Application.h"
#include <algorithm>
#include <cmath>
#include <dinput.h>

void WorldScanScene::init()
{
	BoxDrawerInit();
	CylinderDrawerInit();
	WorldScanDrawerInit();

	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
	m_scan.color = Color(0.22f, 0.95f, 1.0f, 1.0f);
	m_scan.thickness = 1.8f;
	m_scan.power = 2.2f;
	m_scan.nearPlane = 1.0f;
	m_scan.farPlane = 10000.0f;
	m_scan.interiorStrength = 0.08f;
	m_pause = {};
	StartPulse();
}

void WorldScanScene::dispose()
{
	WorldScanDrawerDispose();
	m_camera.Dispose();
}

void WorldScanScene::StartPulse()
{
	m_pulseLive = true;
	m_pulseAge = 0.0f;
	m_pulseOrigin = Vector3(m_lookat.x, 0.05f, m_lookat.z);
}

void WorldScanScene::UpdateCamera(float dt)
{
	auto& input = CInputManager::GetInstance();
	ImGuiIO& io = ImGui::GetIO();

	float move = 18.0f * dt;
	if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
		move *= 2.4f;
	}

	const float yaw = m_azimuth;
	Vector3 forward(sinf(yaw), 0.0f, cosf(yaw));
	Vector3 right(cosf(yaw), 0.0f, -sinf(yaw));

	if (input.IsKeyPressed(DIK_W)) {
		m_lookat += forward * move;
	}
	if (input.IsKeyPressed(DIK_S)) {
		m_lookat -= forward * move;
	}
	if (input.IsKeyPressed(DIK_D)) {
		m_lookat += right * move;
	}
	if (input.IsKeyPressed(DIK_A)) {
		m_lookat -= right * move;
	}
	if (input.IsKeyPressed(DIK_E) || input.IsKeyPressed(DIK_Q)) {
		m_lookat.y += (input.IsKeyPressed(DIK_E) ? move : -move);
		m_lookat.y = std::clamp(m_lookat.y, 0.2f, 18.0f);
	}

	if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
		const GameSettings& opt = GameSettings::Get();
		float look = 0.008f * opt.mouseSensitivity;
		m_azimuth += io.MouseDelta.x * look;
		float dy = io.MouseDelta.y * look;
		m_elevation += opt.invertMouseY ? -dy : dy;
	}

	m_elevation = std::clamp(m_elevation, 0.08f, 1.35f);
	m_radius = std::clamp(m_radius, 8.0f, 90.0f);
	ApplyOrbitCamera();
}

void WorldScanScene::ApplyOrbitCamera()
{
	Vector3 offset(
		sinf(m_azimuth) * cosf(m_elevation) * m_radius,
		sinf(m_elevation) * m_radius,
		cosf(m_azimuth) * cosf(m_elevation) * m_radius);
	m_camera.SetPosition(m_lookat + offset);
	m_camera.SetLookat(m_lookat);
	m_camera.Update();
}

void WorldScanScene::ApplyWheelZoom()
{
	ImGuiIO& io = ImGui::GetIO();
	if (io.WantCaptureMouse) {
		return;
	}
	m_radius -= io.MouseWheel * 3.5f;
	m_radius = std::clamp(m_radius, 8.0f, 90.0f);
	ApplyOrbitCamera();
}

void WorldScanScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.035f, 0.045f, 0.07f);

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}

	auto& input = CInputManager::GetInstance();
	if (PauseMenuHandleInput(m_pause)) {
		return;
	}

	UpdateCamera(dt);

	if (!ImGui::GetIO().WantCaptureMouse && input.IsMouseTriggered(CInputManager::MOUSE_LEFT)) {
		StartPulse();
	}
	if (input.IsKeyTriggered(DIK_SPACE)) {
		StartPulse();
	}

	if (m_pulseLive) {
		m_pulseAge += dt * m_scanSpeed;
		if (m_pulseAge >= m_pulseDuration) {
			m_pulseLive = false;
			m_pulseAge = -1.0f;
		}
	}
}

void WorldScanScene::DrawCourtyard()
{
	BoxDrawerDraw(80.0f, 0.35f, 80.0f, Color(0.18f, 0.22f, 0.20f, 1.0f), 0.0f, -0.17f, 0.0f);

	BoxDrawerDraw(3.2f, 1.2f, 8.0f, Color(0.42f, 0.38f, 0.32f, 1.0f), -10.0f, 0.6f, -6.0f);
	BoxDrawerDraw(3.2f, 2.4f, 6.0f, Color(0.48f, 0.40f, 0.30f, 1.0f), -10.0f, 1.2f, -4.5f);
	BoxDrawerDraw(3.2f, 3.6f, 4.0f, Color(0.52f, 0.42f, 0.28f, 1.0f), -10.0f, 1.8f, -3.0f);
	BoxDrawerDraw(3.2f, 4.8f, 2.2f, Color(0.56f, 0.44f, 0.26f, 1.0f), -10.0f, 2.4f, -1.6f);

	BoxDrawerDraw(14.0f, 5.0f, 1.2f, Color(0.32f, 0.28f, 0.26f, 1.0f), 8.0f, 2.5f, 12.0f);
	BoxDrawerDraw(1.2f, 6.5f, 10.0f, Color(0.30f, 0.26f, 0.24f, 1.0f), 18.0f, 3.25f, 4.0f);
	BoxDrawerDraw(8.0f, 2.2f, 8.0f, Color(0.26f, 0.30f, 0.36f, 1.0f), 4.0f, 1.1f, -12.0f);
	BoxDrawerDraw(2.4f, 1.0f, 2.4f, Color(0.70f, 0.55f, 0.28f, 1.0f), 4.0f, 2.7f, -12.0f);

	BoxDrawerDraw(18.0f, 0.6f, 4.0f, Color(0.38f, 0.34f, 0.30f, 1.0f), -2.0f, 0.3f, 6.0f);
	BoxDrawerDraw(4.0f, 3.0f, 4.0f, Color(0.22f, 0.28f, 0.32f, 1.0f), -16.0f, 1.5f, 10.0f);

	CylinderDrawerDraw(1.1f, 8.0f, Color(0.55f, 0.52f, 0.46f, 1.0f), -18.0f, 4.0f, -14.0f);
	CylinderDrawerDraw(1.1f, 8.0f, Color(0.55f, 0.52f, 0.46f, 1.0f), 16.0f, 4.0f, -16.0f);
	CylinderDrawerDraw(0.7f, 5.0f, Color(0.40f, 0.48f, 0.52f, 1.0f), 0.0f, 2.5f, 0.0f);
	CylinderDrawerDraw(1.6f, 3.2f, Color(0.36f, 0.32f, 0.30f, 1.0f), 12.0f, 1.6f, -2.0f);
}

void WorldScanScene::DrawHud()
{
	const float pad = 12.0f;
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	float w = (std::min)(340.0f, sw - pad * 2.0f);
	float h = (std::min)(360.0f, sh - pad * 2.0f);
	ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
	ImGui::Begin("World Scan", nullptr, ImGuiWindowFlags_NoMove);
	ImGui::TextUnformatted("Space / LMB : pulse");
	ImGui::TextUnformatted("WASD : move look-at   Q/E : height");
	ImGui::TextUnformatted("RMB drag : orbit   Wheel : zoom");
	ImGui::TextUnformatted("Esc : menu");
	ImGui::Separator();
	ImGui::SliderFloat("Thickness", &m_scan.thickness, 0.2f, 8.0f);
	ImGui::SliderFloat("Power", &m_scan.power, 0.4f, 8.0f);
	ImGui::SliderFloat("Interior", &m_scan.interiorStrength, 0.0f, 0.35f);
	ImGui::SliderFloat("Max radius", &m_maxScanRadius, 8.0f, 80.0f);
	ImGui::SliderFloat("Duration", &m_pulseDuration, 0.6f, 5.0f);
	ImGui::SliderFloat("Speed", &m_scanSpeed, 0.25f, 3.0f);
	ImGui::ColorEdit3("Color", &m_scan.color.x);
	ImGui::SliderFloat("Orbit radius", &m_radius, 8.0f, 90.0f);
	ImGui::SliderFloat("Azimuth", &m_azimuth, -PI, PI);
	ImGui::SliderFloat("Elevation", &m_elevation, 0.08f, 1.35f);
	if (ImGui::Button("Scan now")) {
		StartPulse();
	}
	ImGui::End();
}

void WorldScanScene::draw(uint64_t)
{
	if (!m_pause.open) {
		ApplyWheelZoom();
	}
	ApplyMoonLight(0.0f, 0.0f);
	m_camera.Draw();
	DrawCourtyard();

	if (m_pulseLive && m_pulseAge >= 0.0f) {
		float t = std::clamp(m_pulseAge / m_pulseDuration, 0.0f, 1.0f);
		float grow = 1.0f - (1.0f - t) * (1.0f - t);
		float fade = 1.0f - t;
		WorldScanParams drawParams = m_scan;
		drawParams.color.w = fade;
		WorldScanDrawerDraw(
			grow * m_maxScanRadius,
			m_pulseOrigin.x,
			m_pulseOrigin.y,
			m_pulseOrigin.z,
			drawParams);
	}

	if (!m_pause.open) {
		DrawHud();
	}
	PauseMenuDraw(m_pause);
}
