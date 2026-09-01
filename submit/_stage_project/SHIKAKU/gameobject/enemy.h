#pragma once

#include <cstdint>
#include "gameobject.h"
#include "../system/IScene.h"
#include "../system/commontypes.h"

enum class EnemyWallBehavior {
	WALL_SLIDE,      // Slides along wall
	WALL_BOUNCE,     // Bounces off wall
	WALL_IGNORE      // Ignores wall completely
};

class enemy : public gameobject {
public:
	enemy(IScene* scene, float speed = 0.8f, EnemyWallBehavior wallBehavior = EnemyWallBehavior::WALL_SLIDE)
		: gameobject(scene), m_speed(speed), m_wallBehavior(wallBehavior) {}

	void update(uint64_t delta) override;
	void draw(uint64_t delta) override;
	void init() override;
	void dispose() override;

	Vector3 getVel() const {
		return m_move;
	}

	Vector3 getPos() const {
		return m_srt.pos;
	}

	void setPlayerPosition(const Vector3& playerPos) {
		m_playerPos = playerPos;
	}

	EnemyWallBehavior getWallBehavior() const {
		return m_wallBehavior;
	}

private:
	Vector3 m_move{0, 0, 0};
	Vector3 m_playerPos{0, 0, 0};
	float m_speed;
	EnemyWallBehavior m_wallBehavior;
};
