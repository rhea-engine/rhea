/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_RESOURCELOADER_H
#define RHEA_RESOURCELOADER_H

#include <Rhea/Resources/Resource.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Resources/ResourceLoadOptions.h>
#include <unordered_map>
#include <functional>
#include <istream>
#include <vector>

namespace rhea
{
	class Application;

	struct ResourceDependencies
	{
		// Direct external references as written in the source document.
		// Resolving and traversing them is the caller's responsibility.
		std::vector<std::string> dependency_references;
		ErrorReport error;
	};

	class ResourceLoader
	{
	public:
		typedef std::function<void(const std::string&, const std::string&, Application*, ResourceLoadOptions options, orion::ResourceRequest*, ResourceContext, Resource::LoadedHandler)> LoadFunc;

		using InspectDependenciesFunc = std::function<ResourceDependencies(std::istream&)>;

		struct LoaderInfo
		{
			LoadFunc load;
			std::string resource_type_id; // Type ID of the unit returned by the loader.
			InspectDependenciesFunc inspect_dependencies;
		};

		static const LoaderInfo* findLoader(const std::string& mime_type);

		// call initialize and register loader by class
		template <class T>
		static void registerLoader(const std::string& mime_type, const std::string& resource_type_id, InspectDependenciesFunc inspector = {})
		{
			LoadFunc loader = T::load;
			m_loaders[mime_type] = { loader, resource_type_id, std::move(inspector) };
		}

		// load a resource
		// returns false if no loader found
		bool load(const std::string& name, const std::string& rid, Application* app, const std::string& mime_type, ResourceLoadOptions options,	orion::ResourceRequest* req, const ResourceContext& context, Resource::LoadedHandler handler);

	protected:

		// loader database
		static std::unordered_map<std::string, LoaderInfo> m_loaders;
	};
}

#endif // !RHEA_RESOURCELOADER_H
