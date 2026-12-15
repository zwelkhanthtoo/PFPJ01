#pragma once

#include	<vector>
#include	<wrl/client.h>
#include	"dx11helper.h"
#include	"NonCopyable.h"

#include	"renderer.h"

using Microsoft::WRL::ComPtr;

class CIndexBuffer : NonCopyable {

	ComPtr<ID3D11Buffer> m_IndexBuffer;

public:
	bool Create(const std::vector<unsigned int>& indices) {

		if (indices.empty()) {
			return false;
		}

		// デバイス取得
		ID3D11Device* device = nullptr;

		device = Renderer::GetDevice();

		if (device == nullptr) {
			return false;
		}

		// インデックスバッファ作成
		const bool sts = CreateIndexBuffer(
			device,										// デバイス
			static_cast<unsigned int>(indices.size()),	// インデックス数
			(void*)indices.data(),						// インデックスデータ先頭アドレス
			&m_IndexBuffer);							// インデックスバッファ

		return sts;
	}

	void SetGPU() {
		// デバイスコンテキスト取得
		ID3D11DeviceContext* devicecontext = nullptr;
		devicecontext = Renderer::GetDeviceContext();

		// インデックスバッファをセット
		devicecontext->IASetIndexBuffer(m_IndexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

	}
};
