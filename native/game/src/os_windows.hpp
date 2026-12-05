// (Stage 212) What Windows gives a lab in place of POSIX's, behind plain functions: <windows.h>'s macros stay in
// os_windows.cpp, out of every other translation unit.
#pragma once

#ifdef _WIN32
#include <cstddef>

namespace lab::os {

// a thread with a stack of `stack` bytes (reserved), running fn(arg); nullptr when it could not be started
void *thread_start(std::size_t stack, void (*fn)(void *), void *arg);
void thread_join(void *thread);

// the calling thread's CPU time, ns
double thread_cpu_ns();

} // namespace lab::os
#endif
