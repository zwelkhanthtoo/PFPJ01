#include	<algorithm>
#include	<cmath>
#include	"guard.h"
#include	"../system/BoxDrawer.h"
#include	"../system/renderer.h"

namespace {
	constexpr float kSightLen = 6.6f;
	constexpr float kSightHalf = 0.40f;
	constexpr int kSightSlice = 7;
}

void guard::init() 
{
	m_srt.pos = Vector3(2.0f, 1.0f, 2.2f);
	m_facing = 1.0f;
	m_pauseSec = 0.0f;
	m_lookSec = 0.0f;
	m_noiseX = 2.0f;
	m_mode = Mode::Patrol;
}

void guard::Hear(float x) 
{
	m_noiseX = x;
	m_mode = Mode::Seek;
	m_lookSec = 0.0f;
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
			m_facing = -m_facing;
			m_mode = Mode::Patrol;
		}
	}
	else if (m_mode == Mode::Seek) {
		float dx = m_noiseX - m_srt.pos.x;
		if (dx > 0.12f) {
			m_facing = 1.0f;
		}
		else if (dx < -0.12f) {
			m_facing = -1.0f;
		}
		if (fabsf(dx) < 0.45f) {
			m_mode = Mode::Look;
			m_lookSec = 1.35f;
		}
		else {
			m_srt.pos.x += m_facing * 6.2f * dt;
		}
	}
	else if (m_mode == Mode::Look) {
		m_lookSec -= dt;
		if (m_lookSec <= 0.0f) {
			m_mode = Mode::Patrol;
		}
	}
	else {
		m_srt.pos.x += m_facing * 3.4f * dt;
		if (m_srt.pos.x > m_patrolMax) {
			m_srt.pos.x = m_patrolMax;
			m_mode = Mode::Pause;
			m_pauseSec = 1.15f;
		}
		if (m_srt.pos.x < m_patrolMin) {
			m_srt.pos.x = m_patrolMin;
			m_mode = Mode::Pause;
			m_pauseSec = 1.15f;
		}
	}

	m_srt.pos.x = std::clamp(m_srt.pos.x, -2.0f, 14.0f);
	m_srt.pos.y = 1.0f;
	m_srt.pos.z = 2.2f;
}

bool guard::IsSpotted(const Vector3& playerPos) const 
{
	float dx = playerPos.x - m_srt.pos.x;
	float dz = playerPos.z - m_srt.pos.z;
	float dist = sqrtf(dx * dx + dz * dz);
	if (dist < 0.35f || dist > kSightLen) {
		return false;
	}
	float fx = m_facing;
	float front = dx * fx / dist;
	if (front < cosf(kSightHalf)) {
		return false;
	}
	return true;
}

void guard::DrawSight()
{
	float baseYaw = (m_facing > 0.0f) ? 0.0f : 3.14159265f;
	bool alert = IsAlert();
	float alpha = alert ? 0.12f : 0.07f;
	Color col = alert
		? Color(1.00f, 0.50f, 0.16f, alpha)
		: Color(0.95f, 0.84f, 0.40f, alpha);
	Color emit = alert
		? Color(0.08f, 0.03f, 0.00f, alpha)
		: Color(0.05f, 0.04f, 0.01f, alpha);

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
		srt.scale = Vector3(kSightLen, 0.03f, 0.30f);
		srt.rot = Vector3(0.0f, yaw, 0.0f);
		srt.pos = Vector3(
			m_srt.pos.x + cs * mid,
			0.08f,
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
	BoxDrawerDraw(
		0.22f, 0.28f, 0.22f,
		Color(0.95f, 0.72f, 0.22f, 1.0f),
		m_srt.pos.x + m_facing * 0.55f, 1.55f, m_srt.pos.z,
		Color(0.55f, 0.28f, 0.04f, 1.0f));
	BoxDrawerDraw(
		0.22f, 0.22f, 0.22f,
		Color(1.0f, 0.95f, 0.35f, 1.0f),
		m_srt.pos.x + m_facing * 0.72f, 1.55f, m_srt.pos.z,
		Color(0.85f, 0.55f, 0.08f, 1.0f));
}

void guard::dispose() 
{
}
