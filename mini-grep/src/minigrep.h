#pragma once
#include <string_view>  
#include <string>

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
                if(c >= 'A' && c <= 'Z')
                    c = static_cast<char>(c + ('a' - 'A'));
            }
            for (auto &c : pattern_lower)
            {
                if(c >= 'A' && c <= 'Z')
                    c = static_cast<char>(c + ('a' - 'A'));
            }
            return text_lower.find(pattern_lower) != std::string::npos;
        }
        return text.find(pattern) != std::string_view::npos;
    }

} // namespace minigrep
