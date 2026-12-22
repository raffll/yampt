#pragma once
#include "sub_record_order/sub_record_order_types.hpp"
namespace sub_record_order {
const std::vector<record_order_t> & all_record_orders();
const record_order_t * find_record_order(std::string_view record_type);
int find_row_position(const record_order_t & order, std::string_view sub_type);
bool is_repeating(occurrence_t occurrence);
bool is_unit_repeating(const record_order_t & order, size_t row_position);
} // namespace sub_record_order
