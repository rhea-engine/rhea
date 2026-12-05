/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "ObjTriangleLoader.h"

#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Psio/Log.h>
#include <Rhea/Core/Item.h>
#include <Rhea/Components/MeshComponent.h>
#include <Rhea/Core/Mesh.h>
#include <Rhea/ObjFile/ObjDocument.h>
#include <Rhea/Components/ColliderComponent.h>
#include <Rhea/Components/PhysicsDataComponent.h>

bool ExtractTrianglesFromScene(rhea::Application* app, rhea::Item* item, TriangleSoup& out)
{
    out.positions.clear();
    out.indices.clear();

    if (!app || !item) {
        LOG(LOG_ERROR) << "ExtractTrianglesFromScene: null app/item";
        return false;
    }

    // get mesh ref
    rhea::Mesh* meshUnit = nullptr;

	// 0) get from collider component (if present)
	auto* physdata = item->getComponent<rhea::PhysicsDataComponent>();
	auto* collider = physdata ? physdata->getComponent<rhea::ColliderComponent>() : nullptr;
	if (collider && collider->shape->getShapeType()=="Mesh") {
		auto* mesh_shape = static_cast<rhea::MeshColliderShape*>(collider->shape);
		meshUnit = app->getUnitTree()->resolve(mesh_shape->meshRef);
		if (!mesh_shape->meshRef.empty() && !meshUnit) {
			LOG(LOG_ERROR) << "ExtractTrianglesFromScene: mesh unit not found: " << mesh_shape->meshRef.id();
			return false;
		}
	}

    if (!meshUnit) {
        // 1) Get mesh reference from MeshComponent (preferred)
        auto* mc = item->getComponent<rhea::MeshComponent>();
        if (!mc) {
            LOG(LOG_ERROR) << "ExtractTrianglesFromScene: item has no MeshComponent";
            return false;
        }

        if (mc->meshRef().empty()) {
            LOG(LOG_ERROR) << "ExtractTrianglesFromScene: item has no mesh ref (MeshComponent.meshRef is empty)";
            return false;
        }

        // 2) Resolve mesh unit
        meshUnit = app->getUnitTree()->resolve(mc->meshRef());
        if (!meshUnit) {
            LOG(LOG_ERROR) << "ExtractTrianglesFromScene: mesh unit not found: " << mc->meshRef().id();
            return false;
        }
    }

	// 3) Resolve geometry reference from mesh unit
    auto* geometry = app->getUnitTree()->resolve(meshUnit->geometryRef());
    auto* obj_document = doCast<rhea::ObjDocument>(geometry);
    if (!obj_document) {
        LOG(LOG_ERROR) << "ObjTriangleLoader: geometry is not an OBJ document: " << meshUnit->geometryRef().id();
        return false;
    }

	// 4) Resolve triangles from ObjDocument
    const bool change_handedness = meshUnit->getValue("obj_change_handedness", false).toBool();
    return obj_document->extractTriangles(out.positions, out.indices, change_handedness);
}
