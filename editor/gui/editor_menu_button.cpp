/**************************************************************************/
/*  editor_menu_button.cpp                                                */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "editor_menu_button.h"

#include "core/object/class_db.h"

void EditorMenuButton::_update_indicator() {
	if (indicator == INDICATOR_MENU) {
		indicator_icon = get_editor_theme_icon(SNAME("GuiTabMenuHl"));
		// The dots only cover the middle of their icon, so don't reserve space for its empty sides.
		indicator_width = indicator_icon->get_width() * 0.5f;
	} else {
		indicator_icon = get_editor_theme_icon(SNAME("GuiOptionArrow"));
		indicator_width = indicator_icon->get_width();
	}

	const bool rtl = is_layout_rtl();
	_set_internal_margin(SIDE_LEFT, rtl ? indicator_width : 0.0f);
	_set_internal_margin(SIDE_RIGHT, rtl ? 0.0f : indicator_width);
	update_minimum_size();
}

void EditorMenuButton::_draw_indicator() {
	// Use the same color as the button's own icon.
	StringName color_name;
	switch (get_draw_mode()) {
		case DRAW_NORMAL:
			color_name = has_focus(true) ? SNAME("icon_focus_color") : SNAME("icon_normal_color");
			break;
		case DRAW_PRESSED:
			color_name = SNAME("icon_pressed_color");
			break;
		case DRAW_HOVER:
			color_name = SNAME("icon_hover_color");
			break;
		case DRAW_HOVER_PRESSED:
			color_name = SNAME("icon_hover_pressed_color");
			break;
		case DRAW_DISABLED:
			color_name = SNAME("icon_disabled_color");
			break;
	}

	// Center the icon in the reserved space. Use the largest margin so it doesn't move when the button's state changes.
	const Size2 size = get_size();
	const float center_offset = indicator_width * 0.5f;
	const Point2 center(
			is_layout_rtl() ? _get_largest_stylebox_margin(SIDE_LEFT) + center_offset : size.width - _get_largest_stylebox_margin(SIDE_RIGHT) - center_offset,
			size.height * 0.5f);
	draw_texture(indicator_icon, (center - indicator_icon->get_size() * 0.5f).floor(), get_theme_color(color_name));
}

void EditorMenuButton::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED:
		case NOTIFICATION_TRANSLATION_CHANGED:
		case NOTIFICATION_LAYOUT_DIRECTION_CHANGED: {
			_update_indicator();
		} break;

		case NOTIFICATION_DRAW: {
			_draw_indicator();
		} break;
	}
}

Size2 EditorMenuButton::get_minimum_size() const {
	Size2 minsize = MenuButton::get_minimum_size();
	if (indicator_icon.is_null()) {
		return minsize;
	}

	minsize.width += indicator_width + MAX(0, get_theme_constant(SNAME("h_separation")));
	minsize.height = MAX(minsize.height, indicator_icon->get_height() + _get_largest_stylebox_size().height);
	return minsize;
}

EditorMenuButton::EditorMenuButton(Indicator p_indicator) :
		indicator(p_indicator) {
}
