#include <interruptible_thread.hpp>

namespace thread_pool
{
thread_local interrupt_flag this_thread_interrupt_flag;
}