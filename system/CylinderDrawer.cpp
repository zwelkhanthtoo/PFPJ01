#include	<iostream>

#include	"CommonTypes.h"
#include	"CMeshRenderer.h"
#include	"CMaterial.h"
#include	"CSphereMesh.h"
#include	"CCylinderMesh.h"
#include	"CShader.h"
#include	"CTexture.h"
#include	"transform.h"


static CCylinderMesh g_mesh;
static CMeshRenderer g_renderer;
static CMaterial g_material;
static CShader g_shader;
static CTexture* g_surface = nullptr;
static float g_repeat = 1.0f;

void CylinderDrawerBindSurface(CTexture* texture, float repeat)
{
	g_surface = texture;
	g_repeat = repeat;
}

void CylinderDrawerDraw(float radius, float hieght, Color col, float posx, float posy, float posz, bool bindInternalShader);

void CylinderDrawerInit()
{
	g_mesh.Init(50,			// 分割数
		1,					// 半径
		1,					// 高さ
		Color(1,1,1,1));

	g_renderer.Init(g_mesh);

	MATERIAL mtrl;
	// マテリアル生成
	mtrl.Ambient = Color(0, 0, 0, 0);
	mtrl.Diffuse = Color(1, 1, 0, 1);
	mtrl.Emission = Color(0, 0, 0, 0);
	mtrl.Specular = Color(0, 0, 0, 0);
	mtrl.Shiness = 0;
	mtrl.TextureEnable = FALSE;

	g_material.Create(mtrl);

	// シェーダーの初期化
	g_shader.Create(
		"shader/vertexLightingVS.hlsl",				// 頂点シェーダー
		"shader/vertexLightingPS.hlsl");			// ピクセルシェーダー

}

void CylinderDrawerDraw(float radius, float height,Color col, float posx, float posy, float posz, bool bindInternalShader)
{
	Matrix4x4 mtx = Matrix4x4::CreateScale(radius,height,radius);

	mtx._41 = posx;
	mtx._42 = posy;
	mtx._43 = posz;

	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.SetAmbient(col);
	g_material.SetTextureRepeat(g_surface ? TRUE : FALSE, g_repeat);
	g_material.Update();

	g_material.SetGPU();
	if (g_surface) {
		g_surface->SetGPU();
	}
	if (bindInternalShader) {
		g_shader.SetGPU();
	}
	g_renderer.Draw();
}

void CylinderDrawerDraw(SRT rts,Color col)
{
	Matrix4x4 mtx = rts.GetMatrix();

	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.Update();

	g_material.SetGPU();
	g_shader.SetGPU();
	g_renderer.Draw();
}

void CylinderDrawerDraw(Matrix4x4 mtx, Color col)
{
	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.Update();

	g_shader.SetGPU();	

	g_material.SetGPU();
	g_renderer.Draw();
}
