#define NOMINMAX
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/EventInput.h>
#include <Rhea/GUI/ColorPicker.h>
#include <Rhea/GUI/ColorGradient.h>
#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/Resources/ImageResource.h>
#include <cmath>
#include <limits>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }
extern char DefaultWidgetsCss[];

namespace
{
    using namespace rhea;
    using math::Color;

    class TestPicker : public ColorPicker
    {
    public:
        TestPicker() : ColorPicker("picker") {}
        using ColorPicker::onMousePressed;
        using ColorPicker::onMouseReleased;
        using ColorPicker::onMouseClicked;
        using ColorPicker::onDragStart;
        using ColorPicker::onDragMove;
        using ColorPicker::onDragEnd;
        using ColorPicker::onFocusLost;
        using ColorPicker::onKeyPressed;
    };

    class ColorPickerTest : public testing::Test
    {
    protected:
        std::unique_ptr<TestPicker> picker;
        std::unique_ptr<StyleSheet> sheet;
        StyleEngine styles;
        std::vector<Color> changes, commits;
        std::vector<std::string> actions;

        void SetUp() override
        {
            simpleparser::Type::registerType<Widget>("//meworla/gui/widget");
            simpleparser::Type::registerType<StyleSheet>("//meworla/gui/stylesheet");
            ImageResource::_register_ImageResource();
            ColorGradient::_register_ColorGradient();
            ColorPicker::_register_ColorPicker();
            VisualComponent::staticType();
            picker = std::make_unique<TestPicker>();
            picker->setup(nullptr, {}, {});
            // Supply only the visual components needed by the layout code;
            // do not initialize graphics or require a window.
            picker->traverse([](std::string&, Component* child) {
                if (auto* widget = doCast<Widget>(child))
                    widget->ensureVisualComponent();
                return true;
            });
            sheet = std::make_unique<StyleSheet>("test.css", "//meworla/gui/stylesheet");
            simpleparser::CssParser parser;
            std::vector<simpleparser::CssParser::Entry> entries;
            std::string css(DefaultWidgetsCss);
            ASSERT_GT(parser.parse(css.data(), css.size(), entries), 0);
            sheet->setStyle(entries);
            styles.AppendStylesheet(sheet.get());
            layout();

            picker->registerEventHandler("color_changed", this, [this](Event* ev, Unit*) {
                EXPECT_EQ(ev->getTarget(), picker.get());
                changes.push_back(static_cast<ColorPicker::ColorEvent*>(ev)->getColor());
                return false;
            });
            picker->registerEventHandler("color_committed", this, [this](Event* ev, Unit*) {
                commits.push_back(static_cast<ColorPicker::ColorEvent*>(ev)->getColor());
                return false;
            });
        }

        void layout(Vector2 constraints = {300, 240})
        {
            picker->RecalculateStyleTree(&styles);
            picker->size(constraints);
            picker->setPosition({30, 40});
        }

        Widget* surface(const char* name)
        {
            return doCast<Widget>(picker->getChild(name));
        }

        Vector2 point(const char* name, float x, float y)
        {
            auto* w = surface(name);
            const auto size = w->getSize();
            return w->getScreenPosition() + Vector2(x * size.x, y * size.y);
        }

        EventInput mouse(const char* name, InputEventType type, Vector2 pos, Unit* target,
            MouseButton button = MouseButton::Left)
        {
            InputEvent input;
            input.type = type;
            input.mouseButton = button;
            input.x = static_cast<int>(std::lround(pos.x));
            input.y = static_cast<int>(std::lround(pos.y));
            EventInput event(name, input, actions);
            event.setTarget(target);
            return event;
        }

        void click(const char* name, float x, float y, Unit* target = nullptr)
        {
            const auto pos = point(name, x, y);
            if (!target) target = surface(name);
            auto down = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, pos, target);
            auto up = mouse("mouse_btn_up", InputEventType::MouseButtonReleased, pos, target);
            EXPECT_TRUE(picker->onMousePressed(&down, picker.get()));
            EXPECT_TRUE(down.isPropagationStopped());
            EXPECT_TRUE(picker->onMouseReleased(&up, picker.get()));
            auto clicked = mouse("mouse_click", InputEventType::MouseButtonReleased, pos, target);
            EXPECT_TRUE(picker->onMouseClicked(&clicked, picker.get()));
        }
    };

    TEST_F(ColorPickerTest, LayoutUsesCssSelectorsAndClampsMarkers)
    {
        auto* area = surface("area");
        auto* hue = surface("hue");
        auto* alpha = surface("alpha");
        ASSERT_NE(area, nullptr);
        ASSERT_NE(hue, nullptr);
        ASSERT_NE(alpha, nullptr);
        EXPECT_EQ(area->getSelector(), "ColorPickerArea");
        EXPECT_EQ(hue->getSelector(), "ColorPickerHue");
        EXPECT_EQ(alpha->getSelector(), "ColorPickerAlpha");
        EXPECT_FLOAT_EQ(area->getSize().y, hue->getSize().y);
        EXPECT_FLOAT_EQ(hue->getSize().x, 20);
        EXPECT_FLOAT_EQ(alpha->getSize().x, picker->getSize().x);

        picker->setColor(Color(1, 0, 0, 0));
        for (auto* gradient : {area, hue, alpha}) {
            auto* handle = doCast<Widget>(gradient->getChild("handle"));
            ASSERT_NE(handle, nullptr);
            EXPECT_GT(handle->getSize().x, 0);
            EXPECT_GT(handle->getSize().y, 0);
            const auto local = handle->getScreenPosition() - gradient->getScreenPosition();
            EXPECT_GE(local.x, 0.0f);
            EXPECT_GE(local.y, 0.0f);
            EXPECT_LE(local.x + handle->getSize().x, gradient->getSize().x);
            EXPECT_LE(local.y + handle->getSize().y, gradient->getSize().y);
        }
        auto* areaHandle = doCast<Widget>(area->getChild("handle"));
        EXPECT_FLOAT_EQ(areaHandle->getScreenPosition().x + areaHandle->getSize().x,
            area->getScreenPosition().x + area->getSize().x);
    }

    TEST_F(ColorPickerTest, ProgrammaticColorIsSilentAndPreservesHdrAndFiniteNegativeValues)
    {
        const Color hdr{4.0f, 2.0f, -0.5f, 0.25f};
        picker->setColor(hdr);
        EXPECT_EQ(picker->getColor(), hdr);
        picker->setColor(Color(std::numeric_limits<float>::infinity(), 0, 0));
        EXPECT_EQ(picker->getColor(), hdr);
        EXPECT_TRUE(changes.empty());
        EXPECT_TRUE(commits.empty());
        click("alpha", 1, 0.5f);
        EXPECT_EQ(picker->getColor(), Color(4, 2, -0.5f, 1));
        ASSERT_EQ(commits.size(), 1u);
        EXPECT_EQ(commits.back(), picker->getColor());
    }

    TEST_F(ColorPickerTest, HueUpdatesHdrWithoutClippingAndAreaSelectsSdr)
    {
        picker->setColor(Color(4, 0, 0, 0.4f));
        click("hue", 0.5f, 1.0f / 3.0f);
        EXPECT_NEAR(picker->getColor().g, 4.0f, 0.001f);
        EXPECT_NEAR(picker->getColor().r, 0.0f, 0.001f);
        EXPECT_FLOAT_EQ(picker->getColor().a, 0.4f);
        click("area", 1, 0);
        EXPECT_NEAR(picker->getColor().g, 1.0f, 0.001f);
        EXPECT_FLOAT_EQ(picker->getColor().a, 0.4f);
        EXPECT_EQ(commits.size(), 2u);
    }

    TEST_F(ColorPickerTest, DragKeepsOriginalSurfaceAndCommitsOnlyOnRelease)
    {
        auto* area = surface("area");
        auto* handle = doCast<Widget>(area->getChild("handle"));
        auto down = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, point("area", 0, 0), handle);
        EXPECT_TRUE(picker->onMousePressed(&down, picker.get()));
        auto drag = mouse("drag_start", InputEventType::MouseMoved, point("area", 1, 0), handle);
        EXPECT_TRUE(picker->onDragStart(&drag, picker.get()));
        EXPECT_EQ(picker->getColor(), Color(1, 0, 0, 1));
        auto move = mouse("drag_move", InputEventType::MouseMoved, point("area", 2, 0.5f), handle);
        EXPECT_TRUE(picker->onDragMove(&move, picker.get()));
        EXPECT_NEAR(picker->getColor().r, 0.5f, 0.01f);
        EXPECT_TRUE(commits.empty());
        auto release = mouse("mouse_btn_up", InputEventType::MouseButtonReleased, point("area", 2, 2), handle);
        EXPECT_TRUE(picker->onMouseReleased(&release, picker.get()));
        EXPECT_EQ(picker->getColor(), Color::BLACK);
        ASSERT_EQ(commits.size(), 1u);
        EXPECT_EQ(commits.back(), Color::BLACK);
        EXPECT_EQ(changes.size(), 3u);
        auto end = mouse("drag_end", InputEventType::MouseButtonReleased, point("area", 2, 2), handle);
        EXPECT_TRUE(picker->onDragEnd(&end, picker.get()));
        EXPECT_EQ(commits.size(), 1u);
    }

    TEST_F(ColorPickerTest, UnchangedOrReturningGestureDoesNotCommitAndRightClickIgnored)
    {
        click("area", 0, 0);
        EXPECT_TRUE(changes.empty());
        EXPECT_TRUE(commits.empty());
        auto* area = surface("area");
        auto down = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, point("area", 1, 0), area);
        EXPECT_TRUE(picker->onMousePressed(&down, picker.get()));
        auto up = mouse("mouse_btn_up", InputEventType::MouseButtonReleased, point("area", 0, 0), area);
        EXPECT_TRUE(picker->onMouseReleased(&up, picker.get()));
        EXPECT_EQ(changes.size(), 2u);
        EXPECT_TRUE(commits.empty());
        auto right = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, point("area", 1, 0), area, MouseButton::Right);
        EXPECT_FALSE(picker->onMousePressed(&right, picker.get()));
        EXPECT_FALSE(right.isPropagationStopped());
        EXPECT_EQ(picker->getColor(), Color::WHITE);
    }

    TEST_F(ColorPickerTest, ClickingMarkerAtHdrBoundaryDoesNotChangeColor)
    {
        const Color hdr(4.0f, 0.0f, 0.0f, 1.0f);
        picker->setColor(hdr);
        auto* area = surface("area");
        auto* marker = doCast<Widget>(area->getChild("handle"));
        const auto size = marker->getSize();
        const auto pos = marker->getScreenPosition() + Vector2(size.x * 0.5f, size.y * 0.5f);
        auto* target = picker->capture(static_cast<int>(pos.x), static_cast<int>(pos.y));
        ASSERT_NE(target, nullptr);
        auto down = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, pos, target);
        auto up = mouse("mouse_btn_up", InputEventType::MouseButtonReleased, pos, target);
        EXPECT_TRUE(picker->onMousePressed(&down, picker.get()));
        EXPECT_TRUE(picker->onMouseReleased(&up, picker.get()));
        EXPECT_EQ(picker->getColor(), hdr);
        EXPECT_TRUE(changes.empty());
        EXPECT_TRUE(commits.empty());
    }

    TEST_F(ColorPickerTest, AchromaticColorRemembersHueWithoutSpuriousCommit)
    {
        picker->setColor(Color(0.5f, 0.5f, 0.5f));
        click("hue", 0.5f, 2.0f / 3.0f);
        EXPECT_TRUE(commits.empty());
        EXPECT_TRUE(changes.empty());
        EXPECT_EQ(picker->getColor(), Color(0.5f, 0.5f, 0.5f));
        click("area", 1, 0);
        EXPECT_NEAR(picker->getColor().b, 1.0f, 0.001f);
        EXPECT_NEAR(picker->getColor().r, 0.0f, 0.001f);
        EXPECT_EQ(commits.size(), 1u);
    }

    TEST_F(ColorPickerTest, AlphaVisibilityReflowsAndPreservesStoredAlpha)
    {
        picker->setColor(Color(0.5f, 0.2f, 0.1f, 0.3f));
        const auto height = picker->getSize().y;
        picker->setShowAlpha(false);
        layout();
        EXPECT_FALSE(surface("alpha")->isVisible());
        EXPECT_LT(picker->getSize().y, height);
        EXPECT_FLOAT_EQ(picker->getColor().a, 0.3f);
        picker->setShowAlpha(true);
        layout();
        EXPECT_TRUE(surface("alpha")->isVisible());
        EXPECT_FLOAT_EQ(picker->getSize().y, height);
        EXPECT_TRUE(changes.empty());
        EXPECT_TRUE(commits.empty());
    }

    TEST_F(ColorPickerTest, FocusLossEndsGestureAndKeyboardDoesNotConsumeShortcuts)
    {
        auto* area = surface("area");
        auto down = mouse("mouse_btn_down", InputEventType::MouseButtonPressed, point("area", 1, 0), area);
        EXPECT_TRUE(picker->onMousePressed(&down, picker.get()));
        Event lost("focus_lost", picker.get());
        picker->onFocusLost(&lost, picker.get());
        EXPECT_EQ(picker->getColor(), Color::WHITE);
        auto up = mouse("mouse_btn_up", InputEventType::MouseButtonReleased, point("area", 0, 0), area);
        EXPECT_FALSE(picker->onMouseReleased(&up, picker.get()));
        EXPECT_TRUE(commits.empty());

        InputEvent key;
        key.type = InputEventType::KeyPressed;
        key.key = Key::Down;
        EventInput arrow("key_pressed", key, actions);
        EXPECT_TRUE(picker->onKeyPressed(&arrow, picker.get()));
        EXPECT_TRUE(arrow.isPropagationStopped());
        EXPECT_FLOAT_EQ(picker->getColor().r, 0.99f);
        EXPECT_EQ(commits.size(), 1u);
        key.key = Key::Z;
        key.modifiers.ctrl = true;
        EventInput shortcut("key_pressed", key, actions);
        EXPECT_FALSE(picker->onKeyPressed(&shortcut, picker.get()));
        EXPECT_FALSE(shortcut.isPropagationStopped());
    }
}
