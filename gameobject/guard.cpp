#include	<algorithm>
#include	<cmath>
#include	"guard.h"
#include	"../system/BoxDrawer.h"
#include	"../system/renderer.h"
#include	"../system/meshmanager.h"

namespace {
	constexpr float kSightLen = 6.6f;
	constexpr float kCrouchSightLen = 4.0f;
	constexpr float kCrouchDuck = 2.55f;
	constexpr float kSightHalf = 0.40f;
	constexpr int kSightSlice = 7;

	struct Waypoint {
		float x;
		float z;
	};

	constexpr Waypoint kWay[] = {
		{ 0.6f, 1.7f },
		{ 8.4f, 1.7f },
		{ 8.4f, 3.45f },
		{ 0.6f, 3.45f },
	};
	constexpr int kWayCount = 4;
}

void guard::init() 
{
	m_srt.pos = Vector3(kWay[0].x, 1.0f, kWay[0].z);
	m_facing = 1.0f;
	m_yaw = 0.0f;
	m_way = 1;
	m_pauseSec = 0.0f;
	m_lookSec = 0.0f;
	m_noiseX = kWay[0].x;
	m_noiseZ = kWay[0].z;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_mode = Mode::Patrol;
	m_returning = false;
	RememberHome(kWay[0].x, kWay[0].z, kWay[m_way].x, kWay[m_way].z, true);
	FaceToward(kWay[m_way].x, kWay[m_way].z);
}

void guard::RememberHome(float x, float z, float lookX, float lookZ, bool patrol)
{
	m_homeX = x;
	m_homeZ = z;
	m_homeLookX = lookX;
	m_homeLookZ = lookZ;
	m_hasHome = true;
	m_homePatrol = patrol;
}

void guard::FaceToward(float x, float z)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	float len = sqrtf(dx * dx + dz * dz);
	if (len < 0.04f) {
		return;
	}
	m_yaw = atan2f(-dz, dx);
	m_facing = cosf(m_yaw) >= 0.0f ? 1.0f : -1.0f;
}

bool guard::MoveToward(float x, float z, float speed, float dt)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	float len = sqrtf(dx * dx + dz * dz);
	if (len < 0.18f) {
		m_srt.pos.x = x;
		m_srt.pos.z = z;
		return true;
	}
	float step = speed * dt;
	if (step >= len) {
		m_srt.pos.x = x;
		m_srt.pos.z = z;
		return true;
	}
	m_srt.pos.x += dx / len * step;
	m_srt.pos.z += dz / len * step;
	return false;
}

void guard::Place(float x, float z, float lookX, float lookZ)
{
	m_srt.pos = Vector3(x, 1.0f, z);
	m_mode = Mode::Pause;
	m_pauseSec = 1000.0f;
	m_lookSec = 0.0f;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_returning = false;
	RememberHome(x, z, lookX, lookZ, false);
	FaceToward(lookX, lookZ);
}

void guard::Calm()
{
	m_mode = Mode::Patrol;
	m_pauseSec = 0.0f;
	m_lookSec = 0.0f;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
	m_returning = false;
	m_homePatrol = true;
	m_way = 0;
}

bool guard::TurnToward(float x, float z, float dt)
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	float len = sqrtf(dx * dx + dz * dz);
	if (len < 0.04f) {
		return true;
	}
	float want = atan2f(-dz, dx);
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
		m_facing = cosf(m_yaw) >= 0.0f ? 1.0f : -1.0f;
		return true;
	}
	m_yaw += diff > 0.0f ? step : -step;
	m_facing = cosf(m_yaw) >= 0.0f ? 1.0f : -1.0f;
	return false;
}

void guard::Hold()
{
	m_mode = Mode::Pause;
	m_pauseSec = 1000.0f;
	m_lookSec = 0.0f;
	m_holdLook = false;
	m_suspicion = 0.0f;
	m_wasAlerted = false;
}

void guard::GoTo(float x, float z, float lookX, float lookZ)
{
	m_noiseX = x;
	m_noiseZ = z;
	m_holdX = lookX;
	m_holdZ = lookZ;
	m_holdLook = true;
	m_mode = Mode::Seek;
	m_lookSec = 0.0f;
	m_wasAlerted = false;
	m_returning = false;
	RememberHome(x, z, lookX, lookZ, false);
}

void guard::Hear(float x, float z, float radius) 
{
	float dx = x - m_srt.pos.x;
	float dz = z - m_srt.pos.z;
	if (dx * dx + dz * dz > radius * radius) {
		return;
	}
	if (m_mode != Mode::Seek && m_mode != Mode::Look && !m_homePatrol) {
		float lookX = m_srt.pos.x + cosf(m_yaw);
		float lookZ = m_srt.pos.z - sinf(m_yaw);
		RememberHome(m_srt.pos.x, m_srt.pos.z, lookX, lookZ, false);
	}
	m_noiseX = std::clamp(x, -1.5f, 13.5f);
	m_noiseZ = std::clamp(z, 1.3f, 3.5f);
	m_holdLook = false;
	m_returning = false;
	m_mode = Mode::Seek;
	m_lookSec = 0.0f;
	m_wasAlerted = true;
}

void guard::update(uint64_t delta) 
{
	float dt = static_cast<float>(delta) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}

	if (m_mode == Mode::Pause) {
		m_pauseSec -= dt;
		if (m_pauseSec <= 0.0f) {
			m_mode = Mode::Patrol;
		}
	}
	else if (m_mode == Mode::Seek) {
		FaceToward(m_noiseX, m_noiseZ);
		if (MoveToward(m_noiseX, m_noiseZ, 5.6f, dt)) {
			if (m_returning) {
				FaceToward(m_homeLookX, m_homeLookZ);
				m_returning = false;
				m_wasAlerted = false;
				if (m_homePatrol) {
					m_mode = Mode::Patrol;
				}
				else {
					m_mode = Mode::Pause;
					m_pauseSec = 1000.0f;
				}
			}
			else if (m_holdLook) {
				FaceToward(m_holdX, m_holdZ);
				m_holdLook = false;
				m_mode = Mode::Pause;
				m_pauseSec = 1000.0f;
			}
			else {
				m_mode = Mode::Look;
				m_lookSec = 1.35f;
			}
		}
	}
	else if (m_mode == Mode::Look) {
		FaceToward(m_playerPos.x, m_playerPos.z);
		m_lookSec -= dt;
		if (m_lookSec <= 0.0f) {
			if (m_hasHome) {
				m_noiseX = m_homeX;
				m_noiseZ = m_homeZ;
				m_holdLook = false;
				m_returning = true;
				m_mode = Mode::Seek;
			}
			else {
				m_mode = Mode::Patrol;
			}
		}
	}
	else {
		const Waypoint& goal = kWay[m_way];
		FaceToward(goal.x, goal.z);
		if (MoveToward(goal.x, goal.z, 3.2f, dt)) {
			m_way = (m_way + 1) % kWayCount;
			FaceToward(kWay[m_way].x, kWay[m_way].z);
			m_mode = Mode::Pause;
			m_pauseSec = 0.85f;
		}
	}

	m_srt.pos.x = std::clamp(m_srt.pos.x, -2.0f, 14.0f);
	m_srt.pos.y = 1.0f;
	m_srt.pos.z = std::clamp(m_srt.pos.z, 1.2f, 4.6f);
}

bool guard::InCone(const Vector3& playerPos, bool crouching) const 
{
	float dx = playerPos.x - m_srt.pos.x;
	float dz = playerPos.z - m_srt.pos.z;
	float dist = sqrtf(dx * dx + dz * dz);
	if (crouching && dist < kCrouchDuck) {
		return false;
	}
	float maxLen = crouching ? kCrouchSightLen : kSightLen;
	if (dist < 0.35f || dist > maxLen) {
		return false;
	}
	float fx = cosf(m_yaw);
	float fz = -sinf(m_yaw);
	float front = (dx * fx + dz * fz) / dist;
	return front >= cosf(kSightHalf);
}

void guard::DrawSight()
{
	float baseYaw = m_yaw;
	bool alert = IsAlert() || m_suspicion > 0.35f;
	float alpha = alert ? 0.55f : 0.38f;
	Color col = alert
		? Color(1.00f, 0.45f, 0.12f, alpha)
		: Color(1.00f, 0.86f, 0.28f, alpha);
	Color emit = alert
		? Color(0.85f, 0.28f, 0.05f, 1.0f)
		: Color(0.75f, 0.55f, 0.12f, 1.0f);

	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::SetDepthEnable(false);

	for (int i = 0; i < kSightSlice; ++i) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(kSightSlice);
		float ang = -kSightHalf + t * (kSightHalf * 2.0f);
		float yaw = baseYaw + ang;
		float cs = cosf(yaw);
		float sn = sinf(yaw);
		float mid = kSightLen * 0.5f;

		SRT srt;
		srt.scale = Vector3(kSightLen, 1.15f, 0.55f);
		srt.rot = Vector3(0.0f, yaw, 0.0f);
		srt.pos = Vector3(
			m_srt.pos.x + cs * mid,
			0.7f,
			m_srt.pos.z - sn * mid);

		float edge = 1.0f - fabsf(ang) / kSightHalf * 0.45f;
		Color c = Color(col.x * edge, col.y * edge, col.z * edge, alpha * edge);
		Color e = Color(emit.x * edge, emit.y * edge, emit.z * edge, alpha * edge);
		BoxDrawerDraw(srt, c, e);
	}

	Renderer::SetDepthEnable(true);
	Renderer::SetBlendState(BS_NONE);
}

void guard::draw(uint64_t delta) 
{
	DrawSight();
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
