#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

// A whole number for each species of a table, of which only those that are not nought are stored (GAME_SPEC §4.3, §19
// "Cost by what a cell holds"; Stage 525, docs/TDD_525_COST_BY_WHAT_IS_HELD.md): what a cell holds of each species, and
// how many particles each of its solids is in. A cell holds some five to twenty of the table's species: a copy of it
// costs what it holds, and so does a loop over it, however many species the table knows. Read and written as a vector
// of one number a species is (`n[s]`, `n[s] += 3`, size(), ==); and walked by what is held, in the species' order:
//
//   for (size_t s = n.first(); s < n.size(); s = n.after(s)) { ... n[s] ... }
//
// which meets exactly the species a loop over every one would not find nought, in its order, and may change any of them
// as it goes (the next is looked for from where it stands).
namespace chem {

class SparseCounts {
public:
	static constexpr size_t BITS = 64;

	// one species' number, to be changed: it stands for its place, not for the number now there
	class Ref {
	public:
		operator int64_t() const { return static_cast<const SparseCounts *>(of_)->operator[](at_); } // NOLINT: read as the number it is
		Ref &operator=(int64_t v) {
			of_->set(at_, v);
			return *this;
		}
		Ref &operator=(const Ref &o) { return *this = static_cast<int64_t>(o); }
		Ref &operator+=(int64_t v) { return *this = static_cast<int64_t>(*this) + v; }
		Ref &operator-=(int64_t v) { return *this = static_cast<int64_t>(*this) - v; }
		Ref &operator/=(int64_t v) { return *this = static_cast<int64_t>(*this) / v; }
		Ref &operator++() { return *this += 1; }
		Ref &operator--() { return *this -= 1; }

	private:
		friend class SparseCounts;
		Ref(SparseCounts *of, size_t at) : of_(of), at_(at) {}
		Ref(const Ref &) = default;
		SparseCounts *of_;
		size_t at_;
	};

	// every species' number in turn, noughts and all
	class Iterator {
	public:
		using iterator_category = std::input_iterator_tag;
		using value_type = int64_t;
		using difference_type = std::ptrdiff_t;
		using pointer = const int64_t *;
		using reference = int64_t;
		Iterator(const SparseCounts *of, size_t at) : of_(of), at_(at) {}
		int64_t operator*() const { return (*of_)[at_]; }
		Iterator &operator++() {
			++at_;
			return *this;
		}
		Iterator operator++(int) {
			const Iterator was = *this;
			++at_;
			return was;
		}
		bool operator==(const Iterator &o) const { return at_ == o.at_; }

	private:
		const SparseCounts *of_;
		size_t at_;
	};

	SparseCounts() = default;
	explicit SparseCounts(size_t size) { assign(size); } // each nought
	SparseCounts(size_t size, int64_t each) { assign(size, each); }
	SparseCounts(const std::vector<int64_t> &each) { // NOLINT: a state built by hand gives its numbers as a list
		assign(each.size());
		for (size_t s = 0; s < each.size(); ++s) {
			set(s, each[s]);
		}
	}
	std::vector<int64_t> all() const { return std::vector<int64_t>(begin(), end()); }

	size_t size() const { return size_; }
	bool empty() const { return size_ == 0; }
	// whether any is not nought; how many are
	bool any() const { return store_.size() > values_; }
	size_t held() const { return store_.size() - values_; }

	int64_t operator[](size_t s) const {
		const uint64_t word = store_[s / BITS], bit = uint64_t{ 1 } << (s % BITS);
		return (word & bit) == 0 ? 0 : static_cast<int64_t>(store_[place(s, word, bit)]);
	}
	Ref operator[](size_t s) { return Ref(this, s); }

	// the first held, and the next held after one: size() where there is none
	size_t first() const { return from(0); }
	size_t after(size_t s) const { return from(s + 1); }
	// the first held at `s` or after it
	size_t from(size_t s) const {
		if (s >= size_) {
			return size_;
		}
		size_t w = s / BITS;
		uint64_t word = store_[w] & (~uint64_t{ 0 } << (s % BITS));
		while (word == 0) {
			if (++w >= words_) {
				return size_;
			}
			word = store_[w];
		}
		return w * BITS + static_cast<size_t>(std::countr_zero(word));
	}
	// the species held, 64 to a word, the first the lowest bit
	size_t words() const { return words_; }
	uint64_t word(size_t w) const { return store_[w]; }

	// what is held, in the species' order: `does(species, number)`. The quickest walk; nothing may change these as it goes
	template <typename Does>
	void each(Does does) const {
		const uint64_t *value = store_.data() + values_;
		for (size_t w = 0; w < words_; ++w) {
			for (uint64_t word = store_[w]; word != 0; word &= word - 1) {
				does(w * BITS + static_cast<size_t>(std::countr_zero(word)), static_cast<int64_t>(*value++));
			}
		}
	}

	void set(size_t s, int64_t v) {
		const size_t w = s / BITS;
		const uint64_t word = store_[w], bit = uint64_t{ 1 } << (s % BITS);
		const size_t at = place(s, word, bit);
		if ((word & bit) != 0) {
			if (v != 0) {
				store_[at] = static_cast<uint64_t>(v);
				return;
			}
			store_.erase(store_.begin() + static_cast<std::ptrdiff_t>(at));
			store_[w] = word & ~bit;
			shift(w + 1, -1);
		} else if (v != 0) {
			store_.insert(store_.begin() + static_cast<std::ptrdiff_t>(at), static_cast<uint64_t>(v));
			store_[w] = word | bit;
			shift(w + 1, 1);
		}
	}
	void assign(size_t size, int64_t each = 0) {
		size_ = size;
		words_ = (size + BITS - 1) / BITS;
		values_ = words_ + (words_ + RANKS - 1) / RANKS;
		store_.assign(values_, 0);
		if (each != 0) {
			for (size_t s = 0; s < size; ++s) {
				set(s, each);
			}
		}
	}
	void clear() { assign(0); }
	void resize(size_t size, int64_t each = 0) {
		if (size == size_) {
			return;
		}
		const SparseCounts was = *this;
		assign(size);
		was.each([&](size_t s, int64_t v) {
			if (s < size) {
				set(s, v);
			}
		});
		for (size_t s = was.size_; each != 0 && s < size; ++s) {
			set(s, each);
		}
	}
	void push_back(int64_t v) {
		resize(size_ + 1);
		set(size_ - 1, v);
	}

	Iterator begin() const { return Iterator(this, 0); }
	Iterator end() const { return Iterator(this, size_); }
	bool operator==(const SparseCounts &) const = default; // (one state, one store: the same numbers are the same words)

private:
	static constexpr size_t RANKS = 4; // ranks to a word, 16 bits each: a table has under 65,536 species held at once

	// where a species' number stands in the store, or would
	size_t place(size_t s, uint64_t word, uint64_t bit) const {
		const size_t w = s / BITS;
		const uint64_t rank = (store_[words_ + w / RANKS] >> (16 * (w % RANKS))) & 0xffff;
		return values_ + static_cast<size_t>(rank) + static_cast<size_t>(std::popcount(word & (bit - 1)));
	}
	// the ranks from word `w` on, one more or one fewer held before each
	void shift(size_t w, int by) {
		for (; w < words_; ++w) {
			const uint64_t one = uint64_t{ 1 } << (16 * (w % RANKS));
			store_[words_ + w / RANKS] += by > 0 ? one : ~one + 1;
		}
	}

	size_t size_ = 0, words_ = 0, values_ = 0; // the species; the words of their bits; where the numbers begin
	// one run of memory: a bit a species (held or not), each such word's rank (how many are held in the words before it),
	// then the numbers of those held, in the species' order
	std::vector<uint64_t> store_;
};

// the first that either holds, at `s` or after it (two cells read together: what neither holds is nought in both)
// the larger's size() where there is none, and where one is of fewer species (none: a cell that is not there) the other's
inline size_t either_from(const SparseCounts &a, const SparseCounts &b, size_t s) {
	const size_t none = a.size() > b.size() ? a.size() : b.size(), x = a.from(s), y = b.from(s);
	const size_t in_a = x < a.size() ? x : none, in_b = y < b.size() ? y : none;
	return in_a < in_b ? in_a : in_b;
}
// The same walk over amounts of any kind: the first not nought at `s` or after it. A solve's amounts are real and one a
// species (a vector, a span): those are looked through
inline size_t held_from(const SparseCounts &n, size_t s) { return n.from(s); }
template <typename Amounts>
size_t held_from(const Amounts &n, size_t s) {
	while (s < n.size() && n[s] == 0) {
		++s;
	}
	return s;
}

} // namespace chem
