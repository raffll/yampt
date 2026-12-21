"""Extra yEditor user actions for the common-path end-to-end scripts (library, used with yeditor_actions.py).
common_app_t adds what those scripts need on top of yeditor_app_t: reading a record-view cell and the two preview panes,
reading context-menu labels, the Log tab text, toggling a toolbar check box, Create New Plugin and Clean All. Every
control is reached by the means yeditor_actions.py already uses (UIA names, automation ids that carry the view class
name, mouse clicks); nothing here needs a production change.
"""
import time
import ui_driver
import re
from yeditor_actions import (act, main_window, poll, preview_marker, record_view_marker, step_error_t,
                             yeditor_app_t)
new_plugin_dialog = r"^New Plugin$"
menu_bar_labels = {"System", "File", "View", "Tools"}
log_view_marker = "messages_view_t"
def row_cell_texts(row_label, window):
    """{column left edge: text} of the record-view row whose first column reads row_label."""
    items = [item for item in window.descendants(control_type="TreeItem")
             if record_view_marker in (item.element_info.automation_id or "")]
    labels = [item for item in items if item.element_info.name == row_label]
    if not labels:
        raise step_error_t(f"record row '{row_label}' not found")
    row_top = labels[0].element_info.rectangle.top
    return {item.element_info.rectangle.left: item.element_info.name or "" for item in items
            if item.element_info.rectangle.top == row_top}
class common_app_t(yeditor_app_t):
    def column_headers(self):
        """[(name, left edge)] of the record-view columns, in screen order."""
        headers = [element for element in self.window().descendants()
                   if element.element_info.control_type in ("Header", "HeaderItem")
                   and record_view_marker in (element.element_info.automation_id or "")
                   and element.element_info.name]
        return sorted(((element.element_info.name, element.element_info.rectangle.left) for element in headers),
                      key=lambda pair: pair[1])
    def cell_text(self, row_label, column_text):
        """Text of the record-view cell in row `row_label` under the column whose header contains `column_text`."""
        matches = [left for name, left in self.column_headers() if column_text in name]
        if not matches:
            raise step_error_t(f"no record-view column containing '{column_text}'")
        texts = row_cell_texts(row_label, self.window())
        near = [left for left in texts if abs(left - matches[0]) <= 2]
        if not near:
            raise step_error_t(f"no cell of row '{row_label}' under column '{column_text}'")
        return texts[near[0]]
    def preview_values(self):
        """(previous plugin text, selected plugin text) of the two preview panes under the record view."""
        editors = [element for element in self.window().descendants(control_type="Edit")
                   if preview_marker in (element.element_info.automation_id or "")]
        if len(editors) < 2:
            raise step_error_t("preview panes not found")
        ordered = sorted(editors, key=lambda element: element.element_info.rectangle.left)
        return ordered[0].iface_value.CurrentValue, ordered[1].iface_value.CurrentValue
    def compare_cell(self, row_label, column_regex):
        self.click_cell(row_label, column_regex)
        return self.preview_values()
    @staticmethod
    def popup_labels():
        labels = act("popup_items", "-")["items"]
        act("keys", main_window, "{ESC}")
        return [label for label in labels if label not in menu_bar_labels]
    def nav_menu_labels(self, title_regex):
        self.click_nav(title_regex, button="right")
        return self.popup_labels()
    def cell_menu_labels(self, row_label, column_regex):
        self.click_cell(row_label, column_regex)
        self.click_cell(row_label, column_regex, button="right")
        return self.popup_labels()
    def cell_menu(self, row_label, column_regex, action_label):
        self.click_cell(row_label, column_regex)
        self.click_cell(row_label, column_regex, button="right")
        act("popup_click", "-", action_label)
        time.sleep(1.0)
    def log_text(self):
        """Text of the Log tab (the same lines the file log has, with a clock prefix)."""
        act("click", main_window, "Log", type="TabItem", mouse=True)
        time.sleep(0.8)
        views = [element for element in self.window().descendants(control_type="Edit")
                 if log_view_marker in (element.element_info.automation_id or "")]
        if not views:
            raise step_error_t("Log tab text not found")
        return views[0].iface_value.CurrentValue
    def log_has(self, fragment):
        return any(fragment in line for line in self.log_text().splitlines())
    def set_toolbar_check(self, label, wanted):
        boxes = self.window().descendants(control_type="CheckBox", title=label)
        if not boxes:
            raise step_error_t(f"toolbar check box '{label}' not found")
        if bool(boxes[0].get_toggle_state()) == wanted:
            return
        act("click", main_window, label, type="CheckBox", mouse=True)
        time.sleep(1.5)
    def visible_ids(self, wanted_ids):
        """The record ids among wanted_ids that are listed in the navigation tree right now."""
        titles = {title.replace("[Excluded] ", "").replace("[Locked] ", "") for title in self.nav_titles()}
        return [record_id for record_id in wanted_ids if record_id in titles]
    def listed_ids(self, wanted_ids):
        """Record ids among wanted_ids that the tree lists after every plugin node is expanded, last plugin first."""
        plugin_titles = [title for title in self.nav_titles() if re.search(r"\[\d{3}\]", title)]
        for title in reversed(plugin_titles):
            self.click_nav(re.escape(title) + "$")
            self.window().type_keys("*", set_foreground=True)
            time.sleep(1.0)
        return self.visible_ids(wanted_ids)
    def create_new_plugin(self, file_name):
        act("click", main_window, "Create New Plugin", type="Button", mouse=True)
        dialog = poll("New Plugin dialog", lambda: ui_driver.find_window(new_plugin_dialog, 2), 15)
        field = dialog.descendants(control_type="Edit")[0]
        field.set_edit_text(file_name)
        act("click", new_plugin_dialog, "OK", type="Button", mouse=True)
        time.sleep(2.0)
    def clean_all(self):
        act("click", main_window, "Clean All", type="Button", mouse=True)
        time.sleep(2.5)
