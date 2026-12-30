/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/Resources/ResourceLoader.h>

namespace rhea
{
	std::unordered_map<std::string, ResourceLoader::LoaderInfo> ResourceLoader::m_loaders;

	const ResourceLoader::LoaderInfo* ResourceLoader::findLoader(const std::string& mime_type)
	{
		auto l = m_loaders.find(mime_type);
		if (l == m_loaders.end()) {
			// type not found - try base
			std::string generic(mime_type.substr(0, mime_type.find_first_of("/")) + "/*");
			l = m_loaders.find(generic);
			if (l == m_loaders.end()) {
				// also no generic handler found
				return nullptr;
			}
		}
		return &l->second;
	}

	bool ResourceLoader::load(const std::string& name, const std::string& rid, Application* app, const std::string& mime_type, ResourceLoadOptions options, orion::ResourceRequest* req, const ResourceContext& context, Resource::LoadedHandler handler)
	{
		auto loader = findLoader(mime_type);
		if (!loader) {
			return false;
		}

		// call load on loader
		loader->load(name, rid, app, options, req, context, handler);
		return true;
	}
}