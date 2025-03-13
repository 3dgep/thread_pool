#include <thread_pool.hpp>

namespace thread_pool
{
thread_local detail::work_stealing_queue* thread_pool::local_work_queue = nullptr;
thread_local unsigned                     thread_pool::my_index         = static_cast<unsigned>(-1);
}  // namespace thread_pool