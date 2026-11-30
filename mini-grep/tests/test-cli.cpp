// a catch2 test for the simplest valid input: a pattern and a path, with no flag
#include "../src/cli.h"
#include "../src/minigrep.h"
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>
#include <vector>
TEST_CASE("Simplest valid input: pattern and path, no flag", "[cli]")
{
    std::vector<std::string> args = {"cat", "some-file.txt"};
    auto output = minigrep::userInputParser(args); // the output is an array of strings of parameter
    REQUIRE(output.pattern == args[0]);
    REQUIRE(output.path == args[1]);
    REQUIRE(output.case_insensitive == false);
    REQUIRE(output.show_line_numbers == false);
    REQUIRE(output.search_directories_recursively == false);
}

TEST_CASE("Input with -i flag", "[cli]")
{
    std::vector<std::string> args = {"-i", "cat", "some-file.txt"};
    auto output = minigrep::userInputParser(args); // the output is an array of strings of parameter
    REQUIRE(output.pattern == args[1]);
    REQUIRE(output.path == args[2]);
    REQUIRE(output.case_insensitive == true);
    REQUIRE(output.show_line_numbers == false);
    REQUIRE(output.search_directories_recursively == false);
}

TEST_CASE("Input with -i and -n flags", "[cli]")
{
    std::vector<std::string> args = {"-i", "-n", "cat", "some-file.txt"};
    auto output = minigrep::userInputParser(args); // the output is an array of strings of parameter
    REQUIRE(output.pattern == args[2]);
    REQUIRE(output.path == args[3]);
    REQUIRE(output.case_insensitive == true);
    REQUIRE(output.show_line_numbers == true);
    REQUIRE(output.search_directories_recursively == false);
}

TEST_CASE("Input with -n and -i flags", "[cli]")
{
    std::vector<std::string> args = {"-n", "-i", "cat", "some-file.txt"};
    auto output = minigrep::userInputParser(args); // the output is an array of strings of parameter
    REQUIRE(output.pattern == args[2]);
    REQUIRE(output.path == args[3]);
    REQUIRE(output.case_insensitive == true);
    REQUIRE(output.show_line_numbers == true);
    REQUIRE(output.search_directories_recursively == false);
}

TEST_CASE("Input with -i, -n and -r flags", "[cli]")
{
    std::vector<std::string> args = {"-n", "-i", "-r", "cat", "some-file.txt"};
    auto output = minigrep::userInputParser(args); // the output is an array of strings of parameter
    REQUIRE(output.pattern == args[3]);
    REQUIRE(output.path == args[4]);
    REQUIRE(output.case_insensitive == true);
    REQUIRE(output.show_line_numbers == true);
    REQUIRE(output.search_directories_recursively == true);
}

TEST_CASE("Missing pattern or path is rejected", "[cli]")
{
    REQUIRE_THROWS_AS(minigrep::userInputParser({}), std::invalid_argument);
    REQUIRE_THROWS_AS(minigrep::userInputParser({"cat"}), std::invalid_argument);
    REQUIRE_THROWS_AS(minigrep::userInputParser({"-i"}), std::invalid_argument);
    REQUIRE_THROWS_AS(minigrep::userInputParser({"-i", "cat"}), std::invalid_argument);
}

TEST_CASE("Extra positional arguments are rejected", "[cli]")
{
    REQUIRE_THROWS_AS(minigrep::userInputParser({"cat", "file.txt", "extra"}),
                      std::invalid_argument);
    REQUIRE_THROWS_AS(minigrep::userInputParser({"-i", "cat", "file.txt", "extra"}),
                      std::invalid_argument);
}

TEST_CASE("Double dash ends option parsing", "[cli]")
{
    auto output = minigrep::userInputParser({"-i", "--", "-error", "-log.txt"});
    REQUIRE(output.case_insensitive);
    REQUIRE_FALSE(output.show_line_numbers);
    REQUIRE_FALSE(output.search_directories_recursively);
    REQUIRE(output.pattern == "-error");
    REQUIRE(output.path == "-log.txt");

    auto flag_as_pattern = minigrep::userInputParser({"--", "-n", "file.txt"});
    REQUIRE(flag_as_pattern.pattern == "-n");
    REQUIRE_FALSE(flag_as_pattern.show_line_numbers);
}

TEST_CASE("Unknown flags before double dash are rejected", "[cli]")
{
    REQUIRE_THROWS_AS(minigrep::userInputParser({"-x", "--", "cat", "file.txt"}),
                      std::invalid_argument);
    REQUIRE_THROWS_AS(minigrep::userInputParser({"--", "cat"}), std::invalid_argument);
}

TEST_CASE("Flag after pattern is treated as path", "[cli]")
{
    std::vector<std::string> args = {"cat", "-i"};
    auto output = minigrep::userInputParser(args);
    REQUIRE(output.pattern == args[0]);
    REQUIRE(output.path == args[1]);
    REQUIRE(output.case_insensitive == false);
    REQUIRE(output.show_line_numbers == false);
    REQUIRE(output.search_directories_recursively == false);
}

TEST_CASE("Parsing flag --include", "[cli]")
{
    REQUIRE_THROWS_AS(minigrep::userInputParser({"--include"}),
                      std::invalid_argument);
    std::vector<std::string> args = {"--include", "*.txt", "-r", "cat", "file.txt"};
    auto output = minigrep::userInputParser(args);
    REQUIRE(output.include_pattern == "*.txt");
    REQUIRE(output.pattern == "cat");
    REQUIRE(output.path == "file.txt");
    REQUIRE(output.search_directories_recursively);
}

TEST_CASE("Parsing --include without -r", "[cli]")
{
    REQUIRE_THROWS_AS(
        minigrep::userInputParser({"--include", "*.txt", "cat", "file.txt"}),
        std::invalid_argument);
}

TEST_CASE("Parsing flag --exclude", "[cli]")
{
    REQUIRE_THROWS_AS(minigrep::userInputParser({"--exclude"}),
                      std::invalid_argument);

    std::vector<std::string> args =
        {"--exclude", "*.bin", "-r", "cat", "file.txt"};
    auto output = minigrep::userInputParser(args);

    REQUIRE(output.exclude_pattern == "*.bin");
    REQUIRE(output.pattern == "cat");
    REQUIRE(output.path == "file.txt");
    REQUIRE(output.search_directories_recursively);
}

TEST_CASE("Parsing --exclude without -r", "[cli]")
{
    REQUIRE_THROWS_AS(
        minigrep::userInputParser({"--exclude", "*.bin", "cat", "file.txt"}),
        std::invalid_argument);
}

TEST_CASE("Empty pattern is handled safely", "[cli]")
{
    auto output = minigrep::userInputParser({"", "file.txt"});
    REQUIRE(output.pattern.empty());
    REQUIRE(output.path == "file.txt");
}