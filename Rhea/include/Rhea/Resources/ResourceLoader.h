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

namespace rhea
{
	class Application;

	class ResourceLoader
	{
	public:
		typedef std::function<void(const std::string&, const std::string&, Application*, ResourceLoadOptions options, orion::ResourceRequest*, ResourceContext, Resource::LoadedHandler)> LoadFunc;

		struct LoaderInfo
		{
			LoadFunc load;
			std::string resource_type_id; // Type ID of the unit returned by the loader.
		};

		static const LoaderInfo* findLoader(const std::string& mime_type);

		// call initialize and register loader by class
		template <class T>
		static void registerLoader(const std::string& mime_type, const std::string& resource_type_id)
		{
			LoadFunc loader = T::load;
			m_loaders[mime_type] = { loader, resource_type_id };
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
