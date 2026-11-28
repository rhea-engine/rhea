/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Poseidon/Shader.h"
#include <cassert>
#include <Psio/Log.h>

namespace poseidon
{
	Shader::Shader(Core* core, std::string name) :
		m_grahpics_core(core),
		m_name(name),
		m_shader(nullptr),		
		m_alpha_blending(false),
		m_default_pso(nullptr),
		m_depth_stencil_state("default"),
		m_topology_type(TopologyType::TRIANGLE_LIST),
		m_matbuf_size(0),
		m_matbuf_size_vs(0),
		m_material_buffer(nullptr),
		m_matbuf_layout(),
		m_material_buffer_vs(nullptr),
		m_renderer(nullptr),
		m_sampler_state(nullptr)
	{
		m_renderer = m_grahpics_core->get_renderer();
	}

	Shader::~Shader()
	{
		if (m_shader)
			delete m_shader;		
	}

	void Shader::setInputLayout(const std::vector<VertexInputAttribute>& elements, uint32_t stride)
	{
		m_input_layout = elements;
		m_input_bindings.clear();
		m_input_bindings.push_back({ 0, stride, 0 });
	}

	void Shader::setInputLayout(const std::vector<VertexInputAttribute>& elements,
		const std::vector<hippios::InputBindingDesc>& bindings)
	{
		m_input_layout = elements;
		m_input_bindings = bindings;
	}

	bool Shader::loadFromFile(std::string filename, char* vs_entry_point, char* ps_entry_point)
	{
		hippios::ShaderProgramDesc desc;
		desc.vertexFile = filename;
		desc.vertexEntry = vs_entry_point ? vs_entry_point : "VSMain";
		desc.pixelFile = filename;
		desc.pixelEntry = ps_entry_point ? ps_entry_point : "PSMain";

		m_shader = m_renderer->createShader(desc);

		return (m_shader != nullptr);
	}

	bool Shader::loadFromBuffer(unsigned char* buf, size_t buflen, char* vs_entry_point, char* ps_entry_point)
	{
		hippios::ShaderProgramSourceDesc desc;
		desc.vertexSource = buf;
		desc.vertexSourceLength = (int)buflen;
		desc.vertexEntry = vs_entry_point ? vs_entry_point : "VSMain";

		desc.pixelSource = buf;
		desc.pixelSourceLength = (int)buflen;
		desc.pixelEntry = ps_entry_point ? ps_entry_point : "PSMain";

		m_shader = m_renderer->createShader(desc);

		return (m_shader != nullptr);
	}

	bool Shader::loadFromSourceDesc(const ShaderProgramSourceDesc& desc)
	{
		hippios::ShaderProgramSourceDesc source_desc;
		source_desc.vertexSource = desc.vertexSource;
		source_desc.vertexSourceLength = desc.vertexSourceLength;
		source_desc.vertexEntry = desc.vertexEntry;
		source_desc.pixelSource = desc.pixelSource;
		source_desc.pixelSourceLength = desc.pixelSourceLength;
		source_desc.pixelEntry = desc.pixelEntry;
		// set samplerBindings by iterating over desc.samplerBindings and converting them to hippios::ShaderSamplerBinding
		source_desc.samplerBindings.reserve(desc.sampler_bindings.size());
		for (const auto& sb : desc.sampler_bindings) {
			hippios::SamplerBindingDesc binding;
			binding.uniformName = sb.uniformName;
			binding.slot = sb.slot;
			source_desc.samplerBindings.push_back(binding);
		}		
		m_shader = m_renderer->createShader(source_desc);
		return (m_shader != nullptr);
	}

	void Shader::finalize()
	{
		m_default_pso = getOrCreatePipelineState(m_cull_mode, hippios::WindingOrder::CLOCKWISE);
	}

	std::unique_ptr<hippios::PipelineStateObject> Shader::createPipelineState(CullMode cull_mode, hippios::WindingOrder front_face, bool transparent)
	{
		//  no compiled shader program, skipping PSO creation
		if (!m_shader) {
			LOG(LOG_ERROR) << "Shader::finalize: no compiled shader program, skipping PSO creation";
			return nullptr;
		}

		hippios::PipelineStateObjectDesc pso_desc;

		// stencil state
		// start from default preset
		hippios::DepthStencilStateDesc dsDesc;
		if (!m_grahpics_core->get_renderer()->getStencilStateDesc("default", dsDesc)) {
			dsDesc = hippios::DepthStencilStateDesc{};
		}

		// apply named preset if present
		if (!m_depth_stencil_state.empty()) {
			hippios::DepthStencilStateDesc presetDesc;
			if (m_grahpics_core->get_renderer()->getStencilStateDesc(m_depth_stencil_state, presetDesc)) {
				dsDesc = presetDesc;
			}
		}
		pso_desc.depthStencilState = dsDesc;

		if (m_has_depth_test_override) {
			// override depth test enable and write mask based on shader settings, but keep other stencil state settings from the preset
			pso_desc.depthStencilState.depth_enable = m_depth_test;
		}
		if (m_has_depth_write_override) {
			pso_desc.depthStencilState.depth_write_mask =
				m_depth_write ? hippios::DepthWriteMask::DEPTH_WRITE_ALL
				: hippios::DepthWriteMask::DEPTH_WRITE_ZERO;
		}
		if (transparent) {
			pso_desc.depthStencilState.depth_enable = true;
			pso_desc.depthStencilState.depth_write_mask = hippios::DepthWriteMask::DEPTH_WRITE_ZERO;
		}

		// defaults
		pso_desc.blendState.renderTarget[0].src_blend = hippios::BlendFactor::BLEND_SRC_ALPHA;//hippios::BlendFactor::BLEND_ONE;
		pso_desc.blendState.renderTarget[0].dest_blend = hippios::BlendFactor::BLEND_INV_SRC_ALPHA;
		pso_desc.blendState.renderTarget[0].blend_op = hippios::BlendOp::BLEND_ADD;
		pso_desc.blendState.renderTarget[0].src_blend_alpha = hippios::BlendFactor::BLEND_ONE;
		pso_desc.blendState.renderTarget[0].dest_blend_alpha = hippios::BlendFactor::BLEND_ZERO;
		pso_desc.blendState.renderTarget[0].blend_op_alpha = hippios::BlendOp::BLEND_ADD;
		pso_desc.blendState.renderTarget[0].render_target_write_mask = 0x0f;
		if (m_alpha_blending || transparent) {
			pso_desc.blendState.renderTarget[0].blend_enable = true;
		}

		// front face winding order
		pso_desc.rasterizerState.front_face = front_face;

		// cull mode in raster state
		if (cull_mode == CullMode::NONE)
			pso_desc.rasterizerState.cull_mode = hippios::CullMode::NONE;
		else if (cull_mode == CullMode::FRONT)
			pso_desc.rasterizerState.cull_mode = hippios::CullMode::FRONT;
		else
			pso_desc.rasterizerState.cull_mode = hippios::CullMode::BACK;

		// topology
		switch (m_topology_type) {
		case TopologyType::TRIANGLE_LIST:
			pso_desc.primitiveTopology = hippios::PrimitiveTopology::TriangleList;
			break;
		case TopologyType::LINE_LIST:
			pso_desc.primitiveTopology = hippios::PrimitiveTopology::LineList;
			break;
		case TopologyType::POINT_LIST:
			pso_desc.primitiveTopology = hippios::PrimitiveTopology::PointList;
			break;
		}

		// shader programs
		pso_desc.shaderProgram = getShaderProgram();

		std::vector<hippios::InputLayoutElement> native_elements;
		native_elements.reserve(m_input_layout.size());

		for (const auto& e : m_input_layout) {
			hippios::InputLayoutElement native{};
			native.semantic_name = e.semantic.c_str();
			native.semantic_index = e.semanticIndex;
			native.location = e.location;
			native.format = e.format;
			native.input_slot = e.inputSlot;
			native.aligned_byte_offset = e.alignedByteOffset;
			native_elements.push_back(native);
		}

		pso_desc.inputLayout.elements = native_elements.data();
		pso_desc.inputLayout.num_elements = (int)native_elements.size();
		pso_desc.inputLayout.bindings = m_input_bindings.data();
		pso_desc.inputLayout.num_bindings = (int)m_input_bindings.size();

		return m_grahpics_core->get_renderer()->createPipelineState(pso_desc);
	}

	void Shader::setMatBufLayout(std::vector<MatBufferLayoutElement>& layout)
	{
		m_matbuf_layout = layout; 
		m_matbuf_size = 0; 
		m_matbuf_layout_map.clear();
		for (size_t i = 0; i < m_matbuf_layout.size(); i++) {
			m_matbuf_size = std::max(m_matbuf_size, layout[i].offset + layout[i].size);
			m_matbuf_layout_map[layout[i].name] = static_cast<int>(i);
		}
	}

	void Shader::setMatBufLayoutVS(std::vector<MatBufferLayoutElement>& layout)
	{
		m_matbuf_layout_vs = layout;
		m_matbuf_size_vs = 0;
		m_matbuf_layout_map_vs.clear();
		for (size_t i = 0; i < m_matbuf_layout_vs.size(); i++) {
			m_matbuf_size_vs += layout[i].size;
			m_matbuf_layout_map_vs[layout[i].name] = static_cast<int>(i);
		}
	}
	
	void Shader::activate(hippios::PipelineStateObject* pipeline_state)
	{
		auto* pso = pipeline_state ? pipeline_state : m_default_pso;
		if (!pso) {
			if (!m_activate_error_logged) {
				LOG(LOG_ERROR) << "Shader::activate: no valid pipeline state, skipping activation";
				m_activate_error_logged = true;
			}
			return;
		}
		m_grahpics_core->get_renderer()->setPipelineState(pso);
		m_grahpics_core->get_renderer()->setSampler(0, m_sampler_state, hippios::ShaderStage::Fragment);
		if (m_brdf_lut_slot >= 0) {			
			auto* sampler = m_grahpics_core->getSamplerState("bilinear");
			const int sampler_slot =
				m_renderer->getRendererBackend() == hippios::RendererBackend::D3D11 ? 1 : m_brdf_lut_slot;
			m_renderer->setSampler(sampler_slot, sampler, hippios::ShaderStage::Fragment);
		}
	}

	hippios::PipelineStateObject* Shader::getOrCreatePipelineState(Shader::CullMode cull_mode, hippios::WindingOrder front_face, bool transparent)
	{
		auto& pipeline_state = m_pipeline_states.at(static_cast<std::size_t>(cull_mode)).at(static_cast<std::size_t>(front_face)).at(static_cast<std::size_t>(transparent));
		if (!pipeline_state)
			pipeline_state = createPipelineState(cull_mode, front_face, transparent);

		return pipeline_state.get();
	}
}
