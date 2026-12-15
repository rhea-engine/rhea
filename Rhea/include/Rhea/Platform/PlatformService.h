/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_PLATFORMSERVICE_H
#define RHEA_PLATFORMSERVICE_H

#include <memory>

#include <Rhea/Service.h>

namespace psio
{
	class Engine;
}

namespace rhea
{
	class PlatformService : public Service
	{
		RECLASS(PlatformService, Service, "//rhea/platform_service")
	public:
		PlatformService(std::string name, std::string type_name);
		~PlatformService() override;

		psio::Engine* getEngine() { if (!m_psio) createEngine(); return m_psio.get(); }

		// Service functions
		void onInit();
	
	protected:
		psio::Engine* createEngine();
		std::unique_ptr<psio::Engine> m_psio;
	};
}
#endif // !RHEA_PLATFORMSERVICE_H
