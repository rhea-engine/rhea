/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#define NOMINMAX
#include <gtest/gtest.h>
#include <Orion/Mime.h>
#include <Rhea/Resources/ResourceLoader.h>

namespace
{
    struct TestLoader
    {
        static void load(const std::string&, const std::string&, rhea::Application*,
            rhea::ResourceLoadOptions, orion::ResourceRequest*, rhea::ResourceContext,
            rhea::Resource::LoadedHandler)
        {
            ADD_FAILURE() << "Inspecting loader metadata must not load the resource";
        }
    };
}

TEST(ResourceLoaderMetadata, ExactMimeTakesPrecedenceOverWildcard)
{
    rhea::ResourceLoader::registerLoader<TestLoader>("test-metadata/*", "//test/generic");
    rhea::ResourceLoader::registerLoader<TestLoader>("test-metadata/specific", "//test/specific");

    const auto* exact = rhea::ResourceLoader::findLoader("test-metadata/specific");
    ASSERT_NE(exact, nullptr);
    EXPECT_EQ(exact->resource_type_id, "//test/specific");

    const auto* generic = rhea::ResourceLoader::findLoader("test-metadata/other");
    ASSERT_NE(generic, nullptr);
    EXPECT_EQ(generic->resource_type_id, "//test/generic");

    EXPECT_EQ(rhea::ResourceLoader::findLoader("test-metadata-unknown/specific"), nullptr);
}

TEST(ResourceLoaderMetadata, CanClassifyFilesWithoutOpeningThem)
{
    orion::MIME::RegisterExtenstion("test-asset/image", "rheatestasset");
    orion::MIME::RegisterExtenstion("test-asset-unsupported/file", "rheatestunsupported");
    rhea::ResourceLoader::registerLoader<TestLoader>("test-asset/*", "//test/image");

    std::string mime;
    ASSERT_TRUE(orion::MIME::GetFromExtension("textures/Test.RHEATESTASSET", mime));
    const auto* loader = rhea::ResourceLoader::findLoader(mime);
    ASSERT_NE(loader, nullptr);
    EXPECT_EQ(loader->resource_type_id, "//test/image");

    ASSERT_TRUE(orion::MIME::GetFromExtension("file.rheatestunsupported", mime));
    EXPECT_EQ(rhea::ResourceLoader::findLoader(mime), nullptr);
    EXPECT_FALSE(orion::MIME::GetFromExtension("file.rheatestunknown", mime));
    EXPECT_FALSE(orion::MIME::GetFromExtension("file", mime));
}

TEST(ResourceLoaderMetadata, BuiltinMimeExtensionsAreCaseInsensitive)
{
    std::string mime;
    ASSERT_TRUE(orion::MIME::GetFromExtension("grass.PNG", mime));
    EXPECT_EQ(mime, "image/png");
    ASSERT_TRUE(orion::MIME::GetFromExtension("level.ScEnE", mime));
    EXPECT_EQ(mime, "application/vnd.meworla.scene");
    ASSERT_TRUE(orion::MIME::GetFromExtension("model.OBJ", mime));
    EXPECT_EQ(mime, "model/obj");
}
