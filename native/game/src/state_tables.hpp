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
	int species = 0; // how many species the save's tables had (chem-save/1)
	std::vector<SavedCell> cells;
	std::vector<chem::Edge> edges;
	std::vector<double> heat, reaction, nucleation, work;
	std::vector<std::pair<uint64_t, double>> carried; // (Stage 116) by each flow's key
	chem::StepFlows flows;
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
};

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
const Record<Goal> &goal_record();

// (Stage 177) LAB_SAVE_COMPARE=1: every save and load is made both ways, by the records and by the code they
// replace, and a difference stops the lab (the phases' check, until the old code is gone)
inline bool save_compare() {
	static const bool on = [] {
		const char *v = std::getenv("LAB_SAVE_COMPARE");
		return v != nullptr && std::strcmp(v, "0") != 0;
	}();
	return on;
}

} // namespace lab::state
