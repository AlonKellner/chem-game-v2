#pragma once

// (Stage 575, GAME_SPEC §4.6, §10; T-FND-6 part 3) An array of what a table counts: its dissolved particles, its liquids.
// N are held in place, as many as a table of today's has (no allocation, a copy as cheap as an array's); a table with
// more is given as many as it has. Zeroed as it is made, but where made `unset` (Stage 64: what is set before it is read
// is not filled, which cost a fifth of a step); what is grown beyond N is zeroed.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace chem {

struct Unset {};
inline constexpr Unset unset{};

template <class T, size_t N>
class Sized {
public:
	Sized() noexcept { in_.fill(T{}); }
	explicit Sized(Unset) noexcept {}
	explicit Sized(size_t n) noexcept : Sized() { grow(n); }
	Sized(size_t n, Unset) noexcept { grow(n); }
	Sized(const Sized &o) noexcept { copy(o); }
	Sized &operator=(const Sized &o) noexcept {
		if (this != &o) {
			copy(o);
		}
		return *this;
	}
	Sized(Sized &&o) noexcept { take(o); }
	Sized &operator=(Sized &&o) noexcept {
		if (this != &o) {
			take(o);
		}
		return *this;
	}

	// as many as `n` (no fewer than N): those beyond N zeroed, those held kept
	[[gnu::always_inline]] void grow(size_t n) noexcept {
		if (n > size_) [[unlikely]] {
			spill(n);
		}
	}
	[[gnu::always_inline]] void fill(const T &v) {
		if (!spill_) {
			in_.fill(v); // (a fixed length: as a std::array's)
		} else {
			std::fill(at_, at_ + size_, v);
		}
	}

	[[gnu::always_inline]] T &operator[](size_t i) {
		held(i);
		return at_[i];
	}
	[[gnu::always_inline]] const T &operator[](size_t i) const {
		held(i);
		return at_[i];
	}
	[[gnu::always_inline]] T *data() { return at_; }
	[[gnu::always_inline]] const T *data() const { return at_; }
	[[gnu::always_inline]] size_t size() const { return size_; }
	T *begin() { return at_; }
	T *end() { return at_ + size_; }
	const T *begin() const { return at_; }
	const T *end() const { return at_ + size_; }
	bool spilled() const { return at_ != in_.data(); }
	// (as a std::array's: as many held, each the same; the asserts' builds compare a cell's kept particles so)
	friend bool operator==(const Sized &a, const Sized &b) { return a.size_ == b.size_ && std::equal(a.begin(), a.end(), b.begin()); }
	// each index held, `f(i)`: where nothing spilled a loop of N, a fixed length as a std::array's is (unrolled as it
	// was before Stage 575), else of as many as held
	template <class F>
	[[gnu::always_inline]] void each(F &&f) const {
		if (!spill_) {
			for (size_t i = 0; i < N; ++i) {
				f(i);
			}
		} else {
			for (size_t i = 0; i < size_; ++i) {
				f(i);
			}
		}
	}

private:
	// (the sanitizers' build: an index past what is held, which no sanitizer sees inside the object, stops it)
	void held([[maybe_unused]] size_t i) const {
#if defined(CHEM_SANITIZED)
		if (i >= size_) {
			std::fprintf(stderr, "chem::Sized: index %zu past the %zu held\n", i, size_);
			std::abort();
		}
#endif
	}
	// (the heap's paths out of the callers' lines: an array in place, which every table up to N has, costs its callers
	// what a std::array did)
	// (noexcept: a heap that cannot hold a table's particles ends the program, and its callers keep no paths to unwind)
	[[gnu::noinline, gnu::cold]] void spill(size_t n) noexcept {
		std::unique_ptr<T[]> more(new T[n]());
		std::copy(at_, at_ + size_, more.get());
		spill_ = std::move(more);
		at_ = spill_.get();
		size_ = n;
	}
	[[gnu::noinline, gnu::cold]] void copy_spilled(const Sized &o) noexcept {
		if (size_ != o.size_) {
			spill_.reset(new T[o.size_]);
			at_ = spill_.get();
			size_ = o.size_;
		}
		std::copy(o.at_, o.at_ + o.size_, at_);
	}
	void copy(const Sized &o) noexcept {
		if (o.spill_) [[unlikely]] {
			copy_spilled(o);
			return;
		}
		if (spill_) [[unlikely]] {
			spill_.reset();
			at_ = in_.data();
			size_ = N;
		}
		in_ = o.in_;
	}
	void take(Sized &o) noexcept {
		if (o.spill_) [[unlikely]] {
			spill_ = std::move(o.spill_);
			at_ = spill_.get();
			size_ = o.size_;
			o.at_ = o.in_.data();
			o.size_ = N;
		} else {
			if (spill_) [[unlikely]] {
				spill_.reset();
				at_ = in_.data();
				size_ = N;
			}
			in_ = o.in_;
		}
	}

	std::array<T, N> in_;
	std::unique_ptr<T[]> spill_;
	T *at_ = in_.data();
	size_t size_ = N;
};

} // namespace chem
