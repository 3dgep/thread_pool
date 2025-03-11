#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <future>
#include <thread>
#include <string>

namespace thread_pool
{

struct thread_interrupted_exception : std::exception
{
    explicit thread_interrupted_exception( std::string message )
    : message( std::move(message) )
    {}

    const char* what() const noexcept override
    {
        return message.c_str();
    }

private:
    std::string message;
};

struct interrupt_flag
{
    interrupt_flag() = default;

    void set()
    {
        flag.store( true, std::memory_order_relaxed );
        std::lock_guard<std::mutex> lk( set_clear_mutex );
        if ( thread_cond )
        {
            thread_cond->notify_all();
        }
        else if ( thread_cond_any )
        {
            thread_cond_any->notify_all();
        }
    }

    bool is_set() const
    {
        return flag.load( std::memory_order_relaxed );
    }

    void set_condition_variable( std::condition_variable& cv )
    {
        std::lock_guard<std::mutex> lk( set_clear_mutex );
        thread_cond = &cv;
    }

    void clear_condition_variable()
    {
        std::lock_guard<std::mutex> lk( set_clear_mutex );
        thread_cond = nullptr;
    }

    struct clear_cv_on_destruct
    {
        ~clear_cv_on_destruct();
    };

private:
    template<typename Lockable>
    friend void interrupt_wait( std::condition_variable_any& cv, Lockable& lk );

    std::atomic<bool>            flag { false };
    std::condition_variable*     thread_cond     = nullptr;
    std::condition_variable_any* thread_cond_any = nullptr;
    std::mutex                   set_clear_mutex;

    template<typename Lockable>
    struct custom_lock
    {
        interrupt_flag* self;
        Lockable&       lk;

        custom_lock( interrupt_flag* self, std::condition_variable_any& cond, Lockable& lk )
        : self( self )
        , lk( lk )
        {
            self->set_clear_mutex.lock();
            self->thread_cond_any = &cond;
        }

        void unlock()
        {
            lk.unlock();
            self->set_clear_mutex.unlock();
        }

        void lock()
        {
            std::lock( self->set_clear_mutex, lk );
        }

        ~custom_lock()
        {
            self->thread_cond_any = nullptr;
            self->set_clear_mutex.unlock();
        }
    };

    template<typename Lockable>
    void wait( std::condition_variable_any& cv, Lockable& lk );
};

extern thread_local interrupt_flag this_thread_interrupt_flag;

inline interrupt_flag::clear_cv_on_destruct::~clear_cv_on_destruct()
{
    this_thread_interrupt_flag.clear_condition_variable();
}

class interruptible_thread
{
public:
    interruptible_thread()                              = default;
    interruptible_thread( const interruptible_thread& ) = delete;

    template<typename FunctionType, typename... Args>
    explicit interruptible_thread( FunctionType f, Args... args )
    {
        std::promise<interrupt_flag*> p;

        internal_thread = std::thread( [f, &p, args...] {
            p.set_value( &this_thread_interrupt_flag );
            try
            {
                f( args... );
            }
            // Catch the thread_interrupted_exception that was not caught in the thread's function.
            catch ( const thread_interrupted_exception& )
            {}
        } );

        flag = p.get_future().get();
    }

    interruptible_thread( interruptible_thread&& other ) noexcept
    : internal_thread( std::move( other.internal_thread ) )
    {
        flag = std::exchange( other.flag, nullptr );
    }

    ~interruptible_thread()
    {
        interrupt();
    }

    interruptible_thread& operator=( const interruptible_thread& ) = delete;
    interruptible_thread& operator=( interruptible_thread&& other ) noexcept
    {
        if ( this == &other )
            return *this;

        internal_thread = std::move( other.internal_thread );
        flag            = std::exchange( other.flag, nullptr );

        return *this;
    }

    void interrupt() const
    {
        // TODO: Do we need a mutex here?
        if ( flag )
        {
            flag->set();
        }
    }

    bool joinable() const noexcept
    {
        return internal_thread.joinable();
    }

    std::thread::id get_id() const noexcept
    {
        return internal_thread.get_id();
    }

    std::thread::native_handle_type native_handle()
    {
        return internal_thread.native_handle();
    }

    void swap( interruptible_thread& other ) noexcept
    {
        std::swap( internal_thread, other.internal_thread );
        std::swap( flag, other.flag );
    }

    void join()
    {
        internal_thread.join();
        flag = nullptr;
    }

    void detach()
    {
        internal_thread.detach();
        flag = nullptr;
    }

    static unsigned int hardware_concurrency() noexcept
    {
        return std::thread::hardware_concurrency();
    }

private:
    std::thread     internal_thread;
    interrupt_flag* flag = nullptr;
};

/// <summary>
/// Call this from your thread function to check if the thread has been asked to be interrupted.
/// Throws thread_interrupted_exception if the thread should be interrupted.
/// </summary>
inline void interrupt_point()
{
    if ( this_thread_interrupt_flag.is_set() )
    {
        throw thread_interrupted_exception( "Thread interrupted!" );
    }
}

inline void interrupt_wait( std::condition_variable& cv, std::unique_lock<std::mutex>& lk )
{
    interrupt_point();
    this_thread_interrupt_flag.set_condition_variable( cv );
    interrupt_flag::clear_cv_on_destruct guard;
    interrupt_point();
    cv.wait_for( lk, std::chrono::milliseconds( 1 ) );
    interrupt_point();
}

template<typename Lockable>
void interrupt_wait( std::condition_variable_any& cv, Lockable& lk )
{
    this_thread_interrupt_flag.wait( cv, lk );
}

template<typename Predicate>
void interrupt_wait( std::condition_variable& cv, std::unique_lock<std::mutex>& lk, Predicate pred )
{
    interrupt_point();
    this_thread_interrupt_flag.set_condition_variable( cv );
    interrupt_flag::clear_cv_on_destruct guard;

    while ( !this_thread_interrupt_flag.is_set() && !pred() )
    {
        cv.wait_for( lk, std::chrono::milliseconds( 1 ) );
    }
    interrupt_point();
}

template<typename Lockable>
void interrupt_flag::wait( std::condition_variable_any& cv, Lockable& lk )
{
    custom_lock<Lockable> cl( this, cv, lk );
    interrupt_point();
    cv.wait( cl );
    interrupt_point();
}

}  // namespace thread_pool

namespace std
{
inline void swap( thread_pool::interruptible_thread& lhs, thread_pool::interruptible_thread& rhs ) noexcept
{
    lhs.swap( rhs );
}
}  // namespace std