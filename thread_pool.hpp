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
    function_wrapper()  = default;
    ~function_wrapper() = default;

    // Use SFINAE to prevent this constructor from matching the move constructor.
    template<typename FunctionType, typename std::enable_if<!std::is_same<typename std::decay<FunctionType>::type, function_wrapper>::value>::type* = nullptr>
    function_wrapper( FunctionType&& f )
    : impl( new impl_type<FunctionType>( std::forward<FunctionType>( f ) ) )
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
    function_wrapper& operator=( const function_wrapper& ) = delete;

    void operator()() const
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

    template<typename FunctionType>
    struct impl_type : impl_base
    {
        impl_type( FunctionType&& f )
        : f( std::move( f ) )
        {}

        void call() override
        {
            f();
        }

        FunctionType f;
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
                queues.emplace_back( new detail::work_stealing_queue );
                threads.emplace_back( &thread_pool::worker_thread, this, i );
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

    template<typename FunctionType>
    std::future<typename std::result_of<FunctionType()>::type> submit( FunctionType f )
    {
        typedef typename std::result_of<FunctionType()>::type result_type;

        std::packaged_task<result_type()> task( std::move( f ) );
        std::future<result_type>          res( task.get_future() );

        if ( local_work_queue )
        {
            local_work_queue->push( std::move( task ) );
        }
        else
        {
            pool_work_queue.push( std::move( task ) );
        }

        return res;
    }

    void run_pending_task()
    {
        task_type task;
        if ( pop_task_from_local_queue( task ) || pop_task_from_pool_queue( task ) || pop_task_from_other_thread_queue( task ) )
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
    typedef detail::function_wrapper task_type;

    void worker_thread( unsigned index )
    {
        my_index         = index;
        local_work_queue = queues[my_index].get();

        while ( !done )
        {
            run_pending_task();
        }
    }

    bool pop_task_from_local_queue( task_type& task )
    {
        return local_work_queue && local_work_queue->try_pop( task );
    }

    bool pop_task_from_pool_queue( task_type& task )
    {
        return pool_work_queue.try_pop( task );
    }

    bool pop_task_from_other_thread_queue( task_type& task )
    {
        for ( unsigned i = 0; i < queues.size(); ++i )
        {
            const unsigned index = ( my_index + i + 1 ) % queues.size();
            if ( queues[index]->try_steal( task ) )
            {
                return true;
            }
        }
        return false;
    }

    std::atomic_bool                                          done;
    thread_safe_queue<task_type>                              pool_work_queue;
    std::vector<std::unique_ptr<detail::work_stealing_queue>> queues;
    std::vector<std::thread>                                  threads;
    detail::join_threads                                      joiner;

    static thread_local detail::work_stealing_queue* local_work_queue;
    static thread_local unsigned                     my_index;
};

#if defined( THREAD_POOL_IMPLEMENTATION )
thread_local detail::work_stealing_queue* thread_pool::local_work_queue = nullptr;
thread_local unsigned                     thread_pool::my_index         = static_cast<unsigned>( -1 );
#endif // THREAD_POOL_IMPLEMENTATION

}  // namespace thread_pool