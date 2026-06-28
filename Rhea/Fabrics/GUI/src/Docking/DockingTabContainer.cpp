/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <Rhea/GUI/DockingTabContainer.h>
#include <Psio/Log.h>

namespace rhea
{
	void DockingTabContainer::ready()
	{
		if (m_is_ready) {
			return;
		}
		m_is_ready = true;
		rhea::Widget::ready();

		static int docknr = 0;
		docknr++;

		// Create tab header area
		m_tab_header = simpleparser::Type::create<rhea::Widget>("tab_header_" + std::to_string(docknr));
		m_tab_header->setup(m_app, {}, {});
		m_tab_header->setSelector("DockTabHeader");
		addChild(m_tab_header);

		m_tab_header_title = simpleparser::Type::create<rhea::Label>("tab_header_title_" + std::to_string(docknr));
		m_tab_header_title->setup(m_app, {}, {});
		m_tab_header_title->setSelector("DockTabHeaderTitle");
		m_tab_header_title->setText("Docking Tab Container " + std::to_string(docknr));
		m_tab_header->addChild(m_tab_header_title);

		m_tab_header->ready();

		// Create content area
		m_content_area = simpleparser::Type::create<rhea::Widget>("content_area_" + std::to_string(docknr));
		m_content_area->setup(m_app, {}, {});
		//	m_content_area->setStyleValue(rhea::StylePropertyId::kHeight, /*"calc(100% - 30px)"*/ "96%");
		m_content_area->setSelector("DockTabContent");
		m_content_area->setPosition(Vector2(0.0f, m_tab_header_height));
		addChild(m_content_area);

		// add all tabs that were added before ready
		for (auto& tab : m_tabs) {
			if (tab.panel) {
				m_content_area->addChild(tab.panel);
				tab.panel->setStyleValue(rhea::StylePropertyId::kWidth, "100%");
				tab.panel->setStyleValue(rhea::StylePropertyId::kHeight, "100%");
			}
		}
		m_content_area->ready();

		updateTabDisplay();
	}

	void DockingTabContainer::addTab(const std::string& panel_id, const std::string& title, rhea::Widget* panel)
	{
		if (!panel) {
			LOG(LOG_WARNING) << "Attempted to add null panel to tab container: " << panel_id;
			return;
		}

		if (panel->getParent() != nullptr) {
			LOG(LOG_ERROR) << "Panel already has a parent, cannot add to tab container: " << panel_id;
			return;
		}

		Tab tab;
		tab.panel_id = panel_id;
		tab.title = title;
		tab.panel = panel;
		m_tabs.push_back(tab);

		if (m_content_area) {
			m_content_area->addChild(panel);
			panel->setStyleValue(rhea::StylePropertyId::kWidth, "100%");
			panel->setStyleValue(rhea::StylePropertyId::kHeight, "100%");
		}

		updateTabDisplay();
	}

	void DockingTabContainer::setActiveTab(const std::string& panel_id)
	{
		for (size_t i = 0; i < m_tabs.size(); ++i) {
			if (m_tabs[i].panel_id == panel_id) {
				setActiveTabIndex(static_cast<int>(i));
				return;
			}
		}
		LOG(LOG_WARNING) << "Tab not found: " << panel_id;
	}

	void DockingTabContainer::setActiveTabIndex(int index)
	{
		if (index < 0 || index >= static_cast<int>(m_tabs.size())) {
			return;
		}
		m_active_index = index;
		updateTabDisplay();
	}

	const std::string& DockingTabContainer::getActiveTabId() const
	{
		static std::string empty;
		if (m_active_index >= 0 && m_active_index < static_cast<int>(m_tabs.size())) {
			return m_tabs[m_active_index].panel_id;
		}
		return empty;
	}

	void DockingTabContainer::onSetPosition()
	{
		Vector2 cur_position = m_position + m_content_position;

		m_tab_header->setPosition(m_position);
		m_content_area->setPosition(cur_position + Vector2(0.0f, m_tab_header_height));
	}

	Vector2 DockingTabContainer::innerSize(Vector2 size_constraints)
	{
		m_tab_header->setSize(Vector2(size_constraints.x, m_tab_header_height));
		m_tab_header_title->setSize(Vector2(size_constraints.x, m_tab_header_height));
		m_content_area->setSize(Vector2(size_constraints.x, size_constraints.y - m_tab_header_height));
		m_content_area->size(Vector2(size_constraints.x, size_constraints.y - m_tab_header_height));
		return size_constraints;
	}

	void DockingTabContainer::updateTabDisplay()
	{
		if (!m_content_area) {
			return;
		}

		// Hide all tabs and show only the active one
		for (size_t i = 0; i < m_tabs.size(); ++i) {
			if (m_tabs[i].panel) {
				if (static_cast<int>(i) == m_active_index) {
					//m_tabs[i].panel->setStyle(rhea::StylePropertyId::kDisplay, "flex");
					m_tabs[i].panel->show();
					m_tab_header_title->setText(m_tabs[i].title);
				}
				else {
					//m_tabs[i].panel->setStyle(rhea::StylePropertyId::kDisplay, "none");
					m_tabs[i].panel->hide();
				}
			}
		}
	}
}