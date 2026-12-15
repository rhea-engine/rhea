#include "BrowserController.h"
#include <Rhea/World/WorldService.h>
#include <Psio/Log.h>
#include <utility>

void BrowserController::openScene(std::string scene_name, bool mark_preferences, bool force_reload)
{
	if (m_is_loading)
		return;

	auto* worlds = doCast<rhea::WorldService>(m_app->getService("world"));
	if (!worlds)
		return;

	m_is_loading = true;
	m_pending_open = [this, scene_name = std::move(scene_name), mark_preferences, force_reload, worlds]() {
		worlds->openWorld(scene_name, [this, scene_name, mark_preferences](rhea::ErrorReport error) {
			m_is_loading = false;
			if (m_loading_handler)
				m_loading_handler(false);

			if (error.isError()) {
				LOG(LOG_ERROR) << "Ceto: Could not open scene: " << scene_name;
				if (!error.isCanceled() && m_error_handler)
					m_error_handler(error);
				return;
			}

			for (auto& open_handler : m_opened_handlers)
				open_handler(scene_name, mark_preferences);
			}, force_reload);
		};
	if (m_loading_handler)
		m_loading_handler(true);
}

void BrowserController::startPendingOpen()
{
	if (auto open = std::exchange(m_pending_open, {}))
		open();
}
