// Lab::Impl::run (every command a bench takes), Lab::command (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"
#include "schema_check.hpp"

#include <set>

namespace lab {

namespace {

enum : unsigned {
	TRASH_OK = 1u, // it may name what is in the trash (Stage 34: what takes it out, a wait, a rig taken off it)
	WAITS = 2u, // a wait: the lab's time runs (Lab::command's guide)
	LIFTS = 4u, // (Stage 1199) it lifts or moves what it names: refused for a clamped vessel
};

// (Stage 180, GAME_SPEC §13) the commands a bench takes, each once: its name, its handler, its marks. In the order
// of Stage 143's command format, whose variants name the same commands (lab_tests: schema)
struct Command {
	const char *name;
	bool (Lab::Impl::*handler)(const json &c, std::string &why);
	unsigned marks;
};
const Command COMMANDS[] = {
	{ "wait", &Lab::Impl::cmd_wait, TRASH_OK | WAITS },
	{ "wait_until", &Lab::Impl::cmd_wait_until, TRASH_OK | WAITS },
	{ "take", &Lab::Impl::cmd_take, 0 },
	{ "place", &Lab::Impl::cmd_place, TRASH_OK | LIFTS },
	{ "move", &Lab::Impl::cmd_move, LIFTS },
	{ "stow", &Lab::Impl::cmd_stow, TRASH_OK | LIFTS },
	{ "trash", &Lab::Impl::cmd_trash, TRASH_OK | LIFTS },
	{ "empty_trash", &Lab::Impl::cmd_empty_trash, TRASH_OK },
	{ "restore", &Lab::Impl::cmd_restore, TRASH_OK },
	{ "part", &Lab::Impl::cmd_part, 0 },
	{ "scrap", &Lab::Impl::cmd_scrap, 0 },
	{ "sense", &Lab::Impl::cmd_sense, 0 },
	{ "unsense", &Lab::Impl::cmd_sense, 0 },
	{ "set", &Lab::Impl::cmd_set, 0 },
	{ "wire", &Lab::Impl::cmd_wire, 0 },
	{ "unwire", &Lab::Impl::cmd_wire, 0 },
	{ "rig", &Lab::Impl::cmd_rig, 0 },
	{ "unrig", &Lab::Impl::cmd_rig, TRASH_OK },
	{ "circuit", &Lab::Impl::cmd_circuit, 0 },
	{ "uncircuit", &Lab::Impl::cmd_uncircuit, 0 },
	{ "reset", &Lab::Impl::cmd_reset, 0 },
	{ "ack", &Lab::Impl::cmd_ack, 0 },
	{ "heat", &Lab::Impl::cmd_heat, 0 },
	{ "unheat", &Lab::Impl::cmd_unheat, 0 },
	{ "weigh", &Lab::Impl::cmd_weigh, 0 },
	{ "insert", &Lab::Impl::cmd_weigh, 0 },
	{ "unweigh", &Lab::Impl::cmd_unweigh, 0 },
	{ "remove", &Lab::Impl::cmd_unweigh, 0 },
	{ "load", &Lab::Impl::cmd_load, 0 }, // (Stage 423)
	{ "unload", &Lab::Impl::cmd_unload, 0 },
	{ "lid", &Lab::Impl::cmd_lid, 0 }, // (Stage 468)
	{ "spin", &Lab::Impl::cmd_spin, 0 },
	{ "scan", &Lab::Impl::cmd_scan, 0 }, // (Stage 546)
	{ "stop", &Lab::Impl::cmd_stop, 0 },
	{ "sample", &Lab::Impl::cmd_sample, 0 }, // (Stage 474)
	{ "empty", &Lab::Impl::cmd_empty, 0 },
	{ "tune", &Lab::Impl::cmd_tune, 0 },
	{ "holder", &Lab::Impl::cmd_holder, 0 },
	{ "blank", &Lab::Impl::cmd_blank, 0 },
	{ "tare", &Lab::Impl::cmd_tare, 0 },
	{ "flame_test", &Lab::Impl::cmd_flame_test, 0 },
	{ "valve", &Lab::Impl::cmd_valve, 0 },
	{ "collar", &Lab::Impl::cmd_collar, 0 },
	{ "button", &Lab::Impl::cmd_button, 0 }, // (Stage 608)
	{ "light", &Lab::Impl::cmd_light, 0 },
	{ "snuff", &Lab::Impl::cmd_light, 0 },
	{ "stir", &Lab::Impl::cmd_stir, 0 },
	{ "shake", &Lab::Impl::cmd_shake, 0 }, // (Stage 560)
	{ "divider", &Lab::Impl::cmd_divider, 0 },
	{ "tie", &Lab::Impl::cmd_tie, 0 }, // (Stage 900)
	{ "untie", &Lab::Impl::cmd_tie, 0 },
	{ "line", &Lab::Impl::cmd_line, 0 }, // (Stage 1858)
	{ "unline", &Lab::Impl::cmd_line, 0 },
	{ "wear", &Lab::Impl::cmd_wear, 0 }, // (Stage 1550)
	{ "take_off", &Lab::Impl::cmd_wear, 0 },
	{ "lift", &Lab::Impl::cmd_hand, LIFTS }, // (Stage 1559)
	{ "set_down", &Lab::Impl::cmd_hand, TRASH_OK }, // (a thing carried to the trash is set down there)
	{ "hold", &Lab::Impl::cmd_hold, 0 },
	{ "invert", &Lab::Impl::cmd_hold, 0 },
	{ "unpour", &Lab::Impl::cmd_unpour, 0 },
	{ "cap", &Lab::Impl::cmd_cap, 0 },
	{ "pump", &Lab::Impl::cmd_pump, 0 },
	{ "pour", &Lab::Impl::cmd_pour, 0 },
	{ "drop", &Lab::Impl::cmd_drop, 0 }, // (Stage 1631)
	{ "tip", &Lab::Impl::cmd_tip, 0 },
	{ "fill", &Lab::Impl::cmd_fill, 0 },
	{ "under", &Lab::Impl::cmd_under, 0 },
	{ "undrain", &Lab::Impl::cmd_undrain, 0 },
	{ "stand", &Lab::Impl::cmd_stand, 0 },
	{ "lead", &Lab::Impl::cmd_lead, 0 },
	{ "unlead", &Lab::Impl::cmd_lead, 0 },
	{ "bridge", &Lab::Impl::cmd_lead, 0 },
	{ "supply", &Lab::Impl::cmd_lead, 0 },
	{ "attach", &Lab::Impl::cmd_attach, 0 },
	{ "detach", &Lab::Impl::cmd_detach, 0 },
	{ "probe", &Lab::Impl::cmd_probe, 0 },
	{ "frame", &Lab::Impl::cmd_frame, 0 },
	{ "thermal", &Lab::Impl::cmd_thermal, 0 },
	{ "plunger", &Lab::Impl::cmd_plunger, 0 },
	{ "tube", &Lab::Impl::cmd_tube, 0 },
	{ "untube", &Lab::Impl::cmd_untube, 0 },
	{ "tubing", &Lab::Impl::cmd_tubing, 0 },
	{ "note", &Lab::Impl::cmd_note, 0 },
	{ "relabel", &Lab::Impl::cmd_relabel, 0 }, // (Stage 1170)
	{ "rules", &Lab::Impl::cmd_rules, 0 },
	{ "knob", &Lab::Impl::cmd_knob, TRASH_OK },
	{ "preset", &Lab::Impl::cmd_preset, TRASH_OK },
	{ "area", &Lab::Impl::cmd_area, TRASH_OK }, // (Stage 360)
	{ "unarea", &Lab::Impl::cmd_unarea, TRASH_OK }, // (Stage 360)
	{ "law", &Lab::Impl::cmd_law, TRASH_OK }, // (Stage 386)
	{ "shadow", &Lab::Impl::cmd_shadow, TRASH_OK }, // (Stage 300)
	{ "record", &Lab::Impl::cmd_record, 0 },
	{ "log", &Lab::Impl::cmd_record, 0 },
	{ "unlog", &Lab::Impl::cmd_record, 0 },
	{ "erase", &Lab::Impl::cmd_record, 0 },
	{ "goal", &Lab::Impl::cmd_goal, 0 },
	{ "ungoal", &Lab::Impl::cmd_goal, 0 },
	{ "submit", &Lab::Impl::cmd_submit, 0 },
};

// (Stage 1199) the other commands that lift what they name: onto a balance, into a holder or a rotor, turned over, shaken
const std::set<std::string, std::less<>> LIFTED{ "weigh", "insert", "load", "invert", "shake", "remove", "stand", "line" };

const Command *command_of(std::string_view name) {
	for (const Command &command : COMMANDS) {
		if (name == command.name) {
			return &command;
		}
	}
	return nullptr;
}

} // namespace

std::vector<std::string> command_names() {
	std::vector<std::string> out;
	for (const Command &command : COMMANDS) {
		out.emplace_back(command.name);
	}
	return out;
}

bool Lab::Impl::run(const json &c, std::string &why) {
	read_view.valid = false; // (a command may change what a monitor reads without a step: Stage 53)
	if (!c.is_object() || !c.contains("do") || !c.at("do").is_string()) {
		why = refuse("command_object_do", "a command is an object with a \"do\"");
		return false;
	}
	const std::string what = c.at("do").get<std::string>();
	const Command *command = command_of(what);

	// what is in the trash (Stage 34) takes no command but those that take it out, a wait, and a rig taken off it
	if (!trash.empty() && (command == nullptr || (command->marks & TRASH_OK) == 0)) {
		std::string id;
		if (names_trashed(c, id)) {
			why = refuse("trash_restore_first", "\"{id}\" is in the trash: restore it first", { { "id", id } });
			return false;
		}
	}
	if (command == nullptr) {
		why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
		return false;
	}
	// (Stage 1199, GAME_SPEC §13.10) a clamped vessel is never lifted or moved: poured, heated and stirred where it stands
	if (std::string id; ((command->marks & LIFTS) != 0 || LIFTED.count(what) != 0) && names_clamped(c, id)) {
		why = refuse("clamped_not_lifted", "\"{id}\" is clamped to the bench: it is poured, heated and stirred where it stands", { { "id", id } });
		return false;
	}
	// (Stage 1858, GAME_SPEC §13 The filter paper) a paper in a funnel is the funnel's, until it is taken out of it
	if (std::string id; names_lining(c, id)) {
		why = refuse("paper_in_funnel", "\"{id}\" is in a funnel: take it out of it first", { { "id", id } });
		return false;
	}
	return (this->*command->handler)(c, why);
}

// `wait` (GAME_SPEC §13)
bool Lab::Impl::cmd_wait(const json &c, std::string &why) {
	// (Stage 117) its seconds to the tick, in guided steps
	int64_t done = 0;
	return run_for(ticks_of(number(c, "seconds", 0.0)), Lab::RunOptions{}, why, done);
}

// `wait_until` (GAME_SPEC §13)
bool Lab::Impl::cmd_wait_until(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "wait_until" && c.contains("rings")) {
		// until an alarm rings (§13.3)
		int at = -1;
		if (!part(c, "rings", PartKind::Alarm, at, why)) {
			return false;
		}
		const std::string alarm = parts[static_cast<size_t>(at)].id;
		// (Stage 117) in guided steps, to its timeout's tick
		const int64_t limit = ticks_of(number(c, "timeout", 3600.0));
		for (int64_t done = 0;;) {
			const int now = find_part(alarm);
			if (now >= 0 && parts[static_cast<size_t>(now)].ringing) {
				return true;
			}
			if (done >= limit) {
				why = refuse("alarm_did_not_ring_before_wait", "the alarm did not ring before the wait's timeout");
				return false;
			}
			int64_t h = 0;
			if (!guided_step(limit - done, why, h)) {
				return false;
			}
			done += h;
		}
	}
	if (what == "wait_until") {
		int at = -1;
		if (!item(c, "item", Kind::Vessel, at, why)) {
			return false;
		}
		const Item &held_item = items[static_cast<size_t>(at)]; // (its column as a whole, Stage 47)
		SpeciesId species;
		if (c.contains("species")) {
			species = table().find(c.at("species").get<std::string>());
			if (!table().has(species)) {
				why = refuse("no_species", "there is no species \"{species}\"", { { "species", c.at("species").get<std::string>() } });
				return false;
			}
		}
		// what is watched, and the side of its threshold it waits for (+1: above)
		const bool by_mass = c.contains("below_g") || c.contains("above_g");
		const char *const key = c.contains("below_g") ? "below_g" : c.contains("above_g") ? "above_g" : c.contains("below_c") ? "below_c" : c.contains("above_c") ? "above_c" : "";
		const double threshold = *key != 0 ? c.at(key).get<double>() : 0.0;
		const double side = key[0] == 'a' ? 1.0 : -1.0;
		const auto watched = [&]() { return by_mass ? grams(held_item, species) : kelvin(held_item) - 273.15; };
		const auto reached = [&]() { return *key == 0 || side * (watched() - threshold) > 0.0; };
		if ((c.contains("below_g") || c.contains("above_g")) && !table().has(species)) {
			why = refuse("wait_amount_needs_species", "a wait for an amount needs a \"species\"");
			return false;
		}
		// (Stage 117) in guided steps, each ended where the last one's rate would take what is watched past its
		// threshold (a tick past it), so the wait ends as near its moment as short steps would
		const int64_t limit = ticks_of(number(c, "timeout", 3600.0));
		double was = watched(), rate = 0.0; // per tick
		for (int64_t done = 0; !reached();) {
			if (done >= limit) {
				why = refuse("wait_s_condition_was_not_reached", "the wait's condition was not reached before its timeout");
				return false;
			}
			int64_t longest = limit - done;
			const double gap = side * (threshold - was), toward = side * rate;
			if (toward > 0.0 && gap / toward < static_cast<double>(longest)) {
				longest = std::min(longest, std::max<int64_t>(GUIDE_LEAST, static_cast<int64_t>(std::ceil(gap / toward)) + 1)); // (no shorter than the guide's least)
			}
			int64_t h = 0;
			if (!guided_step(longest, why, h)) {
				return false;
			}
			done += h;
			const double now = watched();
			rate = (now - was) / static_cast<double>(h);
			was = now;
		}
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `take` (GAME_SPEC §13)
bool Lab::Impl::cmd_take(const json &c, std::string &why) {
	// (Stage 61) a new copy of a supply, onto a free square of the bench or, with no square, into Storage
	if (!c.contains("supply") || !c.at("supply").is_string() || find_supply(c.at("supply").get<std::string>()) < 0) {
		why = refuse("no_such_supply", "there is no such supply");
		return false;
	}
	const int s = find_supply(c.at("supply").get<std::string>());
	if (c.contains("at")) {
		const Item &shape = supplies[static_cast<size_t>(s)].made->lab->impl_->items.front();
		if (!c.at("at").is_array() || c.at("at").size() != 2 || !c.at("at").at(0).is_number_integer() || !c.at("at").at(1).is_number_integer()) {
			why = refuse("place_column_row", "a place is \"at\" [column, row]");
			return false;
		}
		const int col = c.at("at").at(0).get<int>(), row = c.at("at").at(1).get<int>();
		if (const int there = on_grid(col, row, shape.w, shape.h) ? standing_in(col, row, shape.w, shape.h) : -1; !on_grid(col, row, shape.w, shape.h) || there >= 0) {
			why = there >= 0 ? refuse("stands", "\"{value}\" stands there", { { "value", name_of(there) } }) : refuse("off_bench", "that is off the bench"); // (as a place is refused)
			return false;
		}
	}
	const int made_at = take(static_cast<size_t>(s), why);
	if (made_at < 0) {
		return false;
	}
	Item &x = items[static_cast<size_t>(made_at)];
	if (c.contains("at")) {
		x.place = Place::Bench;
		x.slot = 0;
		x.col = c.at("at").at(0).get<int>();
		x.row = c.at("at").at(1).get<int>();
	}
	note(Notice::Detail, x.id, x.id + " taken out of supplies");
	return true;
}

// `place` (GAME_SPEC §13)
bool Lab::Impl::cmd_place(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// from Storage or the trash onto the bench, or along it; a supply none of whose copies is out, taken out
	int thing = -1;
	if (c.contains("item") && c.at("item").is_string() && find_binned(c.at("item").get<std::string>()) >= 0) {
		// a signal part carried out of the trash, with all it holds, onto a free square of the bench (Stage 34)
		const std::string id = c.at("item").get<std::string>();
		if (trash_at(id) < 0) {
			why = refuse("trash_restore", "\"{id}\" is in \"{value}\", in the trash: restore that", { { "id", id }, { "value", binned[static_cast<size_t>(find_binned(id))].in } });
			return false;
		}
		if (!c.contains("at") || !c.at("at").is_array() || c.at("at").size() != 2) {
			why = refuse("place_column_row", "a place is \"at\" [column, row]");
			return false;
		}
		const int col = c.at("at").at(0).get<int>(), row = c.at("at").at(1).get<int>();
		if (!square_free(std::string(), col, row, -1, why)) {
			return false;
		}
		unbin_part(id, false);
		forget_trash(id);
		Part &p = parts[static_cast<size_t>(find_part(id))];
		p.in.clear();
		p.col = col;
		p.row = row;
		return true;
	}
	if (c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) < 0 && find_part(c.at("item").get<std::string>()) >= 0) {
		// a signal part, along the bench
		Part &p = parts[static_cast<size_t>(find_part(c.at("item").get<std::string>()))];
		if (!c.contains("at") || !c.at("at").is_array() || c.at("at").size() != 2) {
			why = refuse("place_column_row", "a place is \"at\" [column, row]");
			return false;
		}
		const int col = c.at("at").at(0).get<int>(), row = c.at("at").at(1).get<int>();
		if (!square_free(p.in, col, row, find_part(p.id), why)) { // within the circuit it is in
			return false;
		}
		p.col = col;
		p.row = row;
		return true;
	}
	if (!c.contains("item") || !c.at("item").is_string() || (thing = find_or_take(c.at("item").get<std::string>(), why)) < 0) {
		why = refuse("no_such_item_place", "there is no such item to place");
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	if (x.kind == Kind::Vessel && x.burst) {
		why = refuse("broken_glass_burst", "\"{id}\" is broken: its glass burst", { { "id", x.id } });
		return false;
	}
	if (x.place == Place::Held) { // (Stage 468)
		why = refuse("in_centrifuge_unload_first", "\"{id}\" is in a centrifuge: unload it first", { { "id", x.id } });
		return false;
	}
	if (x.kind == Kind::Tray || (x.place != Place::Cabinet && x.place != Place::Bench && x.place != Place::Trash && x.place != Place::Outbox && x.place != Place::In) || joined(x)) {
		why = refuse("cannot_moved_joined_something_handed", "\"{id}\" cannot be moved as it is: it is joined to something, or handed in", { { "id", x.id } });
		return false;
	}
	if (const int fixed = fixed_under(thing); fixed >= 0) {
		if (!(items[static_cast<size_t>(fixed)].oven && items[static_cast<size_t>(fixed)].under == thing)) {
			why = refuse("cannot_moved_depends_where_stands", "\"{id}\" cannot be moved as it is: \"{id2}\" depends on where it stands", { { "id", x.id }, { "id2", items[static_cast<size_t>(fixed)].id } });
			return false;
		}
		// (Stage 85) out of a drying oven: the oven stays, the vessel taken out. (Stage 1863) On its own squares, the vessel
		// standing on them too: not set down on them again, and the oven not moved beside it for the vessel it has lost
		const auto at = c.contains("at") && c.at("at").is_array() && c.at("at").size() == 2 ? std::optional<std::pair<int, int>>({ c.at("at").at(0).get<int>(), c.at("at").at(1).get<int>() }) : std::nullopt;
		Item &oven = items[static_cast<size_t>(fixed)];
		const int col = oven.home_col, row = oven.home_row;
		const bool on_its_own = col >= 0 && on_grid(col, row, oven.w, oven.h) && standing_in(col, row, oven.w, oven.h, thing) < 0;
		if (at && on_its_own && at->first < col + oven.w && col < at->first + x.w && at->second < row + oven.h && row < at->second + x.h) {
			why = refuse("stands", "\"{value}\" stands there", { { "value", name_of(fixed) } });
			return false;
		}
		if (!run(json{ { "do", "unheat" }, { "burner", oven.id } }, why)) {
			return false;
		}
		if (on_its_own) {
			oven.place = Place::Bench;
			oven.col = col;
			oven.row = row;
		}
	}
	if (!c.contains("at") || !c.at("at").is_array() || c.at("at").size() != 2) {
		why = refuse("place_column_row", "a place is \"at\" [column, row]");
		return false;
	}
	const int col = c.at("at").at(0).get<int>(), row = c.at("at").at(1).get<int>();
	if (x.place == Place::Bench && x.col >= 0) {
		// (Stage 423, GAME_SPEC §13 rack) a holder along the bench carries what it holds: one move of them all
		json carried = json::array({ x.id });
		for (const int held : places_of(*this, x)) {
			if (held >= 0) {
				carried.push_back(items[static_cast<size_t>(held)].id);
			}
		}
		if (carried.size() > 1) {
			return run(json{ { "do", "move" }, { "items", carried }, { "by", { col - x.col, row - x.row } } }, why);
		}
	}
	if (!on_grid(col, row, x.w, x.h)) {
		why = refuse("off_bench", "that is off the bench");
		return false;
	}
	const int there = standing_in(col, row, x.w, x.h, thing);
	if (there >= 0) {
		why = refuse("stands", "\"{value}\" stands there", { { "value", name_of(there) } });
		return false;
	}
	if (x.stands_in >= 0 && x.place == Place::In && chamber_of(items[static_cast<size_t>(x.stands_in)]) != nullptr && !lifts(items[static_cast<size_t>(x.stands_in)], why)) {
		return false; // (Stage 101) from under a bell jar, only once the jar is let up to the room's pressure
	}
	if (!take_off_drains(thing, why)) { // moved away from an outlet, or its outlet from what stood under it
		return false;
	}
	forget_trash(x.id); // carried out of the trash (Stage 34)
	leave_bath(thing); // (Stage 71) lifted out of the vessel it stood in
	const Item was = x;
	x.place = Place::Bench;
	x.col = col;
	x.row = row;
	leave_balances(thing, was); // lifted off a balance, which stays where it stood (Stage 50)
	return true;
}

// `move` (GAME_SPEC §13)
bool Lab::Impl::cmd_move(const json &c, std::string &why) {
	// several things along the bench together, by the same offset: all of them or none (GAME_SPEC §13);
	// equipment and signal parts alike, numbered as standing_in numbers them
	if (!c.contains("items") || !c.at("items").is_array() || c.at("items").empty() || !c.contains("by") || !c.at("by").is_array() || c.at("by").size() != 2) {
		why = refuse("move_items_columns_rows", "a move is {{\"items\": [...], \"by\": [columns, rows]}}");
		return false;
	}
	const int dc = c.at("by").at(0).get<int>(), dr = c.at("by").at(1).get<int>();
	const int n = static_cast<int>(items.size());
	std::vector<int> moving;
	for (const json &name : c.at("items")) {
		int thing = name.is_string() ? find(name.get<std::string>()) : -1;
		if (thing < 0 && name.is_string() && find_part(name.get<std::string>()) >= 0) {
			thing = n + find_part(name.get<std::string>());
			if (!parts[static_cast<size_t>(thing - n)].in.empty()) {
				why = refuse("circuit_moves", "\"{value}\" is in a circuit: it moves with it", { { "value", name.get<std::string>() } });
				return false;
			}
		}
		if (thing < 0) {
			why = refuse("no_such_item_move", "there is no such item to move: {value}", { { "value", name.dump() } });
			return false;
		}
		if (std::find(moving.begin(), moving.end(), thing) != moving.end()) {
			why = refuse("named_twice", "\"{value}\" is named twice", { { "value", name_of(thing) } });
			return false;
		}
		moving.push_back(thing);
	}
	// (Stage 1803, GAME_SPEC §13.24) A VESSEL IN THE HAND carries what stands in it, as a real hand does: a cup with a
	// thermometer in it is carried as the pair, not refused because the thermometer "depends on where it stands" (the
	// Judge, 2179, and the user's 2026-12-29). Only the hand's own carry does this, and only downward: what stands in
	// the held thing, and what stands in that.
	std::vector<int> passengers;
	const auto a_passenger = [&passengers](int thing) { return std::find(passengers.begin(), passengers.end(), thing) != passengers.end(); };
	for (size_t k = 0; k < moving.size(); ++k) { // (Stage 423, GAME_SPEC §13 rack) a holder carries what it holds
		if (moving[k] < n) {
			for (const int held : places_of(*this, items[static_cast<size_t>(moving[k])])) {
				if (held >= 0 && items[static_cast<size_t>(held)].place == Place::Bench && std::find(moving.begin(), moving.end(), held) == moving.end()) { // (Stage 468: a centrifuge's inside goes with it)
					moving.push_back(held);
				}
			}
		}
	}
	for (size_t k = 0; k < moving.size(); ++k) { // (Stage 1803) and the hand's vessel carries what stands in it
		if (moving[k] >= n || !(items[static_cast<size_t>(moving[k])].in_hand || a_passenger(moving[k]))) {
			continue;
		}
		for (size_t j = 0; j < items.size(); ++j) {
			const int inner = static_cast<int>(j);
			if (items[j].place == Place::In && items[j].stands_in == moving[k] && std::find(moving.begin(), moving.end(), inner) == moving.end()) {
				moving.push_back(inner);
				passengers.push_back(inner);
			}
		}
	}
	const auto footprint = [&](int thing, int &col, int &row, int &w, int &h) {
		if (thing >= n) {
			const Part &p = parts[static_cast<size_t>(thing - n)];
			col = p.col;
			row = p.row;
			w = h = 1;
		} else {
			const Item &x = items[static_cast<size_t>(thing)];
			col = x.col;
			row = x.row;
			w = x.w;
			h = x.h;
		}
	};
	for (const int thing : moving) {
		if (thing < n) {
			const Item &x = items[static_cast<size_t>(thing)];
			if (!a_passenger(thing) && (x.kind == Kind::Tray || x.place != Place::Bench || joined(x))) { // (Stage 1803: a passenger stands IN the hand's vessel)
				why = refuse("cannot_moved_not_bench_joined_something", "\"{id}\" cannot be moved as it is: it is not on the bench, or it is joined to something", { { "id", x.id } });
				return false;
			}
			const int under_it = fixed_under(thing); // (Stage 1803: what the hand carries in it is no reason to refuse)
			if (const int fixed = under_it >= 0 && a_passenger(under_it) ? -1 : under_it; fixed >= 0) { // (a balance under it goes with it: Stage 50)
				why = refuse("cannot_moved_depends_where_stands", "\"{id}\" cannot be moved as it is: \"{id2}\" depends on where it stands", { { "id", x.id }, { "id2", items[static_cast<size_t>(fixed)].id } });
				return false;
			}
		}
		int col = 0, row = 0, w = 0, h = 0;
		footprint(thing, col, row, w, h);
		if (!on_grid(col + dc, row + dr, w, h)) {
			why = refuse("would_off_bench", "\"{value}\" would be off the bench", { { "value", name_of(thing) } });
			return false;
		}
	}
	for (const int thing : moving) {
		int col = 0, row = 0, w = 0, h = 0;
		footprint(thing, col, row, w, h);
		for (int other = 0; other < n + static_cast<int>(parts.size()); ++other) {
			if (std::find(moving.begin(), moving.end(), other) != moving.end() || (other < n && (items[static_cast<size_t>(other)].place != Place::Bench || items[static_cast<size_t>(other)].col < 0 || items[static_cast<size_t>(other)].kind == Kind::Mark))) { // (Stage 1559: a mark takes no room)
				continue;
			}
			int oc = 0, orow = 0, ow = 0, oh = 0;
			footprint(other, oc, orow, ow, oh);
			if (col + dc < oc + ow && oc < col + dc + w && row + dr < orow + oh && orow < row + dr + h) {
				why = refuse("stands_where_would_go", "\"{value}\" stands where \"{value2}\" would go", { { "value", name_of(other) }, { "value2", name_of(thing) } });
				return false;
			}
		}
	}
	// a drain whose two ends both move stays; one with one end moving comes off
	const auto in_move = [&](int i) { return std::find(moving.begin(), moving.end(), i) != moving.end(); };
	for (size_t u = 0; u < items.size() && (dc != 0 || dr != 0); ++u) {
		const int lower = items[u].drains_to;
		if (lower >= 0 && in_move(static_cast<int>(u)) != in_move(lower) && !take_off_drain(u, why)) {
			return false;
		}
	}
	for (const int thing : moving) {
		if (thing >= n) {
			parts[static_cast<size_t>(thing - n)].col += dc;
			parts[static_cast<size_t>(thing - n)].row += dr;
		} else {
			Item &x = items[static_cast<size_t>(thing)];
			const Item was = x;
			x.col += dc;
			x.row += dr;
			// (Stage 1803) what the hand carries away leaves the burner it was lifted off: the record the picture is
			// drawn from goes here, where the vessel is already somewhere else, and not at the lift
			if (x.in_hand) {
				off_burner(thing, was);
			}
			if (!x.in_hand) { // (Stage 1708) a move of what is not in the hand is a carry in one command: lifted, carried, set down
				x.in_hand = true;
				track_hold(x, true);
				x.in_hand = false;
				track_hold(x, false);
				read_view.valid = false; // (the pretend set-down may have said a notice and opened a record)
			}
		}
	}
	return true;
}

// `stow` (GAME_SPEC §13)
bool Lab::Impl::cmd_stow(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "stow" && c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) < 0 && find_part(c.at("item").get<std::string>()) >= 0) {
		return run(json{ { "do", "scrap" }, { "part", c.at("item") } }, why); // a part back in the drawer
	}
	if (what == "stow") {
		int thing = -1;
		if (!c.contains("item") || !c.at("item").is_string() || (thing = find_or_take(c.at("item").get<std::string>(), why)) < 0) {
			const bool binned_part = c.contains("item") && c.at("item").is_string() && find_binned(c.at("item").get<std::string>()) >= 0;
			why = binned_part ? refuse("trash_restore_first_2", "\"{item}\" is in the trash: restore it first", { { "item", c.at("item").get<std::string>() } }) : refuse("no_such_item_stow", "there is no such item to stow");
			return false;
		}
		Item &x = items[static_cast<size_t>(thing)];
		const bool free = x.kind != Kind::Tray && (x.place == Place::Bench || x.place == Place::Trash) && x.holds < 0 && fixed_under(thing) < 0; // from the trash too (Stage 34)
		if (!free) {
			why = refuse("cannot_put_storage", "\"{id}\" cannot be put in storage as it is", { { "id", x.id } });
			return false;
		}
		if (!take_off_drains(thing, why)) {
			return false;
		}
		forget_trash(x.id);
		const Item was = x;
		to_storage(x);
		x.col = x.row = -1;
		leave_balances(thing, was); // (Stage 50)
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `trash` (GAME_SPEC §13)
bool Lab::Impl::cmd_trash(const json &c, std::string &why) {
	// into the trash (GAME_SPEC §13, Stage 34): an item from the bench or the cabinet, as it is stowed; a
	// signal part with all it holds, its settings kept. Past the trash's capacity the oldest leaves it.
	if (!c.contains("item") || !c.at("item").is_string()) {
		why = refuse("command_needs_item", "the command needs \"item\"");
		return false;
	}
	const std::string id = c.at("item").get<std::string>();
	if (in_trash(id)) {
		why = refuse("already_trash", "\"{id}\" is already in the trash", { { "id", id } });
		return false;
	}
	const int thing = find(id);
	if (thing < 0 && find_part(id) < 0) {
		why = refuse("no_such_item_trash", "there is no such item to trash");
		return false;
	}
	if (thing < 0) {
		bin_part(id);
		trash.push_back(Binned{ id, true, -1, -1 });
		trim_trash();
		return true;
	}
	Item &x = items[static_cast<size_t>(thing)];
	std::string no;
	if (x.kind == Kind::Tray) {
		no = "the tray is the bench's own: it does not go in the trash";
	} else if (x.place == Place::On || x.place == Place::Under) {
		const int other = x.place == Place::On ? x.on : x.under;
		no = "\"" + x.id + "\" is " + (x.place == Place::On ? "on" : "under") + " \"" + (other >= 0 ? items[static_cast<size_t>(other)].id : std::string("something")) + "\": take it away first";
	} else if (x.holds >= 0) {
		no = "\"" + x.id + "\" has \"" + items[static_cast<size_t>(x.holds)].id + "\" on it: take it off first";
	}
	if (const int fixed = fixed_under(thing); no.empty() && fixed >= 0) { // (a balance is left behind: Stage 50)
		no = "\"" + x.id + "\" stands over \"" + items[static_cast<size_t>(fixed)].id + "\": take the burner away first";
	}
	if (!no.empty()) {
		why = no;
		return false;
	}
	if (!take_off_drains(thing, why)) {
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	trash.push_back(Binned{ x.id, false, x.place == Place::Bench ? x.col : -1, x.place == Place::Bench ? x.row : -1 });
	const Item was = x;
	x.place = Place::Trash;
	x.col = x.row = -1;
	leave_balances(thing, was); // (Stage 50)
	if (!freeze_item(items[static_cast<size_t>(thing)], true, why)) { // (Stage 61: frozen as it goes in)
		return false;
	}
	trim_trash();
	return true;
}

// `empty_trash` (GAME_SPEC §13)
bool Lab::Impl::cmd_empty_trash(const json &, std::string &why) {
	// the trash emptied (Stage 38): everything in it leaves for good, as the oldest does past its capacity: an
	// item to the cabinet (it holds matter, which nothing destroys), a part scrapped with all it holds
	if (trash.empty()) {
		why = refuse("trash_empty", "the trash is empty");
		return false;
	}
	const size_t count = trash.size();
	while (!trash.empty()) {
		const Binned oldest = trash.front();
		trash.erase(trash.begin());
		if (oldest.part) {
			unbin_part(oldest.id, true);
		} else if (!retire_item(items[static_cast<size_t>(find(oldest.id))], why)) {
			return false;
		}
	}
	note(Notice::Detail, "", text_of("the trash was emptied: %.0f things, out of the world", static_cast<double>(count)));
	return true;
}

// `restore` (GAME_SPEC §13)
bool Lab::Impl::cmd_restore(const json &c, std::string &why) {
	// out of the trash, back where it was (Stage 34): the newest, or the one named
	if (c.contains("item") && !c.at("item").is_string()) {
		why = refuse("restore_names_item_none_newest_trash", "a restore names an \"item\", or none: the newest in the trash");
		return false;
	}
	if (!c.contains("item") && trash.empty()) {
		why = refuse("trash_empty", "the trash is empty");
		return false;
	}
	const std::string id = c.contains("item") ? c.at("item").get<std::string>() : trash.back().id;
	const int at = trash_at(id);
	if (at < 0) {
		const int inner = find_binned(id);
		why = inner >= 0 ? refuse("trash_restore", "\"{id}\" is in \"{value}\", in the trash: restore that", { { "id", id }, { "value", binned[static_cast<size_t>(inner)].in } }) : refuse("not_trash", "\"{id}\" is not in the trash", { { "id", id } });
		return false;
	}
	const Binned b = trash[static_cast<size_t>(at)];
	if (b.part) {
		// to its square, on the bench or in the circuit it was in; taken, it stays in the trash
		const Part &p = binned[static_cast<size_t>(find_binned(id))];
		std::string taken_by;
		if (!square_free(p.in, p.col, p.row, -1, taken_by)) {
			why = refuse("cannot_go_back_where_was_stays", "\"{id}\" cannot go back where it was: {taken_by}. It stays in the trash: place it on a free square", { { "id", id }, { "taken_by", taken_by } });
			return false;
		}
		unbin_part(id, false);
	} else {
		// to its square, or to Storage: where it came from, or because its square is taken; thawed, as it went in
		Item &x = items[static_cast<size_t>(find(id))];
		if (!freeze_item(x, false, why)) {
			return false;
		}
		const int there = b.col >= 0 ? standing_in(b.col, b.row, x.w, x.h) : -1;
		if (b.col >= 0 && there < 0 && on_grid(b.col, b.row, x.w, x.h) && !(x.kind == Kind::Vessel && x.burst)) {
			x.place = Place::Bench;
			x.col = b.col;
			x.row = b.row;
		} else {
			to_storage(x);
			if (there >= 0) {
				note(Notice::Detail, x.id, x.id + " went to storage: \"" + name_of(there) + "\" stands where it stood");
			}
		}
	}
	trash.erase(trash.begin() + at);
	return true;
}

// `part` (GAME_SPEC §13)
bool Lab::Impl::cmd_part(const json &c, std::string &why) {
	// ---- signals (§13.3)
	PartKind kind = PartKind::Timer;
	if (!c.contains("kind") || !c.at("kind").is_string() || !part_kind_of(c.at("kind").get<std::string>(), kind) || kind == PartKind::Circuit) {
		why = refuse("part_s_kind_timer_monitor_alarm", "a part's \"kind\" is timer, monitor, alarm, notice or writer (a circuit is made of parts: \"circuit\")");
		return false;
	}
	if (!c.contains("at") || !c.at("at").is_array() || c.at("at").size() != 2) {
		why = refuse("part_made_column_row", "a part is made \"at\" [column, row]");
		return false;
	}
	const int col = c.at("at").at(0).get<int>(), row = c.at("at").at(1).get<int>();
	const std::string in = c.value("in", std::string());
	if (!square_free(in, col, row, -1, why)) {
		return false;
	}
	Part p;
	p.kind = kind;
	p.notice_level = kind == PartKind::Writer ? static_cast<int>(Notice::Event) : p.notice_level;
	p.col = col;
	p.row = row;
	p.in = in;
	int64_t &count = made[static_cast<int>(kind)];
	p.id = c.value("id", std::string());
	if (p.id.empty()) {
		do {
			p.id = std::string(part_kind_name(kind)) + std::to_string(++count);
		} while (taken(p.id));
	} else if (taken(p.id)) {
		why = refuse("taken", "\"{id}\" is taken", { { "id", p.id } });
		return false;
	}
	parts.push_back(p);
	return true;
}

// `scrap` (GAME_SPEC §13)
bool Lab::Impl::cmd_scrap(const json &c, std::string &why) {
	int at = -1;
	if (!part(c, "part", std::nullopt, at, why)) {
		return false;
	}
	for (const std::string &id : held_by(parts, parts[static_cast<size_t>(at)].id)) { // a circuit goes with all it holds
		std::erase_if(wires, [&](const Wire &w) { return w.from == id || w.to == id; });
		std::erase_if(rigs, [&](const Rig &r) { return r.from == id || (r.control == "reset" && r.item == id); });
		std::erase_if(controls, [&](const ControlSetting &s) { return s.item == id; });
		std::erase_if(parts, [&](const Part &p) { return p.id == id; });
	}
	return true;
}

// `sense`, `unsense` (GAME_SPEC §13)
bool Lab::Impl::cmd_sense(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// what a monitor reads, drawn from its sensing port (§13.3, Stage 26): another item forgets its quantity
	int at = -1;
	if (!part(c, "part", std::nullopt, at, why)) {
		return false;
	}
	Part &p = parts[static_cast<size_t>(at)];
	if (!senses(p.kind)) {
		why = refuse("senses_nothing_monitor_controller_senses_item", "\"{id}\" senses nothing: a monitor or a controller senses an item", { { "id", p.id } });
		return false;
	}
	if (what == "unsense") {
		p.quantity = Quantity{};
		p.watching = false;
		p.last.reset();
		retune(p, false);
		drop_trial(p.id); // (Stage 39)
		return true;
	}
	const std::string item = c.value("item", std::string());
	const int i = find(item);
	if (i < 0 || items[static_cast<size_t>(i)].kind == Kind::Tray) {
		why = refuse("monitor_senses_vessel_balloon_burner_no", "a monitor senses a vessel, a balloon or a burner: there is no \"{item}\"", { { "item", item } });
		return false;
	}
	if (p.quantity.item != item) {
		p.quantity = Quantity{ item, "", "g" };
		p.watching = false;
		p.last.reset();
		retune(p, false);
		drop_trial(p.id); // (Stage 39)
	}
	return true;
}

// `set` (GAME_SPEC §13)
bool Lab::Impl::cmd_set(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	int at = -1;
	if (!part(c, "part", std::nullopt, at, why)) {
		return false;
	}
	Part &p = parts[static_cast<size_t>(at)];
	if (p.kind == PartKind::Timer) {
		const double seconds = number(c, "seconds", -1.0);
		if (!(seconds > 0.0) || seconds > 360000.0) {
			why = refuse("timer_set_seconds_more_than_none", "a timer is set to \"seconds\", more than none and at most 100 hours");
			return false;
		}
		p.preset = std::max<int64_t>(1, ticks_of(seconds)); // (Stage 115: to the tick)
		reset(p);
		return true;
	}
	if (p.kind == PartKind::Notice) {
		Notice::Level level = Notice::Warning;
		if (!c.contains("level") || !c.at("level").is_string() || !level_of(c.at("level").get<std::string>(), level)) {
			why = refuse("notice_part_set_level_detail_event", "a notice part is set to a \"level\": detail, event, warning or danger");
			return false;
		}
		const std::string about = c.value("item", std::string());
		if (!about.empty() && find(about) < 0 && find_part(about) < 0 && find_goal(about) < 0) {
			why = refuse("no_hear_about", "there is no \"{about}\" for it to hear about", { { "about", about } });
			return false;
		}
		const std::string contains = c.value("contains", std::string());
		if (contains.size() > MAX_CONTAINS) {
			why = text_of("a notice part's text is at most %.0f characters", static_cast<double>(MAX_CONTAINS));
			return false;
		}
		const double seconds = number(c, "seconds", 1.0 / 60.0);
		if (!(seconds > 0.0) || seconds > 3600.0) {
			why = refuse("notice_part_signals_seconds_more_than", "a notice part signals for \"seconds\", more than none and at most an hour");
			return false;
		}
		p.notice_level = static_cast<int>(level);
		p.quantity.item = about;
		p.contains = contains;
		p.hold = std::max<int64_t>(1, ticks_of(seconds));
		p.held = 0;
		return true;
	}
	if (p.kind == PartKind::Writer) {
		Notice::Level level = Notice::Event;
		if (!c.contains("level") || !c.at("level").is_string() || !level_of(c.at("level").get<std::string>(), level)) {
			why = refuse("writer_set_level_detail_event_warning", "a writer is set to a \"level\": detail, event, warning or danger");
			return false;
		}
		const std::string about = c.value("item", std::string()), says = c.value("says", std::string());
		if (!about.empty() && find(about) < 0 && find_part(about) < 0 && find_goal(about) < 0) {
			why = refuse("no_write_about", "there is no \"{about}\" for it to write about", { { "about", about } });
			return false;
		}
		if (says.size() > MAX_SAYS) {
			why = text_of("a writer's words are at most %.0f characters", static_cast<double>(MAX_SAYS));
			return false;
		}
		int writes = 0;
		if (c.contains("writes") && (!c.at("writes").is_string() || !writes_of(c.at("writes").get<std::string>(), writes))) {
			why = refuse("writer_writes_when_input_turns_off", "a writer \"writes\" when its input turns \"on\", \"off\", or on either \"change\"");
			return false;
		}
		p.notice_level = static_cast<int>(level);
		p.quantity.item = about;
		p.says = says;
		p.writes = writes;
		return true;
	}
	if (p.kind != PartKind::Monitor && p.kind != PartKind::Controller) {
		why = refuse("has_nothing_set", "a{value} has nothing to set", { { "value", (p.kind == PartKind::Alarm ? "n alarm" : " circuit") } });
		return false;
	}
	Quantity q;
	q.item = c.value("item", p.quantity.item); // what it senses, unless the command names an item: then it senses that
	q.what = c.value("what", std::string());
	q.measure = c.value("measure", std::string("g"));
	if (q.what == "met" ? find_goal(q.item) < 0 : find(q.item) < 0 || items[static_cast<size_t>(find(q.item))].kind == Kind::Tray) {
		why = q.what == "met"	? "a monitor reads \"met\" of a goal: there is no goal \"" + q.item + "\""
				: q.item.empty() ? "\"" + p.id + "\" senses nothing: sense an item first, or name its \"item\""
								 : "a monitor watches an item on the bench: there is no \"" + q.item + "\"";
		return false;
	}
	if (!valid(table(), q, why)) {
		return false;
	}
	if (p.kind == PartKind::Controller) {
		// a target and a speed (Stage 26); then it tries what it controls, to tune itself
		if (q.what == "met") {
			why = refuse("controller_holds_quantity_item_not_goal", "a controller holds a quantity of an item, not a goal");
			return false;
		}
		if (!c.contains("target") || !c.at("target").is_number() || !std::isfinite(c.at("target").get<double>())) {
			why = refuse("controller_set_target_value_holds_quantity", "a controller is set to a \"target\": the value it holds the quantity at");
			return false;
		}
		const std::string speed = c.value("speed", std::string("normal"));
		if (speed != "gentle" && speed != "normal" && speed != "fast") {
			why = refuse("controller_s_speed_gentle_normal_fast", "a controller's \"speed\" is gentle, normal or fast");
			return false;
		}
		p.watching = true;
		p.quantity = q;
		p.target = c.at("target").get<double>();
		p.speed = speed == "gentle" ? 0 : speed == "normal" ? 1 : 2;
		tune(at);
		return true;
	}
	Comparison cmp;
	if (!c.contains("compare") || !c.at("compare").is_string() || !op_of(c.at("compare").get<std::string>(), cmp.op)) {
		why = refuse("monitor_compares_compare_above_below_least", "a monitor compares: \"compare\" is above, below, at_least, at_most, reaches, between or outside");
		return false;
	}
	if (two_values(cmp.op)) {
		if (!c.contains("values") || !c.at("values").is_array() || c.at("values").size() != 2 || !c.at("values")[0].is_number() || !c.at("values")[1].is_number()) {
			why = refuse("compares_values_low_high", "\"{compare}\" compares with \"values\": [low, high]", { { "compare", c.at("compare").get<std::string>() } });
			return false;
		}
		cmp.a = c.at("values")[0].get<double>();
		cmp.b = c.at("values")[1].get<double>();
	} else {
		if (!c.contains("value") || !c.at("value").is_number()) {
			why = refuse("compares_one_value", "\"{compare}\" compares with one \"value\"", { { "compare", c.at("compare").get<std::string>() } });
			return false;
		}
		cmp.a = c.at("value").get<double>();
	}
	if (!valid(cmp, why)) {
		return false;
	}
	p.watching = true;
	p.quantity = q;
	p.comparison = cmp;
	p.last.reset(); // "reaches" starts again
	return true;
}

// `wire`, `unwire` (GAME_SPEC §13)
bool Lab::Impl::cmd_wire(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	int from = -1, to = -1;
	if (!part(c, "from", std::nullopt, from, why) || !part(c, "to", std::nullopt, to, why)) {
		return false;
	}
	const Wire w{ parts[static_cast<size_t>(from)].id, parts[static_cast<size_t>(to)].id };
	const auto there = std::find(wires.begin(), wires.end(), w);
	if (what == "unwire") {
		if (there == wires.end()) {
			why = refuse("no_wire_runs_from", "no wire runs from \"{value}\" to \"{value2}\"", { { "value", w.from }, { "value2", w.to } });
			return false;
		}
		wires.erase(there);
		return true;
	}
	if (parts[static_cast<size_t>(from)].kind == PartKind::Alarm || parts[static_cast<size_t>(from)].kind == PartKind::Writer) {
		why = refuse("sends_no_signal_has_no_output", "{value} sends no signal: it has no output to wire", { { "value", std::string(parts[static_cast<size_t>(from)].kind == PartKind::Alarm ? "an alarm" : "a writer") } });
		return false;
	}
	if (parts[static_cast<size_t>(from)].kind == PartKind::Circuit || parts[static_cast<size_t>(to)].kind == PartKind::Circuit) {
		why = refuse("circuit_wired_parts_open", "a circuit is wired by the parts in it: open it");
		return false;
	}
	if (there != wires.end()) {
		why = refuse("wire_already_runs_from", "a wire already runs from \"{value}\" to \"{value2}\"", { { "value", w.from }, { "value2", w.to } });
		return false;
	}
	wires.push_back(w);
	return true;
}

// `rig`, `unrig` (GAME_SPEC §13)
bool Lab::Impl::cmd_rig(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	int from = -1;
	if (!part(c, "from", std::nullopt, from, why)) {
		return false;
	}
	Rig r;
	r.from = parts[static_cast<size_t>(from)].id;
	r.item = c.value("item", std::string());
	r.control = c.value("control", std::string());
	const auto same = [&](const Rig &o) { return o.from == r.from && o.item == r.item && o.control == r.control; };
	const auto there = std::find_if(rigs.begin(), rigs.end(), same);
	if (what == "unrig") {
		if (there == rigs.end()) {
			why = refuse("no_rig_runs_from", "no rig runs from \"{value}\" to the {value2} of \"{item}\"", { { "value", r.from }, { "value2", r.control }, { "item", r.item } });
			return false;
		}
		rigs.erase(there);
		if (parts[static_cast<size_t>(from)].kind == PartKind::Controller) {
			tune(from); // what it controls is not what it was
		}
		return true;
	}
	if (!sends(parts[static_cast<size_t>(from)].kind)) {
		why = parts[static_cast<size_t>(from)].kind == PartKind::Circuit ? refuse("circuit_rigged_parts_open", "a circuit is rigged by the parts in it: open it") : refuse("sends_no_signal_has_no_output_2", "{value} sends no signal: it has no output to rig", { { "value", std::string(parts[static_cast<size_t>(from)].kind == PartKind::Alarm ? "an alarm" : "a writer") } });
		return false;
	}
	const bool targets = r.control == "reset" ? find_part(r.item) >= 0 && parts[static_cast<size_t>(find_part(r.item))].kind == PartKind::Timer
							: control_now(r.item, r.control).has_value();
	if (!targets) {
		why = refuse("no_rig_vessel_s_stir_burner", "there is no {value} on \"{item}\" to rig: a vessel's stir, a burner's valve, an upside-down vessel's cap, a timer's reset", { { "value", r.control }, { "item", r.item } });
		return false;
	}
	if (there != rigs.end()) {
		why = refuse("rig_already_runs_from", "a rig already runs from \"{value}\" to the {value2} of \"{item}\"", { { "value", r.from }, { "value2", r.control }, { "item", r.item } });
		return false;
	}
	if (parts[static_cast<size_t>(from)].kind == PartKind::Controller) {
		// it follows the controller's level: a valve to it, stirring by PWM (Stage 26)
		if (r.control != "valve" && r.control != "stir" && r.control != "cap") {
			why = refuse("controller_s_rig_follows_level_burner", "a controller's rig follows its level: a burner's valve, a cap's opening, or a vessel's stirring by PWM; a timer's reset cannot");
			return false;
		}
		if (c.contains("on") || c.contains("off") || c.contains("change")) {
			why = refuse("controller_s_rig_has_no_settings", "a controller's rig has no settings: the control follows its level");
			return false;
		}
		if (there != rigs.end()) {
			why = refuse("rig_already_runs_from", "a rig already runs from \"{value}\" to the {value2} of \"{item}\"", { { "value", r.from }, { "value2", r.control }, { "item", r.item } });
			return false;
		}
		r.follow = true;
		rigs.push_back(r);
		tune(from);
		return true;
	}
	r.change = c.contains("change");
	if (r.change && (c.contains("on") || c.contains("off"))) {
		why = refuse("rig_acts_signal_s_change_turning", "a rig acts on its signal's \"change\", or on its turning \"on\" and \"off\": not both");
		return false;
	}
	if ((r.change && !setting_of(r.control, c.at("change"), r.any, why)) || (c.contains("on") && !setting_of(r.control, c.at("on"), r.on, why)) ||
			(c.contains("off") && !setting_of(r.control, c.at("off"), r.off, why))) {
		return false;
	}
	r.seen = parts[static_cast<size_t>(from)].out; // it acts from the source's next change
	rigs.push_back(r);
	return true;
}

// `circuit` (GAME_SPEC §13)
bool Lab::Impl::cmd_circuit(const json &c, std::string &why) {
	// signal parts on the bench, circuits too, into a new circuit on a free square (§13.3)
	if (!c.contains("parts") || !c.at("parts").is_array() || c.at("parts").empty()) {
		why = refuse("circuit_made_parts", "a circuit is made of \"parts\": [...]");
		return false;
	}
	std::vector<int> into;
	int left = 1 << 30, top = 1 << 30, right = -1, bottom = -1;
	for (const json &name : c.at("parts")) {
		const int at = name.is_string() ? find_part(name.get<std::string>()) : -1;
		if (at < 0 || !parts[static_cast<size_t>(at)].in.empty() || std::find(into.begin(), into.end(), at) != into.end()) {
			why = refuse("circuit_made_signal_parts_bench_each", "a circuit is made of signal parts on the bench, each once: {value}", { { "value", name.dump() } });
			return false;
		}
		const Part &p = parts[static_cast<size_t>(at)];
		into.push_back(at);
		left = std::min(left, p.col);
		top = std::min(top, p.row);
		right = std::max(right, p.col);
		bottom = std::max(bottom, p.row);
	}
	Part k;
	k.kind = PartKind::Circuit;
	k.inner_w = std::max(right - left + 1, 6);
	k.inner_h = std::max(bottom - top + 1, 4);
	k.id = c.value("id", std::string());
	if (k.id.empty()) {
		do {
			k.id = "circuit" + std::to_string(++made[static_cast<int>(PartKind::Circuit)]);
		} while (taken(k.id));
	} else if (taken(k.id)) {
		why = refuse("taken", "\"{id}\" is taken", { { "id", k.id } });
		return false;
	}
	// the parts leave the bench, keeping their layout inside; the circuit takes the free
	// square nearest their top-left: rows by distance from it, then columns, the left first
	for (const int at : into) {
		Part &p = parts[static_cast<size_t>(at)];
		p.in = k.id;
		p.col -= left;
		p.row -= top;
	}
	bool placed = false;
	for (int dr = 0; dr <= rows && !placed; ++dr) {
		for (const int row : { top - dr, top + dr }) {
			for (int dc = 0; dc <= cols && !placed; ++dc) {
				for (const int col : { left - dc, left + dc }) {
					if (!placed && on_grid(col, row, 1, 1) && standing_in(col, row, 1, 1) < 0) {
						k.col = col;
						k.row = row;
						placed = true;
					}
				}
			}
		}
	}
	if (!placed) {
		for (const int at : into) { // as they were
			Part &p = parts[static_cast<size_t>(at)];
			p.in.clear();
			p.col += left;
			p.row += top;
		}
		why = refuse("no_free_square_bench_circuit", "there is no free square on the bench for the circuit");
		return false;
	}
	parts.push_back(k);
	return true;
}

// `uncircuit` (GAME_SPEC §13)
bool Lab::Impl::cmd_uncircuit(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// a circuit's parts back on the bench, as they lie in it, from its square or the nearest place they fit
	int at = -1;
	if (!part(c, "circuit", PartKind::Circuit, at, why)) {
		return false;
	}
	const Part k = parts[static_cast<size_t>(at)];
	if (!k.in.empty()) {
		why = refuse("circuit_open_one_first", "\"{id}\" is in a circuit: open that one first", { { "id", k.id } });
		return false;
	}
	std::vector<size_t> held;
	for (size_t i = 0; i < parts.size(); ++i) {
		if (parts[i].in == k.id) {
			held.push_back(i);
		}
	}
	const int self = static_cast<int>(items.size()) + at;
	const auto fits = [&](int col, int row) {
		for (const size_t i : held) {
			const int x = col + parts[i].col, y = row + parts[i].row;
			const int there = standing_in(x, y, 1, 1, self);
			if (!on_grid(x, y, 1, 1) || there >= 0) {
				return false;
			}
		}
		return true;
	};
	for (int dr = 0; dr <= rows; ++dr) {
		for (const int row : { k.row - dr, k.row + dr }) {
			for (int dc = 0; dc <= cols; ++dc) {
				for (const int col : { k.col - dc, k.col + dc }) {
					if (fits(col, row)) {
						for (const size_t i : held) {
							parts[i].in.clear();
							parts[i].col += col;
							parts[i].row += row;
						}
						parts.erase(parts.begin() + at);
						return true;
					}
				}
			}
		}
	}
	why = refuse("no_room_bench_what_holds", "there is no room on the bench for what \"{id}\" holds", { { "id", k.id } });
	return false;
}

// `reset` (GAME_SPEC §13)
bool Lab::Impl::cmd_reset(const json &c, std::string &why) {
	int at = -1;
	if (!part(c, "timer", PartKind::Timer, at, why)) {
		return false;
	}
	set_control(parts[static_cast<size_t>(at)].id, "reset", 1.0, "player");
	return true;
}

// `ack` (GAME_SPEC §13)
bool Lab::Impl::cmd_ack(const json &c, std::string &why) {
	// the player answers ringing alarms: the one named, or all of them
	if (c.contains("alarm")) {
		int at = -1;
		if (!part(c, "alarm", PartKind::Alarm, at, why)) {
			return false;
		}
		parts[static_cast<size_t>(at)].ringing = false;
		return true;
	}
	for (Part &p : parts) {
		p.ringing = false;
	}
	return true;
}

// `heat` (GAME_SPEC §13)
bool Lab::Impl::cmd_heat(const json &c, std::string &why) {
	int burner = -1, vessel = -1;
	if (!item(c, "burner", Kind::Burner, burner, why) || !item(c, "vessel", Kind::Vessel, vessel, why)) {
		return false;
	}
	Item &flame = items[static_cast<size_t>(burner)];
	if (!flame.lamp.empty()) {
		why = refuse("lamp_heats_nothing", "\"{id}\" is a lamp: it heats nothing", { { "id", flame.id } });
		return false;
	}
	if (flame.stands_in >= 0 && flame.place == Place::In) { // (Stage 783) a burner standing in a vessel heats nothing over it
		why = refuse("take_out_first", "\"{id}\" {value}: take it out first", { { "id", flame.id }, { "value", "stands in a vessel" } });
		return false;
	}
	for (const Item &o : items) { // (Stage 124) a spirit burner weighed goes under nothing until it is off the balance
		if (o.under == burner && stands_under(o.kind)) {
			why = refuse("stands_take_off_first", "\"{id}\" stands on \"{id2}\": take it off first", { { "id", flame.id }, { "id2", o.id } });
			return false;
		}
	}
	if (!on_bench(items[static_cast<size_t>(vessel)], why)) {
		return false;
	}
	// (Stage 1803) a burner whose vessel is IN THE HAND is free for another: the record it keeps is the picture's, held
	// only until that vessel is set down somewhere, and a second vessel set over the flame takes it -- the held one then
	// has nowhere to go back to, which the bench says in its own words ("put down beside ..., its place is taken")
	if (flame.under >= 0 && items[static_cast<size_t>(flame.under)].in_hand) {
		const Item held = items[static_cast<size_t>(flame.under)];
		off_burner(flame.under, held); // (its way back is LEFT pointing at this burner: the hand finds it taken when it lets go)
	}
	if (flame.under >= 0) {
		why = refuse("already_under", "\"{id}\" is already under \"{id2}\"", { { "id", flame.id }, { "id2", items[static_cast<size_t>(flame.under)].id } });
		return false;
	}
	for (size_t o = 0; o < items.size(); ++o) { // one thing under a vessel: a burner or a balance (Stage 50)
		const Item &other = items[o];
		if (other.under == vessel) {
			if (const KindDef *pan = kind_def(other.kind); flame.oven && pan != nullptr && pan == kind_taking("unweigh")) {
				// (Stage 85) into an oven from a balance's pan: the balance left on its own square (Stage 184: the kind
				// a vessel is unweighed from, by its entry)
				const int col = other.col, row = other.row;
				if (!run(json{ { "do", "unweigh" }, { pan->name, other.id } }, why)) {
					return false;
				}
				Item &scale = items[o];
				if (col >= 0 && scale.place == Place::Bench && (scale.col != col || scale.row != row)) {
					const int was_col = scale.col, was_row = scale.row;
					scale.col = scale.row = -1;
					const int there = standing_in(col, row, scale.w, scale.h);
					scale.col = there < 0 || there == vessel ? col : was_col;
					scale.row = there < 0 || there == vessel ? row : was_row;
				}
				continue;
			}
			why = refuse("stands_over_take_away_first", "\"{id}\" stands over \"{id2}\": take it away first", { { "id", items[static_cast<size_t>(vessel)].id }, { "id2", other.id } });
			return false;
		}
	}
	const Item &heated = items[static_cast<size_t>(vessel)];
	const CellId over = heated.rings.empty() ? heated.cell : heated.rings.front(); // (its floor, Stage 53)
	if (world().connect(over, flame_cell(flame), PHASES_NONE, &flame.heats, flame.gas.on ? 0.0 : flame.full * flame.valve) != Refusal::None) {
		why = refuse("burner_cannot_go", "the burner cannot go there");
		return false;
	}
	if (flame.oven) { // (Stage 85) an oven keeps its own square, to stand on again
		flame.home_col = flame.col;
		flame.home_row = flame.row;
	}
	// (Stage 1863, Stage 557's rule) the vessel put onto an oven or a burner that stands on the bench goes to it, its foot on
	// that one's and centred on it, as one set on a balance does. Where it cannot (joined to something, or no room for it
	// there) the burner goes under it where it stands, as without `onto`
	if (Item &x = items[static_cast<size_t>(vessel)]; c.value("onto", false) && flame.place == Place::Bench && !joined(x) && x.drains_to < 0 && x.pours_into < 0 && fixed_under(vessel) < 0 &&
			std::none_of(items.begin(), items.end(), [&](const Item &o) { return o.drains_to == vessel || o.pours_into == vessel; })) {
		const int col = flame.col + (flame.w - x.w) / 2, row = flame.row + flame.h - x.h;
		flame.place = Place::Under; // (its squares are the vessel's now)
		if (on_grid(col, row, x.w, x.h) && standing_in(col, row, x.w, x.h, vessel) < 0) {
			x.col = col;
			x.row = row;
		}
	}
	flame.under = vessel;
	flame.place = Place::Under;
	if (Item &given = items[static_cast<size_t>(vessel)]; given.in_hand && given.was_under == burner) {
		given.was_under = -1; // (Stage 1803) given back to it while it was held: a place of its own, not the one it was lifted off
	}
	set_burner(flame); // (Stage 514)
	return true;
}

// `unheat` (GAME_SPEC §13)
bool Lab::Impl::cmd_unheat(const json &c, std::string &why) {
	int burner = -1;
	if (!item(c, "burner", Kind::Burner, burner, why)) {
		return false;
	}
	Item &flame = items[static_cast<size_t>(burner)];
	if (flame.under < 0) {
		why = refuse("not_under_anything", "\"{id}\" is not under anything", { { "id", flame.id } });
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	world().disconnect(flame.heats);
	if (flame.gas.on) { // (Stage 538) and its soot's edges
		const int was = std::exchange(flame.under, -1);
		lay_soot(flame, nullptr);
		flame.under = was;
	}
	// it goes back beside the vessel if there is room, else to the cabinet
	const Item v = items[static_cast<size_t>(flame.under)];
	to_storage(flame);
	flame.col = flame.row = -1;
	flame.under = -1; // (its square's own, below)
	const int there = flame.oven && flame.home_col >= 0 ? standing_in(flame.home_col, flame.home_row, flame.w, flame.h) : -1;
	if (flame.oven && flame.home_col >= 0 && on_grid(flame.home_col, flame.home_row, flame.w, flame.h) && there < 0) {
		flame.place = Place::Bench; // (Stage 85) an oven back on its own square
		flame.col = flame.home_col;
		flame.row = flame.home_row;
	} else {
		set_beside(burner, v);
	}
	flame.under = -1;
	flame.heats = EdgeId{};
	return true;
}

// `weigh`, `insert` (GAME_SPEC §13)
bool Lab::Impl::cmd_weigh(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// a balance under a vessel (GAME_SPEC §13, Stage 50), as a burner goes under one: from the bench or straight
	// from the cabinet; a spectrophotometer under a cuvette, the cuvette in its well (Stage 55). Neither joins
	// anything in the world.
	const bool weighs = what == "weigh";
	int balance = -1, vessel = -1;
	if (!instrument(c, nullptr, balance, why)) { // (Stage 184) a balance or a spectrophotometer: the kind taking the command
		return false;
	}
	if (!item(c, weighs ? "vessel" : "cuvette", Kind::Vessel, vessel, why)) {
		// (Stage 124) a spirit burner weighed, as one is before and after it burns; (Stage 151) an electrode, as a
		// cathode is before and after it is plated
		const int burner = weighs && c.contains("vessel") && c.at("vessel").is_string() ? find(c.at("vessel").get<std::string>()) : -1;
		if (burner < 0 || !(items[static_cast<size_t>(burner)].spirit.on || is_rod(items[static_cast<size_t>(burner)]))) {
			return false;
		}
		vessel = burner;
		why.clear();
	}
	Item &scale = items[static_cast<size_t>(balance)];
	const Item &v = items[static_cast<size_t>(vessel)];
	if (v.spirit.on && v.under >= 0) {
		why = refuse("under_take_out_first", "\"{id}\" is under \"{id2}\": take it out first", { { "id", v.id }, { "id2", items[static_cast<size_t>(v.under)].id } });
		return false;
	}
	if (v.kind != Kind::Vessel && !v.spirit.on && !is_rod(v)) {
		why = weighs ? refuse("balance_weighs_vessel_what", "a balance weighs a vessel, with what is on it") : refuse("spectrophotometer_s_well_takes_cuvette", "a spectrophotometer's well takes a cuvette");
		return false;
	}
	if (!weighs && v.glassware != "cuvette") {
		why = refuse("only_cuvette_fits_s_well", "only a cuvette fits \"{id}\"'s well", { { "id", scale.id } });
		return false;
	}
	if (!weighs && v.holds >= 0) {
		why = refuse("has_well_s_lid_closes_over", "\"{id}\" has \"{id2}\" on it: the well's lid closes over a cuvette alone", { { "id", v.id }, { "id2", items[static_cast<size_t>(v.holds)].id } });
		return false;
	}
	if (v.place == Place::Trash || ((v.place == Place::Cabinet || v.place == Place::Outbox) && !c.value("onto", false))) {
		on_bench(v, why);
		return false;
	}
	if (scale.place == Place::Trash) {
		why = refuse("trash", "\"{id}\" is in the trash", { { "id", scale.id } });
		return false;
	}
	if (scale.under >= 0) { // (Stage 689: what is in the way named, and how it is cleared)
		const std::string &there = items[static_cast<size_t>(scale.under)].id;
		why = weighs ? refuse("stands_take_off_first", "\"{id}\" stands on \"{id2}\": take it off first", { { "id", there }, { "id2", scale.id } })
					 : refuse("well_take_out_first", "\"{id}\" is in \"{id2}\"'s well: take it out first", { { "id", there }, { "id2", scale.id } });
		return false;
	}
	for (const Item &other : items) {
		if (other.under == vessel) {
			why = refuse("stands_over_take_away_first", "\"{id}\" stands over \"{id2}\": take it away first", { { "id", v.id }, { "id2", other.id } });
			return false;
		}
	}
	if (v.pours_into >= 0) {
		why = refuse("pouring_set_upright_first", "\"{id}\" is pouring: set it upright first", { { "id", v.id } });
		return false;
	}
	if (c.value("onto", false)) {
		// the vessel set on the balance where the balance stands (its foot on the balance's, centred on it), from the
		// bench or the cabinet; as `place` moves it
		if (scale.place != Place::Bench) {
			why = refuse("not_standing_bench_set_anything", "\"{id}\" is not standing on the bench to set anything on", { { "id", scale.id } });
			return false;
		}
		Item &x = items[static_cast<size_t>(vessel)];
		if (is_rod(x) && x.place == Place::In) {
			leave_bath(vessel); // (Stage 151) a rod lifted out of the vessel it stood in, onto the pan
			x.place = Place::Bench;
		}
		if (joined(x) || x.drains_to >= 0 || (x.place != Place::Bench && x.place != Place::Cabinet && x.place != Place::Outbox)) {
			why = refuse("cannot_moved_joined_something_handed", "\"{id}\" cannot be moved as it is: it is joined to something, or handed in", { { "id", x.id } });
			return false;
		}
		const int col = scale.col + (scale.w - x.w) / 2, row = scale.row + scale.h - x.h;
		if (!on_grid(col, row, x.w, x.h)) {
			why = refuse("does_not_fit_bench_over", "\"{id}\" does not fit on the bench over \"{id2}\"", { { "id", x.id }, { "id2", scale.id } });
			return false;
		}
		scale.place = Place::Under; // (its squares are the vessel's now)
		const int there = standing_in(col, row, x.w, x.h, vessel);
		scale.place = Place::Bench;
		if (there >= 0) {
			why = refuse("stands_where_would_stand", "\"{value}\" stands where \"{id}\" would stand on \"{id2}\"", { { "value", name_of(there) }, { "id", x.id }, { "id2", scale.id } });
			return false;
		}
		if (!take_off_drains(vessel, why)) {
			return false;
		}
		forget_trash(x.id);
		x.place = Place::Bench;
		x.col = col;
		x.row = row;
	} else if (!on_bench(v, why)) {
		return false;
	}
	scale.under = vessel;
	scale.place = Place::Under;
	return true;
}

// `unweigh`, `remove` (GAME_SPEC §13)
bool Lab::Impl::cmd_unweigh(const json &c, std::string &why) {
	int balance = -1;
	if (!instrument(c, nullptr, balance, why)) { // (Stage 184) a balance or a spectrophotometer: the kind taking the command
		return false;
	}
	Item &scale = items[static_cast<size_t>(balance)];
	if (scale.under < 0) {
		why = refuse("not_under_anything", "\"{id}\" is not under anything", { { "id", scale.id } });
		return false;
	}
	// it goes back beside the vessel if there is room, else to the cabinet
	const Item v = items[static_cast<size_t>(scale.under)];
	to_storage(scale);
	scale.col = scale.row = -1;
	set_beside(balance, v);
	scale.under = -1;
	return true;
}

// `load` (GAME_SPEC §13 rack, Stage 423)
bool Lab::Impl::cmd_load(const json &c, std::string &why) {
	// a vessel stood in a rack's place (the first free one, or the one named, from 1), its foot on the bench under the
	// rack's foot there; from the bench, or straight from the cabinet
	int rack = -1, thing = -1;
	if (!instrument(c, nullptr, rack, why) || !item(c, "item", Kind::Vessel, thing, why)) {
		return false;
	}
	if (spins(items[static_cast<size_t>(rack)].kind)) {
		return load_centrifuge(c, rack, thing, why); // (Stage 468)
	}
	const Item &r = items[static_cast<size_t>(rack)];
	Item &x = items[static_cast<size_t>(thing)];
	if (r.place != Place::Bench) {
		why = refuse("not_standing_bench_hold", "\"{id}\" is not standing on the bench to hold anything", { { "id", r.id } });
		return false;
	}
	const std::vector<int> held = places_of(*this, r);
	int at = 0;
	if (c.contains("place")) {
		if (!c.at("place").is_number_integer() || c.at("place").get<int>() < 1 || c.at("place").get<int>() > static_cast<int>(held.size())) {
			why = refuse("rack_places_are", "\"{id}\"'s places are 1 to {value}", { { "id", r.id }, { "value", std::to_string(held.size()) } });
			return false;
		}
		at = c.at("place").get<int>();
		if (const int there = held[static_cast<size_t>(at - 1)]; there >= 0 && there != thing) {
			why = refuse("rack_place_holds", "place {value} of \"{id}\" holds \"{id2}\"", { { "value", std::to_string(at) }, { "id", r.id }, { "id2", items[static_cast<size_t>(there)].id } });
			return false;
		}
	} else {
		for (size_t p = 0; p < held.size() && at == 0; ++p) {
			at = held[p] < 0 || held[p] == thing ? static_cast<int>(p) + 1 : 0;
		}
		if (at == 0) {
			why = refuse("rack_full", "\"{id}\" holds something at every place", { { "id", r.id } });
			return false;
		}
	}
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	const double hole_mm = instruments::rack().hole_mm;
	if (g == nullptr || g->widest() * 20.0 > hole_mm || x.w != 1) {
		why = refuse("does_not_fit_rack_holes", "\"{id}\" does not fit \"{id2}\"'s holes: they take a tube up to {value} mm across", { { "id", x.id }, { "id2", r.id }, { "value", text_of("%g", hole_mm) } });
		return false;
	}
	if (x.place == Place::Trash) {
		on_bench(x, why);
		return false;
	}
	if ((x.place != Place::Cabinet && x.place != Place::Bench && x.place != Place::Outbox && x.place != Place::In) || joined(x) || x.drains_to >= 0) {
		why = refuse("cannot_moved_joined_something_handed", "\"{id}\" cannot be moved as it is: it is joined to something, or handed in", { { "id", x.id } });
		return false;
	}
	if (x.pours_into >= 0) {
		why = refuse("pouring_set_upright_first", "\"{id}\" is pouring: set it upright first", { { "id", x.id } });
		return false;
	}
	if (const int fixed = fixed_under(thing); fixed >= 0) {
		why = refuse("cannot_moved_depends_where_stands", "\"{id}\" cannot be moved as it is: \"{id2}\" depends on where it stands", { { "id", x.id }, { "id2", items[static_cast<size_t>(fixed)].id } });
		return false;
	}
	if (x.stands_in >= 0 && x.place == Place::In && chamber_of(items[static_cast<size_t>(x.stands_in)]) != nullptr && !lifts(items[static_cast<size_t>(x.stands_in)], why)) {
		return false; // (from under a bell jar, only once the jar is let up to the room's pressure: as `place`)
	}
	const int col = r.col + at - 1, row = r.row + r.h - x.h;
	if (!on_grid(col, row, x.w, x.h)) {
		why = refuse("does_not_fit_bench_in", "\"{id}\" does not fit on the bench in \"{id2}\"", { { "id", x.id }, { "id2", r.id } });
		return false;
	}
	if (const int there = standing_in(col, row, x.w, x.h, thing, rack); there >= 0) {
		why = refuse("stands_where_would_stand_in", "\"{value}\" stands where \"{id}\" would stand in \"{id2}\"", { { "value", name_of(there) }, { "id", x.id }, { "id2", r.id } });
		return false;
	}
	if (!take_off_drains(thing, why)) {
		return false;
	}
	forget_trash(x.id);
	leave_bath(thing);
	const Item was = x;
	x.place = Place::Bench;
	x.col = col;
	x.row = row;
	x.held_by = rack;
	x.held_at = at;
	leave_balances(thing, was);
	return true;
}

// `unload` (GAME_SPEC §13 rack, Stage 423)
bool Lab::Impl::cmd_unload(const json &c, std::string &why) {
	// what a rack holds at a place (or the item named) set beside it on the bench, or else in storage
	int rack = -1;
	if (!instrument(c, nullptr, rack, why)) {
		return false;
	}
	if (spins(items[static_cast<size_t>(rack)].kind)) {
		return unload_centrifuge(c, rack, why); // (Stage 468)
	}
	const std::vector<int> held = places_of(*this, items[static_cast<size_t>(rack)]); // (of the lab's own item: by its place among them)
	const Item r = items[static_cast<size_t>(rack)];
	int thing = -1;
	if (c.contains("place")) {
		if (!c.at("place").is_number_integer() || c.at("place").get<int>() < 1 || c.at("place").get<int>() > static_cast<int>(held.size())) {
			why = refuse("rack_places_are", "\"{id}\"'s places are 1 to {value}", { { "id", r.id }, { "value", std::to_string(held.size()) } });
			return false;
		}
		thing = held[static_cast<size_t>(c.at("place").get<int>() - 1)];
	} else if (c.contains("item") && c.at("item").is_string()) {
		const int named = find(c.at("item").get<std::string>());
		thing = named >= 0 && std::find(held.begin(), held.end(), named) != held.end() ? named : -1;
	} else {
		why = refuse("unload_place_or_item", "an unload names a \"place\" or an \"item\"");
		return false;
	}
	if (thing < 0) {
		why = refuse("rack_holds_nothing_there", "\"{id}\" holds nothing there", { { "id", r.id } });
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	const Item was = x;
	x.col = x.row = -1; // (its own squares free while a place beside is sought)
	if (!set_beside(thing, r)) {
		x.col = was.col;
		x.row = was.row;
		why = refuse("no_room_beside", "there is no room on the bench beside \"{id}\"", { { "id", r.id } });
		return false;
	}
	x.held_by = -1;
	x.held_at = 0;
	leave_balances(thing, was);
	return true;
}

// `tune` (GAME_SPEC §13)
bool Lab::Impl::cmd_tune(const json &c, std::string &why) {
	// (Stage 55) a spectrophotometer's wavelength, to the nanometre; its blank stays as it was taken
	int spectro = -1;
	if (!instrument(c, "spectrophotometer", spectro, why)) {
		return false;
	}
	const double nm = std::round(number(c, "nm", -1.0));
	if (!(nm >= spectro::model().first_nm && nm <= spectro::model().last_nm)) {
		why = refuse("spectrophotometer_tuned_nm_within", "a spectrophotometer is tuned to \"nm\" within {static_cast} to {static_cast2}", { { "static_cast", std::to_string(static_cast<int>(spectro::model().first_nm)) }, { "static_cast2", std::to_string(static_cast<int>(spectro::model().last_nm)) } });
		return false;
	}
	items[static_cast<size_t>(spectro)].nm = nm;
	return true;
}

// `holder` (GAME_SPEC §13)
bool Lab::Impl::cmd_holder(const json &c, std::string &why) {
	// (Stage 56) its cell holder set to a temperature, or off ("celsius": null or absent)
	int spectro = -1;
	if (!instrument(c, "spectrophotometer", spectro, why)) {
		return false;
	}
	const spectro::Model &model = spectro::model();
	double celsius = std::numeric_limits<double>::quiet_NaN();
	if (c.contains("celsius") && !c.at("celsius").is_null()) {
		celsius = number(c, "celsius", -1000.0);
		if (!(celsius >= model.holder_least_c && celsius <= model.holder_most_c)) {
			why = refuse("cell_holder_set_between_c_off", "a cell holder is set between {static_cast} and {static_cast2} C, or off", { { "static_cast", std::to_string(static_cast<int>(model.holder_least_c)) }, { "static_cast2", std::to_string(static_cast<int>(model.holder_most_c)) } });
			return false;
		}
	}
	if (!boundary(why)) {
		return false;
	}
	items[static_cast<size_t>(spectro)].holder_c = celsius;
	return true;
}

// `blank` (GAME_SPEC §13)
bool Lab::Impl::cmd_blank(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 55) 100 % T through what stands in its well now, at the wavelength it is set to
	int spectro = -1;
	if (!instrument(c, "spectrophotometer", spectro, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(spectro)];
	if (!on_bench(x, why)) {
		return false;
	}
	if (x.under < 0) {
		why = refuse("has_nothing_well_blank_cuvette_solvent", "\"{id}\" has nothing in its well to blank with: a cuvette of the solvent first", { { "id", x.id } });
		return false;
	}
	x.blank = spectro_signal(x);
	x.blank_nm = x.nm;
	return true;
}

// `tare` (GAME_SPEC §13)
bool Lab::Impl::cmd_tare(const json &c, std::string &why) {
	// (Stage 50) its display to 0: the tare is its load's conventional mass now
	int balance = -1;
	if (!instrument(c, "balance", balance, why)) {
		return false;
	}
	Item &scale = items[static_cast<size_t>(balance)];
	if (!on_bench(scale, why)) {
		return false;
	}
	scale.tare = gross_g(scale);
	// (Stage 1460) the vessel on its pan and its level by its marks: what has gone into it since rose its level so far
	scale.tare_under = -1;
	scale.tare_ml = std::numeric_limits<double>::quiet_NaN();
	if (scale.under >= 0) {
		const ItemView v = item_view(items[static_cast<size_t>(scale.under)], false, false);
		if (v.read_ml) {
			scale.tare_under = scale.under;
			scale.tare_ml = *v.read_ml;
		}
	}
	return true;
}

// `flame_test` (GAME_SPEC §13)
bool Lab::Impl::cmd_flame_test(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 82) a loop dipped in a vessel's solution and held in a lit burner's flame: what the drop carries of each
	// metal the flame shows goes into the flame, and fades there. The drop is too small to count: the vessel keeps it
	int burner = -1, from = -1;
	if (!item(c, "burner", Kind::Burner, burner, why) || !item(c, "from", Kind::Vessel, from, why)) {
		return false;
	}
	Item &flame = items[static_cast<size_t>(burner)];
	if (!flame.lamp.empty() || flame.oven || flame.spirit.on) {
		why = refuse("has_no_flame_flame_test_made", "\"{id}\" has no flame for it: a flame test is made in a gas burner's", { { "id", flame.id } });
		return false;
	}
	if (!(flame.valve > 0.0) || flame.gas.stands != Item::AT_MOUTH) { // (Stage 531: out, or down its barrel)
		why = refuse("burner_not_lit", "\"{id}\" is not lit", { { "id", flame.id } }); // (Stage 1374: its name once, "the burner burner" before)
		return false;
	}
	const CellId cell = items[static_cast<size_t>(from)].cell;
	const double litres = liquid_m3(cell) * 1000.0;
	if (!(litres > 1e-7)) {
		why = refuse("holds_no_liquid_dip_loop", "{id} holds no liquid to dip a loop in", { { "id", items[static_cast<size_t>(from)].id } });
		return false;
	}
	const double share = flame::drop_ml() * 1e-3 / litres;
	const bool again = !flame.flame_bead.metals.empty(); // (Stage 1575) a loop still carrying salt: dipped once more
	const CellState &state = world().snapshot_cell(cell);
	const SpeciesTable &t = table();
	bool any = false, chlorides = false; // (Stage 498) whether it holds a metal whose chloride shows: its chloride is then held too
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = t.species(SpeciesId{ static_cast<int32_t>(s) });
		for (int e = 0; state.amount[s] > 0 && def.phase == Phase::Aqueous && e < t.element_count(); ++e) {
			chlorides = chlorides || (def.atoms[static_cast<size_t>(e)] > 0 && flame::chloride_shows(std::string(t.element(e).symbol)));
		}
	}
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesDef &def = t.species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] <= 0 || def.phase != Phase::Aqueous) {
			continue;
		}
		for (int e = 0; e < t.element_count(); ++e) {
			const std::string symbol(t.element(e).symbol);
			// (Stage 85) each metal of its positive ions: every one held in the flame, those flame.json has lines for
			// coloured (iron's flame keeps its own colour, and the flame test was still made)
			const bool metal = def.charge > 0 && symbol != "H" && symbol != "C" && symbol != "N" && symbol != "O";
			if (def.atoms[static_cast<size_t>(e)] > 0 && (metal || flame::shows(symbol) || (chlorides && flame::binds(symbol)))) {
				const double mol = share * static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.atoms[static_cast<size_t>(e)];
				// (Stage 1575) onto the loop: it leaves it into the flame as the loop dries and heats there (fade_flames)
				auto at = std::find_if(flame.flame_bead.metals.begin(), flame.flame_bead.metals.end(), [&](const auto &x) { return x.first == symbol; });
				if (at == flame.flame_bead.metals.end()) {
					flame.flame_bead.metals.emplace_back(symbol, mol);
				} else {
					at->second += mol;
				}
				any = any || flame::shows(symbol);
			}
		}
	}
	std::sort(flame.flame_bead.metals.begin(), flame.flame_bead.metals.end());
	if (!flame.flame_bead.metals.empty()) {
		// (Stage 1575) the loop comes out of the solution at its temperature, with its drop's water
		const SpeciesId water = t.find("water");
		flame.flame_bead.kelvin = kelvin(cell);
		flame.flame_bead.water_mol += water.index >= 0 && static_cast<size_t>(water.index) < state.amount.size() ? share * static_cast<double>(state.amount[static_cast<size_t>(water.index)]) * MOL_PER_QUANTUM : 0.0;
	}
	record(flame.id, "flame_test", 1.0, "player");
	// (Stage 1575) the top bar shows the first 31 characters of a notice (ui_notebook.cpp's cut): the point goes first
	const std::string vessel = items[static_cast<size_t>(from)].id;
	note(Notice::Event, flame.id,
			any ? (again ? "dipped again: new drop, heat reset. The loop is dipped again in " + vessel + ": its temperature is the solution's again, with another drop on it, and the colour comes as the drops dry"
						 : "dipped: it dries, then colours. The loop is dipped in " + vessel + ": its drop dries on the loop first, then the colour of what it holds comes")
				: (again ? "dipped again: nothing new shows. The loop is dipped again in " + vessel + ": nothing in it colours a flame, and the loop keeps what it held (its temperature the solution's again, another drop on it)"
						 : "the flame keeps its own colour: nothing in " + vessel + " colours a flame"));
	return true;
}

// `valve` (GAME_SPEC §13)
bool Lab::Impl::cmd_valve(const json &c, std::string &why) {
	int burner = -1;
	if (!item(c, "burner", Kind::Burner, burner, why)) {
		return false;
	}
	const double to = number(c, "to", -1.0);
	if (!(to >= 0.0 && to <= 1.0)) {
		why = refuse("valve_set_between_0_1", "a valve is set \"to\" between 0 and 1");
		return false;
	}
	Item &flame = items[static_cast<size_t>(burner)];
	if (flame.spirit.on) { // (Stage 587) a spirit burner's valve is its wick: `to` its place from its least to its most
		if (!boundary(why)) {
			return false;
		}
		const flame::Spirit &s = spirit_make(flame);
		flame.spirit.wick_mm = s.wick_least_mm + to * (s.wick_most_mm - s.wick_least_mm);
		set_spirits();
		record(flame.id, "valve", to, "player");
		return true;
	}
	if (flame.under >= 0) {
		if (!boundary(why)) {
			return false;
		}
		if (!flame.gas.on) {
			world().set_conductance(flame.heats, flame.full * to);
		}
	}
	flame.valve = to;
	if (flame.gas.on) { // (Stage 514)
		if (!boundary(why)) {
			return false;
		}
		set_burner(flame);
	}
	record(flame.id, "valve", to, "player");
	return true;
}

// `collar` (GAME_SPEC §13, The Bunsen burner; Stage 523): a Bunsen's air set apart from its gas, or `to` null: its air
// with its gas again, as it is until its collar is first turned
bool Lab::Impl::cmd_collar(const json &c, std::string &why) {
	int burner = -1;
	if (!item(c, "burner", Kind::Burner, burner, why)) {
		return false;
	}
	Item &flame = items[static_cast<size_t>(burner)];
	if (!flame.gas.on) {
		why = refuse("burner_has_no_collar", "\"{id}\" has no air collar: a Bunsen's alone has", { { "id", flame.id } });
		return false;
	}
	const bool with_gas = c.contains("to") && c.at("to").is_null();
	const double to = with_gas ? -1.0 : number(c, "to", -1.0);
	if (!with_gas && !(to >= 0.0 && to <= 1.0)) {
		why = refuse("collar_set_between_0_1", "a collar is set \"to\" between 0 and 1, or to null: its air with its gas");
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	flame.collar = to;
	set_burner(flame);
	record(flame.id, "collar", flame.air_open(), "player");
	return true;
}

// (Stage 608, GAME_SPEC §13, The safety burner) a safety burner's button pressed and held (`held` true), or let go
bool Lab::Impl::cmd_button(const json &c, std::string &why) {
	int burner = -1;
	if (!item(c, "burner", Kind::Burner, burner, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(burner)];
	if (!x.gas.on || !x.safety.fitted) {
		why = refuse("burner_has_no_button", "\"{id}\" has no flame-failure valve, nor its button", { { "id", x.id } });
		return false;
	}
	if (!c.contains("held") || !c.at("held").is_boolean()) {
		why = refuse("button_held_true_false", "a burner's button is \"held\": true (pressed) or false (let go)");
		return false;
	}
	const bool held = c.at("held").get<bool>();
	if (held == x.safety.held) {
		why = held ? refuse("button_held_already", "{id}'s button is held already", { { "id", x.id } }) : refuse("button_not_held", "{id}'s button is not held", { { "id", x.id } });
		return false;
	}
	if (!on_bench(x, why) || !boundary(why)) {
		return false;
	}
	x.safety.held = held;
	record(x.id, "button", held ? 1.0 : 0.0, "player");
	if (held) {
		note(Notice::Event, x.id, x.safety.holds ? x.id + "'s button is pressed: its valve is held open already" : x.id + "'s button is pressed and held: its gas flows to its mouth, to be lit");
	} else if (!x.safety.holds) {
		note(Notice::Warning, x.id, x.id + "'s button is let go before its thermocouple was hot enough to hold its valve: its gas is shut");
	}
	set_burner(x);
	return true;
}

// `light`, `snuff` (GAME_SPEC §13)
bool Lab::Impl::cmd_light(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 124, GAME_SPEC §13, The spirit burner) a match struck at a spirit burner's wick, its cap taken off; or
	// its cap put on, and its wick fed nothing more
	int burner = -1;
	if (!item(c, "burner", Kind::Burner, burner, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(burner)];
	if (x.gas.on && x.valve > 0.0 && knob_on(x, knobs::Knob::BurnerGas)) {
		if (what == "light" && !x.safety.open()) {
			why = refuse("burner_valve_shut", "no gas comes to {id}'s mouth: its flame-failure valve is shut; hold its button", { { "id", x.id } });
			return false;
		}
		// (Stage 531, GAME_SPEC §13, The Bunsen burner) a Bunsen's, its gas on: a match held to its mouth, or its flame blown out
		if (x.gas.stands == Item::IN_BARREL) {
			why = refuse("burns_in_its_barrel", "{id} burns inside its barrel: shut its gas first", { { "id", x.id } });
			return false;
		}
		if ((what == "light") == (x.gas.stands == Item::AT_MOUTH)) {
			why = what == "light" ? refuse("burner_lit_already", "{id} is lit", { { "id", x.id } }) : refuse("burner_out_already", "{id} is out, its gas on: light it, or shut its gas", { { "id", x.id } });
			return false;
		}
		if (!on_bench(x, why) || !boundary(why)) {
			return false;
		}
		x.gas.stands = what == "light" ? Item::AT_MOUTH : Item::OUT;
		record(x.id, "light", what == "light" ? 1.0 : 0.0, "player");
		if (what == "light") {
			note(Notice::Event, x.id, "a match is held to " + x.id + "'s mouth");
		} else {
			note(Notice::Warning, x.id, x.id + "'s flame is blown out, its gas still on: it goes unburnt into the room until it is shut or lit");
		}
		set_burner(x);
		return true;
	}
	if (!x.spirit.on) {
		why = refuse("not_spirit_burner", "\"{id}\" is not a spirit burner: {value}", { { "id", x.id }, { "value", (what == "light" ? "it lights as its valve opens" : "its valve closes it") } });
		return false;
	}
	if (!on_bench(x, why) || !boundary(why)) {
		return false;
	}
	if (what == "light") {
		x.spirit.capped = false;
		x.spirit.struck = static_cast<int64_t>(std::llround(flame::spirit().match_s * TICKS_PER_SECOND));
		record(x.id, "light", 1.0, "player");
		note(Notice::Event, x.id, "a match is struck at " + x.id + "'s wick");
	} else {
		x.spirit.capped = true;
		x.spirit.struck = 0;
		record(x.id, "light", 0.0, "player");
		note(Notice::Event, x.id, x.id + "'s cap is put on: its flame goes out");
	}
	return true;
}

// `stir` (GAME_SPEC §13)
bool Lab::Impl::cmd_stir(const json &c, std::string &why) {
	int at = -1;
	if (!item(c, "vessel", Kind::Vessel, at, why)) {
		return false;
	}
	if (thermometer_of(items[static_cast<size_t>(at)]) != nullptr) { // (Stage 100)
		why = refuse("sealed_glass_nothing_stirs", "\"{id}\" is sealed glass: nothing stirs it", { { "id", items[static_cast<size_t>(at)].id } });
		return false;
	}
	const bool on = c.value("on", true);
	if (!on_bench(items[static_cast<size_t>(at)], why) || !boundary(why)) {
		return false;
	}
	world().set_mixing(items[static_cast<size_t>(at)].cell, on ? STIRRED : 1.0);
	items[static_cast<size_t>(at)].stirred = on;
	record(items[static_cast<size_t>(at)].id, "stir", on ? 1.0 : 0.0, "player");
	return true;
}

// `shake` (Stage 560, GAME_SPEC §13 Shaken by hand): a hand moves a shut vessel up and down, `m_s` fast at its fastest and `per_s`
// times a second, until `on` is false. Each stroke's motion is lost in the liquid at its two ends: per_s x m_s^2 W a kilogram
bool Lab::Impl::cmd_shake(const json &c, std::string &why) {
	int at = -1;
	if (!item(c, "vessel", Kind::Vessel, at, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(at)];
	if (thermometer_of(x) != nullptr) {
		why = refuse("sealed_glass_nothing_shakes", "\"{id}\" is sealed glass: nothing in it to shake", { { "id", x.id } });
		return false;
	}
	const bool on = c.value("on", true);
	if (!on_bench(x, why) || !boundary(why)) {
		return false;
	}
	const double m_s = number(c, "m_s", SHAKE_M_S), per_s = number(c, "per_s", SHAKE_PER_S);
	// (Stage 1637) ONE MEASUREMENT OF THE HAND'S MOTION, TWO CONSEQUENCES. Shut, the motion is lost in the liquid at
	// each stroke's ends and stirs it (above). Open, it tilts the surface and what rides over the lip leaves: the hand's
	// acceleration is what tilts it, and `carry_swell` turns that into the volume the vessel no longer holds. Until this
	// stage an open vessel was REFUSED here, with "shaken, it would spill; a stopper in its mouth first" -- a promise the
	// lab could not keep, because nothing modelled the spill. It keeps it now, so the refusal is gone.
	const double m_s2 = number(c, "m_s2", 0.0), for_s = number(c, "for_s", 0.0);
	x.shaken = on && shut(x) ? per_s * m_s * m_s : 0.0;
	x.carried_m_s2 = on ? std::max(m_s2, 0.0) : 0.0;
	x.carried_for_s = on ? std::max(for_s, 0.0) : 0.0; // (Stage 1637) for how long, the lab's own to count down
	record(x.id, "shake", x.shaken, "player");
	if (!shut(x)) {
		record(x.id, "carry", x.carried_m_s2, "player");
	}
	return true;
}

// `divider` (GAME_SPEC §13)
bool Lab::Impl::cmd_divider(const json &c, std::string &why) {
	// (Stage 112) a porous divider set down a vessel's middle, its two sides held apart; or lifted, they run together
	int at = -1;
	if (!item(c, "vessel", Kind::Vessel, at, why)) {
		return false;
	}
	Item &v = items[static_cast<size_t>(at)];
	const bool on = c.value("on", true);
	if (!on_bench(v, why) || refuse_tied(v, why) || !boundary(why)) {
		return false;
	}
	// (Stage 785) a membrane in its place, by its name (data/walls.json "membranes")
	const std::string named = c.contains("membrane") && c.at("membrane").is_string() ? c.at("membrane").get<std::string>() : std::string();
	const walls::Membrane *membrane = named.empty() ? nullptr : walls::membrane(named);
	if (!named.empty() && membrane == nullptr) {
		why = refuse("no_membrane_named", "no membrane is named \"{name}\"", { { "name", named } });
		return false;
	}
	const bool split = split_share(v) > 0.0;
	const bool standing = split && !chains_of(v).empty() && world().meta(chains_of(v).front().front()).divider.thickness > 0.0;
	if (on == standing) {
		why = refuse("refused", "\"{id}{value}", { { "id", v.id }, { "value", (on ? "\" has a divider already" : "\" has no divider") } });
		return false;
	}
	if (on && !split && (glass::find(v.glassware, v.nominal_ml) == nullptr || sim->split_vessel(v.cell, 0.5, true) != Refusal::None)) {
		why = refuse("takes_no_divider_sealed_vessel_one", "\"{id}\" takes no divider (a sealed vessel, or one of no standard shape)", { { "id", v.id } });
		return false;
	}
	const double kelvin = world().meta(room).reservoir_temperature;
	const Refusal set = sim->set_divider(v.cell, !on ? chem::CellMeta::Divider{} : membrane != nullptr ? membrane_divider(table(), kelvin, *membrane) : porous_divider(table(), kelvin));
	CHEM_ASSERT(set == Refusal::None, refusal_text(set));
	mid_step = true; // (moved before the step, as a split divides each layer)
	return true;
}

// `tie`, `untie` (GAME_SPEC §13; Stage 900, §6 "A membrane between two vessels")
// (Stage 1550, GAME_SPEC §13.24) the safety gear put on or taken off. It is worn on the person rather than stood on a
// square, so it is reached from anywhere on the bench: reaching for your goggles is not a thing a puzzle should make
// anyone walk for. A bench offers what it offers; nothing may be worn that it does not.
bool Lab::Impl::cmd_wear(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	const std::string piece = c.contains("gear") && c.at("gear").is_string() ? c.at("gear").get<std::string>() : std::string();
	if (gear.count(piece) == 0) {
		why = refuse("no_gear_here", "this bench has no \"{name}\" to wear", { { "name", piece } });
		return false;
	}
	if (what == "take_off") {
		if (worn.count(piece) == 0) {
			why = refuse("not_worn", "\"{name}\" is not being worn", { { "name", piece } });
			return false;
		}
		worn.erase(piece);
		return true;
	}
	if (worn.count(piece) != 0) {
		why = refuse("already_worn", "\"{name}\" is already being worn", { { "name", piece } });
		return false;
	}
	worn.insert(piece);
	return true;
}

// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench") the person's hand: a thing lifted from the bench, carried
// where the screen's hand takes it (a move), and set down. The screen says so; the lab keeps it (saved, not digested): what stands is
// read where it stands (Stage 1550's squares, a mark), what is in the hand is not; Mishap's burn reads what is held.
bool Lab::Impl::cmd_hand(const json &c, std::string &why) {
	const bool lift = c.at("do").get<std::string>() == "lift";
	const std::string id = c.contains("item") && c.at("item").is_string() ? c.at("item").get<std::string>() : std::string();
	const int at = id.empty() ? -1 : find(id);
	if (at < 0) {
		why = refuse("no_such_item_hand", "there is no such item to {value}: {id}", { { "value", lift ? "lift" : "set down" }, { "id", id } });
		return false;
	}
	Item &x = items[static_cast<size_t>(at)];
	// (Stage 1803) a vessel STANDING IN another is a thing a hand lifts too: the hand is a place of its own, so the
	// bath, the clamp or the rack lets go of it and it is held as any other vessel is (the user, 2026-12-31).
	const bool from_within = lift && x.place == Place::In && x.stands_in >= 0 && x.kind == Kind::Vessel;
	if (x.kind == Kind::Mark || (lift && x.place != Place::Bench && !from_within)) { // (set down wherever it went: stowed, trashed)
		why = refuse("not_lifted_from_bench", "\"{id}\" is not a thing on the bench a hand lifts", { { "id", id } });
		return false;
	}
	if (lift == x.in_hand) {
		why = lift ? refuse("in_hand_already", "\"{id}\" is in the hand already", { { "id", id } }) : refuse("not_in_hand", "\"{id}\" is not in the hand", { { "id", id } });
		return false;
	}
	if (lift && !take_into_hand(at, why)) { // (Stage 1803) what it was in or under lets go, and it remembers
		return false;
	}
	x.in_hand = lift;
	track_hold(x, lift, c.value("led", false)); // (Stage 1708) the lift opens a hazardous hold at once, and names what is not worn; the put-down closes it
	if (!lift) {
		out_of_hand(at); // (Stage 1803) with no place of its own given meanwhile, back where it was, as it was
	}
	detect_goals(false); // (a goal held for a time is timed from the putting down itself, not from the next step's end)
	return true;
}

// (Stage 1803, GAME_SPEC §13.24) The hand takes AT: the place it was in lets go of it, and it remembers that place so
// that letting go over nothing valid can put it back. Nothing of the old place reaches it while it is held -- no cold
// of the bath it stood in, no flame of the burner that was under it -- which is the user's `heldoff` in one rule rather
// than a case for each holder. A flame with nothing over it stays burning, as a flame does.
bool Lab::Impl::take_into_hand(int at, std::string &why) {
	Item &x = items[static_cast<size_t>(at)];
	if (x.place == Place::In && x.stands_in >= 0) {
		// what `place` refuses out of another vessel, in its words (Stage 101: from under a bell jar, once the jar is let up
		// to the room's pressure; and nothing joined, which could not be stood back)
		if (joined(x)) {
			why = refuse("cannot_moved_joined_something_handed", "\"{id}\" cannot be moved as it is: it is joined to something, or handed in", { { "id", x.id } });
			return false;
		}
		if (const Item &outer = items[static_cast<size_t>(x.stands_in)]; chamber_of(outer) != nullptr && !lifts(outer, why)) {
			return false;
		}
	}
	x.was_col = x.col;
	x.was_row = x.row;
	x.was_in = x.was_under = -1;
	for (size_t b = 0; b < items.size(); ++b) { // the burner under it: cut off, but left standing and burning
		if (items[b].kind == Kind::Burner && items[b].under == at) {
			// NOT the "unheat" command: that is the player taking the burner AWAY -- it puts the burner in storage
			// beside the vessel or in the cabinet, and the flame dies with it. A hand lifting the vessel only breaks
			// the rig: the heat it was giving stops, and the burner stays where it stands, burning with nothing over
			// it (the user, 2026-12-29; the Judge, 2027-01-01).
			// (Stage 1803) THE HEAT is cut here and the RIG'S RECORD is not: the burner goes on standing under that
			// vessel until the vessel is put down somewhere else. The record is what the picture is drawn from -- the
			// tripod under it, its gauze, the flame's floor -- and cutting it the moment a hand takes the vessel moved
			// the whole rig in a frame of no time: the lab's clock stands still while a hand is at work, so the cut,
			// the gesture's own command and the set_down all fall on one tick (quota's guided pour, sm1_rows.5; 340
			// such cuts in one walk). The vessel put down elsewhere, the record goes with it, and the screen's own
			// fade carries the tripod out over its clock (Stage 547).
			Item &flame = items[b];
			world().disconnect(flame.heats);
			flame.heats = EdgeId{}; // (its edge may be another's from here)
			x.was_under = static_cast<int>(b);
			break;
		}
	}
	Item &v = items[static_cast<size_t>(at)];
	if (v.place == Place::In && v.stands_in >= 0) {
		v.was_in = v.stands_in;
		const int outer = v.stands_in;
		leave_bath(at);
		v.place = Place::Bench;
		v.col = items[static_cast<size_t>(outer)].col; // (it is held over the square it was taken from until the hand moves)
		v.row = items[static_cast<size_t>(outer)].row;
		v.was_col = v.col;
		v.was_row = v.row;
	}
	return true;
}

// (Stage 1803) The burner AT was lifted off (WAS's was_under), whose heat was cut when the hand took it, lets go of it: AT is really
// somewhere else. The burner stays where it is seen, on the floor AT stood over (squares WAS), or beside what is there
auto Lab::Impl::off_burner(int at, const Item &was) -> void {
	// (that one alone: a burner or an oven it was given while it was held is where it stands now)
	const int b = was.was_under;
	if (b < 0 || b >= static_cast<int>(items.size()) || items[static_cast<size_t>(b)].kind != Kind::Burner || items[static_cast<size_t>(b)].under != at) {
		return;
	}
	Item &flame = items[static_cast<size_t>(b)];
	world().disconnect(flame.heats); // (cut at the lift already, but for a save from before this stage)
	flame.heats = EdgeId{};
	flame.under = -1;
	if (flame.gas.on) { // (Stage 538) its soot falls on nothing now
		lay_soot(flame, nullptr);
	}
	// (Stage 85: an oven stands on its own square, whatever was in it)
	const bool own = flame.oven && flame.home_col >= 0;
	const int col = own ? flame.home_col : was.col + (was.w - flame.w) / 2, row = own ? flame.home_row : was.row + was.h - flame.h;
	if ((own || was.col >= 0) && on_grid(col, row, flame.w, flame.h) && standing_in(col, row, flame.w, flame.h, b) < 0) {
		flame.place = Place::Bench;
		flame.col = col;
		flame.row = row;
	} else {
		set_beside(b, was);
	}
}

// (Stage 1803) The hand lets go of AT. Put somewhere meanwhile -- on another square, in another vessel -- it stays there.
// Put nowhere, it goes back (the user, 2026-12-31: "the only situation where it should go back is if the player lets go
// without placing it anywhere valid"): into the vessel it stood in, over the burner it was over, poured from or not. Where
// its old place is taken or gone it stays where it is and says so.
auto Lab::Impl::out_of_hand(int at) -> void {
	Item &x = items[static_cast<size_t>(at)];
	const int back_in = x.was_in, back_under = x.was_under;
	bool moved = x.col != x.was_col || x.row != x.was_row;
	for (size_t i = 0; i < items.size(); ++i) { // or given a burner, an oven or a balance of its own while it was held
		moved = moved || (items[i].under == at && static_cast<int>(i) != back_under && !stands_under(items[i].kind));
	}
	Item was = x;
	was.col = x.was_col;
	was.row = x.was_row;
	x.was_in = x.was_under = x.was_col = x.was_row = -1;
	if (moved || x.place != Place::Bench || (back_in < 0 && back_under < 0)) {
		off_burner(at, was);
		return; // set down somewhere of its own: it stays there, as any vessel set down does
	}
	// (the indices keep: the lab never erases an item, it only changes where it stands)
	std::string no;
	const auto taken = [&](int other) { // the place it came from is not free any more: said in the same words for either
		note(Notice::Event, x.id, "put down beside \"" + items[static_cast<size_t>(other)].id + "\", its place is taken");
	};
	if (back_in >= 0 && !run(json{ { "do", "stand" }, { "item", x.id }, { "in", items[static_cast<size_t>(back_in)].id } }, no)) {
		taken(back_in);
	}
	if (back_under >= 0 && back_under < static_cast<int>(items.size())) {
		// (Stage 1803) the record stood while the hand held it (the picture is drawn from it), so the rig is made again
		// by its own law from a clean record -- the heat's path and all -- and only a burner that has taken another
		// vessel meanwhile says the place is taken
		Item &was_over = items[static_cast<size_t>(back_under)];
		if (was_over.under == at) {
			was_over.under = -1;
			if (was_over.gas.on) { // (Stage 538) its soot's edges, laid again as it goes back
				lay_soot(was_over, nullptr);
			}
		}
		if (!run(json{ { "do", "heat" }, { "burner", was_over.id }, { "vessel", x.id } }, no)) {
			taken(back_under); // another vessel went over the burner while this one was held
		}
	}
}

bool Lab::Impl::cmd_tie(const json &c, std::string &why) {
	// a membrane tied over a vessel's mouth (a thistle funnel's bell, stood stem up): stood in another's liquid, water
	// crosses it by its chemical potential (set_mouths); or untied
	const std::string what = c.at("do").get<std::string>();
	int at = -1;
	if (!item(c, "item", Kind::Vessel, at, why)) {
		return false;
	}
	Item &v = items[static_cast<size_t>(at)];
	if (!on_bench(v, why)) {
		return false;
	}
	if (v.stands_in >= 0) {
		why = refuse("tie_before_standing", "\"{id}\" stands in \"{id2}\": a membrane is tied over its mouth before it is stood in another", { { "id", v.id }, { "id2", items[static_cast<size_t>(v.stands_in)].id } });
		return false;
	}
	if (what == "untie") {
		if (v.membrane.empty()) {
			why = refuse("untied", "\"{id}\" has no membrane tied over it", { { "id", v.id } });
			return false;
		}
		v.membrane.clear();
		return true;
	}
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	if (g == nullptr || g->syringe || g->thermometer || g->chamber || g->outlet) {
		why = refuse("tie_on_glassware", "a membrane is tied over a piece of glassware's mouth: \"{id}\" is none", { { "id", v.id } });
		return false;
	}
	const std::string named = c.contains("membrane") && c.at("membrane").is_string() ? c.at("membrane").get<std::string>() : std::string();
	if (walls::membrane(named) == nullptr) {
		why = refuse("no_membrane_named", "no membrane is named \"{name}\"", { { "name", named } });
		return false;
	}
	if (split_share(v) > 0.0) {
		why = refuse("tie_on_split", "\"{id}\" is split by a divider: a membrane is tied over a vessel that stands whole", { { "id", v.id } });
		return false;
	}
	v.membrane = named;
	return true;
}

bool Lab::Impl::refuse_tied(const Item &x, std::string &why) const {
	if (x.membrane.empty()) {
		return false;
	}
	why = refuse("tied_over", "\"{id}\" has a membrane tied over its mouth: untie it first", { { "id", x.id } });
	return true;
}

// (Stage 1844) what a pour names to pour into: a vessel, or a water tap, for its sink
auto Lab::Impl::poured_kind(const json &c, const char *key) const -> Kind {
	const int at = c.contains(key) && c.at(key).is_string() ? find(c.at(key).get<std::string>()) : -1;
	return at >= 0 && items[static_cast<size_t>(at)].kind == Kind::WaterTap ? Kind::WaterTap : Kind::Vessel;
}

// `hold`, `invert` (GAME_SPEC §13)
bool Lab::Impl::cmd_hold(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// a vessel in a pouring position over another: held, or upside down with its cap shut (§13, Stage 27)
	int thing = -1, over = -1;
	if (!item(c, "item", Kind::Vessel, thing, why) || !item(c, "over", poured_kind(c, "over"), over, why)) {
		return false;
	}
	return start_pour(thing, over, what == "invert", why);
}

// `unpour` (GAME_SPEC §13)
bool Lab::Impl::cmd_unpour(const json &c, std::string &why) {
	int thing = -1;
	if (!item(c, "item", Kind::Vessel, thing, why)) {
		return false;
	}
	if (items[static_cast<size_t>(thing)].pours_into < 0) {
		why = refuse("not_over_vessel", "\"{id}\" is not over a vessel", { { "id", items[static_cast<size_t>(thing)].id } });
		return false;
	}
	return end_pour(static_cast<size_t>(thing), why);
}

// `cap` (GAME_SPEC §13)
bool Lab::Impl::cmd_cap(const json &c, std::string &why) {
	int thing = c.contains("item") && c.at("item").is_string() ? find(c.at("item").get<std::string>()) : -1;
	const bool tap = thing >= 0 && items[static_cast<size_t>(thing)].kind == Kind::WaterTap; // (Stage 1164) its handle
	if (!item(c, "item", tap ? Kind::WaterTap : Kind::Vessel, thing, why) || refuse_tied(items[static_cast<size_t>(thing)], why)) { // (Stage 900)
		return false;
	}
	const double to = number(c, "to", -1.0);
	if (!(to >= 0.0 && to <= 1.0)) {
		why = refuse("cap_opened_0_shut_1_open", "a cap is opened \"to\" 0 (shut) to 1 (open)");
		return false;
	}
	if (!control_now(items[static_cast<size_t>(thing)].id, "cap")) {
		why = refuse("has_no_cap_bottle_s_screws", "\"{id}\" has no cap: a bottle's screws on, upright; any vessel's opens, upside down over another", { { "id", items[static_cast<size_t>(thing)].id } });
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	if (!set_control(items[static_cast<size_t>(thing)].id, "cap", to, "player")) {
		why = refuse("not_room_s_pressure_yet_cannot", "\"{id}\" is not at the room's pressure yet: it cannot be capped as it is", { { "id", items[static_cast<size_t>(thing)].id } });
		return false;
	}
	return true;
}

// `pump` (GAME_SPEC §13)
bool Lab::Impl::cmd_pump(const json &c, std::string &why) {
	// (Stage 101, GAME_SPEC §13, A bell jar) its vacuum pump on or off
	int jar = -1;
	if (!item(c, "item", Kind::Vessel, jar, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(jar)];
	if (chamber_of(x) == nullptr) {
		why = refuse("has_no_pump_bell_jar_has", "\"{id}\" has no pump: a bell jar has, at its plate", { { "id", x.id } });
		return false;
	}
	if (!c.contains("on") || !c.at("on").is_boolean()) {
		why = refuse("pump_item_true_false", "a pump is {{\"item\", \"on\": true or false}}");
		return false;
	}
	if (!on_bench(x, why) || !boundary(why)) {
		return false;
	}
	if (!set_control(x.id, "pump", c.at("on").get<bool>() ? 1.0 : 0.0, "player")) {
		why = refuse("s_pump_cannot_run", "\"{id}\"'s pump cannot run as it is", { { "id", x.id } });
		return false;
	}
	return true;
}

// `drop` (Stage 1631, GAME_SPEC §13 A dropper): one press of a dropper's bulb over a vessel lets one drop go off its tip: the drop of
// its tip's law (`lip_drop_m3`, Stage 1625), or all it holds if less, no warning; an empty one warns and does nothing (the user's
// rule: warn, don't refuse). A press of a vessel with no delivery outlet is refused: no tip to hold a drop.
bool Lab::Impl::cmd_drop(const json &c, std::string &why) {
	int from = -1, to = -1;
	if (!item(c, "from", Kind::Vessel, from, why)) {
		return false;
	}
	if (c.contains("to") && !item(c, "to", Kind::Vessel, to, why)) { // (named, whether it holds anything or not: an empty press answers as a full one)
		return false;
	}
	const Item &x = items[static_cast<size_t>(from)];
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || !(g->outlet && g->delivery_s > 0.0)) {
		why = refuse("has_no_tip_to_drop_from", "\"{id}\" has no tip to let a drop go from", { { "id", x.id } });
		return false;
	}
	if (to < 0 && x.pours_into < 0) {
		why = refuse("not_over_vessel_name_one", "\"{id}\" is not over a vessel: name one, \"to\"", { { "id", x.id } });
		return false;
	}
	const double there = liquid_m3(x) - bed_keeps_m3(x);
	if (!(there > 0.0)) {
		note(Notice::Warning, x.id, "\"" + x.id + "\" is empty: nothing to drop");
		return true;
	}
	if (!(lip_drop_m3(x) > 0.0)) {
		why = refuse("no_drop_known_for_this_liquid", "\"{id}\" holds a liquid whose drop is not known (no surface tension or density on record)", { { "id", x.id } });
		return false;
	}
	const double drop = std::min(lip_drop_m3(x), there);
	json pour = { { "do", "pour" }, { "from", c.at("from") } };
	if (c.contains("to")) {
		pour["to"] = c.at("to");
	}
	if (drop < there) {
		pour["ml"] = drop * 1.0e6;
	} else {
		pour["all"] = true; // (the last drop: all it holds)
	}
	return cmd_pour(pour, why);
}

// `pour` (GAME_SPEC §13)
bool Lab::Impl::cmd_pour(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "pour") {
		// pouring is a control (§13, Stage 27): a held pour's tilt; or, from a script, an amount at full tilt, waited out
		int from = -1;
		if (!item(c, "from", Kind::Vessel, from, why)) {
			return false;
		}
		bool started = false;
		if (c.contains("to")) {
			int to = -1;
			if (!item(c, "to", poured_kind(c, "to"), to, why)) {
				return false;
			}
			if (items[static_cast<size_t>(from)].pours_into != to) {
				if (!start_pour(from, to, false, why)) {
					return false;
				}
				started = true;
			}
		}
		Item &x = items[static_cast<size_t>(from)];
		touched.resize(items.size(), 0);
		touched[static_cast<size_t>(from)] = 1; // what a hand moves is not noticed as appearing
		if (x.pours_into >= 0) {
			touched[static_cast<size_t>(x.pours_into)] = 1;
		}
		if (x.pours_into < 0) {
			why = refuse("not_over_vessel_name_one", "\"{id}\" is not over a vessel: name one, \"to\"", { { "id", x.id } });
			return false;
		}
		if (x.inverted) {
			why = refuse("upside_down_pours_through_cap_open", "upside down, \"{id}\" pours through its cap: open the cap", { { "id", x.id } });
			return false;
		}
		if (c.contains("rate")) {
			const double rate = number(c, "rate", -1.0);
			if (!(rate >= 0.0 && rate <= 1.0)) {
				why = refuse("held_pour_s_rate_0_1", "a held pour's \"rate\" is 0 to 1: its tilt's share of the full");
				return false;
			}
			x.tilt = rate;
			// (Stage 1754) the flow the plan means over the frame this command begins, mL a second (none: the lip's law)
			const bool planned_before = x.plan_ml_s > 0.0 || x.plan_ended;
			x.plan_ml_s = c.contains("flow") ? std::max(number(c, "flow", 0.0), 0.0) : -1.0;
			x.plan_ended = x.plan_ml_s == 0.0 || (x.plan_ml_s < 0.0 && planned_before);
			// (and the line: mL to be left in the vessel at the most, a step moves no more than what is above it; none: no line)
			x.plan_keep_m3 = c.contains("keep") ? std::max(number(c, "keep", 0.0), 0.0) * 1e-6 : -1.0;
			return true;
		}
		const double volume = liquid_m3(x); // (all of a layered vessel's, Stage 47)
		// (Stage 50: "about" an amount, what a hand pours of it, and at most what there is)
		double wanted = c.value("all", false) ? volume : number(c, "ml", -1.0) * 1e-6 * by_hand(c, "pour", x, items[static_cast<size_t>(x.pours_into)]);
		if (c.value("about", false) && wanted > volume) {
			wanted = volume;
		}
		if (!(wanted > 0.0)) {
			if (started) {
				end_pour(static_cast<size_t>(from), why);
			}
			why = c.value("all", false) ? refuse("holds_no_liquid", "\"{id}\" holds no liquid", { { "id", x.id } }) : refuse("pour_rate_ml_all", "a pour is of a \"rate\", or of \"ml\" or \"all\"");
			return false;
		}
		// (Stage 1561, GAME_SPEC §13 A pour's least; no drop the law gives for a pouring lip is over 0.3 mL, water's under a wide face 0.22 mL) nothing smaller than one drop of that liquid off that lip (Tate's law,
		// Stage 174): a request under it gives the drop, or all there is, told as a warning (not refused); over it, as asked
		if (!c.value("all", false) && wanted < LEAST_DROP_BOUND_M3) { // (the law solves for a drop by halving: asked only of a small request)
			const double drop = lip_drop_m3(x);
			if (drop > 0.0 && wanted < drop * (1.0 - 1e-9)) {
				note(Notice::Warning, x.id, text_of("the least a pour gives is one drop: %.3f mL of this", drop * 1.0e6));
				wanted = std::min(drop, volume);
			}
		}
		if (wanted > volume * (1.0 + 1e-9)) {
			if (started) {
				end_pour(static_cast<size_t>(from), why);
			}
			why = refuse("does_not_hold_much_liquid", "\"{id}\" does not hold that much liquid", { { "id", x.id } });
			return false;
		}
		// full tilt until that much has run (at most a minute of the lab past what its rate takes), then upright; or,
		// "gentle" (Stage 47), a trickle, laid on what is there as a layer of its own
		const double tilted = std::max(glass::find(x.glassware, x.nominal_ml)->pour_ml_s * 1e-6, 1e-12);
		const bool gentle = c.value("gentle", false);
		const double full_rate = gentle ? std::min(GENTLE_POUR, tilted) : tilted;
		x.gentle = gentle; // (down the wall: it lands at no speed, Stage 51)
		const int64_t most = static_cast<int64_t>((wanted / full_rate + 60.0) / sim->step_seconds());
		x.tilt = full_rate / tilted;
		const bool all = c.value("all", false);
		double ran = 0.0; // what the drain was given to run: its rate's volume each step, not what evaporation took
		for (int64_t k = 0; k < most; ++k) {
			Item &y = items[static_cast<size_t>(from)];
			// (Stage 693) "all" is all there is at its last steps, not what was there at the start: a liquor that gained (a
			// salt dissolving, a vapour taken up) while it ran out goes with the rest. Its last is all there is then, given at
			// once, and the pour ends there: what condenses after (a dew on its glass) is not run after. Its last step is
			// given a whole step's volume, not the volume measured before it: the drain takes what is there when it runs,
			// so no hair of a solution is left in the emptied glass (a nanogram cell its equilibria then solve every step)
			const double keeps = bed_keeps_m3(y), there = liquid_m3(y) - keeps; // (Stage 1167: what its bed keeps does not run)
			const double step = full_rate * sim->step_seconds();
			const bool last = all && wanted - ran <= step;
			const double left = last ? std::max(there, step) : wanted - ran;
			if (!(left > wanted * 1e-9) || there <= (keeps > 0.0 ? volume * 1e-9 : 0.0)) {
				break;
			}
			// (Stage 1167: a bed that dissolves under its liquid gives up a trace more each step: a hand is done at the last drop)
			const bool last_drop = keeps > 0.0 && there <= lip_drop_m3(y);
			y.pour_left_m3 = left;
			ran += std::min({ step, left, there });
			if (!step_once(why)) {
				return false;
			}
			if (after_step != nullptr) {
				(*after_step)(); // (Stage 527)
			}
			if (last_drop || (last && there <= step)) {
				break; // its last, all of it, given in one step; or its last drop
			}
		}
		items[static_cast<size_t>(from)].pour_left_m3 = -1.0;
		items[static_cast<size_t>(from)].tilt = 0.0;
		items[static_cast<size_t>(from)].gentle = false;
		return !started || end_pour(static_cast<size_t>(from), why);
	}
	return cmd_tip(c, why); // (what follows is cmd_tip's)
}

// `tip` (GAME_SPEC §13)
bool Lab::Impl::cmd_tip(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "pour" || what == "tip") {
		int from = -1, to = -1;
		if (!item(c, "from", Kind::Vessel, from, why) || !item(c, "to", Kind::Vessel, to, why)) {
			return false;
		}
		if (refuse_tied(items[static_cast<size_t>(from)], why) || refuse_tied(items[static_cast<size_t>(to)], why)) { // (Stage 900)
			return false;
		}
		touched.resize(items.size(), 0);
		touched[static_cast<size_t>(from)] = touched[static_cast<size_t>(to)] = 1; // what a hand moves is not noticed as appearing
		if (from == to) {
			why = refuse("vessel_not_poured_into_itself", "a vessel is not poured into itself");
			return false;
		}
		if (items[static_cast<size_t>(from)].place == Place::Trash || !on_bench(items[static_cast<size_t>(to)], why)) {
			if (why.empty()) {
				why = refuse("trash", "\"{id}\" is in the trash", { { "id", items[static_cast<size_t>(from)].id } });
			}
			return false;
		}
		// (Stage 71) it cannot be tipped as it stands; (Stage 1803) unless a hand is holding it, which holds what stands
		// in it as well -- a cup with a thermometer in it is poured from the hand as it is in a real lab (the Judge, 2179)
		if ((has_standing(from) && !items[static_cast<size_t>(from)].in_hand) || items[static_cast<size_t>(from)].stands_in >= 0) {
			why = refuse("take_out_first", "\"{id}\" {value}: take it out first", { { "id", items[static_cast<size_t>(from)].id }, { "value", (items[static_cast<size_t>(from)].stands_in >= 0 ? "stands in a vessel" : "has a vessel standing in it") } });
			return false;
		}
		if (sealed(items[static_cast<size_t>(from)]) || sealed(items[static_cast<size_t>(to)])) { // Stage 28
			why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", items[static_cast<size_t>(sealed(items[static_cast<size_t>(from)]) ? from : to)].id } });
			return false;
		}
		// (Stage 1689, GAME_SPEC §13 `tip`) a hand tips pieces, not grains in liquid: where grains (a solid over the kernel's line
		// between a lump and a bed, `lump`) lie in liquid that stands free, the way is the pour through a filter; unchanged
		if (what == "tip" && slurry_of(items[static_cast<size_t>(from)])) {
			// (wording by the target, one rule: where it is itself a filter the way is to pour into it, not to tip)
			const Item &target = items[static_cast<size_t>(to)];
			const glass::Vessel *g = target.kind == Kind::Vessel && !target.glassware.empty() ? glass::find(target.glassware, target.nominal_ml) : nullptr;
			if (g != nullptr && (g->paper_herzberg_s > 0.0 || g->frit_area > 0.0)) {
				why = refuse("pour_through_filter_into", "pour it through a filter: pour it into \"{id}\", not tip it", { { "id", target.id } });
			} else {
				why = refuse("pour_through_filter", "pour it through a filter");
			}
			return false;
		}
		const CellState &source = world().snapshot_cell(items[static_cast<size_t>(from)].cell);
		std::vector<SpeciesAmount> amounts;
		if (what == "pour") {
			// the liquid, with what is dissolved in it: a volume of it, or all
			double volume = 0.0;
			for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (source.amount[s] > 0 && def.phase == Phase::Liquid) {
					volume += static_cast<double>(source.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table(), def, volume_kelvin(items[static_cast<size_t>(from)].cell));
				}
			}
			volume += volume > 0.0 ? chem::volume_of_mixing(table(), source, volume_kelvin(items[static_cast<size_t>(from)].cell), false) : 0.0; // (Stage 427)
			double fraction = 1.0;
			if (!c.value("all", false)) {
				const double wanted = number(c, "ml", -1.0) * 1e-6;
				if (!(wanted > 0.0)) {
					why = refuse("pour_ml_all", "a pour is of \"ml\" or \"all\"");
					return false;
				}
				if (wanted > volume) {
					why = refuse("does_not_hold_much_liquid", "\"{id}\" does not hold that much liquid", { { "id", items[static_cast<size_t>(from)].id } });
					return false;
				}
				fraction = wanted / volume;
			}
			for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
				const SpeciesId id{ static_cast<int32_t>(s) };
				const SpeciesDef &def = table().species(id);
				if (source.amount[s] > 0 && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
					const int64_t moves = fraction >= 1.0 ? source.amount[s] : static_cast<int64_t>(static_cast<double>(source.amount[s]) * fraction);
					if (moves > 0) {
						amounts.push_back(SpeciesAmount{ id, Amount{ moves } });
					}
				}
			}
		} else if (!c.contains("species")) {
			// (Stage 50) the solids, each in proportion to its mass: a mass of them, or all
			double solids_g = 0.0;
			for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
				const SpeciesId id{ static_cast<int32_t>(s) };
				if (source.amount[s] > 0 && table().species(id).phase == Phase::Solid && !table().species(id).wall) {
					solids_g += static_cast<double>(source.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table().molar_mass_ug(id)) * 1e-6;
				}
			}
			if (!(solids_g > 0.0)) {
				why = refuse("holds_no_solid", "\"{id}\" holds no solid", { { "id", items[static_cast<size_t>(from)].id } });
				return false;
			}
			double fraction = 1.0;
			if (!c.value("all", false)) {
				const double g = number(c, "g", -1.0) * by_hand(c, "tip", items[static_cast<size_t>(from)], items[static_cast<size_t>(to)]);
				if (!(g > 0.0)) {
					why = refuse("tip_g_all", "a tip is of \"g\" or \"all\"");
					return false;
				}
				if (g > solids_g * (1.0 + 1e-9) && !c.value("about", false)) {
					why = refuse("does_not_hold_much_solid", "\"{id}\" does not hold that much solid", { { "id", items[static_cast<size_t>(from)].id } });
					return false;
				}
				fraction = std::min(1.0, g / solids_g);
			}
			for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
				const SpeciesId id{ static_cast<int32_t>(s) };
				if (source.amount[s] > 0 && table().species(id).phase == Phase::Solid && !table().species(id).wall) {
					const int64_t moves = fraction >= 1.0 ? source.amount[s] : static_cast<int64_t>(static_cast<double>(source.amount[s]) * fraction);
					if (moves > 0) {
						amounts.push_back(SpeciesAmount{ id, Amount{ moves } });
					}
				}
			}
		} else {
			// one solid: a mass of it, or all
			if (!c.at("species").is_string()) {
				why = refuse("tip_names_species", "a tip names the \"species\"");
				return false;
			}
			const SpeciesId id = table().find(c.at("species").get<std::string>());
			if (!table().has(id) || table().species(id).phase != Phase::Solid || table().species(id).wall) {
				why = refuse("not_solid_can_tipped", "\"{species}\" is not a solid that can be tipped", { { "species", c.at("species").get<std::string>() } });
				return false;
			}
			const int64_t have = source.amount[static_cast<size_t>(id.index)];
			int64_t moves = have;
			if (!c.value("all", false)) {
				const double g = number(c, "g", -1.0) * by_hand(c, "tip", items[static_cast<size_t>(from)], items[static_cast<size_t>(to)]);
				if (!(g > 0.0)) {
					why = refuse("tip_g_all", "a tip is of \"g\" or \"all\"");
					return false;
				}
				bool fits = false;
				moves = amount_from_mol(g / (static_cast<double>(table().molar_mass_ug(id)) * 1e-6), fits).quanta;
				if (fits && moves > have && c.value("about", false)) {
					moves = have; // (Stage 50) a hand takes what there is
				}
				if (!fits || moves > have) {
					why = refuse("does_not_hold_much", "\"{id}\" does not hold that much of it", { { "id", items[static_cast<size_t>(from)].id } });
					return false;
				}
			}
			if (moves > 0) {
				amounts.push_back(SpeciesAmount{ id, Amount{ moves } });
			}
		}
		// (Stage 473, GAME_SPEC §11 A sediment as strata) a tip lands at a point: what it brings lies there where its
		// grains fall as a clump, or dry (a hand over the vessel's middle)
		double tipped_m3 = 0.0;
		std::vector<Item::Stratum::Solid> tipped; // (Stage 500: each solid's, and how many grains of it)
		for (const SpeciesAmount &a : amounts) {
			const double m3 = static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * table().species(a.species).molar_volume;
			const size_t s = static_cast<size_t>(a.species.index);
			const double size = particle_diameter(table(), source, a.species);
			tipped_m3 += m3;
			if (m3 > 0.0 && s < source.amount.size() && size > 0.0) {
				tipped.push_back({ std::string(table().species(a.species).id), m3, static_cast<double>(source.particles[s]) * static_cast<double>(a.amount.quanta) / static_cast<double>(source.amount[s]) });
			}
		}
		wet_with(items[static_cast<size_t>(from)], tipped_m3, amounts);
		if (!move(items[static_cast<size_t>(from)], items[static_cast<size_t>(to)], amounts, why)) {
			return false;
		}
		Item &into = items[static_cast<size_t>(to)];
		into.point_u = into.point_m3 + tipped_m3 > 0.0 ? into.point_u * into.point_m3 / (into.point_m3 + tipped_m3) : 0.0;
		into.point_m3 += tipped_m3;
		into.tipped.insert(into.tipped.end(), tipped.begin(), tipped.end());
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `fill` (GAME_SPEC §13)
bool Lab::Impl::cmd_fill(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (c.contains("tap")) {
		return fill_from_tap(c, why); // (Stage 1378)
	}
	// to the mark (Stage 52): a pipette draws, a volumetric flask is made up, from a vessel's liquid with what is
	// dissolved in it, until its own stands at its mark (its true volume there, within its class's tolerance)
	int thing = -1, from = -1;
	if (!item(c, "item", Kind::Vessel, thing, why) || !item(c, "from", Kind::Vessel, from, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	const glass::Vessel *g = x.glassware.empty() ? nullptr : glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || !g->mark) {
		why = refuse("has_no_mark_fill_pipette_volumetric", "\"{id}\" has no mark to fill to: a pipette or a volumetric flask has", { { "id", x.id } });
		return false;
	}
	if (thing == from) {
		why = refuse("vessel_not_filled_from_itself", "a vessel is not filled from itself");
		return false;
	}
	if (!on_bench(x, why) || !on_bench(items[static_cast<size_t>(from)], why)) {
		return false;
	}
	if (x.place != Place::Bench) {
		why = refuse("stands_something_take_off_first", "\"{id}\" stands on something: take it off first", { { "id", x.id } });
		return false;
	}
	if (sealed(x) || sealed(items[static_cast<size_t>(from)])) {
		why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", items[static_cast<size_t>(sealed(x) ? thing : from)].id } });
		return false;
	}
	const Fill held = fill(x);
	const double want = (mark_ml(x) - (held.defined ? held.condensed * 1e6 : 0.0)) * 1e-6; // m^3
	if (!(want > 1e-6 * mark_ml(x) * 1e-6)) { // (within a millionth: its liquid at its own temperature, Stage 67)
		why = refuse("stands_mark_already_over", "\"{id}\" stands at its mark already, or over it", { { "id", x.id } });
		return false;
	}
	if (c.contains("at_mm")) {
		// (Stage 474, GAME_SPEC §13 `fill` at a height) where its tip stands: a slab about it, each layer by its profile
		const double at_mm = number(c, "at_mm", -1.0);
		if (!(at_mm >= 0.0 && std::isfinite(at_mm))) {
			why = refuse("at_mm_height_over_floor", "\"at_mm\" is a height over the vessel's inside floor, mm, nought or more");
			return false;
		}
		Draw drawn;
		if (!draw_at(items[static_cast<size_t>(from)], want, at_mm * 1e-3, drawn, why)) {
			return false;
		}
		touched.resize(items.size(), 0);
		touched[static_cast<size_t>(thing)] = touched[static_cast<size_t>(from)] = 1;
		move_drawn(drawn, x);
		return true;
	}
	const CellState &source = world().snapshot_cell(items[static_cast<size_t>(from)].cell);
	double solution = 0.0; // m^3: its liquid and what is dissolved in it
	for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (source.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			solution += static_cast<double>(source.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table(), def, volume_kelvin(items[static_cast<size_t>(from)].cell));
		}
	}
	solution += chem::volume_of_mixing(table(), source, volume_kelvin(items[static_cast<size_t>(from)].cell)); // (Stage 427) as one mixture
	if (want > solution * (1.0 - 1e-12)) {
		why = refuse("does_not_hold_enough_liquid_fill", "\"{id}\" does not hold enough liquid to fill \"{id2}\" to its mark", { { "id", items[static_cast<size_t>(from)].id }, { "id2", x.id } });
		return false;
	}
	double fraction = want / solution;
	const auto share = [&](double f) {
		std::vector<SpeciesAmount> out;
		for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table().species(id);
			if (source.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
				const auto moves = static_cast<int64_t>(std::llround(static_cast<double>(source.amount[s]) * f));
				if (moves > 0) {
					out.push_back(SpeciesAmount{ id, Amount{ std::min(moves, source.amount[s]) } });
				}
			}
		}
		return out;
	};
	// (Stage 427, GAME_SPEC §10, Volumes that mix) a hand pours to the mark: what mixing with what the vessel holds takes
	// away (or adds) is poured too, the vessel's and the share's own volumes of mixing aside, at the vessel's temperature
	const CellState &held_cell = world().snapshot_cell(x.cell);
	const double at = volume_kelvin(x.cell), apart = chem::volume_of_mixing(table(), held_cell, at);
	if (held.defined && held.condensed > 0.0 && fraction < 1.0) {
		for (int k = 0; k < 4; ++k) {
			CellState portion, joined = held_cell;
			portion.amount.assign(held_cell.amount.size(), 0);
			for (const SpeciesAmount &a : share(fraction)) {
				portion.amount[static_cast<size_t>(a.species.index)] += a.amount.quanta;
				joined.amount[static_cast<size_t>(a.species.index)] += a.amount.quanta;
			}
			const double extra = chem::volume_of_mixing(table(), joined, at) - apart - chem::volume_of_mixing(table(), portion, at);
			if (extra == 0.0) {
				break;
			}
			fraction = std::min((want - extra) / solution, 1.0);
		}
	}
	const std::vector<SpeciesAmount> amounts = share(fraction);
	touched.resize(items.size(), 0);
	touched[static_cast<size_t>(thing)] = touched[static_cast<size_t>(from)] = 1; // what a hand moves is not noticed as appearing
	return move(items[static_cast<size_t>(from)], x, amounts, why);
}

// `under` (GAME_SPEC §13)
bool Lab::Impl::cmd_under(const json &c, std::string &why) {
	int thing = -1, of = -1;
	if (!item(c, "item", Kind::Vessel, thing, why) || !item(c, "of", Kind::Vessel, of, why)) {
		return false;
	}
	Item &upper = items[static_cast<size_t>(of)];
	if (!on_bench(items[static_cast<size_t>(thing)], why) || !on_bench(upper, why)) {
		return false;
	}
	if (thing == of || upper.drains_to >= 0) {
		why = refuse("already_has_something_under_outlet_same", "\"{id}\" already has something under its outlet, or it is the same vessel", { { "id", upper.id } });
		return false;
	}
	if (world().connect_drain(upper.cell, items[static_cast<size_t>(thing)].cell) != Refusal::None) {
		why = refuse("cannot_stand", "it cannot stand there");
		return false;
	}
	upper.drains_to = thing;
	return true;
}

// `undrain` (GAME_SPEC §13)
bool Lab::Impl::cmd_undrain(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// what an outlet runs into is taken away from it (Stage 34): the line comes off, the vessels stay
	int of = -1;
	if (!item(c, "of", Kind::Vessel, of, why)) {
		return false;
	}
	if (items[static_cast<size_t>(of)].drains_to < 0) {
		why = refuse("has_nothing_under_outlet", "\"{id}\" has nothing under its outlet", { { "id", items[static_cast<size_t>(of)].id } });
		return false;
	}
	return take_off_drain(static_cast<size_t>(of), why);
}

// `stand` (GAME_SPEC §13)
bool Lab::Impl::cmd_stand(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 110) an electrode stood in a vessel; leads; a salt bridge
	if ((what == "stand" && c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0 &&
				is_rod(items[static_cast<size_t>(find(c.at("item").get<std::string>()))])) ||
			what == "lead" || what == "unlead" || what == "bridge" || what == "supply") { // (Stage 151: a supply set)
		return circuit_command(what, c, why);
	}
	if (what == "stand") {
		// (Stage 71, GAME_SPEC §6) a vessel stood in another, upright on its floor: what it displaces raises the other's
		// layers and its level, and each of its rings faces each of the other's cells it overlaps
		// (Stage 783) or anything with an outside (outside_glass: a spirit burner, its bottle), as a vessel stands
		int inner = -1, outer = -1;
		const bool burner = c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0 &&
			outside_glass(items[static_cast<size_t>(find(c.at("item").get<std::string>()))]) != nullptr &&
			items[static_cast<size_t>(find(c.at("item").get<std::string>()))].kind == Kind::Burner;
		if (!item(c, "item", burner ? Kind::Burner : Kind::Vessel, inner, why) || !item(c, "in", Kind::Vessel, outer, why)) {
			return false;
		}
		Item &i = items[static_cast<size_t>(inner)];
		Item &o = items[static_cast<size_t>(outer)];
		const glass::Vessel *gi = outside_glass(i), *go = glass::find(o.glassware, o.nominal_ml);
		if (inner == outer || gi == nullptr || go == nullptr) {
			why = refuse("vessel_stands_another_each_piece_glassware", "a vessel stands in another, each a piece of glassware");
			return false;
		}
		if (!on_bench(i, why) || !on_bench(o, why)) {
			return false;
		}
		// (Stage 79) one standing in another vessel moves from that one into this
		const bool moving = i.place == Place::In && i.stands_in >= 0 && i.stands_in != outer;
		// (Stage 1803) what stands IN the vessel goes with it, so it is no reason to refuse standing it somewhere: a cup
		// with a thermometer in it goes into the bath as the pair (the Judge, 2179). Anything else under it still is.
		const int pins = fixed_under(inner);
		const bool pinned = pins >= 0 && !(items[static_cast<size_t>(pins)].place == Place::In && items[static_cast<size_t>(pins)].stands_in == inner);
		if ((i.place != Place::Bench && !moving) || joined(i) || i.pours_into >= 0 || i.inverted || pinned || i.drains_to >= 0 || outlet_of(i) || (burner && i.under >= 0)) {
			why = refuse("cannot_moved_joined_something", "\"{id}\" cannot be moved as it is: it is joined to something", { { "id", i.id } });
			return false;
		}
		if (o.stands_in >= 0 || o.pours_into >= 0 || o.inverted || o.place == Place::On || o.burst) {
			why = refuse("cannot_take_vessel_standing_now", "\"{id}\" cannot take a vessel standing in it now", { { "id", o.id } });
			return false;
		}
		// (Stage 101) a bell jar is lifted to stand a thing under it, or to take one from under it, at the room's pressure
		if ((chamber_of(o) != nullptr && !lifts(o, why)) || (moving && chamber_of(items[static_cast<size_t>(i.stands_in)]) != nullptr && !lifts(items[static_cast<size_t>(i.stands_in)], why))) {
			return false;
		}
		if (chamber_of(i) != nullptr) {
			why = refuse("bell_jar_stands_own_plate", "a bell jar stands on its own plate");
			return false;
		}
		// (Stage 900) held up off the other's floor `at_mm` (a tied vessel's mouth in its liquid: 10 mm unless said), at most
		// to half a centimetre under its brim
		double lift = c.contains("at_mm") ? number(c, "at_mm", 0.0) / 10.0 : !i.membrane.empty() ? 1.0 : 0.0;
		if (!(lift >= 0.0)) {
			why = refuse("at_mm_not_below_nought", "a vessel stands \"at_mm\" nought or more over the other's floor");
			return false;
		}
		lift = std::min(lift, std::max(go->height - go->floor - 0.5, 0.0));
		// (Stage 1752; the user, 2026-12-29) one put in a bath is held there: its rim out of the surface, its foot off the floor.
		// Not a syringe or a thermometer, which are there to be in the liquid; nor under a bell jar
		bool held = false;
		if (!c.contains("at_mm") && !burner && i.membrane.empty() && syringe_of(i) == nullptr && thermometer_of(i) == nullptr && chamber_of(o) == nullptr) {
			const Fill f = fill(o);
			if (f.defined && go->level(f.condensed * 1e6) - go->floor > BATH_FOOT_CM) {
				lift = bath_lift(inner, outer, BATH_RIM_CM, BATH_FOOT_CM);
				held = lift > 0.0;
			}
		}
		const double base = lift > 0.0 ? go->floor + lift : go->floor;
		// it fits: its outside within the other's inside at every height they share, and in its floor beside the others
		for (double y = 0.0; y < gi->height && base + y < go->height; y += 0.1) {
			if (gi->radius_outside(y) > go->radius_inside(base + y + 1e-6)) {
				why = refuse("does_not_fit", "\"{id}\" does not fit in \"{id2}\"", { { "id", i.id }, { "id2", o.id } });
				return false;
			}
		}
		double across = gi->diameter * gi->diameter;
		int beside = 0;
		for (const Item &other : items) {
			if (other.stands_in == outer && !other.retired) {
				const glass::Vessel *g = outside_glass(other);
				across += g != nullptr ? g->diameter * g->diameter : 0.0;
				++beside;
			}
		}
		const double floor_d = 2.0 * go->radius_inside(go->floor + 1e-3);
		// (round feet pack a round floor to about this share; Stage 108: one alone fits wherever its outside is within the
		// other's inside at every height, as the profile above has it)
		if (beside > 0 && across > 0.6 * floor_d * floor_d) {
			why = refuse("has_no_room_floor", "\"{id}\" has no room for \"{id2}\" on its floor", { { "id", o.id }, { "id2", i.id } });
			return false;
		}
		if (!boundary(why) || !take_off_drains(inner, why)) {
			return false;
		}
		if (moving) {
			leave_bath(inner);
		}
		const Item was = i;
		i.stands_in = outer;
		i.place = Place::In;
		i.lift_cm = lift; // (Stage 900)
		i.bath_held = held; // (Stage 1752)
		i.walls_were.clear();
		o.walls_were.clear();
		forget_walls(i);
		forget_walls(o);
		leave_balances(inner, was);
		// each of its rings with each cell of the other's column: an edge each, set each step (set_walls)
		std::vector<CellId> column{ o.cell };
		for (const CellId cell : layers_of(o)) {
			column.push_back(cell);
		}
		for (size_t r = 0; r < i.rings.size(); ++r) {
			for (const CellId cell : column) {
				EdgeId edge;
				if (world().connect(i.rings[r], cell, PHASES_NONE, &edge, 0.0) == Refusal::None) {
					i.facing.push_back(Item::Contact{ r, cell, edge });
				}
			}
		}
		// (Stage 94) a syringe's open nozzle is in the vessel's liquid now, not the room's air
		if (syringe_of(i) != nullptr && i.mouth.index >= 0 && !dipped(i) && world().disconnect(i.mouth) == Refusal::None) {
			i.mouth = EdgeId{};
			open_mouth(i);
		}
		if (!reshape_bath(outer, why)) {
			return false;
		}
		repoint_mouths(); // (Stage 101) under a bell jar, its mouth (and what stands in it) opens to the jar's air
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `lead`, `unlead`, `bridge`, `supply` (GAME_SPEC §13)
bool Lab::Impl::cmd_lead(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 110) an electrode stood in a vessel; leads; a salt bridge
	if ((what == "stand" && c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0 &&
				is_rod(items[static_cast<size_t>(find(c.at("item").get<std::string>()))])) ||
			what == "lead" || what == "unlead" || what == "bridge" || what == "supply") { // (Stage 151: a supply set)
		return circuit_command(what, c, why);
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `attach` (GAME_SPEC §13)
bool Lab::Impl::cmd_attach(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "attach" && c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0 &&
			thermometer_of(items[static_cast<size_t>(find(c.at("item").get<std::string>()))]) != nullptr) { // (Stage 100)
		why = refuse("has_no_mouth_put_another_stands", "\"{item}\" has no mouth to put on another: it stands in a vessel", { { "item", c.at("item").get<std::string>() } });
		return false;
	}
	if (what == "attach") {
		int thing = -1, to = -1;
		if (c.contains("item") && c.at("item").is_string() && find_or_take(c.at("item").get<std::string>(), why) < 0 && !why.empty()) {
			return false; // (a supply taken out first, Stage 61)
		}
		const bool stopper = c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0
				&& items[static_cast<size_t>(find(c.at("item").get<std::string>()))].kind == Kind::Stopper;
		if (stopper) {
			thing = find(c.at("item").get<std::string>());
		}
		if ((!stopper && !item(c, "item", Kind::Vessel, thing, why)) || !item(c, "to", Kind::Vessel, to, why)) {
			return false;
		}
		Item &x = items[static_cast<size_t>(thing)];
		Item &v = items[static_cast<size_t>(to)];
		if (thing == to || v.kind != Kind::Vessel) {
			why = refuse("something_attached_vessel_s_mouth_not", "something is attached to a vessel's mouth, not to itself or to a balloon");
			return false;
		}
		if (x.on >= 0) {
			why = refuse("already", "\"{id}\" is already on \"{id2}\"", { { "id", x.id }, { "id2", items[static_cast<size_t>(x.on)].id } });
			return false;
		}
		if (x.burst) {
			why = refuse("has_burst", "\"{id}\" has burst", { { "id", x.id } });
			return false;
		}
		if (const glass::Vessel *g = outlet_of(x); g != nullptr) {
			// (Stage 52) a vessel with an outlet at its foot stands on the mouth, its tip in it, and drains into the vessel
			// through its stopcock (a pipette has none: it delivers as it stands); the mouth stays open to the room
			if (x.place == Place::Trash || !on_bench(v, why)) {
				if (why.empty()) {
					why = refuse("not_bench", "\"{id}\" is not on the bench", { { "id", x.id } });
				}
				return false;
			}
			if (v.holds >= 0) {
				why = refuse("mouth_taken", "the mouth of \"{id}\" is taken", { { "id", v.id } });
				return false;
			}
			// (Stage 569: a stopper may be in its mouth: the pressure in it then holds its liquid up)
			if (x.drains_to >= 0 || x.pours_into >= 0 || (x.holds >= 0 && items[static_cast<size_t>(x.holds)].kind != Kind::Stopper) || fixed_under(thing) >= 0) {
				why = refuse("joined_something_take_off_first", "\"{id}\" is joined to something: take it off first", { { "id", x.id } });
				return false;
			}
			if (!boundary(why)) {
				return false;
			}
			EdgeId drain;
			if (world().connect_drain(x.cell, v.cell, &drain) != Refusal::None) {
				why = refuse("cannot_stand_2", "\"{id}\" cannot stand there", { { "id", x.id } });
				return false;
			}
			if (outlet_of(x) != nullptr) {
				drain_set(world().set_drain(drain, 0.0, 0.0)); // (Stage 1939: shut until set_outlets gives it its rate, as a command's transfers may put that off a step)
			}
			const Item was = x;
			x.on = to;
			x.place = Place::On;
			x.col = x.row = -1;
			x.drains_to = to;
			v.holds = thing;
			leave_balances(thing, was);
			if (!g->stopcock()) { // (no stopcock: it runs as it stands; Stage 85: a crucible on its suction flask)
				x.cap = 1.0;
				record(x.id, "cap", 1.0, "player");
			}
			return true;
		}
		if (syringe_of(x) != nullptr) {
			// (Stage 79) a syringe on a vessel's mouth, its nozzle through a bung in it: their gas one, neither open to the
			// room by it
			if (x.screwed || x.tube >= 0 || x.mouth.index < 0) {
				why = refuse("s_nozzle_capped_tubed", "\"{id}\"'s nozzle is capped or tubed", { { "id", x.id } });
				return false;
			}
			if (x.place == Place::Trash || !on_bench(v, why)) {
				if (why.empty()) {
					why = refuse("trash", "\"{id}\" is in the trash", { { "id", x.id } });
				}
				return false;
			}
			if (v.holds >= 0 || v.mouth.index < 0) {
				why = refuse("mouth_taken", "the mouth of \"{id}\" is taken", { { "id", v.id } });
				return false;
			}
			if (!boundary(why)) {
				return false;
			}
			EdgeId joint;
			// (Stage 79, 89: its nozzle, at its foot, in the vessel's neck; Stage 780: its pinhole, made with it)
			if (world().connect(x.cell, v.cell, PHASES_GAS | phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous), nozzle_alone(*syringe_of(x), x), 1, &joint) != Refusal::None) {
				why = refuse("not_room_s_pressure_yet", "\"{id}\" is not at the room's pressure yet", { { "id", v.id } });
				return false;
			}
			if (world().disconnect(v.mouth) != Refusal::None) {
				world().disconnect(joint);
				why = refuse("not_room_s_pressure_yet", "\"{id}\" is not at the room's pressure yet", { { "id", v.id } });
				return false;
			}
			if (world().disconnect(x.mouth) != Refusal::None) {
				world().connect(v.cell, gas_around(v), PHASES_GAS, &v.mouth); // (as it was)
				world().disconnect(joint);
				why = refuse("not_room_s_pressure_yet", "\"{id}\" is not at the room's pressure yet", { { "id", x.id } });
				return false;
			}
			const Item was = x;
			x.on = to;
			x.joint = joint;
			x.place = Place::On;
			x.col = x.row = -1;
			x.mouth = EdgeId{};
			v.holds = thing;
			v.mouth = EdgeId{};
			leave_balances(thing, was);
			return true;
		}
		if (chamber_of(v) != nullptr) { // (Stage 101)
			why = refuse("s_neck_holds_stopcock", "\"{id}\"'s neck holds its stopcock", { { "id", v.id } });
			return false;
		}
		// (Stage 437, GAME_SPEC §13 "Places") a piece of glassware wider than the mouth rests on it, sunk till its outside
		// meets the mouth: its own mouth open, the other's to the room through the gap all round its rim; its outside under
		// the rim facing what is under it there (set_facings)
		// (a condenser's open end, no glassware, takes what is put on it as a joint, as before)
		const glass::Vessel *gx = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
		const glass::Vessel *gv = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
		if (gx != nullptr && gv != nullptr) {
			if (glass::rests_at(*gx, gv->mouth()) < 0.0) {
				why = refuse("would_go_into_stand_it", "\"{id}\" would go into \"{id2}\"'s mouth: stand it in it", { { "id", x.id }, { "id2", v.id } });
				return false;
			}
			if (!on_bench(x, why) || !on_bench(v, why)) {
				return false;
			}
			if (x.place != Place::Bench || joined(x) || x.holds >= 0 || x.pours_into >= 0 || x.inverted || fixed_under(thing) >= 0) {
				why = refuse("cannot_moved_joined_something", "\"{id}\" cannot be moved as it is: it is joined to something", { { "id", x.id } });
				return false;
			}
			if (v.stands_in >= 0 || v.pours_into >= 0 || v.inverted || v.place == Place::On || v.burst || v.mouth.index < 0) {
				why = refuse("cannot_take_vessel_resting_now", "\"{id}\" cannot take a vessel resting on its mouth now", { { "id", v.id } });
				return false;
			}
			if (v.holds >= 0) {
				why = refuse("mouth_taken", "the mouth of \"{id}\" is taken", { { "id", v.id } });
				return false;
			}
			for (const Item &u : items) {
				if (u.pours_into == to) {
					why = refuse("pouring_into", "\"{id}\" is pouring into \"{id2}\"", { { "id", u.id }, { "id2", v.id } });
					return false;
				}
			}
			if (!boundary(why) || !take_off_drains(thing, why)) {
				return false;
			}
			const Item was = x;
			x.on = to;
			x.place = Place::On;
			x.col = x.row = -1;
			v.holds = thing;
			leave_balances(thing, was);
			// each of its rings with each cell of the other's column, as a vessel stood in it (set each step)
			std::vector<CellId> column{ v.cell };
			for (const CellId cell : layers_of(v)) {
				column.push_back(cell);
			}
			for (size_t r = 0; r < x.rings.size(); ++r) {
				for (const CellId cell : column) {
					EdgeId edge;
					if (world().connect(x.rings[r], cell, PHASES_NONE, &edge, 0.0) == Refusal::None) {
						x.facing.push_back(Item::Contact{ r, cell, edge });
					}
				}
			}
			x.walls_were.clear();
			v.walls_were.clear();
			forget_walls(x);
			forget_walls(v);
			return true;
		}
		// adjacency (Stage 27): its fitting seals a neck, not a wide mouth; (Stage 111) a lid rests on a mouth up to its width
		if (const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml); g != nullptr && x.lid_mm > 0.0) {
			if (20.0 * g->mouth() > x.lid_mm) {
				why = refuse("does_not_cover_s", "\"{id}\" does not cover \"{id2}\"'s {value}{value2}", { { "id", x.id }, { "id2", v.id }, { "value", text_of("%.0f mm mouth", 20.0 * g->mouth()) }, { "value2", text_of(": it covers a mouth up to %.0f mm", x.lid_mm) } });
				return false;
			}
		} else if (g != nullptr && 2.0 * g->mouth() > glass::seals()) {
			why = refuse("does_not_seal_s", "\"{id}\" does not seal \"{id2}\"'s {value}{value2}", { { "id", x.id }, { "id2", v.id }, { "value", text_of("%.0f mm mouth", 20.0 * g->mouth()) }, { "value2", text_of(": it fits a neck up to %.0f mm", 10.0 * glass::seals()) } });
			return false;
		}
		if (x.place == Place::Trash || !on_bench(v, why)) {
			if (why.empty()) {
				why = refuse("trash", "\"{id}\" is in the trash", { { "id", x.id } });
			}
			return false;
		}
		if (v.holds >= 0 || v.mouth.index < 0) {
			why = refuse("mouth_taken", "the mouth of \"{id}\" is taken", { { "id", v.id } });
			return false;
		}
		if (!boundary(why)) {
			return false;
		}
		if (x.kind == Kind::Stopper) { // a stopper seals the mouth (Stage 28): no way out for its gas
			for (const Item &u : items) {
				if (u.pours_into == to) {
					why = refuse("pouring_into", "\"{id}\" is pouring into \"{id2}\"", { { "id", u.id }, { "id2", v.id } });
					return false;
				}
			}
			if (v.pours_into >= 0 && !end_pour(static_cast<size_t>(to), why)) {
				return false;
			}
			const bool bored = x.bore_mm > 0.0; // (Stage 108) a stopper with a hole through it: the mouth stays open
			if (!bored && world().disconnect(v.mouth) != Refusal::None) {
				why = refuse("not_room_s_pressure_yet_cannot_2", "\"{id}\" is not at the room's pressure yet: it cannot be sealed as it is", { { "id", v.id } });
				return false;
			}
			x.on = to;
			x.place = Place::On;
			x.col = x.row = -1;
			v.holds = thing;
			if (!bored) {
				v.mouth = EdgeId{};
			}
			return true;
		}
		EdgeId joint;
		world().connect(x.cell, v.cell, PHASES_GAS, &joint);
		if (world().disconnect(v.mouth) != Refusal::None) {
			world().disconnect(joint);
			why = refuse("would_seal_has_no_way_out", "that would seal \"{id}\": \"{id2}\" has no way out for its gas", { { "id", v.id }, { "id2", x.id } });
			return false;
		}
		x.on = to;
		x.joint = joint;
		x.place = Place::On;
		x.col = x.row = -1;
		v.holds = thing;
		v.mouth = EdgeId{};
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `detach` (GAME_SPEC §13)
bool Lab::Impl::cmd_detach(const json &c, std::string &why) {
	int thing = -1;
	if (c.contains("item") && c.at("item").is_string() && find(c.at("item").get<std::string>()) >= 0
			&& items[static_cast<size_t>(find(c.at("item").get<std::string>()))].kind == Kind::Stopper) {
		thing = find(c.at("item").get<std::string>()); // a stopper pulled out
	} else if (!item(c, "item", Kind::Vessel, thing, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	if (x.on < 0) {
		why = refuse("not_anything", "\"{id}\" is not on anything", { { "id", x.id } });
		return false;
	}
	Item &v = items[static_cast<size_t>(x.on)];
	if (!boundary(why)) {
		return false;
	}
	if (outlet_of(x) != nullptr && x.drains_to >= 0) {
		// (Stage 52) a burette or a pipette lifted off: its drain off, its liquid stays in it (a pipette's tip held shut)
		if (!take_off_drain(static_cast<size_t>(thing), why)) {
			return false;
		}
		v.holds = -1;
		x.on = -1;
		to_storage(x);
		x.col = x.row = -1;
		set_beside(thing, v);
		return true;
	}
	if (rests_on(x) >= 0) { // (Stage 437) lifted off the mouth it rested on: its faces there gone, that mouth open
		for (const Item::Contact &f : x.facing) {
			world().disconnect(f.edge);
		}
		x.facing.clear();
		x.walls_were.clear();
		v.walls_were.clear();
		forget_walls(x);
		forget_walls(v);
		v.holds = -1;
		x.on = -1;
		to_storage(x);
		x.col = x.row = -1;
		set_beside(thing, v);
		return true;
	}
	if (x.kind == Kind::Stopper && x.bore_mm > 0.0 && v.mouth.index >= 0) { // (Stage 108) a bored stopper left the mouth open
		v.holds = -1;
		x.on = -1;
		to_storage(x);
		x.col = x.row = -1;
		set_beside(thing, v);
		return true;
	}
	EdgeId mouth;
	world().connect(v.cell, gas_around(v), PHASES_GAS, &mouth);
	if (x.kind != Kind::Stopper && world().disconnect(x.joint) != Refusal::None) {
		world().disconnect(mouth);
		why = refuse("would_seal", "that would seal \"{id}\"", { { "id", x.id } });
		return false;
	}
	v.mouth = mouth;
	v.holds = -1;
	x.on = -1;
	x.joint = EdgeId{};
	if (syringe_of(x) != nullptr) { // (Stage 79) its nozzle open to the room again
		open_mouth(x);
	}
	// it is set down beside the vessel if there is room, else in the cabinet
	to_storage(x);
	x.col = x.row = -1;
	set_beside(thing, v);
	return true;
}

// `probe` (GAME_SPEC §13)
bool Lab::Impl::cmd_probe(const json &c, std::string &why) {
	// the spectral viewer's probe (GAME_SPEC §13, Stage 42): fixed on an item or a part at a place of it in its own
	// frame ("on", "at": 0 to 1 across and down it), on the room ("at" alone: in the bench's squares from its
	// top-left corner), or back in its holder (neither). It reads always; this only says where.
	int at = -1;
	if (!instrument(c, "viewer", at, why)) {
		return false;
	}
	Item &v = items[static_cast<size_t>(at)];
	if (!on_bench(v, why)) {
		return false;
	}
	double u = 0.5, w = 0.5;
	const bool placed = c.contains("at");
	if (placed) {
		const json &a = c.at("at");
		if (!a.is_array() || a.size() != 2 || !a.at(0).is_number() || !a.at(1).is_number() || !std::isfinite(a.at(0).get<double>()) || !std::isfinite(a.at(1).get<double>())) {
			why = refuse("probe_s_two_numbers", "a probe's \"at\" is two numbers");
			return false;
		}
		u = a.at(0).get<double>();
		w = a.at(1).get<double>();
	}
	if (c.contains("on")) {
		if (!c.at("on").is_string()) {
			why = refuse("probe_put_item_part_id", "a probe is put \"on\" an item or a part, by its id");
			return false;
		}
		const std::string on = c.at("on").get<std::string>();
		if (find_binned(on) >= 0) {
			why = refuse("trash_2", "\"{on}\" is in the trash", { { "on", on } });
			return false;
		}
		if (find(on) < 0 && find_part(on) < 0) {
			why = refuse("no_put_probe", "there is no \"{on}\" to put a probe on", { { "on", on } });
			return false;
		}
		v.probe_on = on;
		v.probe_room = false;
	} else {
		v.probe_on.clear();
		v.probe_room = placed;
	}
	v.probe_u = v.probe_on.empty() && !v.probe_room ? 0.0 : u;
	v.probe_v = v.probe_on.empty() && !v.probe_room ? 0.0 : w;
	return true;
}

// `frame` (GAME_SPEC §13)
bool Lab::Impl::cmd_frame(const json &c, std::string &why) {
	// a thermal camera's frame (GAME_SPEC §13, Stage 48): fixed on the room ("room": its top-left in the bench's
	// squares from the bench's top-left corner), or back over the camera's own screen ("home"). It reads always.
	int at = -1;
	if (!instrument(c, "item", at, why)) {
		return false;
	}
	Item &v = items[static_cast<size_t>(at)];
	if (!on_bench(v, why)) {
		return false;
	}
	if (c.value("home", false)) {
		v.thermal.frame_room = false;
		v.thermal.frame_x = v.thermal.frame_y = 0.0;
		return true;
	}
	const json &a = c.contains("room") ? c.at("room") : json();
	if (!a.is_array() || a.size() != 2 || !a.at(0).is_number() || !a.at(1).is_number() || !std::isfinite(a.at(0).get<double>()) || !std::isfinite(a.at(1).get<double>())) {
		why = refuse("frame_put_room_room_two_numbers", "a frame is put on the room at \"room\": two numbers (the bench's squares), or sent \"home\"");
		return false;
	}
	v.thermal.frame_room = true;
	v.thermal.frame_x = a.at(0).get<double>();
	v.thermal.frame_y = a.at(1).get<double>();
	return true;
}

// `thermal` (GAME_SPEC §13)
bool Lab::Impl::cmd_thermal(const json &c, std::string &why) {
	// a thermal camera's settings (Stage 48): each given is set, each checked first; none changes the world
	int at = -1;
	if (!instrument(c, "item", at, why)) {
		return false;
	}
	ThermalSettings t = items[static_cast<size_t>(at)].thermal;
	const auto number_in = [&](const char *key, double lo, double hi, double &to) {
		if (!c.contains(key)) {
			return true;
		}
		if (!c.at(key).is_number() || !(c.at(key).get<double>() >= lo && c.at(key).get<double>() <= hi)) {
			why = refuse("camera_s_number_from", "a camera's \"{key}\" is a number from {value} to {value2}", { { "key", key }, { "value", text_of("%g", lo) }, { "value2", text_of("%g", hi) } });
			return false;
		}
		to = c.at(key).get<double>();
		return true;
	};
	const auto one_of = [&](const char *key, const std::vector<std::string> &names, std::string &to) {
		if (!c.contains(key)) {
			return true;
		}
		if (!c.at(key).is_string() || std::find(names.begin(), names.end(), c.at(key).get<std::string>()) == names.end()) {
			std::string list;
			for (const std::string &n : names) {
				list += (list.empty() ? "" : ", ") + n;
			}
			why = refuse("camera_s_one", "a camera's \"{key}\" is one of {list}", { { "key", key }, { "list", list } });
			return false;
		}
		to = c.at(key).get<std::string>();
		return true;
	};
	std::string range = t.locked ? "lock" : "auto";
	double reflected = t.reflected_c.value_or(20.0);
	if (!one_of("palette", thermal_palette_names(), t.palette) || !number_in("emissivity", 0.1, 1.0, t.emissivity) || !number_in("level_c", -50.0, 2000.0, t.level_c) ||
			!number_in("span_c", 1.0, 2000.0, t.span_c) || !one_of("gain", { "auto", "high", "low" }, t.gain) || !one_of("range", { "auto", "lock" }, range)) {
		return false;
	}
	if (c.contains("reflected_c")) {
		if (c.at("reflected_c").is_string() && c.at("reflected_c").get<std::string>() == "room") {
			t.reflected_c.reset();
		} else if (number_in("reflected_c", -50.0, 500.0, reflected)) {
			t.reflected_c = reflected;
		} else {
			return false;
		}
	}
	if (c.contains("markers")) {
		if (!c.at("markers").is_boolean()) {
			why = refuse("camera_s_markers_true_false", "a camera's \"markers\" is true or false");
			return false;
		}
		t.markers = c.at("markers").get<bool>();
	}
	t.locked = range == "lock";
	items[static_cast<size_t>(at)].thermal = t;
	return true;
}

// `plunger` (GAME_SPEC §13)
bool Lab::Impl::cmd_plunger(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 79) a syringe's plunger held by the hand toward a volume on its scale (mL), or let go (free): the hand pulls
	// it there with what force that takes, up to a hand's most
	int thing = -1;
	if (!item(c, "item", Kind::Vessel, thing, why)) {
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	const glass::Vessel *g = syringe_of(x);
	if (g == nullptr) {
		why = refuse("has_no_plunger_gas_syringe_has", "\"{id}\" has no plunger: a gas syringe has", { { "id", x.id } });
		return false;
	}
	const bool free = c.value("free", false), locking = c.contains("lock");
	const double ml = number(c, "ml", std::numeric_limits<double>::quiet_NaN());
	if (locking && !c.at("lock").is_boolean()) {
		why = refuse("plunger_s_lock_off_lock_true", "a plunger's lock is on or off: {{\"lock\": true}}");
		return false;
	}
	if (!free && !locking && !(ml >= 0.0 && ml <= g->nominal_ml)) {
		why = refuse("plunger_held_ml_scale_0_let", "a plunger is held at \"ml\" on its scale, 0 to {value}, let go: {{\"free\": true}}, or locked: {{\"lock\": true}}", { { "value", text_of("%.0f", g->nominal_ml) } });
		return false;
	}
	if (x.place == Place::Cabinet || x.place == Place::Outbox || x.place == Place::Trash || x.place == Place::Held) {
		why = refuse("not_room", "\"{id}\" is not in the room", { { "id", x.id } });
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	const Item was = x;
	if (locking) { // its lock on where it stands (a hand on it keeps moving it, and leaves it locked where it lets go)
		x.locked = c.at("lock").get<bool>();
		x.lock_m3 = world().piston_volume(x.cell);
	} else if (free) { // the hand off: locked, it stays where it is
		x.hand = false;
		x.lock_m3 = world().piston_volume(x.cell);
	} else {
		x.hand = true;
		x.hand_m3 = (g->volume_below(g->plunger_least) + ml) * 1e-6;
	}
	if (!fit_piston(x)) {
		x = was;
		why = refuse("s_plunger_cannot_held_so", "\"{id}\"'s plunger cannot be held so", { { "id", x.id } });
		return false;
	}
	return true;
}

// `tube` (GAME_SPEC §13)
bool Lab::Impl::cmd_tube(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "tube" || what == "untube") {
		// (Stage 79) two syringes' nozzles joined by a tube: one space, gas and liquid both passing; taken off, each
		// nozzle open to the room again
		int thing = -1;
		if (!item(c, "item", Kind::Vessel, thing, why)) {
			return false;
		}
		Item &x = items[static_cast<size_t>(thing)];
		if (syringe_of(x) == nullptr) {
			why = refuse("tube_joins_two_gas_syringes_nozzles", "a tube joins two gas syringes' nozzles");
			return false;
		}
		if (what == "untube") {
			if (x.tube < 0) {
				why = refuse("has_no_tube_nozzle", "\"{id}\" has no tube on its nozzle", { { "id", x.id } });
				return false;
			}
			if (!boundary(why)) {
				return false;
			}
			if (const int hose = hose_of(thing); hose >= 0) {
				return take_hose(hose, why); // (Stage 98) a real hose: what it holds into the two syringes
			}
			// (a save from before Stage 98: its tube an edge with no volume)
			Item &y = items[static_cast<size_t>(x.tube)];
			world().disconnect(x.tubing);
			for (Item *z : { &x, &y }) {
				open_mouth(*z);
				z->tube = -1;
				z->tubing = EdgeId{};
			}
			return true;
		}
		int to = -1;
		if (!item(c, "to", Kind::Vessel, to, why)) {
			return false;
		}
		Item &y = items[static_cast<size_t>(to)];
		if (to == thing || syringe_of(y) == nullptr) {
			why = refuse("tube_joins_two_gas_syringes_nozzles", "a tube joins two gas syringes' nozzles");
			return false;
		}
		for (const Item *z : { &x, &y }) {
			if (z->tube >= 0 || z->on >= 0 || z->screwed || z->mouth.index < 0) {
				why = refuse("s_nozzle_taken_capped_vessel_tubed", "\"{value}\"'s nozzle is taken (capped, on a vessel, or tubed)", { { "value", z->id } });
				return false;
			}
			if (!on_bench(*z, why)) {
				return false;
			}
		}
		if (!boundary(why)) {
			return false;
		}
		// (Stage 98) a real hose: the core's tube, hung between the two nozzles by its length, the room's air in it,
		// an end on each syringe's foot (Stage 79's was an edge with a conduit and no volume)
		if (!lay_hose(thing, to, why)) {
			return false;
		}
		if (world().disconnect(x.mouth) != Refusal::None) {
			std::string no;
			take_hose(hose_of(thing), no);
			why = refuse("not_room_s_pressure_yet", "\"{id}\" is not at the room's pressure yet", { { "id", x.id } });
			return false;
		}
		x.mouth = EdgeId{};
		if (world().disconnect(y.mouth) != Refusal::None) {
			std::string no;
			take_hose(hose_of(thing), no);
			why = refuse("not_room_s_pressure_yet", "\"{id}\" is not at the room's pressure yet", { { "id", y.id } });
			return false;
		}
		y.mouth = EdgeId{};
		x.tube = to;
		y.tube = thing;
		x.tubing = y.tubing = EdgeId{};
		return true;
	}
	why = refuse("no_command", "there is no command \"{what}\"", { { "what", what } });
	return false;
}

// `untube` (GAME_SPEC §13)
bool Lab::Impl::cmd_untube(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	if (what == "untube" && c.contains("tubing")) {
		const std::string id = c.at("tubing").get<std::string>();
		if (const int at = find_tubing(id); at >= 0 && tubings[static_cast<size_t>(at)].stem) { // (Stage 100)
			why = refuse("thermometer_s_stem_sealed_bulb", "\"{id}\" is a thermometer's stem: it is sealed to its bulb", { { "id", id } });
			return false;
		}
		return take_tubing(id, why);
	}
	return cmd_tube(c, why); // (what follows is cmd_tube's)
}

// `tubing` (GAME_SPEC §13)
bool Lab::Impl::cmd_tubing(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// (Stage 97, GAME_SPEC §13, Glass tubing) glass tubing laid along a path in the bench's plane
	std::vector<tubing::Point> points;
	for (const json &p : c.at("path")) {
		points.push_back(tubing::Point{ p.at(0).get<double>(), p.at(1).get<double>() });
	}
	// (Stage 102) stretches of it holding a liquid, {species, from_cm, to_cm}; its ends closed, "a" or "b"
	std::vector<TubingFill> fills;
	if (c.contains("fill")) {
		if (!c.at("fill").is_array()) {
			why = refuse("tubing_s_fill_list_species_from", "a tubing's fill is a list of {{\"species\", \"from_cm\", \"to_cm\"}}");
			return false;
		}
		for (const json &f : c.at("fill")) {
			if (!f.is_object() || !f.contains("species") || !f.at("species").is_string() || !f.contains("from_cm") || !f.at("from_cm").is_number() || !f.contains("to_cm") ||
					!f.at("to_cm").is_number()) {
				why = refuse("tubing_s_fill_list_species_from", "a tubing's fill is a list of {{\"species\", \"from_cm\", \"to_cm\"}}");
				return false;
			}
			const SpeciesId id = table().find(f.at("species").get<std::string>());
			if (!table().has(id)) {
				why = refuse("no_species", "there is no species \"{species}\"", { { "species", f.at("species").get<std::string>() } });
				return false;
			}
			TubingFill fill{ id, f.at("from_cm").get<double>(), f.at("to_cm").get<double>() };
			if (f.contains("molal")) { // (Stage 110) a solution: {"potassium_nitrate_aq": 1.0}
				if (!f.at("molal").is_object()) {
					why = refuse("tubing_s_fill_s_molal_names", "a tubing's fill's \"molal\" names each dissolved species with its mol/kg");
					return false;
				}
				for (const auto &[name, m] : f.at("molal").items()) {
					const SpeciesId solute = table().find(name);
					if (!table().has(solute) || table().species(solute).phase != Phase::Aqueous || !m.is_number() || !(m.get<double>() > 0.0 && m.get<double>() <= 20.0)) {
						why = refuse("tubing_s_fill_s_molal_names_2", "a tubing's fill's \"molal\" names each dissolved species with its mol/kg, above nought and to 20");
						return false;
					}
					fill.molal.push_back({ solute, m.get<double>() });
				}
			}
			fills.push_back(fill);
		}
	}
	bool closed_a = false, closed_b = false;
	if (c.contains("closed")) {
		if (!c.at("closed").is_array()) {
			why = refuse("tubing_s_closed_ends_are_list", "a tubing's closed ends are a list of \"a\" and \"b\"");
			return false;
		}
		for (const json &e : c.at("closed")) {
			if (!e.is_string() || (e.get<std::string>() != "a" && e.get<std::string>() != "b")) {
				why = refuse("tubing_s_closed_ends_are_list", "a tubing's closed ends are a list of \"a\" and \"b\"");
				return false;
			}
			(e.get<std::string>() == "a" ? closed_a : closed_b) = true;
		}
	}
	// (Stage 98) of the stock's bore, or of its own
	const std::string id = c.at("id").get<std::string>();
	if (c.contains("gel") && !c.at("gel").is_boolean()) {
		why = refuse("tubing_s_gel_true_what_fills", "a tubing's \"gel\" is true (what fills it is set: a salt bridge) or false");
		return false;
	}
	const bool gel = c.value("gel", false);
	if (gel && fills.empty()) {
		why = refuse("gel_set_liquid_tubing_filled_give", "a gel is set in the liquid a tubing is filled with: give its \"fill\"");
		return false;
	}
	if (!lay_tubing(id, std::move(points), c.contains("bore_mm") ? c.at("bore_mm").get<double>() / 10.0 : glass::glass_tubing().bore, why, fills, closed_a, closed_b)) {
		return false;
	}
	// (Stage 110) its filling set as a gel: nothing flows along it, what is dissolved crosses it
	const int at = find_tubing(id);
	return !gel || (at >= 0 && world().set_tube_gel(tubings[static_cast<size_t>(at)].tube, true) == Refusal::None);
}

// `note` (GAME_SPEC §13)
bool Lab::Impl::cmd_note(const json &c, std::string &why) {
	// (Stage 55) a number the student writes in the notebook, under a label: no instrument's, no quantity's
	const std::string label = c.value("label", "");
	const double value = number(c, "value", std::numeric_limits<double>::quiet_NaN());
	if (label.empty() || label.size() > 24 || !std::isfinite(value)) {
		why = refuse("note_label_most_24_characters_value", "a note is {{\"label\" (at most 24 characters), \"value\" (a number), \"unit\"?}}");
		return false;
	}
	notebook.push_back(NoteEntry{ static_cast<int64_t>(world().step()), world().ticks(), label, Quantity{}, value, c.value("unit", ""), false });
	if (notebook.size() > NOTEBOOK_MOST) {
		notebook.erase(notebook.begin());
	}
	return true;
}

// `relabel` (Stage 1170, GAME_SPEC §13, R-LESSON-2): the player's own label on a vessel; empty clears it
bool Lab::Impl::cmd_relabel(const json &c, std::string &why) {
	int i = -1;
	if (!c.contains("text") || !c.at("text").is_string() || c.at("text").get<std::string>().size() > 24) {
		why = refuse("relabel_item_text_most_24", "a relabel is {{\"item\" (a vessel), \"text\" (at most 24 characters)}}");
		return false;
	}
	if (!item(c, "item", Kind::Vessel, i, why)) {
		return false;
	}
	items[static_cast<size_t>(i)].second_label = c.at("text").get<std::string>();
	return true;
}

// `rules` (Stage 238, GAME_SPEC §13.13): the rules the player sets in the free lab or a level of their own, from the
// settings: the lab's limits but its supplies (what the cabinet holds is not a rule the panel sets), and its readings.
// What is locked in a published level is the screen's: the command is the lab's, and journalled like any
bool Lab::Impl::cmd_rules(const json &c, std::string &why) {
	if (!c.contains("limits") || !c.at("limits").is_object() || c.at("limits").contains("supplies")) {
		why = refuse("rules_are_limits_but_supplies", "rules are {{\"limits\": {{...}}}}, a file's limits but its supplies");
		return false;
	}
	Limits next;
	if (!limits_from(c.at("limits"), next, why)) {
		return false;
	}
	next.supplies = limits.supplies;
	next.secret = next.secret || limits.secret; // (Stage 1170) a bench's secret is no rule the panel lifts
	limits = next;
	instruments = next.instruments;
	return true;
}

// `record`, `log`, `unlog`, `erase` (GAME_SPEC §13)
bool Lab::Impl::cmd_record(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	// the notebook (GAME_SPEC §13, Stage 54): it acts on nothing in the world
	if (what == "erase") {
		if (c.contains("entry")) {
			const int64_t at = c.at("entry").is_number_integer() ? c.at("entry").get<int64_t>() : -1;
			if (at < 0 || at >= static_cast<int64_t>(notebook.size())) {
				why = refuse("notebook_has_no_such_entry", "the notebook has no such entry");
				return false;
			}
			notebook.erase(notebook.begin() + static_cast<std::ptrdiff_t>(at)); // (Stage 251: a 32-bit offset on wasm32)
		} else {
			notebook.clear();
		}
		return true;
	}
	Quantity q;
	if (!quantity_of_command(c, q, why)) {
		return false;
	}
	const std::string named = c.value("label", "");
	if (what == "record") {
		return record_note(q, named, why);
	}
	const auto same = [&](const NoteLogger &l) { return l.quantity.item == q.item && l.quantity.what == q.what && l.quantity.measure == q.measure; };
	if (what == "unlog") {
		const auto at = std::find_if(loggers.begin(), loggers.end(), same);
		if (at == loggers.end()) {
			why = refuse("nothing_logs", "nothing logs {value}", { { "value", label_of(q) } });
			return false;
		}
		loggers.erase(at);
		return true;
	}
	const double every = number(c, "every", -1.0);
	if (!(every >= 1.0 && every <= 3600.0)) {
		why = refuse("logger_records_every_1_3600_seconds", "a logger records \"every\" 1 to 3600 seconds");
		return false;
	}
	bool instrument = false;
	if (!note_reading(q, instrument)) {
		why = instruments ? refuse("no_instrument_reads", "no instrument reads {value}", { { "value", label_of(q) } }) : refuse("no_read", "there is no {value} to read", { { "value", label_of(q) } });
		return false;
	}
	loggers.erase(std::remove_if(loggers.begin(), loggers.end(), same), loggers.end());
	// (on the whole multiples of its interval: two loggers of one interval write at the same moments, a row a moment)
	const int64_t n = std::max<int64_t>(1, ticks_of(every)), now = world().ticks();
	loggers.push_back(NoteLogger{ named.empty() ? label_of(q) : named, q, every, (now + n - 1) / n * n });
	return true;
}

// `goal`, `ungoal` (GAME_SPEC §13)
bool Lab::Impl::cmd_goal(const json &c, std::string &why) {
	const std::string what = c.at("do").get<std::string>();
	int slot = 0;
	if (!slot_of(c, slot, why)) {
		return false;
	}
	const int there = goal_in(slot);
	if (there >= 0 && goals[static_cast<size_t>(there)].game) {
		why = refuse("cannot_changed", "{value}{name}\": it cannot be changed", { { "value", text_of("slot %.0f holds the game's goal \"", slot) }, { "name", goals[static_cast<size_t>(there)].name } });
		return false;
	}
	if (what == "ungoal") {
		if (there < 0) {
			why = text_of("slot %.0f has no goal", slot);
			return false;
		}
		goals.erase(goals.begin() + there);
		return true;
	}
	Goal g;
	g.slot = slot;
	g.name = c.value("name", std::string());
	if (g.name.empty() || g.name.size() > MAX_SAYS) {
		why = text_of("a goal has a \"name\", at most %.0f characters", static_cast<double>(MAX_SAYS));
		return false;
	}
	if (!terms_from(c.value("terms", json()), g.terms, why)) {
		return false;
	}
	// (Stage 1170, R-LESSON-2) on a secret bench a goal of the player's own names no substance: it would tell what a
	// vessel holds
	if (secret_now()) {
		for (const GoalTerm &t : g.terms) {
			if (table().has(table().find(t.quantity.what))) {
				why = refuse("secret_goal_names_no_substance", "a secret bench: a goal of your own names no substance ({what})", { { "what", t.quantity.what } });
				return false;
			}
		}
	}
	if (there >= 0) {
		g.id = goals[static_cast<size_t>(there)].id;
		g.met = goals[static_cast<size_t>(there)].met;
		goals[static_cast<size_t>(there)] = g;
	} else {
		do {
			g.id = "goal" + std::to_string(++goals_made);
		} while (find_goal(g.id) >= 0 || taken(g.id));
		goals.push_back(g);
	}
	detect_goals(false);
	return true;
}

// `submit` (GAME_SPEC §13)
bool Lab::Impl::cmd_submit(const json &c, std::string &why) {
	int thing = -1;
	if (!item(c, "item", Kind::Vessel, thing, why)) {
		return false;
	}
	int slot = 0;
	if (c.contains("slot")) {
		if (!slot_of(c, slot, why)) {
			return false;
		}
		if (held_in(slot) >= 0) {
			why = refuse("refused_2", "{value}{id}\"", { { "value", text_of("slot %.0f holds \"", slot) }, { "id", items[static_cast<size_t>(held_in(slot))].id } });
			return false;
		}
		if (const int g = goal_in(slot); g >= 0 && !goals[static_cast<size_t>(g)].item.empty()) { // (Stage 1169)
			why = refuse("slot_goal_judged_on_bench", "slot {slot} shows a goal judged on the bench's \"{id}\": nothing is handed in there",
				{ { "slot", std::to_string(slot) }, { "id", goals[static_cast<size_t>(g)].item } });
			return false;
		}
	} else { // the first free slot without a goal, else the first free one (never one whose goal is a bench vessel's)
		for (int k = 1; k <= OUTBOX_SLOTS && slot == 0; ++k) {
			slot = held_in(k) < 0 && goal_in(k) < 0 ? k : 0;
		}
		for (int k = 1; k <= OUTBOX_SLOTS && slot == 0; ++k) {
			const int g = goal_in(k);
			slot = held_in(k) < 0 && (g < 0 || goals[static_cast<size_t>(g)].item.empty()) ? k : 0;
		}
		if (slot == 0) {
			why = refuse("outbox_full_every_slot_holds_something", "the outbox is full: every slot holds something");
			return false;
		}
	}
	Item &x = items[static_cast<size_t>(thing)];
	if (x.on >= 0 || x.holds >= 0) {
		why = refuse("still_joined_something", "\"{id}\" is still joined to something", { { "id", x.id } });
		return false;
	}
	if (x.place == Place::Cabinet) {
		why = refuse("cabinet", "\"{id}\" is in the cabinet", { { "id", x.id } });
		return false;
	}
	if (!take_off_drains(thing, why)) { // away from the outlet it stood under
		return false;
	}
	// lifted off its burner, which stays where the vessel stood (a balance too, Stage 50, which has no edge)
	for (Item &other : items) {
		if (other.under == thing && stands_under(other.kind)) {
			other.under = -1;
		} else if (other.under == thing) {
			if (!boundary(why)) {
				return false;
			}
			world().disconnect(other.heats);
			other.under = -1;
			if (other.gas.on) {
				lay_soot(other, nullptr); // (Stage 538)
			}
			other.heats = EdgeId{};
		}
	}
	const Item was = x;
	x.submitted = true;
	x.place = Place::Outbox;
	x.slot = slot;
	x.col = x.row = -1;
	for (size_t i = 0; i < items.size(); ++i) {
		if ((items[i].kind == Kind::Burner || stands_under(items[i].kind)) && items[i].place == Place::Under && items[i].under < 0) {
			to_storage(items[i]);
			set_beside(static_cast<int>(i), was); // where the vessel stood, or beside it
		}
	}
	detect_goals(false);
	return true;
}


// (Stage 180) a command, and the reason it was refused for: the one that made its text (else its text, unnamed)
bool Lab::command(std::string_view command_json, std::string &why) {
	return command(command_json, why, {});
}

bool Lab::command(std::string_view command_json, std::string &why, const std::function<void(const Lab &)> &after_step) {
	const std::function<void()> told = [&] { after_step(*this); };
	struct Told { // (the one that runs: a command that puts the lab back as it was leaves another)
		Lab &of;
		Told(Lab &lab, const std::function<void()> *what) : of(lab) { of.impl_->after_step = what; }
		~Told() { of.impl_->after_step = nullptr; }
	} const telling(*this, after_step ? &told : nullptr);
	if (impl_->journal != nullptr) { // (Stage 205: the procedure's reading before it runs)
		impl_->journal->commanding(command_json, *this);
	}
	forget_reason();
	Impl *m = impl_.get(); // (a refused command that took a supply puts the lab back as it was: impl_ another)
	++m->pair_taken; // (Stage 300, D32: what an ideal lab was given)
	m->ideal_refused.reset();
	// (Stage 300, GAME_SPEC §13.20) a pair's: to both its labs, but a wait, `shadow` and one addressed to one lab
	std::string to;
	bool mirrored = false;
	json c;
	if (m->shadow.lab || command_json.find("\"lab\"") != std::string_view::npos) {
		c = json::parse(command_json, nullptr, false, true);
		if (c.is_object()) {
			const std::string what = c.value("do", "");
			const Command *named = command_of(what);
			to = c.contains("lab") && c.at("lab").is_string() ? c.at("lab").get<std::string>() : std::string();
			mirrored = m->shadow.lab && to.empty() && what != "shadow" && !(named != nullptr && (named->marks & WAITS) != 0);
		}
	}
	bool ran = false;
	if (to == "ideal") {
		if (!m->shadow.lab) {
			m->stamp = next_stamp();
			why = refuse("no_ideal_lab", "there is no ideal lab: a `shadow` makes one");
		} else {
			json inner = c;
			inner.erase("lab");
			++m->pair_given;
			ran = m->shadow.lab->command(inner.dump(), why, after_step);
			m->ideal_refused = m->shadow.lab->refusal();
			m->stamp = next_stamp();
		}
	} else {
		ran = command_run(command_json, why);
		m = impl_.get();
	}
	if (ran) {
		m->refusal_kept.reset();
	} else if (to == "ideal" && m->ideal_refused) {
		m->refusal_kept = m->ideal_refused;
	} else {
		const Reason &r = last_reason();
		m->refusal_kept = !r.id.empty() && say_of(r) == why ? r : Reason{ "unnamed", { { "text", why } }, "{text}" };
	}
	if (mirrored && m->shadow.lab) {
		++m->pair_given;
		std::string no;
		if (!m->shadow.lab->command(command_json, no, after_step)) {
			m->ideal_refused = m->shadow.lab->refusal();
		}
	}
	if (m->shadow.lab) {
		std::string broke;
		if (!m->pair_clock(Lab::RunOptions{}, broke)) {
			ran = false;
			why = broke;
		}
	}
	if (impl_->journal != nullptr) { // (Stage 186)
		impl_->journal->command(command_json, ran, *this);
	}
	return ran;
}

std::optional<Reason> Lab::refusal() const {
	return impl_->refusal_kept;
}

bool Lab::command_run(std::string_view command_json, std::string &why) {
	impl_->stamp = next_stamp();
	if (impl_->broken) {
		why = refuse("invariant_failed_earlier_lab_takes_no", "an invariant failed earlier: the lab takes no more commands");
		return false;
	}
	json c;
	try {
		c = json::parse(command_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = refuse("command_not_json", "the command is not JSON: {what}", { { "what", e.what() } });
		return false;
	}
	// (Stage 143, GAME_SPEC §13.8) of its format, or refused before anything of it is read: a key the command does not
	// take, or of the wrong type, named
	if (!schema::check(c, *schema::table("command"), why)) {
		why = refuse("command_format", "the command's {why}", { { "why", why } });
		return false;
	}
	// (Stage 61) a command that names a supply none of whose copies is out takes one out as it runs: refused, it
	// leaves the lab as it was, that copy too (the lab as saved before it)
	bool takes = false;
	if (c.is_object()) {
		for (const auto &[key, value] : c.items()) {
			takes = takes || (key != "do" && value.is_string() && impl_->find_supply(value.get<std::string>()) >= 0 && impl_->find(value.get<std::string>()) < 0);
		}
	}
	std::unique_ptr<Lab> before = takes ? copy() : nullptr; // (Stage 188: a copy, not a save's text)
	// (Stage 220) while the lab is a bench (no time passed), what was there before it: what the command made is the rest
	const bool arranging = !impl_->opened.is_null() && impl_->world().step() == 0 && impl_->world().ticks() == 0;
	std::vector<std::string> had;
	const size_t parts_had = impl_->parts.size(), tubings_had = impl_->tubings.size();
	if (arranging) {
		for (const Item &x : impl_->items) {
			had.push_back(x.id);
		}
	}
	// (Stage 117) a command that changes the lab (anything but a wait) takes the guide back to 1/60 s: what it changed
	// is taken from there
	const std::string what = c.is_object() ? c.value("do", "") : "";
	const Command *named = command_of(what);
	const bool waits = named != nullptr && (named->marks & WAITS) != 0; // (Stage 180: by its mark)
	// (Stage 300) the lab's own digest, its ideal lab's aside: a pair's real lab steps as it would alone
	const auto own_digest = [this] {
		std::unique_ptr<Lab> ideal = std::move(impl_->shadow.lab);
		const std::string d = digest();
		impl_->shadow.lab = std::move(ideal);
		return d;
	};
	// (Stage 528) A held pour's new tilt changes the lab, whatever else is so: the digest says each vessel's tilt. A hand
	// gives one at every frame, and the two digests about it were a tenth of a frame
	const bool tilts = [&] {
		if (what != "pour" || c.size() != 3u + (c.contains("flow") ? 1u : 0u) + (c.contains("keep") ? 1u : 0u) || !c.contains("from") || !c.contains("rate") || !c.at("from").is_string() || !c.at("rate").is_number()) {
			return false;
		}
		const int from = impl_->find(c.at("from").get<std::string>());
		const double rate = c.at("rate").get<double>();
		return from >= 0 && impl_->items[static_cast<size_t>(from)].pours_into >= 0 && (rate != impl_->items[static_cast<size_t>(from)].tilt || (c.contains("flow") && c.at("flow").is_number() && c.at("flow").get<double>() != impl_->items[static_cast<size_t>(from)].plan_ml_s) || (c.contains("keep") && c.at("keep").is_number() && c.at("keep").get<double>() * 1e-6 != impl_->items[static_cast<size_t>(from)].plan_keep_m3));
	}();
	// (only a guide longer than 1/60 s is taken back: one the step has made shorter stands, whatever is changed)
	const bool longer = !waits && impl_->guide > STEP_TICKS;
	const std::string print = longer && !tilts ? own_digest() : std::string();
	bool ran = false;
	try {
		ran = impl_->run(c, why);
		if (ran && longer && (tilts || own_digest() != print)) {
			impl_->guide = STEP_TICKS;
		}
		if (ran && !impl_->tubings.empty()) { // (Stage 97) ends follow the bench
			std::string no;
			impl_->follow_tubings(no);
		}
		impl_->release_probes();
		impl_->release_held(); // (Stage 423)
		// (Stage 198) a command taken while no time has passed is part of the bench as arranged (Lab::bench)
		if (ran && !impl_->opened.is_null() && impl_->world().step() == 0 && impl_->world().ticks() == 0) {
			impl_->arranged.push_back(c);
			std::vector<std::string> made;
			for (const Item &x : impl_->items) {
				if (std::find(had.begin(), had.end(), x.id) == had.end()) {
					made.push_back(x.id);
				}
			}
			if (!arranging || impl_->parts.size() != parts_had || impl_->tubings.size() != tubings_had) {
				made.push_back(std::string()); // something else made: no copy alone
			}
			impl_->arranged_made.push_back(std::move(made));
		}
	} catch (const std::exception &e) {
		why = refuse("command_malformed", "the command is malformed: {what}", { { "what", e.what() } });
		ran = false;
	}
	if (!ran && before) {
		// (Stage 196) what is of the lab object and not of what it holds goes on with it: whether it checks, its journal
		// (the refusal and what follows recorded, D5), the step's length, the guide's limits, the cost's clock
		const bool checking = impl_->check, unchecked = impl_->unchecked; // (Stage 1155: and whether it never checks)
		Journal *journal = impl_->journal;
		const int64_t step_ticks = impl_->sim->step_ticks();
		const chem::Simulation::GuideLimits limits = impl_->sim->guide_limits();
		double (*cost_clock)() = impl_->cost_clock;
		impl_ = std::move(before->impl_);
		impl_->check = checking;
		impl_->unchecked = unchecked;
		impl_->journal = journal;
		impl_->sim->set_step_ticks(step_ticks);
		impl_->sim->set_guide_limits(limits);
		impl_->cost_clock = cost_clock;
		impl_->sim->set_cost_clock(cost_clock);
	}
	return ran;
}

} // namespace lab
