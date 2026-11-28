/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Poseidon/Texture.h"

namespace poseidon
{
	void Texture::bind(hippios::Renderer* renderer)
	{
		m_renderer = renderer;
	}

	bool Texture::load(const std::string& file_name)
	{
		if (Image::load(file_name)) {
			createTexture();

			Image* rgba = ConvertToRGBA();

			m_hw_texture->loadImpl(0, m_width, m_height, rgba->get_data());
			return true;
		}
		else
			return false;
	}
	
	bool Texture::load(int index, unsigned char* buf, size_t buflen)
	{
		if (Image::load(buf, buflen)) {
			createTexture();

			Image* rgba = ConvertToRGBA();

			m_hw_texture->loadImpl(index, m_width, m_height, rgba->get_data());
			return true;
		}
		else
			return false;
	}

	bool Texture::load(int index, unsigned int width, unsigned int height, unsigned char* image_data)
	{
		m_width = width;
		m_height = height;
		m_channels = 4; // Assuming RGBA
		createTexture();
		m_hw_texture->loadImpl(index, m_width, m_height, image_data);
		return true;
	}

	bool Texture::load(int mip, int index, Texture* tex)
	{
		abort();
	}

	void Texture::createTexture()
	{
		hippios::TextureDesc desc;
		desc.width = m_width;
		desc.height = m_height;
		desc.type = hippios::TextureDesc::TextureType::TEXTURE_2D;
		desc.depth = 1;
		desc.array_size = 1;
		desc.color_space = hippios::ColorSpace::Linear;
		if (m_color_space == ColorSpace::Srgb)
			desc.color_space = hippios::ColorSpace::Srgb;
		m_hw_texture = m_renderer->createTexture(desc);
	}

	void Texture::generateMipmaps()
	{
		if (m_hw_texture)
			m_hw_texture->generateMipmaps();
	}
}