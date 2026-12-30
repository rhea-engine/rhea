#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/Core/SceneFormat.h>
#include <Rhea/Core/SceneLoader.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using rhea::Error;
    using rhea::SceneLoader;
    using Definition = rhea::SceneResource::SceneDefinition;
    namespace format = rhea::sceneformat;

    Error parse(std::string source, Definition& result)
    {
        return SceneLoader::parseIniFile("test", source.data(), source.size(), result);
    }

    TEST(SceneFormatTest, SupportedVersionRange)
    {
        EXPECT_FALSE(format::isSupported(format::UnspecifiedVersion));
        EXPECT_TRUE(format::isSupported(format::CurrentVersion));
        EXPECT_TRUE(format::isSupported(format::MinSupportedVersion));
        EXPECT_FALSE(format::isSupported(format::CurrentVersion + 1));
        EXPECT_FALSE(format::isSupported(format::MinSupportedVersion - 1));
    }

    TEST(SceneFormatTest, AcceptsCurrentVersionAndPreservesProperties)
    {
        Definition result;
        const auto source = "[scene]\nformat_version=" + std::to_string(format::CurrentVersion) +
            "\nname=\"world\"\ntype=\"//rhea/world\"\nphysics=\"world\"\n"
            "[\"player/mesh\"]\ntype=\"//rhea/mesh_component\"\nmeshRef=\"/resources/player\"\n";
        ASSERT_FALSE(parse(source, result).isError());
        EXPECT_EQ(result.format_version, format::CurrentVersion);
        EXPECT_EQ(result.root.name, "world");
        EXPECT_EQ(result.root.type_name, "//rhea/world");
        EXPECT_EQ(result.root.values.count("format_version"), 0u);
        EXPECT_EQ(result.root.values.at("physics").toString(), "world");
        ASSERT_EQ(result.nodes.size(), 1u);
        EXPECT_EQ(result.nodes[0].node_id, "player/mesh");
        EXPECT_EQ(result.nodes[0].parent_id, "player");
        EXPECT_EQ(result.nodes[0].type_name, "//rhea/mesh_component");
        EXPECT_EQ(result.nodes[0].values.at("meshRef").toString(), "/resources/player");
    }

    TEST(SceneFormatTest, DefaultRootTypeForVersionedScene)
    {
        Definition result;
        ASSERT_FALSE(parse("[scene]\nformat_version=" + std::to_string(format::CurrentVersion) + "\n", result).isError());
        EXPECT_EQ(result.root.name, "test");
        EXPECT_EQ(result.root.type_name, "//rhea/scene");
    }

    TEST(SceneFormatTest, AcceptsUnversionedScene)
    {
        Definition result;
        ASSERT_FALSE(parse("[scene]\nname=\"legacy\"\n", result).isError());
        EXPECT_EQ(result.format_version, format::UnspecifiedVersion);
        EXPECT_EQ(result.root.name, "legacy");
        EXPECT_EQ(result.root.type_name, "//rhea/scene");
    }

    TEST(SceneFormatTest, AcceptsSceneWithoutRootSection)
    {
        Definition result;
        ASSERT_FALSE(parse("[item]\ntype=\"//rhea/item\"\n", result).isError());
        EXPECT_EQ(result.format_version, format::UnspecifiedVersion);
        EXPECT_EQ(result.root.name, "test");
        EXPECT_EQ(result.root.type_name, "//rhea/scene");
        ASSERT_EQ(result.nodes.size(), 1u);
        EXPECT_EQ(result.nodes[0].name, "item");
    }

    TEST(SceneFormatTest, RejectsUnsupportedVersions)
    {
        for (auto version : {format::MinSupportedVersion - 1, format::CurrentVersion + 1, uint32_t{4294967295u}}) {
            SCOPED_TRACE(version);
            Definition result;
            auto error = parse("[scene]\nformat_version=" + std::to_string(version) + "\n", result);
            EXPECT_EQ(error.getCode(), Error::Code::UNSUPPORTED_FORMAT);
            EXPECT_EQ(error.getResourceId(), "test");
        }
    }

    TEST(SceneFormatTest, RejectsInvalidVersions)
    {
        for (const std::string value : {"0", "-1", "2.0", "2.5", "\"2\"", "\"abc\"", "true", "(2)",
            "4294967296", "99999999999999999999999999999", "", "\" \""}) {
            SCOPED_TRACE(value);
            Definition result;
            result.root.name = "unchanged";
            EXPECT_EQ(parse("[scene]\nformat_version=" + value + "\n", result).getCode(),
                Error::Code::INVALID_DATA);
            EXPECT_EQ(result.root.name, "unchanged");
        }
        Definition result;
        EXPECT_EQ(parse("[scene]\nformat_version=", result).getCode(), Error::Code::INVALID_DATA);
    }

    TEST(SceneFormatTest, RejectsMisplacedOrRepeatedSceneSection)
    {
        Definition result;
        EXPECT_EQ(parse("[item]\ntype=\"//rhea/item\"\n[scene]\nformat_version=2\n", result).getCode(),
            Error::Code::INVALID_DATA);
        EXPECT_EQ(parse("[scene]\nname=\"test\"\n[scene]\nformat_version=2\n", result).getCode(),
            Error::Code::INVALID_DATA);
    }

    TEST(SceneFormatTest, ShaderDefinitionsUseSceneFormat)
    {
        Definition result;
        ASSERT_FALSE(parse("[scene]\nformat_version=" + std::to_string(format::CurrentVersion) +
            "\ntype=\"//rhea/shader\"\nname=\"shader\"\ncode_hlsl=\"./shader.hlsl\"\n", result).isError());
        EXPECT_EQ(result.format_version, format::CurrentVersion);
        EXPECT_EQ(result.root.type_name, "//rhea/shader");
        EXPECT_EQ(result.root.values.count("format_version"), 0u);
        EXPECT_EQ(result.root.values.at("code_hlsl").toString(), "./shader.hlsl");
    }

    TEST(SceneFormatTest, BundledDefinitionsDeclareCurrentVersion)
    {
        namespace fs = std::filesystem;
        const fs::path root = RHEA_SCENE_TEST_SOURCE_DIR;
        unsigned count = 0;
        for (const auto* folder : {"Ceto/Assets", "Rhea/Assets", "Rhea/scripts/templates/client/Assets"}) {
            for (const auto& entry : fs::recursive_directory_iterator(root / folder)) {
                if (!entry.is_regular_file())
                    continue;
                const auto extension = entry.path().extension();
                if (extension != ".scene" && extension != ".shader" &&
                    !(extension == ".in" && entry.path().stem().extension() == ".scene"))
                    continue;
                SCOPED_TRACE(entry.path().string());
                std::ifstream file(entry.path(), std::ios::binary);
                ASSERT_TRUE(file.is_open());
                std::string source((std::istreambuf_iterator<char>(file)), {});
                Definition result;
                auto error = parse(source, result);
                EXPECT_FALSE(error.isError()) << error.getMessage();
                EXPECT_EQ(result.format_version, format::CurrentVersion);
                ++count;
            }
        }
        EXPECT_GT(count, 0u);
    }
}
