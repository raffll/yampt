#include <controller/copy_refusal.hpp>
#include <catch2/catch_all.hpp>

TEST_CASE("copy_refusal::action_state, empty refusal leaves the action alone", "[u]")
{
const auto state = copy_refusal::action_state("");

CHECK_FALSE(state.greyed);
CHECK(state.tooltip.isEmpty());
}

TEST_CASE("copy_refusal::action_state, refusal greys the action with the reason as tooltip", "[u]")
{
const auto state = copy_refusal::action_state("reference 3 of Late.esp: master not loaded before");

CHECK(state.greyed);
CHECK(state.tooltip == "Cannot copy: reference 3 of Late.esp: master not loaded before");
}

TEST_CASE("copy_refusal::log_line, names the cell and the reason", "[u]")
{
CHECK(copy_refusal::log_line("Late Cell", "reference 3 of Late.esp: invalid master")
      == "[warning] CELL \"Late Cell\" not copied, reference 3 of Late.esp: invalid master");
}

