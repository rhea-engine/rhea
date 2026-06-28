/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#ifndef RHEA_GUI_DOCKINGTABCONTAINER_H
#define RHEA_GUI_DOCKINGTABCONTAINER_H

#include <Rhea/GUI/Widget.h>
#include <Rhea/GUI/Label.h>
#include <vector>
#include <string>

namespace rhea
{
	class DockingTabContainer : public rhea::Widget
	{
		RECLASS(DockingTabContainer, rhea::Widget, "//rhea/editor/dockingtabcontainer")
	public:
		DockingTabContainer(std::string name, std::string type_name) :
			Widget(name, type_name),
			m_active_index(0),
			m_tab_header(nullptr),
			m_tab_header_title(nullptr),
			m_content_area(nullptr)
		{}

		void ready() override;

		void addTab(const std::string& panel_id, const std::string& title, rhea::Widget* panel);
		void setActiveTab(const std::string& panel_id);
		void setActiveTabIndex(int index);

		int getTabCount() const { return static_cast<int>(m_tabs.size()); }
		const std::string& getActiveTabId() const;

		void onSetPosition() override;
		Vector2 innerSize(Vector2 size_constraints) override;

		const std::string getSelector() override { return "DockTab"; }

	private:
		void updateTabDisplay();
		void createTabHeader();

		struct Tab {
			std::string panel_id;
			std::string title;
			rhea::Widget* panel = nullptr;
		};

		std::vector<Tab> m_tabs;
		int m_active_index;
		rhea::Widget* m_tab_header;
		rhea::Widget* m_content_area;
		rhea::Label* m_tab_header_title;
		bool m_is_ready = false;
		float m_tab_header_height = 30.0f; // Default height for the tab header
	};
}
#endif // !RHEA_GUI_DOCKINGTABCONTAINER_H
