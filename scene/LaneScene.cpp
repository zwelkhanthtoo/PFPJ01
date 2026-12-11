#include "LaneScene.h"
#include "PlayerMesh.h"
#include "LaneDemo.h"
#include "NightLight.h"
#include "../system/BoxDrawer.h"
#include "../system/CylinderDrawer.h"
#include "../system/Inputmanager.h"
#include "../system/RandomEngine.h"
#include "../system/RunResult.h"
#include "../system/collision.h"
#include "../system/imgui/imgui.h"
#include "../system/renderer.h"
#include "../system/scenemanager.h"
#include "../Application.h"
#include <algorithm>
#include <cmath>
#include <dinput.h>
#include <stdio.h>

namespace {
	constexpr int kCols = 5;
	constexpr int kRows = 5;
	constexpr int kLaneRow = 2;
	constexpr float kCell = 6.2f;
	constexpr float kWallT = 0.38f;
	constexpr float kWallH = 2.8f;
	constexpr float kHearWood = 16.0f;
	constexpr float kHearTile = 20.0f;
	constexpr float kHearScan = 28.0f;
	constexpr float kScanDuration = 1.35f;
	constexpr float kScanCooldown = 3.2f;
	constexpr float kScanRadius = 18.0f;
	constexpr float kRingLife = 0.4f;
	constexpr float kSightLen = 13.0f;
	constexpr float kCrouchSight = 8.0f;
	constexpr float kCrouchDuck = 2.2f;
	constexpr float kSightHalf = 0.55f;
	constexpr float kPi = 3.14159265f;

	bool SegmentHitsAabbXZ(
		float x0, float z0, float x1, float z1,
		float minX, float maxX, float minZ, float maxZ)
	{
		float dx = x1 - x0;
		float dz = z1 - z0;
		float t0 = 0.0f;
		float t1 = 1.0f;
		auto Clip = [&](float p, float q) {
			if (fabsf(p) < 1.0e-6f) {
				return q >= 0.0f;
			}
			float r = q / p;
			if (p < 0.0f) {
				if (r > t1) {
					return false;
				}
				if (r > t0) {
					t0 = r;
				}
			}
			else {
				if (r < t0) {
					return false;
				}
				if (r < t1) {
					t1 = r;
				}
			}
			return true;
		};
		if (!Clip(-dx, x0 - minX) || !Clip(dx, maxX - x0)) {
			return false;
		}
		if (!Clip(-dz, z0 - minZ) || !Clip(dz, maxZ - z0)) {
			return false;
		}
		return t0 <= t1;
	}

	float SegmentEntryT(
		float x0, float z0, float x1, float z1,
		float minX, float maxX, float minZ, float maxZ)
	{
		float dx = x1 - x0;
		float dz = z1 - z0;
		float t0 = 0.0f;
		float t1 = 1.0f;
		auto Clip = [&](float p, float q) {
			if (fabsf(p) < 1.0e-6f) {
				return q >= 0.0f;
			}
			float r = q / p;
			if (p < 0.0f) {
				if (r > t1) {
					return false;
				}
				if (r > t0) {
					t0 = r;
				}
			}
			else {
				if (r < t0) {
					return false;
				}
				if (r < t1) {
					t1 = r;
				}
			}
			return true;
		};
		if (!Clip(-dx, x0 - minX) || !Clip(dx, maxX - x0)) {
			return -1.0f;
		}
		if (!Clip(-dz, z0 - minZ) || !Clip(dz, maxZ - z0)) {
			return -1.0f;
		}
		if (t0 > t1) {
			return -1.0f;
		}
		return t0;
	}
}

int LaneScene::Index(int x, int z) const
{
	return z * m_cols + x;
}

bool LaneScene::InBounds(int x, int z) const
{
	return x >= 0 && z >= 0 && x < m_cols && z < m_rows;
}

Vector3 LaneScene::CellCenter(int x, int z) const
{
	float originX = -m_cols * kCell * 0.5f;
	float originZ = -m_rows * kCell * 0.5f;
	return Vector3(
		originX + (static_cast<float>(x) + 0.5f) * kCell,
		0.0f,
		originZ + (static_cast<float>(z) + 0.5f) * kCell);
}

void LaneScene::CellAt(float x, float z, int& cx, int& cz) const
{
	float originX = -m_cols * kCell * 0.5f;
	float originZ = -m_rows * kCell * 0.5f;
	cx = static_cast<int>(floorf((x - originX) / kCell));
	cz = static_cast<int>(floorf((z - originZ) / kCell));
	cx = std::clamp(cx, 0, m_cols - 1);
	cz = std::clamp(cz, 0, m_rows - 1);
}

const LaneScene::Cell* LaneScene::CellPtr(float x, float z) const
{
	int cx = 0;
	int cz = 0;
	CellAt(x, z, cx, cz);
	return &m_cells[static_cast<size_t>(Index(cx, cz))];
}

float LaneScene::LampGlow(const Cell& cell) const
{
	if (cell.lamp == LampKind::Dead) {
		return 0.05f;
	}
	if (cell.lamp == LampKind::Solid) {
		return 0.9f;
	}
	float s = sinf(m_timeSec * 11.0f + cell.phase);
	float glow = 0.22f + 0.62f * (0.5f + 0.5f * s);
	if (sinf(m_timeSec * 37.0f + cell.phase * 3.1f) > 0.82f) {
		glow *= 0.12f;
	}
	return glow;
}

bool LaneScene::EarOpen(const Cell& cell) const
{
	if (cell.lamp == LampKind::Dead) {
		return false;
	}
	if (cell.lamp == LampKind::Solid) {
		return true;
	}
	float s = sinf(m_timeSec * 11.0f + cell.phase);
	if (sinf(m_timeSec * 37.0f + cell.phase * 3.1f) > 0.82f) {
		return false;
	}
	return s > 0.05f;
}

void LaneScene::Generate()
{
	m_cols = kCols;
	m_rows = kRows;
	m_laneRow = kLaneRow;
	m_cells.assign(static_cast<size_t>(m_cols * m_rows), Cell{});

	RandomEngine rng;
	rng.reseedFromEntropy();
	m_seed = rng.seedValue();

	const int n = m_cols * m_rows;
	std::vector<uint8_t> seen(static_cast<size_t>(n), 0);
	auto idx = [&](int x, int z) { return z * m_cols + x; };

	auto carve = [&](auto&& self, int x, int z) -> void {
		seen[static_cast<size_t>(idx(x, z))] = 1;
		int order[4] = { 0, 1, 2, 3 };
		for (int i = 3; i > 0; --i) {
			int j = rng.uniformInt(0, i);
			std::swap(order[i], order[j]);
		}
		const int dx[4] = { 0, 1, 0, -1 };
		const int dz[4] = { -1, 0, 1, 0 };
		for (int d : order) {
			int nx = x + dx[d];
			int nz = z + dz[d];
			if (!InBounds(nx, nz) || seen[static_cast<size_t>(idx(nx, nz))]) {
				continue;
			}
			Cell& a = m_cells[static_cast<size_t>(idx(x, z))];
			Cell& b = m_cells[static_cast<size_t>(idx(nx, nz))];
			if (d == 0) {
				a.wallN = false;
				b.wallS = false;
			}
			else if (d == 1) {
				a.wallE = false;
				b.wallW = false;
			}
			else if (d == 2) {
				a.wallS = false;
				b.wallN = false;
			}
			else {
				a.wallW = false;
				b.wallE = false;
			}
			self(self, nx, nz);
		}
	};
	carve(carve, 0, 0);

	for (int x = 0; x < m_cols - 1; ++x) {
		Cell& a = m_cells[static_cast<size_t>(Index(x, m_laneRow))];
		Cell& b = m_cells[static_cast<size_t>(Index(x + 1, m_laneRow))];
		a.wallE = false;
		b.wallW = false;
	}

	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			bool spawn = (x == 0 && z == 0);
			bool door = (x == m_cols - 1 && z == m_laneRow);
			bool lane = (z == m_laneRow);

			if (spawn || door) {
				cell.floor = FloorKind::Stone;
				cell.lamp = LampKind::Dead;
			}
			else if (lane) {
				cell.floor = FloorKind::Wood;
				cell.lamp = (x % 2 == 1) ? LampKind::Solid : LampKind::Flicker;
				cell.phase = static_cast<float>(rng.uniformReal(0.0, 6.28));
			}
			else {
				int roll = rng.uniformInt(0, 99);
				if (roll < 28) {
					cell.floor = FloorKind::Tile;
				}
				else if (roll < 70) {
					cell.floor = FloorKind::Wood;
				}
				else {
					cell.floor = FloorKind::Stone;
				}
				int lamp = rng.uniformInt(0, 99);
				if (lamp < 18) {
					cell.lamp = LampKind::Dead;
				}
				else if (lamp < 48) {
					cell.lamp = LampKind::Flicker;
				}
				else {
					cell.lamp = LampKind::Solid;
				}
				cell.phase = static_cast<float>(rng.uniformReal(0.0, 6.28));
				if (rng.uniformInt(0, 99) < 16) {
					cell.wood = true;
				}
				else if (rng.uniformInt(0, 99) < 14) {
					cell.paper = true;
				}
			}
		}
	}

	RebuildBlocks();
}

void LaneScene::OpenEast(int x, int z)
{
	if (!InBounds(x, z) || !InBounds(x + 1, z)) {
		return;
	}
	m_cells[static_cast<size_t>(Index(x, z))].wallE = false;
	m_cells[static_cast<size_t>(Index(x + 1, z))].wallW = false;
}

void LaneScene::OpenBetweenRows(int x, int zLow)
{
	if (!InBounds(x, zLow) || !InBounds(x, zLow + 1)) {
		return;
	}
	m_cells[static_cast<size_t>(Index(x, zLow))].wallS = false;
	m_cells[static_cast<size_t>(Index(x, zLow + 1))].wallN = false;
}

void LaneScene::BuildDemo()
{
	m_seed = 0;
	m_spawnCol = 0;
	m_spawnRow = 0;
	m_guardStartCol = 0;
	m_hasSecond = false;
	m_southCol = 4;
	m_southRow = 0;

	int cols = 5;
	int rows = 3;
	int lane = 1;
	if (m_demo == LaneDemo::Paper) {
		rows = 4;
		lane = 2;
	}
	else if (m_demo == LaneDemo::Chain) {
		lane = 2;
	}

	m_cols = cols;
	m_rows = rows;
	m_laneRow = lane;
	m_cells.assign(static_cast<size_t>(cols * rows), Cell{});

	for (int z = 0; z < rows; ++z) {
		for (int x = 0; x < cols - 1; ++x) {
			OpenEast(x, z);
		}
	}

	auto wood = [&](int x, int z, bool solid) {
		Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
		cell.floor = FloorKind::Wood;
		cell.lamp = solid ? LampKind::Solid : LampKind::Dead;
	};

	if (m_demo == LaneDemo::StareFirst) {
		wood(0, lane, true);
		wood(3, lane, true);
		OpenBetweenRows(cols - 1, 0);
	}
	else if (m_demo == LaneDemo::HearRow) {
		wood(2, 0, true);
		OpenBetweenRows(2, 0);
		m_guardStartCol = 4;
	}
	else if (m_demo == LaneDemo::Mirror) {
		wood(3, lane, true);
		m_cells[static_cast<size_t>(Index(3, lane))].mirror = true;
		OpenBetweenRows(cols - 1, 0);
	}
	else if (m_demo == LaneDemo::BreakLamp) {
		wood(2, 0, true);
		wood(0, lane, true);
		OpenBetweenRows(cols - 1, 0);
	}
	else if (m_demo == LaneDemo::Paper) {
		for (int x = 1; x <= 3; ++x) {
			wood(x, 0, true);
			m_cells[static_cast<size_t>(Index(x, 1))].paper = true;
		}
		wood(2, lane, true);
		OpenBetweenRows(cols - 1, 0);
		OpenBetweenRows(cols - 1, 1);
	}
	else if (m_demo == LaneDemo::Chain) {
		m_spawnRow = 1;
		m_hasSecond = true;
		m_southCol = 4;
		m_southRow = 0;
		wood(2, 1, true);
		OpenBetweenRows(cols - 1, 1);
	}

	RebuildBlocks();
}

void LaneScene::RebuildBlocks()
{
	m_blocks.clear();
	auto add = [&](float x, float y, float z, float w, float h, float d, bool body, bool sight) {
		Block block;
		block.x = x;
		block.y = y;
		block.z = z;
		block.w = w;
		block.h = h;
		block.d = d;
		block.body = body;
		block.sight = sight;
		m_blocks.push_back(block);
	};

	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			const Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			Vector3 c = CellCenter(x, z);
			if (cell.wallN) {
				add(c.x, kWallH * 0.5f, c.z - kCell * 0.5f, kCell + kWallT, kWallH, kWallT, true, true);
			}
			if (cell.wallW) {
				add(c.x - kCell * 0.5f, kWallH * 0.5f, c.z, kWallT, kWallH, kCell + kWallT, true, true);
			}
			if (x == m_cols - 1 && cell.wallE) {
				add(c.x + kCell * 0.5f, kWallH * 0.5f, c.z, kWallT, kWallH, kCell + kWallT, true, true);
			}
			if (z == m_rows - 1 && cell.wallS) {
				add(c.x, kWallH * 0.5f, c.z + kCell * 0.5f, kCell + kWallT, kWallH, kWallT, true, true);
			}
			if (cell.wood) {
				add(c.x, 1.15f, c.z, 1.15f, 2.3f, 1.15f, true, true);
			}
		}
	}
}

void LaneScene::init()
{
	BoxDrawerInit();
	CylinderDrawerInit();
	WorldScanDrawerInit();
	EnsurePlayerMesh();
	m_demo = LaneDemoSelect::Current();
	m_hasSecond = false;
	m_spawnCol = 0;
	m_spawnRow = 0;
	m_guardStartCol = 0;
	if (m_demo == LaneDemo::None) {
		Generate();
	}
	else {
		BuildDemo();
	}

	Vector3 spawn = CellCenter(m_spawnCol, m_spawnRow);
	Vector3 lane = CellCenter(m_guardStartCol, m_laneRow);
	Vector3 door = CellCenter(m_cols - 1, m_laneRow);

	m_timeSec = 0.0f;
	m_playerX = spawn.x;
	m_playerZ = spawn.z;
	m_playerYaw = 1.5707963f;
	m_crouch = false;
	m_moving = false;
	m_aimMode = false;
	m_aimX = spawn.x;
	m_aimZ = spawn.z;
	m_guardX = lane.x;
	m_guardZ = lane.z;
	m_guardYaw = 0.0f;
	m_patrolGoal = door.x;
	m_pauseSec = 0.0f;
	m_lookSec = 0.0f;
	m_noiseX = lane.x;
	m_noiseZ = lane.z;
	m_suspect = 0.0f;
	m_mode = GuardMode::Patrol;
	m_savedHear = false;
	m_savedOffLane = false;
	m_offLaneSeek = false;
	m_strikeUsed = false;
	m_tornAlert = false;
	m2_mode = GuardMode::Patrol;
	m2_pause = 0.0f;
	m2_look = 0.0f;
	m2_yaw = kPi;
	if (m_hasSecond) {
		Vector3 south = CellCenter(m_southCol, m_southRow);
		Vector3 southFar = CellCenter(0, m_southRow);
		m2_x = south.x;
		m2_z = south.z;
		m2_noiseX = south.x;
		m2_goal = southFar.x;
	}
	m_stepCool = 0.0f;
	m_tileStand = 0.0f;
	m_tileFired = false;
	m_scanCool = 0.0f;
	m_scanAge = -1.0f;
	m_scanLive = false;
	m_footCalls = 0;
	m_scanBaits = 0;
	m_scanCount = 0;
	m_hadLook = false;
	m_lookMiss = 0.0f;
	m_noisy = false;
	m_pause = {};
	for (int i = 0; i < 5; ++i) {
		m_rings[i].live = false;
	}

	m_scan.color = Color(0.22f, 0.95f, 1.0f, 1.0f);
	m_scan.thickness = 1.6f;
	m_scan.power = 2.2f;
	m_scan.interiorStrength = 0.07f;

	m_lookX = m_playerX;
	m_lookZ = m_playerZ;
	m_camX = m_playerX - 14.0f;
	m_camY = 18.0f;
	m_camZ = m_playerZ - 16.0f;
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.SetPosition(Vector3(m_camX, m_camY, m_camZ));
	m_camera.SetLookat(Vector3(m_lookX, 1.2f, m_lookZ));
	m_camera.Init();
}

void LaneScene::dispose()
{
	WorldScanDrawerDispose();
	m_camera.Dispose();
}

void LaneScene::SpawnRing(float x, float z)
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

bool LaneScene::PaperBetween(float x0, float z0, float x1, float z1) const
{
	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			const Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			if (!cell.paper) {
				continue;
			}
			Vector3 c = CellCenter(x, z);
			float minX = (std::min)(x0, x1) - kCell * 0.35f;
			float maxX = (std::max)(x0, x1) + kCell * 0.35f;
			float minZ = (std::min)(z0, z1);
			float maxZ = (std::max)(z0, z1);
			if (c.x >= minX && c.x <= maxX && c.z >= minZ && c.z <= maxZ) {
				return true;
			}
		}
	}
	return false;
}

float LaneScene::MirrorX(float x, float z) const
{
	const Cell* cell = CellPtr(x, z);
	if (!cell || !cell->mirror) {
		return x;
	}
	Vector3 west = CellCenter(0, m_laneRow);
	Vector3 east = CellCenter(m_cols - 1, m_laneRow);
	return west.x + east.x - x;
}

void LaneScene::CommitHear(float x, float z, bool fromFeet, bool offLane)
{
	Vector3 west = CellCenter(0, m_laneRow);
	Vector3 east = CellCenter(m_cols - 1, m_laneRow);
	m_noiseX = std::clamp(x, west.x, east.x);
	m_noiseZ = z;
	m_offLaneSeek = offLane;
	m_mode = GuardMode::Seek;
	m_lookSec = 0.0f;
	if (fromFeet) {
		m_footCalls += 1;
	}
	else {
		m_scanBaits += 1;
	}
}

void LaneScene::Hear(float x, float z, float radius, bool fromFeet)
{
	if (m_demo == LaneDemo::Paper && PaperBetween(x, z, m_guardX, m_guardZ)) {
		radius *= 0.5f;
	}

	float dx = x - m_guardX;
	float dz = z - m_guardZ;
	if (dx * dx + dz * dz > radius * radius) {
		return;
	}

	if (m_demo == LaneDemo::Mirror) {
		x = MirrorX(x, z);
	}

	bool hold = m_mode == GuardMode::Look
		&& (m_demo == LaneDemo::StareFirst || m_demo == LaneDemo::HearRow);
	if (hold) {
		m_savedHear = true;
		m_savedX = x;
		m_savedZ = z;
		m_savedFeet = fromFeet;
		m_savedOffLane = (m_demo == LaneDemo::HearRow);
		return;
	}

	CommitHear(x, z, fromFeet, false);
}

void LaneScene::ReleaseSavedHear()
{
	if (!m_savedHear) {
		m_mode = GuardMode::Patrol;
		m_offLaneSeek = false;
		return;
	}
	float x = m_savedX;
	float z = m_savedZ;
	bool feet = m_savedFeet;
	bool offLane = m_savedOffLane;
	m_savedHear = false;
	m_savedOffLane = false;
	CommitHear(x, z, feet, offLane);
}

void LaneScene::RelightStruck()
{
	if (m_demo != LaneDemo::BreakLamp) {
		return;
	}
	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			if (!cell.struck) {
				continue;
			}
			Vector3 c = CellCenter(x, z);
			if (fabsf(c.x - m_guardX) < kCell * 0.55f) {
				cell.lamp = LampKind::Solid;
				cell.struck = false;
			}
		}
	}
}

void LaneScene::RipPaper()
{
	if (m_demo != LaneDemo::Paper || m_mode != GuardMode::Seek) {
		return;
	}
	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			if (!cell.paper) {
				continue;
			}
			Vector3 c = CellCenter(x, z);
			if (fabsf(c.x - m_guardX) < 0.75f) {
				cell.paper = false;
				m_tornAlert = true;
			}
		}
	}
}

void LaneScene::TryStrike()
{
	if (m_demo != LaneDemo::BreakLamp || m_strikeUsed) {
		return;
	}
	int cx = 0;
	int cz = 0;
	CellAt(m_playerX, m_playerZ, cx, cz);
	Cell& cell = m_cells[static_cast<size_t>(Index(cx, cz))];
	if (cell.lamp == LampKind::Dead) {
		return;
	}
	cell.lamp = LampKind::Dead;
	cell.struck = true;
	m_strikeUsed = true;
	m_noisy = true;
	SpawnRing(m_playerX, m_playerZ);
	Hear(m_playerX, m_playerZ, kHearScan, false);
}

void LaneScene::BeginLook()
{
	m_mode = GuardMode::Look;
	m_lookSec = 1.35f;
	m_hadLook = true;
	m_lookMiss = fabsf(m_guardX - m_playerX);
	RelightStruck();
	if (m_hasSecond) {
		Vector3 west = CellCenter(0, m_southRow);
		Vector3 east = CellCenter(m_cols - 1, m_southRow);
		m2_noiseX = std::clamp(m_guardX, west.x, east.x);
		m2_mode = GuardMode::Seek;
		m2_look = 0.0f;
		SpawnRing(m_guardX, m_guardZ);
	}
}

bool LaneScene::MoveGuardX(float target, float speed, float dt)
{
	float dx = target - m_guardX;
	float adx = fabsf(dx);
	if (adx > 0.04f) {
		m_guardYaw = dx >= 0.0f ? 0.0f : kPi;
	}
	if (adx < 0.12f) {
		m_guardX = target;
		return true;
	}
	float step = speed * dt;
	if (step >= adx) {
		m_guardX = target;
		return true;
	}
	m_guardX += (dx > 0.0f ? step : -step);
	return false;
}

bool LaneScene::MoveGuardTo(float targetX, float targetZ, float speed, float dt)
{
	float dx = targetX - m_guardX;
	float dz = targetZ - m_guardZ;
	float len = sqrtf(dx * dx + dz * dz);
	if (len > 0.04f) {
		m_guardYaw = atan2f(-dz, dx);
	}
	if (len < 0.16f) {
		m_guardX = targetX;
		m_guardZ = targetZ;
		return true;
	}
	float step = speed * dt;
	if (step > len) {
		step = len;
	}
	m_guardX += dx / len * step;
	m_guardZ += dz / len * step;
	return false;
}

void LaneScene::UpdateGuard(float dt)
{
	Vector3 west = CellCenter(0, m_laneRow);
	Vector3 east = CellCenter(m_cols - 1, m_laneRow);
	if (m_demo != LaneDemo::HearRow) {
		m_guardZ = west.z;
	}
	m_guardX = std::clamp(m_guardX, west.x, east.x);

	if (m_mode == GuardMode::Pause) {
		m_pauseSec -= dt;
		if (m_pauseSec <= 0.0f) {
			m_mode = GuardMode::Patrol;
			m_tornAlert = false;
		}
	}
	else if (m_mode == GuardMode::Seek) {
		RipPaper();
		bool arrived = m_offLaneSeek
			? MoveGuardTo(m_noiseX, m_noiseZ, 5.6f, dt)
			: MoveGuardX(m_noiseX, 5.6f, dt);
		if (arrived) {
			BeginLook();
		}
	}
	else if (m_mode == GuardMode::Look) {
		float dx = m_playerX - m_guardX;
		float dz = m_playerZ - m_guardZ;
		if (fabsf(dx) + fabsf(dz) > 0.05f) {
			m_guardYaw = atan2f(-dz, dx);
		}
		m_lookMiss = (std::min)(m_lookMiss, fabsf(m_guardX - m_playerX));
		m_lookSec -= dt;
		if (m_lookSec <= 0.0f) {
			ReleaseSavedHear();
		}
	}
	else if (MoveGuardX(m_patrolGoal, 3.2f, dt)) {
		m_patrolGoal = (m_patrolGoal == east.x) ? west.x : east.x;
		m_mode = GuardMode::Pause;
		m_pauseSec = 0.85f;
	}

	if (m_demo == LaneDemo::HearRow && !m_offLaneSeek && m_mode != GuardMode::Seek) {
		float dz = west.z - m_guardZ;
		float step = 3.2f * dt;
		if (fabsf(dz) <= step) {
			m_guardZ = west.z;
		}
		else {
			m_guardZ += (dz > 0.0f ? step : -step);
		}
	}

	UpdateSecond(dt);
}

void LaneScene::UpdateSecond(float dt)
{
	if (!m_hasSecond) {
		return;
	}
	Vector3 west = CellCenter(0, m_southRow);
	Vector3 east = CellCenter(m_cols - 1, m_southRow);
	m2_z = west.z;
	m2_x = std::clamp(m2_x, west.x, east.x);

	auto moveX = [&](float target, float speed) {
		float dx = target - m2_x;
		float adx = fabsf(dx);
		if (adx > 0.04f) {
			m2_yaw = dx >= 0.0f ? 0.0f : kPi;
		}
		if (adx < 0.12f) {
			m2_x = target;
			return true;
		}
		float step = speed * dt;
		if (step >= adx) {
			m2_x = target;
			return true;
		}
		m2_x += (dx > 0.0f ? step : -step);
		return false;
	};

	if (m2_mode == GuardMode::Pause) {
		m2_pause -= dt;
		if (m2_pause <= 0.0f) {
			m2_mode = GuardMode::Patrol;
		}
	}
	else if (m2_mode == GuardMode::Seek) {
		if (moveX(m2_noiseX, 5.6f)) {
			m2_mode = GuardMode::Look;
			m2_look = 1.35f;
		}
	}
	else if (m2_mode == GuardMode::Look) {
		float dx = m_playerX - m2_x;
		float dz = m_playerZ - m2_z;
		if (fabsf(dx) + fabsf(dz) > 0.05f) {
			m2_yaw = atan2f(-dz, dx);
		}
		m2_look -= dt;
		if (m2_look <= 0.0f) {
			m2_mode = GuardMode::Patrol;
		}
	}
	else if (moveX(m2_goal, 3.2f)) {
		m2_goal = (m2_goal == east.x) ? west.x : east.x;
		m2_mode = GuardMode::Pause;
		m2_pause = 0.85f;
	}
}

bool LaneScene::ConeAt(float gx, float gz, float yaw, float x, float z) const
{
	float dx = x - gx;
	float dz = z - gz;
	float dist = sqrtf(dx * dx + dz * dz);
	if (m_crouch && dist < kCrouchDuck) {
		return false;
	}
	float maxLen = m_crouch ? kCrouchSight : kSightLen;
	if (dist < 0.35f || dist > maxLen) {
		return false;
	}
	float fx = cosf(yaw);
	float fz = -sinf(yaw);
	float front = (dx * fx + dz * fz) / dist;
	return front >= cosf(kSightHalf);
}

bool LaneScene::InCone(float x, float z) const
{
	return ConeAt(m_guardX, m_guardZ, m_guardYaw, x, z);
}

bool LaneScene::SightBlocked(float x0, float z0, float x1, float z1) const
{
	float dx = x1 - x0;
	float dz = z1 - z0;
	float len = sqrtf(dx * dx + dz * dz);
	if (len > 0.2f) {
		float pull = 0.2f / len;
		x1 -= dx * pull;
		z1 -= dz * pull;
	}
	for (const Block& block : m_blocks) {
		if (!block.sight) {
			continue;
		}
		float hw = block.w * 0.5f;
		float hd = block.d * 0.5f;
		if (SegmentHitsAabbXZ(x0, z0, x1, z1, block.x - hw, block.x + hw, block.z - hd, block.z + hd)) {
			return true;
		}
	}
	return false;
}

float LaneScene::SightReach(float x, float z, float yaw, float maxDist) const
{
	float x1 = x + cosf(yaw) * maxDist;
	float z1 = z - sinf(yaw) * maxDist;
	float nearest = 1.0f;
	bool hit = false;
	for (const Block& block : m_blocks) {
		if (!block.sight) {
			continue;
		}
		float hw = block.w * 0.5f;
		float hd = block.d * 0.5f;
		float t = SegmentEntryT(
			x, z, x1, z1,
			block.x - hw, block.x + hw,
			block.z - hd, block.z + hd);
		if (t >= 0.0f && t < nearest) {
			nearest = t;
			hit = true;
		}
	}
	float dist = hit ? nearest * maxDist - 0.06f : maxDist;
	if (dist < 0.05f) {
		dist = 0.05f;
	}
	return dist;
}

bool LaneScene::BodySeen(float gx, float gz, float yaw) const
{
	if (!ConeAt(gx, gz, yaw, m_playerX, m_playerZ)) {
		return false;
	}
	float dx = m_playerX - gx;
	float dz = m_playerZ - gz;
	float len = sqrtf(dx * dx + dz * dz);
	if (len < 0.05f) {
		return !SightBlocked(gx, gz, m_playerX, m_playerZ);
	}
	float side = 0.36f;
	float ox = -dz / len * side;
	float oz = dx / len * side;
	int clear = 0;
	if (!SightBlocked(gx, gz, m_playerX, m_playerZ)) {
		clear += 1;
	}
	if (!SightBlocked(gx, gz, m_playerX + ox, m_playerZ + oz)) {
		clear += 1;
	}
	if (!SightBlocked(gx, gz, m_playerX - ox, m_playerZ - oz)) {
		clear += 1;
	}
	return clear >= 2;
}

void LaneScene::UpdateSuspicion(float dt)
{
	bool seen = BodySeen(m_guardX, m_guardZ, m_guardYaw);
	if (m_hasSecond && BodySeen(m2_x, m2_z, m2_yaw)) {
		seen = true;
	}
	if (seen) {
		m_suspect += dt / 1.7f;
	}
	else {
		m_suspect -= dt / 1.4f;
	}
	m_suspect = std::clamp(m_suspect, 0.0f, 1.0f);
}

void LaneScene::ResolveBody()
{
	float height = m_crouch ? 1.15f : 1.8f;
	float width = 0.72f;
	float depth = 0.62f;

	auto push = [&](const Block& block) {
		if (!block.body) {
			return;
		}
		GM31::GE::Collision::BoundingBoxAABB player =
			GM31::GE::Collision::SetAABB(Vector3(m_playerX, height * 0.5f, m_playerZ), width, height, depth);
		GM31::GE::Collision::BoundingBoxAABB solid =
			GM31::GE::Collision::SetAABB(Vector3(block.x, block.y, block.z), block.w, block.h, block.d);
		if (!GM31::GE::Collision::CollisionAABB(player, solid)) {
			return;
		}
		float overlapX = (std::min)(player.max.x - solid.min.x, solid.max.x - player.min.x);
		float overlapZ = (std::min)(player.max.z - solid.min.z, solid.max.z - player.min.z);
		if (overlapX < overlapZ) {
			m_playerX += (m_playerX < block.x) ? -(overlapX + 0.01f) : (overlapX + 0.01f);
		}
		else {
			m_playerZ += (m_playerZ < block.z) ? -(overlapZ + 0.01f) : (overlapZ + 0.01f);
		}
	};

	for (const Block& block : m_blocks) {
		push(block);
	}

	float originX = -m_cols * kCell * 0.5f;
	float originZ = -m_rows * kCell * 0.5f;
	float maxX = originX + m_cols * kCell;
	float maxZ = originZ + m_rows * kCell;
	m_playerX = std::clamp(m_playerX, originX + 0.4f, maxX - 0.4f);
	m_playerZ = std::clamp(m_playerZ, originZ + 0.4f, maxZ - 0.4f);
}

void LaneScene::UpdatePlayer(float dt)
{
	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_TAB)) {
		m_aimMode = !m_aimMode;
	}

	m_crouch = !m_aimMode && (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT));

	float dirX = 0.0f;
	float dirZ = 0.0f;
	if (input.IsKeyPressed(DIK_A) || input.IsKeyPressed(DIK_LEFT)) {
		dirX -= 1.0f;
	}
	if (input.IsKeyPressed(DIK_D) || input.IsKeyPressed(DIK_RIGHT)) {
		dirX += 1.0f;
	}
	if (input.IsKeyPressed(DIK_S) || input.IsKeyPressed(DIK_DOWN)) {
		dirZ -= 1.0f;
	}
	if (input.IsKeyPressed(DIK_W) || input.IsKeyPressed(DIK_UP)) {
		dirZ += 1.0f;
	}

	m_moving = (dirX != 0.0f || dirZ != 0.0f);
	if (m_moving) {
		float len = sqrtf(dirX * dirX + dirZ * dirZ);
		dirX /= len;
		dirZ /= len;
	}

	if (m_aimMode) {
		m_aimX += dirX * 12.0f * dt;
		m_aimZ += dirZ * 12.0f * dt;
		float originX = -m_cols * kCell * 0.5f;
		float originZ = -m_rows * kCell * 0.5f;
		m_aimX = std::clamp(m_aimX, originX + 0.4f, originX + m_cols * kCell - 0.4f);
		m_aimZ = std::clamp(m_aimZ, originZ + 0.4f, originZ + m_rows * kCell - 0.4f);
		m_moving = false;
	}
	else {
		float speed = m_crouch ? 4.2f : 9.5f;
		m_playerX += dirX * speed * dt;
		m_playerZ += dirZ * speed * dt;
		if (m_moving) {
			m_playerYaw = atan2f(-dirZ, dirX);
		}
		ResolveBody();
	}

	if (input.IsKeyTriggered(DIK_E)) {
		TryStrike();
	}
}

void LaneScene::UpdateNoise(float dt)
{
	m_noisy = false;
	const Cell* cell = CellPtr(m_playerX, m_playerZ);
	bool ear = cell && EarOpen(*cell);

	bool loudWalk = cell && cell->floor == FloorKind::Wood && m_moving && !m_crouch && ear;
	if (loudWalk) {
		m_noisy = true;
		m_stepCool -= dt;
		if (m_stepCool <= 0.0f) {
			Hear(m_playerX, m_playerZ, kHearWood, true);
			SpawnRing(m_playerX, m_playerZ);
			m_stepCool = 0.16f;
		}
	}
	else {
		m_stepCool = 0.0f;
	}

	if (m_demo == LaneDemo::HearRow && m_mode == GuardMode::Look
		&& cell && cell->floor == FloorKind::Wood && ear) {
		Hear(m_playerX, m_playerZ, kHearWood, true);
	}

	bool onTile = cell && cell->floor == FloorKind::Tile;
	if (onTile) {
		m_tileStand += dt;
		if (m_tileStand > 0.45f && !m_tileFired) {
			m_tileFired = true;
			if (ear) {
				m_noisy = true;
				Hear(m_playerX, m_playerZ, kHearTile, true);
				SpawnRing(m_playerX, m_playerZ);
			}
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

void LaneScene::TryCastScan()
{
	if (m_scanLive || m_scanCool > 0.0f) {
		return;
	}
	auto& input = CInputManager::GetInstance();
	if (!input.IsKeyTriggered(DIK_SPACE)) {
		return;
	}

	m_scanLive = true;
	m_scanAge = 0.0f;
	m_scanX = m_aimX;
	m_scanZ = m_aimZ;
	m_scanCool = kScanCooldown;
	m_scanCount += 1;

	const Cell* cell = CellPtr(m_aimX, m_aimZ);
	if (cell && EarOpen(*cell)) {
		float dx = m_aimX - m_playerX;
		float dz = m_aimZ - m_playerZ;
		bool atFeet = (dx * dx + dz * dz) < (kCell * 0.45f) * (kCell * 0.45f);
		Hear(m_aimX, m_aimZ, kHearScan, atFeet);
		m_noisy = true;
		SpawnRing(m_aimX, m_aimZ);
	}
}

void LaneScene::UpdateScan(float dt)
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

void LaneScene::CheckFinish()
{
	float height = m_crouch ? 1.15f : 1.8f;
	GM31::GE::Collision::BoundingBoxAABB player =
		GM31::GE::Collision::SetAABB(Vector3(m_playerX, height * 0.5f, m_playerZ), 0.72f, height, 0.62f);
	GM31::GE::Collision::BoundingBoxAABB guard =
		GM31::GE::Collision::SetAABB(Vector3(m_guardX, 1.0f, m_guardZ), 0.9f, 1.8f, 0.9f);

	Vector3 door = CellCenter(m_cols - 1, m_laneRow);
	GM31::GE::Collision::BoundingBoxAABB doorBox =
		GM31::GE::Collision::SetAABB(Vector3(door.x, 1.2f, door.z), 2.2f, 2.6f, 2.2f);

	auto finish = [&](bool cleared, char grade, const char* reason) {
		RunResult result;
		result.cleared = cleared;
		result.timeSec = m_timeSec;
		result.reason = reason;
		result.grade = grade;
		result.loudSteps = m_footCalls;
		result.scanCount = m_scanCount;
		result.tileCreak = false;
		result.alerted = m_hadLook || m_footCalls > 0 || m_scanBaits > 0;
		result.returnScene = "LaneScene";
		result.lookMiss = m_hadLook ? m_lookMiss : -1.0f;
		RunResultData::Set(result);
		SceneManager::Request("ResultScene");
	};

	if (GM31::GE::Collision::CollisionAABB(player, guard)) {
		finish(false, '-', "Touched the guard");
		return;
	}
	if (m_hasSecond) {
		GM31::GE::Collision::BoundingBoxAABB second =
			GM31::GE::Collision::SetAABB(Vector3(m2_x, 1.0f, m2_z), 0.9f, 1.8f, 0.9f);
		if (GM31::GE::Collision::CollisionAABB(player, second)) {
			finish(false, '-', "Touched the guard");
			return;
		}
	}
	if (m_suspect >= 1.0f) {
		finish(false, '-', "Spotted");
		return;
	}
	if (!GM31::GE::Collision::CollisionAABB(player, doorBox)) {
		return;
	}

	bool wide = m_hadLook && m_lookMiss >= kCell * 0.9f;
	char grade = 'B';
	const char* reason = "Reached the door";
	if (m_footCalls == 0 && m_scanBaits > 0 && wide) {
		grade = 'S';
		reason = "He looked at the wrong width";
	}
	else if (m_footCalls > 0 && wide) {
		grade = 'A';
		reason = "Feet pulled him off your width";
	}
	else if (!m_hadLook) {
		reason = "Door, and he never looked";
	}
	else {
		reason = "He looked near your width";
	}
	finish(true, grade, reason);
}

void LaneScene::update(uint64_t deltatime)
{
	if (PauseMenuHandleInput(m_pause)) {
		return;
	}

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

	float alert = m_suspect;
	float noise = m_noisy ? 1.0f : 0.0f;
	Renderer::SetClearColor(0.04f + alert * 0.08f, 0.045f, 0.07f);

	UpdatePlayer(dt);
	UpdatePlayerMesh(dt);
	UpdateNoise(dt);
	UpdateScan(dt);
	TryCastScan();
	UpdateGuard(dt);
	UpdateSuspicion(dt);

	float targetX = m_aimMode ? m_aimX : m_playerX;
	float targetZ = m_aimMode ? m_aimZ : m_playerZ;
	float follow = 1.0f - expf(-dt * 4.0f);
	m_lookX += (targetX - m_lookX) * follow;
	m_lookZ += (targetZ - m_lookZ) * follow;
	m_camX += ((m_lookX - 13.0f) - m_camX) * follow;
	m_camZ += ((m_lookZ - 15.0f) - m_camZ) * follow;
	m_camera.SetPosition(Vector3(m_camX, 17.5f, m_camZ));
	m_camera.SetLookat(Vector3(m_lookX, 0.6f, m_lookZ));
	m_camera.Update();

	ApplyMoonLight(alert, noise);
	CheckFinish();
}

void LaneScene::DrawWorld()
{
	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			const Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			Vector3 c = CellCenter(x, z);
			Color floor(0.16f, 0.17f, 0.18f, 1.0f);
			if (cell.mirror) {
				floor = Color(0.36f, 0.22f, 0.58f, 1.0f);
			}
			else if (cell.floor == FloorKind::Wood) {
				floor = Color(0.34f, 0.24f, 0.14f, 1.0f);
			}
			else if (cell.floor == FloorKind::Tile) {
				floor = Color(0.42f, 0.36f, 0.18f, 1.0f);
			}
			if (cell.paper) {
				floor = Color(0.55f, 0.58f, 0.62f, 1.0f);
			}
			if (z == m_laneRow) {
				floor.x += 0.06f;
				floor.y *= 0.75f;
			}
			BoxDrawerDraw(kCell - 0.12f, 0.28f, kCell - 0.12f, floor, c.x, -0.14f, c.z);

			float glow = LampGlow(cell);
			Color emit(0.55f * glow, 0.48f * glow, 0.18f * glow, 1.0f);
			Color panel = cell.lamp == LampKind::Dead
				? Color(0.28f, 0.27f, 0.24f, 1.0f)
				: Color(0.90f, 0.82f, 0.48f, 1.0f);
			BoxDrawerDraw(1.8f, 0.08f, 0.42f, panel, c.x, kWallH - 0.12f, c.z, emit);

			if (cell.paper) {
				BoxDrawerDraw(
					2.4f, 1.7f, 0.12f,
					Color(0.82f, 0.78f, 0.66f, 1.0f),
					c.x, 1.05f, c.z + 0.8f,
					Color(0.08f, 0.07f, 0.04f, 1.0f));
			}
		}
	}

	for (const Block& block : m_blocks) {
		Color col = Color(0.62f, 0.50f, 0.24f, 1.0f);
		if (block.w < 2.0f && block.d < 2.0f) {
			col = Color(0.28f, 0.20f, 0.14f, 1.0f);
		}
		BoxDrawerDraw(block.w, block.h, block.d, col, block.x, block.y, block.z);
	}

	Vector3 west = CellCenter(0, m_laneRow);
	Vector3 east = CellCenter(m_cols - 1, m_laneRow);
	float laneW = (east.x - west.x) + kCell * 0.35f;
	BoxDrawerDraw(
		laneW, 0.04f, 0.18f,
		Color(0.85f, 0.22f, 0.16f, 1.0f),
		(west.x + east.x) * 0.5f, 0.06f, west.z,
		Color(0.25f, 0.04f, 0.02f, 1.0f));

	Vector3 door = CellCenter(m_cols - 1, m_laneRow);
	BoxDrawerDraw(0.28f, 2.4f, 1.4f, Color(0.85f, 0.68f, 0.22f, 1.0f), door.x + 1.15f, 1.2f, door.z, Color(0.35f, 0.22f, 0.04f, 1.0f));
	BoxDrawerDraw(0.28f, 2.4f, 1.4f, Color(0.85f, 0.68f, 0.22f, 1.0f), door.x - 1.15f, 1.2f, door.z, Color(0.35f, 0.22f, 0.04f, 1.0f));
	BoxDrawerDraw(2.6f, 0.22f, 1.4f, Color(0.95f, 0.78f, 0.28f, 1.0f), door.x, 2.45f, door.z, Color(0.40f, 0.26f, 0.05f, 1.0f));

	float tickX = std::clamp(m_playerX, west.x, east.x);
	BoxDrawerDraw(0.28f, 0.08f, 1.4f, Color(0.95f, 0.85f, 0.45f, 1.0f), tickX, 0.12f, west.z);
	float aimTick = std::clamp(m_aimX, west.x, east.x);
	BoxDrawerDraw(
		0.34f, 0.1f, 1.8f,
		Color(0.25f, 0.95f, 1.0f, 1.0f),
		aimTick, 0.18f, west.z,
		Color(0.05f, 0.30f, 0.40f, 1.0f));
	float heard = std::clamp(MirrorX(m_aimX, m_aimZ), west.x, east.x);
	if (fabsf(heard - aimTick) > 0.4f) {
		BoxDrawerDraw(
			0.4f, 0.12f, 2.1f,
			Color(1.0f, 0.55f, 0.15f, 1.0f),
			heard, 0.24f, west.z,
			Color(0.45f, 0.16f, 0.02f, 1.0f));
	}
}

void LaneScene::DrawActor()
{
	float stand = m_crouch ? (1.15f / 1.8f) : 1.0f;
	if (PlayerFit().ready) {
		DrawPlayerMesh(m_playerX, 0.0f, m_playerZ, m_playerYaw, stand);
	}
	else {
		float height = m_crouch ? 1.15f : 1.8f;
		float y = height * 0.5f;
		BoxDrawerDraw(0.72f, height, 0.62f, Color(0.12f, 0.16f, 0.28f, 1.0f), m_playerX, y, m_playerZ, Color(0.03f, 0.04f, 0.08f, 1.0f));
		BoxDrawerDraw(0.42f, 0.36f, 0.42f, Color(0.20f, 0.24f, 0.36f, 1.0f), m_playerX, y + height * 0.38f, m_playerZ);
		float fx = cosf(m_playerYaw);
		float fz = -sinf(m_playerYaw);
		BoxDrawerDraw(0.18f, 0.18f, 0.18f, Color(0.55f, 0.75f, 1.0f, 1.0f), m_playerX + fx * 0.42f, y + height * 0.2f, m_playerZ + fz * 0.42f);
	}

	BoxDrawerDraw(0.55f, 2.4f, 0.55f, Color(0.20f, 0.85f, 0.95f, 1.0f), m_aimX, 1.2f, m_aimZ, Color(0.04f, 0.25f, 0.32f, 1.0f));

	for (int i = 0; i < 5; ++i) {
		if (!m_rings[i].live) {
			continue;
		}
		float t = m_rings[i].age / kRingLife;
		float radius = 0.35f + t * 1.6f;
		CylinderDrawerDraw(radius, 0.05f, Color(0.95f, 0.75f, 0.25f, 1.0f), m_rings[i].x, 0.1f, m_rings[i].z);
	}
}

void LaneScene::DrawGuardFigure(float x, float z, float yaw, bool alert, bool second)
{
	Color col = second
		? (alert ? Color(0.35f, 0.55f, 1.0f, 1.0f) : Color(0.16f, 0.28f, 0.62f, 1.0f))
		: (alert ? Color(1.0f, 0.48f, 0.12f, 1.0f) : Color(0.62f, 0.14f, 0.12f, 1.0f));
	Color emit = second
		? Color(0.04f, 0.10f, 0.28f, 1.0f)
		: (alert ? Color(0.35f, 0.10f, 0.02f, 1.0f) : Color(0.04f, 0.01f, 0.01f, 1.0f));
	BoxDrawerDraw(0.85f, 1.75f, 0.75f, col, x, 1.0f, z, emit);

	float fx = cosf(yaw);
	float fz = -sinf(yaw);
	BoxDrawerDraw(0.22f, 0.22f, 0.22f, Color(1.0f, 0.92f, 0.30f, 1.0f), x + fx * 0.62f, 1.45f, z + fz * 0.62f, Color(0.7f, 0.4f, 0.05f, 1.0f));

	Renderer::SetBlendState(BS_ALPHABLEND);
	const int slices = 7;
	for (int i = 0; i < slices; ++i) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(slices);
		float ang = -kSightHalf + t * (kSightHalf * 2.0f);
		float coneYaw = yaw + ang;
		float cs = cosf(coneYaw);
		float sn = sinf(coneYaw);
		const float halfW = 0.11f;
		const float maxReach = kSightLen * 0.9f;
		float sideX = sinf(coneYaw) * halfW;
		float sideZ = cosf(coneYaw) * halfW;
		float reach = SightReach(x, z, coneYaw, maxReach);
		reach = (std::min)(reach, SightReach(x + sideX, z + sideZ, coneYaw, maxReach));
		reach = (std::min)(reach, SightReach(x - sideX, z - sideZ, coneYaw, maxReach));
		float mid = reach * 0.5f;
		SRT srt;
		srt.scale = Vector3(reach, 0.03f, halfW * 2.0f);
		srt.rot = Vector3(0.0f, coneYaw, 0.0f);
		srt.pos = Vector3(x + cs * mid, 0.08f, z - sn * mid);
		Color wedge = second
			? Color(0.35f, 0.55f, 1.0f, alert ? 0.12f : 0.07f)
			: (alert ? Color(1.0f, 0.45f, 0.12f, 0.10f) : Color(0.95f, 0.82f, 0.35f, 0.07f));
		BoxDrawerDraw(srt, wedge, Color(0.05f, 0.02f, 0.0f, 0.05f));
	}
	Renderer::SetBlendState(BS_NONE);
}

void LaneScene::DrawGuard()
{
	bool alert = m_tornAlert || m_mode == GuardMode::Seek || m_mode == GuardMode::Look || m_suspect > 0.35f;
	DrawGuardFigure(m_guardX, m_guardZ, m_guardYaw, alert, false);
	if (m_hasSecond) {
		bool secondAlert = m2_mode == GuardMode::Seek || m2_mode == GuardMode::Look;
		DrawGuardFigure(m2_x, m2_z, m2_yaw, secondAlert, true);
	}
}

void LaneScene::DrawScan()
{
	if (!m_scanLive || m_scanAge < 0.0f) {
		return;
	}
	float t = std::clamp(m_scanAge / kScanDuration, 0.0f, 1.0f);
	float grow = 1.0f - (1.0f - t) * (1.0f - t);
	float radius = grow * kScanRadius;
	WorldScanParams params = m_scan;
	params.color.w = 1.0f - t;
	WorldScanDrawerDraw(radius, m_scanX, 0.08f, m_scanZ, params);

	float fade = 1.0f - t;
	float radiusSq = radius * radius;
	for (int z = 0; z < m_rows; ++z) {
		for (int x = 0; x < m_cols; ++x) {
			Vector3 c = CellCenter(x, z);
			float dx = c.x - m_scanX;
			float dz = c.z - m_scanZ;
			if (dx * dx + dz * dz > radiusSq) {
				continue;
			}
			const Cell& cell = m_cells[static_cast<size_t>(Index(x, z))];
			Color mark(0.25f * fade, 0.85f * fade, 0.95f * fade, 1.0f);
			if (cell.floor == FloorKind::Tile) {
				mark = Color(1.0f * fade, 0.72f * fade, 0.2f * fade, 1.0f);
			}
			else if (cell.floor == FloorKind::Stone) {
				mark = Color(0.45f * fade, 0.48f * fade, 0.52f * fade, 1.0f);
			}
			if (cell.lamp == LampKind::Dead) {
				mark.x *= 0.35f;
				mark.y *= 0.35f;
				mark.z *= 0.35f;
			}
			BoxDrawerDraw(kCell * 0.72f, 0.06f, kCell * 0.72f, mark, c.x, 0.08f, c.z, Color(0.04f * fade, 0.2f * fade, 0.28f * fade, 1.0f));
		}
	}
}

void LaneScene::DrawHud()
{
	const float pad = 12.0f;
	float hudW = (std::min)(520.0f, static_cast<float>(Application::GetWidth()) - pad * 2.0f);
	float hudH = m_demo == LaneDemo::None ? 168.0f : 248.0f;
	ImGui::SetNextWindowBgAlpha(0.45f);
	ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(hudW, hudH), ImGuiCond_Always);
	ImGui::Begin("##LaneHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoMove);

	ImGui::TextColored(ImVec4(0.95f, 0.82f, 0.38f, 1.0f), "%s", LaneDemoSelect::Name(m_demo));
	ImGui::TextWrapped("%s", LaneDemoSelect::Hint(m_demo));
	if (m_demo == LaneDemo::None) {
		ImGui::Text("Seed %llu", static_cast<unsigned long long>(m_seed));
	}
	if (m_demo == LaneDemo::BreakLamp) {
		ImGui::TextUnformatted("WASD move   Shift crouch   Tab aim   Space shout   E break");
	}
	else {
		ImGui::TextUnformatted("WASD move   Shift crouch   Tab aim   Space shout");
	}
	if (m_savedHear) {
		ImGui::TextColored(ImVec4(0.45f, 0.95f, 1.0f, 1.0f), "Saved. He walks there when the stare ends.");
	}
	if (m_tornAlert) {
		ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.25f, 1.0f), "Paper torn.");
	}
	if (m_demo == LaneDemo::BreakLamp) {
		ImGui::Text("Break %s", m_strikeUsed ? "used" : "ready");
	}

	const Cell* here = CellPtr(m_aimMode ? m_aimX : m_playerX, m_aimMode ? m_aimZ : m_playerZ);
	const char* ear = "swallows";
	if (here && EarOpen(*here)) {
		ear = "hears";
	}
	else if (here && here->lamp == LampKind::Flicker) {
		ear = "dark";
	}
	const char* floor = "stone";
	if (here && here->floor == FloorKind::Wood) {
		floor = "wood";
	}
	else if (here && here->floor == FloorKind::Tile) {
		floor = "tile";
	}
	ImGui::Text("%s   %s   %s", m_aimMode ? "AIM" : "BODY", floor, ear);

	ImVec4 state = m_noisy ? ImVec4(1.0f, 0.45f, 0.25f, 1.0f) : ImVec4(0.65f, 0.75f, 0.85f, 1.0f);
	const char* stateName = "QUIET";
	if (m_mode == GuardMode::Look) {
		state = ImVec4(1.0f, 0.35f, 0.28f, 1.0f);
		stateName = "LOOK";
	}
	else if (m_mode == GuardMode::Seek) {
		state = ImVec4(1.0f, 0.62f, 0.22f, 1.0f);
		stateName = "SEEK";
	}
	else if (m_noisy) {
		stateName = "LOUD";
	}
	ImGui::TextColored(state, "%s    suspicion %.0f%%", stateName, m_suspect * 100.0f);
	float cool = std::clamp(m_scanCool / kScanCooldown, 0.0f, 1.0f);
	ImGui::Text("Shout %s    feet %d    baits %d", cool <= 0.0f ? "ready" : "cooling", m_footCalls, m_scanBaits);
	ImGui::End();
}

void LaneScene::draw(uint64_t)
{
	float alert = m_suspect;
	float noise = m_noisy ? 1.0f : 0.0f;
	ApplyMoonLight(alert, noise);
	m_camera.Draw();
	DrawWorld();
	DrawActor();
	DrawGuard();
	DrawScan();
	if (!m_pause.open) {
		DrawHud();
	}
	PauseMenuDraw(m_pause);
}
