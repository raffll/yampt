#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/save_routing.hpp>
#include <decoder/sub_record_iter.hpp>
#include <patcher/patch_builder.hpp>
#include <scanner/merge_exclusions.hpp>
#include <scanner/plugin_scan.hpp>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace {
using plugin_files_t = std::vector<std::pair<std::string, std::string>>;

struct reference_owner_t
{
	std::string owner_file;
	uint32_t object_index = 0;
	uint32_t marker_object_index = 0;
	bool has_marker = false;
};

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	const auto size_value = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_value), 4);
	result += data;
	return result;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string result;
	result += rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	result.append(reinterpret_cast<const char *>(&body_size), 4);
	result.append(8, '\0');
	return result + subs;
}

std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

std::string make_header(const std::vector<std::string> & masters)
{
	auto body = make_sub("HEDR", std::string(300, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", make_string(master)) + make_sub("DATA", std::string(8, '\0'));
	return make_record("TES3", body);
}

std::string make_reference(uint32_t raw_frmr, const std::string & object_id)
{
	return make_sub("FRMR", make_uint32(raw_frmr)) + make_sub("NAME", make_string(object_id)) +
	       make_sub("DATA", std::string(24, '\0'));
}

std::string make_moved_reference(uint32_t raw_frmr, const std::string & object_id)
{
	return make_sub("MVRF", make_uint32(raw_frmr)) + make_sub("CNDT", std::string(8, '\0')) +
	       make_reference(raw_frmr, object_id);
}

std::string make_cell(const std::string & cell_name, const std::string & references)
{
	std::string cell_data(12, '\0');
	const uint32_t interior_flag = 0x01;
	std::memcpy(cell_data.data(), &interior_flag, 4);
	return make_record("CELL", make_sub("NAME", make_string(cell_name)) + make_sub("DATA", cell_data) + references);
}

std::string make_activator(const std::string & record_id)
{
	return make_record("ACTI", make_sub("NAME", make_string(record_id)) + make_sub("FNAM", make_string("Signpost")));
}

std::string plugin_path(const std::string & filename)
{
	return (test_temp::dir() / filename).string();
}

void write_files(const plugin_files_t & files)
{
	for (const auto & [filename, body] : files)
	{
		std::ofstream file(plugin_path(filename), std::ios::binary);
		file.write(body.data(), static_cast<std::streamsize>(body.size()));
	}
}

void remove_files(const plugin_files_t & files)
{
	for (const auto & [filename, body] : files)
		std::filesystem::remove(plugin_path(filename));
}

int plugin_index_of(const plugin_scan_t & scan, const std::string & filename)
{
	for (int index = 0; index < static_cast<int>(scan.plugin_count()); ++index)
	{
		if (scan.plugin_filename(index) == filename)
			return index;
	}
	return -1;
}

void load_files(plugin_scan_t & scan, const std::vector<std::string> & filenames)
{
	for (const auto & filename : filenames)
		REQUIRE(scan.load_plugin(plugin_path(filename)));
}

void copy_version_to_active(
    plugin_scan_t & scan,
    const std::string & source_file,
    const std::string & rec_type,
    const std::string & record_id)
{
	const auto * entry = scan.find(rec_type, record_id);
	REQUIRE(entry != nullptr);
	const auto source_index = plugin_index_of(scan, source_file);
	for (const auto & version : entry->versions)
	{
		if (version.plugin_idx == source_index)
			scan.copy_record_to_active(source_index, version.record_index);
	}
}

void save_active_patch(plugin_scan_t & scan, const std::string & patch_file)
{
	std::vector<std::vector<int>> entry_plugin_indices;
	for (const auto & entry : scan.entries())
	{
		auto & plugin_indices = entry_plugin_indices.emplace_back();
		for (const auto & version : entry.versions)
			plugin_indices.push_back(version.plugin_idx);
	}
	std::vector<std::string> plugin_filenames;
	for (int index = 0; index < static_cast<int>(scan.plugin_count()); ++index)
		plugin_filenames.push_back(scan.plugin_filename(index));
	std::vector<int> owner_indices;
	for (const auto & owner : scan.active_ref_owner_files())
		owner_indices.push_back(plugin_index_of(scan, owner));
	const merge_exclusions_t exclusions;
	std::vector<std::string> master_filenames;
	std::vector<patch_builder_t::master_entry_t> masters;
	for (const int index : save_routing::select_merge_master_indices(
	         { entry_plugin_indices, plugin_filenames, exclusions, scan.active_plugin_index(), owner_indices }))
	{
		master_filenames.push_back(plugin_filenames[index]);
		masters.push_back({ plugin_filenames[index], 0 });
	}
	scan.rebase_active_masters(master_filenames);
	patch_builder_t builder;
	for (size_t index = 0; index < scan.active_record_count(); ++index)
	{
		if (scan.active_record_type(index) == "TES3")
			continue;
		builder.add_record_raw(
		    scan.active_record_type(index), scan.active_record_id(index), scan.active_record_content(index));
	}
	REQUIRE(builder.save(plugin_path(patch_file), "yEditor", "resave test", masters));
}

std::vector<reference_owner_t> read_reference_owners(const plugin_scan_t & scan, const std::string & cell_name)
{
	const auto * content = scan.find_active_content("CELL", cell_name);
	REQUIRE(content != nullptr);
	const auto & masters = scan.master_list(scan.active_plugin_index());
	std::vector<reference_owner_t> owners;
	uint32_t pending_marker = 0;
	bool has_marker = false;
	sub_record_iter_t iter(*content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (view.type == "MVRF")
		{
			pending_marker = read_frmr_raw_index(view.data, view.size);
			has_marker = true;
		}
		if (view.type != "FRMR")
			continue;
		const auto raw_frmr = read_frmr_raw_index(view.data, view.size);
		REQUIRE((raw_frmr >> 24) >= 1);
		REQUIRE((raw_frmr >> 24) <= masters.size());
		reference_owner_t owner;
		owner.owner_file = masters[(raw_frmr >> 24) - 1];
		owner.object_index = raw_frmr & 0x00FFFFFFu;
		owner.has_marker = has_marker;
		owner.marker_object_index = pending_marker & 0x00FFFFFFu;
		if (has_marker)
			CHECK(((pending_marker >> 24) == (raw_frmr >> 24)));
		owners.push_back(owner);
		has_marker = false;
	}
	return owners;
}

void check_owner(
    const reference_owner_t & owner,
    const std::string & owner_file,
    uint32_t object_index,
    bool has_marker)
{
	CHECK(owner.owner_file == owner_file);
	CHECK(owner.object_index == object_index);
	CHECK(owner.has_marker == has_marker);
	if (has_marker)
		CHECK(owner.marker_object_index == object_index);
}

void check_cell_a(const plugin_scan_t & scan, const std::string & chest_owner, const std::string & barrel_owner)
{
	const auto owners = read_reference_owners(scan, "Cell A");
	REQUIRE(owners.size() == 3);
	check_owner(owners[0], chest_owner, 3, false);
	check_owner(owners[1], barrel_owner, 5, true);
	check_owner(owners[2], chest_owner, 9, false);
}
} // namespace

TEST_CASE("plugin_scan_t::rebase_active_masters, resaved merged patch keeps every reference owner", "[i]")
{
	const std::string master_1 = "yampt_resave_m1.esm";
	const std::string master_2 = "yampt_resave_m2.esm";
	const std::string master_3 = "yampt_resave_m3.esm";
	const std::string master_new_1 = "yampt_resave_n1.esm";
	const std::string master_new_2 = "yampt_resave_n2.esm";
	const std::string plugin_p = "yampt_resave_p.esp";
	const std::string plugin_q = "yampt_resave_q.esp";
	const std::string patch_file = "yampt_resave_patch.esp";
	const plugin_files_t files {
		{ master_1, make_header({}) },
		{ master_2, make_header({}) + make_activator("yampt_resave_acti") },
		{ master_3, make_header({}) },
		{ master_new_1, make_header({}) },
		{ master_new_2, make_header({}) },
		{ plugin_p,
		  make_header({ master_1, master_2, master_3 }) + make_activator("yampt_resave_acti") +
		      make_cell(
		          "Cell A",
		          make_reference((1u << 24) | 3u, "chest") + make_moved_reference((3u << 24) | 5u, "barrel") +
		              make_reference((1u << 24) | 9u, "crate")) },
		{ plugin_q,
		  make_header({ master_new_1, master_new_2 }) +
		      make_cell("Cell B", make_reference((1u << 24) | 2u, "lamp") + make_reference((2u << 24) | 4u, "table")) },
	};
	write_files(files);
	{
		plugin_scan_t first_session;
		load_files(first_session, { master_1, master_2, master_3, plugin_p });
		first_session.set_active_plugin(patch_file);
		first_session.rebuild_conflicts();
		copy_version_to_active(first_session, plugin_p, "CELL", "Cell A");
		copy_version_to_active(first_session, plugin_p, "ACTI", "yampt_resave_acti");
		first_session.rebuild_conflicts();
		save_active_patch(first_session, patch_file);
	}
	{
		plugin_scan_t reloaded;
		load_files(reloaded, { master_1, master_2, master_3, patch_file });
		reloaded.set_active_from_loaded(plugin_index_of(reloaded, patch_file));
		reloaded.rebuild_conflicts();
		const std::vector<std::string> first_masters { master_1, master_2, master_3, plugin_p };
		CHECK(reloaded.master_list(reloaded.active_plugin_index()) == first_masters);
		check_cell_a(reloaded, master_1, master_3);
	}
	{
		plugin_scan_t second_session;
		load_files(second_session, { master_new_1, master_new_2, master_1, master_3, plugin_q, patch_file });
		second_session.set_active_from_loaded(plugin_index_of(second_session, patch_file));
		second_session.rebuild_conflicts();
		check_cell_a(second_session, master_1, master_3);
		copy_version_to_active(second_session, plugin_q, "CELL", "Cell B");
		second_session.rebuild_conflicts();
		save_active_patch(second_session, patch_file);
	}
	{
		plugin_scan_t resaved;
		load_files(resaved, { master_new_1, master_new_2, master_1, master_3, plugin_q, patch_file });
		resaved.set_active_from_loaded(plugin_index_of(resaved, patch_file));
		resaved.rebuild_conflicts();
		const std::vector<std::string> expected_masters { master_new_1, master_new_2, master_1, master_3, plugin_q };
		CHECK(resaved.master_list(resaved.active_plugin_index()) == expected_masters);
		check_cell_a(resaved, master_1, master_3);
		const auto cell_b_owners = read_reference_owners(resaved, "Cell B");
		REQUIRE(cell_b_owners.size() == 2);
		check_owner(cell_b_owners[0], master_new_1, 2, false);
		check_owner(cell_b_owners[1], master_new_2, 4, false);
	}
	remove_files(files);
	std::filesystem::remove(plugin_path(patch_file));
}
