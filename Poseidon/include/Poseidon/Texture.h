/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef POSEIDON_TEXTURE_H
#define POSEIDON_TEXTURE_H

#include "Hippios/Renderer.h"
#include "Hippios/Texture.h"
#include <Hippios/TextureDesc.h>

#include <Psio/Image/Image.h>

namespace poseidon
{
	enum class ColorSpace
	{
		Linear,
		Srgb
	};

	class Texture : public Image
	{
	protected:
		hippios::Renderer* m_renderer = 0;
		std::shared_ptr<hippios::Texture> m_hw_texture;
		virtual void createTexture();
		ColorSpace m_color_space = ColorSpace::Linear;
	public:
		void bind(hippios::Renderer *engine);
		void setColorSpace(ColorSpace color_space) { m_color_space = color_space; }
		
		// load an image from filesystem
		bool load(const std::string& file_name) override;

		// load an image from buffer
		virtual bool load(int index, unsigned char* buf, size_t buflen);

		// load rgba image from buffer
		virtual bool load(int index, unsigned int width, unsigned int height, unsigned char* image_data);

		// load an image from existing texture (not implemented for base class)
		virtual bool load(int mip, int index, Texture* tex);

		hippios::Texture* get_texture() { return m_hw_texture.get(); };
		// Wrap an existing GPU color attachment without uploading pixels.
		void setRenderTargetTexture(std::shared_ptr<hippios::Texture> texture)
		{
			m_hw_texture = std::move(texture);
			m_width = m_hw_texture ? m_hw_texture->getDesc().width : 0;
			m_height = m_hw_texture ? m_hw_texture->getDesc().height : 0;
			m_channels = 4;
		}
		virtual void setNumImages(int num_images) {}
		virtual void setNumMipLevels(int num_mip_levels) {}

		// generate mipmaps for the texture
		void generateMipmaps();
	};
}
#endif // !POSEIDON_TEXTURE_H
