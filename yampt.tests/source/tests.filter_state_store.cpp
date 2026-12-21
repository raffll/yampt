#include <catch2/catch_all.hpp>
#include <editor/filter_state_store.hpp>

namespace {
filter_state_t make_state(std::set<rec_type_t> types, std::set<status_t> statuses, bool solo)
{
filter_state_t state;
state.type_filter = std::move(types);
state.status_filter = std::move(statuses);
state.type_filter_solo = solo;
return state;
}
} // namespace

TEST_CASE("filter_state_store::recall, first visit has all types and no status filter", "[u]")
{
filter_state_store::filter_states_t states;
const auto state = filter_state_store::recall(states, "a.json");
CHECK(state.type_filter.size() == 10);
CHECK(state.type_filter.count(rec_type_t::cell) == 1);
CHECK(state.status_filter.empty());
CHECK(state.sub_type_filter.empty());
CHECK_FALSE(state.type_filter_solo);
}

TEST_CASE("filter_state_store::recall, returns the state remembered for the path", "[u]")
{
filter_state_store::filter_states_t states;
filter_state_store::remember(states, "a.json", make_state({ rec_type_t::gmst }, { status_t::translated }, true));
const auto state = filter_state_store::recall(states, "a.json");
CHECK(state.type_filter == std::set<rec_type_t> { rec_type_t::gmst });
CHECK(state.status_filter == std::set<status_t> { status_t::translated });
CHECK(state.type_filter_solo);
}

TEST_CASE("filter_state_store::remember, switch a to b to a restores each dictionary's own filters", "[u]")
{
filter_state_store::filter_states_t states;
filter_state_store::remember(states, "a.json", make_state({ rec_type_t::gmst }, { status_t::translated }, false));
CHECK(filter_state_store::recall(states, "b.json").type_filter.size() == 10);
filter_state_store::remember(states, "b.json", make_state({ rec_type_t::cell }, {}, false));
const auto first = filter_state_store::recall(states, "a.json");
const auto second = filter_state_store::recall(states, "b.json");
CHECK(first.type_filter == std::set<rec_type_t> { rec_type_t::gmst });
CHECK(first.status_filter == std::set<status_t> { status_t::translated });
CHECK(second.type_filter == std::set<rec_type_t> { rec_type_t::cell });
CHECK(second.status_filter.empty());
}

TEST_CASE("filter_state_store::remember, replaces the earlier state of the same path", "[u]")
{
filter_state_store::filter_states_t states;
filter_state_store::remember(states, "a.json", make_state({ rec_type_t::gmst }, {}, false));
filter_state_store::remember(states, "a.json", make_state({ rec_type_t::cell }, {}, false));
CHECK(filter_state_store::recall(states, "a.json").type_filter == std::set<rec_type_t> { rec_type_t::cell });
CHECK(states.size() == 1);
}