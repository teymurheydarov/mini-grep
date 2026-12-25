#pragma once

#include "thread_queue.h"

#include <cstddef>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>
#include <exception>

namespace minigrep
{
class ThreadPool
{
  public:
    explicit ThreadPool(std::size_t worker_count)
    {
        worker_count = worker_count == 0 ? 1 : worker_count;
        for (std::size_t i = 0; i < worker_count; ++i)
        {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }
    ~ThreadPool()
    {
        try
        {
            wait();
        }
        catch(...)
        {
        }

    };

    ThreadPool(const ThreadPool &) = delete;            // Disable copy constructor
    ThreadPool &operator=(const ThreadPool &) = delete; // Disable copy assignment
    ThreadPool(ThreadPool &&) = delete;                 // Disable move constructor
    ThreadPool &operator=(ThreadPool &&) = delete;      // Disable move assignment

    bool submit(std::function<void()> job)
    {
        return queue_.push(std::move(job));
    }

    inline void wait()
    {

        queue_.close();

        for (auto &worker : workers_)
        {
            if (worker.joinable())
            {
                worker.join();
                //lock exception_mutex
                std::lock_guard<std::mutex> lock(exception_mutex_);
            }
        }

        std::exception_ptr exception;
        {
            std::lock_guard<std::mutex> lock(exception_mutex_);
            exception = exception_;
            exception_ = nullptr;
        }

        if (exception)
        {
            std::rethrow_exception(exception);
        }
    }

  private:
    ThreadQueue<std::function<void()>> queue_;
    std::vector<std::thread> workers_;
    std::exception_ptr exception_;
    std::mutex exception_mutex_;
    void worker_loop()
    {
        while (const auto job = queue_.pop())
        {
            try
            {
                (*job)();
            }
            catch (...)
            {
                // Handle exceptions thrown by the job, protected with std::mutex
                std::lock_guard<std::mutex> lock(exception_mutex_);
                if (!exception_)
                {
                    exception_ = std::current_exception();
                }
            }
        }
    }
};
} // namespace minigrep