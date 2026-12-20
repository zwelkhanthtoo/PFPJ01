#include	"DojoScene.h"
#include	"DojoHud.h"
#include	"DojoPreload.h"
#include	"PlayerMesh.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"PauseMenu.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/SphereDrawer.h"
#include	"../system/CStaticMesh.h"
#include	"../system/CStaticMeshRenderer.h"
#include	"../system/meshmanager.h"
#include	"../system/CShader.h"
#include	"../system/WorldScanDrawer.h"
#include	"../system/HallAir.h"
#include	"../system/GameSettings.h"
#include	"../system/collision.h"
#include	"../system/RunResult.h"
#include	"../system/Audio.h"
#include	"../Application.h"
#include	<algorithm>
#include	<cmath>
#include	<cstdio>
#include	<dinput.h>

namespace {
	constexpr float kPlayerW = 0.8f;
	constexpr float kPlayerD = 0.8f;
	constexpr float kDoorX = 18.0f;
	constexpr float kDoorY = 1.6f;
	constexpr float kDoorZ = 0.0f;
	struct Solid {
		float x;
		float z;
		float w;
		float d;
		float h;
		bool paper;
	};

	// Everything in the hall that stops feet and eyes: one pillar, the folding screen and two low tables.
	constexpr float kScreenX = 6.0f;
	constexpr float kTableH = 0.9f;
	// Anything lower than this hides only a crouching player.
	constexpr float kLowBelow = 1.2f;
	constexpr Solid kSolids[] = {
		{ -10.0f, 1.5f, 1.2f, 1.2f, 6.0f, false },
		{ kScreenX, -0.75f, 0.4f, 2.3f, 2.6f, true },
		{ kScreenX, 3.4f, 0.4f, 1.6f, 2.6f, true },
		{ 2.6f, 0.35f, 3.0f, 0.6f, kTableH, false },
		{ 9.2f, 0.35f, 2.4f, 0.6f, kTableH, false },
	};

	// Where each lesson ends, left to right.
	constexpr float kLaneZ = -0.4f;
	constexpr float kFirstMarkX = -12.4f;
	constexpr float kWoodOutX = -3.0f;
	constexpr float kLampOutX = 0.8f;
	constexpr float kLowOutX = 4.3f;
	constexpr float kScreenOutX = 12.0f;
	constexpr float kTileOutX = 16.5f;

	constexpr guard::Spot kLeftPost{ 0.8f, 3.8f };
	constexpr guard::Spot kGapPost{ kScreenX, 1.5f };
	constexpr guard::Spot kTablePost{ 2.6f, 3.1f };
	constexpr guard::Spot kRightPost{ 10.6f, 1.5f };
	constexpr guard::Spot kSearchMin{ -8.5f, 1.1f };
	constexpr guard::Spot kSearchMax{ 12.0f, 2.1f };
	// Beside the first lamp, where the guard in the gap cannot see yet.
	constexpr float kLampMarkX = -3.5f;
	constexpr float kLampMarkZ = 2.6f;
	constexpr float kWatchSec = 2.2f;

	constexpr float kTileSec = 0.60f;
	constexpr float kSuspectSec = 0.8f;
	constexpr float kCrouchSuspectSec = 1.4f;
	// A clear slower than this is not an S. About 1.5 times a good run.
	constexpr float kParSec = 20.0f;
	constexpr float kScanLookSec = 1.5f;
	constexpr float kCaughtSec = 0.9f;
	constexpr float kFreezeSec = 0.6f;
	constexpr float kMistakeSec = 2.5f;
	constexpr float kFadeSec = 1.4f;
	constexpr float kOpeningSec = 6.0f;

	constexpr float kSideX = 24.0f;
	constexpr float kSideY = 4.2f;
	constexpr float kSideZ = 0.5f;
	constexpr float kSideT = 0.4f;
	constexpr float kSideH = 8.5f;
	constexpr float kSideD = 10.0f;

	constexpr float kMoonRadius = 18.0f;
	constexpr float kMoonFocusX = 0.0f;
	constexpr float kMoonFocusY = 2.4f;
	constexpr float kMoonFocusZ = 0.8f;

	Vector3 MoonDirection(const float dir[3])
	{
		Vector3 moonDir(dir[0], dir[1], dir[2]);
		if (moonDir.Length() < 0.001f) {
			moonDir = Vector3(0.0f, -1.0f, 0.0f);
		}
		moonDir.Normalize();
		return moonDir;
	}

	Vector3 MoonDiscPosition(const float dir[3])
	{
		Vector3 moonDir = MoonDirection(dir);
		return Vector3(
			kMoonFocusX - moonDir.x * kMoonRadius,
			kMoonFocusY - moonDir.y * kMoonRadius,
			kMoonFocusZ - moonDir.z * kMoonRadius);
	}

	// The moon window. The wall and the shadow rule both use them.
	constexpr float kWindowZ = 4.4f;
	constexpr float kWindowX = -12.0f;
	constexpr float kWindowY = 2.2f;
	constexpr float kWindowW = 8.0f;
	constexpr float kWindowH = 4.6f;

	// Light on the player. Two limits, so standing on an edge does not flicker.
	constexpr float kMoonLight = 1.4f;
	constexpr float kDarkBelow = 0.45f;
	constexpr float kLitAbove = 0.55f;

	constexpr float kLampOffWall = 0.7f;
	// Emission alpha marks surfaces the shader paints (kMark* in vertexLightingPS.hlsl).
	constexpr float kPaper = 2.0f;
	constexpr float kPlaster = 3.0f;
	constexpr float kSky = 5.0f;
	constexpr float kLampTouch = 2.4f;
	constexpr float kLampNotice = 9.0f;
	constexpr float kLampNoticeSec = 0.8f;
	constexpr float kLampStandZ = 3.2f;

	constexpr float kWoodY = 1.0f;
	constexpr float kWoodH = 2.2f;
	constexpr int kPropCount = 2;
	constexpr int kLightMarks = 3;

	constexpr float kModelYaw = 1.5707963f;
	constexpr float kNinjaScale = 43.07f;
	constexpr float kNinjaFoot = 0.60f;
	constexpr float kMonkScale = 59.57f;
	constexpr float kMonkFoot = 0.86f;

	CShader g_blockShader;

	void DrawDojoMesh(const char* id, float x, float y, float z, float sx, float sy, float sz, float yaw, CShader* shaderOverride = nullptr)
	{
		CShader* shader = shaderOverride ? shaderOverride : ShaderManager::Get<CShader>("Shader3D");
		CStaticMeshRenderer* renderer = MeshManager::getRenderer<CStaticMeshRenderer>(id);
		if (!shader || !renderer) {
			return;
		}
		SRT srt;
		srt.pos = Vector3(x, y, z);
		srt.scale = Vector3(sx, sy, sz);
		srt.rot = Vector3(0.0f, yaw, 0.0f);
		Matrix4x4 mtx = srt.GetMatrix();
		Renderer::SetWorldMatrix(&mtx);
		shader->SetGPU();
		Renderer::DisableCulling(false);
		renderer->Draw();
		if (!shaderOverride) {
			Renderer::DisableCulling(true);
		}
	}

	// Mesh is authored around 4cm x 4cm. Node scale in the glb is not applied on load.
	constexpr float kFloorSpanXZ = 0.04f;
	constexpr float kFloorTop = 0.00105f;
	constexpr float kFloorSpanY = 0.00605f;
	constexpr float kHallFloorW = 48.0f;
	constexpr float kHallFloorD = 10.0f;
	constexpr float kHallFloorX = 0.0f;
	constexpr float kHallFloorZ = 0.5f;
	constexpr float kHallFloorH = 0.4f;
	constexpr int kFloorTilesX = 12;
	constexpr int kFloorTilesZ = 3;
                                                 
	void DrawDojoFloor()
	{
		float tileW = kHallFloorW / static_cast<float>(kFloorTilesX);
		float tileD = kHallFloorD / static_cast<float>(kFloorTilesZ);
		float sx = tileW / kFloorSpanXZ;
		float sz = tileD / kFloorSpanXZ;
		float sy = kHallFloorH / kFloorSpanY;
		float y = -kFloorTop * sy;
		float x0 = kHallFloorX - kHallFloorW * 0.5f + tileW * 0.5f;
		float z0 = kHallFloorZ - kHallFloorD * 0.5f + tileD * 0.5f;
		for (int iz = 0; iz < kFloorTilesZ; ++iz) {
			for (int ix = 0; ix < kFloorTilesX; ++ix) {
				DrawDojoMesh(
					"dojo_wood",
					x0 + ix * tileW,
					y,
					z0 + iz * tileD,
					sx, sy, sz,
					0.0f);
			}
		}
	}

	constexpr float kRingLife = 0.35f;
	constexpr float kScanDuration = 2.2f;
	constexpr float kHearWood = 14.0f;
	constexpr float kHearTile = 18.0f;
	constexpr float kHearScan = 8.0f;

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
		if (!Clip(-dx, x0 - minX)) {
			return false;
		}
		if (!Clip(dx, maxX - x0)) {
			return false;
		}
		if (!Clip(-dz, z0 - minZ)) {
			return false;
		}
		if (!Clip(dz, maxZ - z0)) {
			return false;
		}
		return t0 <= t1;
	}

	// A scan only counts when he hears the bell, and then he is alerted.
	char GradeFor(int loudSteps, bool tileCreak, bool alerted, float timeSec)
	{
		if (loudSteps == 0 && !tileCreak && !alerted && timeSec <= kParSec) {
			return 'S';
		}
		if (loudSteps <= 3 && !alerted) {
			return 'A';
		}
		return 'B';
	}
}

void DojoScene::init() 
{
	BoxDrawerInit();
	SphereDrawerInit();
	WorldScanDrawerInit();
	HallAirInit();
	m_timeSec = 0.0f;
	m_camX = -12.0f;
	m_camKick = 0.0f;
	m_beat = Beat::Move;
	m_patrol = DojoWantsPatrol();
	m_mistake = nullptr;
	m_mistakeAge = 0.0f;
	m_caught = -1.0f;
	m_freeze = 0.0f;
	m_fade = 0.0f;
	m_tileStand = 0.0f;
	m_stepCool = 0.0f;
	m_suspect = 0.0f;
	m_loudSteps = 0;
	m_scanCount = 0;
	m_debug = false;
	m_selected = 0;
	m_editorNote[0] = '\0';
	m_lightNote[0] = '\0';
	ResetFloorProps();
	if (!LoadFloorProps()) {
		m_editorNote[0] = '\0';
	}
	UseSavedLights();
	m_noisy = false;
	m_hidden = false;
	m_lightOnPlayer = 1.0f;
	m_dark = false;
	m_pause = {};
	if (!m_patrol) {
		m_pause.extra = &Words::SkipTraining;
	}
	m_tileFired = false;
	m_tileEver = false;
	m_alerted = false;
	m_alertHeard = false;
	m_wasCrouch = false;
	m_finishSent = false;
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

	EnsureDojoShader();
	g_blockShader.Create("shader/windowLightVS.hlsl", "shader/windowBlockPS.hlsl");
	LoadDojoMesh("dojo_ninja", "assets/model/dojo/ninja.glb");
	EnsurePlayerMesh();
	LoadDojoMesh("dojo_monk", "assets/model/dojo/monk.glb");
	LoadDojoMesh("dojo_wood", "assets/model/dojo/woodfloor.glb");
	LoadDojoMesh("dojo_tile", "assets/model/dojo/tilefloor.glb");
	LoadDojoMesh("dojo_door", "assets/model/dojo/door.glb");

	m_ninja = std::make_unique<ninja>(this);
	m_ninja->init();
	m_guard = std::make_unique<guard>(this);
	m_guard->init();
	m_guard->SetSearchArea(kSearchMin, kSearchMax);
	m_guard->SetSightReach([this](float yaw, float length) {
		return SightReach(yaw, length);
	});
	m_guardLastX = m_guard->getPos().x;
	m_guardLastZ = m_guard->getPos().z;
	Audio::Get().PlayMusic(AudioPath::Dojo, 0.30f);
	Audio::Get().StartAmbient(AudioPath::Fire, 0.07f);
	BeginBeat(m_patrol ? Beat::Door : Beat::Move);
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

bool DojoScene::SightBlocked(const Vector3& from, const Vector3& to, bool crouching) const
{
	float x0 = from.x;
	float z0 = from.z;
	float x1 = to.x;
	float z1 = to.z;
	float dx = x1 - x0;
	float dz = z1 - z0;
	float len = sqrtf(dx * dx + dz * dz);
	if (len > 0.2f) {
		float pull = 0.15f / len;
		x1 -= dx * pull;
		z1 -= dz * pull;
	}

	for (const Solid& solid : kSolids) {
		if (solid.h < kLowBelow && !crouching) {
			continue;
		}
		float hw = solid.w * 0.5f;
		float hd = solid.d * 0.5f;
		if (SegmentHitsAabbXZ(x0, z0, x1, z1, solid.x - hw, solid.x + hw, solid.z - hd, solid.z + hd)) {
			return true;
		}
	}
	return false;
}

// 1 when the moon reaches this point through the window, 0 when something is in the way.
float DojoScene::MoonAt(const Vector3& at) const
{
	Vector3 dir = MoonDirection(m_light.dir);
	if (dir.z > -0.01f || at.z >= kWindowZ) {
		return 0.0f;
	}
	float t = (kWindowZ - at.z) / -dir.z;
	float x = at.x - dir.x * t;
	float y = at.y - dir.y * t;
	if (fabsf(x - kWindowX) > kWindowW * 0.5f || fabsf(y - kWindowY) > kWindowH * 0.5f) {
		return 0.0f;
	}
	for (const Solid& solid : kSolids) {
		float hw = solid.w * 0.5f;
		float hd = solid.d * 0.5f;
		if (!SegmentHitsAabbXZ(at.x, at.z, x, kWindowZ, solid.x - hw, solid.x + hw, solid.z - hd, solid.z + hd)) {
			continue;
		}
		// The ray climbs toward the window. It can pass over a low screen.
		float reach = (std::max)(0.0f, (solid.z - hd - at.z) / -dir.z);
		if (at.y - dir.y * reach < solid.h) {
			return 0.0f;
		}
	}
	return 1.0f;
}

// The same light the hall is drawn with, so the player can trust what is on screen.
bool DojoScene::LampBlocked(const Vector3& lamp, const Vector3& at) const
{
	const float from[3] = { lamp.x, lamp.y, lamp.z };
	const float step[3] = { at.x - lamp.x, at.y - lamp.y, at.z - lamp.z };
	for (const Solid& solid : kSolids) {
		const float low[3] = { solid.x - solid.w * 0.5f, 0.0f, solid.z - solid.d * 0.5f };
		const float high[3] = { solid.x + solid.w * 0.5f, solid.h, solid.z + solid.d * 0.5f };
		float enter = 0.0f;
		float leave = 1.0f;
		for (int a = 0; a < 3; ++a) {
			if (fabsf(step[a]) < 1.0e-5f) {
				if (from[a] < low[a] || from[a] > high[a]) {
					leave = -1.0f;
				}
				continue;
			}
			float t0 = (low[a] - from[a]) / step[a];
			float t1 = (high[a] - from[a]) / step[a];
			enter = (std::max)(enter, (std::min)(t0, t1));
			leave = (std::min)(leave, (std::max)(t0, t1));
		}
		if (enter <= leave) {
			return true;
		}
	}
	return false;
}

float DojoScene::LightAt(const Vector3& at) const
{
	float light = MoonAt(at) * kMoonLight * m_light.intensity;
	for (int i = 0; i < 2; ++i) {
		float dx = m_light.lampPos[i][0] - at.x;
		float dy = m_light.lampPos[i][1] - at.y;
		float dz = m_light.lampPos[i][2] - at.z;
		float dist = sqrtf(dx * dx + dy * dy + dz * dz);
		float fall = std::clamp(1.0f - dist / (std::max)(m_light.lampRange[i], 0.001f), 0.0f, 1.0f);
		if (fall <= 0.0f || LampBlocked(LampEye(i), at)) {
			continue;
		}
		light += fall * fall * m_light.lampIntensity[i] * m_lampGlow[i];
	}
	return light;
}

void DojoScene::UpdateLight()
{
	if (!m_ninja) {
		return;
	}
	// Feet, waist and head.
	Vector3 p = m_ninja->getPos();
	float h = m_ninja->getHeight();
	float sum = 0.0f;
	for (float part : { 0.1f, 0.5f, 0.9f }) {
		sum += LightAt(Vector3(p.x, h * part, p.z));
	}
	// Without his lantern: that light reaches no farther than his sight in the dark.
	m_lightOnPlayer = sum / 3.0f;
	m_dark = m_lightOnPlayer < (m_dark ? kLitAbove : kDarkBelow);
}

// E puts out the lamp beside the player. The guard walks over and lights it again.
void DojoScene::UpdateLamps(float dt, bool held)
{
	for (int i = 0; i < 2; ++i) {
		float want = m_lampOut[i] ? 0.0f : 1.0f;
		m_lampGlow[i] += (want - m_lampGlow[i]) * (1.0f - expf(-dt * 9.0f));
		m_lampOutSec[i] = m_lampOut[i] ? m_lampOutSec[i] + dt : 0.0f;
	}
	m_lampNear = -1;
	if ((m_beat != Beat::Door && m_beat != Beat::Lamp) || !m_lampsLive || !m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	float best = kLampTouch;
	for (int i = 0; i < 2; ++i) {
		float dx = m_light.lampPos[i][0] - p.x;
		float dz = m_light.lampPos[i][2] - p.z;
		float dist = sqrtf(dx * dx + dz * dz);
		if (!m_lampOut[i] && dist < best) {
			best = dist;
			m_lampNear = i;
		}
	}
	if (m_lampNear >= 0 && !held && CInputManager::GetInstance().IsKeyTriggered(DIK_E)) {
		m_lampOut[m_lampNear] = true;
		m_lampNear = -1;
		Audio::Get().Play(AudioPath::Cloth, 0.7f);
	}

	if (m_guard->TakeRelit() && m_lampJob >= 0) {
		m_lampOut[m_lampJob] = false;
		m_lampJob = -1;
		Audio::Get().Play(AudioPath::Cloth, 0.5f, 1.3f);
	}
	Vector3 g = m_guard->getPos();
	for (int i = 0; i < 2; ++i) {
		float dx = m_light.lampPos[i][0] - g.x;
		// He notices once it lies ahead of him.
		if (m_lampOutSec[i] < kLampNoticeSec || fabsf(dx) > kLampNotice || dx * cosf(m_guard->getYaw()) < 0.0f) {
			continue;
		}
		if (m_guard->Relight(
			{ m_light.lampPos[i][0], m_light.lampPos[i][2] },
			{ m_light.lampPos[i][0], kLampStandZ })) {
			m_lampJob = i;
			break;
		}
	}
}

float DojoScene::SightReach(float yaw, float length) const
{
	if (!m_guard) {
		return length;
	}
	Vector3 from = m_guard->getPos();
	float dirX = cosf(yaw);
	float dirZ = -sinf(yaw);
	auto Clear = [&](float dist) {
		return !SightBlocked(from, Vector3(from.x + dirX * dist, 0.0f, from.z + dirZ * dist), false);
	};
	if (Clear(length)) {
		return length;
	}
	float low = 0.0f;
	float high = length;
	for (int i = 0; i < 8; ++i) {
		float mid = (low + high) * 0.5f;
		if (Clear(mid)) {
			low = mid;
		}
		else {
			high = mid;
		}
	}
	return low;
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

float DojoScene::BeatFloor() const
{
	switch (m_beat) {
	case Beat::Wood: return -12.5f;
	case Beat::Lamp: return kLampMarkX - 0.05f;
	case Beat::Low: return 0.3f;
	case Beat::Cover: return 2.5f;
	case Beat::Tile: return 11.6f;
	default: return -16.0f;
	}
}

float DojoScene::BeatCap() const
{
	switch (m_beat) {
	case Beat::Move:
	case Beat::Scan: return -11.2f;
	case Beat::Wood: return kWoodOutX + 0.5f;
	case Beat::Lamp:
		// The way on is through the dark, so the lamp has to go out first.
		return m_lampOut[0] ? kLampOutX + 0.1f : -1.2f;
	case Beat::Low:
		return m_guard && m_guard->IsWalking() ? kLampOutX + 0.1f : kLowOutX + 0.1f;
	case Beat::Cover:
		// Nobody goes through the gap until the guard is at his post.
		return m_guard && m_guard->IsWalking() ? kScreenX - 0.7f : kScreenOutX + 0.2f;
	case Beat::Tile: return kTileOutX + 0.2f;
	default: return 30.0f;
	}
}

Vector3 DojoScene::BeatStart() const
{
	switch (m_beat) {
	case Beat::Scan: return Vector3(kFirstMarkX, 0.9f, kLaneZ);
	case Beat::Wood: return Vector3(-11.2f, 0.9f, kLaneZ);
	case Beat::Lamp: return Vector3(-3.3f, 0.9f, kLaneZ);
	case Beat::Low: return Vector3(0.4f, 0.9f, -0.8f);
	case Beat::Cover: return Vector3(4.0f, 0.9f, -0.8f);
	case Beat::Tile: return Vector3(kScreenOutX, 0.9f, kLaneZ);
	default: return Vector3(-14.0f, 0.9f, kLaneZ);
	}
}

const Phrase* DojoScene::BeatText() const
{
	switch (m_beat) {
	case Beat::Move: return &Words::LessonMove;
	case Beat::Scan: return &Words::LessonScan;
	case Beat::Wood: return &Words::LessonWood;
	case Beat::Lamp: return m_lampOut[0] ? &Words::LessonDark : &Words::LessonLamp;
	case Beat::Low: return &Words::LessonLow;
	case Beat::Cover:
		return m_guard && m_guard->IsWalking()
			? &Words::LessonCoverMove
			: &Words::LessonCoverWait;
	case Beat::Tile: return &Words::LessonTile;
	default: return &Words::LessonTest;
	}
}

// Why the guard found the player in this lesson.
const Phrase* DojoScene::FoundText() const
{
	switch (m_beat) {
	case Beat::Wood: return &Words::MistakeWood;
	case Beat::Lamp: return m_dark ? &Words::MistakeLantern : &Words::MistakeLit;
	case Beat::Low:
		return m_ninja && m_ninja->isCrouching() ? &Words::MistakeNoCover : &Words::MistakeStanding;
	case Beat::Tile: return &Words::MistakeTile;
	default: return &Words::MistakeSeen;
	}
}

void DojoScene::SendGuardToPost(bool snap)
{
	if (!m_guard) {
		return;
	}
	switch (m_beat) {
	case Beat::Scan:
		// He walks, so the scan has a path to show.
		m_guard->Patrol({ { 0.0f, 2.0f }, { 4.4f, 2.0f } });
		break;
	case Beat::Move:
	case Beat::Wood:
		m_guard->Post(kLeftPost, { 12.0f, kLeftPost.z }, {}, 0.0f, {}, snap);
		break;
	case Beat::Lamp:
		m_guard->Post(kGapPost, { -12.0f, kGapPost.z }, {}, 0.0f, {}, snap);
		break;
	case Beat::Low:
		m_guard->Post(kTablePost, { kTablePost.x, -5.0f }, {}, 0.0f, {}, snap);
		break;
	case Beat::Cover:
		// Around the screen, through the middle of the gap.
		m_guard->Post(
			kRightPost, { 0.0f, kRightPost.z }, { kRightPost.x, 9.0f }, kWatchSec,
			{ { 3.6f, kRightPost.z } }, snap);
		break;
	case Beat::Tile:
		// Same post. Restart him only after a mistake, so he does not twitch.
		if (snap) {
			m_guard->Post(kRightPost, { 0.0f, kRightPost.z }, { kRightPost.x, 9.0f }, kWatchSec, {}, true);
		}
		break;
	default:
		m_guard->Patrol({ { -1.0f, kRightPost.z }, { 11.0f, kRightPost.z } });
		break;
	}
}

void DojoScene::BeginBeat(Beat beat)
{
	m_beat = beat;
	m_mistake = nullptr;
	m_mistakeAge = 0.0f;
	m_caught = -1.0f;
	m_suspect = 0.0f;
	m_hidden = false;
	m_usedCover = false;
	m_noisy = false;
	m_tileFired = false;
	m_tileStand = 0.0f;
	m_alerted = false;
	m_alertHeard = false;
	if (m_guard) {
		m_guard->SetSuspicion(0.0f);
	}
	SendGuardToPost(beat == Beat::Move);
	if (beat == Beat::Door) {
		BeginTest();
	}
}

// The lessons never count. Time, noise and rank start here.
void DojoScene::BeginTest()
{
	// Retry comes straight back to the test.
	DojoWantsPatrol() = true;
	// The test has its own lamps, with dark gaps between them.
	UseSavedLights();
	m_timeSec = 0.0f;
	m_loudSteps = 0;
	m_scanCount = 0;
	m_tileEver = false;
	m_alerted = false;
	m_alertHeard = false;
	m_scanLive = false;
	m_scanAge = -1.0f;
	m_scanCool = 0.0f;
	m_camKick = 0.0f;
	for (StepRing& ring : m_rings) {
		ring.live = false;
	}
	if (m_ninja) {
		Vector3 start = BeatStart();
		start.y = m_ninja->getHeight() * 0.5f;
		m_ninja->setPosition(start);
		m_camX = start.x;
	}
}

void DojoScene::Mistake(const Phrase* reason)
{
	if (m_caught >= 0.0f) {
		return;
	}
	m_mistake = reason;
	m_mistakeAge = 0.0f;
	m_caught = kCaughtSec;
	m_camKick = 1.35f;
	if (m_guard) {
		m_guard->SetSuspicion(1.0f);
	}
	Audio::Get().Play(AudioPath::Hyoshigi, 0.6f);
}

void DojoScene::RewindBeat()
{
	m_caught = -1.0f;
	m_mistakeAge = 0.0f;
	m_suspect = 0.0f;
	m_usedCover = false;
	m_alerted = false;
	m_alertHeard = false;
	if (m_beat == Beat::Lamp) {
		m_lampOut[0] = false;
	}
	m_tileFired = false;
	m_tileStand = 0.0f;
	m_noisy = false;
	m_hidden = false;
	m_scanLive = false;
	m_scanAge = -1.0f;
	m_scanCool = 0.0f;
	// Hold the player for a moment, so a held key does not repeat the mistake.
	m_freeze = kFreezeSec;
	SendGuardToPost(true);
	if (m_guard) {
		m_guard->SetSuspicion(0.0f);
	}
	if (m_ninja) {
		Vector3 start = BeatStart();
		start.y = m_ninja->getHeight() * 0.5f;
		m_ninja->setPosition(start);
	}
}

void DojoScene::ClampBeat()
{
	if (!m_ninja || m_beat == Beat::Door) {
		return;
	}
	Vector3 pos = m_ninja->getPos();
	float x = std::clamp(pos.x, BeatFloor(), BeatCap());
	if (x != pos.x) {
		pos.x = x;
		m_ninja->setPosition(pos);
	}
}

bool DojoScene::TouchesGuard() const
{
	if (!m_ninja || !m_guard) {
		return false;
	}
	Vector3 p = m_ninja->getPos();
	Vector3 g = m_guard->getPos();
	GM31::GE::Collision::BoundingBoxAABB playerBox =
		GM31::GE::Collision::SetAABB(p, kPlayerW, m_ninja->getHeight(), kPlayerD);
	GM31::GE::Collision::BoundingBoxAABB guardBox =
		GM31::GE::Collision::SetAABB(g, 0.9f, 1.8f, 0.9f);
	return GM31::GE::Collision::CollisionAABB(playerBox, guardBox);
}

bool DojoScene::SeenNow() const
{
	if (!m_guard || !m_ninja || m_beat < Beat::Wood || m_guard->IsWalking()) {
		return false;
	}
	Vector3 pos = m_ninja->getPos();
	if (!m_guard->InCone(pos, m_dark)) {
		return false;
	}
	return !SightBlocked(m_guard->getPos(), pos, m_ninja->isCrouching());
}

void DojoScene::UpdateBeat(float dt)
{
	if (!m_ninja || m_beat == Beat::Door) {
		return;
	}

	Vector3 pos = m_ninja->getPos();
	if (m_mistake && m_caught < 0.0f) {
		m_mistakeAge += dt;
		if (m_mistakeAge > kMistakeSec && m_ninja->isMoving()) {
			m_mistake = nullptr;
		}
	}

	if (m_caught >= 0.0f) {
		if (m_guard) {
			m_guard->TurnToward(pos.x, pos.z, dt);
		}
		m_caught -= dt;
		if (m_caught < 0.0f) {
			RewindBeat();
		}
		return;
	}

	ClampBeat();
	pos = m_ninja->getPos();

	// The same two ways to fail as in the test. Here they only restart the lesson.
	if (m_suspect >= 1.0f) {
		Mistake(FoundText());
		return;
	}
	if (m_beat >= Beat::Wood && !m_guard->IsWalking() && TouchesGuard()) {
		Mistake(&Words::MistakeTouched);
		return;
	}

	// Nobody leaves a lesson while the guard is looking at them, or still searching.
	bool unseen = !SeenNow() && !m_guard->IsAlert();
	if (m_hidden && m_ninja->isCrouching()) {
		m_usedCover = true;
	}
	switch (m_beat) {
	case Beat::Move: {
		float dx = pos.x - kFirstMarkX;
		float dz = pos.z - kLaneZ;
		if (dx * dx + dz * dz < 1.4f) {
			BeginBeat(Beat::Scan);
		}
		break;
	}
	case Beat::Scan:
		if (m_scanLive && m_scanAge > kScanLookSec) {
			BeginBeat(Beat::Wood);
		}
		break;
	case Beat::Wood:
		if (unseen && pos.x >= kWoodOutX) {
			BeginBeat(Beat::Lamp);
		}
		break;
	case Beat::Lamp:
		if (unseen && pos.x >= kLampOutX) {
			BeginBeat(Beat::Low);
		}
		break;
	case Beat::Low:
		// Slipping past behind his back does not teach the table.
		if (unseen && m_usedCover && pos.x >= kLowOutX) {
			BeginBeat(Beat::Cover);
		}
		break;
	case Beat::Cover:
		if (unseen && pos.x >= kScreenOutX) {
			BeginBeat(Beat::Tile);
		}
		break;
	case Beat::Tile:
		if (unseen && pos.x >= kTileOutX) {
			StartFade();
		}
		break;
	default:
		break;
	}
}

void DojoScene::StartFade()
{
	if (m_fade <= 0.0f) {
		m_fade = kFadeSec;
		Audio::Get().Play(AudioPath::FusumaClose, 0.5f);
	}
}

void DojoScene::CheckFinish() 
{
	if (m_finishSent || !m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	GM31::GE::Collision::BoundingBoxAABB playerBox =
		GM31::GE::Collision::SetAABB(p, kPlayerW, m_ninja->getHeight(), kPlayerD);
	GM31::GE::Collision::BoundingBoxAABB doorBox =
		GM31::GE::Collision::SetAABB(
			Vector3(kDoorX, kDoorY, kDoorZ), 1.6f, 3.2f, 2.5f);

	RunResult result;
	result.timeSec = m_timeSec;
	result.loudSteps = m_loudSteps;
	result.scanCount = m_scanCount;
	result.tileCreak = m_tileEver;
	result.alerted = m_alerted;
	result.parSec = kParSec;

	const Phrase* failed = nullptr;
	if (TouchesGuard()) {
		failed = &Words::CaughtByGuard;
	}
	else if (m_suspect >= 1.0f) {
		failed = &Words::SpottedByGuard;
	}
	if (failed) {
		result.cleared = false;
		result.grade = '-';
		result.reasonWords = failed;
		RunResultData::Set(result);
		m_finishSent = true;
		Audio::Get().Play(AudioPath::Cloth, 0.7f);
		SceneManager::Request("ResultScene");
		return;
	}

	if (GM31::GE::Collision::CollisionAABB(playerBox, doorBox)) {
		result.cleared = true;
		result.grade = GradeFor(m_loudSteps, m_tileEver, m_alerted, m_timeSec);
		result.reasonWords = &Words::ReachedDoor;
		RunResultData::Set(result);
		m_finishSent = true;
		Audio::Get().Play(AudioPath::FusumaOpen, 0.75f);
		SceneManager::Request("ResultScene");
	}
}

void DojoScene::UpdateSuspicion(float dt)
{
	m_hidden = false;
	if (!m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	// Hidden means: he would see the player here in the light with nothing in the way.
	bool seen = SeenNow();
	m_hidden = !seen && m_beat >= Beat::Wood && !m_guard->IsWalking() && m_guard->InCone(p, false);
	if (seen) {
		m_suspect += dt / (m_ninja->isCrouching() ? kCrouchSuspectSec : kSuspectSec);
	}
	else {
		m_suspect -= dt / 1.4f;
	}
	m_suspect = std::clamp(m_suspect, 0.0f, 1.0f);
	m_guard->SetSuspicion(m_suspect);
	if (m_guard->WasAlerted()) {
		m_alerted = true;
	}
	if (m_alerted && !m_alertHeard) {
		m_alertHeard = true;
		Audio::Get().Play(AudioPath::Hyoshigi, 0.8f);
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

	for (const Solid& solid : kSolids) {
		PushOut(Vector3(solid.x, solid.h * 0.5f, solid.z), solid.w, solid.h, solid.d);
	}
	PushOut(Vector3(-kSideX, kSideY, kSideZ), kSideT, kSideH, kSideD);
	PushOut(Vector3(kSideX, kSideY, kSideZ), kSideT, kSideH, kSideD);
	m_ninja->setPosition(pos);
}

void DojoScene::UpdateNoise(float dt)
{
	m_noisy = false;
	if (!m_ninja || !m_guard) {
		return;
	}

	Vector3 p = m_ninja->getPos();
	const FloorProp& wood = m_props[0];
	const FloorProp& tile = m_props[1];
	bool onWood = OverlapPlayer(wood.x, kWoodY, wood.z, wood.w, kWoodH, wood.d);
	bool onTile = OverlapPlayer(tile.x, 1.0f, tile.z, tile.w, 2.0f, tile.d);

	bool loudWalk = onWood && m_ninja->isMoving() && !m_ninja->isCrouching();
	if (loudWalk) {
		m_noisy = true;
		m_camKick = (std::max)(m_camKick, 1.0f);
		m_stepCool -= dt;
		if (m_stepCool <= 0.0f) {
			SpawnStep(p.x, p.z);
			m_loudSteps += 1;
			m_stepCool = 0.16f;
			Audio::Get().PlayIfIdle(AudioPath::Creak, 0.8f);
		}
		if (m_beat != Beat::Move) {
			m_guard->Hear(p.x, p.z, kHearWood);
		}
	}
	else {
		m_stepCool = 0.0f;
	}

	if (!loudWalk && m_ninja->isMoving()) {
		bool crouch = m_ninja->isCrouching();
		Audio::Get().SetBed(
			"player",
			crouch ? AudioPath::StepCrouch : AudioPath::StepQuiet,
			crouch ? 0.24f : 0.36f);
	}
	else {
		Audio::Get().ClearBed("player");
	}

	if (onTile) {
		m_tileStand += dt;
		if (m_tileStand > kTileSec && !m_tileFired) {
			m_tileFired = true;
			m_tileEver = true;
			m_noisy = true;
			m_camKick = 1.0f;
			SpawnStep(p.x, p.z);
			Audio::Get().Play(AudioPath::Creak, 0.7f, 1.45f);
			if (m_beat != Beat::Move) {
				m_guard->Hear(p.x, p.z, kHearTile);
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
	m_scanCount += 1;
	Audio::Get().Play(AudioPath::Bell, 0.55f);
	m_camKick = 1.0f;
	// The bell is faint. Only a guard nearby comes to look.
	if (m_guard) {
		m_guard->Hear(p.x, p.z, kHearScan);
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

void DojoScene::DrawScanReveal()
{
	if (!m_scanLive || m_scanAge < 0.0f) {
		return;
	}

	float t = std::clamp(m_scanAge / kScanDuration, 0.0f, 1.0f);
	float grow = 1.0f - (1.0f - t) * (1.0f - t);
	float radius = grow * GameSettings::Get().scanMaxRadius;
	float radiusSq = radius * radius;
	// The marks shrink away at the end instead of turning dark.
	float size = std::clamp((1.0f - t) * 3.0f, 0.0f, 1.0f);

	auto Inside = [&](float x, float z) {
		float dx = x - m_scanOrigin.x;
		float dz = z - m_scanOrigin.z;
		return dx * dx + dz * dz <= radiusSq;
	};

	// Floor where the guard sees the player from far.
	const Color lit(1.0f, 0.68f, 0.24f, 1.0f);
	const Color litGlow(0.60f, 0.36f, 0.08f, 1.0f);
	for (float x = -15.5f; x < 20.0f; x += 1.0f) {
		for (float z = -1.25f; z < 4.2f; z += 0.9f) {
			if (Inside(x, z) && LightAt(Vector3(x, 0.9f, z)) >= kDarkBelow) {
				BoxDrawerDraw(0.26f * size, 0.04f, 0.26f * size, lit, x, 0.13f, z, litGlow);
			}
		}
	}

	// Where he walks next. The last spot is larger.
	if (!m_guard) {
		return;
	}
	const Color step(0.25f, 0.95f, 1.0f, 1.0f);
	const Color stepGlow(0.10f, 0.60f, 0.75f, 1.0f);
	const std::vector<guard::Spot> path = m_guard->NextPath();
	for (size_t i = 1; i < path.size(); ++i) {
		float dx = path[i].x - path[i - 1].x;
		float dz = path[i].z - path[i - 1].z;
		int count = (std::max)(1, static_cast<int>(sqrtf(dx * dx + dz * dz) / 0.7f));
		for (int k = 1; k <= count; ++k) {
			float along = static_cast<float>(k) / count;
			float x = path[i - 1].x + dx * along;
			float z = path[i - 1].z + dz * along;
			if (Inside(x, z)) {
				float w = (i + 1 == path.size() && k == count ? 0.9f : 0.34f) * size;
				BoxDrawerDraw(w, 0.06f, w, step, x, 0.17f, z, stepGlow);
			}
		}
	}
}

void DojoScene::UpdatePlay(uint64_t deltatime, float dt)
{
	bool held = m_caught >= 0.0f || m_freeze > 0.0f || m_fade > 0.0f || m_finishSent;
	m_freeze = (std::max)(0.0f, m_freeze - dt);
	if (m_ninja) {
		if (held) {
			m_ninja->Stop();
		}
		else {
			m_ninja->update(deltatime);
			ResolveSolid();
			bool crouch = m_ninja->isCrouching();
			if (crouch != m_wasCrouch) {
				Audio::Get().Play(AudioPath::Cloth, crouch ? 0.5f : 0.32f);
				m_wasCrouch = crouch;
			}
		}
	}

	if (m_fade > 0.0f) {
		float before = m_fade;
		m_fade = (std::max)(0.0f, m_fade - dt);
		// Change over while the screen is black.
		if (before > kFadeSec * 0.5f && m_fade <= kFadeSec * 0.5f) {
			BeginBeat(Beat::Door);
		}
		Audio::Get().ClearBed("player");
		Audio::Get().ClearBed("guard");
		return;
	}

	UpdateLamps(dt, held);
	UpdateLight();
	UpdateNoise(dt);
	if (m_beat != Beat::Move) {
		UpdateScan(dt);
		if (!held) {
			TryCastScan();
		}
	}

	if (m_guard && m_ninja && m_beat != Beat::Move) {
		Vector3 p = m_ninja->getPos();
		m_guard->SetPlayerDark(m_dark);
		if (m_caught < 0.0f) {
			UpdateSuspicion(dt);
			// He stops and follows the player with his eyes.
			if (SeenNow()) {
				m_guard->TurnToward(p.x, p.z, dt);
			}
			else {
				m_guard->update(deltatime);
			}
		}
		float gx = m_guard->getPos().x;
		float gz = m_guard->getPos().z;
		float dx = gx - m_guardLastX;
		float dz = gz - m_guardLastZ;
		float dist = sqrtf(dx * dx + dz * dz);
		if (dist > 0.02f && dist < 2.5f) {
			Audio::Get().SetBed("guard", AudioPath::StepGuard, 0.4f);
		}
		else {
			Audio::Get().ClearBed("guard");
		}
		m_guardLastX = gx;
		m_guardLastZ = gz;
	}
	UpdateBeat(dt);
}

void DojoScene::update(uint64_t deltatime) 
{
	auto& input = CInputManager::GetInstance();
	if (PauseMenuHandleInput(m_pause)) {
		Audio::Get().SetPaused(true);
		return;
	}
	Audio::Get().SetPaused(false);
	if (m_pause.extraChosen) {
		m_pause.extraChosen = false;
		StartFade();
	}
	if (m_beat == Beat::Door) {
		m_pause.extra = nullptr;
	}

	if (input.IsKeyTriggered(DIK_F1)) {
		m_debug = !m_debug;
		m_grab = -1;
		if (m_debug) {
			m_freePos = m_camera.GetPosition();
			Vector3 to = m_camera.GetLookat() - m_freePos;
			float len = to.Length();
			if (len > 0.001f) {
				m_freeYaw = atan2f(to.x, to.z);
				m_freePitch = asinf(std::clamp(to.y / len, -1.0f, 1.0f));
			}
		}
	}

	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	UpdatePlayerMesh(dt);
	if (!m_debug) {
		m_timeSec += dt;
	}
	m_camKick = (std::max)(0.0f, m_camKick - dt * 2.2f);

	Renderer::SetClearColor(0.055f, 0.06f, 0.11f);

	if (m_debug) {
		Audio::Get().ClearBed("player");
		Audio::Get().ClearBed("guard");
		UpdateFreeCamera(dt);
		UpdateLightGrab();
	}
	else {
		UpdatePlay(deltatime, dt);
	}

	if (!m_debug && m_ninja) {
		float targetX = m_ninja->getPos().x;
		targetX = (std::max)(-14.0f, (std::min)(16.0f, targetX));
		m_camX += (targetX - m_camX) * (1.0f - expf(-dt * 4.0f));
		float kickZ = m_camKick * 1.6f;
		m_camera.SetPosition(Vector3(m_camX, 8.3f, -26.5f + kickZ * 0.4f));
		m_camera.SetLookat(Vector3(m_camX, 2.15f, 1.0f + kickZ * 0.35f));
	}
	m_camera.Update();

	if (!m_debug && m_beat == Beat::Door) {
		CheckFinish();
	}
}

void DrawHoleWall(bool forLight)
{
	const float z = kWindowZ;
	const float wallY = 4.2f;
	const float wallH = 8.5f;
	const float wallBottom = wallY - wallH * 0.5f;
	const float wallTop = wallY + wallH * 0.5f;
	const float holeX = kWindowX;
	const float holeY = kWindowY;
	const float holeW = kWindowW;
	const float holeH = kWindowH;
	const float holeLeft = holeX - holeW * 0.5f;
	const float holeRight = holeX + holeW * 0.5f;
	const float holeBottom = holeY - holeH * 0.5f;
	const float holeTop = holeY + holeH * 0.5f;
	Color wall(0.40f, 0.30f, 0.22f, 1.0f);
	Color timber(0.20f, 0.13f, 0.08f, 1.0f);
	Color none(0.0f, 0.0f, 0.0f, 0.0f);
	Color plaster(0.0f, 0.0f, 0.0f, kPlaster);

	auto Solid = [&](float w, float h, float x, float y, Color col) {
		if (forLight) {
			g_blockShader.SetGPU();
		}
		BoxDrawerDraw(w, h, 0.4f, col, x, y, z, forLight ? none : plaster, !forLight);
	};

	float leftW = holeLeft - (-24.0f);
	float rightW = 24.0f - holeRight;
	float bottomH = holeBottom - wallBottom;
	float topH = wallTop - holeTop;
	Solid(leftW, wallH, -24.0f + leftW * 0.5f, wallY, wall);
	Solid(rightW, wallH, holeRight + rightW * 0.5f, wallY, wall);
	Solid(holeW, bottomH, holeX, wallBottom + bottomH * 0.5f, wall);
	Solid(holeW, topH, holeX, holeTop + topH * 0.5f, wall);

	// Timber frame and lattice. Only for the eye: the hiding rule treats the window as open,
	// so standing between the bars still counts as in the moonlight.
	auto Timber = [&](float w, float h, float d, float x, float y, float zz) {
		if (forLight) {
			g_blockShader.SetGPU();
		}
		BoxDrawerDraw(w, h, d, timber, x, y, zz, none, !forLight);
	};
	if (!forLight) {
		Timber(holeW + 0.5f, 0.24f, 0.55f, holeX, holeTop, z);
		Timber(holeW + 0.5f, 0.24f, 0.55f, holeX, holeBottom + 0.05f, z);
		Timber(0.24f, holeH, 0.55f, holeLeft, holeY, z);
		Timber(0.24f, holeH, 0.55f, holeRight, holeY, z);
	}
	const int bars = 7;
	for (int i = 1; i <= bars; ++i) {
		Timber(0.07f, holeH, 0.10f, holeLeft + holeW * i / (bars + 1), holeY, z);
	}
	Timber(holeW, 0.07f, 0.10f, holeX, holeBottom + holeH * 0.62f, z);

	if (forLight) {
		g_blockShader.SetGPU();
	}
	BoxDrawerDraw(kSideT, kSideH, kSideD, wall, -kSideX, kSideY, kSideZ, forLight ? none : plaster, !forLight);
	BoxDrawerDraw(kSideT, kSideH, kSideD, wall, kSideX, kSideY, kSideZ, forLight ? none : plaster, !forLight);
}

// Everything that throws a shadow. Used by the moon, the lamps and the lantern.
void DojoScene::DrawCasters(bool withGuard)
{
	for (const Solid& solid : kSolids) {
		g_blockShader.SetGPU();
		BoxDrawerDraw(
			solid.w, solid.h, solid.d,
			Color(1.0f, 1.0f, 1.0f, 1.0f),
			solid.x, solid.h * 0.5f, solid.z,
			Color(0.0f, 0.0f, 0.0f, 1.0f),
			false);
	}
	if (withGuard && m_guard && m_beat != Beat::Move) {
		DrawDojoMesh(
			"dojo_monk",
			m_guard->getPos().x,
			kMonkFoot,
			m_guard->getPos().z,
			kMonkScale, kMonkScale, kMonkScale,
			m_guard->getYaw() + kModelYaw,
			&g_blockShader);
	}
	if (m_ninja) {
		float stand = m_ninja->isCrouching() ? 1.15f / 1.8f : 1.0f;
		DrawPlayerMesh(
			m_ninja->getPos().x,
			0.0f,
			m_ninja->getPos().z,
			m_ninja->getYaw(),
			stand,
			&g_blockShader);
	}
	DrawDojoMesh("dojo_door", kDoorX, -0.53f, kDoorZ - 1.65f, 100.0f, 100.0f, 100.0f, 0.0f, &g_blockShader);
	g_blockShader.SetGPU();
	BoxDrawerDraw(3.2f, 4.0f, 1.2f, Color(1.0f, 1.0f, 1.0f, 1.0f), -18.0f, 2.2f, 2.2f, Color(0.0f, 0.0f, 0.0f, 1.0f), false);
}

// The flame, a little in front of the wall. On the wall itself its light would only graze it.
Vector3 DojoScene::LampEye(int lamp) const
{
	return Vector3(
		m_light.lampPos[lamp][0],
		m_light.lampPos[lamp][1],
		(std::min)(m_light.lampPos[lamp][2], kWindowZ - 0.2f - kLampOffWall));
}

void DojoScene::DrawLampShadows()
{
	if (m_lampsLive) {
		// From the wall, down and into the hall.
		Vector3 dir(0.0f, -0.70f, -0.714f);
		for (int i = 0; i < 2; ++i) {
			if (m_lampGlow[i] < 0.01f) {
				continue;
			}
			Vector3 eye = LampEye(i);
			Renderer::BeginLocalShadow(i, eye, dir, 2.2f, 40.0f);
			DrawCasters(true);
		}
	}
	if (m_guard && m_beat != Beat::Move) {
		Vector3 eye;
		Vector3 dir;
		m_guard->LanternView(eye, dir);
		// Without the guard: he would stand in his own light.
		Renderer::BeginLocalShadow(kLanternShadow, eye, dir, 2.0f, 20.0f);
		DrawCasters(false);
	}
	Renderer::EndLocalShadows();
}

void DojoScene::DrawWindowLight()
{
	LIGHT light = Renderer::GetLight();
	Vector3 dir(light.Direction.x, light.Direction.y, light.Direction.z);
	if (dir.Length() < 0.001f) {
		dir = Vector3(0.0f, -1.0f, 0.0f);
	}
	dir.Normalize();
	Vector3 hint(0.0f, 1.0f, 0.0f);
	if (fabsf(dir.Dot(hint)) > 0.95f) {
		hint = Vector3(0.0f, 0.0f, 1.0f);
	}
	Vector3 right = hint.Cross(dir);
	right.Normalize();
	Vector3 up = dir.Cross(right);
	up.Normalize();
	const Vector3 hallMin(-25.0f, -1.0f, -6.0f);
	const Vector3 hallMax(25.0f, 9.0f, 8.0f);
	Vector3 eye = m_moonAimLive
		? MoonDiscPosition(m_light.dir)
		: Vector3(16.0f, 12.0f, 7.0f);
	float minR = 1.0e9f;
	float maxR = -1.0e9f;
	float minU = 1.0e9f;
	float maxU = -1.0e9f;
	float maxD = 0.0f;
	for (int i = 0; i < 8; ++i) {
		Vector3 corner(
			(i & 1) ? hallMax.x : hallMin.x,
			(i & 2) ? hallMax.y : hallMin.y,
			(i & 4) ? hallMax.z : hallMin.z);
		Vector3 fromEye = corner - eye;
		float r = fromEye.Dot(right);
		float u = fromEye.Dot(up);
		float d = fromEye.Dot(dir);
		minR = (std::min)(minR, r);
		maxR = (std::max)(maxR, r);
		minU = (std::min)(minU, u);
		maxU = (std::max)(maxU, u);
		maxD = (std::max)(maxD, d);
	}
	const float margin = 2.0f;
	const float nearZ = 0.1f;
	Matrix4x4 view = DirectX::XMMatrixLookAtLH(eye, eye + dir, up);
	Matrix4x4 proj = DirectX::XMMatrixOrthographicOffCenterLH(
		minR - margin,
		maxR + margin,
		minU - margin,
		maxU + margin,
		nearZ,
		(std::max)(nearZ + 1.0f, maxD + margin));
	Renderer::BeginWindowLightPass(view, proj);
	DrawHoleWall(true);
	g_blockShader.SetGPU();
	BoxDrawerDraw(
		50.0f, 0.35f, 12.0f,
		Color(1.0f, 1.0f, 1.0f, 1.0f),
		0.0f, 8.4f, 1.0f,
		Color(0.0f, 0.0f, 0.0f, 1.0f),
		false);

	DrawCasters(true);

	Renderer::EndWindowLightPass();
}

void DojoScene::DrawSet()
{
	if (m_lampsLive) {
		// The night behind the window, sized to the window as seen from the camera,
		// so the sky does not show above the roof.
		BoxDrawerDraw(24.0f, 11.0f, 0.2f, Color(1.0f, 1.0f, 1.0f, 1.0f), -15.0f, -0.5f, 14.0f, Color(0.0f, 0.0f, 0.0f, kSky));
	}
	DrawDojoFloor();
	DrawFloorPatches();
	DrawScreens();
	DrawTables();
	DrawDojoMesh("dojo_door", kDoorX, -0.53f, kDoorZ - 1.65f, 100.0f, 100.0f, 100.0f, 0.0f);
	{
		float pulse = 0.78f + 0.22f * sinf(m_timeSec * 3.0f);
		Color door(1.0f * pulse, 0.72f * pulse, 0.22f * pulse, 1.0f);
		const float frameZ = kDoorZ - 1.9f;
		BoxDrawerDraw(0.28f, 3.6f, 0.28f, door, kDoorX - 1.15f, 1.8f, frameZ, door);
		BoxDrawerDraw(0.28f, 3.6f, 0.28f, door, kDoorX + 1.15f, 1.8f, frameZ, door);
		BoxDrawerDraw(2.6f, 0.28f, 0.28f, door, kDoorX, 3.5f, frameZ, door);
		BoxDrawerDraw(0.7f, 0.36f, 0.36f, door, kDoorX, 3.85f, frameZ, door);
		BoxDrawerDraw(2.6f, 0.1f, 2.2f, door, kDoorX, 0.1f, kDoorZ - 0.8f, door);
	}
	DrawHoleWall(false);
	auto DrawMark = [&](float x, float z, Color color) {
		float pulse = 0.72f + 0.28f * sinf(m_timeSec * 4.0f);
		Color glow(color.x * pulse, color.y * pulse, color.z * pulse, 1.0f);
		BoxDrawerDraw(1.7f, 0.1f, 1.7f, glow, x, 0.1f, z, glow);
		BoxDrawerDraw(0.18f, 2.2f, 0.18f, glow, x, 1.15f, z, glow);
		BoxDrawerDraw(0.62f, 0.14f, 0.62f, glow, x, 2.25f, z, glow);
	};
	const Color cyan(0.35f, 0.95f, 1.0f, 1.0f);
	switch (m_beat) {
	case Beat::Move: DrawMark(kFirstMarkX, kLaneZ, cyan); break;
	case Beat::Wood: DrawMark(kWoodOutX, kLaneZ, cyan); break;
	case Beat::Lamp:
		if (m_lampOut[0]) {
			DrawMark(kLampOutX, -0.8f, cyan);
		}
		else {
			DrawMark(kLampMarkX, kLampMarkZ, cyan);
		}
		break;
	case Beat::Low: DrawMark(kLowOutX, -0.9f, cyan); break;
	case Beat::Cover: DrawMark(kScreenOutX, kLaneZ, cyan); break;
	case Beat::Tile: DrawMark(kTileOutX, kLaneZ, cyan); break;
	default: break;
	}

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

void DojoScene::DrawFloorPatches()
{
	// Creaky boards: warm planks with gaps. Roof tile: cold slabs.
	const FloorProp& wood = m_props[0];
	const int planks = 9;
	float plankD = wood.d / planks;
	for (int i = 0; i < planks; ++i) {
		float z = wood.z - wood.d * 0.5f + plankD * (i + 0.5f);
		Color tone = (i % 2) ? Color(0.62f, 0.30f, 0.14f, 1.0f) : Color(0.74f, 0.38f, 0.18f, 1.0f);
		BoxDrawerDraw(wood.w, 0.06f, plankD - 0.08f, tone, wood.x, 0.05f, z, Color(0.05f, 0.02f, 0.01f, 1.0f));
	}

	const FloorProp& tile = m_props[1];
	const int cols = 3;
	const int rows = 7;
	float cellW = tile.w / cols;
	float cellD = tile.d / rows;
	for (int ix = 0; ix < cols; ++ix) {
		for (int iz = 0; iz < rows; ++iz) {
			Color tone = ((ix + iz) % 2) ? Color(0.30f, 0.38f, 0.50f, 1.0f) : Color(0.38f, 0.47f, 0.60f, 1.0f);
			BoxDrawerDraw(
				cellW - 0.08f, 0.08f, cellD - 0.08f, tone,
				tile.x - tile.w * 0.5f + cellW * (ix + 0.5f), 0.06f,
				tile.z - tile.d * 0.5f + cellD * (iz + 0.5f),
				Color(0.01f, 0.02f, 0.04f, 1.0f));
		}
	}
}

void DojoScene::DrawScreens()
{
	for (const Solid& solid : kSolids) {
		if (!solid.paper) {
			continue;
		}
		Color frame(0.22f, 0.12f, 0.08f, 1.0f);
		BoxDrawerDraw(solid.w * 0.5f, solid.h - 0.2f, solid.d - 0.1f, Color(0.86f, 0.78f, 0.58f, 1.0f), solid.x, solid.h * 0.5f, solid.z, Color(0.10f, 0.08f, 0.05f, kPaper));
		BoxDrawerDraw(solid.w, 0.14f, solid.d, frame, solid.x, solid.h - 0.07f, solid.z);
		BoxDrawerDraw(solid.w, 0.14f, solid.d, frame, solid.x, 0.07f, solid.z);
		BoxDrawerDraw(solid.w, solid.h, 0.14f, frame, solid.x, solid.h * 0.5f, solid.z - solid.d * 0.5f + 0.07f);
		BoxDrawerDraw(solid.w, solid.h, 0.14f, frame, solid.x, solid.h * 0.5f, solid.z + solid.d * 0.5f - 0.07f);
	}
}

// Low cover. The body is closed, so it looks like something to hide behind.
void DojoScene::DrawTables()
{
	const Color top(0.46f, 0.25f, 0.12f, 1.0f);
	const Color body(0.28f, 0.15f, 0.08f, 1.0f);
	const Color iron(0.10f, 0.09f, 0.09f, 1.0f);
	for (const Solid& solid : kSolids) {
		if (solid.h >= kLowBelow) {
			continue;
		}
		BoxDrawerDraw(solid.w, 0.10f, solid.d, top, solid.x, solid.h - 0.05f, solid.z);
		BoxDrawerDraw(solid.w - 0.16f, solid.h - 0.10f, solid.d - 0.10f, body, solid.x, (solid.h - 0.10f) * 0.5f, solid.z);
		for (int side = -1; side <= 1; side += 2) {
			BoxDrawerDraw(0.10f, solid.h - 0.10f, solid.d - 0.04f, iron, solid.x + side * (solid.w * 0.5f - 0.40f), (solid.h - 0.10f) * 0.5f, solid.z);
		}
	}
}

void DojoScene::DrawFade()
{
	if (m_fade <= 0.0f) {
		return;
	}
	float half = kFadeSec * 0.5f;
	float dark = 1.0f - fabsf(m_fade - half) / half;
	ImGui::GetForegroundDrawList()->AddRectFilled(
		ImVec2(0.0f, 0.0f),
		ImVec2(static_cast<float>(Application::GetWidth()), static_cast<float>(Application::GetHeight())),
		IM_COL32(4, 4, 10, static_cast<int>(255.0f * std::clamp(dark * 1.4f, 0.0f, 1.0f))));
}

void DojoScene::DrawHud()
{
	const bool test = m_beat == Beat::Door;
	DojoHudView view;
	view.test = test;
	view.watched = m_beat >= Beat::Wood;
	view.lesson = static_cast<int>(m_beat);
	view.lessonCount = static_cast<int>(Beat::Door);
	view.timeSec = m_timeSec;
	view.suspect = m_suspect;
	view.hidden = m_hidden;
	view.alert = m_guard && m_guard->IsAlert();
	view.noisy = m_noisy;
	view.dark = m_dark;
	view.light01 = (std::min)(1.0f, m_lightOnPlayer / 1.5f);
	view.showScan = m_beat != Beat::Move;
	view.scanReady = m_scanCool <= 0.0f && !m_scanLive;
	view.scanRemain = m_scanCool;
	view.scanFill = 1.0f - std::clamp(m_scanCool / GameSettings::Get().scanCooldown, 0.0f, 1.0f);

	// The test only opens with one instruction. The options menu can turn hints off,
	// but the reason for a mistake always shows.
	view.mistake = m_mistake != nullptr;
	if (m_mistake) {
		view.hint = Tr(*m_mistake);
	}
	else if (m_lampNear >= 0) {
		view.hint = Tr(Words::PutOutLamp);
	}
	else if (GameSettings::Get().showHints && (!test || m_timeSec < kOpeningSec)) {
		view.hint = Tr(*BeatText());
	}
	DrawDojoHud(view);
}

void DojoScene::UpdateFreeCamera(float dt)
{
	auto& input = CInputManager::GetInstance();
	ImGuiIO& io = ImGui::GetIO();
	if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
		m_freeYaw += io.MouseDelta.x * 0.005f;
		m_freePitch -= io.MouseDelta.y * 0.005f;
		m_freePitch = std::clamp(m_freePitch, -1.2f, 1.2f);
	}

	float move = 12.0f * dt;
	if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
		move *= 2.5f;
	}
	Vector3 forward(sinf(m_freeYaw), 0.0f, cosf(m_freeYaw));
	Vector3 right(cosf(m_freeYaw), 0.0f, -sinf(m_freeYaw));
	if (input.IsKeyPressed(DIK_W)) {
		m_freePos += forward * move;
	}
	if (input.IsKeyPressed(DIK_S)) {
		m_freePos -= forward * move;
	}
	if (input.IsKeyPressed(DIK_D)) {
		m_freePos += right * move;
	}
	if (input.IsKeyPressed(DIK_A)) {
		m_freePos -= right * move;
	}
	if (input.IsKeyPressed(DIK_E)) {
		m_freePos.y += move;
	}
	if (input.IsKeyPressed(DIK_Q)) {
		m_freePos.y -= move;
	}

	float cp = cosf(m_freePitch);
	Vector3 look(
		sinf(m_freeYaw) * cp,
		sinf(m_freePitch),
		cosf(m_freeYaw) * cp);
	m_camera.SetPosition(m_freePos);
	m_camera.SetLookat(m_freePos + look);
}

namespace {
	bool MouseRay(const Camera& camera, Vector3& origin, Vector3& dir)
	{
		ImGuiIO& io = ImGui::GetIO();
		float w = (std::max)(1.0f, io.DisplaySize.x);
		float h = (std::max)(1.0f, io.DisplaySize.y);
		float x = (io.MousePos.x / w) * 2.0f - 1.0f;
		float y = 1.0f - (io.MousePos.y / h) * 2.0f;
		Matrix4x4 view = DirectX::XMMatrixLookAtLH(camera.GetPosition(), camera.GetLookat(), camera.GetUP());
		float aspect = w / h;
		Matrix4x4 proj = DirectX::XMMatrixPerspectiveFovLH(DirectX::XMConvertToRadians(45.0f), aspect, 1.0f, 10000.0f);
		Matrix4x4 inv = (view * proj).Invert();
		Vector4 nearP = Vector4::Transform(Vector4(x, y, 0.0f, 1.0f), inv);
		Vector4 farP = Vector4::Transform(Vector4(x, y, 1.0f, 1.0f), inv);
		if (fabsf(nearP.w) < 0.0001f || fabsf(farP.w) < 0.0001f) {
			return false;
		}
		Vector3 n(nearP.x / nearP.w, nearP.y / nearP.w, nearP.z / nearP.w);
		Vector3 f(farP.x / farP.w, farP.y / farP.w, farP.z / farP.w);
		origin = n;
		dir = f - n;
		float len = dir.Length();
		if (len < 0.0001f) {
			return false;
		}
		dir /= len;
		return true;
	}

	bool ProjectToScreen(const Camera& camera, const Vector3& world, float& sx, float& sy)
	{
		ImGuiIO& io = ImGui::GetIO();
		Matrix4x4 view = DirectX::XMMatrixLookAtLH(camera.GetPosition(), camera.GetLookat(), camera.GetUP());
		float aspect = io.DisplaySize.x / (std::max)(1.0f, io.DisplaySize.y);
		Matrix4x4 proj = DirectX::XMMatrixPerspectiveFovLH(DirectX::XMConvertToRadians(45.0f), aspect, 1.0f, 10000.0f);
		Vector4 clip = Vector4::Transform(Vector4(world.x, world.y, world.z, 1.0f), view * proj);
		if (clip.w <= 0.05f) {
			return false;
		}
		float ndcX = clip.x / clip.w;
		float ndcY = clip.y / clip.w;
		sx = (ndcX * 0.5f + 0.5f) * io.DisplaySize.x;
		sy = (1.0f - (ndcY * 0.5f + 0.5f)) * io.DisplaySize.y;
		return true;
	}
}

void DojoScene::UpdateLightGrab()
{
	ImGuiIO& io = ImGui::GetIO();
	if (io.WantCaptureMouse) {
		m_grab = -1;
		return;
	}

	Vector3 moonFocus(kMoonFocusX, kMoonFocusY, kMoonFocusZ);
	Vector3 moonMark = MoonDiscPosition(m_light.dir);
	Vector3 marks[kLightMarks + kPropCount] = {
		moonMark,
		Vector3(m_light.lampPos[0][0], m_light.lampPos[0][1], m_light.lampPos[0][2]),
		Vector3(m_light.lampPos[1][0], m_light.lampPos[1][1], m_light.lampPos[1][2]),
		Vector3(m_props[0].x, 0.35f, m_props[0].z),
		Vector3(m_props[1].x, 0.35f, m_props[1].z),
	};

	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
		m_grab = -1;
		float best = 80.0f;
		for (int i = 0; i < kLightMarks + kPropCount; ++i) {
			float sx = 0.0f;
			float sy = 0.0f;
			if (!ProjectToScreen(m_camera, marks[i], sx, sy)) {
				continue;
			}
			float dx = io.MousePos.x - sx;
			float dy = io.MousePos.y - sy;
			float dist = sqrtf(dx * dx + dy * dy);
			float limit = (i == 0) ? 72.0f : 28.0f;
			if (dist < limit && dist < best) {
				best = dist;
				m_grab = i;
			}
		}
		if (m_grab >= kLightMarks) {
			m_selected = m_grab - kLightMarks;
		}
	}
	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
		m_grab = -1;
		return;
	}
	if (m_grab < 0) {
		return;
	}

	Vector3 origin;
	Vector3 ray;
	if (!MouseRay(m_camera, origin, ray)) {
		return;
	}

	if (m_grab == 0) {
		Vector3 oc = origin - moonFocus;
		float b = ray.Dot(oc);
		float c = oc.Dot(oc) - kMoonRadius * kMoonRadius;
		float disc = b * b - c;
		if (disc < 0.0f) {
			return;
		}
		float t = -b - sqrtf(disc);
		if (t < 0.0f) {
			t = -b + sqrtf(disc);
		}
		if (t < 0.0f) {
			return;
		}
		Vector3 hit = origin + ray * t;
		Vector3 dir = moonFocus - hit;
		if (dir.Length() > 0.001f) {
			dir.Normalize();
			m_light.dir[0] = dir.x;
			m_light.dir[1] = dir.y;
			m_light.dir[2] = dir.z;
			m_moonAimLive = true;
		}
		return;
	}

	if (m_grab >= kLightMarks) {
		int prop = m_grab - kLightMarks;
		if (prop < 0 || prop >= kPropCount || fabsf(ray.y) < 0.0001f) {
			return;
		}
		float t = (0.35f - origin.y) / ray.y;
		if (t < 0.0f) {
			return;
		}
		Vector3 hit = origin + ray * t;
		m_props[prop].x = hit.x;
		m_props[prop].z = hit.z;
		m_selected = prop;
		return;
	}

	int lamp = m_grab - 1;
	if (fabsf(ray.y) < 0.0001f) {
		return;
	}
	float planeY = m_light.lampPos[lamp][1];
	float t = (planeY - origin.y) / ray.y;
	if (t < 0.0f) {
		return;
	}
	Vector3 hit = origin + ray * t;
	m_light.lampPos[lamp][0] = hit.x;
	m_light.lampPos[lamp][2] = hit.z;
	m_lampsLive = true;
}

void DojoScene::DrawLightMarkers()
{
	Vector3 moonDir = MoonDirection(m_light.dir);
	Vector3 moonMark = MoonDiscPosition(m_light.dir);
	Vector3 step = moonDir * 1.4f;
	for (int i = 1; i <= 4; ++i) {
		Vector3 p = moonMark + step * static_cast<float>(i);
		BoxDrawerDraw(0.18f, 0.18f, 0.18f, Color(0.75f, 0.85f, 1.0f, 1.0f), p.x, p.y, p.z);
	}

	for (int i = 0; i < 2; ++i) {
		BoxDrawerDraw(
			0.55f, 0.55f, 0.55f,
			Color(m_light.lampColor[i][0], m_light.lampColor[i][1], m_light.lampColor[i][2], 1.0f),
			m_light.lampPos[i][0], m_light.lampPos[i][1], m_light.lampPos[i][2],
			Color(m_light.lampColor[i][0] * 0.6f, m_light.lampColor[i][1] * 0.4f, m_light.lampColor[i][2] * 0.15f, 1.0f));
	}

	for (int i = 0; i < kPropCount; ++i) {
		bool selected = i == m_selected;
		Color mark = i == 0
			? Color(0.92f, 0.55f, 0.18f, 1.0f)
			: Color(0.95f, 0.86f, 0.28f, 1.0f);
		if (selected) {
			mark = Color(0.25f, 1.0f, 0.45f, 1.0f);
		}
		BoxDrawerDraw(m_props[i].w, 0.05f, m_props[i].d, mark, m_props[i].x, 0.14f, m_props[i].z);
		BoxDrawerDraw(0.4f, 0.4f, 0.4f, mark, m_props[i].x, 0.35f, m_props[i].z);
	}
}

void DojoScene::ResetFloorProps()
{
	m_props[0] = { "Creaky wood", -6.5f, 1.15f, 5.0f, 6.7f };
	m_props[1] = { "Roof tile", 14.5f, 1.15f, 3.0f, 6.7f };
	if (m_selected < 0 || m_selected >= kPropCount) {
		m_selected = 0;
	}
}

bool DojoScene::LoadFloorProps()
{
	FILE* file = nullptr;
	if (fopen_s(&file, "assets/dojo_layout.txt", "r") != 0 || !file) {
		snprintf(m_editorNote, sizeof(m_editorNote), "No saved layout");
		return false;
	}
	FloorProp loaded[kPropCount] = { m_props[0], m_props[1] };
	bool ok = true;
	for (int i = 0; i < kPropCount; ++i) {
		float x = 0.0f;
		float z = 0.0f;
		float w = 0.0f;
		float d = 0.0f;
		if (fscanf_s(file, "%f %f %f %f", &x, &z, &w, &d) != 4) {
			ok = false;
			break;
		}
		loaded[i].x = x;
		loaded[i].z = z;
		loaded[i].w = w;
		loaded[i].d = d;
	}
	fclose(file);
	if (!ok) {
		snprintf(m_editorNote, sizeof(m_editorNote), "Layout file is unreadable");
		return false;
	}
	for (int i = 0; i < kPropCount; ++i) {
		m_props[i].x = loaded[i].x;
		m_props[i].z = loaded[i].z;
		m_props[i].w = loaded[i].w;
		m_props[i].d = loaded[i].d;
	}
	snprintf(m_editorNote, sizeof(m_editorNote), "Loaded assets/dojo_layout.txt");
	return true;
}

void DojoScene::SaveFloorProps()
{
	FILE* file = nullptr;
	if (fopen_s(&file, "assets/dojo_layout.txt", "w") != 0 || !file) {
		snprintf(m_editorNote, sizeof(m_editorNote), "Save failed");
		return;
	}
	for (int i = 0; i < kPropCount; ++i) {
		fprintf(file, "%f %f %f %f\n", m_props[i].x, m_props[i].z, m_props[i].w, m_props[i].d);
	}
	fclose(file);
	snprintf(m_editorNote, sizeof(m_editorNote), "Saved assets/dojo_layout.txt");
}

void DojoScene::ResetLights()
{
	m_light = LightTune{};
}

const char* DojoScene::LightFile() const
{
	return m_beat == Beat::Door ? "assets/dojo_lights_test.txt" : "assets/dojo_lights.txt";
}

void DojoScene::UseSavedLights()
{
	ResetLights();
	for (int i = 0; i < 2; ++i) {
		m_lampOut[i] = false;
		m_lampGlow[i] = 1.0f;
		m_lampOutSec[i] = 0.0f;
	}
	m_lampNear = -1;
	m_lampJob = -1;
	bool loaded = LoadLights();
	m_lampsLive = loaded;
	m_moonAimLive = loaded;
	m_moonTintLive = loaded;
	if (!loaded) {
		m_lightNote[0] = '\0';
	}
}

bool DojoScene::LoadLights()
{
	FILE* file = nullptr;
	if (fopen_s(&file, LightFile(), "r") != 0 || !file) {
		snprintf(m_lightNote, sizeof(m_lightNote), "No saved lights");
		return false;
	}
	LightTune loaded{};
	int follow = 1;
	int shoji = 1;
	bool ok = true;
	auto Need = [&](int count, int got) {
		if (got != count) {
			ok = false;
		}
	};
	Need(1, fscanf_s(file, "%d", &follow));
	Need(3, fscanf_s(file, "%f %f %f", &loaded.dir[0], &loaded.dir[1], &loaded.dir[2]));
	Need(1, fscanf_s(file, "%f", &loaded.intensity));
	Need(3, fscanf_s(file, "%f %f %f", &loaded.diffuse[0], &loaded.diffuse[1], &loaded.diffuse[2]));
	Need(3, fscanf_s(file, "%f %f %f", &loaded.ambient[0], &loaded.ambient[1], &loaded.ambient[2]));
	for (int i = 0; i < 2 && ok; ++i) {
		Need(4, fscanf_s(file, "%f %f %f %f",
			&loaded.lampPos[i][0], &loaded.lampPos[i][1], &loaded.lampPos[i][2], &loaded.lampIntensity[i]));
		Need(4, fscanf_s(file, "%f %f %f %f",
			&loaded.lampColor[i][0], &loaded.lampColor[i][1], &loaded.lampColor[i][2], &loaded.lampRange[i]));
	}
	Need(1, fscanf_s(file, "%d", &shoji));
	fclose(file);
	if (!ok) {
		snprintf(m_lightNote, sizeof(m_lightNote), "Light file is unreadable");
		return false;
	}
	loaded.followAlert = follow != 0;
	loaded.shoji = shoji != 0;
	m_light = loaded;
	snprintf(m_lightNote, sizeof(m_lightNote), "Loaded %s", LightFile());
	return true;
}

void DojoScene::SaveLights()
{
	FILE* file = nullptr;
	if (fopen_s(&file, LightFile(), "w") != 0 || !file) {
		snprintf(m_lightNote, sizeof(m_lightNote), "Save failed");
		return;
	}
	fprintf(file, "%d\n", m_light.followAlert ? 1 : 0);
	fprintf(file, "%f %f %f\n", m_light.dir[0], m_light.dir[1], m_light.dir[2]);
	fprintf(file, "%f\n", m_light.intensity);
	fprintf(file, "%f %f %f\n", m_light.diffuse[0], m_light.diffuse[1], m_light.diffuse[2]);
	fprintf(file, "%f %f %f\n", m_light.ambient[0], m_light.ambient[1], m_light.ambient[2]);
	for (int i = 0; i < 2; ++i) {
		fprintf(file, "%f %f %f %f\n",
			m_light.lampPos[i][0], m_light.lampPos[i][1], m_light.lampPos[i][2], m_light.lampIntensity[i]);
		fprintf(file, "%f %f %f %f\n",
			m_light.lampColor[i][0], m_light.lampColor[i][1], m_light.lampColor[i][2], m_light.lampRange[i]);
	}
	fprintf(file, "%d\n", m_light.shoji ? 1 : 0);
	fclose(file);
	snprintf(m_lightNote, sizeof(m_lightNote), "Saved %s", LightFile());
}

void DojoScene::ApplyRoomLamps()
{
	ROOM_LAMPS lamps{};
	lamps.mood = 1.0f;
	// Where the moon through the middle of the window lands.
	Vector3 moon = MoonDirection(m_light.dir);
	float fall = kWindowY / (std::max)(-moon.y, 0.1f);
	lamps.moonPool[0] = kWindowX + moon.x * fall;
	lamps.moonPool[1] = kWindowZ + moon.z * fall;
	if (m_ninja) {
		lamps.figure[0][0] = m_ninja->getPos().x;
		lamps.figure[0][1] = m_ninja->getPos().z;
		lamps.figure[0][2] = 0.55f;
		lamps.figure[0][3] = 0.75f;
	}
	if (m_guard && m_beat != Beat::Move) {
		lamps.figure[1][0] = m_guard->getPos().x;
		lamps.figure[1][1] = m_guard->getPos().z;
		lamps.figure[1][2] = 0.60f;
		lamps.figure[1][3] = 0.75f;
	}
	Vector3 eye = m_camera.GetPosition();
	lamps.eye[0] = eye.x;
	lamps.eye[1] = eye.y;
	lamps.eye[2] = eye.z;
	for (int i = 0; i < 2; ++i) {
		Vector3 flame = LampEye(i);
		lamps.posIntensity[i][0] = flame.x;
		lamps.posIntensity[i][1] = flame.y;
		lamps.posIntensity[i][2] = flame.z;
		lamps.posIntensity[i][3] = m_light.lampIntensity[i] * m_lampGlow[i];
		lamps.colorRange[i][0] = m_light.lampColor[i][0];
		lamps.colorRange[i][1] = m_light.lampColor[i][1];
		lamps.colorRange[i][2] = m_light.lampColor[i][2];
		lamps.colorRange[i][3] = m_light.lampRange[i];
	}
	Renderer::SetRoomLamps(lamps);
	// Wall lamps: a paper box in a wooden frame, on a board fixed to the wall.
	const Color wood(0.16f, 0.10f, 0.06f, 1.0f);
	for (int i = 0; i < 2; ++i) {
		const float glow = m_lampGlow[i];
		const float x = m_light.lampPos[i][0];
		const float y = m_light.lampPos[i][1];
		const float z = m_light.lampPos[i][2];
		const float* c = m_light.lampColor[i];
		const float body = 0.55f + 0.45f * glow;
		BoxDrawerDraw(
			0.56f, 0.62f, 0.36f,
			Color((0.86f + (c[0] - 0.86f) * glow) * body, (0.80f + (c[1] - 0.80f) * glow) * body, (0.66f + (c[2] - 0.66f) * glow) * body, 1.0f),
			x, y, z,
			Color(c[0] * 1.9f * glow, c[1] * 2.0f * glow, c[2] * 2.6f * glow, 1.0f));
		BoxDrawerDraw(0.80f, 1.10f, 0.06f, wood, x, y + 0.05f, z + 0.19f);
		BoxDrawerDraw(0.72f, 0.07f, 0.46f, wood, x, y + 0.345f, z - 0.02f);
		BoxDrawerDraw(0.64f, 0.06f, 0.42f, wood, x, y - 0.33f, z - 0.02f);
		for (int side = -1; side <= 1; side += 2) {
			BoxDrawerDraw(0.05f, 0.64f, 0.05f, wood, x + side * 0.28f, y, z - 0.18f);
		}
		BoxDrawerDraw(0.58f, 0.035f, 0.04f, wood, x, y + 0.08f, z - 0.185f);
	}
}

void DojoScene::ApplyLightDebug(float alert01, float noise01)
{
	LIGHT light = Renderer::GetLight();
	if (m_moonAimLive) {
		Vector4 dir(m_light.dir[0], m_light.dir[1], m_light.dir[2], 0.0f);
		if (dir.Length() > 0.001f) {
			dir.Normalize();
			light.Direction = dir;
		}
	}
	if (!m_moonTintLive) {
		Renderer::SetLight(light);
		return;
	}
	float moon = m_light.intensity;
	if (!m_light.followAlert) {
		light.Diffuse = Color(m_light.diffuse[0] * moon, m_light.diffuse[1] * moon, m_light.diffuse[2] * moon, 1.0f);
		light.Ambient = Color(m_light.ambient[0], m_light.ambient[1], m_light.ambient[2], 1.0f);
	}
	else {
		float heat = alert01 * 0.65f + noise01 * 0.28f;
		if (heat > 1.0f) {
			heat = 1.0f;
		}
		light.Diffuse = Color(
			(m_light.diffuse[0] + heat * 0.30f) * moon,
			(m_light.diffuse[1] + heat * 0.06f) * moon,
			(m_light.diffuse[2] - heat * 0.28f) * moon,
			1.0f);
		light.Ambient = Color(
			m_light.ambient[0] + heat * 0.02f,
			m_light.ambient[1] + heat * 0.01f,
			m_light.ambient[2],
			1.0f);
	}
	Renderer::SetLight(light);
}

void DojoScene::DrawLightDebug()
{
	ImGui::SetNextWindowPos(ImVec2(static_cast<float>(Application::GetWidth()) - 380.0f, 12.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(360.0f, 680.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("Dojo editor  (F1)");
	ImGui::TextUnformatted("RMB look. WASD move. Q/E height. LMB drag a marker.");
	ImGui::Separator();
	ImGui::TextUnformatted("Floor props");
	for (int i = 0; i < kPropCount; ++i) {
		ImGui::PushID(i + 100);
		if (ImGui::Selectable(m_props[i].name, m_selected == i)) {
			m_selected = i;
		}
		ImGui::PopID();
	}
	if (m_selected >= 0 && m_selected < kPropCount) {
		FloorProp& prop = m_props[m_selected];
		ImGui::DragFloat("X", &prop.x, 0.05f, -30.0f, 30.0f);
		ImGui::DragFloat("Z", &prop.z, 0.05f, -30.0f, 30.0f);
		ImGui::DragFloat("Width", &prop.w, 0.05f, 0.4f, 20.0f);
		ImGui::DragFloat("Depth", &prop.d, 0.05f, 0.4f, 20.0f);
	}
	if (ImGui::Button("Save layout")) {
		SaveFloorProps();
	}
	ImGui::SameLine();
	if (ImGui::Button("Reload")) {
		LoadFloorProps();
	}
	ImGui::SameLine();
	if (ImGui::Button("Reset props")) {
		ResetFloorProps();
		m_editorNote[0] = '\0';
	}
	if (m_editorNote[0] != '\0') {
		ImGui::TextUnformatted(m_editorNote);
	}
	ImGui::Separator();
	ImGui::TextUnformatted("Lights");
	auto TouchMoon = [&]() {
		if (ImGui::IsItemEdited()) {
			m_moonTintLive = true;
		}
	};
	auto TouchLamp = [&]() {
		if (ImGui::IsItemEdited()) {
			m_lampsLive = true;
		}
	};
	ImGui::Checkbox("Warm when alert or noisy", &m_light.followAlert);
	TouchMoon();
	ImGui::DragFloat3("Moon direction", m_light.dir, 0.01f, -1.0f, 1.0f);
	if (ImGui::IsItemEdited()) {
		m_moonAimLive = true;
	}
	ImGui::SliderFloat("Moon intensity", &m_light.intensity, 0.0f, 4.0f);
	TouchMoon();
	ImGui::ColorEdit3("Moon color", m_light.diffuse, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
	TouchMoon();
	ImGui::ColorEdit3("Ambient", m_light.ambient);
	TouchMoon();
	ImGui::Separator();
	for (int i = 0; i < 2; ++i) {
		ImGui::PushID(i);
		ImGui::Text("Lantern %d", i + 1);
		ImGui::DragFloat3("Position", m_light.lampPos[i], 0.05f, -30.0f, 30.0f);
		TouchLamp();
		ImGui::SliderFloat("Intensity", &m_light.lampIntensity[i], 0.0f, 20.0f);
		TouchLamp();
		ImGui::ColorEdit3("Color", m_light.lampColor[i]);
		TouchLamp();
		ImGui::SliderFloat("Range", &m_light.lampRange[i], 0.5f, 40.0f);
		TouchLamp();
		ImGui::PopID();
	}
	ImGui::Separator();
	ImGui::Checkbox("Window shadow", &m_light.shoji);
	if (ImGui::Button("Save lights")) {
		SaveLights();
	}
	ImGui::SameLine();
	if (ImGui::Button("Reload lights")) {
		if (LoadLights()) {
			m_lampsLive = true;
			m_moonTintLive = true;
			m_moonAimLive = true;
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Reset lights")) {
		ResetLights();
		m_lampsLive = false;
		m_moonTintLive = false;
		m_moonAimLive = false;
		m_lightNote[0] = '\0';
	}
	if (m_lightNote[0] != '\0') {
		ImGui::TextUnformatted(m_lightNote);
	}
	ImGui::End();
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
	if (m_debug) {
		DrawLightDebug();
	}
	ApplyMoonLight(alert01, noise01);
	if (m_moonAimLive || m_moonTintLive) {
		ApplyLightDebug(alert01, noise01);
	}
	DrawWindowLight();
	DrawLampShadows();

	m_camera.Draw();
	Renderer::SetShojiShadow(m_light.shoji ? 1.0f : 0.0f);
	if (m_lampsLive) {
		ApplyRoomLamps();
	}
	DrawNightHall(false, false, !m_lampsLive, !m_moonAimLive, false, false);
	if (m_moonAimLive) {
		Vector3 moon = MoonDiscPosition(m_light.dir);
		SphereDrawerDraw(
			1.2f,
			Color(0.88f, 0.86f, 0.72f, 1.0f),
			moon.x, moon.y, moon.z,
			Color(0.28f, 0.32f, 0.48f, 1.0f));
	}
	if (m_guard && m_beat != Beat::Move) {
		m_guard->ApplyLantern(m_timeSec);
	}
	DrawSet();

	if (m_guard && m_beat != Beat::Move) {
		m_guard->draw(deltatime);
		if (m_lampsLive) {
			Renderer::SetMood(2.0f);
		}
		DrawDojoMesh(
			"dojo_monk",
			m_guard->getPos().x,
			kMonkFoot,
			m_guard->getPos().z,
			kMonkScale, kMonkScale, kMonkScale,
			m_guard->getYaw() + kModelYaw);
	}

	if (m_ninja) {
		m_ninja->draw(deltatime);
		if (m_lampsLive) {
			Renderer::SetMood(3.0f);
		}
		float stand = m_ninja->isCrouching() ? 1.15f / 1.8f : 1.0f;
		DrawPlayerMesh(
			m_ninja->getPos().x,
			0.0f,
			m_ninja->getPos().z,
			m_ninja->getYaw(),
			stand);
	}

	if (m_lampsLive) {
		Renderer::SetMood(1.0f);
		HallAirDraw(m_camera.GetViewMatrix(), m_camera.GetProjMatrix(), m_camera.GetPosition(), m_timeSec);
	}

	DrawScan();
	DrawScanReveal();
	if (m_debug) {
		DrawLightMarkers();
	}
	DrawHud();
	DrawFade();
	PauseMenuDraw(m_pause);
}

void DojoScene::dispose() 
{
	Audio::Get().ClearBed("player");
	Audio::Get().ClearBed("guard");
	Audio::Get().StopAmbient();
	if (m_ninja) {
		m_ninja->dispose();
		m_ninja.reset();
	}
	if (m_guard) {
		m_guard->dispose();
		m_guard.reset();
	}
	WorldScanDrawerDispose();
	HallAirDispose();
	m_camera.Dispose();
}
