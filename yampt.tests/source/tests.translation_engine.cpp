#include <catch2/catch_all.hpp>
#include <translator/translation_engine.hpp>

TEST_CASE("translation_engine_t::load, invalid path does not crash", "[i]")
{
	translation_engine_t engine;
	bool loaded = engine.load("nonexistent/path/to/model");
	REQUIRE_FALSE(loaded);
	REQUIRE_FALSE(engine.is_loaded());
}

TEST_CASE("translation_engine_t::translate, without loaded model returns error", "[i]")
{
	translation_engine_t engine;
	auto result = engine.translate("Hello");
	REQUIRE_FALSE(result.success);
	REQUIRE_FALSE(result.error.empty());
}
