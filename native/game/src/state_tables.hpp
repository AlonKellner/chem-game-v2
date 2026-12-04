#pragma once

// (Stage 177, GAME_SPEC §13 Save and load, §18 D6) The lab's records: each struct of its state, field by field
// (state_tables.cpp). What a save writes and reads of it, and what D6 holds the digest and the struct's members to.
#include "lab_impl.hpp"

#include <cstdlib>
#include <cstring>

namespace lab::state {

// an item (GAME_SPEC §13): what it is, where it stands, what it is joined to, and each kind's own settings
const Record<Item> &item_record();
// the signals (§13.3): a part, a wire, a rig, a control's last setting (G1)
const Record<Part> &part_record();
const Record<Wire> &wire_record();
const Record<Rig> &rig_record();
const Record<ControlSetting> &control_record();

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
