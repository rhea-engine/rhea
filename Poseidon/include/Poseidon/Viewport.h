/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef POSEIDON_VIEWPORT_H
#define POSEIDON_VIEWPORT_H

#include <memory>
#include <vector>
#include <string>
#include <Hippios/RenderTarget.h>

namespace poseidon
{
	class Window;
	class RenderContext;
	class Texture;

	/// <summary>
	/// Viewport is one render target, where the rendering occurs (backbuffers etc.)
	/// Not to confuse with a renderer viewport which is simply a rectangle of the the render target
	/// The Viewport has a list of render contexts.
	/// </summary>
	class Viewport
	{
	public: 		
		Viewport() :
			Viewport(std::string("root"))
		{}
		Viewport(std::string name);
		~Viewport();

		// render contexts
		RenderContext* getRenderContext(const std::string& name);
		RenderContext* createRenderContext(const std::string& name);
		std::vector<std::unique_ptr<RenderContext>>& getRenderContextList() { return m_render_contexts; }
		const std::vector<std::unique_ptr<RenderContext>>& getRenderContextList() const { return m_render_contexts; }

		void setWindow(Window* window) { m_window = window; }
		Window* getWindow() const { return m_window; }

		// name handling
		void setName(const std::string& name) { m_name = name; }
		const std::string& getName() const { return m_name; }
		bool isName(const std::string& name) const { return m_name == name; }

		// resize the viewport
		virtual void onResize(int width, int height);		

		void setRect(int x, int y, int width, int height);
		// Offscreen views render before the window's on-screen views.
		bool enableOffscreen(int width, int height);
		bool resizeOffscreen(int width, int height);
		bool isOffscreen() const { return m_target != nullptr; }
		hippios::RenderTarget* getRenderTarget() const { return m_target.get(); }
		// Stable wrapper across resizes; valid for the viewport's lifetime.
		Texture* getColorTexture() const { return m_color_texture.get(); }
		bool isColorTextureYFlipped() const;
		void setEnabled(bool enabled) { m_enabled = enabled; }
		bool isEnabled() const { return m_enabled; }

		// get position of viewport
		int getX() { return m_x; }
		int getY() { return m_y; }

		// get width of viewport
		int getWidth() { return m_width; }
		// get height of viewport
		int getHeight() { return m_height; }

		
	protected:
		std::string m_name;
		Window* m_window = nullptr; // the window this viewport is associated with
		std::unique_ptr<hippios::RenderTarget> m_target;
		std::unique_ptr<Texture> m_color_texture;
		bool m_enabled = true;

		int m_x;
		int m_y;
		int m_width;
		int m_height;

		std::vector<std::unique_ptr<RenderContext>> m_render_contexts;		
	};

}

#endif // !POSEIDON_VIEWPORT_H
