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
			m_second_child(nullptr),
			m_split_mode(SplitMode::Gap)
		{}

		void setOrientation(DockNode::Orientation orientation) { m_orientation = orientation; }
		void setSizing(const SplitSizing& sizing) { m_sizing = sizing; }

		void setFirstChild(rhea::Widget* child);
		void setSecondChild(rhea::Widget* child);

		void ready() override;
		Vector2 innerSize(Vector2 size_constraints) override;

		void onSetPosition() override;

		const std::string getSelector() override { return "DockSplit"; }

		void setSplitMode(SplitMode mode) { m_split_mode = mode; }

		bool onDragStart(Event* ev, Unit* u) override;
		bool onDragMove(Event* ev, Unit* u) override;
		bool onDragEnd(Event* ev, Unit* u) override;

		MouseCursor getMouseCursor(const InputEvent& e) const override;
		bool isOverSplitLine(const Vector2& mouse_pos, Vector2& split_line_pos, float threshold = 5.0f) const;

	private:
		DockNode::Orientation m_orientation;
		SplitSizing m_sizing;
		rhea::Widget* m_first_child;
		rhea::Widget* m_second_child;
		SplitMode m_split_mode;
		float m_split_gap = 6.0f;
		bool m_dragging = false;
		float m_drag_offset = 0.0f;
	};
}
#endif // !RHEA_GUI_DOCKINGSPLITCONTAINER_H
