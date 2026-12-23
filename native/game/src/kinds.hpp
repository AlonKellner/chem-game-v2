#pragma once

// (Stage 182, GAME_SPEC §13; docs/TDD_182_KINDS.md; the redesign's T-LAB-5, R-LAB-1) An item kind as its components,
// written once: its name and footprint, whether it holds a cell, its terminals, what it reads, how a bench builds it,
// what it is in the circuit, its view's and its report's readouts. The lab asks a kind's entry, never which kind it
// is (ctest `lab_kinds`): a kind added is its entry, its data and its bench. The circuit's kinds first.
#include "lab_impl.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace lab {

// what a bench's building of an item has to build with (lab.cpp: Lab::build)
struct KindBuild {
	World::Builder &b;
	const SpeciesTable &table;
	double room_kelvin = 0.0;
};

struct KindDef {
	Kind kind = Kind::Vessel;
	const char *name = ""; // the bench's word for it (KIND_NAME)
	int w = 1, h = 1; // its footprint, in squares
	bool cell = true; // it holds a cell of its own (a rod's metal); none: it takes the room's
	// a rod (an electrode): a terminal by its own id, standing in a vessel's liquid
	bool rod = false;
	// its terminals, named after its id ("meter.com"); a lead joins two
	std::vector<const char *> ports;
	// the quantities it reads (a condition's `what`), and those it is set to
	std::vector<const char *> reads, settings;
	// a bench's item made one of it (its cell made): false, with why
	bool (*build)(Lab::Impl &m, const json &j, Item &x, KindBuild &k, std::string &why) = nullptr;
	// what it is in the circuit, its first terminal's index given (its terminals in `ports`' order)
	void (*circuit)(const Lab::Impl &m, const Item &x, int32_t first, chem::Circuit &c) = nullptr;
	// what its view reads
	void (*view)(const Lab::Impl &m, const Item &x, ItemView &v) = nullptr;
	// its report's lines beyond its kind and place (Lab::report)
	void (*report)(const Lab::Impl &m, const Item &x, json &j) = nullptr;
	// what an instrument of it states of a reading of its own, its view and the reading given (lab::stated: its error and
	// its step); none: not its
	std::optional<Stated> (*stated)(const ItemView &v, std::string_view what, double reading) = nullptr;
	// (Stage 184) a vessel stands on it, joined to nothing in the world (stands_under: a balance's pan, a well)
	bool under = false;
	// (Stage 184) how high a vessel standing on it stands over the bench, cm (tubing.hpp; `under` kinds')
	double lift_cm = 0.0;
	// (Stage 184) it holds matter of its own (holds_matter); false: an instrument of the room's air (the circuit's kinds
	// keep Stage 182's true)
	bool matter = true;
	// (Stage 184) what a refusal calls one ("a balance": Lab::Impl::item); none: "a vessel"
	const char *a = nullptr;
	// (Stage 184) the commands that act on one of it (Lab::Impl::instrument: the item a command names is of its kind)
	std::vector<const char *> commands;
	// (Stage 184) its words in a search (search::keywords); none: its name's
	std::vector<const char *> words;
	// (Stage 184) what a condition reads of it, its view given (conditions.cpp: measure); none: its `reads` as volts
	// and amps, its `settings` as what it is set to
	std::optional<double> (*measure)(const ItemView &v, std::string_view what) = nullptr;
	// (Stage 184) what it sets in the world before each step (Lab::Impl::step_kinds: a cell holder's heat)
	void (*step)(Lab::Impl &m, Item &x) = nullptr;
	// (Stage 591) the longest a step may be while what `step` sets acts (Lab::Impl::hand_longest: a cell holder's loop),
	// in ticks; none: no limit of its own
	int64_t (*longest)(const Lab::Impl &m, const Item &x) = nullptr;
	// (Stage 184) what it lets go of after each command (Lab::Impl::release_probes: a probe on what is gone)
	void (*release)(Lab::Impl &m, Item &x) = nullptr;
	// (Stage 241) the cabinet's tab it is shown in besides "all" (lab/themes.hpp's key); none: its matter's
	const char *theme = nullptr;
	// (Stage 423, GAME_SPEC §13 rack) the vessels it holds, one a square along its foot from its left (`load`); 0: none
	int places = 0;
	// (Stage 1027, GAME_SPEC §13.2) an instrument that takes a sample: the item whose sample it reads now ("": none),
	// what its notebook entry keeps; none: it takes no sample
	std::string (*sample_of)(const Lab::Impl &m, const Item &x) = nullptr;
};

// a kind's entry, by the kind or by its name; none for a kind not yet written as components
const KindDef *kind_def(Kind kind);
const KindDef *kind_def(std::string_view name);
// every kind written as components
std::span<const KindDef> kind_defs();
// (Stage 184) the kind whose entry takes a command (its `commands`); none: no kind's
const KindDef *kind_taking(std::string_view command);

// (Stage 423, GAME_SPEC §13 rack) a holder's places, each what it holds there (an item's index; -1: none): of a kind with
// no places, none
std::vector<int> places_of(const Lab::Impl &m, const Item &x);

// a rod: a kind whose entry says it stands in a vessel as a terminal of its own (an electrode)
inline bool is_rod(const Item &x) {
	const KindDef *k = kind_def(x.kind);
	return k != nullptr && k->rod;
}

} // namespace lab
