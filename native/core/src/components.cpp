// The components of a set of reactions (chem/components.hpp; GAME_SPEC §8, Components): whole-number elimination.
#include "chem/components.hpp"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <numeric>

namespace chem {

namespace {

using Row = std::vector<int64_t>;

// a * b and a - b in int64, false where they pass it
bool times(int64_t a, int64_t b, int64_t &out) {
	if (a == 0 || b == 0) {
		out = 0;
		return true;
	}
	const int64_t most = std::numeric_limits<int64_t>::max();
	if (a == std::numeric_limits<int64_t>::min() || b == std::numeric_limits<int64_t>::min()) {
		return false;
	}
	const int64_t x = a < 0 ? -a : a, y = b < 0 ? -b : b;
	if (x > most / y) {
		return false;
	}
	out = a * b;
	return true;
}
bool minus(int64_t a, int64_t b, int64_t &out) {
	if ((b > 0 && a < std::numeric_limits<int64_t>::min() + b) || (b < 0 && a > std::numeric_limits<int64_t>::max() + b)) {
		return false;
	}
	out = a - b;
	return true;
}

// a row over its entries' common factor, its first nonzero entry positive
void lowest(Row &r) {
	int64_t g = 0;
	for (const int64_t x : r) {
		g = std::gcd(g, x);
	}
	if (g == 0) {
		return;
	}
	const auto first = std::find_if(r.begin(), r.end(), [](int64_t x) { return x != 0; });
	if (*first < 0) {
		g = -g;
	}
	for (int64_t &x : r) {
		x /= g;
	}
}

// r = r * p - q * with (what clears r's entry where `with` has p and r has q), in lowest terms; false on overflow
bool clear(Row &r, const Row &with, size_t column) {
	const int64_t p = with[column], q = r[column];
	if (q == 0) {
		return true;
	}
	const int64_t g = std::gcd(p, q);
	const int64_t a = p / g, b = q / g;
	for (size_t k = 0; k < r.size(); ++k) {
		int64_t x = 0, y = 0;
		if (!times(r[k], a, x) || !times(with[k], b, y) || !minus(x, y, r[k])) {
			return false;
		}
	}
	lowest(r);
	return true;
}

bool zero(const Row &r) {
	return std::all_of(r.begin(), r.end(), [](int64_t x) { return x == 0; });
}

// The invariant factors of a matrix of whole numbers, by row and column operations that keep the lattice its rows
// span: the smallest entry left is brought to the corner, its row and column cleared by division with remainder
// (a remainder becomes the corner, smaller still), until it divides all that is left. false on overflow.
bool invariant_factors(std::vector<Row> m, std::vector<int64_t> &factors) {
	const size_t rows = m.size(), columns = rows > 0 ? m[0].size() : 0;
	for (size_t t = 0; t < std::min(rows, columns); ++t) {
		for (;;) {
			// the smallest entry of what is left, to the corner
			size_t bi = rows, bj = columns;
			for (size_t i = t; i < rows; ++i) {
				for (size_t j = t; j < columns; ++j) {
					if (m[i][j] != 0 && m[i][j] != std::numeric_limits<int64_t>::min() &&
							(bi == rows || std::abs(m[i][j]) < std::abs(m[bi][bj]))) {
						bi = i;
						bj = j;
					}
				}
			}
			if (bi == rows) {
				return true; // nothing left: the rank is t
			}
			std::swap(m[t], m[bi]);
			for (Row &r : m) {
				std::swap(r[t], r[bj]);
			}
			const int64_t corner = m[t][t];
			bool clean = true;
			for (size_t i = t + 1; i < rows; ++i) {
				const int64_t q = m[i][t] / corner;
				if (q != 0) {
					for (size_t k = t; k < columns; ++k) {
						int64_t x = 0;
						if (!times(q, m[t][k], x) || !minus(m[i][k], x, m[i][k])) {
							return false;
						}
					}
				}
				clean = clean && m[i][t] == 0;
			}
			for (size_t j = t + 1; j < columns; ++j) {
				const int64_t q = m[t][j] / corner;
				if (q != 0) {
					for (size_t k = t; k < rows; ++k) {
						int64_t x = 0;
						if (!times(q, m[k][t], x) || !minus(m[k][j], x, m[k][j])) {
							return false;
						}
					}
				}
				clean = clean && m[t][j] == 0;
			}
			if (!clean) {
				continue; // a remainder is left, smaller than the corner: it is the next corner
			}
			// the corner must divide all that is left: one it does not is added to its row, and leaves a remainder
			bool divides = true;
			for (size_t i = t + 1; i < rows && divides; ++i) {
				for (size_t j = t + 1; j < columns && divides; ++j) {
					if (m[i][j] % corner != 0) {
						for (size_t k = t; k < columns; ++k) {
							if (m[i][k] > 0 ? m[t][k] > std::numeric_limits<int64_t>::max() - m[i][k] : m[t][k] < std::numeric_limits<int64_t>::min() - m[i][k]) {
								return false;
							}
							m[t][k] += m[i][k];
						}
						divides = false;
					}
				}
			}
			if (divides) {
				factors.push_back(std::abs(corner));
				break;
			}
		}
	}
	return true;
}

} // namespace

Components components_of(const std::vector<std::vector<int64_t>> &rows, bool factors) {
	Components out;
	const size_t columns = rows.empty() ? 0 : rows[0].size();
	for (const Row &r : rows) {
		if (r.size() != columns) {
			return out;
		}
	}
	out.species.reserve(columns);
	for (size_t c = 0; c < columns; ++c) {
		out.species.push_back(SpeciesId{ static_cast<int32_t>(c) });
	}
	// the independent rows, each cleared of those before it: `kept[k]` leads at `lead[k]`, where no later one has an entry
	std::vector<Row> kept;
	std::vector<size_t> lead;
	for (size_t i = 0; i < rows.size(); ++i) {
		Row r = rows[i];
		lowest(r);
		for (size_t k = 0; k < kept.size(); ++k) {
			if (!clear(r, kept[k], lead[k])) {
				return out;
			}
		}
		if (zero(r)) {
			continue; // a combination of those before it
		}
		const auto at = static_cast<size_t>(std::find_if(r.begin(), r.end(), [](int64_t x) { return x != 0; }) - r.begin());
		// and those before it cleared of it, so each leading column holds one entry
		for (Row &k : kept) {
			if (!clear(k, r, at)) {
				return out;
			}
		}
		kept.push_back(std::move(r));
		lead.push_back(at);
		out.independent.push_back(i);
	}
	out.rank = static_cast<int>(kept.size());
	// what is conserved: for each column that leads no row, the combination with 1 there (cleared of fractions) and,
	// in each leading column, what cancels that row's entry
	std::vector<char> leads(columns, 0);
	for (const size_t at : lead) {
		leads[at] = 1;
	}
	for (size_t f = 0; f < columns; ++f) {
		if (leads[f]) {
			continue;
		}
		int64_t scale = 1; // the least number every leading entry divides its row's entry at f times
		for (size_t k = 0; k < kept.size(); ++k) {
			if (kept[k][f] != 0) {
				const int64_t need = kept[k][lead[k]] / std::gcd(kept[k][lead[k]], kept[k][f]);
				const int64_t part = need / std::gcd(scale, need);
				if (!times(scale, part < 0 ? -part : part, scale)) {
					return out;
				}
			}
		}
		Row c(columns, 0);
		c[f] = scale;
		for (size_t k = 0; k < kept.size(); ++k) {
			if (kept[k][f] != 0) {
				// entry * scale / leading, whole: the leading entry over their common factor divides the scale
				const int64_t g = std::gcd(kept[k][lead[k]], kept[k][f]);
				int64_t x = 0;
				if (!times(kept[k][f] / g, scale / (kept[k][lead[k]] / g), x)) {
					return out;
				}
				c[lead[k]] = -x;
			}
		}
		lowest(c);
		out.conserved.push_back(std::move(c));
	}
	if (!factors) {
		out.ok = true;
		return out;
	}
	if (!invariant_factors(rows, out.factors)) {
		out.factors.clear();
		return out;
	}
	out.whole = std::all_of(out.factors.begin(), out.factors.end(), [](int64_t x) { return x == 1; });
	out.ok = static_cast<int>(out.factors.size()) == out.rank;
	return out;
}

Components components_of(std::span<const Reaction> reactions, bool factors) {
	std::vector<SpeciesId> species;
	for (const Reaction &r : reactions) {
		for (const Term &t : r.terms()) {
			species.push_back(t.species);
		}
	}
	std::sort(species.begin(), species.end(), [](SpeciesId a, SpeciesId b) { return a.index < b.index; });
	species.erase(std::unique(species.begin(), species.end()), species.end());
	std::vector<Row> rows;
	rows.reserve(reactions.size());
	for (const Reaction &r : reactions) {
		Row row(species.size(), 0);
		for (const Term &t : r.terms()) {
			const auto at = std::lower_bound(species.begin(), species.end(), t.species, [](SpeciesId a, SpeciesId b) { return a.index < b.index; });
			row[static_cast<size_t>(at - species.begin())] += t.nu;
		}
		rows.push_back(std::move(row));
	}
	Components out = components_of(rows, factors);
	out.species = std::move(species);
	return out;
}

} // namespace chem
