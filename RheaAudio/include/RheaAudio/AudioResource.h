/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_AUDIO_RESOURCE_H
#define RHEA_AUDIO_RESOURCE_H

#include <Rhea/Resources/Resource.h>
#include "Rhea/Resources/ResourceLoader.h"
#include <Rhea/Ref.h>

namespace rhea::audio
{
    class AudioResource : public Resource
    {
        RECLASS(AudioResource, Resource, "//meworla/audio")

    public:
        AudioResource(std::string basename, std::string type_name)
            : Resource(basename, type_name)
        {
        }

        ~AudioResource();

        void onDestroy() override;

        enum AudioLoadMode
        {
            DECODE_FULLY = 0,
            STREAM = 1
        };

        void setup(Application* app) { Unit::setup(app); }

        void setup(
            Application* app,
            std::unordered_map<std::string, std::string> attributes,
            std::unordered_map<std::string, Variant> values
        );

        void ready();

        static void load(const std::string& name, const std::string& res_id, Application* app, ResourceLoadOptions options, orion::ResourceRequest* req, ResourceContext context, Resource::LoadedHandler);

        virtual AudioLoadMode getLoadMode() const { return DECODE_FULLY; }

        int channels = 0;
        int sampleRate = 0;
        float durationSeconds = 0.0f;

		void* backend_data = nullptr; // opaque pointer for backend-specific data (e.g., decoded audio buffer or streaming handle)

        static void initializeType(simpleparser::Type* type);

    protected:
        Ref<AudioResource> m_audio_ref;
    };
}

#endif // !RHEA_AUDIO_RESOURCE_H