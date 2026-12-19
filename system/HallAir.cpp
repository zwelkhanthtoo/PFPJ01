#include "HallAir.h"

#include "../Application.h"
#include "CShader.h"
#include "dx11helper.h"
#include "renderer.h"
#include <algorithm>

namespace {

struct Surface
{
	ComPtr<ID3D11Texture2D> texture;
	ComPtr<ID3D11RenderTargetView> target;
	ComPtr<ID3D11ShaderResourceView> view;
	UINT width = 0;
	UINT height = 0;
};

struct AirCB
{
	Matrix4x4 inverseViewProj;
	float eye[4];
	float target[4];
};

struct PassCB
{
	float target[4];
	float step[4];
};

CShader g_airShader;
CShader g_glowShader;
CShader g_compositeShader;
ComPtr<ID3D11Buffer> g_airBuffer;
ComPtr<ID3D11Buffer> g_passBuffer;
ComPtr<ID3D11SamplerState> g_linear;
ComPtr<ID3D11BlendState> g_screenBlend;

Surface g_scene;        // a copy of the picture so far
Surface g_air;          // half size
Surface g_near[2];      // quarter size
Surface g_wide[2];      // an eighth

bool MakeSurface(Surface& surface, UINT width, UINT height, DXGI_FORMAT format)
{
	surface = Surface{};
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = (std::max)(width, 1u);
	desc.Height = (std::max)(height, 1u);
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	ID3D11Device* device = Renderer::GetDevice();
	if (FAILED(device->CreateTexture2D(&desc, nullptr, surface.texture.GetAddressOf()))
		|| FAILED(device->CreateRenderTargetView(surface.texture.Get(), nullptr, surface.target.GetAddressOf()))
		|| FAILED(device->CreateShaderResourceView(surface.texture.Get(), nullptr, surface.view.GetAddressOf()))) {
		surface = Surface{};
		return false;
	}
	surface.width = desc.Width;
	surface.height = desc.Height;
	return true;
}

// Follows the size of the window's picture.
bool PrepareSurfaces(ID3D11Texture2D* picture)
{
	D3D11_TEXTURE2D_DESC desc{};
	picture->GetDesc(&desc);
	if (g_scene.width == desc.Width && g_scene.height == desc.Height) {
		return true;
	}
	const DXGI_FORMAT light = DXGI_FORMAT_R16G16B16A16_FLOAT;
	const UINT w = desc.Width;
	const UINT h = desc.Height;
	bool ok = MakeSurface(g_air, w / 2, h / 2, light)
		&& MakeSurface(g_near[0], w / 4, h / 4, light)
		&& MakeSurface(g_near[1], w / 4, h / 4, light)
		&& MakeSurface(g_wide[0], w / 8, h / 8, light)
		&& MakeSurface(g_wide[1], w / 8, h / 8, light)
		&& MakeSurface(g_scene, w, h, desc.Format);
	if (!ok) {
		g_scene = Surface{};
	}
	return ok;
}

void SetViewport(UINT width, UINT height)
{
	D3D11_VIEWPORT viewport{};
	viewport.Width = static_cast<float>(width);
	viewport.Height = static_cast<float>(height);
	viewport.MaxDepth = 1.0f;
	Renderer::GetDeviceContext()->RSSetViewports(1, &viewport);
}

void GlowPass(const Surface& from, const Surface& to, bool keepBright, float stepX, float stepY)
{
	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	Renderer::UnbindSRV(0);
	ctx->OMSetRenderTargets(1, to.target.GetAddressOf(), nullptr);
	SetViewport(to.width, to.height);
	PassCB cb{
		{ static_cast<float>(to.width), static_cast<float>(to.height), keepBright ? 1.0f : 0.0f, 0.0f },
		{ stepX / from.width, stepY / from.height, 0.0f, 0.0f } };
	ctx->UpdateSubresource(g_passBuffer.Get(), 0, nullptr, &cb, 0, 0);
	ctx->PSSetShaderResources(0, 1, from.view.GetAddressOf());
	ctx->Draw(3, 0);
}

} // namespace

void HallAirInit()
{
	ID3D11Device* device = Renderer::GetDevice();
	g_airShader.Create("shader/fullScreenVS.hlsl", "shader/hallAirPS.hlsl");
	g_glowShader.Create("shader/fullScreenVS.hlsl", "shader/hallGlowPS.hlsl");
	g_compositeShader.Create("shader/fullScreenVS.hlsl", "shader/hallCompositePS.hlsl");
	CreateConstantBuffer(device, sizeof(AirCB), g_airBuffer.ReleaseAndGetAddressOf());
	CreateConstantBuffer(device, sizeof(PassCB), g_passBuffer.ReleaseAndGetAddressOf());

	D3D11_SAMPLER_DESC sampler{};
	sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampler.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampler.MaxLOD = D3D11_FLOAT32_MAX;
	device->CreateSamplerState(&sampler, g_linear.ReleaseAndGetAddressOf());

	// Screen blend: adds light but never burns out.
	D3D11_BLEND_DESC blend{};
	blend.RenderTarget[0].BlendEnable = TRUE;
	blend.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
	blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_COLOR;
	blend.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
	blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
	blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	device->CreateBlendState(&blend, g_screenBlend.ReleaseAndGetAddressOf());
}

void HallAirDispose()
{
	g_airBuffer.Reset();
	g_passBuffer.Reset();
	g_linear.Reset();
	g_screenBlend.Reset();
	g_scene = Surface{};
	g_air = Surface{};
	for (int i = 0; i < 2; ++i) {
		g_near[i] = Surface{};
		g_wide[i] = Surface{};
	}
}

void HallAirDraw(const Matrix4x4& view, const Matrix4x4& proj, const Vector3& eye, float timeSec)
{
	if (!g_airBuffer || !g_passBuffer || !g_linear || !g_screenBlend) {
		return;
	}
	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();
	ComPtr<ID3D11Resource> resource;
	ComPtr<ID3D11Texture2D> picture;
	Renderer::GetRenderTargetView()->GetResource(resource.GetAddressOf());
	if (FAILED(resource.As(&picture)) || !PrepareSurfaces(picture.Get())) {
		return;
	}

	Renderer::SetBlendState(BS_NONE);
	Renderer::SetDepthEnable(false);
	Renderer::DisableCulling(false);
	ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// The light in the air.
	ctx->OMSetRenderTargets(1, g_air.target.GetAddressOf(), nullptr);
	SetViewport(g_air.width, g_air.height);
	AirCB air{};
	air.inverseViewProj = (view * proj).Invert().Transpose();
	air.eye[0] = eye.x;
	air.eye[1] = eye.y;
	air.eye[2] = eye.z;
	air.eye[3] = timeSec;
	air.target[0] = static_cast<float>(g_air.width);
	air.target[1] = static_cast<float>(g_air.height);
	air.target[2] = static_cast<float>(g_scene.width) / static_cast<float>(g_air.width);
	ctx->UpdateSubresource(g_airBuffer.Get(), 0, nullptr, &air, 0, 0);
	ctx->PSSetConstantBuffers(7, 1, g_airBuffer.GetAddressOf());
	g_airShader.SetGPU();
	Renderer::BindDepthSRV(3);
	ctx->Draw(3, 0);
	Renderer::UnbindSRV(3);

	// The glow, once close to the light and once wide.
	ctx->CopyResource(g_scene.texture.Get(), picture.Get());
	ctx->PSSetConstantBuffers(7, 1, g_passBuffer.GetAddressOf());
	ctx->PSSetSamplers(0, 1, g_linear.GetAddressOf());
	g_glowShader.SetGPU();
	GlowPass(g_scene, g_near[0], true, 0.0f, 0.0f);
	GlowPass(g_near[0], g_near[1], false, 1.4f, 0.0f);
	GlowPass(g_near[1], g_near[0], false, 0.0f, 1.4f);
	GlowPass(g_near[0], g_wide[0], false, 2.0f, 0.0f);
	GlowPass(g_wide[0], g_wide[1], false, 0.0f, 2.4f);
	GlowPass(g_wide[1], g_wide[0], false, 3.2f, 0.0f);
	GlowPass(g_wide[0], g_wide[1], false, 0.0f, 3.2f);

	// Over the picture.
	Renderer::UnbindSRV(0);
	Renderer::BindMainTargets(false);
	SetViewport(g_scene.width, g_scene.height);
	float factor[4]{};
	ctx->OMSetBlendState(g_screenBlend.Get(), factor, 0xffffffff);
	PassCB cb{
		{ static_cast<float>(g_scene.width), static_cast<float>(g_scene.height),
			static_cast<float>(g_air.width), static_cast<float>(g_air.height) },
		{} };
	ctx->UpdateSubresource(g_passBuffer.Get(), 0, nullptr, &cb, 0, 0);
	ctx->PSSetShaderResources(0, 1, g_air.view.GetAddressOf());
	ctx->PSSetShaderResources(3, 1, g_near[0].view.GetAddressOf());
	ctx->PSSetShaderResources(4, 1, g_wide[1].view.GetAddressOf());
	g_compositeShader.SetGPU();
	ctx->Draw(3, 0);

	Renderer::UnbindSRV(0);
	Renderer::UnbindSRV(3);
	Renderer::UnbindSRV(4);
	Renderer::BindMainTargets(true);
	Renderer::SetDepthEnable(true);
	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::DisableCulling(true);
}
