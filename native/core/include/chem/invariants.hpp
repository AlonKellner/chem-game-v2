#pragma once

#include "chem/reaction_index.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <functional>
#include <span>
#include <string>
#include <vector>

// The invariant kernel (GAME_SPEC §18): each invariant is a pure function over
// a step's trace, returning one message per violation, prefixed with its ID.
// The primitives make these hold by construction; the checks are the
// independent witness, and native/tests/test_invariants.cpp proves each one
// fires on a corrupted trace.
namespace chem {

// A sum of amount * molar mass, exactly: value = hi * 2^32 + lo, 0 <= lo < 2^32,
// in units of 1e-18 g (an amount quantum of 1e-12 mol times 1e-6 g/mol). The
// products exceed an int64, so the sum is kept in two limbs.
struct ExactMass {
	int64_t hi = 0;
	int64_t lo = 0;
	constexpr bool operator==(const ExactMass &) const = default;
	// adds quanta * mass_ug (0 <= mass_ug < 2^40: Stage 546, a protein's; 2^30 before). mass_ug = m1 2^20 + m0, so no
	// product passes 2^52; `hi` wraps modulo 2^64, as the other totals do
	constexpr void add(int64_t quanta, int64_t mass_ug) {
		const int64_t a = quanta >> 32; // arithmetic shift: quanta = a * 2^32 + b
		const int64_t b = quanta & 0xffffffff;
		const int64_t high = b * (mass_ug >> 20);
		lo += b * (mass_ug & 0xfffff) + ((high & 0xfff) << 20);
		const int64_t up = (high >> 12) + (lo >> 32);
		hi = static_cast<int64_t>(static_cast<uint64_t>(hi) + static_cast<uint64_t>(a) * static_cast<uint64_t>(mass_ug) + static_cast<uint64_t>(up));
		lo &= 0xffffffff;
	}
	constexpr double grams() const { return (static_cast<double>(hi) * 4294967296.0 + static_cast<double>(lo)) * 1e-18; }
};

// What a closed world keeps: the atoms of each element, the mass, the charge
// and the energy, summed over every cell.
struct Totals {
	std::array<int64_t, MAX_ELEMENTS> atoms{}; // quanta of atoms of each element
	ExactMass mass;
	int64_t charge = 0; // quanta of elementary charge
	int64_t energy = 0; // quanta
	bool operator==(const Totals &) const = default;
};

// The totals of a snapshot. Sums wrap modulo 2^64, so a corrupted snapshot is
// compared, not undefined; a world's own totals fit (World::Builder::build).
Totals totals(const SpeciesTable &table, const Snapshot &snapshot);
// true when every total fits an int64 without wrapping
bool totals_fit(const SpeciesTable &table, const Snapshot &snapshot);

using Violations = std::vector<std::string>;

// C1. The world's total of each element is constant.
Violations check_C1(const SpeciesTable &table, const StepTrace &trace);
// C2. The world's mass is constant.
Violations check_C2(const SpeciesTable &table, const StepTrace &trace);
// C3. The world's energy is constant.
Violations check_C3(const SpeciesTable &table, const StepTrace &trace);
// C4. The world's charge is constant.
Violations check_C4(const SpeciesTable &table, const StepTrace &trace);
// C5. Ledger closure: the step's primitive calls sum to its state change.
Violations check_C5(const SpeciesTable &table, const StepTrace &trace);
// C6. Every amount is non-negative.
Violations check_C6(const SpeciesTable &table, const StepTrace &trace);
// C7. A transfer runs along an open edge, between its two cells, and moves only
// phases the edge lets through.
Violations check_C7(const SpeciesTable &table, const StepTrace &trace);
// C8. A transform's change is balanced in every element and in charge.
Violations check_C8(const SpeciesTable &table, const StepTrace &trace);
// The totals of what crossed the world's boundary (Stage 61), summed and taken away exactly (as a world's own totals
// wrap, so do these: a corrupted ledger is compared, not undefined)
Totals plus(const Totals &a, const Totals &b);
Totals minus(const Totals &a, const Totals &b);
// C9 (Stage 61: the world open at its boundary). What the world holds is what it began with, plus what was supplied
// to it, less what was retired from it: every element, the mass, the charge and the energy, exactly.
Violations check_C9(const Totals &start, const Totals &supplied, const Totals &retired, const Totals &now);

// The thermal invariants: they apply to a trace of a world with temperatures
// (trace.thermal), and return nothing otherwise.

// T1. Every process runs down its own driving force, as the cells were when
// it was applied (the ledger replayed from the step's start). Heat flows from
// the hotter cell to the colder: for a transfer of energy alone,
// energy * (T_from - T_to) > 0. A reaction advances only while its affinity
// is positive and retreats only while it is negative: extent * A > 0. Gas
// moves only out of a rigid cell that is over-full or into one that is
// under-full; between cells sealed together, only from the higher pressure
// to the lower (Stage 28).
Violations check_T1(const SpeciesTable &table, const StepTrace &trace);
// T2. The world's entropy does not decrease: the sum over the cells that
// changed of (S_after - S_before), with what its columns gave up to lift their own weight as they
// warmed (Weighed::lift, Stage 508), >= -(1e-9 J/K + 4e-16 * the sum of their |S|),
// the bound of the float64 rounding in the sum. (Stage 1384) Each S is at the energy the cell holds: what its
// temperature's rounding left out of that (heat_unread) is in it, over T.
Violations check_T2(const SpeciesTable &table, const StepTrace &trace);
// T3. Every cell has a temperature: thermodynamic data for every species it
// holds, a positive heat capacity, and T > 0.
Violations check_T3(const SpeciesTable &table, const StepTrace &trace);
// X1. A solid has particles exactly when it is there: count > 0 where its
// amount is > 0, 0 where it is 0 (states built by hand, with no counts, pass).
Violations check_X1(const SpeciesTable &table, const StepTrace &trace);
// X2. A cell that holds a dissolved species holds a liquid to hold it.
Violations check_X2(const SpeciesTable &table, const StepTrace &trace);
// X3 (Stage 256). No step carries a solution past the activity model's range (thermo.hpp, MOST_IONIC_STRENGTH): a
// cell's ionic strength after a step is within it, or no further past it than before, to a part in a million or
// a quantum of its liquid (Stage 563), whichever is more: what rounding leaves at the edge.
Violations check_X3(const SpeciesTable &table, const StepTrace &trace);
// X4 (Stage 509, GAME_SPEC §9 Sizes). A solid's sizes come to it: each class of so many grains of so much, more than none;
// two or more, the widest first; their counts its particles, exactly, their quanta its amount to a part in 1e9.
Violations check_X4(const SpeciesTable &table, const StepTrace &trace);
// S1. No NaN or infinity: every temperature and entropy of the trace is finite.
Violations check_S1(const SpeciesTable &table, const StepTrace &trace);

// V1. An open rigid cell is exactly full: gas + solids and liquids = its volume,
// within the volume of one quantum of each gas species plus 1e-9 of the cell's.
// Under-full is allowed only where the trace marks the cell starved.
Violations check_V1(const SpeciesTable &table, const StepTrace &trace);
// V3. A rigid cell is marked sealed exactly when it has no path, along open
// gas edges, to an elastic cell (Stage 28: the world keeps the mark), and a
// sealed cell that holds gas leaves it room: its pressure is defined.
// (Stage 95, GAME_SPEC §18) A tube's slugs fill it: the volumes of its cells come to its bore's along its path (to
// 1e-9 of it), none below 0 (a span that holds nothing is a void), each cell marked the tube's own.
Violations check_V4(const SpeciesTable &table, const StepTrace &trace);
Violations check_V3(const SpeciesTable &table, const StepTrace &trace);

// V2. No rigid cell holds more solids and liquids than its volume.
Violations check_V2(const SpeciesTable &table, const StepTrace &trace);
// P1. Every cell is at its fast equilibria. For each reaction of the
// equilibrium law (but one among dissolved species past the activity model's range, which stands: `stands`,
// Stage 63): nothing is left to go in the direction of its affinity
// (liquid absent: its vapour at or below saturation; vapour absent: nothing
// would condense), or the affinity is within what rounding leaves. Rounding:
// gas moved after the equilibrium was taken is whole quanta, a quantum per
// species (N = the table's species + 1), which shifts the affinity by up to
// 2 N R T / (the cell's gas in quanta); or N quanta of the reaction itself
// spend it.
// (Stage 525) `by`: the equilibria by species, where the caller has them so (none: found here)
Violations check_P1(const SpeciesTable &table, const StepTrace &trace, std::span<const Reaction> equilibria, const ReactionsBySpecies *by = nullptr);

// The change of the world's entropy over the step, in J/K (what T2 bounds).
double entropy_change(const SpeciesTable &table, const StepTrace &trace);

// CL1 (Stage 47; L1 until Stage 1444): a vessel's column holds together: the layers in use are one run under its top (nothing under an
// empty layer), and the top is no larger than the vessel, nor does the column hold more than fits in it.
Violations check_CL1(const SpeciesTable &table, const StepTrace &trace);
// CL2 (Stage 112, GAME_SPEC §6, Side by side; L2 until Stage 1444): a vessel split side by side is a left and a right column under its one
// top, every layer of each on its column's side at its share, the two shares the whole; neither holds more than its
// share of the vessel while the other holds anything; a side edge joins two layers of one vessel on its two sides.
Violations check_CL2(const SpeciesTable &table, const StepTrace &trace);
// CL3 (Stage 900, GAME_SPEC §6 "A membrane between two vessels"; L3 until Stage 1444): a column's mouth set in another's liquid is into another
// vessel's top, neither split nor frozen, at a height within it, its area and its membrane's L_p above nought; an open
// membrane edge joins a cell of such a mouth's column to a cell of the column it stands in, liquid alone, never a
// column's edge or a side's.
Violations check_CL3(const SpeciesTable &table, const StepTrace &trace);

// E1 (Stage 50): a gas exchanged along an edge (an open vessel's mouth) moves only down its mole fraction's difference,
// along an open edge that exchanges gas and joins the two cells, and no further than to equal fractions.
Violations check_E1(const SpeciesTable &table, const StepTrace &trace);

// N1 (Stage 63): electroneutrality. No step changes a cell's charge: what moves between cells moves as neutral matter
// and every transform is balanced in charge, so a cell made neutral (every bench's) stays so.
Violations check_N1(const SpeciesTable &table, const StepTrace &trace);

// Q1 (Stage 65): a solution's conductivity, as read. No less than nought and no more than Kohlrausch's limit (its
// ions' limiting conductivities, what no atmosphere lowers); nought where it holds no ion. `kappa` and `limit` as
// conductivity() gives them, S/m, for the cell at T.
Violations check_Q1(const SpeciesTable &table, const CellState &cell, double kappa, double limit);

// L1 (Stage 108): a liquid among liquids (nothing dissolved in them) is at its mole fraction times its NRTL gamma, the
// table's pairs worked out here apart from the model's own sums. (Stage 99, GAME_SPEC §10, Liquids that do not mix) Or,
// where the cell stands as two liquids or more, at their hull's: no liquid lies under the plane its activities make
// (Michelsen's stability test from each of its liquids nearly pure), the plane touches two, and no activity is over
// 1. `activity` is the
// model's, as chem::activity gives it; fires on a gamma left out, or one taken from the wrong pair.
Violations check_L1(const SpeciesTable &table, const CellState &cell, const std::function<double(SpeciesId)> &activity);

// L2 (Stage 108): Gibbs and Duhem. Between two compositions of a mixture a step apart, sum_i x_i d ln gamma_i is nought
// (to the step's square): any ln gamma a model gives is a derivative of one excess Gibbs energy. `x` the midpoint's mole
// fractions, `before` and `after` each liquid's ln gamma at the step's ends, `step` its size in mole fraction.
Violations check_L2(std::span<const double> x, std::span<const double> before, std::span<const double> after, double step);

// W1 (Stage 79): a piston stands within its stops, its hand's force within its most (none let go), and the energy
// along its work edge this step is the hand's work, its force over its move (to a quantum): no other work comes.
Violations check_W1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 88) P2: a sealed vessel is at one pressure: each layer of it that holds anything stands at its top's, within
// what the step's last equilibria moved after its last sizing
Violations check_P2(const SpeciesTable &table, const StepTrace &trace);
// (Stage 428) P3: a column's heads rise down it: each layer's head none under nought, and none under the head of the
// layer over it (the weight over a layer is more than any head above it), to a billionth
Violations check_P3(const SpeciesTable &table, const StepTrace &trace);
// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") SD1: a column settled in its field stands at its sedimentation
// equilibrium: between each two of its layers that hold liquid (its top's first), for each liquid and each dissolved
// species with no charge, and each cation with each anion as a neutral pair (the field between ions cancels in it), RT
// d ln a down the gap is its buoyant weight there, (M - v rho) a dz - P (v_lower - v_upper), within `within` of it
// (relative) and 1e-3 J/mol. v is its two layers' mean partial molar volume, P their mean head (Stage 452: v P's change
// down the gap, P dv as well as v dP), rho the liquid's density over the gap, a the column's field between
// their middles; the layers' thicknesses a cylinder's of its area. A species under a millionth of either layer's liquid
// is a trace's, passed over. A convergence check (M4's kind), on a world's state: the gates hold a settled column to it.
Violations check_SD1(const SpeciesTable &table, const World &world, CellId top, double within);
// (Stage 444) SD2: a layer's profile is aged from its column's last mixing, never from the future: each column's top was
// last mixed no later than the step's end (StepTrace::ticks), and as it ends where the step stirred it or poured into it
Violations check_SD2(const SpeciesTable &table, const StepTrace &trace);
// (Stage 560) EM1: a column's drops are drops, on its top alone: a size over nought and under a metre, a share of their layer
// between nought and the whole, packed no smaller than they were made; none with its parting held ideal (Ideal::Parting)
Violations check_EM1(const SpeciesTable &table, const StepTrace &trace);
// BL1 (Stage 697, GAME_SPEC §6 Blending): a stirred column blends no faster than Grenville's time lets it: its recorded time
// is the law's for its recorded power, stirrer, width and density, and no interface took more of the way to one in the
// step than 1 - (1 - h)^(dt / theta)
Violations check_BL1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 909, GAME_SPEC §6 "A front between two layers") FP1: every front's age (Edge::age) is finite and none under nought,
// nought but on a column, side, tube or aqueous edge, and no step ages it past its seconds: a column link's from the oldest
// of its column's as the step began or a landing thickened (StepTrace::ages_before, thickened), another's from its own;
// an age of SETTLED or more is settled, and not held to this
Violations check_FP1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 1041, GAME_SPEC §6 "A front kept inside a layer", §18) CC1: a column's count of layer cells (those under its top
// that hold anything) changes only by a pour landing, a new phase, two liquids parting or a merge, never by a front or a
// field. It fires where a column's count rose in the step past what its recorded changes (StepTrace::layered) raised it,
// and on any change a field or a front made. check_all holds every step to it (Stage 1041 removed the field split)
Violations check_CC1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 474) SD3: a profile's field is of its past: each column's top's field moved last (field_since), and its held field
// was left (held_ticks), no later than the step's end; a held field is above nought, its age at least nought. It fires on a
// field moved in the future and on a held field's age under nought
Violations check_SD3(const SpeciesTable &table, const StepTrace &trace);
// (Stage 485, GAME_SPEC §6 "Floating and banding") FL1: a column's solids lie at their bands. Each solid of a cell
// of a column, with the cell under it holding liquid, is lighter than that liquid and lies in liquid (else it sinks
// through); with the cell over it holding liquid as its own does, it is no lighter than that liquid (else it floats up
// into it): the liquid under each solid denser than it, over it lighter. Densities are the kernel's (liquid_density at
// the cell's temperature, a solid's molar mass over its molar volume). A convergence check (SD1's kind), on a world's
// state: the gates hold a column settled by stratify to it; a column whose lower liquid is the lighter overturns
// first and is passed over
Violations check_FL1(const SpeciesTable &table, const World &world, CellId top);
// (Stage 88) W2: work between cells (LedgerEntry::work) is energy alone along a sealed vessel's column, to or from a
// layer that stands at its pressure
Violations check_W2(const SpeciesTable &table, const StepTrace &trace);
// (Stage 89) F1: each crossing of a conduit the closure made (StepTrace::crossed) runs from the higher of the two
// pressures it was solved at to the lower, at no more than the conduit's law passes there, for no longer than the
// step, and carries its amounts' enthalpy at the giver's state; and each ledger entry marked a crossing is one of them
Violations check_F1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 94) Z1: gravity's work is the weight's fall: what a cell takes from gravity's reservoir in a step is what
// its crossings were given, each its mass times g times its fall from the giver's surface to the taker's (to a
// quantum), and nothing but energy crosses gravity's edges
Violations check_Z1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 100, GAME_SPEC §6: a liquid's end pulls) Y1: an interface's move is given its pull times the volume moved by
// the surface's reservoir, the pull within what a liquid's end can have in its bore
Violations check_Y1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 101, GAME_SPEC §13: a bell jar's pump) U1: what a pump moved is its giver's gas, no more than its sweep at the
// giver's pressure over its least, carrying its enthalpy at the giver's temperature; its work along its work edge is the
// compression to the taker's pressure over its efficiency; and nothing else moves along a pump's edges
Violations check_U1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 425, GAME_SPEC §11 "Deposits") WD1: what crosses a wall's face (Edge::deposit) is one gas, between the wall's
// cell and the gas's, made or taken as the wall's solid in the wall's cell (the wall holds none of the gas after); it
// goes to the wall only where the gas, as the step began or ended, is over its saturation at the wall's temperature as
// the step began, and back only where it is under it, from a deposit the wall held; it carries the gas's enthalpy at the
// giver's temperature
Violations check_WD1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 514, GAME_SPEC §7 "A gas burner's flame") BF1: what crosses a gas burner's feed (Edge::feeds) is its main's gas, no
// more of it than its tap lets by, as the simulation reported it (Burned); as much of every element leaves its flame's zone
// for the air as came into it, at the air's temperature; and the heat it left in the zone is what its gases' enthalpies leave
Violations check_BF1(const SpeciesTable &table, const StepTrace &trace);
// (Stage 538, GAME_SPEC §11 "Soot") BF2: what burns off a wall along its face (Edge::burnt) is one solid it held, no more of
// it than the face's share for the step, as the simulation reported it (BurntOff); gases alone cross the face, at the gas's
// temperature in and the wall's out, and carry off every atom of what burned and no other
Violations check_BF2(const SpeciesTable &table, const StepTrace &trace);

// Every check, in the order above. A trace of the wrong shape (cell or species
// counts that disagree) yields one "SHAPE" violation and nothing else.
// `equilibria`: the reactions of the equilibrium law the simulation runs (P1).
// (Stage 110) A circuit (GAME_SPEC §9, §18). J1, whole: its ledger entry's legs are its record's, each half-reaction
// balanced with its electrons, the electrons cancelling, no cell left charged, each segment's ions its charge.
Violations check_J1(const SpeciesTable &table, const StepTrace &trace);
// J2, downhill: each interface runs with its overpotential, each segment with its fall, the loads take energy.
Violations check_J2(const SpeciesTable &table, const StepTrace &trace);
// J3, to the law: each interface's current its law's, each segment's Ohm's with its diffusion potential, every liquid
// cell passing its current on, each ion's share of a segment's charge its transport number's.
Violations check_J3(const SpeciesTable &table, const StepTrace &trace);
// J4, energy: each cell's energy its enthalpy's change and its heat (eta Q, the reversible heat, its I^2 R share); the
// room the loads' V Q.
Violations check_J4(const SpeciesTable &table, const StepTrace &trace);
// (GAME_SPEC §4.7, Stage 266) K0, a part held off moves nothing: no ledger entry a step's part made (LedgerEntry::process)
// crosses an edge it is held off along (the edge's own bits or either end's: CellMeta::off, Edge::off), nor changes a cell
// it is held off in (a transform, a resize, a circuit's leg). The settling's mask holds a cell's fast equilibria alone: its
// transforms; what it moves to close a vessel (crossings, a plunger's work, a tube's slugs) is the vessel's mechanics
Violations check_K0(const SpeciesTable &table, const StepTrace &trace);
Violations check_all(const SpeciesTable &table, const StepTrace &trace, std::span<const Reaction> equilibria = {}, const ReactionsBySpecies *by = nullptr);

} // namespace chem
