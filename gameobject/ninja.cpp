#include	<algorithm>
#include	<cmath>
#include	<dinput.h>
#include	"ninja.h"
#include	"../system/BoxDrawer.h"
#include	"../system/Inputmanager.h"
#include	"../system/meshmanager.h"

void ninja::init() 
{
	m_srt.pos = Vector3(-14.0f, 0.9f, -0.4f);
	m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);
	m_srt.rot = Vector3(0.0f, 0.0f, 0.0f);
	m_moving = false;
	m_crouch = false;
	m_yaw = 1.5707963f;
}

void ninja::update(uint64_t delta) 
{
	auto& input = CInputManager::GetInstance();

	m_crouch = input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT);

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

	float dt = static_cast<float>(delta) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}

	m_moving = (dirX != 0.0f || dirZ != 0.0f);
	if (m_moving) {
		float len = sqrtf(dirX * dirX + dirZ * dirZ);
		dirX /= len;
		dirZ /= len;
	}

	float speed = m_crouch ? 4.2f : 9.5f;
	m_srt.pos.x += dirX * speed * dt;
	m_srt.pos.z += dirZ * speed * dt;
	m_srt.pos.x = std::clamp(m_srt.pos.x, -16.0f, 20.0f);
	m_srt.pos.z = std::clamp(m_srt.pos.z, -1.5f, 4.3f);
	m_srt.pos.y = getHeight() * 0.5f;
	if (m_moving) {
		m_yaw = atan2f(-dirZ, dirX);
	}
}

void ninja::draw(uint64_t delta) 
{
	if (MeshManager::ContainsRenderer("dojo_ninja")) {
		return;
	}
	float h = getHeight();
	float y = m_srt.pos.y;
	BoxDrawerDraw(
		0.72f, h, 0.62f,
		Color(0.12f, 0.16f, 0.28f, 1.0f),
		m_srt.pos.x, y, m_srt.pos.z,
		Color(0.03f, 0.04f, 0.08f, 1.0f));
	BoxDrawerDraw(
		0.42f, 0.38f, 0.42f,
		Color(0.18f, 0.22f, 0.34f, 1.0f),
		m_srt.pos.x, y + h * 0.42f, m_srt.pos.z,
		Color(0.04f, 0.05f, 0.10f, 1.0f));
}

void ninja::dispose() 
{
}
