#pragma once
#include <memory>
#include "PauseMenu.h"
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/WorldScanDrawer.h"
#include "../gameobject/ninja.h"
#include "../gameobject/guard.h"

class DojoScene : public IScene 
{
public:
	DojoScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	struct StepRing {
		float x = 0.0f;
		float z = 0.0f;
		float age = 0.0f;
		bool live = false;
	};

	Camera m_camera;
	std::unique_ptr<ninja> m_ninja;
	std::unique_ptr<guard> m_guard;
	enum Beat {
		Move,
		Scan,
		Wood,
		Crouch,
		Cover,
		Tile,
		Door,
	};

	float m_timeSec = 0.0f;
	float m_camX = -12.0f;
	float m_camKick = 0.0f;
	Beat m_beat = Beat::Move;
	bool m_patrol = false;
	int m_beatLoud = 0;
	int m_beatScan = 0;
	bool m_beatTile = false;
	char m_coach[96]{};
	float m_tileStand = 0.0f;
	float m_stepCool = 0.0f;
	float m_suspect = 0.0f;
	int m_loudSteps = 0;
	int m_scanCount = 0;
	bool m_debug = false;
	struct FloorProp {
		const char* name = "";
		const char* mesh = "";
		float x = 0.0f;
		float z = 0.0f;
		float w = 1.0f;
		float d = 1.0f;
		bool wood = false;
	};
	FloorProp m_props[3]{};
	int m_selected = 0;
	char m_editorNote[80]{};
	char m_lightNote[80]{};
	bool m_moonTintLive = false;
	bool m_moonAimLive = false;
	bool m_lampsLive = false;
	struct LightTune {
		bool followAlert = true;
		float dir[3] = { 0.08f, -0.58f, -0.81f };
		float intensity = 1.0f;
		float diffuse[3] = { 1.25f, 1.32f, 1.65f };
		float ambient[3] = { 0.03f, 0.03f, 0.05f };
		float lampPos[2][3] = {
			{ -12.0f, 3.80f, 4.02f },
			{ 12.0f, 3.80f, 4.02f },
		};
		float lampIntensity[2] = { 1.8f, 1.8f };
		float lampColor[2][3] = {
			{ 1.00f, 0.70f, 0.30f },
			{ 1.00f, 0.70f, 0.30f },
		};
		float lampRange[2] = { 12.0f, 12.0f };
		bool shoji = true;
	};
	LightTune m_light{};
	Vector3 m_freePos{ -12.0f, 8.3f, -26.5f };
	float m_freeYaw = 0.0f;
	float m_freePitch = -0.28f;
	int m_grab = -1;
	bool m_noisy = false;
	bool m_hidden = false;
	bool m_tileFired = false;
	bool m_tileEver = false;
	bool m_alerted = false;
	bool m_alertHeard = false;
	bool m_wasCrouch = false;
	bool m_finishSent = false;
	float m_quietCool = 0.0f;
	float m_guardWalk = 0.0f;
	float m_guardLastX = 0.0f;
	float m_guardLastZ = 0.0f;
	PauseMenu m_pause;
	StepRing m_rings[5]{};
	WorldScanParams m_scan{};
	Vector3 m_scanOrigin{};
	float m_scanCool = 0.0f;
	float m_scanAge = -1.0f;
	bool m_scanLive = false;
	bool m_seenTurn = false;
	float m_seenHold = -1.0f;
	float m_postLock = 0.0f;
	Vector3 m_doorStart{ 10.2f, 0.9f, -0.4f };

	void CheckFinish();
	bool SeenNow() const;
	bool PlaySeen(float dt);
	void BeginBeat(Beat beat);
	void SendGuardToPost(bool snap);
	void UpdateBeat(float dt);
	void RewindBeat(const char* coach);
	void ClampBeat();
	bool GuardHears() const;
	bool TouchesGuard() const;
	const char* BeatText() const;
	float BeatCap() const;
	Vector3 BeatStart() const;
	void ResolveSolid();
	void UpdateNoise(float dt);
	void UpdateScan(float dt);
	void TryCastScan();
	void SpawnStep(float x, float z);
	void DrawSet();
	void DrawWindowLight();
	void DrawScan();
	void DrawScanReveal();
	void DrawHud();
	void DrawLightDebug();
	void ApplyLightDebug(float alert01, float noise01);
	void ResetFloorProps();
	bool LoadFloorProps();
	void SaveFloorProps();
	void ResetLights();
	bool LoadLights();
	void SaveLights();
	void ApplyRoomLamps();
	void UpdateFreeCamera(float dt);
	void UpdateLightGrab();
	void DrawLightMarkers();
	void UpdateSuspicion(float dt);
	bool OverlapPlayer(float x, float y, float z, float w, float h, float d) const;
	bool SightBlocked(const Vector3& from, const Vector3& to) const;

};

REGISTER_CLASS(DojoScene)
