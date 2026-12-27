#include <gtest/gtest.h>
#include <Rhea/Unit.h>
#include <Rhea/Components/MeshComponent.h>
#include <Rhea/Core/Material.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Application.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Resources/ResourceLibrary.h>
#include <Rhea/Resources/ResourceService.h>
#include <Rhea/UnitTree.h>

// Application.cpp expects an application-provided fabric factory.
std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    const rhea::ResourceContext context{
        "realm://mounted/game/", "realm://mounted/game/levels/", "original"
    };

    class ComponentReferencesTest : public testing::Test
    {
    protected:
        void SetUp() override
        {
            static const bool registered = [] {
                rhea::Component::_register_Component();
                rhea::Unit::_register_Unit();
                rhea::MeshComponent::_register_MeshComponent();
                rhea::Material::_register_Material();
                rhea::UnitTree::_register_UnitTree();
                rhea::Resource::_register_Resource();
                rhea::SceneResource::_register_SceneResource();
                rhea::ResourceLibrary::_register_ResourceLibrary();
                rhea::ResourceService::_register_ResourceService();
                return true;
            }();
            (void)registered;
        }
    };

    TEST_F(ComponentReferencesTest, RegisteredReferencesReceiveFullContextAndInstancePaths)
    {
        rhea::MeshComponent mesh("mesh", "//rhea/mesh_component");
        mesh.setup(nullptr, {{"basepath", "//preview/mounted/game/level"}, {"staging_root", "//preview"}},
            {{"meshRef", "//original/resources/player_mesh"}, {"materialRef", "local_material"}});
        mesh.resolveReferences(context);
        EXPECT_EQ(mesh.meshRef().id(), "realm://mounted/resources/player_mesh");
        EXPECT_EQ(mesh.materialRef().id(), "local_material");
        EXPECT_EQ(mesh.meshRef().basePath(), "//preview/mounted/game/level");
        EXPECT_EQ(mesh.materialRef().basePath(), "//preview/mounted/game/level");
        EXPECT_EQ(mesh.meshRef().stagingRoot(), "//preview");
        EXPECT_EQ(mesh.materialRef().stagingRoot(), "//preview");
    }

    TEST_F(ComponentReferencesTest, DynamicMaterialReferencesUseSameNormalization)
    {
        rhea::Material material("material", "//rhea/material");
        material.setup(nullptr, {}, {{"shader", "//rhea/shaders/pbr"},
            {"texture_basecolor", "//original/textures/blue.png"},
            {"texture_normal", "../textures/normal.png"}, {"texture_emissive", "local_image"}});
        material.resolveReferences(context);
        std::unordered_map<std::string, std::string> references;
        for (const auto& ref : material.getReferences()) references[ref.name] = ref.value.toString();
        EXPECT_EQ(references.at("shader"), "realm://rhea/shaders/pbr");
        EXPECT_EQ(references.at("texture_basecolor"), "realm://mounted/textures/blue.png");
        EXPECT_EQ(references.at("texture_normal"), "realm://mounted/game/textures/normal.png");
        EXPECT_EQ(references.at("texture_emissive"), "local_image");
    }

    TEST_F(ComponentReferencesTest, InvalidReferencesRemainForLoaderDiagnostics)
    {
        rhea::MeshComponent mesh("mesh", "//rhea/mesh_component");
        mesh.setup(nullptr, {}, {{"meshRef", "unsupported:mesh"}});
        mesh.resolveReferences(context);
        EXPECT_EQ(mesh.meshRef().id(), "unsupported:mesh");
        EXPECT_TRUE(mesh.materialRef().empty());
    }

    class ReferenceTestApplication : public rhea::Application
    {
    public:
        void initialize()
        {
            m_unit_tree = std::make_unique<rhea::UnitTree>("/", "//rhea/unit_tree");
            m_unit_tree->setup(this);
            auto resources = std::make_unique<rhea::ResourceService>("resources");
            resources->setup(this);
            registerService("resources", std::move(resources));
        }
        void onScene(rhea::Scene*) override {}
    };

    TEST_F(ComponentReferencesTest, MaterializationUsesSharedPathInRegularAndStagedTrees)
    {
        ReferenceTestApplication app;
        app.initialize();
        auto* tree = app.getUnitTree();
        ASSERT_NE(tree->find("//game/libraries", true), nullptr);
        auto* staging = doCast<rhea::Unit>(tree->find("//preview", true));
        ASSERT_NE(staging, nullptr);
        ASSERT_NE(tree->find(staging->getPath() + "//game/libraries", true), nullptr);

        for (auto* stage : {static_cast<rhea::Unit*>(nullptr), staging}) {
            rhea::SceneResource resource("meshes.scene", "//rhea/scene_resource");
            resource.setup(&app);
            rhea::SceneResource::SceneDefinition definition;
            definition.root.name = "models";
            definition.root.type_name = "//rhea/resource_library";
            definition.nodes.push_back({"entry", "", "entry", "//rhea/unit", {}, {}});
            resource.setDefinition(std::move(definition),
                {"realm://game/", "realm://game/libraries/", {}}, "//game/libraries/meshes.scene");
            rhea::ResourceLoadOptions options;
            options.staging_root = stage;
            const auto expected = (stage ? stage->getPath() : std::string{}) + "//game/libraries/models";
            bool completed = false;
            resource.ensureMaterialized(options, [&](rhea::ErrorReport report, rhea::Unit* root) {
                completed = true;
                ASSERT_FALSE(report.isError());
                ASSERT_NE(root, nullptr);
                EXPECT_EQ(root->getPath(), expected);
                EXPECT_EQ(tree->find(expected), root);
                ASSERT_NE(root->getChild("entry"), nullptr);
                EXPECT_EQ(root->getChild("entry")->getAttribute("basepath"), expected);
            });
            EXPECT_TRUE(completed);
        }
    }
}
