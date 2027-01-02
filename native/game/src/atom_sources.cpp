// Which atom came from which molecule (Stage 1845, GAME_SPEC §13.24; docs/TDD_1845_ATOM_SOURCES.md).
#include "lab/atom_sources.hpp"

#include "chem/species.hpp"
#include "lab/reaction_log.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <utility>

namespace lab::atoms {

namespace {

constexpr double NONE = 1.0e-9; // atoms under this are rounding
constexpr double BALANCED = 1.0e-6; // an element's two sides apart by no more, of the larger

// groups that pass whole from one salt to another, the larger first
constexpr std::array<std::string_view, 11> GROUPS{ "CH3COO", "SO4", "PO4", "NO3", "CO3", "SO3", "SCN", "NH4", "NH3", "H2O", "OH" };

bool digit(char c) {
	return c >= '0' && c <= '9';
}
bool upper(char c) {
	return c >= 'A' && c <= 'Z';
}
bool lower(char c) {
	return c >= 'a' && c <= 'z';
}

// a letter as it is worked on: its atoms to a molecule, the group it is in, and what of it is not placed yet
struct Atom {
	int term = 0;
	size_t at = 0, size = 0;
	std::string element;
	double each = 0.0; // to a molecule
	int group = -1, group_no = 0; // GROUPS' and which one of its formula
	double group_each = 0.0; // the group's count to a molecule
	double left = 0.0; // atoms of the equation not placed
};

struct Work {
	std::vector<std::string> formulas;
	std::vector<double> coefficients;
	std::vector<Atom> atoms;
};

double count_at(std::string_view s, size_t &i) {
	double n = 0.0;
	const size_t from = i;
	for (; i < s.size() && digit(s[i]); ++i) {
		n = n * 10.0 + (s[i] - '0');
	}
	return i == from ? 1.0 : n;
}

// the letters of `s` from `i` to a ')' or its end, each `times`; false where it is no formula
bool letters_in(std::string_view s, size_t &i, size_t base, double times, int group, int group_no, double group_each, int &groups, std::vector<Atom> &out) {
	while (i < s.size() && s[i] != ')' && s[i] != ']') {
		if (s[i] == '(' || s[i] == '[') {
			// its count stands after it: read past it first
			int depth = 1;
			size_t end = i + 1;
			for (; end < s.size() && depth > 0; ++end) {
				depth += s[end] == '(' || s[end] == '[' ? 1 : s[end] == ')' || s[end] == ']' ? -1 : 0;
			}
			if (depth != 0) {
				return false;
			}
			size_t after = end;
			const double n = count_at(s, after);
			size_t in = i + 1;
			if (!letters_in(s, in, base, times * n, group, group_no, group_each, groups, out) || in + 1 != end) {
				return false;
			}
			i = after;
			continue;
		}
		if (group < 0) {
			int found = -1;
			for (size_t g = 0; g < GROUPS.size() && found < 0; ++g) {
				const size_t end = i + GROUPS[g].size();
				if (s.substr(i).starts_with(GROUPS[g]) && (end >= s.size() || (!digit(s[end]) && !lower(s[end])))) {
					found = static_cast<int>(g);
				}
			}
			if (found >= 0) {
				const size_t n = GROUPS[static_cast<size_t>(found)].size();
				size_t in = 0;
				const int no = groups++;
				if (!letters_in(s.substr(i, n), in, base + i, times, found, no, times, groups, out)) {
					return false;
				}
				i += n;
				continue;
			}
		}
		if (!upper(s[i])) {
			return false;
		}
		Atom a;
		a.at = base + i;
		a.size = 1;
		for (++i; i < s.size() && lower(s[i]); ++i) {
			++a.size;
		}
		a.element = std::string(s.substr(a.at - base, a.size));
		a.each = times * count_at(s, i);
		a.group = group;
		a.group_no = group_no;
		a.group_each = group_each;
		out.push_back(std::move(a));
	}
	return true;
}

// a table formula's letters: a hydrate's parts each with its count before it, the charge at the end left out
bool read_formula(std::string_view formula, std::vector<Atom> &out) {
	std::string_view body = formula;
	size_t end = body.size();
	while (end > 0 && digit(body[end - 1])) {
		--end;
	}
	if (end > 1 && (body[end - 1] == '+' || body[end - 1] == '-')) {
		body = body.substr(0, end - 1);
	}
	int groups = 0;
	for (size_t from = 0; from <= body.size();) {
		const size_t to = std::min(body.find('.', from), body.size());
		const std::string_view part = body.substr(from, to - from);
		size_t i = 0;
		const double times = count_at(part, i);
		if (i >= part.size() || !letters_in(part, i, from, times, -1, 0, 0.0, groups, out) || i != part.size()) {
			return false;
		}
		from = to + 1;
	}
	return !out.empty();
}

bool read_side(std::string_view side, const chem::SpeciesTable &table, Work &out) {
	for (size_t from = 0; from <= side.size();) {
		const size_t to = std::min(side.find(" + ", from), side.size());
		std::string_view term = side.substr(from, to - from);
		from = to == side.size() ? side.size() + 1 : to + 3;
		for (const std::string_view p : { "(s)", "(l)", "(g)", "(aq)" }) {
			if (term.ends_with(p)) {
				term.remove_suffix(p.size());
				break;
			}
		}
		double n = 1.0;
		if (const size_t space = term.find(' '); space != std::string_view::npos && space > 0 &&
				std::all_of(term.begin(), term.begin() + static_cast<std::ptrdiff_t>(space), [](char c) { return digit(c) || c == '.'; })) {
			n = std::strtod(std::string(term.substr(0, space)).c_str(), nullptr);
			term.remove_prefix(space + 1);
		}
		const chem::SpeciesId id = table.find(term);
		const std::string formula = id.index >= 0 ? std::string(table.species(id).formula) : table_formula(term, table);
		const int place = static_cast<int>(out.formulas.size());
		const size_t first = out.atoms.size();
		if (!(n > 0.0) || !read_formula(formula, out.atoms)) {
			return false;
		}
		for (size_t k = first; k < out.atoms.size(); ++k) {
			out.atoms[k].term = place;
			out.atoms[k].left = n * out.atoms[k].each;
		}
		out.formulas.push_back(formula);
		out.coefficients.push_back(n);
	}
	return !out.formulas.empty();
}

// the two sides and what has been placed: atoms[i][j] from the left's letter i to the right's letter j
struct Placing {
	Work left, right;
	std::map<std::pair<size_t, size_t>, double> moved;

	void move(size_t i, size_t j, double n) {
		if (n > NONE) {
			moved[{ i, j }] += n;
			left.atoms[i].left -= n;
			right.atoms[j].left -= n;
		}
	}

	// groups that stay whole: each of a kind shared among the terms that have it, in proportion
	void groups() {
		using Key = std::pair<int, int>; // term, which of its groups
		for (int g = 0; g < static_cast<int>(GROUPS.size()); ++g) {
			std::map<Key, std::vector<size_t>> of[2];
			double all[2] = { 0.0, 0.0 };
			const auto number = [&](const Work &w, const std::vector<size_t> &letters) {
				const Atom &a = w.atoms[letters.front()];
				return w.coefficients[static_cast<size_t>(a.term)] * a.group_each;
			};
			for (int s = 0; s < 2; ++s) {
				const Work &w = s == 0 ? left : right;
				for (size_t k = 0; k < w.atoms.size(); ++k) {
					if (w.atoms[k].group == g) {
						of[s][{ w.atoms[k].term, w.atoms[k].group_no }].push_back(k);
					}
				}
				for (const auto &[key, letters] : of[s]) {
					all[s] += number(w, letters);
				}
			}
			const double most = std::max(all[0], all[1]);
			if (all[0] <= 0.0 || all[1] <= 0.0) {
				continue;
			}
			for (const auto &[from, a] : of[0]) {
				for (const auto &[to, b] : of[1]) {
					const double n = number(left, a) * number(right, b) / most;
					for (size_t k = 0; k < a.size(); ++k) { // (one group, its letters in one order)
						move(a[k], b[k], n * left.atoms[a[k]].each / left.atoms[a[k]].group_each);
					}
				}
			}
		}
	}

	// a molecule keeps its own atoms: the pair that shares the most, then the next, each molecule in one pair; only through an
	// element other than hydrogen and oxygen (those pass between molecules)
	void molecules() {
		const auto per_molecule = [](const Work &w) {
			std::vector<std::map<std::string, double>> out(w.formulas.size());
			for (const Atom &a : w.atoms) {
				if (a.left > NONE) {
					out[static_cast<size_t>(a.term)][a.element] += a.left / w.coefficients[static_cast<size_t>(a.term)];
				}
			}
			return out;
		};
		const auto l = per_molecule(left), r = per_molecule(right);
		std::vector<double> n_left = left.coefficients, n_right = right.coefficients;
		struct Pair {
			double shared = 0.0;
			size_t i = 0, j = 0;
		};
		// what a pair has passed as groups counts too: a phosphate whose PO4 is placed keeps its hydrogen
		std::map<std::pair<size_t, size_t>, std::pair<double, bool>> passed;
		for (const auto &[letters, n] : moved) {
			const Atom &x = left.atoms[letters.first], &y = right.atoms[letters.second];
			const size_t i = static_cast<size_t>(x.term), j = static_cast<size_t>(y.term);
			auto &[atoms, body] = passed[{ i, j }];
			atoms += n / std::min(left.coefficients[i], right.coefficients[j]);
			body = body || (x.element != "H" && x.element != "O");
		}
		std::vector<Pair> pairs;
		for (size_t i = 0; i < l.size(); ++i) {
			for (size_t j = 0; j < r.size(); ++j) {
				Pair p{ 0.0, i, j };
				bool keeps = false;
				if (const auto at = passed.find({ i, j }); at != passed.end()) {
					p.shared = at->second.first;
					keeps = at->second.second;
				}
				for (const auto &[element, n] : l[i]) {
					if (const auto at = r[j].find(element); at != r[j].end()) {
						p.shared += std::min(n, at->second);
						keeps = keeps || (element != "H" && element != "O");
					}
				}
				if (keeps) {
					pairs.push_back(p);
				}
			}
		}
		std::stable_sort(pairs.begin(), pairs.end(), [](const Pair &a, const Pair &b) { return a.shared > b.shared + NONE; });
		for (const Pair &p : pairs) {
			const double n = std::min(n_left[p.i], n_right[p.j]);
			if (n <= NONE) {
				continue;
			}
			n_left[p.i] -= n;
			n_right[p.j] -= n;
			for (const auto &[element, each] : l[p.i]) {
				const auto at = r[p.j].find(element);
				double want = at == r[p.j].end() ? 0.0 : n * std::min(each, at->second);
				// letters outside a group first (a dye's own hydrogens, not its hydroxide's)
				for (const bool loose : { true, false }) {
					for (size_t a = 0; a < left.atoms.size(); ++a) {
						for (size_t b = 0; b < right.atoms.size(); ++b) {
							const Atom &x = left.atoms[a], &y = right.atoms[b];
							if (static_cast<size_t>(x.term) == p.i && static_cast<size_t>(y.term) == p.j && x.element == element && y.element == element &&
									(!loose || (x.group < 0 && y.group < 0))) {
								const double t = std::min({ want, std::max(x.left, 0.0), std::max(y.left, 0.0) });
								move(a, b, t);
								want -= t;
							}
						}
					}
				}
			}
		}
	}

	// what is left, by element: in proportion, each letter that needs it from each that has it
	void rest() {
		std::map<std::string, double> all;
		for (const Atom &a : left.atoms) {
			all[a.element] += std::max(a.left, 0.0);
		}
		const std::vector<Atom> l = left.atoms, r = right.atoms;
		for (size_t i = 0; i < l.size(); ++i) {
			for (size_t j = 0; j < r.size(); ++j) {
				if (l[i].element == r[j].element && l[i].left > NONE && r[j].left > NONE) {
					move(i, j, l[i].left * r[j].left / all[l[i].element]);
				}
			}
		}
	}

	Side side(bool of_right) const {
		const Work &w = of_right ? right : left, &o = of_right ? left : right;
		Side out{ w.formulas, w.coefficients, {} };
		for (size_t k = 0; k < w.atoms.size(); ++k) {
			const Atom &a = w.atoms[k];
			Letter letter{ a.term, a.at, a.size, a.element, a.each * w.coefficients[static_cast<size_t>(a.term)], {} };
			std::map<int, double> by;
			for (const auto &[pair, n] : moved) {
				if ((of_right ? pair.second : pair.first) == k) {
					by[o.atoms[of_right ? pair.first : pair.second].term] += n;
				}
			}
			for (const auto &[term, n] : by) {
				letter.shares.push_back(Share{ term, n / letter.atoms });
			}
			out.letters.push_back(std::move(letter));
		}
		return out;
	}
};

} // namespace

Sources sources_of(std::string_view equation, const chem::SpeciesTable &table) {
	Sources out;
	const size_t arrow = equation.find(" -> ");
	if (arrow == std::string_view::npos || equation.find(" -> ", arrow + 4) != std::string_view::npos) {
		return out;
	}
	Placing p;
	if (!read_side(equation.substr(0, arrow), table, p.left) || !read_side(equation.substr(arrow + 4), table, p.right)) {
		return out;
	}
	std::map<std::string, std::pair<double, double>> sums;
	for (const Atom &a : p.left.atoms) {
		sums[a.element].first += a.left;
	}
	for (const Atom &a : p.right.atoms) {
		sums[a.element].second += a.left;
	}
	for (const auto &[element, n] : sums) {
		if (std::fabs(n.first - n.second) > BALANCED * std::max(n.first, n.second)) {
			return out; // (an equation in shares, a small term left out of it: nothing is told that is not so)
		}
	}
	p.groups();
	p.molecules();
	p.rest();
	out.left = p.side(false);
	out.right = p.side(true);
	out.told = p.left.formulas.size() > 1 || p.right.formulas.size() > 1;
	return out;
}

std::string check_AT1(const Sources &s) {
	constexpr double NEAR = 1.0e-5;
	using Key = std::pair<std::string, std::pair<int, int>>; // element, left term, right term
	std::map<Key, double> given, taken;
	for (const bool right : { false, true }) {
		const Side &side = right ? s.right : s.left;
		const size_t others = (right ? s.left : s.right).formulas.size();
		for (const Letter &l : side.letters) {
			const std::string where = l.element + " of " + side.formulas[static_cast<size_t>(l.term)];
			double sum = 0.0;
			for (const Share &h : l.shares) {
				if (!(h.share > 0.0) || h.share > 1.0 + NEAR || h.term < 0 || static_cast<size_t>(h.term) >= others) {
					return "AT1: " + where + " has a share of " + std::to_string(h.share) + " in term " + std::to_string(h.term);
				}
				sum += h.share;
				(right ? taken : given)[{ l.element, right ? std::pair{ h.term, l.term } : std::pair{ l.term, h.term } }] += h.share * l.atoms;
			}
			if (std::fabs(sum - 1.0) > NEAR) {
				return "AT1: the shares of " + where + " sum to " + std::to_string(sum);
			}
		}
	}
	std::set<Key> keys;
	for (const auto *m : { &given, &taken }) {
		for (const auto &[key, n] : *m) {
			keys.insert(key);
		}
	}
	for (const Key &key : keys) {
		const double a = given.count(key) > 0 ? given[key] : 0.0, b = taken.count(key) > 0 ? taken[key] : 0.0;
		if (std::fabs(a - b) > NEAR * std::max({ a, b, 1.0 })) {
			return "AT1: " + s.left.formulas[static_cast<size_t>(key.second.first)] + " gives " + s.right.formulas[static_cast<size_t>(key.second.second)] + " " +
				std::to_string(a) + " " + key.first + ", which takes " + std::to_string(b);
		}
	}
	return {};
}

} // namespace lab::atoms
