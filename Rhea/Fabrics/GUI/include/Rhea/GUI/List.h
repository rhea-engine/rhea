/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GUI_LIST_H
#define RHEA_GUI_LIST_H

#include "Widget.h"
#include "Label.h"
#include "ListItem.h"
#include <Rhea/UnitTree.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace rhea
{
	struct ListItemData
	{
		std::string value;
		std::unordered_map<std::string, Variant> fields;
	};

	class ListWidget : public Widget
	{
		MECLASS(ListWidget, Widget)
	public:
		ListWidget(std::string path_name) :
			ListWidget(path_name, "//meworla/gui/list")
		{}
		ListWidget(std::string path_name, std::string type_name) :
			m_data_binding({nullptr, std::string("")}),
			m_selected_item(nullptr),
			Widget(path_name, type_name)
		{}

		void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);

		void addItem(const ListItemData& data);

		// Replace all items, preserving selection by value.
		// Values should be unique and stable.
		// Emits selection_changed if the selected value disappears.
		void setItems(const std::vector<ListItemData>& items);

		void addItem(std::string text, std::string value);

		using ItemContentFactory = std::function<void(ListWidgetItem& item, const ListItemData& data)>;
		void setItemContentFactory(ItemContentFactory factory) { m_item_content_factory = factory; }

		// Select an existing item by value, without moving keyboard focus.
		bool selectValue(const std::string& value);

		// clear the list
		void clear();

		void ready();

		// frame handler
		void onFrame(float delta);
		void pollData();

		// list item selected
		bool onItemSelected(Event* ev, Unit* unit);
		// handle action event
		bool onItemActivated(Event* ev, Unit* unit);
		// handle click event
		bool onItemClicked(Event* ev, Unit* unit);
		
		// move the current position
		void onSetPosition();

		// recalculate my size
		Vector2 innerSize(Vector2 size_constraints);

		// input handling
		bool onFocusGained(Event* ev, Unit* unit) override;
		bool onFocusLost(Event* ev, Unit* unit) override;
		bool onKeyPressed(Event* ev, Unit* unit) override;

		virtual bool isFocusable() const override { return true; }

		// styling
		const std::string getSelector() { return "List"; }

	protected:
		void moveActive(int direction);
		void selectItem(ListWidgetItem* item, bool notify = true);
		void notifySelectionChanged();
		UnitTree::Binding m_data_binding;
		std::vector<ListWidgetItem*> m_list_items; // list item
		ListWidgetItem* m_selected_item; // currently selected item

		ItemContentFactory m_item_content_factory = nullptr;
	};
}

#endif // !RHEA_GUI_LIST_H
