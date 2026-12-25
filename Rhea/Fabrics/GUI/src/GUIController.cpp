/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/GUI/GUIController.h>
#include <Rhea/Application.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Core/Scene.h>

#include <Rhea/GUI/GuiService.h>

#include <Rhea/GUI/Widget.h>
#include <Rhea/GUI/Label.h>
#include <Rhea/Core/SceneLoader.h>
#include <Rhea/EventInput.h>
#include <Rhea/GUI/Button.h>
#include <Rhea/GUI/Dialog.h>
#include <Rhea/GUI/List.h>
#include <Rhea/GUI/ListItem.h>
#include <Rhea/GUI/Styles/StyleSheet.h>
#include <Rhea/GUI/CssLoader.h>
#include <Rhea/Graphics/IGraphicsService.h>
#include <Psio/Log.h>
#include <Rhea/GUI/TextInput.h>
#include <Rhea/GUI/Box.h>
#include <Rhea/GUI/Modifier/FillSize.h>
#include <Rhea/GUI/Column.h>
#include <Rhea/GUI/Row.h>
#include <Rhea/GUI/Popup.h>
#include <Rhea/Graphics/SizeEvent.h>
#include <Psio/Input/Keyboard.h>
#include <Rhea/GUI/Styles/DefaultStyleSheet.h>
#include <Psio/ScopedTimer.h>
#include <Rhea/Platform/PlatformService.h>
#include <Psio/Psio.h>
#include <algorithm>

namespace rhea
{
	void GUIController::setup(Application* app, std::unordered_map<std::string, std::string> attributes, std::unordered_map<std::string, Variant> values)
	{
		m_app = app;

		Widget::setup(app, attributes, values);

		m_values["fillsize"] = true;
		m_modifiers.push_back(std::make_unique<FillSizeModifier>());

		// make sure the GUI is not displayed in the world render context by default
		m_values["rendercontext"] = getValue("rendercontext", "HUD");

		// make sure at least one font is set
		if (!m_properties[StylePropertyId::kFont].size())
			m_properties[StylePropertyId::kFont].push_back({ CssValueId::kString, "//rhea/fonts/Inter"});
		// set default font color to white
		if (!m_properties[StylePropertyId::kColor].size()) {
			m_properties[StylePropertyId::kColor].push_back({ CssValueId::kNumeric, 255.0f });
			m_properties[StylePropertyId::kColor].push_back({ CssValueId::kNumeric, 255.0f });
			m_properties[StylePropertyId::kColor].push_back({ CssValueId::kNumeric, 255.0f });
		}

		if (m_default_font_ref.empty())
			m_default_font_ref.setId("//rhea/fonts/inter.scene");
	}

	void GUIController::initializeType(simpleparser::Type* type)
	{
		registerResourceProperty(type, "stylesheet", &GUIController::m_stylesheet_ref, ResourceUsage::Load);
		registerResourceProperty(type, "default_font", &GUIController::m_default_font_ref, ResourceUsage::EnsureReady);
	}

	void GUIController::ready()
	{
		// prepare all children
		Widget::ready();
		
		// set current viewport size
	/*	IGraphicsService* gsrv = (IGraphicsService*)m_app->getService("graphics");
		m_viewport_width = gsrv->getViewportWidth();
		m_viewport_height = gsrv->getViewportHeight();
		gsrv->registerEventHandler("resize", this, [&, gsrv](Event* ev, Unit* unit) -> bool { 
			m_viewport_width = gsrv->getViewportWidth();
			m_viewport_height = gsrv->getViewportHeight();
			return onGuiUpdate(ev, unit); 
		});
		*/

		m_style_engine = std::make_unique<StyleEngine>();

		StyleSheet* default_css = doCast<StyleSheet>(m_app->getUnitTree()->find("//rhea/default.css", "", false));
		if (default_css) {			
			m_style_engine->AppendStylesheet(default_css);
		}
		else {
			std::unique_ptr<simpleparser::CssParser> parser = std::make_unique<simpleparser::CssParser>();
			std::vector<simpleparser::CssParser::Entry> entries;

			int nof_entries = parser->parse(DefaultWidgetsCss, strlen(DefaultWidgetsCss), entries);
			default_css = simpleparser::Type::create<StyleSheet>("default.css");
			default_css->setup(m_app, {}, {});
			default_css->setStyle(entries);
			m_style_engine->AppendStylesheet(default_css);
			rhea::Unit* realm = doCast<rhea::Unit>(m_app->getUnitTree()->find("//rhea"));
			if (realm)
				realm->addChild(default_css);
		}
		
		if (!m_stylesheet_ref.empty()) {
			StyleSheet* css = m_app->getUnitTree()->resolve(m_stylesheet_ref);
			if (css)
				m_style_engine->AppendStylesheet(css);
			else
				LOG(LOG_ERROR) << "Failed to load stylesheet: " << m_stylesheet_ref.id(); 
		}
		else {
			LOG(LOG_ERROR) << "No stylesheet defined for GUI Controller";
		}

		// apply Style
		UpdateStyle();

		// all children are ready - set toplevel mark
		for (auto it = m_children.begin(); it != m_children.end(); ++it)
		{
			Widget* w = doCast<Widget>(it->second);
			if (w) {
				w->setToplevel(true);
			}
		}

		registerEventHandler("scene_show", this, std::bind(&GUIController::onShow, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("scene_hide", this, std::bind(&GUIController::onHide, this, std::placeholders::_1, std::placeholders::_2));

		// watch for updates
		registerEventHandler("scene_enter", this, std::bind(&GUIController::onSceneEnter, this, std::placeholders::_1, std::placeholders::_2));
		// Item::onRemoved emits detached_item before the subtree is unparented.
		// Cover ordinary removeChild()/destroy() as well as legacy scene_leave events.
		registerEventHandler("detached_item", this, std::bind(&GUIController::onWidgetDetached, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("scene_leave", this, std::bind(&GUIController::onWidgetDetached, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("gui_redraw", this, std::bind(&GUIController::onGuiUpdate, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("need_resize", this, [&](Event* ev, Unit* u)->bool {
			m_need_resize = true; return false; 
			});

		// handle show/hide of children
		registerEventHandler("show", this, std::bind(&GUIController::onShowWidget, this, std::placeholders::_1, std::placeholders::_2));
		registerEventHandler("hide", this, std::bind(&GUIController::onHideWidget, this, std::placeholders::_1, std::placeholders::_2));
	}

																																													bool GUIController::onWidgetDetached(Event* ev, Unit*)
					{
																																auto* leaving = ev->getTarget();
																		if (!leaving)
																						return false;

																																																															// The subtree still exists. Compare addresses without trying to validate
																																																					// or choose a replacement focus while it is being removed.
																																																							leaving->traverse([this](std::string&, Component* c) -> bool {
																											if (c == m_target) {
																																																																// A normal focus_lost callback can commit edits and rebuild the
																																																																// inspector again. Do not dispatch callbacks during detachment.
																																																														m_target->setWidgetState(Widget::WidgetState::kFocus, false);
																															m_target = nullptr;
													}
																											if (c == m_captured)
																																m_captured = nullptr;
																											if (c == m_pressed)
																															m_pressed = nullptr;
																															if (c == m_drag_widget) {
																																		m_drag_widget = nullptr;
																															m_dragging = false;
													}
																													if (c == m_top_widget)
																																		m_top_widget = nullptr;
																																										if (c == m_previous_focus_before_scope)
																																														m_previous_focus_before_scope = nullptr;
																																			if (c == m_focus_scope_root) {
																																						m_focus_scope_root = nullptr;
																																														m_previous_focus_before_scope = nullptr;
													}
																					return true;
											});

																																																																// The next layout/input pass can choose a widget from the remaining tree.
																							invalidateLayout();
																		return false;
					}

	bool GUIController::onViewportSize(Event* ev, Unit* unit)
	{
		if (ev && ev->isEvent("size")) {
			SizeEvent* e = static_cast<SizeEvent*>(ev);
			int width = e->width;
			int height = e->height;
			if (width != m_viewport_width || height != m_viewport_height) {
				m_viewport_width = width;
				m_viewport_height = height;
				return onGuiUpdate(ev, unit);
			}
		}
		return false;
	}


	bool GUIController::onShow(Event* ev, Unit* unit)
	{
		m_app->getUnitTree()->registerEventHandler("gui_input", this, std::bind(&GUIController::onInput, this, std::placeholders::_1, std::placeholders::_2));
		static_cast<GuiService*>(m_app->getService("gui"))->registerController(this);
		// resize
		onGuiUpdate(ev, unit);

		return false;
	}

	bool GUIController::onHide(Event* ev, Unit* unit)
	{
		m_app->getUnitTree()->unregisterEventHandler("gui_input", this);
		static_cast<GuiService*>(m_app->getService("gui"))->unregisterController(this);
		m_captured = nullptr;
		m_target = nullptr;

		return false;
	}

	Widget* GUIController::findOwningContainer(Widget* w)
	{
		Widget* parent = w->getParent() ? doCast<Widget>(w->getParent()) : nullptr;
		
		while (parent) {
			if (parent->isTopLevel())
				return parent;
			parent = parent->getParent() ? doCast<Widget>(parent->getParent()) : nullptr;
		}
		return nullptr;
	}

	bool GUIController::onInput(Event* ev, Unit* unit)
	{
		EventInput* e = static_cast<EventInput*>(ev);

		if (m_target) {

		}

		InputEventType id = e->getEvent().type;
		//psio::InputEventId id = e->getEvent()->getId();

		if (e->isAction("fullscreen")) {
			IGraphicsService* gsrv = doCast<IGraphicsService>(m_app->getService("graphics"));
			if (gsrv) {
				gsrv->ToggleFullscreen();
			}
			return false;
		}

		// Hovering		

		switch (id) {
		case InputEventType::MouseButtonPressed:
		case InputEventType::MouseButtonReleased:
		case InputEventType::MouseButtonDoubleClicked:
		case InputEventType::MouseMoved:
		case InputEventType::MouseWheel:
			// always check if the mouse moved			
			int mx = e->getEvent().x;
			int my = e->getEvent().y;

			if (mx != m_mx || my != m_my || !m_captured) {
				// Mouse moved, or its previous capture was detached.

				// update mouse position
				m_mx = mx;
				m_my = my;

				refreshHoverState();
			}
		}

		// Focus handling

		// handle input events

		switch(id) {
		case InputEventType::MouseButtonPressed:

			DLOG(LOG_DEBUG) << "Mouse: x=" << m_mx << "/y=" << m_my;
			
			if (m_active_popup)
			{
				const bool inside =	m_captured && (m_captured == m_active_popup || m_captured->isAncestor(m_active_popup));

				if (!inside)
				{
					closePopup();
					refreshHoverState();
				}
			}

			// do btn down on current input target
			if (m_captured) {
				
				// if clicked in toplevel window - activate it
				Widget* topWidget = findOwningContainer(m_captured);
				if (topWidget != m_top_widget) {
					activateDialog(topWidget);
				}
				// if activateDialog clears the captured widget - break
				if (!m_captured)
					break;
				// get the first focusable parent of the captured widget				
				Widget* setFocusWidget = m_captured->getFocusTarget();
				if (setFocusWidget && setFocusWidget != topWidget)
					setFocus(setFocusWidget);
				else if (m_target)
					// no focus found - use old focus if still valid
					;
				else
					// no focusable parent - set focus to toplevel window
					setFocus(topWidget);
			}
			else {
				// click outside of gui - always lose focus
				setFocus(nullptr);
			}

			m_pressed = m_captured;

			if (m_pressed) {
				e->setTarget(m_pressed);
				m_pressed->bubbleEvent("mouse_btn_down", e);
			}
			break;

		case InputEventType::MouseButtonReleased:
			DLOG(LOG_DEBUG) << "Mouse clicked";
			
			if (m_pressed) {
				e->setTarget(m_pressed);
				m_pressed->bubbleEvent("mouse_btn_up", e); // this could trigger m_pressed=nullptr

				// if the mouse is released on the same widget as it was pressed send click event
				if (m_pressed && m_pressed == m_captured) {
					auto e_click = e->cloneUnique();
					m_pressed->bubbleEvent("mouse_click", e_click.get());
				}	

				m_pressed = nullptr;
			}
			// stop dragging
			if (m_dragging) {
				m_dragging = false;				
				e->setTarget(m_drag_widget);
				m_drag_widget->bubbleEvent("drag_end", e);
				m_drag_widget = nullptr;
			}
			break;
		case InputEventType::MouseButtonDoubleClicked:
			if (m_captured) {
				e->setTarget(m_captured);
				m_captured->bubbleEvent("mouse_double_click", e);
			}
			break;
		case InputEventType::MouseWheel:
			if (m_captured) {
				e->setTarget(m_captured);
				m_captured->bubbleEvent("mouse_wheel", e);
			}
			break;

		case InputEventType::MouseMoved:			
			if (m_captured) {
				e->setTarget(m_captured);
				m_captured->bubbleEvent("mouse_move", e);
			}
			if (!m_dragging && m_pressed) {
				// start dragging if mouse moved while pressed
				m_dragging = true;
				if (m_pressed) {
					m_drag_widget = m_pressed;
					e->setTarget(m_drag_widget);
					m_drag_widget->bubbleEvent("drag_start", e);
				}
			}
			else if (m_dragging) {
				// continue dragging
				if (m_drag_widget) {
					e->setTarget(m_drag_widget);
					m_drag_widget->bubbleEvent("drag_move", e);
				}
			}
			break;

		case InputEventType::KeyPressed:

			if (m_active_popup && e->isAction("cancel"))
			{
				closePopup();
				e->stopPropagation();
				return true;
			}

			// text input
			if (m_target) {
				m_target->bubbleEvent("key_pressed", e);
			}
			else {
				// try global keys
				onKeyPressed(e, this);
			}
			break;

		case InputEventType::KeyReleased:
			// text input
			if (m_target) {
				m_target->bubbleEvent("key_released", e);
			}
			break;

		case InputEventType::Text:
			// text input
			if (m_target) {
				m_target->bubbleEvent("text_input", e);
			}
			break;
		}
		
		return false;
	}

	void GUIController::activateDialog(Widget* w)
	{
		bringToFront(w);

		m_top_widget = w;

		Dialog* dialog = doCast<Dialog>(w);
		if (dialog) {
			if (dialog->isModal())
				setFocusScope(dialog);

			Widget* initial = findInitialFocusForDialog(dialog);
			setFocus(initial);
		}
		else
			setFocus(w);
	}

	void GUIController::openDialog(Dialog* dialog)
	{
		if (!dialog)
			return;

		dialog->show();
		
		activateDialog(dialog);
	}

	void GUIController::openPopup(Popup* popup, Widget* anchor)
	{
		if (!popup || !anchor)
			return;

		if (m_active_popup == popup)
			return;

		if (m_active_popup)
			closePopup();

		popup->setAnchorRect(anchor->getScreenPosition(), anchor->getSize());

		m_active_popup = popup;
		popup->show();

		setFocusScope(popup);
		activateDialog(popup);
	}

	void GUIController::closePopup()
	{
		if (!m_active_popup)
			return;

		auto* popup = m_active_popup;
		m_active_popup = nullptr;

		popup->hide();

		if (m_top_widget == popup)
			m_top_widget = nullptr;

		if (m_focus_scope_root == popup)
			clearFocusScope();
	}

	void GUIController::closeDialog(Dialog* dialog)
	{
		if (!dialog)
			return;
		dialog->closeDialog();

		if (dialog->isModal() && m_focus_scope_root == dialog) {
			clearFocusScope();
		}
		else {
			// If focus was in dialog validate anew
			if (m_target && (m_target == dialog || m_target->isAncestor(dialog))) {
				validateFocus();
			}
		}
	}

	void GUIController::bringToFront(Widget* w)
	{
		if (!w)
			return;

		auto it = std::find(m_ordered_children.begin(), m_ordered_children.end(), w);
		if (it != m_ordered_children.end()) {
			m_ordered_children.erase(it);
			m_ordered_children.push_back(w);

			Event ev("child_order_changed", this);
			sendEvent("child_order_changed", &ev);
		}
	}

	Widget* GUIController::findInitialFocusForDialog(Dialog* dialog) const
	{
		if (!dialog)
			return nullptr;

		Widget* preferred = dialog->getInitialFocusWidget();
		if (preferred && canFocusWidget(preferred))
			return preferred;

		std::vector<Widget*> focusable_widgets;
		collectFocusableWidgets(dialog, focusable_widgets);

		if (!focusable_widgets.empty())
			return focusable_widgets.front();

		if (canFocusWidget(dialog))
			return dialog;

		return nullptr;
	}

	bool GUIController::finishEditing()
	{
		return !m_target || m_target->finishEditing();
	}

	bool GUIController::setFocus(Widget* w)
	{
		if (w == m_target)
			return true;

		if (w && !w->isFocusable())
			return false;

		if (w && !w->isEnabled())
			return false;

		Widget* old = m_target;
		m_target = w;

		if (old) {
			Event focus_lost("focus_lost", old);
			old->sendEvent("focus_lost", &focus_lost);
			//LOG(LOG_DEBUG) << "Focus lost: " << old->getPath();
		}

		// Losing focus can synchronously rebuild the GUI and remove w.
		if (w && m_target == w) {
			Event focus("focus", w);
			w->sendEvent("focus", &focus);
			//LOG(LOG_DEBUG) << "Focus gained: " << w->getPath();
		}

		return true;
	}

	void GUIController::clearFocus()
	{
		setFocus(nullptr);
	}

	bool GUIController::isWidgetInActiveScope(Widget* w) const
	{
		if (!w)
			return false;

		if (!m_focus_scope_root)
			return true;

		Widget* cur = w;
		while (cur) {
			if (cur == m_focus_scope_root)
				return true;			
			cur = doCast<Widget>(cur->getParent());
		}
		return false;
	}

	bool GUIController::canFocusWidget(Widget* w) const
	{
		if (!w)
			return false;

		Widget* cur = w;
		while (cur) {
			if (!cur->isEnabled() || !cur->isVisible())
				return false;
			cur = doCast<Widget>(cur->getParent());
		}

		if (!isWidgetInActiveScope(w))
			return false;

		if (!w->isFocusable())
			return false;

		return true;
	}

	bool GUIController::canTabToWidget(Widget* w) const
	{
		return canFocusWidget(w) && w->isTabStop();
	}

	void GUIController::setFocusScope(Widget* root)
	{
		if (m_focus_scope_root == root)
			return;

		m_previous_focus_before_scope = m_target;
		m_focus_scope_root = root;

		validateFocus();

		if (!m_target || !isWidgetInActiveScope(m_target)) {
			Dialog* dlg = doCast<Dialog>(root);
			if (dlg)
				setFocus(findInitialFocusForDialog(dlg));
			else
				setFocus(findFirstFocusableInScope());
		}
	}

	void GUIController::clearFocusScope()
	{
		Widget* restore = m_previous_focus_before_scope;

		m_focus_scope_root = nullptr;
		m_previous_focus_before_scope = nullptr;

		if (restore && canFocusWidget(restore)) {
			setFocus(restore);
			return;
		}

		validateFocus();
	}

	void GUIController::validateFocus()
	{
		if (m_target && canFocusWidget(m_target))
			return;

		Widget* replacement = findFirstFocusableInScope();
		if (replacement) {
			setFocus(replacement);
		}
		else {
			clearFocus();
		}
	}

	void GUIController::collectFocusableWidgets(Widget* root, std::vector<Widget*>& out) const
	{
	    if (!root)
	        return;

		//if (canFocusWidget(root))
		//	LOG(LOG_DEBUG) << "can focus";

	    if (canTabToWidget(root))
	        out.push_back(root);

	    // Verwende die children() Methode, die bereits existiert
	    root->children([this, &out](std::string& name, Component* c) -> bool {
	        if (Widget* w = doCast<Widget>(c))
	            collectFocusableWidgets(w, out);
	        return true;
	    }, true);
	}

	Widget* GUIController::findFirstFocusableInScope() const
	{
		std::vector<Widget*> focusable_widgets;
		const Widget* root = m_focus_scope_root ? m_focus_scope_root : this;
		collectFocusableWidgets(const_cast<Widget*>(root), focusable_widgets);
		return focusable_widgets.empty() ? nullptr : focusable_widgets[0];
	}

	bool GUIController::focusNextWidget()
	{
		std::vector<Widget*> focusable_widgets;
		const Widget* root = m_focus_scope_root ? m_focus_scope_root : this;
		collectFocusableWidgets(const_cast<Widget*>(root), focusable_widgets);
		if (focusable_widgets.empty())
			return false;
		auto it = std::find(focusable_widgets.begin(), focusable_widgets.end(), m_target);
		if (it == focusable_widgets.end() || ++it == focusable_widgets.end())
			it = focusable_widgets.begin();

		// if tabbed to new toplevel window - activate it
		Widget * topWidget = findOwningContainer(*it);
		if (topWidget != m_top_widget) {
			activateDialog(topWidget);
		}

		setFocus(*it);
		return true;
	}

	bool GUIController::focusPreviousWidget()
	{
		std::vector<Widget*> focusable_widgets;
		const Widget* root = m_focus_scope_root ? m_focus_scope_root : this;
		collectFocusableWidgets(const_cast<Widget*>(root), focusable_widgets);
		if (focusable_widgets.empty())
			return false;
		auto it = std::find(focusable_widgets.begin(), focusable_widgets.end(), m_target);
		if (it == focusable_widgets.end() || it == focusable_widgets.begin())
			it = focusable_widgets.end();
		setFocus(*--it);
		return true;
	}

	void GUIController::refreshHoverState()
	{
		// new captured window
		Widget* captured = nullptr;
		Widget* root_capture = nullptr;

		// check all top level windows
		for (auto it = m_ordered_children.rbegin(); it != m_ordered_children.rend(); ++it)
		{
			Widget* w = doCast<Widget>(*it);
			if (w) {

				// get the captured widget (if in this tree)
				captured = w->capture(m_mx, m_my);
				if (captured) {
					root_capture = w;
					break;
				}
			}
		}

		// do nothing if the new widget is the old
		if (captured != m_captured) {

			// if we have old and new search for common ancestor
			// at least the controller is always a common ancestor
			if (captured) {

				//DLOG(LOG_DEBUG) << "Mouse captured by " << captured->getPath();

				// inform all about leave and enter that are not common ancestors				
				Widget* ancestor = nullptr;
				if (m_captured) {
					ancestor = doCast<Widget>(captured->getCommonAncestor(m_captured));
				}
				if (ancestor) {
					// leave old captured widget
					Event leave("mouse_leave", captured);
					m_captured->sendEventSubtree(ancestor, "mouse_leave", &leave);

					// enter new captured widget
					Event enter("mouse_enter", captured);
					captured->sendEventSubtree(ancestor, "mouse_enter", &enter);
				}
				else {
					// no ancestor found - m_captured was probably null

					// enter new captured widget
					Event enter("mouse_enter", captured);
					captured->sendEventSubtree(root_capture, "mouse_enter", &enter);
				}
			}
			else if (m_captured) {

				// leave old widget
				Event leave("mouse_leave", m_captured);
				m_captured->sendEventSubtree(this, "mouse_leave", &leave);
			}

			// set the capture
			m_captured = captured;
		}
	}

	bool GUIController::onShowWidget(Event* ev, Unit* unit)
	{
		return onGuiUpdate(ev, unit);
	}

	bool GUIController::onHideWidget(Event* ev, Unit* unit)
	{
		Widget* hidden_widget = doCast<Widget>(ev->getTarget());
		
		// loose focus if focus is on child
		if (m_target && hidden_widget && (hidden_widget == m_target || m_target->isAncestor(hidden_widget))) {
			clearFocus();
		}
		if (m_captured && hidden_widget && (hidden_widget == m_captured || m_captured->isAncestor(hidden_widget))) {
			m_captured = nullptr;
		}
		if (m_pressed && hidden_widget && (hidden_widget == m_pressed || m_pressed->isAncestor(hidden_widget))) {
			m_pressed = nullptr;
		}

		return onGuiUpdate(ev, unit);
	}

	bool GUIController::onSceneEnter(Event* ev, Unit* unit)
	{
		if (m_style_engine) {
			Widget* w = doCast<Widget>(ev->getTarget());
			if (w) {
#ifdef _DEBUG
				ScopedTimer timer("RecalculateStyle:onSceneEnter", 50000.0f);
#endif
				w->RecalculateStyleTree(m_style_engine.get());	

			}
		}
		return onGuiUpdate(ev, unit);
	}

	bool GUIController::onGuiUpdate(Event* ev, Unit* unit)
	{
		// sizing with constraint of viewport size
		Vector2 vp_size((float)m_viewport_width, (float)m_viewport_height);

		if (m_viewport_width <= 0 && m_viewport_height <= 0)
			return false;

		size(vp_size);

		setPosition(Vector2(m_base_position));

		return false;
	}

	void GUIController::UpdateStyle()
	{
#ifdef _DEBUG
		static bool in_calculating = false;
		if (in_calculating) {
			LOG(LOG_DEBUG) << "RecalculateStyle:UpdateStyle: already in calculating - skipping";
			return;
		}
		in_calculating = true;
		ScopedTimer timer("RecalculateStyle:UpdateStyle", 50000.0f);
#endif
		if (m_style_engine)
			RecalculateStyleTree(m_style_engine.get());
#ifdef _DEBUG
		in_calculating = false;
#endif

	}

	bool GUIController::onKeyPressed(Event* ev, Unit* unit)
	{
		EventInput* e = dynamic_cast<EventInput*>(ev);
		if (!e)
			return false;		

		if (e->isKeyPressed(Key::Tab)) {
			if (e->getEvent().modifiers.shift) {
				if (focusPreviousWidget())
					ev->stopPropagation();
			}
			else {
				if (focusNextWidget())
					ev->stopPropagation();
			}
			return true;
		}

		return false;
	}

	void GUIController::onFrame()
	{
		// 1. style pass
		UpdateStyle();

		// 2. layout pass only if the root is dirty
		if (m_layout_dirty) {
			Vector2 vp_size((float)m_viewport_width, (float)m_viewport_height);

			if (m_viewport_width > 0 || m_viewport_height > 0) {
				size(vp_size);
				setPosition(Vector2(m_base_position));
			}

			clearLayoutDirtyRecursive();
						
			refreshHoverState();
		}

		// 3. render sync pass
		syncRenderTree();
	}

	bool GUIController::onMouseMove(Event* ev, Unit* u)
	{
		MouseCursor cursor = MouseCursor::Default;
		InputEvent e = static_cast<EventInput*>(ev)->getEvent();

		if (m_dragging && m_drag_widget) {
			//cursor = m_drag_widget->getDragCursor();
			cursor = MouseCursor::Dragging;
		}
		else if (m_captured) {
			cursor = m_captured->getMouseCursor(e);
		}

		auto platformService = doCast<PlatformService>(m_app->getService("platform"));
		psio::Cursor psio_cursor = psio::Cursor::Default;
		switch (cursor) {
		case MouseCursor::Default:
			psio_cursor = psio::Cursor::Default;
			break;
		case MouseCursor::Pointer:
			psio_cursor = psio::Cursor::Pointer;
			break;
		case MouseCursor::Text:
			psio_cursor = psio::Cursor::Text;
			break;
		case MouseCursor::ResizeHorizontal:
			psio_cursor = psio::Cursor::ResizeHorizontal;
			break;
		case MouseCursor::ResizeVertical:
			psio_cursor = psio::Cursor::ResizeVertical;
			break;
		case MouseCursor::Dragging:
			psio_cursor = psio::Cursor::Move;
			break;
		case MouseCursor::Forbidden:
			psio_cursor = psio::Cursor::Forbidden;
			break;
		default:
			psio_cursor = psio::Cursor::Default;
			break;
		}

		platformService->getEngine()->setCursor(psio_cursor);

		return false;
	}
}