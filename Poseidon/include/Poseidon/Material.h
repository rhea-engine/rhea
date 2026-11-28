/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef POSEIDON_MATERIAL_H
#define POSEIDON_MATERIAL_H

#include <optional>

#include "Hippios/Renderer.h"
#include "Hippios/ShaderProgram.h"
#include "Hippios/GraphicsBuffer.h"
#include <Math/Vector4.h>
#include "Shader.h"
#include <Math/Vector2.h>
#include <Math/Color.h>

namespace poseidon
{
	class Core;
	class Shader;
	class Texture;

	class Material
	{
	public:		
		Material(Core* grahpics_core);
		~Material();
		
		// set the shader
		void setShader(Shader* shader);

		// get the shader
		Shader* getShader() { return m_shader; }

		// set the draw topology
		void setTopology(int topology) { m_topology = topology; }	

		// set the current material as active material
		bool activate(int mat_buf_register, int mat_buf_register_vs = 0, hippios::WindingOrder front_face = hippios::WindingOrder::CLOCKWISE);

		// handle textures		
		
		// add a texture
		void addTexture(Texture* texture);
		// set texture at slot
		void setTexture(size_t slot, Texture* texture);

		// return the list of textures
		std::vector<Texture*>& getTextures() { return m_textures; }
		void setHasNormalMap(bool value)
		{
			per_mat_buf.has_normal_map = value ? 1.0f : 0.0f;
		}

		void setTextureCount(int count)
		{
			per_mat_buf.num_textures = count;
		}

		hippios::ShaderProgram* getShaderProgram();		
		
		void SetColor(int slot, const math::Color& color);
		void SetFloat(int slot, float value);
		void SetInt(int slot, int value);

		void SetFloatVS(int slot, float value); 
		void SetFloat2VS(int slot, const math::Vector2& value);		
		void SetFloat4VS(int slot, const math::Vector4& value);
		void SetIntVS(int slot, int value);
		
		void* getMaterialBuffer() { return &per_mat_buf; }
		void setMaterialVSBuffer(const void* buf);

		void setDoubleSidedLighting(bool value) { per_mat_buf.double_sided = value ? 1.0f : 0.0f; }

		void setCullMode(std::optional<Shader::CullMode> cull_mode) { m_cull_mode_override = cull_mode; }

		void setBlendMode(BlendType blend_mode);
		BlendType getBlendMode() const { return m_blend_mode; }

	protected:
		Core* m_grahpics_core;
		Shader* m_shader;
		int m_topology;
		std::vector<Texture*> m_textures;
		char* m_mat_buffer;
		size_t m_mat_buffer_size;
		std::vector<Shader::MatBufferLayoutElement>* m_layout;
		struct MatBuffer
		{
			math::Color diffuse;
			math::Color ambient;
			math::Color specular;
			math::Color emissive;
			float shininess;
			float has_normal_map;
			int num_textures;
			float double_sided;
			float roughness;
			float metallic;
			float blend_mode;
			float alpha_cutoff;
		} per_mat_buf;
		hippios::GraphicsBuffer* m_material_buffer;
		// VS Buffer
		char* m_mat_buffer_vs;
		size_t m_mat_buffer_size_vs;
		std::vector<Shader::MatBufferLayoutElement>* m_layout_vs;
		hippios::GraphicsBuffer* m_material_buffer_vs;
		bool m_mat_buf_vs_dirty;
		std::optional<Shader::CullMode> m_cull_mode_override;
		BlendType m_blend_mode = BlendType::Opaque;
	};
}

#endif // !POSEIDON_MATERIAL_H
