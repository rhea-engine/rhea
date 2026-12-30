/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "Rhea/ObjFile/ObjFabric.h"
#include "Rhea/Application.h"
#include <Rhea/ObjFile/ObjDocument.h>
#include <Rhea/Resources/TextLoader.h>
#include <Rhea/ObjFile/ObjGeometry.h>
#include <Rhea/ObjFile/ObjFileLoader.h>
#include <Rhea/Resources/ResourceService.h>

namespace rhea
{
	void ObjFabric::Register(Application* app)
	{
		// register wavefront types
		auto* resource_loader = app->getService<ResourceService>()->getResourceLoader();
		resource_loader->registerLoader<ObjFileLoader>("model/obj", "//meworla/objdocument", ObjFileLoader::inspectObjDependencies);
		resource_loader->registerLoader<TextLoader>("model/mtl", "//rhea/text", ObjFileLoader::inspectMtlDependencies);
		simpleparser::Type::registerType<ObjGeometry>("//meworla/objgeometry");
		ObjDocument::_register_ObjDocument();
	}
}