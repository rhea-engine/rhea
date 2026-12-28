/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/List.h>
#include <Rhea/GUI/ListItem.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Psio/Input/Keyboard.h>
#include <Rhea/EventInput.h>
#include <algorithm>

namespace rhea
{
	void rhea::ListWidget::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		Widget::setup(app, attributes, values);		
	}

	void ListWidget::addItem(const ListItemData& data)
	{
		std::unordered_map<std::string, std::string> attributes;
		std::unordered_map<std::string, Variant> values;
		values["padding"] = getValue("item_padding", 0.0f);
		values["value"] = data.value;
		values["fillwidth"] = true;
		if (auto it = data.fields.find("content"); it != data.fields.end()) {
			values["text"] = it->second;
		}
		auto* item = m_app->getUnitTree()->createUnit<ListWidgetItem>(
			"child_" + std::to_string(1 + m_list_items.size()),
			attributes,
			values
		); 
		if (!item)
			return;

		if (!addChild(item)) {
			item->destroy();
			return;
		}

		m_list_items.push_back(item);
		if (m_item_content_factory) {
			// call the content factory to populate the item
			m_item_content_factory(*item, data);
		}
		item->ready();
		invalidateLayout();
	}

	void rhea::ListWidget::setItems(const std::vector<ListItemData>& items)
	{
		const bool had_selection = m_selected_item != nullptr;
		const std::string selected_value = had_selection ? m_selected_item->getValueString("value") : std::string{};

		clear();
		for (const auto& item : items) {
			addItem(item);
		}

		if (!had_selection)
			return;

		for (auto* item : m_list_items)
		{
			if (item->getValueString("value") == selected_value)
			{
				selectItem(item, false);
				return;
			}
		}

		// The previously selected value no longer exists.
		notifySelectionChanged();
	}

	void ListWidget::addItem(std::string text, std::string value)
	{
		ListItemData data;

		data.value = value;
		data.fields["content"] = text;

		addItem(data);
	}

	void ListWidget::clear()
	{
		// iterate over children and delete all listwidgetitems
		std::vector<ListWidgetItem*> to_del;
		for (auto it = m_children.begin(); it != m_children.end(); ++it) {
			ListWidgetItem* w = doCast<ListWidgetItem>(it->second);
			if (w) {
				to_del.push_back(w);
			}
		}

		// clear cache
		m_list_items.clear();
		m_selected_item = nullptr;

		for (ListWidgetItem* w : to_del) {
			removeChild(w);
			Event e("scene_leave", w);
			bubbleEvent("scene_leave", &e);
			w->destroy();
		}

		invalidateLayout();
	}

	void ListWidget::ready()
	{
		Widget::ready();

		// check if we have a data binding
		if (m_values["data"] != Variant()) {
			m_data_binding = m_app->getUnitTree()->getBinding(m_values["data"].toString(), m_attributes["basepath"]);

			// fill the list once
			if (m_data_binding.target) {
				pollData();
			}
		}

		registerEventHandler("selected", this, std::bind(&ListWidget::onItemSelected, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("activated", this, std::bind(&ListWidget::onItemActivated, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("clicked", this, std::bind(&ListWidget::onItemClicked, this, std::placeholders::_1, std::placeholders::_2));
	}

	void ListWidget::onFrame(float delta)
	{
		// rebuild item list
		if (m_data_binding.target) {
			pollData();
		}
	}

	// this polls the bound data
	// change is detected by comparing the value
	// if at least one value is not the same rebuild the list
	// all children are deleted and the list is created from scratch
	void ListWidget::pollData()
	{
		if (!m_data_binding.target)
			return;

		Variant items = m_data_binding.target->getValue(m_data_binding.value);
		if (!items.isArray())
			return;

		// Check whether the bound values have changed.
		const auto count = static_cast<size_t>(items.length());
		bool changed = m_list_items.size() != count;
		if (!changed) {
			for (size_t i = 0; i < count; ++i) {
				if (m_list_items[i]->getValueString("value") !=	items[static_cast<int>(i)].toString())
				{
					changed = true;
					break;
				}
			}
		}
		if (!changed)
			return;
		
		// Convert bound values to ListItemData.
		std::vector<ListItemData> item_data;
		item_data.reserve(count);

		for (size_t i = 0; i < count; ++i) {
			const auto value = items[static_cast<int>(i)].toString();
			item_data.push_back({ value,{ { "content", value } } });
		}

		setItems(item_data);
	}

	bool ListWidget::selectValue(const std::string& value)
	{
		for (auto* item : m_list_items) {
			if (item->getValueString("value") == value) {
				selectItem(item);
				return true;
			}
		}
		return false;
	}

	void ListWidget::selectItem(ListWidgetItem* item, bool notify)
	{
		if (item == m_selected_item)
			return;

		if (m_selected_item) {
			m_selected_item->setWidgetState(Widget::WidgetState::kFocus, false);
			m_selected_item->setWidgetState(Widget::WidgetState::kSelected, false);
		}
		m_selected_item = item;

		if (item) {
			item->setWidgetState(WidgetState::kSelected, true);
			item->setWidgetState(WidgetState::kFocus, hasFocus());
		}
		invalidateLayout();

		if (notify)
			notifySelectionChanged();
	}

	bool ListWidget::onItemSelected(Event* ev, Unit* unit)
	{
		auto* item = doCast<ListWidgetItem>(ev->getTarget());

		if (!item || item->getParent() != this)
			return false;

		ev->stopPropagation();
		selectItem(item);
		return false;
	}

	bool ListWidget::onItemActivated(Event* ev, Unit* unit)
	{
		auto* item = doCast<ListWidgetItem>(ev->getTarget());

		if (!item || item->getParent() != this)
			return false;

		ev->stopPropagation();

		Event my_ev = Event("item_activated", item);
		sendEvent("item_activated", &my_ev);

		if (!my_ev.isPropagationStopped() && m_values.find("onActivated") != m_values.end()) {
			sendBoundEvent(m_values["onActivated"].toString(), &my_ev);
		}

		if (!my_ev.isPropagationStopped() && m_values.find("action") != m_values.end()) {
			sendEvent(m_values["action"].toString(), &my_ev);
		}
		return false;
	}

	bool ListWidget::onItemClicked(Event* ev, Unit* unit)
	{
		auto* item = doCast<ListWidgetItem>(ev->getTarget());

		if (!item || item->getParent() != this)
			return false;

		ev->stopPropagation();

		Event click_ev = Event("item_clicked", item);
		sendEvent("item_clicked", &click_ev);

		if (!click_ev.isPropagationStopped() && m_values.find("onClicked") != m_values.end()) {
			sendBoundEvent(m_values["onClicked"].toString(), &click_ev);
		}

		return false;
	}

	void ListWidget::onSetPosition()
	{
		m_cur_position = m_position + m_content_position;

		Vector2 child_position = m_position + m_content_position;
		for (auto it = m_list_items.begin(); it != m_list_items.end(); ++it) {
			Widget* w = doCast<Widget>(*it);
			if (w) {
				w->setPosition(child_position);
				child_position.y += w->H();
			}
		}
	}

	// the list widget inner size is the max width of its children
	// and the sum of its childrens heights
	Vector2 ListWidget::innerSize(Vector2 size_constraints)
	{
		Vector2 innerSize(0.0f, 0.0f);

		for (auto it = m_children.begin(); it != m_children.end(); ++it) {
			ListWidgetItem* li = doCast<ListWidgetItem>(it->second);
			if (li) {
				Vector2 child_size = li->size(size_constraints);
				if (child_size.x > innerSize.x)
					innerSize.x = child_size.x;
				innerSize.y += child_size.y;
			}
		}
		return innerSize;
	}

	bool ListWidget::onFocusGained(Event* ev, Unit* unit)
	{
		Widget::onFocusGained(ev, unit);
		if (m_selected_item) {
			m_selected_item->setWidgetState(Widget::WidgetState::kFocus, true);
			invalidateLayout();
		}
		return true;
	}

	bool ListWidget::onFocusLost(Event* ev, Unit* unit)
	{
		Widget::onFocusLost(ev, unit);
		if (m_selected_item) {
			m_selected_item->setWidgetState(Widget::WidgetState::kFocus, false);
			invalidateLayout();
		}
		return true;
	}

	bool ListWidget::onKeyPressed(Event* ev, Unit* unit)
	{
		if (!hasFocus())
			return false;

		EventInput* inputEv = dynamic_cast<EventInput*>(ev);
		if (!inputEv)
			return false;
		InputEvent e = inputEv->getEvent();

		switch (e.key) {
		case Key::Up:
		
			ev->stopPropagation();			
			moveActive(-1);			
			return true;
		
		case Key::Down:
		
			ev->stopPropagation();		
			moveActive(1);			
			return true;
		
		case Key::Enter:
		case Key::Space:
		{
			ev->stopPropagation();
			if (m_selected_item) {
				// send activated event
				Event my_ev = Event("activated", m_selected_item);
				onItemActivated(&my_ev, m_selected_item);
			}
			return true;
		}
		default:
			return false;
		}
	}

	void ListWidget::moveActive(int direction)
	{
		if (m_list_items.empty())
			return;
		
		int current_index = -1;
		if (m_selected_item) {
			auto it = std::find(m_list_items.begin(), m_list_items.end(), m_selected_item);
			if (it != m_list_items.end()) {
				current_index = static_cast<int>(std::distance(m_list_items.begin(), it));
			}
		}
		
		int new_index = current_index + direction;
		
		// Clamp: Keep within bounds
		if (new_index < 0) {
			new_index = 0;  // Stay at the first element
		}
		else if (new_index >= static_cast<int>(m_list_items.size())) {
			new_index = static_cast<int>(m_list_items.size()) - 1;  // Stay at the last element
		}
		
		selectItem(m_list_items[new_index]);	
	}

	void ListWidget::notifySelectionChanged()
	{
		Event change_ev("selection_changed", m_selected_item);
		sendEvent("selection_changed", &change_ev);

		if (!change_ev.isPropagationStopped() &&
			m_values.find("onSelected") != m_values.end())
		{
			sendBoundEvent(
				m_values["onSelected"].toString(),
				&change_ev);
		}
	}
}
