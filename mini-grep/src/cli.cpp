#include <stdexcept>
#include <string>
#include <vector>

#include "cli.h"

namespace minigrep
{

namespace
{
std::size_t parseOptions(const std::vector<std::string> &args, std::size_t index, UserInput &input)
{
    while (index < args.size() &&
           (args[index] == "-i" || args[index] == "-n" || args[index] == "-r" ||
            args[index] == "--include" || args[index] == "--exclude"))
    {
        if (args[index] == "-i")
        {
            input.case_insensitive = true;
        }
        if (args[index] == "-n")
        {
            input.show_line_numbers = true;
        }
        if (args[index] == "-r")
        {
            input.search_directories_recursively = true;
        }
        if (args[index] == "--include")
        {
            if (index + 1 >= args.size())
            {
                throw std::invalid_argument("Missing argument for --include");
            }

            input.include_pattern = args[index + 1];
            index += 2;
            continue;
        }
        if (args[index] == "--exclude")
        {
            if (index + 1 >= args.size())
            {
                throw std::invalid_argument("Missing argument for --exclude");
            }

            input.exclude_pattern = args[index + 1];
            index += 2;
            continue;
        }
        ++index;
    }
    return index;
}
} // namespace

UserInput userInputParser(const std::vector<std::string> &args)
{
    UserInput input;
    std::size_t index = 0;
    // check if there are no arguments provided
    if (args.empty())
    {
        throw std::invalid_argument("No arguments provided");
    }
    index = parseOptions(args, index, input);
    if (index < args.size() && args[index] == "--help")
    {
        input.show_help = true;
        return input;
    }
    // unknown flags parser
    for (const auto &arg : args)
    {
        if (arg == "--")
        {
            break;
        }
        if (!arg.empty() && arg[0] == '-' && arg != "-i" && arg != "-n" && arg != "-r" &&
            arg != "--include" && arg != "--exclude")
        {
            throw std::invalid_argument("Unknown flag: " + arg);
        }
    }

    if (!input.include_pattern.empty() && !input.search_directories_recursively)
    {
        throw std::invalid_argument("--include requires -r");
    }
    if (!input.exclude_pattern.empty() && !input.search_directories_recursively)
    {
        throw std::invalid_argument("--exclude requires -r");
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
    {
        input.pattern = args[index++];
    }
    if (index < args.size())
    {
        input.path = args[index];
    }
    return input;
}

} // namespace minigrep