/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_IGRAPHICSSERVICE_H
#define RHEA_IGRAPHICSSERVICE_H

#include <Rhea/Service.h>
#include <string>

namespace rhea
{
    class Camera;
    class View;
    class Shader;

    /**
     * Abstract interface for graphics services.     
     */
    class IGraphicsService : public Service
    {
        RECLASS_VIRTUAL(IGraphicsService, Service, "//rhea/graphics_service")
    public:
        IGraphicsService(std::string name, std::string type) :
            Service(name, type)
		{
		}

        virtual ~IGraphicsService() = default;
        
        // request fullscreen
        virtual void ToggleFullscreen() = 0;

        virtual bool setCamera(const std::string& wind_id, const std::string& vp_id, const std::string& layer_id, Camera* camera) = 0;
		virtual bool getViewSize(const std::string& wind_id, const std::string& vp_id, const std::string& layer_id, int& width, int& height) = 0;

		virtual void forceBuiltinShadersOnly(bool enabled) { m_force_builtin_shaders_only = enabled; }
		virtual bool usesBuiltInShadersOnly() const { return m_force_builtin_shaders_only; }
		virtual bool isBuiltInShader(Shader* shader) const { return false; }

        // Event registration (needed by GUIController)
        // Inherited from Service: registerEventHandler()

    protected:
		bool m_force_builtin_shaders_only = false;
    };
}
#endif