#pragma once

#include	<d3d11.h>
#include	<string>
#include	<wrl/client.h>							// ComPtr�̒�`���܂ރw�b�_�t�@�C��
#include	<filesystem>
#include	"NonCopyable.h"

struct aiTexture;

using Microsoft::WRL::ComPtr;

// �e�N�X�`���������N���X
class CTexture : NonCopyable
{
	std::string m_texname{};						// �t�@�C����
	ComPtr<ID3D11ShaderResourceView> m_srv{};		// �V�F�[�_�[���\�[�X�r���[

	int m_width{};									// ��
	int m_height{};									// ����
	int m_bpp{};									// BPP
public:
	bool Load(const std::string& filename);
	bool LoadFromFemory(const unsigned char* data,int len);
	bool LoadFromAssimpEmbedded(const struct aiTexture* texture);

	bool Load(const std::u8string& filename);		// 20250711

	// Uses the same GPU texture as another CTexture.
	void ShareFrom(const CTexture& other) {
		m_texname = other.m_texname;
		m_srv = other.m_srv;
		m_width = other.m_width;
		m_height = other.m_height;
		m_bpp = other.m_bpp;
	}

	bool IsLoaded() const { return m_srv != nullptr; }

	void SetGPU();

	int GetWidth() { return m_width; }				// 20260414
	int GetHeight() { return m_height; }			// 20260414

};