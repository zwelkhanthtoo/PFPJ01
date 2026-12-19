#pragma once

#include	"CStaticMesh.h"
#include	"CMeshRenderer.h"
#include	"CTexture.h"
#include    "CMaterial.h"
#include	<string>

class CStaticMeshRenderer : public CMeshRenderer 
{
	std::vector<SUBSET> m_Subsets;
	std::vector<std::unique_ptr<CTexture>> m_DiffuseTextures;
	std::vector<std::unique_ptr<CMaterial>> m_Materiales;

public:	
	bool Init(CStaticMesh& mesh);
	void Draw();
	std::vector<std::unique_ptr<CTexture>> ShareTextures() const;
	bool EnsureDiffuseFromFile(const std::string& path);
	void ApplyMenuHeroMaterials();
	void ApplyStageMaterials();
};
