// (Stage 511, GAME_SPEC §12.3 "Kept beams") where each pixel's kept beams are in their pool: hosts/godot/kept_tiles.hpp
#include "../../hosts/godot/kept_tiles.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace lab {
int optics_job_place(int beam); // (optics_single.cpp: the per-pixel source's own, in the GPU's arithmetic)
float optics_shape_told(float tag, int range, int lifts);
float optics_lifts_at(float x, float y, int tag, float share);
}

using chem_godot::KeptTiles;
using Box = KeptTiles::Box;

namespace {

bool under(const std::vector<Box> &boxes, int x, int y) {
	for (const Box &b : boxes) {
		if (x >= b.left && x < b.right && y >= b.top && y < b.bottom) {
			return true;
		}
	}
	return false;
}

// O44: every pixel some rectangle lies over has a record no other pixel has, under the pool's most, or is counted among
// those with none; "" where it holds
std::string check_records(const KeptTiles &tiles, const std::vector<Box> &boxes, int width, int height, int64_t most) {
	std::set<int64_t> given;
	int64_t none = 0;
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			if (!under(boxes, x, y)) {
				continue;
			}
			const int64_t r = tiles.record(x, y);
			if (r < 0) {
				++none;
			} else if (r >= tiles.needed() * KeptTiles::RECORDS || r >= most * KeptTiles::RECORDS) {
				return "O44: a record past the pool's";
			} else if (!given.insert(r).second) {
				return "O44: two pixels with one record";
			}
		}
	}
	return none == tiles.unkept() ? "" : "O44: " + std::to_string(none) + " pixels with no record, " + std::to_string(tiles.unkept()) + " counted";
}

} // namespace

TEST_CASE("kept tiles: O44, every pixel under a rectangle has a record of its own, or is counted as having none, over random rectangles coming, going and moving (Stage 511)") {
	std::mt19937 rng(511);
	const auto in = [&](int lo, int hi) { return lo + static_cast<int>(rng() % static_cast<uint32_t>(hi - lo + 1)); };
	for (const auto &[width, height] : { std::pair{ 320, 180 }, std::pair{ 327, 171 } }) { // (a side screen's odd size too)
		for (const int64_t most : { int64_t(4000), int64_t(360), int64_t(0) }) {
			KeptTiles tiles;
			tiles.resize(width, height);
			std::vector<Box> boxes;
			for (int step = 0; step < 60; ++step) {
				const int what = in(0, 3);
				if (what == 0 || boxes.empty()) {
					const int x = in(-40, width), y = in(-40, height);
					boxes.push_back({ x, y, x + in(0, 150), y + in(0, 150) });
				} else if (what == 1) {
					boxes.erase(boxes.begin() + in(0, static_cast<int>(boxes.size()) - 1));
				} else {
					Box &b = boxes[static_cast<size_t>(in(0, static_cast<int>(boxes.size()) - 1))];
					const int dx = in(-9, 9);
					b.left += dx;
					b.right += dx;
				}
				tiles.cover(boxes, most);
				const std::string why = check_records(tiles, boxes, width, height, most);
				REQUIRE_MESSAGE(why.empty(), why, " at step ", step, ", most ", most);
			}
		}
	}
}

TEST_CASE("kept tiles: O44's self-test: it fires where a table was made of other rectangles (Stage 511)") {
	KeptTiles tiles;
	tiles.resize(320, 180);
	const std::vector<Box> was{ { 10, 10, 60, 60 } }, now{ { 10, 10, 60, 60 }, { 100, 10, 160, 60 } };
	tiles.cover(was, 1000);
	CHECK(check_records(tiles, was, 320, 180, 1000).empty());
	CHECK_FALSE(check_records(tiles, now, 320, 180, 1000).empty());
}

TEST_CASE("kept tiles: the tubes in their bath seen six times closer have a record each in the pool, where a record for each rectangle's pixel did not fit; what a rectangle's growth leaves is the others' records (Stage 511)") {
	// (the zoom play's rectangles at 6x: the bath, its three tubes, the flask beside them)
	const std::vector<Box> close{ { 840, 505, 1304, 1080 }, { 905, 200, 1006, 1080 }, { 1030, 200, 1131, 1080 }, { 1155, 200, 1256, 1080 } };
	constexpr int64_t MOST = int64_t(384) * 1024 * 1024 / (66 * 16) / KeptTiles::RECORDS;
	KeptTiles tiles;
	tiles.resize(1920, 1080);
	CHECK(tiles.cover(close, MOST));
	CHECK(tiles.unkept() == 0);
	int64_t summed = 0;
	for (const Box &b : close) {
		summed += int64_t(b.right - b.left) * (b.bottom - b.top);
	}
	CHECK(summed > MOST * KeptTiles::RECORDS * 4 / 3);
	// the same rectangles: the same table, said so
	CHECK_FALSE(tiles.cover(close, MOST));
	// the first grows, as a carried vessel's does: every other pixel keeps its record
	std::vector<Box> grown = close;
	grown[0].left -= 48;
	const KeptTiles before = tiles;
	CHECK(tiles.cover(grown, MOST));
	for (const Box &b : close) {
		for (int y = b.top; y < b.bottom; y += 7) {
			for (int x = b.left; x < b.right; x += 5) {
				REQUIRE(tiles.record(x, y) == before.record(x, y));
			}
		}
	}
	// gone, their slots are another's
	tiles.cover({ { 0, 0, 64, 64 } }, MOST);
	CHECK(tiles.needed() <= before.needed());
	CHECK(tiles.record(20, 20) >= 0);
	CHECK(tiles.record(20, 20) < 64 * KeptTiles::RECORDS);
}

TEST_CASE("kept tiles: the passes' tile is the table's (Stage 511)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/hosts/godot/optics_compute.cpp");
	std::ostringstream text;
	text << in.rdbuf();
	CHECK(text.str().find("const int KEPT_TILE = " + std::to_string(KeptTiles::TILE) + ";") != std::string::npos);
}

TEST_CASE("kept tiles: a job of the passes brings every place in the pool back as it was, where a float alone does not (Stage 517)") {
	// the pool's vec4s (optics_compute.cpp: 384 MB of them), and twice that
	constexpr int POOL = 384 * 1024 * 1024 / 16;
	int wrong = 0, wrong_alone = 0;
	for (int at = 0; at < 2 * POOL; ++at) {
		wrong += lab::optics_job_place(at) != at ? 1 : 0;
		wrong_alone += at < POOL && int(float(at)) != at ? 1 : 0;
	}
	CHECK(wrong == 0);
	CHECK(wrong_alone > POOL / 8); // (the fault: a third of the pool lies past 2^24, every odd place there its neighbour)
	// and the host's passes put and take it so, at each of their three places
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/hosts/godot/optics_compute.cpp");
	std::ostringstream text;
	text << in.rdbuf();
	const std::string host = text.str();
	size_t takes = 0;
	for (size_t at = host.find("beam_place("); at != std::string::npos; at = host.find("beam_place(", at + 1)) {
		++takes;
	}
	CHECK(host.find("beam_place_put(beam)") != std::string::npos);
	CHECK(takes == 2);
	CHECK(host.find("float(beam)") == std::string::npos);
}

TEST_CASE("kept tiles: what is kept of a pixel's rays is told of the range it is read in and of a lift, whatever the tag (Stage 517)") {
	int same_range = 0, same_lift = 0, lost_in_sum = 0;
	for (int tag = 0; tag < 1 << 20; tag += 7) { // (optics_scene.cpp's tags: whole numbers to 2^20, 0 none)
		for (const int lifts : { 0, 1, 37, 63 }) {
			const float seen = lab::optics_shape_told(float(tag), 0, lifts), warm = lab::optics_shape_told(float(tag), 1, lifts);
			same_range += seen == warm || seen < 0.0f || warm >= 0.0f ? 1 : 0; // (and no lift makes one the other)
			same_lift += lifts > 0 && (seen == lab::optics_shape_told(float(tag), 0, lifts - 1) || warm == lab::optics_shape_told(float(tag), 1, lifts - 1)) ? 1 : 0;
		}
		const float sum = 14.0f * float(tag); // (the sum it was told by: a body's tag by its place among them, the twentieth's)
		lost_in_sum += sum + 0.41f == sum ? 1 : 0;
	}
	CHECK(same_range == 0);
	CHECK(same_lift == 0);
	CHECK(lost_in_sum > 10000);
}

TEST_CASE("the per-pixel source: a lift is taken up tile by tile, once each, and a corner of the pixels' lattice with the first pixel it touches (Stage 521)") {
	constexpr int W = 96, H = 128;
	const auto taken = [](double x, double y, int tag, double share) {
		const float lifts = lab::optics_lifts_at(float(x), float(y), tag, float(share));
		REQUIRE((lifts == float(tag) || lifts == float((tag + 63) % 64)));
		return lifts == float(tag);
	};
	for (const int tag : { 0, 5, 63 }) {
		CAPTURE(tag);
		std::vector<char> was(W * H, 0);
		for (int step = 0; step <= 16; ++step) {
			const double share = step / 16.0;
			std::vector<char> now(W * H);
			int count = 0, lost = 0, torn = 0, early = 0;
			for (int y = 0; y < H; ++y) {
				for (int x = 0; x < W; ++x) {
					now[y * W + x] = taken(x + 0.5, y + 0.5, tag, share);
					count += now[y * W + x];
					lost += was[y * W + x] && !now[y * W + x] ? 1 : 0;
					torn += now[y * W + x] != now[(y - y % 32) * W + x - x % 2] ? 1 : 0; // (a tile, the GPU's group, is whole)
				}
			}
			for (int y = 1; y < H; ++y) {
				for (int x = 1; x < W; ++x) {
					const bool any = now[y * W + x] || now[y * W + x - 1] || now[(y - 1) * W + x] || now[(y - 1) * W + x - 1];
					early += taken(x, y, tag, share) != any ? 1 : 0;
				}
			}
			CHECK(lost == 0);
			CHECK(torn == 0);
			CHECK(early == 0);
			CHECK(std::abs(count - share * W * H) <= 0.12 * W * H);
			was = now;
		}
		CHECK(std::count(was.begin(), was.end(), char(1)) == W * H);
	}
}

TEST_CASE("kept tiles: the pool is 384 MB until a view needs more, then a quarter over its need, within a sixteenth of the machine's memory and 1 GB (Stage 549)") {
	constexpr int64_t RECORD = 1072, GB = int64_t(1) << 30;
	const int64_t base = KeptTiles::BASE / RECORD / KeptTiles::RECORDS * KeptTiles::RECORDS;
	for (const int64_t memory : { int64_t(0), 4 * GB, 8 * GB, 16 * GB, 64 * GB }) {
		const int64_t most = KeptTiles::most_slots(memory, RECORD), bytes = most * KeptTiles::RECORDS * RECORD;
		CHECK(bytes <= std::max(KeptTiles::BASE, std::min(memory / 16, GB)));
		CHECK(most * KeptTiles::RECORDS >= base);
		for (const int64_t needed : { int64_t(1), base, base + 1, int64_t(475000), int64_t(2000000) }) {
			const int64_t given = std::min(needed, most * KeptTiles::RECORDS); // (the tiles ask no more than the most)
			const int64_t held = KeptTiles::capacity(given, most, RECORD, true);
			CHECK(held >= given);
			CHECK(held <= most * KeptTiles::RECORDS);
			CHECK((given > base || held == base)); // (no view that fits it takes more than the base)
			CHECK(KeptTiles::capacity(given, most, RECORD, false) >= given);
		}
	}
	CHECK(KeptTiles::most_slots(8 * GB, RECORD) > KeptTiles::most_slots(0, RECORD));
}

TEST_CASE("kept tiles: a pool grown gives the tiles that had no slot theirs, and moves no other's (Stage 549)") {
	KeptTiles tiles;
	tiles.resize(160, 80);
	const std::vector<Box> boxes = { { 0, 0, 160, 80 } }; // 200 tiles
	REQUIRE(tiles.cover(boxes, 120));
	CHECK(tiles.wanted() == 200);
	CHECK(tiles.needed() == 120);
	CHECK(tiles.unkept() == 80 * KeptTiles::RECORDS);
	const std::vector<int32_t> before = tiles.slots();
	CHECK_FALSE(tiles.cover(boxes, 120)); // (as it was: nothing to send)
	REQUIRE(tiles.cover(boxes, 250));
	CHECK(tiles.unkept() == 0);
	CHECK(tiles.needed() == 200);
	for (size_t i = 0; i < before.size(); ++i) {
		CHECK((before[i] < 0 || tiles.slots()[i] == before[i]));
	}
	CHECK(tiles.cover({ { 0, 0, 16, 16 } }, 250));
	CHECK(tiles.wanted() == 4);
}
