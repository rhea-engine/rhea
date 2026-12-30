/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 */
#define NOMINMAX
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Resources/ResourceService.h>
#include <Rhea/Gltf/GltfFabric.h>
#include <Rhea/Gltf/GlbLoader.h>
#include <Rhea/ObjFile/ObjFabric.h>
#include <Rhea/ObjFile/ObjFileLoader.h>
#include <Orion/Mime.h>
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Linking a fabric pulls in Application.cpp, which expects this entry point.
std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using rhea::ResourceDependencies;
    using References = std::vector<std::string>;

    ResourceDependencies inspect(rhea::ResourceLoader::InspectDependenciesFunc scanner,
        const std::string& bytes)
    {
        std::istringstream stream(bytes, std::ios::binary);
        return scanner(stream);
    }

    void expectReferences(const ResourceDependencies& result, References expected)
    {
        ASSERT_FALSE(result.error.isError());
        auto actual = result.dependency_references;
        std::sort(actual.begin(), actual.end());
        std::sort(expected.begin(), expected.end());
        EXPECT_EQ(actual, expected);
    }

    void appendUint32(std::string& bytes, uint32_t value)
    {
        for (unsigned shift = 0; shift < 32; shift += 8)
            bytes.push_back(static_cast<char>((value >> shift) & 0xff));
    }

    // Use genuine GLB framing, a padded JSON chunk and a small BIN chunk.
    std::string makeGlb(std::string json)
    {
        while (json.size() % 4)
            json.push_back(' ');
        std::string bytes;
        appendUint32(bytes, 0x46546c67); // glTF magic
        appendUint32(bytes, 2);
        appendUint32(bytes, static_cast<uint32_t>(20 + json.size() + 12));
        appendUint32(bytes, static_cast<uint32_t>(json.size()));
        appendUint32(bytes, 0x4e4f534a); // JSON
        bytes += json;
        appendUint32(bytes, 4);
        appendUint32(bytes, 0x004e4942); // BIN
        bytes.append(4, '\0');
        return bytes;
    }

    class TestApplication : public rhea::Application
    {
    public:
        void onScene(rhea::Scene*) override {}
    };

    class FailingBuffer : public std::streambuf
    {
        int_type underflow() override { throw std::runtime_error("Test read failure"); }
    };
}

TEST(ObjDependencies, ReadsMultipleLibrariesAndIgnoresDuplicatesAndComments)
{
    const auto result = inspect(rhea::ObjFileLoader::inspectObjDependencies,
        "# mtllib ignored.mtl\r\n"
        "v 0 0 0\r\n"
        "  mtllib materials/wood.mtl\tmaterials/stone.mtl # ignored.mtl\r\n"
        "mtllib materials/wood.mtl\r\n"
        "usemtl wood\r\n"
        "mtllib nested/last.mtl");
    expectReferences(result, {"materials/wood.mtl", "materials/stone.mtl", "nested/last.mtl"});
}

TEST(ObjDependencies, GeometryWithoutMaterialLibraryHasNoDependencies)
{
    expectReferences(inspect(rhea::ObjFileLoader::inspectObjDependencies,
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n"), {});
}

TEST(MtlDependencies, FindsAllSupportedMapTypesAndDeduplicatesAcrossMaterials)
{
    auto result = inspect(rhea::ObjFileLoader::inspectMtlDependencies,
        "newmtl wood\n"
        "map_Ka ambient.png\n"
        "map_Kd textures/wood.png\n"
        "map_Ks specular.png\n"
        "map_Ns highlight.png\n"
        "map_Bump -bm 0.5 bump.png\n"
        "disp displacement.png\n"
        "map_d alpha.png\n"
        "refl -type sphere reflection.png\n"
        "map_Pr roughness.png\n"
        "map_Pm metallic.png\n"
        "map_Ps sheen.png\n"
        "map_Ke emissive.png\n"
        "norm normal.png\n"
        "newmtl second\n"
        "map_Kd textures/wood.png\n");
    expectReferences(result, {"ambient.png", "textures/wood.png", "specular.png",
        "highlight.png", "bump.png", "displacement.png", "alpha.png", "reflection.png",
        "roughness.png", "metallic.png", "sheen.png", "emissive.png", "normal.png"});
}

TEST(MtlDependencies, HandlesOptionsSpacesRelativePathsAndNoFinalNewline)
{
    expectReferences(inspect(rhea::ObjFileLoader::inspectMtlDependencies,
        "# map_Kd ignored.png\r\nnewmtl floor\r\n"
        "map_Kd -s 1 1 1 -clamp on ../textures/Wood Floor.png\r\n"
        "map_bump -bm 0.5 normal.png"),
        {"../textures/Wood Floor.png", "normal.png"});
}

TEST(MtlDependencies, MaterialWithoutTexturesHasNoDependencies)
{
    expectReferences(inspect(rhea::ObjFileLoader::inspectMtlDependencies,
        "newmtl plain\nKd 0.5 0.5 0.5\n"), {});
}

TEST(GltfDependencies, FindsExternalBuffersAndImagesWithoutDecodingUris)
{
    expectReferences(inspect(rhea::GltfLoader::inspectDependencies, R"({
        "asset":{"version":"2.0"},
        "buffers":[{"uri":"model.bin"},{"uri":"data:application/octet-stream;base64,AAAA"},{"uri":"model.bin"}],
        "images":[{"uri":"textures/Wood%20Floor.png"},{"uri":"../shared/normal.png"},
                  {"bufferView":0,"mimeType":"image/png"},{"uri":"data:image/png;base64,AAAA"},
                  {"uri":"textures/Wood%20Floor.png"}]
    })"), {"model.bin", "textures/Wood%20Floor.png", "../shared/normal.png"});
}

TEST(GltfDependencies, EmptyOrEmbeddedReferenceListsHaveNoDependencies)
{
    expectReferences(inspect(rhea::GltfLoader::inspectDependencies,
        R"({"asset":{"version":"2.0"}})"), {});
    expectReferences(inspect(rhea::GltfLoader::inspectDependencies,
        R"({"buffers":[{"uri":"data:application/octet-stream;base64,AAAA"}],
            "images":[{"bufferView":0},{"uri":""}]})"), {});
}

TEST(GltfDependencies, RejectsMalformedJsonAndInvalidDependencySections)
{
    for (const auto* document : {"", "{invalid", "[]", "null",
        R"({"buffers":{}})", R"({"images":[null]})", R"({"buffers":[{"uri":7}]})"}) {
        const auto result = inspect(rhea::GltfLoader::inspectDependencies, document);
        EXPECT_TRUE(result.error.isError()) << document;
        EXPECT_TRUE(result.dependency_references.empty()) << document;
    }
}

TEST(GlbDependencies, EmbeddedBinaryAndImagesHaveNoDependencies)
{
    expectReferences(inspect(rhea::GlbLoader::inspectDependencies,
        makeGlb(R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":4}],
                    "images":[{"bufferView":0,"mimeType":"image/png"}]})")), {});
}

TEST(GlbDependencies, FindsExternalUrisInJsonChunk)
{
    expectReferences(inspect(rhea::GlbLoader::inspectDependencies,
        makeGlb(R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":4},{"uri":"extra.bin"}],
                    "images":[{"uri":"textures/color%20map.png"},{"bufferView":0}]})")),
        {"extra.bin", "textures/color%20map.png"});
}

TEST(GlbDependencies, RejectsInvalidHeaderLengthChunkTypeAndJson)
{
    const auto valid = makeGlb(R"({"asset":{"version":"2.0"}})");
    auto badMagic = valid; badMagic[0] = 'x';
    auto badVersion = valid; badVersion[4] = 1;
    auto badLength = valid; badLength[8] = 0;
    auto badChunkSize = valid; badChunkSize[15] = 0x7f;
    auto badChunkType = valid; badChunkType[16] = 'X';
    for (const auto& bytes : {std::string{}, valid.substr(0, 19), badMagic, badVersion,
        badLength, badChunkSize, badChunkType, makeGlb("{invalid")}) {
        const auto result = inspect(rhea::GlbLoader::inspectDependencies, bytes);
        EXPECT_TRUE(result.error.isError());
        EXPECT_TRUE(result.dependency_references.empty());
    }
}

TEST(AssetDependencies, RejectsUnavailableInputStreams)
{
    for (auto scanner : {&rhea::ObjFileLoader::inspectObjDependencies,
                         &rhea::ObjFileLoader::inspectMtlDependencies,
                         &rhea::GltfLoader::inspectDependencies,
                         &rhea::GlbLoader::inspectDependencies}) {
        std::istringstream stream;
        stream.setstate(std::ios::badbit);
        EXPECT_TRUE(scanner(stream).error.isError());
    }
}

TEST(AssetDependencies, ReportsReadFailures)
{
    for (auto scanner : {&rhea::ObjFileLoader::inspectObjDependencies,
                         &rhea::ObjFileLoader::inspectMtlDependencies,
                         &rhea::GltfLoader::inspectDependencies,
                         &rhea::GlbLoader::inspectDependencies}) {
        FailingBuffer buffer;
        std::istream stream(&buffer);
        EXPECT_TRUE(scanner(stream).error.isError());
    }
}

TEST(AssetDependencies, FabricRegistrationsExposeScannersByMimeType)
{
    using namespace rhea;
    TestApplication app;
    ResourceService::_register_ResourceService();
    app.registerService("resources", std::make_unique<ResourceService>("resources"));
    ObjFabric obj;
    GltfFabric gltf;
    obj.Register(&app);
    gltf.Register(&app);

    struct Case { const char* filename; const char* type; std::string content; References references; };
    const Case cases[] = {
        {"model.OBJ", "//meworla/objdocument", "mtllib a.mtl", {"a.mtl"}},
        {"model.MTL", "//rhea/text", "newmtl a\nmap_Kd a.png", {"a.png"}},
        {"model.GLTF", "//meworla/gltf", R"({"buffers":[{"uri":"a.bin"}]})", {"a.bin"}},
        {"model.GLB", "//meworla/gltf", makeGlb(R"({"images":[{"uri":"a.png"}]})"), {"a.png"}}
    };
    for (const auto& c : cases) {
        SCOPED_TRACE(c.filename);
        std::string mime;
        ASSERT_TRUE(orion::MIME::GetFromExtension(c.filename, mime));
        const auto* loader = ResourceLoader::findLoader(mime);
        ASSERT_NE(loader, nullptr);
        EXPECT_EQ(loader->resource_type_id, c.type);
        ASSERT_TRUE(loader->inspect_dependencies);
        expectReferences(inspect(loader->inspect_dependencies, c.content), c.references);
    }
}
