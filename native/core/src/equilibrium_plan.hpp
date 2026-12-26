#pragma once

#include "chem/components.hpp"
#include "chem/equilibrium.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// What the equilibrium's two solves share (Stage 1589: equilibrium.cpp's, equilibrium_solve.cpp's)
namespace chem {

namespace detail {

// a x = b by elimination with pivoting, the answer in b; false where a column has no pivot
bool eliminate(std::vector<double> &a, std::vector<double> &b, size_t n);
// the species in the order of their amounts, the most first (equal ones as they come)
void order_of(const std::vector<double> &amount, std::vector<size_t> &order);
// the conserved sums combined so that each is led by one species, taken in `order`, which stands in it alone, with 1
std::vector<std::vector<double>> in_basis(const std::vector<std::vector<int64_t>> &conserved, const std::vector<size_t> &order, std::vector<size_t> *leads = nullptr);

} // namespace detail

// What a solve needs of a holding (which species are over nought): the same for every cell of it.
struct EquilibriumSolver::Plan {
	bool gas = false, liquid = false, solvent = false; // the mixtures such a cell holds
	std::vector<size_t> live; // the reactions that can go in it, of the solver's
	Components comp; // of those (their invariant factors unfound)
	std::string why; // not empty: no solve of such a cell
	std::vector<size_t> at; // each reacting species' place in the table
	std::vector<char> solid, reacts; // each reacting species: a solid; each of the table's: reacting
	std::vector<double> range; // each reacting species' weight in the ionic strength's bound (open())
	std::vector<std::vector<std::pair<size_t, int>>> terms; // each live reaction's: a reacting species and its number
	std::vector<size_t> held; // the species that can be over nought in a solve of it: those there and the reacting, ascending
	// a change's extents (settle()): the independent reactions' `rank` species of their own (`pivots`, reacting species),
	// and what makes extents of the change at those: extent k = sum over j of change[pivots[j]] * extents[j * rank + k]
	std::vector<size_t> pivots;
	std::vector<double> extents;
};

} // namespace chem
