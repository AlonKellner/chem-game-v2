#pragma once

#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "lab/cloud.hpp"
#include "lab/limits.hpp"
#include "lab/reasons.hpp"
#include "lab/signals.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace chem {
struct Settled; // (chem/sim.hpp, Stage 149: one settling of a cell)
}

// The engine-free lab layer (GAME_SPEC §13): a bench of equipment over one
// closed world, driven by commands. Everything a player can do is a command;
// a session is a list of them. The lab does no file access: a host hands it
// the bench as text.
namespace chem {
class SpeciesTable;
} // namespace chem

namespace lab {

// (Stage 148) what a lab is opened on: lab/tables.hpp
struct Tables;
class Journal; // (lab/journal.hpp, Stage 186)

// "chem-game-v2 <GAME_SPEC version>"
std::string build_name();

// What a host or the screen needs of one item, measured from the state (the
// report as plain data).
struct SubstanceView {
	std::string species; // "water"
	std::string formula; // "H2O"
	char phase = 's'; // s, l, g; a for dissolved
	bool wall = false;
	double mol = 0.0;
	double g = 0.0;
	int64_t particles = 0;
	double size_um = 0.0;
	double ml = 0.0; // its volume (Stage 28): a solid's or a liquid's own, a solute's apparent, a gas's share of the gas
	double rests_ml = -1.0; // (Stage 485) a solid's: the mark it rests at, mL of its vessel's contents from its floor (-1: none)
	std::optional<double> read_rests_ml = std::nullopt; // (Stage 485) and as its vessel's scale or marks read it, by instruments
};

// A thermal camera's settings (§13, Stage 48): where its sensor's frame is, and how it reads and shows what it sees.
// The frame is over its own screen (see-through), or fixed on the room (frame_room) with its top-left at (frame_x,
// frame_y) in the bench's squares from the bench's top-left corner. It reads by `emissivity`, the room it reflects at
// `reflected_c` (none: the room's own); shows by `palette` (data/thermal.json), the hottest and coldest marked
// (`markers`); over its gain's range, or `locked` to level_c +- span_c / 2; its gain high (-20 to 150 C), low (0 to
// 650 C) or auto (high, and low above it).
struct ThermalSettings {
	bool frame_room = false;
	double frame_x = 0.0, frame_y = 0.0;
	std::string palette = "ironbow";
	double emissivity = 0.95;
	std::optional<double> reflected_c;
	bool markers = true;
	bool locked = false;
	double level_c = 60.0, span_c = 80.0;
	std::string gain = "auto";
};

// One layer of a vessel's column (GAME_SPEC §6, Stage 47), as the picture and the readout show it: its liquid's
// volume and its solids', its temperature, and what it holds
struct LayerView {
	double liquid_ml = 0.0, solid_ml = 0.0, celsius = 0.0;
	// (Stage 460) what its solutes take beyond their volumes at infinite dilution (Stage 427's volume of mixing, its
	// solutes' part, mL): its solution's volume is its liquids', theirs and this (a solution's index, §12.3)
	double solutes_mixing_ml = 0.0;
	double liquids_mixing_ml = 0.0; // (Stage 558) what its liquids take beyond their own volumes, mixed
	// (Stage 485, GAME_SPEC §11 What floats) its solids' own volume that does not rest on the floor: they raise what is over
	// them where they lie, so a band over them stands that much higher
	double off_ml = 0.0;
	std::vector<SubstanceView> contents;
	// its solution's volume (mL): its liquids', what is dissolved in them and their mixing (its liquids' alone left a salt's
	// volume out: a column of brine under water was drawn short of where it stands)
	double solution_ml() const;
	// (Stage 127) it meets the liquid under it (the next layer down that holds any) at a boundary of liquids that do not
	// mix (GAME_SPEC §6): the picture's strata (§12.3), the quantity `liquids`
	bool apart = false;
	// (Stage 955, GAME_SPEC §6, §12.1) and where it meets it miscibly, the front between them (Stage 909: held on their
	// column's link): its half-width sqrt(D age), mm, D what is dissolved in the two's by its moles at the vessel's
	// temperature (as `across_mm`'s, Stage 112), the age the link's; 0: a sharp step (no link, a settled one, a boundary
	// of liquids that do not mix, the lowest layer)
	double front_mm = 0.0;
};

// (Stage 716, GAME_SPEC §13.4 What it brings, where it lands) a drop's shares of the mixes its plume is drawn by: a quarter
// apart, the first all drop (lab/drop_plume.hpp's KNOTS: its runs' bands)
inline constexpr std::array<double, 4> PLUME_SHARES{ 1.0, 0.25, 0.0625, 0.015625 };

// (Stage 1245, GAME_SPEC §13.10) a label an item declares: its type (lab/label_types.hpp's name), its text and, a
// mystery's, whether its guess is right
struct VesselLabel {
	std::string type;
	std::string text;
	bool right = false;
	bool operator==(const VesselLabel &) const = default;
};

// (Stage 1292, GAME_SPEC §13.10) a species a vessel held as its bench was opened: kept where it wears a mystery label,
// whose answer tells it
struct StartedSubstance {
	std::string species;
	double mol = 0.0;
	bool operator==(const StartedSubstance &) const = default;
};

// (Stage 1165, GAME_SPEC §13.24 Reaction signs) a net process in an item over the last lab second: of the kernel's
// reactions that turned in its cells (reactions, salts dissolving and crystallizing, changes of phase), those that share
// a species other than water and its ions (the hubs, which join nothing), summed. Its `changes`, the exact net change of
// each species it changes (formed positive, mol/s); its equation, what it consumed to what it formed in least whole
// numbers: `ionic` as the species are, `molecular` with each ion paired with the vessel's most plentiful spectator ion
// of the other charge ("" where none pairs), `equation` the molecular where there is one; `whole` where small whole
// numbers fit (else its coefficients as they are, the least 1). Its rate in moles of the equation shown a second; its
// heat per mole of that equation and the watts it gives now (positive while it warms), from its reactions' heats, none
// where a species in them has no formation enthalpy or one the build estimated; and whether it runs: it turns at least
// RUNNING_SHARE of its scarcer consumed species a lab minute, and at least LEAST_MOL_MINUTE. Derived: no save, digest or
// export holds it
struct ReactionSign {
	static constexpr double RUNNING_SHARE = 1.0e-3; // a lab minute's
	static constexpr double LEAST_MOL_MINUTE = 1.0e-6; // a micromole a lab minute: less, no player sees it (§13.24)
	static constexpr double SHOWN_SHARE = 0.02; // a term under this share of its largest is left out of the equation
	static constexpr int MOST_COEFFICIENT = 12; // (Stage 1531) no coefficient over it, after the greatest common divisor
	static constexpr double BUILD_UP_SHARE = 0.5; // (Stage 1531) parts that share a species keep one ratio where it builds up by no more of what passes
	static constexpr double TOLD_SHARE = 0.02; // (Stage 1531) a sign under this share of its vessel's largest is not told (a fiftieth, as SHOWN_SHARE)
	static constexpr double TURNED_SHARE = 0.1; // (Stage 1542) an acid or a base taken up is a compound the vessel holds where it turns this of its counter-ion
	static constexpr double TOLD_GROWTH = 2.0; // (Stage 1542) a sign once too small to tell is told again only after growing by this
	// (Stage 1766) a substance only melting, freezing, boiling off or settling is told where, kept up for READ_MINUTES, the
	// finest balance of data/instruments.json that carries its vessel, or the thermometer in it, would read it
	static constexpr double READ_MINUTES = 10.0;
	static constexpr int MOST_DENOMINATOR = 12; // the whole numbers looked for: a coefficient's share times 1 to this
	struct Change {
		int32_t species = -1;
		double mol_s = 0.0;
		bool operator==(const Change &) const = default;
	};
	std::vector<Change> changes; // by species
	std::vector<std::string> reactions; // the kernel's reactions it is made of, by id, in the simulation's order
	// (Stage 1867, §13.24 "Its name") the reaction of the tables that names it (lab/reaction_names.hpp) and whether it runs
	// backward: the one that says most of this sign's equation, of these or of the equilibria among the same species
	std::string main;
	bool backward = false;
	std::string equation, ionic, molecular;
	bool whole = true;
	double rate_mol_s = 0.0;
	std::optional<double> heat_j_mol, watts;
	// (Stage 1923, §13.24 "What it does to its vessel") this reaction's own part of its vessel's change a second, up positive:
	// its liquids' and solids' volume; its mass, by the gas it gives off or takes up (nought sealed); its temperature, by
	// its heat over the contents' heat capacity. Empty: no meaning there (a heat not known). Nought: no change, or one that
	// no instrument there would read in READ_MINUTES
	std::optional<double> volume_ml_s, mass_g_s, kelvin_s;
	// (Stage 1928) its pH, units a second: the acid it makes or takes up against the liquid's buffering (lab/buffering.hpp);
	// empty where the vessel has no pH to read. Neutralisation itself moves none: what was poured in did
	std::optional<double> ph_s;
	double used_g_s = 0.0, made_g_s = 0.0; // what it uses up and what it makes, g/s: one and the same (RS4)
	bool running = false;
};

struct ItemView {
	std::string id;
	std::string kind; // vessel, balloon, burner, tray, stopper, viewer (Stage 42), thermal (Stage 48), balance (Stage 50); a signal part: timer, monitor, alarm
	std::string place; // cabinet, bench, on, under, outbox, trash, in (Stage 71: standing in a vessel); a signal part: bench, circuit, trash
	int col = -1, row = -1; // on the bench: its footprint's top-left square; in the trash: the square it goes back to (none: the cabinet)
	int w = 1, h = 1; // its footprint, in squares
	int left = -1; // (Stage 1206) a supply: the copies the bench still gives (-1: no end)
	int on = -1; // index of the vessel whose mouth it is on
	int under = -1; // a burner, a balance (Stage 50): index of the vessel over it
	// (Stage 423, GAME_SPEC §13 rack) what holds it (index; -1: nothing) and at which of its places (from 1); a holder's
	// places, each what it holds there (index; -1: none)
	int held_by = -1, held_at = 0;
	std::vector<int> places;
	int holds = -1; // a vessel: index of what is on its mouth
	int drains_to = -1; // a vessel: index of what stands under its outlet
	// pouring (GAME_SPEC §13, Stage 27): the vessel it pours into (index; -1: none), held or upside down with a
	// cap; a held pour's tilt (its share of the full), the cap's opening
	int pours_into = -1;
	bool inverted = false;
	double tilt = 0.0, cap = 0.0;
	std::string runs_into; // (Stage 1164) a water tap: what stands under its spout, its water's ("": the floor)
	double sink_ml = 0.0, drained_ml = 0.0; // (Stage 1373) a water tap: what stands in its sink, and what has gone down its drain
	std::vector<SubstanceView> sink_contents, drain_contents; // (Stage 1682) and what each holds, by species (a quantity's measures sink_g and drain_g)
	// what a held pour's tilt is in the room (Stage 31): the vessel's turn about its lip, radians (its tilt's share
	// of the turn at which it is poured out), and how far its liquid stands over the lip, cm (0 or less: not at it)
	double turn = 0.0, head_cm = 0.0;
	// (Stage 265) poured by hand: how its head (cm) and what runs (mL/s) change for each mL more it has poured, at its turn
	// now. The screen draws it as it is at the frame's time, the lab's step's less what has run since (a frame's turn
	// against the step's volume rose until the step and fell at it: the stream flickered, the more the faster it ran)
	double head_cm_ml = 0.0, pours_ml_s_ml = 0.0;
	// what runs down its pour now: liquid with what is dissolved and suspended in it, and sediment by itself (its
	// solids' own volume)
	double pours_ml_s = 0.0, pours_solid_ml_s = 0.0;
	double drains_ml_s = 0.0; // (Stage 172) what runs from its outlet now (a burette's tip, a funnel's stem), mL/s
	// (Stage 174, GAME_SPEC §11 Drops) what leaves its tip, or its pouring lip, in drops: the rate its law passes
	// while it drips (mL/s: then no stream runs, and `pours_ml_s` or `drains_ml_s` is nothing), and what is owed to
	// the drop that has not left (mL, of `drop_ml` a drop, from a rim `drop_rim_cm` in radius): at a tip it hangs,
	// at a lip it stands out over the lip
	double drips_ml_s = 0.0, hangs_ml = 0.0, drop_ml = 0.0, drop_rim_cm = 0.0;
	// and how far its outlet's stream runs from its tip before it breaks into drops (cm: lab/drops.hpp, breaks_cm;
	// nothing while none runs)
	double breaks_cm = 0.0;
	// (Stage 174, The air between) What has left its tip or its lip and not landed, in the order it left: each its
	// volume with what it carries (mL), how long since its first bit left and since its last did (s), how long
	// each bit takes to land (s), and how it left (a lip's head and turn, a drop's speed: lab/stream.hpp gives its
	// path and where each bit is by these). `open`: it leaves still. One after another with no time between is one
	// stream; `drop`: a drop, which left whole; `solid`: a powder's. `lands_into`: the vessel it lands in. All that
	// is seen in the air is by these, and nothing else is.
	struct Aloft {
		double ml = 0.0, began_s = 0.0, ended_s = 0.0, falls_s = 0.0;
		bool open = false, drop = false, solid = false;
		// (Stage 265) it began as a length the lab has let go of landed had left: the stream goes on from that one, which,
		// drawn behind the lab's step, is in the air ahead of it still
		bool follows = false;
		double head_cm = 0.0, turn = 0.0, cm_s = 0.0;
		// (Stage 208) what it is made of: its liquid (liquid_ml, of the liquid itself) and each liquid or dissolved
		// species that left with it, of the cell it left from (a layered vessel's layer at its lip or its tip): its colour
		// is its own, not its vessel's
		LayerView made;
	};
	std::vector<Aloft> aloft;
	int lands_into = -1;
	// (Stage 1796, GAME_SPEC §13.22 "Pouring") each drop of its tip's, its lip's or its foot's that landed in the clock's last
	// second or is on its way down: when it left and when it lands on the clock (ticks), its volume, its speed then, and the vessel it lands
	// in ("": the bench). What is heard of drops is by these, and nothing else is
	struct Fall {
		int64_t left = 0, at = 0;
		double ml = 0.0, m_s = 0.0;
		std::string into;
	};
	std::vector<Fall> drop_falls;
	// (Stage 264, GAME_SPEC §11 Over the brim) What ran over its brim and is on its outside: each length as the air's are
	// (`began_s`, `ended_s` since its first and last bit went over, `falls_s` its run down the wall) with its rivulet's
	// half-width and its middle's depth on an upright wall (cm); `coat_stop_cm` where its rivulet ends over its base (a
	// bath's liquid; below 0: its foot); `liquid_over_ml` what stands over its brim; held up, its foot's fall to the bench
	// (`foot_lift_cm`, below 0: none) and what is in the air under it (`foot_aloft`).
	// (the user, 2026-12-07) Each runs at one speed all its way (its share of `falls_s` its share of the way), at one
	// width; `drop`: a bead, what gathered over the brim let go at once (its `ml` its volume); `coat_hangs_ml` what
	// gathers over the brim toward the next; (2026-12-08) `coat_hangs_along` its way round the brim toward where it leaves,
	// 0 (where it began, the brim's front) to 1 (the rivulet's way, on the right); `coat_half_cm`, `coat_deep_cm` its
	// rivulet's at the brim's rate, a mean over its last quarter second (what it is drawn about: no length's own).
	struct Coat {
		double ml = 0.0, began_s = 0.0, ended_s = 0.0, falls_s = 0.0;
		double half_cm = 0.0, deep_cm = 0.0;
		bool drop = false;
	};
	std::vector<Coat> coat;
	// (Stage 265, the user 2026-12-08: "one continuous rivulet") Its rivulet, what is on its way (lab/rivulet.hpp): at
	// each of its equal lengths from its brim, its half-width and its middle's depth by the law (cm; none: dry there);
	// its front, a share of its way; whether liquid comes onto it (it came over in the last step); `coat` holds its beads
	struct WayPlace {
		double half_cm = 0.0, deep_cm = 0.0;
	};
	std::vector<WayPlace> coat_way;
	double coat_front = 0.0, coat_front_s = 0.0; // (and how fast it goes on, a share of its way a second)
	bool coat_comes = false;
	double coat_stop_cm = -1.0, liquid_over_ml = 0.0, foot_lift_cm = -1.0, coat_hangs_ml = 0.0, coat_hangs_along = 0.0, coat_half_cm = 0.0, coat_deep_cm = 0.0;
	std::vector<Aloft> foot_aloft;
	bool condenser = false; // a vessel with a coolant
	bool stirred = false;
	// A stirred liquid's turning (GAME_SPEC §11, Stage 32): its kinetic energy and the most it can hold, J; its
	// vortex's share (0 to 1) of the largest that fits; and the share of its solids the liquid holds up (the rest
	// lies as sediment)
	double swirl_j = 0.0, swirl_most_j = 0.0, vortex = 0.0, suspended = 0.0;
	// (Stage 1746) drawn while its first liquid comes in at once: how much of that liquid is in, and so of what it holds up,
	// which comes with it (1: all; the lab's own view always)
	double brought = 1.0;
	// (Stage 1753, SM1) drawn while its liquid comes in at once, or while grains tipped onto or out of it still fall: the share
	// of its bed drawn wet, each amount that comes adding what it wets over the same 0.3 s, unrounded (-1: as its liquid has
	// it; the lab's own view always). Set, the scene draws its colours anew each frame, not held (optics_compose; q2028)
	double wet = -1.0;
	// (Stage 316, GAME_SPEC §11 A precipitate's flocs) what it holds up: its fine grains' flocs' diameter (um; 0: none)
	// and how fast they fall, and its grains' (um, mm/s)
	double floc_um = 0.0, floc_mm_s = 0.0, grain_um = 0.0;
	// how many flocs a mL where they are, and the share of its solids that floc
	double flocs_per_ml = 0.0, fine_share = 0.0;
	// (Stage 316, GAME_SPEC §6 A settling suspension) what it holds up by height: HELD_SAMPLES shares of its condensed
	// height from its floor up, each the held-up solids there over theirs mixed through it (their mean); none: mixed
	// through
	static constexpr int HELD_SAMPLES = 64;
	std::vector<float> held_by_height;
	// (Stage 513, GAME_SPEC §6 Sizes settling) where what it holds up is of several sizes, some falling alone: each size's
	// solid, cm^3 and how many grains (none: its solids', as they are); and the share of their cross-section that its flocs
	// hold (else fine_share, by volume)
	struct Held {
		std::string species;
		double cm3 = 0.0, grains = 0.0;
	};
	std::vector<Held> held_sizes;
	double flocs_shade = -1.0;
	// (Stage 522, GAME_SPEC §6 Sizes settling) the mark its sinking solids' cloud stands to, mL of its contents from its floor:
	// where what is held up is half as thick as it is at the cloud's foot (its front; a blurred top's middle); all of it down,
	// its sediment's level; and as its scale or marks read it (-1: no solids that settle, or no liquid)
	double cloud_ml = -1.0;
	std::optional<double> read_cloud_ml;
	// (Stage 560) of liquids that do not mix, the mark the lowest stands clear up to, mL of its contents from its floor: its
	// boundary with the next, or with a cloud of their drops; and as its scale or marks read it (-1: one liquid)
	double boundary_ml = -1.0;
	std::optional<double> read_boundary_ml;
	// (Stage 560, GAME_SPEC §6 Drops, §13 Shaken by hand) the power a hand shaking it gives its liquid, W/kg (0: not shaken);
	// and where two of its liquids are drops of one in the other: which of its layers is, what it holds of each, its drops
	// (the lesser liquid's: rising where that is the lighter), what its front has gathered at their own liquid's boundary and
	// the size they have grown to there, and how much liquid stands clear under and over it. None: no drops
	double shaken_w_kg = 0.0;
	bool shut = false; // a stopper in its mouth or its cap screwed on: it can be shaken
	struct Drops {
		int layer = 0;
		double light_ml = 0.0, dense_ml = 0.0;
		bool rising = true;
		double drop_mm = 0.0, share = 0.0, front_mm_s = 0.0; // as they were shaken, and how fast their front moves
		double packed_ml = 0.0, packed_mm = 0.0;
		double under_ml = 0.0, over_ml = 0.0;
		double light_n = 0.0, dense_n = 0.0; // each liquid's refractive index at 589 nm, its species' mean by volume (0: none known)
		double ml() const { return light_ml + dense_ml; }
	};
	std::optional<Drops> drops;
	// (Stage 485, GAME_SPEC §6 Floating and banding) its rising solids alike: held up by height (HELD_SAMPLES, from its
	// floor up, over theirs mixed through; none: mixed through or none held up), and what lies of them in its cream
	// under its surface as it stands, mL (0: none), and the share of that bulk they fill
	std::vector<float> rise_by_height;
	double cream_ml = 0.0, cream_share = 0.5;
	// and where each set rests, its band, a share of its condensed bulk from its floor: its rising solids' cream's top
	// (1: its surface, or the interface over the layer it floats in; 0: none) and its sinking solids' bed's foot (0: its
	// floor, or the interface under the layer it sinks to)
	double cream_top = 0.0, bed_base = 0.0;
	// (Stage 468, GAME_SPEC §6 Its field) its column's field: at its liquid's surface, m/s^2, and its rise a metre deeper,
	// 1/s^2 (a centrifuge's on a tube it holds; else g and none)
	double field = chem::STANDARD_GRAVITY, field_gradient = 0.0;
	// (zone settling) the share of its bulk what lies in it fills (a sludge's; a heap's packing where none: 0.5)
	double bed_share = 0.5;
	double pores_ml = 0.0; // (Stage 773) the liquid its solids' pores hold, drained (GAME_SPEC §11 A wet solid holds its liquid)
	// (Stage 1689, GAME_SPEC §13 `tip`) the liquid that stands free, mL: what neither its solids' pores nor a filter's paper keep
	// wet (`free_liquid_m3`); over `SLURRY_FREE_ML` with a solid of grains (SETTLING_GRAINS or more, not a lump) in it, it is a
	// slurry: a hand tips pieces, not grains in liquid (`slurry_of`: the lab's verdict, the one the screen offers its chip by)
	static constexpr double SLURRY_FREE_ML = 0.1; // (a drop or two, as `residue_only`'s: Stage 773)
	double loose_ml = 0.0;
	bool slurry = false;
	// (Stage 554) what rests in it has grown into one piece: it neither pours nor slumps
	bool block = false;
	// (Stage 661) and it has let go of its glass, melted at its faces: one free piece, afloat where its liquid bears it
	bool let_go = false;
	// how much of a heap's slope what rests in it keeps: all of it at a heap's packing, none once it is a block (what filled
	// its pores did so to its liquid's surface, level)
	double heaps() const;
	// (Stage 473, GAME_SPEC §11 A sediment as strata) what lies, as it arrived, from its floor up: each its solids' volume
	// (cm^3), where its pile's top stands along the level line across the vessel (-1 to 1: 0 its middle), its slope (0:
	// level, a sludge), and whether it rained (spread over the floor) or fell at a point (a tip, or dry)
	struct Stratum {
		double cm3 = 0.0, apex = 0.0, slope = 0.0;
		bool rain = false;
		std::vector<std::pair<std::string, double>> solids; // (Stage 476) each species' cm^3 in it
		// (Stage 500, GAME_SPEC §11 Each deposit its own packing) the share of its bulk they fill, their grains' mean diameter
		// (um, by volume), and whether it lies level (a sludge of flocs, which flows; its slope none)
		double share = 0.5, grain_um = 0.0;
		bool level = false;
		std::vector<double> grains; // (and how many grains of each of its solids, as `solids` lists them)
	};
	std::vector<Stratum> strata;
	// (Stage 485, GAME_SPEC §6 Floating and banding) what lies of its solids off its floor, cm^3 of their own (0: none; its
	// sediment is then all its solids but what is held up), and each place it lies at: its span as it stands, gaps and all
	// (mL of its contents from its floor: hanging under the surface or an interface, or lying on one), its solids (each
	// species' cm^3 there), from the lowest up; and the share of what is held up that rises
	struct Slab {
		double from_ml = 0.0, to_ml = 0.0;
		std::vector<std::pair<std::string, double>> solids;
		// (Stage 645) floating at its surface, the heap it stood as on its floor: where its grains arrived (-1 to 1 across
		// its room), the steepest it stands (tan; 0: level, a slab as before)
		double apex = 0.0, slope = 0.0;
	};
	double off_ml = 0.0, rise_held = 0.0;
	std::vector<Slab> slabs;
	// (Stage 645, GAME_SPEC §11 What floats) what of its solids floats over its liquid's surface, cm^3 of their own: each
	// place floating at its surface is under it by its solids' weight over what their volume of its liquid weighs
	// (Archimedes), the rest over it. Its liquid's surface stands as its liquid and what is under it hold
	double over_ml = 0.0;
	// (Stage 701, GAME_SPEC §11 A heap that goes) the picture's alone: what of its floor's heap has gone since the picture
	// before (melted, dissolved) and is drawn yet, cm^3 of its own, so the heap's height falls by no more than SM1's reach a
	// picture; and its solids as they were last drawn (their colour). In no reading, no condition and no other part of it
	double going_ml = 0.0;
	std::vector<SubstanceView> going;
	// what lies on its floor, cm^3 of its own
	double sediment_ml() const {
		if (!(off_ml > 0.0)) {
			return (1.0 - (liquid_ml > 0.0 ? std::min(std::max(suspended, 0.0), 1.0) : 0.0)) * solid_ml;
		}
		double cm3 = 0.0;
		for (const Stratum &s : strata) {
			cm3 += s.cm3;
		}
		return cm3;
	}
	// (Stage 475, GAME_SPEC §13 To a mark) its settled solids as they stand, their gaps and all, mL: a heap's at its
	// packing, a sludge's looser (as the picture draws its bed); and what it holds as a hand pours it, its liquids and
	// its solids as they stand: its liquid and its solids' own volume, or its bed and what its liquid holds up where
	// the bed stands higher (a dry powder's gaps hold air, a wet one's its liquid). With no solids, its liquid's.
	double bed_ml() const {
		return solid_ml > 0.0 && bed_share > 0.0 ? (off_ml > 0.0 ? sediment_ml() : (1.0 - std::min(std::max(suspended, 0.0), 1.0)) * solid_ml) / bed_share : 0.0;
	}
	double held_ml() const {
		const double liquid = std::max(liquid_ml, 0.0);
		const double held = off_ml > 0.0 ? solid_ml - sediment_ml() : std::min(std::max(suspended, 0.0), 1.0) * solid_ml;
		return solid_ml > 0.0 ? std::max(liquid + solid_ml, bed_ml() + held) : liquid;
	}
	// (Stage 165, GAME_SPEC §11, lab/surface.hpp) its liquid's surface's: its capillary length (cm; 0: none), and the
	// cosines of its angles of contact with glass it has wetted and with dry glass
	double capillary_cm = 0.0, wall_cos = 1.0, dry_cos = 1.0;
	// (Stage 174) and its viscous length, mu^2 / (rho gamma), cm: with its capillary length, what a stream of it needs
	// to know where it breaks (its Ohnesorge number at a width D is the root of this over D)
	double viscous_cm = 0.0;
	bool submitted = false;
	int slot = 0; // in the outbox: its slot, 1 to 6 (§13.5)
	bool clamped = false; // (Stage 1199) clamped to the bench: never lifted or moved
	bool in_hand = false; // (Stage 1559) in the person's hand: lifted, not yet set down
	// (Stage 1888, 1952) carrying it three seconds, dressed as the person is, would take a hundredth or more of a bar: by its heat, or by
	// the corrosive liquid in it (never told of a secret vessel's)
	bool burns_bare = false, corrodes_bare = false;
	bool burns_ungeared = false, corrodes_ungeared = false; // (Stage 1952) and were nothing worn: what the gear on is keeping from a bar
	std::string lifted_from; // (Stage 1803) while it is in the hand: the vessel it was lifted out of, which a step's `place` and `stands_in` go on reading until it is put down
	bool hazard_hold = false; // (Stage 1708) it has had a hazardous hold (hot or corrosive); hold_unguarded: the worn pieces it asked and missed
	std::vector<std::string> hold_unguarded;
	bool burst = false; // a balloon, burst; a vessel, broken (its glass burst, Stage 28)
	// (Stage 714, GAME_SPEC §6 "Glass that cracks") its glass's thermal stress over its strength; cracked, where (cm over
	// its base: 0 its floor) and how far its crack has grown across the screen's 0.3 s (0 to 1)
	double strain = 0.0;
	bool cracked = false;
	double crack_cm = 0.0, crack_grown = 0.0;
	// pressure (GAME_SPEC §13, Stage 28): its own (an open one's the room's), kPa; sealed (no way out for its gas);
	// an upright bottle's screw cap on; what it gives way at, sealed (its stopper's hold over its neck, or its
	// glass's), kPa; a stopper's hold, N
	double pressure_kpa = 101.325;
	bool sealed = false, screwed = false;
	// (Stage 101) a bell jar (its stopcock shut: `screwed`) and its pump running
	bool chamber = false, pumping = false;
	double gives_way_kpa = 0.0;
	double hold_n = 0.0;
	double lid_mm = 0.0; // (Stage 111) a stopper that is a lid: the widest mouth it rests on, mm
	double valve = 0.0; // a burner
	double air = 0.0; // (Stage 523) a burner's air's opening: its collar's where it is set (`collared`), else its valve's
	bool collared = false;
	bool struck_back = false, blown_out = false; // (Stage 531) a Bunsen's, its gas on: its flame down its barrel; none, its gas going unburnt into the room
	// (Stage 608) a gas burner's flame-failure device: fitted; its button held; its thermocouple holding its valve open; its
	// gas shut by it (neither); its thermocouple's tip, C
	bool safety = false, button_held = false, safety_holds = false, gas_shut = false;
	double tip_c = 0.0;
	std::vector<std::pair<std::string, double>> flame_load; // (Stage 82) a burner: the metals in its flame (symbol, mol)
	std::vector<std::pair<std::string, double>> flame_bead; // (Stage 1575) and a dipped loop's in it, not yet in its flame (the same)
	std::string lamp; // (Stage 85) a discharge lamp's gas: a burner that heats nothing, its valve its power
	bool oven = false; // (Stage 85) a drying oven: a burner with no flame, at 110 C
	// (Stage 124) a spirit burner: its flame lit (its zone above its fuel's autoignition, its cap off), its cap on, a match
	// burning at its wick; its contents its bottle's and its wick's; `celsius` its flame's zone's
	bool spirit = false, lit = false, capped = false, striking = false;
	bool flame_shows() const { return lit || (valve > 0.0 && !struck_back && !blown_out && !starved && !gas_shut); } // (Stage 531) a burner's, over its mouth (a lamp's its glow)
	double celsius = 0.0;
	double burning = 0.0; // (Stage 313) a spirit burner: what it burnt over the last step, a share of its wick's rate (its flame's size)
	// (Stage 302, GAME_SPEC §13.20 Where the heat went) a spirit burner's account since it was made, kJ: what its burning
	// released (the table's, to steam), what went into the vessel over it, what its plume took to the air, its light to the room
	double released_kj = 0.0, vessel_kj = 0.0, plume_kj = 0.0, light_kj = 0.0;
	bool gas = false; // (Stage 514) a Bunsen that burns its gas: that account its own too
	// (Stage 1152) a burner whose zone burned nothing over the lab's last step, as one lit on a stopped clock has not yet:
	// its `celsius` is then no flame's
	bool unburnt = false;
	// (Stage 565) its make ("": a Bunsen on a main; "cartridge"), and a cartridge's can: its temperature, its pressure, kPa,
	// and the liquid fuel left in it, g
	std::string make;
	double can_c = 0.0, can_kpa = 0.0, fuel_left_g = 0.0;
	// (Stage 565) the valve a cartridge's flame is drawn at: the one whose gas, at its rated pressure, is what its can
	// gives now (its flame smaller as its can cools); `starved`, under half its least: no flame
	double flame_valve = 0.0;
	bool starved = false;
	// (Stage 587) a spirit burner's fuel (its liquid's id) and its wick out of its collar, mm; its `make` its fuel's
	// (ethanol's: none); its `valve` its wick's place between its least and its most
	std::string fuel, spirit_kind; // (its flame's field: "spirit", or "spirit_" its fuel)
	double wick_mm = 0.0;
	// (Stage 514) what its flame shines at, C: a Bunsen's own (its `celsius` as its bench gives it, 1927: its hottest part's,
	// whatever its valve and whether the clock has run since it was lit); another burner's its `celsius`
	double flame_c = 0.0;
	// (Stage 319, GAME_SPEC §12.5 Heat shimmer) a burner's heat over the last step, W: what went into the vessel over it;
	// a spirit burner's what its burning released and what its plume carried to the room's air (what its shimmer carries)
	double vessel_w = 0.0, released_w = 0.0, plume_w = 0.0;
	double gas_mol_s = 0.0; // (Stage 769) a gas burner's gas through its valve, mol/s (burning or not): what its hiss is
	// (Stage 380, GAME_SPEC §12.5 Heat shimmer) a vessel's outside over the last step: what its sides and its floor's base
	// gave the room's air by convection, W (its rings' loss to the room less what they radiated; a cold one's negative),
	// and its sides' mean temperature, K (0: none known)
	double outside_air_w = 0.0, floor_air_w = 0.0, outside_k = 0.0;
	// its liquid's pH (GAME_SPEC §9, Stage 43): -log10 a(H+); none without a liquid
	std::optional<double> ph;
	// (Stage 246) a dry supply's (in the cabinet, no liquid): the pH of 1 g of it in 100 g of water at 25 C (a supplier's
	// sheet's 10 g/L), what its cabinet's tab is of (lab/themes.hpp); none for any other, or where nothing dissolves
	std::optional<double> ph_in_water;
	// its liquid's conductivity (GAME_SPEC §10, Stage 65), uS/cm at its temperature; none without a liquid
	std::optional<double> us_cm;
	// boiling's bubbles (GAME_SPEC §11, Stage 45), derived from the last step, not state: its floor's boundary
	// layer's temperature, and the boiling point there; bubbles of steam leaving it, and whether they reach the
	// surface; how high bubbles reach over the floor, cm (the liquid's depth where they reach the surface; a
	// reaction's gas reaches it); a steam bubble's size as it leaves, mm; the liquid's depth, cm; what the optical
	// pass reads: the steam bubbles' extinction a cm at the floor, falling as (1 - z / end)^exponent to where they
	// end (bubbles_end_cm over the floor), and a reaction's gas's, the same at every height
	double floor_c = 0.0, floor_boils_c = 0.0;
	bool boiling = false, bubbles_surface = false;
	double bubbles_cm = 0.0, bubble_mm = 0.0, depth_cm = 0.0;
	double bubble_extinction = 0.0, bubble_exponent = 0.0, bubbles_end_cm = 0.0, gas_extinction = 0.0;
	// (Stage 159) the plume of the gas an electrode makes in it: its extinction a centimetre, the rod it rises about, its
	// radius and the height over the floor it rises from (cm)
	double plume_extinction = 0.0, plume_radius_cm = 0.0, plume_foot_cm = 0.0;
	std::string plume_rod;
	// (Stage 233, GAME_SPEC §11 Bubbles as a texture) what the picture draws each bubble by: the steam bubbles' number a
	// cubic centimetre at the floor, their radius there (cm) and their rise (cm/s); a reaction's gas's, and the plume's
	// number (its bubbles the gas's size and rise: the same departure in the same liquid)
	double bubble_number = 0.0, bubble_radius_cm = 0.0, bubble_rise_cm_s = 0.0;
	double gas_number = 0.0, gas_radius_cm = 0.0, gas_rise_cm_s = 0.0, plume_number = 0.0;
	// (Stage 715, GAME_SPEC §13.22) what its sound is made of: the steam bubbles leaving the floor a second, a reaction's
	// gas's bubbles a second (an electrode's plume's among them), and the plume's own size; the liquid's density
	// (kg/m^3), its kinematic viscosity (m^2/s), the pressure over it, and that pressure less the bulk's own vapour
	// pressure (Pa: what crushes a steam bubble that leaves the floor's hot layer)
	double steam_per_s = 0.0, gas_per_s = 0.0, plume_per_s = 0.0, plume_bubble_cm = 0.0;
	double liquid_kg_m3 = 0.0, liquid_nu = 0.0, liquid_pa = 0.0, subcooled_pa = 0.0;
	// (Stage 733) how far its bulk is under the boiling point at its surface (K), and its steam's share of the liquid's
	// volume over its depth (the floor's share as it falls to where the bubbles end)
	double subcooled_k = 0.0, steam_void = 0.0;
	// (Stage 369, GAME_SPEC §11 Steam over a mouth) what its open mouth sends out into the room, derived from the state
	// (the step's exchange at the mouth's law, and what its last step's settling drove out), not state: each liquid's
	// vapour, the heat its gases carry and their lightness; what the picture draws its steam by (none: no vapour leaves)
	cloud::Source cloud;
	// (Stage 79) a gas syringe: what its scale reads (mL over its plunger fully in, the truth) and its last mark; its
	// plunger held by a hand toward `plunger_target_ml`, or free; the hand's force, N (outward); the syringe its nozzle
	// is joined to by a tube (index)
	bool syringe = false, plunger_held = false;
	bool plunger_hand = false, plunger_locked = false; // a hand on it; its lock on (it holds where the hand leaves it)
	double plunger_ml = 0.0, plunger_most_ml = 0.0, plunger_target_ml = 0.0, plunger_force_n = 0.0;
	int tube = -1;
	// (Stage 100) a thermometer of mercury in glass: what it reads on its scale, C (its thread's end between its two
	// marks: the truth of where the thread stands), and its thread's end, cm up its stem
	bool thermometer = false;
	double reads_c = 0.0, thread_cm = 0.0;
	double volume_ml = 0.0; // a vessel's own
	double capacity_ml = 0.0; // a balloon's
	double wall_mm = 0.0; // a vessel's wall, how thick: what is seen through it bends by it (§12.3)
	double floor_mm = 0.0; // and its floor, glass all through: seen from the side it bends as a rod does
	std::string glassware; // a vessel made to a standard (§12.3, Stage 24): its kind (lab/glassware.hpp), or none
	double nominal_ml = 0.0; // its nominal capacity: its name, and how large it is drawn
	double gas_ml = 0.0;
	double condensed_ml = 0.0;
	// (Stage 71) a vessel standing in another: that one's id; a vessel with others standing in it: what they displace
	// under its surface, mL (its level stands as its contents' and this together would in it alone)
	std::string stands_in;
	double displaced_ml = 0.0;
	double held_cm = 0.0; // (Stage 1752) and how far over that one's inside floor it is held, cm (0: it stands on it)
	double wall_g = 0.0; // (Stage 812) its wall's glass (its rings'), g; (Stage 959) a stopper's own mass
	// (Stage 768, GAME_SPEC §11 Boiling over) the room its boiling liquid's vapour takes in it, mL: drawn as its liquid
	// is, its level as high as its liquid and this together would stand
	double swell_ml = 0.0;
	// (Stage 881, GAME_SPEC §11 Foam) the foam its soap holds up on its boiling liquid, mL: the top of what swell_ml raises
	// its liquid to, drawn white
	double foam_ml = 0.0;
	double liquid_ml = 0.0;
	double solid_ml = 0.0; // its solids, not its wall: what rests on its floor (Stage 26: not what is condensed less what is liquid, which counts a solute's volume as solid)
	double solutes_mixing_ml = 0.0, liquids_mixing_ml = 0.0; // (Stages 460, 558) as a layer's (LayerView), the whole of it
	std::vector<SubstanceView> contents;
	// a vessel's column while it is layered (Stage 47), from the top down (its own cell's liquid first); empty while
	// it is mixed. `contents` and the rest are the whole column's.
	std::vector<LayerView> layers;
	// (Stage 208) while it is layered and pours or drains: the layer its lip or its outlet takes from (what stands out
	// over the lip or hangs at the tip is of it); empty (no liquid) otherwise: its liquid as a whole
	LayerView leaving;
	// (Stage 112, GAME_SPEC §6, Side by side) a vessel split into a left and a right column: the left's share of the
	// cross-section (0: one column); `layers` then its left's and `layers_right` its right's, each from its top's
	// surface film (over both) down
	double split = 0.0;
	double divider_mm = 0.0; // a porous divider between them, its thickness (0: none)
	// (Stage 716, GAME_SPEC §11 What comes in) What lands in it from a stream, for the screen's streak: all that has landed
	// in it since the lab was made or loaded (mL: it only grows), the item it last came from (its id; empty: none), and
	// the time its liquid takes to blend what lands (Stage 697's law, s; 0: never): by its stirrer as it turns now
	// (`blend_s`), and by the last landing's own power, with the stream's width as its stirrer's (`landing_blend_s`)
	double landed_ml = 0.0, blend_s = 0.0, landing_blend_s = 0.0;
	double landed_cm = 0.0; // the stream's width as it last landed (cm: its flow over its speed)
	std::string landed_from;
	// (Stage 716, GAME_SPEC §13.4) and what a drop's plume is solved by, as the last landed: whether it came as drops (a
	// stream's plume is the next stage's: none), each drop's volume (mL: its tip's), its speed as it lands (m/s), its
	// weight in the liquid it lands in (g (rho_drop - rho) / rho, m/s^2: under nought it rises), that liquid's kinematic
	// viscosity (m^2/s) and its depth under where it lands (cm)
	bool landed_drops = false;
	// (Stage 1146) whether the two liquids do not mix (the kernel's: taken together they stand as two): no plume, a bead's
	// stage's to draw
	bool landed_apart = false;
	double landed_drop_ml = 0.0, landed_m_s = 0.0, landed_g = 0.0, landed_nu = 0.0, liquid_cm = 0.0;
	// and the plumes as the screen draws them (the lab's view leaves it empty): each band's column along a line of sight
	// (cm) on a grid across the vessel and down its liquid ([z][x][band], `nx` across from `left_cm` of its axis, `nz`
	// down from its surface, each `cell_cm` by `cell_h_cm`), and the lab's mixes at PLUME_SHARES of what lands (none: no
	// plume); `half_cm` the vessel's inside half width at its liquid's middle (the chord a ray crosses it by)
	struct Plume {
		int nx = 0, nz = 0;
		double left_cm = 0.0, cell_cm = 0.0, cell_h_cm = 0.0, half_cm = 0.0;
		double top_cm = 0.0; // (Stage 1190) how far under the level its grid begins: where its drops met a stirred surface
		std::vector<float> columns;
		std::vector<LayerView> mixes;
	};
	Plume plume;
	bool split_held = false; // (Stage 758) its sides held apart (a partition stands: nothing runs across)
	// the gradient across their boundary: its profile's scale, 2 sqrt(D age) (its error function's argument's unit;
	// 0: none, a sharp step), and the share of the difference across it that falls in the left's liquid and in the
	// right's (each a half with no divider; the rest across the divider's slab)
	double across_mm = 0.0, across_left = 0.5, across_right = 0.5;
	std::vector<LayerView> layers_right;
	// its wall's temperatures (Stage 53), °C: its floor first, then its rings up to its brim; empty for a vessel whose
	// wall is in its own cell (one made as no glassware)
	std::vector<double> wall_c;
	// (Stage 591, GAME_SPEC §6 "The wall") where its wall's glass is split, cm over its base: its wet wall under it, its dry
	// over it (wall_c's three: floor, wet, dry); 0: no wall of its own
	double wall_split_cm = 0.0;
	// (Stage 591) and its glass's temperature up its height, from its profile: (cm over its base, °C), its floor's first,
	// then its wall's from its floor's top to its brim (empty: its wall worked out by its cells alone, wall_c's)
	std::vector<std::pair<double, double>> wall_profile;
	static constexpr size_t PROFILE_SAMPLES = 23;
	// (Stage 425, GAME_SPEC §11 "Deposits") what its rings hold besides their glass, a vapour's deposit: each ring's (as
	// wall_c's, the floor first) of each solid, mol; none where they hold none
	struct Deposit {
		size_t ring = 0;
		std::string species;
		double mol = 0.0;
		double cm3 = 0.0; // its crystals' volume (cm^3: the solid's own molar volume)
		bool outside = false; // on its outside: the gas of the vessel it stands in deposits on that ring, not its own
		// (Stage 441) a liquid's (dew): drops, not crystals, meeting the glass at this angle's cosine
		bool liquid = false;
		double cos_theta = 1.0;
		// (Stage 591, GAME_SPEC §6 "The wall") its mol at each of its wall's knots (walls::knots_of: walls::KNOTS, from
		// the floor's top up), where on its glass it lies; empty on the floor
		std::vector<double> knots = {};
	};
	std::vector<Deposit> deposits;
	// (Stage 538, GAME_SPEC §11 "Soot") the soot a flame laid on each ring's outside, mg (as wall_c's, the floor first);
	// empty where it holds none
	std::vector<double> soot_mg;
	// (Stage 591) and at each of its wall's knots, mg (as Deposit::knots: where on its wet and dry walls it lies)
	std::vector<double> soot_knots_mg;
	std::map<std::string, bool> knobs; // (Stage 269, GAME_SPEC §13.19) its own knobs, over its bench's
	Part part; // a signal part (§13.3): its settings and state
	// a spectral viewer (§13, Stage 42): where its probe is fixed: on an item or a part (probe_on, its id), at
	// (probe_u, probe_v) of it in its own frame (0 to 1 across and down its rectangle, upright); on the room
	// (probe_room), at (probe_u, probe_v) in the bench's squares from its top-left corner; else in its holder
	std::string probe_on;
	bool probe_room = false;
	double probe_u = 0.0, probe_v = 0.0;
	ThermalSettings thermal; // a thermal camera's (Stage 48)
	// readings (GAME_SPEC §13, Readings; Stage 50): a vessel's label; its thermometer's reading, its pH meter's (with
	// a liquid), its marks' (on glassware with marks, which are `marks_ml` apart), each the truth with its instrument's
	// offset, to its resolution
	std::string label;
	std::string second_label; // (Stage 1170) the player's own, on any vessel
	std::vector<VesselLabel> labels; // (Stage 1245) its declared labels, in order
	// (Stage 1292) what it held as the bench was opened, its species, formulas, phases, moles and masses; empty but for a
	// vessel with a mystery label
	std::vector<SubstanceView> started;
	std::optional<double> read_c, read_ph, read_ml, read_kpa; // (read_kpa: its gauge, Stage 54)
	double read_lag_k = 0.0; // (Stage 111) how far its thermometer still lags what it follows, K (by the truth: none)
	std::optional<double> read_us_cm; // its conductivity meter's (Stage 65)
	// (Stage 405, GAME_SPEC §13.19 "The readings' knobs") its readings to every digit (I1b off), its instruments without
	// their offsets (I1a off), its glass's marks and scale true (I1d off): its stated uncertainty's parts nought, the
	// screen's digits more
	bool read_exact = false, read_true = false, glass_true = false;
	double marks_ml = 0.0;
	// volumetric glass (Stage 52): its class A tolerance and its scale's divisions, mL; a mark's true volume (a pipette's,
	// a volumetric flask's); a burette's reading down from its zero line, the truth (`read_ml` the instrument's)
	double tolerance_ml = 0.0, graduation_ml = 0.0;
	bool classed = true; // (Stage 1631) its tolerance is a class's (the readout says "class A"); false: a design row's
	std::optional<double> mark_ml, scale_ml;
	// (Stage 345, GAME_SPEC §12.3, A vessel's print) its print's scale: a value printed on it stands at its true volume
	// over this, as its readings by its marks have it (its marks' error, its class's tolerance, from the seed); 1: true
	double print_scale = 1.0;
	// a balance (Stage 50): its model and what it states; its load's conventional mass (what I1 holds its display
	// to), its tare; its display (none: off the bench), and whether its load is past its capacity
	std::string model;
	double readability_g = 0.0, capacity_g = 0.0, linearity_g = 0.0;
	double gross_g = 0.0, tare_g = 0.0;
	// (Stage 1460, the density jar) the reading of the vessel on its pan by its marks as it was tared, mL (none: it was
	// tared with none, or another stands there now): what went in since raised its level by its reading less this
	std::optional<double> tare_ml;
	std::optional<double> display_g;
	std::optional<double> volts; // (Stage 110) a multimeter's display, V (none: a lead of its off); (Stage 151) a supply's
	std::optional<double> amps; // (Stage 151) a multimeter's display on its mA input, A (none: not on it); a supply's
	double set_volts = 0.0, set_amps = 0.0; // (Stage 151) a supply's settings
	double ohms = 0.0; // (Stage 140) a resistor's
	std::string material; // (Stage 110) an electrode's
	// a spectrophotometer (Stage 55): the wavelength set, nm; whether it has a blank and the wavelength it was taken at;
	// what it reads (none without a blank, or past its range: `overload`)
	double nm = 0.0, blank_nm = 0.0;
	bool blanked = false;
	std::optional<double> absorbance;
	std::optional<double> holder_c; // its cell holder's set temperature, C (Stage 56); none: off
	bool overload = false;
	// (Stage 468, GAME_SPEC §13 centrifuge) a centrifuge: its lid; its rotor's speed now (rpm) and the force at its tubes'
	// tip (x g); its speed set and its timer (s; 0: continuous), the seconds left of its run (none: continuous, or still);
	// whether its rotor turns, whether it shakes (out of balance by over its shaking's grams while it turns), whether its
	// drive cut out; its load's imbalance, g
	struct Spin {
		bool lid_open = true, turning = false, shaking = false, tripped = false;
		double rpm = 0.0, rcf = 0.0, set_rpm = 0.0, timer_s = 0.0, imbalance_g = 0.0;
		std::optional<double> left_s, chamber_c; // (Stage 508: an ultracentrifuge's chamber, as it is set)
	} spin;
	// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge) its scan: the absorbance at each of its radii (scan::radii; under
	// nought: no liquid there; empty: its rotor too slow, or no cell in its first place), its cursor's radius, and the
	// boundary read of it. Its wavelength is `nm`, what its cursor reads `absorbance`
	struct Scan {
		std::vector<double> a;
		double mm = 0.0;
		std::optional<double> front_mm, spread_mm;
		std::vector<uint32_t> seen; // its colour by daylight through its windows, over each third radius (0xRRGGBBAA; nought: no liquid)
	} scan;
	// (Stage 474, GAME_SPEC §13 refractometer, density meter) what an instrument's own cell holds, mL (its liquid and its
	// solids), and what it reads: a refractometer its nD, a density meter its g/cm3 and its temperature (none: too little
	// of it, or out of its range)
	struct Sample {
		double ml = 0.0;
		std::optional<double> nd, g_cm3, celsius;
	} sample;
	// (Stage 288, GAME_SPEC §13.18) a vessel's liquid as light crosses it at the middle of what it holds: the absorbance
	// at each nanometre from 380 to 780 (empty: no liquid there); the path, cm; its peak (the first nanometre of the
	// most) and the absorbance there; the CIE L* of daylight through it. Derived: no save or digest holds it.
	std::vector<double> spectrum;
	double path_cm = 0.0, peak_a = 0.0, lightness = 0.0;
	int peak_nm = 0;
	// (Stage 1165, GAME_SPEC §13.24) its net processes over the last lab second (running or not), by their first reaction
	// in the simulation's order; the heat all its reactions give now, W (positive: it warms), of those whose heat is known
	// (`reactions_w_known`: all); and the net change its cells' reaction extents made of each species, mol/s (RS1)
	std::vector<ReactionSign> reactions;
	double reactions_w = 0.0;
	bool reactions_w_known = true;
	std::vector<ReactionSign::Change> reacted;
	std::vector<ReactionSign::Change> untold; // (Stage 1531) the changes of the signs not told (RS1 adds them back)
	double untold_w = 0.0; // (Stage 1531) and their watts (known heats), so the signs' watts and these are `reactions_w`
	// (Stage 148) the species table of the lab that made it (lab/tables.hpp); none: made by hand, read by the built-in
	// one. Not state: no save, digest or export holds it.
	const chem::SpeciesTable *table = nullptr;
};

// (Stage 1810) what a vessel weighs as it is set down, g: its wall and what is in it, the wall once (its contents' rows list it too)
double set_down_g(const ItemView &v);

// (Stage 591, GAME_SPEC §18 WP2) what lies on a wall adds up: each deposit on its wet or dry wall has its mol at each of
// its wall's knots, none under nought, summed to its mol (to a billionth), and none at a knot its own cell does not own
// (its wet wall's under its split, its dry wall's over it). "" where it holds; else what fails
std::string check_WP2(const ItemView &v);
// (Stage 1165, GAME_SPEC §18 RS1) a vessel's signs add up: their net changes, summed species by species, are the net
// change its cells' reaction extents made over the same lab second (`reacted`), to a billionth of the largest. "" where
// it holds; else what fails
std::string check_RS1(const ItemView &v);
// (Stage 1531, GAME_SPEC §18 RS3) a sign tells one reaction: no term on both sides of its equation (a spectator, a species
// that does not change), no coefficient over ReactionSign::MOST_COEFFICIENT, no doubled hydrogen ("HHCO3"), (Stage 1633) no
// formula the table spells otherwise ("HCH3COO" for CH3COOH). "" where it holds; else what fails
std::string check_RS3(const ItemView &v);
// RS4 (Stage 1923): each sign uses up what it makes, by mass; empty: it holds
std::string check_RS4(const ItemView &v);
// (Stage 1633, §13.24) how the species table spells a compound a sign pairs from two ions: the formula of its neutral dissolved
// species made of those ions (by their masters and atoms: an isomer made of no ions is never one), else the pairing's own
// (cation first, hydrogens joined). `spelt_as_table` the same for a formula written (a loaded log's row, RS3's term): itself
// where the table has it, else the table's ionic species of its atoms. `respelt_equation` an equation's terms so. A table's
// spellings are made once (`spelling_builds` counts them, a test reads it)
std::string pairing_text(const chem::SpeciesTable &table, chem::SpeciesId cation, int64_t n_cation, chem::SpeciesId anion, int64_t n_anion);
std::string spelt_as_table(const chem::SpeciesTable &table, const std::string &formula);
std::string respelt_equation(const chem::SpeciesTable &table, const std::string &equation);
size_t spelling_builds();
// (Stage 661, GAME_SPEC §18 H4) a block is held where it froze until it melts: between two views of one vessel a step or
// more apart, a block is off its floor only once it has let go, and it lets go only where its solid fell (it melted at
// its faces). "" where it holds; else what fails
std::string check_H4(const ItemView &before, const ItemView &after);

// What the lab says happened (GAME_SPEC §13.4), at a level the player may
// silence: a detail, an event, a warning, a danger.
struct Notice {
	enum Level : int32_t { Detail = 0, Event = 1, Warning = 2, Danger = 3 };
	int64_t step = 0;
	int64_t ticks = 0; // (Stage 115) when, on the clock
	Level level = Detail;
	std::string item; // what it is about; "" for the lab itself
	std::string says;
	bool operator==(const Notice &) const = default;
};
// (Stage 180, GAME_SPEC §13) the commands a lab takes, by name, in the order of the command format's variants
std::vector<std::string> command_names();
const char *level_name(Notice::Level level); // "detail", "event", "warning", "danger"
bool level_of(std::string_view name, Notice::Level &level);
// (Stage 1029, GAME_SPEC §13 Notices) a notice told again of one item at one level in the same words, its figures aside (a
// beaker bumping time after time), folds into the one before: the latest, its words followed by how often (" (180 times)").
// `notice_kind`: its words with each figure as '#' and that count left off; `notice_times`: how often it has been told
std::string notice_kind(std::string_view says);
int notice_times(std::string_view says);

// A goal (GAME_SPEC §13.5): what should be handed in to a slot of the outbox,
// as terms on what is there; met while a slot holds an item and every term
// holds of it, measured live.
constexpr int OUTBOX_SLOTS = 6;
// The trash (GAME_SPEC §13, Stage 34): what `trash` puts away and `restore` brings back where it was, the
// newest first. It holds this many elements; one more, and the oldest leaves it for good: an item to the
// cabinet (what holds matter is never destroyed), a signal part scrapped.
constexpr int TRASH_MOST = 64;
struct GoalTerm {
	Quantity quantity; // no item: whatever is handed in to the slot
	Comparison comparison; // never "reaches": a goal is a state, not an event
	// (Stage 1227, GAME_SPEC §13.5 "A goal's progress") its quantity where it was first read, what its progress is
	// measured from (history: saved)
	bool started = false;
	double from = 0.0;
	// (Stage 1644, GAME_SPEC §13.5 "A safety goal") THE WORST ITS QUANTITY HAS READ while the bench has been open,
	// for the person's four bars alone (§13.24): a safety goal is judged by that and not by the reading of the
	// moment, so that a bar which fills again cannot pass a puzzle by standing still. -1: nothing read yet (history)
	double worst = -1.0;
	// (Stage 1758, the Judge's rule) for an upper limit on a SOLID: what has been PUT IN (every rise of the reading adds) and the
	// last reading; how far the solid has gone is (put - now) / (put - limit). -1: nothing read yet (history: saved)
	double put = -1.0;
	double seen = -1.0;
	bool operator==(const GoalTerm &) const = default;
};
// (Stage 1825, GAME_SPEC §13.5 "A sorting goal") vessels put in a rectangle of the bench by what they are, judged once: when as
// many of them stand in it as belong there. Each is known by its id, so by what it was, not by what was mixed into it since
struct GoalSort {
	std::string place; // the rectangle, a mark with a "size"; "": the goal is not one of these
	std::vector<std::string> of, right; // the vessels it counts, and those of them that belong there
	double left = 0.0; // a vessel holding under this share, by mass, of what it first held does not belong, whatever it was (Stage 1837: it counts, and is wrong)
	std::vector<double> first{}; // that liquid, mL, in `of`'s order (history: saved)
	bool judged = false; // for good, until the bench is begun again
	std::vector<std::string> in{}; // the vessels it was judged by
	std::vector<std::string> few{}; // (Stage 1837) those of `in` that had too little left
	std::vector<std::string> standing{}, low{}; // now: those that stand there, and those of them with too little left (derived)
	bool belongs(const std::string &id) const { return std::find(right.begin(), right.end(), id) != right.end(); }
	size_t good() const { return static_cast<size_t>(std::count_if(in.begin(), in.end(), [this](const std::string &id) { return fits(id); })); }
	bool fits(const std::string &id) const { return belongs(id) && std::find(few.begin(), few.end(), id) == few.end(); } // (Stage 1837) as it was judged
	bool passed() const { return judged && in.size() == right.size() && good() == right.size(); }
	bool operator==(const GoalSort &) const = default;
};
struct Goal {
	// (Stage 1644, GAME_SPEC §13.5) LOST FOR GOOD: a safety term whose bar's worst has fallen past what the goal asks,
	// and so can never be met again however long the bench stands. `lost_says` is the lab's own sentence for it, drawn
	// under the goal strip -- in one place, so the screen never words it differently from the lab (inbox q1793).
	bool lost = false;
	std::string lost_says;
	std::string open_says; // (Stage 1799) why it stands open while the thing is where it belongs: only the gear it was carried in was short; said under the strip in the open colour
	std::string id; // the bench's ("co2"), or "goal1" for the player's
	std::string name;
	// (Stage 1722, GAME_SPEC §13.5 "The goal list") the row's words in the goal list, at most 40 characters: an amount first, in g or mL of what the player
	// holds, then what must not be in it; "" where the name stands (a secret bench: an amount would tell)
	std::string label;
	int slot = 1; // 1 to 6
	bool game = false; // the bench's: locked
	// (Stage 1513, GAME_SPEC §13.5 "The goal strip"; PUZZLES.md §8) how the strip shows its way: "bar" (its progress),
	// "box" (open, not met or met, nothing between: a hand-in judged whole, whose partial would tell)
	std::string shown = "bar";
	std::vector<GoalTerm> terms;
	bool met = false; // now
	// (Stage 1169, GAME_SPEC §13.5; puzzle system 2) a bench vessel judged where it stands, not what a slot is handed (a
	// puzzle's jug, a tube held in its bath): "" for the slot's; the slot then shows the goal and takes no hand-in
	std::string item{};
	// (Stage 1169) met only once its terms have held this long without a break, on the lab's clock: 0, at once
	double for_s = 0.0;
	// (Stage 1802, GAME_SPEC §13.5 "A kept goal") declared by its bench: once met it stays met, though what met it has changed
	// or gone (copper burnt black, then dissolved); and whether it has been (history: saved). The bench begun again takes it back
	bool kept = false;
	bool reached = false;
	// (Stage 1829, GAME_SPEC §13.5 "A goal in its turn") the kept goal of its bench that must have been reached before this one
	// counts ("": none): until then it is not met and has no progress, whatever its terms read
	std::string after{};
	int64_t since = -1; // (Stage 1169) the clock's ticks since which its terms hold; -1 while they do not (history)
	// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench"; puzzle system 7) a spoil: a mistake its bench declares (the same
	// terms, item and time as a goal's), its hint, and whether it has spoilt the bench (once met, kept: history)
	std::string hint{};
	bool spoilt = false;
	// (Stage 1227, GAME_SPEC §13.5 "A goal's progress"; R-UI-4, the inbox's q1084 4(a): the lab computes it, the screen
	// draws it) how near it is, 0 to 1: 1 only when met; each term's way from where it was first read to its value, the
	// least of them; a held goal's half its terms', half its time held (derived each step from the terms' readings)
	// (Stage 1814) a goal of two or more terms: the geometric mean of its terms' shares; and those
	// shares, in the terms' order (none: a goal of one term, or nothing to read)
	double progress = 0.0;
	std::vector<double> shares{};
	GoalSort sort{}; // (Stage 1825) a sorting goal: no terms, no slot and no item
	bool operator==(const Goal &) const = default;
};

// (Stage 1758) an upper limit (at most, below) on a substance whose phase is solid by the kernel's own table: a solid that lies
// there is not gone yet (it can still dissolve, burn or be filtered off), so broken it has a way of its own: how much of what came in has gone (GoalTerm::put), not 0
inline bool solid_upper_limit(const chem::SpeciesTable &table, const GoalTerm &t) {
	if (t.comparison.op != Comparison::AtMost && t.comparison.op != Comparison::Below) {
		return false;
	}
	const chem::SpeciesId id = table.find(t.quantity.what);
	return table.has(id) && table.species(id).phase == chem::Phase::Solid;
}

// The notebook (GAME_SPEC §13, Stage 54): what was read and when. An entry is a moment's reading of a quantity, by its
// label; `instrument` when an instrument read it (by instruments), not the truth.
constexpr size_t NOTEBOOK_MOST = 2000; // the notebook keeps its last this many entries (Stage 54; an export states it, Stage 145)
struct NoteEntry {
	int64_t step = 0;
	int64_t ticks = 0; // (Stage 115) when, on the clock
	std::string label;
	Quantity quantity;
	double value = 0.0;
	std::string unit;
	bool instrument = false;
	// (Stage 1027, GAME_SPEC §13.2) an instrument that takes a sample (a balance, a spectrophotometer, a refractometer, a
	// density meter): the item whose sample it read ("": none). No value: nothing takes one, or a save before the stage
	std::optional<std::string> of{};
	bool operator==(const NoteEntry &) const = default;
};
// A logger: a quantity recorded every `every_s` seconds, next once the clock reaches `next` ticks (Stage 115; a step
// before)
struct NoteLogger {
	std::string label;
	Quantity quantity;
	double every_s = 1.0;
	int64_t next = 0;
	bool operator==(const NoteLogger &) const = default;
};

// (Stage 97, GAME_SPEC §13, Glass tubing) A tubing laid on the bench: its path's points (cm in the bench's plane: x
// from its left edge, z up from its lowest row's foot), its glass, each end (the vessel it is in, an index into the
// items, and its height over that vessel's floor; -1: open to the room; `rim_cm`: how far along the path from that
// end it leaves the vessel's mouth), its layer of the picture (0: the placed layer; 2 to 5: a tubing layer), and
// what lies in it: its slugs in order from its first end.
struct TubingView {
	struct End {
		int item = -1;
		double port_cm = 0.0, rim_cm = 0.0;
	};
	struct Slug {
		double to_cm = 0.0; // where it ends along the path
		bool liquid = false; // a liquid fills most of it
		double ml = 0.0, celsius = 0.0, kpa = 0.0;
		LayerView holds; // as a vessel's layer: its liquid, its solids, what it holds (no gas)
	};
	std::string id;
	std::vector<std::array<double, 2>> path;
	double bore_mm = 0.0, wall_mm = 0.0, bend_mm = 0.0, length_cm = 0.0;
	End a, b;
	int layer = 0;
	// (Stage 98) flexible tubing between two syringes' nozzles (indices into the items; none: -1): it hangs between
	// them by its length, and its ends are in no vessel
	bool flexible = false;
	int from = -1, to = -1;
	// (Stage 100) a thermometer's stem (`from`: its thermometer): no tubing to take off or to read by itself
	bool stem = false;
	double liquid_ml = 0.0;
	std::vector<Slug> slugs;
	// (Stage 100, GAME_SPEC §6: a liquid's end pulls) how its liquid stands: the length of liquid along it, cm; and,
	// where an end dips in a vessel (`dips`; its end a before its end b), the height of the far end of the liquid that
	// reaches from that end over the liquid's surface in the vessel, cm (under nought: under it; no liquid in it at
	// that end: its end's own height over the surface)
	double column_cm = 0.0, rise_cm = 0.0;
	bool dips = false;
	// (Stage 102, a U-tube manometer's reading) where one column of liquid has a surface toward each end (`headed`):
	// the height of its surface toward end b over its surface toward end a, cm
	double head_cm = 0.0;
	bool headed = false;
};

struct LabView {
	int64_t step = 0;
	int64_t ticks = 0; // (Stage 115) the clock
	int cols = 0, rows = 0; // the bench's grid, in squares
	bool conserved = true; // every total is what it was at the start
	// (Stage 1663, GAME_SPEC §13.26) what the lab HELD BACK of a command it took, in the player's words, while it is
	// held back ("" where nothing is): a command the lab accepts whose effect it then limits is otherwise silent on
	// the screen, since an Event notice is read only in the notebook's notices panel, which is shut. A refusal has
	// `message` and this is its other half: taken, but not in full. The screen shows it where a refusal's reason goes.
	std::string held_back;
	// (Stage 1713, GAME_SPEC §13) the last words said of the gear the person wore at a hazardous hold (a lift without it, a put-down
	// after), and how many such words the lab has said: the screen tells each once, by its notice line, where a Warning in the
	// notices panel is read by nobody. Not state.
	std::string person_said;
	uint64_t person_said_n = 0;
	double mass_g = 0.0;
	double energy_j = 0.0;
	// (Stage 1220, GAME_SPEC §13.24 "Safety") the person at the bench: their lungs' health and what the room's air is
	// worth, each 1 whole and 0 gone; `unsafe` either of them gone (the bench stops for it with the hood's stage)
	double lungs = 1.0, room_air = 1.0;
	// (Stage 1550) and the rest of them, each 1 whole and 0 gone, healing by the lungs' own law: their eyes, their
	// body, their hands. Nothing harms these three yet -- the gloves wait on the burn table (Stage 1551) and the
	// goggles and coat on the spill -- so they stand at 1 and a goal may already name them.
	double eyes = 1.0, body = 1.0, hands = 1.0;
	double caution = 1.0; // (Stage 1874) no injury: falls while what is held asks gear that is not worn, fills as they do
	// (Stage 1550) what they are wearing: goggles, lab_coat, gloves, gas_mask
	std::vector<std::string> worn;
	// (Stage 1550) and what this bench ASKS worn at a hazardous hold (Stage 1957: every piece can be worn on every bench,
	// whatever this says). Both lists are in their own order.
	std::vector<std::string> gear;
	bool unsafe = false;
	double room_celsius = 20.0; // the room's air (Stage 46: what the long-wave range sees as its light)
	// readings (GAME_SPEC §13, Readings; Stage 50): by instruments (the readout shows them, not what a vessel holds);
	// the seed they are drawn from; the room's air's density, kg/m^3 (what a balance's load displaces)
	bool instruments = false;
	uint64_t seed = 0;
	double air_kg_m3 = 0.0;
	// (Stage 1367, GAME_SPEC §13.24) the bench's "products_hidden": its reaction signs' panels name what each consumes and
	// show "?" for what forms (a puzzle's: the player finds out)
	bool products_hidden = false;
	// (Stage 441) what the room's air holds, mol of each gas (what its dew comes from)
	std::map<std::string, double> air_mol;
	Limits limits; // (Stage 214, GAME_SPEC §13.10) what the files it was opened from keep from view
	// (Stage 1170, R-LESSON-2) its vessels are secret now: the limit holds and its goals have not been met
	bool secret = false;
	// (Stage 1246) the latch: a secret bench once solved
	bool solved = false;
	// (Stage 214; Stage 1170: none while secret) whether the screen offers the debug panel
	bool debug_allowed() const { return limits.debug && !secret; }
	std::map<std::string, bool> knobs; // (Stage 269, GAME_SPEC §13.19) the bench's knobs: those off
	// (Stage 360, GAME_SPEC §13.19) the bench's areas: a rectangle of its squares each, its knobs over the bench's for
	// what stands in it; the later listed over one it overlaps
	struct AreaView {
		int col = 0, row = 0, w = 1, h = 1;
		std::map<std::string, bool> knobs;
	};
	std::vector<AreaView> areas;
	// (Stage 386, GAME_SPEC §7 "Instant and inert reactions") each reaction's law where it is set ("rated", "instant",
	// "inert"), by its id; and the reactions the simulation is given, each as it runs: its id, its law ("rated",
	// "instant" or "inert") and what "table" gives it again (its table's, K1's over it)
	std::map<std::string, std::string> laws;
	struct LawView {
		std::string id, law, table;
		bool rated = false; // (it has a rate in its table: rated is a law of its)
	};
	std::shared_ptr<const std::vector<LawView>> reaction_laws = std::make_shared<const std::vector<LawView>>(); // (Stage 525: shared by the views of a lab while they say the same)
	// the equipment, then the signal parts, in the order they were made (one restored from the trash comes last),
	// then the parts in the trash (Stage 34: place "trash"; with a circuit, what it holds, their `part.in` its id)
	std::vector<ItemView> items;
	// Supplies (GAME_SPEC §13, Stage 61): what the bench gives without a square, each a template no part of the room's
	// world, as it is when taken out (place "supplies"), in the bench's order; and how many copies each has had
	std::vector<ItemView> supplies;
	std::vector<int> copies;
	std::vector<TubingView> tubings; // (Stage 97) the glass tubing laid, in the order laid
	// (Stage 265, GAME_SPEC §11 The floor and its puddles) each puddle on the floor that holds anything: its id (its
	// cell's, "floor~N"), its centre along the bench (cm from the bench's left), its round and its thickness (cm) and
	// what it is made of; and each merge the screen draws still: the puddle they are (`into`, an index of `puddles`),
	// the time since (s) and each of the two as it was (where, its round and thickness, what it was made of)
	struct PuddleView {
		std::string id;
		double x_cm = 0.0, radius_cm = 0.0, thick_cm = 0.0;
		LayerView made;
	};
	std::vector<PuddleView> puddles;
	struct MergeView {
		int into = -1;
		double since_s = 0.0;
		PuddleView kept, gone;
	};
	std::vector<MergeView> merges;
	std::vector<std::pair<std::string, std::string>> leads; // (Stage 110) each lead's two terminals (an electrode's id, "meter.com")
	// the trash's elements, oldest first, as indices into `items`: the last is the newest, what `restore` brings
	// back; a circuit is one element, with what it holds
	std::vector<int> trash;
	std::vector<std::string> events; // "the balloon burst at 12.5 s"
	// signals (§13.3)
	std::vector<Wire> wires;
	std::vector<Rig> rigs; // in the order they were made
	std::vector<ControlSetting> controls; // every control's last setting, and who made it
	std::vector<std::string> ringing; // the alarms ringing
	std::vector<Notice> notices; // oldest first (the last 2000)
	std::vector<Goal> goals; // §13.5: in the order they were made, the bench's first
	std::vector<Goal> spoils; // (Stage 1209) the mistakes the bench declares, in its order (none: none)
	std::vector<NoteEntry> notebook; // (Stage 54) oldest first
	std::vector<NoteLogger> loggers;
	// (Stage 148) its lab's species table, as an ItemView's
	const chem::SpeciesTable *table = nullptr;
	// (Stage 302, GAME_SPEC §13.20) a pair's ideal lab's view, as the real lab's was made (a report's "ideal.flask.celsius"
	// reads it); null where the lab is no pair's
	std::shared_ptr<const LabView> ideal;
};

// The debug panel (GAME_SPEC §13.6): what an item holds, its flows in the
// last step, and each reaction's account of itself.
struct SpeciesDebug {
	std::string species, formula; // "water", "H2O(l)"
	char phase = 's'; // s, l, g; a for dissolved
	double mol = 0.0, g = 0.0;
	double fraction = 1.0; // its mole fraction in its own mixture: of the gas, of the solution; 1 for a solid
	double molality = 0.0; // a solute's, mol/kg of water
	double activity = 0.0;
};
struct FlowDebug {
	std::string with; // the other end: an item, "room", "air", "tray", "<item>.coolant"
	std::string process; // heat, drain, settle, overflow
	double watts = 0.0; // into the item
	double grams_per_s = 0.0; // into the item
};
struct ReactionDebug {
	std::string id, equation, explain;
	double rate_mol_s = 0.0; // the last step's extent, forward positive
	bool weighed = false; // its affinity is defined here
	double affinity_kj = 0.0; // now, kJ/mol (may be infinite)
	std::string limit; // what limits it
};
struct ItemDebug {
	std::string item;
	bool found = false;
	bool has_temperature = false;
	double celsius = 0.0, heat_capacity = 0.0; // J/K
	std::vector<SpeciesDebug> species;
	std::vector<FlowDebug> flows;
	std::vector<ReactionDebug> reactions;
	// Stage 28: a vessel's pressure and its pour, or a signal part's state (`part`), as lines
	bool part = false;
	std::vector<std::string> facts;
};

class Lab {
public:
	// A bench (data/benches/*.json, "chem-bench/2"): the room, and the
	// equipment with what it holds. null, with the reason in `why`, when the
	// text is not a bench or describes a world that cannot be built. (Stage 143,
	// GAME_SPEC §13.8) Checked against its format first: a key it does not
	// declare, or of the wrong type, is refused, named.
	static std::unique_ptr<Lab> open(std::string_view bench_json, std::string &why);
	// (Stage 148, GAME_SPEC §13, A lab's tables) on tables given (lab/tables.hpp): the species table is the caller's to
	// keep alive, the reactions are copied. The built-in ones without. Refused: no species table, or a reaction of
	// another table.
	static std::unique_ptr<Lab> open(std::string_view bench_json, std::string &why, const Tables &tables);
	// the lab's own: its species table, and its reactions in the order it was given them (while the lab lives)
	Tables tables() const;
	// (Stage 362, GAME_SPEC §13.19 "Model knobs") the tables it runs on now: those it was opened on, or their model's
	// where the bench's model knobs are off (an ideal solution): what a study aid answers by (while the lab lives)
	Tables model_tables() const;
	~Lab();

	// One command, a JSON object with a "do" (GAME_SPEC §13 lists them).
	// false with the reason in `why` when it is refused: the state is then as
	// it was, except that a command which changes connections first takes the
	// lab to a step boundary (at most one step). Also false when an invariant
	// failed on the way: failed() is then true and the lab takes no more.
	bool command(std::string_view command_json, std::string &why);
	// (Stage 527) the same; a command that runs the lab's time itself (a pour of an amount) calls `after_step` after
	// each of its steps, with the lab that stepped (this one, or a pair's ideal lab): to look at it on the way, never
	// to change it
	bool command(std::string_view command_json, std::string &why, const std::function<void(const Lab &)> &after_step);

	// Advances whole steps, each of the step's length (1/60 s as opened); with `stop_on_ring`, it stops at the end
	// of a step in which an alarm started ringing (§13.3).
	bool advance(int64_t steps, std::string &why, bool stop_on_ring = false);
	// (Stage 117, GAME_SPEC §3, The step's length) The clock on by `ticks`, in steps the lab chooses: each the shortest
	// of the guide's (what the last step changed), `longest` (a slowed clock's share of 1/60 s, a frame's span), the
	// next event's (a timer's zero, a logger's moment, a PWM edge) and a hand's (1/60 s while one pours). The last step
	// is cut to end at `ticks` exactly, or with `whole`, taken whole (the screen's frames: so the steps are the same
	// however the frames fall, D1). With `stop_on_ring`, ended by a step in which an alarm started ringing; at most
	// `most_steps` steps. `done`: the ticks run.
	struct RunOptions {
		bool stop_on_ring = false;
		int64_t longest = INT64_MAX;
		bool whole = false;
		int64_t most_steps = INT64_MAX;
		std::vector<Watch> until; // (Stage 404) the run ends where these first all hold, its steps cut to land there
	};
	bool run(int64_t ticks, std::string &why, const RunOptions &options, int64_t *done = nullptr);
	bool run(int64_t ticks, std::string &why) { return run(ticks, why, RunOptions{}); }
	// the guide's next step, in ticks (1/60 s as opened and after a command)
	int64_t guide() const;
	// (Stage 132) what the last step changed most against what a step may (GAME_SPEC §3), as "<cell> <what>": what is a
	// species' id, "T" (a temperature) or "hidden" (hidden heat); "" where nothing changed. The share (1 at a limit) in
	// `share`. Not state.
	std::string guide_reason(double *share = nullptr) const;
	// (Stage 149, GAME_SPEC §3, Speed across the board) Where a step's cost goes. With a clock set (a host's own: its
	// thread's CPU seconds, or what it counts; null, as opened: nothing is measured), `costs` gives what each part of
	// the lab's steps since took, by name, summed until `clear_costs`: the core's parts in the order they run
	// (chem::cost_name: its processes, its settling as "closure" and "equilibria", "guide", "begin", "close"), then
	// "check" (every invariant on a checked step's trace) and "lab" (the lab's own passes around the core's step: where
	// everything stands, the pours, the walls, the thermometers, the loggers, the notices). Not state.
	void set_cost_clock(double (*clock)());
	std::vector<std::pair<std::string, double>> costs() const;
	void clear_costs();
	// (Stage 149) an observer of every settling that moved a cell of this lab (chem::Simulation::set_settle_observer:
	// the cell as the step's fast equilibria met it and left it), for a corpus (`chem_tool pace --corpus`). Not
	// state: a copy, a save and a lab loaded from one have none.
	void set_settle_observer(std::function<void(const chem::Settled &)> observer);
	// (Stage 186, GAME_SPEC §13.9) a journal told of every command, run, advance and setting the lab takes from now on
	// (lab/journal.hpp; null: none, as opened). The caller's to keep alive. Not state: a copy, a save and a lab loaded
	// from one have none.
	void set_journal(Journal *journal);
	// (Stage 132) how often the pressures' closure took a span in two halves, since the lab was opened or loaded (the
	// core's own count; a step takes no more than chem::Simulation's budget). Not state.
	uint64_t closure_halvings() const;
	// the guide's limits (GAME_SPEC §3: a step's change of a temperature, K; of the heat a phase change hid, K, or a
	// share of the difference driving its heat, the larger; of an amount, a share): as built, 0.5, 0.03, 0.02 and
	// 0.01; `chem_tool converge`'s calibration and M4's self-test set others. Not state.
	// (Stage 132) `hidden_joules`: the hidden heat a cell may misplace in a step, whatever its size (as built:
	// chem::GUIDE_HIDDEN_JOULES)
	// (Stage 166) `gas_of_whole`: a gas held to its share of its cell's gas (1), or of itself as until then (0);
	// below 0, as built
	// (Stage 175) `rate`: the share of itself a rated reaction's driver may change by over a step (below 0: as built,
	// chem::GUIDE_RATE; 0: no rate is measured, a cell with a rate keeps the amount's share, as until then)
	// `measured`: the share of what is condensed in a cell whose rates are so measured (below 0: chem::GUIDE_MEASURED)
	// (Stage 178) `pinned`: the heat solve takes each cell with the share of its heat its transforms hid in the last
	// step, and a cell so held may be warmed by this much of its driving difference a step (below 0: as built,
	// chem::GUIDE_PINNED; 0: no share is taken, the hidden heat counted in full as until then)
	// (Stage 195) `gas`: the share a gas may change by a step (below 0: `share` as GUIDE_GAS is to GUIDE_SHARE)
	void set_guide_limits(double kelvin, double hidden, double share, double hidden_share = 0.01, double hidden_joules = -1.0, double apart = -1.0, int gas_of_whole = -1, double rate = -1.0, double measured = -1.0,
			double pinned = -1.0, double gas = -1.0);
	// (Stage 115, GAME_SPEC §13.1) the step's length, in the clock's ticks (STEP_TICKS: 1/60 s): the screen's slower
	// speeds take shorter steps, a frame's share of a step at their speed. Not state: a save, a copy, a digest hold
	// none; what is timed (a wait, a timer, a logger) is timed by the clock.
	void set_step_ticks(int64_t ticks);
	int64_t step_ticks() const;
	// the clock: the lab's time since it began, in ticks
	int64_t ticks() const;

	// The whole lab as text ("chem-save/2", Stage 177; an older "chem-save/1" loads): every amount, energy and particle
	// count, the connections, the processes' carried remainders, where
	// everything stands. load() gives a lab that continues exactly as this one
	// would have: the same digests, step for step (GAME_SPEC §18: D2).
	std::string save() const;
	static std::unique_ptr<Lab> load(std::string_view save_json, std::string &why);
	// (Stage 198, GAME_SPEC §13, A bench written back; D7) The lab as a bench ("chem-bench/2"): the bench it was opened
	// from, with every command it has taken since appended to its "setup". Opened, it is this lab: the same digest and
	// the same save. Its unknowns stay unknowns (the bench's seed draws them again as it did). Only before any time has
	// passed: after a step, and for a lab loaded from a save, refused (empty, with why): its save holds it.
	// (Stage 220, GAME_SPEC §13.11; D14) BenchForm::items: those commands folded into its items, in order, while each
	// can be (a copy taken onto a square is its supply's spec there, the copy's id; a place or a move of an item along
	// the bench, its "at"); the first that cannot and every one after it stay in its setup. Opened, the same items at
	// the same squares holding the same; where the bench's own setup made nothing, the same digest.
	enum class BenchForm { commands, items };
	std::string bench(std::string &why, BenchForm form = BenchForm::commands) const;
	// (Stage 148) on tables given, as `open`: a copy of a lab is loaded on the lab's own (`tables()`)
	static std::unique_ptr<Lab> load(std::string_view save_json, std::string &why, const Tables &tables);
	// (Stage 544) `told`: what of the save the tables differ from, for the person who opens it (a reaction it was made
	// before, one the tables have no more); empty where nothing
	static std::unique_ptr<Lab> load(std::string_view save_json, std::string &why, const Tables &tables, std::string *told);
	// (Stage 188, GAME_SPEC §13, Save and load) The lab copied without a save's text: the same digest and the same
	// save, and it goes on exactly as this one would (as D2 holds of a loaded lab), a lab of its own from then on. On the
	// same tables; a supply's template shared, never changed. What is of the lab object and not of its state is as a
	// load leaves it: a new stamp, no journal, no cost clock or settle observer, the checks the process allows, the
	// step's length and the guide's limits as opened.
	std::unique_ptr<Lab> copy() const;

	// Every invariant on every step (GAME_SPEC §18). On by default.
	void set_checking(bool on);
	// (Stage 1155) never checked, whatever set_checking asks: a lab that plays again steps already checked as they were
	// first played (a walk's screen put back and played on, lab/smooth_screen.hpp). Its state is the same checked or not
	// (GAME_SPEC §18 D1), so only the checks' cost goes. Not state: a copy, a save and a lab loaded from one check.
	void set_unchecked(bool on);
	bool failed() const;
	// (Stage 822) What stopped the lab (JSON: invariant, message, violation, step, ticks, and cell, cell_name, vessel
	// where known), "" while it runs: kept in a resume point, logged by the host.
	std::string failure() const;

	int64_t step() const;
	// A stamp of the lab's state (Stage 68): another after every command or advance, whatever it did, and no two labs'
	// alike in one process. A view taken at a stamp is the view at every moment the stamp stands (a screen takes it
	// once).
	uint64_t stamp() const;
	// An alarm started ringing in the last step (§13.3).
	bool rang() const;
	// What is where, measured, as plain data.
	LabView view() const;
	// (Stage 716, GAME_SPEC §11 What comes in) What the liquid a stream from `from` brings and the liquid of `into` it lands
	// in (its top's) make together at each share of the stream's in it (0 to 1, of the volume), each mix taken to its
	// balance by the kernel's own solve (Stage 161's speciation) at `into`'s temperature: the screen's streak, a drop's
	// colour where it lands (the indicator's at the base's drop) before the vessel's liquid has blended it. Changes
	// nothing; empty where either holds no liquid.
	std::vector<LayerView> mixed(const std::string &into, const std::string &from, std::span<const double> shares) const;
	// (Stage 174, GAME_SPEC §13, A hand's pace) The tilt (0 to 1, a share of its full tilt) at which a vessel held
	// over another lets `ml_s` run over its lip as it is filled now (its law's own, with its lip let go): what a hand
	// that means to pour at that rate turns it to. 1 where no tilt gives so much; under nought where it is held over
	// nothing or is no glassware. (Stage 207) `near`: where to look first (the tilt it gave a moment ago: a hand's
	// rate changes little from one frame to the next), so that it asks the vessel's law at a few tilts, not forty.
	// (Stage 475) `ml_s` as what it holds stands: its liquid's, or its bed's as it runs alone, gaps and all (the
	// solids' own volume over their packing).
	double pour_tilt(const std::string &id, double ml_s, double near = -1.0, bool of_liquid = false) const; // (of_liquid: Stage 1754, a plan's flow, of the liquid itself as the bar reads it, not of its mixture)
	// (Stage 174) The tilt at which what a vessel held over another first leaves over its lip, its liquid or its
	// powder, its lip as it is now (a dry lip holds a puddle's thickness back): where a hand's turn to the pouring
	// place ends. (Stage 207) To a 65,536th of the full tilt, on the side at which nothing leaves yet. 1 where nothing
	// leaves at any tilt; under nought as pour_tilt's.
	double pour_starts(const std::string &id) const;
	// (Stage 1754, GAME_SPEC §13 A pour's plan) what a hand's pour ran by the plan's flow, and what of it past what the lip's law gave
	// at the tilt it stood at (mL, from the pour's start; none: 0, 0)
	struct PlanRan {
		double ml = 0.0, past_law_ml = 0.0, law_ml_s = 0.0, owed_ml = 0.0; // law_ml_s: what the law gave at the last step's tilt; owed_ml: what a drop in the making is owed, still in the vessel
	};
	PlanRan pour_plan_ran(const std::string &id) const;
	// An item from the inside (GAME_SPEC §13.6): its composition, its flows in
	// the last step, its reactions and what limits each.
	ItemDebug debug(const std::string &item) const;
	// What is where, measured (JSON; GAME_SPEC §13: reports are functions of state).
	std::string report() const;
	// SHA-256 of the whole state: amounts, energies, particles, the processes'
	// carried remainders, the connections, the step. Equal digests are equal states.
	std::string digest() const;
	// (Stage 180) the last command's reason, where it was refused (none where it ran): its id, its values, its words
	std::optional<Reason> refusal() const;
	// the id of the last copy taken out of Supplies (Stage 61; none: empty)
	std::string last_taken() const;
	// (Stage 300, GAME_SPEC §13.20) a pair's ideal lab: this lab with a preset's knobs off, given every command this one
	// is given and run to its clock (the command `shadow` makes it); null where this lab is no pair's
	const Lab *ideal() const;
	// (Stage 300) the ideal lab's reason for refusing the last command; none where it took it, was not given it, or there
	// is no ideal lab
	std::optional<Reason> ideal_refusal() const;
	// (Stage 300) how the ideal lab was made: its `shadow` command's "preset" and "knobs", as JSON; "" where there is none
	std::string shadow_made() const;
	// (Stage 1391, GAME_SPEC §13.32 The calculator) every step's reaction extents summed from now on (`on`; off: none
	// kept), as the signs sum a lab second's (§13.24). Not state: no save or digest holds them, and the steps are
	// the same kept or not
	void keep_totals(bool on);
	// the net processes of everything kept since keep_totals, over the cells of ITEMS (their own and their layers' as
	// they stand), made as a sign is (§13.24): each `changes` and rate in mol/s over `seconds`, the time kept; `reacted`
	// RS1's other side. Empty where nothing is kept
	struct Kept {
		std::vector<ReactionSign> processes;
		std::vector<ReactionSign::Change> reacted, untold;
		double seconds = 0.0;
	};
	Kept kept(std::span<const std::string> items) const;

	// the lab's state, opaque outside it (Stage 177: named, not complete, so the lab's own records can name it)
	struct Impl;

private:
	explicit Lab(std::unique_ptr<Impl> impl);
	bool command_run(std::string_view command_json, std::string &why); // (Stage 180) Lab::command, its reason aside
	// (Stage 143) a bench built as `open` builds it, unchecked: a supply's own bench, the game's (and an older save's)
	static std::unique_ptr<Lab> build(std::string_view bench_json, std::string &why, const Tables &tables);
	std::unique_ptr<Impl> impl_;
};

// (Stage 188) how many supplies' templates were built since the process began: each is built once and shared by every
// lab of the process that holds the same supply on the same tables, while one does (a test reads it)
uint64_t supply_templates_built();
// (Stage 246) how many times a dry supply's pH in water was worked out since the process began (ItemView::ph_in_water):
// once for each supply's template, kept with it while its cell stands as it is (a test reads it)
uint64_t dry_ph_solves();

} // namespace lab
