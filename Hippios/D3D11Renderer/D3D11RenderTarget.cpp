/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "D3D11RenderTarget.h"

#include <d3d11.h>
#include "D3D11SwapChain.h"
#include "D3D11Renderer.h"
#include "D3D11Texture.h"
#include <utility>

namespace hippios
{
	D3D11RenderTarget::~D3D11RenderTarget()
	{
		Release();
	}

	bool D3D11RenderTarget::resize(int width, int height)
	{
		if (width <= 0 || height <= 0) return false;
		if (width == m_width && height == m_height && m_backbuffer) return true;
		auto desc = m_desc;
		desc.width = width;
		desc.height = height;
		D3D11RenderTarget replacement;
		if (!replacement.create(m_renderer, desc)) return false;
		std::swap(m_backbuffer, replacement.m_backbuffer);
		std::swap(m_depth_buffer, replacement.m_depth_buffer);
		std::swap(m_color_texture, replacement.m_color_texture);
		m_desc = desc;
		m_width = width;
		m_height = height;
		return true;
	}

	bool D3D11RenderTarget::create(Renderer* renderer, const RenderTargetDesc& desc)
	{
		if (!renderer || desc.width <= 0 || desc.height <= 0) return false;
		m_renderer = static_cast<D3D11Renderer*>(renderer);
		m_desc = desc;
		m_width = desc.width;
		m_height = desc.height;

		ID3D11Device* device = m_renderer->get_device();

		Release();

		if (desc.type == RenderTargetType::SwapChain)
		{
			// backbuffer from swap chain
			IDXGISwapChain* d3_swap_chain = static_cast<D3D11SwapChain*>(desc.swap_chain)->getNativeSwapChain();
			ID3D11Texture2D* pBackBuffer = nullptr;
			d3_swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
			if (!pBackBuffer)
				return false;

			const HRESULT hr = device->CreateRenderTargetView(pBackBuffer, NULL, &m_backbuffer);
			pBackBuffer->Release();
			if (FAILED(hr)) return false;
			m_swap_chain = desc.swap_chain;
		}
		else
		{
			TextureDesc texture_desc{};
			texture_desc.type = TextureDesc::TextureType::TEXTURE_2D;
			texture_desc.width = desc.width;
			texture_desc.height = desc.height;
			texture_desc.depth = texture_desc.array_size = 1;
			texture_desc.render_target = true;
			auto texture = std::make_shared<D3D11Texture>(texture_desc, renderer);
			if (!texture->getNativeTexture() || !texture->get()) return false;
			if (FAILED(device->CreateRenderTargetView(texture->getNativeTexture(), nullptr, &m_backbuffer)))
				return false;
			m_color_texture = std::move(texture);

			m_swap_chain = nullptr;
		}

		// depth buffer (optional)
		if (desc.depth_bits > 0) {
			m_depth_buffer = std::make_unique<D3D11DepthBuffer>(device, desc.depth_bits, desc.width, desc.height);
			if (!m_depth_buffer->get_view()) return false;
		}

		return true;
	}

	void D3D11RenderTarget::Release()
	{
		if (m_backbuffer) {
			m_backbuffer->Release();
			m_backbuffer = nullptr;
		}
		m_depth_buffer.reset();
		m_color_texture.reset();
	}

	void D3D11RenderTarget::setActive()
	{
		ID3D11DeviceContext* d3_device_context = static_cast<D3D11Renderer*>(m_renderer)->get_device_context();

		// set the render target as the back buffer
		d3_device_context->OMSetRenderTargets(1, &m_backbuffer, m_depth_buffer ? m_depth_buffer->get_view() : nullptr);
	}

	void D3D11RenderTarget::clearPass()
	{
		ID3D11DeviceContext* d3_device_context = static_cast<D3D11Renderer*>(m_renderer)->get_device_context();

		// clear the back buffer to a deep blue
		float color[4] = { 0.0f, 0.0f, 0.5f, m_color_texture ? 1.0f : 0.0f };
		d3_device_context->ClearRenderTargetView(m_backbuffer, color);

		//Refresh the Depth/Stencil view
		if (m_depth_buffer) d3_device_context->ClearDepthStencilView(m_depth_buffer->get_view(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
	}

	void D3D11RenderTarget::setViewport(ViewportDesc* desc)
	{
		ID3D11DeviceContext* d3_device_context = static_cast<D3D11Renderer*>(m_renderer)->get_device_context();

		// Set the viewport
		D3D11_VIEWPORT viewport;
		ZeroMemory(&viewport, sizeof(D3D11_VIEWPORT));

		viewport.TopLeftX = desc->x;
		viewport.TopLeftY = desc->y;
		viewport.Width = desc->w;
		viewport.Height = desc->h;
		viewport.MinDepth = desc->min_depth;
		viewport.MaxDepth = desc->max_depth;

		// set current viewport size to renderer for easy access
		m_renderer->setViewportSize(viewport.Width, viewport.Height);

		d3_device_context->RSSetViewports(1, &viewport);
	}
}