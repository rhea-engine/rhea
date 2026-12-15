/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/PoseidonGraphicsFabric.h>
#include <Rhea/Application.h>

#include <SimpleParser/Type.h>
#include <SimpleParser/Method.h>

#include <Rhea/Core/Material.h>
#include <Rhea/Core/Shader.h>
#include <Rhea/Core/Lighting.h>
#include <Rhea/Core/Mesh.h>
#include <Rhea/Core/Camera.h>

#include <RheaClient/Graphics/GraphicsService.h>
#include <Rhea/Platform/PlatformService.h>
#include <RheaClient/Components/RenderComponent.h>

#include <RheaClient/Input/PsioInputService.h>
#include <RheaClient/Window/WindowService.h>
#include <Rhea/Resources/ResourceList.h>
#include <Rhea/Resources/ResourceService.h>

namespace rhea::client {
    void PoseidonGraphicsFabric::Register(rhea::Application* app)
    {
        // register services
        simpleparser::Type::registerType<GraphicsService>("//meworla/graphicsservice");
    
        // --- create and add graphics service
		auto* g_service = app->registerService<GraphicsService>("graphics", "//meworla/graphicsservice");

        rhea::PlatformService* psio = static_cast<rhea::PlatformService*>(app->getService("platform"));
        g_service->setPlatform(psio);
     
        // register components
        RenderComponent::_register_RenderComponent();
        // MediaFabrics::Register(app);       
        
        // register input service
        auto* input_service = app->registerService<PsioInputService>("input");

		// register window service
		auto* window_service = app->registerService<WindowRegistryService>("window_registry");
		
		input_service->setPsioInput(psio->getEngine()->getInput());
        input_service->setWindowRegistryService(window_service);		
    }
}
