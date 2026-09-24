#include "SceneBloom.h"
#include "MenuUi.h"
#include "../system/imgui/imgui.h"
#include "../system/Inputmanager.h"
#include "../system/scenemanager.h"
#include "../system/renderer.h"
#include "../system/DebugUI.h"
#include "../system/dx11helper.h"
#include "../system/GameSettings.h"
#include "../system/BoxDrawer.h"
#include "../system/SphereDrawer.h"
#include "../Application.h"
#include <algorithm>
#include <cmath>
#include <dinput.h>
#include <vector>

namespace {
	constexpr float kClearScene[4] = { 0.1f, 0.2f, 0.3f, 1.0f };

	void RestoreFullscreenViewport()
	{
		D3D11_VIEWPORT viewport{};
		viewport.Width = static_cast<FLOAT>(Application::GetWidth());
		viewport.Height = static_cast<FLOAT>(Application::GetHeight());
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;
		Renderer::GetDeviceContext()->RSSetViewports(1, &viewport);
	}
}

void SceneBloom::init()
{
	m_timeSec = 0.0f;
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
	BoxDrawerInit();
	SphereDrawerInit();

	m_compositeShader.Create("shader/bloomVS.hlsl", "shader/bloomCompositePS.hlsl");
	m_luminanceShader.Create("shader/bloomVS.hlsl", "shader/bloomLuminancePS.hlsl");
	m_kawaseShader.Create("shader/bloomVS.hlsl", "shader/bloomKawasePS.hlsl");
	m_phongSpecularShader.Create("shader/bloomPhongVS.hlsl", "shader/bloomPhongSpecularPS.hlsl");
	m_phongShadingShader.Create("shader/bloomPhongVS.hlsl", "shader/bloomPhongShadingPS.hlsl");

	std::vector<VERTEX_3D> vertices(4);
	vertices[0].Position = Vector3(-1.0f, 1.0f, 0.0f);
	vertices[0].TexCoord = Vector2(0.0f, 0.0f);
	vertices[1].Position = Vector3(1.0f, 1.0f, 0.0f);
	vertices[1].TexCoord = Vector2(1.0f, 0.0f);
	vertices[2].Position = Vector3(-1.0f, -1.0f, 0.0f);
	vertices[2].TexCoord = Vector2(0.0f, 1.0f);
	vertices[3].Position = Vector3(1.0f, -1.0f, 0.0f);
	vertices[3].TexCoord = Vector2(1.0f, 1.0f);
	for (VERTEX_3D& v : vertices) {
		v.Diffuse = Color(1.0f, 1.0f, 1.0f, 1.0f);
		v.Normal = Vector3(0.0f, 0.0f, -1.0f);
	}
	m_quadVB.Create(vertices);

	std::vector<unsigned int> indices = { 0, 1, 2, 3 };
	m_quadIB.Create(indices);

	D3D11_SAMPLER_DESC samplerDesc{};
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
	Renderer::GetDevice()->CreateSamplerState(&samplerDesc, m_sampler.GetAddressOf());

	if (!CreateConstantBuffer(
		Renderer::GetDevice(),
		sizeof(BloomCB),
		m_bloomCB.GetAddressOf()))
	{
		MessageBoxA(nullptr, "CreateBuffer(Bloom) error", "Error", MB_OK);
	}

	if (!CreateConstantBuffer(
		Renderer::GetDevice(),
		16,
		m_cameraCB.GetAddressOf()))
	{
		MessageBoxA(nullptr, "CreateBuffer(BloomCamera) error", "Error", MB_OK);
	}

	CreateTargets();
}

void SceneBloom::dispose()
{
	m_sceneRT = {};
	m_luminanceRT = {};
	m_kawaseA = {};
	m_kawaseB = {};
	m_sampler.Reset();
	m_bloomCB.Reset();
	m_cameraCB.Reset();
	m_camera.Dispose();
}

void SceneBloom::CreateTargets()
{
	const UINT width = Application::GetWidth();
	const UINT height = Application::GetHeight();
	const UINT halfW = (std::max)(1u, width / 2);
	const UINT halfH = (std::max)(1u, height / 2);
	CreateColorTarget(m_sceneRT, width, height);
	CreateColorTarget(m_luminanceRT, halfW, halfH);
	CreateColorTarget(m_kawaseA, halfW, halfH);
	CreateColorTarget(m_kawaseB, halfW, halfH);
}

bool SceneBloom::CreateColorTarget(ColorTarget& target, UINT width, UINT height)
{
	target = {};
	target.width = width;
	target.height = height;

	D3D11_TEXTURE2D_DESC texDesc{};
	texDesc.Width = width;
	texDesc.Height = height;
	texDesc.MipLevels = 1;
	texDesc.ArraySize = 1;
	texDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
	texDesc.SampleDesc.Count = 1;
	texDesc.Usage = D3D11_USAGE_DEFAULT;
	texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

	ID3D11Device* device = Renderer::GetDevice();
	HRESULT hr = device->CreateTexture2D(&texDesc, nullptr, target.texture.GetAddressOf());
	if (FAILED(hr)) {
		return false;
	}

	hr = device->CreateRenderTargetView(target.texture.Get(), nullptr, target.rtv.GetAddressOf());
	if (FAILED(hr)) {
		return false;
	}

	hr = device->CreateShaderResourceView(target.texture.Get(), nullptr, target.srv.GetAddressOf());
	return SUCCEEDED(hr);
}

void SceneBloom::BindSceneTarget()
{
	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	ctx->OMSetRenderTargets(1, m_sceneRT.rtv.GetAddressOf(), Renderer::GetDepthStencilView());
	RestoreFullscreenViewport();
}

void SceneBloom::ApplyOrbitCamera()
{
	Vector3 offset(
		sinf(m_azimuth) * cosf(m_elevation) * m_radius,
		sinf(m_elevation) * m_radius,
		cosf(m_azimuth) * cosf(m_elevation) * m_radius);
	m_camera.SetPosition(m_lookat + offset);
	m_camera.SetLookat(m_lookat);
	m_camera.Update();
}

void SceneBloom::UpdateCamera(float dt)
{
	auto& input = CInputManager::GetInstance();
	ImGuiIO& io = ImGui::GetIO();

	float move = 10.0f * dt;
	if (input.IsKeyPressed(DIK_LSHIFT) || input.IsKeyPressed(DIK_RSHIFT)) {
		move *= 2.4f;
	}

	const float yaw = m_azimuth;
	Vector3 forward(sinf(yaw), 0.0f, cosf(yaw));
	Vector3 right(cosf(yaw), 0.0f, -sinf(yaw));

	if (input.IsKeyPressed(DIK_W)) {
		m_lookat += forward * move;
	}
	if (input.IsKeyPressed(DIK_S)) {
		m_lookat -= forward * move;
	}
	if (input.IsKeyPressed(DIK_D)) {
		m_lookat += right * move;
	}
	if (input.IsKeyPressed(DIK_A)) {
		m_lookat -= right * move;
	}
	if (input.IsKeyPressed(DIK_E)) {
		m_lookat.y += move;
	}
	if (input.IsKeyPressed(DIK_Q)) {
		m_lookat.y -= move;
	}
	m_lookat.y = std::clamp(m_lookat.y, -12.0f, 12.0f);

	if (!io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
		const GameSettings& opt = GameSettings::Get();
		float look = 0.008f * opt.mouseSensitivity;
		m_azimuth += io.MouseDelta.x * look;
		float dy = io.MouseDelta.y * look;
		m_elevation += opt.invertMouseY ? -dy : dy;
	}

	if (!io.WantCaptureMouse) {
		m_radius -= io.MouseWheel * 1.8f;
	}

	m_elevation = std::clamp(m_elevation, -1.35f, 1.35f);
	m_radius = std::clamp(m_radius, 4.0f, 60.0f);
	ApplyOrbitCamera();
}

void SceneBloom::update(uint64_t deltatime)
{
	Renderer::SetClearColor(0.1f, 0.2f, 0.3f);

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

	const float rotSpeed = 3.14159265f;
	if (input.IsKeyPressed(DIK_LEFT)) {
		m_lightRadXZ += rotSpeed * dt;
	}
	if (input.IsKeyPressed(DIK_RIGHT)) {
		m_lightRadXZ -= rotSpeed * dt;
	}
	if (input.IsKeyPressed(DIK_UP)) {
		m_lightRadY += rotSpeed * dt;
	}
	if (input.IsKeyPressed(DIK_DOWN)) {
		m_lightRadY -= rotSpeed * dt;
	}
	m_lightRadY = std::clamp(m_lightRadY, 0.05f, 1.5707963f);
	m_lightRadXZ += 0.25f * dt;

	UpdateCamera(dt);
}

void SceneBloom::DrawWorld()
{
	LIGHT light{};
	light.Enable = TRUE;
	const float lightLength = 5.0f;
	light.Direction = Vector4(
		cosf(m_lightRadY) * sinf(m_lightRadXZ) * lightLength,
		-sinf(m_lightRadY) * lightLength,
		cosf(m_lightRadY) * cosf(m_lightRadXZ) * lightLength,
		0.0f);
	light.Diffuse = Color(1.0f, 1.0f, 1.0f, 1.0f);
	light.Ambient = Color(0.3f, 0.3f, 0.3f, 1.0f);
	Renderer::SetLight(light);

	m_camera.Draw();

	if (!m_cameraCB) {
		return;
	}

	const Vector3 camPos = m_camera.GetPosition();
	const float camCB[4] = { camPos.x, camPos.y, camPos.z, 0.0f };
	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	ctx->UpdateSubresource(m_cameraCB.Get(), 0, nullptr, camCB, 0, 0);
	ctx->PSSetConstantBuffers(8, 1, m_cameraCB.GetAddressOf());

	Matrix4x4 world = Matrix4x4::Identity;
	Renderer::SetWorldMatrix(&world);

	Renderer::SetDepthEnable(true);
	Renderer::SetBlendState(BS_NONE);

	if (m_sampler) {
		ctx->PSSetSamplers(0, 1, m_sampler.GetAddressOf());
	}

	m_phongShadingShader.SetGPU();
	BoxDrawerDraw(
		24.0f, 0.25f, 24.0f,
		Color(0.58f, 0.72f, 0.54f, 1.0f),
		0.0f, -0.125f, 0.0f,
		Color(0.0f, 0.0f, 0.0f, 0.0f),
		false);

	m_phongSpecularShader.SetGPU();
	const float hoverY = 2.2f + sinf(m_timeSec * 1.15f) * 0.35f;
	SphereDrawerDraw(
		0.85f,
		Color(0.92f, 0.90f, 0.86f, 1.0f),
		0.0f, hoverY, 0.0f,
		Color(0.0f, 0.0f, 0.0f, 0.0f),
		false);
}

void SceneBloom::DrawFullscreen(
	CShader& shader,
	ID3D11ShaderResourceView* srv0,
	ID3D11ShaderResourceView* srv1,
	const BloomCB& cb,
	UINT viewportW,
	UINT viewportH)
{
	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();

	D3D11_VIEWPORT viewport{};
	viewport.Width = static_cast<FLOAT>(viewportW);
	viewport.Height = static_cast<FLOAT>(viewportH);
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	ctx->RSSetViewports(1, &viewport);

	ctx->UpdateSubresource(m_bloomCB.Get(), 0, nullptr, &cb, 0, 0);
	ctx->PSSetConstantBuffers(7, 1, m_bloomCB.GetAddressOf());
	ctx->PSSetShaderResources(0, 1, &srv0);
	if (srv1) {
		ctx->PSSetShaderResources(1, 1, &srv1);
	}
	ctx->PSSetSamplers(0, 1, m_sampler.GetAddressOf());

	shader.SetGPU();
	m_quadVB.SetGPU();
	m_quadIB.SetGPU();
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	ctx->DrawIndexed(4, 0, 0);

	Renderer::UnbindSRV(0);
	if (srv1) {
		Renderer::UnbindSRV(1);
	}
}

void SceneBloom::ApplyBloom()
{
	if (!m_luminanceRT.rtv || !m_sceneRT.srv || !m_kawaseA.rtv || !m_kawaseB.rtv) {
		return;
	}

	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	Renderer::UnbindSRV(0);
	Renderer::UnbindSRV(1);
	Renderer::SetDepthEnable(false);
	Renderer::SetBlendState(BS_NONE);
	Renderer::DisableCulling(false);

	BloomCB cb{};
	cb.threshold = m_threshold;
	cb.intensity = 1.0f;

	ctx->OMSetRenderTargets(1, m_luminanceRT.rtv.GetAddressOf(), nullptr);
	cb.srcWidth = static_cast<float>(m_sceneRT.width);
	cb.srcHeight = static_cast<float>(m_sceneRT.height);
	DrawFullscreen(
		m_luminanceShader,
		m_sceneRT.srv.Get(),
		nullptr,
		cb,
		m_luminanceRT.width,
		m_luminanceRT.height);

	ColorTarget* ping[2] = { &m_kawaseA, &m_kawaseB };
	ColorTarget* src = &m_luminanceRT;
	for (int i = 0; i < kKawasePass; ++i) {
		ColorTarget* dst = ping[i & 1];
		ctx->OMSetRenderTargets(1, dst->rtv.GetAddressOf(), nullptr);
		cb.srcWidth = static_cast<float>(src->width);
		cb.srcHeight = static_cast<float>(src->height);
		cb.passIndex = static_cast<float>(i);
		DrawFullscreen(m_kawaseShader, src->srv.Get(), nullptr, cb, dst->width, dst->height);
		src = dst;
	}

	ID3D11RenderTargetView* backBuffer = Renderer::GetRenderTargetView();
	ctx->OMSetRenderTargets(1, &backBuffer, nullptr);
	cb.srcWidth = static_cast<float>(m_sceneRT.width);
	cb.srcHeight = static_cast<float>(m_sceneRT.height);
	cb.intensity = m_intensity;
	DrawFullscreen(
		m_compositeShader,
		m_sceneRT.srv.Get(),
		src->srv.Get(),
		cb,
		m_sceneRT.width,
		m_sceneRT.height);

	Renderer::UnbindSRV(0);
	Renderer::UnbindSRV(1);
	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::SetDepthEnable(true);
	Renderer::DisableCulling(true);
	Renderer::BindMainTargets(true);
	RestoreFullscreenViewport();
}

void SceneBloom::DrawHud()
{
	const MenuPanel panel = MenuFitPanel(620.0f, 220.0f, 0.08f);
	MenuSetPanel(panel);
	ImGui::Begin("##BloomHud", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	MenuDrawCentered("Kawase Bloom", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	MenuDrawCentered("Ground + floating sphere, Phong specular bloom", ImVec4(0.75f, 0.72f, 0.62f, 1.0f));
	MenuDrawCentered("WASD Q/E  RMB  Wheel  Arrows light  Esc", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}
	ImGui::End();
}

void SceneBloom::draw(uint64_t deltatime)
{
	(void)deltatime;
	if (!m_sceneRT.rtv || !m_sceneRT.srv) {
		return;
	}

	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	BindSceneTarget();
	ctx->ClearRenderTargetView(m_sceneRT.rtv.Get(), kClearScene);
	if (ID3D11DepthStencilView* dsv = Renderer::GetDepthStencilView()) {
		ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
	}

	DrawWorld();
	ApplyBloom();
	DrawHud();
}
