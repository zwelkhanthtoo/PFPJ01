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
		Lamp,
		Low,
		Cover,
		Tile,
		Door,
	};

	float m_timeSec = 0.0f;
	float m_camX = -12.0f;
	float m_camKick = 0.0f;
	Beat m_beat = Beat::Move;
	bool m_patrol = false;
	const Phrase* m_mistake = nullptr;
	float m_mistakeAge = 0.0f;
	float m_caught = -1.0f;
	float m_freeze = 0.0f;
	float m_fade = 0.0f;
	float m_tileStand = 0.0f;
	float m_stepCool = 0.0f;
	float m_suspect = 0.0f;
	int m_loudSteps = 0;
	int m_scanCount = 0;
	bool m_debug = false;
	struct FloorProp {
		const char* name = "";
		float x = 0.0f;
		float z = 0.0f;
		float w = 1.0f;
		float d = 1.0f;
	};
	FloorProp m_props[2]{};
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
	bool m_usedCover = false;
	float m_lightOnPlayer = 1.0f;
	bool m_dark = false;
	// Lamps in the test can be put out. The glow fades between 0 and 1.
	bool m_lampOut[2]{};
	float m_lampGlow[2]{ 1.0f, 1.0f };
	float m_lampOutSec[2]{};
	int m_lampNear = -1;
	int m_lampJob = -1;
	bool m_tileFired = false;
	bool m_tileEver = false;
	bool m_alerted = false;
	bool m_alertHeard = false;
	bool m_wasCrouch = false;
	bool m_finishSent = false;
	float m_guardLastX = 0.0f;
	float m_guardLastZ = 0.0f;
	PauseMenu m_pause;
	StepRing m_rings[5]{};
	WorldScanParams m_scan{};
	Vector3 m_scanOrigin{};
	float m_scanCool = 0.0f;
	float m_scanAge = -1.0f;
	bool m_scanLive = false;

	void CheckFinish();
	bool SeenNow() const;
	float MoonAt(const Vector3& at) const;
	float LightAt(const Vector3& at) const;
	bool LampBlocked(const Vector3& lamp, const Vector3& at) const;
	void UpdateLight();
	void UpdateLamps(float dt, bool held);
	void DrawCasters(bool withGuard);
	Vector3 LampEye(int lamp) const;
	void DrawLampShadows();
	const char* LightFile() const;
	void UseSavedLights();
	void UpdatePlay(uint64_t deltatime, float dt);
	void BeginBeat(Beat beat);
	void BeginTest();
	void StartFade();
	void Mistake(const Phrase* reason);
	void SendGuardToPost(bool snap);
	void UpdateBeat(float dt);
	void RewindBeat();
	void ClampBeat();
	bool TouchesGuard() const;
	const Phrase* BeatText() const;
	const Phrase* FoundText() const;
	float BeatFloor() const;
	float BeatCap() const;
	Vector3 BeatStart() const;
	void ResolveSolid();
	void UpdateNoise(float dt);
	void UpdateScan(float dt);
	void TryCastScan();
	void SpawnStep(float x, float z);
	void DrawSet();
	void DrawFloorPatches();
	void DrawScreens();
	void DrawTables();
	void DrawFade();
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
	// Low things only hide a player who crouches.
	bool SightBlocked(const Vector3& from, const Vector3& to, bool crouching) const;
	float SightReach(float yaw, float length) const;

};

REGISTER_CLASS(DojoScene)
