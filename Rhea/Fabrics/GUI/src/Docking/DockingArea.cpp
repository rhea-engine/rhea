/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <Rhea/GUI/DockingArea.h>
#include <Rhea/GUI/DockingSplitContainer.h>
#include <Rhea/GUI/DockingTabContainer.h>
#include <Psio/Log.h>

namespace rhea
{
	void DockingArea::ready()
	{
		rhea::Widget::ready();
		m_is_ready = true;
		rebuildDocking();
	}

	void DockingArea::setDocking(DockNode docking)
	{
		m_docking = docking;
		rebuildDocking();
	}

	void DockingArea::onSetPosition()
	{
		Widget::onSetPosition();
	}

	void DockingArea::rebuildDocking()
	{
		if (!m_is_ready) {
			return;
		}
		clearDockingWidgets();

		if (m_docking.kind != DockNode::Kind::Panel && m_docking.children.empty()) {
			LOG(LOG_WARNING) << "DockingArea: Empty docking configuration";
			return;
		}

		m_root_widget = buildDockNode(m_docking, 1);
		if (m_root_widget) {
			addChild(m_root_widget);
			m_root_widget->ready();
		}
		invalidateLayout();
	}

	void DockingArea::registerPanel(const std::string& panel_id, const std::string& title, rhea::Widget* panel)
	{
		if (!panel) {
			LOG(LOG_WARNING) << "DockingArea: Attempted to register null panel: " << panel_id;
			return;
		}

		auto it = m_panels.find(panel_id);
		if (it != m_panels.end()) {
			LOG(LOG_WARNING) << "DockingArea: Panel already registered: " << panel_id;
			return;
		}

		m_panels[panel_id] = { title, panel };
		LOG(LOG_INFO) << "DockingArea: Registered panel: " << panel_id << " with title: " << title;

		// Trigger rebuild to incorporate the new panel if it's referenced in the docking config
		rebuildDocking();
	}

	void DockingArea::unregisterPanel(const std::string& panel_id)
	{
		auto it = m_panels.find(panel_id);
		if (it != m_panels.end()) {
			m_panels.erase(it);
			LOG(LOG_INFO) << "DockingArea: Unregistered panel: " << panel_id;

			// Trigger rebuild to remove the panel from the layout
			rebuildDocking();
		}
	}

	DockingArea::PanelInfo* DockingArea::getPanel(const std::string& panel_id)
	{
		auto it = m_panels.find(panel_id);
		if (it != m_panels.end()) {
			return &it->second;
		}
		return nullptr;
	}

	void DockingArea::clearDockingWidgets()
	{
		if (m_root_widget) {
			m_root_widget->detachFromParent();
			m_root_widget = nullptr;
		}
	}

	rhea::Widget* DockingArea::buildDockNode(const DockNode& node, int nr)
	{
		switch (node.kind) {
		case DockNode::Kind::Split:
			return createSplitContainer(node, nr);
		case DockNode::Kind::Tabs:
			return createTabContainer(node, nr);
		case DockNode::Kind::Panel:
			return createPanelContainer(node, nr);
		default:
			LOG(LOG_ERROR) << "DockingArea: Unknown node kind";
			return nullptr;
		}
	}

	rhea::Widget* DockingArea::createSplitContainer(const DockNode& node, int nr)
	{
		if (node.children.size() < 2) {
			LOG(LOG_ERROR) << "DockingArea: Split node must have at least 2 children";
			return nullptr;
		}

		DockingSplitContainer* split = simpleparser::Type::create<DockingSplitContainer>("split_container_" + std::to_string(nr));
		if (!split) {
			LOG(LOG_ERROR) << "DockingArea: Failed to create DockingSplitContainer";
			return nullptr;
		}

		split->setup(m_app, {}, {});
		split->setOrientation(node.orientation);
		split->setSizing(node.sizing);
		split->setSplitMode(m_split_mode);

		// Build first child
		rhea::Widget* first = buildDockNode(node.children[0], nr * 2);
		if (first) {
			split->setFirstChild(first);
		}

		// Build second child (handle multiple children by creating nested splits)
		if (node.children.size() == 2) {
			rhea::Widget* second = buildDockNode(node.children[1], nr * 2 + 1);
			if (second) {
				split->setSecondChild(second);
			}
		}
		else {
			// Create nested split for remaining children
			DockNode nested_node = node;
			nested_node.children.erase(nested_node.children.begin());
			rhea::Widget* nested = createSplitContainer(nested_node, nr * 2 + 1);
			if (nested) {
				split->setSecondChild(nested);
			}
		}
		split->ready();
		return split;
	}

	rhea::Widget* DockingArea::createTabContainer(const DockNode& node, int nr)
	{
		DockingTabContainer* tabs = simpleparser::Type::create<DockingTabContainer>("tab_container_" + std::to_string(nr));
		if (!tabs) {
			LOG(LOG_ERROR) << "DockingArea: Failed to create DockingTabContainer";
			return nullptr;
		}

		tabs->setup(m_app, {}, {});
		tabs->ready();
		// Add all panels as tabs
		for (const auto& panel_id : node.panel_ids) {
			auto panel = getPanel(panel_id);
			if (panel) {
				tabs->addTab(panel_id, panel->title, panel->panel);
			}
			else {
				LOG(LOG_WARNING) << "DockingArea: Panel not found for tab: " << panel_id;
			}
		}

		// Set active tab
		if (!node.active_panel_id.empty()) {
			tabs->setActiveTab(node.active_panel_id);
		}
		else if (!node.panel_ids.empty()) {
			tabs->setActiveTab(node.panel_ids[0]);
		}

		return tabs;
	}

	rhea::Widget* DockingArea::createPanelContainer(const DockNode& node, int nr)
	{
		if (node.active_panel_id.empty()) {
			LOG(LOG_ERROR) << "DockingArea: Panel node must have an active_panel_id";
			return nullptr;
		}

		PanelInfo* panel_info = getPanel(node.active_panel_id);
		if (!panel_info) {
			LOG(LOG_WARNING) << "DockingArea: Panel not found: " << node.active_panel_id;

			// Create placeholder widget
			rhea::Widget* placeholder = simpleparser::Type::create<rhea::Widget>("placeholder_" + node.active_panel_id);
			if (placeholder) {
				placeholder->setup(m_app, {}, {});
				placeholder->ready();
			}
			return placeholder;
		}

		return panel_info->panel;
	}
}
