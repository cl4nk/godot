/**************************************************************************/
/*  inspector_dock.h                                                      */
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

#include "editor/docks/editor_dock.h"
#include "editor/editor_data.h"
#include "editor/gui/create_dialog.h"
#include "editor/inspector/editor_inspector.h"
#include "scene/gui/button.h"
#include "scene/gui/dialogs.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/menu_button.h"
#include "scene/gui/tree.h"

class EditorFileDialog;
class EditorObjectSelector;
class MarginContainer;

class InspectorDock : public EditorDock {
	GDCLASS(InspectorDock, EditorDock);

	enum MenuOptions {
		RESOURCE_NEW,
		RESOURCE_LOAD,
		RESOURCE_SAVE,
		RESOURCE_SAVE_AS,
		RESOURCE_SHOW_IN_FILESYSTEM,
		RESOURCE_MAKE_BUILT_IN,
		RESOURCE_COPY,
		RESOURCE_EDIT_CLIPBOARD,
		OBJECT_COPY_PARAMS,
		OBJECT_PASTE_PARAMS,
		OBJECT_UNIQUE_RESOURCES,
		OBJECT_REQUEST_HELP,

		COLLAPSE_ALL,
		EXPAND_ALL,
		EXPAND_REVERTABLE,

		// Matches `EditorPropertyNameProcessor::Style`.
		PROPERTY_NAME_STYLE_RAW,
		PROPERTY_NAME_STYLE_CAPITALIZED,
		PROPERTY_NAME_STYLE_LOCALIZED,

		OBJECT_METHOD_BASE = 500
	};

	EditorData *editor_data = nullptr;

	MarginContainer *inspector_container = nullptr;
	// Always follows the selection, even while another object is pinned, since the rest of the editor relies on it.
	EditorInspector *inspector = nullptr;
	// Shown instead of the other inspector while an object is pinned.
	EditorInspector *pinned_inspector = nullptr;
	ObjectID pinned_object_id;
	Ref<Resource> pinned_resource; // Keeps the pinned object alive if it's a resource.

	ObjectID current_id;

	Button *backward_button = nullptr;
	PopupMenu *backward_popup = nullptr;
	Button *forward_button = nullptr;

	EditorFileDialog *load_resource_dialog = nullptr;
	CreateDialog *new_resource_dialog = nullptr;
	Button *pin_button = nullptr;
	Button *resource_save_button = nullptr;
	MenuButton *resource_extra_button = nullptr;
	LineEdit *search = nullptr;

	MenuButton *object_menu = nullptr;
	EditorObjectSelector *object_selector = nullptr;

	bool info_is_warning = false; // Display in yellow and use warning icon if true.
	Button *info = nullptr;
	AcceptDialog *info_dialog = nullptr;

	int current_option = -1;
	ConfirmationDialog *unique_resources_confirmation = nullptr;
	Tree *unique_resources_list_tree = nullptr;
	LocalVector<StringName> properties_to_unique;

	EditorPropertyNameProcessor::Style property_name_style;
	List<Pair<StringName, Variant>> stored_properties;

	void _prepare_menu();
	void _menu_option(int p_option);
	void _menu_confirm_current();
	void _menu_option_confirm(int p_option, bool p_confirmed);

	void _new_resource();
	void _load_resource(const String &p_type = "");
	void _resource_file_selected(const String &p_file);
	void _save_resource(bool save_as);
	void _unref_resource();
	void _copy_resource();
	void _paste_resource();
	void _prepare_resource_extra_popup();
	Object *_get_current_object() const;
	Ref<Resource> _get_current_resource() const;

	void _info_pressed();
	void _resource_created();
	void _resource_selected(const Ref<Resource> &p_res, const String &p_property);
	void _files_moved(const String &p_old_file, const String &p_new_file);
	void _resource_removed(const Ref<Resource> &p_resource);
	void _edit_forward();
	void _edit_back_pressed();
	void _edit_back_input(const Ref<InputEvent> &p_event);
	void _menu_collapseall();
	void _menu_expandall();
	void _menu_expand_revertable();
	void _select_history(int p_idx);
	void _prepare_history();

	EditorInspector *_create_inspector();
	EditorInspector *_get_shown_inspector() const { return pinned_inspector ? pinned_inspector : inspector; }
	void _set_property_name_style(EditorPropertyNameProcessor::Style p_style);
	void _update_object(Object *p_object);
	void _update_editable_info(Object *p_object);
	void _set_info(const String &p_button_text, const String &p_message, bool p_is_warning);
	void _follow_selection();

	void _pin_toggled(bool p_pinned);
	void _pin_object(Object *p_object);
	void _unpin_object();
	void _update_pinned_object();

	void _property_keyed(const String &p_property, const Variant &p_value, bool p_advance);
	void _object_id_selected(ObjectID p_id);

	virtual void shortcut_input(const Ref<InputEvent> &p_event) override;

private:
	static inline InspectorDock *singleton = nullptr;
	static inline LocalVector<InspectorDock *> docks;

public:
	static constexpr int MAX_DOCKS = 4;

	// The main inspector. The other ones follow it, unless they have a pinned object.
	static InspectorDock *get_singleton() { return singleton; }
	static EditorInspector *get_inspector_singleton() { return singleton->inspector; }
	static const LocalVector<InspectorDock *> &get_docks() { return docks; }

	// Returns the dock inspector that contains the node, or the main one if there is none.
	static EditorInspector *find_inspector(const Node *p_node);
	static void update_inspectors();
	static void cleanup_objects();
	static void set_keying(bool p_active);

	// Scenes and scripts have their own editors, and can be slow to load.
	static bool can_inspect_type(const StringName &p_type);
	static bool can_inspect_dragged_data(const Variant &p_data);
	// Opens another dock at the given place, and pins the dragged resource to it.
	static void inspect_dragged_data(const Variant &p_data, int p_dock_slot, int p_tab_index);

protected:
	static void _bind_methods();
	void _notification(int p_what);

	virtual void save_layout_to_config(Ref<ConfigFile> &p_layout, const String &p_section) const override;
	virtual void load_layout_from_config(const Ref<ConfigFile> &p_layout, const String &p_section) override;

public:
	static String get_object_display_name(Object *p_object);

	void edit_resource(const Ref<Resource> &p_resource);
	void open_resource(const String &p_type);
	void clear();
	void set_info(const String &p_button_text, const String &p_message, bool p_is_warning);
	void update(Object *p_object);
	Container *get_addon_area();
	EditorInspector *get_inspector() { return inspector; }

	EditorPropertyNameProcessor::Style get_property_name_style() const;

	void store_script_properties(Object *p_object);
	void apply_script_properties(Object *p_object);

	InspectorDock(EditorData &p_editor_data);
	~InspectorDock();
};
