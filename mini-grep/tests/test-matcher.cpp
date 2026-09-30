//Test on normal match
#include <catch2/catch_test_macros.hpp>
#include "../src/minigrep.h"

TEST(MatcherTest, NormalMatch) {
    std::string line = "this is a pattern in the line";
    REQUIRE(minigrep::contains(line, "pattern"));
}
//now in catch2


TEST(MatcherTest, NoMatch) {
    std::string line = "this line does not contain the pattern";
    REQUIRE_FALSE(minigrep::contains(line, "pattern"));
}
//match at start
TEST(MatcherTest, MatchAtStart){
    std::string line = "pattern is at the start of this line";
    REQUIRE(minigrep::contains(line, "pattern"));
}
//match at end
TEST(MatcherTest, MatchAtEnd){
    std::string line = "at the end of this line is pattern";
    REQUIRE(minigrep::contains(line, "pattern"));
}
