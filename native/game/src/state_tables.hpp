#pragma once

// (Stage 177, GAME_SPEC §13 Save and load, §18 D6) The lab's records: each struct of its state, field by field
// (state_tables.cpp). What a save writes and reads of it, and what D6 holds the digest and the struct's members to.
#include "lab_impl.hpp"

#include <cstdlib>
#include <cstring>

namespace lab::state {

// What a save holds whose home is the world, or which is linked once the world is built (Stage 177): written from
// the lab and its world, read into these, then built from.

// a cell: its name, what it is (its meta) and what it holds
struct SavedCell {
	std::string name;
	chem::CellMeta meta;
	chem::CellState state;
};

// the save's own head and its world: the clock, the cells and edges, the processes' carried remainders (§4.5) and
// the last step's flows (Stage 69: not state, but what a vessel's bubbles and a reaction's rate are read from)
struct SavedLab {
	uint64_t step = 0;
	int64_t ticks = 0;
	int species = 0; // how many species the save's tables had
	// (chem-save/2) the save's tables by their ids: its species in order (what every list by species is in), its
	// reactions as a simulation orders them (what every list by reaction is in), and their hash
	std::vector<std::string> species_ids, rated, equilibria;
	std::string tables;
	// (Stage 1225, GAME_SPEC §4.1 "A model"; MODELS.md §6) the model it was made on, where not the official: the engine
	// that made it, the model's id, version and identity (id "": the official model, any version)
	std::string model_engine, model_id, model_version, model_hash;
	std::vector<SavedCell> cells;
	std::vector<chem::Edge> edges;
	std::vector<double> heat, reaction, nucleation, work;
	std::vector<std::pair<uint64_t, double>> carried; // (Stage 116) by each flow's key
	// (Stage 1041) the Galerkin modes its field-ordered layers keep: the layer, the species, the field they formed in, their
	// basis and their amplitudes (none: at rest in that field). Stage 546's fronts, a save's, are read and dropped
	struct Profile {
		int32_t cell = -1, species = -1;
		double field = 0.0, gradient = 0.0, sb = 0.0, h = 0.0;
		std::vector<double> a;
	};
	std::vector<Profile> profiles;
	std::vector<double> bubbling; // (Stage 202) by cell: what its bubbles stir it by on the next step, W/kg
	std::vector<int32_t> sized; // (Stage 441) the sealed vessels sized as they stand, by their tops' cells
	// (Stage 1375) each open cell as its last solve left it (Simulation::solved_at): the cell, its temperature, the
	// pressure the solve read, and each species it held by its place and amount
	struct Solved {
		int32_t cell = -1;
		double kelvin = 0.0, pressure = 0.0;
		std::vector<std::pair<int32_t, int64_t>> amount;
	};
	std::vector<Solved> solved;
	// (Stage 591) each wall face's knots as the world reads them: set before each step, kept by one set before it where
	// a step goes on from a save mid-way (a face's knots are refused mid-step, as its conductance)
	std::vector<std::pair<int32_t, chem::FaceKnots>> face_knots;
	chem::StepFlows flows; // (its extents apart, below)
	std::vector<int64_t> extent; // (Stage 525) one number a reaction, cell after cell (chem::StepFlows::extents)
};

// a controller's trial as it runs (Stage 39): its two copies whole, made again once the lab is read
struct SavedTrial {
	std::string part;
	json copies = json::array();
	std::vector<double> t, r;
	double distance = 0.0, basis_g = 0.0, basis_cp = 0.0;
	uint64_t basis_has = 0;
	bool again = false;
};

// a supply's template (Stage 61): its bench alone, built again once the lab is
struct SavedSupply {
	std::string id;
	int copies = 0;
	json bench;
	int stock = -1; // (Stage 1206) how many copies the bench gives (-1: no end)
};

// glass tubing (Stage 97): the lab's tubing, and its tube's cells and edges in the world, adopted once it is built
struct SavedTubing {
	Lab::Impl::Tubing tubing;
	double bend = 0.0, bore = 0.0;
	std::vector<int32_t> cells, runs;
	int32_t end_a = -1, end_b = -1;
	bool gel = false;
};

// what is read before the world is built and made of it after
struct Staging {
	std::optional<double> room_pa; // (Stage 101) the room's pressure, where it is not an atmosphere
	std::vector<SavedTrial> trials;
	std::vector<SavedSupply> supplies;
	std::vector<SavedTubing> tubings;
	std::vector<std::string> laws_lost; // (Stage 544) laws set for reactions the tables have not, left out and told
	bool ledger = false; // (Stage 177) the save held the C9 ledger: the lab keeps it, and does not take its genesis anew
};

// a chem-save/1 save made a chem-save/2 one (its head's ids from the tables it was made on: the built-in ones, which
// grow only at their end, and the lab's own reactions, as /1 read them; an item's kind and place by name)
void migrate_save(json &saved, const TableIds &ids);

// chem-save/2 as a declared format (GAME_SPEC §13.8): the save's head and world, and its bench
const schema::Object &save_format();

// the save's head and world, and the bench: what the lab is (its items, signals, notebook, notices, goals, trash,
// trials, supplies, tubing, leads)
const Record<SavedLab> &saved_record();
const Record<Lab::Impl> &bench_record();
// a cell, an edge
const Record<SavedCell> &cell_record();
const Record<chem::Edge> &edge_record();

// an item (GAME_SPEC §13): what it is, where it stands, what it is joined to, and each kind's own settings
const Record<Item> &item_record();
// the signals (§13.3): a part, a wire, a rig, a control's last setting (G1)
const Record<Part> &part_record();
const Record<Wire> &wire_record();
const Record<Rig> &rig_record();
const Record<ControlSetting> &control_record();
// a moment the lab keeps: an event, a notice (§13.4), a notebook's page and logger (Stage 54); the trash's elements
// (Stage 34); a goal and its terms (§13.5)
const Record<Event> &event_record();
const Record<Notice> &notice_record();
const Record<NoteEntry> &page_record();
const Record<NoteLogger> &logger_record();
const Record<Binned> &binned_record();
const Record<GoalTerm> &term_record();
const Record<Item::Aloft> &aloft_record(); // (Stage 174) what has left a tip and not landed
const Record<Item::Aloft::Part> &aloft_part_record(); // (Stage 208) what it is made of
const Record<VesselLabel> &vessel_label_record(); // (Stage 1245)
const Record<StartedSubstance> &started_substance_record(); // (Stage 1292)
const Record<Item::Stratum> &stratum_record();
const Record<Item::Stratum::Solid> &stratum_solid_record(); // (Stage 476) // (Stage 473) a deposit of what lies
const Record<Lab::Impl::Puddle> &puddle_record(); // (Stage 265) a puddle on the floor
const Record<Lab::Impl::PuddleMerge> &merge_record(); // (Stage 265) two puddles become one, as the screen draws it
const Record<Goal> &goal_record();


} // namespace lab::state
