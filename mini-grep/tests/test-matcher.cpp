// Test on normal match
#include "../src/minigrep.h"
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace
{
bool containsNaive(std::string_view text, std::string_view pattern, bool case_insensitive = false)
{
    if (pattern.empty() || pattern.size() > text.size())
    {
        return false;
    }

    for (std::size_t alignment = 0; alignment + pattern.size() <= text.size(); ++alignment)
    {
        bool matches = true;
        for (std::size_t index = 0; index < pattern.size(); ++index)
        {
            char text_character = text[alignment + index];
            char pattern_character = pattern[index];
            if (case_insensitive)
            {
                text_character = minigrep::normalizeAscii(text_character);
                pattern_character = minigrep::normalizeAscii(pattern_character);
            }
            if (text_character != pattern_character)
            {
                matches = false;
                break;
            }
        }
        if (matches)
        {
            return true;
        }
    }

    return false;
}
} // namespace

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
TEST_CASE("empty file")
{
    namespace fs = std::filesystem;
    const fs::path empty_file = fs::temp_directory_path() / "mgp_empty_file_test.txt";

    fs::remove(empty_file);

    {
        std::ofstream file(empty_file);
        REQUIRE(file.is_open());
    }

    const auto output = minigrep::identifyMatchingLinesInFile(empty_file.string(), "pattern");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.empty());

    fs::remove(empty_file);
}
//
TEST_CASE("recursive search skips NUL-containing files")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_recursive_binary_test";

    fs::remove_all(root);
    fs::create_directories(root);

    {
        std::ofstream text(root / "text.txt");
        text << "cat\n";
    }
    {
        std::ofstream binary(root / "binary.bin", std::ios::binary);
        binary.write("before\0cat", 10);
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(root, "cat");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 1);
    REQUIRE(output.matches[0].file_path == root / "text.txt");

    fs::remove_all(root);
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

TEST_CASE("matcher handles alignment and repeated characters")
{
    SECTION("match follows several unsuccessful alignments")
    {
        REQUIRE(minigrep::contains("ababaababacababa", "abac"));
    }

    SECTION("repeated-character pattern fails until its final alignment")
    {
        REQUIRE(minigrep::contains("aaaaaaaaab", "aaaab"));
    }

    SECTION("repeated-character pattern has no match")
    {
        REQUIRE_FALSE(minigrep::contains("aaaaaaaa", "aaaaab"));
    }

    SECTION("pattern matches a repeated sequence at the end")
    {
        REQUIRE(minigrep::contains("baaaaa", "aaaaa"));
    }
}

TEST_CASE("Boyer-Moore-Horspool agrees with naive matching")
{
    SECTION("representative case-sensitive inputs")
    {
        REQUIRE(minigrep::containsBoyerMooreHorspool("", "") == containsNaive("", ""));
        REQUIRE(minigrep::containsBoyerMooreHorspool("short", "long pattern") ==
                containsNaive("short", "long pattern"));
        REQUIRE(minigrep::containsBoyerMooreHorspool("ababaababacababa", "abac") ==
                containsNaive("ababaababacababa", "abac"));
        REQUIRE(minigrep::containsBoyerMooreHorspool("aaaaaaaaab", "aaaab") ==
                containsNaive("aaaaaaaaab", "aaaab"));
        REQUIRE(minigrep::containsBoyerMooreHorspool("aaaaaaaa", "aaaaab") ==
                containsNaive("aaaaaaaa", "aaaaab"));
        REQUIRE(minigrep::containsBoyerMooreHorspool("prefix needle", "needle") ==
                containsNaive("prefix needle", "needle"));
    }

    SECTION("representative case-insensitive inputs")
    {
        REQUIRE(minigrep::containsBoyerMooreHorspool("This has a PaTtErN", "pattern", true) ==
                containsNaive("This has a PaTtErN", "pattern", true));
        REQUIRE(minigrep::containsBoyerMooreHorspool("AAAAAAAAB", "aaaab", true) ==
                containsNaive("AAAAAAAAB", "aaaab", true));
        REQUIRE(minigrep::containsBoyerMooreHorspool("AAAAAAAA", "aaaaab", true) ==
                containsNaive("AAAAAAAA", "aaaaab", true));
        REQUIRE(minigrep::containsBoyerMooreHorspool("unchanged", "OTHER", true) ==
                containsNaive("unchanged", "OTHER", true));
    }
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
// A unit test for identifyMatchingLinesInFile
TEST_CASE("identifyMatchingLinesInFile returns correct matching lines")
{
    const std::filesystem::path test_file =
        std::filesystem::path{".."} / "filedata" / "textFile.txt";
    const std::string pattern = "cat";
    const auto output = minigrep::identifyMatchingLinesInFile(test_file.string(), pattern);

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 2);
    REQUIRE(output.matches[0].line == "a cat");
    REQUIRE(output.matches[0].line_number == 1);
    REQUIRE(output.matches[1].line == "another cat");
    REQUIRE(output.matches[1].line_number == 3);
}

TEST_CASE("file search distinguishes no matches from an open error")
{
    const std::filesystem::path file_data = std::filesystem::path{".."} / "filedata";
    const auto no_matches =
        minigrep::identifyMatchingLinesInFile((file_data / "textFile.txt").string(), "absent");
    REQUIRE(no_matches.status == minigrep::SearchStatus::Success);
    REQUIRE(no_matches.matches.empty());

    const auto missing = minigrep::identifyMatchingLinesInFile(
        (file_data / "missing-test-file.txt").string(), "cat");
    REQUIRE(missing.status == minigrep::SearchStatus::FileError);
    REQUIRE(missing.matches.empty());
}

TEST_CASE("Recursive directory results have deterministic path order")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_deterministic_order_test";
    const fs::path nested = root / "nested";
    fs::remove_all(root);
    fs::create_directories(nested);

    {
        std::ofstream(root / "z.txt") << "z cat\n";
        std::ofstream(root / "a.txt") << "a cat\n";
        std::ofstream(nested / "b.txt") << "b cat\n";
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(root, "cat");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 3);

    REQUIRE(output.matches[0].file_path == root / "a.txt");
    REQUIRE(output.matches[0].match.line == "a cat");
    REQUIRE(output.matches[0].match.line_number == 1);

    REQUIRE(output.matches[1].file_path == root / "nested" / "b.txt");
    REQUIRE(output.matches[1].match.line == "b cat");
    REQUIRE(output.matches[1].match.line_number == 1);

    REQUIRE(output.matches[2].file_path == root / "z.txt");
    REQUIRE(output.matches[2].match.line == "z cat");
    REQUIRE(output.matches[2].match.line_number == 1);

    fs::remove_all(root);
}

TEST_CASE("Recursive directory results do not depend on the worker count")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_worker_count_test";
    fs::remove_all(root);
    fs::create_directories(root);

    // The files get smaller in path order, so later files tend to be finished first.
    constexpr std::size_t file_count = 20;
    for (std::size_t index = 0; index < file_count; ++index)
    {
        std::ofstream file(root / ("file" + std::to_string(10 + index) + ".txt"));
        for (std::size_t line = 0; line < (file_count - index) * 200; ++line)
        {
            file << "filler\n";
        }
        file << "cat " << index << "\n";
    }

    const auto one_worker =
        minigrep::identifyMatchingLinesInDirectory(root, "cat", false, "", "", 1);
    const auto eight_workers =
        minigrep::identifyMatchingLinesInDirectory(root, "cat", false, "", "", 8);

    REQUIRE(one_worker.status == minigrep::SearchStatus::Success);
    REQUIRE(eight_workers.status == minigrep::SearchStatus::Success);
    REQUIRE(one_worker.matches.size() == file_count);
    REQUIRE(eight_workers.matches.size() == file_count);
    for (std::size_t index = 0; index < file_count; ++index)
    {
        REQUIRE(one_worker.matches[index].match.line == "cat " + std::to_string(index));
        REQUIRE(eight_workers.matches[index].file_path == one_worker.matches[index].file_path);
        REQUIRE(eight_workers.matches[index].match.line == one_worker.matches[index].match.line);
        REQUIRE(eight_workers.matches[index].match.line_number ==
                one_worker.matches[index].match.line_number);
    }

    fs::remove_all(root);
}

TEST_CASE("recursive directory search finds nested matches")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_recursive_search_test";
    const fs::path nested = root / "nested";
    fs::remove_all(root);
    fs::create_directories(nested);

    {
        std::ofstream top_file(root / "top.txt");
        top_file << "first cat\nno match\n";
    }
    {
        std::ofstream nested_file(nested / "nested.txt");
        nested_file << "another cat\n";
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(root, "cat");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 2);

    bool found_top = false;
    bool found_nested = false;
    for (const auto &result : output.matches)
    {
        if (result.file_path == root / "top.txt")
        {
            found_top = result.match.line == "first cat";
            REQUIRE(result.match.line_number == 1);
        }
        if (result.file_path == nested / "nested.txt")
        {
            found_nested = result.match.line == "another cat";
            REQUIRE(result.match.line_number == 1);
        }
    }

    REQUIRE(found_top);
    REQUIRE(found_nested);
    fs::remove_all(root);
}

TEST_CASE("missing directory search is a file error")
{
    const auto output = minigrep::identifyMatchingLinesInDirectory(
        std::filesystem::path{".."} / "filedata" / "missing-directory", "cat");
    REQUIRE(output.status == minigrep::SearchStatus::FileError);
    REQUIRE(output.matches.empty());
}

TEST_CASE("Binary file handling")
{
    const std::filesystem::path binary_file_path =
        std::filesystem::path{".."} / "filedata" / "binaryFile.bin";
    // Check that the fixture opens successfully
    std::ifstream fixture(binary_file_path, std::ios::binary);
    REQUIRE(fixture.is_open());
    fixture.close();
    // We treat a file containing a NUL byte as a binary file and do not attempt to match lines
    const auto binary_file =
        minigrep::identifyMatchingLinesInFile(binary_file_path.string(), "cat");
    REQUIRE(binary_file.status == minigrep::SearchStatus::BinaryFile);
    REQUIRE(binary_file.matches.empty());
}

TEST_CASE("Include pattern filter")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_include_filter_test";

    fs::remove_all(root);
    fs::create_directories(root);

    {
        std::ofstream text_file(root / "included.txt");
        text_file << "a cat\n";
    }
    {
        std::ofstream ignored_file(root / "ignored.bin");
        ignored_file << "another cat\n";
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(root, "cat", false, "*.txt");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 1);
    REQUIRE(output.matches[0].file_path == root / "included.txt");
    REQUIRE(output.matches[0].match.line == "a cat");
    REQUIRE(output.matches[0].match.line_number == 1);

    fs::remove_all(root);
}

TEST_CASE("Exclude pattern filter")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_exclude_filter_test";

    fs::remove_all(root);
    fs::create_directories(root);

    {
        std::ofstream included_file(root / "included.txt");
        included_file << "a cat\n";
    }
    {
        std::ofstream excluded_file(root / "excluded.bin");
        excluded_file << "another cat\n";
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(root, "cat", false, "", "*.bin");

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 1);
    REQUIRE(output.matches[0].file_path == root / "included.txt");
    REQUIRE(output.matches[0].match.line == "a cat");
    REQUIRE(output.matches[0].match.line_number == 1);

    fs::remove_all(root);
}

TEST_CASE("recursive search handles non-Latin file names")
{
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "mgp_non_latin_name_test";
    // Two Japanese characters, which a Western Windows code page cannot represent
    const fs::path file_path = root / fs::path(u"\u65e5\u672c.txt");

    fs::remove_all(root);
    fs::create_directories(root);

    {
        std::ofstream file(file_path);
        REQUIRE(file.is_open());
        file << "a cat\n";
    }

    std::string_view include_pattern;
    std::string_view exclude_pattern;
    SECTION("without a filter")
    {
    }
    SECTION("with an include filter")
    {
        include_pattern = "*.txt";
    }
    SECTION("with an exclude filter")
    {
        exclude_pattern = "*.bin";
    }

    const auto output = minigrep::identifyMatchingLinesInDirectory(
        root, "cat", false, include_pattern, exclude_pattern);

    REQUIRE(output.status == minigrep::SearchStatus::Success);
    REQUIRE(output.matches.size() == 1);
    REQUIRE(output.matches[0].file_path == file_path);
    REQUIRE(output.matches[0].match.line == "a cat");

    fs::remove_all(root);
}