#include "filter_state_store.hpp"
#include <utility>

namespace filter_state_store {

filter_state_t first_visit_state()
{
filter_state_t state;
state.type_filter = {
rec_type_t::cell, rec_type_t::dial, rec_type_t::info, rec_type_t::fnam, rec_type_t::text,
rec_type_t::gmst, rec_type_t::desc, rec_type_t::rnam, rec_type_t::indx, rec_type_t::sctx,
};
return state;
}

void remember(filter_states_t & states, const std::string & path, filter_state_t state)
{
states[path] = std::move(state);
}

filter_state_t recall(const filter_states_t & states, const std::string & path)
{
const auto found = states.find(path);
if (found == states.end())
return first_visit_state();

return found->second;
}

} // namespace filter_state_store