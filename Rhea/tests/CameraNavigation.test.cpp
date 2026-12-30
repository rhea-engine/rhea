/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#define NOMINMAX
#include <gtest/gtest.h>
#include <Rhea/Core/CameraNavigation.h>
#include <Rhea/Input/InputEvent.h>

namespace nav = rhea::camera_navigation;
using math::Vector3;

TEST(CameraNavigation, OrbitKeepsDistanceAndLooksAtPivotForBothCameraAxes)
{
    const Vector3 pivot(12.f, 3.f, -9.f);
    const Vector3 eye = pivot + Vector3(8.f, 12.f, 16.f);
    for (bool positive_z : {false, true}) {
        auto pose = nav::lookAt(eye, pivot, positive_z);
        const float distance = (eye - pivot).length();
        ASSERT_TRUE(nav::orbit(pose, pivot, 70.f, -35.f, positive_z));
        EXPECT_NEAR((pose.getTranslation() - pivot).length(), distance, 0.001f);
        const auto axis = positive_z ? Vector3::UNIT_Z : -Vector3::UNIT_Z;
        const auto forward = pose.getRotation() * axis;
        EXPECT_TRUE(forward.equals((pivot - pose.getTranslation()).normalizedCopy(), 0.0001f));
        const auto right = pose.getRotation() * Vector3::UNIT_X;
        EXPECT_NEAR(right.y, 0.f, 0.0001f);
    }
}

TEST(CameraNavigation, ElevationIsClamped)
{
    const Vector3 pivot(0.f, 0.f, 0.f);
    auto pose = nav::lookAt(Vector3(0.f, 0.f, -10.f), pivot, true);
    ASSERT_TRUE(nav::orbit(pose, pivot, 0.f, 10000.f, true));
    const auto direction = (pose.getTranslation() - pivot).normalizedCopy();
    EXPECT_NEAR(direction.y, std::sin(85.f * math::degToRad), 0.0001f);
}

TEST(CameraNavigation, PanTranslatesEyeAndPivotTogether)
{
    Vector3 pivot(0.f, 0.f, 0.f);
    auto pose = nav::lookAt(Vector3(0.f, 0.f, -10.f), pivot, true);
    const auto before = pose.getTranslation() - pivot;
    ASSERT_TRUE(nav::pan(pose, pivot, 30.f, 20.f, 600.f, 0.4f));
    EXPECT_TRUE((pose.getTranslation() - pivot).equals(before, 0.0001f));
    EXPECT_LT(pivot.x, 0.f);
    EXPECT_GT(pivot.y, 0.f);
}

TEST(CameraNavigation, ZoomIsBoundedAndPreservesDirection)
{
    const Vector3 pivot(0.f, 0.f, 0.f);
    auto pose = nav::lookAt(Vector3(0.f, 0.f, -10.f), pivot, true);
    ASSERT_TRUE(nav::zoom(pose, pivot, 1000.f, 0.25f, 100.f));
    EXPECT_NEAR(pose.getTranslation().z, -0.25f, 0.0001f);
    ASSERT_TRUE(nav::zoom(pose, pivot, -1000.f, 0.25f, 100.f));
    EXPECT_NEAR(pose.getTranslation().z, -100.f, 0.001f);
}

TEST(CameraNavigation, NarrowViewportRequiresGreaterFramingDistance)
{
    EXPECT_GT(nav::frameDistance(5.f, 0.4f, 0.5f),
        nav::frameDistance(5.f, 0.4f, 2.f));
}

TEST(CameraNavigation, RealWheelDeltaProducesOneZoomStepPerNotch)
{
    const Vector3 pivot(0.f, 0.f, 0.f);
    auto pose = nav::lookAt(Vector3(0.f, 0.f, -100.f), pivot, true);
    rhea::InputEvent input;
    input.wheelY = 120;
    ASSERT_TRUE(nav::zoom(pose, pivot, input.wheelYSteps(), 0.2f, 90000.f));
    EXPECT_NEAR(pose.getTranslation().z, -100.f * std::exp(-0.15f), 0.001f);
    input.wheelY = -120;
    ASSERT_TRUE(nav::zoom(pose, pivot, input.wheelYSteps(), 0.2f, 90000.f));
    EXPECT_NEAR(pose.getTranslation().z, -100.f, 0.001f);
    input.wheelY = 30;
    EXPECT_FLOAT_EQ(input.wheelYSteps(), 0.25f);
}
