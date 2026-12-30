#pragma once

#include <Rhea/GUI/Widget.h>

namespace rhea
{
    class ColorGradient;

    // A reusable graphical RGBA editor. It owns no document or popup state.
    class ColorPicker : public Widget
    {
        RECLASS(ColorPicker, Widget, "//meworla/gui/colorpicker")
    public:
        class ColorEvent : public Event
        {
        public:
            ColorEvent(const std::string& name, ColorPicker* source, const math::Color& color);
            const math::Color& getColor() const { return m_color; }
        private:
            math::Color m_color;
        };

        ColorPicker(std::string name, std::string type_name);
        void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values) override;

        // Programmatic synchronization never emits color_changed/color_committed.
        // Finite HDR colors are kept verbatim until an applicable user edit.
        void setColor(const math::Color& color);
        math::Color getColor() const { return m_color; }
        void setShowAlpha(bool show);
        bool getShowAlpha() const { return m_show_alpha; }

        bool isFocusable() const override { return isEnabled(); }
        Vector2 innerSize(Vector2 constraints) override;
        void onSetPosition() override;
        void hide() override;

    protected:
        bool onMousePressed(Event* ev, Unit* sender) override;
        bool onMouseReleased(Event* ev, Unit* sender) override;
        bool onMouseClicked(Event* ev, Unit* sender) override;
        bool onDragStart(Event* ev, Unit* sender) override;
        bool onDragMove(Event* ev, Unit* sender) override;
        bool onDragEnd(Event* ev, Unit* sender) override;
        bool onFocusLost(Event* ev, Unit* sender) override;
        bool onKeyPressed(Event* ev, Unit* sender) override;

    private:
        enum class Control { None, Area, Hue, Alpha };
        struct Surface {
            ColorGradient* gradient = nullptr;
            Widget* handle = nullptr;
        };

        void buildSurfaces();
        void synchronizeWidgets();
        void positionHandles();
        Control controlForTarget(Unit* target) const;
        const Surface* surfaceFor(Control control) const;
        Vector2 coordinatesFor(Control control) const;
        bool updateAt(Control control, const InputEvent& input);
        bool updateFromCoordinates(Control control, Vector2 coordinates);
        void cancelInteraction();
        void emitColorEvent(const char* name);

        Surface m_area, m_hue, m_alpha;
        math::Color m_color = math::Color::WHITE;
        math::HSV m_hsv{0.0f, 0.0f, 1.0f};
        bool m_show_alpha = true;
        Control m_active = Control::None;
        Control m_keyboard_control = Control::Area;
        math::Color m_start_color;
        math::HSV m_start_hsv;
        Vector2 m_pointer_offset;
        Vector2 m_press_position;
        bool m_grabbed_handle = false;
        bool m_pointer_moved = false;
        float m_gap_x = 0.0f;
        float m_gap_y = 0.0f;
    };
}
