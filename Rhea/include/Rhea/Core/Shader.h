/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_SHADER_H
#define RHEA_SHADER_H

#include <Rhea/Unit.h>
#include <Rhea/Resources/TextResource.h>
#include <Rhea/Resources/VertexAttribute.h>

namespace rhea
{
	enum class ShaderBackend
	{
		Unknown,
		D3D11,
		OpenGL
	};

	enum class ShaderStage
	{
		Vertex,
		Fragment
	};

	enum class ColorSpace
	{
		Linear,
		Srgb
	};

	struct TextureSlotDesc
	{
		std::string propertyName;   // e.g. "BASECOLOR"
		std::string shaderName;     // e.g. "BaseColorTexture"
		int slot = 0;              
		ColorSpace colorSpace = ColorSpace::Linear;
		bool is_internal = false; // true if this texture is used internally by the shader and not exposed to the material
	};

	class Shader : public Unit
	{
		RECLASS(Shader, Unit, "//rhea/shader")
	public:
		Shader(std::string name, std::string type_name) :
			m_alpha_blending(false),
			m_wvp(false),
			m_num_input_slots(0),
			m_num_input_slots_vs(0),
			m_num_texture_slots(0),
			m_vertex_size(-1),
			m_vertex_elements(-1),
			m_depth_test(true),
			m_depth_write(true),
			Unit(name, type_name)
		{}

		enum class InputType {
			kFloat,
			kVector2,
			kVector4,
			kInt,
			kColor,
		};

		struct InputSlot {
			size_t slot_id;
			InputType type;
			Variant default_value;
		};

		// setup
		void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);		

		// get shader code for specified backend and stage		
		TextResource* getShaderCode(ShaderBackend backend, ShaderStage stage);
		std::string getEntryPoint(ShaderBackend backend, ShaderStage stage) const;
		bool hasShaderCode(ShaderBackend backend, ShaderStage stage) const;

		// stencil/depth testing		
		void setDepthStencilState(std::string test_name) { m_depth_stencil_state = test_name; }
		std::string getDepthStencilState() { return m_depth_stencil_state; }

		// alpha blending
		bool getAlphaBlending() { return m_alpha_blending; }
		void setAlphaBlending(bool value) { m_alpha_blending = value; }

		// depth test
		bool getDepthTest() { return m_depth_test; }
		void setDepthTest(bool value) { m_depth_test = value; }

		// depth write
		bool getDepthWrite() { return m_depth_write; }
		void setDepthWrite(bool value) { m_depth_write = value; }

		// vertex layout
		std::vector<VertexAttribute>& getVertexLayout() { return m_vertex_layout; }

		// get input slot id by name
		int getInputSlotId(const std::string& name)
		{
			const auto* slot = getInputSlot(name);
			return slot ? static_cast<int>(slot->slot_id) : -1;
		}

		// get input slot id by name
		InputSlot* getInputSlot(std::string name) { if (m_input_slots.find(name) != m_input_slots.end()) return &m_input_slots[name]; else return nullptr; }
		const InputSlot* getInputSlot(const std::string& name) const { auto it = m_input_slots.find(name); return it != m_input_slots.end() ? &it->second : nullptr; }

		// get max input slot
		int getNumInputSlots() const { return m_num_input_slots; }

		// get id names of input slots
		std::vector<std::string>& getInputSlotNames() { return m_property_names; }
		const std::vector<std::string>& getInputSlotNames() const { return m_property_names; }

		// get input slot for VS by name
		InputSlot* getInputSlotVS(std::string name) { if (m_input_slots_vs.find(name) != m_input_slots_vs.end()) return &m_input_slots_vs[name]; else return nullptr; }		
		const InputSlot* getInputSlotVS(const std::string& name) const { auto it = m_input_slots_vs.find(name); return it != m_input_slots_vs.end() ? &it->second : nullptr; }

		// get max input slot
		size_t getNumInputSlotsVS() const { return m_num_input_slots_vs; }

		// get id names of input slots
		std::vector<std::string>& getInputSlotNamesVS() { return m_property_names_vs; }
		const std::vector<std::string>& getInputSlotNamesVS() const { return m_property_names_vs; }

		// get texture input slot id by name
		int getTextureSlotId(std::string name) {
			for (const auto& desc : m_texture_slot_descs) {
				if (desc.propertyName == name)
					return desc.slot;
			}
			return -1;
		}

		// get max texture input slot
		int getNumTextureSlots() const { return m_num_texture_slots; }

		// get vertex size for input layout
		int getVertexSize();

		// get vertex element count for input layout
		int getVertexElements();

		// get texture slot descriptions
		const std::vector<TextureSlotDesc>& getTextureSlots() const { return m_texture_slot_descs; }

		static bool normalizeMaterialInputValue(Shader::InputType type, const Variant& value, Variant& normalized);

		static void initializeType(simpleparser::Type* type);

	protected:
		Shader::InputSlot createInputSlot(size_t id, const std::string& name, Shader::InputType fallback_type);
		void setupRenderState();
		void buildVertexLayout();
		void buildMaterialLayout();

		static Variant getDefaultMaterialInputValue(Shader::InputType type);
		static bool normalizeFloat(const Variant& value, float& normalized);
		static bool normalizeInt(const Variant& value, int& normalized);

		std::string m_depth_stencil_state;
		bool m_alpha_blending;
		bool m_depth_test;
		bool m_depth_write;
		bool m_wvp;
		// vertex layout as a vector of element length
		std::vector<VertexAttribute> m_vertex_layout;
		// material input slot ids
		std::map<std::string, InputSlot> m_input_slots;
		int m_num_input_slots;
		std::vector<std::string> m_property_names;
		// material input slot for vertex shader
		std::map<std::string, InputSlot> m_input_slots_vs;
		size_t m_num_input_slots_vs;
		std::vector<std::string> m_property_names_vs;

		int m_num_texture_slots;

		// vertex size cache
		int m_vertex_size;
		// vertex element count cache
		int m_vertex_elements;

		// texture slot descriptions
		std::vector<TextureSlotDesc> m_texture_slot_descs;

		Ref<TextResource> m_shader_code_hlsl; // fallback
		Ref<TextResource> m_shader_code_hlsl_vs;
		Ref<TextResource> m_shader_code_hlsl_fs;
		Ref<TextResource> m_shader_code_glsl_vs;
		Ref<TextResource> m_shader_code_glsl_fs;
		Ref<TextResource> m_code; // fallback if no hlsl or glsl code is provided
	};
}

#endif // !RHEA_SHADER_H
