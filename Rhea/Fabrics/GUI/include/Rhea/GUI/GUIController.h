/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GUI_CONTROLLER_H
#define RHEA_GUI_CONTROLLER_H

#include "Widget.h"
#include "Styles/StyleEngine.h"

namespace rhea
{
	class Dialog;
	class Font;
	class Popup;

	class GUIController : public Widget
	{
		RECLASS(GUIController, Widget, "//meworla/mwgui/controller")
	public:
		GUIController(std::string name, std::string type_name) :	
			m_target(nullptr),
			m_captured(nullptr),
			m_pressed(nullptr),
			m_dragging(false),
			m_drag_widget(nullptr),
			m_mx(0),
			m_my(0),
			m_need_resize(false),
			Widget(name, type_name)
		{}

		// setup from strings
		void setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values);
		static void initializeType(simpleparser::Type* type);

		// ready event handler
		void ready();

		// viewport size event handler
		bool onViewportSize(Event* ev, Unit* unit) override;

		// show event handler
		bool onShow(Event* ev, Unit* unit);

		// hide event handler
		bool onHide(Event* ev, Unit* unit);

		// input event handler
		bool onInput(Event* ev, Unit* unit);
		
		// active top-level widget
		void activateDialog(Widget* w);

		// finish editing the currently focused widget, if any
		bool finishEditing() override;

		// open a dialog
		void openDialog(Dialog* dialog);

		// close a dialog
		void closeDialog(Dialog* dialog);

		// open a popup
		void openPopup(Popup* popup, Widget* anchor);

		// close current popup
		void closePopup();

		// find a focus for dialog
		Widget* findInitialFocusForDialog(Dialog* dlg) const;

		// bring widget to front
		void bringToFront(Widget* w);

		// set the currently active widget that receives user input
		bool setFocus(Widget* w);

		// clear the currently active widget
		void clearFocus();

		// get the currently active widget that receives user input
		Widget* getFocusedWidget() const { return m_target; }

		// check if a widget is within the current focus scope
		bool isWidgetInActiveScope(Widget* w) const;

		Widget* findOwningContainer(Widget* w);

		// check if a widget can receive focus (is visible and enabled)
		bool canFocusWidget(Widget* w) const;

		// check if a widget can receive focus through tab navigation (is focusable and visible)
		bool canTabToWidget(Widget* w) const;

		// set a new focus scope with the given root widget
		void setFocusScope(Widget* root);

		// clear the current focus scope and restore the previous focus
		void clearFocusScope();

		// validate the current focus and clear it if the focused widget is no longer valid
		void validateFocus();

		// collect all focusable widgets within the current focus scope
		void collectFocusableWidgets(Widget* root, std::vector<Widget*>& out) const;

		// find the first focusable widget within the current focus scope
		Widget* findFirstFocusableInScope() const;

		// move focus to the next or previous widget in the current focus scope
		bool focusNextWidget();
		bool focusPreviousWidget();

		// update hover state based on current mouse position
		void refreshHoverState();

		// show widget event handler
		bool onShowWidget(Event* ev, Unit* unit);

		// hide widget event handler
		bool onHideWidget(Event* ev, Unit* unit);

		// widget added to gui
		bool onSceneEnter(Event* ev, Unit* unit);

		// A subtree is being removed; forget input references before it is deleted.
		bool onWidgetDetached(Event* ev, Unit* unit);

		// redraw requested
		bool onGuiUpdate(Event* ev, Unit* unit);

		// update style of elements
		void UpdateStyle();

		// handle onFrame
		void onFrame();

		// selector
		const std::string getSelector() override { return "GUI"; }

		// gui fabric function
		static void Register(Application* app);

		bool onMouseMove(Event* ev, Unit* u) override;

	protected:

		// the currently focused widget that receives user input
		Widget* m_target;

		// the root of the current focus scope, if any
		Widget* m_focus_scope_root = nullptr;

		// the previously focused widget before entering the current focus scope
		Widget* m_previous_focus_before_scope = nullptr;

		// current active top-level widget
		Widget* m_top_widget = nullptr;

		// current popup widget, if any
		Popup* m_active_popup = nullptr;

		// the current hover widget
		Widget* m_captured;
		// the last widget mouse pressed
		Widget* m_pressed;

		// dragging state
		Widget* m_drag_widget;
		bool m_dragging;

		// handle key press events for focus navigation and other global shortcuts
		bool onKeyPressed(Event* ev, Unit* u) override;

		// if we need a resize in the next frame?
		bool m_need_resize;

		// last mouse position
		int m_mx;
		int m_my;

		std::unique_ptr<StyleEngine> m_style_engine;

		Ref<StyleSheet> m_stylesheet_ref;
		Ref<Font> m_default_font_ref;
	};
}

#endif // !RHEA_GUI_CONTROLLER_H
