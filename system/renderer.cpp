/**
 * @file Renderer.cpp
 * @brief DirectX ??p?????????_?????O?????????????? Renderer ?N???X???`?i???????j?B
 *
 * ????t?@?C?????ADirect3D ?f?o?C?X?A?X???b?v?`?F?[???A?????_?[?^?[?Q?b?g?A???o?b?t?@????
 * ???????????A?`???J?n?E?I???????A?e?????_?????O???i?[?x?A?u?????h?A?}?g???b?N?X???j??????s??????B
 */

#include <stdexcept>
#include "renderer.h"
#include "GameSettings.h"
#include "../Application.h"

//------------------------------------------------------------------------------
// ?X?^?e?B?b?N?????o??????????
//------------------------------------------------------------------------------

D3D_FEATURE_LEVEL       Renderer::m_FeatureLevel = D3D_FEATURE_LEVEL_11_0;

ComPtr<ID3D11Device> Renderer::m_Device;
ComPtr<ID3D11DeviceContext> Renderer::m_DeviceContext;
ComPtr<IDXGISwapChain> Renderer::m_SwapChain;
ComPtr<ID3D11RenderTargetView> Renderer::m_RenderTargetView;
ComPtr<ID3D11DepthStencilView> Renderer::m_DepthStencilView;
ComPtr<ID3D11ShaderResourceView> Renderer::m_DepthSRV;
ComPtr<ID3D11SamplerState> Renderer::m_DepthSampler;

ComPtr<ID3D11Buffer> Renderer::m_WorldBuffer;
ComPtr<ID3D11Buffer> Renderer::m_ViewBuffer;
ComPtr<ID3D11Buffer> Renderer::m_ProjectionBuffer;
ComPtr<ID3D11Buffer> Renderer::m_MaterialBuffer;
ComPtr<ID3D11Buffer> Renderer::m_LightBuffer;
ComPtr<ID3D11Buffer> Renderer::m_RoomLampBuffer;
ROOM_LAMPS Renderer::m_RoomLamps{};
ComPtr<ID3D11Buffer> Renderer::m_LanternBuffer;
ComPtr<ID3D11Buffer> Renderer::m_LocalShadowBuffer;
LOCAL_SHADOWS Renderer::m_LocalShadows{};
ComPtr<ID3D11Texture2D> Renderer::m_LocalShadowTex;
ComPtr<ID3D11DepthStencilView> Renderer::m_LocalShadowDSV[kLocalShadows];
ComPtr<ID3D11ShaderResourceView> Renderer::m_LocalShadowSRV;
ComPtr<ID3D11SamplerState> Renderer::m_LocalShadowSampler;
ComPtr<ID3D11Buffer> Renderer::m_LightViewProjBuffer;
ComPtr<ID3D11Texture2D> Renderer::m_WindowLightTex;
ComPtr<ID3D11RenderTargetView> Renderer::m_WindowLightRTV;
ComPtr<ID3D11ShaderResourceView> Renderer::m_WindowLightSRV;
ComPtr<ID3D11Texture2D> Renderer::m_WindowLightDepth;
ComPtr<ID3D11DepthStencilView> Renderer::m_WindowLightDSV;
ComPtr<ID3D11SamplerState> Renderer::m_WindowLightSampler;

ComPtr<ID3D11DepthStencilState> Renderer::m_DepthStateEnable;
ComPtr<ID3D11DepthStencilState> Renderer::m_DepthStateDisable;
ComPtr<ID3D11DepthStencilState> Renderer::m_DepthStateReadOnly;

ComPtr<ID3D11BlendState> Renderer::m_BlendState[MAX_BLENDSTATE];
ComPtr<ID3D11BlendState> Renderer::m_BlendStateATC;

LIGHT Renderer::m_Light;
float Renderer::m_clearColor[4] = { 0.04f, 0.05f, 0.10f, 1.0f };

//------------------------------------------------------------------------------
// Renderer ?N???X??e????????
//------------------------------------------------------------------------------

/**
 * @brief Renderer ??????????????s??????B
 *
 * Direct3D ?f?o?C?X??X???b?v?`?F?[??????A?????_?[?^?[?Q?b?g?r???[?A?f?v?X?X?e???V???r???[?A
 * ?r???[?|?[?g?A???X?^???C?U?A?u?????h?X?e?[?g?A?[?x?X?e???V???X?e?[?g?A?T???v???[?X?e?[?g?A
 * ???o?b?t?@??????A???????C?g????}?e???A????????????{??????B
 */
void Renderer::Init()
{
    HRESULT hr = S_OK;

    DXGI_SWAP_CHAIN_DESC swapChainDesc{};
    swapChainDesc.BufferCount = 1;
    swapChainDesc.BufferDesc.Width = Application::GetWidth();
    swapChainDesc.BufferDesc.Height = Application::GetHeight();
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferDesc.RefreshRate.Numerator = 60;
    swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.OutputWindow = Application::GetWindow();
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;
    swapChainDesc.Windowed = TRUE;

    hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION, &swapChainDesc,
        m_SwapChain.GetAddressOf(),
        m_Device.GetAddressOf(),
        &m_FeatureLevel,
        m_DeviceContext.GetAddressOf());

    ComPtr<ID3D11Texture2D> renderTarget;
    hr = m_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(renderTarget.GetAddressOf()));
    if (SUCCEEDED(hr) && renderTarget) {
        m_Device->CreateRenderTargetView(renderTarget.Get(), nullptr, m_RenderTargetView.GetAddressOf());
    }
    else {
        throw std::runtime_error("Failed to retrieve render target buffer.");
    }

    ComPtr<ID3D11Texture2D> depthStencil;
    D3D11_TEXTURE2D_DESC textureDesc{};
    textureDesc.Width = swapChainDesc.BufferDesc.Width;
    textureDesc.Height = swapChainDesc.BufferDesc.Height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
//  textureDesc.Format = DXGI_FORMAT_D16_UNORM;
    textureDesc.Format = DXGI_FORMAT_R32_TYPELESS;
    textureDesc.SampleDesc = swapChainDesc.SampleDesc;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    hr = m_Device->CreateTexture2D(&textureDesc, nullptr, depthStencil.GetAddressOf());
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create depthStencil.");
    }

    D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
    depthStencilViewDesc.Format = DXGI_FORMAT_D32_FLOAT;
    depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    hr = m_Device->CreateDepthStencilView(depthStencil.Get(), &depthStencilViewDesc, m_DepthStencilView.GetAddressOf());
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create depthStencilView.");
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC depthSrvDesc{};
    depthSrvDesc.Format = DXGI_FORMAT_R32_FLOAT;
    depthSrvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    depthSrvDesc.Texture2D.MipLevels = 1;
    hr = m_Device->CreateShaderResourceView(depthStencil.Get(), &depthSrvDesc, m_DepthSRV.GetAddressOf());
    if (FAILED(hr)) {
        throw std::runtime_error("Failed to create depth SRV.");
    }

    m_DeviceContext->OMSetRenderTargets(1, m_RenderTargetView.GetAddressOf(), m_DepthStencilView.Get());

    D3D11_VIEWPORT viewport;
    viewport.Width = static_cast<FLOAT>(Application::GetWidth());
    viewport.Height = static_cast<FLOAT>(Application::GetHeight());
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    m_DeviceContext->RSSetViewports(1, &viewport);


    // --- ???X?^???C?U?X?e?[?g??? ---
    D3D11_RASTERIZER_DESC rasterizerDesc{};
    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = D3D11_CULL_BACK;
    rasterizerDesc.DepthClipEnable = TRUE;

    ComPtr<ID3D11RasterizerState> rs;
    m_Device->CreateRasterizerState(&rasterizerDesc, rs.GetAddressOf());
    m_DeviceContext->RSSetState(rs.Get());

    // --- ?u?????h?X?e?[?g????? ---
    D3D11_BLEND_DESC BlendDesc{};
    BlendDesc.AlphaToCoverageEnable = FALSE;
    BlendDesc.IndependentBlendEnable = TRUE;
    BlendDesc.RenderTarget[0].BlendEnable = FALSE;
    BlendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    BlendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    BlendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    BlendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    BlendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    BlendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    BlendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    m_Device->CreateBlendState(&BlendDesc, m_BlendState[0].GetAddressOf());
    BlendDesc.RenderTarget[0].BlendEnable = TRUE;
    m_Device->CreateBlendState(&BlendDesc, m_BlendState[1].GetAddressOf());
    m_Device->CreateBlendState(&BlendDesc, m_BlendStateATC.GetAddressOf());

    BlendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    m_Device->CreateBlendState(&BlendDesc, m_BlendState[2].GetAddressOf());

    BlendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_REV_SUBTRACT;
    m_Device->CreateBlendState(&BlendDesc, m_BlendState[3].GetAddressOf());

    SetBlendState(BS_ALPHABLEND);

    // --- ?[?x?X?e???V???X?e?[?g???? ---
    D3D11_DEPTH_STENCIL_DESC depthStencilDesc{};
    depthStencilDesc.DepthEnable = TRUE;
    depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    depthStencilDesc.StencilEnable = FALSE;

    m_Device->CreateDepthStencilState(&depthStencilDesc, m_DepthStateEnable.GetAddressOf());

    depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    m_Device->CreateDepthStencilState(&depthStencilDesc, m_DepthStateReadOnly.GetAddressOf());

    depthStencilDesc.DepthEnable = FALSE;
    m_Device->CreateDepthStencilState(&depthStencilDesc, m_DepthStateDisable.GetAddressOf());

    m_DeviceContext->OMSetDepthStencilState(m_DepthStateEnable.Get(), 0);

    // --- ?T???v???[?X?e?[?g??? ---
    D3D11_SAMPLER_DESC samplerDesc{};
    samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
//    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
//    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
//    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MaxAnisotropy = 4;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    ComPtr<ID3D11SamplerState> samplerState;
    m_Device->CreateSamplerState(&samplerDesc, samplerState.GetAddressOf());
    m_DeviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

    D3D11_SAMPLER_DESC depthSamplerDesc{};
    depthSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    depthSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    depthSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    depthSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    depthSamplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
    m_Device->CreateSamplerState(&depthSamplerDesc, m_DepthSampler.GetAddressOf());

    // --- ???o?b?t?@???? ---
    D3D11_BUFFER_DESC bufferDesc{};
    bufferDesc.ByteWidth = sizeof(Matrix4x4);
    bufferDesc.Usage = D3D11_USAGE_DEFAULT;
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bufferDesc.CPUAccessFlags = 0;
    bufferDesc.MiscFlags = 0;
    bufferDesc.StructureByteStride = sizeof(float);

    m_Device->CreateBuffer(&bufferDesc, nullptr, m_WorldBuffer.GetAddressOf());
    m_DeviceContext->VSSetConstantBuffers(0, 1, m_WorldBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(0, 1, m_WorldBuffer.GetAddressOf());

    m_Device->CreateBuffer(&bufferDesc, nullptr, m_ViewBuffer.GetAddressOf());
    m_DeviceContext->VSSetConstantBuffers(1, 1, m_ViewBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(1, 1, m_ViewBuffer.GetAddressOf());

    m_Device->CreateBuffer(&bufferDesc, nullptr, m_ProjectionBuffer.GetAddressOf());
    m_DeviceContext->VSSetConstantBuffers(2, 1, m_ProjectionBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(2, 1, m_ProjectionBuffer.GetAddressOf());

    bufferDesc.ByteWidth = sizeof(MATERIAL);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_MaterialBuffer.GetAddressOf());

    bufferDesc.ByteWidth = sizeof(LIGHT);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_LightBuffer.GetAddressOf());

    // --- ???C?g?????? ---
    LIGHT light{};
    light.Enable = true;
    light.Direction = Vector4(0.5f, -1.0f, 0.8f, 0.0f);
    light.Direction.Normalize();
    light.Ambient = Color(0.2f, 0.2f, 0.2f, 1.0f);
    light.Diffuse = Color(1.5f, 1.5f, 1.5f, 1.0f);
    SetLight(light);

    // --- ?}?e???A???????? ---
    MATERIAL material{};
    material.Diffuse = Color(1.0f, 1.0f, 1.0f, 1.0f);
    material.Ambient = Color(1.0f, 1.0f, 1.0f, 1.0f);
    SetMaterial(material);

    m_DeviceContext->VSSetConstantBuffers(3, 1, m_MaterialBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(3, 1, m_MaterialBuffer.GetAddressOf());
    
    m_DeviceContext->VSSetConstantBuffers(4, 1, m_LightBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(4, 1, m_LightBuffer.GetAddressOf());

    bufferDesc.ByteWidth = sizeof(ROOM_LAMPS);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_RoomLampBuffer.GetAddressOf());
    m_RoomLamps = {};
    m_DeviceContext->UpdateSubresource(m_RoomLampBuffer.Get(), 0, nullptr, &m_RoomLamps, 0, 0);
    m_DeviceContext->VSSetConstantBuffers(8, 1, m_RoomLampBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(8, 1, m_RoomLampBuffer.GetAddressOf());

    bufferDesc.ByteWidth = sizeof(LANTERN);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_LanternBuffer.GetAddressOf());
    SetLantern(LANTERN{});

    bufferDesc.ByteWidth = sizeof(LOCAL_SHADOWS);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_LocalShadowBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(11, 1, m_LocalShadowBuffer.GetAddressOf());

    D3D11_TEXTURE2D_DESC shadowDesc{};
    shadowDesc.Width = 1024;
    shadowDesc.Height = 1024;
    shadowDesc.MipLevels = 1;
    shadowDesc.ArraySize = kLocalShadows;
    shadowDesc.Format = DXGI_FORMAT_R32_TYPELESS;
    shadowDesc.SampleDesc.Count = 1;
    shadowDesc.Usage = D3D11_USAGE_DEFAULT;
    shadowDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    m_Device->CreateTexture2D(&shadowDesc, nullptr, m_LocalShadowTex.GetAddressOf());
    for (int i = 0; i < kLocalShadows; ++i) {
        D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
        dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
        dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.FirstArraySlice = i;
        dsvDesc.Texture2DArray.ArraySize = 1;
        m_Device->CreateDepthStencilView(m_LocalShadowTex.Get(), &dsvDesc, m_LocalShadowDSV[i].GetAddressOf());
    }
    D3D11_SHADER_RESOURCE_VIEW_DESC shadowSrvDesc{};
    shadowSrvDesc.Format = DXGI_FORMAT_R32_FLOAT;
    shadowSrvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    shadowSrvDesc.Texture2DArray.MipLevels = 1;
    shadowSrvDesc.Texture2DArray.ArraySize = kLocalShadows;
    m_Device->CreateShaderResourceView(m_LocalShadowTex.Get(), &shadowSrvDesc, m_LocalShadowSRV.GetAddressOf());

    D3D11_SAMPLER_DESC shadowSamp{};
    shadowSamp.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    shadowSamp.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSamp.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSamp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    shadowSamp.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
    shadowSamp.MaxLOD = D3D11_FLOAT32_MAX;
    m_Device->CreateSamplerState(&shadowSamp, m_LocalShadowSampler.GetAddressOf());
    m_LocalShadows = {};
    EndLocalShadows();

    bufferDesc.ByteWidth = sizeof(Matrix4x4);
    m_Device->CreateBuffer(&bufferDesc, nullptr, m_LightViewProjBuffer.GetAddressOf());
    Matrix4x4 lightVP = Matrix4x4::Identity;
    m_DeviceContext->UpdateSubresource(m_LightViewProjBuffer.Get(), 0, nullptr, &lightVP, 0, 0);
    m_DeviceContext->VSSetConstantBuffers(9, 1, m_LightViewProjBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(9, 1, m_LightViewProjBuffer.GetAddressOf());

    D3D11_TEXTURE2D_DESC windowDesc{};
    windowDesc.Width = 1024;
    windowDesc.Height = 1024;
    windowDesc.MipLevels = 1;
    windowDesc.ArraySize = 1;
    windowDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    windowDesc.SampleDesc.Count = 1;
    windowDesc.Usage = D3D11_USAGE_DEFAULT;
    windowDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    m_Device->CreateTexture2D(&windowDesc, nullptr, m_WindowLightTex.GetAddressOf());
    m_Device->CreateRenderTargetView(m_WindowLightTex.Get(), nullptr, m_WindowLightRTV.GetAddressOf());
    m_Device->CreateShaderResourceView(m_WindowLightTex.Get(), nullptr, m_WindowLightSRV.GetAddressOf());

    windowDesc.Format = DXGI_FORMAT_D32_FLOAT;
    windowDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    m_Device->CreateTexture2D(&windowDesc, nullptr, m_WindowLightDepth.GetAddressOf());
    m_Device->CreateDepthStencilView(m_WindowLightDepth.Get(), nullptr, m_WindowLightDSV.GetAddressOf());

    D3D11_SAMPLER_DESC windowSamp{};
    windowSamp.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    windowSamp.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    windowSamp.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    windowSamp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    windowSamp.MaxLOD = D3D11_FLOAT32_MAX;
    m_Device->CreateSamplerState(&windowSamp, m_WindowLightSampler.GetAddressOf());

}

/**
 * @brief ?g?p??????????\?[?X??S??????????B
 *
 * @details
 * Direct3D????\?[?X??????I???????????????????[?N????????????A
 * ComPtr::Reset()????S????\?[?X???J???????????B
 */
void Renderer::Dispose()
{
    for (auto& bs : m_BlendState) {
        bs.Reset();
    }
    m_BlendStateATC.Reset();
    m_DepthStateEnable.Reset();
    m_DepthStateDisable.Reset();
    m_DepthStateReadOnly.Reset();
    m_DepthSampler.Reset();
    m_DepthSRV.Reset();
    m_DepthStencilView.Reset();
    m_WorldBuffer.Reset();
    m_ViewBuffer.Reset();
    m_ProjectionBuffer.Reset();
    m_LightBuffer.Reset();
    m_RoomLampBuffer.Reset();
    m_LanternBuffer.Reset();
    m_LocalShadowBuffer.Reset();
    m_LocalShadowSampler.Reset();
    m_LocalShadowSRV.Reset();
    for (auto& dsv : m_LocalShadowDSV) {
        dsv.Reset();
    }
    m_LocalShadowTex.Reset();
    m_LightViewProjBuffer.Reset();
    m_WindowLightSampler.Reset();
    m_WindowLightDSV.Reset();
    m_WindowLightDepth.Reset();
    m_WindowLightSRV.Reset();
    m_WindowLightRTV.Reset();
    m_WindowLightTex.Reset();
    m_MaterialBuffer.Reset();
    m_RenderTargetView.Reset();
    m_SwapChain.Reset();
    m_DeviceContext.Reset();
    m_Device.Reset();
}

/**
 * @brief 1?t???[????`????J?n??????B
 *
 * @details
 * - ?????w??F?i??F?j??N???A
 * - ?[?x?o?b?t?@????????
 *
 * ???t???[???K????o????A?O??t???[????c????????????B
 */
void Renderer::SetClearColor(float r, float g, float b, float a)
{
    m_clearColor[0] = r;
    m_clearColor[1] = g;
    m_clearColor[2] = b;
    m_clearColor[3] = a;
}

void Renderer::Begin()
{
    m_RoomLamps = {};
    if (m_RoomLampBuffer) {
        m_DeviceContext->UpdateSubresource(m_RoomLampBuffer.Get(), 0, nullptr, &m_RoomLamps, 0, 0);
    }
    SetLantern(LANTERN{});
    m_LocalShadows = {};
    EndLocalShadows();
    BindMainTargets(true);
    m_DeviceContext->ClearRenderTargetView(m_RenderTargetView.Get(), m_clearColor);
    m_DeviceContext->ClearDepthStencilView(m_DepthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

/**
 * @brief ?`????I??????A????\????????B
 *
 * @details
 * Present??o?b?N?o?b?t?@??t?????g?o?b?t?@???????????B
 */
void Renderer::End()
{
    m_SwapChain->Present(GameSettings::Get().vsync ? 1 : 0, 0);
}

void Renderer::SetVSync(bool enable)
{
    GameSettings::Get().vsync = enable;
}

bool Renderer::GetVSync()
{
    return GameSettings::Get().vsync;
}

/**
 * @brief ?[?x?e?X?g?iZ?o?b?t?@?j??L??/??????????????B
 * @param Enable true???L???Afalse??p??
 * @details
 * ?[?x?e?X?g??A????????????????O?????????`???????@?\????B
 */
void Renderer::SetDepthEnable(bool Enable)
{
    m_DeviceContext->OMSetDepthStencilState(
        Enable ? m_DepthStateEnable.Get() : m_DepthStateDisable.Get(), 0);
}

void Renderer::SetDepthWriteEnable(bool Enable)
{
    m_DeviceContext->OMSetDepthStencilState(
        Enable ? m_DepthStateEnable.Get() : m_DepthStateReadOnly.Get(), 0);
}

void Renderer::BindMainTargets(bool depth)
{
    m_DeviceContext->OMSetRenderTargets(
        1,
        m_RenderTargetView.GetAddressOf(),
        depth ? m_DepthStencilView.Get() : nullptr);
}

void Renderer::BindDepthSRV(UINT slot)
{
    m_DeviceContext->PSSetShaderResources(slot, 1, m_DepthSRV.GetAddressOf());
    m_DeviceContext->PSSetSamplers(slot, 1, m_DepthSampler.GetAddressOf());
}

void Renderer::UnbindSRV(UINT slot)
{
    ID3D11ShaderResourceView* nullSrv = nullptr;
    m_DeviceContext->PSSetShaderResources(slot, 1, &nullSrv);
}

/**
 * @brief Alpha To Coverage?i???????\???p?j??ON/OFF??????????B
 * @param Enable true???ATC?L???Afalse??p??
 * @details
 * ?}???`?T???v?????O?{?A???t?@?u?????h????x????????s???@?\????B
 */
void Renderer::SetATCEnable(bool Enable)
{
    float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    m_DeviceContext->OMSetBlendState(
        Enable ? m_BlendStateATC.Get() : m_BlendState[0].Get(),
        blendFactor, 0xffffffff);
}

/**
 * @brief 2D?`??p??A?P??????[???h?E?r???[?E?v???W?F?N?V?????s????Z?b?g??????B
 *
 * @details
 * ??????????_?????2D????e?s???????A?e?s??o?b?t?@????????B
 */
void Renderer::SetWorldViewProjection2D()
{
    Matrix4x4 world = Matrix4x4::Identity.Transpose();
    m_DeviceContext->UpdateSubresource(m_WorldBuffer.Get(), 0, nullptr, &world, 0, 0);

    Matrix4x4 view = Matrix4x4::Identity.Transpose();
    m_DeviceContext->UpdateSubresource(m_ViewBuffer.Get(), 0, nullptr, &view, 0, 0);

    Matrix4x4 projection =
        DirectX::XMMatrixOrthographicOffCenterLH(
        0.0f,
        static_cast<float>(Application::GetWidth()),
        static_cast<float>(Application::GetHeight()),
        0.0f,
        0.0f,
        1.0f);
    projection = projection.Transpose();
    m_DeviceContext->UpdateSubresource(m_ProjectionBuffer.Get(), 0, nullptr, &projection, 0, 0);
}

/**
 * @brief ?C?????[???h?s????V?F?[?_?[??Z?b?g??????B
 * @param WorldMatrix ???[???h?s????|?C???^
 */
void Renderer::SetWorldMatrix(Matrix4x4* WorldMatrix)
{
    Matrix4x4 mat = WorldMatrix->Transpose();
    m_DeviceContext->UpdateSubresource(m_WorldBuffer.Get(), 0, nullptr, &mat, 0, 0);
}

/**
 * @brief ?C???r???[?s????V?F?[?_?[??Z?b?g??????B
 * @param ViewMatrix ?r???[?s????|?C???^
 */
void Renderer::SetViewMatrix(Matrix4x4* ViewMatrix)
{
    Matrix4x4 mat = ViewMatrix->Transpose();
    m_DeviceContext->UpdateSubresource(m_ViewBuffer.Get(), 0, nullptr, &mat, 0, 0);
}

/**
 * @brief ?C???v???W?F?N?V?????s????V?F?[?_?[??Z?b?g??????B
 * @param ProjectionMatrix ??e?s????|?C???^
 */
void Renderer::SetProjectionMatrix(Matrix4x4* ProjectionMatrix)
{
    Matrix4x4 mat = ProjectionMatrix->Transpose();
    m_DeviceContext->UpdateSubresource(m_ProjectionBuffer.Get(), 0, nullptr, &mat, 0, 0);
}

/**
 * @brief ?}?e???A???i?\?????j?????Z?b?g??????B
 * @param Material ?}?e???A?????
 */
void Renderer::SetMaterial(MATERIAL Material)
{
    m_DeviceContext->UpdateSubresource(m_MaterialBuffer.Get(), 0, nullptr, &Material, 0, 0);
}

/**
 * @brief ???C?g?i?????j?????Z?b?g??????B
 * @param Light ???C?g???
 */
void Renderer::SetLight(LIGHT Light)
{
    m_DeviceContext->UpdateSubresource(m_LightBuffer.Get(), 0, nullptr, &Light, 0, 0);
    m_DeviceContext->VSSetConstantBuffers(4, 1, m_LightBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(4, 1, m_LightBuffer.GetAddressOf());
    m_Light = Light;
}

void Renderer::SetRoomLamps(const ROOM_LAMPS& lamps)
{
    float shadow = m_RoomLamps.shojiShadow;
    m_RoomLamps = lamps;
    m_RoomLamps.shojiShadow = shadow;
    if (!m_RoomLampBuffer) {
        return;
    }
    m_DeviceContext->UpdateSubresource(m_RoomLampBuffer.Get(), 0, nullptr, &m_RoomLamps, 0, 0);
    m_DeviceContext->VSSetConstantBuffers(8, 1, m_RoomLampBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(8, 1, m_RoomLampBuffer.GetAddressOf());
}

void Renderer::SetLantern(const LANTERN& lantern)
{
    if (!m_LanternBuffer) {
        return;
    }
    m_DeviceContext->UpdateSubresource(m_LanternBuffer.Get(), 0, nullptr, &lantern, 0, 0);
    m_DeviceContext->PSSetConstantBuffers(10, 1, m_LanternBuffer.GetAddressOf());
}

void Renderer::BeginLocalShadow(int index, const Vector3& eye, const Vector3& dir, float fov, float farZ)
{
    const float nearZ = 0.12f;
    ID3D11ShaderResourceView* nullSrv = nullptr;
    m_DeviceContext->PSSetShaderResources(2, 1, &nullSrv);

    Vector3 up = fabsf(dir.y) > 0.95f ? Vector3(0.0f, 0.0f, 1.0f) : Vector3(0.0f, 1.0f, 0.0f);
    Matrix4x4 view = DirectX::XMMatrixLookAtLH(eye, eye + dir, up);
    Matrix4x4 proj = DirectX::XMMatrixPerspectiveFovLH(fov, 1.0f, nearZ, farZ);
    SetViewMatrix(&view);
    SetProjectionMatrix(&proj);
    m_LocalShadows.viewProj[index] = proj.Transpose() * view.Transpose();
    m_LocalShadows.depth[index][0] = farZ / (farZ - nearZ);
    m_LocalShadows.depth[index][1] = -nearZ * farZ / (farZ - nearZ);
    m_LocalShadows.depth[index][2] = 1.0f;
    m_LocalShadows.depth[index][3] = 0.5f / tanf(fov * 0.5f);

    m_DeviceContext->OMSetRenderTargets(0, nullptr, m_LocalShadowDSV[index].Get());
    m_DeviceContext->ClearDepthStencilView(m_LocalShadowDSV[index].Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    D3D11_VIEWPORT viewport{};
    viewport.Width = 1024.0f;
    viewport.Height = 1024.0f;
    viewport.MaxDepth = 1.0f;
    m_DeviceContext->RSSetViewports(1, &viewport);
    SetBlendState(BS_NONE);
    SetDepthEnable(true);
    DisableCulling(false);
}

void Renderer::EndLocalShadows()
{
    if (!m_LocalShadowBuffer) {
        return;
    }
    BindMainTargets(true);
    D3D11_VIEWPORT viewport{};
    viewport.Width = static_cast<FLOAT>(Application::GetWidth());
    viewport.Height = static_cast<FLOAT>(Application::GetHeight());
    viewport.MaxDepth = 1.0f;
    m_DeviceContext->RSSetViewports(1, &viewport);
    SetBlendState(BS_ALPHABLEND);
    SetDepthEnable(true);
    DisableCulling(true);
    m_DeviceContext->UpdateSubresource(m_LocalShadowBuffer.Get(), 0, nullptr, &m_LocalShadows, 0, 0);
    m_DeviceContext->PSSetConstantBuffers(11, 1, m_LocalShadowBuffer.GetAddressOf());
    m_DeviceContext->PSSetShaderResources(2, 1, m_LocalShadowSRV.GetAddressOf());
    m_DeviceContext->PSSetSamplers(2, 1, m_LocalShadowSampler.GetAddressOf());
}

void Renderer::SetShojiShadow(float enabled)
{
    m_RoomLamps.shojiShadow = enabled;
    if (!m_RoomLampBuffer) {
        return;
    }
    m_DeviceContext->UpdateSubresource(m_RoomLampBuffer.Get(), 0, nullptr, &m_RoomLamps, 0, 0);
}

void Renderer::SetMood(float mood)
{
    m_RoomLamps.mood = mood;
    if (!m_RoomLampBuffer) {
        return;
    }
    m_DeviceContext->UpdateSubresource(m_RoomLampBuffer.Get(), 0, nullptr, &m_RoomLamps, 0, 0);
}

void Renderer::BeginWindowLightPass(const Matrix4x4& view, const Matrix4x4& proj)
{
    ID3D11ShaderResourceView* nullSrv = nullptr;
    m_DeviceContext->PSSetShaderResources(1, 1, &nullSrv);

    Matrix4x4 lightVP = proj.Transpose() * view.Transpose();
    m_DeviceContext->UpdateSubresource(m_LightViewProjBuffer.Get(), 0, nullptr, &lightVP, 0, 0);
    m_DeviceContext->VSSetConstantBuffers(9, 1, m_LightViewProjBuffer.GetAddressOf());
    m_DeviceContext->PSSetConstantBuffers(9, 1, m_LightViewProjBuffer.GetAddressOf());

    Matrix4x4 viewCopy = view;
    Matrix4x4 projCopy = proj;
    SetViewMatrix(&viewCopy);
    SetProjectionMatrix(&projCopy);

    const float clearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    m_DeviceContext->OMSetRenderTargets(1, m_WindowLightRTV.GetAddressOf(), m_WindowLightDSV.Get());
    m_DeviceContext->ClearRenderTargetView(m_WindowLightRTV.Get(), clearColor);
    m_DeviceContext->ClearDepthStencilView(m_WindowLightDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    D3D11_VIEWPORT viewport{};
    viewport.Width = 1024.0f;
    viewport.Height = 1024.0f;
    viewport.MaxDepth = 1.0f;
    m_DeviceContext->RSSetViewports(1, &viewport);
    SetBlendState(BS_NONE);
    SetDepthEnable(true);
    DisableCulling(false);
}

void Renderer::EndWindowLightPass()
{
    BindMainTargets(true);
    D3D11_VIEWPORT viewport{};
    viewport.Width = static_cast<FLOAT>(Application::GetWidth());
    viewport.Height = static_cast<FLOAT>(Application::GetHeight());
    viewport.MaxDepth = 1.0f;
    m_DeviceContext->RSSetViewports(1, &viewport);
    SetBlendState(BS_ALPHABLEND);
    SetDepthEnable(true);
    DisableCulling(true);
    m_DeviceContext->PSSetShaderResources(1, 1, m_WindowLightSRV.GetAddressOf());
    m_DeviceContext->PSSetSamplers(1, 1, m_WindowLightSampler.GetAddressOf());
}

/**
 * @brief ???C?g?i?????j??????????
 * @param Light ???C?g???
 */
LIGHT Renderer::GetLight()
{
    return m_Light;
}

/**
 * @brief ?w?????u?????h?X?e?[?g???Z?b?g??????B
 * @param nBlendState ?g?p????u?????h?X?e?[?g????
 */
void Renderer::SetBlendState(int nBlendState)
{
    if (nBlendState >= 0 && nBlendState < MAX_BLENDSTATE) {
        float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        m_DeviceContext->OMSetBlendState(m_BlendState[nBlendState].Get(), blendFactor, 0xffffffff);
    }
}

/**
 * @brief ?????O?i?J?????O?j????????L?????????B
 * @param cullflag true??J?????OON?i???j?Afalse??J?????OOFF?i????`??j
 */
void Renderer::DisableCulling(bool cullflag)
{
    D3D11_RASTERIZER_DESC rasterizerDesc{};
    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = cullflag ? D3D11_CULL_BACK : D3D11_CULL_NONE;
    rasterizerDesc.FrontCounterClockwise = FALSE;
    rasterizerDesc.DepthBias = 0;
    rasterizerDesc.SlopeScaledDepthBias = 0.0f;
    rasterizerDesc.DepthClipEnable = TRUE;
    rasterizerDesc.ScissorEnable = FALSE;
    rasterizerDesc.MultisampleEnable = FALSE;
    rasterizerDesc.AntialiasedLineEnable = FALSE;

    ComPtr<ID3D11RasterizerState> pRasterizerState;
    HRESULT hr = m_Device->CreateRasterizerState(&rasterizerDesc, pRasterizerState.GetAddressOf());
    if (FAILED(hr))
        return;

    m_DeviceContext->RSSetState(pRasterizerState.Get());
}


/**
 * @brief ???X?^???C?U?X?e?[?g??t?B?????[?h?i?h?????/???C???[?t???[???j????????B
 * @param FillMode D3D11_FILL_SOLID ????? D3D11_FILL_WIREFRAME
 */
void Renderer::SetFillMode(D3D11_FILL_MODE FillMode)
{
    D3D11_RASTERIZER_DESC rasterizerDesc{};
    rasterizerDesc.FillMode = FillMode;
    rasterizerDesc.CullMode = D3D11_CULL_BACK;
    rasterizerDesc.DepthClipEnable = TRUE;
    rasterizerDesc.MultisampleEnable = FALSE;

    ComPtr<ID3D11RasterizerState> rs;
    m_Device->CreateRasterizerState(&rasterizerDesc, rs.GetAddressOf());
    m_DeviceContext->RSSetState(rs.Get());
}

/**
 * @brief ?[?x?e?X?g?????p?X??????????X??????B
 *
 * @details
 * - ?[?x?e?X?g??L???iDepthEnable = TRUE?j
 * - ???????A???u?`??OK?v?iDepthFunc = D3D11_COMPARISON_ALWAYS?j
 * - ?[?x?o?b?t?@???????????iDepthWriteMask = ALL?j
 */
void Renderer::SetDepthAllwaysWrite()
{
    D3D11_DEPTH_STENCIL_DESC depthStencilDesc{};
    depthStencilDesc.DepthEnable = TRUE;
    depthStencilDesc.DepthFunc = D3D11_COMPARISON_ALWAYS; // ???[?x?e?X?g????
    depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.StencilEnable = FALSE; // ?X?e???V???e?X?g?????

    ComPtr<ID3D11DepthStencilState> pDepthStencilState;
    HRESULT hr = m_Device->CreateDepthStencilState(&depthStencilDesc, pDepthStencilState.GetAddressOf());
    if (SUCCEEDED(hr))
    {
        m_DeviceContext->OMSetDepthStencilState(pDepthStencilState.Get(), 0);
    }
}
