/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_IMAGE_RESOURCE
#define RHEA_IMAGE_RESOURCE

#include <Rhea/Resources/Resource.h>
#include <Rhea/Ref.h>
#include <cstdint>

namespace rhea
{
	class ImageResource : public Resource
	{
		RECLASS(ImageResource, Resource, "//rhea/image")
	public:
		ImageResource(std::string basename, std::string type_name) :
			Resource(basename, type_name)
		{}
		~ImageResource();

		enum TextureType
		{
			TEXTURE_2D = 0,
			TEXTURE_3D = 1,
			TEXTURE_CUBE = 2
		};

		void setup(Application* app) { Resource::setup(app); }
		void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);

		// handle ready event
		void ready();

		virtual TextureType getTextureType() { return TEXTURE_2D; }

		virtual int getNumImages() { return 1; }
		virtual int getMipLevelCount() { return 1; }
		virtual Resource* getMipImage(int mip, int image_index)
		{
			return mip == 0 ? getImage(image_index) : nullptr;
		}

		virtual Resource* getImage(int index) { if (!index) return this; else return nullptr; }

		// Runtime-generated, tightly packed RGBA8 pixels in top-to-bottom row order.
		// The pixel revision changes only when the content changes.
		bool setPixelsRGBA(int width, int height, std::vector<std::uint8_t> pixels);
		const std::vector<std::uint8_t>& getPixelsRGBA() const { return m_pixels_rgba; }
		std::uint64_t getPixelRevision() const { return m_pixel_revision; }

		int width = -1;
		int height = -1;

		static void initializeType(simpleparser::Type* type);

	protected:
		Ref<ImageResource> m_image_ref;

	private:
		std::vector<std::uint8_t> m_pixels_rgba;
		std::uint64_t m_pixel_revision = 0;
	};
}


#endif // !RHEA_IMAGE_RESOURCE
