#pragma once
#include <string>
#include <utility>

using record_key_t = std::pair<std::string, std::string>;

namespace record_key
{
record_key_t make_record_key(const std::string & rec_type, const std::string & record_id);
}
