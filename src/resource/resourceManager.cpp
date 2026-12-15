#include "resourceManager.hpp"
#include <assimp/GltfMaterial.h>
#include <assimp/postprocess.h>
#include "image/stb_image.h"
#include "../config/configManager.hpp"
#include "../io/filesystem.hpp"
#include "../rendering/material/material.hpp"
#include "../rendering/mesh/mesh.hpp"
#include "../rendering/mesh/vertex.hpp"
#include "../rendering/texture.hpp"

ResourceManager& ResourceManager::instance() {
	static ResourceManager instance;
	return instance;
}

void ResourceManager::asyncLoadModel(size_t entityID, std::string modelPath, std::string texturePath) {
	mThreadPool.enqueue([this, entityID, modelPath = std::move(modelPath), texturePath = std::move(texturePath)]() {
		loadModel(entityID, modelPath, texturePath);
	});
}

void ResourceManager::uploadMeshesToGPU() {
	for (auto& [entityID, meshByMaterialID]: mMeshesByEntity) {
		for (auto& [matID, meshes]: meshByMaterialID) {
			for (auto& mesh: meshes) {
				mesh.uploadToGPU();
			}
		}
	}
}

void ResourceManager::uploadMaterialsToGPU() {
	std::unordered_map<std::string, std::shared_ptr<GPUTexture>> textureByPath;
	static std::filesystem::path assetRoot = CONFIG_MANAGER.get<std::string>("path.asset");

	for (auto& [entityID, materials]: mMaterialsByEntity) {
		for (auto& [matID, material]: materials) {
			if (material.textureTarget == TextureTarget::TextureCubeMap) {
				// HDR texture
				if (material.textures.size() == 1) {
					auto& texture = material.textures.front();
					const std::string path = fs::resolvePath(assetRoot / texture.path);
					std::string paths[] = {path};

					TextureConfig config = {
						.target = TextureTarget::Texture2D,
						.internalFormat = InternalFormat::RGBFloat,
						.format = BaseFormat::RGB,
						.parameters = {
							.minFilter = TextureFilter::Linear,
							.magFilter = TextureFilter::Linear,
							.wrapS = TextureWrap::ClampToEdge,
							.wrapT = TextureWrap::ClampToEdge,
						},
						.dataType = DataType::Float,
						.isHDR = true,
						.width = 0,
						.height = 0,
						.samples = 1,
						.layers = 1,
					};
					MaterialTexture loadedTexture = MaterialTexture::load(paths, config);

					material.textures.clear();
					material.textures.push_back(std::move(loadedTexture));
				} else {
					// Handle 6 faces-cubemap
					if (material.textures.size() != 6) {
						throw std::runtime_error("Invalid number of textures for cubemap");
					}

					std::array<std::string, 6> paths;

					for (uint32_t i = 0; i < 6; ++i) {
						paths[i] = fs::resolvePath(assetRoot / material.textures[i].path);
					}

					TextureConfig config = {
						.target = TextureTarget::TextureCubeMap,
						.internalFormat = InternalFormat::SRGB8,
						.format = BaseFormat::RGB,
						.parameters = {
							.minFilter = TextureFilter::Linear,
							.magFilter = TextureFilter::Linear,
							.wrapS = TextureWrap::ClampToEdge,
							.wrapT = TextureWrap::ClampToEdge,
							.wrapR = TextureWrap::ClampToEdge,
						},
						.dataType = DataType::UnsignedByte,
						.width = 0,
						.height = 0,
						.samples = 1,
						.layers = 1,
					};
					MaterialTexture loadedTexture = MaterialTexture::load(paths, config);

					loadedTexture.texture->generateMipmaps();

					material.textures.clear();
					material.textures.push_back(std::move(loadedTexture));
				}

				continue;
			}

			for (auto& matTexture: material.textures) {
				if (textureByPath.contains(matTexture.path)) {
					matTexture.texture = textureByPath.at(matTexture.path);
					continue;
				}

				const auto p = fs::resolvePath(assetRoot / matTexture.path);
				const bool isSRGBA =
					matTexture.type == fromAssimpToTextureType(aiTextureType_DIFFUSE) ||
					matTexture.type == fromAssimpToTextureType(aiTextureType_EMISSIVE);

				std::string paths[] = {p};

				TextureConfig config = {
					.target = TextureTarget::Texture2D,
					.internalFormat = isSRGBA ? InternalFormat::SRGB8Alpha8 : InternalFormat::RGBA8,
					.format = BaseFormat::RGBA,
					.parameters = {
						.minFilter = TextureFilter::Linear,
						.magFilter = TextureFilter::Linear,
						.wrapS = (material.flags & MaterialFlag::Blend) != MaterialFlag::None ? TextureWrap::ClampToEdge : TextureWrap::Repeat,
						.wrapT = (material.flags & MaterialFlag::Blend) != MaterialFlag::None ? TextureWrap::ClampToEdge : TextureWrap::Repeat,
					},
					.dataType = DataType::UnsignedByte,
					.width = 0,
					.height = 0,
					.samples = 1,
					.layers = 1,
				};
				matTexture = MaterialTexture::load(paths, config);

				matTexture.texture->generateMipmaps();

				textureByPath.emplace(matTexture.path, matTexture.texture);
			}
		}
	}
}

void ResourceManager::waitForAll() const {
	mThreadPool.wait();
}

void ResourceManager::loadModel(const size_t entityID, const std::string_view modelPath, std::string_view texturePath) {
	// read file via ASSIMP
	Assimp::Importer importer;
	const std::filesystem::path assetRoot = CONFIG_MANAGER.get<std::string>("path.asset");

	const std::string path = fs::resolvePath(assetRoot / modelPath);
	const aiScene* scene = importer.ReadFile(
		path,
		aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);
	// check for errors
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		throw std::runtime_error(std::format("ERROR::ASSIMP::{}", importer.GetErrorString()));
	}

	// process ASSIMP's root node recursively
	MeshMap meshesByMatID;
	MaterialLoadContext mlCtx{.textureDir = texturePath.data()};

	processMeshes(scene->mRootNode, scene, meshesByMatID, mlCtx);
	processMaterials(scene, mlCtx);

	{
		std::lock_guard lock(mResourceMutex);
		mMeshesByEntity.emplace(entityID, std::move(meshesByMatID));
		mMaterialsByEntity.emplace(entityID, std::move(mlCtx.materials));
	}
}

void ResourceManager::processMeshes(const aiNode* node,
                                    const aiScene* scene,
                                    MeshMap& meshesByMatID,
                                    MaterialLoadContext& materialLoadCtx) {
	// process each mesh located at the current node
	for (uint32_t i = 0; i < node->mNumMeshes; ++i) {
		// the node object only contains mIndices to index the actual objects in the scene.
		// the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
		aiMesh* aMesh = scene->mMeshes[node->mMeshes[i]];
		Mesh mesh = processMesh(aMesh);

		meshesByMatID[aMesh->mMaterialIndex].emplace_back(std::move(mesh));
		materialLoadCtx.materialsToLoad.emplace(aMesh->mMaterialIndex);
	}

	// after we've processed all of the mMeshes (if any) we then recursively process each of the children nodes
	for (uint32_t i = 0; i < node->mNumChildren; ++i) {
		processMeshes(node->mChildren[i], scene, meshesByMatID, materialLoadCtx);
	}
}

Mesh ResourceManager::processMesh(aiMesh* mesh) {
	// data to fill
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	// walk through each of the mesh's mVertices
	for (uint32_t i = 0; i < mesh->mNumVertices; ++i) {
		Vertex vertex{};
		glm::vec3 vector;
		// we declare a placeholder std::vector since assimp uses its own std::vector class that doesn't directly convert to glm's vec3 class so we transfer the data to this placeholder glm::vec3 first.
		// positions
		if (mesh->HasPositions()) {
			vector.x = mesh->mVertices[i].x;
			vector.y = mesh->mVertices[i].y;
			vector.z = mesh->mVertices[i].z;
			vertex.position = vector;
		}
		// normals
		if (mesh->HasNormals()) {
			vector.x = mesh->mNormals[i].x;
			vector.y = mesh->mNormals[i].y;
			vector.z = mesh->mNormals[i].z;
			vertex.normal = vector;
		}
		// texture coordinates
		if (mesh->HasTextureCoords(0)) {
			glm::vec2 vec;
			// a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't
			// use models where a vertex can have multiple texture coordinates so we always take the first set (0).
			vec.x = mesh->mTextureCoords[0][i].x;
			vec.y = mesh->mTextureCoords[0][i].y;
			vertex.texcoord = vec;
			// tangent
			if (mesh->HasTangentsAndBitangents()) {
				vector.x = mesh->mTangents[i].x;
				vector.y = mesh->mTangents[i].y;
				vector.z = mesh->mTangents[i].z;
				vertex.tangent = vector;
				// bitangent
				vector.x = mesh->mBitangents[i].x;
				vector.y = mesh->mBitangents[i].y;
				vector.z = mesh->mBitangents[i].z;
				vertex.bitangent = vector;
			}
		} else
			vertex.texcoord = glm::vec2(0.0f, 0.0f);

		vertices.push_back(vertex);
	}
	// now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex mIndices.
	for (uint32_t i = 0; i < mesh->mNumFaces; ++i) {
		aiFace face = mesh->mFaces[i];
		// retrieve all mIndices of the face and store them in the mIndices std::vector
		for (uint32_t j = 0; j < face.mNumIndices; ++j)
			indices.push_back(face.mIndices[j]);
	}

	// return a mesh object created from the extracted mesh data
	return {vertices, indices};
}

void ResourceManager::processMaterials(const aiScene* scene, MaterialLoadContext& materialLoadCtx) {
	// process materials
	for (const auto& matID: materialLoadCtx.materialsToLoad) {
		const aiMaterial* material = scene->mMaterials[matID];

		for (const auto& type: textureTypes) {
			TextureLoadRequest req{.type = type, .materialID = matID};
			loadMaterialTextures(material, req, materialLoadCtx);
		}
	}
}

void ResourceManager::loadMaterialTextures(const aiMaterial* mat, const TextureLoadRequest& req, MaterialLoadContext& materialLoadCtx) {
	if (!materialLoadCtx.materials.contains(req.materialID)) {
		auto flags{MaterialFlag::None};
		flags |= MaterialFlag::Castshadow;

		if (int twoSided{0};
			mat->Get(AI_MATKEY_TWOSIDED, twoSided) == AI_SUCCESS) {

			if (twoSided != 0) {
				flags |= MaterialFlag::Twosided;
			}
		}

		if (float matPBR{0.0f};
			mat->Get(AI_MATKEY_METALLIC_FACTOR, matPBR) == AI_SUCCESS ||
			mat->Get(AI_MATKEY_ROUGHNESS_FACTOR, matPBR) == AI_SUCCESS) {

			if (matPBR > 0.0f) {
				flags |= MaterialFlag::Pbr;
			}
		}

		// Only supports glTF
		float alphaCutoff{0.0f};

		if (aiString alphaMode;
			mat->Get(AI_MATKEY_GLTF_ALPHAMODE, alphaMode) == AI_SUCCESS) {
			if (std::strcmp(alphaMode.C_Str(), "OPAQUE") == 0) {
				if ((flags & MaterialFlag::Pbr) == MaterialFlag::None) {
					flags |= MaterialFlag::Opaque;
				}
			} else if (std::strcmp(alphaMode.C_Str(), "MASK") == 0) {
				if ((flags & MaterialFlag::Pbr) != MaterialFlag::None) {
					flags |= MaterialFlag::AlphaCutout;
				} else {
					flags |= MaterialFlag::Opaque | MaterialFlag::AlphaCutout;
				}
				mat->Get(AI_MATKEY_GLTF_ALPHACUTOFF, alphaCutoff);
			} else if (std::strcmp(alphaMode.C_Str(), "BLEND") == 0) {
				flags |= MaterialFlag::Blend;
			}
		}

		Material material;
		material.flags = flags;
		material.textureTarget = TextureTarget::Texture2D;
		material.alphaCutoff = alphaCutoff;
		materialLoadCtx.materials[req.materialID] = std::move(material);
	}

	auto& material = materialLoadCtx.materials[req.materialID];
	const auto reqType = fromTextureTypeToAssimp(req.type);

	for (uint32_t i = 0; i < mat->GetTextureCount(reqType); ++i) {
		aiString str;

		mat->GetTexture(reqType, i, &str);
		std::string path = materialLoadCtx.textureDir + str.C_Str();

		switch (reqType) {
			case aiTextureType_HEIGHT:
				material.flags |= MaterialFlag::HasHeightMap;
				break;
			case aiTextureType_EMISSIVE:
				material.flags |= MaterialFlag::HasEmissiveMap;
				break;
			case aiTextureType_UNKNOWN:
				materialLoadCtx.roughMetalPath = path;
				break;
			case aiTextureType_LIGHTMAP: {
				if (materialLoadCtx.roughMetalPath == path) {
					material.flags |= MaterialFlag::HasOrm;
					return;
				}
				material.flags |= MaterialFlag::HasAoMap;
				break;
			}
		}

		material.textures.emplace_back(std::move(path), req.type, nullptr);
	}
}

TextureType ResourceManager::fromAssimpToTextureType(const aiTextureType type) {
	switch (type) {
		case aiTextureType_DIFFUSE:
			return TextureType::Albedo;
		case aiTextureType_SPECULAR:
			return TextureType::Specular;
		case aiTextureType_NORMALS:
			return TextureType::Normal;
		case aiTextureType_LIGHTMAP:
			return TextureType::Ao;
		case aiTextureType_EMISSIVE:
			return TextureType::Emissive;
		case aiTextureType_UNKNOWN:
			return TextureType::Roughness_Metallic;
		case aiTextureType_HEIGHT:
			return TextureType::Height;
		default:
			break;
	}
	return {};
}

aiTextureType ResourceManager::fromTextureTypeToAssimp(const TextureType type) {
	switch (type) {
		case TextureType::Albedo:
			return aiTextureType_DIFFUSE;
		case TextureType::Specular:
			return aiTextureType_SPECULAR;
		case TextureType::Normal:
			return aiTextureType_NORMALS;
		case TextureType::Ao:
			return aiTextureType_LIGHTMAP;
		case TextureType::Emissive:
			return aiTextureType_EMISSIVE;
		case TextureType::Roughness_Metallic:
			return aiTextureType_UNKNOWN;
		case TextureType::Height:
			return aiTextureType_HEIGHT;
	}
	return {};
}
