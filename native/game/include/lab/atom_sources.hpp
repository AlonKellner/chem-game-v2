#pragma once
// Which atom came from which molecule (Stage 1845, GAME_SPEC §13.24 "Atoms and where they came from"): an equation's letters, each
// with the terms of the other side its atoms came from or go to. Found by rule, no table by hand: groups that stay whole
// first (NO3, SO4, CH3COO ...), then each molecule keeps its own atoms, then what is left by element. AT1 (§18): every atom
// told once, on both sides.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
}

namespace lab::atoms {

// a letter's part from (or to) one term of the other side
struct Share {
	int term = 0; // its place on the other side
	double share = 0.0; // of the letter's atoms, over 0, at most 1
	bool operator==(const Share &) const = default;
};

// an element's symbol where it stands in a term's formula
struct Letter {
	int term = 0; // its place on its side
	size_t at = 0, size = 0; // in the term's formula as the table spells it (Side::formulas)
	std::string element;
	double atoms = 0.0; // in the equation: its count times the coefficient
	std::vector<Share> shares; // by term, summing to 1
};

struct Side {
	std::vector<std::string> formulas; // as the table spells them, the charge with them
	std::vector<double> coefficients;
	std::vector<Letter> letters;
};

struct Sources {
	// whether there is anything to tell: both sides read, every element balanced, and more than one term on a side
	bool told = false;
	Side left, right; // the left's letters by where they go, the right's by where they came from
};

// `equation` as a sign writes it ("CaCO3(s) + 2 HCl(aq) -> ...") or as data/reactions.json does (a species' id for a term)
Sources sources_of(std::string_view equation, const chem::SpeciesTable &table);

// AT1 (§18): each letter's shares are over 0 and sum to 1, and for every element the atoms each term gives a term of the
// other side are those it is said to take from it; "" where it holds, else what fails (starting "AT1")
std::string check_AT1(const Sources &s);

} // namespace lab::atoms
