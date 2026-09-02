#include "WorldScanDrawer.h"

#include "../Application.h"
#include "CMeshRenderer.h"
#include "CShader.h"
#include "CSphereMesh.h"
#include "dx11helper.h"
#include "renderer.h"
#include <wrl/client.h>

namespace {

struct ScanCB
{
	Color color;
	float thickness;
	float power;
	float nearPlane;
	float farPlane;
	float screenWidth;
	float screenHeight;
	float interiorStrength;
	float padding;
};

CSphereMesh g_mesh;
CMeshRenderer g_renderer;
CShader g_shader;
ComPtr<ID3D11Buffer> g_scanBuffer;

} // namespace

void WorldScanDrawerInit()
{
	g_mesh.Init(1.0f, Color(1.0f, 1.0f, 1.0f, 1.0f), 48, 48);
	g_renderer.Init(g_mesh);
	g_shader.Create("shader/worldScanVS.hlsl", "shader/worldScanPS.hlsl");

	if (!CreateConstantBuffer(
		Renderer::GetDevice(),
		sizeof(ScanCB),
		g_scanBuffer.GetAddressOf()))
	{
		MessageBoxA(nullptr, "CreateBuffer(WorldScan) error", "Error", MB_OK);
	}
}

void WorldScanDrawerDispose()
{
	g_scanBuffer.Reset();
}

void WorldScanDrawerDraw(float radius, float x, float y, float z, const WorldScanParams& params)
{
	if (radius <= 0.001f || !g_scanBuffer)
	{
		return;
	}

	ID3D11DeviceContext* ctx = Renderer::GetDeviceContext();

	Renderer::BindMainTargets(false);
	Renderer::SetDepthWriteEnable(false);
	Renderer::SetBlendState(BS_ADDITIVE);
	Renderer::DisableCulling(false);

	Matrix4x4 mtx = Matrix4x4::CreateScale(radius);
	mtx._41 = x;
	mtx._42 = y;
	mtx._43 = z;
	Renderer::SetWorldMatrix(&mtx);

	ScanCB cb{};
	cb.color = params.color;
	cb.thickness = params.thickness;
	cb.power = params.power;
	cb.nearPlane = params.nearPlane;
	cb.farPlane = params.farPlane;
	cb.screenWidth = static_cast<float>(Application::GetWidth());
	cb.screenHeight = static_cast<float>(Application::GetHeight());
	cb.interiorStrength = params.interiorStrength;
	cb.padding = 0.0f;
	ctx->UpdateSubresource(g_scanBuffer.Get(), 0, nullptr, &cb, 0, 0);
	ctx->PSSetConstantBuffers(7, 1, g_scanBuffer.GetAddressOf());

	Renderer::BindDepthSRV(1);
	g_shader.SetGPU();
	g_renderer.Draw();
	Renderer::UnbindSRV(1);

	Renderer::BindMainTargets(true);
	Renderer::SetDepthEnable(true);
	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::DisableCulling(true);
}
