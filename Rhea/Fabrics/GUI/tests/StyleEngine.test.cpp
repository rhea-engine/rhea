/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/GUI/Widget.h>
#include <Rhea/GUI/Styles/StyleEngine.h>
#include <Rhea/GUI/Styles/StyleSheet.h>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using rhea::StylePropertyId;
    using State = rhea::Widget::WidgetState;

    std::string registerStyleTypes()
    {
        simpleparser::Type::registerType<rhea::StyleSheet>("//meworla/gui/stylesheet");
        simpleparser::Type::registerType<rhea::Widget>("//meworla/gui/widget");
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
}
