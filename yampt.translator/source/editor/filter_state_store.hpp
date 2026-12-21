#pragma once
#include "../model/filter_state.hpp"
#include <string>
#include <unordered_map>

namespace filter_state_store {

using filter_states_t = std::unordered_map<std::string, filter_state_t>;

filter_state_t first_visit_state();
void remember(filter_states_t & states, const std::string & path, filter_state_t state);
filter_state_t recall(const filter_states_t & states, const std::string & path);

} // namespace filter_state_store