#pragma once
#include "gameobject.h"

class guard : public gameobject {
public:
	explicit guard(IScene* currentscene)
		: gameobject(currentscene) {}

	void update(uint64_t delta) override;
	void draw(uint64_t delta) override;
	void init() override;
	void dispose() override;

	void SetPlayerPos(const Vector3& pos) {
		m_playerPos = pos;
	}
	void Hear(float x, float z, float radius);
	bool TurnToward(float x, float z, float dt);
	void Hold();
	void GoTo(float x, float z, float lookX, float lookZ);
	void Place(float x, float z, float lookX, float lookZ);
	void Calm();
	void SetSuspicion(float amount) {
		m_suspicion = amount;
	}

	Vector3 getPos() const {
		return m_srt.pos;
	}
	float getFacing() const {
		return m_facing;
	}
	float getYaw() const {
		return m_yaw;
	}
	bool IsAlert() const {
		return m_mode == Mode::Seek || m_mode == Mode::Look;
	}
	bool WasAlerted() const {
		return m_wasAlerted;
	}
	bool InCone(const Vector3& playerPos, bool crouching) const;

private:
	void DrawSight();
	void FaceToward(float x, float z);
	void RememberHome(float x, float z, float lookX, float lookZ, bool patrol);
	bool MoveToward(float x, float z, float speed, float dt);

	enum class Mode {
		Patrol,
		Pause,
		Seek,
		Look,
	};

	float m_facing = 1.0f;
	float m_yaw = 0.0f;
	int m_way = 1;
	float m_pauseSec = 0.0f;
	float m_lookSec = 0.0f;
	float m_noiseX = 0.0f;
	float m_noiseZ = 0.0f;
	float m_holdX = 0.0f;
	float m_holdZ = 0.0f;
	float m_homeX = 0.0f;
	float m_homeZ = 0.0f;
	float m_homeLookX = 0.0f;
	float m_homeLookZ = 0.0f;
	bool m_hasHome = false;
	bool m_homePatrol = false;
	bool m_returning = false;
	bool m_holdLook = false;
	float m_suspicion = 0.0f;
	bool m_wasAlerted = false;
	Mode m_mode = Mode::Patrol;
	Vector3 m_playerPos{};

};
