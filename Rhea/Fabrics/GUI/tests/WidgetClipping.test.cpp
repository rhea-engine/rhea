/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/GUI/Widget.h>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    TEST(WidgetClipping, NestedWidgetsRemainClippedOutsideViewport)
    {
        simpleparser::Type::registerType<rhea::Widget>("//meworla/gui/widget");
        rhea::VisualComponent::staticType();

        rhea::Widget viewport("viewport");
        rhea::Widget tile("tile");
        rhea::Widget label("label");
        auto* viewport_visual = viewport.addComponentUnique<rhea::VisualComponent>("visual");
        auto* tile_visual = tile.addComponentUnique<rhea::VisualComponent>("visual");
        auto* label_visual = label.addComponentUnique<rhea::VisualComponent>("visual");

        // Only the parent links are needed to test clipping without a renderer.
        tile.setParent(&viewport);
        label.setParent(&tile);
        viewport.enableClipping(true);
        viewport.setClipping({0, 0, 100, 100});
        viewport.setPosition({10, 100});
        tile.enableClipping(true);
        tile.setClipping({0, 0, 80, 40});

        ASSERT_TRUE(viewport_visual->hasClipping());
        tile.setPosition({20, 80});
        ASSERT_TRUE(tile_visual->hasClipping());
        EXPECT_FLOAT_EQ(tile_visual->getClipping().y, 100);
        EXPECT_FLOAT_EQ(tile_visual->getClipping().h, 20);

        // Fully above the scroll view, including when touching its upper edge.
        for (float y : {60.0f, 30.0f}) {
            tile.setPosition({20, y});
            ASSERT_TRUE(tile_visual->hasClipping());
            EXPECT_FLOAT_EQ(tile_visual->getClipping().h, 0);

            // Even a child without local clipping must remain clipped.
            label.setPosition({20, y});
            ASSERT_TRUE(label_visual->hasClipping());
            EXPECT_FLOAT_EQ(label_visual->getClipping().h, 0);

            label.enableClipping(true);
            label.setClipping({0, 0, 80, 20});
            label.setPosition({20, y});
            ASSERT_TRUE(label_visual->hasClipping());
            EXPECT_FLOAT_EQ(label_visual->getClipping().h, 0);
            label.enableClipping(false);
        }

        // Fully below and horizontally outside the scroll view.
        tile.setPosition({20, 220});
        ASSERT_TRUE(tile_visual->hasClipping());
        EXPECT_FLOAT_EQ(tile_visual->getClipping().h, 0);
        tile.setPosition({120, 120});
        ASSERT_TRUE(tile_visual->hasClipping());
        EXPECT_FLOAT_EQ(tile_visual->getClipping().w, 0);

        // Scrolling back restores the intersection.
        tile.setPosition({20, 120});
        label.setPosition({20, 120});
        ASSERT_TRUE(tile_visual->hasClipping());
        EXPECT_FLOAT_EQ(tile_visual->getClipping().w, 80);
        EXPECT_FLOAT_EQ(tile_visual->getClipping().h, 40);
        ASSERT_TRUE(label_visual->hasClipping());
        EXPECT_FLOAT_EQ(label_visual->getClipping().h, 40);
    }
}
