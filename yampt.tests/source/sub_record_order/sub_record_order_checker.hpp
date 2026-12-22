#pragma once
#include "sub_record_order/sub_record_order_types.hpp"
namespace sub_record_order {
std::vector<violation_t> check_order(const order_request_t & request);
std::string_view violation_label(violation_kind_t kind);
std::optional<mismatch_id_t> classify_mismatch(const mismatch_key_t & key);
std::string mismatch_label(mismatch_id_t mismatch);
std::string_view disagreement_label(disagreement_kind_t kind);
} // namespace sub_record_order
