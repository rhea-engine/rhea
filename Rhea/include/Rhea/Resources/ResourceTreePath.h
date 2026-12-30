/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#pragma once

#include <Rhea/Resources/ResourceContext.h>
#include <optional>

namespace rhea
{
    // Physical UnitTree paths keep the existing staging layout, including
    // the double slash between the staging root and the logical realm.
    inline std::string getStagedTreePath(const std::string& logical_path, const std::string& staging_root)
    {
        return staging_root + logical_path;
    }

    // Built-in shaders and their dependencies are shared across sessions.
    // Other realm resources must be looked up in the selected session only.
    inline std::optional<std::string> getResourceTreePath(const std::string& resource_id, const std::string& staging_root = {})
    {
        const bool realm_uri = resource_id.compare(0, 8, "realm://") == 0;
        if (!realm_uri && resource_id.compare(0, 2, "//") != 0)
            return std::nullopt;

        const auto path = realm_uri ? resource_id.substr(6) : resource_id;
        if (path.size() <= 2)
            return std::nullopt;
        constexpr std::string_view shared_shader_prefix = "//rhea/shaders/";
        if (path.compare(0, shared_shader_prefix.size(), shared_shader_prefix) == 0 || path == "//rhea/shaders")
            return path;

        // A programmatically constructed Ref may already contain its physical
        // staging path. Canonical realm URIs, however, are always logical.
        if (!realm_uri && !staging_root.empty() && (path == staging_root || path.compare(0, staging_root.size() + 1, staging_root + "/") == 0))
            return path;

        return getStagedTreePath(path, staging_root);
    }

    inline std::optional<std::string> getReferenceTreePath(const std::string& id, const std::string& base_path, const std::string& staging_root)
    {
        if (ResourceContext::isLocalReference(id)) {
            // base_path is already the physical instance path.
            if (!base_path.empty())
                return base_path + "/" + id;
            return getStagedTreePath("//" + id, staging_root);
        }
        // Source/project-relative references must have been normalized by
        // ResourceContext first. Non-realm URIs must be loaded before lookup.
        return getResourceTreePath(id, staging_root);
    }
}
