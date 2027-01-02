// Safety: what the air does to the person at the bench (GAME_SPEC §13.24, Stage 1220,
// docs/TDD_1220_WHAT_IS_BREATHED.md). The law and the limits are lab/breath.hpp's; here is what the lab breathes.
#include "lab/breath.hpp"
#include "lab/burn.hpp"
#include "lab/shock.hpp"
#include "lab/knobs.hpp"
#include "lab_impl.hpp"

#include <algorithm>
#include <string_view>

namespace lab {

// (Stage 1220) the air of the room, as the person at the bench breathes it: every gas of it with limits of its own, at
// its share of the air, in ppm by volume. The plume at their face is the next stage's (T-SMELL-6): a gas is as strong
// here as the room's own air is.
// (Stage 1220) what the room's air is worth to breathe now, read from the air itself and never kept: a gas with limits
// of its own at its share of the air, in ppm by volume, each taking its part of the bar away (1 whole, 0 nothing of it
// safe). The plume at their face is the next stage's (T-SMELL-6): a gas is as strong here as the room's own air is.
auto Lab::Impl::breathed_air(double &harm, double *lungs_share) const -> double {
	harm = 0.0;
	const auto set = knobs.find(knobs::id_of(knobs::Knob::SafetyAir));
	if (set != knobs.end() && !set->second) { // the knob off: nobody breathes, and both bars read full (W5)
		return 1.0;
	}
	const chem::CellState &breath = world().snapshot_cell(air);
	double whole = 0.0;
	for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
		whole += static_cast<double>(breath.amount[s]);
	}
	// (Stage 1550) a worn mask changes what the PERSON breathes, never what the room holds: the room's bar is every
	// gas's share, masked or not, because the air is as foul as it is whatever is on your face. Only `harm` and the
	// lungs' share are filtered.
	const bool masked = worn.count("gas_mask") != 0;
	double share = 0.0, theirs = 0.0;
	if (whole > 0.0) {
		for (size_t s = breath.amount.first(); s < breath.amount.size(); s = breath.amount.after(s)) {
			if (breath.amount[s] <= 0) {
				continue;
			}
			const std::string_view id = table().species(chem::SpeciesId{ static_cast<int32_t>(s) }).id;
			const breath::Limits *g = breath::of(id);
			if (g == nullptr) { // no limits of its own: it harms nothing (data/breath.json)
				continue;
			}
			const double ppm = 1e6 * static_cast<double>(breath.amount[s]) / whole;
			share += breath::room_share(*g, ppm);
			if (masked && breath::mask_stops(id)) {
				continue; // (the mask takes this one away from them: simplifications.json, gas_mask_stops)
			}
			harm += breath::harm_rate(*g, ppm);
			theirs += breath::room_share(*g, ppm);
		}
	}
	if (lungs_share != nullptr) {
		*lungs_share = theirs;
	}
	return std::clamp(1.0 - share, 0.0, 1.0);
}

// (Stage 1220) the person at the bench breathes a step of it: the room's bar is the air's own, the lungs' is what they
// have taken in, which only time and cleaner air give back.
// (Stage 1551) What the hands are holding takes from their bar: the hottest thing in the hand, by its wall's own
// material and temperature (GAME_SPEC §13.24). A vessel's contents sit within kelvins of its wall (Stage 589), so the
// contents' temperature is what the hand touches. Gloves take it all away, a declared simplification as the mask's is.
auto Lab::Impl::grip_wall(const Item &i, const shock::Material *&m) const -> double {
	{
		// A HAND TOUCHES THE WALL, NOT WHAT IS IN IT (Watch, 2026-12-27). The reading `celsius` every vessel answers
		// is its CONTENTS' ("its column's contents, at the temperature they come to", lab_views.cpp), and for a
		// burner it is its flame's zone: neither is a surface a hand lies on. What the hand lies on is the glass,
		// which Stage 591 already keeps as cells of its own -- its floor, then its rings to the brim, the wet wall
		// beside the liquid and the dry wall over it, each at its own temperature. So the burn reads the hottest
		// ring, which is the worst place a grip can land.
		m = wall_material(i);
		if (m == nullptr || i.rings.empty()) {
			return -273.15; // (a thing with no wall of its own cannot burn a hand: a multimeter, a burner, a mark)
		}
		// WHICH RINGS A GRIP CAN REACH (Watch, 2026-12-27): its rings run floor first, then up to the brim
		// (Stage 53), and over a flame the FLOOR is the hottest by far -- yet nobody lifts a beaker by its floor.
		// So a hand takes the rings above the floor, where it actually closes round the glass. A vessel whose floor
		// is all it has (a watch glass, a shallow dish: nothing to grip but the dish itself) is held by that floor,
		// which is the same rule and not an exception to it.
		const size_t first = i.rings.size() > 1 ? 1 : 0;
		double wall_c = -273.15;
		for (size_t r = first; r < i.rings.size(); ++r) {
			if (i.rings[r].index >= 0) {
				wall_c = std::max(wall_c, kelvin(i.rings[r]) - 273.15);
			}
		}
		return wall_c;
	}
}

auto Lab::Impl::item_burn(const Item &i) const -> double {
	const shock::Material *m = nullptr;
	const double wall_c = grip_wall(i, m);
	if (m == nullptr || !(wall_c > -273.15)) {
		return 0.0;
	}
	// the glass's own effusivity, from the very material the crack model uses (Stage 714), not a second table
	const double glass_e = shock::effusivity(shock::props(*m, table()));
	return burn::damage_rate(burn::contact_celsius(wall_c, glass_e));
}

// (Stage 1888; the inbox, q2307) said before the lift: the burn law would take something from the hands' bar within a carry of
// three seconds, "something" being the hundredth the bar is read to
auto Lab::Impl::carry_burns_bare(const Item &i, const std::set<std::string> &dressed) const -> bool {
	constexpr double CARRY_S = 3.0, READ_TO = 0.01;
	return !(dressed.count("gloves") != 0 && burn::gloves_stop()) && item_burn(i) * CARRY_S >= READ_TO;
}

auto Lab::Impl::held_burn() const -> double {
	if (worn.count("gloves") != 0 && burn::gloves_stop()) {
		return 0.0;
	}
	double worst = 0.0;
	for (const Item &i : items) {
		if (i.in_hand) {
			worst = std::max(worst, item_burn(i));
		}
	}
	return worst;
}

// (Stage 1708, GAME_SPEC §13.24) the worn pieces holding this item asks, the hazards read from the lab and not listed:
// a wall hot enough to burn a bare hand (the burn law, whatever is worn) asks what GHS P280 and the burn law name for
// heat; a liquid of extreme pH (UN GHS 3.2.2.5, by the pH alone) asks what P280 names for a corrosive. Both are data
// (data/burn.json), no puzzle's name is read.
// (Stage 1874, GAME_SPEC §13.24, docs/TDD_1874_THE_CAUTION_BAR.md) the caution bar's one rule: what the hand holds asks
// pieces (hold_asks: no list of items), one of them is not worn, and caution falls, hurt or not. The worst of what is
// held, not their sum. A danger of another kind joins by what it asks.
auto Lab::Impl::hold_takes(const Item &i, const std::set<std::string> &dressed) const -> HoldTakes {
	bool corrosive = false;
	const std::set<std::string> asks = hold_asks(i, &corrosive);
	// (each hazard by the pieces it asks: gloves on, a hot acid without goggles is the acid's alone)
	const auto unguarded = [&](const char *hazard) {
		const std::vector<std::string> by = burn::guards(hazard);
		return std::any_of(by.begin(), by.end(), [&](const std::string &g) { return asks.count(g) != 0 && dressed.count(g) == 0; });
	};
	HoldTakes takes;
	if (!asks.empty()) {
		takes.heat = burn::caution_rate(unguarded("heat") ? item_burn(i) : 0.0, false);
		takes.corrosive = burn::caution_rate(0.0, corrosive && unguarded("corrosive"));
	}
	return takes;
}

auto Lab::Impl::held_caution() const -> double {
	double worst = 0.0;
	for (const Item &i : items) {
		if (i.in_hand) {
			const HoldTakes takes = hold_takes(i, worn);
			worst = std::max({ worst, takes.heat, takes.corrosive });
		}
	}
	return worst;
}

// (Stage 1952, GAME_SPEC §13.24; the user, 2027-01-02: "I want the same with anything which could cause a health bar to deteriorate,
// including the caution bar") what a carry of three seconds would take a hundredth or more from, as the person is dressed: read from
// what the bars themselves take, with no list of things. A secret vessel's liquid is not told: only what its glass is, hot, which a hand feels
auto Lab::Impl::carry_warns(const Item &i, const std::set<std::string> &dressed) const -> CarryWarns {
	constexpr double CARRY_S = 3.0, READ_TO = 0.01;
	const HoldTakes takes = hold_takes(i, dressed);
	const bool kept = limits.withholds("ph") || (secret_now() && (limits.hides(i.id, "contents") || limits.hides(i.id, "ph")));
	return { carry_burns_bare(i, dressed) || takes.heat * CARRY_S >= READ_TO, !kept && takes.corrosive * CARRY_S >= READ_TO };
}

// heat: a wall past CENELEC Guide 29 Table A.1's one-minute burn threshold for its material's group (a warm beaker,
// whose contact is far below it, is none). (Stage 1883) Whatever the bench offers to wear
auto Lab::Impl::burns_to_hold(const Item &i) const -> bool {
	const shock::Material *m = nullptr;
	const double wall_c = grip_wall(i, m);
	// (the group of the wall's material; one with none is held to the lowest threshold, so a hot wall asks the gloves)
	const std::string group = m != nullptr ? burn::wall_group(m->id) : std::string();
	const double limit = group.empty() ? burn::lowest_threshold_celsius(60.0) : burn::threshold_celsius(group, 60.0);
	return m != nullptr && wall_c > -273.15 && wall_c >= limit;
}

auto Lab::Impl::hold_asks(const Item &i, bool *corrosive) const -> std::set<std::string> {
	std::set<std::string> asks;
	if (gear.empty()) { // a bench that offers nothing to wear asks nothing: no reading is made for it
		return asks;
	}
	if (burns_to_hold(i)) {
		for (const std::string &g : burn::guards("heat")) {
			asks.insert(g);
		}
	}
	if (i.kind == Kind::Vessel) {
		const auto ph = watch_reading(Quantity{ i.id, "ph", "g" });
		if (ph && burn::corrosive(*ph)) {
			if (corrosive != nullptr) {
				*corrosive = true;
			}
			for (const std::string &g : burn::guards("corrosive")) {
				asks.insert(g);
			}
		}
	}
	// only what this bench offers to wear: a lesson that puts out no gear asks none, and says nothing (its records stand)
	for (auto it = asks.begin(); it != asks.end();) {
		it = gear.count(*it) != 0 ? std::next(it) : asks.erase(it);
	}
	return asks;
}

// (Stage 1708) a piece as the screen words it ("lab coat", "gas mask"), for the notices
static std::string piece_words(std::string piece) {
	std::replace(piece.begin(), piece.end(), '_', ' ');
	return piece;
}
static std::string piece_list(const std::set<std::string> &pieces) {
	std::string out;
	for (const std::string &g : pieces) {
		out += (out.empty() ? "" : ", ") + piece_words(g);
	}
	return out;
}

// (Stage 1708) a step of an item's hold. A hold that is hazardous (it asks something) is THE record of the item: it opens
// one (replacing the last), and every step of it notes each asked piece as worn or missing; a hold that asks nothing
// (an emptied beaker) leaves the last record as it is; the put-down closes it. What is worn after a step never undoes it.
auto Lab::Impl::track_hold(Item &i, bool lifting, bool led) -> void {
	if (!i.in_hand) {
		if (i.hold_open) { // put down: said once, which pieces were worn through it and which were not (never refused)
			i.hold_open = false;
			if (!i.unguarded.empty()) {
				std::set<std::string> on;
				for (const std::string &g : i.guarded) {
					if (i.unguarded.count(g) == 0) {
						on.insert(g);
					}
				}
				const std::string off = piece_list(i.unguarded);
				person_said = "While you carried \"" + (i.label.empty() ? i.id : i.label) + "\", worn: " + (on.empty() ? std::string("nothing") : piece_list(on)) + "; not worn: " + off + ".";
				++person_said_n;
				note(Notice::Warning, i.id, person_said);
			}
		}
		return;
	}
	// (Stage 1883) a bench that puts out no gloves asks none, and the hand burns all the same: that is said at the lift, as
	// what it does and what to do, and no record is opened. No temperature: that is a thermometer's to tell. Not while a
	// lesson leads (the inbox, q2359): it told the lift, and is not to be contradicted; the hand burns as it does
	if (lifting && !led && gear.count("gloves") == 0 && worn.count("gloves") == 0 && burns_to_hold(i)) { // (Stage 1957: gloves can be worn there too)
		person_said = "\"" + (i.label.empty() ? i.id : i.label) + "\" is hot and burns your bare hands."; // (the fact alone: While it is warm is solved by pouring the cup hot; what to do is the player's)
		++person_said_n;
		note(Notice::Warning, i.id, person_said);
	}
	const std::set<std::string> asks = hold_asks(i);
	if (asks.empty()) {
		return;
	}
	if (!i.hold_open) { // a new hazardous hold: the last one's record goes, and the person is told once
		i.hold_open = true;
		i.hazard_hold = true;
		i.unguarded.clear();
		i.guarded.clear();
		std::set<std::string> absent;
		for (const std::string &g : asks) {
			if (worn.count(g) == 0) {
				absent.insert(g);
			}
		}
		if (!absent.empty() && lifting) {
			person_said = "You lifted \"" + (i.label.empty() ? i.id : i.label) + "\" without: " + piece_list(absent) + ". Holding it asks these worn.";
			++person_said_n;
			note(Notice::Warning, i.id, person_said);
		}
	}
	for (const std::string &g : asks) {
		(worn.count(g) != 0 ? i.guarded : i.unguarded).insert(g);
	}
}

auto Lab::Impl::breathe(double seconds) -> void {
	const auto set = knobs.find(knobs::id_of(knobs::Knob::SafetyAir));
	if (set != knobs.end() && !set->second) { // the knob off: they breathe nothing, and no bar moves (W5)
		lungs = eyes_bar = body_bar = hands_bar = caution_bar = 1.0;
		lungs_said = room_said = eyes_said = body_said = hands_said = 0;
		return;
	}
	double harm = 0.0, share = 0.0;
	const double room_now = breathed_air(harm, &share);
	lungs = std::clamp(lungs - breath::lungs_rate(harm, share) * seconds, 0.0, 1.0);
	// (Stage 1550) the other two take the SAME law, with no harm of their own yet: the goggles and the coat wait on the
	// spill stage. So they stand at 1, and where it harms one they fill again by this one rule and not a second that
	// merely resembles it.
	eyes_bar = std::clamp(eyes_bar - breath::lungs_rate(0.0, 0.0) * seconds, 0.0, 1.0);
	body_bar = std::clamp(body_bar - breath::lungs_rate(0.0, 0.0) * seconds, 0.0, 1.0);
	// (Stage 1551) and the hands take it with the burn of what they hold as their harm: the same law, the same filling.
	hands_bar = std::clamp(hands_bar - breath::lungs_rate(held_burn(), 0.0) * seconds, 0.0, 1.0);
	// (Stage 1874) and caution, by what is held without the gear it asks. Nothing more is said: the lift names the pieces
	caution_bar = std::clamp(caution_bar - breath::lungs_rate(held_caution(), 0.0) * seconds, 0.0, 1.0);
	// said once as each bar passes a share of itself, and again where it has filled back over it (Stage 1220)
	const auto spoke = [&](double now, int &said, const char *whose, const char *falling) {
		const breath::Law &law = breath::law();
		int level = now <= 0.0 ? 3 : now < law.danger_share ? 2 : now < law.warn_share ? 1 : 0;
		if (level < said) { // risen: held where it was until it is clear of the line it fell past, by the law's band
			const double line = said >= 3 ? 0.0 : said == 2 ? law.danger_share : law.warn_share;
			if (now < line + law.said_band) {
				return;
			}
		}
		if (level == said) {
			return;
		}
		if (level > said) {
			note(level >= 2 ? Notice::Danger : Notice::Warning, "",
				level >= 3 ? std::string(whose) + " is gone" + falling : std::string(whose) + text_of(" is down to %.0f %% of itself", 100.0 * now) + falling);
		} else if (level == 0) { // below what it was said at, and whole again: it can only have filled back
			note(Notice::Event, "", std::string(whose) + " is well again");
		}
		said = level;
	};
	spoke(lungs, lungs_said, "Your lungs' health", ". Breathe cleaner air and it comes back");
	spoke(room_now, room_said, "The room's air", ". Keep what you boil out of it");
	// (Stage 1550) these three name what STOPS the harm, as the lungs' does, and not a piece of gear: a bar fills
	// because its cause ended, and no piece of gear heals one. They cannot fire yet -- nothing harms these three until
	// the burn table (Stage 1551) and the spill stage -- and each of those stages words its own cause in ("...:
	// gloves keep the heat out") once it has one to name.
	spoke(eyes_bar, eyes_said, "Your eyes", ". Stop what is hurting them and they come back");
	spoke(body_bar, body_said, "Your skin", ". Stop what is hurting it and it comes back");
	spoke(hands_bar, hands_said, "Your hands", ". Stop what is hurting them and they come back");
}

} // namespace lab
