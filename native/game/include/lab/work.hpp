// The work a process does (Stage 74, Stage 75): the instructions it retired, the same on a fast core and a slow one
// and under any load, where the clock and even a thread's own CPU time are a core's speed too (docs/WORKFLOW.md, "A
// cost is held by the work, not the clock"). On Linux by the processor's
// counter where it may be read (Stage 997); else the thread's own CPU time in nanoseconds stands for it.
#pragma once

#include <ctime>

#ifdef __APPLE__
#include <libproc.h>
#include <sys/resource.h>
#include <unistd.h>
#elif defined(__linux__)
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cstdint>
#endif

namespace lab {

#ifdef __linux__
// (Stage 997) the instructions this process and the threads it starts retire outside the kernel, by the processor's own
// counter: GitHub's ARM runners have one (its AMD ones do not), read once kernel.perf_event_paranoid allows it. -1: none
inline int work_counter() {
	static const int fd = [] {
		perf_event_attr a{};
		a.type = PERF_TYPE_HARDWARE;
		a.size = sizeof(a);
		a.config = PERF_COUNT_HW_INSTRUCTIONS;
		a.exclude_kernel = 1;
		a.exclude_hv = 1;
		a.inherit = 1;
		return static_cast<int>(syscall(SYS_perf_event_open, &a, 0, -1, -1, PERF_FLAG_FD_CLOEXEC));
	}();
	return fd;
}
#endif

#ifdef _WIN32
namespace os {
double thread_cpu_ns(); // (Stage 212) game/src/os_windows.cpp
}
#endif

// true when work_done() counts instructions (macOS; Linux with a counter), false when it reads the thread's CPU time
inline bool work_is_instructions() {
#ifdef __APPLE__
	rusage_info_v4 r{};
	return proc_pid_rusage(getpid(), RUSAGE_INFO_V4, reinterpret_cast<rusage_info_t *>(&r)) == 0 && r.ri_instructions > 0;
#elif defined(__linux__)
	return work_counter() >= 0;
#else
	return false;
#endif
}

// (Stage 212) the calling thread's CPU time, ns, on every platform
inline double thread_cpu_ns() {
#ifdef _WIN32
	return os::thread_cpu_ns();
#else
	timespec t{};
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
	return static_cast<double>(t.tv_sec) * 1e9 + static_cast<double>(t.tv_nsec);
#endif
}

inline double work_done() {
#ifdef __APPLE__
	rusage_info_v4 r{};
	if (proc_pid_rusage(getpid(), RUSAGE_INFO_V4, reinterpret_cast<rusage_info_t *>(&r)) == 0 && r.ri_instructions > 0) {
		return static_cast<double>(r.ri_instructions);
	}
#elif defined(__linux__)
	uint64_t n = 0;
	if (work_counter() >= 0 && read(work_counter(), &n, sizeof(n)) == static_cast<ssize_t>(sizeof(n))) {
		return static_cast<double>(n);
	}
#endif
	return thread_cpu_ns();
}

} // namespace lab
