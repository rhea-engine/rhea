/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#define NOMINMAX
#include <Rhea/GUI/DockingSplitContainer.h>
#include <Psio/Log.h>
#include <Rhea/Input/InputEvent.h>
#include <Rhea/EventInput.h>

namespace rhea
{
	void DockingSplitContainer::setFirstChild(rhea::Widget* child)
	{
		if (m_first_child == child) {
			return; // No change, do nothing
		}
		if (m_first_child) {
			m_first_child->detachFromParent();
		}
		m_first_child = child;
		if (child) {
			addChild(child);
		}
	}

	void DockingSplitContainer::setSecondChild(rhea::Widget* child)
	{
		if (m_second_child == child) {
			return; // No change, do nothing
		}
		if (m_second_child) {
			m_second_child->detachFromParent();
		}
		m_second_child = child;
		if (child) {
			addChild(child);
		}
	}

	void DockingSplitContainer::ready()
	{
		rhea::Widget::ready();
	}

	Vector2 DockingSplitContainer::innerSize(Vector2 size_constraints)
	{
		if (!m_first_child || !m_second_child) {
			return Vector2(0.0f, 0.0f);
		}

		Vector2 innerSize(0.0f, 0.0f);
		float first_size = 0.0f;
		float second_size = 0.0f;

		if (m_orientation == DockNode::Orientation::Horizontal) {
			// Horizontal split: divide width
			float total_width = size_constraints.x;
			if (m_split_mode == SplitMode::Gap) {
				total_width -= m_split_gap;
			}

			switch (m_sizing.mode) {
			case SplitSizing::Mode::FirstFixed:
				first_size = std::max((float)m_sizing.minFirst, std::min((float)m_sizing.fixedPixels, total_width - (float)m_sizing.minSecond));
				second_size = total_width - first_size;
				break;
			case SplitSizing::Mode::SecondFixed:
				second_size = std::max((float)m_sizing.minSecond, std::min((float)m_sizing.fixedPixels, total_width - (float)m_sizing.minFirst));
				first_size = total_width - second_size;
				break;
			case SplitSizing::Mode::Ratio:
			default:
				first_size = total_width * m_sizing.ratio;
				first_size = std::max((float)m_sizing.minFirst, std::min(first_size, total_width - (float)m_sizing.minSecond));
				second_size = total_width - first_size;
				break;
			}
			m_first_child->setSize({ first_size, size_constraints.y });
			m_first_child->size({ first_size, size_constraints.y });
			m_second_child->setSize({ second_size, size_constraints.y });
			m_second_child->size({ second_size, size_constraints.y });
		}
		else {
			// Vertical split: divide height
			float total_height = size_constraints.y;
			if (m_split_mode == SplitMode::Gap) {
				total_height -= m_split_gap;
			}

			switch (m_sizing.mode) {
			case SplitSizing::Mode::FirstFixed:
				first_size = std::max((float)m_sizing.minFirst, std::min((float)m_sizing.fixedPixels, total_height - (float)m_sizing.minSecond));
				second_size = total_height - first_size;
				break;
			case SplitSizing::Mode::SecondFixed:
				second_size = std::max((float)m_sizing.minSecond, std::min((float)m_sizing.fixedPixels, total_height - (float)m_sizing.minFirst));
				first_size = total_height - second_size;
				break;
			case SplitSizing::Mode::Ratio:
			default:
				first_size = total_height * m_sizing.ratio;
				first_size = std::max((float)m_sizing.minFirst, std::min(first_size, total_height - (float)m_sizing.minSecond));
				second_size = total_height - first_size;
				break;
			}
			m_first_child->setSize({ size_constraints.x, first_size });
			m_first_child->size({ size_constraints.x, first_size });
			m_second_child->setSize({ size_constraints.x, second_size });
			m_second_child->size({ size_constraints.x, second_size });
		}
		return size_constraints;
	}


	void DockingSplitContainer::onSetPosition()
	{
		if (!m_first_child || !m_second_child) {
			return;
		}

		Vector2 cur_position = m_position + m_content_position;

		if (m_orientation == DockNode::Orientation::Horizontal) {
			// Horizontal split: divide width
			Vector2 first_size_vec = m_first_child->getSize();
			m_first_child->setPosition(cur_position + Vector2(0.0f, 0.0f));
			if (m_split_mode == SplitMode::Gap) {
				m_second_child->setPosition(cur_position + Vector2(first_size_vec.x + m_split_gap, 0.0f));
			}
			else {
				m_second_child->setPosition(cur_position + Vector2(first_size_vec.x, 0.0f));
			}
		}
		else {
			// Vertical split: divide height
			Vector2 first_size_vec = m_first_child->getSize();

			m_first_child->setPosition(cur_position + Vector2(0.0f, 0.0f));
			if (m_split_mode == SplitMode::Gap) {
				m_second_child->setPosition(cur_position + Vector2(0.0f, first_size_vec.y + m_split_gap));
			}
			else {
				m_second_child->setPosition(cur_position + Vector2(0.0f, first_size_vec.y));
			}
		}
	}

	MouseCursor DockingSplitContainer::getMouseCursor(const InputEvent& e) const
	{
		if (m_first_child && m_second_child) {
			Vector2 mouse_pos;
			mouse_pos.x = (float)e.x;
			mouse_pos.y = (float)e.y;
			if (m_split_mode == SplitMode::Gap && isOverSplitLine(mouse_pos, m_position + m_first_child->getSize())) {
				if (m_orientation == DockNode::Orientation::Horizontal) {
					return MouseCursor::ResizeHorizontal;
				}
				else {
					return MouseCursor::ResizeVertical;
				}
			}
		}
		return MouseCursor::Default;
	}

	bool DockingSplitContainer::isOverSplitLine(const Vector2& mouse_pos, Vector2 split_line_pos, float threshold) const
	{
		if (m_orientation == DockNode::Orientation::Horizontal) {
			// adjust for gap if in gap mode
			if (m_split_mode == SplitMode::Gap)
				split_line_pos.x += m_split_gap / 2.0f;
			return std::abs(mouse_pos.x - split_line_pos.x) < threshold;
		}
		else {
			// adjust for gap if in gap mode
			if (m_split_mode == SplitMode::Gap)
				split_line_pos.y += m_split_gap / 2.0f;
			return std::abs(mouse_pos.y - split_line_pos.y) < threshold;
		}
	}

	bool DockingSplitContainer::onDragStart(Event* ev, Unit* sender) {
		EventInput* input = static_cast<EventInput*>(ev);
		ev->stopPropagation();
		float mouse_x = input->getEvent().x;
		float mouse_y = input->getEvent().y;

		if (m_first_child && m_second_child) {
			if (!isOverSplitLine(Vector2(mouse_x, mouse_y), m_position + m_first_child->getSize())) {
				return false;
			}
			m_dragging = true;
			if (m_orientation == DockNode::Orientation::Horizontal) {
				m_drag_offset = mouse_x - (m_position.x + m_first_child->getSize().x);
			} else {
				m_drag_offset = mouse_y - (m_position.y + m_first_child->getSize().y);
			}
			return true;
		}
		return false;
	}

	bool DockingSplitContainer::onDragMove(Event* ev, Unit* sender) {
		if (!m_dragging) return false;
		
		ev->stopPropagation();

		if (m_orientation == DockNode::Orientation::Horizontal) {
			EventInput* input = static_cast<EventInput*>(ev);
			float mouse_x = input->getEvent().x;

			float first_x = m_first_child->getSize().x;
			float second_x = m_second_child->getSize().x;

			float delta = mouse_x - (m_position.x + first_x + m_drag_offset);

			first_x += delta;
			if (m_sizing.mode == SplitSizing::Mode::FirstFixed) {
				float new_first = first_x + delta;
				float max_first = m_size.x - m_sizing.minSecond;

				m_sizing.fixedPixels = std::max(
					(float)m_sizing.minFirst,
					std::min(new_first, max_first)
				);
			}
			else if (m_sizing.mode == SplitSizing::Mode::SecondFixed) {
				float new_second = second_x - delta;
				float max_second = m_size.x - m_sizing.minFirst;

				m_sizing.fixedPixels = std::max(
					(float)m_sizing.minSecond,
					std::min(new_second, max_second)
				);
			}
			else {
				float new_first = first_x + delta;
				float max_first = m_size.x - m_sizing.minSecond;

				new_first = std::max(
					(float)m_sizing.minFirst,
					std::min(new_first, max_first)
				);

				m_sizing.ratio = new_first / m_size.x;
			}
			invalidateLayout();
			return true;
		}
		else {
			EventInput* input = static_cast<EventInput*>(ev);
			float mouse_y = input->getEvent().y;
			
			float first_y = m_first_child->getSize().y;
			float second_y = m_second_child->getSize().y;

			float delta = mouse_y - (m_position.y + first_y + m_drag_offset);

			first_y += delta;
			if (m_sizing.mode == SplitSizing::Mode::FirstFixed) {
				float new_first = first_y + delta;
				float max_first = m_size.y - m_sizing.minSecond;

				m_sizing.fixedPixels = std::max(
					(float)m_sizing.minFirst,
					std::min(new_first, max_first)
				);
			}
			else if (m_sizing.mode == SplitSizing::Mode::SecondFixed) {
				float new_second = second_y - delta;
				float max_second = m_size.y - m_sizing.minFirst;

				m_sizing.fixedPixels = std::max(
					(float)m_sizing.minSecond,
					std::min(new_second, max_second)
				);
			}
			else {
				float new_first = first_y + delta;
				float max_first = m_size.y - m_sizing.minSecond;

				new_first = std::max(
					(float)m_sizing.minFirst,
					std::min(new_first, max_first)
				);

				m_sizing.ratio = new_first / m_size.y;
			}
			invalidateLayout();
			return true;
		}
	}

	bool DockingSplitContainer::onDragEnd(Event* ev, Unit* sender) {
		if (m_dragging) {
			ev->stopPropagation();
			m_dragging = false;
			return true;
		}
		return false;
	}
}