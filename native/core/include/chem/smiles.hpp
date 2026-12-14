#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "chem/formula.hpp"

// A species' structure as data/species.json spells it (GAME_SPEC §4.1, Stage 470): a subset of SMILES
// (OpenSMILES), read at build time only. The kernel holds no structure.
//
//   smiles   := chain ('.' chain)*                 a '.' joins nothing: a salt's ions, a hydrate's waters
//   chain    := atom (bond? (atom | ring | '(' bond? chain ')'))*
//   atom     := B | C | N | O | P | S | F | Cl | Br | I        its hydrogens by its valence
//             | b | c | n | o | p | s                          aromatic
//             | '[' isotope? symbol chirality? ('H' count?)? charge? (':' class)? ']'
//   bond     := '-' | '=' | '#' | '$' | ':' | '/' | '\'
//   ring     := bond? (digit | '%' digit digit)
//
// What it gives: each atom with its hydrogens and charge, the bonds, the atoms' counts (held to the species' formula
// by chem_datagen) and whether two structures are one constitution (`same_constitution`). Stereo marks ('@', '/',
// '\') are read and kept but tell nothing apart: two species of one constitution are told apart by a `form`.
namespace chemdata {

struct SmilesAtom {
	std::string symbol; // the element's, "C", "Cl": an aromatic atom's too
	int isotope = 0; // 0: the natural mix
	int charge = 0;
	int hydrogens = 0; // those it carries, written or implied
	bool aromatic = false;
	int chirality = 0; // 0 none, 1 '@', 2 '@@': as written, against its neighbours' order
};

struct SmilesBond {
	int a = 0, b = 0;
	int order = 1; // 1, 2, 3, 4; 0: aromatic
	char direction = 0; // '/' or '\': a single bond's side of a double bond
};

struct Molecule {
	std::vector<SmilesAtom> atoms;
	std::vector<SmilesBond> bonds;
};

namespace detail {

// an atom's usual valences where it is written without brackets (OpenSMILES' organic subset)
inline const int *usual_valences(std::string_view symbol) {
	static const int B[] = { 3, 0 }, C[] = { 4, 0 }, N[] = { 3, 5, 0 }, O[] = { 2, 0 }, P[] = { 3, 5, 0 }, S[] = { 2, 4, 6, 0 }, X[] = { 1, 0 };
	if (symbol == "B") {
		return B;
	}
	if (symbol == "C") {
		return C;
	}
	if (symbol == "N") {
		return N;
	}
	if (symbol == "O") {
		return O;
	}
	if (symbol == "P") {
		return P;
	}
	if (symbol == "S") {
		return S;
	}
	if (symbol == "F" || symbol == "Cl" || symbol == "Br" || symbol == "I") {
		return X;
	}
	return nullptr;
}

struct RingOpen {
	int atom = -1;
	int order = -1; // -1: none written at this end
	char direction = 0;
};

} // namespace detail

// The structure a SMILES names. false, with the reason in `why`, when it does not parse.
inline bool parse_smiles(std::string_view text, Molecule &out, std::string &why) {
	out = Molecule{};
	if (text.empty()) {
		why = "an empty smiles";
		return false;
	}
	std::vector<bool> bracket; // by atom: written in brackets, its hydrogens as written
	std::vector<int> branch; // the atoms branches opened from
	std::vector<detail::RingOpen> rings(100);
	int previous = -1;
	int pending_order = -1; // a bond written and not yet used
	char pending_direction = 0;
	const auto upper = [](char c) { return c >= 'A' && c <= 'Z'; };
	const auto lower = [](char c) { return c >= 'a' && c <= 'z'; };
	const auto digit = [](char c) { return c >= '0' && c <= '9'; };
	const auto join = [&](int a, int b, int order, char direction) {
		if (order < 0) {
			order = out.atoms[static_cast<size_t>(a)].aromatic && out.atoms[static_cast<size_t>(b)].aromatic ? 0 : 1;
		}
		out.bonds.push_back(SmilesBond{ a, b, order, direction });
	};
	const auto add_atom = [&](SmilesAtom atom, bool in_brackets) {
		const int index = static_cast<int>(out.atoms.size());
		out.atoms.push_back(std::move(atom));
		bracket.push_back(in_brackets);
		if (previous >= 0) {
			join(previous, index, pending_order, pending_direction);
		}
		previous = index;
		pending_order = -1;
		pending_direction = 0;
	};
	size_t i = 0;
	while (i < text.size()) {
		const char ch = text[i];
		if (ch == '[') {
			const size_t close = text.find(']', i);
			if (close == std::string_view::npos) {
				why = "a '[' without its ']'";
				return false;
			}
			std::string_view in = text.substr(i + 1, close - i - 1);
			SmilesAtom atom;
			size_t k = 0;
			while (k < in.size() && digit(in[k])) {
				atom.isotope = atom.isotope * 10 + (in[k] - '0');
				if (++k > 3) {
					why = "an isotope of more than three digits";
					return false;
				}
			}
			if (k < in.size() && upper(in[k])) {
				atom.symbol = std::string(1, in[k++]);
				while (k < in.size() && lower(in[k])) {
					atom.symbol += in[k++];
				}
			} else if (k < in.size() && lower(in[k])) {
				// an aromatic atom: one letter, or "se", "as"
				atom.aromatic = true;
				const std::string_view two = in.substr(k, 2);
				const size_t length = (two == "se" || two == "as") ? 2 : 1;
				atom.symbol = std::string(1, static_cast<char>(in[k] - 'a' + 'A')) + (length == 2 ? std::string(1, in[k + 1]) : std::string());
				k += length;
			} else {
				why = "a bracket atom without its element";
				return false;
			}
			while (k < in.size() && in[k] == '@') {
				if (++atom.chirality > 2) {
					why = "a chirality is '@' or '@@'";
					return false;
				}
				++k;
			}
			if (k < in.size() && in[k] == 'H') {
				++k;
				atom.hydrogens = 1;
				if (k < in.size() && digit(in[k])) {
					atom.hydrogens = in[k++] - '0';
				}
			}
			if (k < in.size() && (in[k] == '+' || in[k] == '-')) {
				const char sign = in[k];
				int count = 0;
				while (k < in.size() && in[k] == sign) {
					++count;
					++k;
				}
				if (k < in.size() && digit(in[k])) {
					if (count != 1) {
						why = "a charge is signs or a sign and a number";
						return false;
					}
					count = 0;
					while (k < in.size() && digit(in[k])) {
						count = count * 10 + (in[k++] - '0');
						if (count > 15) {
							why = "a charge beyond 15";
							return false;
						}
					}
				}
				atom.charge = sign == '+' ? count : -count;
			}
			if (k < in.size() && in[k] == ':') { // an atom's class: read, and nothing of the structure
				++k;
				if (k >= in.size() || !digit(in[k])) {
					why = "an atom's class is a number";
					return false;
				}
				while (k < in.size() && digit(in[k])) {
					++k;
				}
			}
			if (k != in.size()) {
				why = std::string("unexpected '") + in[k] + "' in a bracket atom";
				return false;
			}
			add_atom(std::move(atom), true);
			i = close + 1;
		} else if (upper(ch)) {
			SmilesAtom atom;
			atom.symbol = std::string(1, ch);
			if ((ch == 'C' && i + 1 < text.size() && text[i + 1] == 'l') || (ch == 'B' && i + 1 < text.size() && text[i + 1] == 'r')) {
				atom.symbol += text[++i];
			}
			if (detail::usual_valences(atom.symbol) == nullptr) {
				why = "element " + atom.symbol + " is written in brackets";
				return false;
			}
			add_atom(std::move(atom), false);
			++i;
		} else if (ch == 'b' || ch == 'c' || ch == 'n' || ch == 'o' || ch == 'p' || ch == 's') {
			SmilesAtom atom;
			atom.symbol = std::string(1, static_cast<char>(ch - 'a' + 'A'));
			atom.aromatic = true;
			add_atom(std::move(atom), false);
			++i;
		} else if (ch == '-' || ch == '=' || ch == '#' || ch == '$' || ch == ':' || ch == '/' || ch == '\\') {
			if (pending_order >= 0 || previous < 0) {
				why = std::string("a bond '") + ch + "' joins two atoms";
				return false;
			}
			pending_order = ch == '=' ? 2 : ch == '#' ? 3 : ch == '$' ? 4 : ch == ':' ? 0 : 1;
			pending_direction = (ch == '/' || ch == '\\') ? ch : 0;
			++i;
		} else if (digit(ch) || ch == '%') {
			int number = 0;
			if (ch == '%') {
				if (i + 2 >= text.size() || !digit(text[i + 1]) || !digit(text[i + 2])) {
					why = "a '%' is followed by two digits";
					return false;
				}
				number = (text[i + 1] - '0') * 10 + (text[i + 2] - '0');
				i += 3;
			} else {
				number = ch - '0';
				++i;
			}
			if (previous < 0) {
				why = "a ring's number follows an atom";
				return false;
			}
			detail::RingOpen &ring = rings[static_cast<size_t>(number)];
			if (ring.atom < 0) {
				ring = detail::RingOpen{ previous, pending_order, pending_direction };
			} else {
				if (ring.atom == previous) {
					why = "a ring closes on its own atom";
					return false;
				}
				if (ring.order >= 0 && pending_order >= 0 && ring.order != pending_order) {
					why = "a ring's two ends name different bonds";
					return false;
				}
				for (const SmilesBond &b : out.bonds) {
					if ((b.a == ring.atom && b.b == previous) || (b.b == ring.atom && b.a == previous)) {
						why = "a ring closes on a bond there is already";
						return false;
					}
				}
				join(ring.atom, previous, ring.order >= 0 ? ring.order : pending_order, ring.direction != 0 ? ring.direction : pending_direction);
				ring = detail::RingOpen{};
			}
			pending_order = -1;
			pending_direction = 0;
		} else if (ch == '(') {
			if (previous < 0 || pending_order >= 0) {
				why = "a branch follows an atom";
				return false;
			}
			branch.push_back(previous);
			++i;
		} else if (ch == ')') {
			if (branch.empty() || pending_order >= 0) {
				why = "a ')' without its '('";
				return false;
			}
			previous = branch.back();
			branch.pop_back();
			++i;
		} else if (ch == '.') {
			if (previous < 0 || pending_order >= 0) {
				why = "a '.' follows an atom";
				return false;
			}
			previous = -1;
			++i;
		} else {
			why = std::string("unexpected '") + ch + "'";
			return false;
		}
	}
	if (pending_order >= 0) {
		why = "a bond without its second atom";
		return false;
	}
	if (!branch.empty()) {
		why = "a '(' without its ')'";
		return false;
	}
	for (const detail::RingOpen &ring : rings) {
		if (ring.atom >= 0) {
			why = "a ring is opened and never closed";
			return false;
		}
	}
	if (out.atoms.empty() || previous < 0) {
		why = "a smiles ends with an atom";
		return false;
	}
	// the hydrogens of an atom written without brackets: what its usual valence leaves (an aromatic atom gives one
	// of its bonds to its ring)
	std::vector<int> bonded(out.atoms.size(), 0);
	for (const SmilesBond &b : out.bonds) {
		const int order = b.order == 0 ? 1 : b.order;
		bonded[static_cast<size_t>(b.a)] += order;
		bonded[static_cast<size_t>(b.b)] += order;
	}
	for (size_t a = 0; a < out.atoms.size(); ++a) {
		if (bracket[a]) {
			continue;
		}
		SmilesAtom &atom = out.atoms[a];
		const int *valences = detail::usual_valences(atom.symbol);
		if (atom.aromatic) {
			atom.hydrogens = std::max(0, valences[0] - bonded[a] - 1);
			continue;
		}
		for (; *valences != 0; ++valences) {
			if (*valences >= bonded[a]) {
				atom.hydrogens = *valences - bonded[a];
				break;
			}
		}
		if (*valences == 0) {
			why = "an atom of " + atom.symbol + " has more bonds than its valence: write it in brackets";
			return false;
		}
	}
	return true;
}

// The atoms a structure holds, its hydrogens among them, and its charge.
inline AtomCounts atom_counts(const Molecule &m, int *charge = nullptr) {
	AtomCounts counts;
	int total = 0;
	for (const SmilesAtom &a : m.atoms) {
		counts[a.symbol] += 1;
		if (a.hydrogens > 0) {
			counts["H"] += a.hydrogens;
		}
		total += a.charge;
	}
	if (charge != nullptr) {
		*charge = total;
	}
	return counts;
}

// Whether two structures are one constitution: the same atoms (element, isotope, charge, hydrogens) joined the same
// way. Bond orders are left out, so a ring written aromatic and written with its double bonds are one, as are two
// resonance forms; so are two stereoisomers, which a `form` tells apart.
inline bool same_constitution(const Molecule &x, const Molecule &y) {
	const size_t n = x.atoms.size();
	if (n != y.atoms.size() || x.bonds.size() != y.bonds.size()) {
		return false;
	}
	struct Graph {
		std::vector<std::vector<int>> next;
		std::vector<uint64_t> label;
	};
	const auto mix = [](uint64_t h, uint64_t v) {
		h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
		return h * 0xff51afd7ed558ccdULL;
	};
	const auto graph_of = [&](const Molecule &m) {
		Graph g;
		g.next.resize(n);
		for (const SmilesBond &b : m.bonds) {
			g.next[static_cast<size_t>(b.a)].push_back(b.b);
			g.next[static_cast<size_t>(b.b)].push_back(b.a);
		}
		for (const SmilesAtom &a : m.atoms) {
			uint64_t h = 1469598103934665603ULL;
			for (const char c : a.symbol) {
				h = mix(h, static_cast<uint64_t>(static_cast<unsigned char>(c)));
			}
			h = mix(h, static_cast<uint64_t>(a.isotope));
			h = mix(h, static_cast<uint64_t>(a.charge + 64));
			h = mix(h, static_cast<uint64_t>(a.hydrogens));
			g.label.push_back(h);
		}
		// each atom's label taken with its neighbours', over and over: atoms that sit differently come apart
		for (size_t round = 0; round < n; ++round) {
			std::vector<uint64_t> refined(n);
			for (size_t a = 0; a < n; ++a) {
				std::vector<uint64_t> around;
				for (const int b : g.next[a]) {
					around.push_back(g.label[static_cast<size_t>(b)]);
				}
				std::sort(around.begin(), around.end());
				uint64_t h = mix(g.label[a], around.size());
				for (const uint64_t v : around) {
					h = mix(h, v);
				}
				refined[a] = h;
			}
			g.label = std::move(refined);
		}
		return g;
	};
	const Graph gx = graph_of(x), gy = graph_of(y);
	{
		std::vector<uint64_t> lx = gx.label, ly = gy.label;
		std::sort(lx.begin(), lx.end());
		std::sort(ly.begin(), ly.end());
		if (lx != ly) {
			return false;
		}
	}
	// atom by atom, each of x given an atom of y with its label, every bond kept
	std::vector<int> to(n, -1);
	std::vector<bool> taken(n, false);
	const auto bonded = [](const Graph &g, int a, int b) {
		const std::vector<int> &row = g.next[static_cast<size_t>(a)];
		return std::find(row.begin(), row.end(), b) != row.end();
	};
	const auto place = [&](const auto &self, size_t a) -> bool {
		if (a == n) {
			return true;
		}
		for (size_t b = 0; b < n; ++b) {
			if (taken[b] || gx.label[a] != gy.label[b] || gx.next[a].size() != gy.next[b].size()) {
				continue;
			}
			bool fits = true;
			for (size_t earlier = 0; earlier < a && fits; ++earlier) {
				fits = bonded(gx, static_cast<int>(a), static_cast<int>(earlier)) == bonded(gy, static_cast<int>(b), to[earlier]);
			}
			if (!fits) {
				continue;
			}
			to[a] = static_cast<int>(b);
			taken[b] = true;
			if (self(self, a + 1)) {
				return true;
			}
			taken[b] = false;
			to[a] = -1;
		}
		return false;
	};
	return place(place, 0);
}

} // namespace chemdata
