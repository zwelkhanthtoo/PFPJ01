#pragma once
#include <cstdint>
#include <vector>
#include "PauseMenu.h"
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/WorldScanDrawer.h"
#include "LaneDemo.h"

// One floor. The guard patrols a single row and hears only X.
class LaneScene : public IScene
{
public:
	LaneScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	enum class FloorKind {
		Stone,
		Wood,
		Tile,
	};

	enum class LampKind {
		Dead,
		Solid,
		Flicker,
	};

	enum class GuardMode {
		Patrol,
		Pause,
		Seek,
		Look,
	};

	struct Cell {
		FloorKind floor = FloorKind::Stone;
		LampKind lamp = LampKind::Dead;
		float phase = 0.0f;
		bool wallN = true;
		bool wallE = true;
		bool wallS = true;
		bool wallW = true;
		bool wood = false;
		bool paper = false;
		bool mirror = false;
		bool struck = false;
	};

	struct Block {
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;
		float h = 1.0f;
		float d = 1.0f;
		bool body = false;
		bool sight = false;
	};

	struct StepRing {
		float x = 0.0f;
		float z = 0.0f;
		float age = 0.0f;
		bool live = false;
	};

	Camera m_camera;
	PauseMenu m_pause;
	std::vector<Cell> m_cells;
	std::vector<Block> m_blocks;
	WorldScanParams m_scan{};
	StepRing m_rings[5]{};

	int m_cols = 5;
	int m_rows = 5;
	int m_laneRow = 2;
	int m_spawnCol = 0;
	int m_spawnRow = 0;
	int m_guardStartCol = 0;
	uint64_t m_seed = 0;
	LaneDemo m_demo = LaneDemo::None;

	float m_timeSec = 0.0f;
	float m_camX = 0.0f;
	float m_camY = 16.0f;
	float m_camZ = 0.0f;
	float m_lookX = 0.0f;
	float m_lookZ = 0.0f;

	float m_playerX = 0.0f;
	float m_playerZ = 0.0f;
	float m_playerYaw = 0.0f;
	bool m_crouch = false;
	bool m_moving = false;
	bool m_aimMode = false;

	float m_aimX = 0.0f;
	float m_aimZ = 0.0f;

	float m_guardX = 0.0f;
	float m_guardZ = 0.0f;
	float m_guardYaw = 0.0f;
	float m_patrolGoal = 0.0f;
	float m_pauseSec = 0.0f;
	float m_lookSec = 0.0f;
	float m_noiseX = 0.0f;
	float m_noiseZ = 0.0f;
	float m_suspect = 0.0f;
	GuardMode m_mode = GuardMode::Patrol;
	bool m_savedHear = false;
	float m_savedX = 0.0f;
	float m_savedZ = 0.0f;
	bool m_savedFeet = false;
	bool m_savedOffLane = false;
	bool m_offLaneSeek = false;
	bool m_strikeUsed = false;
	bool m_tornAlert = false;

	bool m_hasSecond = false;
	float m2_x = 0.0f;
	float m2_z = 0.0f;
	float m2_yaw = 0.0f;
	float m2_goal = 0.0f;
	float m2_pause = 0.0f;
	float m2_look = 0.0f;
	float m2_noiseX = 0.0f;
	GuardMode m2_mode = GuardMode::Patrol;
	int m_southCol = 4;
	int m_southRow = 0;

	float m_stepCool = 0.0f;
	float m_tileStand = 0.0f;
	bool m_tileFired = false;
	float m_scanCool = 0.0f;
	float m_scanAge = -1.0f;
	bool m_scanLive = false;
	float m_scanX = 0.0f;
	float m_scanZ = 0.0f;

	int m_footCalls = 0;
	int m_scanBaits = 0;
	int m_scanCount = 0;
	bool m_hadLook = false;
	float m_lookMiss = 0.0f;
	bool m_noisy = false;

	void Generate();
	void BuildDemo();
	void RebuildBlocks();
	void OpenEast(int x, int z);
	void OpenBetweenRows(int x, int zLow);
	void UpdatePlayer(float dt);
	void UpdateNoise(float dt);
	void TryCastScan();
	void UpdateScan(float dt);
	void UpdateGuard(float dt);
	void UpdateSecond(float dt);
	void BeginLook();
	void ReleaseSavedHear();
	void RelightStruck();
	void RipPaper();
	void TryStrike();
	void UpdateSuspicion(float dt);
	void ResolveBody();
	void CheckFinish();
	void SpawnRing(float x, float z);
	void Hear(float x, float z, float radius, bool fromFeet);
	void CommitHear(float x, float z, bool fromFeet, bool offLane);
	bool PaperBetween(float x0, float z0, float x1, float z1) const;
	float MirrorX(float x, float z) const;
	void DrawWorld();
	void DrawActor();
	void DrawGuard();
	void DrawGuardFigure(float x, float z, float yaw, bool alert, bool second);
	void DrawScan();
	void DrawHud();

	int Index(int x, int z) const;
	bool InBounds(int x, int z) const;
	void CellAt(float x, float z, int& cx, int& cz) const;
	Vector3 CellCenter(int x, int z) const;
	const Cell* CellPtr(float x, float z) const;
	bool EarOpen(const Cell& cell) const;
	float LampGlow(const Cell& cell) const;
	bool SightBlocked(float x0, float z0, float x1, float z1) const;
	float SightReach(float x, float z, float yaw, float maxDist) const;
	bool BodySeen(float gx, float gz, float yaw) const;
	bool InCone(float x, float z) const;
	bool ConeAt(float gx, float gz, float yaw, float x, float z) const;
	bool MoveGuardX(float target, float speed, float dt);
	bool MoveGuardTo(float targetX, float targetZ, float speed, float dt);
};

REGISTER_CLASS(LaneScene)
