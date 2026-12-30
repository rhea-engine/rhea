/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_SCENELOADER_H
#define RHEA_SCENELOADER_H

#include <Rhea/Resources/Resource.h>
#include <Rhea/Resources/ResourceLoader.h>
#include <Rhea/Resources/ResourceContext.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Error.h>
#include <unordered_map>
#include <string>

namespace psio
{
	class IOBuffer;
}

namespace rhea
{
	class Application;
	class Unit;
	class SceneResource;

	class SceneLoader
	{
	public:
		static void load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler);
		// Parse a scene definition without loading or materializing resources.
		static Error parseIniFile(std::string name, char* buf, size_t buflen, SceneResource::SceneDefinition& definition);

	private:
		static Error readSceneFormatVersion(const std::unordered_map<std::string, simpleparser::Variant>& values, uint32_t& version);
	};
}
#endif // !RHEA_SCENELOADER_H
