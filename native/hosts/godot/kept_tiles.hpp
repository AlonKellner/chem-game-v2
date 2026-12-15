#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

// Where each pixel's kept beams are in their pool (GAME_SPEC §12.3 "Kept beams", Stage 511): the screen in tiles of
// TILE x TILE pixels, each tile a rectangle of rays lies over given a slot (TILE x TILE records) that is its own until
// none does. A pixel in several rectangles is stepped by the first alone (Stage 96) and has one record: before, every
// rectangle had one for each of its pixels, one rectangle after another, so a tube standing in a bath had its pixels'
// twice, and a rectangle that grew moved the records of every one after it, traced again. Nothing of Godot's: tested
// by itself (native/tests/game/test_kept_tiles.cpp).
namespace chem_godot {

class KeptTiles {
public:
	static constexpr int TILE = 8; // (the passes' KEPT_TILE; at 16 what the tiles round up to took a tenth of the pool)
	static constexpr int64_t RECORDS = int64_t(TILE) * TILE; // a slot's
	struct Box {
		int32_t left, top, right, bottom;
		bool operator==(const Box &o) const { return left == o.left && top == o.top && right == o.right && bottom == o.bottom; }
	};

	// The screen's size, in pixels: another one starts again.
	void resize(int width, int height) {
		if (width == width_ && height == height_) {
			return;
		}
		width_ = width;
		height_ = height;
		across_ = (width + TILE - 1) / TILE;
		down_ = (height + TILE - 1) / TILE;
		slots_.assign(static_cast<size_t>(across_) * static_cast<size_t>(down_), -1);
		used_.clear();
		boxes_.clear();
		unkept_ = 0;
		held_ = false;
	}
	// The rectangles as they are now, in their passes' order, and the most slots the pool may have. Whether the table
	// changed. A tile none lies over any more gives its slot up; one newly under one takes the lowest free.
	bool cover(const std::vector<Box> &boxes, int64_t most) {
		if (held_ && boxes == boxes_) {
			return false;
		}
		const bool first = !held_;
		held_ = true;
		boxes_ = boxes;
		std::vector<uint8_t> wanted(slots_.size(), 0);
		for (const Box &b : boxes) {
			const int x0 = std::max(b.left, 0) / TILE, y0 = std::max(b.top, 0) / TILE;
			const int x1 = (std::min(b.right, width_) + TILE - 1) / TILE, y1 = (std::min(b.bottom, height_) + TILE - 1) / TILE;
			if (b.right <= b.left || b.bottom <= b.top) {
				continue;
			}
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					wanted[index(x, y)] = 1;
				}
			}
		}
		bool changed = first;
		for (size_t i = 0; i < slots_.size(); ++i) {
			if (wanted[i] == 0 && slots_[i] >= 0) {
				used_[static_cast<size_t>(slots_[i])] = 0;
				slots_[i] = -1;
				changed = true;
			}
		}
		size_t free = 0;
		unkept_ = 0;
		for (int y = 0; y < down_; ++y) {
			for (int x = 0; x < across_; ++x) {
				const size_t i = index(x, y);
				if (wanted[i] == 0 || slots_[i] >= 0) {
					continue;
				}
				while (free < used_.size() && used_[free] != 0) {
					++free;
				}
				if (static_cast<int64_t>(free) < most) {
					if (free == used_.size()) {
						used_.push_back(0);
					}
					used_[free] = 1;
					slots_[i] = static_cast<int32_t>(free);
					changed = true;
				} else {
					unkept_ += covered(x, y);
				}
			}
		}
		return changed;
	}
	// each tile's slot, row by row (-1: none; the pool is full, or nothing lies over it)
	const std::vector<int32_t> &slots() const { return slots_; }
	int across() const { return across_; }
	// the slots the pool must have (the highest given, and one)
	int64_t needed() const {
		size_t n = used_.size();
		while (n > 0 && used_[n - 1] == 0) {
			--n;
		}
		return static_cast<int64_t>(n);
	}
	// the pixels some rectangle lies over that have no record (a pixel in several counted once)
	int64_t unkept() const { return unkept_; }
	// a pixel's record, -1 with none (the passes' own sum, for the test)
	int64_t record(int x, int y) const {
		const int32_t slot = slots_[index(x / TILE, y / TILE)];
		return slot < 0 ? -1 : slot * RECORDS + int64_t(y % TILE) * TILE + x % TILE;
	}

private:
	int width_ = 0, height_ = 0, across_ = 0, down_ = 0;
	bool held_ = false;
	std::vector<int32_t> slots_;
	std::vector<uint8_t> used_;
	std::vector<Box> boxes_;
	int64_t unkept_ = 0;
	size_t index(int x, int y) const { return static_cast<size_t>(y) * static_cast<size_t>(across_) + static_cast<size_t>(x); }
	// how many of a tile's pixels some rectangle lies over
	int64_t covered(int x, int y) const {
		uint32_t rows[TILE] = {};
		const int px = x * TILE, py = y * TILE;
		for (const Box &b : boxes_) {
			const int l = std::max(b.left, px) - px, r = std::min({ b.right, px + TILE, width_ }) - px;
			const int t = std::max(b.top, py) - py, e = std::min({ b.bottom, py + TILE, height_ }) - py;
			if (l >= r) {
				continue;
			}
			for (int k = t; k < e; ++k) {
				rows[k] |= ((1u << (r - l)) - 1u) << l;
			}
		}
		int64_t n = 0;
		for (uint32_t row : rows) {
			for (; row != 0; row &= row - 1) {
				++n;
			}
		}
		return n;
	}
};

} // namespace chem_godot
