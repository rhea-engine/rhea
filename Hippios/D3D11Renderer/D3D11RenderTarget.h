/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef HIPPIOS_D3D11_RENDERTARGET_H
#define HIPPIOS_D3D11_RENDERTARGET_H

#include "D3D11Renderer.h"
#include <Hippios/RenderTarget.h>

#include <d3d11.h>

namespace hippios
{
	class D3D11RenderTarget : public RenderTarget
	{
	public:
		~D3D11RenderTarget();
			
		bool resize(int width, int height);

		bool create(Renderer* renderer, const RenderTargetDesc& desc) override;

		void Release() override;

		void setActive() override;
		void clearPass() override;
		void setViewport(ViewportDesc* desc) override;
		std::shared_ptr<Texture> getColorTexture() const override { return m_color_texture; }

	protected:
		D3D11Renderer* m_renderer = nullptr;	// reference to renderer
		ID3D11RenderTargetView* m_backbuffer = nullptr;    // the pointer to our back buffer
		std::unique_ptr<D3D11DepthBuffer> m_depth_buffer;
		std::shared_ptr<Texture> m_color_texture;
		RenderTargetDesc m_desc{};
		int m_width = 0;
		int m_height = 0;
		hippios::SwapChain* m_swap_chain = nullptr;
	};
}

#endif // !HIPPIOS_D3D11_RENDERTARGET_H
