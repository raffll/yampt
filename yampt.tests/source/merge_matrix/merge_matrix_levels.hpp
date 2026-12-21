#pragma once
#include <string_view>
namespace merge_matrix_levels {
constexpr std::string_view sub_record = "sub_record";
constexpr std::string_view field = "field";
constexpr std::string_view byte_splice = "byte_splice";
constexpr std::string_view bit = "bit";
constexpr std::string_view header_bit = "header_bit";
constexpr std::string_view independent_sub_record = "independent_sub_record";
constexpr std::string_view independent_field = "independent_field";
constexpr std::string_view independent_bit = "independent_bit";
constexpr std::string_view independent_header_bit = "independent_header_bit";
constexpr std::string_view trailing_null = "trailing_null";
constexpr std::string_view empty_value = "empty_value";
constexpr std::string_view size_change = "size_change";
} // namespace merge_matrix_levels
