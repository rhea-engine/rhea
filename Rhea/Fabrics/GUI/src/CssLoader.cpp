/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/CssLoader.h>

#include <SimpleParser/CssParser.h>
#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/Resources/ResourceList.h>
#include <Rhea/Resources/ResourceService.h>

namespace rhea {

	void CssLoader::load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler)
	{
		psio::Stream* rs = req->getStream();
		psio::IOBuffer* buf = new psio::IOBuffer(64 * 1024);		
		rs->onEnd([app, name, buf, context, handler, res_id, options](size_t buflen) {
			StyleSheet* css = simpleparser::Type::create<StyleSheet>(name);
			std::unordered_map<std::string, std::string> attributes;
			std::unordered_map<std::string, Variant> values;
			css->setup(app, attributes, values);

			if (!buflen) {
				delete buf;
				if (handler)
					handler(Error(), css);
				return;
			}

			std::unique_ptr<simpleparser::CssParser> parser = std::make_unique<simpleparser::CssParser>();
			std::vector<simpleparser::CssParser::Entry> entries;

			int nof_entries = parser->parse(buf->reader(), buflen, entries);
			delete buf;
			if (!nof_entries)
			{
				// TODO check if parse error or empty file
				if (handler)
					handler(Error(), css);
				return;
			}

			// how to find the target?

			css->setStyle(entries);

			// resource to load?
			ResourceList res_list(app, context);			

			for (const auto& ref : css->getReferences()) {
				std::string resolved_id;

				if (!context.normalizeResourceId(ref.value.toString(), resolved_id)) {
					Error error(Error::Code::INVALID_DATA, resolved_id, res_id);
					error.addContext("reference", ref.value.toString());
					delete css;
					if (handler)
						handler(error, nullptr);
					return;
				}

				res_list.push(ref.name, resolved_id);
			}			
			static_cast<ResourceService*>(app->getService("resources"))->loadAsync(res_list, options, [css, handler](ResourceList* rh, ErrorReport err) {
				if (!err.isError())
					err.merge(css->bindLoadedImages(rh));
				
				if (err.isError()) {
					delete css;
					if (handler)
						handler(err, nullptr);
				}
				else {
					if (handler)
						handler(err, css);
				}
				});
			});
		rs->onError([buf, handler, res_id](int err) {
			if (err) {
				delete buf;
				Error error(Error::Code::RESOURCE_ERROR, "Could not read CSS resource", res_id);
				error.addContext("streamerror", std::to_string(err));
				if (handler)
					handler(error, nullptr);
			}
			});
		rs->ReadAsync(buf);
	}
}
