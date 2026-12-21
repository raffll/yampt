#include <catch2/catch_all.hpp>
#include <model/record_table_model.hpp>

namespace {

table_row_t make_row(const std::string & key_text, const std::string & source_path)
{
	table_row_t row;
	row.type = rec_type_t::fnam;
	row.key_text = key_text;
	row.old_text = "Original";
	row.new_text = "Translation";
	row.status = status_t::translated;
	row.source_path = source_path;
	return row;
}

QModelIndex translation_index(const record_table_model_t & model, int row)
{
	return model.index(row, model.columns().position_of(col_translation));
}

} // namespace

TEST_CASE("table_columns_t::set_dictionary_visible, dictionary kind gets a last dictionary column", "[u]")
{
	table_columns_t columns(document_kind_t::dict);
	columns.set_dictionary_visible(true);

	REQUIRE(columns.count() == 6);
	REQUIRE(columns.at(5) == col_dictionary);
	REQUIRE(columns.label_for(col_dictionary).toStdString() == "Dictionary");
}

TEST_CASE("table_columns_t::set_dictionary_visible, hidden keeps the five columns", "[u]")
{
	table_columns_t columns(document_kind_t::dict);
	columns.set_dictionary_visible(false);

	REQUIRE(columns.count() == 5);
	REQUIRE(columns.contains(col_dictionary) == false);
}

TEST_CASE("table_columns_t::set_dictionary_visible, yaml kind never gets the column", "[u]")
{
	table_columns_t columns(document_kind_t::yaml);
	columns.set_dictionary_visible(true);

	REQUIRE(columns.contains(col_dictionary) == false);
}

TEST_CASE("record_table_model_t::flags, read-only row translation is not editable", "[u][qt]")
{
	record_table_model_t model;
	model.set_columns(document_kind_t::dict, true);
	model.rebuild({ make_row("own", ""), make_row("other", "other.json") });

	REQUIRE((model.flags(translation_index(model, 0)) & Qt::ItemIsEditable) != 0);
	REQUIRE((model.flags(translation_index(model, 1)) & Qt::ItemIsEditable) == 0);
}

TEST_CASE("record_table_model_t::setData, read-only row rejects an edit", "[u][qt]")
{
	record_table_model_t model;
	model.set_columns(document_kind_t::dict, true);
	model.rebuild({ make_row("other", "other.json") });
	int commit_count = 0;
	QObject::connect(&model, &record_table_model_t::inline_edit_committed, [&commit_count]() { ++commit_count; });

	const auto accepted = model.setData(translation_index(model, 0), "Changed");

	REQUIRE(accepted == false);
	REQUIRE(commit_count == 0);
	REQUIRE(model.row_at(0)->new_text == "Translation");
}

TEST_CASE("record_table_model_t::data, dictionary column shows the source file name", "[u][qt]")
{
	record_table_model_t model;
	model.set_columns(document_kind_t::dict, true);
	model.rebuild({ make_row("other", "C:/dicts/other.json") });

	const auto text = model.data(model.index(0, model.columns().position_of(col_dictionary))).toString();

	REQUIRE(text.toStdString() == "other.json");
}

TEST_CASE("record_table_model_t::sort, read-only rows stay after the active rows", "[u][qt]")
{
	record_table_model_t model;
	model.set_columns(document_kind_t::dict, true);
	model.rebuild({ make_row("b_own", ""), make_row("a_other", "other.json"), make_row("a_own", "") });

	model.sort(model.columns().position_of(col_key), Qt::AscendingOrder);

	REQUIRE(model.row_at(0)->key_text == "a_own");
	REQUIRE(model.row_at(1)->key_text == "b_own");
	REQUIRE(model.row_at(2)->key_text == "a_other");

	model.sort(model.columns().position_of(col_key), Qt::DescendingOrder);

	REQUIRE(model.row_at(0)->key_text == "b_own");
	REQUIRE(model.row_at(1)->key_text == "a_own");
	REQUIRE(model.row_at(2)->key_text == "a_other");
}
