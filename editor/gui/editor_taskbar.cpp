/**************************************************************************/
/*  editor_taskbar.cpp                                                    */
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

#include "editor_taskbar.h"

#include "core/io/config_file.h"
#include "core/object/callable_mp.h"
#include "editor/docks/editor_dock.h"
#include "editor/docks/editor_dock_manager.h"
#include "editor/editor_node.h"
#include "editor/editor_string_names.h"
#include "editor/gui/editor_title_bar.h"
#include "editor/gui/editor_toaster.h"
#include "editor/gui/editor_version_button.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/separator.h"
#include "scene/resources/style_box_flat.h"

void EditorTaskbar::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			set_accessibility_region(true);
			set_accessibility_name(TTRC("Taskbar"));
			set_anchors_preset(PRESET_BOTTOM_WIDE);
			set_v_grow_direction(GROW_DIRECTION_BEGIN);
			connect(SceneStringName(minimum_size_changed), callable_mp(this, &EditorTaskbar::update_panel));
			update_panel();
		} break;

		case NOTIFICATION_DRAG_BEGIN: {
			// Don't cover the slots where the dock can be dropped.
			if (EditorDockManager::get_singleton()->_get_dock_tab_dragged()) {
				collapse();
			}
		} break;
	}
}

void EditorTaskbar::input(const Ref<InputEvent> &p_event) {
	// Clicks in other windows, such as the ones opened by the dock, aren't received here.
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_null() || !mb->is_pressed()) {
		return;
	}
	const MouseButton button = mb->get_button_index();
	if (button != MouseButton::LEFT && button != MouseButton::RIGHT && button != MouseButton::MIDDLE) {
		return;
	}
	mb = make_input_local(mb);
	if (!has_point(mb->get_position())) {
		collapse();
	}
}

void EditorTaskbar::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid() && mb->get_button_index() == MouseButton::LEFT) {
		if (mb->is_pressed()) {
			resized_edges = _get_edges_at_position(mb->get_position());
		} else if (resized_edges != Vector2i()) {
			resized_edges = Vector2i();
			EditorNode::get_singleton()->save_editor_layout_delayed();
		}
	}

	Ref<InputEventMouseMotion> mm = p_event;
	if (mm.is_valid() && resized_edges != Vector2i() && !is_collapsed()) {
		Size2 new_size = panel_rect.size;
		if (resized_edges.x) {
			new_size.x = is_layout_rtl() ? panel_rect.get_end().x - mm->get_position().x : mm->get_position().x - panel_rect.position.x;
		}
		if (resized_edges.y) {
			new_size.y = panel_rect.get_end().y - mm->get_position().y;
		}
		dock_sizes[get_dock(get_current_tab())->get_effective_layout_key()] = new_size;
		update_panel();
	}
}

void EditorTaskbar::remove_child_notify(Node *p_child) {
	if (p_child == get_current_tab_control()) {
		// Don't open another dock instead.
		collapse();
	}
	CollapsibleDockTabContainer::remove_child_notify(p_child);
}

bool EditorTaskbar::has_point(const Point2 &p_point) const {
	return p_point.y >= panel_rect.size.y ? CollapsibleDockTabContainer::has_point(p_point) : panel_rect.has_point(p_point);
}

Control::CursorShape EditorTaskbar::get_cursor_shape(const Point2 &p_pos) const {
	const Vector2i edges = resized_edges == Vector2i() ? _get_edges_at_position(p_pos) : resized_edges;
	if (edges.x && edges.y) {
		return is_layout_rtl() ? CURSOR_FDIAGSIZE : CURSOR_BDIAGSIZE;
	}
	if (edges.x) {
		return CURSOR_HSIZE;
	}
	if (edges.y) {
		return CURSOR_VSIZE;
	}
	return CollapsibleDockTabContainer::get_cursor_shape(p_pos);
}

int EditorTaskbar::_get_bar_height() const {
	return get_internal_container()->get_combined_minimum_size().y + get_theme_stylebox(SNAME("tabbar_background"))->get_minimum_size().y;
}

Rect2 EditorTaskbar::_get_panel_rect(EditorDock *p_dock) const {
	const Control *bar = get_parent_control();
	const Size2 max_size = Size2(bar->get_size().x, bar->get_global_position().y - EditorNode::get_title_bar()->get_global_rect().get_end().y);

	// Display vertical docks as a column above their tab, and the others on the whole width.
	const bool is_column = get_dock_layout(p_dock) == EditorDock::DOCK_LAYOUT_VERTICAL;
	const Size2 *stored_size = dock_sizes.getptr(p_dock->get_effective_layout_key());
	Size2 size = stored_size ? *stored_size : Size2(350, is_column ? 600 : 300) * EDSCALE;
	if (!is_column) {
		size.x = max_size.x;
	}
	const Size2 min_size = p_dock->get_combined_minimum_size() + get_theme_stylebox(SNAME("BottomPanel"), EditorStringName(EditorStyles))->get_minimum_size() + Size2(is_column ? 1 : 0, 1) * RESIZE_MARGIN * EDSCALE;
	size = size.max(min_size).min(max_size);

	const Rect2 tab_rect = get_tab_bar()->get_tab_rect(get_tab_idx_from_control(p_dock));
	real_t position = get_tab_bar()->get_global_position().x - get_global_position().x + tab_rect.position.x;
	if (is_layout_rtl()) {
		position += tab_rect.size.x - size.x;
	}
	return Rect2(Point2(CLAMP(position, 0, max_size.x - size.x), 0), size);
}

Vector2i EditorTaskbar::_get_edges_at_position(const Point2 &p_position) const {
	if (!panel_rect.has_point(p_position)) {
		return Vector2i();
	}
	const int margin = RESIZE_MARGIN * EDSCALE;
	const bool is_column = get_dock_layout(get_dock(get_current_tab())) == EditorDock::DOCK_LAYOUT_VERTICAL;
	const real_t distance = is_layout_rtl() ? p_position.x - panel_rect.position.x : panel_rect.get_end().x - p_position.x;
	return Vector2i(is_column && distance <= margin, p_position.y <= margin);
}

void EditorTaskbar::_on_tab_changed() {
	_update_popup();
	update_panel();
}

void EditorTaskbar::update_panel() {
	if (!is_inside_tree()) {
		return;
	}

	const int bar_height = _get_bar_height();
	get_parent_control()->set_custom_minimum_size(Size2(0, bar_height));

	EditorDock *dock = get_dock(get_current_tab());
	set_process_input(dock);
	if (!dock) {
		panel_rect = Rect2();
		remove_theme_style_override(SceneStringName(panel));
		set_offset(SIDE_TOP, -bar_height);
		return;
	}
	panel_rect = _get_panel_rect(dock);

	// Limit the panel to its rect, and keep some space to resize it.
	const real_t left_space = panel_rect.position.x;
	const real_t right_space = get_parent_control()->get_size().x - panel_rect.get_end().x;
	// The content is mirrored in right-to-left layouts, but not the background.
	const bool rtl = is_layout_rtl();
	const bool is_column = get_dock_layout(dock) == EditorDock::DOCK_LAYOUT_VERTICAL;
	const real_t resize_margin = RESIZE_MARGIN * EDSCALE;
	Ref<StyleBoxFlat> panel_style = get_theme_stylebox(SNAME("BottomPanel"), EditorStringName(EditorStyles))->duplicate();
	panel_style->set_content_margin(SIDE_TOP, panel_style->get_margin(SIDE_TOP) + resize_margin);
	panel_style->set_content_margin(SIDE_LEFT, panel_style->get_margin(SIDE_LEFT) + (rtl ? right_space : left_space));
	panel_style->set_content_margin(SIDE_RIGHT, panel_style->get_margin(SIDE_RIGHT) + (rtl ? left_space : right_space) + (is_column ? resize_margin : 0));
	panel_style->set_expand_margin(SIDE_LEFT, -left_space);
	panel_style->set_expand_margin(SIDE_RIGHT, -right_space);
	panel_style->set_shadow_color(Color(0, 0, 0, 0.3));
	panel_style->set_shadow_size(8 * EDSCALE);
	add_theme_style_override(SceneStringName(panel), panel_style);

	set_offset(SIDE_TOP, -bar_height - panel_rect.size.y);
}

bool EditorTaskbar::is_covering(const Control *p_control) const {
	if (is_collapsed() || p_control->get_window() != get_window()) {
		return false;
	}
	return Rect2(get_global_position() + panel_rect.position, panel_rect.size).intersects(p_control->get_global_rect());
}

EditorDock::DockLayout EditorTaskbar::get_dock_layout(const EditorDock *p_dock) const {
	return p_dock->get_available_layouts().has_flag(EditorDock::DOCK_LAYOUT_HORIZONTAL) ? EditorDock::DOCK_LAYOUT_HORIZONTAL : EditorDock::DOCK_LAYOUT_VERTICAL;
}

Rect2 EditorTaskbar::get_floating_dock_rect(EditorDock *p_dock) {
	if (p_dock->is_visible_in_tree()) {
		return DockTabContainer::get_default_floating_dock_rect(p_dock);
	}
	Rect2 rect = _get_panel_rect(p_dock);
	rect.position += get_parent_control()->get_screen_position() - Vector2(0, rect.size.y);
	return rect;
}

Rect2 EditorTaskbar::get_drag_hint_rect() const {
	return get_parent_control()->get_global_rect();
}

void EditorTaskbar::move_dock_index(EditorDock *p_dock, int p_to_index, bool p_set_current) {
	// Docks moved here only add a tab, they shouldn't cover the editor until it is clicked.
	CollapsibleDockTabContainer::move_dock_index(p_dock, p_to_index, false);
}

void EditorTaskbar::save_layout_to_config(Ref<ConfigFile> p_config_file, const String &p_section) const {
	Dictionary sizes;
	for (const KeyValue<String, Size2> &E : dock_sizes) {
		sizes[E.key] = E.value / EDSCALE;
	}
	p_config_file->set_value(p_section, "taskbar_dock_sizes", sizes);
}

void EditorTaskbar::load_layout_from_config(Ref<ConfigFile> p_config_file, const String &p_section) {
	const Dictionary sizes = p_config_file->get_value(p_section, "taskbar_dock_sizes", Dictionary());
	for (const KeyValue<Variant, Variant> &E : sizes) {
		dock_sizes[E.key] = (Size2)E.value * EDSCALE;
	}
}

EditorTaskbar::EditorTaskbar() :
		CollapsibleDockTabContainer(EditorDock::DOCK_SLOT_TASKBAR) {
	layout = (EditorDock::DockLayout)(EditorDock::DOCK_LAYOUT_VERTICAL | EditorDock::DOCK_LAYOUT_HORIZONTAL);
	grid_rect = Rect2i(0, 8, 8, 1);

	get_tab_bar()->connect("tab_changed", callable_mp(this, &EditorTaskbar::_on_tab_changed).unbind(1));

	HBoxContainer *status_hbox = memnew(HBoxContainer);
	status_hbox->set_mouse_filter(MOUSE_FILTER_IGNORE);
	get_internal_container()->add_child(status_hbox);

	status_hbox->add_child(memnew(VSeparator));
	status_hbox->add_child(memnew(EditorToaster));

	// NOTE: This is currently used only for ExportTemplateManager and hard-coded for that task.
	progress_indicator = memnew(ProgressIndicator);
	progress_indicator->set_v_size_flags(SIZE_SHRINK_CENTER);
	progress_indicator->hide();
	status_hbox->add_child(progress_indicator);

	EditorVersionButton *version_btn = memnew(EditorVersionButton(EditorVersionButton::FORMAT_BASIC));
	// Fade out the version label to be less prominent, but still readable.
	version_btn->set_self_modulate(Color(1, 1, 1, 0.65));
	version_btn->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
	status_hbox->add_child(version_btn);

	// Add a dummy control node for horizontal spacing.
	Control *h_spacer = memnew(Control);
	status_hbox->add_child(h_spacer);
}

void ProgressIndicator::_notification(int p_what) {
	if (p_what == NOTIFICATION_THEME_CHANGED) {
		const Ref<Texture2D> ring_texture = get_editor_theme_icon(SNAME("ProgressRing"));
		set_progress_texture(ring_texture);
		set_tint_progress(get_theme_color(SNAME("accent_color"), EditorStringName(Editor)));
		set_under_texture(ring_texture);
	}
}

void ProgressIndicator::_bind_methods() {
	ADD_SIGNAL(MethodInfo("clicked"));
}

void ProgressIndicator::gui_input(const Ref<InputEvent> &p_event) {
	Ref<InputEventMouseButton> mb = p_event;
	if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MouseButton::LEFT) {
		emit_signal("clicked");
	}
}

ProgressIndicator::ProgressIndicator() {
	set_fill_mode(FILL_CLOCKWISE);
	set_tint_under(Color());
	set_step(0.0);
	set_max(1.0);
}
