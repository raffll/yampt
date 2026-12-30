# GUI Conventions

## Tooltips

Every new QPushButton, QToolButton or QAction visible in the UI gets a `setToolTip(...)` call immediately after creation. Tooltips are short (under 60 characters), descriptive, in sentence-fragment style with no trailing period.

## Compact Tables

Every `QTableWidget` in settings dialogs (yTranslator and yEditor) sets `table->verticalHeader()->setDefaultSectionSize(24);` because the default row height is too tall for dense tables such as provider lists and shortcut tables. Test rules for such conventions: `testing.md`.

## Panel Padding

Tab panels and dockable view widgets in both apps follow one convention, decided by what the panel's outer layout directly contains. The code is the source of truth for which panel is which; do not keep a per-panel registry.

- Single full-bleed widget (a `QListWidget`, `QTreeView`, `QTreeWidget`, `QPlainTextEdit`, `QTextBrowser`, `QScrollArea` or `QSplitter` that fills the tab): outer margins `(0, 0, 0, 0)`.
- Mixed content (several widgets such as buttons, labels, combo boxes, checkboxes, field rows): outer margins `(2, 2, 2, 2)`.
- Scroll-area inner content (a panel that is a single `QScrollArea`, outer `(0, 0, 0, 0)`): the content layout uses `(4, 4, 4, 4)`. This is the only place `4` is used.
- Equivalent panels in the two apps use the same padding for the same structure. If a panel's structure changes (gains a button), re-derive its padding.
- Not covered: top-level window containers (main-window central layout, main workspace layout) and per-row or per-item layouts inside a panel.

## Enable vs Hide

- Disabled: the control stays visible but greyed out and non-interactive (`setEnabled(false)`). Never remove or hide a control to express "disabled".
- Hidden: the control is not in the UI at all. Use it only when the control is irrelevant in the current context, not when it is temporarily unavailable.
- A request to "enable" or "disable" toggles the enabled state; "show" or "hide" adds or removes the control.
- Every menu item (context or menu bar) stays in the menu regardless of state. When its precondition is not met, add it with `setEnabled(false)` so it appears greyed; omit it only when it is fundamentally irrelevant to the node or context.

## Dialogs

- A confirmation dialog asks one question, and its buttons name the action ("Delete", not "Yes").
- An error message starts with what failed, in plain words. Technical detail goes below it or in the log.

## No Keyboard Shortcuts Without Confirmation

Never add, remove or change keyboard shortcuts (menu accelerators, QAction shortcuts, QShortcut, any key sequence) without explicit user approval. Propose the shortcut and wait for confirmation.

## Consistent Across Apps

When a feature or pattern exists in one app, use the same approach in the other if applicable: the shared settings store and INI key naming, View menu toggles (same action names, `QAction::toggled` to `QWidget::setVisible`), toolbar button naming, and the session save/restore pattern. Before building something new, check whether the other app already solved it and replicate that pattern.
