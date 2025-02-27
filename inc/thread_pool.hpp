#pragma once

#include "thread_safe_queue.hpp"

#include <atomic>
#include <future>
#include <memory>
#include <queue>
#include <thread>
#include <vector>

namespace thread_pool
{
namespace detail
{
struct function_wrapper
{
    function_wrapper() = default;

    template<typename F>
    function_wrapper( F&& f )
    : impl( new impl_type<F>( std::forward<F&&>( f ) ) )
    {}

    function_wrapper( function_wrapper&& other ) noexcept
    : impl( std::move( other.impl ) )
    {}

    function_wrapper& operator=( function_wrapper&& other ) noexcept
    {
        impl = std::move( other.impl );
        return *this;
    }

    function_wrapper( const function_wrapper& )            = delete;
    function_wrapper( function_wrapper& )                  = delete;
    function_wrapper& operator=( const function_wrapper& ) = delete;

    void operator()()
    {
        impl->call();
    }

private:
    struct impl_base
    {
        virtual void call() = 0;

        impl_base()                   = default;
        impl_base( const impl_base& ) = default;
        impl_base( impl_base&& )      = default;
        virtual ~impl_base()          = default;

        impl_base& operator=( const impl_base& ) = default;
        impl_base& operator=( impl_base&& )      = default;
    };

    template<typename F>
    struct impl_type : impl_base
    {
        impl_type( F&& f_ )
        : f( std::move( f_ ) )
        {}

        void call() override
        {
            f();
        }

        F f;
    };

    std::unique_ptr<impl_base> impl;
};

struct join_threads
{
    join_threads( std::vector<std::thread>& threads )
    : threads( threads )
    {
    }

    ~join_threads()
    {
        for ( unsigned long i = 0; i < threads.size(); ++i )
        {
            if ( threads[i].joinable() )
            {
                threads[i].join();
            }
        }
    }

    join_threads()                                 = delete;
    join_threads( const join_threads& )            = delete;
    join_threads( join_threads&& )                 = delete;
    join_threads& operator=( const join_threads& ) = delete;
    join_threads& operator=( join_threads&& )      = delete;

private:
    std::vector<std::thread>& threads;
};

class work_stealing_queue
{
public:
    using data_type = function_wrapper;

    work_stealing_queue()  = default;
    ~work_stealing_queue() = default;

    void push( data_type data )
    {
        std::lock_guard<std::mutex> lock( the_mutex );
        the_queue.push_front( std::move( data ) );
    }

    bool empty() const
    {
        std::lock_guard<std::mutex> lock( the_mutex );
        return the_queue.empty();
    }

    /// <summary>
    /// Pop an element from the front of the queue.
    /// </summary>
    /// <param name="res">The popped element.</param>
    /// <returns>true if an element was popped off the queue, false if the queue is empty.</returns>
    bool try_pop( data_type& res )
    {
        std::lock_guard<std::mutex> lock( the_mutex );

        if ( the_queue.empty() )
        {
            return false;
        }

        res = std::move( the_queue.front() );
        the_queue.pop_front();

        return true;
    }

    /// <summary>
    /// Steal an element from the back of the queue.
    /// </summary>
    /// <param name="res">The popped element.</param>
    /// <returns>true if an element was popped off the queue, false if the queue is empty.</returns>
    bool try_steal( data_type& res )
    {
        std::lock_guard<std::mutex> lock( the_mutex );
        if ( the_queue.empty() )
        {
            return false;
        }
        res = std::move( the_queue.back() );
        the_queue.pop_back();
        return true;
    }

    work_stealing_queue( const work_stealing_queue& )            = delete;
    work_stealing_queue( work_stealing_queue&& )                 = delete;
    work_stealing_queue& operator=( const work_stealing_queue& ) = delete;
    work_stealing_queue& operator=( work_stealing_queue&& )      = delete;

private:
    std::deque<data_type> the_queue;
    mutable std::mutex    the_mutex;
};
}  // namespace detail

struct thread_pool
{
    thread_pool()
    : done( false )
    , joiner( threads )
    {
        const unsigned thread_count = std::thread::hardware_concurrency();

        try
        {
            for ( unsigned int i = 0; i < thread_count; ++i )
            {
                threads.emplace_back( &thread_pool::worker_thread, this );
            }
        }
        catch ( ... )
        {
            done = true;
            throw;
        }
    }

    ~thread_pool()
    {
        done = true;
    }

    template<typename F>
    std::future<typename std::result_of<F()>::type> submit( F f )
    {
        typedef typename std::result_of<F()>::type result_type;

        std::packaged_task<result_type()> task( std::move( f ) );
        std::future<result_type>          res( task.get_future() );

        if ( local_work_queue )
        {
            local_work_queue->push( std::move( task ) );
        }
        else
        {
            work_queue.push( std::move( task ) );
        }

        return res;
    }

    void run_pending_task()
    {
        detail::function_wrapper task;
        if ( local_work_queue && !local_work_queue->empty() )
        {
            task = std::move( local_work_queue->front() );
            local_work_queue->pop();
            task();
        }
        else if ( work_queue.try_pop( task ) )
        {
            task();
        }
        else
        {
            std::this_thread::yield();
        }
    }

    thread_pool( const thread_pool& )            = delete;
    thread_pool( thread_pool&& )                 = delete;
    thread_pool& operator=( const thread_pool& ) = delete;
    thread_pool& operator=( thread_pool&& )      = delete;

private:
    void worker_thread()
    {
        local_work_queue.reset( new local_queue_type );

        while ( !done )
        {
            run_pending_task();
        }
    }

    typedef std::queue<detail::function_wrapper>          local_queue_type;
    static thread_local std::unique_ptr<local_queue_type> local_work_queue;

    std::atomic_bool                            done;
    thread_safe_queue<detail::function_wrapper> work_queue;
    std::vector<std::thread>                    threads;
    detail::join_threads                        joiner;
};
}  // namespace thread_pool