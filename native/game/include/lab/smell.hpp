#pragma once

#include "lab/smells.hpp"

#include <array>
#include <map>
#include <string>
#include <span>
#include <vector>

// The smell at a point (T-SMELL-6, Stage 813; docs/roadmap/SMELL.md §3, R-SMELL-2): a mixture's smell from the
// airborne amounts, term for term tools/smell/smell/mixture.py (a parity test holds it so). True to the nose: each
// compound's strength is set by its concentration over its odour threshold, a compound with no odour adds nothing (it is
// not a term at all: no bit changes), the strongest overshadows the character. Pure and portable (chem::pow): no state,
// no digest, no save knows of it.
namespace lab::smell {

// How an amount over a threshold is perceived: `growth` fitted (tools/smell/psycho_fit.py: Keller's two dilutions), the
// others design values (mixture.py's Psycho)
struct Psycho {
	double detect_slope = 2.0, growth = 0.3, half = 1.0e3, overshadow = 1.5, norm = 3.0;
};

// a compound's perceived intensity in [0, 1) at its odour activity value (its concentration over its threshold)
double intensity_of(double oav, const Psycho &psycho = {});

// one airborne compound: its share of the air (a mole fraction) and its row (null: odourless, or no row)
struct Part {
	double fraction = 0.0;
	const Smell *row = nullptr;
};

// a mixture's smell: its intensity in [0, 1], its pleasantness in [-1, 1] (0 where nothing smells), its look (the
// parts' looks weighted by intensity to the overshadowing power; zeros where nothing smells), whether an irritant is
// smelled, and each part's weight (summing to one, or all nought)
struct Point {
	double intensity = 0.0, pleasantness = 0.0;
	std::array<double, SMELL_NUMBERS> look{};
	bool irritant = false;
	std::vector<double> weights;
};

Point point(std::span<const Part> parts, const Psycho &psycho = {});
// the air's: its gases' mole fractions by species name, each by its row of `smells` (none, or a gas with no row: not a
// term); null `smells`: nothing smells
Point of_air(const std::map<std::string, double> &fractions, const Smells *smells, const Psycho &psycho = {});

// The smell's invariants (GAME_SPEC §18, T-SMELL-6), each a check over readings that names what it found ("": held)
// SM-R1: where no mouth reaches, each gas is the room's bit for bit; everywhere each fraction in [0, 1]
std::string check_room(std::span<const double> room, std::span<const double> fractions, bool reached);
// SM-N1: with no odorous gas, nothing smells: every number nought, no part weighed
std::string check_neutral(const Point &p);
// SM-M1: a mixture's look lies between its smelled parts' looks, number by number
std::string check_within(const Point &p, std::span<const Part> parts);
// SM-M2: along a walk in small steps (of place, or of an amount), its intensity, and its look weighed by it, move by
// at most `most` a step
std::string check_smooth(std::span<const Point> walk, double most);
// SM-M3: an odourless gas added, the rest as they were: the same point, bit for bit
std::string check_odourless(const Point &without, const Point &with);

} // namespace lab::smell
