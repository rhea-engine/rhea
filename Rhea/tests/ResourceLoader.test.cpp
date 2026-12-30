/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#define NOMINMAX
#include <gtest/gtest.h>
#include <Orion/Mime.h>
#include <Rhea/Resources/ResourceLoader.h>
#include <sstream>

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
    EXPECT_FALSE(exact->inspect_dependencies);

    const auto* generic = rhea::ResourceLoader::findLoader("test-metadata/other");
    ASSERT_NE(generic, nullptr);
    EXPECT_EQ(generic->resource_type_id, "//test/generic");

    EXPECT_EQ(rhea::ResourceLoader::findLoader("test-metadata-unknown/specific"), nullptr);
}

TEST(ResourceLoaderMetadata, InspectorIsOptionalAndDoesNotLoadResource)
{
    rhea::ResourceLoader::registerLoader<TestLoader>("test-dependencies/*", "//test/generic");
    rhea::ResourceLoader::registerLoader<TestLoader>("test-dependencies/document", "//test/document",
        [](std::istream& input) {
            rhea::ResourceDependencies result;
            std::string reference;
            while (std::getline(input, reference))
                result.dependency_references.push_back(reference);
            return result;
        });

    const auto* exact = rhea::ResourceLoader::findLoader("test-dependencies/document");
    ASSERT_NE(exact, nullptr);
    ASSERT_TRUE(exact->inspect_dependencies);
    std::istringstream input("one.png\ntwo.bin");
    auto result = exact->inspect_dependencies(input);
    EXPECT_FALSE(result.error.isError());
    EXPECT_EQ(result.dependency_references, (std::vector<std::string>{"one.png", "two.bin"}));

    const auto* generic = rhea::ResourceLoader::findLoader("test-dependencies/other");
    ASSERT_NE(generic, nullptr);
    EXPECT_FALSE(generic->inspect_dependencies);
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
