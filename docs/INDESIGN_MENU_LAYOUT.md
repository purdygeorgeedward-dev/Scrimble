# Familiar mobile menus — implementation pass

Android's menu order is now **File, Edit, Layout, Type, Object, Table, View, Window, Help**.
This is a presentation-only relocation of native Scribus/Scrimble actions. It deliberately does not claim feature parity with InDesign or change desktop Scribus behavior.

## Changes
- Layout: previous Page menu, with parent pages and table of contents.
- Type: text frame tool, character/paragraph controls, text threading, case, outlines, text on paths, glyphs, special characters, marks and notes, hyphenation and hidden characters.
- Object: previous Item menu; Transform, Arrange, Fitting, Paths; former Insert retained as Create Frames & Shapes.
- Table: Create Table appears first.
- Edit: duplicate, step and repeat, preferences; Find/Change and Paste Without Formatting.
- File: Place submenu and Package; Export PDF under Export.
- View: snapping under Grids and Guides; Screen Mode; Frame Edges and Text Threads.
- Window: Color, Styles, Utilities and existing panels. Utilities retains the original Extras menu ID for plugins and image-link state.
- Toolbox: Selection and Edit Contents first, Type next, Hand next to Zoom. Pan remains the default mode upon document open. All 23 existing native tools remain available with the same icons and actions.
- 34 registered menu entries or submenus moved; 20 visible menu/submenu labels and 44 action labels updated; no new graphics or fake commands.

## Compatibility
Legacy menu keys are preserved for plugins and callers; QAction IDs, shortcuts, modes, callbacks, checkbox state and document behavior are preserved. The dynamic Window document-list update appends only document actions so nested palettes/Utilities do not multiply every time the menu opens. The desktop menu registration and text are untouched. Built-in labels are translatable. The earlier [command cross-reference](INDESIGN_COMMAND_MAP.md) records original locations and remaining feature gaps.

## Verification and next steps
`python3 tests/scrimble_menu_layout_test.py` compares Android and desktop menu graphs and confirms 293 static action registrations are reachable without loss or duplication, 23 rail actions remain and nine menu headings appear in the intended order. This is a static source regression, not an Android compilation or a UI run.

Next Android build must verify menus in portrait and landscape, small screen overflow, plugin commands/Utilities, active/disabled actions with and without a document, text editing and page operations, dynamic Window menu across multiple documents, native tooltips, Pan/pinch/double tap, and actual menu/tool/panel proportions against the approved references. Preserve existing colors, artwork, touch controls, undo and shortcuts.
