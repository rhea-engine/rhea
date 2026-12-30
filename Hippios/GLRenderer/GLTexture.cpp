/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "GLTexture.h"
#include <algorithm>
#include <cstdio>
#include <Psio/Log.h>
#include <vector>

extern PFNGLGENTEXTURESPROC glGenTextures_; // avoid name collision, or use GLAD
extern PFNGLDELETETEXTURESPROC glDeleteTextures_;
extern PFNGLBINDTEXTUREPROC glBindTexture_;
extern PFNGLTEXIMAGE2DPROC glTexImage2D_;
extern PFNGLTEXSUBIMAGE2DPROC glTexSubImage2D_;
extern PFNGLTEXPARAMETERIPROC glTexParameteri_;

// With GLAD, these are already available as glGenTextures etc.
// For simplicity, use the standard GL names (available via GLAD):

namespace hippios
{
	GLTexture::GLTexture(TextureDesc& desc) :
		Texture(desc)
	{
		if (desc.type == TextureDesc::TextureType::TEXTURE_CUBE ||
			desc.type == TextureDesc::TextureType::TEXTURE_CUBE_ARRAY)
			m_gl_target = GL_TEXTURE_CUBE_MAP;
		else
			m_gl_target = GL_TEXTURE_2D;

		glGenTextures(1, &m_texture);
		glBindTexture(m_gl_target, m_texture);

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		GLint internal_format = desc.color_space == ColorSpace::Linear ? GL_RGBA8 : GL_SRGB8_ALPHA8;

		if (m_gl_target == GL_TEXTURE_CUBE_MAP) {
			for (std::uint32_t mip = 0; mip < desc.num_mip_levels; ++mip) {
				const auto width = (std::max)(1u, desc.width >> mip);
				const auto height = (std::max)(1u, desc.height >> mip);
				for (int face = 0; face < 6; ++face) {
					glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, internal_format,
						width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
				}
			}
			if (!desc.generate_mipmaps) {
				glTexParameteri(m_gl_target, GL_TEXTURE_MAX_LEVEL, desc.num_mip_levels - 1);
			}
		}
		else {
			glTexImage2D(GL_TEXTURE_2D, 0, internal_format,
				desc.width, desc.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		}
		
		const GLint min_filter = m_gl_target == GL_TEXTURE_CUBE_MAP && desc.num_mip_levels > 1
			? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
		glTexParameteri(m_gl_target, GL_TEXTURE_MIN_FILTER, min_filter);
		glTexParameteri(m_gl_target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		if (m_gl_target == GL_TEXTURE_CUBE_MAP) {
			glTexParameteri(m_gl_target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_gl_target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(m_gl_target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
		}
		else {
			glTexParameteri(m_gl_target, GL_TEXTURE_WRAP_S, desc.render_target ? GL_CLAMP_TO_EDGE : GL_REPEAT);
			glTexParameteri(m_gl_target, GL_TEXTURE_WRAP_T, desc.render_target ? GL_CLAMP_TO_EDGE : GL_REPEAT);
		}

		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glBindTexture(m_gl_target, 0);
	}

	GLTexture::~GLTexture()
	{
		if (m_texture)
			glDeleteTextures(1, &m_texture);
	}

	void GLTexture::loadImpl(int index, unsigned int width, unsigned int height, unsigned char* image_data)
	{
		if (!width || !height || !image_data || !m_texture)
			return;

		GLenum target = m_gl_target;
		if (m_gl_target == GL_TEXTURE_CUBE_MAP)
			target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + index;

		glBindTexture(m_gl_target, m_texture);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexSubImage2D(target, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glBindTexture(m_gl_target, 0);
	}

	bool GLTexture::loadCubemapFace(int mip, int faceIndex, Texture* src_texture)
	{
		GLTexture* source = static_cast<GLTexture*>(src_texture);
		if (!source || !m_texture || !source->m_texture ||
			m_gl_target != GL_TEXTURE_CUBE_MAP || source->m_gl_target != GL_TEXTURE_2D)
			return false;

		if (faceIndex < 0 || faceIndex >= 6 || mip < 0 ||
			static_cast<std::uint32_t>(mip) >= m_desc.num_mip_levels) {
			LOG(LOG_ERROR) << "GLTexture::loadCubemapFace: invalid mip or face index";
			return false;
		}

		// Read pixel data from the source 2D texture and upload into the cubemap face.
		// This avoids compatibility issues with glCopyImageSubData across different
		// internal-format combinations and driver quirks.
		const auto width = (std::max)(1u, m_desc.width >> mip);
		const auto height = (std::max)(1u, m_desc.height >> mip);
		if (source->m_desc.width != width || source->m_desc.height != height ||
			source->m_desc.color_space != m_desc.color_space) {
			LOG(LOG_ERROR) << "GLTexture::loadCubemapFace: Source dimensions and format must match the destination mip.";
			return false;
		}
		const auto w = static_cast<GLsizei>(width);
		const auto h = static_cast<GLsizei>(height);

		std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 4);

		// Read from source texture via FBO
		GLuint fbo = 0;
		GLint previous_read_fbo = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_fbo);
		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, source->m_texture, 0);

		GLenum status = glCheckFramebufferStatus(GL_READ_FRAMEBUFFER);
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			LOG(LOG_ERROR) << "GLTexture::loadCubemapFace: framebuffer incomplete (status 0x"
				<< std::hex << status << std::dec << ")";
			glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_fbo));
			glDeleteFramebuffers(1, &fbo);
			return false;
		}

		glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_fbo));
		glDeleteFramebuffers(1, &fbo);

		// Upload into the cubemap face
		GLint previous_texture = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_CUBE_MAP, &previous_texture);
		glBindTexture(GL_TEXTURE_CUBE_MAP, m_texture);
		glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + faceIndex,
			mip, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindTexture(GL_TEXTURE_CUBE_MAP, static_cast<GLuint>(previous_texture));
		return true;
	}

	void GLTexture::generateMipmaps()
	{
		if (!m_texture || !m_desc.generate_mipmaps)
			return;

		const GLenum binding = m_gl_target == GL_TEXTURE_CUBE_MAP
			? GL_TEXTURE_BINDING_CUBE_MAP
			: GL_TEXTURE_BINDING_2D;

		GLint previous_texture = 0;
		glGetIntegerv(binding, &previous_texture);

		glBindTexture(m_gl_target, m_texture);
		glGenerateMipmap(m_gl_target);
		glTexParameteri(m_gl_target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

		glBindTexture(m_gl_target, static_cast<GLuint>(previous_texture));
	}
}
