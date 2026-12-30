/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Color.h"
#include <algorithm>
#include <cmath>

namespace math
{
	const Color Color::WHITE = Color(1.0f, 1.0f, 1.0f, 1.0f);
	const Color Color::BLACK = Color(0.0f, 0.0f, 0.0f, 1.0f);

	HSV Color::toHSV() const
	{
		const float maximum = std::max({r, g, b});
		const float minimum = std::min({r, g, b});
		const float delta = maximum - minimum;

		HSV hsv{0.0f, 0.0f, maximum};
		if (delta == 0.0f)
			return hsv;

		hsv.s = delta / maximum;
		if (maximum == r)
			hsv.h = 60.0f * ((g - b) / delta);
		else if (maximum == g)
			hsv.h = 60.0f * ((b - r) / delta + 2.0f);
		else
			hsv.h = 60.0f * ((r - g) / delta + 4.0f);

		if (hsv.h < 0.0f)
			hsv.h += 360.0f;
		if (hsv.h >= 360.0f)
			hsv.h = 0.0f;
		return hsv;
	}

	Color Color::fromHSV(const HSV& hsv, float alpha)
	{
		if (hsv.s == 0.0f || hsv.v == 0.0f)
			return Color(hsv.v, hsv.v, hsv.v, alpha);

		float hue = std::fmod(hsv.h, 360.0f);
		if (hue < 0.0f)
			hue += 360.0f;
		const float sector = hue / 60.0f;

		const float chroma = hsv.v * hsv.s;
		const float x = chroma * (1.0f - std::abs(std::fmod(sector, 2.0f) - 1.0f));
		const float m = hsv.v - chroma;

		if (sector < 1.0f) return Color(hsv.v, x + m, m, alpha);
		if (sector < 2.0f) return Color(x + m, hsv.v, m, alpha);
		if (sector < 3.0f) return Color(m, hsv.v, x + m, alpha);
		if (sector < 4.0f) return Color(m, x + m, hsv.v, alpha);
		if (sector < 5.0f) return Color(x + m, m, hsv.v, alpha);
		return Color(hsv.v, m, x + m, alpha);
	}
}
