#include <catch2/catch_all.hpp>
#include <translator/deepl_host_utils.hpp>

TEST_CASE("deepl_host_utils::api_host, free key with fx suffix uses the free host", "[u]")
{
REQUIRE(deepl_host_utils::api_host("279a2e9d-83b3-c416-7e2d-f721593e42a0:fx") == "api-free.deepl.com");
}

TEST_CASE("deepl_host_utils::api_host, key without fx suffix uses the paid host", "[u]")
{
REQUIRE(deepl_host_utils::api_host("279a2e9d-83b3-c416-7e2d-f721593e42a0") == "api.deepl.com");
}

TEST_CASE("deepl_host_utils::api_host, fx inside the key but not as suffix uses the paid host", "[u]")
{
REQUIRE(deepl_host_utils::api_host("abc:fx-def") == "api.deepl.com");
}

TEST_CASE("deepl_host_utils::api_host, fx key with surrounding whitespace uses the free host", "[u]")
{
	REQUIRE(deepl_host_utils::api_host(" abc:fx\r\n") == "api-free.deepl.com");
}
