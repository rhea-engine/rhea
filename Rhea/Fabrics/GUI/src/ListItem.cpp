/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/ListItem.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Psio/Input/Keyboard.h>
#include <Rhea/EventInput.h>

namespace rhea 
{
	void ListWidgetItem::createDefaultContent()
	{
		if (hasSlotContent("content"))
			return;

		emplaceContent<Label>("label", "content", {}, {
			{ "text", getValueString("text") },
			{ "fillwidth", true },
			{ "padding", getValue("padding", 5.0f) }
			});
	}

	bool ListWidgetItem::onMousePressed(Event* ev, Unit* unit)
	{
		// consume the mouse event
		ev->stopPropagation();

		// send selected event
		Event my_ev = Event("selected", this);
		bubbleEvent("selected", &my_ev);		
		return false;
	}

	bool ListWidgetItem::onMouseClicked(Event* ev, Unit* unit)
	{
		// consume the mouse event
		ev->stopPropagation();		
		// send clicked event
		Event my_ev = Event("clicked", this);
		bubbleEvent("clicked", &my_ev);
		return false;
	}

	bool ListWidgetItem::onMouseDoubleClicked(Event* ev, Unit* unit)
	{
		ev->stopPropagation();

		Event activated_event("activated", this);
		bubbleEvent("activated", &activated_event);
		return true;
	}
}
