#include "cli.h"
#include "minigrep.h"
#include <iostream>

int main(int argc, char *argv[])
{
    std::cout << "mini-grep 0.0.1\n";
    std::vector<std::string> args(argv + 1, argv + argc);
    minigrep::UserInput input;
    try
    {
        input = minigrep::userInputParser(args);
    }
    catch (const std::invalid_argument &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    if (input.search_directories_recursively)
    {
        std::cerr << "Recursive directory search is not supported yet\n";
        return 2;
    }
    std::string file_path = input.path;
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
            std::cout << file_path << ":" << match.line_number << ":" << match.line << "\n";
        else
            std::cout << file_path << ":" << match.line << "\n";
    }
    return 0;
}