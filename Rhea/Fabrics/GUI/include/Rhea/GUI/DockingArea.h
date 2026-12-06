/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#ifndef RHEA_GUI_DOCKINGAREA_H
#define RHEA_GUI_DOCKINGAREA_H

#include "Docking.h"
#include <Rhea/GUI/Widget.h>
#include <unordered_map>
#include <functional>

namespace rhea
{

	class DockingArea : public rhea::Widget
	{
		RECLASS(DockingArea, rhea::Widget, "//rhea/editor/dockingarea")
	public:
		struct PanelInfo {
			std::string title;
			rhea::Widget* panel;
		};

		DockingArea(std::string name, std::string type_name) :
			Widget(name, type_name),
			m_root_widget(nullptr)
		{}

		void ready() override;

		void setDocking(DockNode docking);

		void onSetPosition() override;

		void rebuildDocking();

		void registerPanel(const std::string& panel_id, const std::string& title, rhea::Widget* panel);

		void unregisterPanel(const std::string& panel_id);

		PanelInfo* getPanel(const std::string& panel_id);

		const std::string getSelector() override { return "DockArea"; }

		void setSplitMode(SplitMode mode) { m_split_mode = mode; }

	private:

		void clearDockingWidgets();
		rhea::Widget* buildDockNode(const DockNode& node, int nr);
		rhea::Widget* createSplitContainer(const DockNode& node, int nr);
		rhea::Widget* createTabContainer(const DockNode& node, int nr);
		rhea::Widget* createPanelContainer(const DockNode& node, int nr);

		bool m_is_ready = false;
		DockNode m_docking;
		rhea::Widget* m_root_widget;
		std::unordered_map<std::string, PanelInfo> m_panels;
		SplitMode m_split_mode = SplitMode::Gap;
	};
}
#endif // !RHEA_DOCKINGAREA_H
