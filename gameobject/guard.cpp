#include	<algorithm>
#include	<cmath>
#include	"guard.h"
#include	"../system/BoxDrawer.h"
#include	"../system/renderer.h"
#include	"../system/meshmanager.h"

namespace {
	// A lit player is seen from far. In the dark only the lantern shows them.
	constexpr float kLitSightLen = 9.0f;
	constexpr float kLanternLen = 5.0f;
	constexpr float kSightHalf = 0.40f;
	// The lantern he holds. Match these to the hand when the new model comes in.
	constexpr float kLanternAhead = 0.75f;
	constexpr float kLanternSide = 0.35f;
	constexpr float kLanternY = 1.05f;
	constexpr float kLanternGlow = 2.6f;
	constexpr float kLanternPower = 3.2f;
	constexpr float kPatrolSpeed = 3.2f;
	constexpr float kSeekSpeed = 5.6f;
	constexpr float kWalkSpeed = 5.0f;
	constexpr float kWaySec = 0.85f;
	// He searches a noise by turning this far to each side, this many times.
	constexpr float kLookSec = 2.0f;
	constexpr float kLookSide = 1.0472f;
	constexpr float kLookTimes = 2.0f;
	constexpr float kLampSpeed = 3.8f;
	constexpr float kRelightSec = 1.1f;

	float SightLenFor(bool dark)
	{
		return dark ? kLanternLen : kLitSightLen;
	}
}

void guard::init() 
{
	m_srt.pos = Vector3(0.0f, 1.0f, 0.0f);
	m_yaw = 0.0f;
	m_mode = Mode::Post;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_playerDark = false;
	m_sightLen = kLitSightLen;
	m_relit = false;
	m_walk.clear();
	m_way.clear();
}

void guard::FaceToward(float x, float z)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	if (sqrtf(dx * dx + dz * dz) < 0.04f) {
		return;
	}
	m_yaw = atan2f(-dz, dx);
}

bool guard::MoveToward(float x, float z, float speed, float dt)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	float len = sqrtf(dx * dx + dz * dz);
	float step = speed * dt;
	if (len < 0.18f || step >= len) {
		m_srt.pos.x = x;
		m_srt.pos.z = z;
		return true;
	}
	m_srt.pos.x += dx / len * step;
	m_srt.pos.z += dz / len * step;
	return false;
}

void guard::BeginWatch()
{
	m_mode = Mode::Post;
	m_watchLeft = m_watchSec;
	// Look away first, so a player who was already waiting gets a fair start.
	m_lookAway = m_watchSec > 0.0f;
}

void guard::Post(Spot at, Spot look, Spot away, float watchSec, const std::vector<Spot>& path, bool snap)
{
	m_look = look;
	m_away = away;
	m_watchSec = watchSec;
	m_home = at;
	m_patrols = false;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_returning = false;
	float dx = at.x - m_srt.pos.x;
	float dz = at.z - m_srt.pos.z;
	if (!snap && dx * dx + dz * dz > 0.04f) {
		m_walk = path;
		m_walk.push_back(at);
		m_walkAt = 0;
		m_mode = Mode::Walk;
		return;
	}
	m_srt.pos = Vector3(at.x, 1.0f, at.z);
	BeginWatch();
	if (snap) {
		Spot first = m_lookAway ? m_away : m_look;
		FaceToward(first.x, first.z);
	}
}

void guard::SetSearchArea(Spot areaMin, Spot areaMax)
{
	m_areaMin = areaMin;
	m_areaMax = areaMax;
}

void guard::Patrol(const std::vector<Spot>& way)
{
	m_way = way;
	m_home = way[0];
	m_patrols = true;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_returning = false;
	m_srt.pos = Vector3(way[0].x, 1.0f, way[0].z);
	m_wayAt = 1 % way.size();
	FaceToward(way[m_wayAt].x, way[m_wayAt].z);
	m_mode = Mode::Patrol;
}

bool guard::TurnToward(float x, float z, float dt)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	float len = sqrtf(dx * dx + dz * dz);
	if (len < 0.04f) {
		return true;
	}
	return TurnYaw(atan2f(-dz, dx), dt);
}

bool guard::TurnYaw(float want, float dt)
{
	float diff = want - m_yaw;
	const float pi = 3.14159265f;
	while (diff > pi) {
		diff -= pi * 2.0f;
	}
	while (diff < -pi) {
		diff += pi * 2.0f;
	}
	const float speed = 7.0f;
	float step = speed * dt;
	if (fabsf(diff) <= step) {
		m_yaw = want;
		return true;
	}
	m_yaw += diff > 0.0f ? step : -step;
	return false;
}

bool guard::Relight(Spot lamp, Spot stand)
{
	if (m_mode != Mode::Patrol && m_mode != Mode::Pause) {
		return false;
	}
	// Along his lane first, so he goes through the gap and not through a screen.
	Spot turn{ stand.x, m_way[0].z };
	m_walk = { turn, stand, turn };
	m_walkAt = 0;
	m_lamp = lamp;
	m_relightSec = kRelightSec;
	m_relit = false;
	m_mode = Mode::Relight;
	return true;
}

bool guard::TakeRelit()
{
	bool relit = m_relit;
	m_relit = false;
	return relit;
}

bool guard::Hear(float x, float z, float radius) 
{
	if (m_mode == Mode::Walk) {
		return false;
	}
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	if (dx * dx + dz * dz > radius * radius) {
		return false;
	}
	m_noise.x = std::clamp(x, m_areaMin.x, m_areaMax.x);
	m_noise.z = std::clamp(z, m_areaMin.z, m_areaMax.z);
	m_returning = false;
	m_mode = Mode::Seek;
	m_lookSec = 0.0f;
	m_wasAlerted = true;
	return true;
}

void guard::update(uint64_t delta) 
{
	float dt = static_cast<float>(delta) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}

	switch (m_mode) {
	case Mode::Post:
		if (m_watchSec > 0.0f) {
			m_watchLeft -= dt;
			if (m_watchLeft <= 0.0f) {
				m_watchLeft = m_watchSec;
				m_lookAway = !m_lookAway;
			}
		}
		if (m_lookAway) {
			TurnToward(m_away.x, m_away.z, dt);
		}
		else {
			TurnToward(m_look.x, m_look.z, dt);
		}
		break;
	case Mode::Walk: {
		const Spot& goal = m_walk[m_walkAt];
		TurnToward(goal.x, goal.z, dt);
		if (MoveToward(goal.x, goal.z, kWalkSpeed, dt)) {
			++m_walkAt;
			if (m_walkAt >= m_walk.size()) {
				BeginWatch();
			}
		}
		break;
	}
	case Mode::Relight: {
		if (m_walkAt == 2 && m_relightSec > 0.0f) {
			TurnToward(m_lamp.x, m_lamp.z, dt);
			m_relightSec -= dt;
			m_relit = m_relightSec <= 0.0f;
			break;
		}
		const Spot& goal = m_walk[m_walkAt];
		TurnToward(goal.x, goal.z, dt);
		if (MoveToward(goal.x, goal.z, kLampSpeed, dt)) {
			++m_walkAt;
			if (m_walkAt >= m_walk.size()) {
				m_mode = Mode::Patrol;
			}
		}
		break;
	}
	case Mode::Pause:
		m_pauseSec -= dt;
		if (m_pauseSec <= 0.0f) {
			m_mode = Mode::Patrol;
		}
		break;
	case Mode::Seek: {
		// From beside a wall he steps into the open first, so he does not cut through a screen.
		Spot goal = m_noise;
		bool stepOut = !m_returning && m_srt.pos.z > m_areaMax.z + 0.01f;
		if (stepOut) {
			goal = { m_srt.pos.x, m_areaMax.z };
		}
		FaceToward(goal.x, goal.z);
		if (!MoveToward(goal.x, goal.z, kSeekSpeed, dt) || stepOut) {
			break;
		}
		if (m_returning) {
			m_returning = false;
			m_wasAlerted = false;
			if (m_patrols) {
				m_wayAt = 1 % m_way.size();
				m_mode = Mode::Patrol;
			}
			else {
				BeginWatch();
			}
		}
		else {
			m_mode = Mode::Look;
			m_lookSec = kLookSec;
			m_lookYaw = m_yaw;
		}
		break;
	}
	case Mode::Look: {
		m_lookSec -= dt;
		float turn = 1.0f - m_lookSec / kLookSec;
		TurnYaw(m_lookYaw + kLookSide * sinf(turn * kLookTimes * 6.2831853f), dt);
		if (m_lookSec <= 0.0f) {
			m_noise = m_home;
			m_returning = true;
			m_mode = Mode::Seek;
		}
		break;
	}
	case Mode::Patrol: {
		const Spot& goal = m_way[m_wayAt];
		FaceToward(goal.x, goal.z);
		if (MoveToward(goal.x, goal.z, kPatrolSpeed, dt)) {
			m_wayAt = (m_wayAt + 1) % m_way.size();
			FaceToward(m_way[m_wayAt].x, m_way[m_wayAt].z);
			m_mode = Mode::Pause;
			m_pauseSec = kWaySec;
		}
		break;
	}
	}

	float want = SightLenFor(m_playerDark);
	m_sightLen += (want - m_sightLen) * (1.0f - expf(-dt * 14.0f));
	m_srt.pos.y = 1.0f;
}

bool guard::InCone(const Vector3& playerPos, bool dark) const 
{
	float dx = playerPos.x - m_srt.pos.x;
	float dz = playerPos.z - m_srt.pos.z;
	float dist = sqrtf(dx * dx + dz * dz);
	float maxLen = SightLenFor(dark);
	if (dist < 0.35f || dist > maxLen) {
		return false;
	}
	float fx = cosf(m_yaw);
	float fz = -sinf(m_yaw);
	float front = (dx * fx + dz * fz) / dist;
	return front >= cosf(kSightHalf);
}

Vector3 guard::LanternPos() const
{
	float cs = cosf(m_yaw);
	float sn = sinf(m_yaw);
	return Vector3(
		m_srt.pos.x + cs * kLanternAhead - sn * kLanternSide,
		kLanternY,
		m_srt.pos.z - sn * kLanternAhead - cs * kLanternSide);
}

std::vector<guard::Spot> guard::NextPath() const
{
	std::vector<Spot> path{ { m_srt.pos.x, m_srt.pos.z } };
	switch (m_mode) {
	case Mode::Walk:
	case Mode::Relight:
		path.insert(path.end(), m_walk.begin() + m_walkAt, m_walk.end());
		break;
	case Mode::Patrol:
	case Mode::Pause:
		path.push_back(m_way[m_wayAt]);
		path.push_back(m_way[(m_wayAt + 1) % m_way.size()]);
		break;
	case Mode::Seek:
		path.push_back(m_noise);
		break;
	case Mode::Look:
		path.push_back(m_home);
		break;
	default:
		break;
	}
	return path;
}

// Where the lantern is and which way it shines, for its shadow map.
void guard::LanternView(Vector3& eye, Vector3& dir) const
{
	eye = LanternPos();
	dir = Vector3(cosf(m_yaw), 0.0f, -sinf(m_yaw));
}

void guard::ApplyLantern(float timeSec) const
{
	LANTERN lantern{};
	Vector3 pos = LanternPos();
	bool alert = IsAlert() || m_suspicion > 0.35f;
	// He is off duty while he walks to the next post, so the light is low and has no limit line.
	bool duty = m_mode != Mode::Walk;
	float flicker = 0.95f + 0.03f * sinf(timeSec * 9.0f) + 0.02f * sinf(timeSec * 23.0f);

	lantern.eye[0] = m_srt.pos.x;
	lantern.eye[1] = m_sightLen;
	lantern.eye[2] = m_srt.pos.z;
	lantern.eye[3] = m_yaw;
	lantern.pos[0] = pos.x;
	lantern.pos[1] = pos.y;
	lantern.pos[2] = pos.z;
	lantern.pos[3] = kLanternPower * flicker * (duty ? 1.0f : 0.35f);
	lantern.color[0] = 1.0f;
	lantern.color[1] = alert ? 0.26f : 0.74f;
	lantern.color[2] = alert ? 0.12f : 0.40f;
	lantern.color[3] = kLanternLen;
	lantern.shape[0] = kSightHalf;
	lantern.shape[1] = kLanternGlow;
	lantern.shape[2] = duty ? (alert ? 0.9f : 0.6f) : 0.0f;
	for (int i = 0; i < kLanternRays; ++i) {
		float t = static_cast<float>(i) / static_cast<float>(kLanternRays - 1);
		float yaw = m_yaw + kSightHalf * (t * 2.0f - 1.0f);
		lantern.reach[i] = m_reach ? m_reach(yaw, kLitSightLen) : kLitSightLen;
	}
	Renderer::SetLantern(lantern);
}

// A paper lantern on a short stick, until the guard model holds its own.
void guard::DrawLantern() const
{
	Vector3 pos = LanternPos();
	bool alert = IsAlert() || m_suspicion > 0.35f;
	Color paper = alert ? Color(1.0f, 0.35f, 0.18f, 1.0f) : Color(1.0f, 0.80f, 0.48f, 1.0f);
	Color fire = alert ? Color(0.95f, 0.25f, 0.10f, 1.0f) : Color(0.95f, 0.66f, 0.30f, 1.0f);
	Color wood(0.10f, 0.06f, 0.04f, 1.0f);
	BoxDrawerDraw(0.30f, 0.40f, 0.30f, paper, pos.x, pos.y, pos.z, fire);
	BoxDrawerDraw(0.36f, 0.06f, 0.36f, wood, pos.x, pos.y + 0.23f, pos.z);
	BoxDrawerDraw(0.36f, 0.06f, 0.36f, wood, pos.x, pos.y - 0.23f, pos.z);

	SRT stick;
	stick.scale = Vector3(kLanternAhead, 0.05f, 0.05f);
	stick.rot = Vector3(0.0f, m_yaw, 0.0f);
	stick.pos = Vector3(
		pos.x - cosf(m_yaw) * kLanternAhead * 0.5f,
		pos.y + 0.34f,
		pos.z + sinf(m_yaw) * kLanternAhead * 0.5f);
	BoxDrawerDraw(stick, wood, Color(0.0f, 0.0f, 0.0f, 1.0f));
}

void guard::draw(uint64_t delta) 
{
	DrawLantern();
	if (MeshManager::ContainsRenderer("dojo_monk")) {
		return;
	}

	Color col = IsAlert()
		? Color(1.0f, 0.48f, 0.12f, 1.0f)
		: Color(0.62f, 0.14f, 0.12f, 1.0f);
	Color emit = IsAlert()
		? Color(0.35f, 0.10f, 0.02f, 1.0f)
		: Color(0.04f, 0.01f, 0.01f, 1.0f);

	BoxDrawerDraw(
		0.85f, 1.75f, 0.75f,
		col,
		m_srt.pos.x, m_srt.pos.y, m_srt.pos.z,
		emit);
	BoxDrawerDraw(
		0.46f, 0.40f, 0.46f,
		Color(0.45f, 0.28f, 0.22f, 1.0f),
		m_srt.pos.x, 1.85f, m_srt.pos.z);
	float fx = cosf(m_yaw);
	float fz = -sinf(m_yaw);
	BoxDrawerDraw(
		0.22f, 0.28f, 0.22f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		m_srt.pos.x + fx * 0.55f, 1.55f, m_srt.pos.z + fz * 0.55f,
		Color(0.55f, 0.28f, 0.04f, 1.0f));
	BoxDrawerDraw(
		0.22f, 0.22f, 0.22f,
		Color(1.0f, 0.95f, 0.35f, 1.0f),
		m_srt.pos.x + fx * 0.72f, 1.55f, m_srt.pos.z + fz * 0.72f,
		Color(0.85f, 0.55f, 0.08f, 1.0f));
}

void guard::dispose() 
{
}
