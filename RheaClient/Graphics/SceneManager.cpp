/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Poseidon/FrameRenderer.h>
#include <Poseidon/Material.h>
#include <Poseidon/Shader.h>
#include <Poseidon/RenderContext.h>
#include <Math/Matrix3x4.h>
#include <Math/Matrix4.h>

#include "SceneManager.h"
#include "ItemManager.h"
#include <RheaClient/Graphics/CameraManager.h>
#include <Rhea/Unit.h>
#include <Rhea/Core/Item.h>
#include <Rhea/Core/Item2D.h>
#include <RheaClient/Graphics/GraphicsService.h>
#include <Psio/Log.h>
#include <Rhea/Core/Lighting.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Resources/CubeMap.h>

namespace rhea::client {
	
	const std::vector<rhea::Item* >& SceneRenderState::getItems()
	{
		if (!m_items_valid) {
			m_items = m_scene->getItems();
			m_items_valid = true;
		}
		return m_items;
	}	

	bool GraphicsSceneManager::Ensure(poseidon::Core* core, rhea::Unit* unit)
	{
		rhea::Scene* scene = doCast<rhea::Scene>(unit);
		if (!scene) {
			LOG(LOG_ERROR) << "GraphicsSceneManager::Ensure: unit is not a scene ";
			return false;
		}

		m_core = core;		
		auto* state = scene->getComponent<SceneRenderState>();
		const bool first_initialization = state == nullptr;

		if (first_initialization) {
			// The state marks only the one-time event setup. Rendering resources
			// still have to be ensured whenever this scene becomes active again.
			scene->addComponentUnique<SceneRenderState>(scene);
		}

		// Re-run this for every activation. Individual managers reuse existing
		// resources and restore scene-dependent state such as the active camera.
		// Ensure() can add components and resources during initialization.
		// Collect the existing units first to avoid invalidating traversal.
		std::vector<rhea::Unit*> units;
		scene->traverse([&](std::string&, rhea::Component* c) {
			if (auto* u = doCast<rhea::Unit>(c); u && u != scene)
				units.push_back(u);
			return true;
			});
		for (auto* unit : units)
			m_service->addElement(unit);
		return true;
	}

	bool GraphicsSceneManager::updateLighting(poseidon::Core* core, rhea::Scene* scene, poseidon::RenderContext* render_context)
	{
		bool has_lighting = false;
		scene->children([&](std::string&, rhea::Component* component) {
			auto* lighting = doCast<rhea::Lighting>(component);
			if (!lighting)
				return true;

			has_lighting = true;
			render_context->setAmbient(lighting->getAmbient());

			const auto& environment_ref = lighting->getEnvironmentRef();
			if (!environment_ref.empty()) {
				auto* image = scene->getApplication()->getUnitTree()->resolve(environment_ref);
				if (auto* cube_map = doCast<rhea::CubeMap>(image)) {
					render_context->setEnvironmentMap(m_service->textureCache().getPoseidonTexture(core, cube_map, ColorSpace::Linear));
				}
			}

			return true;
			});
		return has_lighting;
	}
}
