/**************************************************************************/
/*  filesystem_path_bar.cpp                                               */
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

#include "filesystem_path_bar.h"

#include "core/object/callable_mp.h"
#include "editor/docks/filesystem_dock.h"
#include "editor/editor_node.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/gui/popup_menu.h"

void FileSystemPathBar::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			connect("editing_toggled", callable_mp(this, &FileSystemPathBar::_editing_toggled));
		} break;

		case NOTIFICATION_THEME_CHANGED: {
			// Moving the dock also sends this notification, but the buttons only need an update when the theme is another one.
			const Ref<Theme> theme = EditorNode::get_singleton()->get_editor_theme();
			if (buttons_editor_theme == theme) {
				break;
			}
			buttons_editor_theme = theme;

			// Use narrow buttons, to display as many folders as possible.
			List<StringName> style_names;
			theme->get_stylebox_list(SceneStringName(FlatButton), &style_names);

			Ref<Theme> buttons_theme;
			buttons_theme.instantiate();
			for (const StringName &style_name : style_names) {
				Ref<StyleBox> style = get_theme_stylebox(style_name, SceneStringName(FlatButton))->duplicate();
				style->set_content_margin(SIDE_LEFT, 3 * EDSCALE);
				style->set_content_margin(SIDE_RIGHT, 3 * EDSCALE);
				buttons_theme->set_stylebox(style_name, SceneStringName(FlatButton), style);
			}
			path_hb->set_theme(buttons_theme);

			hidden_folders_button->set_button_icon(get_editor_theme_icon(SNAME("GuiEllipsis")));
			_queue_update();
		} break;

		case NOTIFICATION_LAYOUT_DIRECTION_CHANGED: {
			_queue_update();
		} break;

		case NOTIFICATION_RESIZED: {
			_update_visible_folders();
		} break;
	}
}

void FileSystemPathBar::_editing_toggled(bool p_editing) {
	path_hb->set_visible(!p_editing);
	set_text(p_editing ? path : String());
	select_all();
}

void FileSystemPathBar::_queue_update() {
	// The path can change when pressing a button, which must not be freed at that time.
	if (!update_queued) {
		update_queued = true;
		callable_mp(this, &FileSystemPathBar::_update).call_deferred();
	}
}

void FileSystemPathBar::_update() {
	update_queued = false;

	folders.clear();
	while (folders_hb->get_child_count() > 0) {
		memdelete(folders_hb->get_child(0));
	}

	if (path.begins_with("res://")) {
		const PackedStringArray names = path.trim_prefix("res://").split("/");
		String folder = "res://";
		_add_folder(folder, folder, names.size() == 1 && names[0].is_empty());
		for (int i = 0; i < names.size() - 1; i++) {
			folder = folder.path_join(names[i]) + "/";
			_add_folder(folder, names[i], i == names.size() - 2 && names[i + 1].is_empty());
		}
		file_label->set_text(names[names.size() - 1]);
	} else {
		file_label->set_text(path == "Favorites" ? TTR("Favorites") : path);
	}

	_update_visible_folders();
}

void FileSystemPathBar::_update_visible_folders() {
	const float button_width = hidden_folders_button->get_combined_minimum_size().width;
	const Ref<Font> font = file_label->get_theme_font(SceneStringName(font));
	const int font_size = file_label->get_theme_font_size(SceneStringName(font_size));

	// Keep some room to click next to the buttons.
	float available_width = get_size().width - button_width - file_label->get_combined_minimum_size().width - font->get_string_size(file_label->get_text(), HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).width;

	// Hide the first folders when there isn't enough room, but always show either a folder or a file.
	bool fits = true;
	for (int i = folders.size() - 1; i >= 0; i--) {
		available_width -= _get_folder_box(i)->get_combined_minimum_size().width;
		fits = (i == folders.size() - 1 && file_label->get_text().is_empty()) || (fits && available_width >= (i > 0 ? button_width : 0));
		_get_folder_box(i)->set_visible(fits);
	}
	hidden_folders_button->set_visible(!fits);
}

Control *FileSystemPathBar::_get_folder_box(int p_index) const {
	return Object::cast_to<Control>(folders_hb->get_child(p_index));
}

Button *FileSystemPathBar::_create_button(Control *p_parent, const Callable &p_pressed) {
	Button *button = memnew(Button);
	button->set_theme_type_variation(SceneStringName(FlatButton));
	button->set_focus_mode(FOCUS_ACCESSIBILITY);
	button->connect(SceneStringName(pressed), p_pressed);
	p_parent->add_child(button);
	return button;
}

void FileSystemPathBar::_add_folder(const String &p_folder, const String &p_name, bool p_is_last) {
	folders.push_back(p_folder);

	HBoxContainer *folder_hb = memnew(HBoxContainer);
	folder_hb->set_mouse_filter(MOUSE_FILTER_IGNORE);
	folder_hb->add_theme_constant_override("separation", 0);
	folders_hb->add_child(folder_hb);

	Button *folder_button = _create_button(folder_hb, callable_mp(this, &FileSystemPathBar::_submit_folder).bind(p_folder));
	folder_button->set_text(p_name);

	EditorFileSystemDirectory *dir = EditorFileSystem::get_singleton()->get_filesystem_path(p_folder);
	const bool has_subfolders = dir && dir->get_subdir_count() > 0;
	if (has_subfolders || !p_is_last) {
		Button *arrow_button = _create_button(folder_hb, callable_mp(this, &FileSystemPathBar::_show_subfolders).bind(folders.size() - 1));
		arrow_button->set_button_icon(get_editor_theme_icon(is_layout_rtl() ? SNAME("GuiTreeArrowLeft") : SNAME("GuiTreeArrowRight")));
		arrow_button->set_accessibility_name(TTRC("Subfolders"));
		arrow_button->set_disabled(!has_subfolders);
	}
}

void FileSystemPathBar::_add_folder_to_popup(const String &p_folder, const String &p_name) {
	folders_popup->add_icon_item(get_editor_theme_icon(SNAME("Folder")), p_name);
	folders_popup->set_item_metadata(-1, p_folder);
	folders_popup->set_item_icon_modulate(-1, FileSystemDock::get_dir_icon_color(p_folder, get_theme_color(SNAME("folder_icon_color"), SNAME("FileDialog"))));
}

void FileSystemPathBar::_show_popup(const Control *p_button) {
	folders_popup->reset_size();
	folders_popup->set_position(p_button->get_screen_position() + Vector2(0, p_button->get_size().height));
	folders_popup->popup();
}

void FileSystemPathBar::_show_subfolders(int p_index) {
	EditorFileSystemDirectory *dir = EditorFileSystem::get_singleton()->get_filesystem_path(folders[p_index]);
	if (!dir) {
		return;
	}

	folders_popup->clear();
	for (int i = 0; i < dir->get_subdir_count(); i++) {
		_add_folder_to_popup(dir->get_subdir(i)->get_path(), dir->get_subdir(i)->get_name());
	}
	_show_popup(Object::cast_to<Control>(_get_folder_box(p_index)->get_child(1)));
}

void FileSystemPathBar::_show_hidden_folders() {
	folders_popup->clear();
	for (int i = 0; i < folders.size() && !_get_folder_box(i)->is_visible(); i++) {
		_add_folder_to_popup(folders[i], Object::cast_to<Button>(_get_folder_box(i)->get_child(0))->get_text());
	}
	_show_popup(hidden_folders_button);
}

void FileSystemPathBar::_popup_index_pressed(int p_index) {
	_submit_folder(folders_popup->get_item_metadata(p_index));
}

void FileSystemPathBar::_submit_folder(const String &p_folder) {
	emit_signal(SceneStringName(text_submitted), p_folder);
}

void FileSystemPathBar::set_path(const String &p_path) {
	path = p_path;
	set_tooltip_text(path);
	_queue_update();
}

FileSystemPathBar::FileSystemPathBar() {
	set_structured_text_bidi_override(TextServer::STRUCTURED_TEXT_FILE);
	set_tooltip_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
	set_select_all_on_focus(true);
	set_clip_contents(true);

	path_hb = memnew(HBoxContainer);
	path_hb->set_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
	path_hb->set_anchors_preset(PRESET_FULL_RECT);
	path_hb->set_mouse_filter(MOUSE_FILTER_IGNORE);
	path_hb->add_theme_constant_override("separation", 0);
	add_child(path_hb);

	hidden_folders_button = _create_button(path_hb, callable_mp(this, &FileSystemPathBar::_show_hidden_folders));
	hidden_folders_button->set_accessibility_name(TTRC("Hidden Folders"));

	folders_hb = memnew(HBoxContainer);
	folders_hb->set_mouse_filter(MOUSE_FILTER_IGNORE);
	folders_hb->add_theme_constant_override("separation", 0);
	path_hb->add_child(folders_hb);

	file_label = memnew(Label);
	file_label->set_h_size_flags(SIZE_EXPAND_FILL);
	file_label->set_mouse_filter(MOUSE_FILTER_IGNORE);
	file_label->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
	path_hb->add_child(file_label);

	folders_popup = memnew(PopupMenu);
	folders_popup->set_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
	folders_popup->connect("index_pressed", callable_mp(this, &FileSystemPathBar::_popup_index_pressed));
	add_child(folders_popup);
}
