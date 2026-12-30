/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Rhea/Core/Material.h"
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Psio/Log.h>
#include <Rhea/Resources/ImageResource.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Core/Shader.h>
#include <algorithm>
#include <cctype>

namespace rhea
{
	void Material::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		Unit::setup(app, attributes, values);

		if (m_shader_ref.empty())
			m_shader_ref.setId(getValueString("shader", "//rhea/shaders/standard"));

		// add all referenced textures (starting with "texture_") and value is not empty
		for (const auto& [key, value] : m_values) {
			if (key.compare(0, 8, "texture_") != 0 || value.toString().empty())
				continue;

			std::string texture_key = key;
			std::transform(
				texture_key.begin(), texture_key.end(), texture_key.begin(),
				[](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (!texture_key.empty()) {
				m_texture_refs[texture_key].setId(value.toString());
				m_texture_refs[texture_key].setBasePath(m_attributes["basepath"]);
			}
		}
	}

	void Material::initializeType(simpleparser::Type* type)
	{
		registerResourceProperty(type, "shader", &Material::m_shader_ref, ResourceUsage::Load);
	}

	void Material::resolveReferences(const std::string& context_root, const std::string& source_root)
	{
		Unit::resolveReferences(context_root, source_root);
		const ResourceContext context{ context_root, source_root };
		for (auto& [key, value] : m_texture_refs) {
			if (!value.empty())
				normalizeReference(value, context);
		}
	}

	std::vector<Unit::ResourceReference> Material::getReferences()
	{
		std::vector<ResourceReference> refs = Unit::getReferences();
		
		// add all referenced textures 
		for (const auto& [key, value] : m_texture_refs) {
			refs.push_back({ key, value.id()});
		}
		return refs;
	}

	Material* Material::Clone() const
	{
		auto* result = new Material(m_pathname);

		result->setup(m_app, m_attributes, m_values);
		result->setOrigin(ComponentOrigin::Runtime);

		result->m_shader_ref = m_shader_ref;
		result->m_texture_refs = m_texture_refs;
		result->m_shader = m_shader;
		result->m_double_sided = m_double_sided;
		result->m_has_double_sided_override = m_has_double_sided_override;

		result->m_textures = m_textures;

		result->m_colors = m_colors;
		result->m_float2s = m_float2s;
		result->m_floats = m_floats;
		result->m_ints = m_ints;

		result->m_colors_vs = m_colors_vs;
		result->m_float2s_vs = m_float2s_vs;
		result->m_floats_vs = m_floats_vs;
		result->m_ints_vs = m_ints_vs;

		return result;
	}

	void Material::instanceSetup(Component* source, Component* target, InstantiationContext& context)
	{
		Unit::instanceSetup(source, target, context);

		const auto* source_material = doCast<Material>(source);
		auto* target_material = doCast<Material>(target);

		target_material->m_texture_refs = source_material->m_texture_refs;
		target_material->m_double_sided = source_material->m_double_sided;
		target_material->m_has_double_sided_override = source_material->m_has_double_sided_override;
	}

	void Material::applyInputSlotValue(const Shader::InputSlot& slot, const Variant& value, bool vertex_shader)
	{
		if (value.isNull())
			return;

		switch (slot.type) {
		case Shader::InputType::kVector4:
			if (value.isArray() &&
				(value.size() == 3 || value.size() == 4)) {

				float x = value[0].toFloat();
				float y = value[1].toFloat();
				float z = value[2].toFloat();
				float w = value.size() == 4	? value[3].toFloat() : 1.0f;

				if (vertex_shader)
					setColorVS(slot.slot_id, math::Vector4(x, y, z, w));
				else
					setColor(slot.slot_id, math::Color(x, y, z, w));
			}
			break;

		case Shader::InputType::kVector2:
			if (value.isArray() && value.size() == 2) {
				math::Vector2 v(value[0].toFloat(),value[1].toFloat());

				if (vertex_shader)
					setFloat2VS(slot.slot_id, v);
				else
					setFloat2(slot.slot_id, v);
			}
			break;

		case Shader::InputType::kFloat:
			if (vertex_shader)
				setFloatVS(slot.slot_id, value.toFloat());
			else
				setFloat(slot.slot_id, value.toFloat());
			break;

		case Shader::InputType::kInt:
			if (vertex_shader)
				setIntVS(slot.slot_id, value.toInt());
			else
				setInt(slot.slot_id, value.toInt());
			break;
		}
	}

	void Material::ready()
	{
		Unit::ready();

		if (!m_shader_ref.empty()) {
			// find the shader by id
			Shader* shader = m_app->getUnitTree()->resolve(m_shader_ref);
			if (!shader) {
				LOG(LOG_ERROR) << "shader not found: " << m_shader_ref.id();
				return;
			}

			setShader(shader);
		}

		// try to fill input slots of shader
		
		// first ps stage
		if (!m_shader) {
			LOG(LOG_ERROR) << "shader not set for material: " << getPathName();
			return;
		}
		auto slot_names = m_shader->getInputSlotNames();
		for (auto& slot_name : slot_names) {
			std::string key = slot_name;
			// use lowercase for key
			std::transform(key.begin(), key.end(), key.begin(), ::tolower);
			if (m_values.find(key) != m_values.end()) {
				Variant value = m_values[key];
				Shader::InputSlot* slot = m_shader->getInputSlot(slot_name);
				if (!slot) {
					LOG(LOG_WARNING) << "shader input slot not found for: " << slot_name;
					continue;
				}
				applyInputSlotValue(*slot, value, false);
			}
		}

		// the vs stage

		slot_names = m_shader->getInputSlotNamesVS();
		for (auto& slot_name : slot_names) {
			std::string key = slot_name;
			// use lowercase for key
			std::transform(key.begin(), key.end(), key.begin(), ::tolower);
			if (m_values.find(key) != m_values.end()) {
				Variant value = m_values[key];
				Shader::InputSlot* slot = m_shader->getInputSlotVS(slot_name);
				if (!slot) {
					LOG(LOG_WARNING) << "shader input slot not found for: " << slot_name;
					continue;
				}
				applyInputSlotValue(*slot, value, true);
			}
		}

		// handle textures

		for (const auto& desc : m_shader->getTextureSlots()) {
			std::string key = "texture_" + desc.propertyName;
			std::transform(key.begin(), key.end(), key.begin(), ::tolower);

			const auto texture_it = m_texture_refs.find(key);
			if (texture_it == m_texture_refs.end())
				continue;

			const auto& reference = texture_it->second;
			auto* texture = m_app->getUnitTree()->resolve(reference);

			if (texture)
				setTexture(desc.slot, texture);
			else
				LOG(LOG_WARNING) << "Material texture not found: " << reference.id();
		}
	}

	void Material::setShader(Shader* shader)
	{
		if (m_shader == shader)
			return;

		m_shader = shader;

		// Reset pixel shader slots
		size_t num_slots = shader ? shader->getNumInputSlots() : 0;

		m_colors.assign(num_slots, math::Color(0, 0, 0, 0));
		m_float2s.assign(num_slots, math::Vector2(0, 0));
		m_floats.assign(num_slots, 0.0f);
		m_ints.assign(num_slots, 0);

		// Reset vertex shader slots
		size_t num_slots_vs = shader ? shader->getNumInputSlotsVS() : 0;

		m_colors_vs.assign(num_slots_vs, math::Color(0, 0, 0, 0));
		m_float2s_vs.assign(num_slots_vs, math::Vector2(0, 0));
		m_floats_vs.assign(num_slots_vs, 0.0f);
		m_ints_vs.assign(num_slots_vs, 0);

		// Reset texture slots
		m_textures.assign(shader ? shader->getNumTextureSlots() : 0, nullptr);

		if (!shader)
			return;

		// Apply pixel shader defaults
		for (const auto& name : shader->getInputSlotNames()) {
			const auto* slot = shader->getInputSlot(name);
			if (slot)
				applyInputSlotValue(*slot, slot->default_value, false);
		}

		// Apply vertex shader defaults
		for (const auto& name : shader->getInputSlotNamesVS()) {
			const auto* slot = shader->getInputSlotVS(name);
			if (slot)
				applyInputSlotValue(*slot, slot->default_value, true);
		}
	}

	void Material::setTexture(int slot, ImageResource* res)
	{ 
		if (slot < 0)
			return; 
		
		const size_t index = static_cast<size_t>(slot);

		if (index >= m_textures.size() && res) 
			m_textures.resize(index + 1, nullptr); 
		
		m_textures[index] = res;
	}

}
