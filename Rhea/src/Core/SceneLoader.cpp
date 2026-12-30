/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <memory>

#define NOMINMAX
#include "Rhea/UnitTree.h"
#include "Rhea/Core/SceneLoader.h"
#include "Rhea/Application.h"
#include "SimpleParser/IniFileParser.h"
#include <Psio/Log.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Core/SceneFormat.h>
#include <Rhea/Resources/ResourceService.h>
#include <limits>

namespace rhea
{	
	void SceneLoader::load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler)
	{
		psio::Stream* rs = req->getStream();
		psio::IOBuffer* buf = new psio::IOBuffer(64 * 1024);
		rs->onEnd([req, handler, buf, app, name, context, res_id](size_t buflen) {
			SceneResource::SceneDefinition scene_def;
			Error err = parseIniFile(name, buf->reader(), buflen, scene_def);
			if (err.isError()) {
				err.setResourceId(res_id);
				if (handler)
					handler(err, nullptr);
				delete buf;
				return;
			}
			SceneResource* scene_res = new SceneResource(name);
			scene_res->setup(app);
			const std::string source_resource_id = app->getService<ResourceService>()->resourceUriToId(res_id);
			scene_res->setDefinition(scene_def, context, source_resource_id);
			handler(rhea::Error(), scene_res);
			delete buf;
			});
		rs->onError([buf, handler, res_id](int err) {
			delete buf;
			orion::Error orion_error = orion::translateTransportError(err);
			Error error = translateLoadError(orion_error, res_id);
			error.addContext("stream_error", std::to_string(err));
			if (handler)
				handler(error, nullptr);
			});
		rs->ReadAsync(buf);
	}

	Error SceneLoader::parseIniFile(std::string name, char* buf, size_t buflen, SceneResource::SceneDefinition &definition)
	{
		std::unique_ptr<simpleparser::IniFileParser> parser = std::make_unique<simpleparser::IniFileParser>();
		std::vector<simpleparser::IniFileParser::Section> sections;

		simpleparser::IniFileParser::Error err = parser->parse(buf, buflen, sections);

		if (err != simpleparser::IniFileParser::Error::PARSE_OK) {
			LOG(LOG_ERROR) << "Failed to parse scene file: " << name;
			return Error(Error::Code::INVALID_DATA, "Failed to parse scene file: " + name, name);
		}		
		SceneResource::SceneDefinition scene_def;

		// initialize the scene
		scene_def.root.name = name;
		scene_def.root.type_name = "//rhea/scene";

		// The optional root section must occur exactly once and first.
		for (size_t i = 1; i < sections.size(); ++i) {
			if (sections[i].section_name == "scene")
				return Error(Error::Code::INVALID_DATA, "The [scene] section must be the first section and must not be repeated.", name);
		}

		if (!sections.empty() && sections.front().section_name == "scene")
		{
			const auto& section = sections.front();

			// Read and validate format version
			auto error = readSceneFormatVersion(section.values, scene_def.format_version);

			if (error.isError()) {
				error.setResourceId(name);
				return error;
			}

			const auto type_it = section.values.find("type");

			if (type_it != section.values.end() && type_it->second.length())
			{
				scene_def.root.type_name = type_it->second.toString();
			}

			const auto name_it = section.values.find("name");

			if (name_it != section.values.end() && name_it->second.length())
			{
				scene_def.root.name = name_it->second.toString();
			}

			scene_def.root.attributes = section.attributes;
			scene_def.root.values = section.values;

			// Reserved document metadata, not a root property
			scene_def.root.values.erase("format_version");
		}
		if (scene_def.format_version == sceneformat::UnspecifiedVersion)
		{
			LOG(LOG_WARNING) << "Scene file has no format version: " << name;
		}
		
		// get all resources packed in this file 
	
		Error result;
		for (auto section : sections) {
			if (section.section_name == "scene")
				continue;

			// split path into basename and path
			std::string path = section.section_name;
			size_t rpos = path.find_last_of("/");
			if (rpos == path.length()) {
				// one trailing delim
				rpos = path.find_last_of("/", 1);
			}
			std::string ppath;
			if (rpos != std::string::npos) {
				// create the unit and set config params
				ppath = path.substr(0, rpos);
				path = path.substr(rpos + 1);
			}

			SceneResource::NodeDefinition node;
			node.node_id = section.section_name;
			node.parent_id = ppath;
			node.name = path;
			node.attributes = section.attributes;
			if (section.values.find("type") == section.values.end()) {
				LOG(LOG_ERROR) << "Type name not set for resource: " << section.section_name;
				if (!result.isError()) {
					Error type_err(Error::Code::INVALID_DATA, "Type name not set for resource: " + section.section_name, section.section_name);
					type_err.addContext("node", section.section_name);
					type_err.addContext("property", "type");
					result = type_err;
				}
				continue;
			}
			node.type_name = section.values["type"].toString();
			node.values = section.values;

			scene_def.nodes.push_back(node);
		}

		if (result.isError()) {
			return result;
		}
		definition = scene_def;
		return Error();
	}

	Error SceneLoader::readSceneFormatVersion(const std::unordered_map<std::string, simpleparser::Variant>& values, uint32_t& version)
	{
		version = sceneformat::UnspecifiedVersion;

		const auto it = values.find("format_version");

		if (it == values.end())
			return {};

		const auto& value = it->second;

		if (value.getType() != simpleparser::Type::get(simpleparser::Type::BaseType::INT))
		{
			return Error(Error::Code::INVALID_DATA, "Scene format version must be an integer.");
		}

		const auto number = value.toInt64();

		if (number <= 0 || number > std::numeric_limits<uint32_t>::max())
		{
			return Error(Error::Code::INVALID_DATA, "Invalid scene format version.");
		}

		version = static_cast<uint32_t>(number);

		if (!sceneformat::isSupported(version))
		{
			Error error(Error::Code::UNSUPPORTED_FORMAT, "Unsupported scene format version: " + std::to_string(version));

			error.addContext("format_version", std::to_string(version));
			error.addContext("min_supported_version", std::to_string(sceneformat::MinSupportedVersion));
			error.addContext("max_supported_version",std::to_string(sceneformat::CurrentVersion));
			return error;
		}

		return {};
	}
}
