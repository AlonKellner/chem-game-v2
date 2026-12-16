#include "chemdata/estimate.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

// Joback and Reid's groups read off a molecule's structure (Stage 519; its own file since Stage 532: the phases a set is
// made with read them too, at build).
namespace chemdata {

std::optional<std::map<std::string, int>> joback_groups(const Molecule &m) {
	const size_t n = m.atoms.size();
	std::vector<std::vector<std::pair<int, int>>> next(n); // (bond, atom)
	for (size_t b = 0; b < m.bonds.size(); ++b) {
		next[static_cast<size_t>(m.bonds[b].a)].emplace_back(static_cast<int>(b), m.bonds[b].b);
		next[static_cast<size_t>(m.bonds[b].b)].emplace_back(static_cast<int>(b), m.bonds[b].a);
	}
	// what is reached from an atom, a bond left out
	const auto reached = [&](int from, int without) {
		std::vector<bool> seen(n, false);
		std::vector<int> todo{ from };
		seen[static_cast<size_t>(from)] = true;
		while (!todo.empty()) {
			const int a = todo.back();
			todo.pop_back();
			for (const auto &[b, other] : next[static_cast<size_t>(a)]) {
				if (b != without && !seen[static_cast<size_t>(other)]) {
					seen[static_cast<size_t>(other)] = true;
					todo.push_back(other);
				}
			}
		}
		return seen;
	};
	if (n == 0) {
		return std::nullopt;
	}
	const std::vector<bool> whole = reached(0, -1);
	if (!std::all_of(whole.begin(), whole.end(), [](bool b) { return b; })) {
		return std::nullopt; // a salt's ions, not a molecule
	}
	std::vector<bool> ring(n, false);
	for (size_t b = 0; b < m.bonds.size(); ++b) {
		if (reached(m.bonds[b].a, static_cast<int>(b))[static_cast<size_t>(m.bonds[b].b)]) {
			ring[static_cast<size_t>(m.bonds[b].a)] = ring[static_cast<size_t>(m.bonds[b].b)] = true;
		}
	}
	const auto is = [&](int a, const char *symbol) { return m.atoms[static_cast<size_t>(a)].symbol == symbol; };
	std::map<std::string, int> out;
	std::vector<bool> taken(n, false);
	// a carbon with its double-bonded oxygen first, and what else of it makes one group
	for (size_t i = 0; i < n; ++i) {
		const SmilesAtom &atom = m.atoms[i];
		if (atom.symbol != "C" || atom.aromatic) {
			continue;
		}
		int oxo = -1, single = -1;
		for (const auto &[b, other] : next[i]) {
			const int order = m.bonds[static_cast<size_t>(b)].order;
			if (is(other, "O") && order == 2) {
				if (oxo >= 0) {
					return std::nullopt; // carbon dioxide
				}
				oxo = other;
			} else if (is(other, "O") && order == 1) {
				if (single >= 0) {
					return std::nullopt; // a carbonate
				}
				single = other;
			}
		}
		if (oxo < 0) {
			continue;
		}
		if (ring[i]) {
			return std::nullopt; // a ring's carbonyl has a group of its own, not taken
		}
		taken[i] = taken[static_cast<size_t>(oxo)] = true;
		if (single >= 0) {
			taken[static_cast<size_t>(single)] = true;
			++out[m.atoms[static_cast<size_t>(single)].hydrogens == 1 ? "COOH" : "COO"];
		} else {
			++out[atom.hydrogens > 0 ? "CHO" : "CO"];
		}
	}
	for (size_t i = 0; i < n; ++i) {
		const SmilesAtom &atom = m.atoms[i];
		if (atom.charge != 0) {
			return std::nullopt;
		}
		if (taken[i]) {
			continue;
		}
		int doubles = 0, highest = 1;
		bool on_aromatic = false;
		for (const auto &[b, other] : next[i]) {
			const int order = m.bonds[static_cast<size_t>(b)].order;
			doubles += order == 2 ? 1 : 0;
			highest = std::max(highest, order);
			on_aromatic = on_aromatic || m.atoms[static_cast<size_t>(other)].aromatic;
		}
		if (highest > 2 || doubles > 1) {
			return std::nullopt;
		}
		const bool unsaturated = atom.aromatic || doubles == 1;
		std::string group;
		if (atom.symbol == "C") {
			if (atom.hydrogens > (unsaturated ? 2 : 3) || (ring[i] && atom.hydrogens > (unsaturated ? 1 : 2))) {
				return std::nullopt; // methane
			}
			group = std::string(ring[i] ? "ring " : "") + (unsaturated ? "=" : "") + "C" + (atom.hydrogens > 0 ? "H" : "") + (atom.hydrogens > 1 ? std::to_string(atom.hydrogens) : "");
		} else if (atom.symbol == "O" && !ring[i] && !unsaturated) {
			if (atom.hydrogens > 1) {
				return std::nullopt; // water
			}
			group = atom.hydrogens == 1 ? (on_aromatic ? "phenol OH" : "OH") : "O";
		} else if (atom.symbol == "N" && atom.hydrogens == 2) {
			group = "NH2";
		} else if ((atom.symbol == "F" || atom.symbol == "Cl" || atom.symbol == "Br" || atom.symbol == "I") && next[i].size() == 1 && is(next[i][0].second, "C")) {
			group = atom.symbol;
		} else {
			return std::nullopt;
		}
		++out[group];
	}
	return out;
}

} // namespace chemdata
