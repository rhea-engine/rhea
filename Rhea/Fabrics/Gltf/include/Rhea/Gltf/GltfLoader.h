/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GLTF_LOADER_H
#define RHEA_GLTF_LOADER_H

#include <Rhea/Resources/Resource.h>
#include <Rhea/Resources/ResourceLoader.h>

namespace rhea
{
	class GltfLoader
	{
	public:
		static void load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler) {
			load_impl(name, res_id, app, options, req, context, handler);
		}
		static void load_impl(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler, bool is_binary = false);
		static ResourceDependencies inspectDependencies(std::istream& stream)
		{
			return inspectDependenciesImpl(stream, false);
		}
		static ResourceDependencies inspectDependenciesImpl(std::istream& stream, bool is_binary);
	};
}	
#endif // !RHEA_GLTF_LOADER_H
