#pragma once

class QAction;
class QLabel;
class QLineEdit;
class QMainWindow;
class QToolButton;
class annotations_view_t;
class book_preview_view_t;
class document_t;
class editor_controller_t;
class editor_view_t;
class file_list_t;
class filter_tree_view_t;
class history_view_t;
class log_view_t;
class record_table_model_t;
class record_table_view_t;
class row_filter_t;
class session_t;
class sidebar_controller_t;
class status_filter_view_t;
class translation_suggestion_view_t;
class validation_view_t;
struct extra_selections_state_t;

struct search_toggles_t
{
	QToolButton & case_sensitive;
	QToolButton & regex;
	QToolButton & all_dicts;
	QToolButton & column_key;
	QToolButton & column_original;
	QToolButton & column_translation;
};

struct status_actions_t
{
	QAction & copy_original;
	QAction & set_in_progress;
	QAction & set_translated;
	QAction & set_untranslated;
};

struct editor_selections_t
{
	extra_selections_state_t & original;
	extra_selections_state_t & adapted;
	extra_selections_state_t & translation;
};

struct side_views_t
{
	annotations_view_t & annotations;
	history_view_t & history;
	validation_view_t & validation;
	translation_suggestion_view_t & auto_translate;
	book_preview_view_t & book_preview;
	log_view_t & log;
};

struct window_panels_t
{
	QMainWindow & window;
	document_t * const & active_document;
	session_t & session;
	file_list_t & file_list;
	sidebar_controller_t & sidebar_controller;
	record_table_model_t & table_model;
	record_table_view_t & table_view;
	editor_view_t & editor_view;
	editor_controller_t & editor_controller;
	editor_selections_t selections;
	filter_tree_view_t & filter_tree;
	status_filter_view_t & status_filter;
	QLineEdit & search_field;
	search_toggles_t search_toggles;
	status_actions_t status_actions;
	row_filter_t & row_filter;
	side_views_t side_views;
	QLabel & active_file_label;
	QLabel & progress_label;
};
