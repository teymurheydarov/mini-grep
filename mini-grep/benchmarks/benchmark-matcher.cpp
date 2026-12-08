#include "../src/minigrep.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

namespace
{
constexpr int iterations = 1000;

bool containsNaive(std::string_view text, std::string_view pattern)
{
    if (pattern.empty() || pattern.size() > text.size())
    {
        return false;
    }

    for (std::size_t alignment = 0; alignment + pattern.size() <= text.size(); ++alignment)
    {
        std::size_t index = 0;
        while (index < pattern.size() && text[alignment + index] == pattern[index])
        {
            ++index;
        }
        if (index == pattern.size())
        {
            return true;
        }
    }

    return false;
}

bool containsWithStdSearch(std::string_view text, std::string_view pattern)
{
    if (pattern.empty())
    {
        return false;
    }

    return std::search(text.begin(), text.end(), pattern.begin(), pattern.end()) != text.end();
}

struct Scenario
{
    std::string name;
    std::string text;
    std::string pattern;
    bool expected;
};

template <typename Matcher>
void runBenchmark(std::string_view matcher_name, const Scenario &scenario, Matcher matcher)
{
    volatile bool result = false;
    const auto start = std::chrono::steady_clock::now();
    for (int iteration = 0; iteration < iterations; ++iteration)
    {
        result = matcher(scenario.text, scenario.pattern);
    }
    const auto end = std::chrono::steady_clock::now();

    if (result != scenario.expected)
    {
        std::cerr << matcher_name << " produced an incorrect result for " << scenario.name << '\n';
        std::exit(EXIT_FAILURE);
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
    std::cout << std::left << std::setw(28) << scenario.name << std::setw(16) << matcher_name
              << std::right << std::setw(12) << elapsed.count() / iterations << " ns/iteration\n";
}

void benchmarkScenario(const Scenario &scenario)
{
    if (containsNaive(scenario.text, scenario.pattern) != scenario.expected ||
        minigrep::containsBoyerMooreHorspool(scenario.text, scenario.pattern) != scenario.expected ||
        containsWithStdSearch(scenario.text, scenario.pattern) != scenario.expected)
    {
        std::cerr << "The scenario expectations are inconsistent: " << scenario.name << '\n';
        std::exit(EXIT_FAILURE);
    }

    runBenchmark("naive", scenario, containsNaive);
    runBenchmark("BMH", scenario, [](std::string_view text, std::string_view pattern) {
        return minigrep::containsBoyerMooreHorspool(text, pattern);
    });
    runBenchmark("std::search", scenario, containsWithStdSearch);
}
} // namespace

int main()
{
    const Scenario no_match{"no match", std::string(200000, 'a'), "aaaaaaaaaaaaaaaab", false};
    std::string match_at_end(200000, 'x');
    match_at_end += "needle-in-a-haystack";
    const Scenario late_match{"match at end", match_at_end, "needle-in-a-haystack", true};
    const Scenario short_pattern{"short pattern", std::string(200000, 'x') + 'z', "z", true};
    const Scenario repeated_partial{
        "repeated partial matches", std::string(200000, 'a'), "aaaaab", false};

    std::cout << "Iterations per measurement: " << iterations << '\n';
    benchmarkScenario(no_match);
    benchmarkScenario(late_match);
    benchmarkScenario(short_pattern);
    benchmarkScenario(repeated_partial);
}
