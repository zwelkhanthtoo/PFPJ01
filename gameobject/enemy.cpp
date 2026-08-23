#include <cstdint>
#include <cmath>
#include "enemy.h"
#include "../scene/WallScene.h"
#include "../system/commontypes.h"

void enemy::init() {
	m_srt.pos = Vector3(100, 0, 100);  // Start position
	m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);
	m_srt.rot = Vector3(0, 0, 0);
}

void enemy::update(uint64_t dt) {
	// Calculate direction to player
	Vector3 direction = m_playerPos - m_srt.pos;

	// Normalize direction
	float distance = std::sqrt(direction.x * direction.x + direction.z * direction.z);
	if (distance > 0.1f) {
		direction.x /= distance;
		direction.z /= distance;

		// Move toward player
		m_move.x = direction.x * m_speed;
		m_move.z = direction.z * m_speed;
	}

	// Apply movement (enemy ignores wall collisions - continues chasing)
	m_srt.pos += m_move;

	// Face toward player
	m_srt.rot.y = std::atan2(direction.x, direction.z);
}

void enemy::draw(uint64_t dt) {
	// Enemy rendering will be handled in WallScene
}

void enemy::dispose() {
}
