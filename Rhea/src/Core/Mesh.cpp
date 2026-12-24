/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Rhea/Core/Mesh.h"
#include "Rhea/Application.h"
#include "Orion/ResourceStream.h"
#include "Rhea/UnitTree.h"
#include "Rhea/Resources/TextResource.h"
#include <Rhea/Core/Shader.h>
#include "Rhea/Resources/ImageResource.h"
#include "Rhea/Core/Material.h"
#include "Rhea/Resources/ResourceList.h"

#include <Psio/Log.h>
#include <Rhea/Core/Geometry.h>


namespace rhea
{
	Mesh::Mesh(const Mesh& m) :
		Unit(m),
		m_material(m.m_material),
		m_vertices(m.m_vertices),
		m_submeshes(m.m_submeshes),
		m_isDynamic(m.m_isDynamic),
		m_vertex(m.m_vertex),
		m_state(m.m_state),		
		m_material_ref(m.m_material_ref),
		m_geometry_ref(m.m_geometry_ref)
	{
	}	
	
	Material* Mesh::getDefaultMaterial()
	{
		if (m_material)
			return m_material;

		Ref<Shader> shader_ref("//rhea/shaders/standard");
		
		if (!m_app) {
			LOG(LOG_ERROR) << "Mesh: Application not set for mesh " << m_path << ". Did you call setup()?";
			return nullptr;
		}

		
		Shader* shader_res = m_app->getUnitTree()->resolve(shader_ref);
		if (!shader_res) {
			LOG(LOG_ERROR) << "Mesh: Could not find shader " << shader_ref.id() << " for mesh " << m_path;			
			return nullptr;
		}
		Material* material = new Material("default_material");		
		material->setup(m_app, getAttributes(), { { "shader", shader_ref.id() } });
		material->setShader(shader_res);
		
		material->setColor(shader_res->getInputSlotId("DIFFUSE"), math::Color(0.8f, 0.8f, 0.8f, 1.0f));		
		material->setColor(shader_res->getInputSlotId("EMISSIVE"), math::Color(0.0f, 0.0f, 0.0f, 1.0f));

		material->setOrigin(ComponentOrigin::Runtime);

		if (!addChild(material)) {
			material->destroy();
			return nullptr;
		}

		m_material = material;
		return m_material;
	}

	void Mesh::ready()
	{
		if (!m_app) {
			LOG(LOG_ERROR) << "Mesh: Application not set for mesh " << m_path << ". Did you call setup()?";
			return;
		}

		if (m_state > 1) {
			DLOG(LOG_DEBUG) << "Mesh : Already ready, skipping " << m_path;
			return;
		}
		m_state = 1; // set to preparing

		Unit::ready();

		// load using geometry (normally used for import from file)
		if (!m_geometry_ref.empty()) {
			Resource* geometry_resource = m_app->getUnitTree()->resolve(m_geometry_ref);
			if (geometry_resource) {
				auto* geometry = geometry_resource->getComponent<Geometry>();
				if (geometry) {
					geometry->load(this);
					m_state = 2;
				}
				else {
					LOG(LOG_ERROR) << "Mesh: Resource " << m_geometry_ref.id() << " is not a Geometry for mesh " << m_path;
				}
			}
			else {
				LOG(LOG_ERROR) << "Mesh: Could not find geometry " << m_geometry_ref.id() << " for mesh " << m_path;
			}
		}

		Material* override_material = nullptr;

		// if material is set explicitly we use it
		if (!m_material_ref.empty()) {
			override_material = m_app->getUnitTree()->resolve(m_material_ref);
			if (override_material)
				m_material = override_material;
		}

		for (auto& submesh : m_submeshes) {
			if (override_material)
				submesh.material = override_material;
			else if (!submesh.material)
				submesh.material = getDefaultMaterial();
		}
		
		m_state = 2; // set to ready
	}

	void Mesh::setMaterial(Material* material)
	{
		m_material = material;
		if (!m_submeshes.size())
			m_submeshes.resize(1);
		m_submeshes[0].material = material;
	}

	void Mesh::getBuffers(std::vector<vertex>& vertices, std::vector<uint32_t>& indices)
	{
		vertices = m_vertices;
		//		indices = rhea::Mesh::m_v_indices;
		if (m_submeshes.size())
			indices = m_submeshes[0].indices;
	}

	void Mesh::setBuffers(std::vector<vertex>& vertices, std::vector<uint32_t>& indices)
	{
		m_vertices = vertices;
		if (!m_submeshes.size()) {
			addSubmesh(m_material, indices);
		}
		else {
			m_submeshes[0].indices = indices;
			m_submeshes[0].material = m_material;
		}
	}

	void Mesh::setVertexBuffer(std::vector<VertexAttribute>& layout, std::unordered_map<std::string, VertexBuffer>& vertices, size_t num_vertices)
	{
		//		std::vector<VertexAttribute>& layout = m_material->getShader()->getVertexLayout();

		// get vertex sizes
		int vertex_size = 0;
		int vertex_elements = 0;
		for (auto& attribute : layout) {
			vertex_size += attribute.size;
			vertex_elements += attribute.element_count;
		}

		m_vertex.setVertexSize(vertex_size);
		size_t buf_size = 0;
		// add buffer for one vertex with vertex_elements floats
		float* raw_vertex = new float[vertex_elements];

		// iterate over vertices
		for (int j = 0; j < num_vertices; j++) {
			// iterate over attributes of input
			size_t idx = 0;
			for (auto& attribute : layout) {
				// store vertex in raw_vertex depending of attribute
				if (j < vertices[attribute.name].size()) {
					for (int i = 0; i < attribute.element_count; i++) {
						if (vertices[attribute.name][j])
							raw_vertex[(attribute.offset/sizeof(float)) + i] = vertices[attribute.name][j][i];
					}
				}
			}
			m_vertex.push_back(raw_vertex);			
		}
		delete[] raw_vertex;
	}

	void Mesh::setBuffers(std::unordered_map<std::string, VertexBuffer>& vertices, std::vector<uint32_t>& indices, size_t num_vertices)
	{
		if (!m_material) {
			LOG(LOG_ERROR) << "No main material assigned to mesh";
			return;
		}
		std::vector<VertexAttribute>& layout = m_material->getShader()->getVertexLayout();
		setVertexBuffer(layout, vertices, num_vertices);
		if (!m_submeshes.size())
			addSubmesh(m_material, indices);
		else
			m_submeshes[0].indices = indices;
	}

	void Mesh::addSubmesh(Material* material, std::vector<uint32_t>& indices)
	{
		//m_v_indices = indices;
		m_submeshes.push_back({indices, material});
	}

	void Mesh::setSubmesh(size_t idx, Material* material, std::vector<uint32_t>& indices)
	{
		if (idx >= m_submeshes.size())
			m_submeshes.resize(idx + 1);

		m_submeshes[idx] = { indices, material };
	}

	void Mesh::initializeType(simpleparser::Type* type)
	{
		registerResourceProperty(type, "geometry", &Mesh::m_geometry_ref, ResourceUsage::Prepare);		
		registerResourceProperty(type, "material", &Mesh::m_material_ref, ResourceUsage::Load);
	}
}
