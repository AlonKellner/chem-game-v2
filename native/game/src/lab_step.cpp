// detection, notices, step_once, pressure, shattering, balloons, probes, balances (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "lab/balloon.hpp"
#include "chem/builtin_ids.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"
#include "state_tables.hpp"
#include "lab/shock.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <map>
#include <cstdlib>
#include <cstring>

namespace lab {

// (Stage 822) An invariant's failure kept by name: its catalogue id (the text's own first word: "C2: step 41: ..."), the
// lab's step and tick, the cell the text names and that cell's name, the vessel, and the readout's message
namespace {
const std::map<std::string, std::string> &catalogue_names() {
	static const std::map<std::string, std::string> names{
#include "catalogue_names.inc"
	};
	return names;
}
bool word_in(const std::string &text, const std::string &word) {
	for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
		const auto part = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; };
		if ((at == 0 || !part(text[at - 1])) && (at + word.size() == text.size() || !part(text[at + word.size()]))) {
			return true;
		}
	}
	return false;
}
} // namespace

void Lab::Impl::keep_failure(const std::string &violation, const std::string &vessel, const std::string &message) {
	json f{ { "invariant", "" }, { "message", message }, { "violation", violation }, { "step", static_cast<int64_t>(world().step()) - 1 }, // (the step that failed, as the checks count it: the world has taken it)
		
		{ "ticks", static_cast<int64_t>(world().ticks()) }, { "from_ticks", step_began }, { "seconds", chem::ticks_seconds(static_cast<int64_t>(world().ticks())) } };
	if (const size_t colon = violation.find(':'); colon != std::string::npos && colon > 0 && colon <= 8) {
		f["invariant"] = violation.substr(0, colon);
		const auto named = catalogue_names().find(f["invariant"].get<std::string>());
		f["name"] = named != catalogue_names().end() ? named->second : std::string{}; // (GAME_SPEC §18's own words)
	}
	json species = json::array(); // the species the text names, by the table's ids
	for (int32_t s = 0; s < table().species_count(); ++s) {
		const std::string id(table().species(SpeciesId{ s }).id);
		if (word_in(violation, id)) {
			species.push_back(id);
		}
	}
	if (!species.empty()) {
		f["species"] = std::move(species);
	}
	if (const size_t at = violation.find("cell "); at != std::string::npos) {
		const char *p = violation.c_str() + at + 5;
		char *end = nullptr;
		const long c = std::strtol(p, &end, 10);
		if (end != p && c >= 0 && c < static_cast<long>(world().cell_count())) {
			f["cell"] = c;
			f["cell_name"] = world().cell_name(CellId{ static_cast<int32_t>(c) });
		}
	}
	if (!vessel.empty()) {
		f["vessel"] = vessel;
	} else if (f.contains("cell")) {
		const int32_t c = f["cell"].get<int32_t>();
		for (const Item &x : items) { // the vessel whose cell, or one of whose wall's rings, it is
			if (x.cell.index == c || std::any_of(x.rings.begin(), x.rings.end(), [&](CellId r) { return r.index == c; })) {
				f["vessel"] = x.id;
				break;
			}
		}
	}
	failure = std::move(f);
}

bool Lab::Impl::stop(std::string &why, const std::string &violation, const std::string &vessel, bool noticed) {
	broken = true;
	why = refuse("invariant_failed", "an invariant failed: {value}", { { "value", vessel.empty() ? violation : vessel + ": " + violation } });
	if (noticed) {
		note(Notice::Danger, "", why + ": the lab stopped");
	}
	keep_failure(violation, vessel, why);
	return false;
}

namespace {

// the first place of a row of flags not nought, at `k` or after it
size_t next_on(const uint8_t *row, size_t size, size_t k) {
	for (uint64_t eight = 0; k + 8 <= size; k += 8) {
		std::memcpy(&eight, row + k, 8);
		if (eight != 0) {
			break;
		}
	}
	while (k < size && row[k] == 0) {
		++k;
	}
	return k;
}

} // namespace

auto Lab::Impl::detect(bool quiet) -> void {
	const SpeciesTable &t = table();
	const size_t species = static_cast<size_t>(t.species_count()), rated = sim->rated().size();
	present.resize(items.size() * species, 0);
	running.resize(items.size() * rated, 0);
	boiling.resize(items.size(), 0);
	full.resize(items.size(), 0);
	pressed.resize(items.size(), 0);
	flowing.resize(items.size(), 0);
	water_g.resize(items.size(), 0.0);
	touched.resize(items.size(), 0);
	const auto held_next = [&](CellId c, size_t k) { // (Stage 525) the next species a cell holds; none of a cell that is not there
		if (c.index < 0 || c.index >= world().cell_count()) {
			return species;
		}
		const chem::SparseCounts &held = world().snapshot_cell(c).amount;
		const size_t at = held.from(k);
		return at < held.size() ? at : species;
	};
	for (size_t i = 0; i < items.size(); ++i) {
		const Item &x = items[i];
		if (!holds_matter(x)) {
			continue;
		}
		if (x.kind == Kind::Tray) {
			// all it holds, its gas too: what condenses or boils in it is no spill (Stage 28: a burst's hot water)
			// (Stage 265: and every puddle's, what is on the floor; `tray_g` is all of it, its key kept)
			double held = 0.0;
			const auto next = [&](size_t k) { // (Stage 525) the species any of it holds: the others weigh nothing
				size_t at = held_next(x.cell, k);
				for (const Puddle &p : puddles) {
					at = p.used ? std::min(at, held_next(p.cell, k)) : at;
				}
				return at;
			};
			for (size_t k = next(0); k < species; k = next(k + 1)) {
				const SpeciesDef &def = t.species(SpeciesId{ static_cast<int32_t>(k) });
				held += !def.wall ? grams(x.cell, SpeciesId{ static_cast<int32_t>(k) }) : 0.0;
				for (const Puddle &p : puddles) {
					held += p.used && !def.wall ? grams(p.cell, SpeciesId{ static_cast<int32_t>(k) }) : 0.0;
				}
			}
			// (Stage 264: what runs down a vessel's outside to it is told once, as it runs over: lab_brim.cpp)
			// (Stage 633: and while a spill goes on, its wall dried between its drops)
			const bool coats = std::any_of(items.begin(), items.end(), [this](const Item &y) { return spilling(y); });
			if (!quiet && !coats && held > tray_g + 0.01) {
				note(Notice::Warning, "tray", text_of("%.2f g spilled onto the floor: a vessel overflowed, or broke", held - tray_g));
			}
			tray_g = held;
			continue;
		}
		const bool by_hand = touched[i] != 0;
		touched[i] = 0;
		// what is there: a solid, liquid or dissolved species appearing, or used up
		// (Stage 525: of the species its cells hold and those it was seen to; the others were not there and are not)
		const std::vector<CellId> its = holding(x);
		const auto next = [&](size_t k) {
			size_t at = next_on(&present[i * species], species, k);
			for (const CellId c : its) {
				at = std::min(at, held_next(c, k));
			}
			return at;
		};
		for (size_t k = next(0); k < species; k = next(k + 1)) {
			const SpeciesId s{ static_cast<int32_t>(k) };
			const SpeciesDef &def = t.species(s);
			if (def.wall || def.phase == Phase::Gas || def.retired) {
				continue; // (Stage 63: a retired formula unit is never held, its ions are)
			}
			uint8_t &was = present[i * species + k];
			const double g = grams(its, s);
			if (!was && g >= 0.001) {
				was = 1;
				if (!quiet && !by_hand) {
					// (Stage 1170, R-LESSON-2) a secret vessel's by what an eye sees of it
					if (!secret_now()) {
						note(Notice::Event, x.id, named(t, s) + " appeared in " + x.id);
					} else if (def.phase != Phase::Aqueous) {
						note(Notice::Event, x.id, (def.phase == Phase::Solid ? "a solid" : "a liquid") + std::string(" appeared in ") + x.id);
					}
				}
			} else if (was && g < 0.0001) {
				was = 0;
				if (!quiet && !by_hand) {
					if (!secret_now()) {
						note(Notice::Event, x.id, named(t, s) + " is used up in " + x.id);
					} else if (def.phase == Phase::Solid) {
						note(Notice::Event, x.id, "a solid is gone from " + x.id); // (Stage 1170)
					}
				}
			}
		}
		// a reaction with a rate law starting or stopping there (moving more than a ten-millionth of a mole a reading, or none)
		const chem::SparseCounts *ran = sim->tallied(x.cell);
		const auto reaction_debt = [&](chem::CellId cell, size_t r) {
			const std::vector<double> &carried = sim->reaction_remainders();
			const size_t slot = static_cast<size_t>(cell.index) * sim->rated().size() + r;
			return slot < carried.size() && carried[slot] <= -1.0;
		};
		const auto next_run = [&](size_t r) { return std::min(next_on(running.data() + i * rated, rated, r), ran != nullptr ? ran->from(r) : rated); };
		for (size_t r = next_run(0); r < rated; r = next_run(r + 1)) {
			const int64_t extent = ran != nullptr ? (*ran)[r] : 0;
			const double mol = std::fabs(static_cast<double>(extent)) * MOL_PER_QUANTUM;
			uint8_t &on = running[i * rated + r];
			const Reaction &reaction = sim->rated()[r];
			if (!on && mol >= 1e-7) {
				on = 1;
				if (!quiet && !secret_now()) { // (Stage 1170: its text may name what is there)
					const ReactionNote *n = reaction_note(reaction); // (Stage 478: its own texts, or the built-in ones by its id)
					const std::string says = n != nullptr && !n->says.empty() ? std::string(n->says) : std::string(reaction.id()) + " began";
					note(static_cast<Notice::Level>(n != nullptr ? n->level : 0), x.id, x.id + ": " + says);
				}
			} else if (on == 1 && mol < 1e-9) {
				// (Stage 514) nothing in this reading: it has stopped if the next says so too. A step that a command's end
				// cut short can be a reading of its own, and next to nothing moves in it whatever goes on: its time is
				// short, and what the long step before it took too much is paid back from it first (GAME_SPEC §7)
				on = 2;
			} else if (on == 2 && mol >= 1e-9) {
				on = 1;
			} else if (on == 2 && reaction_debt(x.cell, r)) {
				// (Stage 585) still paying back what a long step took too much (its trapezoid's carry below nought, GAME_SPEC
				// §7): it goes on. A reaction that stops (at its balance, with nothing to go with) carries nothing
			} else if (on == 2) {
				on = 0;
				if (!quiet && !secret_now()) {
					std::string name(reaction.id());
					std::replace(name.begin(), name.end(), '_', ' ');
					note(Notice::Detail, x.id, x.id + ": " + name + " stopped");
				}
			}
		}
		// boiling, and boiling dry: open, at 99.5 C; sealed (Stage 28), where its gas is nearly all steam, at
		// whatever temperature its pressure lets it
		const double kelvin_now = kelvin(x.cell), water = grams(x.cell, builtin::water);
		double steam_share = 0.0;
		if (sealed(x)) {
			double gas = 0.0;
			const chem::SparseCounts &held = world().snapshot_cell(x.cell).amount;
			for (size_t k = held.first(); k < held.size(); k = held.after(k)) {
				gas += t.species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas ? world().amount(x.cell, SpeciesId{ static_cast<int32_t>(k) }).mol() : 0.0;
			}
			steam_share = gas > 0.0 ? world().amount(x.cell, builtin::steam).mol() / gas : 0.0;
		}
		// sealed, it boils while its water goes to steam under a gas of steam (more than 10 ug a reading: its vapour's
		// room is small, so heat raises it along its saturation and little goes to steam)
		const bool going = water < water_g[i] - 1e-5;
		water_g[i] = water;
		const bool hot = sealed(x) ? steam_share >= 0.97 && going : kelvin_now >= 273.15 + 99.5 && !x.bump_held; // (Stage 802: held over its boil, not boiling)
		const bool cooled = sealed(x) ? steam_share < 0.95 || !going : kelvin_now < 273.15 + 99.0;
		if (!boiling[i] && water >= 0.05 && hot) {
			boiling[i] = 1;
			if (!quiet) {
				note(Notice::Event, x.id, x.id + (sealed(x) ? text_of(" boils, sealed, at %.0f C", kelvin_now - 273.15) + text_of(" and %.0f kPa", pressure_pa(x) / 1000.0) : " boils"));
			}
		} else if (boiling[i] && (water < 0.05 || cooled)) {
			boiling[i] = 0;
			if (!quiet) {
				if (water < 0.05) {
					note(Notice::Warning, x.id, x.id + " boiled dry: no water is left"); // (Stage 1511: what stays solid is not denied)
				} else {
					note(Notice::Event, x.id, x.id + " stopped boiling");
				}
			}
		}
		// a sealed vessel near what gives way (Stage 28): its stopper's hold, or its glass
		if (x.kind == Kind::Vessel && !x.burst) {
			const double over = sealed(x) ? pressure_pa(x) - world().room_pressure() : 0.0, limit = gives_way(x);
			const bool stoppered = x.holds >= 0 && items[static_cast<size_t>(x.holds)].kind == Kind::Stopper && stopper_pops(items[static_cast<size_t>(x.holds)], x) <= glass_burst(x);
			if (!pressed[i] && over >= 0.8 * limit) {
				pressed[i] = 1;
				if (!quiet) {
					note(Notice::Warning, x.id, x.id + text_of(" is at %.0f kPa", (over + world().room_pressure()) / 1000.0) + (stoppered ? ": its stopper pops" : ": its glass bursts")
									+ text_of(" past %.0f kPa", (limit + world().room_pressure()) / 1000.0));
				}
			} else if (pressed[i] && over < 0.7 * limit) {
				pressed[i] = 0;
			}
		}
		// a pour running, stopping, and its vessel run dry (Stage 28)
		if (!quiet) { // (a bench that opens past a range is told at its first reading)
			if (!secret_now()) { // (Stage 1170: it names the salt)
				past_tested(x, its);
			}
		}
		if (x.kind == Kind::Vessel) {
			double rate = 0.0;
			if (x.pours_into >= 0 && x.pour.index >= 0) {
				rate = world().edges()[static_cast<size_t>(x.pour.index)].rate;
			}
			const double left_ml = liquid_m3(x) * 1e6;
			const bool runs = x.pours_into >= 0 && rate > 0.0 && left_ml > 0.05;
			const std::string into = x.pours_into >= 0 ? items[static_cast<size_t>(x.pours_into)].id : std::string("it");
			if (!flowing[i] && runs) {
				flowing[i] = 1;
				if (!quiet) {
					note(Notice::Detail, x.id, x.id + " pours into " + into);
				}
			} else if (flowing[i] && !runs) {
				flowing[i] = 0;
				if (!quiet) {
					if (left_ml <= 0.05) {
						note(Notice::Event, x.id, x.id + " is empty: nothing more pours" + (x.pours_into >= 0 ? " into " + into : std::string()));
					} else {
						note(Notice::Detail, x.id, x.id + " stopped pouring");
					}
				}
			}
		}
		// a balloon nearly full
		if (x.kind == Kind::Bag && !x.burst && !x.retired) {
			const Fill fill = fill_of(t, world().snapshot_cell(x.cell), kelvin_now, &world().open_meta());
			const double share = (fill.gas + fill.condensed) / bag_capacity_m3(x); // (Stage 1430: its burst on its mouth)
			if (!full[i] && share >= 0.8) {
				full[i] = 1;
				if (!quiet) {
					note(Notice::Warning, x.id, x.id + text_of(" is %.0f%% full: past its capacity it bursts", 100.0 * share));
				}
			} else if (full[i] && share < 0.7) {
				full[i] = 0;
			}
		}
	}
	detect_goals(quiet);
	sim->clear_tally();
}

// (Stage 880, GAME_SPEC §13.4) a vessel past where a salt's dissolving was held to measurements: said once, a warning, and
// nothing refused; said again only once it has been back within by a tenth of the molality, two degrees
auto Lab::Impl::past_tested(const Item &x, const std::vector<CellId> &its) -> void {
	const SpeciesTable &t = table();
	const SpeciesId water = t.find("water");
	if (water.index < 0) {
		return;
	}
	for (const auto &[ri, salt] : tested_salts) { // (its dissolving: the salt out of its ions)
		const Reaction &r = own_reactions[ri];
		const SpeciesDef &def = t.species(SpeciesId{ salt });
		const std::string key = x.id + "|" + std::string(def.id);
		const auto told = std::find(untested.begin(), untested.end(), key);
		const double slack = told != untested.end() ? 1.0 : 0.0;
		bool hot = false, strong = false;
		for (const CellId c : its) {
			const double kg = grams(c, water) * 1e-3;
			if (!(kg > 1e-6)) {
				continue; // (dry, or no cell at all: nothing dissolves)
			}
			const chem::SparseCounts &held = world().snapshot_cell(c).amount;
			// the salt itself, or every one of its ions dissolved past a trace
			bool there = held[static_cast<size_t>(salt)] > 0;
			if (!there) {
				there = true;
				for (const chem::Term &term : r.terms()) {
					there = there && (term.species.index == salt || term.species == water || static_cast<double>(held[static_cast<size_t>(term.species.index)]) * MOL_PER_QUANTUM > 1e-6 * kg);
				}
			}
			if (!there) {
				continue;
			}
			const double celsius = kelvin(c) - 273.15;
			hot = hot || (def.tested.most_c > def.tested.least_c && (celsius > def.tested.most_c - 2.0 * slack || celsius < def.tested.least_c + 2.0 * slack - 0.5));
			strong = strong || (def.tested.ion >= 0 && static_cast<double>(held[static_cast<size_t>(def.tested.ion)]) * MOL_PER_QUANTUM > def.tested.most_molal * (1.0 - 0.1 * slack) * kg);
		}
		if (!hot && !strong) {
			if (told != untested.end()) {
				untested.erase(told);
			}
		} else if (told == untested.end()) {
			untested.push_back(key);
			note(Notice::Warning, x.id, x.id + ": how " + named(t, SpeciesId{ salt }) + " dissolves was tested only " + (hot ? text_of("from %g to %g \302\260C", def.tested.least_c, def.tested.most_c) : text_of("up to %g mol/kg of acid", def.tested.most_molal)) + "; here it may be wrong");
		}
	}
}

auto Lab::Impl::water_bits() const -> json {
	json out = json::array();
	for (const double g : water_g) {
		out.push_back(bits(g));
	}
	return out;
}

auto Lab::Impl::notices_json(bool exact) const -> json {
	json list = json::array();
	for (const Notice &n : notices) {
		json o = json::object();
		state::notice_record().write(n, o, state::Ctx{ 1, exact });
		list.push_back(std::move(o));
	}
	if (!exact) {
		return list;
	}
	return { { "list", list }, { "read", notices_read }, { "present", present }, { "running", running }, { "boiling", boiling }, { "full", full }, { "touched", touched },
		{ "tray_g", bits(tray_g) }, { "tally", sim->tally_all() }, { "pressed", pressed }, { "flowing", flowing }, { "water_g", water_bits() }, { "untested", untested } };
}

auto Lab::Impl::notices_from(const json &j, std::string &why) -> bool {
	for (const json &n : j.at("list")) {
		Notice x;
		if (!n.is_object() || !state::notice_record().read(n, x, state::Ctx{}, why)) {
			why = why.empty() ? refuse("save_holds_notice_cannot_read", "the save holds a notice that cannot be read") : why;
			return false;
		}
		notices.push_back(std::move(x));
	}
	notices_read = j.at("read").get<size_t>();
	present = j.at("present").get<std::vector<uint8_t>>();
	running = j.at("running").get<std::vector<uint8_t>>();
	boiling = j.at("boiling").get<std::vector<uint8_t>>();
	full = j.at("full").get<std::vector<uint8_t>>();
	touched = j.at("touched").get<std::vector<uint8_t>>();
	pressed = j.value("pressed", std::vector<uint8_t>{});
	flowing = j.value("flowing", std::vector<uint8_t>{});
	untested = j.value("untested", std::vector<std::string>{}); // (Stage 880; an older save: told anew)
	water_g.clear();
	for (const json &w : j.value("water_g", json::array())) {
		double g = 0.0;
		if (!from_bits(w, g)) {
			why = refuse("save_holds_number_not_one", "the save holds a number that is not one");
			return false;
		}
		water_g.push_back(g);
	}
	if (!from_bits(j.at("tray_g"), tray_g)) {
		why = refuse("save_holds_number_not_one", "the save holds a number that is not one");
		return false;
	}
	restored_tally = j.at("tally").get<std::vector<int64_t>>();
	restored_notices = true;
	return true;
}

// (Stage 117, GAME_SPEC §3, The step's length) the ticks until the next moment a step ends at: a timer's zero, a
// notice part's hold's end, a controller's PWM edge, a logger's moment; INT64_MAX where none
auto Lab::Impl::until_event() const -> int64_t {
	int64_t most = std::numeric_limits<int64_t>::max();
	for (const Part &p : parts) {
		if (p.kind == PartKind::Timer && p.left > 0) {
			most = std::min(most, p.left);
		} else if (p.kind == PartKind::Notice && p.held > 0) {
			most = std::min(most, p.held);
		} else if (p.kind == PartKind::Controller && p.period > 0 && p.tuned && p.watching) {
			// on for its level from its period's start (signals.cpp): its next edge
			const bool begins = p.phase <= 0 || p.phase >= p.period;
			const int64_t phase = begins ? 0 : p.phase;
			const int64_t on = begins ? std::llround(p.level * static_cast<double>(p.period)) : p.on_ticks;
			most = std::min(most, phase < on ? on - phase : p.period - phase);
		}
	}
	for (const NoteLogger &l : loggers) {
		most = std::min(most, std::max<int64_t>(1, l.next - world().ticks()));
	}
	most = std::min(most, centrifuge_until()); // (Stage 468)
	return std::max<int64_t>(1, most);
}

// each signal part's output and ring
auto Lab::Impl::signals_out() const -> std::vector<char> {
	std::vector<char> out(parts.size());
	for (size_t k = 0; k < parts.size(); ++k) {
		out[k] = static_cast<char>((parts[k].out ? 1 : 0) | (parts[k].ringing ? 2 : 0) | (parts[k].pulse ? 4 : 0));
	}
	return out;
}

// the longest a step may be while a hand is at work (a pour by hand): 1/60 s, a person's pace. (Stage 124) And while
// a spirit burner is lit: its zone's gases turn over in some half a second, and a step's burning, released at its
// start, read against its losses at their peak, holds the flame some 9 % cooler at a tenth of a second
// (docs/TDD_124_SPIRIT_BURNER.md)
// (Stage 591) And while a cell holder heats a cuvette: its heater follows the cuvette's temperature as a step began, so
// a step longer than the loop's own time (the cuvette's heat capacity over the heater's gain, some 3 s for 3.5 mL) heats
// past its set point; read every 6 s it swung a third of a kelvin about it, and one step of 30 s (a wall of three
// cells settles in fewer) took it a kelvin over
auto Lab::Impl::hand_longest() const -> int64_t {
	int64_t most = std::numeric_limits<int64_t>::max();
	for (const Item &x : items) {
		if (x.pours_into >= 0 || x.shaken > 0.0 || (x.spirit.on && !x.retired && spirit_lit(x))) {
			return STEP_TICKS;
		}
		if (const KindDef *k = kind_def(x.kind); k != nullptr && k->longest != nullptr) {
			most = std::min(most, k->longest(*this, x));
		}
	}
	return most;
}

// One step the guide chooses, of at most `longest` ticks (what is left of a wait, a frame's span): the shortest of
// the guide's, that, the next event's and a hand's; `h`, its length
auto Lab::Impl::guided_step(int64_t longest, std::string &why, int64_t &h) -> bool {
	// (a slowed clock's step, set below 1/60 s: the longest; at 1/60 s, 1x and faster, none but the span's)
	const int64_t slowed = sim->step_ticks() < STEP_TICKS ? sim->step_ticks() : std::numeric_limits<int64_t>::max();
	const int64_t limit = std::max<int64_t>(1, std::min({ longest, slowed, until_event(), hand_longest() }));
	h = std::min(guide, limit);
	// a step that would leave less than the guide's least before its limit (a span's end, an event) stretches to it: no
	// step of a few ticks, whose flows would read as nothing (a boiling flask not boiling)
	if (limit - h < GUIDE_LEAST) {
		h = limit;
	}
	const int64_t was = sim->step_ticks();
	const std::vector<char> signalled = signals_out();
	sim->set_step_ticks(h);
	const uint64_t missed = sim->closure_misses();
	const bool ok = step_once(why);
	sim->set_step_ticks(was);
	if (ok) {
		follow_guide(h);
		// (Stage 132) a step whose closure missed (its spans closed at no length its budget of halvings reached) was too
		// long for it: the next an eighth as long
		if (sim->closure_misses() > missed) {
			guide = std::min(guide, std::max(GUIDE_LEAST, h / 8));
		}
		if (signals_out() != signalled) {
			guide = std::min(guide, STEP_TICKS); // a signal changed: what reads it does so a step later, at a person's pace
		}
		// (Stage 125) a rated reaction whose rate asked more than its cell held (a precipitate growing from a solute the
		// fast equilibria refill each step): the step was too long for it, by what it took against what it asked
		// (Stage 132) and only where it took something: one that took nothing had nothing of a reactant, which no shorter
		// step gives it (the demo's anhydrous salt, asking from a solution that holds none of it, held 140,000 steps of
		// its boiling down to 1/240 s)
		// (Stage 175) and something the guide counts: GUIDE_QUANTA or more (the precipitate's oxide took a million quanta
		// a step and more; a dried cake's last film, asking a million and taking three as the air's damp refilled it,
		// held alum's and the ammine's crucibles at 1/240 s for a third of their plays)
		// (Stage 450) and by a quarter of the step at most, as the guide is cut by what a step changed: alum's drying
		// cake used up its film's aluminium at 1.07 s, asking four thousand times what it took, and was cut to 1/240 s
		// to grow again over eight steps, though the crystals take what the film is refilled with, about as much a
		// second at every step from 0.13 s up (docs/TDD_450_HELD_BY_A_QUARTER.md)
		for (const Simulation::Short &x : sim->held()) {
			// (Stage 256) nor where what it used up is a liquid's trace of its cell: the room's dew, freezing on
			// ice cubes as it formed, held their bench at 1/240 s for the whole of their warming
			if (x.used_up && !x.trace && x.took >= chem::GUIDE_QUANTA && x.asked > 2 * x.took) {
				const double share = static_cast<double>(x.took) / static_cast<double>(x.asked);
				guide = std::min(guide, std::max({ GUIDE_LEAST, h / 4, static_cast<int64_t>(static_cast<double>(h) * share / GUIDE_AIM) }));
			}
		}
		static const bool trace = std::getenv("CHEM_GUIDE_TRACE") != nullptr; // (debug)
		if (trace) {
			const Simulation::Change &c = sim->changed();
			for (const Simulation::Short &x : sim->held()) {
				std::fprintf(stderr, "held %s in %s %s: %lld of %lld\n", std::string(sim->rated()[static_cast<size_t>(x.reaction)].id()).c_str(), world().cell_name(CellId{ x.cell }).c_str(),
						x.used_up ? "used_up" : "reach", static_cast<long long>(x.took), static_cast<long long>(x.asked));
			}
			std::fprintf(stderr, "t %.4f h %.4f share %.3f cell %d (%s) species %s -> %.4f\n",seconds_of_ticks(world().ticks()), seconds_of_ticks(h), c.share, c.cell,
					c.cell >= 0 ? world().cell_name(CellId{ c.cell }).c_str() : "", c.species >= 0 ? std::string(table().species(SpeciesId{ c.species }).id).c_str() : c.species == -1 ? "T" : c.species == -3 ? "pinned" : "hidden", seconds_of_ticks(guide));
		}
	}
	// (debug, Stage 213) CHEM_DEBUG_CELL=name: that cell's energy in by process over the step (W), its temperature
	if (static const char *probe = std::getenv("CHEM_DEBUG_CELL"); probe != nullptr && ok) {
		const StepFlows &f = sim->flows();
		const std::span<const Edge> edges = world().edges();
		std::array<double, chem::PROCESSES> in{};
		for (size_t e = 0; e < edges.size(); ++e) {
			const bool a = world().cell_name(edges[e].a) == probe, b = world().cell_name(edges[e].b) == probe;
			for (size_t p = 0; p < chem::PROCESSES && (a || b) && (e + 1) * chem::PROCESSES <= f.energy.size(); ++p) {
				const double j = static_cast<double>(f.energy[e * chem::PROCESSES + p]) * 1e-9;
				in[p] += b ? j : -j;
			}
		}
		double kelvin_now = 0.0;
		for (int32_t c = 0; c < static_cast<long>(world().cell_count()); ++c) {
			kelvin_now = world().cell_name(CellId{ c }) == probe ? kelvin(CellId{ c }) : kelvin_now;
		}
		const double s = seconds_of_ticks(h);
		std::fprintf(stderr, "cell t %.4f h %.5f T %.2f in W: reaction %.3f heat %.3f drain %.3f settle %.3f overflow %.3f work %.3f column %.3f exchange %.3f |", seconds_of_ticks(world().ticks()), s,
				kelvin_now, in[0] / s, in[1] / s, in[2] / s, in[3] / s, in[4] / s, in[5] / s, in[6] / s, in[7] / s);
		for (size_t e = 0; e < edges.size(); ++e) { // the heat and exchange by edge: its other cell, its conductance
			const bool a = world().cell_name(edges[e].a) == probe, b = world().cell_name(edges[e].b) == probe;
			if ((a || b) && (e + 1) * chem::PROCESSES <= f.energy.size()) {
				const double heat = static_cast<double>(f.energy[e * chem::PROCESSES + 1]) * 1e-9 * (b ? 1.0 : -1.0) / s;
				const double ex = static_cast<double>(f.energy[e * chem::PROCESSES + 7]) * 1e-9 * (b ? 1.0 : -1.0) / s;
				std::fprintf(stderr, " %s:%zu heat %.3f ex %.3f G %.5f;", world().cell_name(b ? edges[e].a : edges[e].b).c_str(), e, heat, ex, edges[e].conductance);
			}
		}
		std::fprintf(stderr, "\n");
	}
	return ok;
}

// the guide after a step of `h`: what the step changed against what a step may (Simulation::changed) scales it,
// twice at most, a quarter at least; a step cut short (by an event, a wait's end) grows it no more
auto Lab::Impl::follow_guide(int64_t h) -> void {
	const double share = sim->changed().share;
	const double grow = share > 0.0 ? std::clamp(GUIDE_AIM / share, 0.25, 2.0) : 2.0;
	const double next = std::min(static_cast<double>(h) * grow, static_cast<double>(GUIDE_MOST));
	if (h >= guide) {
		guide = static_cast<int64_t>(next);
	} else if (grow < 1.0) {
		guide = std::min(guide, static_cast<int64_t>(next));
	}
	guide = std::clamp(guide, GUIDE_LEAST, GUIDE_MOST);
}

// the clock on by `ticks` in guided steps (Lab::run). (Stage 404) Watched (`until`): the run ends at the step after
// which its watches all hold, having not all held before it, and each step is cut to land where the rate of the step
// before says the last of them will be met (the guide's stretch, guided_step, keeps a step from leaving a sliver
// before it): where a wait ends is a smooth function of the lab, not a step or a second past what it waits for
auto Lab::Impl::run_for(int64_t ticks, const Lab::RunOptions &o, std::string &why, int64_t &done) -> bool {
	done = 0;
	const size_t n = o.until.size();
	std::vector<double> now(n);
	const auto read = [&] {
		for (size_t k = 0; k < n; ++k) {
			const std::optional<double> v = watch_reading(o.until[k].quantity);
			if (!v) {
				return false;
			}
			now[k] = *v;
		}
		return true;
	};
	const auto met = [&](size_t k) { return meets(o.until[k].comparison, now[k], std::nullopt); };
	const auto all_met = [&] {
		for (size_t k = 0; k < n; ++k) {
			if (!met(k)) {
				return false;
			}
		}
		return true;
	};
	if (last_watch.until != o.until) {
		last_watch = LastWatch{}; // (what it remembers is of other watches, or of none)
	}
	bool watching = n > 0 && read();
	bool held = watching && all_met();
	for (int64_t steps = 0; done < ticks && steps < o.most_steps; ++steps) {
		int64_t longest = o.whole ? o.longest : std::min(o.longest, ticks - done);
		if (watching && !held && last_watch.h > 0 && last_watch.before.size() == n) {
			double need = 0.0;
			bool reached = true;
			for (size_t k = 0; k < n && reached; ++k) {
				if (met(k)) {
					continue;
				}
				const double rate = (now[k] - last_watch.before[k]) / static_cast<double>(last_watch.h);
				const double ahead = (o.until[k].comparison.a - now[k]) / rate;
				reached = std::isfinite(ahead) && ahead > 0.0;
				need = std::max(need, ahead);
			}
			if (reached && need < static_cast<double>(longest)) {
				// (just past it, and no shorter than the guide's least: Stage 117's wait_until)
				longest = std::max<int64_t>(GUIDE_LEAST, static_cast<int64_t>(std::ceil(need)) + 1);
			}
		}
		int64_t h = 0;
		if (!guided_step(longest, why, h)) {
			return false;
		}
		done += h;
		if (watching) {
			std::vector<double> before = now;
			if (!read()) {
				watching = false;
				last_watch = LastWatch{};
			} else {
				last_watch.until = o.until;
				last_watch.before = std::move(before);
				last_watch.h = h;
				const bool all = all_met();
				if (all && !held) {
					break;
				}
				held = all;
			}
		}
		if (o.stop_on_ring && rang) {
			break;
		}
	}
	return true;
}

auto Lab::Impl::step_once(std::string &why) -> bool {
	// A checked step needs its trace to start where the last one ended. After
	// unchecked steps, with a pour already applied in this one, it cannot:
	// this step runs unchecked and the next is checked.
	// (Stage 47: after the pours are set, for a pour that lands as a layer moves the liquid there first)
	// (Stage 149) the lab's own passes timed around the core's step, where a host set a clock (Lab::costs)
	const auto now = [&] { return cost_clock != nullptr ? cost_clock() : 0.0; };
	const double began = now();
	step_began = static_cast<int64_t>(world().ticks()); // (Stage 822) where a failure's step began
	set_ideals(); // (Stage 909) the knobs' ideal limits, before anything of the step moves (a pour's landing is the step's)
	set_circuit(); // (Stage 110) the electrodes and leads as they stand (Stage 139: first, before anything moves)
	set_heights(); // (Stage 94: where everything stands now)
	set_mouths(); // (Stage 900: a tied vessel's mouth in the liquid it stands in)
	set_fields(); // (Stage 468: a centrifuge's field on each tube it holds, before anything reads it: settling first)
	set_stirring();
	step_kinds(); // (Stage 56: a spectrophotometer's cell holder; Stage 184: each kind's entry's step)
	follow_columns(); // (Stage 49: before the pours' rates are set, a drain it moves among them)
	set_pours();
	set_outlets();
	set_cracks(); // (Stage 714) a cracked vessel's slit
	set_exchanges();
	set_spirits(); // (Stage 124)
	set_burners(); // (Stage 514)
	set_swells(); // (Stage 768: the room a boiling liquid's vapour takes, worked out at the last step's end)
	set_brims(); // (Stage 264: after the pours and outlets, whose rates come into it)
	set_walls();
	set_facings(); // (Stage 71) what stands in another, ring by layer
	set_holds(); // (Stage 441) what each ring's condensate holds on its glass, and where its drops run
	set_knots(); // (Stage 591) each wall's faces read along its height
	burn_soots(); // (Stage 538; Stage 591: here, its wall's profile made) what soot burns off a hot wall, knot by knot
	set_stems(); // (Stage 100) a thermometer's glass at its temperature, its stem's thread to what is about it
	set_rubbers(); // (Stage 1430) each balloon's rubber: its patch's share of its latex, its edges, a hole's exchange
	set_knobs(); // (Stage 269, §13.19: last, over the edges every pass above left)
	move_rubbers(); // (Stage 1430) each balloon's patch's latex moved to the flame's reach (a transfer: after every edge set)
	move_splits(); // (Stage 591) each wall's split to its liquid's level: moved now, after every pass that sets an edge
	set_puddles(); // (Stage 350) what each puddle sends to the room's air over the step, or takes from it: moved now
	const bool traceable = !(untraced && mid_step);
	mid_step = false;
	const double before = now();
	double after = before, checked = before;
	if (!check || !traceable) {
		sim->advance();
		untraced = true;
		after = checked = now();
	} else {
		untraced = false;
		sim->step(step_trace);
		after = now();
		const StepTrace &trace = step_trace;
		const Violations violations = check_all(table(), trace, sim->equilibria(), &sim->equilibria_by());
		checked = now();
		if (!violations.empty()) {
			return stop(why, violations[0]);
		}
		// (Stage 591, GAME_SPEC §18 WP1) each wall's profile held its cells as the step began
		for (const Item &x : items) {
			if (const std::string wp1 = x.profile.length() > 0.0 && !x.retired ? walls::check_WP1(x.profile, x.profile_wet_k, x.profile_dry_k) : std::string{}; !wp1.empty()) {
				return stop(why, wp1, x.id);
			}
			// (Stage 591, GAME_SPEC §18 WP3, the maximum principle) and lay between what its glass touches and holds, at
			// every knot
			if (const std::string wp3 = x.profile.length() > 0.0 && !x.retired ? walls::check_WP3(x.profile) : std::string{}; !wp3.empty()) {
				return stop(why, wp3, x.id);
			}
		}
	}
	// (Stage 591) where on its wall each face took and gave, each on its side; WP2 by side on a checked step
	if (const std::string wp2 = follow_knots(); !wp2.empty() && check && traceable) {
		return stop(why, wp2);
	}
	fail_rubbers(); // (Stage 1430) where in the step a balloon's patch passed its rubber's fail temperature (its edges as they were)
	tally_signs(); // (Stage 1165, §13.24) what each reaction turned in the step, for the signs
	follow_grown(); // (Stage 554) what came out of a liquid in the step, in the pores of what lies there
	follow_coats(); // (Stage 264) what ran over a brim in the step, on its wall
	carry_clock(); // (Stage 1637) and a hand's shake is that much nearer its end -- AFTER the step it acted in
	follow_jets(); // (Stage 316) what a stream that landed left turning
	follow_landings(); // (Stage 716) and what it was, for the screen's streak
	follow_puddles(); // (Stage 265) what came to the floor: puddles that touch, one
	if (!tubings.empty() && !follow_tubings(why)) { // (Stage 97: ends follow the bench; its ledger empty)
		return false;
	}
	if (!tubings.empty()) {
		notice_spills();
	}
	follow_thermometers();
	fade_flames(); // (Stage 82)
	follow_spirits(); // (Stage 302)
	follow_burners(); // (Stage 514)
	follow_loggers();
	relieve_pressure(); // its ledger empty: a burst takes its edges off (Stage 28)
	// (Stage 714, GAME_SPEC §6 "Glass that cracks") its ledger empty: a crack opens its slit next step; read each time the
	// clock passes a fifteenth of a lab-second (its cost: every fourth step at steps of 1/60 s)
	if (world().ticks() / (STRAIN_EVERY * STEP_TICKS) != (world().ticks() - sim->step_ticks()) / (STRAIN_EVERY * STEP_TICKS)) {
		strain_walls();
	}
	if (check && traceable) { // (Stage 714, GAME_SPEC §18 CR1) cracked only at its strength, none standing past it
		std::vector<shock::Row> strained;
		for (const Item &x : items) {
			if (x.kind == Kind::Vessel && x.rings.size() == 3 && !x.retired && !x.burst) {
				strained.push_back(shock::Row{ x.id, x.strain, x.cracked ? x.cracked_at : -1.0, !knob_on(x, knobs::Knob::SafetyBurst) });
			}
		}
		// (Stage 1430, GAME_SPEC §18 BB1) a balloon that burst in an earlier step holds no gas
		std::vector<balloon::BurstRow> bags;
		for (const Item &x : items) {
			if (x.kind == Kind::Bag && !x.retired) {
				int64_t gas = 0;
				const CellState &c = world().snapshot_cell(x.cell);
				for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
					gas += table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? c.amount[s] : 0;
				}
				bags.push_back(balloon::BurstRow{ x.id, x.burst, gas });
			}
		}
		if (const std::string bb1 = balloon::check_BB1(bags); !bb1.empty()) {
			broken = true;
			why = refuse("invariant_failed", "an invariant failed: {value}", { { "value", bb1 } });
			note(Notice::Danger, "", why + ": the lab stopped");
			return false;
		}
		if (const std::string cr1 = shock::check_CR1(strained); !cr1.empty()) {
			broken = true;
			why = refuse("invariant_failed", "an invariant failed: {value}", { { "value", cr1 } });
			note(Notice::Danger, "", why + ": the lab stopped");
			return false;
		}
	}
	breathe(chem::ticks_seconds(sim->step_ticks())); // (Stage 1220) what the room's air does to the person at the bench
	swell_liquids(); // (Stage 768: from the steam this step's floors boiled off)
	bump_liquids(); // (Stage 802: a liquid with no nucleus held from boiling in its bulk, or let go)
	if (!trials.empty()) {
		run_trials();
	}
	// (Stage 115) each time the clock passes a quarter of a lab-second: at steps of 1/60 s, every fifteenth step
	if (world().ticks() / (READ_EVERY * STEP_TICKS) != (world().ticks() - sim->step_ticks()) / (READ_EVERY * STEP_TICKS)) {
		detect(false);
		watch_controllers();
		next_sign_quarter(); // (Stage 1165)
	}
	if (!signals_step(why)) {
		note(Notice::Danger, "", why + ": the lab stopped");
		return false;
	}
	open_if_solved(); // (Stage 1170)
	burst_balloons();
	cost_check += checked - after;
	cost_lab += (before - began) + (now() - checked);
	return true;
}

auto Lab::Impl::relieve_pressure() -> void {
	for (size_t i = 0; i < items.size(); ++i) {
		Item &v = items[i];
		if (v.kind != Kind::Vessel || v.burst || !sealed(v)) {
			continue;
		}
		const double over = pressure_pa(v) - world().room_pressure();
		if (!(over > gives_way(v))) {
			continue;
		}
		const double kpa = (over + world().room_pressure()) / 1000.0;
		const bool stoppered = v.holds >= 0 && items[static_cast<size_t>(v.holds)].kind == Kind::Stopper;
		if (stoppered && stopper_pops(items[static_cast<size_t>(v.holds)], v) <= glass_burst(v)) {
			const int s = v.holds;
			Item &x = items[static_cast<size_t>(s)];
			world().connect(v.cell, gas_around(v), PHASES_GAS, &v.mouth);
			v.holds = -1;
			x.on = -1;
			to_storage(x);
			x.col = x.row = -1;
			set_beside(s, v);
			events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "popped", x.id });
			note(Notice::Warning, v.id, x.id + " popped out of " + v.id + text_of(" at %.0f kPa", kpa));
			continue;
		}
		shatter(i, kpa);
	}
}

auto Lab::Impl::shatter(size_t i, double kpa) -> void {
	Item &v = items[i];
	const double kelvin_before = kelvin(v.cell);
	if (v.holds >= 0) { // what is on its mouth comes off: a stopper, or a condenser sealed with it
		Item &x = items[static_cast<size_t>(v.holds)];
		if (x.joint.index >= 0) {
			world().disconnect(x.joint);
		}
		x.on = -1;
		x.joint = EdgeId{};
		to_storage(x);
		x.col = x.row = -1;
		set_beside(v.holds, v);
		v.holds = -1;
	}
	leave_balances(static_cast<int>(i), v); // a balance under it is left where it stood (Stage 50)
	for (Item &b : items) { // a burner under it is set beside it
		if (b.kind == Kind::Burner && b.under == static_cast<int>(i)) {
			world().disconnect(b.heats);
			b.under = -1;
			if (b.gas.on) {
				lay_soot(b, nullptr); // (Stage 538)
			}
			b.heats = EdgeId{};
			to_storage(b);
			b.col = b.row = -1;
			set_beside(static_cast<int>(&b - items.data()), v);
		}
	}
	std::vector<CellId> own = layers_of(v); // (a drain may leave from its lowest layer: Stage 49)
	own.push_back(v.cell);
	const auto edges = world().edges();
	for (size_t e = 0; e < edges.size(); ++e) { // its drains, in and out
		if (edges[e].open && edges[e].drain && (std::find(own.begin(), own.end(), edges[e].a) != own.end() || edges[e].b == v.cell)) {
			world().disconnect(EdgeId{ static_cast<int32_t>(e) });
		}
	}
	for (Item &u : items) {
		u.drains_to = u.drains_to == static_cast<int>(i) ? -1 : u.drains_to;
	}
	v.drains_to = -1;
	v.screwed = false;
	if (v.mouth.index < 0) {
		world().connect(v.cell, gas_around(v), PHASES_GAS, &v.mouth);
	}
	// its contents out: the gas into the room's air, the rest into the tray
	const CellState cell = world().snapshot_cell(v.cell);
	std::vector<SpeciesAmount> gas, rest;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] > 0 && !def.wall) {
			(def.phase == Phase::Gas ? gas : rest).push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ cell.amount[s] } });
		}
	}
	const double t = kelvin(v.cell); // opened: read as an expansion against the room
	// (Stage 53) a vessel whose glass is in its rings is left empty: what goes last takes all the energy left, so
	// that an empty cell holds none (T3)
	bool walled = false;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		walled = walled || (cell.amount[s] > 0 && table().species(SpeciesId{ static_cast<int32_t>(s) }).wall);
	}
	// (Stage 265) the rest onto the floor under it, into the puddle there (off the bench: the tray's)
	const int tray_at = find("tray");
	// (Stage 1319) and where its puddle is not to be made yet (another burst in this step before it): by the tray, whose
	// liquid goes on to the floor at the next step
	CellId onto = rest.empty() || v.col < 0 ? CellId{} : puddle_at(item_x_cm(v));
	if (!rest.empty() && onto.index < 0 && tray_at >= 0) {
		onto = items[static_cast<size_t>(tray_at)].cell;
	}
	EdgeId spill;
	const bool spills = onto.index >= 0 && world().connect(v.cell, onto, HANDLED, &spill) == Refusal::None;
	if (!gas.empty()) {
		const Energy e = !walled && !spills ? Energy{ world().snapshot_cell(v.cell).energy } : enthalpy_carried(table(), gas, t);
		world().transfer(v.mouth, v.cell, gas, e);
	}
	if (spills) {
		const Energy e = !walled ? Energy{ world().snapshot_cell(v.cell).energy } : enthalpy_carried(table(), rest, t);
		world().transfer(spill, v.cell, rest, e);
	}
	mid_step = true;
	touched.resize(items.size(), 0);
	touched[i] = 1;
	v.burst = true;
	v.held_by = -1; // (Stage 423) out of its rack
	v.held_at = 0;
	forget_trash(v.id); // burst in the trash (Stage 34), it leaves it: broken, in the cabinet, as any
	to_storage(v);
	v.col = v.row = -1;
	events.push_back(Event{ static_cast<int64_t>(world().step()), world().ticks(), "burst", v.id });
	note(Notice::Danger, v.id, v.id + text_of(" burst at %.0f kPa", kpa) + text_of(" (%.0f C): its contents went into the room and onto the floor", kelvin_before - 273.15));
}

auto Lab::Impl::burst_balloons() -> void {
	// (Stage 1430) a transfer of this step already booked the world (a puddle merged, a stream landed): no edge can be made or closed
	// now, and a balloon torn with no edge would stay full and marked burst (BB1): its pop, and the closing of a torn edge, wait for the
	// next step's boundary (its volume is still over its rubber's limit, its patch still past its fail temperature)
	if (world().mid_step()) {
		return;
	}
	// (Stage 1430) a balloon burst in an earlier step has its torn edge closed now, before any transfer of this step books the
	// world as stepping (a disconnect between steps only)
	for (Item &bag : items) {
		if (bag.kind == Kind::Bag && bag.burst && bag.hole.index >= 0) {
			world().disconnect(bag.hole);
			bag.hole = EdgeId{};
			bag.hole_m = 0.0;
		}
	}
	// every edge it needs is made before any gas moves (a transfer books the step: a second balloon popping in the same step
	// could connect nothing after it), then each torn one's gas is let out through its torn edge
	std::vector<size_t> vents;
	for (size_t i = 0; i < items.size(); ++i) {
		Item &bag = items[i];
		if (bag.kind != Kind::Bag || bag.burst || bag.retired) {
			continue;
		}
		const CellState &cell = world().snapshot_cell(bag.cell);
		const Fill fill = fill_of(table(), cell, kelvin(bag.cell), &world().open_meta());
		const double held = fill.gas + fill.condensed, capacity = bag_capacity_m3(bag);
		if (held > capacity) { // (Stage 1430: its rubber stretched to the law's own limit on its mouth)
			pop_balloon(bag, world().ticks(), " burst: it took more gas than its rubber holds, and the gas went into the room");
			vents.push_back(i);
			continue;
		}
		if (bag.failed_at < 0) {
			continue;
		}
		// (Stage 1430) its patch melted: taut rubber (past the volume it is slack under on its mouth) tears from the hole at
		// once; slack rubber keeps it, a hole the patch's size, its gas let out through it by its density
		const double celsius = balloon::fail_kelvin() - 273.15;
		if (held * 1e6 >= balloon::rest_ml(bag_mouth_cm(bag))) {
			pop_balloon(bag, bag.failed_at, text_of(" burst: its rubber over the flame passed %.0f C, and the hole it melted tore it open", celsius));
			vents.push_back(i);
			continue;
		}
		EdgeId hole;
		if (world().connect(bag.cell, air, PHASES_GAS, &hole) == Refusal::None) {
			bag.hole = hole;
			bag.hole_m = 2.0 * std::sqrt(std::max(bag.patch_m2, 1e-8) / PI);
			events.push_back(Event{ static_cast<int64_t>(world().step()), bag.failed_at, "holed", bag.id });
			note(Notice::Danger, bag.id, bag.id + text_of(" is holed: its slack rubber over the flame passed %.0f C and melted: it holds nothing on a mouth, and its gas goes out through the hole by its density", celsius));
			mid_step = true;
		}
		bag.failed_at = -1;
	}
	for (const size_t i : vents) {
		Item &bag = items[i];
		if (bag.hole.index < 0) {
			continue;
		}
		const CellState &cell = world().snapshot_cell(bag.cell);
		std::vector<SpeciesAmount> gas;
		bool rest = false; // (something that is not gas stays: its water)
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			if (cell.amount[s] > 0 && table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
				gas.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ cell.amount[s] } });
			} else if (cell.amount[s] > 0) {
				rest = true;
			}
		}
		if (!gas.empty()) {
			// all it holds goes with the whole of its gas, its energy too: no rounding's residue left in an empty cell (T3)
			const double t = kelvin(bag.cell);
			world().transfer(bag.hole, bag.cell, gas, rest ? enthalpy_carried(table(), gas, t) : Energy{ cell.energy });
		}
		mid_step = true;
	}
}

// (Stage 1430) the balloon torn: the event and its notice, its mouth's flask open to the room again, the edge its gas leaves
// by made (kept as its `hole` until the next step closes it: the transfer through it books this step); the gas is let out by
// burst_balloons after every balloon's edges are made
auto Lab::Impl::pop_balloon(Item &bag, int64_t at, const std::string &why) -> void {
	bag.burst = true;
	bag.failed_at = -1;
	events.push_back(Event{ static_cast<int64_t>(world().step()), at, "burst", bag.id });
	note(Notice::Danger, bag.id, bag.id + why);
	if (bag.on >= 0) {
		Item &v = items[static_cast<size_t>(bag.on)];
		world().connect(v.cell, gas_around(v), PHASES_GAS, &v.mouth);
		world().disconnect(bag.joint);
		v.holds = -1;
		bag.on = -1;
		bag.joint = EdgeId{};
		bag.place = Place::Bench;
		bag.col = v.col;
		bag.row = v.row;
	}
	if (bag.hole.index >= 0) { // (a hole it had: the torn edge replaces it)
		world().disconnect(bag.hole);
		bag.hole = EdgeId{};
	}
	bag.hole_m = 0.0;
	EdgeId torn;
	if (world().connect(bag.cell, air, PHASES_GAS, &torn) == Refusal::None) {
		bag.hole = torn;
	}
}

auto Lab::Impl::standing_in(int col, int row, int w, int h, int except, int also) const -> int {
	for (size_t i = 0; i < items.size(); ++i) {
		const Item &o = items[i];
		if (static_cast<int>(i) == except || static_cast<int>(i) == also || o.place != Place::Bench || o.col < 0 || o.kind == Kind::Mark) {
			continue; // (Stage 1559: a mark is tape on the bench: it takes no room)
		}
		if (col < o.col + o.w && o.col < col + w && row < o.row + o.h && o.row < row + h) {
			return static_cast<int>(i);
		}
	}
	for (size_t i = 0; i < parts.size(); ++i) {
		const Part &o = parts[i];
		const int index = static_cast<int>(items.size() + i);
		if (index != except && o.in.empty() && col <= o.col && o.col < col + w && row <= o.row && o.row < row + h) {
			return index;
		}
	}
	return -1;
}

auto Lab::Impl::set_beside(int index, const Item &near) -> bool {
	Item &x = items[static_cast<size_t>(index)];
	const int foot = near.col >= 0 ? near.row + near.h : rows;
	const int centre = near.col >= 0 ? near.col : 0;
	for (int dr = 0; dr <= rows; ++dr) {
		for (const int row : { foot - x.h - dr, foot - x.h + dr }) {
			for (int dc = 0; dc <= cols; ++dc) {
				for (const int col : { centre - dc, centre + dc }) {
					if (on_grid(col, row, x.w, x.h) && standing_in(col, row, x.w, x.h, index) < 0) {
						x.place = Place::Bench;
						x.col = col;
						x.row = row;
						return true;
					}
				}
			}
		}
	}
	return false;
}

auto Lab::Impl::at_its_place(const Item &x) const -> bool {
	if (x.held_by < 0 || x.held_by >= static_cast<int>(items.size()) || (x.place != Place::Bench && x.place != Place::Held)) {
		return false;
	}
	const Item &h = items[static_cast<size_t>(x.held_by)];
	const KindDef *k = kind_def(h.kind);
	if (x.place == Place::Held) { // (Stage 468) inside a centrifuge on the bench
		return !h.retired && h.place == Place::Bench && spins(h.kind) && k != nullptr && x.held_at >= 1 && x.held_at <= k->places;
	}
	return !h.retired && h.place == Place::Bench && k != nullptr && x.held_at >= 1 && x.held_at <= k->places && x.col == h.col + x.held_at - 1 && x.row + x.h == h.row + h.h;
}

// (Stage 1637, GAME_SPEC §13 Shaken by hand) a hand's shake lasts the second it was asked for, and the LAB counts it
// down: one press of the key says "shake it for a second", and this spends that second a step at a time. It is the lab's
// and not the screen's so that a save holds it -- a bench saved half a second into a shake loads with half a second of
// it left and ends it itself, where before, the screen's clock being no part of any save, it stayed tilted for good.
// A hand letting go ends it sooner, which the screen says, because only the screen knows the hand.
//
// IT IS SPENT AFTER THE STEP IT ACTED IN, not before: the lab's steps are adaptive, and on a quiet bench one step can be
// a whole second or more. Spent first, a second's shake was over before set_swells had read a single tilt from it, and
// nothing spilled at all -- which is how this order was found.
auto Lab::Impl::carry_clock() -> void {
	const double seconds = chem::ticks_seconds(sim->step_ticks()); // (the step's own length, as breathe reads it)
	for (Item &x : items) {
		if (!(x.carried_for_s > 0.0)) {
			continue;
		}
		x.carried_for_s = std::max(x.carried_for_s - seconds, 0.0);
		if (!(x.carried_for_s > 0.0)) {
			x.carried_m_s2 = 0.0; // its second spent: the vessel stands level again and holds its own full measure
		}
	}
}

auto Lab::Impl::release_held() -> void {
	for (Item &x : items) {
		if (x.held_by >= 0 && !at_its_place(x)) {
			if (x.place == Place::Held) { // (Stage 468) its centrifuge stowed or trashed: what it held to storage
				to_storage(x);
			}
			x.held_by = -1;
			x.held_at = 0;
		}
	}
}

auto Lab::Impl::release_probes() -> void {
	for (Item &v : items) { // (Stage 184) each kind's entry's: a camera's frame (Stage 48), a viewer's probe (Stage 42)
		if (const KindDef *k = kind_def(v.kind); k != nullptr && k->release != nullptr) {
			k->release(*this, v);
		}
	}
}

auto Lab::Impl::leave_balances(int thing, const Item &was) -> void {
	for (size_t i = 0; i < items.size(); ++i) {
		if (stands_under(items[i].kind) && items[i].under == thing) {
			// (Stage 557, the user) on its own squares, where what was set on it stood over them and they are free: it does
			// not move for what is taken off it; else where that stood, or beside it
			const Item own = items[i];
			const bool under_it = own.col >= 0 && was.col >= own.col && was.col + was.w <= own.col + own.w && was.row + was.h == own.row + own.h;
			items[i].under = -1;
			to_storage(items[i]);
			items[i].col = items[i].row = -1;
			if (under_it && on_grid(own.col, own.row, own.w, own.h) && standing_in(own.col, own.row, own.w, own.h, static_cast<int>(i)) < 0) {
				items[i].place = Place::Bench;
				items[i].col = own.col;
				items[i].row = own.row;
			} else {
				set_beside(static_cast<int>(i), was);
			}
		}
	}
}

auto Lab::Impl::air_density() const -> double {
	const CellState &a = world().snapshot_cell(air);
	double mol = 0.0, kg = 0.0;
	for (size_t s = a.amount.first(); s < a.amount.size(); s = a.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (a.amount[s] > 0 && table().species(id).phase == Phase::Gas) {
			const double n = static_cast<double>(a.amount[s]) * MOL_PER_QUANTUM;
			mol += n;
			kg += n * static_cast<double>(table().molar_mass_ug(id)) * 1e-9;
		}
	}
	return mol > 0.0 ? world().room_pressure() * (kg / mol) / (GAS_CONSTANT * kelvin(air)) : 0.0; // (Stage 101: at the room's)
}

auto Lab::Impl::load_of(int thing, double &g, double &cm3) const -> void {
	const Item &x = items[static_cast<size_t>(thing)];
	const bool was = contents_only;
	contents_only = true;
	const ItemView v = item_view(x, false, false);
	contents_only = was;
	for (const SubstanceView &row : v.contents) {
		g += row.g;
		const double density = row.wall ? instruments::wall_density(row.species) : 0.0;
		cm3 += row.wall ? (density > 0.0 ? row.g / density : 0.0) : row.ml;
	}
	if (x.holds >= 0) {
		load_of(x.holds, g, cm3);
	}
}

auto Lab::Impl::gross_g(const Item &scale) const -> double {
	if (scale.under < 0 || items[static_cast<size_t>(scale.under)].pours_into >= 0) {
		return 0.0;
	}
	double g = 0.0, cm3 = 0.0;
	load_of(scale.under, g, cm3);
	return instruments::conventional_g(g, cm3, air_density());
}

} // namespace lab
