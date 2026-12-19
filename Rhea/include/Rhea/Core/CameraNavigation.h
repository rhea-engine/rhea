/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#pragma once

#include <Rhea/Core/Position.h>
#include <Math/Math.h>
#include <algorithm>
#include <cmath>

namespace rhea::camera_navigation
{
    // Shared, input-independent camera geometry for Ceto and the editor.
    // The application owns the pivot, decides when to consume input and
    // applies the resulting world pose through its own controller.
    inline float frameDistance(float radius, float vertical_half_fov, float aspect,
        float margin = 1.1f)
    {
        const float horizontal_half_fov = std::atan(std::tan(vertical_half_fov) * aspect);
        const float half_fov = (std::min)(vertical_half_fov, horizontal_half_fov);
        return (std::max)(0.02f, margin * radius / std::sin(half_fov));
    }

    inline Position lookAt(const math::Vector3& eye, const math::Vector3& pivot, bool positive_z)
    {
        const auto forward = (pivot - eye).normalizedCopy();
        const auto z = positive_z ? forward : -forward;
        auto right = math::Vector3::UNIT_Y.crossProduct(z);
        if (right.length() < 0.0001f)
            right = math::Vector3::UNIT_X;
        else
            right.normalize();
        const auto up = z.crossProduct(right);
        math::Quaternion rotation;
        rotation.fromAxes(right, up, z);
        return Position(eye, rotation);
    }

    inline bool orbit(Position& pose, const math::Vector3& pivot, float dx, float dy, bool positive_z)
    {
        const auto offset = pose.getTranslation() - pivot;
        const float distance = offset.length();
        if (distance <= 0.00001f || (!dx && !dy))
            return false;

        constexpr float radians_per_pixel = 0.005f;
        constexpr float max_elevation = 85.0f * math::degToRad;
        const float azimuth = std::atan2(offset.x, offset.z) - dx * radians_per_pixel;
        const float elevation = std::clamp(
            std::asin(std::clamp(offset.y / distance, -1.0f, 1.0f)) + dy * radians_per_pixel,
            -max_elevation, max_elevation);
        const float horizontal = distance * std::cos(elevation);
        const auto eye = pivot + math::Vector3(horizontal * std::sin(azimuth),
            distance * std::sin(elevation), horizontal * std::cos(azimuth));
        pose = lookAt(eye, pivot, positive_z);
        return true;
    }

    inline bool pan(Position& pose, math::Vector3& pivot, float dx, float dy,
        float viewport_height, float vertical_half_fov)
    {
        const float distance = (pose.getTranslation() - pivot).length();
        if (viewport_height <= 0.f || distance <= 0.f || (!dx && !dy))
            return false;
        const float units_per_pixel = 2.f * distance * std::tan(vertical_half_fov) / viewport_height;
        const auto delta = pose.getRotation() * math::Vector3(-dx * units_per_pixel, dy * units_per_pixel, 0.f);
        pivot += delta;
        pose.setPosition(pose.getTranslation() + delta);
        return true;
    }

    inline bool zoom(Position& pose, const math::Vector3& pivot, float steps, float min_distance, float max_distance)
    {
        const auto offset = pose.getTranslation() - pivot;
        const float distance = offset.length();
        if (distance <= 0.00001f || !steps || min_distance <= 0.f || max_distance < min_distance)
            return false;
        const float new_distance = std::clamp(distance * std::exp(-steps * 0.15f), min_distance, max_distance);
        pose.setPosition(pivot + offset * (new_distance / distance));
        return new_distance != distance;
    }
}
