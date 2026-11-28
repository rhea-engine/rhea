/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef POSEIDON_SHADER_H
#define POSEIDON_SHADER_H

#include <string>
#include <array>
#include <memory>

#include "Hippios/Renderer.h"
#include <Hippios/ShaderProgram.h>
#include <Hippios/GraphicsBuffer.h>
#include <Hippios/PipelineState.h>
#include <Hippios/SamplerState.h>
#include <Poseidon/Core.h>

namespace poseidon
{
	struct SamplerBindingDesc
	{
		std::string uniformName;
		int slot = 0;
	};

	struct ShaderProgramSourceDesc
	{
		const unsigned char* vertexSource = nullptr;
		size_t vertexSourceLength = 0;

		const unsigned char* pixelSource = nullptr;
		size_t pixelSourceLength = 0;

		std::string vertexEntry; // used by D3D11
		std::string pixelEntry;  // used by D3D11

		std::vector<SamplerBindingDesc> sampler_bindings;
	};

	struct VertexInputAttribute
	{
		std::string semantic;
		uint32_t semanticIndex = 0;
		uint32_t location = 0;
		hippios::InputLayoutFormat format = hippios::InputLayoutFormat::FORMAT_UNKNOWN;
		uint32_t inputSlot = 0;
		uint32_t alignedByteOffset = 0;
		bool perInstance = false;
		uint32_t instanceStepRate = 0;
	};

	enum class BlendType
	{
		Opaque,
		Mask,
		Blend
	};

	class Shader
	{
	public:
		enum class MatBufferLayoutElementType
		{
			NONE = 0,
			FLOAT = 1,
			VECTOR2 = 2,
			VECTOR3 = 3,
			VECTOR4 = 4,
			INT = 5,
		};

		enum class TopologyType
		{
			TRIANGLE_LIST = 0,
			LINE_LIST = 1,
			POINT_LIST = 2,
		};

		enum class CullMode {
			FRONT = 0,
			BACK = 1,
			NONE = 2
		};

		Shader(Core* core, std::string name="");
		~Shader();

		// set the vertex input layout for this shader, with a single input slot and given stride
		void setInputLayout(const std::vector<VertexInputAttribute>& elements, uint32_t stride);
		// set the vertex input layout for this shader, with multiple input slots and given bindings
		void setInputLayout(const std::vector<VertexInputAttribute>& elements,
			const std::vector<hippios::InputBindingDesc>& bindings);

		// load a shader from file returns true on success
		bool loadFromFile(std::string filename, char* vs_entry_point, char* ps_entry_point);

		// load a shader from a char buffer
		bool loadFromBuffer(unsigned char* buf, size_t buflen, char* vs_entry_point, char* ps_entry_point);

		// load a shader from description
		bool loadFromSourceDesc(const ShaderProgramSourceDesc& desc);

		// return the shader program
		hippios::ShaderProgram* getShaderProgram() { return m_shader; }

		// set alpha blending
		void setAlphaBlending(bool enable) { m_alpha_blending = enable; }

		// set stencil testing to stencil test with given name
		void setStencilTest(std::string test_name) { m_depth_stencil_state = test_name; }

		// set depth testing and writing
		void setDepthTest(bool enabled) { m_depth_test = enabled; m_has_depth_test_override = true; }
		void setDepthWrite(bool enabled) { m_depth_write = enabled; m_has_depth_write_override = true; }

		// cull mode
		void setCullMode(CullMode mode) { m_cull_mode = mode; }
		CullMode getCullMode() const { return m_cull_mode; }

		// sampler reference
		void setSamplerState(hippios::SamplerState* sampler_state) { m_sampler_state = sampler_state; }

		// setup is complete, finalize
		void finalize();

		// set the current shader as active shader
		void activate(hippios::PipelineStateObject* pipeline_state = nullptr);

		struct MatBufferLayoutElement
		{
			MatBufferLayoutElementType type;
			std::string name;
			size_t offset;
			size_t size;

			MatBufferLayoutElement(MatBufferLayoutElementType type, std::string name, size_t offset, size_t size) : type(type), name(name), offset(offset), size(size) {}
		};

		// get the layout for the PS material buffer
		std::vector<MatBufferLayoutElement>* getMatBufLayout() { return &m_matbuf_layout; }
		// add element for material buffer layoout
		void addMatBufLayoutElement(MatBufferLayoutElementType type, std::string name, size_t offset, size_t size) {
			m_matbuf_layout.push_back(MatBufferLayoutElement( type, name, offset, size ));
			m_matbuf_size = offset + size;
			m_matbuf_layout_map[name] = (int)m_matbuf_layout.size() - 1;
		}
		void setMatBufLayout(std::vector<MatBufferLayoutElement>& layout);
		size_t getMatBufSize() const { return m_matbuf_size; }
		int getMatBufLayoutMap(std::string name) { if (m_matbuf_layout_map.find(name) != m_matbuf_layout_map.end()) return m_matbuf_layout_map[name]; else return -1; }

		// get the layout for the VS material buffer
		std::vector<MatBufferLayoutElement>* getMatBufLayoutVS() { return &m_matbuf_layout_vs; }
		// add element for material buffer layoout
		void addMatBufLayoutElementVS(MatBufferLayoutElementType type, std::string name, size_t offset, size_t size) {
			m_matbuf_layout_vs.push_back(MatBufferLayoutElement(type, name, offset, size));
			m_matbuf_size_vs = offset + size;
			m_matbuf_layout_map_vs[name] = (int)m_matbuf_layout_vs.size() - 1;
		}
		void setMatBufLayoutVS(std::vector<MatBufferLayoutElement>& layout);
		size_t getMatBufSizeVS() const { return m_matbuf_size_vs; }
		int getMatBufLayoutMapVS(std::string name) { if (m_matbuf_layout_map_vs.find(name) != m_matbuf_layout_map_vs.end()) return m_matbuf_layout_map_vs[name]; else return -1; }

		void setTopologyType(TopologyType topology_type) { m_topology_type = topology_type; }
		TopologyType getTopologyType() const { return m_topology_type; }

		std::string getName() { return m_name; }

		void setEnvironmentSlot(int slot) { m_environment_slot = slot; }
		int getEnvironmentSlot() const { return m_environment_slot; }

		void setBrdfLut(int slot, Texture* brdf_lut) { m_brdf_lut_slot = slot; m_brdf_lut = brdf_lut; }
		int getBrdfLutSlot() const { return m_brdf_lut_slot; }
		Texture* getBrdfLut() const { return m_brdf_lut; }

		hippios::PipelineStateObject* getOrCreatePipelineState(
			Shader::CullMode cull_mode, 
			hippios::WindingOrder front_face = hippios::WindingOrder::CLOCKWISE,
			bool transparent = false
			);

	protected:
		std::unique_ptr<hippios::PipelineStateObject> createPipelineState(Shader::CullMode cull_mode, hippios::WindingOrder front_face, bool transparent);

		Core* m_grahpics_core;
		std::string m_name;

		std::vector<VertexInputAttribute> m_input_layout;
		std::vector<hippios::InputBindingDesc> m_input_bindings;

		hippios::Renderer* m_renderer;
		hippios::ShaderProgram* m_shader;		

		bool m_alpha_blending;
		hippios::PipelineStateObject* m_default_pso;
		using Pipeline = std::unique_ptr<hippios::PipelineStateObject>;
		std::array < std::array<std::array<Pipeline, 2>, 2>, 3> m_pipeline_states{};
		std::string m_depth_stencil_state;
		TopologyType m_topology_type;
		CullMode m_cull_mode = CullMode::BACK;
		hippios::SamplerState* m_sampler_state;
		bool m_depth_test = true;
		bool m_has_depth_test_override = false;
		bool m_depth_write = true;
		bool m_has_depth_write_override = false;

		// pixel shader material buffer
		std::vector<MatBufferLayoutElement> m_matbuf_layout;
		size_t m_matbuf_size;
		std::unordered_map<std::string, int> m_matbuf_layout_map;
		hippios::GraphicsBuffer* m_material_buffer;

		// vertex shader material buffer
		std::vector<MatBufferLayoutElement> m_matbuf_layout_vs;
		size_t m_matbuf_size_vs;
		std::unordered_map<std::string, int> m_matbuf_layout_map_vs;
		hippios::GraphicsBuffer* m_material_buffer_vs;

		bool m_activate_error_logged = false;

		int m_environment_slot = -1;
		int m_brdf_lut_slot = -1;
		Texture* m_brdf_lut = nullptr;
	};
}

#endif // !POSEIDON_SHADER_H
