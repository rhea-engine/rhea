#define NOMINMAX
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/GUI/ColorGradient.h>
#include <Rhea/Resources/ImageResource.h>
#include <array>
#include <cmath>
#include <limits>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using rhea::ColorGradient;
    using rhea::GradientPixels;
    using Pixel = std::array<std::uint8_t, 4>;

    Pixel pixel(const GradientPixels& image, int x, int y)
    {
        const auto offset = (static_cast<size_t>(y) * image.width + x) * 4;
        return {image.rgba.at(offset), image.rgba.at(offset + 1),
            image.rgba.at(offset + 2), image.rgba.at(offset + 3)};
    }

    TEST(ColorGradientTest, HueStripCoversHueCircleInTopToBottomOrder)
    {
        const auto image = ColorGradient::makeHuePixels();
        ASSERT_EQ(image.width, 1);
        ASSERT_EQ(image.height, 256);
        ASSERT_EQ(image.rgba.size(), 4u * image.height);
        EXPECT_EQ(pixel(image, 0, 0), (Pixel{255, 0, 0, 255}));
        EXPECT_EQ(pixel(image, 0, image.height - 1), (Pixel{255, 0, 0, 255}));

        const Pixel expected[] = {
            {255, 255, 0, 255}, {0, 255, 0, 255}, {0, 255, 255, 255},
            {0, 0, 255, 255}, {255, 0, 255, 255}
        };
        for (int i = 0; i < 5; ++i) {
            const auto p = pixel(image, 0, static_cast<int>(std::lround((i + 1) * 255.0 / 6.0)));
            for (size_t c = 0; c < p.size(); ++c)
                EXPECT_NEAR(p[c], expected[i][c], 4);
        }
    }

    TEST(ColorGradientTest, SaturationValueCornersAndInterior)
    {
        const auto image = ColorGradient::makeSaturationValuePixels(120.0f);
        ASSERT_EQ(image.width, 128);
        ASSERT_EQ(image.height, 128);
        ASSERT_EQ(image.rgba.size(), 4u * image.width * image.height);
        EXPECT_EQ(pixel(image, 0, 0), (Pixel{255, 255, 255, 255}));
        EXPECT_EQ(pixel(image, 127, 0), (Pixel{0, 255, 0, 255}));
        EXPECT_EQ(pixel(image, 0, 127), (Pixel{0, 0, 0, 255}));
        EXPECT_EQ(pixel(image, 127, 127), (Pixel{0, 0, 0, 255}));
        const auto middle = pixel(image, 64, 64);
        EXPECT_NEAR(middle[0], 63, 1);
        EXPECT_NEAR(middle[1], 127, 1);
        EXPECT_NEAR(middle[2], 63, 1);
        EXPECT_EQ(middle[3], 255);

        EXPECT_EQ(ColorGradient::makeSaturationValuePixels(-240.0f).rgba, image.rgba);
        EXPECT_EQ(pixel(ColorGradient::makeSaturationValuePixels(240.0f), 127, 0),
            (Pixel{0, 0, 255, 255}));
    }

    TEST(ColorGradientTest, AlphaStripCompositesOnCheckerAndClampsOnlyDisplay)
    {
        const math::Color hdr(4.0f, 0.5f, -2.0f, 0.25f);
        const auto image = ColorGradient::makeAlphaPixels(hdr);
        ASSERT_EQ(image.width, 128);
        ASSERT_EQ(image.height, 16);
        EXPECT_EQ(pixel(image, 0, 0), (Pixel{179, 179, 179, 255}));
        EXPECT_EQ(pixel(image, 0, 8), (Pixel{115, 115, 115, 255}));
        EXPECT_EQ(pixel(image, 127, 0), (Pixel{255, 128, 0, 255}));
        EXPECT_EQ(pixel(image, 127, 8), (Pixel{255, 128, 0, 255}));
        EXPECT_EQ(image.rgba, ColorGradient::makeAlphaPixels({1, 0.5f, 0, 1}).rgba);
        EXPECT_EQ(hdr, math::Color(4.0f, 0.5f, -2.0f, 0.25f));
    }

    TEST(ColorGradientTest, InvalidInputProducesFiniteDisplayPixels)
    {
        EXPECT_EQ(ColorGradient::makeSaturationValuePixels(std::numeric_limits<float>::infinity()).rgba,
            ColorGradient::makeSaturationValuePixels(0).rgba);
        EXPECT_EQ(pixel(ColorGradient::makeAlphaPixels({std::numeric_limits<float>::quiet_NaN(), 1, 0}), 127, 0),
            (Pixel{0, 255, 0, 255}));
    }

    TEST(ColorGradientTest, ImageRevisionChangesOnlyWithNewValidPixels)
    {
        rhea::ImageResource::_register_ImageResource();
        rhea::ImageResource image("gradient");
        const std::vector<std::uint8_t> red{255, 0, 0, 255};
        const std::vector<std::uint8_t> blue{0, 0, 255, 255};
        ASSERT_TRUE(image.setPixelsRGBA(1, 1, red));
        const auto revision = image.getPixelRevision();
        EXPECT_NE(revision, 0u);
        EXPECT_EQ(image.getPixelsRGBA(), red);
        EXPECT_TRUE(image.setPixelsRGBA(1, 1, red));
        EXPECT_EQ(image.getPixelRevision(), revision);
        EXPECT_FALSE(image.setPixelsRGBA(0, 1, red));
        EXPECT_FALSE(image.setPixelsRGBA(2, 1, red));
        EXPECT_EQ(image.getPixelRevision(), revision);
        EXPECT_EQ(image.getPixelsRGBA(), red);
        ASSERT_TRUE(image.setPixelsRGBA(1, 1, blue));
        EXPECT_NE(image.getPixelRevision(), revision);
        EXPECT_EQ(image.getPixelsRGBA(), blue);
        rhea::ImageResource recreated("gradient");
        ASSERT_TRUE(recreated.setPixelsRGBA(1, 1, blue));
        EXPECT_NE(image.getPixelRevision(), recreated.getPixelRevision());
    }

    class TestGradient : public ColorGradient
    {
    public:
        TestGradient() : ColorGradient("gradient") {}
        bool materialDirty() const { return m_material_dirty; }
        void clearMaterialDirty() { m_material_dirty = false; }
        Vector2 minUV() const { return m_bg_uv_min; }
        Vector2 maxUV() const { return m_bg_uv_max; }
        void sizeTexture(Vector2 size)
        {
            m_content_size = size;
            ApplyTextureSizing();
        }
        Vector2 tiling() const { return m_tiling; }
        Vector2 scaling() const { return m_scaling; }
    };

    TEST(ColorGradientTest, WidgetUpdatesSameImageAndMarksMaterialDirty)
    {
        simpleparser::Type::registerType<rhea::Widget>("//meworla/gui/widget");
        rhea::ImageResource::_register_ImageResource();
        ColorGradient::_register_ColorGradient();
        TestGradient widget;
        widget.setup(nullptr, {}, {{"kind", "saturation_value"}, {"hue", 120.0f}});
        auto* image = doCast<rhea::ImageResource>(widget.getChild("_gradient_texture"));
        ASSERT_NE(image, nullptr);
        EXPECT_TRUE(widget.isRenderable());
        EXPECT_EQ(image->getPixelsRGBA(), ColorGradient::makeSaturationValuePixels(120.0f).rgba);
        EXPECT_FLOAT_EQ(widget.minUV().x, 0.5f / 128);
        EXPECT_FLOAT_EQ(widget.maxUV().y, 1.0f - 0.5f / 128);
        const auto revision = image->getPixelRevision();
        widget.clearMaterialDirty();
        widget.setHue(480.0f);
        EXPECT_FALSE(widget.materialDirty());
        EXPECT_EQ(image->getPixelRevision(), revision);
        widget.setHue(240.0f);
        EXPECT_TRUE(widget.materialDirty());
        EXPECT_EQ(widget.getChild("_gradient_texture"), image);
        EXPECT_NE(image->getPixelRevision(), revision);
        EXPECT_EQ(image->getPixelsRGBA(), ColorGradient::makeSaturationValuePixels(240.0f).rgba);

        widget.setKind(ColorGradient::Kind::Hue);
        EXPECT_EQ(widget.getChild("_gradient_texture"), image);
        const auto hueRevision = image->getPixelRevision();
        widget.clearMaterialDirty();
        widget.setHue(90.0f);
        EXPECT_EQ(image->getPixelRevision(), hueRevision);
        EXPECT_FALSE(widget.materialDirty());
        EXPECT_FLOAT_EQ(widget.minUV().x, 0.5f);
        EXPECT_FLOAT_EQ(widget.maxUV().x, 0.5f);
        // A 1-pixel texture must fill the hue widget without repeating.
        widget.sizeTexture({24, 400});
        EXPECT_EQ(widget.tiling(), Vector2(1, 1));
        EXPECT_EQ(widget.scaling(), Vector2(1, 1));
        widget.sizeTexture({18, 150});
        EXPECT_EQ(widget.tiling(), Vector2(1, 1));
        EXPECT_EQ(widget.scaling(), Vector2(1, 1));

        widget.setKind(ColorGradient::Kind::Alpha);
        widget.setColor({2.0f, 0.5f, 0.0f, 0.25f});
        EXPECT_EQ(image->getPixelsRGBA(), ColorGradient::makeAlphaPixels({1.0f, 0.5f, 0.0f}).rgba);
        const auto alphaRevision = image->getPixelRevision();
        widget.clearMaterialDirty();
        widget.setColor({2.0f, 0.5f, 0.0f, 0.75f});
        EXPECT_EQ(image->getPixelRevision(), alphaRevision);
        EXPECT_FALSE(widget.materialDirty());
        widget.setColor({0.1f, 0.5f, 0.0f});
        EXPECT_NE(image->getPixelRevision(), alphaRevision);
        EXPECT_TRUE(widget.materialDirty());
    }
}
