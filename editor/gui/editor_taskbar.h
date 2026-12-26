/**************************************************************************/
/*  editor_taskbar.h                                                      */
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

#include "editor/docks/dock_tab_container.h"
#include "scene/gui/texture_progress_bar.h"

class ConfigFile;

class ProgressIndicator : public TextureProgressBar {
	GDCLASS(ProgressIndicator, TextureProgressBar);

protected:
	void _notification(int p_what);
	static void _bind_methods();

	virtual void gui_input(const Ref<InputEvent> &p_event) override;

public:
	ProgressIndicator();
};

// Bar at the bottom of the editor. Its docks open over the editor, and collapse when clicking elsewhere.
class EditorTaskbar : public CollapsibleDockTabContainer {
	GDCLASS(EditorTaskbar, CollapsibleDockTabContainer);

	static constexpr int RESIZE_MARGIN = 6;

	ProgressIndicator *progress_indicator = nullptr;

	HashMap<String, Size2> dock_sizes;
	Rect2 panel_rect; // The part that covers the editor. Empty when collapsed.
	Vector2i resized_edges;

	int _get_bar_height() const;
	Rect2 _get_panel_rect(EditorDock *p_dock) const;
	Vector2i _get_edges_at_position(const Point2 &p_position) const;
	void _on_tab_changed();

protected:
	void _notification(int p_what);

	virtual void input(const Ref<InputEvent> &p_event) override;
	virtual void gui_input(const Ref<InputEvent> &p_event) override;
	virtual void remove_child_notify(Node *p_child) override;

public:
	virtual bool has_point(const Point2 &p_point) const override;
	virtual CursorShape get_cursor_shape(const Point2 &p_pos = Point2()) const override;

	virtual EditorDock::DockLayout get_dock_layout(const EditorDock *p_dock) const override;
	virtual bool can_switch_dock() const override { return true; }
	virtual Rect2 get_floating_dock_rect(EditorDock *p_dock) override;
	virtual Rect2 get_drag_hint_rect() const override;
	virtual void load_selected_tab(int p_idx) override { collapse(); }
	virtual void move_dock_index(EditorDock *p_dock, int p_to_index, bool p_set_current) override;

	void save_layout_to_config(Ref<ConfigFile> p_config_file, const String &p_section) const;
	void load_layout_from_config(Ref<ConfigFile> p_config_file, const String &p_section);

	void update_panel();
	bool is_covering(const Control *p_control) const;

	ProgressIndicator *get_progress_indicator() const { return progress_indicator; }

	EditorTaskbar();
};
