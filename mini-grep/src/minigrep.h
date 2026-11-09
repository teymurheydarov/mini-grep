#pragma once
#include <string_view>

namespace minigrep
{

bool contains(std::string_view text, std::string_view pattern)
{
    if (pattern.empty())
    {
        return false;
    }
    return text.find(pattern) != std::string_view::npos;
}

} // namespace minigrep
