/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_RESOURCESERVICE_H
#define RHEA_RESOURCESERVICE_H

#include <Rhea/Service.h>
#include <Rhea/Resources/ResourceLoader.h>
#include <Rhea/Resources/ResourceLoadOptions.h>
#include <unordered_map>
#include <queue>

namespace rhea
{
	class ResourceList;

	class ResourceService : public Service
	{
		RECLASS(ResourceService, Service, "//rhea/resource_service")
	public:
		ResourceService(std::string name, std::string type_name) :
			Service("ResourceManager", type_name)
		{}

		typedef std::function<void(ResourceList*, ErrorReport)> OnLoadHandler;

		void loadAsync(ResourceList& resreq, ResourceLoadOptions options, OnLoadHandler onLoaded);

		// get a resource and load it as type
		void loadResource(const std::string& resource_id, const std::string& type_name, std::function<void(Component*, ErrorReport error)> handler);
		void loadResource(const std::string& resource_id, ResourceLoadOptions options, const ResourceContext& context, const std::string& type_name, std::function<void(Component*, ErrorReport error)> handler);
		void completeLoadResource(const std::string& resource_id, ResourceLoadOptions options, const ResourceContext& context, orion::ResourceRequest* req, orion::Error err);

		std::string resourceUriToId(const std::string& resource_id);

		// get the resource loader
		ResourceLoader* getResourceLoader() { return &m_resource_loader; }

	protected:
		ResourceLoader m_resource_loader;
	
		void finishResourceLoad(const std::string& rid, ResourceLoadOptions options, Component* component, ErrorReport report);
		std::unordered_map<std::string, std::vector<ResourceLoadHandler>> m_pending_resource_loads;
	};
}

#endif // !RHEA_RESOURCESERVICE_H
