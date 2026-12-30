#pragma once

#include <Rhea/GUI/Widget.h>
#include <cstdint>
#include <vector>

namespace rhea
{
    struct GradientPixels
    {
        int width;
        int height;
        std::vector<std::uint8_t> rgba;
    };

    // A display-only gradient surface. Selection markers and input handling
    // belong to the ColorPicker, not to the texture generator.
    class ColorGradient : public Widget
    {
        RECLASS(ColorGradient, Widget, "//meworla/gui/color_gradient")
    public:
        enum class Kind { Hue, SaturationValue, Alpha };

        ColorGradient(std::string name, std::string type_name);

        void setup(Application* app, std::unordered_map<std::string, std::string> attributes,
            std::unordered_map<std::string, Variant> values) override;
        Vector2 innerSize(Vector2 constraints) override;

        void setKind(Kind kind);
        void setHue(float hue);
        void setColor(const math::Color& color);

        // CPU generation is independent of the application and renderer.
        static GradientPixels makeHuePixels();
        static GradientPixels makeSaturationValuePixels(float hue);
        static GradientPixels makeAlphaPixels(const math::Color& color);

    private:
        void updateGradient();
        Kind m_kind = Kind::SaturationValue;
        float m_hue = 0.0f;
        math::Color m_color = math::Color::WHITE;
        ImageResource* m_image = nullptr; // owned child of the widget
    };
}
