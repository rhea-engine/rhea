#ifndef RHEA_RESOURCECONTEXT_H
#define RHEA_RESOURCECONTEXT_H

#include <string>
#include <string_view>
#include <Orion/ResourceAddress.h>

namespace rhea
{
    struct ResourceContext {
        std::string context_root;
        std::string source_directory;
		std::string realm_alias;

		static bool hasScheme(std::string_view id)
		{
			const auto colon = id.find(':');
			const auto separator = id.find_first_of("/?#");
			return colon != std::string_view::npos && (separator == std::string_view::npos || colon < separator);
		}

		// Bare names refer to units in the current scene instance. In contrast,
		// normalizeResourceId also accepts bare file names for resource requests.
		static bool isLocalReference(std::string_view id)
		{
			return !id.empty() && id.front() != '/' && id.front() != '.' && !hasScheme(id);
		}

		bool normalizeReferenceId(const std::string& id, std::string& address) const
		{
			if (id.empty() || isLocalReference(id)) {
				address = id;
				return true;
			}
			return normalizeResourceId(id, address);
		}

		// normalize rid to absolute path based on context_root and source_directory
		bool normalizeResourceId(const std::string& rid, std::string& address) const {

			auto fail = [&](const std::string& message) {
				address = message;
				return false;
				};

			auto finish = [&](const orion::AddressResult& result) {
				if (!result.success)
					return fail(result.error.message);

				const auto& target = result.address;
				if (target.scheme() != orion::AddressScheme::Realm || realm_alias.empty() || target.authority() != realm_alias) {
					address = target.toString();
					return true;
				}

				const auto root = orion::ResourceAddress::parse(context_root);
				if (!root.success || root.address.scheme() != orion::AddressScheme::Realm)
					return fail("Realm alias requires a realm project root");

				const auto bound = orion::ResourceAddress::parse("realm://" + root.address.authority() + target.path());
				if (!bound.success)
					return fail(bound.error.message);

				address = bound.address.toString();
				return true;
				};

			if (rid.empty()) {
				return fail("error: Resource ID is empty");
			}

			if (rid.compare(0, 2, "//") == 0) {
				return finish(orion::ResourceAddress::parse("realm:" + rid));
			}

			// A colon before any path/query/fragment separator indicates
			// a scheme. Let the parser validate it, including unknown schemes.
			// already normalized?
			if (hasScheme(rid)) {
				return finish(orion::ResourceAddress::parse(rid));
			}
			const bool project_relative = rid.front() == '/';
			const std::string& base_text = project_relative ? context_root : source_directory;

			if (base_text.empty())
				return fail("Resource reference requires a base directory");

			auto base = orion::ResourceAddress::parse(base_text);
			if (!base.success)
				return fail(base.error.message);

			if (base.address.path().back() != '/' ||
				base_text.find_first_of("?#") != std::string::npos) {
				return fail("Resource context requires a directory address");
			}

			const std::string relative = project_relative ? rid.substr(1) : rid;

			return finish(base.address.resolveRelative(relative));
		}
    };
}
#endif // !RHEA_RESOURCECONTEXT_H
