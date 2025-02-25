#include <thread_pool.hpp>

namespace thread_pool
{
thread_local std::unique_ptr<thread_pool::local_queue_type> thread_pool::local_work_queue;
}