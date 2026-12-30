/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_ITEM2D_H
#define RHEA_ITEM2D_H

#include <Rhea/Core/Material.h>
#include <Rhea/Core/Transform.h>
#include <Rhea/Core/Item.h>
#include <Math/Vector2.h>
#include <cstdint>

using math::Vector2;

namespace rhea
{
	class Item2D : public Item
	{
		RECLASS(Item2D, Item, "//rhea/item2d");
		REPROPERTY(math::Vector2, "position", Label("Position"), Edit, Read);
		REPROPERTY(math::Vector2, "size", Label("Size"), Edit, Read);
		REPROPERTY(math::Vector2, "tiling", Label("Tiling"), Edit, Read);
		REPROPERTY(math::Vector2, "scaling", Label("Scaling"), Edit, Read);
		REPROPERTY(math::Color, "background_color", Label("Background Color"), Edit, Read);		
	public:
		Item2D(std::string name, std::string type_name) :
			m_size(0.0f, 0.0f),
			m_position(0.0f, 0.0f),
			m_bg_image(nullptr),
			m_material_dirty(true),
			m_tiling(math::Vector2(1.0f, 1.0f)),
			m_scaling(math::Vector2(1.0f, 1.0f)),
			m_viewport_width(0),
			m_viewport_height(0),
			m_render_dirty(true),			
			m_needs_update(false),
			Item(name, type_name)
		{}

		// setup from strings
		void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);

		// ready event handler
		void ready();

		void onParented() override;

		virtual void syncRender();
		void syncRenderTree();

		// Layout-only items can acquire a renderable through their background.
		bool isRenderable() const override
		{
			return Item::isRenderable() || m_bg_color.a > 0.0f || m_bg_image != nullptr;
		}

		virtual void invalidateRender() { m_render_dirty = true; }		

		virtual void computeMesh();

		void move(float _x, float _y) { m_position.x = _x; m_position.y = _y; }
		void resize(float _w, float _h) { m_size.x = _w; m_size.y = _h; }

		void setBackgroundColor(int r, int g, int b, float opacity = 1.0f);
		void setBackgroundImage(ImageResource* tex);
		void setBackgroundImage(Ref<ImageResource> tex_ref);

		// get dimensions
		float X() { return m_position.x; }
		float Y() { return m_position.y; }
		float W() { return m_size.x; }
		float H() { return m_size.y; }

		// viewport size event
		virtual bool onViewportSize(Event* ev, Unit* unit);
		void setViewportSize(int width, int height);

		// get viewport size
		int getViewportWidth() { return m_viewport_width; }
		int getViewportHeight() { return m_viewport_height; }

		static void initializeType(simpleparser::Type* type);

	protected:
		// dimensions in screen space
		
		// current position in pixel
		Vector2 m_position;
		// current width in pixel
		Vector2 m_size;
		//  tiling
		Vector2 m_tiling;
		// scaling
		Vector2 m_scaling;

		// background-color
		math::Color m_bg_color = math::Color(0.0f,0.0f,0.0f,0.0f);

		// background image
		ImageResource* m_bg_image;
		std::uint64_t m_bg_image_revision = 0;
		// Normalized UV rectangle. Defaults to the full image; specialized
		// surfaces can inset the UVs to avoid repeat-sampler edge blending.
		Vector2 m_bg_uv_min{0.0f, 0.0f};
		Vector2 m_bg_uv_max{1.0f, 1.0f};
		Ref<ImageResource> m_bg_image_ref;
		Ref<Shader> m_shader_resource;

		bool m_material_dirty;
		// update (or create) the material if material is dirty
		void UpdateMaterial();
		std::unique_ptr<Material> m_material;

		// flag if dirty and needs update
		bool m_render_dirty;
		bool m_needs_update;

		int m_viewport_width;
		int m_viewport_height;
	};
}

#endif // !RHEA_ITEM2D_H
