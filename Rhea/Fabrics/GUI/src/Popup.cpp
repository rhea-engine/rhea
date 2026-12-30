#define NOMINMAX
#include <Rhea/GUI/Popup.h>
#include <algorithm>

namespace rhea
{
    void Popup::setAnchorRect(Vector2 position, Vector2 size)
    {
        if (m_anchor_pos == position && m_anchor_size == size)
            return;

        m_anchor_pos = position;
        m_anchor_size = size;

        invalidateLayout();
    }

    void Popup::onSetPosition()
    {
        auto* parent = doCast<Widget>(m_parent);

        if (parent)
        {
            const Vector2 parent_pos = parent->getScreenPosition();

            const Vector2 parent_size = parent->getSize();

            constexpr float spacing = 2.0f;

            const float right = parent_pos.x + parent_size.x;
            const float bottom = parent_pos.y + parent_size.y;

            // Default: below the anchor.
            float x = m_anchor_pos.x;
            float y = m_anchor_pos.y + m_anchor_size.y + spacing;

            // Open above if there is insufficient space below.
            if (y + m_size.y > bottom)
            {
                y = m_anchor_pos.y - m_size.y - spacing;
            }

            // Keep the popup within the parent bounds.
            x = std::clamp(
                x,
                parent_pos.x,
                std::max(parent_pos.x, right - m_size.x)
            );

            y = std::clamp(
                y,
                parent_pos.y,
                std::max(parent_pos.y, bottom - m_size.y)
            );

            m_position = Vector2(x, y);
            computeClipping();
        }

        Widget::onSetPosition();
    }
}