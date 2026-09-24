#include	"DojoScene.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"PauseMenu.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/WorldScanDrawer.h"
#include	"../system/GameSettings.h"
#include	"../system/collision.h"
#include	"../system/RunResult.h"
#include	"../Application.h"
#include	<algorithm>
#include	<cmath>
#include	<dinput.h>

namespace {
	constexpr float kPlayerW = 0.8f;
	constexpr float kPlayerD = 0.8f;
	constexpr float kDoorX = 18.0f;
	constexpr float kDoorY = 1.6f;
	constexpr float kDoorZ = 0.0f;
	constexpr float kPoleW = 1.2f;
	constexpr float kPoleH = 6.0f;
	constexpr float kPoleD = 1.2f;
	constexpr float kPoleY = 3.0f;
	constexpr float kPoleZ = 1.5f;
	const Vector3 kPolePos[2] = {
		Vector3(-10.0f, kPoleY, kPoleZ),
		Vector3(10.0f, kPoleY, kPoleZ),
	};

	constexpr float kWood0X = -5.5f;
	constexpr float kWood0Z = 0.4f;
	constexpr float kWood0W = 5.5f;
	constexpr float kWood0D = 4.2f;
	constexpr float kWood1X = 12.5f;
	constexpr float kWood1Z = 0.6f;
	constexpr float kWood1W = 4.8f;
	constexpr float kWood1D = 4.4f;
	constexpr float kWoodY = 1.0f;
	constexpr float kWoodH = 2.2f;

	constexpr float kTileX = 7.6f;
	constexpr float kTileZ = 0.15f;
	constexpr float kTileW = 1.5f;
	constexpr float kTileD = 1.5f;

	constexpr float kCoverX = 5.0f;
	constexpr float kCoverY = 2.9f;
	constexpr float kCoverZ = 3.95f;
	constexpr float kCoverW = 3.6f;
	constexpr float kCoverH = 5.4f;
	constexpr float kCoverD = 0.35f;

	constexpr float kRingLife = 0.35f;
	constexpr float kScanDuration = 2.2f;
}

void DojoScene::init() 
{
	BoxDrawerInit();
	WorldScanDrawerInit();
	m_timeSec = 0.0f;
	m_camX = -12.0f;
	m_camKick = 0.0f;
	m_hintSec = 0.0f;
	m_tileStand = 0.0f;
	m_stepCool = 0.0f;
	m_debug = false;
	m_noisy = false;
	m_hidden = false;
	m_pause = {};
	m_tileFired = false;
	m_scanCool = 0.0f;
	m_scanAge = -1.0f;
	m_scanLive = false;
	m_scan.color = Color(0.22f, 0.95f, 1.0f, 1.0f);
	m_scan.thickness = 1.6f;
	m_scan.power = 2.2f;
	m_scan.interiorStrength = 0.07f;
	for (int i = 0; i < 5; ++i) {
		m_rings[i].live = false;
	}

	m_camera.SetPosition(Vector3(m_camX, 8.2f, -26.0f));
	m_camera.SetLookat(Vector3(m_camX, 2.2f, 1.0f));
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();

	m_ninja = std::make_unique<ninja>(this);
	m_ninja->init();
	m_guard = std::make_unique<guard>(this);
	m_guard->init();
}

bool DojoScene::OverlapPlayer(float x, float y, float z, float w, float h, float d) const
{
	if (!m_ninja) {
		return false;
	}
	Vector3 p = m_ninja->getPos();
	GM31::GE::Collision::BoundingBoxAABB playerBox =
		GM31::GE::Collision::SetAABB(p, kPlayerW, m_ninja->getHeight(), kPlayerD);
	GM31::GE::Collision::BoundingBoxAABB other =
		GM31::GE::Collision::SetAABB(Vector3(x, y, z), w, h, d);
	return GM31::GE::Collision::CollisionAABB(playerBox, other);
}

void DojoScene::SpawnStep(float x, float z)
{
	for (int i = 0; i < 5; ++i) {
		if (!m_rings[i].live) {
			m_rings[i].x = x;
			m_rings[i].z = z;
			m_rings[i].age = 0.0f;
			m_rings[i].live = true;
			return;
		}
	}
	m_rings[0].x = x;
	m_rings[0].z = z;
	m_rings[0].age = 0.0f;
	m_rings[0].live = true;
}

void DojoScene::CheckFinish() 
{
	if (!m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	Vector3 g = m_guard->getPos();

	GM31::GE::Collision::BoundingBoxAABB playerBox =
		GM31::GE::Collision::SetAABB(p, kPlayerW, m_ninja->getHeight(), kPlayerD);
	GM31::GE::Collision::BoundingBoxAABB guardBox =
		GM31::GE::Collision::SetAABB(g, 0.9f, 1.8f, 0.9f);
	GM31::GE::Collision::BoundingBoxAABB doorBox =
		GM31::GE::Collision::SetAABB(
			Vector3(kDoorX, kDoorY, kDoorZ), 1.6f, 3.2f, 2.5f);

	RunResult result;
	result.timeSec = m_timeSec;

	if (GM31::GE::Collision::CollisionAABB(playerBox, guardBox)) {
		result.cleared = false;
		result.reason = "Touched the guard";
		RunResultData::Set(result);
		SceneManager::Request("ResultScene");
		return;
	}

	if (!m_hidden && m_guard->IsSpotted(p)) {
		result.cleared = false;
		result.reason = "Spotted";
		RunResultData::Set(result);
		SceneManager::Request("ResultScene");
		return;
	}

	if (GM31::GE::Collision::CollisionAABB(playerBox, doorBox)) {
		result.cleared = true;
		result.reason = "Reached the door";
		RunResultData::Set(result);
		SceneManager::Request("ResultScene");
	}
}

void DojoScene::ResolveSolid() 
{
	if (!m_ninja) {
		return;
	}

	Vector3 pos = m_ninja->getPos();
	float h = m_ninja->getHeight();

	auto PushOut = [&](const Vector3& center, float w, float hh, float d) {
		GM31::GE::Collision::BoundingBoxAABB playerBox =
			GM31::GE::Collision::SetAABB(pos, kPlayerW, h, kPlayerD);
		GM31::GE::Collision::BoundingBoxAABB solidBox =
			GM31::GE::Collision::SetAABB(center, w, hh, d);
		if (!GM31::GE::Collision::CollisionAABB(playerBox, solidBox)) {
			return;
		}
		float overlapX = (std::min)(playerBox.max.x - solidBox.min.x, solidBox.max.x - playerBox.min.x);
		float overlapZ = (std::min)(playerBox.max.z - solidBox.min.z, solidBox.max.z - playerBox.min.z);
		if (overlapX < overlapZ) {
			if (pos.x < center.x) {
				pos.x -= overlapX + 0.01f;
			}
			else {
				pos.x += overlapX + 0.01f;
			}
		}
		else {
			if (pos.z < center.z) {
				pos.z -= overlapZ + 0.01f;
			}
			else {
				pos.z += overlapZ + 0.01f;
			}
		}
	};

	for (int i = 0; i < 2; ++i) {
		PushOut(kPolePos[i], kPoleW, kPoleH, kPoleD);
	}
	PushOut(Vector3(kCoverX, kCoverY, kCoverZ), kCoverW, kCoverH, kCoverD);
	m_ninja->setPosition(pos);
}

void DojoScene::UpdateNoise(float dt)
{
	m_noisy = false;
	if (!m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	bool onWood =
		OverlapPlayer(kWood0X, kWoodY, kWood0Z, kWood0W, kWoodH, kWood0D) ||
		OverlapPlayer(kWood1X, kWoodY, kWood1Z, kWood1W, kWoodH, kWood1D);

	bool loudWalk = onWood && m_ninja->isMoving() && !m_ninja->isCrouching();
	if (loudWalk) {
		m_noisy = true;
		m_guard->Hear(p.x);
		m_camKick = 1.0f;
		m_stepCool -= dt;
		if (m_stepCool <= 0.0f) {
			SpawnStep(p.x, p.z);
			m_stepCool = 0.16f;
		}
	}
	else {
		m_stepCool = 0.0f;
	}

	bool onTile = OverlapPlayer(kTileX, 1.0f, kTileZ, kTileW, 2.0f, kTileD);
	if (onTile) {
		m_tileStand += dt;
		if (m_tileStand > 0.45f && !m_tileFired) {
			m_tileFired = true;
			m_noisy = true;
			m_guard->Hear(p.x);
			m_camKick = 1.0f;
			SpawnStep(p.x, p.z);
		}
	}
	else {
		m_tileStand = 0.0f;
		m_tileFired = false;
	}

	for (int i = 0; i < 5; ++i) {
		if (!m_rings[i].live) {
			continue;
		}
		m_rings[i].age += dt;
		if (m_rings[i].age > kRingLife) {
			m_rings[i].live = false;
		}
	}
}

void DojoScene::TryCastScan()
{
	if (m_scanLive || m_scanCool > 0.0f || !m_ninja) {
		return;
	}

	auto& input = CInputManager::GetInstance();
	if (!input.IsKeyTriggered(DIK_SPACE)) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	m_scanLive = true;
	m_scanAge = 0.0f;
	m_scanOrigin = Vector3(p.x, 0.05f, p.z);
	m_scanCool = GameSettings::Get().scanCooldown;
	m_noisy = true;
	m_camKick = 1.0f;
	if (m_guard) {
		m_guard->Hear(p.x);
	}
}

void DojoScene::UpdateScan(float dt)
{
	if (m_scanCool > 0.0f) {
		m_scanCool -= dt;
		if (m_scanCool < 0.0f) {
			m_scanCool = 0.0f;
		}
	}

	if (!m_scanLive) {
		return;
	}

	m_scanAge += dt;
	if (m_scanAge >= kScanDuration) {
		m_scanLive = false;
		m_scanAge = -1.0f;
	}
}

void DojoScene::DrawScan()
{
	if (!m_scanLive || m_scanAge < 0.0f) {
		return;
	}

	float t = std::clamp(m_scanAge / kScanDuration, 0.0f, 1.0f);
	float grow = 1.0f - (1.0f - t) * (1.0f - t);
	WorldScanParams drawParams = m_scan;
	drawParams.color.w = 1.0f - t;
	WorldScanDrawerDraw(
		grow * GameSettings::Get().scanMaxRadius,
		m_scanOrigin.x,
		m_scanOrigin.y,
		m_scanOrigin.z,
		drawParams);
}

void DojoScene::update(uint64_t deltatime) 
{
	auto& input = CInputManager::GetInstance();
	if (PauseMenuHandleInput(m_pause)) {
		return;
	}

	if (input.IsKeyTriggered(DIK_F1)) {
		m_debug = !m_debug;
	}

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;
	m_hintSec += dt;
	m_camKick = (std::max)(0.0f, m_camKick - dt * 2.2f);

	Renderer::SetClearColor(0.055f, 0.06f, 0.11f);

	if (m_ninja) {
		m_ninja->update(deltatime);
		ResolveSolid();
	}

	m_hidden = false;
	if (m_ninja) {
		Vector3 p = m_ninja->getPos();
		if (fabsf(p.x - kCoverX) < 2.05f && p.z > 3.70f) {
			m_hidden = true;
		}
	}

	UpdateNoise(dt);
	UpdateScan(dt);
	TryCastScan();

	if (m_guard && m_ninja) {
		m_guard->SetPlayerPos(m_ninja->getPos());
		m_guard->update(deltatime);
	}

	if (m_ninja) {
		float targetX = m_ninja->getPos().x;
		targetX = (std::max)(-14.0f, (std::min)(16.0f, targetX));
		m_camX += (targetX - m_camX) * (1.0f - expf(-dt * 4.0f));
		float kickZ = m_camKick * 1.6f;
		m_camera.SetPosition(Vector3(m_camX, 8.3f, -26.5f + kickZ * 0.4f));
		m_camera.SetLookat(Vector3(m_camX, 2.15f, 1.0f + kickZ * 0.35f));
	}
	m_camera.Update();

	CheckFinish();
}

void DojoScene::DrawSet()
{
	float pulse = 0.55f + 0.45f * (sinf(m_timeSec * 5.0f) * 0.5f + 0.5f);
	Color woodCol(0.62f * pulse + 0.18f, 0.10f, 0.08f, 1.0f);
	BoxDrawerDraw(kWood0W, 0.12f, kWood0D, woodCol, kWood0X, 0.04f, kWood0Z);
	BoxDrawerDraw(kWood1W, 0.12f, kWood1D, woodCol, kWood1X, 0.04f, kWood1Z);

	float tilePulse = m_tileStand > 0.0f ? 0.4f + m_tileStand : 0.22f;
	BoxDrawerDraw(
		kTileW, 0.08f, kTileD,
		Color(0.55f + tilePulse * 0.3f, 0.42f, 0.18f, 1.0f),
		kTileX, 0.06f, kTileZ);

	BoxDrawerDraw(0.22f, 3.2f, 1.05f, Color(0.18f, 0.42f, 0.24f, 1.0f), kDoorX - 0.45f, kDoorY, -0.35f, Color(0.04f, 0.12f, 0.05f, 1.0f));
	BoxDrawerDraw(0.22f, 3.2f, 1.05f, Color(0.22f, 0.50f, 0.28f, 1.0f), kDoorX + 0.40f, kDoorY, 0.45f, Color(0.05f, 0.16f, 0.06f, 1.0f));

	for (int i = 0; i < 5; ++i) {
		if (!m_rings[i].live) {
			continue;
		}
		float t = m_rings[i].age / kRingLife;
		float s = 0.6f + t * 2.4f;
		float a = 1.0f - t;
		BoxDrawerDraw(
			s, 0.05f, s,
			Color(0.95f * a, 0.75f * a, 0.25f * a, 1.0f),
			m_rings[i].x, 0.12f, m_rings[i].z,
			Color(0.45f * a, 0.28f * a, 0.04f * a, 1.0f));
	}
}

void DojoScene::DrawHud()
{
	const float pad = 12.0f;
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	float hudW = (std::min)(280.0f, sw - pad * 2.0f);
	ImGui::SetNextWindowBgAlpha(0.55f);
	ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(hudW, 130.0f), ImGuiCond_Always);
	ImGui::Begin("##DojoHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);
	ImGui::Text("Time  %.1f", m_timeSec);
	if (m_hidden) {
		ImGui::TextColored(ImVec4(0.45f, 0.85f, 1.0f, 1.0f), "HIDDEN");
	}
	else if (m_guard && m_guard->IsAlert()) {
		ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.15f, 1.0f), "ALERT");
	}
	else if (m_noisy) {
		ImGui::TextColored(ImVec4(1.0f, 0.28f, 0.18f, 1.0f), "NOISY");
	}
	else {
		ImGui::TextColored(ImVec4(0.65f, 0.65f, 0.60f, 1.0f), "QUIET");
	}

	if (m_scanCool <= 0.0f && !m_scanLive) {
		ImGui::TextColored(ImVec4(0.35f, 0.95f, 1.0f, 1.0f), "SCAN  READY");
		ImGui::ProgressBar(1.0f, ImVec2(-1.0f, 0.0f), " ");
	}
	else {
		float remain = m_scanCool;
		float filled = 1.0f - std::clamp(remain / GameSettings::Get().scanCooldown, 0.0f, 1.0f);
		ImGui::TextColored(ImVec4(0.72f, 0.72f, 0.68f, 1.0f), "SCAN  %.1f", remain);
		ImGui::ProgressBar(filled, ImVec2(-1.0f, 0.0f), " ");
	}
	ImGui::End();

	if (GameSettings::Get().showHints && m_hintSec < 6.0f) {
		float w = (std::min)(760.0f, sw - pad * 2.0f);
		ImGui::SetNextWindowPos(ImVec2(sw * 0.5f, sh - pad), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
		ImGui::SetNextWindowSize(ImVec2(w, 0.0f), ImGuiCond_Always);
		ImGui::Begin("##DojoHint", nullptr,
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoNav |
			ImGuiWindowFlags_NoMove);
		MenuDrawCentered("Stay near the camera. Wood sings. Shift crouch. Space scan. Esc menu.", ImVec4(0.82f, 0.78f, 0.62f, 1.0f));
		ImGui::End();
	}
}

void DojoScene::draw(uint64_t deltatime) 
{
	float alert01 = 0.0f;
	if (m_guard && m_guard->IsAlert()) {
		alert01 = 1.0f;
	}
	float noise01 = 0.0f;
	if (m_noisy) {
		noise01 = 1.0f;
	}
	if (m_camKick > noise01) {
		noise01 = m_camKick;
	}
	ApplyMoonLight(alert01, noise01);

	m_camera.Draw();
	DrawNightHall();
	DrawSet();

	if (m_guard) {
		m_guard->draw(deltatime);
	}

	if (m_ninja) {
		m_ninja->draw(deltatime);
	}

	DrawScan();
	DrawHud();
	PauseMenuDraw(m_pause);
}

void DojoScene::dispose() 
{
	if (m_ninja) {
		m_ninja->dispose();
		m_ninja.reset();
	}
	if (m_guard) {
		m_guard->dispose();
		m_guard.reset();
	}
	WorldScanDrawerDispose();
	m_camera.Dispose();
}
