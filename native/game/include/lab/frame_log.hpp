#pragma once
// The game's own frame times (Stage 1653, docs/TDD_1653_FRAME_LOG.md; the user, 2026-12-27: puzzle 35 is slow on the
// user's machine and not on the study's): a ring of the last 600 frames, each with its milliseconds, the window's size in
// pixels, the display's scale and the machine's load, their statistics, the corner text the screen shows, and the file
// written to the cache. Pure: the host gives the numbers (a frame's delta, the window, the scale, getloadavg), nothing
// here asks the clock or the system for them.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

struct FrameSample {
	double ms = 0.0; // the frame's time
	int32_t w = 0, h = 0; // the window's size, in pixels
	double scale = 1.0; // the display's scale
	double load = -1.0; // the machine's one-minute load average at the frame (negative: not known)
	double cpu_s = -1.0; // (the host's) this process's CPU seconds used since it began, all threads (negative: not known)
	bool operator==(const FrameSample &) const = default;
};

struct FrameStats {
	size_t frames = 0;
	double mean_ms = 0.0, p50_ms = 0.0, p95_ms = 0.0, max_ms = 0.0;
	double fps = 0.0; // 1000 / mean_ms
};

class FrameLog {
public:
	static constexpr size_t CAPACITY = 600;
	void record(const FrameSample &sample); // the 601st frame takes the oldest's place
	size_t size() const { return count_; }
	uint64_t total() const { return total_; } // frames recorded since the start, kept or not
	double launch_s() const { return total_ms_ / 1000.0; } // the frames' time since the start, seconds
	// this process's CPU seconds a second of wall time, over the last second of frames kept (negative: not known)
	double cpu_rate() const;
	std::vector<FrameSample> frames() const; // oldest first
	FrameStats stats() const; // over the frames kept; p50 and p95 the nearest rank
	// the corner's lines (fps; ms mean/p95/max; window px, scale; load), of the last frame kept
	std::vector<std::string> overlay_lines() const;
	// "chem-frame-log/1": {"format", "stamp", "frames": n, "stats": {...}, "window": [w, h], "scale", "load_per_second":
	// [...] (the load at the first frame of each second of frame time), "seconds": [{"frames", "ms", "load", "cpu_s"}]
	// (a second of frame time each: the frames in it, their ms, the load at its first, the process's CPU seconds used in it), "launch_s", "samples": [{"ms", "w", "h", "scale", "load"}]}
	std::string to_json(std::string_view stamp) const;
	// <dir>/<stamp>.json (the directory made); false and `why` where it cannot be
	bool write(const std::string &dir, const std::string &stamp, std::string &path, std::string &why) const;
	// a file's text read back (what to_json made); false and `why` where it is not one
	static bool parse(std::string_view text, FrameLog &out, std::string &why);

private:
	std::vector<FrameSample> ring_;
	size_t head_ = 0, count_ = 0; // head_: where the next frame goes
	uint64_t total_ = 0;
	double total_ms_ = 0.0;
};

} // namespace lab
