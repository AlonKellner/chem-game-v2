// The limits study's build of the per-pixel source (Stage 465; GAME_SPEC §12.3; docs/TDD_465_ZOOM_MEASURED.md): the
// single-precision build over again (game/src/optics_single.cpp, the same text and arithmetic) in a namespace of its
// own, with each of the source's study limits taken from the environment as the Godot host takes them
// (LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST, LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES: optics_pixel_host.inc). So
// what a limit does to the pass's rays, its work and its picture is counted where no GPU runs (`chem_tool study pass
// --limits`), beside the lab's own builds, which no limit reaches: this build is the headless host's alone, and
// with no limit asked it is the single-precision build's, bit for bit.
#define OPTICS_LIMITS_HOST 1
#define shader32 shader32_limits
#define optics_frames_single optics_frames_limits
#define optics_passage_single optics_passage_limits
#include "../../game/src/optics_single.cpp"

#include <atomic>
#include <cstdio>

namespace lab {

// (Stage 484) The five limits the picture's level sets, between two frames (no frame is being made), and the lifts' tag
// (Stage 521: and how much of the screen has taken the last lift up):
// `study pass --lift MARK` lifts them as lab::Detail's last level does.
void optics_limits_set(int legs, int nodes, int turns, int meetings, int one_way, int tag, double share) {
	shader32_limits::limit_legs = legs;
	shader32_limits::limit_nodes = nodes;
	shader32_limits::limit_trace_turns = turns;
	shader32_limits::limit_trace_most = meetings;
	shader32_limits::limit_one_way = one_way;
	shader32_limits::limit_tag = tag;
	shader32_limits::limit_share = static_cast<float>(share);
}

// (Stage 622) the second colour by ratio, a study's (LAB_SECOND_RATIO): how far each colour taken by ratio lay from
// the exact one, on the eye metric (8 visible), in bins of a quarter to 16, by its number of changes since an exact read
namespace {
constexpr int RATIO_BINS = 65;
std::atomic<int64_t> ratio_bins[RATIO_BINS] = {};
std::atomic<int64_t> ratio_exact{ 0 };
std::atomic<int64_t> ratio_by_since[33] = {};
std::atomic<int64_t> ratio_over_by_since[33] = {};
std::atomic<int64_t> ratio_worst_milli{ 0 };
} // namespace

namespace shader32_limits {
void ratio_seen(double apart, int since) {
	if (apart < 0.0) {
		ratio_exact.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	const int bin = std::min(RATIO_BINS - 1, static_cast<int>(apart * 4.0));
	ratio_bins[bin].fetch_add(1, std::memory_order_relaxed);
	const int k = std::min(std::max(since, 0), 32);
	ratio_by_since[k].fetch_add(1, std::memory_order_relaxed);
	if (apart > 1.0) {
		ratio_over_by_since[k].fetch_add(1, std::memory_order_relaxed);
	}
	const auto milli = static_cast<int64_t>(apart * 1000.0);
	int64_t was = ratio_worst_milli.load(std::memory_order_relaxed);
	while (milli > was && !ratio_worst_milli.compare_exchange_weak(was, milli, std::memory_order_relaxed)) {
	}
}
} // namespace shader32_limits

// what the frames since the last call took by ratio, said and begun again (nothing where none was asked)
void optics_ratio_report(const char *mark) {
	int64_t taken = 0;
	for (auto &b : ratio_bins) {
		taken += b.load();
	}
	const int64_t exact = ratio_exact.exchange(0);
	if (taken == 0 && exact == 0) {
		return;
	}
	std::printf("ratio %-14s exact %lld by ratio %lld worst %.2f |", mark, static_cast<long long>(exact), static_cast<long long>(taken), static_cast<double>(ratio_worst_milli.exchange(0)) / 1000.0);
	int64_t bins[RATIO_BINS];
	for (int i = 0; i < RATIO_BINS; i++) {
		bins[i] = ratio_bins[i].exchange(0);
	}
	for (const double limit : { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0 }) {
		int64_t under = 0;
		for (int i = 0; i < static_cast<int>(limit * 4.0); i++) {
			under += bins[i];
		}
		std::printf(" over %.2f %lld", limit, static_cast<long long>(taken - under));
	}
	std::printf(" | over 1 by changes since exact:");
	for (int k = 1; k <= 32; k++) {
		const int64_t n = ratio_by_since[k].exchange(0);
		const int64_t over = ratio_over_by_since[k].exchange(0);
		if (n > 0) {
			std::printf(" %d:%lld/%lld", k, static_cast<long long>(over), static_cast<long long>(n));
		}
	}
	ratio_by_since[0].exchange(0);
	ratio_over_by_since[0].exchange(0);
	std::printf("\n");
}

} // namespace lab
