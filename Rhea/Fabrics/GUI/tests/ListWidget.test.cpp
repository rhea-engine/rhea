#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/GUI/List.h>
#include <Rhea/GUI/Styles/StyleEngine.h>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    // Supply the items directly so selection can be tested without a renderer.
    class TestList : public rhea::ListWidget
    {
    public:
        TestList() : ListWidget("list") {}
        void addTestItem(rhea::ListWidgetItem* item) { m_list_items.push_back(item); }
    };

    class TestStyleEngine : public rhea::StyleEngine
    {
    public:
        using StyleEngine::matchesPseudoClass;
    };

    TEST(ListWidgetSelection, SelectValueAndRetainSelectionWithoutFocus)
    {
        simpleparser::Type::registerType<rhea::ListWidget>("//meworla/gui/list");
        simpleparser::Type::registerType<rhea::ListWidgetItem>("//meworla/gui/listitem");
        rhea::ListWidgetItem all("all");
        rhea::ListWidgetItem lights("lights");
        all.setValue("value", "all");
        lights.setValue("value", "lights");

        TestList list;
        list.addTestItem(&all);
        list.addTestItem(&lights);

        int changed = 0;
        rhea::Component* selected = nullptr;
        list.registerEventHandler("selection_changed", &list, [&](rhea::Event* event, rhea::Unit*) {
            ++changed;
            selected = event->getTarget();
            return false;
        });

        TestStyleEngine styles;
        EXPECT_TRUE(list.selectValue("all"));
        EXPECT_EQ(selected, &all);
        EXPECT_EQ(changed, 1);
        EXPECT_TRUE(styles.matchesPseudoClass("selected", &all));
        EXPECT_FALSE(all.hasFocus());

        EXPECT_TRUE(list.selectValue("all"));
        EXPECT_FALSE(list.selectValue("missing"));
        EXPECT_EQ(changed, 1);

        EXPECT_TRUE(list.selectValue("lights"));
        EXPECT_EQ(changed, 2);
        EXPECT_EQ(selected, &lights);
        EXPECT_FALSE(styles.matchesPseudoClass("selected", &all));

        rhea::Event focus("focus", &list);
        list.onFocusGained(&focus, &list);
        EXPECT_TRUE(lights.hasFocus());
        rhea::Event blur("blur", &list);
        list.onFocusLost(&blur, &list);
        EXPECT_FALSE(lights.hasFocus());
        EXPECT_TRUE(styles.matchesPseudoClass("selected", &lights));
        EXPECT_EQ(changed, 2);
    }
}
