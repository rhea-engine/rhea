/*
 * Copyright (c) 2019-2026 Meworla
 * Licensed under the MIT License.
 */
#pragma once

#include <Orion/ResourceAddress.h>
#include <optional>
#include <string>

namespace rhea
{
    // Canonical UnitTree parent of a loaded scene definition, without a
    // trailing slash or any runtime staging prefix. Accept both realm forms.
    inline std::optional<std::string> getSceneSourceParentPath(const std::string& source_resource_id)
    {
        const auto source = orion::ResourceAddress::parse(source_resource_id.compare(0, 2, "//") == 0
            ? "realm:" + source_resource_id : source_resource_id);
        if (!source.success || source.address.scheme() != orion::AddressScheme::Realm ||
            source.address.path().empty() || source.address.path().back() == '/')
            return std::nullopt;
        const auto parent = source.address.parent();
        if (!parent.success) return std::nullopt;
        auto path = parent.address.toString().substr(6);
        path.pop_back();
        return path;
    }

    // Materialized scene/library roots are siblings of their source file.
    // root_name is the actual configured instance name, NOT the filename.
    // Return a UnitTree path (not a file URI), independent of staging.
    inline std::optional<std::string> getMaterializedScenePath(const std::string& source_resource_id, const std::string& root_name)
    {
        if (root_name.empty() || root_name == "." || root_name == ".." || root_name.find_first_of("/\\") != std::string::npos)
            return std::nullopt;
        const auto parent = getSceneSourceParentPath(source_resource_id);
        if (!parent) return std::nullopt;
        return *parent + "/" + root_name;
    }
}
