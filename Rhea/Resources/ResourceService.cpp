/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/Resources/ResourceService.h>
#include <Psio/Log.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Resources/Resource.h>
#include <Rhea/Realm.h>
#include <Rhea/Resources/Collection.h>
#include <Rhea/Resources/ResourceList.h>
#include <Rhea/Core/Shader.h>
#include <string_view>

namespace rhea {

	void ResourceService::loadAsync(ResourceList& resreq, ResourceLoadOptions options, OnLoadHandler onLoaded)
	{
		if (resreq.size()) {
			std::shared_ptr<ResourceList> rreq = std::make_shared<ResourceList>(resreq);

			rreq->load(options, [this, rreq, onLoaded](rhea::ErrorReport err) {
				if (onLoaded) {
					onLoaded(rreq.get(), err);
				}
				});
		}
		else {
			onLoaded(&resreq, ErrorReport());
		}
	}


	std::string ResourceService::resourceUriToId(const std::string& resource_id)
	{
		// remove the scheme if present - but keep the "//" for realm resources
		std::string rid = resource_id;
		if (rid.substr(0, 8) == "realm://") {
			rid = rid.substr(6);
		}
		return rid;
	}

	void ResourceService::finishResourceLoad(const std::string& rid, ResourceLoadOptions options, Component* component, ErrorReport report)
	{
		auto& pending = options.batch ? options.batch->pending_resource_loads : m_pending_resource_loads;

		auto it = pending.find(rid);
		if (it == pending.end()) {
			LOG(LOG_ERROR) << "finishResourceLoad: no pending entry for " << rid;
			return;
		}

		auto handlers = std::move(it->second);
		pending.erase(it);
		
		if (options.batch && component && !report.isError())
			options.batch->loaded_resources.insert_or_assign(rid, component);

		for (auto& handler : handlers)
			handler(component, report);
	}

	void ResourceService::loadResource(const std::string& resource_id, const std::string& type_name, std::function<void(Component*, ErrorReport error)> handler)
	{
		ResourceLoadOptions options;
		loadResource(resource_id, options, {}, type_name, handler);
	}

	void ResourceService::loadResource(const std::string& resource_id, ResourceLoadOptions options, const ResourceContext& context, const std::string& type_name, std::function<void(Component*, ErrorReport error)> handler)
	{
		// copy context	

		ResourceContext request_context = context;
		std::string request_uri;

		if (context.context_root.empty()) {
			request_uri = resource_id;

			if (request_uri.compare(0, 2, "//") == 0)
				request_uri = "realm:" + request_uri;
		}
		else {
			if (!request_context.normalizeResourceId(resource_id, request_uri)) {
				LOG(LOG_ERROR) << "Failed to normalize resource id: " << resource_id;
				if (handler) {
					handler(nullptr, Error(Error::Code::INVALID_DATA, "Failed to normalize resource id: " + resource_id, resource_id));
				}
				return;
			}
		}

		// check if already loaded
		if (options.batch) {
			const auto& loaded = options.batch->loaded_resources;
			if (const auto it = loaded.find(request_uri); it != loaded.end()) {
				if (handler)
					handler(it->second, ErrorReport{});
				return;
			}
		}
		else {
			if (auto* resource = doCast<Resource>(m_app->getUnitTree()->find(resourceUriToId(request_uri), false))) {
				if (handler)
					handler(resource, ErrorReport{});
				return;
			}
		}
		constexpr std::string_view builtin_shader_prefix = "realm://rhea/shaders/";
		if (request_uri.compare(0, builtin_shader_prefix.size(), builtin_shader_prefix) == 0) {
			auto* shader = doCast<Shader>(m_app->getUnitTree()->find(resourceUriToId(request_uri), false));
			if (shader) {
				if (handler)
					handler(shader, ErrorReport{});
				return;
			}
		}

		auto& pending = options.batch ? options.batch->pending_resource_loads : m_pending_resource_loads;

		auto [it, first_request] = pending.try_emplace(request_uri);

		if (handler)
			it->second.push_back(std::move(handler));

		if (!first_request)
			return; // already loading, handler will be called when done

		if (options.staging_root && request_uri.compare(0, 8, "realm://") == 0) {
			const std::string staged_id = options.staging_root->getPath() + resourceUriToId(request_uri);

			if (auto* unit = doCast<Unit>(m_app->getUnitTree()->find(staged_id, false))) {
				finishResourceLoad(request_uri, options, unit, ErrorReport{});
				return;
			}
		}

		LOG(LOG_INFO) << "loading resource: " + request_uri;
		orion::ResourceRequest* req = nullptr;

		orion::AddressResult addr_result = orion::ResourceAddress::parse(request_uri);
		if (!addr_result.success) {
			finishResourceLoad(request_uri, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_uri, request_uri));
			return;
		}
		req = m_app->getFS()->getResource(addr_result.address);

		req->resolve([this, request_context, request_uri, options](orion::ResourceRequest* req, orion::Error err) {
			completeLoadResource(request_uri, options, request_context, req, err);
			});
	}

	void ResourceService::completeLoadResource(const std::string& request_id, ResourceLoadOptions options, const ResourceContext& context, orion::ResourceRequest* req, orion::Error err)
	{
		if (err != orion::Error::OK) {
			finishResourceLoad(request_id, options, nullptr, translateLoadError(err, request_id));
			return;
		}

		// we got the resource
		std::string logical_rid;

		// copy context
		ResourceContext loaded_context = context;

		//  effective address of the resource
		auto context_address = req->getEffectiveAddress();
		if (!context_address) {
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
			return;
		}
		std::string uri = context_address->toString();

		auto requested_address_result = req->getAddress();
		if (!requested_address_result) {
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
			return;
		}
		orion::ResourceAddress requested_address = requested_address_result.value();

		auto context_parent_result = context_address->parent();
		if (!context_parent_result.success) {
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
			return;
		}
		if (requested_address.scheme() != orion::AddressScheme::Realm) {
			// not a realm - we need a mount point realm
			std::string realm_name = m_app->getFS()->getOrCreateProjectRealm(context_parent_result.address);
			if (realm_name.empty()) {
				LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to get or create realm for path " << context_parent_result.address.toString();
				finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Failed to get or create realm for resource " + request_id, request_id));
				return;
			}
			Realm* realm = doCast<Realm>(m_app->getUnitTree()->find(realm_name, false));
			if (!realm) {
				realm = new Realm(realm_name);
				realm->setup(m_app, { { "path", context_parent_result.address.toString() } }, {});
				if (!m_app->getUnitTree()->addChild(realm)) {
					LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to add realm " << realm->getPathName();
					delete realm;
					finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Failed to add realm for resource " + request_id, request_id));
					return;
				}
			}
			const std::string mount_root = "realm://" + realm_name + "/";
			std::string path = context_address->path();
			if (path.size() && path.back() == '/')
				path.pop_back();
			const std::string filename = path.substr(context_parent_result.address.path().size());

			logical_rid = mount_root + filename;

			// A dependency does NOT take over the project root.
			if (loaded_context.context_root.empty())
				loaded_context.context_root = mount_root;
		}
		else {
			logical_rid = request_id;
			if (loaded_context.context_root.empty()) {
				auto logical_parent = requested_address.parent();
				if (!logical_parent.success) {
					finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
					return;
				}
				loaded_context.context_root = logical_parent.address.toString();
			}
		}

		// check if alredy loaded
		if (!options.batch) {
			auto* cached = m_app->getUnitTree()->find(resourceUriToId(logical_rid), false);
			if (cached) {
				finishResourceLoad(request_id, options, cached, Error());
				return;
			}
		}

		auto logical_address_result = orion::ResourceAddress::parse(logical_rid);
		if (!logical_address_result.success) {
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
			return;
		}
		auto logical_address = logical_address_result.address;
		std::string realm_name = logical_address.authority();
		auto parent_path_result = logical_address.parent();
		if (!parent_path_result.success) {
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Invalid resource address: " + request_id, request_id));
			return;
		}
		std::string parent_path = parent_path_result.address.toString();
		loaded_context.source_directory = parent_path;
		std::string name_path = logical_address.path();
		while (name_path.size() > 1 && name_path.back() == '/')
			name_path.pop_back();
		const auto slash = name_path.find_last_of('/');
		const std::string basename =
			slash == std::string::npos
			? name_path
			: name_path.substr(slash + 1);

		// get the realm parent unit (or create it if it doesn't exists)
		Component* realm_unit = m_app->getUnitTree()->find(realm_name, false);
		if (!realm_unit) {
			// add the realm
			realm_unit = (Component*)new Realm(req->getRealm(), realm_name);
			if (!m_app->getUnitTree()->addChild(realm_unit)) {
				LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to add realm " << realm_name;
				delete realm_unit;
				finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Failed to add realm " + realm_name, request_id));
				return;
			}
		}

		// find the unit parent and create the folders if necessary
		std::string parent_id = resourceUriToId(parent_path);

		if (options.staging_root) {
			auto* staging_root = options.staging_root;
			if (!staging_root) {
				finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DEFINITION, "Missing reload staging root", request_id));
				return;
			}

			parent_id = staging_root->getPath() + parent_id;
		}

		auto* parent_unit = doCast<Unit>(m_app->getUnitTree()->find(parent_id, true));
		if (!parent_unit) {
			// should not happen
			finishResourceLoad(request_id, options, nullptr, Error(Error::Code::NOT_FOUND, "Parent unit not found: " + parent_path, request_id));
			return;
		}

		if (req->getStream()->IsDir()) {
			// sepcial case for directory
			Collection* collection = new Collection(basename, "//core/collection");
			collection->readFromStream(req->getStream());
			if (!parent_unit->addChild(collection)) {
				std::string path = collection->getPathName();
				LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to add collection " << path << " to parent " << parent_unit->getPath();
				delete collection;
				finishResourceLoad(request_id, options, nullptr, Error(Error::Code::INVALID_DATA, "Failed to add collection " + path + " to parent " + parent_unit->getPath(), request_id));
				return;
			}
			finishResourceLoad(request_id, options, collection, Error());
			return;
		}

		// call loader for resource mime type

		// get from request
		std::string mime = req->getMimeType();
		if (mime.length()) {
			if (m_resource_loader.load(basename, logical_rid, m_app, mime, options, req, loaded_context, [this, options, parent_unit, request_id, logical_rid](ErrorReport err, Component* component) {

				if (err.isError()) {
					if (component) {
						LOG(LOG_ERROR) << "LoadResource(" << logical_rid << "): Failed to load component " << component->getPathName();
						delete component;
					}
					finishResourceLoad(request_id, options, nullptr, err);
					return;
				}

				if (!component) {
					err.addError(Error(Error::Code::INVALID_DATA, "Resource loader returned no component.", request_id));
					finishResourceLoad(request_id, options, nullptr, err);
					return;
				}

				// add it to tree
				if (!parent_unit->addChild(component)) {
					std::string path = component->getPathName();
					LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to add component " << path << " to parent " << parent_unit->getPath();
					delete component;
					err.addError(Error(Error::Code::INVALID_DATA, "Failed to add component " + path + " to parent " + parent_unit->getPath(), request_id));
					finishResourceLoad(request_id, options, nullptr, err);
					return;
				}

				finishResourceLoad(request_id, options, component, err);
				}))
				return;
			LOG(LOG_ERROR) << "No loader for mime type " + mime;
		}
		else
			LOG(LOG_ERROR) << "No mime type for " + request_id;

		// this is only called for unhandled or unknown mime types

		// create a generic resource unit
		Resource* component = new Resource(basename, "//meworla/resource");

		// call load of unit
		component->load(req, [this, options, parent_unit, component, request_id, logical_rid](ErrorReport result) {

			if (result.isError()) {
				std::string path = component->getPathName();
				delete component;
				LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to load component " << path;
				return finishResourceLoad(request_id, options, nullptr, result);
			}

			// add it to tree
			if (!parent_unit->addChild(component)) {
				std::string path = component->getPathName();
				LOG(LOG_ERROR) << "LoadResource(" << request_id << "): Failed to add component " << path << " to parent " << parent_unit->getPath();
				delete component;
				result.addError(Error(Error::Code::INVALID_DATA, "Failed to add component " + path + " to parent " + parent_unit->getPath(), request_id));
				return finishResourceLoad(request_id, options, nullptr, result);
			}

			return finishResourceLoad(request_id, options, component, result);
			});
	}
}