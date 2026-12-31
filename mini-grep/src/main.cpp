#include "cli.h"
#include "minigrep.h"
#include <exception>
#include <filesystem>
#include <iostream>

namespace
{
constexpr const char *usage =
    "Usage: mini-grep [options] [--] pattern path\n"
    "\n"
    "Prints the lines that contain pattern in the file path.\n"
    "\n"
    "Options:\n"
    "  -i                 ignore the case of ASCII letters\n"
    "  -n                 print line numbers\n"
    "  -r                 search all files in the directory path and below\n"
    "  --include PATTERN  with -r, search only files whose name ends in PATTERN, e.g. *.txt\n"
    "  --exclude PATTERN  with -r, skip files whose name ends in PATTERN\n"
    "  --help             print this help\n"
    "\n"
    "Exit code: 0 if a line matched, 1 if none matched or an error occurred.\n";

int run(int argc, char *argv[])
{
    std::vector<std::string> args(argv + 1, argv + argc);
    const auto input = minigrep::userInputParser(args);
    if (input.show_help)
    {
        std::cout << usage;
        return 0;
    }
    const std::filesystem::path search_path = input.path;
    // Every path is printed as UTF-8, which can represent any file name.
    const std::string file_path = search_path.u8string();
    if (input.search_directories_recursively)
    {
        const auto output = minigrep::identifyMatchingLinesInDirectory(
            search_path, input.pattern, input.case_insensitive, input.include_pattern,
            input.exclude_pattern);
        for (const auto &result : output.matches)
        {
            const std::string matched_file = result.file_path.u8string();
            if (input.show_line_numbers)
            {
                std::cout << matched_file << ":" << result.match.line_number << ":"
                          << result.match.line << "\n";
            }
            else
            {
                std::cout << matched_file << ":" << result.match.line << "\n";
            }
        }
        // Some files may be unreadable; the matches from the others are still valid.
        if (output.status == minigrep::SearchStatus::FileError)
        {
            std::cerr << "Failed to traverse or read directory: " << file_path << "\n";
            return 1;
        }
        return output.matches.empty() ? 1 : 0;
    }
    std::string pattern = input.pattern;
    auto output =
        minigrep::identifyMatchingLinesInFile(search_path, pattern, input.case_insensitive);
    if (output.status == minigrep::SearchStatus::FileError)
    {
        std::cerr << "Failed to open or read file: " << file_path << "\n";
        return 1;
    }
    if (output.status == minigrep::SearchStatus::BinaryFile)
    {
        std::cerr << "File contains NUL bytes: " << file_path << "\n";
        return 1;
    }
    for (const auto &match : output.matches)
    {
        if (input.show_line_numbers)
        {
            std::cout << file_path << ":" << match.line_number << ":" << match.line << "\n";
        }
        else
        {
            std::cout << file_path << ":" << match.line << "\n";
        }
    }
    return output.matches.empty() ? 1 : 0;
}

int reportError(const char *message) noexcept
{
    try
    {
        std::cerr << "Error: " << message << "\n";
    }
    catch (...)
    {
    }

    return 1;
}
} // namespace

int main(int argc, char *argv[])
{
    try
    {
        return run(argc, argv);
    }
    catch (const std::exception &e)
    {
        return reportError(e.what());
    }
    catch (...)
    {
        return reportError("unexpected exception");
    }
}