#include "BackroomsScene.h"
#include "../system/BoxDrawer.h"
#include "../system/CylinderDrawer.h"
#include "../system/DebugUI.h"
#include "../system/Inputmanager.h"
#include "../system/GameSettings.h"
#include "../system/RandomEngine.h"
#include "../system/imgui/imgui.h"
#include "../system/renderer.h"
#include "../system/scenemanager.h"
#include "../Application.h"
#include <algorithm>
#include <cmath>
#include <dinput.h>
#include <string>
#include <vector>

namespace {
	constexpr int kCols = 8;
	constexpr int kRows = 8;
	constexpr float kCell = 7.2f;
	constexpr float kWallT = 0.38f;
	constexpr float kHeight = 3.15f;
	constexpr int kN = 0;
	constexpr int kE = 1;
	constexpr int kS = 2;
	constexpr int kW = 3;

	const int kDx[4] = { 0, 1, 0, -1 };
	const int kDz[4] = { -1, 0, 1, 0 };
	const int kOpp[4] = { kS, kW, kN, kE };

	Color MixYellow(RandomEngine& rng, float dark)
	{
		float n = static_cast<float>(rng.uniformReal(-0.04, 0.05));
		return Color(
			0.78f - dark + n,
			0.68f - dark * 0.8f + n * 0.6f,
			0.32f - dark * 0.4f + n * 0.3f,
			1.0f);
	}
}

void BackroomsScene::AddSolid(float x, float y, float z, float w, float h, float d, Color col, Color emit)
{
	Solid s;
	s.x = x;
	s.y = y;
	s.z = z;
	s.w = w;
	s.h = h;
	s.d = d;
	s.col = col;
	s.emit = emit;
	m_solids.push_back(s);
}

void BackroomsScene::Generate()
{
	m_solids.clear();
	m_floors.clear();
	m_lights.clear();

	RandomEngine rng;
	rng.reseedFromEntropy();
	m_seed = rng.seedValue();
	m_cols = kCols;
	m_rows = kRows;

	const int n = m_cols * m_rows;
	std::vector<uint8_t> wall(static_cast<size_t>(n) * 4u, 1);
	std::vector<uint8_t> seen(static_cast<size_t>(n), 0);

	auto idx = [&](int x, int z) { return z * m_cols + x; };
	auto inb = [&](int x, int z) { return x >= 0 && z >= 0 && x < m_cols && z < m_rows; };

	auto carve = [&](auto&& self, int x, int z) -> void {
		seen[static_cast<size_t>(idx(x, z))] = 1;
		int order[4] = { kN, kE, kS, kW };
		rng.shuffle(order, order + 4);
		for (int d : order) {
			int nx = x + kDx[d];
			int nz = z + kDz[d];
			if (!inb(nx, nz) || seen[static_cast<size_t>(idx(nx, nz))]) {
				continue;
			}
			wall[static_cast<size_t>(idx(x, z) * 4 + d)] = 0;
			wall[static_cast<size_t>(idx(nx, nz) * 4 + kOpp[d])] = 0;
			self(self, nx, nz);
		}
	};
	carve(carve, rng.uniformInt(0, m_cols - 1), rng.uniformInt(0, m_rows - 1));

	int extra = rng.uniformInt(10, 22);
	for (int i = 0; i < extra; ++i) {
		int x = rng.uniformInt(0, m_cols - 1);
		int z = rng.uniformInt(0, m_rows - 1);
		int d = rng.uniformInt(0, 3);
		int nx = x + kDx[d];
		int nz = z + kDz[d];
		if (!inb(nx, nz)) {
			continue;
		}
		wall[static_cast<size_t>(idx(x, z) * 4 + d)] = 0;
		wall[static_cast<size_t>(idx(nx, nz) * 4 + kOpp[d])] = 0;
	}

	const float originX = -m_cols * kCell * 0.5f;
	const float originZ = -m_rows * kCell * 0.5f;

	auto cellCenter = [&](int x, int z) {
		return Vector3(
			originX + (static_cast<float>(x) + 0.5f) * kCell,
			0.0f,
			originZ + (static_cast<float>(z) + 0.5f) * kCell);
	};

	Color carpet = Color(0.70f, 0.58f, 0.22f, 1.0f);

	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			Vector3 c = cellCenter(x, z);
			float stain = rng.bernoulli(0.18) ? 0.10f : 0.0f;
			Solid floor;
			floor.x = c.x;
			floor.y = -0.12f;
			floor.z = c.z;
			floor.w = kCell;
			floor.h = 0.24f;
			floor.d = kCell;
			floor.col = Color(carpet.x - stain, carpet.y - stain * 0.7f, carpet.z - stain * 0.3f, 1.0f);
			m_floors.push_back(floor);

			Color wc = MixYellow(rng, static_cast<float>(rng.uniformReal(0.0, 0.08)));
			if (wall[static_cast<size_t>(idx(x, z) * 4 + kN)]) {
				AddSolid(c.x, kHeight * 0.5f, c.z - kCell * 0.5f, kCell + kWallT, kHeight, kWallT, wc);
			}
			if (wall[static_cast<size_t>(idx(x, z) * 4 + kS)]) {
				AddSolid(c.x, kHeight * 0.5f, c.z + kCell * 0.5f, kCell + kWallT, kHeight, kWallT, MixYellow(rng, 0.02f));
			}
			if (wall[static_cast<size_t>(idx(x, z) * 4 + kW)]) {
				AddSolid(c.x - kCell * 0.5f, kHeight * 0.5f, c.z, kWallT, kHeight, kCell + kWallT, MixYellow(rng, 0.03f));
			}
			if (wall[static_cast<size_t>(idx(x, z) * 4 + kE)]) {
				AddSolid(c.x + kCell * 0.5f, kHeight * 0.5f, c.z, kWallT, kHeight, kCell + kWallT, MixYellow(rng, 0.01f));
			}

			if (rng.bernoulli(0.22)) {
				float px = c.x + static_cast<float>(rng.uniformReal(-1.6, 1.6));
				float pz = c.z + static_cast<float>(rng.uniformReal(-1.6, 1.6));
				AddSolid(px, 1.05f, pz, 0.55f, 2.1f, 0.55f, Color(0.62f, 0.55f, 0.30f, 1.0f));
			}
			if (rng.bernoulli(0.16)) {
				float hw = static_cast<float>(rng.uniformReal(1.6, 3.2));
				AddSolid(
					c.x + static_cast<float>(rng.uniformReal(-1.2, 1.2)),
					0.72f,
					c.z + static_cast<float>(rng.uniformReal(-1.2, 1.2)),
					hw, 1.45f, kWallT,
					Color(0.72f, 0.64f, 0.36f, 1.0f));
			}

			LightFixture light;
			light.x = c.x;
			light.z = c.z;
			light.phase = static_cast<float>(rng.uniformReal(0.0, 6.28));
			light.dead = rng.bernoulli(0.12);
			light.flicker = !light.dead && rng.bernoulli(0.28);
			m_lights.push_back(light);
		}
	}

	m_lookat = Vector3(0.0f, 0.4f, 0.0f);
	m_azimuth = 0.42f;
	m_elevation = 1.08f;
	m_radius = 64.0f;
}

void BackroomsScene::init()
{
	BoxDrawerInit();
	CylinderDrawerInit();
	Generate();
	m_timeSec = 0.0f;
	m_pause = {};
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void BackroomsScene::dispose()
{
	m_solids.clear();
	m_floors.clear();
	m_lights.clear();
	m_camera.Dispose();
}

void BackroomsScene::UpdateOverview(float dt)
{
	auto& input = CInputManager::GetInstance();
	ImGuiIO& io = ImGui::GetIO();

	float move = 22.0f * dt;
	if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
		move *= 2.2f;
	}

	Vector3 forward(sinf(m_azimuth), 0.0f, cosf(m_azimuth));
	Vector3 right(cosf(m_azimuth), 0.0f, -sinf(m_azimuth));

	if (input.IsKeyPressed(DIK_W) || input.IsKeyPressed(DIK_UP)) {
		m_lookat -= forward * move;
	}
	if (input.IsKeyPressed(DIK_S) || input.IsKeyPressed(DIK_DOWN)) {
		m_lookat += forward * move;
	}
	if (input.IsKeyPressed(DIK_D) || input.IsKeyPressed(DIK_RIGHT)) {
		m_lookat -= right * move;
	}
	if (input.IsKeyPressed(DIK_A) || input.IsKeyPressed(DIK_LEFT)) {
		m_lookat += right * move;
	}
	if (input.IsKeyPressed(DIK_E)) {
		m_lookat.y += move;
	}
	if (input.IsKeyPressed(DIK_Q)) {
		m_lookat.y -= move;
	}

	if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
		const GameSettings& opt = GameSettings::Get();
		float look = 0.008f * opt.mouseSensitivity;
		m_azimuth += io.MouseDelta.x * look;
		float dy = io.MouseDelta.y * look;
		m_elevation += opt.invertMouseY ? -dy : dy;
	}

	const float span = static_cast<float>((std::max)(m_cols, m_rows)) * kCell * 0.55f;
	m_lookat.x = std::clamp(m_lookat.x, -span, span);
	m_lookat.z = std::clamp(m_lookat.z, -span, span);
	m_lookat.y = std::clamp(m_lookat.y, 0.0f, 8.0f);
	m_elevation = std::clamp(m_elevation, 0.35f, 1.42f);
	m_radius = std::clamp(m_radius, 18.0f, 140.0f);
	ApplyOrbitCamera();
}

void BackroomsScene::ApplyOrbitCamera()
{
	Vector3 offset(
		sinf(m_azimuth) * cosf(m_elevation) * m_radius,
		sinf(m_elevation) * m_radius,
		cosf(m_azimuth) * cosf(m_elevation) * m_radius);
	m_camera.SetPosition(m_lookat + offset);
	m_camera.SetLookat(m_lookat);
	m_camera.Update();
}

void BackroomsScene::ApplyWheelZoom()
{
	ImGuiIO& io = ImGui::GetIO();
	if (io.WantCaptureMouse) {
		return;
	}
	m_radius -= io.MouseWheel * 4.0f;
	m_radius = std::clamp(m_radius, 18.0f, 140.0f);
	ApplyOrbitCamera();
}

void BackroomsScene::update(uint64_t deltatime)
{
	auto& input = CInputManager::GetInstance();
	if (PauseMenuHandleInput(m_pause)) {
		Renderer::SetClearColor(0.18f, 0.16f, 0.08f);
		return;
	}
	if (input.IsKeyTriggered(DIK_R)) {
		Generate();
	}

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;
	Renderer::SetClearColor(0.18f, 0.16f, 0.08f);
	UpdateOverview(dt);
}

void BackroomsScene::DrawWorld()
{
	LIGHT light{};
	light.Enable = TRUE;
	Vector4 dir(0.15f, -1.0f, 0.22f, 0.0f);
	dir.Normalize();
	light.Direction = dir;
	light.Diffuse = Color(0.92f, 0.84f, 0.42f, 1.0f);
	light.Ambient = Color(0.24f, 0.21f, 0.10f, 1.0f);
	Renderer::SetLight(light);

	m_camera.Draw();

	for (const Solid& s : m_floors) {
		BoxDrawerDraw(s.w, s.h, s.d, s.col, s.x, s.y, s.z);
	}
	for (const Solid& s : m_solids) {
		BoxDrawerDraw(s.w, s.h, s.d, s.col, s.x, s.y, s.z, s.emit);
	}

	for (const LightFixture& f : m_lights) {
		float glow = 0.55f;
		if (f.dead) {
			glow = 0.04f;
		}
		else if (f.flicker) {
			glow = 0.28f + 0.55f * (0.5f + 0.5f * sinf(m_timeSec * 11.0f + f.phase));
			if (sinf(m_timeSec * 37.0f + f.phase * 3.1f) > 0.82f) {
				glow *= 0.15f;
			}
		}
		Color emit(0.55f * glow, 0.50f * glow, 0.22f * glow, 1.0f);
		Color panel(0.86f, 0.82f, 0.62f, 1.0f);
		if (f.dead) {
			panel = Color(0.42f, 0.40f, 0.32f, 1.0f);
		}
		BoxDrawerDraw(2.4f, 0.08f, 0.55f, panel, f.x, kHeight - 0.08f, f.z, emit);
		CylinderDrawerDraw(0.06f, 0.22f, Color(0.55f, 0.52f, 0.40f, 1.0f), f.x - 1.05f, kHeight - 0.18f, f.z);
		CylinderDrawerDraw(0.06f, 0.22f, Color(0.55f, 0.52f, 0.40f, 1.0f), f.x + 1.05f, kHeight - 0.18f, f.z);
	}
}

void BackroomsScene::DrawHud()
{
	const float pad = 12.0f;
	float hudW = (std::min)(320.0f, static_cast<float>(Application::GetWidth()) - pad * 2.0f);
	ImGui::SetNextWindowBgAlpha(0.42f);
	ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(hudW, 110.0f), ImGuiCond_Always);
	ImGui::Begin("##BackroomsHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoMove);
	ImGui::TextColored(ImVec4(0.90f, 0.78f, 0.32f, 1.0f), "LEVEL 0");
	ImGui::Text("Seed  %llu", static_cast<unsigned long long>(m_seed));
	ImGui::TextUnformatted("WASD pan  RMB orbit  Wheel zoom");
	ImGui::TextUnformatted("R rebuild   Esc menu");
	ImGui::End();
}

void BackroomsScene::draw(uint64_t)
{
	if (!m_pause.open) {
		ApplyWheelZoom();
	}
	DrawWorld();
	DrawHud();
	PauseMenuDraw(m_pause);
}
