/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <algorithm>

#include "Poseidon/Viewport.h"
#include "Poseidon/Mesh.h"
#include "Poseidon/RenderContext.h"
#include "Poseidon/Window.h"
#include "Poseidon/Texture.h"

namespace poseidon
{	
	Viewport::Viewport(std::string name) :
		m_name(name),
		m_x(0),
		m_y(0),
		m_width(0),
		m_height(0)
	{
		// default context
		std::string ctx_name = "default";
		createRenderContext(ctx_name);
	}

	Viewport::~Viewport() = default;
	
	RenderContext* Viewport::getRenderContext(const std::string& name)
	{
		for (auto& rc : m_render_contexts) {
			if (rc->isName(name))
				return rc.get();
		}
		return nullptr;
	}

	RenderContext* Viewport::createRenderContext(const std::string& name)
	{
		m_render_contexts.push_back(std::make_unique<RenderContext>(name));
		m_render_contexts.back()->setSize((float)m_width, (float)m_height);
		return m_render_contexts.back().get();
	}	

	void Viewport::setRect(int x, int y, int width, int height)
	{
		if (isOffscreen()) {
			resizeOffscreen(width, height);
			return;
		}
		m_x = x;
		m_y = y;
		onResize(width, height);
	}

	bool Viewport::enableOffscreen(int width, int height)
	{
		if (isOffscreen()) return resizeOffscreen(width, height);
		if (!m_window || width <= 0 || height <= 0) return false;
		hippios::RenderTargetDesc desc{};
		desc.type = hippios::RenderTargetType::Texture;
		desc.width = width;
		desc.height = height;
		auto target = m_window->getRenderer()->createRenderTarget(desc);
		if (!target || !target->getColorTexture()) return false;
		m_color_texture = std::make_unique<Texture>();
		m_color_texture->setRenderTargetTexture(target->getColorTexture());
		m_target = std::move(target);
		m_x = m_y = 0;
		onResize(width, height);
		return true;
	}

	bool Viewport::resizeOffscreen(int width, int height)
	{
		if (!m_target || width <= 0 || height <= 0) return false;
		if (width == m_width && height == m_height) return true;
		if (!m_target->resize(width, height)) return false;
		m_color_texture->setRenderTargetTexture(m_target->getColorTexture());
		onResize(width, height);
		return true;
	}

	bool Viewport::isColorTextureYFlipped() const
	{
		return isOffscreen() && m_window &&
			m_window->getRenderer()->getRendererBackend() == hippios::RendererBackend::OpenGL;
	}

	void Viewport::onResize(int width, int height)
	{
		if (m_width == width && m_height == height)
			return;

		m_width = width;
		m_height = height;		

		// Update RenderContexts
		for (auto& context : m_render_contexts) {
			context->setSize((float)width, (float)height);
		}

		// TODO: Trigger callback/event to GraphicsService ?
	}
}
