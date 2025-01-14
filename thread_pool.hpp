#pragma once

#include "thread_safe_queue.hpp"

#include <atomic>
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
    function_wrapper(F&& f) 
    : impl(new impl_type<F>(std::move(f))) 
    {}

    function_wrapper(function_wrapper&& other)
    : impl(std::move(other.impl))
    {}

    function_wrapper& operator=(function_wrapper&& other)
    {
        impl = std::move(other.impl);
        return *this;
    }

    function_wrapper(const function_wrapper&) = delete;
    function_wrapper(function_wrapper&) = delete;
    function_wrapper& operator=(const function_wrapper&) = delete;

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
        impl_type(F&& f_) : f(std::move(f_)) {}
        void call() { f(); }
    };

    std::unique_ptr<impl_base> impl;

};
    }

    struct thread_pool
    {
        thread_pool();
        ~thread_pool();

    private:
        std::atomic_bool done;
        thread_safe_queue<detail::function_wrapper> work_queue;
        std::vector<std::thread> threads;
        

    };
} // namespace thread_pool