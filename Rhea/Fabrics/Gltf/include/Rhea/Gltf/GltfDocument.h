/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GLTF_DOCUMENT_H
#define RHEA_GLTF_DOCUMENT_H

#include <Rhea/Unit.h>
#include <Rhea/Core/Geometry.h>
#include <Rhea/Core/SceneResource.h>

#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_INCLUDE_JSON
#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_FS
#include <fstream>
#include <stb_image.h>
#include <nlohmann/json.hpp>
#include <tiny_gltf_loader/tiny_gltf.h>
#include <Math/Vector2.h>
#include <Math/Vector3.h>
#include <Rhea/Animation/Skeleton.h>
#include <Rhea/Resources/Resource.h>
#include <Rhea/Resources/TextResource.h>
#include <Math/AABB.h>

namespace rhea
{
	class Material;
	class Shader;
	class Mesh;
	class ImageResource;

	class GltfDocument : public Resource
	{
		MECLASS(GltfDocument, Resource)
	public:
		GltfDocument(std::string name, std::string type_name) :
			m_instance(nullptr),			
			Resource(name, type_name)
		{}

		virtual ~GltfDocument()
		{}

		bool load(rhea::Mesh* mesh, int mesh_index = -1, int skin_index = -1);

		bool buildSceneDefinition(SceneResource::SceneDefinition& definition);

		Mesh* getOrCreateMesh(int mesh_index, int skin_index);

		void CreateSkeleton(int idx, Skeleton* skeleton);

		void CreateAnimations(rhea::Mesh* mesh);

		void ready() override;

		void ensureReady(ResourceLoadOptions options, InstanceHandler handler) override;
		void prepare(ResourceLoadOptions options, PrepareHandler handler) override;

		static void initializeType(simpleparser::Type* type);
		
		void SetModel(tinygltf::Model model) { m_model = model; }

		// Instantiate the scenes children to the scene given
		void Instantiate(Unit* owner);

		// set image indices
		void setImage(int idx, ImageResource* img) { m_images[idx] = img; }

		// get image by index
		ImageResource* getImage(int idx) { auto it = m_images.find(idx); if (it != m_images.end()) { return it->second; } }

		bool importMesh(int mesh_index, int skin_index, Mesh* destination, const math::Matrix4* node_to_mesh = nullptr);

	protected:
		// path to resource we will instance (if any)
		std::string m_instance_path;
		// if this is an instance this stores the link to the original
		GltfDocument* m_instance;

		tinygltf::Model m_model;

		std::vector<unsigned long> ExtractIndices(const tinygltf::Accessor& accessor);
		void HandleNode(tinygltf::Node& node, Mesh* mesh);
		bool handleNode(int node_index, const math::Matrix4& parent_to_mesh, Mesh* destination, math::AABB& bounds);
		Shader* getShader(bool skinned);
		bool createMaterials(bool skinned);

		struct MaterialSet {
			bool created = false;
			std::vector<Material*> materials;
			Material* fallback = nullptr;
		};

		MaterialSet m_static_materials;
		MaterialSet m_skinned_materials;
		
		bool m_definition_created = false;

		struct Vertex {
			math::Vector3 position;
			math::Vector3 normal;
			math::Vector3 color;
			math::Vector2 uv;
			math::Vector4 tangent;

			bool operator==(const Vertex& other) const {
				return position.equals(other.position)/* && normal.equals(other.normal)*/ && uv.equals(other.uv)/* && color.equals(other.color) */;
			}
		};

		// Images
		std::map<int, ImageResource*> m_images;		

		// Map GLTF node indices to bone indices
		std::unordered_map<int, int> m_nodeIndexToBoneIndex;

		Ref<TextResource> m_gltf_ref;
		Ref<Shader> m_shader_ref;
	};
}

#endif // !RHEA_GLTF_DOCUMENT_H
