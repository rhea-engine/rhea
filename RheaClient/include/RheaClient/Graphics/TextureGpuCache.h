/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_TEXTUREGPUCACHE_H
#define RHEA_TEXTUREGPUCACHE_H

#include <Poseidon/Texture.h>
#include <Poseidon/Core.h>
#include <Rhea/Resources/ImageResource.h>
#include <RheaClient/Graphics/Texture.h>
#include <Rhea/Core/Shader.h>
#include <functional>
#include <unordered_map>

namespace rhea::client {
    class TextureGpuCache {
    public:
        GraphicsTexture* getOrCreate(poseidon::Core* core, rhea::ImageResource* img, ColorSpace color_space);

        poseidon::Texture* getPoseidonTexture(poseidon::Core* core, rhea::ImageResource* img, ColorSpace color_space) {
            auto* gt = getOrCreate(core, img, color_space);
            return gt ? (poseidon::Texture*)gt->get() : nullptr;
        }

        void invalidate(rhea::ImageResource* img);
        void clear();

    private:
        struct CacheKey {
            std::string name;
            ColorSpace color_space;
            bool generated;

            bool operator==(const CacheKey& other) const {
                return name == other.name && color_space == other.color_space && generated == other.generated;
            }
        };
        struct CacheKeyHash {
            std::size_t operator()(const CacheKey& key) const {
                const auto name_hash = std::hash<std::string>{}(key.name);
                const auto color_space_hash = std::hash<ColorSpace>{}(key.color_space);
                return name_hash ^ (color_space_hash << 1) ^ (std::hash<bool>{}(key.generated) << 2);
            }
        };
        struct Entry {
            std::unique_ptr<GraphicsTexture> texture;
            std::uint64_t pixel_revision = 0;
        };
        std::unordered_map<CacheKey, Entry, CacheKeyHash> m_cache;
    };
}
#endif // !RHEA_TEXTUREGPUCACHE_H
