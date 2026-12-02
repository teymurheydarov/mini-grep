#include "cli.h"
#include "minigrep.h"
#include <exception>
#include <iostream>

namespace
{
int run(int argc, char *argv[])
{
    std::cout << "mini-grep 0.0.1\n";
    std::vector<std::string> args(argv + 1, argv + argc);
    const auto input = minigrep::userInputParser(args);
    std::string file_path = input.path;
    if (input.search_directories_recursively)
    {
        const auto output = minigrep::identifyMatchingLinesInDirectory(
            file_path, input.pattern, input.case_insensitive, input.include_pattern,
            input.exclude_pattern);
        if (output.status == minigrep::SearchStatus::FileError)
        {
            std::cerr << "Failed to traverse or read directory: " << file_path << "\n";
            return 1;
        }

        for (const auto &result : output.matches)
        {
            const std::string matched_file = result.file_path.string();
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
        return 0;
    }
    std::string pattern = input.pattern;
    auto output = minigrep::identifyMatchingLinesInFile(file_path, pattern, input.case_insensitive);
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
    return 0;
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