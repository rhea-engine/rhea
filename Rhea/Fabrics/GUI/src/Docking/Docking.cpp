/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <Rhea/GUI/Docking.h>
#include <Rhea/GUI/DockingArea.h>
#include <Rhea/GUI/DockingSplitContainer.h>
#include <Rhea/GUI/DockingTabContainer.h>

namespace rhea
{
	void DockNode::_registerDocking()
	{
		DockingArea::_register_DockingArea();
		DockingTabContainer::_register_DockingTabContainer();
		DockingSplitContainer::_register_DockingSplitContainer();
	}
}