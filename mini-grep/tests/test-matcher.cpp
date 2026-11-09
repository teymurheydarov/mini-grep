// Test on normal match
#include "../src/minigrep.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("normal match")
{
    REQUIRE(minigrep::contains("this is a pattern in the line", "pattern"));
}

TEST_CASE("noMatch")
{
    REQUIRE_FALSE(minigrep::contains("this line does not contain the", "pattern"));
}

// match at start

TEST_CASE("match at start")
{
    REQUIRE(minigrep::contains("pattern is at the start of this line", "pattern"));
}
// match at end
TEST_CASE("match at end")
{
    REQUIRE(minigrep::contains("at the end of this line is pattern", "pattern"));
}
// empty pattern, non empty line
TEST_CASE("empty pattern, non empty line")
{
    REQUIRE_FALSE(minigrep::contains("this line has content", ""));
}
// both empty
TEST_CASE("both empty")
{
    REQUIRE_FALSE(minigrep::contains("", ""));
}
// empty line, non empty pattern
TEST_CASE("empty line, non empty pattern")
{
    REQUIRE_FALSE(minigrep::contains("", "pattern"));
}
// pattern longer than line
TEST_CASE("pattern longer than line")
{
    REQUIRE_FALSE(minigrep::contains("short", "this pattern is longer than the line"));
}
// ASCII-only case-insensitive match
TEST_CASE("ASCII-only case-insensitive match")
{
    REQUIRE(minigrep::contains("This line has Pattern", "pattern", true));
}
// Mixed case does not match by default
TEST_CASE("mixed case does not match by default")
{
    REQUIRE_FALSE(minigrep::contains("This line has Pattern", "pattern"));
}
// Different words do not match when case-insensitive mode is enabled
TEST_CASE("Different words do not match when case-insensitive mode is enabled.")
{
    REQUIRE_FALSE(minigrep::contains("This line has Pattern", "other", true));
}
// An empty pattern does not match when case-insensitive mode is enabled
TEST_CASE("An empty pattern does not match when case-insensitive mode is enabled.")
{
    REQUIRE_FALSE(minigrep::contains("This line has Pattern", "", true));
}
// An uppercase pattern matches lowercase text—the reverse of your existing test.
TEST_CASE("uppercase pattern matches lowercase text")
{
    REQUIRE(minigrep::contains("this line has pattern", "PATTERN", true));
}