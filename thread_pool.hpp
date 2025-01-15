#pragma once

#include "thread_safe_queue.hpp"

#include <atomic>
#include <future>
#include <thread>
#include <vector>

namespace thread_pool
{
    namespace detail
    {
        struct function_wrapper
        {
            function_wrapper() = default;

            template <typename F>
            function_wrapper(F &&f)
                : impl(new impl_type<F>(std::move(f)))
            {
            }

            function_wrapper(function_wrapper &&other)
                : impl(std::move(other.impl))
            {
            }

            function_wrapper &operator=(function_wrapper &&other)
            {
                impl = std::move(other.impl);
                return *this;
            }

            function_wrapper(const function_wrapper &) = delete;
            function_wrapper(function_wrapper &) = delete;
            function_wrapper &operator=(const function_wrapper &) = delete;

            void operator()()
            {
                impl->call();
            }

        private:
            struct impl_base
            {
                virtual void call() = 0;
                virtual ~impl_base() {}
            };

            template <typename F>
            struct impl_type : impl_base
            {
                F f;
                impl_type(F &&f_) : f(std::move(f_)) {}
                void call() { f(); }
            };

            std::unique_ptr<impl_base> impl;
        };

        struct join_threads
        {
            join_threads(std::vector<std::thread> &threads)
                : threads(threads)
            {
            }

            ~join_threads()
            {
                for (unsigned long i = 0; i < threads.size(); ++i)
                {
                    if (threads[i].joinable())
                    {
                        threads[i].join();
                    }
                }
            }

        private:
            std::vector<std::thread> &threads;
        };
    }

    struct thread_pool
    {
        thread_pool()
            : done(false), joiner(threads)
        {
            const unsigned thread_count = std::thread::hardware_concurrency();

            try
            {
                for (unsigned int i = 0; i < thread_count; ++i)
                {
                    threads.push_back(std::thread(&thread_pool::worker_thread, this));
                }
            }
            catch (...)
            {
                done = true;
                throw;
            }
        }

        ~thread_pool()
        {
            done = true;
        }

        template <typename F>
        std::future<typename std::result_of<F()>::type> submit(F f)
        {
            typedef typename std::result_of<F()>::type result_type;

            std::packaged_task<result_type()> task(std::move(f));
            std::future<result_type> res(task.get_future());
            work_queue.push(std::move(task));
            return res;
        }

    private:
        void worker_thread()
        {
            while (!done)
            {
                detail::function_wrapper task;
                if (work_queue.try_pop(task))
                {
                    task();
                }
                else
                {
                    std::this_thread::yield();
                }
            }
        }

        std::atomic_bool done;
        thread_safe_queue<detail::function_wrapper> work_queue;
        std::vector<std::thread> threads;
        detail::join_threads joiner;
    };
} // namespace thread_pool