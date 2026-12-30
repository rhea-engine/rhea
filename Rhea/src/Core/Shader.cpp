/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#define NOMINMAX
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Core/Shader.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <Psio/Log.h>

namespace rhea
{
	void Shader::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		Unit::setup(app, attributes, values);

		setupRenderState();
		buildVertexLayout();
		buildMaterialLayout();
	}

	void Shader::setupRenderState()
	{
		if (m_values.find("depth_stencil_state") != m_values.end()) {
			m_depth_stencil_state = m_values["depth_stencil_state"].toString();
		}
		else {
			m_depth_stencil_state = "default";
		}

		if (m_values.find("alpha_blending") != m_values.end()) {
			m_alpha_blending = m_values["alpha_blending"];
		}

		if (m_values.find("depth_test") != m_values.end()) {
			m_depth_test = m_values["depth_test"];
		}
		if (m_values.find("depth_write") != m_values.end()) {
			m_depth_write = m_values["depth_write"];
		}
	}

	void Shader::buildVertexLayout()
	{
		// vertex type
		std::string vertex_layout_name = getValueString("input", "short");
		if (vertex_layout_name == "short") {
			m_vertex_layout.push_back({ "POSITION", VertexAttributeType::POSITION, 4, 3, 12, 0, 0 });
			m_vertex_layout.push_back({ "TEXCOORD",VertexAttributeType::TEXCOORD, 4, 2, 8, 12, 2 });
		}
		else if (vertex_layout_name == "standard") {
			// POSITION: vec3 (3 floats), offset 0
			m_vertex_layout.push_back({ "POSITION", VertexAttributeType::POSITION, 4, 3, 12, 0, 0 });
			// NORMAL: vec3 (3 floats), offset 12
			m_vertex_layout.push_back({ "NORMAL", VertexAttributeType::NORMAL, 4, 3, 12, 12, 1 });
			// TEXCOORD: vec2 (2 floats), offset 24
			m_vertex_layout.push_back({ "TEXCOORD", VertexAttributeType::TEXCOORD, 4, 2, 8, 24, 2 });
			// TANGENT: vec4 (4 floats), offset 32
			m_vertex_layout.push_back({ "TANGENT", VertexAttributeType::TANGENT, 4, 4, 16, 32, 3 });
		}
		else if (vertex_layout_name == "skeletal") {
			// POSITION: vec3 (3 floats), offset 0
			m_vertex_layout.push_back({ "POSITION", VertexAttributeType::POSITION, 4, 3, 12, 0, 0 });
			// NORMAL: vec3 (3 floats), offset 12
			m_vertex_layout.push_back({ "NORMAL", VertexAttributeType::NORMAL, 4, 3, 12, 12, 1 });
			// TEXCOORD: vec2 (2 floats), offset 24
			m_vertex_layout.push_back({ "TEXCOORD", VertexAttributeType::TEXCOORD, 4, 2, 8, 24, 2 });
			// TANGENT: vec4 (4 floats), offset 32
			m_vertex_layout.push_back({ "TANGENT", VertexAttributeType::TANGENT, 4, 4, 16, 32, 3 });
			// JOINTS_0: uvec4 (4 unsigned integers for joint indices), offset 48
			m_vertex_layout.push_back({ "JOINTS", VertexAttributeType::JOINTS, 2, 4, 8, 48, 4 });
			// WEIGHTS_0: vec4 (4 floats for joint weights), offset 56
			m_vertex_layout.push_back({ "WEIGHTS", VertexAttributeType::WEIGHTS, 4, 4, 16, 56, 5 });
		}
		else if (vertex_layout_name == "color") {
			m_vertex_layout.push_back({ "POSITION", VertexAttributeType::POSITION, 4, 3, 12, 0, 0 });
			m_vertex_layout.push_back({ "COLOR", VertexAttributeType::COLOR, 4, 4, 16, 12, 1 });
		}
		else /* if (vertex_layout_name == "default") */ {
			m_vertex_layout.push_back({ "POSITION", VertexAttributeType::POSITION, 4, 3, 12, 0, 0 });
			m_vertex_layout.push_back({ "NORMAL", VertexAttributeType::NORMAL, 4, 3, 12, 12, 1 });
			m_vertex_layout.push_back({ "TEXCOORD", VertexAttributeType::TEXCOORD, 4, 2, 8, 24, 2 });
		}
	}

	void Shader::buildMaterialLayout()
	{
		// setup material input slots
		std::string light_type = getValueString("light_type", "none");		
		if (light_type == "vertex") {
			m_property_names = { "AMBIENT", "DIFFUSE", "SPECULAR", "SHININESS", "EMISSIVE" };
			const Variant white(std::vector<Variant>{1.f, 1.f, 1.f, 1.f});
			const Variant black(std::vector<Variant>{0.f, 0.f, 0.f, 1.f});

			m_input_slots["AMBIENT"] = { 0, InputType::kColor, white };
			m_input_slots["DIFFUSE"] = { 1, InputType::kColor, white };
			m_input_slots["SPECULAR"] = { 2, InputType::kColor, black };
			m_input_slots["SHININESS"] = { 3, InputType::kFloat, 32.0f };
			m_input_slots["EMISSIVE"] = { 4, InputType::kColor, black	};
			m_num_input_slots = 5;
		}
		if (m_values.find("material_slots_ps") != m_values.end() && m_values["material_slots_ps"].isArray()) {
			size_t base_index = m_num_input_slots;
			for (size_t i = 0; i < m_values["material_slots_ps"].size(); i++) {
				std::string slot_name = m_values["material_slots_ps"][i].toString();
				m_property_names.push_back(slot_name);			
				m_input_slots[slot_name] = createInputSlot(base_index + i, slot_name, InputType::kFloat);
				m_num_input_slots = base_index + i + 1;
			}
		}
		if (m_values.find("material_slots_vs") != m_values.end() && m_values["material_slots_vs"].isArray()) {
			size_t base_index = 0; // we have no default input slots for vertex shader, so we start at 0
			for (size_t i = 0; i < m_values["material_slots_vs"].size(); i++) {
				std::string slot_name = m_values["material_slots_vs"][i].toString();
				m_property_names_vs.push_back(slot_name);
				m_input_slots_vs[slot_name] = createInputSlot(base_index + i, slot_name, InputType::kVector2);
				m_num_input_slots_vs = base_index + i + 1;
			}
		}
		
		// setup texture slots
		std::string texture_type = getValueString("texture_type", "none");
		if (texture_type == "standard" || texture_type == "pbr") {
			const auto color_space = texture_type == "pbr" ? ColorSpace::Srgb : ColorSpace::Linear;
			m_texture_slot_descs.push_back({ "BASECOLOR", "BaseColorTexture", 0, color_space });
			m_texture_slot_descs.push_back({ "NORMALMAP", "NormalMap", 1 });
			m_texture_slot_descs.push_back({ "EMISSIVE", "EmissiveTexture", 2, color_space });
			if (texture_type == "pbr") {
				m_texture_slot_descs.push_back({ "METALLICROUGHNESS", "MetallicRoughnessTexture", 3 });
				m_texture_slot_descs.push_back({ "ENVIRONMENT", "EnvironmentMap", 4, ColorSpace::Linear, true });
				m_texture_slot_descs.push_back({ "BRDF_LUT", "BrdfLut", 5, ColorSpace::Linear, true });
			}
		}
		else if (texture_type == "terrain") {
			m_texture_slot_descs.push_back({ "BLENDMAP", "Texture0", 0 });
			m_texture_slot_descs.push_back({ "TEXTURE1", "Texture1", 1 });
			m_texture_slot_descs.push_back({ "TEXTURE2", "Texture2", 2 });
			m_texture_slot_descs.push_back({ "TEXTURE3", "Texture3", 3 });
			m_texture_slot_descs.push_back({ "TEXTURE4", "Texture4", 4 });
		}
		else if (texture_type == "skybox") {
			m_texture_slot_descs.push_back({ "BASECOLOR", "SkyMap", 0 });
		}
		else {
			// default has at least the base color
			m_texture_slot_descs.push_back({ "BASECOLOR", "BaseColorTexture", 0 });
		}
		m_num_texture_slots = (int)m_texture_slot_descs.size();
	}

	Variant rhea::Shader::getDefaultMaterialInputValue(Shader::InputType type)
	{
		switch (type) {
			case InputType::kFloat:
				return 0.0f;
			case InputType::kInt:
				return 0;
			case InputType::kVector2:
				return Variant(std::vector<Variant>{0.0f, 0.0f});
			case InputType::kVector4:
				return Variant(std::vector<Variant>{0.0f, 0.0f, 0.0f, 0.0f});
			case InputType::kColor:
				return Variant(std::vector<Variant>{0.0f, 0.0f, 0.0f, 0.0f});
		}
		return Variant();
	}

	Shader::InputSlot Shader::createInputSlot(size_t id, const std::string& name, Shader::InputType fallback_type)
	{
		std::string key = name;
		std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });

		InputType type = fallback_type;

		auto type_it = m_values.find("type_" + key);
		if (type_it != m_values.end()) {
			std::string type_key = m_values["type_" + key].toString();
			std::transform(type_key.begin(), type_key.end(), type_key.begin(), [](unsigned char c) { return std::tolower(c); });
			if (type_key == "float") {
				type = InputType::kFloat;
			}
			else if (type_key == "vector2") {
				type = InputType::kVector2;
			}
			else if (type_key == "vector4") {
				type = InputType::kVector4;
			}
			else if (type_key == "int") {
				type = InputType::kInt;
			}
			else if (type_key == "color") {
				type = InputType::kColor;
			}			
		}

		Variant default_value;

		auto default_it = m_values.find("default_" + key);
		if (default_it != m_values.end()) {
			if (!normalizeMaterialInputValue(type, default_it->second, default_value))
			{
				LOG(LOG_WARNING) << "Invalid shader input default: " << key;
				default_value = getDefaultMaterialInputValue(type);
			}
		}
		else {
			default_value = getDefaultMaterialInputValue(type);
		}

		return { id, type, default_value };
	}

	TextResource* rhea::Shader::getShaderCode(ShaderBackend backend, ShaderStage stage)
	{
		std::string key;

		if (backend == ShaderBackend::D3D11) {
			if (!m_shader_code_hlsl.empty()) {
				return m_app->getUnitTree()->resolve(m_shader_code_hlsl);
			}
			if (stage == ShaderStage::Vertex) {
				return m_app->getUnitTree()->resolve(m_shader_code_hlsl_vs);
			}
			else {
				return m_app->getUnitTree()->resolve(m_shader_code_hlsl_fs);
			}
		}
		else if (backend == ShaderBackend::OpenGL) {
			if (stage == ShaderStage::Vertex) {
				return m_app->getUnitTree()->resolve(m_shader_code_glsl_vs);
			} else {
				return m_app->getUnitTree()->resolve(m_shader_code_glsl_fs);
			}
		}

		return m_app->getUnitTree()->resolve(m_code);		
	}

	std::string rhea::Shader::getEntryPoint(ShaderBackend backend, ShaderStage stage) const
	{		
		if (backend == ShaderBackend::D3D11) {
			if (stage == ShaderStage::Vertex)
				return getValueString("vs_entry", "VShader");
			else
				return getValueString("ps_entry", "PShader");
		}
		return "";
	}

	bool Shader::hasShaderCode(ShaderBackend backend, ShaderStage stage) const
	{
		std::string key;
		if (backend == ShaderBackend::D3D11) {
			if (!m_shader_code_hlsl.empty()) {
				return true;
			}
			if (stage == ShaderStage::Vertex) {
				return !m_shader_code_hlsl_vs.empty();
			} else {
				return !m_shader_code_hlsl_fs.empty();
			}
		}
		else if (backend == ShaderBackend::OpenGL) {
			if (stage == ShaderStage::Vertex) {
				return !m_shader_code_glsl_vs.empty();
			} else {
				return !m_shader_code_glsl_fs.empty();
			}
		}
		else {
			return !m_code.empty();
		}
	}

	int Shader::getVertexSize()
	{
		// only compute if not cached
		if (m_vertex_size < 0)
		{
			m_vertex_size = 0;
			m_vertex_elements = 0;
			for (auto& attribute : m_vertex_layout) {
				m_vertex_size += attribute.size;
				m_vertex_elements += attribute.element_count;
			}
		}
			
		return m_vertex_size;
	}

	int Shader::getVertexElements()
	{
		// only compute if not cached
		if (m_vertex_size < 0) {
			int dummy = getVertexSize();
		}
		return m_vertex_elements;
	}

	bool rhea::Shader::normalizeFloat(const Variant& value, float& normalized)
	{
		const auto* type = value.getType();

		if (type != simpleparser::Type::get(simpleparser::Type::BaseType::INT) &&
			type != simpleparser::Type::get(simpleparser::Type::BaseType::FLOAT))
			return false;

		normalized = value.toFloat();

		if (!std::isfinite(normalized))
			return false;

		return true;
	}

	bool rhea::Shader::normalizeInt(const Variant& value, int& normalized)
	{
		const auto* type = value.getType();

		if (type == simpleparser::Type::get(simpleparser::Type::BaseType::INT))
		{
			const auto number = value.toInt64();

			if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max())
				return false;

			normalized = static_cast<int>(number);
			return true;
		}

		if (type == simpleparser::Type::get(simpleparser::Type::BaseType::FLOAT))
		{
			const double number = value.toFloat();

			if (!std::isfinite(number) || std::trunc(number) != number ||
				number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max())
				return false;

			normalized = static_cast<int>(number);
			return true;
		}

		return false;
	}

	bool Shader::normalizeMaterialInputValue(Shader::InputType type, const Variant& value, Variant& normalized)
	{
		switch (type)
		{
		case InputType::kFloat:
		{
			float number;
			if (normalizeFloat(value, number)) {
				normalized = Variant(number);
				return true;
			}
			return false;
		}
		case InputType::kInt:
		{
			int number;

			if (normalizeInt(value, number)) {
				normalized = Variant(number);
				return true;
			}
			return false;
		}
		case InputType::kVector2:
		case InputType::kVector4:
		case InputType::kColor:
		{
			if (!value.isArray())
				return false;

			const auto size = value.size();
			const bool vector2 = type == InputType::kVector2;

			if (vector2 && size != 2)
				return false;

			if (!vector2 && size != 3 && size != 4)
				return false;

			std::vector<Variant> components;

			for (int i = 0; i < size; ++i)
			{
				float number;
				if (!normalizeFloat(value[i], number))
					return false;

				components.emplace_back(number);
			}

			if (!vector2 && size == 3)
				components.emplace_back(1.0f);

			normalized = components;
			return true;
		}
		}
		return false;
	}

	void Shader::initializeType(simpleparser::Type* type)
	{
		registerResourceProperty(type, "code_hlsl", &Shader::m_shader_code_hlsl, ResourceUsage::Load);
		registerResourceProperty(type, "code_hlsl_vs", &Shader::m_shader_code_hlsl_vs, ResourceUsage::Load);
		registerResourceProperty(type, "code_hlsl_fs", &Shader::m_shader_code_hlsl_fs, ResourceUsage::Load);
		registerResourceProperty(type, "code_glsl_vs", &Shader::m_shader_code_glsl_vs, ResourceUsage::Load);
		registerResourceProperty(type, "code_glsl_fs", &Shader::m_shader_code_glsl_fs, ResourceUsage::Load);
		registerResourceProperty(type, "code", &Shader::m_code, ResourceUsage::Load);
	}
}
