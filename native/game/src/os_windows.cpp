// (Stage 212) os_windows.hpp: Windows's threads and their CPU time
#ifdef _WIN32
#include "os_windows.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <process.h>
#include <windows.h>

namespace lab::os {

namespace {
struct Start {
	void (*fn)(void *);
	void *arg;
};
unsigned __stdcall run(void *start) {
	const Start s = *static_cast<Start *>(start);
	delete static_cast<Start *>(start);
	s.fn(s.arg);
	return 0;
}
} // namespace

void *thread_start(std::size_t stack, void (*fn)(void *), void *arg) {
	auto *start = new Start{ fn, arg };
	const uintptr_t h = _beginthreadex(nullptr, static_cast<unsigned>(stack), run, start, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
	if (h == 0) {
		delete start;
		return nullptr;
	}
	return reinterpret_cast<void *>(h);
}

void thread_join(void *thread) {
	WaitForSingleObject(static_cast<HANDLE>(thread), INFINITE);
	CloseHandle(static_cast<HANDLE>(thread));
}

double thread_cpu_ns() {
	FILETIME created, exited, kernel, user;
	if (!GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user)) {
		return 0.0;
	}
	const auto ticks = [](const FILETIME &f) { return (static_cast<unsigned long long>(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
	return static_cast<double>(ticks(kernel) + ticks(user)) * 100.0; // 100 ns ticks
}

} // namespace lab::os
#endif
