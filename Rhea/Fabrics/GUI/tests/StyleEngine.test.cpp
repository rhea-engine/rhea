/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/GUI/Widget.h>
#include <Rhea/GUI/Box.h>
#include <Rhea/GUI/Column.h>
#include <Rhea/GUI/Row.h>
#include <Rhea/GUI/Spacer.h>
#include <Rhea/GUI/Styles/StyleEngine.h>
#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/Resources/ImageResource.h>
#include <array>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using rhea::StylePropertyId;
    using State = rhea::Widget::WidgetState;

    std::string registerStyleTypes()
    {
        simpleparser::Type::registerType<rhea::StyleSheet>("//meworla/gui/stylesheet");
        simpleparser::Type::registerType<rhea::Widget>("//meworla/gui/widget");
        simpleparser::Type::registerType<rhea::BoxWidget>("//meworla/gui/box");
        simpleparser::Type::registerType<rhea::RowWidget>("//meworla/gui/row");
        rhea::ColumnWidget::_register_ColumnWidget();
        simpleparser::Type::registerType<rhea::SpacerWidget>("//meworla/gui/spacer");
        return "test.css";
    }

    class StyleEngineTest : public testing::Test
    {
    protected:
        rhea::StyleSheet sheet{registerStyleTypes(), "//meworla/gui/stylesheet"};
        rhea::StyleEngine styles;
        rhea::Widget widget{"control"};

        void SetUp() override
        {
            widget.setSelector("Button");
        }

        void load(std::string css)
        {
            simpleparser::CssParser parser;
            std::vector<simpleparser::CssParser::Entry> entries;
            ASSERT_GT(parser.parse(css.data(), css.size(), entries), 0);
            sheet.setStyle(entries);
            styles.AppendStylesheet(&sheet);
        }

        int value(StylePropertyId property)
        {
            const auto result = styles.GetStylesForWidget(&widget);
            const auto it = result.find(property);
            if (it == result.end() || it->second.empty()) {
                ADD_FAILURE() << "Missing style property " << static_cast<int>(property);
                return -1;
            }
            return it->second.front().value.toInt();
        }
    };

    TEST_F(StyleEngineTest, CombinesClassesAndIgnoresWhitespaceAndUnknownClasses)
    {
        load("Button { width: 20px; height: 10px; color: rgb(1 2 3); }"
             ".toolbar { color: rgb(11 12 13); font-size: 13px; }"
             ".compact { width: 24px; height: 24px; }"
             ".wide { width: 64px; }");

        widget.setValue("cssclass", "  toolbar\tcompact\n unknown   wide  ");
        EXPECT_EQ(value(StylePropertyId::kWidth), 64);
        EXPECT_EQ(value(StylePropertyId::kHeight), 24);
        EXPECT_EQ(value(StylePropertyId::kColor), 11);
        EXPECT_EQ(value(StylePropertyId::kFontSize), 13);

        // Class-list order decides conflicts within the same state.
        widget.setValue("cssclass", "wide compact toolbar");
        EXPECT_EQ(value(StylePropertyId::kWidth), 24);
        EXPECT_EQ(value(StylePropertyId::kColor), 11);

        widget.setValue("cssclass", " \t ");
        EXPECT_EQ(value(StylePropertyId::kWidth), 20);
        EXPECT_EQ(value(StylePropertyId::kColor), 1);
    }

    TEST_F(StyleEngineTest, StateRulesOverrideNormalClassesAndFollowFixedPriority)
    {
        load(".palette { background-color: rgb(10 0 0); }"
             ".palette:disabled { background-color: rgb(60 0 0); }"
             ".palette:active { background-color: rgb(50 0 0); }"
             ".palette:selected { background-color: rgb(40 0 0); }"
             ".palette:hover { background-color: rgb(30 0 0); }"
             ".palette:focus { background-color: rgb(20 0 0); }"
             ".layout { background-color: rgb(15 0 0); width: 24px; }"
             ".layout:hover { background-color: rgb(31 0 0); }");
        widget.setValue("cssclass", "palette layout");
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 15);

        widget.setWidgetState(State::kFocus, true);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 20);
        widget.setWidgetState(State::kHover, true);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 31);
        widget.setWidgetState(State::kSelected, true);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 40);
        widget.setWidgetState(State::kActive, true);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 50);
        widget.setEnabled(false);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 60);
        EXPECT_EQ(value(StylePropertyId::kWidth), 24);
        widget.setEnabled(true);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 50);
        widget.setWidgetState(State::kActive, false);
        EXPECT_EQ(value(StylePropertyId::kBackgroundColor), 40);
    }

    TEST_F(StyleEngineTest, PreservesTypeClassAndIdSpecificity)
    {
        load("Button { width: 20px; color: rgb(1 0 0); }"
             "Button:active { color: rgb(2 0 0); }"
             "Button:disabled { color: rgb(3 0 0); }"
             ".palette { width: 24px; color: rgb(4 0 0); }"
             ".palette:selected { color: rgb(5 0 0); }"
             "#control { width: 40px; }"
             "#control:hover { width: 41px; }"
             "#control:disabled { width: 42px; }");

        widget.setWidgetState(State::kActive, true);
        widget.setEnabled(false);
        EXPECT_EQ(value(StylePropertyId::kColor), 3);
        widget.setValue("cssclass", "palette");
        widget.setWidgetState(State::kSelected, true);
        EXPECT_EQ(value(StylePropertyId::kColor), 5);
        widget.setWidgetState(State::kHover, true);
        EXPECT_EQ(value(StylePropertyId::kWidth), 42);
        widget.setEnabled(true);
        EXPECT_EQ(value(StylePropertyId::kWidth), 41);
        widget.setWidgetState(State::kHover, false);
        EXPECT_EQ(value(StylePropertyId::kWidth), 40);
    }

    TEST_F(StyleEngineTest, FindsPseudoClassStylesInEveryClass)
    {
        load("Button:focus { width: 21px; }"
             ".palette:hover { width: 22px; }"
             ".layout:selected { width: 23px; }"
             "#control:disabled { width: 24px; }");
        widget.setValue("cssclass", " palette unknown layout ");
        EXPECT_TRUE(styles.HasPseudoClassStyles(&widget, "focus"));
        EXPECT_TRUE(styles.HasPseudoClassStyles(&widget, "hover"));
        EXPECT_TRUE(styles.HasPseudoClassStyles(&widget, "selected"));
        EXPECT_TRUE(styles.HasPseudoClassStyles(&widget, "disabled"));
        EXPECT_FALSE(styles.HasPseudoClassStyles(&widget, "active"));
        widget.setValue("cssclass", "layout");
        EXPECT_FALSE(styles.HasPseudoClassStyles(&widget, "hover"));
        EXPECT_TRUE(styles.HasPseudoClassStyles(&widget, "selected"));
    }

    class CountingWidget : public rhea::Widget
    {
    public:
        using Widget::Widget;
        void ApplyStyles() override
        {
            ++applications;
            Widget::ApplyStyles();
        }
        int applications = 0;
    };

    void expectValue(rhea::Widget& target, StylePropertyId property, int expected)
    {
        const auto& values = target.getStyle(property);
        ASSERT_FALSE(values.empty());
        EXPECT_EQ(values.front().value.toInt(), expected);
    }

    TEST_F(StyleEngineTest, ClassChangesPropagateInheritedStylesThroughUnchangedChildren)
    {
        load(".normal { color: rgb(220 230 240); font-size: 13px; }"
             ".muted { color: rgb(145 150 160); font-size: 15px; }"
             ".muted:focus { color: rgb(255 255 255); }"
             ".surface { background-color: rgb(30 40 50); }");
        auto* child = new CountingWidget("child");
        auto* grandchild = new CountingWidget("grandchild");
        ASSERT_TRUE(widget.addChild(child));
        ASSERT_TRUE(child->addChild(grandchild));

        widget.setCssClass("normal");
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 220);
        expectValue(*grandchild, StylePropertyId::kFontSize, 13);

        widget.setCssClass("normal muted");
        widget.RecalculateStyleTree(&styles);
        expectValue(*child, StylePropertyId::kColor, 145);
        expectValue(*grandchild, StylePropertyId::kColor, 145);
        expectValue(*grandchild, StylePropertyId::kFontSize, 15);

        widget.setWidgetState(State::kFocus, true);
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 255);
        widget.setWidgetState(State::kFocus, false);
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 145);

        const int child_applications = child->applications;
        const int grandchild_applications = grandchild->applications;
        widget.setCssClass("normal muted surface"); // only a non-inherited change
        widget.RecalculateStyleTree(&styles);
        EXPECT_EQ(child->applications, child_applications);
        EXPECT_EQ(grandchild->applications, grandchild_applications);
        EXPECT_TRUE(child->getStyle(StylePropertyId::kBackgroundColor).empty());

        widget.setCssClass("normal");
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 220);
        expectValue(*grandchild, StylePropertyId::kFontSize, 13);
    }

    TEST_F(StyleEngineTest, ExplicitChildStylesBlockInheritanceUntilRemoved)
    {
        load(".normal { color: rgb(200 0 0); }"
             ".explicit { color: rgb(50 0 0); }");
        auto* child = new CountingWidget("child");
        auto* grandchild = new CountingWidget("grandchild");
        ASSERT_TRUE(widget.addChild(child));
        ASSERT_TRUE(child->addChild(grandchild));
        widget.setCssClass("normal");
        child->setCssClass("explicit");
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 50);

        const int applications = grandchild->applications;
        widget.setStyleValue(StylePropertyId::kColor, "rgb(100 0 0)");
        widget.RecalculateStyleTree(&styles);
        expectValue(widget, StylePropertyId::kColor, 100);
        expectValue(*child, StylePropertyId::kColor, 50);
        expectValue(*grandchild, StylePropertyId::kColor, 50);
        EXPECT_EQ(grandchild->applications, applications);

        child->setCssClass("");
        widget.RecalculateStyleTree(&styles);
        expectValue(*child, StylePropertyId::kColor, 100);
        expectValue(*grandchild, StylePropertyId::kColor, 100);

        widget.setStyleValue(StylePropertyId::kColor, "rgb(120 0 0)");
        widget.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 120);
    }

    TEST_F(StyleEngineTest, ReparentedWidgetInheritsFromNewParent)
    {
        load(".first { color: rgb(20 0 0); } .second { color: rgb(70 0 0); }");
        rhea::Widget other("other");
        auto* child = new rhea::Widget("child");
        auto* grandchild = new rhea::Widget("grandchild");
        ASSERT_TRUE(widget.addChild(child));
        ASSERT_TRUE(child->addChild(grandchild));
        widget.setCssClass("first");
        other.setCssClass("second");
        widget.RecalculateStyleTree(&styles);
        other.RecalculateStyleTree(&styles);
        expectValue(*grandchild, StylePropertyId::kColor, 20);

        ASSERT_TRUE(other.addChild(child));
        other.RecalculateStyleTree(&styles);
        expectValue(*child, StylePropertyId::kColor, 70);
        expectValue(*grandchild, StylePropertyId::kColor, 70);
    }

    TEST_F(StyleEngineTest, RelativeFontSizesInheritComputedSizeAndFollowParentChanges)
    {
        load(".small { font-size: 12px; } .large { font-size: 20px; }"
             ".relative { font-size: 1.5em; }");
        auto* child = new rhea::Widget("child");
        auto* grandchild = new rhea::Widget("grandchild");
        ASSERT_TRUE(widget.addChild(child));
        ASSERT_TRUE(child->addChild(grandchild));
        child->setCssClass("relative");
        widget.setCssClass("small");
        widget.RecalculateStyleTree(&styles);
        EXPECT_FLOAT_EQ(child->getFontSize(), 18.0f);
        EXPECT_FLOAT_EQ(grandchild->getFontSize(), 18.0f);

        widget.setCssClass("large");
        widget.RecalculateStyleTree(&styles);
        EXPECT_FLOAT_EQ(child->getFontSize(), 30.0f);
        EXPECT_FLOAT_EQ(grandchild->getFontSize(), 30.0f);
    }

    TEST_F(StyleEngineTest, RemovingRootClassRestoresInheritedInitialColor)
    {
        load(".colored { color: rgb(180 100 50); }");
        auto* child = new rhea::Widget("child");
        ASSERT_TRUE(widget.addChild(child));
        widget.setCssClass("colored");
        widget.RecalculateStyleTree(&styles);
        EXPECT_FLOAT_EQ(child->getTextColor().r, 180.0f / 255.0f);
        widget.setCssClass("");
        widget.RecalculateStyleTree(&styles);
        EXPECT_EQ(widget.getTextColor(), math::Color::BLACK);
        EXPECT_EQ(child->getTextColor(), math::Color::BLACK);
    }

    TEST_F(StyleEngineTest, LayoutWidgetsRenderOnlyWithVisibleBackground)
    {
        rhea::RowWidget row("row", "//meworla/gui/row");
        rhea::ColumnWidget column("column");
        rhea::BoxWidget box("box", "//meworla/gui/box");
        rhea::SpacerWidget spacer("spacer", "//meworla/gui/spacer");
        rhea::ImageResource::staticType();
        rhea::ImageResource image("image", "//rhea/image");

        for (rhea::Widget* layout : std::array<rhea::Widget*, 4>{&row, &column, &box, &spacer}) {
            const rhea::Item* item = layout; // GraphicsItemManager uses Item pointers.
            EXPECT_FALSE(item->isRenderable());
            layout->setBackgroundColor(48, 54, 64, 0.5f);
            EXPECT_TRUE(item->isRenderable());
            layout->setBackgroundColor(48, 54, 64, 0.0f);
            EXPECT_FALSE(item->isRenderable());

            layout->setBackgroundImage(&image);
            EXPECT_TRUE(item->isRenderable());
            layout->setBackgroundColor(48, 54, 64);
            layout->setBackgroundImage(static_cast<rhea::ImageResource*>(nullptr));
            EXPECT_TRUE(item->isRenderable());
            layout->setBackgroundColor(0, 0, 0, 0.0f);
            EXPECT_FALSE(item->isRenderable());
        }
        EXPECT_TRUE(widget.isRenderable()); // Ordinary widgets retain their render policy.
    }

    TEST_F(StyleEngineTest, LayoutBackgroundFollowsCSSStateAndResetsWhenRuleDisappears)
    {
        load(".highlight:hover { background-color: rgb(48 54 64); }"
             ".highlight:active { background-color: transparent; }");
        rhea::RowWidget row("row", "//meworla/gui/row");
        row.setValue("cssclass", "highlight");
        row.RecalculateStyle(&styles);
        EXPECT_FALSE(row.isRenderable());

        row.setWidgetState(State::kHover, true);
        row.RecalculateStyle(&styles);
        EXPECT_TRUE(row.isRenderable());

        row.setWidgetState(State::kActive, true);
        row.RecalculateStyle(&styles);
        EXPECT_FALSE(row.isRenderable());

        row.setWidgetState(State::kActive, false);
        row.RecalculateStyle(&styles);
        EXPECT_TRUE(row.isRenderable());

        row.setWidgetState(State::kHover, false);
        row.RecalculateStyle(&styles);
        EXPECT_FALSE(row.isRenderable());

        // A transparent container needs no application/renderer to sync,
        // but it must still notify graphics so an old renderable is removed.
        int updates = 0;
        row.registerEventHandler("update", &row, [&](rhea::Event*, rhea::Unit*) {
            ++updates;
            return false;
        });
        row.syncRender();
        EXPECT_EQ(updates, 1);
        row.syncRender();
        EXPECT_EQ(updates, 1);
    }

    TEST_F(StyleEngineTest, UnstyledLayoutRetainsProgrammaticBackground)
    {
        rhea::RowWidget row("row", "//meworla/gui/row");
        row.setBackgroundColor(48, 54, 64);
        row.RecalculateStyle(&styles);
        EXPECT_TRUE(row.isRenderable());

        rhea::ColumnWidget child("child");
        child.setParent(&row);
        child.RecalculateStyle(&styles);
        EXPECT_FALSE(child.isRenderable());
    }

    TEST_F(StyleEngineTest, CSSNoneClearsLayoutBackgroundImage)
    {
        rhea::ImageResource::staticType();
        rhea::ImageResource image("image", "//rhea/image");
        rhea::RowWidget row("row", "//meworla/gui/row");
        row.setBackgroundImage(&image);
        ASSERT_TRUE(row.isRenderable());
        row.setStyleValue(StylePropertyId::kBackgroundImage, "none");
        row.RecalculateStyle(&styles);
        EXPECT_FALSE(row.isRenderable());
    }
}
