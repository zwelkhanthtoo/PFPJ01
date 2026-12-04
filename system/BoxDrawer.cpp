#include    "CommonTypes.h"
#include	<iostream>

#include	"transform.h"
#include	"CMeshRenderer.h"
#include	"CMaterial.h"
#include	"CBoxMesh.h"
#include    "CShader.h"
#include    "CTexture.h"

static CBoxMesh g_mesh;
static CMeshRenderer g_renderer;
static CMaterial g_material;
static CShader g_shader;
static CTexture* g_surface = nullptr;
static float g_repeat = 1.0f;

void BoxDrawerBindSurface(CTexture* texture, float repeat)
{
	g_surface = texture;
	g_repeat = repeat;
}

void BoxDrawerInit()
{
	g_mesh.Init(
		1,					// ??
		1,					// ????
		1,					// ???s
		Color(1,1,1,1));

	g_renderer.Init(g_mesh);

	// ?V?F?[?_?[???????
//	g_shader.Create(
//		"shader/unlitTextureVS.hlsl",				// ???_?V?F?[?_?[
//		"shader/unlitTexturePS.hlsl");			// ?s?N?Z???V?F?[?_?[

	g_shader.Create(
		"shader/vertexLightingVS.hlsl",				// ???_?V?F?[?_?[
		"shader/vertexLightingPS.hlsl");			// ?s?N?Z???V?F?[?_?[

	MATERIAL mtrl;
	// ?}?e???A??????
	mtrl.Ambient = Color(1, 1, 1, 1);
	mtrl.Diffuse = Color(1, 1, 1, 1);
	mtrl.Emission = Color(0, 0, 0, 0);
	mtrl.Specular = Color(0, 0, 0, 0);
	mtrl.Shiness = 0;
	mtrl.TextureEnable = FALSE;
	g_material.Create(mtrl);
}

void BoxDrawerDraw(float width, float height, float depth, 
	Color col, float posx, float posy, float posz, Color emit, bool bindInternalShader)
{
	Matrix4x4 mtx = Matrix4x4::CreateScale(width,height,depth);

	mtx._41 = posx;
	mtx._42 = posy;
	mtx._43 = posz;

	if (bindInternalShader) {
		g_shader.SetGPU();
	}

	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.SetAmbient(col);
	g_material.SetEmission(emit);
	g_material.SetTextureRepeat(g_surface ? TRUE : FALSE, g_repeat);
	g_material.Update();

	g_material.SetGPU();
	if (g_surface) {
		g_surface->SetGPU();
	}
	g_renderer.Draw();
}

void BoxDrawerDraw(SRT rts,Color col, Color emit)
{
	Matrix4x4 mtx = rts.GetMatrix();

	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.SetAmbient(col);
	g_material.SetEmission(emit);
	g_material.Update();
	g_material.SetGPU();

	g_shader.SetGPU();

	g_renderer.Draw();
}

void BoxDrawerDraw(Matrix4x4 mtx, Color col, Color emit)
{
	Renderer::SetWorldMatrix(&mtx);
	g_material.SetDiffuse(col);
	g_material.SetAmbient(col);
	g_material.SetEmission(emit);
	g_material.Update();
	g_material.SetGPU();

	g_shader.SetGPU();

	g_renderer.Draw();
}
