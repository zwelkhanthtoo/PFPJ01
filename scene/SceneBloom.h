#pragma once
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/camera.h"
#include "../system/CShader.h"
#include "../system/CVertexBuffer.h"
#include "../system/CIndexBuffer.h"
#include <wrl/client.h>

class SceneBloom : public IScene
{
public:
	SceneBloom() = default;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

private:
	struct ColorTarget
	{
		Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
		Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv;
		Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
		UINT width = 0;
		UINT height = 0;
	};

	struct BloomCB
	{
		float srcWidth;
		float srcHeight;
		float passIndex;
		float threshold;
		float intensity;
		float pad[3];
	};

	Camera m_camera;
	Vector3 m_lookat{ 0.0f, 1.8f, 0.0f };
	float m_azimuth = 3.14159265f;
	float m_elevation = 0.38f;
	float m_radius = 14.0f;
	float m_timeSec = 0.0f;
	float m_lightRadXZ = 0.0f;
	float m_lightRadY = 0.785398163f;

	CShader m_compositeShader;
	CShader m_luminanceShader;
	CShader m_kawaseShader;
	CShader m_phongSpecularShader;
	CShader m_phongShadingShader;
	CVertexBuffer<VERTEX_3D> m_quadVB;
	CIndexBuffer m_quadIB;
	Microsoft::WRL::ComPtr<ID3D11SamplerState> m_sampler;
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_bloomCB;
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_cameraCB;

	ColorTarget m_sceneRT;
	ColorTarget m_luminanceRT;
	ColorTarget m_kawaseA;
	ColorTarget m_kawaseB;

	static constexpr int kKawasePass = 4;
	float m_threshold = 1.0f;
	float m_intensity = 1.0f;

	void CreateTargets();
	bool CreateColorTarget(ColorTarget& target, UINT width, UINT height);
	void BindSceneTarget();
	void UpdateCamera(float dt);
	void ApplyOrbitCamera();
	void DrawWorld();
	void ApplyBloom();
	void DrawFullscreen(
		CShader& shader,
		ID3D11ShaderResourceView* srv0,
		ID3D11ShaderResourceView* srv1,
		const BloomCB& cb,
		UINT viewportW,
		UINT viewportH);
	void DrawHud();
};

REGISTER_CLASS(SceneBloom)
