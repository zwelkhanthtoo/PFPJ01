#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/CShader.h"
#include "../system/CTexture.h"
#include <memory>
#include <vector>

class ShadowScene : public IScene
{
public:
	ShadowScene() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	enum class Shape
	{
		Box,
		Pillar,
		Orb,
	};

	enum class Surface
	{
		Wood,
		Stone,
		Flat,
	};

	struct Piece
	{
		Shape shape = Shape::Box;
		Surface surface = Surface::Wood;
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;
		float h = 1.0f;
		float d = 1.0f;
		Color color = Color(1.0f, 1.0f, 1.0f, 1.0f);
		bool cast = true;
	};

	void BuildYard();
	void DrawShadow();
	void DrawPiece(const Piece& piece, bool forLight);
	void DrawActor(const char* id, float x, float y, float z, float scale, float yaw, bool forLight);
	void DrawSky();
	void DrawHud();

	Camera m_camera;
	CShader m_block;
	std::unique_ptr<CTexture> m_wood;
	std::unique_ptr<CTexture> m_stone;
	std::vector<Piece> m_pieces;
	Vector3 m_lightDir = Vector3(-0.62f, -0.58f, -0.48f);
	Vector3 m_freePos = Vector3(0.0f, 8.0f, -28.0f);
	float m_timeSec = 0.0f;
	float m_orbit = 0.4f;
	float m_freeYaw = 0.0f;
	float m_freePitch = -0.22f;
	bool m_manual = false;
};

REGISTER_CLASS(ShadowScene)
