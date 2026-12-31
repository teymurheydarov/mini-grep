#pragma once

#include "thread_pool.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace minigrep
{
inline char normalizeAscii(char character)
{
    if (character >= 'A' && character <= 'Z')
    {
        return static_cast<char>(character + ('a' - 'A'));
    }
    return character;
}

inline bool containsBoyerMooreHorspool(std::string_view text, std::string_view pattern,
                                       bool case_insensitive = false)
{
    if (pattern.empty() || pattern.size() > text.size())
    {
        return false;
    }

    std::array<std::size_t, 256> shifts;
    shifts.fill(pattern.size());

    for (std::size_t index = 0; index + 1 < pattern.size(); ++index)
    {
        char character = pattern[index];
        if (case_insensitive)
        {
            character = normalizeAscii(character);
        }
        shifts[static_cast<unsigned char>(character)] = pattern.size() - index - 1;
    }

    std::size_t alignment = 0;
    while (alignment + pattern.size() <= text.size())
    {
        std::size_t pattern_index = pattern.size();
        while (pattern_index > 0)
        {
            char text_character = text[alignment + pattern_index - 1];
            char pattern_character = pattern[pattern_index - 1];
            if (case_insensitive)
            {
                text_character = normalizeAscii(text_character);
                pattern_character = normalizeAscii(pattern_character);
            }
            if (text_character != pattern_character)
            {
                break;
            }
            --pattern_index;
        }

        if (pattern_index == 0)
        {
            return true;
        }

        char character = text[alignment + pattern.size() - 1];
        if (case_insensitive)
        {
            character = normalizeAscii(character);
        }
        alignment += shifts[static_cast<unsigned char>(character)];
    }

    return false;
}

inline bool contains(std::string_view text, std::string_view pattern, bool case_insensitive = false)
{
    return containsBoyerMooreHorspool(text, pattern, case_insensitive);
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

struct matchingFileLine
{
    std::filesystem::path file_path;
    matchingLineWithNumber match;
};

struct DirectorySearchResult
{
    std::vector<matchingFileLine> matches;
    SearchStatus status;
};

enum class ScanResult
{
    FileError,
    NoNULBytes,
    FoundNULBytes
};

inline ScanResult scanForNULBytesInFile(const std::filesystem::path &file_path)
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

inline SearchResult identifyMatchingLinesInFile(const std::filesystem::path &file_path,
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
inline bool fileNameMatchesPattern(const std::filesystem::path &file, std::string_view pattern)
{
    // Compare as UTF-8: path::string() throws for names outside the Windows code page.
    const std::string file_name = file.filename().u8string();
    std::string suffix = std::filesystem::path(pattern).u8string();

    if (!suffix.empty() && suffix.front() == '*')
    {
        suffix.erase(0, 1);
    }

    if (suffix.empty() || file_name.size() < suffix.size())
    {
        return false;
    }

    return file_name.compare(file_name.size() - suffix.size(), suffix.size(), suffix) == 0;
}
// Recursive directory search for matching lines in regular text files.
inline DirectorySearchResult identifyMatchingLinesInDirectory(
    const std::filesystem::path &directory, std::string_view pattern, bool case_insensitive = false,
    std::string_view include_pattern = "", std::string_view exclude_pattern = "",
    std::size_t worker_count = std::thread::hardware_concurrency())
{
    std::vector<matchingFileLine> matching_lines;
    SearchStatus status = SearchStatus::Success;
    std::vector<std::filesystem::path> eligible_file_paths;
    try
    {
        for (const auto &entry : std::filesystem::recursive_directory_iterator(directory))
        {
            if (!std::filesystem::is_regular_file(entry.path()))
            {
                continue;
            }
            if (!include_pattern.empty() && !fileNameMatchesPattern(entry.path(), include_pattern))
            {
                continue;
            }
            if (!exclude_pattern.empty() && fileNameMatchesPattern(entry.path(), exclude_pattern))
            {
                continue;
            }
            eligible_file_paths.push_back(entry.path());
        }
    }
    catch (const std::filesystem::filesystem_error &)
    {
        status = SearchStatus::FileError;
    }
    std::sort(eligible_file_paths.begin(), eligible_file_paths.end());
    std::vector<SearchResult> file_results(eligible_file_paths.size());
    // Declared after the data the jobs use, so the workers are joined before it is destroyed.
    ThreadPool thread_pool(worker_count);
    for (std::size_t index = 0; index < eligible_file_paths.size(); ++index)
    {
        if (!thread_pool.submit([&, index] {
                const auto &file_path = eligible_file_paths[index];
                file_results[index] =
                    identifyMatchingLinesInFile(file_path, pattern, case_insensitive);
            }))
        {
            status = SearchStatus::FileError;
        }
    }
    thread_pool.wait();
    for (std::size_t index = 0; index < file_results.size(); ++index)
    {
        const auto &result = file_results[index];
        const auto &file_path = eligible_file_paths[index];
        if (result.status == SearchStatus::FileError)
        {
            status = SearchStatus::FileError;
            continue;
        }

        if (result.status == SearchStatus::BinaryFile)
        {
            continue;
        }

        for (const matchingLineWithNumber &match : result.matches)
        {
            matching_lines.push_back({file_path, match});
        }
    }
    return {matching_lines, status};
}

} // namespace minigrep
