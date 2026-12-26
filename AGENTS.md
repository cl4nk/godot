# Fork guidelines

This fork carries editor UX patches on top of an official Godot release.
Code written here must read as if a Godot maintainer wrote it.

`CONTRIBUTING.md`, `.clang-format`, `.clang-tidy` and `.pre-commit-config.yaml` are the reference.
This file only adds what they don't say. If they disagree with it, they win.

## Branches and commits

- `master` mirrors an official release. Never commit to it.
- `mh2d/<version>` holds the patches. One commit per issue, so each one can be dropped or rebased alone.
- Titles follow upstream: English, imperative, under 72 characters, no issue number.
  The body says why, then names the issue (`Issue: cl4nk/godot#2`).
- Fix a mistake in the commit that made it, as long as that commit isn't pushed.
- Before writing a feature, search upstream pull requests. Reuse a good one and credit its author.
- Upstream requires AI disclosure on issues and pull requests, see `CONTRIBUTING.md`.

## Naming

| What | Style | Example |
|---|---|---|
| Class, enum type | `PascalCase` | `EditorDockManager`, `DockSlot` |
| Function, variable | `snake_case` | `update_docks_menu()`, `max_drawn_tab` |
| Parameter | `p_` prefix | `p_dock` |
| Output parameter | `r_` prefix | `r_error` |
| Private or internal method, signal callback | `_` prefix | `_docks_menu_option()` |
| Constant, enum value | `UPPER_CASE` | `DOCK_SLOT_BOTTOM` |
| Boolean getter | `is_`, `has_`, `can_` | `is_closable()` |

- Use the words the neighboring code already uses. In `TabBar`, a scroll button is a "scroll button", not an "arrow".
- No abbreviation the file doesn't already have.

## C++

- Use Godot types: `Vector`, `LocalVector`, `HashMap`, `String`, `Ref<T>`, `memnew`/`memdelete`. No STL containers, no exceptions.
- No `auto`, except where the type can't be written. No lambda where a method and `callable_mp()` do the job.
- Always use braces. Return early instead of nesting.
- Check arguments of public methods with `ERR_FAIL_*` macros, not `if` and a print.
- Include what you use, nothing more. Forward declare in headers.
- Text the user can read goes through `TTR()` or `TTRC()`. Sizes in the editor are multiplied by `EDSCALE`.
- Names used on hot paths are cached with `SNAME()` or `SceneStringName()`.

## Simple

- Make the smallest change that solves the issue. No refactoring on the side: it makes the next rebase harder.
- Extend what exists before adding a class, a signal or a setting.
- When a change needs the same edit in several places, extract one helper and use it in all of them.
- Comments say why, in full sentences ending with a period. The code says what.
- `scene/`, `core/` and `servers/` ship with games. Behavior there must stay identical unless a new option is turned on.
- Don't change file formats (`.tscn`, `.tres`, `.import`) or remove public API. Projects must still open in official Godot.

## Fast

- No work per frame. React to a signal or a notification, and only redraw or lay out when something changed.
- Group repeated updates of one frame with `call_deferred()`, as `FileSystemDock::_update_import_dock()` does.
- Take a `const &` for `String`, `Vector` and `Ref<T>`. Iterate with `for (const T &E : list)`.
- Don't load a resource only to learn its type: use `ResourceLoader::get_resource_type()`.
- Measure before adding a cache or anything clever, and say what was measured in the commit body.

## Done means

1. `clang-format` (version in `.pre-commit-config.yaml`) leaves the changed files alone, and `codespell` is quiet.
2. The editor builds with `dev_build=yes` and no new warning.
3. New or changed behavior in `scene/` or `core/` has a unit test in `tests/`.
4. New properties, theme items and editor settings are documented in `doc/classes/`.
5. The change was tried in a running editor, including the classic and modern themes when it draws something.
