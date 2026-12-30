# GUI Conventions

## Tooltips

Give every new QPushButton, QToolButton or QAction that is visible in the UI a `setToolTip(...)` call. Put the call immediately after you create the control. Keep tooltips short (under 60 characters) and descriptive. Write them as sentence fragments with no trailing period.

## Compact Tables

Every `QTableWidget` in the settings dialogs (yTranslator and yEditor) must call `table->verticalHeader()->setDefaultSectionSize(24);`. The default row height is too tall for dense tables, such as the provider lists and shortcut tables. The test rules for conventions like this are in `testing.md`.

## Panel Padding

Tab panels and dockable view widgets in both apps follow one convention. The convention depends on what the panel's outer layout directly contains. The code is the source of truth for which panel is which. Do not keep a per-panel registry.

- Single full-bleed widget: set the outer margins to `(0, 0, 0, 0)`. This applies when one widget fills the tab. That widget is a `QListWidget`, `QTreeView`, `QTreeWidget`, `QPlainTextEdit`, `QTextBrowser`, `QScrollArea` or `QSplitter`.
- Mixed content: set the outer margins to `(2, 2, 2, 2)`. This applies when the layout holds several widgets, such as buttons, labels, combo boxes, checkboxes and field rows.
- Scroll-area inner content: set the content layout to `(4, 4, 4, 4)`. This applies to a panel that is a single `QScrollArea` with outer margins `(0, 0, 0, 0)`. This is the only place that uses `4`.
- Equivalent panels in the two apps use the same padding for the same structure. If a panel's structure changes (for example, it gains a button), work out its padding again.
- These layouts are not covered: top-level window containers (the main-window central layout and the main workspace layout), and per-row or per-item layouts inside a panel.

## Enable vs Hide

- Disabled means the control stays visible, greyed out and non-interactive (`setEnabled(false)`). Never remove or hide a control to show that it is disabled.
- Hidden means the control is not in the UI at all. Hide a control only when it is irrelevant in the current context. Do not hide it when it is only temporarily unavailable.
- A request to "enable" or "disable" a control toggles its enabled state. A request to "show" or "hide" a control adds it to the UI or removes it.
- Every menu item (context menu or menu bar) stays in the menu in every state. When its precondition is not met, add it with `setEnabled(false)` so it appears greyed. Leave it out only when it is fundamentally irrelevant to the node or context.

## Dialogs

- A confirmation dialog asks one question. Its buttons name the action ("Delete", not "Yes").
- An error message starts with what failed, in plain words. Put the technical detail below it or in the log.

## No Keyboard Shortcuts Without Confirmation

Never add, remove or change keyboard shortcuts without explicit user approval. This covers menu accelerators, QAction shortcuts, QShortcut and any other key sequence. Propose the shortcut and wait for confirmation.

## Consistent Across Apps

When a feature or pattern exists in one app, use the same approach in the other app where it applies. This covers:

- the shared settings store and INI key naming
- View menu toggles (same action names, `QAction::toggled` to `QWidget::setVisible`)
- toolbar button naming
- the session save/restore pattern

Before you build something new, check whether the other app already solved it. If it did, copy that pattern.
