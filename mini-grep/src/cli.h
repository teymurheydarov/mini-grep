#pragma once
#include <string>
#include <vector>

namespace minigrep
{
struct UserInput
{
    std::string pattern;
    std::string path;
    bool case_insensitive = false;
    bool show_line_numbers = false;
    bool search_directories_recursively = false;
    std::string include_pattern;
    std::string exclude_pattern;
    bool show_help = false;
};
UserInput userInputParser(const std::vector<std::string> &args);
} // namespace minigrep