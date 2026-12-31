#include "../src/thread_pool.h"
#include "../src/thread_queue.h"

#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <stdexcept>
#include <thread>

TEST_CASE("ThreadQueue returns items in FIFO order")
{
    minigrep::ThreadQueue<int> queue;

    REQUIRE(queue.push(1));
    REQUIRE(queue.push(2));
    REQUIRE(queue.push(3));
    REQUIRE(queue.pop() == std::optional<int>{1});
    REQUIRE(queue.pop() == std::optional<int>{2});
    REQUIRE(queue.pop() == std::optional<int>{3});
}
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
TEST_CASE("ThreadPool reports a job exception after all jobs finish")
{
    std::atomic<int> total = 0;
    minigrep::ThreadPool pool{2};

    REQUIRE(pool.submit([&total] { ++total; }));
    REQUIRE(pool.submit([] { throw std::runtime_error("error"); }));
    REQUIRE(pool.submit([&total] { ++total; }));

    REQUIRE_THROWS_AS(pool.wait(), std::runtime_error);
    REQUIRE(total == 2);
}
TEST_CASE("ThreadPool uses one worker when count is zero")
{
    std::atomic<bool> executed = false;
    minigrep::ThreadPool pool{0};

    REQUIRE(pool.submit([&executed] { executed = true; }));
    pool.wait();

    REQUIRE(executed);
}

TEST_CASE("ThreadQueue drains queued items after closing")
{
    minigrep::ThreadQueue<int> queue;

    REQUIRE(queue.push(42));
    queue.close();

    REQUIRE_FALSE(queue.push(24));
    REQUIRE(queue.pop() == std::optional<int>{42});
    REQUIRE_FALSE(queue.pop().has_value());
}

TEST_CASE("ThreadQueue close wakes a waiting consumer")
{
    minigrep::ThreadQueue<int> queue;
    std::optional<int> result;
    std::thread consumer([&queue, &result] { result = queue.pop(); });

    queue.close();
    consumer.join();

    REQUIRE_FALSE(result.has_value());
}

TEST_CASE("ThreadPool executes all submitted jobs")
{
    std::atomic<int> total = 0;
    minigrep::ThreadPool pool{2};
    REQUIRE(pool.submit([&total] { ++total; }));
    REQUIRE(pool.submit([&total] { ++total; }));
    REQUIRE(pool.submit([&total] { ++total; }));
    pool.wait();
    REQUIRE(total == 3);
}
