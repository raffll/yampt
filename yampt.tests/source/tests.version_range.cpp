#include <catch2/catch_all.hpp>
#include <utility/version_range.hpp>

TEST_CASE("version_range::intermediate_indices_descending, empty and short counts give no indices", "[u]")
{
REQUIRE(version_range::intermediate_indices_descending(0).empty());
REQUIRE(version_range::intermediate_indices_descending(1).empty());
REQUIRE(version_range::intermediate_indices_descending(2).empty());
}

TEST_CASE("version_range::intermediate_indices_descending, three versions give the single middle index", "[u]")
{
REQUIRE(version_range::intermediate_indices_descending(3) == std::vector<size_t>{ 1 });
}

TEST_CASE("version_range::intermediate_indices_descending, five versions run from size minus two down to one", "[u]")
{
REQUIRE(version_range::intermediate_indices_descending(5) == std::vector<size_t>{ 3, 2, 1 });
}

TEST_CASE("version_range::non_first_indices_descending, empty and single version give no indices", "[u]")
{
REQUIRE(version_range::non_first_indices_descending(0).empty());
REQUIRE(version_range::non_first_indices_descending(1).empty());
}

TEST_CASE("version_range::non_first_indices_descending, four versions run from last down to one", "[u]")
{
REQUIRE(version_range::non_first_indices_descending(2) == std::vector<size_t>{ 1 });
REQUIRE(version_range::non_first_indices_descending(4) == std::vector<size_t>{ 3, 2, 1 });
}