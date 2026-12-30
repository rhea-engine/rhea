#include <Math/Color.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
    bool near(float a, float b)
    {
        return std::abs(a - b) < 1e-5f;
    }

    bool checkColor(const math::Color& actual, const math::Color& expected)
    {
        return near(actual.r, expected.r) && near(actual.g, expected.g)
            && near(actual.b, expected.b) && near(actual.a, expected.a);
    }

    bool checkConversion(const math::Color& color, const math::HSV& expected)
    {
        const auto hsv = color.toHSV();
        return near(hsv.h, expected.h) && near(hsv.s, expected.s) && near(hsv.v, expected.v)
            && checkColor(math::Color::fromHSV(hsv, color.a), color);
    }
}

int main()
{
    using math::Color;

    if (!checkConversion(Color(1, 0, 0), {0, 1, 1})
        || !checkConversion(Color(1, 1, 0), {60, 1, 1})
        || !checkConversion(Color(0, 1, 0), {120, 1, 1})
        || !checkConversion(Color(0, 1, 1), {180, 1, 1})
        || !checkConversion(Color(0, 0, 1), {240, 1, 1})
        || !checkConversion(Color(1, 0, 1), {300, 1, 1})
        || !checkConversion(Color(0.8f, 0.5f, 0.2f, 0.42f), {30, 0.75f, 0.8f}))
    {
        std::cerr << "RGB/HSV conversion must preserve hue, saturation, value and round-trip RGB.\n";
        return 1;
    }

    if (!checkConversion(Color::BLACK, {0, 0, 0})
        || !checkConversion(Color::WHITE, {0, 0, 1})
        || !checkConversion(Color(0.4f, 0.4f, 0.4f), {0, 0, 0.4f})
        || !checkColor(Color::fromHSV({240, 0, 0.4f}, 0.2f), Color(0.4f, 0.4f, 0.4f, 0.2f))
        || !checkColor(Color::fromHSV({120, 1, 0}), Color::BLACK))
    {
        std::cerr << "Achromatic colors must convert without division by zero.\n";
        return 1;
    }

    if (!checkColor(Color::fromHSV({360, 1, 1}), Color(1, 0, 0))
        || !checkColor(Color::fromHSV({-60, 1, 1}), Color(1, 0, 1))
        || !checkColor(Color::fromHSV({750, 1, 1}), Color(1, 0.5f, 0))
        || !checkColor(Color::fromHSV({-390, 1, 1}), Color(1, 0, 0.5f)))
    {
        std::cerr << "Hue must wrap correctly in either direction.\n";
        return 1;
    }

    if (!checkConversion(Color(4, 2, 0, 0.3f), {30, 1, 4})
        || !checkConversion(Color(2, 4, 3), {150, 0.5f, 4})
        || !checkConversion(Color(3, 3, 3), {0, 0, 3})
        || !checkColor(Color::fromHSV({30, 1, 4}), Color(4, 2, 0)))
    {
        std::cerr << "HDR value must not be clipped and alpha must remain independent.\n";
        return 1;
    }

    // Exercise every hue sector at multiple saturations and values.
    for (int hue = 0; hue < 360; hue += 15)
        for (float saturation : {0.1f, 0.5f, 1.0f})
            for (float value : {0.02f, 0.5f, 8.0f})
            {
                const math::HSV hsv{static_cast<float>(hue), saturation, value};
                const auto color = Color::fromHSV(hsv, 0.6f);
                const auto actual = color.toHSV();
                // Hue comparisons are circular near 0/360.
                const float diff = std::abs(actual.h - hsv.h);
                if (std::min(diff, 360.0f - diff) > 0.001f
                    || !near(actual.s, hsv.s) || !near(actual.v, hsv.v)
                    || !near(color.a, 0.6f))
                {
                    std::cerr << "HSV round-trip failed at hue " << hue << ".\n";
                    return 1;
                }
            }

    return 0;
}
