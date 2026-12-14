#pragma once
// Title screen effects (GY31 No.08):
//   - Cherry petals: particles with gravity, drag, wind and ground collision, alpha blended.
//   - Fireflies: additive-blended glow particles.
//   - Nobori banner: spring-mass cloth (Verlet integration + distance constraints).
//   - Camera fly-in: cubic Bezier curve.
// Only TitleScene.cpp includes this file.

#include "../system/renderer.h"
#include "../system/BoxDrawer.h"
#include "../system/SphereDrawer.h"
#include "../system/CVertexBuffer.h"
#include "../system/CIndexBuffer.h"
#include "../system/CMaterial.h"
#include "../system/CShader.h"
#include "../system/transform.h"
#include <cmath>
#include <random>
#include <vector>

namespace TitleFx {

// ---------------------------------------------------------------- tuning

// Scene layout (world units). The hero stands near (5.46, -0.23, -5.72); the camera looks along +X.
constexpr float kGroundY = -0.23f;
constexpr float kAreaMinX = 1.5f, kAreaMaxX = 11.0f;
constexpr float kAreaMinZ = -10.0f, kAreaMaxZ = 0.5f;
constexpr float kSpawnMinY = 4.6f, kSpawnMaxY = 6.2f;

constexpr int kPetalCount = 140;
constexpr int kFireflyCount = 26;

// Banner: the pole stands right of the hero, the cloth hangs towards the frame centre.
constexpr float kPoleX = 8.4f;
constexpr float kPoleZ = -7.9f;
constexpr float kPoleTop = 4.3f;
constexpr int kClothW = 8;   // points across
constexpr int kClothH = 16;  // points down
constexpr float kClothWidth = 1.05f;
constexpr float kClothHeight = 2.7f;

// ---------------------------------------------------------------- helpers

inline std::mt19937& Rng()
{
	static std::mt19937 rng(20261212u);
	return rng;
}

inline float Rand(float lo, float hi)
{
	std::uniform_real_distribution<float> d(lo, hi);
	return d(Rng());
}

// Wind shared by petals and the banner, so both move together.
inline Vector3 Wind(float t, const Vector3& p)
{
	float gust = 0.55f + 0.45f * sinf(t * 0.37f) * sinf(t * 0.11f + 1.3f);
	float swirl = sinf(t * 1.7f + p.x * 0.6f + p.y * 0.4f);
	return Vector3(
		-0.25f + 0.15f * swirl,
		0.0f,
		0.9f * gust + 0.25f * swirl);
}

// Cubic Bezier: B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t) t^2 P2 + t^3 P3
inline Vector3 Bezier3(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, float t)
{
	float u = 1.0f - t;
	return p0 * (u * u * u) + p1 * (3.0f * u * u * t) + p2 * (3.0f * u * t * t) + p3 * (t * t * t);
}

// ---------------------------------------------------------------- petals

struct Petal {
	Vector3 pos;
	Vector3 vel;
	Vector3 rot;
	Vector3 spin;
	float phase = 0.0f;
	float size = 1.0f;
	float landed = -1.0f;  // seconds on the ground, -1 while airborne
	float alpha = 0.0f;
	Color tint;
};

struct Firefly {
	Vector3 home;
	Vector3 pos;
	float phase = 0.0f;
	float speed = 1.0f;
};

struct State {
	std::vector<Petal> petals;
	std::vector<Firefly> flies;

	// cloth
	std::vector<Vector3> cur;
	std::vector<Vector3> prev;
	std::vector<Vector3> rest;  // pinned positions
	std::vector<bool> pinned;
	struct Link { int a, b; float len; float k; };
	std::vector<Link> links;

	std::vector<VERTEX_3D> verts;
	CVertexBuffer<VERTEX_3D> vb;
	CIndexBuffer ib;
	unsigned int indexCount = 0;
	CMaterial material;
	CShader shader;
	bool gpuReady = false;
	float time = 0.0f;
};

inline State& S()
{
	static State s;
	return s;
}

inline void SpawnPetal(Petal& p, bool anywhere)
{
	p.pos = Vector3(
		Rand(kAreaMinX, kAreaMaxX),
		anywhere ? Rand(kGroundY + 0.3f, kSpawnMaxY) : Rand(kSpawnMinY, kSpawnMaxY),
		Rand(kAreaMinZ - 3.0f, kAreaMaxZ - 2.0f));
	p.vel = Vector3(Rand(-0.1f, 0.1f), Rand(-0.4f, -0.2f), Rand(0.0f, 0.3f));
	p.rot = Vector3(Rand(0.0f, 6.28f), Rand(0.0f, 6.28f), Rand(0.0f, 6.28f));
	p.spin = Vector3(Rand(-3.0f, 3.0f), Rand(-1.5f, 1.5f), Rand(-3.0f, 3.0f));
	p.phase = Rand(0.0f, 6.28f);
	p.size = Rand(0.75f, 1.25f);
	p.landed = -1.0f;
	p.alpha = anywhere ? 0.85f : 0.0f;
	float pink = Rand(0.0f, 1.0f);
	p.tint = Color(1.0f, 0.72f + 0.16f * pink, 0.80f + 0.12f * pink, 1.0f);
}

// ---------------------------------------------------------------- cloth

inline int ClothIndex(int x, int y) { return y * kClothW + x; }

inline void BuildCloth()
{
	State& s = S();
	const int n = kClothW * kClothH;
	s.cur.assign(n, Vector3());
	s.rest.assign(n, Vector3());
	s.pinned.assign(n, false);
	s.links.clear();

	const float dx = kClothWidth / (kClothW - 1);
	const float dy = kClothHeight / (kClothH - 1);
	for (int y = 0; y < kClothH; ++y) {
		for (int x = 0; x < kClothW; ++x) {
			Vector3 p(kPoleX, kPoleTop - 0.12f - y * dy, kPoleZ + 0.06f + x * dx);
			s.cur[ClothIndex(x, y)] = p;
			s.rest[ClothIndex(x, y)] = p;
			// Nobori style: sewn to the pole on one side and to the top bar.
			s.pinned[ClothIndex(x, y)] = (x == 0) || (y == 0);
		}
	}
	s.prev = s.cur;

	auto addLink = [&](int a, int b, float k) {
		Vector3 d = s.cur[a] - s.cur[b];
		s.links.push_back({ a, b, d.Length(), k });
	};
	for (int y = 0; y < kClothH; ++y) {
		for (int x = 0; x < kClothW; ++x) {
			// structural
			if (x + 1 < kClothW) addLink(ClothIndex(x, y), ClothIndex(x + 1, y), 1.0f);
			if (y + 1 < kClothH) addLink(ClothIndex(x, y), ClothIndex(x, y + 1), 1.0f);
			// shear
			if (x + 1 < kClothW && y + 1 < kClothH) {
				addLink(ClothIndex(x, y), ClothIndex(x + 1, y + 1), 0.7f);
				addLink(ClothIndex(x + 1, y), ClothIndex(x, y + 1), 0.7f);
			}
			// bend (soft, keeps the fabric from folding flat)
			if (x + 2 < kClothW) addLink(ClothIndex(x, y), ClothIndex(x + 2, y), 0.25f);
			if (y + 2 < kClothH) addLink(ClothIndex(x, y), ClothIndex(x, y + 2), 0.25f);
		}
	}
}

inline void UpdateCloth(float dt)
{
	State& s = S();
	const Vector3 gravity(0.0f, -4.5f, 0.0f);
	const float damping = 0.985f;
	const int n = static_cast<int>(s.cur.size());

	// Verlet integration
	for (int i = 0; i < n; ++i) {
		if (s.pinned[i]) {
			s.cur[i] = s.rest[i];
			s.prev[i] = s.rest[i];
			continue;
		}
		int y = i / kClothW;
		int x = i % kClothW;
		// The free edge catches more wind and flutters.
		float edge = static_cast<float>(x) / (kClothW - 1);
		Vector3 w = Wind(s.time, s.cur[i]) * (1.4f + 1.6f * edge);
		w.y += 0.35f * sinf(s.time * 6.0f + x * 0.9f + y * 0.5f) * edge;
		w.x += 0.55f * sinf(s.time * 4.3f + y * 0.7f) * edge;
		Vector3 acc = gravity + w;
		Vector3 v = (s.cur[i] - s.prev[i]) * damping;
		s.prev[i] = s.cur[i];
		s.cur[i] += v + acc * (dt * dt);
	}

	// Springs as relaxed distance constraints (stiffness k per link).
	for (int iter = 0; iter < 8; ++iter) {
		for (const auto& l : s.links) {
			Vector3 d = s.cur[l.b] - s.cur[l.a];
			float len = d.Length();
			if (len < 1e-5f) continue;
			float diff = (len - l.len) / len * l.k;
			bool pa = s.pinned[l.a];
			bool pb = s.pinned[l.b];
			if (pa && pb) continue;
			if (pa) s.cur[l.b] -= d * diff;
			else if (pb) s.cur[l.a] += d * diff;
			else {
				s.cur[l.a] += d * (diff * 0.5f);
				s.cur[l.b] -= d * (diff * 0.5f);
			}
		}
	}
}

inline void InitClothGpu()
{
	State& s = S();
	if (s.gpuReady) return;

	s.verts.resize(kClothW * kClothH);
	for (int y = 0; y < kClothH; ++y) {
		for (int x = 0; x < kClothW; ++x) {
			VERTEX_3D& v = s.verts[ClothIndex(x, y)];
			v.Position = s.cur[ClothIndex(x, y)];
			v.Normal = Vector3(1, 0, 0);
			v.Diffuse = Color(1, 1, 1, 1);
			v.TexCoord = Vector2(static_cast<float>(x) / (kClothW - 1), static_cast<float>(y) / (kClothH - 1));
		}
	}
	s.vb.Create(s.verts);

	std::vector<unsigned int> idx;
	for (int y = 0; y + 1 < kClothH; ++y) {
		for (int x = 0; x + 1 < kClothW; ++x) {
			unsigned int a = ClothIndex(x, y), b = ClothIndex(x + 1, y);
			unsigned int c = ClothIndex(x, y + 1), d = ClothIndex(x + 1, y + 1);
			idx.insert(idx.end(), { a, b, c, b, d, c });
		}
	}
	s.ib.Create(idx);
	s.indexCount = static_cast<unsigned int>(idx.size());

	MATERIAL m{};
	m.Ambient = Color(1, 1, 1, 1);
	m.Diffuse = Color(1, 1, 1, 1);
	m.Emission = Color(0, 0, 0, 0);
	m.Specular = Color(0, 0, 0, 0);
	m.TextureEnable = FALSE;
	s.material.Create(m);
	s.shader.Create("shader/vertexLightingVS.hlsl", "shader/vertexLightingPS.hlsl");
	s.gpuReady = true;
}

inline void DrawCloth()
{
	State& s = S();
	if (!s.gpuReady) return;

	// Per-vertex normals from neighbouring points.
	for (int y = 0; y < kClothH; ++y) {
		for (int x = 0; x < kClothW; ++x) {
			Vector3 l = s.cur[ClothIndex(x > 0 ? x - 1 : x, y)];
			Vector3 r = s.cur[ClothIndex(x + 1 < kClothW ? x + 1 : x, y)];
			Vector3 u = s.cur[ClothIndex(x, y > 0 ? y - 1 : y)];
			Vector3 d = s.cur[ClothIndex(x, y + 1 < kClothH ? y + 1 : y)];
			Vector3 nrm = (r - l).Cross(d - u);
			nrm.Normalize();
			// Face the camera side (-X) so both sides light the same.
			if (nrm.x > 0.0f) nrm = -nrm;

			VERTEX_3D& v = s.verts[ClothIndex(x, y)];
			v.Position = s.cur[ClothIndex(x, y)];
			v.Normal = nrm;
			// Crimson banner with a pale band near the top and a dark hem.
			float fy = static_cast<float>(y) / (kClothH - 1);
			float fx = static_cast<float>(x) / (kClothW - 1);
			Color c(0.62f, 0.07f, 0.09f, 1.0f);
			if (fy > 0.12f && fy < 0.20f) c = Color(0.92f, 0.88f, 0.80f, 1.0f);
			if (fy > 0.93f || fx > 0.94f) c = Color(0.18f, 0.03f, 0.04f, 1.0f);
			v.Diffuse = c;
		}
	}
	s.vb.Modify(s.verts);

	Matrix4x4 world = Matrix4x4::Identity;
	Renderer::SetWorldMatrix(&world);
	s.material.SetDiffuse(Color(1, 1, 1, 1));
	s.material.SetAmbient(Color(1, 1, 1, 1));
	s.material.SetEmission(Color(0.03f, 0.0f, 0.0f, 0.0f));
	s.material.SetTextureRepeat(FALSE, 1.0f);
	s.material.Update();
	s.shader.SetGPU();
	s.material.SetGPU();
	s.vb.SetGPU();
	s.ib.SetGPU();

	Renderer::DisableCulling(false);
	auto* ctx = Renderer::GetDeviceContext();
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	ctx->DrawIndexed(s.indexCount, 0, 0);
	Renderer::DisableCulling(true);
}

// ---------------------------------------------------------------- API

inline void Init()
{
	State& s = S();
	BoxDrawerInit();
	SphereDrawerInit();

	s.time = 0.0f;
	s.petals.resize(kPetalCount);
	for (auto& p : s.petals) {
		SpawnPetal(p, true);
	}

	s.flies.resize(kFireflyCount);
	for (auto& f : s.flies) {
		f.home = Vector3(Rand(3.0f, 10.0f), Rand(kGroundY + 0.3f, 2.6f), Rand(-9.5f, -1.0f));
		f.pos = f.home;
		f.phase = Rand(0.0f, 6.28f);
		f.speed = Rand(0.5f, 1.1f);
	}

	BuildCloth();
	InitClothGpu();
	// Let the banner settle so it does not start as a flat sheet.
	for (int i = 0; i < 120; ++i) {
		s.time += 1.0f / 60.0f;
		UpdateCloth(1.0f / 60.0f);
	}
}

inline void Update(float dt)
{
	State& s = S();
	s.time += dt;

	// Petals: gravity + air drag + wind + side-to-side flutter, collide with the ground.
	const Vector3 gravity(0.0f, -1.6f, 0.0f);
	const float drag = 2.2f;
	for (auto& p : s.petals) {
		if (p.landed >= 0.0f) {
			p.landed += dt;
			p.vel *= expf(-6.0f * dt);  // ground friction
			p.pos += p.vel * dt;
			p.alpha = 0.85f * (1.0f - p.landed / 2.5f);
			if (p.landed > 2.5f) {
				SpawnPetal(p, false);
			}
			continue;
		}

		Vector3 air = Wind(s.time, p.pos);
		float flutter = sinf(s.time * 3.1f + p.phase);
		air.x += 0.6f * flutter;
		air.z += 0.4f * cosf(s.time * 2.3f + p.phase);
		Vector3 acc = gravity + (air - p.vel) * drag;
		p.vel += acc * dt;
		p.pos += p.vel * dt;
		p.rot += p.spin * dt * (1.0f + 0.6f * flutter);
		if (p.alpha < 0.85f) p.alpha = (std::min)(0.85f, p.alpha + dt * 0.8f);

		// Ground collision: lose most energy, slide a little, then rest.
		if (p.pos.y < kGroundY + 0.01f) {
			p.pos.y = kGroundY + 0.01f;
			if (p.vel.y < -0.25f) {
				p.vel.y = -p.vel.y * 0.25f;
				p.vel.x *= 0.5f;
				p.vel.z *= 0.5f;
			}
			else {
				p.vel.y = 0.0f;
				p.landed = 0.0f;
				p.rot.x = 0.0f;  // lie flat
				p.rot.z = 0.0f;
			}
		}

		// Blown out of the area: respawn above.
		if (p.pos.x < kAreaMinX - 2.0f || p.pos.x > kAreaMaxX + 2.0f || p.pos.z > kAreaMaxZ + 2.0f) {
			SpawnPetal(p, false);
		}
	}

	// Fireflies wander on slow Lissajous loops around their home point.
	for (auto& f : s.flies) {
		float t = s.time * f.speed + f.phase;
		f.pos = f.home + Vector3(
			0.55f * sinf(t * 0.9f),
			0.25f * sinf(t * 1.7f + 0.8f),
			0.55f * sinf(t * 0.6f + 2.1f));
	}

	UpdateCloth((std::min)(dt, 1.0f / 30.0f));
}

inline void DrawOpaque()
{
	// Pole and its top bar.
	BoxDrawerBindSurface(nullptr, 1.0f);
	BoxDrawerDraw(0.07f, kPoleTop - kGroundY + 0.1f, 0.07f, Color(0.22f, 0.15f, 0.10f, 1.0f),
		kPoleX, (kPoleTop + kGroundY) * 0.5f, kPoleZ);
	BoxDrawerDraw(0.04f, 0.04f, kClothWidth + 0.12f, Color(0.22f, 0.15f, 0.10f, 1.0f),
		kPoleX, kPoleTop - 0.10f, kPoleZ + 0.06f + kClothWidth * 0.5f);
	DrawCloth();
}

inline void DrawTransparent()
{
	State& s = S();
	Renderer::SetDepthWriteEnable(false);

	// Petals: alpha blended thin boxes.
	Renderer::SetBlendState(BS_ALPHABLEND);
	BoxDrawerBindSurface(nullptr, 1.0f);
	for (const auto& p : s.petals) {
		if (p.alpha <= 0.01f) continue;
		SRT srt;
		srt.scale = Vector3(0.070f * p.size, 0.004f, 0.048f * p.size);
		srt.rot = p.rot;
		srt.pos = p.pos;
		Color c = p.tint;
		c.w = p.alpha;
		BoxDrawerDraw(srt, c, Color(0.10f, 0.05f, 0.07f, 0.0f));
	}

	// Fireflies: additive glow, a bright core and a faint halo, pulsing.
	Renderer::SetBlendState(BS_ADDITIVE);
	for (const auto& f : s.flies) {
		float pulse = 0.5f + 0.5f * sinf(s.time * 2.4f + f.phase * 3.0f);
		pulse = pulse * pulse;
		Color core(0.0f, 0.0f, 0.0f, 1.0f);
		SphereDrawerDraw(0.022f, core, f.pos.x, f.pos.y, f.pos.z,
			Color(0.85f * pulse, 1.0f * pulse, 0.45f * pulse, 1.0f));
		SphereDrawerDraw(0.045f, core, f.pos.x, f.pos.y, f.pos.z,
			Color(0.10f * pulse, 0.14f * pulse, 0.04f * pulse, 1.0f));
		SphereDrawerDraw(0.075f, core, f.pos.x, f.pos.y, f.pos.z,
			Color(0.03f * pulse, 0.045f * pulse, 0.012f * pulse, 1.0f));
	}

	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::SetDepthWriteEnable(true);
}

}  // namespace TitleFx
