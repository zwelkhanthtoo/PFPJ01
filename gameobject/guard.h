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
	void Hear(float x);

	Vector3 getPos() const {
		return m_srt.pos;
	}
	float getFacing() const {
		return m_facing;
	}
	bool IsAlert() const {
		return m_mode == Mode::Seek || m_mode == Mode::Look;
	}
	bool IsSpotted(const Vector3& playerPos) const;

private:
	void DrawSight();

	enum class Mode {
		Patrol,
		Pause,
		Seek,
		Look,
	};

	float m_facing = 1.0f;
	float m_patrolMin = 0.0f;
	float m_patrolMax = 8.5f;
	float m_pauseSec = 0.0f;
	float m_lookSec = 0.0f;
	float m_noiseX = 0.0f;
	Mode m_mode = Mode::Patrol;
	Vector3 m_playerPos{};

};
