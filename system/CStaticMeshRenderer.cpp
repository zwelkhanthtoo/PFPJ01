#include "CStaticMeshRenderer.h"
#include <string>

bool CStaticMeshRenderer::Init(CStaticMesh& mesh)
{
	// 頂点バッファとインデックスバッファを生成
	if (!CMeshRenderer::Init(mesh)) {
		return false;
	}

	// サブセット情報取得
	m_Subsets = mesh.GetSubsets();

	// diffuseテクスチャ情報取得
	m_DiffuseTextures = mesh.GetDiffuseTextures();

	// マテリアル情報取得	
	std::vector<MATERIAL> materials;
	materials = mesh.GetMaterials();

	// マテリアル数分ループしてマテリアルデータを生成
	for (int i = 0; i < materials.size(); i++)
	{
		// マテリアルオブジェクト生成
		std::unique_ptr<CMaterial> m = std::make_unique<CMaterial>();

		// マテリアル情報をセット
		m->Create(materials[i]);

		// マテリアルオブジェクトを配列に追加
		m_Materiales.push_back(std::move(m));
	}
	return true;
}

std::vector<std::unique_ptr<CTexture>> CStaticMeshRenderer::ShareTextures() const
{
	std::vector<std::unique_ptr<CTexture>> shared;
	for (const auto& tex : m_DiffuseTextures) {
		if (!tex) {
			shared.push_back(nullptr);
			continue;
		}
		auto copy = std::make_unique<CTexture>();
		copy->ShareFrom(*tex);
		shared.push_back(std::move(copy));
	}
	return shared;
}

void CStaticMeshRenderer::Draw()
{
	// インデックスバッファ・頂点バッファをセット
	BeforeDraw();

	// マテリアル数分ループ 
	for (int i = 0; i < m_Subsets.size(); i++)
	{
		// マテリアルをセット(サブセット情報の中にあるマテリアルインデックを使用する)
		const unsigned int midx = m_Subsets[i].MaterialIdx;
		if (midx >= m_Materiales.size() || !m_Materiales[midx]) {
			continue;
		}

		m_Materiales[midx]->SetGPU();

		if (m_Materiales[midx]->isDiffuseTextureEnable() &&
			midx < m_DiffuseTextures.size() &&
			m_DiffuseTextures[midx] &&
			m_DiffuseTextures[midx]->IsLoaded())
		{
			m_DiffuseTextures[midx]->SetGPU();
		}

		if (m_Subsets[i].IndexNum == 0) {
			continue;
		}

		DrawSubset(
			m_Subsets[i].IndexNum,
			m_Subsets[i].IndexBase,
			m_Subsets[i].VertexBase);
	}
}

bool CStaticMeshRenderer::EnsureDiffuseFromFile(const std::string& path)
{
	bool missing = m_DiffuseTextures.empty();
	for (const auto& tex : m_DiffuseTextures) {
		if (!tex || !tex->IsLoaded()) {
			missing = true;
			break;
		}
	}
	if (!missing) {
		return true;
	}

	if (m_DiffuseTextures.size() < m_Materiales.size()) {
		m_DiffuseTextures.resize(m_Materiales.size());
	}
	if (m_DiffuseTextures.empty()) {
		m_DiffuseTextures.push_back(nullptr);
	}

	bool loaded = false;
	for (auto& tex : m_DiffuseTextures) {
		if (tex && tex->IsLoaded()) {
			loaded = true;
			continue;
		}
		auto texture = std::make_unique<CTexture>();
		if (!texture->Load(path)) {
			continue;
		}
		tex = std::move(texture);
		loaded = true;
	}
	return loaded;
}

void CStaticMeshRenderer::ApplyStageMaterials()
{
	for (size_t i = 0; i < m_Materiales.size(); ++i) {
		if (!m_Materiales[i]) {
			continue;
		}
		const bool hasTexture =
			i < m_DiffuseTextures.size() &&
			m_DiffuseTextures[i] != nullptr &&
			m_DiffuseTextures[i]->IsLoaded();
		m_Materiales[i]->SetTextureRepeat(FALSE, 1.0f);
		m_Materiales[i]->SetTextured(hasTexture ? TRUE : FALSE);
		m_Materiales[i]->SetDiffuse(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
		m_Materiales[i]->SetAmbient(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
		m_Materiales[i]->SetEmission(DirectX::XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f));
		m_Materiales[i]->Update();
	}
}

void CStaticMeshRenderer::ApplyMenuHeroMaterials()
{
	for (size_t i = 0; i < m_Materiales.size(); ++i) {
		if (!m_Materiales[i]) {
			continue;
		}
		const bool hasTexture =
			i < m_DiffuseTextures.size() &&
			m_DiffuseTextures[i] != nullptr &&
			m_DiffuseTextures[i]->IsLoaded();
		m_Materiales[i]->SetTextureRepeat(hasTexture ? TRUE : FALSE, 1.0f);
		m_Materiales[i]->SetDiffuse(DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
		m_Materiales[i]->SetAmbient(DirectX::XMFLOAT4(0.42f, 0.44f, 0.50f, 1.0f));
		m_Materiales[i]->SetEmission(DirectX::XMFLOAT4(0.04f, 0.04f, 0.05f, 1.0f));
		m_Materiales[i]->Update();
	}
}
