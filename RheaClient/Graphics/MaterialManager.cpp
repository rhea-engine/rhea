/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Poseidon/Material.h"
#include "Poseidon/Shader.h"
#include <Poseidon/Texture.h>

#include <Rhea/Resources/TextResource.h>
#include <Rhea/Event.h>

#include <Rhea/Core/Material.h>
#include <RheaClient/Graphics/MaterialManager.h>
#include <RheaClient/Graphics/Texture.h>
#include <Psio/Log.h>
#include <Rhea/Core/Shader.h>
#include <RheaClient/Graphics/GraphicsService.h>
#include <algorithm>

namespace rhea::client {
	static hippios::InputLayoutFormat ConvertVertexFormat(const rhea::VertexAttribute& a)
	{
		if (a.element_size == 4 && a.element_count == 2)
			return hippios::InputLayoutFormat::R32G32_FLOAT;
		if (a.element_size == 4 && a.element_count == 3)
			return hippios::InputLayoutFormat::R32G32B32_FLOAT;
		if (a.element_size == 4 && a.element_count == 4) {
			if (a.type == rhea::VertexAttributeType::JOINTS)
				return hippios::InputLayoutFormat::R32G32B32A32_UINT; // if joints are really uint32
			return hippios::InputLayoutFormat::R32G32B32A32_FLOAT;
		}
		if (a.element_size == 2 && a.element_count == 4 && a.type == rhea::VertexAttributeType::JOINTS)
			return hippios::InputLayoutFormat::R16G16B16A16_UINT;

		return hippios::InputLayoutFormat::FORMAT_UNKNOWN;
	}

	poseidon::Shader* GraphicsMaterialManager::EnsurePoseidonShader(poseidon::Core* core, rhea::Material* material_res, rhea::Shader* shader_res)
	{
		if (!material_res || !shader_res)
			return nullptr;

		// Prefer the explicitly assigned shader resource. A runtime-created
		// material does not necessarily have a serialized "shader" value.
		std::string shader_name = shader_res->getPathName();
		if (shader_name.empty())
			shader_name = material_res->getValueString("shader", "standard");
		if (shader_name.empty()) {
			LOG(LOG_ERROR) << "EnsurePoseidonShader: material has empty shader name";
			return nullptr;
		}

		if (m_service->usesBuiltInShadersOnly() && !m_service->isBuiltInShader(shader_res)) {
			LOG(LOG_ERROR) << "Shader is not registered as built-in: " << shader_res->getPathName();
			return nullptr;
		}

		poseidon::Shader* shader = core->getShader(shader_name);
		if (shader)
			return shader;

		// shader not yet defined in core - search from resources and create the shader		
		auto backend = core->getRendererBackend();

		rhea::TextResource* vs_res = nullptr;
		rhea::TextResource* fs_res = nullptr;
		rhea::ShaderBackend shader_backend = rhea::ShaderBackend::Unknown;

		if (backend == "d3d11") {
			vs_res = shader_res->getShaderCode(rhea::ShaderBackend::D3D11, rhea::ShaderStage::Vertex);
			fs_res = shader_res->getShaderCode(rhea::ShaderBackend::D3D11, rhea::ShaderStage::Fragment);
			shader_backend = rhea::ShaderBackend::D3D11;

		}
		else if (backend == "opengl") {
			vs_res = shader_res->getShaderCode(rhea::ShaderBackend::OpenGL, rhea::ShaderStage::Vertex);
			fs_res = shader_res->getShaderCode(rhea::ShaderBackend::OpenGL, rhea::ShaderStage::Fragment);
			shader_backend = rhea::ShaderBackend::OpenGL;
		}

		if (!vs_res || !fs_res) {
			LOG(LOG_ERROR) << "GraphicsMaterialManager::EnsurePoseidonShader: Shader code not found for backend \"" << backend << "\" shader: \"" << shader_name << "\"";
			return nullptr;
		}

		char* vs_buf = nullptr;
		size_t vs_len = 0;
		vs_res->getRaw(&vs_buf, &vs_len);

		char* fs_buf = nullptr;
		size_t fs_len = 0;
		fs_res->getRaw(&fs_buf, &fs_len);

		if (!vs_buf || !vs_len || !fs_buf || !fs_len) {
			LOG(LOG_ERROR) << "EnsurePoseidonShader: Empty shader source for '" << shader_name << "'";
			return nullptr;
		}

		poseidon::ShaderProgramSourceDesc desc;
		desc.vertexSource = reinterpret_cast<const unsigned char*>(vs_buf);
		desc.vertexSourceLength = vs_len;
		desc.pixelSource = reinterpret_cast<const unsigned char*>(fs_buf);
		desc.pixelSourceLength = fs_len;
		desc.vertexEntry = shader_res->getEntryPoint(shader_backend, rhea::ShaderStage::Vertex);
		desc.pixelEntry = shader_res->getEntryPoint(shader_backend, rhea::ShaderStage::Fragment);
		for (const auto& texSlot : shader_res->getTextureSlots()) {
			desc.sampler_bindings.push_back({ texSlot.shaderName, texSlot.slot });
		}

		shader = core->createShader(shader_name);
		if (!shader->loadFromSourceDesc(desc)) {
			LOG(LOG_ERROR) << "EnsurePoseidonShader: Could not compile shader '" << shader_name 
			               << "' (resource: " << shader_res->getPathName() << ")";
			return nullptr;
		}

		// set transparency
		if (shader_res)
			shader->setAlphaBlending(shader_res->getAlphaBlending());

		// set stencil testing
		if (shader_res) {
			shader->setStencilTest(shader_res->getDepthStencilState());

			// cull mode
			std::string cull_mode = shader_res->getValueString("cull_mode", "back");
			if (cull_mode == "none") {
				shader->setCullMode(poseidon::Shader::CullMode::NONE);
			}
			else if (cull_mode == "front") {
				shader->setCullMode(poseidon::Shader::CullMode::FRONT);
			}
			else {
				shader->setCullMode(poseidon::Shader::CullMode::BACK);
			}
		}

		// set depth testing
		if (shader_res) {
			shader->setDepthTest(shader_res->getDepthTest());
			shader->setDepthWrite(shader_res->getDepthWrite());
		}

		// sampler state
		std::string sampler_name = shader_res->getValueString("sampler", "linear");
		hippios::SamplerState* sampler = core->getSamplerState(sampler_name);
		shader->setSamplerState(sampler);

		// set topology
		std::string topology = shader_res->getValueString("topology", "triangle_list");
		if (topology == "triangle_list") {
			shader->setTopologyType(poseidon::Shader::TopologyType::TRIANGLE_LIST);
		}
		else if (topology == "line_list") {
			shader->setTopologyType(poseidon::Shader::TopologyType::LINE_LIST);
		}
		else if (topology == "point_list") {
			shader->setTopologyType(poseidon::Shader::TopologyType::POINT_LIST);
		}
		else {
			LOG(LOG_WARNING) << "EnsurePoseidonShader: Unknown topology type '" << topology << "' for shader '" << shader_name << "', defaulting to triangle list";
			shader->setTopologyType(poseidon::Shader::TopologyType::TRIANGLE_LIST);
		}

		// input layout
		std::vector<poseidon::VertexInputAttribute> input_elements;
		const auto& src_layout = shader_res->getVertexLayout();

		for (size_t i = 0; i < src_layout.size(); ++i) {
			const auto& a = src_layout[i];

			poseidon::VertexInputAttribute e;
			e.semantic = a.name;
			e.semanticIndex = 0;
			e.location = (a.location >= 0) ? static_cast<uint32_t>(a.location) : 0;
			e.format = ConvertVertexFormat(a);
			e.inputSlot = 0;
			e.alignedByteOffset = static_cast<uint32_t>(a.offset);
			e.perInstance = false;
			e.instanceStepRate = 0;

			input_elements.push_back(e);
		}

		shader->setInputLayout(
			input_elements,
			{ hippios::InputBindingDesc{ 0, (uint32_t)shader_res->getVertexSize(), 0 } }
		);		
		// material buffer layout
		std::string light_type = shader_res->getValueString("light_type", "none");
		if (light_type == "vertex") {
			// for now only the default layout is supported
			std::vector<poseidon::Shader::MatBufferLayoutElement> elements;
			elements = {
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "DIFFUSE", 0, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "AMBIENT", 16, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "SPECULAR", 32, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "EMISSIVE", 48, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "SHININESS", 64, sizeof(float) }
			};
			size_t base_offset = 80; // 16 + 16 + 16 + 16 + 4 (3*4 internal) = 80
			if (shader_res->getNumInputSlots() > 5) {
				if (shader_res->getInputSlotId("ROUGHNESS") >= 0) {
					elements.push_back({ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "ROUGHNESS", base_offset, sizeof(float) });
				}
				if (shader_res->getInputSlotId("METALLIC") >= 0) {
					elements.push_back({ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "METALLIC", base_offset + sizeof(float), sizeof(float) });
				}
				if (shader_res->getInputSlotId("ALPHA_CUTOFF") >= 0) {
					elements.push_back({ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "ALPHA_CUTOFF", base_offset + 3 * sizeof(float), sizeof(float) });
				}
				// TODO: add support for other material slots (iterate over shader_res->getInputSlotNames() and add to elements)
			}
			shader->setMatBufLayout(elements);
		}
		else if (shader_res->getNumInputSlots()) {
			// TODO: really set the elements (not copy from light)
			std::vector<poseidon::Shader::MatBufferLayoutElement> elements;
			elements = {
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "BaseColor", 0, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "DIFFUSE", 16, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "SPECULAR", 32, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::VECTOR4, "EMISSIVE", 48, sizeof(math::Vector4) },
				{ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "SHININESS", 64, sizeof(float) },
				{ poseidon::Shader::MatBufferLayoutElementType::FLOAT, "NumTextures", 68, sizeof(int) }
			};

			shader->setMatBufLayout(elements);
		}
		// add vertex shader material buffer
		if (shader_res->getNumInputSlotsVS()) {
			std::vector<poseidon::Shader::MatBufferLayoutElement> elements;
			std::vector<std::string> material_names = shader_res->getInputSlotNamesVS();
			size_t size = 0;
			for (auto& name : material_names) {
				rhea::Shader::InputSlot* slot = shader_res->getInputSlotVS(name);
				elements.push_back({ poseidon::Shader::MatBufferLayoutElementType::VECTOR2, name, size, sizeof(math::Vector2) });
				size += sizeof(math::Vector2);
			}
			shader->setMatBufLayoutVS(elements);
		}

		shader->setEnvironmentSlot(shader_res->getTextureSlotId("ENVIRONMENT"));
		const int brdf_lut_slot = shader_res->getTextureSlotId("BRDF_LUT");
		if (brdf_lut_slot >= 0)
			shader->setBrdfLut(brdf_lut_slot, m_service->getBrdfLut());

		// compute the shader
		shader->finalize();

		return shader;
	}

	bool GraphicsMaterialManager::Ensure(poseidon::Core* core, rhea::Unit* unit)
	{
		return true;
	}
	
	bool GraphicsMaterialManager::FillPoseidonMaterial(poseidon::Core* core, rhea::Material* material_res, poseidon::Material* out_mat, bool fresh_build)
	{
		if (!core || !material_res || !out_mat) return false; 
		
		// add the shader
		rhea::Shader* shader_res = material_res->getShader();
		if (!shader_res) {
			LOG(LOG_ERROR) << "FillPoseidonMaterial: no shader resource";
			return false;
		}
		
		poseidon::Shader* shader = EnsurePoseidonShader(core, material_res, shader_res);
		if (!shader) return false;

		// Only setShader if actually changed (because setShader reallocates buffers)
		if (out_mat->getShader() != shader) {
			out_mat->setShader(shader);
		}

		const bool has_cull_override = material_res->hasDoubleSidedOverride();
		const bool double_sided = has_cull_override && material_res->isDoubleSided();
		std::optional<poseidon::Shader::CullMode> cull_mode;
		if (has_cull_override)
			cull_mode = double_sided ? poseidon::Shader::CullMode::NONE : poseidon::Shader::CullMode::BACK;
		out_mat->setCullMode(cull_mode);
		out_mat->setDoubleSidedLighting(double_sided);
		
		// now add the material properties
		std::string light_type = shader_res->getValueString("light_type", "none");
		std::vector<std::string> props = shader_res->getInputSlotNames();
		if (props.size()) {
			for (auto it = props.begin(); it != props.end(); ++it) {
				math::Color color;
				int slot_res = shader_res->getInputSlotId(*it);
				if (slot_res < 0)
					continue;
				color = material_res->getColor(slot_res);
				int slot = out_mat->getShader()->getMatBufLayoutMap(*it);
				if (slot != -1)
					out_mat->SetColor(slot, color);
			}
			int slot_res = shader_res->getInputSlotId("SHININESS");
			if (slot_res >= 0) {
				int slot = out_mat->getShader()->getMatBufLayoutMap("SHININESS");
				if (slot != -1)
					out_mat->SetFloat(slot, material_res->getFloat(slot_res));
			}
			slot_res = shader_res->getInputSlotId("ROUGHNESS");
			if (slot_res >= 0) {
				int slot = out_mat->getShader()->getMatBufLayoutMap("ROUGHNESS");
				if (slot != -1)
					out_mat->SetFloat(slot, material_res->getFloat(slot_res));
			}
			slot_res = shader_res->getInputSlotId("METALLIC");
			if (slot_res >= 0) {
				int slot = out_mat->getShader()->getMatBufLayoutMap("METALLIC");
				if (slot != -1)
					out_mat->SetFloat(slot, material_res->getFloat(slot_res));
			}
			slot_res = shader_res->getInputSlotId("ALPHA_CUTOFF");
			if (slot_res >= 0) {
				int slot = out_mat->getShader()->getMatBufLayoutMap("ALPHA_CUTOFF");
				if (slot != -1)
					out_mat->SetFloat(slot, material_res->getFloat(slot_res));
			}
		}
		if (material_res->getBlendMode() == rhea::BlendType::Opaque) {
			out_mat->setBlendMode(poseidon::BlendType::Opaque);
		}
		else if (material_res->getBlendMode() == rhea::BlendType::Mask) {
			out_mat->setBlendMode(poseidon::BlendType::Mask);
		}
		else if (material_res->getBlendMode() == rhea::BlendType::Blend) {
			out_mat->setBlendMode(poseidon::BlendType::Blend);
		}

		// vs props
		std::vector<std::string> material_names = shader_res->getInputSlotNamesVS();
		for (auto& name : material_names) {
			rhea::Shader::InputSlot* slot = shader_res->getInputSlotVS(name);
			// TODO implement other types
			if (slot->type == rhea::Shader::InputType::kVector2) {
				math::Vector2 v2 = material_res->getFloat2VS(slot->slot_id);
				int poseidon_slot = out_mat->getShader()->getMatBufLayoutMapVS(name);
				out_mat->SetFloat2VS(poseidon_slot, v2);
				//out_mat->SetFloat2VS(poseidon_slot, math::Vector2(2.0f,2.0f));
			}
		}

		// ---- textures ----
		const auto& textures = material_res->getTextures();

		int realTextureCount = 0;

		const auto& texture_slots = shader_res->getTextureSlots();

		for (size_t slot = 0; slot < textures.size(); ++slot) {
			ImageResource* image = textures[slot];

			if (image)
				++realTextureCount;

			const auto desc = std::find_if(texture_slots.begin(), texture_slots.end(), [slot](const auto& entry) {
					return entry.slot >= 0 && static_cast<std::size_t>(entry.slot) == slot;
				});

			const ColorSpace color_space = desc != texture_slots.end() ? desc->colorSpace : ColorSpace::Linear;

			poseidon::Texture* texture = image
				? m_service->textureCache().getPoseidonTexture(core, image, color_space)
				: m_service->getWhiteFallbackTexture();

			out_mat->setTexture(slot, texture);
		}

		const int normalSlot = shader_res->getTextureSlotId("NORMALMAP");

		const bool hasNormalMap =
			normalSlot >= 0 &&
			static_cast<size_t>(normalSlot) < textures.size() &&
			textures[normalSlot] != nullptr;

		out_mat->setHasNormalMap(hasNormalMap);
		out_mat->setTextureCount(realTextureCount);

		// register handlers
		//unit->registerEventHandler("delete", this, std::bind(&GraphicsMaterialManager::onItemDelete, this, std::placeholders::_1, std::placeholders::_2));
		//unit->registerEventHandler("update", std::bind(&GraphicsMaterialManager::onUpdate, gmat, std::placeholders::_1, std::placeholders::_2));

		return true;
	}
	
	bool GraphicsMaterialManager::onItemDelete(rhea::Event* ev, rhea::Unit* unit)
	{		
		return false;
	}
}
