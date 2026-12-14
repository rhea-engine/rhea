/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_INPUT_IINPUTSERVICE_H
#define RHEA_INPUT_IINPUTSERVICE_H

#include "InputEvent.h"
#include <Rhea/Service.h>

namespace rhea
{
    /** Abstract interface for input services
    */
	class IInputService : public Service
    {
        RECLASS_VIRTUAL(IInputService, Service, "//rhea/input_service")
    public:
        IInputService(std::string name, std::string type_name) :
            Service(name, type_name)
        {
        }
        virtual ~IInputService() = default;

        virtual void update() = 0;
        virtual bool pollEvent(InputEvent& evt) = 0;
    };
}

#endif