#include	<vector>
#include	<iostream>
#include	<unordered_map>
#include	<cassert>
#include	<cstdlib>
#include	<filesystem>
#include	"CTexture.h"
#include	"AssimpPerse.h"
#include	"CTreeNode.h"
#include	"utility.h"

// School Assimp drop only ships the debug import lib.
#pragma comment(lib, "assimp-vc143-mtd.lib")

namespace GM31 {namespace GE {namespace {}
namespace myAssimp{
	bool g_assimpQuiet = false;

	const aiTexture* ResolveEmbeddedTexture(const aiScene* scene, const char* path)
	{
		if (scene == nullptr || path == nullptr) {
			return nullptr;
		}
		if (const aiTexture* embedded = scene->GetEmbeddedTexture(path)) {
			return embedded;
		}
		if (path[0] == '*' && path[1] != '\0') {
			const int index = std::atoi(path + 1);
			if (index >= 0 && static_cast<unsigned int>(index) < scene->mNumTextures) {
				return scene->mTextures[index];
			}
		}
		return nullptr;
	}

	bool FindMaterialDiffusePath(aiMaterial* material, aiString& outPath)
	{
		const aiTextureType types[] = {
			aiTextureType_DIFFUSE,
			aiTextureType_UNKNOWN,
		};
		for (aiTextureType type : types) {
			if (material->GetTextureCount(type) == 0) {
				continue;
			}
			if (AI_SUCCESS == material->GetTexture(type, 0, &outPath)) {
				return true;
			}
		}
		return false;
	}

	bool TryLoadDiffuseTexture(
		const aiScene* scene,
		const std::string& texturedirectory,
		const std::string& texpath,
		std::unique_ptr<CTexture>& outTexture)
	{
		if (const aiTexture* embedded = ResolveEmbeddedTexture(scene, texpath.c_str())) {
			auto texture = std::make_unique<CTexture>();
			if (texture->LoadFromAssimpEmbedded(embedded)) {
				outTexture = std::move(texture);
				return true;
			}
		}

		const std::string fname = std::filesystem::path(texpath).filename().string();
		for (unsigned int i = 0; i < scene->mNumTextures; ++i) {
			const aiTexture* embedded = scene->mTextures[i];
			if (embedded == nullptr || embedded->mFilename.length == 0) {
				continue;
			}
			const std::string embeddedName =
				std::filesystem::path(embedded->mFilename.C_Str()).filename().string();
			if (_stricmp(embeddedName.c_str(), fname.c_str()) != 0) {
				continue;
			}
			auto texture = std::make_unique<CTexture>();
			if (texture->LoadFromAssimpEmbedded(embedded)) {
				outTexture = std::move(texture);
				return true;
			}
		}

		const std::filesystem::path texDir = std::filesystem::path(texturedirectory);
		const std::string candidates[] = {
			utility::PathToUtf8String(texDir / std::filesystem::path(texpath)),
			utility::PathToUtf8String(texDir / fname),
			utility::PathToUtf8String(std::filesystem::path(texpath)),
			utility::PathToUtf8String(std::filesystem::path(fname)),
		};
		for (const std::string& candidate : candidates) {
			if (candidate.empty()) {
				continue;
			}
			auto texture = std::make_unique<CTexture>();
			if (texture->Load(candidate)) {
				outTexture = std::move(texture);
				return true;
			}
		}
		return false;
	}

	std::vector<std::vector<VERTEX>> g_vertices{};				// ???_?f?[?^?i???b?V???P??j

	std::vector<std::vector<unsigned int>> g_indices{};			// ?C???f?b?N?X?f?[?^?i???b?V???P??j

	std::vector<SUBSET> g_subsets{};							// ?T?u?Z?b?g???

	std::vector<MATERIAL> g_materials{};						// ?}?e???A??

	std::vector<std::unique_ptr<CTexture>> g_diffuseTextures;	// ?f?B?t???[?Y?e?N?X?`???Q

	std::unordered_map<std::string, BONE> g_BoneDictionary;		// ?{?[???????i?L?[?F?{?[?????j
	
	std::vector<std::vector<BONE>>	g_BonesPerMeshes;			// ???b?V???P???{?[???????W???????

	CTreeNode<std::string>	g_AssimpNodeNameTree;				// assimp?m?[?h???c???[

	// ?m?[?h???c???[???????
	void CreateNodeTree(aiNode* node, CTreeNode<std::string>* ptree) {

		ptree->m_nodedata = std::string(node->mName.C_Str());
//		std::cout << node->mName.C_Str() << std::endl;

		for (unsigned int n = 0; n < node->mNumChildren; n++)
		{
			std::unique_ptr<CTreeNode<std::string>> pchild = std::make_unique<CTreeNode<std::string>>();
			pchild->m_parent = ptree;
			ptree->Addchild(std::move(pchild));
			CreateNodeTree(node->mChildren[n], ptree->m_children[n].get());
		}
	}

	CTreeNode<std::string> GetBoneNameTree() 
	{
		return std::move(g_AssimpNodeNameTree);
	}

	// ?{?[??????????	
	std::unordered_map<std::string, BONE> GetBoneDictionary()
	{
		return g_BoneDictionary;
	}

	// ???{?[???????i?L?[??{?[?????j????????i?m?[?h????A??H???????????????j
	void CreateEmptyBoneDictionary(aiNode* node)
	{
		BONE bone{};

		// ?{?[??????Q???????????{?[???????Z?b?g????
		g_BoneDictionary[node->mName.C_Str()] = bone;

		if (!g_assimpQuiet) {
			std::cout << node->mName.C_Str() << std::endl;
		}

		for (unsigned int n = 0; n < node->mNumChildren; n++)
		{
			CreateEmptyBoneDictionary(node->mChildren[n]);
		}
	}

	// ?T?u?Z?b?g??R????????{?[???????èÔ????
	std::vector<BONE> GetBonesPerMesh(const aiMesh* mesh)
	{
		std::vector<BONE> bones;		// ????T?u?Z?b?g???b?V????g?p????????{?[???R???e?i

		// ?{?[?????????[?v
		for (unsigned int bidx = 0; bidx < mesh->mNumBones; bidx++) {

			BONE bone{};

			// ?{?[?????èÔ
			bone.bonename = std::string(mesh->mBones[bidx]->mName.C_Str());

			// ???b?V???m?[?h??
// ts 20260531			bone.meshname = std::string(mesh->mBones[bidx]->mNode->mName.C_Str());


			// ?A?[?}?`???A?m?[?h??
//	ts 20260531		bone.armaturename = std::string(mesh->mBones[bidx]->mArmature->mName.C_Str());

			// ?f?o?b?O?p
			if (!g_assimpQuiet) {
				std::cout
					<< "(" << bidx << ")"
					<< bone.bonename
					<< "(" << bone.meshname << ")"
					<< "(" << bone.armaturename << ")"
					<< std::endl;
			}

			// ?{?[???I?t?Z?b?g?s??èÔ
			bone.OffsetMatrix = mesh->mBones[bidx]->mOffsetMatrix;

			// ?E?F?C?g???o
			bone.weights.clear();
			for (unsigned int widx = 0; widx < mesh->mBones[bidx]->mNumWeights; widx++) {

				WEIGHT w;
				w.meshname = bone.meshname;										// ???b?V????
				w.bonename = bone.bonename;										// ?{?[????

				w.weight = mesh->mBones[bidx]->mWeights[widx].mWeight;			// ?d??
				w.vertexindex = mesh->mBones[bidx]->mWeights[widx].mVertexId;	// ???_?C???f?b?N?X
				bone.weights.emplace_back(w);
			}

			// ?R???e?i??o?^
			bones.emplace_back(bone);

			// ?{?[????????????f??????
			g_BoneDictionary[mesh->mBones[bidx]->mName.C_Str()].OffsetMatrix = mesh->mBones[bidx]->mOffsetMatrix;
		}

		return bones;
	}

	// ?{?[?????A?{?[???C???f?b?N?X?A?{?[???E?F?C?g??_??Z?b?g????i20231225????j
	void SetBoneDataToVertices() {

		// ?{?[???C???f?b?N?X????????
		for (auto& vtbl : g_vertices) {
			for (auto& v : vtbl) {
				v.bonecnt = 0;
				for (int b = 0; b < 4; b++) {
					v.BoneIndex[b] = -1;
					v.BoneWeight[b] = 0.0f;
					v.BoneName[b] = "";
				}
			}
		}

		// ???b?V??????{?[???R???e?i
		int subsetid = 0;
		for (auto& bones : g_BonesPerMeshes) {

			// ????X?^?e?B?b?N???b?V????????_?f?[?^??X?^?[?g??u???èÔ
//			int vertexbase = g_subsets[subsetid].VertexBase;

			// ????T?u?Z?b?g????{?[????????????o??
			for (auto& bone : bones)
			{
				for (auto& w : bone.weights) {
					int& idx = g_vertices[subsetid][w.vertexindex].bonecnt;

					g_vertices[subsetid][w.vertexindex].BoneName[idx] = w.bonename;	// ?{?[???????Z?b?g
					g_vertices[subsetid][w.vertexindex].BoneWeight[idx] = w.weight;	// weight?l???Z?b?g
					g_vertices[subsetid][w.vertexindex].BoneIndex[idx] = g_BoneDictionary[w.bonename].idx;

					//?{?[????z???????Z?b?g
					idx++;
					assert(idx <= 4);
				}
			}
			subsetid++;				// ??????b?V????
		}
	}

	// ?{?[???????èÔ????i?m?[?h????A??H??{?[???????èÔ????j
	void GetBone(const aiScene* pScene)
	{
		// ???{?[??????????????i?L?[?i?{?[?????j????????o???j
		CreateEmptyBoneDictionary(pScene->mRootNode);

		// ?{?[????z???u?i?C???f?b?N?X?l?j???i?[????
		unsigned int num = 0;						
		for (auto& data : g_BoneDictionary) 
		{											
			data.second.idx = num;					
			num++;									
		}					

		// ???b?V?????????[?v
		for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
		{
			aiMesh* mesh = pScene->mMeshes[m];

			// ?T?u?Z?b?g??R????????{?[???????èÔ????
			std::vector<BONE> BonesPerMesh = GetBonesPerMesh(mesh);
			g_BonesPerMeshes.emplace_back(BonesPerMesh);
		}

		// ???_?f?[?^??{?[???????Z?b?g????
		SetBoneDataToVertices();

		// ?{?[????m?[?h???c???[???????
		CreateNodeTree(pScene->mRootNode, &g_AssimpNodeNameTree);
	}

	// ?f?B?t???[?Y?b?s?????????????R???e?i????
	std::vector<std::unique_ptr<CTexture>> GetDiffuseTextures()
	{
		return std::move(g_diffuseTextures);
	}

	// ?}?e???A?????????????????????g?p????èÔ????
	void GetMaterialData(const aiScene* pScene, std::string texturedirectory, const AssimpLoadOptions& options)
	{
		// ?}?e???A???????e?N?X?`???i?[?G???A??p?????
		g_diffuseTextures.resize(pScene->mNumMaterials);

		// ?}?e???A?????????[?v
		for (unsigned int m = 0; m < pScene->mNumMaterials; m++)
		{
			aiMaterial* material = pScene->mMaterials[m];

			// ?}?e???A?????èÔ
			std::string mtrlname = std::string(material->GetName().C_Str());
			if (!g_assimpQuiet) {
				std::cout << mtrlname << std::endl;
			}

			// ?}?e???A?????
			aiColor4D ambient;
			aiColor4D diffuse;
			aiColor4D specular;
			aiColor4D emission;
			float shiness;

			// ?A???r?G???g
			if (AI_SUCCESS == aiGetMaterialColor(material, AI_MATKEY_COLOR_AMBIENT, &ambient)) {
			}
			else {
					ambient = aiColor4D(0.0f, 0.0f, 0.0f, 0.0f);
			}

			// ?f?B?t???[?Y
			if (AI_SUCCESS == aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &diffuse)) {
			}
			else {
					diffuse = aiColor4D(1.0f, 1.0f, 1.0f, 1.0f);
			}

			// ?X?y?L????
			if (AI_SUCCESS == aiGetMaterialColor(material, AI_MATKEY_COLOR_SPECULAR, &specular)) {
			}
			else {
					specular = aiColor4D(0.0f, 0.0f, 0.0f, 0.0f);
			}

			// ?G?~?b?V????
			if (AI_SUCCESS == aiGetMaterialColor(material, AI_MATKEY_COLOR_EMISSIVE, &emission)) {
			}
			else {
					emission = aiColor4D(0.0f, 0.0f, 0.0f, 0.0f);
			}

			// ?V???C?l?X
			if (AI_SUCCESS == aiGetMaterialFloat(material, AI_MATKEY_SHININESS, &shiness)) {
			}
			else {
					shiness = 0.0f;
			}

			// ????}?e???A????R????????f?B?t???[?Y?e?N?X?`?????????[?v
			std::vector<std::string> texpaths{};

			if (!options.skipDiffuseTextures) {
				aiString diffusePath{};
				if (FindMaterialDiffusePath(material, diffusePath)) {
					const std::string texpath = std::string(diffusePath.C_Str());
					if (!g_assimpQuiet) {
						std::cout << texpath << std::endl;
					}
					texpaths.push_back(texpath);
					std::unique_ptr<CTexture> texture;
					if (TryLoadDiffuseTexture(pScene, texturedirectory, texpath, texture)) {
						g_diffuseTextures[m] = std::move(texture);
					}
				}
			}

			// ?}?e???A????????
			MATERIAL mtrl{};

			mtrl.mtrlname = mtrlname;
			mtrl.Ambient = ambient;
			mtrl.Diffuse = diffuse;
			mtrl.Specular = specular;
			mtrl.Emission = emission;
			mtrl.Shiness = shiness;

			if (texpaths.size() == 0)
				mtrl.diffusetexturename = "";
			else
				mtrl.diffusetexturename = texpaths[0];

			g_materials.push_back(mtrl);
		}

	}

	void GetModelData(std::string filename, std::string texturedirectory, AssimpLoadOptions options)
	{
		g_assimpQuiet = options.quietLogs;

		const std::string srcUtf8 = utility::PathToUtf8String(filename);

		Assimp::Importer importer;

		unsigned int importFlags = aiProcessPreset_TargetRealtime_MaxQuality
			| aiProcess_ConvertToLeftHanded
			| aiProcess_PopulateArmatureData;
		if (options.lightweightImport) {
			importFlags = aiProcess_Triangulate
				| aiProcess_JoinIdenticalVertices
				| aiProcess_ConvertToLeftHanded
				| aiProcess_GenNormals
				| aiProcess_ImproveCacheLocality;
		}

		const aiScene* pScene = importer.ReadFile(srcUtf8.c_str(), importFlags);

		if (pScene == nullptr)
		{
			std::cout << "load error" << filename.c_str() << importer.GetErrorString() << std::endl;
		}
		assert(pScene != nullptr);

		// ??????????N???A
		g_vertices.clear();				//20240908
		g_indices.clear();				//20240908	
		g_materials.clear();			//20240908
		g_diffuseTextures.clear();		//20240908
		g_subsets.clear();				//20240908
		g_BoneDictionary.clear();		//20240908
		g_BonesPerMeshes.clear();		//20240908

		GetMaterialData(pScene, texturedirectory, options);

		g_vertices.resize(pScene->mNumMeshes);

		for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
		{
			aiMesh* mesh = pScene->mMeshes[m];

			// ???b?V?????èÔ
			std::string meshname = std::string(mesh->mName.C_Str());

			//?@???_???????[?v
			for (unsigned int vidx = 0; vidx < mesh->mNumVertices; vidx++)
			{
				// ???_?f?[?^
				VERTEX	v{};
				v.meshname = meshname;		// ???b?V?????Z?b?g

				// ???W		
				v.pos = mesh->mVertices[vidx];

				// ??????_???g?p???????}?e???A????C???f?b?N?X????i???b?V??????j
				// ???g?p????}?e???A???????Z?b?g
				v.materialindex = mesh->mMaterialIndex;

				v.mtrlname = g_materials[mesh->mMaterialIndex].mtrlname;

				// ?@??????H
				if (mesh->HasNormals()) {
					v.normal = mesh->mNormals[vidx];
				}
				else
				{
					v.normal = aiVector3D(0.0f, 0.0f, 0.0f);
				}

				// ???_?J???[?H?i?O???j
				if (mesh->HasVertexColors(0)) {
					v.color = mesh->mColors[0][vidx];
				}
				else
				{
					v.color = aiColor4D(1.0f, 1.0f, 1.0f, 1.0f);
				}

				// ?e?N?X?`??????H?i?O???j
				if (mesh->HasTextureCoords(0)) {
					v.texcoord = mesh->mTextureCoords[0][vidx];
				}
				else
				{
					v.texcoord = aiVector3D(0.0f, 0.0f, 0.0f);
				}

				// ???_?f?[?^????
				g_vertices[m].push_back(v);
			}
		}

		// ???b?V?????????[?v
		// ?C???f?b?N?X?f?[?^??
		g_indices.resize(pScene->mNumMeshes);
		for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
		{
			aiMesh* mesh = pScene->mMeshes[m];

			// ???b?V?????èÔ
			std::string meshname = std::string(mesh->mName.C_Str());

			// ?C???f?b?N?X???????[?v
			for (unsigned int fidx = 0; fidx < mesh->mNumFaces; fidx++)
			{
				aiFace face = mesh->mFaces[fidx];

//				assert(face.mNumIndices == 3);	// ?O?p?`?????   car000.x?@???
 				assert(face.mNumIndices <= 3);	// ?O?p?`?????????OK?i?k??|???S???j

				// ?C???f?b?N?X?f?[?^????
				for (unsigned int i = 0; i < face.mNumIndices; i++)
				{
					g_indices[m].push_back(face.mIndices[i]);
				}
			}
		}

		// ?T?u?Z?b?g?????
		g_subsets.resize(pScene->mNumMeshes);
		for (unsigned int m = 0; m < g_subsets.size(); m++)
		{
			g_subsets[m].IndexNum = static_cast<unsigned int>(g_indices[m].size());
			g_subsets[m].VertexNum = static_cast<unsigned int>(g_vertices[m].size());
			g_subsets[m].VertexBase = 0;
			g_subsets[m].IndexBase = 0;
			g_subsets[m].meshname = g_vertices[m][0].meshname;
			g_subsets[m].mtrlname = g_vertices[m][0].mtrlname;
			g_subsets[m].materialindex = g_vertices[m][0].materialindex;
		}

		// ?T?u?Z?b?g????É°I?????????	
		for (int m = 0; m < g_subsets.size(); m++)
		{
			// ???_?o?b?t?@??x?[?X???v?Z
			g_subsets[m].VertexBase = 0;
			for (int i = m - 1; i >= 0; i--) {
				g_subsets[m].VertexBase += g_subsets[i].VertexNum;
			}

			// ?C???f?b?N?X?o?b?t?@??x?[?X???v?Z
			g_subsets[m].IndexBase = 0;
			for (int i = m - 1; i >= 0; i--) {
				g_subsets[m].IndexBase += g_subsets[i].IndexNum;
			}
		}

		if (options.loadBones) {
			GetBone(pScene);
		}

		if (!options.skipDiffuseTextures && pScene->mNumTextures == 1) {
			for (unsigned int m = 0; m < pScene->mNumMaterials; ++m) {
				if (g_diffuseTextures[m] && g_diffuseTextures[m]->IsLoaded()) {
					continue;
				}
				auto texture = std::make_unique<CTexture>();
				if (texture->LoadFromAssimpEmbedded(pScene->mTextures[0])) {
					g_diffuseTextures[m] = std::move(texture);
				}
			}
		}

		g_assimpQuiet = false;
	}

	std::vector<SUBSET> GetSubsets() 
	{
		return g_subsets;
	}

		// ?T?u?Z?b?g???{
	std::vector<std::vector<VERTEX>> GetVertices() 
	{
		return g_vertices;		// ???_?f?[?^?i???b?V???P??j
	}

	std::vector<std::vector<unsigned int>> GetIndices() 
	{
		return g_indices;		// ?C???f?b?N?X?f?[?^?i???b?V???P??j
	}

	std::vector<MATERIAL> GetMaterials()
	{
		return g_materials;		// ?}?e???A??
	}
}
}
}