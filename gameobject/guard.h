#pragma once
#include <functional>
#include <vector>
#include "gameobject.h"

class guard : public gameobject {
public:
	struct Spot {
		float x = 0.0f;
		float z = 0.0f;
	};

	explicit guard(IScene* currentscene)
		: gameobject(currentscene) {}

	void update(uint64_t delta) override;
	void draw(uint64_t delta) override;
	void init() override;
	void dispose() override;

	void SetPlayerPos(const Vector3& pos) {
		m_playerPos = pos;
	}

	// Stand at a post. With watchSec > 0 he looks at "look" and "away" in turn.
	// When he is somewhere else he walks there through "path"; snap puts him there at once.
	void Post(Spot at, Spot look, Spot away, float watchSec, const std::vector<Spot>& path, bool snap);
	// Walk a loop of spots. He never leaves the given area, even when he follows a noise.
	void Patrol(const std::vector<Spot>& way, Spot areaMin, Spot areaMax);
	// Turn to a sound for a moment without leaving the post.
	void Glance(float x, float z, float sec);
	// Follow a noise. Only patrolling guards do this.
	void Hear(float x, float z, float radius);
	// Walk to a dead lamp, light it, and go back to the patrol. False when he is busy.
	bool Relight(Spot lamp, Spot stand);
	// True once, when he has just lit it.
	bool TakeRelit();
	bool TurnToward(float x, float z, float dt);

	void SetSuspicion(float amount) {
		m_suspicion = amount;
	}
	// The line on the floor shows how far he sees the player right now.
	void SetPlayerCrouch(bool crouching) {
		m_playerCrouch = crouching;
	}
	void SetPlayerDark(bool dark) {
		m_playerDark = dark;
	}
	// Cuts the light where something blocks his view: (yaw, length) -> visible length.
	void SetSightReach(std::function<float(float, float)> reach) {
		m_reach = std::move(reach);
	}

	Vector3 getPos() const {
		return m_srt.pos;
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
	bool IsWalking() const {
		return m_mode == Mode::Walk;
	}
	// His lantern lights the hall, and the player. Call before drawing the hall.
	void ApplyLantern(float timeSec) const;
	void LanternView(Vector3& eye, Vector3& dir) const;
	float LanternAt(const Vector3& at) const;
	// In the dark he only sees what is close to him.
	bool InCone(const Vector3& playerPos, bool crouching, bool dark) const;

private:
	Vector3 LanternPos() const;
	void DrawLantern() const;
	void FaceToward(float x, float z);
	bool MoveToward(float x, float z, float speed, float dt);
	void BeginWatch();

	enum class Mode {
		Post,
		Walk,
		Patrol,
		Pause,
		Seek,
		Look,
		Relight,
	};

	Mode m_mode = Mode::Post;
	float m_yaw = 0.0f;
	float m_suspicion = 0.0f;
	bool m_wasAlerted = false;
	bool m_playerCrouch = false;
	bool m_playerDark = false;
	float m_sightLen = 0.0f;
	std::function<float(float, float)> m_reach;
	Vector3 m_playerPos{};

	Spot m_look{};
	Spot m_away{};
	float m_watchSec = 0.0f;
	float m_watchLeft = 0.0f;
	bool m_lookAway = false;
	Spot m_glance{};
	float m_glanceSec = 0.0f;

	std::vector<Spot> m_walk;
	size_t m_walkAt = 0;

	std::vector<Spot> m_way;
	size_t m_wayAt = 0;
	Spot m_areaMin{};
	Spot m_areaMax{};
	float m_pauseSec = 0.0f;
	float m_lookSec = 0.0f;
	Spot m_noise{};
	bool m_returning = false;
	Spot m_lamp{};
	float m_relightSec = 0.0f;
	bool m_relit = false;

};
