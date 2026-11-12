#include <iostream>
#include "minigrep.h"

int main()
{
    std::cout << "mini-grep 0.0.1\n";
    std::string file_path = "..\\filedata\\textFile.txt";
    std::string pattern = "cat";
    auto output = minigrep::identifyMatchingLinesInFile(file_path, pattern);
    if(!output.success)
    {
        std::cerr << "Failed to open file: " << file_path << "\n";
        return 1;
    }
    for (const auto& match : output.matches)
    {
        std::cout << file_path << ":" << match.line_number << ":" << match.line << "\n";
    }
    return 0;
}