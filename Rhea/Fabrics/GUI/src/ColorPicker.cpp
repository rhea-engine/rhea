#define NOMINMAX
#include <Rhea/GUI/ColorPicker.h>
#include <Rhea/GUI/ColorGradient.h>
#include <Rhea/EventInput.h>
#include <algorithm>
#include <cmath>

namespace rhea
{
    namespace
    {
        float unit(float value) { return std::clamp(value, 0.0f, 1.0f); }

        bool finite(const math::Color& color)
        {
            return std::isfinite(color.r) && std::isfinite(color.g)
                && std::isfinite(color.b) && std::isfinite(color.a);
        }

        void positionHandle(Widget* gradient, Widget* handle, Vector2 normalized)
        {
            if (!gradient || !handle || !gradient->isVisible())
                return;
            const auto size = gradient->getSize();
            const auto marker = handle->getSize();
            const Vector2 offset{
                std::clamp(normalized.x * size.x - marker.x * 0.5f, 0.0f, std::max(0.0f, size.x - marker.x)),
                std::clamp(normalized.y * size.y - marker.y * 0.5f, 0.0f, std::max(0.0f, size.y - marker.y))};
            handle->setPosition(gradient->getScreenPosition() + offset);
        }
    }

    ColorPicker::ColorEvent::ColorEvent(const std::string& name, ColorPicker* source, const math::Color& color)
        : Event(name, source), m_color(color)
    {}

    ColorPicker::ColorPicker(std::string name, std::string type_name)
        : Widget(name, type_name)
    {
        setSelector("ColorPicker");
        m_is_renderable = false;
    }

    void ColorPicker::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
    {
        Widget::setup(app, attributes, values);
        buildSurfaces();
        setShowAlpha(getValue("show_alpha", m_show_alpha).toBool());
        synchronizeWidgets();
    }

    void ColorPicker::buildSurfaces()
    {
        if (m_area.gradient)
            return;

        const auto create = [this](Surface& surface, const char* name, const char* kind,
            const char* selector, const char* handle_selector) {
            surface.gradient = new ColorGradient(name);
            surface.gradient->setup(m_app, {}, {{"kind", kind}});
            surface.gradient->setSelector(selector);
            addChild(surface.gradient);

            surface.handle = new Widget("handle");
            surface.handle->setup(m_app, {}, {});
            surface.handle->setSelector(handle_selector);
            surface.gradient->addChild(surface.handle);

            // A contrasting center is drawn as an ordinary child, so both
            // the marker size and its appearance remain CSS-controlled.
            auto* center = new Widget("center");
            center->setup(m_app, {}, {});
            center->setSelector("ColorPickerHandleCenter");
            surface.handle->addChild(center);
        };
        create(m_area, "area", "saturation_value", "ColorPickerArea", "ColorPickerAreaHandle");
        create(m_hue, "hue", "hue", "ColorPickerHue", "ColorPickerHueHandle");
        create(m_alpha, "alpha", "alpha", "ColorPickerAlpha", "ColorPickerAlphaHandle");
        if (!m_show_alpha)
            m_alpha.gradient->makeInvisible();
    }

    void ColorPicker::setColor(const math::Color& color)
    {
        if (!finite(color) || color == m_color)
            return;
        m_color = color;
        m_active = Control::None;

        // HSV is defined for nonnegative RGB, but finite out-of-range values
        // are retained in the actual color. Only the picker coordinates are derived.
        const math::Color nonnegative(std::max(0.0f, color.r), std::max(0.0f, color.g), std::max(0.0f, color.b));
        auto hsv = nonnegative.toHSV();
        if (hsv.s == 0.0f)
            hsv.h = m_hsv.h; // remember the chosen hue for gray/black
        m_hsv = hsv;
        synchronizeWidgets();
    }

    void ColorPicker::setShowAlpha(bool show)
    {
        if (m_show_alpha == show)
            return;
        if (!show && m_active == Control::Alpha)
            cancelInteraction();
        m_show_alpha = show;
        if (m_alpha.gradient) {
            if (show) m_alpha.gradient->show();
            else m_alpha.gradient->hide();
        }
        if (!show) {
            if (m_keyboard_control == Control::Alpha) m_keyboard_control = Control::Area;
        }
        invalidateLayout();
    }

    void ColorPicker::synchronizeWidgets()
    {
        if (!m_area.gradient)
            return;
        m_area.gradient->setHue(m_hsv.h);
        m_alpha.gradient->setColor(m_color);
        positionHandles();
    }

    Vector2 ColorPicker::innerSize(Vector2 constraints)
    {
        if (!m_area.gradient)
            return {};
        const float width = std::max(0.0f, constraints.x);
        const float height = std::max(0.0f, constraints.y);
        const float gap = m_alignment ? m_alignment->getGap() : 6.0f;

        // Measure the strip dimensions first and reserve their space, then
        // give the remaining area to the two-dimensional selection surface.
        const auto hue = m_hue.gradient->size({width, height});
        const auto alpha = m_show_alpha ? m_alpha.gradient->size({width, height}) : Vector2{};
        m_gap_x = std::clamp(gap, 0.0f, std::max(0.0f, width - hue.x));
        m_gap_y = m_show_alpha ? std::clamp(gap, 0.0f, std::max(0.0f, height - alpha.y)) : 0.0f;
        const auto area = m_area.gradient->size({std::max(0.0f, width - hue.x - m_gap_x), std::max(0.0f, height - alpha.y - m_gap_y)});
        m_hue.gradient->size({hue.x, area.y});
        const float top_width = area.x + m_gap_x + hue.x;
        const auto alpha_size = m_show_alpha ? m_alpha.gradient->size({top_width, alpha.y}) : Vector2{};

        m_area.handle->size(m_area.gradient->getSize());
        m_hue.handle->size(m_hue.gradient->getSize());
        if (m_show_alpha)
            m_alpha.handle->size(m_alpha.gradient->getSize());

        return {top_width, area.y + m_gap_y + alpha_size.y};
    }

    void ColorPicker::onSetPosition()
    {
        if (!m_area.gradient)
            return;
        const Vector2 origin = m_position + m_content_position;
        m_area.gradient->setPosition(origin);
        m_hue.gradient->setPosition(origin + Vector2(m_area.gradient->getOuterSize().x + m_gap_x, 0.0f));
        if (m_show_alpha)
            m_alpha.gradient->setPosition(origin + Vector2(0.0f, m_area.gradient->getOuterSize().y + m_gap_y));
        positionHandles();
    }

    void ColorPicker::positionHandles()
    {
        if (!m_area.gradient)
            return;
        positionHandle(m_area.gradient, m_area.handle, coordinatesFor(Control::Area));
        positionHandle(m_hue.gradient, m_hue.handle, coordinatesFor(Control::Hue));
        if (m_show_alpha)
            positionHandle(m_alpha.gradient, m_alpha.handle, coordinatesFor(Control::Alpha));
    }

    ColorPicker::Control ColorPicker::controlForTarget(Unit* target) const
    {
        for (auto* node = target; node && node != this; node = node->getParent()) {
            if (node == m_area.gradient) return Control::Area;
            if (node == m_hue.gradient) return Control::Hue;
            if (m_show_alpha && node == m_alpha.gradient) return Control::Alpha;
        }
        return Control::None;
    }

    const ColorPicker::Surface* ColorPicker::surfaceFor(Control control) const
    {
        switch (control) {
        case Control::Area: return &m_area;
        case Control::Hue: return &m_hue;
        case Control::Alpha: return m_show_alpha ? &m_alpha : nullptr;
        default: return nullptr;
        }
    }

    Vector2 ColorPicker::coordinatesFor(Control control) const
    {
        switch (control) {
        case Control::Area: return {m_hsv.s, 1.0f - unit(m_hsv.v)};
        case Control::Hue: return {0.5f, unit(m_hsv.h / 360.0f)};
        case Control::Alpha: return {unit(m_color.a), 0.5f};
        default: return {};
        }
    }

    bool ColorPicker::updateAt(Control control, const InputEvent& input)
    {
        const auto* surface = surfaceFor(control);
        if (!surface || !surface->gradient)
            return false;
        const auto size = surface->gradient->getSize();
        if (size.x <= 0.0f || size.y <= 0.0f)
            return false;
        const auto pos = surface->gradient->getScreenPosition();
        const Vector2 cursor{static_cast<float>(input.x), static_cast<float>(input.y)};
        if (cursor != m_press_position)
            m_pointer_moved = true;
        if (m_grabbed_handle && !m_pointer_moved)
            return true;
        return updateFromCoordinates(control, {unit((cursor.x - pos.x - m_pointer_offset.x) / size.x),
            unit((cursor.y - pos.y - m_pointer_offset.y) / size.y)});
    }

    bool ColorPicker::updateFromCoordinates(Control control, Vector2 coordinates)
    {
        const auto before = m_color;
        switch (control) {
        case Control::Area:
            // This is an explicit selection in the SDR area. Hue-only edits
            // and alpha-only edits, in contrast, do not limit HDR intensity.
            if (m_hsv.s != coordinates.x || m_hsv.v != 1.0f - coordinates.y) {
                m_hsv.s = coordinates.x;
                m_hsv.v = 1.0f - coordinates.y;
                m_color = math::Color::fromHSV(m_hsv, m_color.a);
            }
            break;
        case Control::Hue: {
            const float hue = 360.0f * coordinates.y;
            if (m_hsv.h != hue) {
                const bool sameHue = std::abs(m_hsv.h - hue) == 360.0f;
                m_hsv.h = hue;
                if (!sameHue && m_hsv.s != 0.0f && m_hsv.v != 0.0f)
                    m_color = math::Color::fromHSV(m_hsv, m_color.a);
            }
            break;
        }
        case Control::Alpha:
            if (m_show_alpha) m_color.a = coordinates.x;
            break;
        default:
            return false;
        }
        synchronizeWidgets();
        if (m_color != before)
            emitColorEvent("color_changed");
        return true;
    }

    void ColorPicker::emitColorEvent(const char* name)
    {
        ColorEvent event(name, this, m_color);
        bubbleEvent(name, &event);
    }

    bool ColorPicker::onMousePressed(Event* ev, Unit*)
    {
        auto* input = dynamic_cast<EventInput*>(ev);
        const auto control = controlForTarget(ev->getTarget());
        if (!input || !isEnabled() || !input->isMousePressed(MouseButton::Left) || control == Control::None)
            return false;
        m_start_color = m_color;
        m_start_hsv = m_hsv;
        m_active = m_keyboard_control = control;
        m_press_position = {static_cast<float>(input->getEvent().x), static_cast<float>(input->getEvent().y)};
        m_pointer_offset = {};
        m_pointer_moved = false;
        m_grabbed_handle = false;
        const auto* surface = surfaceFor(control);
        for (auto* target = ev->getTarget(); target && target != surface->gradient; target = target->getParent()) {
            if (target == surface->handle) {
                m_grabbed_handle = true;
                // A marker is kept inside the track at its extremes, so its
                // visual center is not always the exact logical selection.
                const auto normalized = coordinatesFor(control);
                const auto size = surface->gradient->getSize();
                const auto logical = surface->gradient->getScreenPosition() + Vector2(normalized.x * size.x, normalized.y * size.y);
                m_pointer_offset = m_press_position - logical;
                break;
            }
        }
        ev->stopPropagation();
        updateAt(control, input->getEvent());
        return true;
    }

    bool ColorPicker::onDragStart(Event* ev, Unit* sender)
    {
        return onDragMove(ev, sender);
    }

    bool ColorPicker::onDragMove(Event* ev, Unit*)
    {
        auto* input = dynamic_cast<EventInput*>(ev);
        if (!input || m_active == Control::None)
            return false;
        ev->stopPropagation();
        if (isEnabled())
            updateAt(m_active, input->getEvent());
        return true;
    }

    bool ColorPicker::onMouseReleased(Event* ev, Unit*)
    {
        auto* input = dynamic_cast<EventInput*>(ev);
        if (!input || !input->isMouseReleased(MouseButton::Left) || m_active == Control::None)
            return false;
        ev->stopPropagation();
        if (isEnabled()) {
            updateAt(m_active, input->getEvent());
            if (m_active != Control::None) {
                m_active = Control::None;
                if (m_color != m_start_color) {
                    emitColorEvent("color_committed");
                    return true;
                }
            }
        }
        if (m_active != Control::None)
            cancelInteraction();
        return true;
    }

    bool ColorPicker::onMouseClicked(Event* ev, Unit*)
    {
        // GUIController dispatches click after release, even after a drag.
        // The release already committed the gesture.
        auto* input = dynamic_cast<EventInput*>(ev);
        if (!input || !input->isMouseReleased(MouseButton::Left) || controlForTarget(ev->getTarget()) == Control::None)
            return false;
        ev->stopPropagation();
        return true;
    }

    bool ColorPicker::onDragEnd(Event* ev, Unit* sender)
    {
        if (m_active != Control::None)
            return onMouseReleased(ev, sender);
        // Normal mouse release came first; consume the remaining drag event.
        return onMouseClicked(ev, sender);
    }

    bool ColorPicker::onFocusLost(Event*, Unit*)
    {
        cancelInteraction();
        return false;
    }

    void ColorPicker::hide()
    {
        cancelInteraction();
        Widget::hide();
    }

    void ColorPicker::cancelInteraction()
    {
        if (m_active == Control::None)
            return;
        m_active = Control::None;
        const bool changed = m_color != m_start_color;
        m_color = m_start_color;
        m_hsv = m_start_hsv;
        synchronizeWidgets();
        if (changed)
            emitColorEvent("color_changed");
    }

    bool ColorPicker::onKeyPressed(Event* ev, Unit*)
    {
        const auto* input = dynamic_cast<EventInput*>(ev);
        if (!input || !isEnabled() || m_active != Control::None)
            return false;
        const auto& key = input->getEvent();
        if (key.modifiers.ctrl || key.modifiers.alt)
            return false;
        const float step = key.modifiers.shift ? 0.1f : 0.01f;
        const float dx = key.key == Key::Right ? step : key.key == Key::Left ? -step : 0.0f;
        const float dy = key.key == Key::Down ? step : key.key == Key::Up ? -step : 0.0f;
        if (dx == 0.0f && dy == 0.0f)
            return false;
        Vector2 coordinates;
        switch (m_keyboard_control) {
        case Control::Area: coordinates = {unit(m_hsv.s + dx), unit(1.0f - unit(m_hsv.v) + dy)}; break;
        case Control::Hue: coordinates = {0.5f, unit(m_hsv.h / 360.0f + dx + dy)}; break;
        case Control::Alpha: coordinates = {unit(m_color.a + dx - dy), 0.5f}; break;
        default: return false;
        }
        ev->stopPropagation();
        const auto before = m_color;
        updateFromCoordinates(m_keyboard_control, coordinates);
        if (m_color != before)
            emitColorEvent("color_committed");
        return true;
    }
}
