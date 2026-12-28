#include <Rhea/ObjFile/ObjFileLoader.h>
#include <Rhea/ObjFile/ObjDocument.h>
#include <Orion/ResourceStream.h>
#include <Psio/Fs/Fs.h>
#include <Psio/Net/IOBuffer.h>
#include <sstream>
#include <algorithm>
#include <tiny_obj_loader/tiny_obj_loader.h>
#include <map>

namespace rhea
{
	void ObjFileLoader::load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler handler)
	{
		if (!req || !req->getStream()) {
			if (handler)
				handler(Error(Error::Code::NOT_FOUND, "Resource stream not found", res_id), nullptr);
			return;
		}

		auto* stream = req->getStream();
		auto buffer = std::make_shared<psio::IOBuffer>(stream->getLength() ? stream->getLength() : 64 * 1024);
		stream->SetMode(psio::Fs::READ | psio::Fs::BINARY);
		stream->onEnd([handler, app, name, context, buffer](size_t) {

			std::string obj_text(reinterpret_cast<const char*>(buffer->reader()), buffer->Remaining());

			auto* document = new ObjDocument(name);
			document->setup(app, {}, {});
			document->setSourceText(obj_text);
			document->setResourceContext(context);

			if (handler)
				handler(Error(), document);
			});
		stream->onError([res_id, handler, buffer](int stream_error) {
			Error error = Error(Error::Code::RESOURCE_ERROR, "Could not read OBJ resource", res_id);
			error.addContext("stream_error", std::to_string(stream_error));
			if (handler)
				handler(error, nullptr);
			});
		stream->ReadAsync(buffer.get());

	}

	ResourceDependencies ObjFileLoader::inspectObjDependencies(std::istream& input)
	{
		ResourceDependencies result;
		if (!input) {
			result.error.addError(Error(Error::Code::INVALID_DATA, "Invalid OBJ input stream"));
			return result;
		}
		std::string line;

		while (std::getline(input, line)) {
			std::istringstream fields(line);
			std::string keyword;
			fields >> keyword;

			if (keyword != "mtllib")
				continue;

			std::string filename;

			while (fields >> filename) {
				if (filename.front() == '#')
					break;

				auto& references = result.dependency_references;

				if (std::find(references.begin(), references.end(), filename) == references.end()) {
					references.push_back(filename);
				}
			}
		}

		if (input.bad() || (input.fail() && !input.eof())) {
			result.error.addError(Error(Error::Code::INVALID_DATA, "Could not inspect OBJ dependencies"));
		}

		return result;
	}

	ResourceDependencies ObjFileLoader::inspectMtlDependencies(std::istream& input)
	{
		ResourceDependencies result;
		if (!input) {
			result.error.addError(Error(Error::Code::INVALID_DATA, "Invalid MTL input stream"));
			return result;
		}

		std::map<std::string, int> material_map;
		std::vector<tinyobj::material_t> materials;

		std::string warning;
		std::string error;

		try {
			tinyobj::LoadMtl(
				&material_map,
				&materials,
				&input,
				&warning,
				&error
			);
		}
		catch (const std::exception& e) {
			result.error.addError(Error(Error::Code::INVALID_DATA, std::string("Could not inspect MTL dependencies: ") + e.what()));
			return result;
		}

		if (!error.empty() || input.bad() || (input.fail() && !input.eof())) {
			result.error.addError(Error(Error::Code::INVALID_DATA, error.empty() ? "Could not inspect MTL dependencies" : error));
			return result;
		}

		auto addReference = [&](const std::string& reference) {
			if (reference.empty())
				return;

			auto& references = result.dependency_references;
			if (std::find(references.begin(), references.end(), reference) == references.end()) {
				references.push_back(reference);
			}
			};

		for (const auto& material : materials) {
			addReference(material.ambient_texname);
			addReference(material.diffuse_texname);
			addReference(material.specular_texname);
			addReference(material.specular_highlight_texname);
			addReference(material.bump_texname);
			addReference(material.displacement_texname);
			addReference(material.alpha_texname);
			addReference(material.reflection_texname);

			// PBR extensions
			addReference(material.roughness_texname);
			addReference(material.metallic_texname);
			addReference(material.sheen_texname);
			addReference(material.emissive_texname);
			addReference(material.normal_texname);
		}

		return result;
	}
}
