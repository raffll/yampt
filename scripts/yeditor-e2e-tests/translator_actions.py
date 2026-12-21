"""Click points and rectangles of the yTranslator window, derived from UI Automation rectangles.

Library, imported by the yTranslator end-to-end scripts. Every point comes from the live window (the record table cells,
the two translation editors), never from pixel constants, so the scripts do not depend on screen resolution, DPI or
window size. All returned points and boxes are window-relative, as click_input(coords=...) and an image crop of the
window expect.
"""

from yeditor_actions import step_error_t

table_class = "record_table_view_t"
editor_class = "translation_edit_view_t"


def record_table(window):
    tables = [control for control in window.descendants(control_type="Table")
              if control.element_info.class_name == table_class and control.is_visible()]
    if not tables:
        raise step_error_t("record table not found")
    return tables[0]


def window_relative(window, rect):
    window_rect = window.rectangle()
    return (rect.left - window_rect.left, rect.top - window_rect.top,
            rect.right - window_rect.left, rect.bottom - window_rect.top)


def centre(box):
    left, top, right, bottom = box
    return (left + right) // 2, (top + bottom) // 2


def row_point(window, row_index):
    """Centre of the leftmost cell of the table row at row_index (0 is the top visible row)."""
    cells = [cell.element_info.rectangle for cell in record_table(window).descendants(control_type="DataItem")]
    row_tops = sorted({cell.top for cell in cells})
    if row_index >= len(row_tops):
        raise step_error_t(f"table row {row_index} not shown ({len(row_tops)} rows)")
    row_cells = [cell for cell in cells if cell.top == row_tops[row_index]]
    return centre(window_relative(window, min(row_cells, key=lambda rect: rect.left)))


def visible_editors(window):
    """The read-only original editor and the translation editor, left to right."""
    found = [control for control in window.descendants(control_type="Edit")
             if control.element_info.class_name == editor_class and control.is_visible()]
    if len(found) < 2:
        raise step_error_t(f"expected the original and translation editors, found {len(found)}")
    return sorted(found, key=lambda control: control.element_info.rectangle.left)


def original_panel_box(window):
    return window_relative(window, visible_editors(window)[0].element_info.rectangle)


def translation_editor_point(window):
    return centre(window_relative(window, visible_editors(window)[-1].element_info.rectangle))
