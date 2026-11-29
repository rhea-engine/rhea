/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Poseidon/Cubemap.h"
#include <Psio/Log.h>

namespace poseidon
{
    bool Cubemap::load(int index, unsigned char* buf, size_t buflen)
    {
        if (!m_hw_texture) {
            createTexture();
			if (!m_hw_texture) {
				LOG(LOG_ERROR) << "Failed to create cubemap texture";
				return false;
			}
        }

        Image* rgba = ConvertToRGBA();
        if (rgba) {
            m_hw_texture->loadImpl(index, m_width, m_height, rgba->get_data());
            return true;
        }
        return false;
    }

    bool Cubemap::load(int mip, int index, Texture* tex)
    {
        if (!tex || !tex->get_texture() || mip < 0 || mip >= m_num_mip_levels
            || index < 0 || index >= m_num_images)
            return false;

        if (!m_hw_texture) {
            if (mip != 0)
                return false;
			m_width = tex->getWidth();
			m_height = tex->getHeight();
            int max_mip_levels = 1;
            for (auto size = m_width; size > 1; size /= 2)
                ++max_mip_levels;
            if (m_width <= 0 || m_width != m_height || m_num_mip_levels > max_mip_levels) {
                LOG(LOG_ERROR) << "Invalid cubemap dimensions or mip count";
                return false;
            }
            createTexture();
            if (!m_hw_texture) {
                LOG(LOG_ERROR) << "Failed to create cubemap texture";
                return false;
            }
        }
        return m_hw_texture->loadCubemapFace(mip, index, tex->get_texture());
    }
 
    void Cubemap::createTexture()
    {
        hippios::TextureDesc desc;
        desc.width = m_width;
        desc.height = m_height;
        desc.type = hippios::TextureDesc::TextureType::TEXTURE_CUBE;
        desc.depth = 1;
        desc.array_size = m_num_images;
        desc.color_space = m_color_space == ColorSpace::Srgb ? hippios::ColorSpace::Srgb : hippios::ColorSpace::Linear;
		desc.generate_mipmaps = m_num_mip_levels == 1;
		desc.num_mip_levels = m_num_mip_levels;
        m_hw_texture = m_renderer->createTexture(desc);
    }
}
