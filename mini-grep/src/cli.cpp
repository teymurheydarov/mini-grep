#include <string>
#include <vector>
#include <stdexcept>

#include "cli.h"

namespace minigrep
{ 

UserInput userInputParser(const std::vector<std::string> &args)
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

} // namespace minigrep 