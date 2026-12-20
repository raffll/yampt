#include "record_key.hpp"

namespace record_key
{
record_key_t make_record_key(const std::string & rec_type, const std::string & record_id)
{
return { rec_type, record_id };
}
}
