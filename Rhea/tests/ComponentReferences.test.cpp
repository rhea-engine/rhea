#include <gtest/gtest.h>
#include <Rhea/Unit.h>
#include <Rhea/Components/MeshComponent.h>
#include <Rhea/Core/Material.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Application.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Resources/ResourceLibrary.h>
#include <Rhea/Resources/ResourceList.h>
#include <Rhea/Resources/ResourceService.h>
#include <Rhea/Core/Shader.h>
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
                rhea::Shader::_register_Shader();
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

    TEST_F(ComponentReferencesTest, ResolvesLocalAndAbsoluteReferencesInSelectedTree)
    {
        ReferenceTestApplication app;
        app.initialize();
        auto* tree = app.getUnitTree();
        auto* active = tree->find("//game/models/a", true);
        auto* stage = doCast<rhea::Unit>(tree->find("//reload/2", true));
        ASSERT_NE(stage, nullptr);
        const auto stage_path = stage->getPath();
        auto* staged = tree->find(stage_path + "//game/models/a", true);
        ASSERT_NE(active, nullptr);
        ASSERT_NE(staged, nullptr);
        ASSERT_NE(active, staged);

        for (const auto* id : {"realm://game/models/a", "//game/models/a"}) {
            rhea::Ref<rhea::Unit> ref(id);
            EXPECT_EQ(tree->resolve(ref), active);
            ref.setStagingRoot(stage_path);
            EXPECT_EQ(tree->resolve(ref), staged);
        }
        rhea::Ref<rhea::Unit> local("a", "//game/models");
        EXPECT_EQ(tree->resolve(local), active);
        local.setBasePath(stage_path + "//game/models");
        local.setStagingRoot(stage_path);
        EXPECT_EQ(tree->resolve(local), staged);

        rhea::Ref<rhea::Unit> physical(stage_path + "//game/models/a");
        physical.setStagingRoot(stage_path);
        EXPECT_EQ(tree->resolve(physical), staged);
        rhea::Ref<rhea::Material> wrong_type("realm://game/models/a");
        wrong_type.setStagingRoot(stage_path);
        EXPECT_EQ(tree->resolve(wrong_type), nullptr);
    }

    TEST_F(ComponentReferencesTest, DoesNotFallBackToActiveTreeOrCreateMissingUnits)
    {
        ReferenceTestApplication app;
        app.initialize();
        auto* tree = app.getUnitTree();
        ASSERT_NE(tree->find("//game/models/active_only", true), nullptr);
        auto* stage = doCast<rhea::Unit>(tree->find("//reload/2", true));
        ASSERT_NE(stage, nullptr);
        rhea::Ref<rhea::Unit> ref("realm://game/models/active_only");
        ref.setStagingRoot(stage->getPath());
        EXPECT_EQ(tree->resolve(ref), nullptr);
        EXPECT_EQ(tree->find(stage->getPath() + "//game"), nullptr);

        ref.setId("missing");
        ref.setBasePath(stage->getPath() + "//game/models");
        EXPECT_EQ(tree->resolve(ref), nullptr);
        ref.setId("");
        EXPECT_EQ(tree->resolve(ref), nullptr);
        ref.setId("./unnormalized");
        EXPECT_EQ(tree->resolve(ref), nullptr);
        ref.setId("https://example.test/resource");
        EXPECT_EQ(tree->resolve(ref), nullptr);
    }

    TEST_F(ComponentReferencesTest, ResourceServiceAndListResolveMaterializedUnitsInSameSession)
    {
        ReferenceTestApplication app;
        app.initialize();
        auto* tree = app.getUnitTree();
        auto* service = app.getService<rhea::ResourceService>();
        auto* stage = doCast<rhea::Unit>(tree->find("//reload/2", true));
        ASSERT_NE(stage, nullptr);
        auto add_material = [&](const std::string& parent_path) {
            auto* parent = doCast<rhea::Unit>(tree->find(parent_path, true));
            auto* material = new rhea::Material("tree_material", "//rhea/material");
            parent->addChild(material);
            return material;
        };
        auto* active = add_material("//game/models");
        auto* staged = add_material(stage->getPath() + "//game/models");
        const rhea::ResourceContext ctx{"realm://game/", "realm://game/levels/", "original"};

        for (const auto& options : {rhea::ResourceLoadOptions{},
            rhea::ResourceLoadOptions{nullptr, stage},
            rhea::ResourceLoadOptions{std::make_shared<rhea::ResourceLoadBatch>(), stage}}) {
            auto* expected = options.staging_root ? staged : active;
            bool called = false;
            service->loadResource("//original/models/tree_material", options, ctx,
                [&](rhea::Component* result, rhea::ErrorReport report) {
                    called = true;
                    EXPECT_FALSE(report.isError());
                    EXPECT_EQ(result, expected);
                });
            EXPECT_TRUE(called);
            rhea::ResourceList list(&app, ctx);
            list.push("material", "/models/tree_material");
            bool loaded = false;
            list.load(options, [&](rhea::ErrorReport report) {
                loaded = true;
                EXPECT_FALSE(report.isError());
                EXPECT_EQ(list.get("material"), expected);
            });
            EXPECT_TRUE(loaded);
            rhea::Ref<rhea::Material> ref("realm://game/models/tree_material");
            if (options.staging_root)
                ref.setStagingRoot(stage->getPath());
            EXPECT_EQ(tree->resolve(ref), list.get("material"));
        }
    }

    TEST_F(ComponentReferencesTest, BuiltinShaderResourcesRemainShared)
    {
        ReferenceTestApplication app;
        app.initialize();
        auto* tree = app.getUnitTree();
        auto* parent = doCast<rhea::Unit>(tree->find("//rhea/shaders", true));
        auto* stage = doCast<rhea::Unit>(tree->find("//reload/2", true));
        ASSERT_NE(parent, nullptr);
        ASSERT_NE(stage, nullptr);
        auto* shader = new rhea::Shader("pbr", "//rhea/shader");
        ASSERT_TRUE(parent->addChild(shader));
        // Even a staged namesake must not shadow the shared engine shader.
        ASSERT_NE(tree->find(stage->getPath() + "//rhea/shaders/pbr", true), nullptr);
        rhea::Ref<rhea::Shader> ref("//rhea/shaders/pbr");
        ref.setStagingRoot(stage->getPath());
        EXPECT_EQ(tree->resolve(ref), shader);
        rhea::ResourceLoadOptions options{std::make_shared<rhea::ResourceLoadBatch>(), stage};
        bool loaded = false;
        app.getService<rhea::ResourceService>()->loadResource("realm://rhea/shaders/pbr", options, {},
            [&](rhea::Component* result, rhea::ErrorReport report) {
                loaded = true;
                EXPECT_FALSE(report.isError());
                EXPECT_EQ(result, shader);
            });
        EXPECT_TRUE(loaded);
        EXPECT_EQ(options.batch->loaded_resources.at("realm://rhea/shaders/pbr"), shader);
    }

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
            if (stage)
                options.batch = std::make_shared<rhea::ResourceLoadBatch>();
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
                rhea::Ref<rhea::Unit> ref("realm://game/libraries/models/entry");
                if (stage)
                    ref.setStagingRoot(stage->getPath());
                EXPECT_EQ(tree->resolve(ref), root->getChild("entry"));

                rhea::ResourceList list(&app, {"realm://game/", "realm://game/libraries/", {}});
                list.push("entry", "/libraries/models/entry");
                bool loaded = false;
                list.load(options, [&](rhea::ErrorReport load_report) {
                    loaded = true;
                    EXPECT_FALSE(load_report.isError());
                    EXPECT_EQ(list.get("entry"), tree->resolve(ref));
                });
                EXPECT_TRUE(loaded);
            });
            EXPECT_TRUE(completed);
        }
    }
}
