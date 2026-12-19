#include	<memory>
#include    "commontypes.h"
#include	"CStaticMesh.h"
#include	"AssimpPerse.h"

void CStaticMesh::FinishAssimpImport()
{
	std::vector<GM31::GE::myAssimp::SUBSET> subsets = GM31::GE::myAssimp::GetSubsets();
	std::vector<std::vector<GM31::GE::myAssimp::VERTEX>> vertices = GM31::GE::myAssimp::GetVertices();
	std::vector<std::vector<unsigned int>> indices = GM31::GE::myAssimp::GetIndices();
	std::vector<GM31::GE::myAssimp::MATERIAL> materials = GM31::GE::myAssimp::GetMaterials();

	m_diffusetextures = GM31::GE::myAssimp::GetDiffuseTextures();
	m_vertices.clear();
	m_indices.clear();
	m_subsets.clear();
	m_materials.clear();
	m_diffusetexturenames.clear();

	for (const auto& mv : vertices)
	{
		for (auto& v : mv)
		{
			VERTEX_3D vertex{};
			vertex.Position = Vector3(v.pos.x, v.pos.y, v.pos.z);
			vertex.Normal = Vector3(v.normal.x, v.normal.y, v.normal.z);
			vertex.TexCoord = Vector2(v.texcoord.x, v.texcoord.y);
			vertex.Diffuse = Color(v.color.r, v.color.g, v.color.b, v.color.a);

			vertex.bonecnt = v.bonecnt;
			for (int i = 0; i < 4; i++)
			{
				vertex.BoneIndex[i] = 0;
				vertex.BoneWeight[i] = 0.0f;
				vertex.BoneName[i] = "";
			}

			for (int i = 0; i < v.bonecnt; i++)
			{
				vertex.BoneIndex[i] = v.BoneIndex[i];
				vertex.BoneWeight[i] = v.BoneWeight[i];
				vertex.BoneName[i] = v.BoneName[i];
			}

			m_vertices.emplace_back(vertex);
		}
	}

	for (const auto& mi : indices)
	{
		for (auto& index : mi)
		{
			m_indices.emplace_back(index);
		}
	}

	for (const auto& sub : subsets)
	{
		SUBSET subset{};
		subset.VertexBase = sub.VertexBase;
		subset.VertexNum = sub.VertexNum;
		subset.IndexBase = sub.IndexBase;
		subset.IndexNum = sub.IndexNum;
		subset.MtrlName = sub.mtrlname;
		subset.MaterialIdx = sub.materialindex;
		m_subsets.emplace_back(subset);
	}

	for (const auto& m : materials)
	{
		MATERIAL material{};
		material.Ambient = Color(m.Ambient.r, m.Ambient.g, m.Ambient.b, m.Ambient.a);
		material.Diffuse = Color(m.Diffuse.r, m.Diffuse.g, m.Diffuse.b, m.Diffuse.a);
		material.Specular = Color(m.Specular.r, m.Specular.g, m.Specular.b, m.Specular.a);
		material.Emission = Color(m.Emission.r, m.Emission.g, m.Emission.b, m.Emission.a);
		material.Shiness = m.Shiness;
		if (m.diffusetexturename.empty())
		{
			material.TextureEnable = FALSE;
			m_diffusetexturenames.emplace_back("");
		}
		else
		{
			material.TextureEnable = TRUE;
			m_diffusetexturenames.emplace_back(m.diffusetexturename);
		}

		m_materials.emplace_back(material);
	}

	for (size_t i = 0; i < m_materials.size(); ++i) {
		if (i >= m_diffusetextures.size() ||
			!m_diffusetextures[i] ||
			!m_diffusetextures[i]->IsLoaded()) {
			m_materials[i].TextureEnable = FALSE;
		}
	}
}

void CStaticMesh::CopyLoadedData(const CStaticMesh& source, std::vector<std::unique_ptr<CTexture>> textures)
{
	m_vertices = source.m_vertices;
	m_indices = source.m_indices;
	m_materials = source.m_materials;
	m_diffusetexturenames = source.m_diffusetexturenames;
	m_subsets = source.m_subsets;
	m_diffusetextures = std::move(textures);
}

void CStaticMesh::Load(std::string filename, std::string texturedirectory)
{
	GM31::GE::myAssimp::GetModelData(filename, texturedirectory);
	FinishAssimpImport();
}

void CStaticMesh::LoadFastDisplay(std::string filename, std::string texturedirectory)
{
	GM31::GE::myAssimp::AssimpLoadOptions options{};
	options.quietLogs = true;
	options.loadBones = false;
	options.lightweightImport = true;
	options.skipDiffuseTextures = true;
	GM31::GE::myAssimp::GetModelData(filename, texturedirectory, options);
	FinishAssimpImport();
}