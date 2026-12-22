#pragma once
#include "sub_record_order/sub_record_order_types.hpp"
#include <decoder/sub_record_schema.hpp>
namespace sub_record_order {
struct comparison_request_t
{
	const record_order_t & order;
	const std::vector<record_sub_record_t> & composition;
};
std::vector<disagreement_t> compare_record(const comparison_request_t & request);
std::vector<disagreement_t> compare_all_records();
std::string describe_disagreement(const disagreement_t & disagreement);
} // namespace sub_record_order
