/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#define NOMINMAX
#include <gtest/gtest.h>
#include <Rhea/Application.h>
#include <Rhea/Core/Material.h>
#include <Rhea/Core/Shader.h>
#include <Rhea/UnitTree.h>
#include <limits>

std::vector<std::unique_ptr<rhea::IFabric>> createFabrics() { return {}; }

namespace
{
    using namespace rhea;
    using simpleparser::Variant;
    using simpleparser::Type;
    using InputType = Shader::InputType;

    Variant array(std::initializer_list<Variant> values)
    {
        return Variant(std::vector<Variant>(values));
    }

    void expectFloats(const Variant& value, std::initializer_list<float> expected)
    {
        ASSERT_TRUE(value.isArray());
        ASSERT_EQ(value.size(), expected.size());
        int i = 0;
        for (auto number : expected) {
            EXPECT_EQ(value[i].getType(), Type::get(Type::BaseType::FLOAT));
            EXPECT_FLOAT_EQ(value[i++].toFloat(), number);
        }
    }

    void expectRejected(InputType type, const Variant& value)
    {
        Variant result = "unchanged";
        EXPECT_FALSE(Shader::normalizeMaterialInputValue(type, value, result));
        EXPECT_EQ(result, Variant("unchanged"));
    }

    TEST(MaterialInputValueTest, NormalizesNumericScalarsWithoutCoercingOtherTypes)
    {
        Variant result;
        ASSERT_TRUE(Shader::normalizeMaterialInputValue(InputType::kFloat, 3, result));
        EXPECT_EQ(result.getType(), Type::get(Type::BaseType::FLOAT));
        EXPECT_FLOAT_EQ(result.toFloat(), 3.0f);
        ASSERT_TRUE(Shader::normalizeMaterialInputValue(InputType::kFloat, -0.25f, result));
        EXPECT_FLOAT_EQ(result.toFloat(), -0.25f);
        ASSERT_TRUE(Shader::normalizeMaterialInputValue(InputType::kInt, -3.0f, result));
        EXPECT_EQ(result.getType(), Type::get(Type::BaseType::INT));
        EXPECT_EQ(result.toInt(), -3);
        for (auto value : {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
            ASSERT_TRUE(Shader::normalizeMaterialInputValue(InputType::kInt, value, result));
            EXPECT_EQ(result.toInt(), value);
        }
        for (const auto& value : {Variant(), Variant(true), Variant("2"), array({2}),
                Variant(std::numeric_limits<float>::infinity()), Variant(std::numeric_limits<float>::quiet_NaN())}) {
            expectRejected(InputType::kFloat, value);
            expectRejected(InputType::kInt, value);
        }
        expectRejected(InputType::kInt, 1.5f);
        expectRejected(InputType::kInt, 2147483648.0f);
        expectRejected(InputType::kInt, std::numeric_limits<int64_t>::max());
    }

    TEST(MaterialInputValueTest, ValidatesVectorDimensionsAndComponents)
    {
        Variant result;
        ASSERT_TRUE(Shader::normalizeMaterialInputValue(InputType::kVector2, array({2, -0.5f}), result));
        expectFloats(result, {2.0f, -0.5f});
        for (auto type : {InputType::kVector4, InputType::kColor}) {
            ASSERT_TRUE(Shader::normalizeMaterialInputValue(type, array({2, 0.5f, 0}), result));
            expectFloats(result, {2, 0.5f, 0, 1});
            ASSERT_TRUE(Shader::normalizeMaterialInputValue(type, array({1, 2, 3, 0.25f}), result));
            expectFloats(result, {1, 2, 3, 0.25f});
            expectRejected(type, array({1, 2}));
            expectRejected(type, array({1, 2, 3, 4, 5}));
            expectRejected(type, array({1, 2, true}));
            expectRejected(type, array({1, 2, std::numeric_limits<float>::infinity()}));
        }
        expectRejected(InputType::kVector2, 2);
        expectRejected(InputType::kVector2, array({1}));
        expectRejected(InputType::kVector2, array({1, 2, 3}));
        expectRejected(InputType::kVector2, array({1, "2"}));
    }

    class TestApplication : public Application
    {
    public:
        void initializeTree()
        {
            m_unit_tree = std::make_unique<UnitTree>("/", "//rhea/unit_tree");
            m_unit_tree->setup(this);
        }
        void onScene(Scene*) override {}
    };

    TEST(MaterialInputValueTest, ShaderDefaultsAndMaterialOverridesAgreeInBothStages)
    {
        Component::_register_Component();
        Unit::_register_Unit();
        UnitTree::_register_UnitTree();
        Shader::_register_Shader();
        Material::_register_Material();

        TestApplication app;
        app.initializeTree();
        auto* parent = doCast<Unit>(app.getUnitTree()->find("//rhea/shaders", true));
        ASSERT_NE(parent, nullptr);
        auto shader = std::make_unique<Shader>("test");
        shader->setup(&app, {}, {
            {"material_slots_ps", array({"ROUGHNESS", "COUNT", "TINT", "UV", "BAD"})},
            {"default_roughness", 0.5f}, {"type_count", "int"}, {"default_count", 4.0f},
            {"type_tint", "color"}, {"default_tint", array({0.25f, 0.5f, 1})},
            {"type_uv", "vector2"}, {"type_bad", "vector4"}, {"default_bad", array({1, 2})},
            {"material_slots_vs", array({"OFFSET", "POWER", "VS_COUNT", "VS_COLOR"})},
            {"default_offset", array({2, 3})}, {"type_power", "float"}, {"default_power", 2},
            {"type_vs_count", "int"}, {"type_vs_color", "vector4"}, {"default_vs_color", array({1, 2, 3, 4})},
        });
        ASSERT_TRUE(parent->addChild(shader.get()));
        auto* s = shader.release();
        expectFloats(s->getInputSlot("TINT")->default_value, {0.25f, 0.5f, 1, 1});
        expectFloats(s->getInputSlot("BAD")->default_value, {0, 0, 0, 0});
        expectFloats(s->getInputSlot("UV")->default_value, {0, 0});
        EXPECT_EQ(s->getInputSlot("COUNT")->default_value, Variant(4));
        EXPECT_EQ(s->getInputSlotVS("VS_COUNT")->default_value, Variant(0));

        Material material("material");
        material.setup(&app, {}, {{"shader", "//rhea/shaders/test"},
            {"roughness", "invalid"}, {"count", 7.0f}, {"tint", array({2, 3, 4})},
            {"uv", array({8, 9})}, {"offset", array({1})}, {"power", 6},
            {"vs_count", 1.5f}, {"vs_color", array({0.5f, 0.25f, 0.75f, 0.125f})}});
        material.ready();
        ASSERT_EQ(material.getShader(), s);
        EXPECT_FLOAT_EQ(material.getFloat(s->getInputSlot("ROUGHNESS")->slot_id), 0.5f);
        EXPECT_EQ(material.getInt(s->getInputSlot("COUNT")->slot_id), 7);
        EXPECT_EQ(material.getColor(s->getInputSlot("TINT")->slot_id), math::Color(2, 3, 4, 1));
        const auto uv = material.getFloat2(s->getInputSlot("UV")->slot_id);
        EXPECT_FLOAT_EQ(uv.x, 8); EXPECT_FLOAT_EQ(uv.y, 9);
        const auto offset = material.getFloat2VS(s->getInputSlotVS("OFFSET")->slot_id);
        EXPECT_FLOAT_EQ(offset.x, 2); EXPECT_FLOAT_EQ(offset.y, 3);
        EXPECT_FLOAT_EQ(material.getFloatVS(s->getInputSlotVS("POWER")->slot_id), 6);
        EXPECT_EQ(material.getIntVS(s->getInputSlotVS("VS_COUNT")->slot_id), 0);
        EXPECT_EQ(material.getColorVS(s->getInputSlotVS("VS_COLOR")->slot_id), math::Color(0.5f, 0.25f, 0.75f, 0.125f));
    }
}
