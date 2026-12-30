/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef GL_RENDERTARGET_H
#define GL_RENDERTARGET_H

#include <Hippios/RenderTarget.h>
#include "GLDepthBuffer.h"
#include <memory>
#include "GLIncludes.h"
#include <Hippios/SwapChain.h>
#include <Hippios/Renderer.h>

namespace hippios
{
	class GLRenderTarget : public RenderTarget
	{
	public:
		GLRenderTarget();
		~GLRenderTarget();
		
		bool create(Renderer* renderer, const RenderTargetDesc& desc) override;
		bool resize(int width, int height) override;

		void Release() override;
		void setActive() override;
		void clearPass() override;
		void setViewport(ViewportDesc* desc) override;
		std::shared_ptr<Texture> getColorTexture() const override { return m_color_texture; }

	private:
		Renderer* m_renderer = nullptr;
		SwapChain* m_swap_chain = nullptr;
		GLuint m_framebuffer = 0;
		std::shared_ptr<Texture> m_color_texture;
		RenderTargetDesc m_desc{};
		std::unique_ptr<GLDepthBuffer> m_depth_buffer;
		int m_width = 0;
		int m_height = 0;
		bool m_is_default = true;
	};
}
#endif // !GL_RENDERTARGET_H
