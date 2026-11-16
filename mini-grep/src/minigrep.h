#pragma once
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace minigrep
{
inline bool contains(std::string_view text, std::string_view pattern, bool case_insensitive = false)
{
    if (pattern.empty())
    {
        return false;
    }
    if (case_insensitive)
    {
        std::string text_lower(text);
        std::string pattern_lower(pattern);
        for (auto &c : text_lower)
        {
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c + ('a' - 'A'));
        }
        for (auto &c : pattern_lower)
        {
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c + ('a' - 'A'));
        }
        return text_lower.find(pattern_lower) != std::string::npos;
    }
    return text.find(pattern) != std::string_view::npos;
}

struct matchingLineWithNumber
{
    std::string line;
    std::size_t line_number;
};

enum class SearchStatus
{
    Success,
    FileError,
    BinaryFile
};

struct SearchResult
{
    std::vector<matchingLineWithNumber> matches;
    SearchStatus status;
};

enum class ScanResult
{
    FileError,
    NoNULBytes,
    FoundNULBytes
};

struct UserInput
{
    std::string pattern;
    std::string path;
    bool case_insensitive = false;
    bool show_line_numbers = false;
    bool search_directories_recursively = false;
};

inline UserInput userInputParser(const std::vector<std::string> &args)
{
    UserInput input;
    std::size_t index = 0;
    // check if there are no arguments provided
    if (args.size() == 0)
    {
        throw std::invalid_argument("No arguments provided");
    }
    // unknown flags parser
    for (const auto &arg : args)
    {
        if (arg == "--")
        {
            break;
        }
        if (arg[0] == '-' && arg != "-i" && arg != "-n" && arg != "-r")
        {
            throw std::invalid_argument("Unknown flag: " + arg);
        }
    }
    while (index < args.size() &&
           (args[index] == "-i" || args[index] == "-n" || args[index] == "-r"))
    {
        if (args[index] == "-i")
            input.case_insensitive = true;
        if (args[index] == "-n")
            input.show_line_numbers = true;
        if (args[index] == "-r")
            input.search_directories_recursively = true;
        ++index;
    }
    if (index < args.size() && args[index] == "--")
    {
        ++index;
    }
    if (args.size() - index < 2)
    {
        throw std::invalid_argument("Pattern and path are required");
    }
    if (args.size() - index > 2)
    {
        throw std::invalid_argument("Too many arguments provided");
    }
    if (index < args.size())
        input.pattern = args[index++];
    if (index < args.size())
        input.path = args[index];
    return input;
}

inline ScanResult scanForNULBytesInFile(const std::string &file_path)
{
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open())
    {
        return ScanResult::FileError;
    }
    char c;
    while (file.get(c))
    {
        if (c == '\0')
        {
            return ScanResult::FoundNULBytes;
        }
    }
    if (file.bad() || !file.eof())
    {
        return ScanResult::FileError;
    }
    return ScanResult::NoNULBytes;
}

inline SearchResult identifyMatchingLinesInFile(const std::string &file_path,
                                                std::string_view pattern,
                                                bool case_insensitive = false)
{
    std::vector<matchingLineWithNumber> matching_lines;

    // read the file
    std::ifstream file(file_path);
    if (!file.is_open())
    {
        return {{}, SearchStatus::FileError};
    }
    ScanResult scan_result = scanForNULBytesInFile(file_path);
    if (scan_result == ScanResult::FileError)
    {
        return {{}, SearchStatus::FileError};
    }
    if (scan_result == ScanResult::FoundNULBytes)
    {
        return {{}, SearchStatus::BinaryFile};
    }
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(file, line))
    {
        line_number++;
        if (contains(line, pattern, case_insensitive))
        {
            matching_lines.push_back({line, line_number});
        }
    }
    if (file.bad() || !file.eof())
    {
        return {{}, SearchStatus::FileError};
    }
    return {matching_lines, SearchStatus::Success};
}

} // namespace minigrep
