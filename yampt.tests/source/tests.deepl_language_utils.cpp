#include <catch2/catch_all.hpp>
#include <translator/deepl_language_utils.hpp>

TEST_CASE("deepl_language_utils::target_language_code, plain language is uppercased", "[u]")
{
REQUIRE(deepl_language_utils::target_language_code("es") == "ES");
REQUIRE(deepl_language_utils::target_language_code("PL") == "PL");
}

TEST_CASE("deepl_language_utils::target_language_code, english and portuguese use required variants", "[u]")
{
REQUIRE(deepl_language_utils::target_language_code("en") == "EN-US");
REQUIRE(deepl_language_utils::target_language_code("PT") == "PT-PT");
}

TEST_CASE("deepl_language_utils::target_language_code, unsupported language has no code", "[u]")
{
REQUIRE_FALSE(deepl_language_utils::target_language_code("CA").has_value());
REQUIRE_FALSE(deepl_language_utils::target_language_code("hr").has_value());
REQUIRE_FALSE(deepl_language_utils::target_language_code("sr").has_value());
REQUIRE_FALSE(deepl_language_utils::target_language_code("gl").has_value());
REQUIRE_FALSE(deepl_language_utils::target_language_code("").has_value());
}

TEST_CASE("deepl_language_utils::source_language_code, english and portuguese have no variant", "[u]")
{
REQUIRE(deepl_language_utils::source_language_code("en") == "EN");
REQUIRE(deepl_language_utils::source_language_code("PT") == "PT");
REQUIRE(deepl_language_utils::source_language_code("de") == "DE");
}

TEST_CASE("deepl_language_utils::source_language_code, unsupported language has no code", "[u]")
{
REQUIRE_FALSE(deepl_language_utils::source_language_code("gl").has_value());
}