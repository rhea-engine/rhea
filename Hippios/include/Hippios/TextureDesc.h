/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <cstdint>
#ifndef HIPPIOS_TEXTURE_DESC_H
#define HIPPIOS_TEXTURE_DESC_H

namespace hippios
{
	enum class ColorSpace
	{
		Linear,
		Srgb
	};

	struct TextureDesc
	{
		enum class TextureType
		{
			TEXTURE_1D,
			TEXTURE_2D,
			TEXTURE_2D_ARRAY,
			TEXTURE_3D,
			TEXTURE_3D_ARRAY,
			TEXTURE_CUBE,
			TEXTURE_CUBE_ARRAY,
		};

		TextureType type;
		uint32_t width;
		uint32_t height;
		uint32_t depth;
		uint32_t array_size;
		ColorSpace color_space = ColorSpace::Linear;
		bool generate_mipmaps = false;
		uint32_t num_mip_levels = 1;
		bool render_target = false;
	};
}
#endif // !HIPPIOS_TEXTURE_DESC_H
