#include "CetoUI.h"

#include <Rhea/Core/Scene.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Psio/Log.h>
#include "../BrowserController.h"
#include "../Gui/ViewerPanel.h"
#include "../ViewerSession.h"
#include <Rhea/GUI/TextInput.h>

void CetoUI::setup(rhea::Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, simpleparser::Variant> values)
{
	rhea::Item::setup(app, attributes, values);
	if (m_browser_ref.id().empty()) {
		m_browser_ref.setId("//ceto/openbrowser.scene");
	}
	if (m_viewerpanel_ref.id().empty()) {
		m_viewerpanel_ref.setId("//ceto/viewerpanel.scene");
	}
}

void CetoUI::ready()
{
    Item::ready();

	rhea::Scene* scene = doCast<rhea::Scene>(m_parent);
	if (!scene)
		return;
	m_gui_controller = doCast<rhea::GUIController>(scene->find("gui"));   

	m_loading_dialog = doCast<rhea::Dialog>(m_gui_controller->find("loading"));
	if (m_loading_dialog) {
		for (std::size_t index = 0; index < m_spinner_dots.size(); ++index)
			m_spinner_dots[index] = doCast<rhea::Widget>(m_loading_dialog->getChild("dot" + std::to_string(index)));
	}

	// quit dialog
	m_quit_dialog = doCast<rhea::Dialog>(m_gui_controller->find("quit"));
	if (m_quit_dialog) {
		m_quit_dialog->registerEventHandler("submitted", this, std::bind(&CetoUI::onQuit, this, std::placeholders::_1, std::placeholders::_2));
		m_quit_dialog->registerEventHandler("canceled", this, std::bind(&CetoUI::onQuitCancel, this, std::placeholders::_1, std::placeholders::_2));
	}
	scene->registerEventHandler("quit", this, std::bind(&CetoUI::onQuit, this, std::placeholders::_1, std::placeholders::_2));

	m_alert_dialog = doCast<AlertDialog>(m_gui_controller->find("alert"));
	if (!m_alert_dialog) {
		LOG(LOG_ERROR) << "no alert dialog found";
	}

	m_details_dialog = doCast<rhea::Dialog>(m_gui_controller->find("details"));
	if (!m_details_dialog) {
		LOG(LOG_ERROR) << "no details dialog found";
	}
	else {
		m_details_dialog->registerEventHandler("submitted", this, [this](rhea::Event* ev, rhea::Unit* unit) {
			m_gui_controller->closeDialog(m_details_dialog);
			if (m_viewer_session && !m_viewer_session->hasActiveContent())
				showOpenDialog();
			return false;
			});
		m_details_dialog->registerEventHandler("canceled", this, [this](rhea::Event* ev, rhea::Unit* unit) {
			m_gui_controller->closeDialog(m_details_dialog);
			if (m_viewer_session && !m_viewer_session->hasActiveContent())
				showOpenDialog();
			return false;
			});
	}

	m_alert_dialog = doCast<AlertDialog>(m_gui_controller->find("alert"));
	if (!m_alert_dialog) {
		LOG(LOG_ERROR) << "no alert dialog found";
	}

	m_actionbar = doCast<rhea::Widget>(m_gui_controller->find("actionbar"));
	if (!m_actionbar) {
		LOG(LOG_ERROR) << "no actionbar found";
	}
	else {
		m_actionbar->hide();
		if (auto* focus_btn = doCast<rhea::Button>(m_actionbar->find("content/focus"))) {
			focus_btn->registerEventHandler("clicked", this, [this](rhea::Event* ev, rhea::Unit* unit) {
				if (m_viewer_session)
					m_viewer_session->fitContent();
				return false;
				});
		}
		if (auto* reset_btn = doCast<rhea::Button>(m_actionbar->find("content/reset"))) {
			reset_btn->registerEventHandler("clicked", this, [this](rhea::Event* ev, rhea::Unit* unit) {
				if (m_viewer_session)
					m_viewer_session->resetCamera();
				return false;
				});
		}
		if (auto* current_input = doCast<rhea::TextInput>(m_actionbar->find("content/current"))) {
			current_input->registerEventHandler("submit", this, [this, current_input](rhea::Event* ev, rhea::Unit* unit) {
				std::string address = current_input->getText();
				if (m_open_handler)
					m_open_handler(address);
				return false;
				});
		}
		if (auto* open_btn = doCast<rhea::Button>(m_actionbar->find("content/open"))) {
			open_btn->registerEventHandler("clicked", this, [this](rhea::Event* ev, rhea::Unit* unit) {
				showOpenDialog();
				return false;
				});
		}
	}
	m_linkrow = doCast<rhea::Widget>(m_gui_controller->find("link"));
	if (!m_linkrow) {
		LOG(LOG_ERROR) << "no linkrow found";
	}
	else {
		m_linkrow->hide();
		auto* link_btn = doCast<rhea::Button>(m_linkrow->find("content/open"));
		if (!link_btn) {
			LOG(LOG_ERROR) << "no linkrow open button found";
		}
		else {
			link_btn->registerEventHandler("clicked", this, [this](rhea::Event* ev, rhea::Unit* unit) {
				if (m_worldlink_handler)
					m_worldlink_handler(m_linkrow->getValueString("target_world_rid"));
				m_linkrow->hide();
				return false;
				});
		}
	}
}

void CetoUI::initializeBrowser(BrowserController* controller, ViewerSession* viewer_session)
{
	auto* browser_resource = m_app->getUnitTree()->resolve(m_browser_ref);

	if (!browser_resource || !m_gui_controller)
		return;

	rhea::ErrorReport error;
	auto* instance = browser_resource->spawnPrepared(m_gui_controller, "openbrowser", &error);

	m_open_browser = doCast<OpenBrowser>(instance);
	if (error.isError() || !m_open_browser) {
		LOG(LOG_ERROR) << "Failed to spawn OpenBrowser: " << (error.errors.size() ? error.errors[0].getMessage() : "Unknown error");
		return;
	}

	m_open_browser->setOpenHandler([this](const std::string& address) {
		if (m_open_handler)
			m_open_handler(address);
		});

	m_viewer_session = viewer_session;
	m_open_browser->setCloseHandler([this]() {
		m_gui_controller->closeDialog(m_open_browser);
		if (m_viewer_session && !m_viewer_session->hasActiveContent()) {
			rhea::Event event("quit_application", this);
			sendEvent("quit_application", &event);
			return;
		}
		});

	m_open_browser->ready();

	m_browser_controller = controller;
	m_browser_controller->setLoadingHandler(std::bind(&CetoUI::setLoading, this, std::placeholders::_1));
	m_browser_controller->addOpenedHandler(std::bind(&CetoUI::onContentOpened, this, std::placeholders::_1, std::placeholders::_2));
	m_browser_controller->setErrorHandler(std::bind(&CetoUI::showError, this, std::placeholders::_1));

	auto* viewer_resource = m_app->getUnitTree()->resolve(m_viewerpanel_ref);
	if (!viewer_resource || !m_gui_controller)
		return;

	viewer_session->addChangedHandler([this, viewer_resource, viewer_session](ViewerSession::Mode mode) {
		if (!m_viewer_panel && mode == ViewerSession::Mode::AssetPreview) {
			rhea::ErrorReport error;
			auto* viewer_instance = viewer_resource->spawnPrepared(m_gui_controller, "viewerpanel", &error);
			m_viewer_panel = doCast<ViewerPanel>(viewer_instance);
			if (error.isError() || !m_viewer_panel) {
				LOG(LOG_ERROR) << "Failed to spawn ViewerPanel: " << (error.errors.size() ? error.errors[0].getMessage() : "Unknown error");
				return;
			}
			m_viewer_panel->bindViewerSession(viewer_session);
			m_viewer_panel->ready();
		}
		if (m_viewer_panel)
			m_viewer_panel->onChange();
		if (m_actionbar) {
			if (mode == ViewerSession::Mode::AssetPreview)
				m_actionbar->show();
			else
				m_actionbar->hide();
		}
	});
}

std::vector<rhea::Unit::ResourceReference> CetoUI::getReferences()
{
    auto refs = Item::getReferences();
    refs.push_back({ "browser", "//meworla/sceneresource", m_browser_ref.id(), ResourceUsage::Prepare});
	refs.push_back({ "viewerpanel", "//meworla/sceneresource", m_viewerpanel_ref.id(), ResourceUsage::Prepare });
	return refs;
}

void CetoUI::onContentOpened(const std::string& address, bool mark)
{
	m_gui_controller->closeDialog(m_open_browser);
	
	// hide GUI background
	rhea::GUIController* w = doCast<rhea::GUIController>(m_parent->find("gui"));
	if (w) {
		w->setStyle(rhea::StylePropertyId::kBackgroundImage, "none");
		w->UpdateStyle();
		if (auto* toptext = doCast<rhea::Label>(w->find("toptext"))) {
			toptext->hide();
		}
	}
	if (m_actionbar) {
		if (auto* current = doCast<rhea::TextInput>(m_actionbar->find("content/current"))) {
			current->setText(address);
		}
	}
}

void CetoUI::showWorldLink(const std::string& target_world_rid)
{
	if (!m_linkrow)
		return;
	auto* btn = doCast<rhea::Button>(m_linkrow->find("content/open"));
	if (!btn)
		return;
	m_linkrow->setValue("target_world_rid", target_world_rid);
	btn->setText("Open world link to \n'" + target_world_rid + "'");
	m_linkrow->show();
}

void CetoUI::setBrowserData(const BrowserData& data)
{
	m_open_browser->setPlaces(data.places);
	m_open_browser->setRecentWorlds(data.recent_locations);
}

void CetoUI::setRecentLocations(const std::vector<std::string>& locations)
{
	m_open_browser->setRecentWorlds(locations);
}

void CetoUI::showOpenDialog()
{
	if (!m_gui_controller || !m_open_browser || m_open_browser->isVisible())
		return;

	rhea::Button* close_btn = doCast<rhea::Button>(m_open_browser->find("content/statusrow/close"));
	if (m_viewer_session && m_viewer_session->hasActiveContent()) {
		if (close_btn)
			close_btn->setText("Close");
	}
	else {
		if (close_btn)
			close_btn->setText("Quit");
	}

	m_gui_controller->openDialog(m_open_browser);
}

void CetoUI::showQuitDialog()
{
	if (m_open_browser && m_open_browser->isVisible())
		return;

	if (m_gui_controller && m_quit_dialog) {
		m_gui_controller->openDialog(m_quit_dialog);
	}
}

bool CetoUI::onQuit(rhea::Event* ev, rhea::Unit* unit)
{
	sendEvent("quit_application", ev);
	return false;
}

bool CetoUI::onQuitCancel(rhea::Event* ev, rhea::Unit* unit)
{
	if (m_gui_controller && m_quit_dialog) {
		m_gui_controller->closeDialog(m_quit_dialog);
	}
	return false;
}

void CetoUI::showError(rhea::ErrorReport report)
{
	AlertDialog::Content content;
	content.title = "Could not open world";
	if (report.errors.size() == 1) {
		rhea::Error err = report.errors[0];
		content.message = err.getMessage() + "\n" + err.getResourceId();
		content.actions = {
			{ "ok", "OK", true }
		};
	}
	else {
		content.message = std::to_string(report.errors.size()) + " problems occurred while loading this world.";
		content.actions = {
			{ "details", "Details...", false },
			{ "ok", "OK", true }
		};
	}
	content.default_action = "ok";
	content.cancel_action = "ok";

	if (m_alert_dialog->configure(std::move(content), [this, report](std::string action_id) {
		if (action_id == "details")
			showDetailsDialog(report);
		else if (action_id == "ok") {
			if (m_viewer_session && !m_viewer_session->hasActiveContent()) {
				showOpenDialog();
			}
		}
		}))
	{
		m_gui_controller->openDialog(m_alert_dialog);
	}
}

void CetoUI::showDetailsDialog(rhea::ErrorReport report)
{
	if (!m_gui_controller || !m_details_dialog)
		return;

	std::string title = "Could not open world";
	rhea::Label* title_label = doCast<rhea::Label>(m_details_dialog->findByName("title"));
	if (title_label) {
		title_label->setText(title);
	}

	rhea::Label* message_label = doCast<rhea::Label>(m_details_dialog->findByName("message"));
	if (message_label) {
		message_label->setText("The world could not be opened due to the following errors:");
	}

	std::string message;
	for (auto& err : report.errors) {
		message += "\n\n" + err.getMessage() + "\n" + err.getResourceId();
	}

	rhea::Label* label = doCast<rhea::Label>(m_details_dialog->findByName("details_text"));
	if (label) {
		label->setText(message);
	}

	m_gui_controller->openDialog(m_details_dialog);
}

void CetoUI::setStatusText(const std::string& text)
{
	if (m_open_browser) {
		m_open_browser->setStatus(text);
	}
}

void CetoUI::navigateOpenDialogTo(const std::string& location)
{
	if (m_gui_controller && m_open_browser) {
		m_open_browser->navigateTo(location);
	}
}

void CetoUI::setLoading(bool loading)
{
	if (m_is_loading == loading)
		return;

	m_is_loading = loading;
	if (loading) {
		setStatusText("Loading...");
		m_loading_since = std::chrono::steady_clock::now();
		m_spinner_step = -1;
		updateLoadingSpinner();
		m_gui_controller->openDialog(m_loading_dialog);
	}
	else {
		m_gui_controller->closeDialog(m_loading_dialog);
		setStatusText("");
	}
}

void CetoUI::updateLoadingSpinner()
{
	if (!m_is_loading || !m_loading_dialog)
		return;

	const auto elapsed = std::chrono::steady_clock::now() - m_loading_since;
	const auto tick = elapsed / std::chrono::milliseconds(90);
	const int dot_count = static_cast<int>(m_spinner_dots.size());
	const int step = static_cast<int>(tick % dot_count);
	if (step == m_spinner_step)
		return;

	m_spinner_step = step;
	for (int index = 0; index < dot_count; ++index) {
		const int distance = (step + dot_count - index) % dot_count;
		const float opacity = 1.0f - 0.115f * distance;
		if (auto* dot = m_spinner_dots[index])
			dot->setBackgroundColor(164, 208, 248, opacity);
	}
}
