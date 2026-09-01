#pragma once
#include <memory>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/C3DShape.h"
#include "../system/Camera.h"
#include "../system/collision.h"
#include "../gameobject/player.h"
#include "../gameobject/field.h"
#include "../gameobject/wall.h"
#include "../gameobject/enemy.h"


class WallScene : public IScene 
{
public:
	explicit WallScene();
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

	player* getplayer() {
		return m_player.get();
	}

	Camera* getcamera()  {
		return &m_camera;
	}

	void DebugWalls();
	void DebugFreeCamera();
	void DebugField();
	void DebugFieldUnduration();

private:
	Camera m_camera;
	float m_nitroGauge = 100.0f;									// 固定カメラ
	std::array<std::unique_ptr<Segment>,3> m_segments;	// ローカル軸表示用線分

	std::unique_ptr<player>	m_player;			//	プレイヤ
	std::unique_ptr<field>	m_field;			//	フィールド
	std::vector<std::unique_ptr<wall>>	m_walls;	// Multiple walls
	std::vector<std::unique_ptr<enemy>>	m_enemies;	// Multiple enemies
	
	GM31::GE::Collision::BoundingSphere m_localbsplayer{};		// BS PLAYER
	std::vector<GM31::GE::Collision::BoundingSphere> m_localbsenemies;		// BS ENEMIES

	bool m_playerHitWall = false;  // Player collision state
	bool m_playerHitEnemy = false;  // Player-enemy collision state

};

REGISTER_CLASS(WallScene)