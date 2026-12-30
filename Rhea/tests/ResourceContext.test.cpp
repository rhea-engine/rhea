#include <gtest/gtest.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Core/SceneResourcePath.h>

namespace
{
    const rhea::ResourceContext context{
        "realm://mounted/game/", "realm://mounted/game/levels/", "original"
    };

    TEST(ResourceContext, DistinguishesLocalFromExternalReferences)
    {
        for (const auto* id : {"player_mesh", "player/mesh", "foo.obj"})
            EXPECT_TRUE(rhea::ResourceContext::isLocalReference(id)) << id;
        for (const auto* id : {"", "./mesh.obj", "../mesh.obj", "/resources/mesh", "//original/resources/mesh",
            "realm://original/resources/mesh", "https://example.test/mesh.glb", "unknown:mesh"})
            EXPECT_FALSE(rhea::ResourceContext::isLocalReference(id)) << id;
    }

    TEST(ResourceContext, PreservesLocalAndEmptyReferencesButAllowsBareFileRequests)
    {
        std::string address;
        for (const auto* id : {"", "mesh", "player/mesh"}) {
            ASSERT_TRUE(context.normalizeReferenceId(id, address));
            EXPECT_EQ(address, id);
        }
        ASSERT_TRUE(context.normalizeResourceId("mesh.obj", address));
        EXPECT_EQ(address, "realm://mounted/game/levels/mesh.obj");
    }

    TEST(ResourceContext, NormalizesSourceAndProjectRelativeReferences)
    {
        std::string address;
        ASSERT_TRUE(context.normalizeReferenceId("./mesh.obj", address));
        EXPECT_EQ(address, "realm://mounted/game/levels/mesh.obj");
        ASSERT_TRUE(context.normalizeReferenceId("../models/mesh.glb", address));
        EXPECT_EQ(address, "realm://mounted/game/models/mesh.glb");
        ASSERT_TRUE(context.normalizeReferenceId("/resources/player_mesh", address));
        EXPECT_EQ(address, "realm://mounted/game/resources/player_mesh");
    }

    TEST(ResourceContext, RemapsRealmAliasWithoutChangingOtherRealms)
    {
        std::string address;
        for (const auto* id : {"//original/models/mesh.glb", "realm://original/models/mesh.glb"}) {
            ASSERT_TRUE(context.normalizeReferenceId(id, address));
            EXPECT_EQ(address, "realm://mounted/models/mesh.glb");
            std::string second;
            ASSERT_TRUE(context.normalizeReferenceId(address, second));
            EXPECT_EQ(second, address);
        }
        ASSERT_TRUE(context.normalizeReferenceId("//rhea/shaders/pbr", address));
        EXPECT_EQ(address, "realm://rhea/shaders/pbr");
        ASSERT_TRUE(context.normalizeReferenceId("https://example.test/mesh.glb", address));
        EXPECT_EQ(address, "https://example.test/mesh.glb");
    }

    TEST(ResourceContext, RejectsInvalidExternalReferences)
    {
        std::string address;
        EXPECT_FALSE(context.normalizeReferenceId("unknown:mesh", address));
        EXPECT_FALSE(context.normalizeReferenceId("../../../../escape.obj", address));
        EXPECT_FALSE(context.normalizeReferenceId("./resources.scene#mesh", address));
        EXPECT_FALSE(rhea::ResourceContext{}.normalizeReferenceId("/resources/player_mesh", address));
        EXPECT_FALSE(rhea::ResourceContext{}.normalizeResourceId("", address));
    }

    TEST(SceneResourcePath, MaterializesUnderSourceDirectoryAndConfiguredName)
    {
        for (const auto* id : {"//game/libraries/meshes.scene", "realm://game/libraries/meshes.scene"}) {
            EXPECT_EQ(rhea::getSceneSourceParentPath(id), std::optional<std::string>("//game/libraries"));
            EXPECT_EQ(rhea::getMaterializedScenePath(id, "models"), std::optional<std::string>("//game/libraries/models"));
        }
        EXPECT_EQ(rhea::getSceneSourceParentPath("//game/world.scene"), std::optional<std::string>("//game"));
        EXPECT_EQ(rhea::getMaterializedScenePath("//game/resources.scene", "resources"),
            std::optional<std::string>("//game/resources"));
        // Return the actual UnitTree path, preserving the configured name.
        EXPECT_EQ(rhea::getMaterializedScenePath("//game/resources.scene", "My Models"),
            std::optional<std::string>("//game/My Models"));
    }

    TEST(SceneResourcePath, RejectsInvalidSourceAndRootPaths)
    {
        for (const auto* source : {"", "resources.scene", "//game/", "//game/libraries/", "https://example.test/resources.scene"})
            EXPECT_FALSE(rhea::getMaterializedScenePath(source, "resources").has_value()) << source;
        for (const auto* name : {"", ".", "..", "a/b", "a\\b"})
            EXPECT_FALSE(rhea::getMaterializedScenePath("//game/resources.scene", name).has_value()) << name;
    }
}
