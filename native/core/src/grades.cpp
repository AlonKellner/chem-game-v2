// A solid's sizes as classes of equal spheres (chem/grades.hpp; GAME_SPEC §9, Sizes; Stage 509).
#include "chem/grades.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace chem {
namespace {

constexpr double SPHERES = 4.835975862049409; // (36 pi)^(1/3): N equal spheres of V in all have the area SPHERES N^(1/3) V^(2/3)
constexpr double MOST_GRAINS = 1e18; // (a class's bound: eight of them a count still)

// a class's grains' size, as the cube root of one's quanta
double root_of(const Grade &g) { return cbrt(g.quanta / static_cast<double>(g.count)); }
// its area, in quanta^(2/3)
double area_of(const Grade &g) { return cbrt(static_cast<double>(g.count)) * cbrt(g.quanta * g.quanta); }

Grade joined(const Grade &a, const Grade &b) {
	const double count = static_cast<double>(a.count) + static_cast<double>(b.count);
	return Grade{ a.species, count < MOST_GRAINS ? a.count + b.count : static_cast<int64_t>(MOST_GRAINS), a.quanta + b.quanta };
}

} // namespace

bool graded(const CellState &cell, SpeciesId species) {
	return std::any_of(cell.grades.begin(), cell.grades.end(), [&](const Grade &g) { return g.species == species.index; });
}

Grades grades_of(const CellState &cell, SpeciesId species) {
	Grades out;
	for (const Grade &g : cell.grades) {
		if (g.species == species.index) {
			out.push_back(g);
		}
	}
	const auto s = static_cast<size_t>(species.index);
	if (out.empty() && s < cell.particles.size() && cell.particles[s] > 0 && cell.amount[s] > 0) {
		out.push_back(Grade{ species.index, cell.particles[s], static_cast<double>(cell.amount[s]) });
	}
	return out;
}

void put_grades(CellState &cell, SpeciesId species, Grades classes) {
	const auto s = static_cast<size_t>(species.index);
	std::erase_if(cell.grades, [&](const Grade &g) { return g.species == species.index; });
	std::erase_if(classes, [](const Grade &g) { return g.count < 1 || !(g.quanta > 0.0); });
	if (s >= cell.particles.size()) {
		return;
	}
	if (cell.amount[s] <= 0) {
		cell.particles[s] = 0;
		return;
	}
	if (classes.empty()) {
		cell.particles[s] = cell.particles[s] > 0 ? cell.particles[s] : 1;
		return;
	}
	const auto widest = [](Grades &of) {
		std::stable_sort(of.begin(), of.end(), [](const Grade &a, const Grade &b) { return a.quanta / static_cast<double>(a.count) > b.quanta / static_cast<double>(b.count); });
	};
	widest(classes);
	// the alike made one, from the widest down, each against the class it would join as that then stands
	Grades kept;
	for (const Grade &g : classes) {
		if (!kept.empty() && root_of(kept.back()) <= GRADES_ALIKE * root_of(g)) {
			kept.back() = joined(kept.back(), g);
		} else {
			kept.push_back(g);
		}
	}
	while (kept.size() > GRADES_MOST) {
		size_t at = 0;
		double least = HUGE_VAL;
		for (size_t k = 0; k + 1 < kept.size(); ++k) {
			const double lost = std::fabs(area_of(joined(kept[k], kept[k + 1])) - area_of(kept[k]) - area_of(kept[k + 1]));
			if (lost < least) {
				least = lost;
				at = k;
			}
		}
		kept[at] = joined(kept[at], kept[at + 1]);
		kept.erase(kept.begin() + static_cast<std::ptrdiff_t>(at) + 1);
	}
	widest(kept); // (a class at its bound has lost grains, its mean then wider than its neighbour's)
	double total = 0.0;
	int64_t count = 0;
	for (const Grade &g : kept) {
		total += g.quanta;
		count += g.count;
	}
	cell.particles[s] = count;
	if (kept.size() < 2) {
		return;
	}
	const double to = static_cast<double>(cell.amount[s]) / total;
	for (Grade &g : kept) {
		g.species = species.index;
		g.quanta *= to;
	}
	// (by species, then the widest first: one state, one order)
	const auto at = std::find_if(cell.grades.begin(), cell.grades.end(), [&](const Grade &g) { return g.species > species.index; });
	cell.grades.insert(at, kept.begin(), kept.end());
}

void grow_alike(Grades &classes, double total) {
	double had = 0.0, grains = 0.0;
	for (const Grade &g : classes) {
		had += g.quanta;
		grains += static_cast<double>(g.count);
	}
	if (!(total > 0.0) || !(had > 0.0) || !(grains > 0.0)) {
		for (Grade &g : classes) {
			g.quanta = 0.0;
		}
		return;
	}
	std::vector<double> roots;
	roots.reserve(classes.size());
	for (const Grade &g : classes) {
		roots.push_back(root_of(g));
	}
	// sum N (r + by)^3 = total: convex and rising, by Newton from above (grown: no less than were they all of none)
	double by = total > had ? cbrt(total / grains) : 0.0;
	for (int i = 0; i < 60; ++i) {
		double holds = 0.0, slope = 0.0;
		for (size_t k = 0; k < classes.size(); ++k) {
			const double r = roots[k] + by;
			if (r > 0.0) {
				const double n = static_cast<double>(classes[k].count);
				holds += n * r * r * r;
				slope += 3.0 * n * r * r;
			}
		}
		if (!(slope > 0.0) || !(holds - total > 1e-13 * total)) {
			break;
		}
		by -= (holds - total) / slope;
	}
	for (size_t k = 0; k < classes.size(); ++k) {
		const double r = roots[k] + by;
		classes[k].quanta = r > 0.0 ? static_cast<double>(classes[k].count) * r * r * r : 0.0;
	}
}

double grade_diameter(const SpeciesDef &solid, const Grade &grade) {
	return grade.count > 0 && grade.quanta > 0.0 ? cbrt(grade.quanta * MOL_PER_QUANTUM * solid.molar_volume / static_cast<double>(grade.count) * 6.0 / 3.14159265358979323846) : 0.0;
}

double solid_area(const SpeciesTable &table, const CellState &cell, SpeciesId species) {
	const double per = MOL_PER_QUANTUM * table.species(species).molar_volume;
	double area = 0.0;
	for (const Grade &g : grades_of(cell, species)) {
		const double volume = g.quanta * per;
		area += SPHERES * cbrt(static_cast<double>(g.count)) * cbrt(volume * volume);
	}
	return area;
}

} // namespace chem
