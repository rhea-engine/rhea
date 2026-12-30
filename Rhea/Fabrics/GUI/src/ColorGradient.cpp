#define NOMINMAX
#include <Rhea/GUI/ColorGradient.h>
#include <Rhea/Resources/ImageResource.h>
#include <algorithm>
#include <cmath>

namespace rhea
{
    namespace
    {
        constexpr int area_size = 128;
        constexpr int hue_steps = 256;
        constexpr int alpha_height = 16;
        constexpr int checker_size = 8;

        float displayChannel(float value)
        {
            return std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
        }

        math::Color displayColor(const math::Color& color)
        {
            return {displayChannel(color.r), displayChannel(color.g), displayChannel(color.b), 1.0f};
        }

        float wrapHue(float hue)
        {
            if (!std::isfinite(hue))
                return 0.0f;
            hue = std::fmod(hue, 360.0f);
            return hue < 0.0f ? hue + 360.0f : hue;
        }

        std::uint8_t toByte(float value)
        {
            return static_cast<std::uint8_t>(std::lround(displayChannel(value) * 255.0f));
        }

        GradientPixels makePixels(int width, int height)
        {
            return {width, height, std::vector<std::uint8_t>(static_cast<size_t>(width) * height * 4)};
        }

        void putPixel(GradientPixels& image, int x, int y, const math::Color& color)
        {
            const auto offset = (static_cast<size_t>(y) * image.width + x) * 4;
            image.rgba[offset] = toByte(color.r);
            image.rgba[offset + 1] = toByte(color.g);
            image.rgba[offset + 2] = toByte(color.b);
            image.rgba[offset + 3] = 255;
        }
    }

    GradientPixels ColorGradient::makeHuePixels()
    {
        auto image = makePixels(1, hue_steps);
        for (int y = 0; y < image.height; ++y)
            putPixel(image, 0, y, math::Color::fromHSV({360.0f * y / (image.height - 1), 1.0f, 1.0f}));
        return image;
    }

    GradientPixels ColorGradient::makeSaturationValuePixels(float hue)
    {
        auto image = makePixels(area_size, area_size);
        hue = wrapHue(hue);
        for (int y = 0; y < image.height; ++y) {
            const float value = 1.0f - static_cast<float>(y) / (image.height - 1);
            for (int x = 0; x < image.width; ++x) {
                const float saturation = static_cast<float>(x) / (image.width - 1);
                putPixel(image, x, y, math::Color::fromHSV({hue, saturation, value}));
            }
        }
        return image;
    }

    GradientPixels ColorGradient::makeAlphaPixels(const math::Color& color)
    {
        auto image = makePixels(area_size, alpha_height);
        const auto rgb = displayColor(color);
        for (int y = 0; y < image.height; ++y) {
            for (int x = 0; x < image.width; ++x) {
                const float alpha = static_cast<float>(x) / (image.width - 1);
                const float checker = ((x / checker_size + y / checker_size) % 2) ? 0.45f : 0.70f;
                const float background = checker * (1.0f - alpha);
                putPixel(image, x, y, {rgb.r * alpha + background, rgb.g * alpha + background, rgb.b * alpha + background});
            }
        }
        return image;
    }

    ColorGradient::ColorGradient(std::string name, std::string type_name)
        : Widget(name, type_name)
    {
        setSelector("ColorGradient");
        // Gradient coordinates span the full widget, not repeated natural-size
        // images (especially important for the one-pixel-wide hue texture).
        m_sizing_mode_w = TextureSizingMode::kFixed;
        m_sizing_mode_h = TextureSizingMode::kFixed;
    }

    void ColorGradient::setup(Application* app, std::unordered_map<std::string, std::string> attributes,
        std::unordered_map<std::string, Variant> values)
    {
        Widget::setup(app, attributes, values);
        const auto kind = getValueString("kind", "saturation_value");
        if (kind == "hue") setKind(Kind::Hue);
        else if (kind == "alpha") setKind(Kind::Alpha);
        else setKind(Kind::SaturationValue);
        setHue(getValue("hue", 0.0f).toFloat());

        if (!m_image) {
            auto* image = new ImageResource("_gradient_texture");
            image->setup(m_app);
            if (addChild(image)) {
                m_image = image;
                updateGradient();
            }
            else
                delete image;
        }
    }

    Vector2 ColorGradient::innerSize(Vector2 constraints)
    {
        // These are intrinsic sizes, not fixed presentation sizes; CSS can override them.
        const Vector2 preferred = m_kind == Kind::Hue ? Vector2(20, area_size)
            : m_kind == Kind::Alpha ? Vector2(area_size, alpha_height) : Vector2(area_size, area_size);
        return {std::max(0.0f, std::min(preferred.x, constraints.x)),
            std::max(0.0f, std::min(preferred.y, constraints.y))};
    }

    void ColorGradient::setKind(Kind kind)
    {
        if (m_kind == kind)
            return;
        m_kind = kind;
        invalidateLayout();
        updateGradient();
    }

    void ColorGradient::setHue(float hue)
    {
        hue = wrapHue(hue);
        if (m_hue == hue)
            return;
        m_hue = hue;
        if (m_kind == Kind::SaturationValue)
            updateGradient();
    }

    void ColorGradient::setColor(const math::Color& color)
    {
        const auto rgb = displayColor(color);
        if (m_color == rgb)
            return;
        m_color = rgb;
        if (m_kind == Kind::Alpha)
            updateGradient();
    }

    void ColorGradient::updateGradient()
    {
        if (!m_image)
            return;
        auto image = m_kind == Kind::Hue ? makeHuePixels()
            : m_kind == Kind::Alpha ? makeAlphaPixels(m_color) : makeSaturationValuePixels(m_hue);
        if (m_image->setPixelsRGBA(image.width, image.height, std::move(image.rgba))) {
            // The widget shader uses a repeat sampler. Sample from texel center
            // to texel center, so opposite gradient edges never bleed into one another.
            m_bg_uv_min = {0.5f / image.width, 0.5f / image.height};
            m_bg_uv_max = {1.0f - m_bg_uv_min.x, 1.0f - m_bg_uv_min.y};
            setBackgroundImage(m_image);
        }
    }
}
