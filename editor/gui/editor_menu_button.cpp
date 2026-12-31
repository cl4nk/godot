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
#include "scene/resources/style_box.h"

float EditorMenuButton::_get_indicator_width() const {
	if (indicator_icon.is_null()) {
		return 0.0f;
	}
	// The dots only cover the middle of their icon, so don't reserve space for its empty sides.
	return indicator == INDICATOR_MENU ? indicator_icon->get_width() * 0.5f : indicator_icon->get_width();
}

float EditorMenuButton::_get_content_margin(Side p_side) const {
	if (!get_theme_constant(SNAME("align_to_largest_stylebox"))) {
		return _get_current_stylebox()->get_margin(p_side);
	}

	// Like the button's text and icon, align to the largest margin so the indicator doesn't move when the state changes.
	static const char *style_names[][2] = {
		{ "normal", "normal_mirrored" },
		{ "hover", "hover_mirrored" },
		{ "pressed", "pressed_mirrored" },
		{ "hover_pressed", "hover_pressed_mirrored" },
		{ "disabled", "disabled_mirrored" },
	};
	const bool rtl = is_layout_rtl();
	float margin = 0.0f;
	for (const char *const(&names)[2] : style_names) {
		const StringName name = rtl && has_theme_stylebox(names[1]) ? names[1] : names[0];
		if (has_theme_stylebox(name)) {
			margin = MAX(margin, get_theme_stylebox(name)->get_margin(p_side));
		}
	}
	return margin;
}

void EditorMenuButton::_update_indicator() {
	switch (indicator) {
		case INDICATOR_MENU: {
			indicator_icon = get_editor_theme_icon(SNAME("GuiTabMenuHl"));
		} break;
		case INDICATOR_SELECTION: {
			indicator_icon = get_editor_theme_icon(SNAME("GuiOptionArrow"));
		} break;
	}

	const bool rtl = is_layout_rtl();
	_set_internal_margin(SIDE_LEFT, rtl ? _get_indicator_width() : 0.0f);
	_set_internal_margin(SIDE_RIGHT, rtl ? 0.0f : _get_indicator_width());
	update_minimum_size();
	queue_redraw();
}

void EditorMenuButton::_draw_indicator() {
	if (indicator_icon.is_null()) {
		return;
	}

	// Use the same colors as the button's own icon.
	Color color;
	switch (get_draw_mode()) {
		case DRAW_NORMAL: {
			color = get_theme_color(has_focus(true) ? SNAME("icon_focus_color") : SNAME("icon_normal_color"));
		} break;
		case DRAW_PRESSED: {
			color = get_theme_color(SNAME("icon_pressed_color"));
		} break;
		case DRAW_HOVER: {
			color = get_theme_color(SNAME("icon_hover_color"));
		} break;
		case DRAW_HOVER_PRESSED: {
			color = get_theme_color(SNAME("icon_hover_pressed_color"));
		} break;
		case DRAW_DISABLED: {
			color = get_theme_color(SNAME("icon_disabled_color"));
		} break;
	}

	const Size2 size = get_size();
	const Size2 icon_size = indicator_icon->get_size();
	const float width = _get_indicator_width();

	Point2 ofs;
	ofs.x = is_layout_rtl() ? _get_content_margin(SIDE_LEFT) : size.width - _get_content_margin(SIDE_RIGHT) - width;
	ofs.x -= (icon_size.width - width) * 0.5f;
	ofs.y = (size.height - icon_size.height) * 0.5f;
	draw_texture(indicator_icon, ofs.floor(), color);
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

	const Size2 padding = _get_largest_stylebox_size();
	minsize.width += _get_indicator_width() + MAX(0, get_theme_constant(SNAME("h_separation")));
	minsize.height = MAX(minsize.height, indicator_icon->get_height() + padding.height);
	return minsize;
}

EditorMenuButton::EditorMenuButton(Indicator p_indicator) :
		indicator(p_indicator) {
}
