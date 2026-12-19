/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "GLRenderTarget.h"
#include "GLRenderer.h"
#include "GLTexture.h"
#include <utility>
#include <cstdio>

namespace hippios
{
	GLRenderTarget::GLRenderTarget() :
		m_framebuffer(0),
		m_is_default(true)
	{
	}

	GLRenderTarget::~GLRenderTarget()
	{
		Release();
	}

	bool GLRenderTarget::create(Renderer* renderer, const RenderTargetDesc& desc)
	{
		if (!renderer || desc.width <= 0 || desc.height <= 0) return false;
		m_renderer = renderer;
		m_desc = desc;
		m_width = desc.width;
		m_height = desc.height;

		Release();

		if (desc.type == RenderTargetType::SwapChain)
		{
			// Default framebuffer (0) — backbuffer from the swap chain.
			// Depth/stencil is provided by the WGL pixel format, no renderbuffer needed.
			m_framebuffer = 0;
			m_is_default = true;
			m_swap_chain = desc.swap_chain;
		}
		else
		{
			// Offscreen FBO with color texture attachment
			m_is_default = false;
			m_swap_chain = nullptr;

			GLint previous_draw = 0, previous_read = 0;
			glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw);
			glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read);
			glGenFramebuffers(1, &m_framebuffer);
			glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

			TextureDesc texture_desc{};
			texture_desc.type = TextureDesc::TextureType::TEXTURE_2D;
			texture_desc.width = desc.width;
			texture_desc.height = desc.height;
			texture_desc.depth = texture_desc.array_size = 1;
			texture_desc.render_target = true;
			auto texture = std::make_shared<GLTexture>(texture_desc);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture->get(), 0);
			m_color_texture = std::move(texture);

			// Create depth renderbuffer only for offscreen FBOs
			if (desc.depth_bits > 0)
			{
				m_depth_buffer = std::make_unique<GLDepthBuffer>(desc.depth_bits, desc.width, desc.height);
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
					GL_RENDERBUFFER, m_depth_buffer->getRenderbuffer());
			}

			GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
			glDrawBuffers(1, &drawBuffer);

			GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
			if (status != GL_FRAMEBUFFER_COMPLETE) {
				printf("GLRenderTarget: Framebuffer incomplete: 0x%X\n", status);
				glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previous_draw);
				glBindFramebuffer(GL_READ_FRAMEBUFFER, previous_read);
				return false;
			}

			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, previous_draw);
				glBindFramebuffer(GL_READ_FRAMEBUFFER, previous_read);
		}

		return true;
	}

	bool GLRenderTarget::resize(int width, int height)
	{
		if (width <= 0 || height <= 0) return false;
		if (m_width == width && m_height == height) return true;
		if (!m_is_default) {
			auto desc = m_desc;
			desc.width = width;
			desc.height = height;
			GLRenderTarget replacement;
			if (!replacement.create(m_renderer, desc)) return false;
			std::swap(m_framebuffer, replacement.m_framebuffer);
			std::swap(m_color_texture, replacement.m_color_texture);
			std::swap(m_depth_buffer, replacement.m_depth_buffer);
			m_desc = desc;
		}
		m_width = width;
		m_height = height;
		return true;
	}

	void GLRenderTarget::Release()
	{
		if (!m_is_default && m_framebuffer) {
			glDeleteFramebuffers(1, &m_framebuffer);
			m_framebuffer = 0;
		}
		m_color_texture.reset();
		m_depth_buffer.reset();
	}

	void GLRenderTarget::setActive()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
		static_cast<GLRenderer*>(m_renderer)->setRenderTargetHeight(m_height);
	}

	void GLRenderTarget::clearPass()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

		// Clear the entire target independently of the previous GUI draw state.
		const GLboolean scissor_enabled = glIsEnabled(GL_SCISSOR_TEST);
		GLboolean depth_mask;
		GLboolean color_mask[4];
		GLint stencil_front_mask;
		GLint stencil_back_mask;
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
		glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);
		glGetIntegerv(GL_STENCIL_WRITEMASK, &stencil_front_mask);
		glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &stencil_back_mask);
		glDisable(GL_SCISSOR_TEST);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glStencilMask(~GLuint(0));

		// Ensure depth writes are enabled — glClear respects glDepthMask.
		// Without this, if the previous frame's last PSO had depth writes
		// disabled (e.g. skybox with DEPTH_WRITE_ZERO), the depth buffer
		// will NOT be cleared, causing stale depth values and z-fighting.
		glDepthMask(GL_TRUE);

		glClearColor(0.0f, 0.0f, 0.5f, m_is_default ? 0.0f : 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		// Preserve state expected by the pipeline-state cache.
		glDepthMask(depth_mask);
		glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
		glStencilMaskSeparate(GL_FRONT, static_cast<GLuint>(stencil_front_mask));
		glStencilMaskSeparate(GL_BACK, static_cast<GLuint>(stencil_back_mask));
		if (scissor_enabled)
		    glEnable(GL_SCISSOR_TEST);
	}

	void GLRenderTarget::setViewport(ViewportDesc* desc)
	{
		glViewport(
			static_cast<GLint>(desc->x),
			static_cast<GLint>(desc->y),
			static_cast<GLsizei>(desc->w),
			static_cast<GLsizei>(desc->h));
		glDepthRange(desc->min_depth, desc->max_depth);
	}
}