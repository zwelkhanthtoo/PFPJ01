#pragma once
#include	<vector>
#include	<wrl/client.h>
#include	"dx11helper.h"
#include	"renderer.h"
#include	"NonCopyable.h"


using Microsoft::WRL::ComPtr;

template <typename T>
class CVertexBuffer : NonCopyable{

	ComPtr<ID3D11Buffer> m_VertexBuffer;

public:
	bool Create(const std::vector<T>& vertices) {

		if (vertices.empty()) {
			return false;
		}

		// デバイス取得
		ID3D11Device* device = nullptr;
		device = Renderer::GetDevice();
		if (device == nullptr) {
			return false;
		}

		const size_t vertCount = vertices.size();
		const size_t byteWidth = sizeof(T) * vertCount;
		if (byteWidth > 0x7FFFFFFFu) {
			return false;
		}

		// 頂点バッファ作成
		const bool sts = CreateVertexBufferWrite(
			device,
			sizeof(T),						// １頂点当たりバイト数
			static_cast<unsigned int>(vertCount),	// 頂点数
			(void*)vertices.data(),			// 頂点データ格納メモリ先頭アドレス
			&m_VertexBuffer);				// 頂点バッファ

		return sts;
	}

	// GPUにセット
	void SetGPU() {

		// デバイスコンテキスト取得
		ID3D11DeviceContext* devicecontext = nullptr;
		devicecontext = Renderer::GetDeviceContext();

		// 頂点バッファをセットする
		unsigned int stride = sizeof(T);
		unsigned  offset = 0;
		devicecontext->IASetVertexBuffers(0, 1, m_VertexBuffer.GetAddressOf(), &stride, &offset);

	}

	// 頂点バッファを書き換える
	void Modify(const std::vector<T>& vertices)
	{
		//頂点データ書き換え
		D3D11_MAPPED_SUBRESOURCE msr;
		HRESULT hr = Renderer::GetDeviceContext()->Map(
			m_VertexBuffer.Get(), 
			0,
			D3D11_MAP_WRITE_DISCARD, 0, &msr);

		if (SUCCEEDED(hr)) {
			memcpy(msr.pData, vertices.data(), vertices.size() * sizeof(T));
			Renderer::GetDeviceContext()->Unmap(m_VertexBuffer.Get(), 0);
		}
	}
};
