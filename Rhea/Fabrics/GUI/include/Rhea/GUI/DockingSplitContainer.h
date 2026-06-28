/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#ifndef RHEA_GUI_DOCKINGSPLITCONTAINER_H
#define RHEA_GUI_DOCKINGSPLITCONTAINER_H

#include <Rhea/GUI/Widget.h>
#include <Rhea/GUI/Docking.h>

namespace rhea
{

	class DockingSplitContainer : public rhea::Widget
	{
		RECLASS(DockingSplitContainer, rhea::Widget, "//rhea/editor/dockingsplitcontainer")
	public:
		DockingSplitContainer(std::string name, std::string type_name) :
			Widget(name, type_name),
			m_orientation(DockNode::Orientation::Horizontal),
			m_first_child(nullptr),
			m_second_child(nullptr)
		{}

		void setOrientation(DockNode::Orientation orientation) { m_orientation = orientation; }
		void setSizing(const SplitSizing& sizing) { m_sizing = sizing; }

		void setFirstChild(rhea::Widget* child);
		void setSecondChild(rhea::Widget* child);

		void ready() override;
		Vector2 innerSize(Vector2 size_constraints) override;

		void onSetPosition() override;

		const std::string getSelector() override { return "DockSplit"; }

	private:
		DockNode::Orientation m_orientation;
		SplitSizing m_sizing;
		rhea::Widget* m_first_child;
		rhea::Widget* m_second_child;
	};
}
#endif // !RHEA_GUI_DOCKINGSPLITCONTAINER_H
