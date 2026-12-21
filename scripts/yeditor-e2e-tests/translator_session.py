"""User-level driver of the yTranslator window for the common-path end-to-end scripts (library).
translator_session_t launches the snapshot exe from a workbench_t, and wraps what a user does: open a dictionary from
the sidebar, click a row, type and commit a translation, press status keys, switch tabs, use the toolbar search and the
Find & Replace tab, read the table cells, the title and the status bar. Controls are found by UI Automation type, class
name, visible text and position (the toolbar is the topmost row), never by pixel constants.
"""
import subprocess
import time
import ui_driver
from translator_actions import translation_editor_point, visible_editors
from yeditor_actions import poll, step_error_t

main_window = r"^yTranslator"
table_class = "record_table_view_t"
special_keys = "{}^%+()~"
settle_seconds = 1.0


def display_key(key):
    """The Key column shows the sub-type separator ^ as a bullet."""
    return key.replace("^", " \u2022 ")


def escape_keys(text):
    """Text for type_keys: pywinauto special characters are braced, spaces are typed."""
    return "".join("{" + char + "}" if char in special_keys else char for char in text)


class translator_session_t:
    def __init__(self, bench):
        self.bench = bench

    def window(self):
        return ui_driver.find_window(main_window, 10)

    def launch(self):
        self.bench.stop_instances()
        time.sleep(1.0)
        subprocess.Popen([self.bench.exe_path("yTranslator.exe")], cwd=self.bench.app_dir)
        poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
        time.sleep(3.0)
        self.window().set_focus()

    def stop(self):
        self.bench.stop_instances()

    def press(self, keys):
        self.window().type_keys(keys, with_spaces=True, set_foreground=True)
        time.sleep(settle_seconds)

    def tab(self, name):
        def find():
            for item in self.window().descendants(control_type="TabItem"):
                if item.element_info.name == name and item.is_visible():
                    return item
            return None
        poll(f"tab {name}", find, 10).click_input()
        time.sleep(settle_seconds)

    def sidebar_item(self, name):
        for item in self.window().descendants(control_type="TreeItem"):
            if item.element_info.name == name:
                return item
        return None

    def open_dictionary(self, name):
        self.tab("Files")
        poll(f"{name} in the sidebar", lambda: self.sidebar_item(name), 20).click_input()
        poll(f"rows of {name}", lambda: self.rows(), 15)
        time.sleep(settle_seconds)

    def table(self):
        for control in self.window().descendants(control_type="Table"):
            if control.element_info.class_name == table_class and control.is_visible():
                return control
        raise step_error_t("record table not found")

    def column_names(self):
        headers = [header for header in self.table().descendants(control_type="Header") if header.element_info.name]
        return [header.element_info.name for header in sorted(headers, key=lambda item: item.element_info.rectangle.left)]

    def row_cells(self):
        """Table rows top to bottom, each a list of (name, DataItem) left to right."""
        cells = [cell for cell in self.table().descendants(control_type="DataItem") if cell.element_info.rectangle.width() > 0]
        tops = sorted({cell.element_info.rectangle.top for cell in cells})
        return [sorted([cell for cell in cells if cell.element_info.rectangle.top == top],
                       key=lambda item: item.element_info.rectangle.left) for top in tops]

    def rows(self):
        """Visible rows as {column name: cell text}."""
        names = self.column_names()
        return [dict(zip(names, [cell.element_info.name or "" for cell in row])) for row in self.row_cells()]

    def row_for(self, key):
        found = [row for row in self.rows() if row.get("Key") == display_key(key)]
        if not found:
            raise step_error_t(f"row {key} not shown, rows {[row.get('Key') for row in self.rows()]}")
        return found[0]

    def shown_keys(self):
        return [row["Key"] for row in self.rows()]

    def click_row(self, key):
        for row in self.row_cells():
            if any(cell.element_info.name == display_key(key) for cell in row):
                self.window().set_focus()
                row[1].click_input()
                time.sleep(settle_seconds)
                return
        raise step_error_t(f"row {key} not shown")

    def original_text(self):
        return visible_editors(self.window())[0].window_text()

    def translation_text(self):
        return visible_editors(self.window())[-1].window_text()

    def type_translation(self, text):
        window = self.window()
        window.set_focus()
        window.click_input(coords=translation_editor_point(window))
        time.sleep(0.3)
        self.press("^a" + escape_keys(text))

    def commit(self):
        self.press("+{ENTER}")

    def save(self):
        self.press("^s")
        time.sleep(0.5)

    def title(self):
        return self.window().window_text()

    def status_texts(self):
        """Labels of the bottom-most row of QLabels, which is the status bar."""
        labels = [label.element_info for label in self.window().descendants(control_type="Text")
                  if label.element_info.class_name == "QLabel" and label.element_info.rectangle.width() > 0]
        if not labels:
            return []
        lowest = max(labels, key=lambda info: info.rectangle.top).rectangle
        return [info.name or "" for info in labels
                if info.rectangle.top < lowest.bottom and info.rectangle.bottom > lowest.top]

    def status_message(self):
        bars = [bar for bar in self.window().descendants(control_type="StatusBar")]
        names = [bar.element_info.name or "" for bar in bars] + [bar.window_text() for bar in bars]
        return " | ".join(name for name in names if name) + " | " + " | ".join(self.status_texts())

    def shown_count_text(self):
        found = [text for text in self.status_texts() if text.endswith(" shown")]
        return found[0] if found else ""

    def list_item(self, label):
        for item in self.window().descendants(control_type="ListItem"):
            if item.is_visible() and (item.element_info.name or "").endswith(label):
                return item
        raise step_error_t(f"list item {label} not found")

    def pick_list_item(self, tab_name, label):
        self.tab(tab_name)
        self.list_item(label).click_input()
        time.sleep(settle_seconds)

    def toolbar_field(self):
        fields = [edit for edit in self.window().descendants(control_type="Edit")
                  if edit.element_info.class_name == "QLineEdit" and edit.is_visible()]
        return min(fields, key=lambda edit: edit.element_info.rectangle.top)

    def toolbar_button(self, label):
        buttons = [button for button in self.window().descendants()
                   if button.element_info.name == label and button.is_visible()
                   and button.element_info.control_type in ("Button", "CheckBox")]
        return min(buttons, key=lambda button: button.element_info.rectangle.top)

    def set_toolbar_text(self, text):
        field = self.toolbar_field()
        field.click_input()
        self.press("^a{BACKSPACE}")
        if text:
            self.press(escape_keys(text))

    def set_toolbar_toggle(self, label, wanted):
        button = self.toolbar_button(label)
        if bool(button.get_toggle_state()) != wanted:
            button.click_input()
            time.sleep(settle_seconds)
        return bool(self.toolbar_button(label).get_toggle_state())

    def clear_toolbar(self):
        self.toolbar_button("Clear").click_input()
        time.sleep(settle_seconds)

    def replace_fields(self):
        """The Find and Replace line edits of the Find & Replace tab, top first."""
        fields = [edit for edit in self.window().descendants(control_type="Edit")
                  if edit.element_info.class_name == "QLineEdit" and edit.is_visible()]
        fields.sort(key=lambda edit: edit.element_info.rectangle.top)
        if len(fields) < 3:
            raise step_error_t(f"Find & Replace fields not shown ({len(fields)} line edits)")
        return fields[1], fields[2]

    def replace_all(self, find_text, replace_text):
        self.tab("Find & Replace")
        find_field, replace_field = self.replace_fields()
        for field, text in ((find_field, find_text), (replace_field, replace_text)):
            field.click_input()
            self.press("^a{BACKSPACE}" + escape_keys(text))
        button = [item for item in self.window().descendants(control_type="Button")
                  if item.element_info.name == "Replace All" and item.is_visible()][0]
        button.click_input()
        time.sleep(settle_seconds)

    def combo_by_index(self, index):
        combos = [combo for combo in self.window().descendants(control_type="ComboBox") if combo.is_visible()]
        return sorted(combos, key=lambda combo: combo.element_info.rectangle.left)[index]

    def suggestion_text(self):
        table_left = self.table().element_info.rectangle.left
        for edit in self.window().descendants(control_type="Edit"):
            if edit.element_info.class_name == "QPlainTextEdit" and edit.element_info.rectangle.right <= table_left:
                if edit.is_visible():
                    return edit.window_text()
        return ""

    def click_button(self, label):
        buttons = [item for item in self.window().descendants(control_type="Button")
                   if item.element_info.name == label and item.is_visible()]
        if not buttons:
            raise step_error_t(f"button {label} not found")
        buttons[0].click_input()
        time.sleep(settle_seconds)
