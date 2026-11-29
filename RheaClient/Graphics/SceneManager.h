/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef GRAPHICS_SCENE_H
#define GRAPHICS_SCENE_H

#include <Poseidon/Core.h>

#include <Rhea/Component.h>
#include <Rhea/Core/Scene.h>

#include <RheaClient/Graphics/GraphicsManager.h>

namespace rhea {
	class Unit;
	class Item;
}

namespace rhea::client {

	class SceneRenderState : public rhea::Component {
		RECLASS(SceneRenderState, rhea::Component, "//meworla/scenerenderstate")
	public:
		SceneRenderState(std::string name, std::string type_name) :
			m_scene(nullptr),
			m_items_valid(false),
			rhea::Component(name, type_name)
		{
		}
		SceneRenderState(rhea::Scene* scene) : 
			m_scene(scene),
			m_items_valid(false),
			rhea::Component("scene_render_state", "//meworla/scenerenderstate")
		{}

		void invalidate() { m_items_valid = false; }		

		const std::vector<rhea::Item* >& getItems(); // cached

	private:
		rhea::Scene* m_scene;
		bool m_items_valid;
		std::vector<rhea::Item* > m_items;
	};

	class GraphicsSceneManager : public GraphicsManager
	{
	public:
		GraphicsSceneManager(GraphicsService* service) :
			GraphicsManager(service),
			m_core(nullptr)
		{}

		bool Ensure(poseidon::Core* core, rhea::Unit* unit);
		bool updateLighting(poseidon::Core* core, rhea::Scene* scene, poseidon::RenderContext* render_context);

		void onFrame(float delta) override {}
	
	protected:
		poseidon::Core* m_core;
	};
}

#endif // !GRAPHICS_SCENE_H
