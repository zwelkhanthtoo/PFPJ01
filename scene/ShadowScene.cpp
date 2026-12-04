#include "ShadowScene.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/renderer.h"
#include "../system/BoxDrawer.h"
#include "../system/CylinderDrawer.h"
#include "../system/SphereDrawer.h"
#include "../system/CStaticMesh.h"
#include "../system/CStaticMeshRenderer.h"
#include "../system/meshmanager.h"
#include "../system/CTexture.h"
#include <algorithm>
#include <cmath>
#include <dinput.h>

namespace {
	constexpr float kNinjaScale = 43.07f;
	constexpr float kNinjaFoot = 0.60f;
	constexpr float kMonkScale = 59.57f;
	constexpr float kMonkFoot = 0.86f;
	constexpr float kModelYaw = 1.5707963f;

	void LoadMesh(const char* id, const char* file, const char* folder)
	{
		if (MeshManager::ContainsMesh(id)) {
			return;
		}
		auto mesh = std::make_unique<CStaticMesh>();
		mesh->Load(file, folder);
		auto renderer = std::make_unique<CStaticMeshRenderer>();
		renderer->Init(*mesh);
		MeshManager::RegisterMesh<CStaticMesh>(id, std::move(mesh));
		MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(id, std::move(renderer));
	}

}

void ShadowScene::BuildYard()
{
	m_pieces.clear();
	Color plain(1.0f, 1.0f, 1.0f, 1.0f);
	auto Add = [&](Shape shape, float x, float y, float z, float w, float h, float d, bool cast, Surface surface, Color color) {
		Piece piece;
		piece.shape = shape;
		piece.surface = surface;
		piece.x = x;
		piece.y = y;
		piece.z = z;
		piece.w = w;
		piece.h = h;
		piece.d = d;
		piece.color = color;
		piece.cast = cast;
		m_pieces.push_back(piece);
	};

	Add(Shape::Box, 0.0f, -0.25f, 0.0f, 46.0f, 0.5f, 46.0f, false, Surface::Wood, plain);

	Add(Shape::Box, 0.0f, 3.2f, 22.0f, 46.0f, 6.4f, 0.7f, true, Surface::Wood, plain);
	Add(Shape::Box, -23.0f, 3.0f, 0.0f, 0.7f, 6.0f, 44.0f, true, Surface::Wood, plain);
	Add(Shape::Box, 23.0f, 3.0f, 0.0f, 0.7f, 6.0f, 44.0f, true, Surface::Wood, plain);
	Add(Shape::Box, -14.0f, 2.6f, -20.0f, 16.0f, 5.2f, 0.7f, true, Surface::Wood, plain);
	Add(Shape::Box, 14.0f, 2.6f, -20.0f, 16.0f, 5.2f, 0.7f, true, Surface::Wood, plain);
	Add(Shape::Box, 0.0f, 5.4f, -20.0f, 12.0f, 1.0f, 0.8f, true, Surface::Wood, plain);

	Add(Shape::Box, 7.0f, 0.35f, 5.0f, 12.0f, 0.7f, 9.0f, true, Surface::Stone, plain);

	for (int i = 0; i < 12; ++i) {
		float x = -15.0f + (i % 4) * 10.0f;
		float z = -8.0f + (i / 4) * 9.0f;
		Add(Shape::Pillar, x, 2.6f, z, 0.42f, 5.2f, 0.42f, true, Surface::Wood, plain);
		Add(Shape::Box, x, 5.35f, z, 1.3f, 0.28f, 1.3f, true, Surface::Wood, plain);
	}

	for (int i = 0; i < 16; ++i) {
		float x = -18.0f + i * 2.4f;
		Add(Shape::Pillar, x, 1.15f, -16.5f, 0.14f, 2.3f, 0.14f, true, Surface::Wood, plain);
		if (i % 2 == 0) {
			Add(Shape::Box, x + 1.2f, 1.7f, -16.5f, 2.2f, 0.16f, 0.16f, true, Surface::Wood, plain);
		}
	}

	for (int i = 0; i < 18; ++i) {
		float x = -14.0f + (i % 6) * 2.8f;
		float z = -12.0f + (i / 6) * 2.8f;
		float h = 0.7f + (i % 3) * 0.55f;
		float w = 0.9f + (i % 2) * 0.45f;
		Add(Shape::Box, x, h * 0.5f, z, w, h, w * 0.85f, true, Surface::Wood, plain);
		if (i % 4 == 0) {
			Add(Shape::Box, x, h + 0.35f, z, w * 0.7f, 0.7f, w * 0.6f, true, Surface::Wood, plain);
		}
	}

	for (int i = 0; i < 6; ++i) {
		float z = -6.0f + i * 3.2f;
		Add(Shape::Box, 16.5f, 0.45f + (i % 3) * 0.15f, z, 1.4f, 0.7f, 1.1f, true, Surface::Stone, plain);
		Add(Shape::Orb, -16.0f, 3.4f, -10.0f + i * 4.0f, 0.28f, 0.28f, 0.28f, true, Surface::Flat, Color(1.0f, 0.72f, 0.32f, 1.0f));
		Add(Shape::Pillar, -16.0f, 1.5f, -10.0f + i * 4.0f, 0.08f, 3.0f, 0.08f, true, Surface::Wood, plain);
	}

	Add(Shape::Box, -4.0f, 0.9f, 8.0f, 2.2f, 1.8f, 1.6f, true, Surface::Wood, plain);
	Add(Shape::Box, -4.0f, 2.15f, 8.0f, 1.4f, 0.7f, 1.1f, true, Surface::Wood, plain);
	Add(Shape::Box, 4.5f, 1.3f, -6.0f, 2.8f, 2.6f, 1.2f, true, Surface::Stone, plain);
	Add(Shape::Box, 10.0f, 0.55f, 8.5f, 3.2f, 1.1f, 2.4f, true, Surface::Wood, plain);
	Add(Shape::Box, 10.0f, 1.35f, 8.5f, 2.0f, 0.5f, 1.4f, true, Surface::Wood, plain);
}

void ShadowScene::init()
{
	BoxDrawerInit();
	CylinderDrawerInit();
	SphereDrawerInit();
	BuildYard();

	m_timeSec = 0.0f;
	m_orbit = 0.6f;
	m_manual = false;
	m_freeYaw = 0.15f;
	m_freePitch = -0.28f;
	m_freePos = Vector3(4.0f, 7.5f, -26.0f);
	m_lightDir.Normalize();

	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.SetPosition(m_freePos);
	m_camera.SetLookat(Vector3(0.0f, 1.6f, 2.0f));
	m_camera.Init();

	if (!ShaderManager::Contains("Shader3D")) {
		auto shader = std::make_unique<CShader>();
		shader->Create("shader/vertexLightingVS.hlsl", "shader/vertexLightingPS.hlsl");
		ShaderManager::Register<CShader>("Shader3D", std::move(shader));
	}
	m_block.Create("shader/windowLightVS.hlsl", "shader/windowBlockPS.hlsl");

	LoadMesh("shadow_sky", "assets/model/skydome.x", "assets/model/");
	LoadMesh("dojo_ninja", "assets/model/dojo/ninja.glb", "assets/model/dojo/");
	LoadMesh("dojo_monk", "assets/model/dojo/monk.glb", "assets/model/dojo/");
	LoadMesh("dojo_shoji", "assets/model/dojo/shoji.glb", "assets/model/dojo/");
	LoadMesh("dojo_door", "assets/model/dojo/door.glb", "assets/model/dojo/");

	m_wood = std::make_unique<CTexture>();
	m_wood->Load("assets/texture/wood_plank.jpg");
	m_stone = std::make_unique<CTexture>();
	m_stone->Load("assets/texture/field001.jpg");
}

void ShadowScene::DrawPiece(const Piece& piece, bool forLight)
{
	if (forLight) {
		m_block.SetGPU();
	}
	CTexture* tex = nullptr;
	float repeat = 1.0f;
	if (!forLight && piece.surface == Surface::Wood) {
		tex = m_wood.get();
		repeat = 0.42f;
	}
	else if (!forLight && piece.surface == Surface::Stone) {
		tex = m_stone.get();
		repeat = 0.65f;
	}
	if (piece.shape == Shape::Pillar) {
		CylinderDrawerBindSurface(tex, repeat);
	}
	else if (piece.shape == Shape::Box) {
		BoxDrawerBindSurface(tex, repeat);
	}
	Color emit(0.0f, 0.0f, 0.0f, 0.0f);
	if (piece.shape == Shape::Orb) {
		emit = Color(piece.color.x * 0.8f, piece.color.y * 0.45f, piece.color.z * 0.12f, 1.0f);
		SphereDrawerDraw(piece.w, piece.color, piece.x, piece.y, piece.z, emit, !forLight);
		return;
	}
	if (piece.shape == Shape::Pillar) {
		CylinderDrawerDraw(piece.w, piece.h, piece.color, piece.x, piece.y, piece.z, !forLight);
		return;
	}
	BoxDrawerDraw(piece.w, piece.h, piece.d, piece.color, piece.x, piece.y, piece.z, emit, !forLight);
}

void ShadowScene::DrawActor(const char* id, float x, float y, float z, float scale, float yaw, bool forLight)
{
	CShader* shader = forLight ? &m_block : ShaderManager::Get<CShader>("Shader3D");
	CStaticMeshRenderer* renderer = MeshManager::getRenderer<CStaticMeshRenderer>(id);
	if (!shader || !renderer) {
		return;
	}
	SRT srt;
	srt.pos = Vector3(x, y, z);
	srt.scale = Vector3(scale, scale, scale);
	srt.rot = Vector3(0.0f, yaw, 0.0f);
	Matrix4x4 mtx = srt.GetMatrix();
	Renderer::SetWorldMatrix(&mtx);
	shader->SetGPU();
	if (!forLight) {
		Renderer::DisableCulling(false);
	}
	renderer->Draw();
	if (!forLight) {
		Renderer::DisableCulling(true);
	}
}

void ShadowScene::DrawSky()
{
	CStaticMeshRenderer* renderer = MeshManager::getRenderer<CStaticMeshRenderer>("shadow_sky");
	CShader* shader = ShaderManager::Get<CShader>("Shader3D");
	if (!renderer || !shader) {
		return;
	}
	Renderer::SetShojiShadow(0.0f);
	Renderer::DisableCulling(false);
	SRT srt;
	srt.pos = Vector3(0.0f, 0.0f, 0.0f);
	srt.scale = Vector3(1.0f, 1.0f, 1.0f);
	Matrix4x4 mtx = srt.GetMatrix();
	Renderer::SetWorldMatrix(&mtx);
	shader->SetGPU();
	renderer->Draw();
	Renderer::DisableCulling(true);
	Renderer::SetShojiShadow(1.0f);
}

void ShadowScene::DrawShadow()
{
	Vector3 dir = m_lightDir;
	Vector3 hint(0.0f, 1.0f, 0.0f);
	if (fabsf(dir.Dot(hint)) > 0.95f) {
		hint = Vector3(0.0f, 0.0f, 1.0f);
	}
	Vector3 right = hint.Cross(dir);
	right.Normalize();
	Vector3 up = dir.Cross(right);
	up.Normalize();

	const Vector3 hallMin(-26.0f, -1.0f, -24.0f);
	const Vector3 hallMax(26.0f, 8.0f, 24.0f);
	Vector3 eye = Vector3(0.0f, 2.0f, 0.0f) - dir * 55.0f;
	float minR = 1.0e9f;
	float maxR = -1.0e9f;
	float minU = 1.0e9f;
	float maxU = -1.0e9f;
	float maxD = 0.0f;
	for (int i = 0; i < 8; ++i) {
		Vector3 corner(
			(i & 1) ? hallMax.x : hallMin.x,
			(i & 2) ? hallMax.y : hallMin.y,
			(i & 4) ? hallMax.z : hallMin.z);
		Vector3 fromEye = corner - eye;
		minR = (std::min)(minR, fromEye.Dot(right));
		maxR = (std::max)(maxR, fromEye.Dot(right));
		minU = (std::min)(minU, fromEye.Dot(up));
		maxU = (std::max)(maxU, fromEye.Dot(up));
		maxD = (std::max)(maxD, fromEye.Dot(dir));
	}
	const float margin = 2.0f;
	const float nearZ = 0.1f;
	Matrix4x4 view = DirectX::XMMatrixLookAtLH(eye, eye + dir, up);
	Matrix4x4 proj = DirectX::XMMatrixOrthographicOffCenterLH(
		minR - margin,
		maxR + margin,
		minU - margin,
		maxU + margin,
		nearZ,
		(std::max)(nearZ + 1.0f, maxD + margin));
	Renderer::BeginWindowLightPass(view, proj);

	for (const Piece& piece : m_pieces) {
		if (piece.cast) {
			DrawPiece(piece, true);
		}
	}

	float walk = sinf(m_timeSec * 0.35f);
	DrawActor("dojo_ninja", -2.0f + walk * 7.0f, kNinjaFoot, 1.5f, kNinjaScale, kModelYaw + 3.1415926f, true);
	DrawActor("dojo_monk", 8.5f, kMonkFoot, 6.5f, kMonkScale, kModelYaw, true);
	for (int i = 0; i < 5; ++i) {
		DrawActor("dojo_shoji", -8.0f + i * 4.0f, 0.0f, 12.0f, 80.0f, 0.0f, true);
	}
	DrawActor("dojo_door", 0.0f, -0.53f, -20.6f, 100.0f, 0.0f, true);
	Renderer::EndWindowLightPass();
}

void ShadowScene::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.02f, 0.025f, 0.05f);
	float dt = static_cast<float>(deltatime) / 1000000.0f;
	if (dt > 0.05f) {
		dt = 0.05f;
	}
	m_timeSec += dt;

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE)) {
		SceneManager::Request("TitleScene");
		return;
	}
	if (input.IsKeyTriggered(DIK_R)) {
		m_manual = false;
	}

	ImGuiIO& io = ImGui::GetIO();
	bool look = !io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right);
	bool move = input.IsKeyPressed(DIK_W) || input.IsKeyPressed(DIK_A)
		|| input.IsKeyPressed(DIK_S) || input.IsKeyPressed(DIK_D)
		|| input.IsKeyPressed(DIK_Q) || input.IsKeyPressed(DIK_E);
	if (look || move) {
		m_manual = true;
	}

	if (!m_manual) {
		m_orbit += dt * 0.12f;
		float radius = 30.0f;
		m_freePos = Vector3(sinf(m_orbit) * radius, 8.4f, cosf(m_orbit) * radius - 4.0f);
		m_camera.SetPosition(m_freePos);
		m_camera.SetLookat(Vector3(0.0f, 1.5f, 2.0f));
	}
	else {
		if (look) {
			m_freeYaw += io.MouseDelta.x * 0.005f;
			m_freePitch -= io.MouseDelta.y * 0.005f;
			m_freePitch = std::clamp(m_freePitch, -1.15f, 1.15f);
		}
		float step = 12.0f * dt;
		if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
			step *= 2.5f;
		}
		Vector3 forward(sinf(m_freeYaw), 0.0f, cosf(m_freeYaw));
		Vector3 right(cosf(m_freeYaw), 0.0f, -sinf(m_freeYaw));
		if (input.IsKeyPressed(DIK_W)) {
			m_freePos += forward * step;
		}
		if (input.IsKeyPressed(DIK_S)) {
			m_freePos -= forward * step;
		}
		if (input.IsKeyPressed(DIK_D)) {
			m_freePos += right * step;
		}
		if (input.IsKeyPressed(DIK_A)) {
			m_freePos -= right * step;
		}
		if (input.IsKeyPressed(DIK_E)) {
			m_freePos.y += step;
		}
		if (input.IsKeyPressed(DIK_Q)) {
			m_freePos.y -= step;
		}
		float cp = cosf(m_freePitch);
		Vector3 lookAt(
			sinf(m_freeYaw) * cp,
			sinf(m_freePitch),
			cosf(m_freeYaw) * cp);
		m_camera.SetPosition(m_freePos);
		m_camera.SetLookat(m_freePos + lookAt);
	}
	m_camera.Update();
}

void ShadowScene::DrawHud()
{
	ImGui::SetNextWindowBgAlpha(0.45f);
	ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(420.0f, 72.0f), ImGuiCond_Always);
	ImGui::Begin("##ShadowHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);
	ImGui::TextUnformatted("Shadow courtyard");
	ImGui::TextUnformatted("Camera orbits. RMB look, WASD move, R orbit, Esc title.");
	ImGui::End();
}

void ShadowScene::draw(uint64_t)
{
	LIGHT light{};
	light.Enable = TRUE;
	light.Direction = Vector4(m_lightDir.x, m_lightDir.y, m_lightDir.z, 0.0f);
	light.Diffuse = Color(1.15f, 1.22f, 1.48f, 1.0f);
	light.Ambient = Color(0.07f, 0.07f, 0.10f, 1.0f);
	Renderer::SetLight(light);

	ROOM_LAMPS lamps{};
	lamps.posIntensity[0][0] = -10.0f;
	lamps.posIntensity[0][1] = 3.4f;
	lamps.posIntensity[0][2] = 4.0f;
	lamps.posIntensity[0][3] = 1.6f;
	lamps.colorRange[0][0] = 1.0f;
	lamps.colorRange[0][1] = 0.62f;
	lamps.colorRange[0][2] = 0.28f;
	lamps.colorRange[0][3] = 14.0f;
	lamps.posIntensity[1][0] = 12.0f;
	lamps.posIntensity[1][1] = 3.2f;
	lamps.posIntensity[1][2] = -6.0f;
	lamps.posIntensity[1][3] = 1.3f;
	lamps.colorRange[1][0] = 1.0f;
	lamps.colorRange[1][1] = 0.70f;
	lamps.colorRange[1][2] = 0.35f;
	lamps.colorRange[1][3] = 12.0f;
	Renderer::SetRoomLamps(lamps);

	DrawShadow();
	m_camera.Draw();
	Renderer::SetShojiShadow(1.0f);
	DrawSky();

	for (const Piece& piece : m_pieces) {
		DrawPiece(piece, false);
	}

	float walk = sinf(m_timeSec * 0.35f);
	DrawActor("dojo_ninja", -2.0f + walk * 7.0f, kNinjaFoot, 1.5f, kNinjaScale, kModelYaw + 3.1415926f, false);
	DrawActor("dojo_monk", 8.5f, kMonkFoot, 6.5f, kMonkScale, kModelYaw, false);
	for (int i = 0; i < 5; ++i) {
		DrawActor("dojo_shoji", -8.0f + i * 4.0f, 0.0f, 12.0f, 80.0f, 0.0f, false);
	}
	DrawActor("dojo_door", 0.0f, -0.53f, -20.6f, 100.0f, 0.0f, false);
	BoxDrawerBindSurface(nullptr, 1.0f);
	CylinderDrawerBindSurface(nullptr, 1.0f);

	Vector3 moon = Vector3(0.0f, 2.0f, 0.0f) - m_lightDir * 70.0f;
	SphereDrawerDraw(
		3.2f,
		Color(0.92f, 0.90f, 0.78f, 1.0f),
		moon.x, moon.y, moon.z,
		Color(0.55f, 0.58f, 0.7f, 1.0f));

	DrawHud();
}

void ShadowScene::dispose()
{
	BoxDrawerBindSurface(nullptr, 1.0f);
	CylinderDrawerBindSurface(nullptr, 1.0f);
	m_camera.Dispose();
}
