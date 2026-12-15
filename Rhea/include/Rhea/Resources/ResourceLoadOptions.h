/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_RESOURCELOADOPTIONS_H
#define RHEA_RESOURCELOADOPTIONS_H

#include <functional>
#include <unordered_map>
#include <vector>
#include <string>
#include <Rhea/Component.h>
#include <Rhea/Error.h>
#include <Rhea/Unit.h>

namespace rhea
{
	using ResourceLoadHandler = std::function<void(Component*, ErrorReport)>;

	struct ResourceLoadBatch {
		std::unordered_map<std::string, std::vector<ResourceLoadHandler>> pending_resource_loads;
		std::unordered_map<std::string, Component*> loaded_resources;
	};

	struct ResourceLoadOptions {
		std::shared_ptr<ResourceLoadBatch> batch;
		Unit* staging_root = nullptr;
	};
}

#endif // !RHEA_RESOURCELOADOPTIONS_H