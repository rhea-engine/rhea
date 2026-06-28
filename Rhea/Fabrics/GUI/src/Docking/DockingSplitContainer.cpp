/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */
#include <Rhea/GUI/DockingSplitContainer.h>
#include <Psio/Log.h>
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
			m_second_child->setPosition(cur_position + Vector2(first_size_vec.x, 0.0f));
		}
		else {
			// Vertical split: divide height
			Vector2 first_size_vec = m_first_child->getSize();

			m_first_child->setPosition(cur_position + Vector2(0.0f, 0.0f));
			m_second_child->setPosition(cur_position + Vector2(0.0f, first_size_vec.y));
		}
	}
}