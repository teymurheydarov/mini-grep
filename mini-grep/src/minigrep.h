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
