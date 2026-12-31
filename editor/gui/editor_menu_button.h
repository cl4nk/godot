/**************************************************************************/
/*  editor_menu_button.h                                                  */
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

#pragma once

#include "scene/gui/menu_button.h"

/// MenuButton which hints that pressing it opens a popup, by drawing an indicator after its text or icon.
class EditorMenuButton : public MenuButton {
	GDCLASS(EditorMenuButton, MenuButton);

public:
	enum Indicator {
		INDICATOR_MENU, // Three vertical dots. The popup is a predefined list of actions or options.
		INDICATOR_SELECTION, // Down arrow. The popup changes the current selection (e.g. a mode, or a sort order).
	};

private:
	Indicator indicator = INDICATOR_MENU;
	Ref<Texture2D> indicator_icon;

	float _get_indicator_width() const;
	float _get_content_margin(Side p_side) const;
	void _update_indicator();
	void _draw_indicator();

protected:
	void _notification(int p_what);

public:
	virtual Size2 get_minimum_size() const override;

	EditorMenuButton(Indicator p_indicator);
};
