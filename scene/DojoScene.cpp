#include	"DojoScene.h"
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
	const char* J(const char8_t* text)
	{
		return reinterpret_cast<const char*>(text);
	}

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

	constexpr float kWoodY = 1.0f;
	constexpr float kWoodH = 2.2f;
	constexpr int kPropCount = 3;
	constexpr int kLightMarks = 3;

	constexpr float kCoverX = 5.0f;
	constexpr float kCoverY = 2.9f;
	constexpr float kCoverZ = 3.95f;
	constexpr float kCoverW = 3.6f;
	constexpr float kCoverH = 5.4f;
	constexpr float kCoverD = 0.35f;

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
	constexpr float kHearScan = 24.0f;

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

	char GradeFor(int loudSteps, int scanCount, bool tileCreak, bool alerted)
	{
		// One scan is required to finish. The squeaky tile is not.
		if (loudSteps == 0 && scanCount <= 1 && !tileCreak && !alerted) {
			return 'S';
		}
		if (loudSteps <= 3 && scanCount <= 2 && !alerted) {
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
	m_timeSec = 0.0f;
	m_camX = -12.0f;
	m_camKick = 0.0f;
	m_beat = Beat::Move;
	m_patrol = DojoWantsPatrol();
	m_beatLoud = 0;
	m_beatScan = 0;
	m_beatTile = false;
	m_coach[0] = '\0';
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
	ResetLights();
	m_moonTintLive = false;
	m_moonAimLive = false;
	m_lampsLive = LoadLights();
	if (m_lampsLive) {
		m_moonAimLive = true;
		m_moonTintLive = true;
	}
	if (!m_lampsLive) {
		m_lightNote[0] = '\0';
	}
	m_noisy = false;
	m_hidden = false;
	m_pause = {};
	m_tileFired = false;
	m_tileEver = false;
	m_alerted = false;
	m_alertHeard = false;
	m_wasCrouch = false;
	m_finishSent = false;
	m_quietCool = 0.0f;
	m_guardWalk = 0.0f;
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
	m_guardLastX = m_guard->getPos().x;
	m_guardLastZ = m_guard->getPos().z;
	Audio::Get().PlayMusic(AudioPath::Dojo, 0.30f);
	Audio::Get().StartAmbient(AudioPath::Fire, 0.07f);
	BeginBeat(Beat::Move);
	if (m_patrol) {
		BeginBeat(Beat::Door);
	}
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

bool DojoScene::SightBlocked(const Vector3& from, const Vector3& to) const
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

	auto Hit = [&](float cx, float cz, float w, float d) {
		float hw = w * 0.5f;
		float hd = d * 0.5f;
		return SegmentHitsAabbXZ(x0, z0, x1, z1, cx - hw, cx + hw, cz - hd, cz + hd);
	};

	for (int i = 0; i < 2; ++i) {
		if (Hit(kPolePos[i].x, kPolePos[i].z, kPoleW, kPoleD)) {
			return true;
		}
	}
	return Hit(kCoverX, kCoverZ, kCoverW, kCoverD);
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

bool DojoScene::GuardHears() const
{
	return m_beat == Beat::Wood || m_beat == Beat::Tile || m_beat == Beat::Scan || m_beat == Beat::Door;
}

float DojoScene::BeatCap() const
{
	float pastTile = 9.0f;
	for (int i = 0; i < kPropCount; ++i) {
		if (m_props[i].wood) {
			continue;
		}
		float edge = m_props[i].x + m_props[i].w * 0.5f + kPlayerW * 0.5f + 0.35f;
		if (edge > pastTile) {
			pastTile = edge;
		}
	}
	float pastPole = kPolePos[1].x + kPoleW * 0.5f + kPlayerW * 0.5f + 0.35f;
	if (pastPole > pastTile) {
		pastTile = pastPole;
	}

	switch (m_beat) {
	case Beat::Move:
	case Beat::Scan: return -11.2f;
	case Beat::Wood: return -2.0f;
	case Beat::Crouch: return 3.0f;
	case Beat::Cover: return 7.3f;
	case Beat::Tile:
		return pastTile;
	default: return 30.0f;
	}
}

Vector3 DojoScene::BeatStart() const
{
	switch (m_beat) {
	case Beat::Move: return Vector3(-14.0f, 0.9f, -0.4f);
	case Beat::Scan: return Vector3(-12.4f, 0.9f, -0.4f);
	case Beat::Wood: return Vector3(-11.5f, 0.9f, -0.4f);
	case Beat::Crouch: return Vector3(-2.0f, 0.9f, -0.4f);
	case Beat::Cover: return Vector3(1.2f, 0.9f, -0.4f);
	case Beat::Tile: return Vector3(5.0f, 0.9f, 1.2f);
	case Beat::Door: return m_doorStart;
	default: return m_doorStart;
	}
}

const char* DojoScene::BeatText() const
{
	if (m_patrol) {
		return J(u8"番人が巡回している。姿を見せず、右の扉へ。");
	}
	switch (m_beat) {
	case Beat::Move: return J(u8"A/D か矢印。印まで歩け。");
	case Beat::Wood: return J(u8"歩くと床が鳴る。番人は振り向いて捕らえる。Shift か、よけて通れ。");
	case Beat::Crouch: return J(u8"光の中へ入り、Shift を押せ。近くなら気づかれない。");
	case Beat::Cover: return J(u8"水色の印に立て。屏風が目隠しになる。");
	case Beat::Tile: return J(u8"薄い床は立つと鳴る。乗って、すぐ下りろ。");
	case Beat::Scan: return J(u8"Space で床と番人を映す。音も聞こえる。");
	default: return J(u8"右の扉へ。音を立てるな。");
	}
}

void DojoScene::SendGuardToPost(bool snap)
{
	if (!m_guard) {
		return;
	}
	switch (m_beat) {
	case Beat::Wood:
		if (snap) {
			m_guard->Place(-1.2f, 1.7f, 12.0f, 1.7f);
		}
		else {
			m_guard->GoTo(-1.2f, 1.7f, 12.0f, 1.7f);
		}
		break;
	case Beat::Crouch:
		if (snap) {
			m_guard->Place(0.6f, 1.7f, 2.2f, 1.7f);
		}
		else {
			m_guard->GoTo(0.6f, 1.7f, 2.2f, 1.7f);
		}
		break;
	case Beat::Cover:
		m_guard->Place(5.0f, 4.45f, 5.0f, 2.0f);
		break;
	case Beat::Tile:
		m_guard->Place(0.6f, 3.45f, -2.0f, 3.45f);
		break;
	case Beat::Scan:
		m_guard->Place(-1.2f, 1.7f, 12.0f, 1.7f);
		break;
	case Beat::Door:
		m_guard->Place(0.6f, 3.45f, 8.4f, 3.45f);
		break;
	default:
		break;
	}
}

void DojoScene::BeginBeat(Beat beat)
{
	m_beat = beat;
	m_coach[0] = '\0';
	m_seenTurn = false;
	m_seenHold = -1.0f;
	m_suspect = 0.0f;
	m_hidden = false;
	m_noisy = false;
	if (beat == Beat::Door) {
		m_tileFired = false;
		m_tileStand = 0.0f;
		m_scanLive = false;
		m_scanAge = -1.0f;
		if (m_ninja) {
			m_doorStart = m_ninja->getPos();
		}
		if (m_guard) {
			m_guard->Place(0.6f, 3.45f, 8.4f, 3.45f);
			m_guard->Calm();
			m_guard->SetSuspicion(0.0f);
		}
	}
	else if (beat == Beat::Tile) {
		m_tileEver = false;
		m_tileFired = false;
		m_tileStand = 0.0f;
		SendGuardToPost(false);
	}
	else if (beat == Beat::Wood || beat == Beat::Crouch || beat == Beat::Cover || beat == Beat::Scan) {
		SendGuardToPost(false);
	}
	m_beatLoud = m_loudSteps;
	m_beatScan = m_scanCount;
	m_beatTile = m_tileEver;
	if (m_guard) {
		m_guard->SetSuspicion(0.0f);
	}
}

void DojoScene::RewindBeat(const char* coach)
{
	(void)coach;
	m_coach[0] = '\0';
	m_loudSteps = m_beatLoud;
	m_scanCount = m_beatScan;
	m_tileEver = m_beatTile;
	m_tileFired = false;
	m_tileStand = 0.0f;
	m_suspect = 0.0f;
	m_alerted = false;
	m_alertHeard = false;
	m_noisy = false;
	m_hidden = false;
	m_scanLive = false;
	m_scanAge = -1.0f;
	m_scanCool = 0.0f;
	m_seenTurn = false;
	m_seenHold = -1.0f;
	if (m_guard) {
		m_guard->SetSuspicion(0.0f);
		SendGuardToPost(true);
		m_postLock = 0.75f;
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
	float cap = BeatCap();
	if (pos.x > cap) {
		pos.x = cap;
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
	if (!m_guard || !m_ninja || m_beat < Beat::Crouch) {
		return false;
	}
	Vector3 pos = m_ninja->getPos();
	if (!m_guard->InCone(pos, m_ninja->isCrouching())) {
		return false;
	}
	return !SightBlocked(m_guard->getPos(), pos);
}

bool DojoScene::PlaySeen(float dt)
{
	Vector3 pos = m_ninja->getPos();
	m_seenTurn = true;
	bool facing = m_guard->TurnToward(pos.x, pos.z, dt);
	if (!facing) {
		snprintf(m_coach, sizeof(m_coach), "%s", J(u8"番人が振り向いている。"));
		if (m_beat != Beat::Door) {
			ClampBeat();
		}
		return true;
	}
	if (m_seenHold < 0.0f) {
		m_seenHold = 0.55f;
		m_suspect = 1.0f;
		m_guard->SetSuspicion(1.0f);
		m_camKick = 1.35f;
	}
	m_seenHold -= dt;
	if (m_seenHold > 0.0f) {
		snprintf(m_coach, sizeof(m_coach), "%s", J(u8"見られた。"));
		if (m_beat != Beat::Door) {
			ClampBeat();
		}
		return true;
	}
	RewindBeat(J(u8"番人に捕まった。"));
	return true;
}

void DojoScene::UpdateBeat(float dt)
{
	if (!m_ninja) {
		return;
	}

	Vector3 pos = m_ninja->getPos();
	bool scanLesson = m_beat == Beat::Scan && m_scanLive && !m_seenTurn;
	if (scanLesson && m_scanAge > 0.6f) {
		BeginBeat(Beat::Wood);
		return;
	}

	bool woodHeard = m_beat == Beat::Wood && m_guard && m_guard->WasAlerted();
	if (!scanLesson && (m_seenTurn || woodHeard || SeenNow())) {
		PlaySeen(dt);
		return;
	}

	if (m_beat == Beat::Door) {
		if (TouchesGuard()) {
			RewindBeat(J(u8"番人に近すぎる。"));
		}
		return;
	}

	if (!scanLesson && m_beat >= Beat::Crouch && TouchesGuard()) {
		RewindBeat(J(u8"番人に近すぎる。"));
		return;
	}

	switch (m_beat) {
	case Beat::Move:
		if ((pos.x + 12.4f) * (pos.x + 12.4f) + (pos.z + 0.4f) * (pos.z + 0.4f) < 1.4f) {
			BeginBeat(Beat::Scan);
			return;
		}
		break;
	case Beat::Wood:
		if (pos.x >= -2.0f) {
			BeginBeat(Beat::Crouch);
			return;
		}
		break;
	case Beat::Crouch:
		if (m_guard && m_ninja->isCrouching() && m_guard->InCone(pos, false) && !m_guard->InCone(pos, true)) {
			BeginBeat(Beat::Cover);
			return;
		}
		break;
	case Beat::Cover:
		if (m_guard
			&& (pos.x - 5.0f) * (pos.x - 5.0f) + (pos.z - 2.0f) * (pos.z - 2.0f) < 1.6f
			&& SightBlocked(m_guard->getPos(), pos)) {
			BeginBeat(Beat::Tile);
			return;
		}
		break;
	case Beat::Tile: {
		if (m_tileEver && !m_tileFired) {
			BeginBeat(Beat::Door);
			return;
		}
		if (pos.x >= BeatCap() - 0.05f) {
			bool onTile = false;
			for (int i = 0; i < kPropCount; ++i) {
				if (m_props[i].wood) {
					continue;
				}
				if (OverlapPlayer(m_props[i].x, 1.0f, m_props[i].z, m_props[i].w, 2.0f, m_props[i].d)) {
					onTile = true;
					break;
				}
			}
			if (!onTile) {
				BeginBeat(Beat::Door);
				return;
			}
		}
		break;
	}
	case Beat::Scan:
		if (m_scanCount > m_beatScan && m_scanAge > 0.6f) {
			BeginBeat(Beat::Wood);
			return;
		}
		break;
	default:
		break;
	}
	ClampBeat();
}

void DojoScene::CheckFinish() 
{
	if (m_finishSent || !m_ninja || !m_guard || (m_seenTurn && m_seenHold > 0.0f)) {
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
	result.loudSteps = m_loudSteps;
	result.scanCount = m_scanCount;
	result.tileCreak = m_tileEver;
	result.alerted = m_alerted;

	if (GM31::GE::Collision::CollisionAABB(playerBox, guardBox)) {
		result.cleared = false;
		result.grade = '-';
		result.reason = J(u8"番人に触れた");
		RunResultData::Set(result);
		m_finishSent = true;
		Audio::Get().Play(AudioPath::Cloth, 0.7f);
		SceneManager::Request("ResultScene");
		return;
	}

	if (m_suspect >= 1.0f) {
		result.cleared = false;
		result.grade = '-';
		result.reason = J(u8"見つかった");
		RunResultData::Set(result);
		m_finishSent = true;
		Audio::Get().Play(AudioPath::Cloth, 0.7f);
		SceneManager::Request("ResultScene");
		return;
	}

	if (GM31::GE::Collision::CollisionAABB(playerBox, doorBox)) {
		result.cleared = true;
		result.grade = GradeFor(m_loudSteps, m_scanCount, m_tileEver, m_alerted);
		result.reason = J(u8"扉に着いた");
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
	bool inCone = m_guard->InCone(p, m_ninja->isCrouching());
	bool blocked = inCone && SightBlocked(m_guard->getPos(), p);
	m_hidden = blocked;
	bool seen = inCone && !blocked;
	if (seen) {
		m_suspect += dt / 1.7f;
	}
	else {
		m_suspect -= dt / 1.4f;
	}
	m_suspect = std::clamp(m_suspect, 0.0f, 1.0f);
	m_guard->SetSuspicion(m_suspect);
	if (m_guard->WasAlerted() && m_beat != Beat::Scan) {
		m_alerted = true;
	}
	if (m_alerted && !m_alertHeard) {
		m_alertHeard = true;
		Audio::Get().Play(AudioPath::Hyoshigi, 0.8f);
	}
	if (!m_alerted) {
		m_alertHeard = false;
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
	bool onWood = false;
	for (int i = 0; i < kPropCount; ++i) {
		if (!m_props[i].wood) {
			continue;
		}
		if (OverlapPlayer(m_props[i].x, kWoodY, m_props[i].z, m_props[i].w, kWoodH, m_props[i].d)) {
			onWood = true;
			break;
		}
	}

	bool loudWalk = onWood && m_ninja->isMoving() && !m_ninja->isCrouching();
	if (loudWalk) {
		m_noisy = true;
		if (GuardHears() && m_postLock <= 0.0f) {
			m_guard->Hear(p.x, p.z, kHearWood);
		}
		m_camKick = 1.0f;
		m_stepCool -= dt;
		if (m_stepCool <= 0.0f) {
			SpawnStep(p.x, p.z);
			m_loudSteps += 1;
			m_stepCool = 0.16f;
			Audio::Get().PlayIfIdle(AudioPath::Creak, 0.8f);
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

	bool onTile = false;
	for (int i = 0; i < kPropCount; ++i) {
		if (m_props[i].wood) {
			continue;
		}
		if (OverlapPlayer(m_props[i].x, 1.0f, m_props[i].z, m_props[i].w, 2.0f, m_props[i].d)) {
			onTile = true;
			break;
		}
	}
	if (onTile) {
		m_tileStand += dt;
		if (m_tileStand > 0.45f && !m_tileFired) {
			m_tileFired = true;
			m_tileEver = true;
			m_noisy = true;
			if (GuardHears() && m_postLock <= 0.0f) {
				m_guard->Hear(p.x, p.z, kHearTile);
			}
			m_camKick = 1.0f;
			SpawnStep(p.x, p.z);
			Audio::Get().Play(AudioPath::Creak, 0.7f, 1.45f);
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
	m_noisy = true;
	Audio::Get().Play(AudioPath::Bell, 0.55f);
	m_camKick = 1.0f;
	if (m_guard && m_postLock <= 0.0f) {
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
	float fade = 1.0f - t;

	auto Inside = [&](float x, float z) {
		float dx = x - m_scanOrigin.x;
		float dz = z - m_scanOrigin.z;
		return dx * dx + dz * dz <= radiusSq;
	};

	Color mark(0.25f * fade, 0.95f * fade, 1.0f * fade, 1.0f);
	Color glow(0.05f * fade, 0.35f * fade, 0.45f * fade, 1.0f);
	for (int i = 0; i < kPropCount; ++i) {
		if (!Inside(m_props[i].x, m_props[i].z)) {
			continue;
		}
		BoxDrawerDraw(m_props[i].w + 0.2f, 0.06f, m_props[i].d + 0.2f, mark, m_props[i].x, 0.16f, m_props[i].z, glow);
	}
	if (m_guard && Inside(m_guard->getPos().x, m_guard->getPos().z)) {
		Vector3 g = m_guard->getPos();
		BoxDrawerDraw(1.15f, 2.1f, 1.05f, mark, g.x, 1.05f, g.z, glow);
	}
}

void DojoScene::update(uint64_t deltatime) 
{
	auto& input = CInputManager::GetInstance();
	if (PauseMenuHandleInput(m_pause)) {
		Audio::Get().SetPaused(true);
		return;
	}
	Audio::Get().SetPaused(false);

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
	else if (m_ninja) {
		if (m_seenTurn) {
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

	if (!m_debug) {
		UpdateNoise(dt);
		if (m_beat != Beat::Move) {
			UpdateScan(dt);
			TryCastScan();
		}

		if (m_guard && m_ninja && m_beat != Beat::Move) {
			m_guard->SetPlayerPos(m_ninja->getPos());
			bool turning = m_seenTurn || (m_beat == Beat::Wood && m_guard->WasAlerted());
			if (!turning) {
				m_guard->update(deltatime);
			}
			if (m_beat >= Beat::Crouch && m_beat != Beat::Tile) {
				UpdateSuspicion(dt);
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
		if (m_postLock > 0.0f) {
			float left = (std::max)(0.0f, m_postLock - dt);
			bool done = left <= 0.0f;
			m_postLock = left;
			SendGuardToPost(true);
			if (done && m_beat == Beat::Door && m_guard) {
				m_guard->Calm();
			}
		}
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
	const float z = 4.4f;
	const float wallY = 4.2f;
	const float wallH = 8.5f;
	const float wallBottom = wallY - wallH * 0.5f;
	const float wallTop = wallY + wallH * 0.5f;
	const float holeX = -12.0f;
	const float holeY = 2.2f;
	const float holeW = 8.0f;
	const float holeH = 4.6f;
	const float holeLeft = holeX - holeW * 0.5f;
	const float holeRight = holeX + holeW * 0.5f;
	const float holeBottom = holeY - holeH * 0.5f;
	const float holeTop = holeY + holeH * 0.5f;
	Color wall(0.40f, 0.30f, 0.22f, 1.0f);
	Color rim(0.95f, 0.85f, 0.35f, 1.0f);
	Color none(0.0f, 0.0f, 0.0f, 0.0f);

	auto Solid = [&](float w, float h, float x, float y, Color col) {
		if (forLight) {
			g_blockShader.SetGPU();
		}
		BoxDrawerDraw(w, h, 0.4f, col, x, y, z, none, !forLight);
	};

	float leftW = holeLeft - (-24.0f);
	float rightW = 24.0f - holeRight;
	float bottomH = holeBottom - wallBottom;
	float topH = wallTop - holeTop;
	Solid(leftW, wallH, -24.0f + leftW * 0.5f, wallY, wall);
	Solid(rightW, wallH, holeRight + rightW * 0.5f, wallY, wall);
	Solid(holeW, bottomH, holeX, wallBottom + bottomH * 0.5f, wall);
	Solid(holeW, topH, holeX, holeTop + topH * 0.5f, wall);

	if (!forLight) {
		BoxDrawerDraw(holeW + 0.4f, 0.18f, 0.5f, rim, holeX, holeTop, z, none);
		BoxDrawerDraw(holeW + 0.4f, 0.18f, 0.5f, rim, holeX, holeBottom, z, none);
		BoxDrawerDraw(0.18f, holeH, 0.5f, rim, holeLeft, holeY, z, none);
		BoxDrawerDraw(0.18f, holeH, 0.5f, rim, holeRight, holeY, z, none);
	}

	if (forLight) {
		g_blockShader.SetGPU();
	}
	BoxDrawerDraw(kSideT, kSideH, kSideD, wall, -kSideX, kSideY, kSideZ, none, !forLight);
	BoxDrawerDraw(kSideT, kSideH, kSideD, wall, kSideX, kSideY, kSideZ, none, !forLight);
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

	for (int i = 0; i < 2; ++i) {
		g_blockShader.SetGPU();
		BoxDrawerDraw(
			kPoleW, kPoleH, kPoleD,
			Color(1.0f, 1.0f, 1.0f, 1.0f),
			kPolePos[i].x, kPolePos[i].y, kPolePos[i].z,
			Color(0.0f, 0.0f, 0.0f, 1.0f),
			false);
	}
	if (m_guard && m_beat != Beat::Move) {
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
	BoxDrawerDraw(kCoverW, kCoverH, kCoverD, Color(1.0f, 1.0f, 1.0f, 1.0f), kCoverX, kCoverY, kCoverZ, Color(0.0f, 0.0f, 0.0f, 1.0f), false);

	Renderer::EndWindowLightPass();
}

void DojoScene::DrawSet()
{
	DrawDojoFloor();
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
	if (m_beat == Beat::Move) {
		DrawMark(-12.4f, -0.4f, Color(0.35f, 0.95f, 1.0f, 1.0f));
	}
	else if (m_beat == Beat::Crouch) {
		DrawMark(2.2f, 1.7f, Color(1.0f, 0.78f, 0.2f, 1.0f));
	}
	else if (m_beat == Beat::Cover) {
		DrawMark(5.0f, 2.0f, Color(0.35f, 0.95f, 1.0f, 1.0f));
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

void DojoScene::DrawHud()
{
	const float pad = 12.0f;
	float sw = static_cast<float>(Application::GetWidth());
	float sh = static_cast<float>(Application::GetHeight());
	float hudW = (std::min)(280.0f, sw - pad * 2.0f);
	bool showStatus = m_beat >= Beat::Wood;
	bool showSuspect = m_beat >= Beat::Wood;
	bool showScan = m_beat != Beat::Move;
	float hudH = 52.0f;
	if (showStatus) {
		hudH += 26.0f;
	}
	if (showSuspect) {
		hudH += 52.0f;
	}
	if (showScan) {
		hudH += 52.0f;
	}
	ImGui::SetNextWindowBgAlpha(0.55f);
	ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(hudW, hudH), ImGuiCond_Always);
	ImGui::Begin("##DojoHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);
	ImGui::Text(J(u8"時間  %.1f"), m_timeSec);
	if (showStatus) {
		if (m_beat >= Beat::Cover && m_hidden) {
			ImGui::TextColored(ImVec4(0.45f, 0.85f, 1.0f, 1.0f), J(u8"隠れ"));
		}
		else if (showSuspect && m_suspect > 0.02f) {
			ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.28f, 1.0f), J(u8"見られている"));
		}
		else if (showSuspect && m_guard && m_guard->IsAlert()) {
			ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.15f, 1.0f), J(u8"警戒"));
		}
		else if (m_noisy) {
			ImGui::TextColored(ImVec4(1.0f, 0.28f, 0.18f, 1.0f), J(u8"音"));
		}
		else {
			ImGui::TextColored(ImVec4(0.65f, 0.65f, 0.60f, 1.0f), J(u8"静寂"));
		}
	}
	if (showSuspect) {
		ImGui::Text(J(u8"疑い"));
		ImGui::ProgressBar(m_suspect, ImVec2(-1.0f, 0.0f), " ");
	}
	if (showScan) {
		if (m_scanCool <= 0.0f && !m_scanLive) {
			ImGui::TextColored(ImVec4(0.35f, 0.95f, 1.0f, 1.0f), J(u8"探査  準備"));
			ImGui::ProgressBar(1.0f, ImVec2(-1.0f, 0.0f), " ");
		}
		else {
			float remain = m_scanCool;
			float filled = 1.0f - std::clamp(remain / GameSettings::Get().scanCooldown, 0.0f, 1.0f);
			ImGui::TextColored(ImVec4(0.72f, 0.72f, 0.68f, 1.0f), J(u8"探査  %.1f"), remain);
			ImGui::ProgressBar(filled, ImVec2(-1.0f, 0.0f), " ");
		}
	}
	ImGui::End();

	float w = (std::min)(760.0f, sw - pad * 2.0f);
	ImGui::SetNextWindowBgAlpha(0.72f);
	ImGui::SetNextWindowPos(ImVec2(sw * 0.5f, sh - pad), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
	ImGui::SetNextWindowSize(ImVec2(w, 0.0f), ImGuiCond_Always);
	ImGui::Begin("##DojoHint", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);
	const char* line = m_coach[0] != '\0' ? m_coach : BeatText();
	ImVec4 lineColor = m_coach[0] != '\0'
		? ImVec4(1.0f, 0.72f, 0.45f, 1.0f)
		: ImVec4(1.0f, 0.96f, 0.78f, 1.0f);
	MenuDrawCentered(line, lineColor);
	ImGui::End();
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
		Vector3(m_props[2].x, 0.35f, m_props[2].z),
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
		Color mark = m_props[i].wood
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
	m_props[0] = { "Wood pile A", "dojo_wood", -5.5f, 0.4f, 5.5f, 4.2f, true };
	m_props[1] = { "Wood pile B", "dojo_wood", 12.5f, 0.6f, 4.8f, 4.4f, true };
	m_props[2] = { "Squeaky tile", "dojo_tile", 7.6f, 0.15f, 1.5f, 1.5f, false };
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
	FloorProp loaded[kPropCount] = { m_props[0], m_props[1], m_props[2] };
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

bool DojoScene::LoadLights()
{
	FILE* file = nullptr;
	if (fopen_s(&file, "assets/dojo_lights.txt", "r") != 0 || !file) {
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
	snprintf(m_lightNote, sizeof(m_lightNote), "Loaded assets/dojo_lights.txt");
	return true;
}

void DojoScene::SaveLights()
{
	FILE* file = nullptr;
	if (fopen_s(&file, "assets/dojo_lights.txt", "w") != 0 || !file) {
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
	snprintf(m_lightNote, sizeof(m_lightNote), "Saved assets/dojo_lights.txt");
}

void DojoScene::ApplyRoomLamps()
{
	ROOM_LAMPS lamps{};
	for (int i = 0; i < 2; ++i) {
		lamps.posIntensity[i][0] = m_light.lampPos[i][0];
		lamps.posIntensity[i][1] = m_light.lampPos[i][1];
		lamps.posIntensity[i][2] = m_light.lampPos[i][2];
		lamps.posIntensity[i][3] = m_light.lampIntensity[i];
		lamps.colorRange[i][0] = m_light.lampColor[i][0];
		lamps.colorRange[i][1] = m_light.lampColor[i][1];
		lamps.colorRange[i][2] = m_light.lampColor[i][2];
		lamps.colorRange[i][3] = m_light.lampRange[i];
		BoxDrawerDraw(
			0.85f, 0.28f, 0.22f,
			Color(m_light.lampColor[i][0], m_light.lampColor[i][1], m_light.lampColor[i][2], 1.0f),
			m_light.lampPos[i][0], m_light.lampPos[i][1], m_light.lampPos[i][2],
			Color(m_light.lampColor[i][0] * 0.85f, m_light.lampColor[i][1] * 0.55f, m_light.lampColor[i][2] * 0.25f, 1.0f));
	}
	Renderer::SetRoomLamps(lamps);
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
		ImGui::SliderFloat("Intensity", &m_light.lampIntensity[i], 0.0f, 8.0f);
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

	m_camera.Draw();
	Renderer::SetShojiShadow(m_light.shoji ? 1.0f : 0.0f);
	if (m_lampsLive) {
		ApplyRoomLamps();
	}
	DrawNightHall(false, false, !m_lampsLive, !m_moonAimLive, false);
	if (m_moonAimLive) {
		Vector3 moon = MoonDiscPosition(m_light.dir);
		SphereDrawerDraw(
			1.2f,
			Color(0.88f, 0.86f, 0.72f, 1.0f),
			moon.x, moon.y, moon.z,
			Color(0.28f, 0.32f, 0.48f, 1.0f));
	}
	DrawSet();

	if (m_guard && m_beat != Beat::Move) {
		m_guard->draw(deltatime);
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
		float stand = m_ninja->isCrouching() ? 1.15f / 1.8f : 1.0f;
		DrawPlayerMesh(
			m_ninja->getPos().x,
			0.0f,
			m_ninja->getPos().z,
			m_ninja->getYaw(),
			stand);
	}

	DrawScan();
	DrawScanReveal();
	if (m_debug) {
		DrawLightMarkers();
	}
	DrawHud();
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
	m_camera.Dispose();
}
