#pragma once

/**
 * @file Renderer.h
 * @brief DirectX?????_?????O??g?p????e??\?????Renderer?N???X???
 */

#include "CommonTypes.h"
#include "NonCopyable.h"
#include <d3d11.h>
#include <io.h>
#include <string>
#include <vector>
#include <wrl/client.h>

 // ?????N??????O?????C?u????
#pragma comment(lib,"directxtk.lib")
#pragma comment(lib,"d3d11.lib")

/**
 * @struct WEIGHT
 * @brief ?{?[????e????????????\????
 * @date 20231225 ???
 */
struct WEIGHT {
    std::string bonename;   ///< ?{?[????
    std::string meshname;   ///< ???b?V????
    float weight;           ///< ?E?F?C?g?l
    int vertexindex;        ///< ???_?C???f?b?N?X
};

/**
 * @struct BONE
 * @brief ?{?[???\????iDX?????j
 * @date 20231231 ?C???iDX???j
 */
struct BONE
{
    std::string bonename;          ///< ?{?[????
    std::string meshname;          ///< ???b?V????
    std::string armaturename;      ///< ?A?[?}?`???A??
    Matrix4x4 Matrix{};            ///< ?e?q??W???l???????s??
    Matrix4x4 AnimationMatrix{};   ///< ???????`?????l???????s??
    Matrix4x4 OffsetMatrix{};      ///< ?{?[???I?t?Z?b?g?s??
    int idx=0;                     ///< ?z???C???f?b?N?X
    std::vector<WEIGHT> weights;   ///< ????{?[?????e????^?????_??E?F?C?g?l????X?g
};

/**
 * @struct VERTEX_3D
 * @brief ?R???????_?f?[?^???i?[????\????
 */
struct VERTEX_3D
{
    Vector3 Position;            ///< ???_????W
    Vector3 Normal;              ///< ?@???x?N?g??
    Color Diffuse;               ///< ?g?U????F
    Vector2 TexCoord;            ///< ?e?N?X?`?????W
    int BoneIndex[4];            ///< ?{?[???C???f?b?N?X?i???4??j 20231225
    float BoneWeight[4];         ///< ?e?{?[????E?F?C?g?l 20231225
    std::string BoneName[4];     ///< ?e?{?[??????O 20231226
    int bonecnt = 0;             ///< ?e????^????{?[???? 20231226
};

/**
 * @struct MATERIAL
 * @brief ?}?e???A????????????\????
 */
struct MATERIAL
{
    Color Ambient;         ///< ?A???r?G???g?F
    Color Diffuse;         ///< ?g?U????F
    Color Specular;        ///< ???????F
    Color Emission;        ///< ????????F
    float Shiness=0.0f;    ///< ????x
    BOOL TextureEnable=FALSE;    ///< ?e?N?X?`???g?p?t???O
    float Dummy[2]{};      ///< ?\?????
};

/**
 * @struct LIGHT
 * @brief ???s???????????????\????
 */
struct LIGHT
{
    BOOL Enable;           ///< ???C?g??L??/?????t???O
    BOOL Dummy[3];         ///< ?p?f?B???O?p?i?_?~?[?j
    Vector4 Direction;     ///< ???????
    Color Diffuse;         ///< ?g?U????F
    Color Ambient;         ///< ???????F
};

struct ROOM_LAMPS
{
    float posIntensity[2][4];
    float colorRange[2][4];
    float shojiShadow;
    float mood;             // the hall's light, see Mood in hallLight.hlsli
    float moonPool[2];      // x, z of the moonlight on the floor
    float figure[2][4];     // x, z, radius and strength of the dark touch under a figure
    float eye[4];           // camera position, for the shine on the floor
};

// The light a guard carries. "reach" holds how far it gets along rays from one side
// of the beam to the other, so walls and screens cut it exactly where they cut his sight.
constexpr int kLanternRays = 64;
struct LANTERN
{
    float eye[4];       // x, sight limit, z, yaw
    float pos[4];       // x, y, z, intensity (0 = no lantern)
    float color[4];     // r, g, b, range
    float shape[4];     // half angle, glow radius, limit line strength, unused
    float reach[kLanternRays];
};

// Shadow maps of the lights inside the hall: one slice per lamp, and one for the lantern.
constexpr int kLocalShadows = 3;
constexpr int kLanternShadow = 2;
struct LOCAL_SHADOWS
{
    Matrix4x4 viewProj[kLocalShadows];
    float depth[kLocalShadows][4];  // projection depth scale, depth offset, 1 = in use, map size per unit at distance 1
};

/**
 * @struct SUBSET
 * @brief ???b?V????T?u?Z?b?g?i?}?e???A?????j??????????\????
 */
struct SUBSET {
    std::string MtrlName;      ///< ?}?e???A????
    unsigned int IndexNum = 0; ///< ?C???f?b?N?X??
    unsigned int VertexNum = 0;///< ???_??
    unsigned int IndexBase = 0;///< ?J?n?C???f?b?N?X
    unsigned int VertexBase = 0;///< ???_?x?[?X
    unsigned int MaterialIdx = 0;///< ?}?e???A???C???f?b?N?X
};

/**
 * @enum EBlendState
 * @brief ?u?????h?X?e?[?g????
 */
enum EBlendState {
    BS_NONE = 0,      ///< ??????????????
    BS_ALPHABLEND,    ///< ??????????
    BS_ADDITIVE,      ///< ???Z????
    BS_SUBTRACTION,   ///< ???Z????
    MAX_BLENDSTATE    ///< ?u?????h?X?e?[?g????l
};

/**
 * @struct CBBoneCombMatrix
 * @brief ?{?[???R???r?l?[?V?????s?????????\????
 * @date 20240713
 */
constexpr int MAX_BONE = 400;
struct CBBoneCombMatrix {
    DirectX::XMFLOAT4X4 BoneCombMtx[MAX_BONE];  ///< ?{?[???R???r?l?[?V?????s???z??
};

/**
 * @class Renderer
 * @brief DirectX?????_?????O????????????????_???N???X
 *
 * ????N???X??ADirect3D?f?o?C?X?A?R???e?L?X?g?A?X???b?v?`?F?[??????????A
 * ?????_?????O????????????A?J?n?A?I??????@?\????????B
 */
class Renderer : NonCopyable
{
private:
    static D3D_FEATURE_LEVEL m_FeatureLevel;

    static ComPtr<ID3D11Device> m_Device;
    static ComPtr<ID3D11DeviceContext> m_DeviceContext;
    static ComPtr<IDXGISwapChain> m_SwapChain;
    static ComPtr<ID3D11RenderTargetView> m_RenderTargetView;
    static ComPtr<ID3D11DepthStencilView> m_DepthStencilView;
    static ComPtr<ID3D11ShaderResourceView> m_DepthSRV;
    static ComPtr<ID3D11SamplerState> m_DepthSampler;

    static ComPtr<ID3D11Buffer> m_WorldBuffer;
    static ComPtr<ID3D11Buffer> m_ViewBuffer;
    static ComPtr<ID3D11Buffer> m_ProjectionBuffer;
    static ComPtr<ID3D11Buffer> m_MaterialBuffer;
    static ComPtr<ID3D11Buffer> m_LightBuffer;
    static ComPtr<ID3D11Buffer> m_RoomLampBuffer;
    static ROOM_LAMPS m_RoomLamps;
    static ComPtr<ID3D11Buffer> m_LanternBuffer;
    static ComPtr<ID3D11Buffer> m_LocalShadowBuffer;
    static LOCAL_SHADOWS m_LocalShadows;
    static ComPtr<ID3D11Texture2D> m_LocalShadowTex;
    static ComPtr<ID3D11DepthStencilView> m_LocalShadowDSV[kLocalShadows];
    static ComPtr<ID3D11ShaderResourceView> m_LocalShadowSRV;
    static ComPtr<ID3D11SamplerState> m_LocalShadowSampler;
    static ComPtr<ID3D11Buffer> m_LightViewProjBuffer;
    static ComPtr<ID3D11Texture2D> m_WindowLightTex;
    static ComPtr<ID3D11RenderTargetView> m_WindowLightRTV;
    static ComPtr<ID3D11ShaderResourceView> m_WindowLightSRV;
    static ComPtr<ID3D11Texture2D> m_WindowLightDepth;
    static ComPtr<ID3D11DepthStencilView> m_WindowLightDSV;
    static ComPtr<ID3D11SamplerState> m_WindowLightSampler;

    static ComPtr<ID3D11DepthStencilState> m_DepthStateEnable;
    static ComPtr<ID3D11DepthStencilState> m_DepthStateDisable;
    static ComPtr<ID3D11DepthStencilState> m_DepthStateReadOnly;

    static ComPtr<ID3D11BlendState> m_BlendState[MAX_BLENDSTATE];
    static ComPtr<ID3D11BlendState> m_BlendStateATC;

    static LIGHT m_Light;
    static float m_clearColor[4];
public:
    static void Init();
    static void Dispose();
    static void Begin();
    static void End();
    static void SetClearColor(float r, float g, float b, float a = 1.0f);
    static void SetVSync(bool enable);
    static bool GetVSync();

    static void SetDepthEnable(bool Enable);
    static void SetDepthWriteEnable(bool Enable);
    static void SetDepthAllwaysWrite();
    static void BindMainTargets(bool depth);
    static ID3D11ShaderResourceView* GetDepthSRV() { return m_DepthSRV.Get(); }
    static ID3D11SamplerState* GetDepthSampler() { return m_DepthSampler.Get(); }
    static void BindDepthSRV(UINT slot);
    static void UnbindSRV(UINT slot);
    static void SetATCEnable(bool Enable);
    static void SetWorldViewProjection2D();
    static void SetWorldMatrix(Matrix4x4* WorldMatrix);
    static void SetViewMatrix(Matrix4x4* ViewMatrix);
    static void SetProjectionMatrix(Matrix4x4* ProjectionMatrix);
    static void SetMaterial(MATERIAL Material);
    static void SetLight(LIGHT Light);
    static void SetRoomLamps(const ROOM_LAMPS& lamps);
    static void SetShojiShadow(float enabled);
    static void SetMood(float mood);
    static float GetMood() { return m_RoomLamps.mood; }
    static void SetLantern(const LANTERN& lantern);
    // Draw everything that blocks this light after Begin, then call End once for all of them.
    static void BeginLocalShadow(int index, const Vector3& eye, const Vector3& dir, float fov, float farZ);
    static void EndLocalShadows();
    static void BeginWindowLightPass(const Matrix4x4& view, const Matrix4x4& proj);
    static void EndWindowLightPass();
    static ID3D11Device* GetDevice(void) { return m_Device.Get(); }
    static ID3D11DeviceContext* GetDeviceContext(void) { return m_DeviceContext.Get(); }
    static ID3D11RenderTargetView* GetRenderTargetView() { return m_RenderTargetView.Get(); }
    static ID3D11DepthStencilView* GetDepthStencilView() { return m_DepthStencilView.Get(); }
    static void SetBlendState(int nBlendState);
    static IDXGISwapChain* GetSwapChain() { return m_SwapChain.Get(); }
    static void ClearDepthBuffer() {
        m_DeviceContext->ClearDepthStencilView(m_DepthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    }
    static void DisableCulling(bool cullflag = false);
    static void SetFillMode(D3D11_FILL_MODE FillMode);

    static LIGHT GetLight();
};