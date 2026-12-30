#pragma once
// thread-safe producer/consumer queue with mutex and condition_variable
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <utility>
namespace minigrep
{
template <typename T> class ThreadQueue
{
  public:
    bool push(T value)
    {
        {
            std::scoped_lock<std::mutex> lock(mutex_);
            if (closed_)
            {
                return false;
            }
            queue_.push(std::move(value));
        }
        cond_var_.notify_one();
        return true;
    }

    std::optional<T> pop()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_var_.wait(lock, [this] { return !queue_.empty() || closed_; });
        if (queue_.empty())
        {
            return std::nullopt;
        }
        T value = std::move(queue_.front());
        queue_.pop();
        return value;
    }

    void close()
    {
        {
            std::scoped_lock<std::mutex> lock(mutex_);
            closed_ = true;
        }
        cond_var_.notify_all();
    }

  private:
    std::queue<T> queue_;
    std::mutex mutex_;
    std::condition_variable cond_var_;
    bool closed_ = false;
};
} // namespace minigrep