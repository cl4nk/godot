/**************************************************************************/
/*  filesystem_path_bar.h                                                 */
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

#include "scene/gui/line_edit.h"

class Button;
class HBoxContainer;
class Label;
class PopupMenu;

// Displays each folder of a path as a button, and lets the path be typed when clicking anywhere else.
class FileSystemPathBar : public LineEdit {
	GDCLASS(FileSystemPathBar, LineEdit);

	String path;
	Vector<String> folders;
	bool update_queued = false;
	Ref<Theme> buttons_editor_theme; // The editor theme used by the buttons.

	HBoxContainer *path_hb = nullptr;
	Button *hidden_folders_button = nullptr;
	HBoxContainer *folders_hb = nullptr;
	Label *file_label = nullptr;
	PopupMenu *folders_popup = nullptr;

	void _editing_toggled(bool p_editing);

	void _queue_update();
	void _update();
	void _update_visible_folders();

	Control *_get_folder_box(int p_index) const;
	Button *_create_button(Control *p_parent, const Callable &p_pressed);
	void _add_folder(const String &p_folder, const String &p_name, bool p_is_last);
	void _add_folder_to_popup(const String &p_folder, const String &p_name);
	void _show_popup(const Control *p_button);
	void _show_subfolders(int p_index);
	void _show_hidden_folders();
	void _popup_index_pressed(int p_index);
	void _submit_folder(const String &p_folder);

protected:
	void _notification(int p_what);

public:
	void set_path(const String &p_path);

	FileSystemPathBar();
};
