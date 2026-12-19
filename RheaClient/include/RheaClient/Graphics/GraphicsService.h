/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GRAPHICS_SERVICE_H
#define RHEA_GRAPHICS_SERVICE_H

#include <memory>
#include <unordered_map>

#include <Rhea/Graphics/IGraphicsService.h>
#include <Rhea/Core/Scene.h>
#include <Rhea/Core/Shader.h>
#include "MeshGpuCache.h"
#include "TextureGpuCache.h"
#include "MaterialGpuCache.h"

namespace poseidon
{
	class Core;
	class RenderContext;
	class Viewport;
	class Texture;
}

namespace rhea
{
	class Unit;
	class Element;
	class Event;	
}

namespace rhea::client {
	class GraphicsManager;
	class GraphicsScene;

	class GraphicsService : public rhea::IGraphicsService
	{
		MECLASS(GraphicsService, rhea::IGraphicsService)
	public:
		GraphicsService(std::string name, std::string type_name);
		~GraphicsService();

		// set the platform service
		void setPlatform(rhea::Service* platform_service);

		// prepare a scene to display
		void onSceneActivate(rhea::Scene* scene);
		void onSceneDeactivate(rhea::Scene* scene);

		// show the targeted scene
		void showScene(rhea::Scene* scene);
		void hideScene(rhea::Scene* scene);

		// add item to render context
		void addItem(std::string render_context, rhea::Item* item);

		// get the View for a specific camera
		
		bool getViewSize(const std::string& wind_id, const std::string& vp_id, const std::string& layer_id, int& width, int& height) override;

		// set the camera in a certain layer
		bool setCamera(const std::string& wind_id, const std::string& vp_id, const std::string& layer_id, rhea::Camera* camera) override;
		bool resizeOffscreenView(const std::string& wind_id, const std::string& vp_id, int width, int height);
		poseidon::Texture* getViewTexture(const std::string& wind_id, const std::string& vp_id);

		// get the engine
		poseidon::Core* getEngine() { return m_core.get(); }

		// Service events

		void onInit();

		bool onFrameFinal(float delta) override;
		
		bool onInput(rhea::Event* ev, rhea::Unit* unit);
		bool onAddItem(rhea::Event* ev, rhea::Unit* unit);
		bool onRemoveItem(rhea::Event* ev, rhea::Unit* unit);
		bool onAddItemRecursive(rhea::Event* ev, rhea::Unit* unit);
		bool onRemoveItemRecursive(rhea::Event* ev, rhea::Unit* unit);
		
		// request fullscreen
		void ToggleFullscreen();

		// get the manager for a certain type
		GraphicsManager* getManager(simpleparser::Type* type);

		template<typename T>
		GraphicsManager* getManager() {
			auto it = m_managers.find(T::staticType());
			if (it == m_managers.end())
				return nullptr;
			else
				return it->second.get();
		}

		// create element for the unit
		bool addElement(rhea::Unit* unit);

		MeshGpuCache& meshCache() { return m_meshCache; }
		TextureGpuCache& textureCache() { return m_textureCache; }
		MaterialGpuCache& materialCache() { return m_materialCache; }

		poseidon::Texture* getWhiteFallbackTexture() { return m_white_fallback_texture.get(); }
		poseidon::Texture* getBrdfLut() const { return m_brdf_lut; }

		// register an item to the context
		void registerItemToContext(rhea::Item* item, poseidon::RenderContext* context);
		// Helper method for cleanup
		void unregisterItemFromContext(rhea::Item* item, poseidon::RenderContext* context);

		void dumpStats() const override;

		bool isBuiltInShader(rhea::Shader* shader) const override { return m_builtin_shaders.find(shader) != m_builtin_shaders.end(); }

	protected:
		std::unique_ptr<poseidon::Core> m_core;
		poseidon::Window* m_main_window;
		rhea::Service* m_platform;
		std::unordered_map<simpleparser::Type*, std::unique_ptr<GraphicsManager>> m_managers;

		poseidon::Viewport* getViewport(const std::string& wind_id, const std::string& vp_id);
		poseidon::Viewport* getSceneViewport(rhea::Scene* scene);
		poseidon::Viewport* getContextViewport(poseidon::RenderContext* context);
		void updateContextLighting(poseidon::Viewport* viewport, const std::string& context_name);
		void updateViewSize(poseidon::Viewport* viewport);

		template<typename T>
		void addManager(std::unique_ptr<GraphicsManager> mgr) {
			m_managers[T::staticType()] = std::move(mgr);
		}
		
		// the activated scenes
		std::vector<rhea::Scene* > m_scenes;

		// the current mouse pos
		int m_mx;
		int m_my;

		// fullscreen mode
		bool m_fullscreen;

		rhea::Unit* pick();

		MeshGpuCache m_meshCache; 
		TextureGpuCache m_textureCache;
		MaterialGpuCache m_materialCache;

		std::unordered_map<rhea::Shader*, bool> m_builtin_shaders;
	
		void registerItemToContextRecursive(rhea::Item* item, poseidon::RenderContext* context);		

		// Map context -> items for efficient lookup and cleanup
		std::unordered_map<poseidon::RenderContext*, std::vector<rhea::Item*>> m_context_items;

		std::unique_ptr<poseidon::Texture> m_white_fallback_texture;
		poseidon::Texture* m_brdf_lut = nullptr;
	};
}

#endif // !RHEA_GRAPHICS_SERVICE
