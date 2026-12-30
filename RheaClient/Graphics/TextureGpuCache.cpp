/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <RheaClient/Graphics/TextureGpuCache.h>
#include <Psio/Log.h>

namespace rhea::client {
    GraphicsTexture* TextureGpuCache::getOrCreate(poseidon::Core* core, rhea::ImageResource* img, ColorSpace color_space)
    {
        if (!core || !img || img->getNumImages() <= 0) return nullptr;

        CacheKey key = {
            img->getPath(),
            color_space,
            img->getPixelRevision() != 0
        };
        auto it = m_cache.find(key);
        if (it != m_cache.end()) {
            auto& entry = it->second;
            const auto revision = img->getPixelRevision();
            if (revision && revision != entry.pixel_revision) {
                if (!entry.texture->setPixelsRGBA(img->width, img->height, img->getPixelsRGBA().data()))
                    return nullptr;
                entry.pixel_revision = revision;
            }
            return entry.texture.get();
        }

        auto elem = std::make_unique<GraphicsTexture>(core, img->getTextureType(), img->getNumImages(), img->getMipLevelCount(), color_space);       

        if (img->getPixelRevision()) {
            if (!elem->setPixelsRGBA(img->width, img->height, img->getPixelsRGBA().data()))
                return nullptr;
        }
        else if (img->getNumImages() == 1) {
            
            char* buf = nullptr;
            size_t buflen = 0;

            rhea::Resource* res = doCast<rhea::Resource>(img->getImage(0));
            if (!res) {
                LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: image[0] is not a resource";
                return nullptr;
            }
            if (res->getRaw(&buf, &buflen)) {
                if (!buf || !elem->createTexture(0, (unsigned char*)buf, buflen)) {
                    LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: texture for " << img->getPath() << " could not be created";                    
                    return nullptr;
                }
                // store the width / height
                img->width = elem->get()->getWidth();
                img->height = elem->get()->getHeight();
            }
            else {
                LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: getRaw failed: " << img->getPath();
                return nullptr;
            }
        }
        else {
			for (int mip = 0; mip < img->getMipLevelCount(); mip++) {
				for (int face = 0; face < img->getNumImages(); face++) {
					rhea::ImageResource* child_res = doCast<rhea::ImageResource>(img->getMipImage(mip, face));
					if (!child_res) {
						LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: mip[" << mip << "] face[" << face << "] is not an ImageResource " << img->getPath();
						return nullptr;
					}
					GraphicsTexture* childTex = getOrCreate(core, child_res, color_space);
					if (!childTex) {
						LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: child texture build failed for mip " << mip << " face " << face << " of " << img->getPath();
						return nullptr;
					}
					if (!elem->createTexture(mip, face, childTex)) {
						LOG(LOG_ERROR) << "TextureGpuCache::getOrCreate: could not add child texture mip " << mip << " face " << face << " for " << img->getPath();
						return nullptr;
					}
				}
			}
            if (img->getMipLevelCount()==1)
    			elem->get()->generateMipmaps();
        }

        auto* ret = elem.get();
        m_cache.emplace(key, Entry{std::move(elem), img->getPixelRevision()});
        return ret;
    }

    void TextureGpuCache::invalidate(rhea::ImageResource* img)
    {
    }
}
