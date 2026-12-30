/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef HIPPIOS_D3D11TEXTURE_H
#define HIPPIOS_D3D11TEXTURE_H

#include <d3d11.h>

#include "Hippios/Renderer.h"
#include "Hippios/Texture.h"
#include "D3D11Renderer.h"

namespace hippios
{
	class D3D11Texture : public Texture
	{
	protected:
		D3D11Renderer* m_renderer;
		ID3D11Texture2D* m_texture = nullptr;
		ID3D11ShaderResourceView* m_shader_resource_texture_view = nullptr;
	public:
		D3D11Texture(TextureDesc& desc, Renderer* renderer);
		~D3D11Texture();
		void loadImpl(int index, unsigned int width, unsigned int height, unsigned char* image_data) override;
		bool loadCubemapFace(int mip, int faceIndex, Texture* src_texture) override;
		ID3D11ShaderResourceView* get() { return m_shader_resource_texture_view; };
		ID3D11Texture2D* getNativeTexture() const { return m_texture; }

		void generateMipmaps() override;
	};
}

#endif // ! HIPPIOS_D3D11TEXTURE_H
