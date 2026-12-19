/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <d3d11.h>
#include <algorithm>

#include "D3D11Texture.h"
#include <Psio/Log.h>

namespace hippios
{
	D3D11Texture::D3D11Texture(TextureDesc& tex_desc, Renderer* renderer) :
		Texture(tex_desc)
	{
		m_renderer = (D3D11Renderer*)renderer;

		// Create texture
		D3D11_TEXTURE2D_DESC desc;
		ZeroMemory(&desc, sizeof(desc));
		desc.Width = m_desc.width;
		desc.Height = m_desc.height;
		desc.MipLevels = tex_desc.generate_mipmaps ? 0 : tex_desc.num_mip_levels;
		desc.ArraySize = m_desc.array_size;
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		if (tex_desc.color_space == ColorSpace::Srgb)
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		if (tex_desc.generate_mipmaps || tex_desc.render_target)
			desc.BindFlags |= D3D11_BIND_RENDER_TARGET;
		desc.CPUAccessFlags = 0;

		if (m_desc.type == TextureDesc::TextureType::TEXTURE_CUBE || m_desc.type == TextureDesc::TextureType::TEXTURE_CUBE_ARRAY) {
			desc.MiscFlags |= D3D11_RESOURCE_MISC_TEXTURECUBE;			
		}
		if (tex_desc.generate_mipmaps) {
			desc.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;
		}

		// create the texture
		HRESULT hr = m_renderer->get_device()->CreateTexture2D(&desc, NULL, &m_texture);

		if (!m_texture)
			return;

		// set final texture, generated values may differ from submitted
		m_texture->GetDesc(&desc);

		// Create texture view
		D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc;
		ZeroMemory(&srv_desc, sizeof(srv_desc));
		srv_desc.Format = desc.Format;
		if (m_desc.type == TextureDesc::TextureType::TEXTURE_2D || m_desc.type == TextureDesc::TextureType::TEXTURE_2D_ARRAY)
			srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		else if (m_desc.type == TextureDesc::TextureType::TEXTURE_CUBE || m_desc.type == TextureDesc::TextureType::TEXTURE_CUBE_ARRAY)
			srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
		else {
			printf("Texture type not supported\n");
			return;
		}
		srv_desc.Texture2D.MostDetailedMip = 0;
		srv_desc.Texture2D.MipLevels = desc.MipLevels;
		hr = m_renderer->get_device()->CreateShaderResourceView(m_texture, &srv_desc, &m_shader_resource_texture_view);
	}

	D3D11Texture::~D3D11Texture()
	{
		if (m_texture)
			m_texture->Release();
		if (m_shader_resource_texture_view)
			m_shader_resource_texture_view->Release();
	}

	void D3D11Texture::loadImpl(int index, unsigned int width, unsigned int height, unsigned char* image_data)
	{
		if (!width || !height || !image_data)
		{
			return;
		}

		if (!m_texture) {
			return;			
		}

		unsigned int rowPitch = width * 4;

		D3D11_TEXTURE2D_DESC desc;
		m_texture->GetDesc(&desc);
		UINT dest_index = D3D11CalcSubresource(0, index, desc.MipLevels);

		D3D11_BOX destBox;
		destBox.left = (UINT)0;
		destBox.right = (UINT)(0 + width);
		destBox.top = (UINT)0;
		destBox.bottom = (UINT)(0 + height);
		destBox.front = 0;
		destBox.back = 1; 
		m_renderer->get_device_context()->UpdateSubresource(m_texture, dest_index, &destBox, image_data, rowPitch, 0);
	}

	bool D3D11Texture::loadCubemapFace(int mip, int face_index, Texture* src_texture)
	{
		D3D11Texture* source_texture = static_cast<D3D11Texture*>(src_texture);

		if (!source_texture || !m_texture || !m_shader_resource_texture_view || !source_texture->m_texture) {
			return false;
		}
		
		// Ensure that both textures are created with the same dimensions and formats.
		D3D11_TEXTURE2D_DESC destDesc, srcDesc;
		m_texture->GetDesc(&destDesc);
		source_texture->m_texture->GetDesc(&srcDesc);

		if (mip < 0 || static_cast<UINT>(mip) >= destDesc.MipLevels ||
			face_index < 0 || static_cast<UINT>(face_index) >= destDesc.ArraySize)
			return false;

		const UINT mip_width = (std::max)(1u, destDesc.Width >> mip);
		const UINT mip_height = (std::max)(1u, destDesc.Height >> mip);
		if (mip_width != srcDesc.Width || mip_height != srcDesc.Height || destDesc.Format != srcDesc.Format) {
			LOG(LOG_ERROR) << "D3D11Texture::loadCubemapFace: Source dimensions and format must match the destination mip.";
			return false;
		}

		m_renderer->get_device_context()->CopySubresourceRegion(
			m_texture,          // Destination texture (cubemap)
			D3D11CalcSubresource(mip, face_index, destDesc.MipLevels), // Destination subresource index
			0, 0, 0,            // Destination coordinates (left, top, front)
			source_texture->m_texture,      // Source texture (face)
			0,                  // Source subresource index
			nullptr             // Source box (nullptr means the entire texture)
		);
		return true;
	}

	void D3D11Texture::generateMipmaps()
	{
		if (m_shader_resource_texture_view) {
			m_renderer->get_device_context()->GenerateMips(m_shader_resource_texture_view);
		} 
	}
}
