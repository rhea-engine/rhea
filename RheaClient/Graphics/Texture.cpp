/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <RheaClient/Graphics/Texture.h>
#include <Rhea/Unit.h>
#include <Rhea/Resources/Resource.h>
#include <Psio/Log.h>
#include <Rhea/Resources/ImageResource.h>
#include <Poseidon/Texture.h>

namespace rhea::client {
	GraphicsTexture::GraphicsTexture(poseidon::Core* core, rhea::ImageResource::TextureType texture_type, int num_textures, int num_mip_levels, rhea::ColorSpace color_space) :
		m_type(texture_type),
		m_core(core),
		m_img(nullptr),
		m_color_space(color_space)
	{
		if (num_textures > 0) {
			if (texture_type == rhea::ImageResource::TextureType::TEXTURE_2D)
				m_img = m_core->createTexture(0, num_textures);
			else {
				m_img = m_core->createTexture(1, num_textures);
				m_img->setNumMipLevels(num_mip_levels);
			}
		}
	}

	poseidon::Texture* GraphicsTexture::createTexture(int index, unsigned char* buf, size_t buflen)
	{		
		poseidon::ColorSpace color_space = poseidon::ColorSpace::Linear;
		if (m_color_space == ColorSpace::Srgb)
			color_space = poseidon::ColorSpace::Srgb;

		m_img->setColorSpace(color_space);
		if (!m_img->load(index, (unsigned char*)buf, buflen)) {
			LOG(LOG_ERROR) << "GraphicsTexture::createTexture: could not load texture index " << index;
			return nullptr;
		}
		return m_img;
	}

	poseidon::Texture* GraphicsTexture::createTexture(int mip, int index, GraphicsTexture* texture)
	{
		poseidon::ColorSpace color_space = poseidon::ColorSpace::Linear;
		if (m_color_space == ColorSpace::Srgb)
			color_space = poseidon::ColorSpace::Srgb;

		m_img->setColorSpace(color_space);
		if (!m_img->load(mip, index, texture->m_img)) {
			LOG(LOG_ERROR) << "GraphicsTexture::createTexture: could not load texture index " << index;
			return nullptr;
		}
		return m_img;
	}	

	bool GraphicsTexture::setPixelsRGBA(int width, int height, const std::uint8_t* pixels)
	{
		if (!m_img || !pixels || width <= 0 || height <= 0)
			return false;
		if (m_img->get_texture() && m_img->getWidth() == width && m_img->getHeight() == height) {
			// The backend upload interface does not modify its input.
			m_img->get_texture()->loadImpl(0, width, height, const_cast<std::uint8_t*>(pixels));
			return true;
		}
		m_img->setColorSpace(m_color_space == ColorSpace::Srgb ? poseidon::ColorSpace::Srgb : poseidon::ColorSpace::Linear);
		return m_img->load(0, width, height, const_cast<std::uint8_t*>(pixels));
	}
}
