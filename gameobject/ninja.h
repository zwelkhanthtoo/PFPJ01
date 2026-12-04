#pragma once
#include "gameobject.h"

class ninja : public gameobject {
public:
	explicit ninja(IScene* currentscene)
		: gameobject(currentscene) {}

	void update(uint64_t delta) override;
	void draw(uint64_t delta) override;
	void init() override;
	void dispose() override;

	Vector3 getPos() const {
		return m_srt.pos;
	}
	void Stop() {
		m_moving = false;
	}
	bool isMoving() const {
		return m_moving;
	}
	bool isCrouching() const {
		return m_crouch;
	}
	float getHeight() const {
		return m_crouch ? 1.15f : 1.8f;
	}
	float getWidth() const {
		return 0.8f;
	}
	float getYaw() const {
		return m_yaw;
	}

private:
	bool m_moving = false;
	bool m_crouch = false;
	float m_yaw = 1.5707963f;

};
