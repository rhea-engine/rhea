/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#define NOMINMAX
#include "Poseidon/FrameRenderer.h"
#include "Poseidon/Viewport.h"
#include "Poseidon/Renderable.h"
#include "Poseidon/RenderQueue.h"
#include "Poseidon/RenderContext.h"
#include "Poseidon/Texture.h"
#include "Poseidon/Material.h"
#include "Poseidon/Shader.h"
#include "Poseidon/Mesh.h"
#include "Poseidon/Window.h"
#include "Poseidon/RenderWorld.h"
#include "Poseidon/Light.h"

#include <Hippios/Renderer.h>
#include <Hippios/GraphicsBuffer.h>

#include <Psio/Log.h>
#include <algorithm>
#include <vector>

namespace poseidon
{
	struct BoneBuffer {
		math::Matrix4 boneMatrices[100];
	};

	FrameRenderer::FrameRenderer() :
		m_renderer(nullptr),
		m_current_material(nullptr)
	{
		m_rend_queue = new RenderQueue();
	}

	FrameRenderer::~FrameRenderer()
	{
		// unique_ptrs handle cleanup of graphics buffers automatically
	}

	void FrameRenderer::setRenderer(hippios::Renderer* renderer)
	{
		m_renderer = renderer;

		//initialize graphic buffers
		m_frame_buffer = m_renderer->createGraphicsBuffer(sizeof(cbPerFrame));
		m_renderer->bindGPUBuffer(m_frame_buffer.get(), 0, hippios::ShaderStage::Vertex);
		m_object_buffer = m_renderer->createGraphicsBuffer(sizeof(cbPerObject));
		//m_renderer->bindGPUBuffer(m_object_buffer.get(), 1, hippios::ShaderStage::Vertex);
		m_light_buffer = m_renderer->createGraphicsBuffer(sizeof(cbLight));
		m_renderer->bindGPUBuffer(m_light_buffer.get(), 2, hippios::ShaderStage::Fragment);		
		m_bone_buffer = m_renderer->createGraphicsBuffer(sizeof(BoneBuffer));
	}

	bool FrameRenderer::update()
	{
		return false;
	}

	bool FrameRenderer::render(RenderWorld* world)
	{
		for (Window* window : m_windows) {
			if (!window)
				continue;
			if (!renderWindow(window, world))
				return false;
		}
		return true;
	}

	bool FrameRenderer::renderWindow(Window* window, RenderWorld* world)
	{
		if (!window)
			return false;

		m_renderer->setActiveSwapChain(window->getSwapChain());

		hippios::RenderTarget* target = window->getRenderTarget();
		if (!target)
			return false;

		// Producers must finish before on-screen materials sample their output.
		for (const auto& vp : window->getViewports()) {
			if (!vp || !vp->isOffscreen() || !vp->isEnabled()) continue;
			// A color attachment may still be bound for sampling from last frame.
			for (int slot = 0; slot < 16; ++slot) m_renderer->setTexture(nullptr, slot);
			auto* offscreen = vp->getRenderTarget();
			offscreen->setActive();
			offscreen->clearPass();
			if (!renderViewport(vp.get(), offscreen, world)) return false;
		}

		// set render target as active
		target->setActive();
		// clear with background color
		target->clearPass();

		// iterate over all viewports and execute the phases per viewport
		for (const auto& vp_ptr : window->getViewports()) {
			Viewport* viewport = vp_ptr.get();
			if (!viewport || viewport->isOffscreen() || !viewport->isEnabled())
				continue;
			if (!renderViewport(viewport, target, world))
				return false;
		}
		return true;
	}

	bool FrameRenderer::renderViewport(Viewport* viewport, hippios::RenderTarget* target, RenderWorld* world)
	{
		if (!viewport)
			return false;

		hippios::ViewportDesc rect;
		rect.x = (float)viewport->getX();
		rect.y = (float)viewport->getY();
		rect.w = (float)viewport->getWidth();
		rect.h = (float)viewport->getHeight();
		rect.min_depth = 0.0f;
		rect.max_depth = 1.0f;
		target->setViewport(&rect);

		// iterate over render contexts of this viewport
		for (const auto& rc_it : viewport->getRenderContextList()) {
			RenderContext* context = rc_it.get();
			if (!context)
				continue;
			if (!renderContext(context, target, world))
				return false;
		}
		return true;
	}

	bool FrameRenderer::renderContext(RenderContext* context, hippios::RenderTarget* target, RenderWorld* world)
	{
		// renderViewport has already set the target rectangle. Context sizes
		// describe projection dimensions, not a second window-relative origin.
		m_renderer->setScissor(0, 0, 0, 0);
		m_clip_enabled = false;
		m_scissor_rect = {};

		// cull pass	
		m_rend_queue->clear();
		context->cullObjects(m_rend_queue, world);

		// render pass
		const auto output_texture = target->getColorTexture();
		auto bindTexture = [&](Texture* texture, int slot) {
			auto* source = texture ? texture->get_texture() : nullptr;
			// Sampling the active color attachment is undefined (GL) or
			// automatically rejected (D3D11).
			m_renderer->setTexture(source == output_texture.get() ? nullptr : source, slot);
		};
		
		// resolve camera from context
		Camera* camera = nullptr;
		if (context->getCameraHandle() != InvalidCamera)
			camera = world->resolveCamera(context->getCameraHandle());

		if (!camera)
			return true; // not an error, just nothing to render for this context
		const auto front_face = camera->usesReversedWinding()
			? hippios::WindingOrder::COUNTER_CLOCKWISE
			: hippios::WindingOrder::CLOCKWISE;

		m_current_material = nullptr;

		// fill per frame buffer
		per_frame_buf = {};
		math::Matrix4 frameSrc[3];
		frameSrc[0] = camera->getViewMatrix();
		frameSrc[1] = camera->getProjectionMatrixRS();
		frameSrc[2] = frameSrc[1] * frameSrc[0];

		math::Matrix4 frameDst[3];
		m_renderer->prepareMatricesForShader(frameDst, frameSrc, 3);

		per_frame_buf.v = frameDst[0];
		per_frame_buf.p = frameDst[1];
		per_frame_buf.vp = frameDst[2];

		per_frame_buf.cameraPos = camera->getPosition();

		per_frame_buf.frameTime = math::Vector4(
			m_elapsed_time,
			m_delta_time,
			0.0f,
			0.0f
		);

		m_frame_buffer->update((void*)&per_frame_buf);
		m_renderer->bindGPUBuffer(m_frame_buffer.get(), 0, hippios::ShaderStage::Vertex);
		m_renderer->bindGPUBuffer(m_frame_buffer.get(), 0, hippios::ShaderStage::Fragment);

		// fill lights buffer
		light_buf = {};
		light_buf.ambient = context->getAmbient();
		
		int idx = 0;
		for (poseidon::LightHandle handle : context->getLights())
		{
			if (idx >= MAX_LIGHTS)
				break;

			poseidon::Light* light = world->resolveLight(handle);
			if (!light)
				continue;

			if (!light->isVisible())
				continue;

			auto& dst = light_buf.lights[idx];
			dst.specular = light->getSpecular();
			dst.diffuse = light->getDiffuse();
			dst.lightColor = light->getColor();

			switch (light->getType())
			{
			case poseidon::Light::LightType::Directional:
				dst.Type = 0.0f;
				dst.direction = light->getDirection();
				break;

			case poseidon::Light::LightType::Point:
			{
				dst.Type = 1.0f;

				math::Vector3 pos = light->getPosition();
				dst.position = math::Quaternion(pos.x, pos.y, pos.z, 1.0f);

				math::Vector3 attenuation = light->getAttenuation();
				dst.ConstantAttenuation = attenuation.x;
				dst.LinearAttenuation = attenuation.y;
				dst.QuadraticAttenuation = attenuation.z;
				break;
			}

			case poseidon::Light::LightType::Spot:
			{
				dst.Type = 2.0f;

				math::Vector3 pos = light->getPosition();
				dst.position = math::Quaternion(pos.x, pos.y, pos.z, 1.0f);
				dst.direction = light->getDirection();

				math::Vector3 attenuation = light->getAttenuation();
				dst.ConstantAttenuation = attenuation.x;
				dst.LinearAttenuation = attenuation.y;	
				dst.QuadraticAttenuation = attenuation.z;
				dst.ConeAngle = light->getConeAngle();
				break;
			}
			}

			++idx;
		}

		light_buf.num_lights = (float)idx;
		m_light_buffer->update((void*)&light_buf);
		m_renderer->bindGPUBuffer(m_light_buffer.get(), 2, hippios::ShaderStage::Fragment);

		struct SubmeshDraw {
			Renderable* renderable;
			size_t submesh_index;
			Material* material;
			RenderPhase phase;
			float depth;
		};

		std::vector<SubmeshDraw> draws;
		const float depth_sign = camera->usesReversedWinding() ? -1.0f : 1.0f;
		for (auto handle = m_rend_queue->first(); handle != InvalidRenderable; handle = m_rend_queue->next()) {
			auto* renderable = world->resolveRenderable(handle);
			if (!renderable || !renderable->visible || !renderable->mesh)
				continue;
			// Zero-sized scissor are  interpreted as disabled.
			// Skip fully clipped renderables (including sub-pixel extents).
			if (renderable->scissorEnabled && (renderable->scissorRect.width < 1.0f || renderable->scissorRect.height < 1.0f))
				continue;

			const float depth = depth_sign * (frameSrc[0] * renderable->worldTransform.getTranslation()).z;
			for (size_t i = 0; i < renderable->mesh->getMeshCount(); ++i) {
				auto* submesh = renderable->mesh->getSubMesh(i);
				if (!submesh)
					continue;

				auto* material = renderable->overrideMaterial ? renderable->overrideMaterial : submesh->material;
				if (!material)
					continue;

				auto phase = renderable->renderPhase;
				if (phase == RenderPhase::Opaque && material->getBlendMode() == BlendType::Blend)
					phase = RenderPhase::Transparent;

				draws.push_back({renderable, i, material, phase, depth});
			}
		}

		std::stable_sort(draws.begin(), draws.end(), [](const SubmeshDraw& a, const SubmeshDraw& b) {
			if (a.phase != b.phase)
				return a.phase < b.phase;
			return a.phase == RenderPhase::Transparent && a.depth > b.depth;
		});

		Renderable* current_renderable = nullptr;
		for (const auto& draw : draws) {
			auto* renderable = draw.renderable;
			auto* mesh = renderable->mesh;
			auto* mat = draw.material;
			const auto i = draw.submesh_index;

			if (renderable != current_renderable) {
				current_renderable = renderable;
				// fill per object buffer 

				// transform preparation for shader (e.g. convert to column-major if needed)
				math::Matrix4 objectSrc[2];

				objectSrc[0] = renderable->worldTransform;
				objectSrc[1] = renderable->inverseTranspose;

				math::Matrix4 objectDst[2];
				m_renderer->prepareMatricesForShader(objectDst, objectSrc, 2);

				per_obj_buf.world_matrix = objectDst[0];
				// used for lighting							
				per_obj_buf.inverse = objectDst[1];

				m_object_buffer->update((void*)&per_obj_buf);
				m_renderer->bindGPUBuffer(m_object_buffer.get(), 1, hippios::ShaderStage::Vertex);

				if (renderable->skinned) {

					// Fill the bone buffer
					BoneBuffer boneBuffer{};
					for (auto& matrix : boneBuffer.boneMatrices)
						matrix = math::Matrix4::IDENTITY;

					if (renderable->skeleton_pose != InvalidSkeletonPoseHandle)
					{
						auto* pose = world->getSkeletonPose(renderable->skeleton_pose);

						if (pose)
						{
							for (int i = 0; i < 100; ++i)
							{
								boneBuffer.boneMatrices[i] = math::Matrix4::IDENTITY;
							}
							const auto& boneMatrices = pose->getBoneMatrices();
							size_t max_bones = std::min(boneMatrices.size(), static_cast<size_t>(100)); // Ensure we do not exceed buffer capacity.
							for (size_t i = 0; i < max_bones; ++i)
								boneBuffer.boneMatrices[i] = boneMatrices[i];


						}
					}

					// Update the bone matrix buffer
					m_bone_buffer->update((void*)&boneBuffer);
					m_renderer->bindGPUBuffer(m_bone_buffer.get(), 4, hippios::ShaderStage::Vertex); // Bind bone buffer to slot 4 for vertex shader
				}
			}

			if (mat != m_current_material) {
				if (!mat->activate(3, 5, front_face))
					continue;
				m_current_material = mat;
			}

			// set texture(s)

			std::vector<poseidon::Texture*> texs = m_current_material->getTextures();
			if (texs.size()) {
				for (int i = 0; i < texs.size(); i++) {
					bindTexture(texs[i], i);
				}
			} else {
				// if no textures, unbind any previously bound textures
				for (int i = 0; i < 16; i++) {
					m_renderer->setTexture(nullptr, i);
				}
			}

			// set environment map
			const int environment_slot = mat->getShader()->getEnvironmentSlot();
			if (environment_slot >= 0) {
				auto* environment = context->getEnvironmentMap();
				bindTexture(environment, environment_slot);
			}

			// set BRDF LUT
			const int brdf_lut_slot = mat->getShader()->getBrdfLutSlot();
			if (brdf_lut_slot >= 0) {
				auto* brdf_lut = mat->getShader()->getBrdfLut();
				bindTexture(brdf_lut, brdf_lut_slot);
			}

			// get scissor information for renderable and set scissor rect if needed
			ClipRect scissor = renderable->scissorRect;
			if (m_clip_enabled != renderable->scissorEnabled || 
				m_scissor_rect != scissor) {
				m_clip_enabled = renderable->scissorEnabled;
				if (m_clip_enabled) {
					m_renderer->setScissor(scissor.x, scissor.y, scissor.width, scissor.height);
				}
				else {
					m_renderer->setScissor(0, 0, 0, 0); // disable scissor
				}
			}

			// draw the submesh - check if mesh is indexed

			if (mesh->isIndexed()) {
				// Indexed mesh: use index buffer
				// bind the vertex and index buffer
				hippios::VertexBuffer* vb;
				hippios::IndexBuffer* ib;
				int num_indices;

				mesh->getRenderInput(i, &vb, &ib, num_indices);

				if (!vb) {
					DLOG(LOG_DEBUG) << "FrameRenderer::render: submesh " << i << " has no vertex buffer";
					continue;
				}


				if (vb && ib && num_indices > 0) {
					m_renderer->bindBuffers(vb, ib);
					m_renderer->drawIndexed(num_indices, 0, 0);
				}
				else {
					DLOG(LOG_DEBUG) << "FrameRenderer::render: indexed mesh but num_indices=0 or no vb";
				}
			}
			else {
				// Non-indexed mesh: draw vertices directly
				hippios::VertexBuffer* vb = mesh->get_vbuffer();

				if (!vb) {
					DLOG(LOG_DEBUG) << "FrameRenderer::render: submesh " << i << " has no vertex buffer";
					continue;
				}

				// For non-indexed meshes, we need to calculate how many vertices to draw
				// This could be all vertices or a subset depending on the submesh
				// For now, draw all vertices (we would need to add vertex offset/count to SubMesh)
				int num_vertices = static_cast<int>(mesh->getNumVertices());

				m_renderer->bindBuffers(vb, nullptr);
				m_renderer->draw(num_vertices, 0);
			}
		}
		return true;
	}

	Window* FrameRenderer::getWindow(psio::Window* win)
	{
		for (std::vector<Window*>::iterator it = m_windows.begin(); it != m_windows.end(); ++it) {
			Window* window = *it;
			if (window->getNativeWindow() == win)
				return window;
		}
		return nullptr;
	}
}
