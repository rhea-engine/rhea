/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef REA_GRAPHICS_TEXTURE_H
#define REA_GRAPHICS_TEXTURE_H

#include <cstdint>

#include <Psio/Image/Image.h>
#include <Poseidon/Core.h>
#include <Rhea/Resources/ImageResource.h>
#include <Rhea/Core/Shader.h>

namespace rhea
{
	class Unit;
}

namespace rhea::client {	

	class GraphicsTexture
	{
	public:
		GraphicsTexture(poseidon::Core* core, rhea::ImageResource::TextureType texture_type, int num_textures, int num_mip_levels, rhea::ColorSpace color_space);

		// create a texture from buffer
		poseidon::Texture* createTexture(int index, unsigned char* buf, size_t buflen);

		// Upload generated pixels; retain the GPU texture allocation for unchanged dimensions.
		bool setPixelsRGBA(int width, int height, const std::uint8_t* pixels);

		// create a texture from a texture array
		poseidon::Texture* createTexture(int mip, int index, GraphicsTexture* texture);

		// get the Poseidon Texture
		poseidon::Texture* get() { return m_img; }

	protected:
		poseidon::Core* m_core;
		poseidon::Texture* m_img;
		rhea::ImageResource::TextureType m_type;
		rhea::ColorSpace m_color_space;
	};
}

#endif // !REA_GRAPHICS_TEXTURE_H
