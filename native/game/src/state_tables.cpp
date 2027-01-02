// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's records: every field of
// its state, once. A field added to a struct of the lab's state is declared here (or named derived, with what makes
// it again as a lab loads), so a save writes and reads it with no other edit.
#include "state_tables.hpp"
#include "chem/sediment.hpp"
#include "lab/declared.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace lab::state {

namespace {

// a member of the record's struct, by itself and its name
#define ITEM(m) &Item::m, #m
// a member within one of its members (a spirit burner's, a camera's settings)
#define IN(path) [](auto &x) -> auto & { return x.path; }, #path

std::span<const char *const> kind_names() {
	return { KIND_NAME, std::size(KIND_NAME) };
}
std::span<const char *const> place_names() {
	return { PLACE_NAME, std::size(PLACE_NAME) };
}

bool is(const Item &x, Kind k) {
	return x.kind == k;
}

// an item's metals in its flame (Stage 82): each as its element's symbol and its mol, in order
Field<Item> flame_load() {
	Field<Item> f = custom<Item>(
		"flame_load", { "flame_load" }, schema::ARRAY, [](const Item &x) { return !x.flame_load.empty(); },
		[](const Item &x, const Ctx &) {
			json load = json::array();
			for (const auto &[el, mol] : x.flame_load) {
				load.push_back({ el, bits(mol) });
			}
			return load;
		},
		[](const json &j, Item &x, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &e : j) {
				double mol = 0.0;
				if (!e.is_array() || e.size() != 2 || !e.at(0).is_string() || !from_bits(e.at(1), mol)) {
					return false;
				}
				x.flame_load.emplace_back(e.at(0).get<std::string>(), mol);
			}
			return true;
		});
	f.refused_as("the save holds a flame's load that is not one").since(82);
	return f;
}

// (Stage 1575) what a dipped loop held in a burner's flame holds of its drop: the same
Field<Item> flame_bead() {
	Field<Item> f = custom<Item>(
		"flame_bead", { "flame_bead" }, schema::ARRAY, [](const Item &x) { return !x.flame_bead.metals.empty(); },
		[](const Item &x, const Ctx &) {
			json load = json::array();
			for (const auto &[el, mol] : x.flame_bead.metals) {
				load.push_back({ el, bits(mol) });
			}
			return load;
		},
		[](const json &j, Item &x, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &e : j) {
				double mol = 0.0;
				if (!e.is_array() || e.size() != 2 || !e.at(0).is_string() || !from_bits(e.at(1), mol)) {
					return false;
				}
				x.flame_bead.metals.emplace_back(e.at(0).get<std::string>(), mol);
			}
			return true;
		});
	f.refused_as("the save holds a loop's load that is not one").since(1575);
	return f;
}

// (Stage 269, GAME_SPEC §13.19) knobs set (a bench's, an item's): each by its id, on or off; written where any is set
template <typename T>
Field<T> knobs_field() {
	Field<T> f = custom<T>(
		"knobs", { "knobs" }, schema::OBJECT, [](const T &x) { return !x.knobs.empty(); }, [](const T &x, const Ctx &) { return knobs::to_json(x.knobs); },
		[](const json &j, T &x, const Ctx &) {
			std::string why;
			return knobs::read(j, x.knobs, why);
		});
	f.refused_as("the save holds knobs that are not data/knobs.json's");
	return f;
}

// (Stage 1708) an item's last hazardous hold: whether it goes on, and the pieces it asked, worn at every step or missed at one.
// Written only once it had one, so a save from before loads with none.
Field<Item> hold_record() {
	return custom<Item>(
		"hold", { "hold" }, schema::OBJECT, [](const Item &x) { return x.hazard_hold; },
		[](const Item &x, const Ctx &) {
			json out = json::object();
			out["open"] = x.hold_open;
			out["unguarded"] = json::array();
			out["guarded"] = json::array();
			for (const std::string &g : x.unguarded) {
				out["unguarded"].push_back(g);
			}
			for (const std::string &g : x.guarded) {
				out["guarded"].push_back(g);
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			if (!j.is_object() || !j.contains("open") || !j.at("open").is_boolean() || !j.contains("unguarded") || !j.at("unguarded").is_array() || !j.contains("guarded") || !j.at("guarded").is_array()) {
				return false;
			}
			x.hazard_hold = true;
			x.hold_open = j.at("open").get<bool>();
			for (const char *k : { "unguarded", "guarded" }) {
				for (const json &g : j.at(k)) {
					if (!g.is_string()) {
						return false;
					}
					(std::string(k) == "unguarded" ? x.unguarded : x.guarded).insert(g.get<std::string>());
				}
			}
			return true;
		})
		.since(1708)
		.not_digested();
}

// a vessel's wall as rings (Stage 53): its cells, floor first
Field<Item> rings() {
	return custom<Item>(
		"rings", { "rings" }, schema::ARRAY, [](const Item &x) { return !x.rings.empty(); },
		[](const Item &x, const Ctx &) {
			json out = json::array();
			for (const CellId r : x.rings) {
				out.push_back(r.index);
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &r : j) {
				if (!r.is_number_integer()) {
					return false;
				}
				x.rings.push_back(CellId{ r.get<int32_t>() });
			}
			return true;
		})
		.since(53);
}

// (Stage 271, H2 off) the edges a massless wall made, by their indices: written where it made any
Field<Item> bypass() {
	return custom<Item>(
		"bypass", { "bypass" }, schema::ARRAY, [](const Item &x) { return !x.bypass.empty(); },
		[](const Item &x, const Ctx &) {
			json out = json::array();
			for (const EdgeId e : x.bypass) {
				out.push_back(e.index);
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &e : j) {
				if (!e.is_number_integer()) {
					return false;
				}
				x.bypass.push_back(EdgeId{ e.get<int32_t>() });
			}
			return true;
		})
		.since(271);
}

// a thermal camera's reflected temperature (Stage 48): its bits, or null where the camera takes the room's
Field<Item> reflected() {
	return custom<Item>(
		"reflected", { "thermal.reflected_c" }, schema::STRING | schema::NUL, nullptr,
		[](const Item &x, const Ctx &) { return x.thermal.reflected_c ? json(bits(*x.thermal.reflected_c)) : json(nullptr); },
		[](const json &j, Item &x, const Ctx &) {
			if (j.is_null()) {
				x.thermal.reflected_c.reset();
				return true;
			}
			double v = 0.0;
			if (!from_bits(j, v)) {
				return false;
			}
			x.thermal.reflected_c = v;
			return true;
		});
}

// a record the digest never reads (the bench's moments, a supply's template): its fields, not digested
template <class S>
Record<S> unread(const char *name, std::vector<Field<S>> f) {
	for (Field<S> &x : f) {
		x.not_digested();
	}
	return Record<S>(name, std::move(f));
}

// (Stage 174, GAME_SPEC §11 Drops, The air between) what has left a tip or a lip and not landed: its volume (of the
// liquid itself, and with what it carries; m^3), from when to when it left and how long each bit of it falls, on the
// clock, whether it leaves still, whether it is a drop or a powder's, and how it left
Record<Item::Aloft> make_aloft_record() {
	using T = Item::Aloft;
	std::vector<Field<T>> f;
	f.push_back(num<T>("m3", &T::m3, "m3").always().req());
	f.push_back(num<T>("all_m3", &T::all_m3, "all_m3").always().req());
	f.push_back(time<T>("began", &T::began, "began").always().req());
	f.push_back(time<T>("ended", &T::ended, "ended").always().req());
	f.push_back(time<T>("falls", &T::falls, "falls").always().req());
	f.push_back(truth<T>("open", &T::open, "open").always().req());
	f.push_back(truth<T>("drop", &T::drop, "drop").always().req());
	f.push_back(truth<T>("solid", &T::solid, "solid").always().req());
	f.push_back(num<T>("head_cm", &T::head_cm, "head_cm").always().req());
	f.push_back(num<T>("turn", &T::turn, "turn").always().req());
	f.push_back(num<T>("cm_s", &T::cm_s, "cm_s").always().req());
	f.push_back(list<T>("made", &T::made, "made", aloft_part_record).not_digested()); // (Stage 208)
	return Record<T>("liquid in the air", std::move(f));
}

// (Stage 208) a species in what is in the air, mol: for the screen alone (its colour), not digested
Record<Item::Aloft::Part> make_aloft_part_record() {
	using T = Item::Aloft::Part;
	return unread<T>("what liquid in the air is made of", { text<T>("species", &T::species, "species").always().req(), num<T>("mol", &T::mol, "mol").always().req() });
}

// (Stage 1245) a vessel's declared label
Record<VesselLabel> make_vessel_label_record() {
	using T = VesselLabel;
	return Record<T>("a vessel's label", { text<T>("type", &T::type, "type").always().req(), text<T>("text", &T::text, "text").always().req(),
										   truth<T>("right", &T::right, "right").when([](const T &l) { return l.right; }) });
}

// (Stage 1292) a species a mystery's vessel held as its bench was opened
Record<StartedSubstance> make_started_substance_record() {
	using T = StartedSubstance;
	return Record<T>("what a vessel held as its bench was opened",
			{ text<T>("species", &T::species, "species").always().req(), num<T>("mol", &T::mol, "mol").always().req() });
}

// (Stage 473, GAME_SPEC §11 A sediment as strata) a deposit of what lies: its solids' volume, where it arrived (a point
// across the floor, or rain), how steep it stands
Record<Item::Stratum> make_stratum_record() {
	using T = Item::Stratum;
	std::vector<Field<T>> f;
	f.push_back(num<T>("m3", &T::m3, "m3").always().req());
	f.push_back(num<T>("u", &T::u, "u").always().req());
	f.push_back(num<T>("slope", &T::slope, "slope").always().req());
	f.push_back(truth<T>("rain", &T::rain, "rain").always().req());
	f.push_back(list<T>("solids", &T::solids, "solids", stratum_solid_record)); // (Stage 476; none: what lies, at its share)
	f.push_back(num<T>("share", &T::share, "share").when([](const T &s) { return s.share > 0.0; }).since(500)); // (its packing; none: the bed's)
	return Record<T>("a deposit of what lies", std::move(f));
}

// (Stage 476) a solid in a deposit of what lies: its species, m^3
Record<Item::Stratum::Solid> make_stratum_solid_record() {
	using T = Item::Stratum::Solid;
	return Record<T>("a solid in a deposit", { text<T>("species", &T::species, "species").always().req(), num<T>("m3", &T::m3, "m3").always().req(),
									   num<T>("grains", &T::grains, "grains").when([](const T &s) { return s.grains > 0.0; }).since(500) }); // (none: its solid's mean)
}

// (Stage 513, GAME_SPEC §6 Sizes settling) what a cloud holds of a size: its species, its grains' width, m^3, and whether
// those are in its flocs
const Record<Item::Falling::Size> &falling_size_record() {
	using T = Item::Falling::Size;
	static const Record<T> record("a size of grain held up", { text<T>("species", &T::species, "species").always().req(), num<T>("size_m", &T::size_m, "size_m").always().req(),
																 num<T>("m3", &T::m3, "m3").always().req(), truth<T>("clumped", &T::clumped, "clumped").when([](const T &s) { return s.clumped; }) });
	return record;
}

// (Stage 265, GAME_SPEC §11 The floor and its puddles) a puddle: its cell, its heat's edge to the room, its gas's to
// the room's air (Stage 350: made at its first evaporation), its centre along the bench (cm) and whether it holds anything
Record<Lab::Impl::Puddle> make_puddle_record() {
	using T = Lab::Impl::Puddle;
	std::vector<Field<T>> f;
	f.push_back(ref<T>("cell", &T::cell, "cell").always().req());
	f.push_back(ref<T>("heat", &T::heat, "heat").always().req());
	f.push_back(ref<T>("vapour", &T::vapour, "vapour").when([](const T &p) { return p.vapour.index >= 0; }).since(350));
	f.push_back(num<T>("x_cm", &T::x_cm, "x_cm").always().req());
	f.push_back(truth<T>("used", &T::used, "used").always().req());
	return Record<T>("a puddle on the floor", std::move(f));
}

// (Stage 265) two puddles that became one: when, the puddle they are now, where each was, what it held (mL) and what it
// was made of. For the screen alone (the cells hold the matter): saved, not digested
Record<Lab::Impl::PuddleMerge> make_merge_record() {
	using T = Lab::Impl::PuddleMerge;
	std::vector<Field<T>> f;
	f.push_back(time<T>("at", &T::at, "at").always().req());
	f.push_back(whole<T>("into", &T::into, "into").always().req());
	f.push_back(num<T>("kept_cm", &T::kept_cm, "kept_cm").always().req());
	f.push_back(num<T>("kept_ml", &T::kept_ml, "kept_ml").always().req());
	f.push_back(num<T>("gone_cm", &T::gone_cm, "gone_cm").always().req());
	f.push_back(num<T>("gone_ml", &T::gone_ml, "gone_ml").always().req());
	f.push_back(list<T>("kept_made", &T::kept_made, "kept_made", aloft_part_record).always().req());
	f.push_back(list<T>("gone_made", &T::gone_made, "gone_made", aloft_part_record).always().req());
	return unread<T>("two puddles becoming one", std::move(f));
}

Record<Item> make_item_record() {
	std::vector<Field<Item>> f;
	// what every item is, and where it stands: always written
	f.push_back(text<Item>("id", ITEM(id)).always().req().not_digested());
	f.push_back(named<Item>("kind", ITEM(kind), kind_names()).always().req().refused_as("the save names a kind of item or a place that there is not"));
	f.push_back(named<Item>("place", ITEM(place), place_names()).always().req().not_digested().refused_as("the save names a kind of item or a place that there is not"));
	f.push_back(ref<Item>("cell", ITEM(cell)).always().req());
	f.push_back(ref<Item>("mouth", ITEM(mouth)).always().req());
	f.push_back(ref<Item>("heats", ITEM(heats)).always().req());
	f.push_back(ref<Item>("joint", ITEM(joint)).always().req());
	f.push_back(num<Item>("full", ITEM(full)).always().req());
	f.push_back(num<Item>("valve", ITEM(valve)).always().req());
	f.push_back(num<Item>("capacity", ITEM(capacity)).always().req());
	f.push_back(whole<Item>("under", ITEM(under)).always().req());
	f.push_back(whole<Item>("on", ITEM(on)).always().req());
	f.push_back(whole<Item>("holds", ITEM(holds)).always().req());
	f.push_back(whole<Item>("drains_to", ITEM(drains_to)).always().req());
	f.push_back(truth<Item>("stirred", ITEM(stirred)).always().req());
	f.push_back(truth<Item>("submitted", ITEM(submitted)).always().req().not_digested());
	f.push_back(truth<Item>("burst", ITEM(burst)).always().req());
	f.push_back(truth<Item>("clamped", ITEM(clamped)).when([](const Item &x) { return x.clamped; }).since(1199));
	// (Stage 1559) what is in the hand: saved, so a lab opened again goes on as it would have (its goals' timing reads it),
	// and not digested, as a hand that only holds changes nothing; the screen sets down at its first frame what it does not carry
	f.push_back(truth<Item>("in_hand", ITEM(in_hand)).when([](const Item &x) { return x.in_hand; }).since(1559).not_digested());
	f.push_back(whole<Item>("col", ITEM(col)).always().req().not_digested());
	f.push_back(whole<Item>("row", ITEM(row)).always().req().not_digested());
	// (written always since they came; read where they are, an older save without them taking their defaults)
	f.push_back(whole<Item>("w", ITEM(w)).always().not_digested());
	f.push_back(whole<Item>("h", ITEM(h)).always().not_digested());
	f.push_back(whole<Item>("slot", ITEM(slot)).always().not_digested());
	f.push_back(num<Item>("wall_mm", ITEM(wall_mm)).always().since(20));
	f.push_back(num<Item>("floor_mm", ITEM(floor_mm)).always().since(20));
	f.push_back(text<Item>("glassware", ITEM(glassware)).always().since(24));
	f.push_back(text<Item>("pinhole", ITEM(pinhole)).when([](const Item &x) { return !x.pinhole.empty(); }).since(780)); // (a syringe's pinhole plate)
	f.push_back(num<Item>("weight_g", ITEM(weight_g)).when([](const Item &x) { return x.weight_g > 0.0; }).since(780)); // (a weight on its plunger)
	f.push_back(num<Item>("nominal_ml", ITEM(nominal_ml)).always().since(24));

	// a stopper (Stage 28): its hold; (Stage 108) a hole through it; (Stage 111) a lid
	const auto stopper = [](const Item &x) { return is(x, Kind::Stopper); };
	f.push_back(num<Item>("hold_n", ITEM(hold_n)).when(stopper).since(28));
	f.push_back(num<Item>("bore_mm", ITEM(bore_mm)).when([](const Item &x) { return is(x, Kind::Stopper) && x.bore_mm > 0.0; }).since(108));
	f.push_back(num<Item>("bore_length_mm", ITEM(bore_length_mm)).when([](const Item &x) { return is(x, Kind::Stopper) && x.bore_mm > 0.0; }).since(108));
	f.push_back(num<Item>("lid_mm", ITEM(lid_mm)).when([](const Item &x) { return is(x, Kind::Stopper) && x.lid_mm > 0.0; }).since(111));
	f.push_back(truth<Item>("screwed", ITEM(screwed)));

	// a burner's lamp, an oven (Stage 85), a spirit burner (Stage 124), what is in a flame (Stage 82)
	f.push_back(text<Item>("lamp", ITEM(lamp))
			.since(85)
			.refused_as("the save holds a lamp of no gas the tables have")
			.checked([](const Item &x, std::string &why) {
				if (!x.lamp.empty() && !lamps::has(x.lamp)) {
					why = "the save holds a lamp of no gas the tables have";
					return false;
				}
				return true;
			}));
	f.push_back(truth<Item>("oven", ITEM(oven)).since(85));
	// (Stage 177: saved since; an oven's own square while something stands in it, Stage 85)
	f.push_back(tuple<Item>("home", { whole<Item>("col", ITEM(home_col)), whole<Item>("row", ITEM(home_row)) })
			.when([](const Item &x) { return x.home_col >= 0 || x.home_row >= 0; })
			.since(177)
			.not_digested());
	{
		Field<Item> spirit = object<Item>("spirit",
			{ ref<Item>("fuel", IN(spirit.fuel)), ref<Item>("wick", IN(spirit.wick)), ref<Item>("air", IN(spirit.air)), ref<Item>("plume", IN(spirit.plume)),
				ref<Item>("radiates", IN(spirit.radiates)), ref<Item>("match", IN(spirit.match)), ref<Item>("feed", IN(spirit.feed)), num<Item>("glass_g", IN(spirit.glass_g)),
				num<Item>("radiant_fraction", IN(spirit.radiant_fraction)), whole<Item>("struck", IN(spirit.struck)), truth<Item>("capped", IN(spirit.capped)) });
		spirit.when([](const Item &x) { return x.spirit.on; }).since(124);
		spirit.members.push_back("spirit.on"); // a spirit burner is one where its record is
		spirit.get = [get = spirit.get](const json &j, Item &x, const Ctx &ctx) {
			x.spirit.on = true;
			return get(j, x, ctx);
		};
		f.push_back(std::move(spirit));
	}
	{
		// (Stage 514) a Bunsen that burns its gas is one where its record is
		Field<Item> gas = object<Item>("gas",
			{ ref<Item>("main", IN(gas.main)), ref<Item>("ideal", IN(gas.ideal)), ref<Item>("feed", IN(gas.feed)), ref<Item>("air", IN(gas.air)), ref<Item>("plume", IN(gas.plume)),
				ref<Item>("radiates", IN(gas.radiates)), num<Item>("ml_min", IN(gas.ml_min)) });
		gas.when([](const Item &x) { return x.gas.on; }).since(514);
		gas.members.push_back("gas.on");
		gas.get = [get = gas.get](const json &j, Item &x, const Ctx &ctx) {
			x.gas.on = true;
			return get(j, x, ctx);
		};
		f.push_back(std::move(gas));
	}
	f.push_back(text<Item>("gas_make", IN(gas.make)).when([](const Item &x) { return !x.gas.make.empty(); }).since(565)); // (Stage 595: or a Meker's) (Stage 565) a cartridge's
	f.push_back(text<Item>("spirit_fuel", IN(spirit.fuel_name)).when([](const Item &x) { return !x.spirit.fuel_name.empty(); }).since(587)); // (Stage 587)
	f.push_back(num<Item>("wick_mm", IN(spirit.wick_mm)).when([](const Item &x) { return x.spirit.wick_mm >= 0.0; }).since(587));
	f.push_back(whole<Item>("gas_stands", IN(gas.stands)).when([](const Item &x) { return x.gas.stands != 0; }).since(531)); // (Stage 531) a flame struck back or out
	// (Stage 608) a flame-failure device: fitted; its button held; its magnet holding its valve; its tip's temperature, K
	f.push_back(truth<Item>("safety", IN(safety.fitted)).when([](const Item &x) { return x.safety.fitted; }).since(608));
	f.push_back(truth<Item>("safety_held", IN(safety.held)).when([](const Item &x) { return x.safety.held; }).since(608));
	f.push_back(truth<Item>("safety_holds", IN(safety.holds)).when([](const Item &x) { return x.safety.holds; }).since(608));
	f.push_back(num<Item>("safety_tip_k", IN(safety.tip_k)).when([](const Item &x) { return x.safety.fitted; }).since(608));
	f.push_back(tuple<Item>("gas_heat", { num<Item>("released", IN(gas.released_j)), num<Item>("vessel", IN(gas.vessel_j)), num<Item>("plume", IN(gas.plume_j)),
										num<Item>("light", IN(gas.light_j)) })
			.when([](const Item &x) { return x.gas.released_j != 0.0 || x.gas.vessel_j != 0.0 || x.gas.plume_j != 0.0 || x.gas.light_j != 0.0; })
			.since(514)
			.not_digested());
	// (Stage 302) a spirit burner's account of its heat, J: written where any is
	f.push_back(tuple<Item>("spirit_heat", { num<Item>("released", IN(spirit.released_j)), num<Item>("vessel", IN(spirit.vessel_j)), num<Item>("plume", IN(spirit.plume_j)),
										   num<Item>("light", IN(spirit.light_j)) })
			.when([](const Item &x) { return x.spirit.released_j != 0.0 || x.spirit.vessel_j != 0.0 || x.spirit.plume_j != 0.0 || x.spirit.light_j != 0.0; })
			.since(302)
			.not_digested());
	f.push_back(flame_load());
	f.push_back(derived<Item>({ "was_in", "was_under", "was_col", "was_row" }, "(Stage 1803) the HAND's way back while it holds this vessel: what it stood in, the burner it was over, and the square it was taken from. The hand outlives a save (Stage 1559); its way back is read again at a load, from the burner's record of the vessel or from the square it is held over, its bath's. None of it is state to write or to digest, and an older game reads these saves unchanged."));
	f.push_back(derived<Item>({ "hazard_hold", "hold_open", "unguarded", "guarded" }, "(Stage 1708) written and read by the one \"hold\" field above: its last hazardous hold, what was worn through it"));
	f.push_back(hold_record()); // (Stage 1708) its last hazardous hold, what was worn through it
	f.push_back(flame_bead()); // (Stage 1575) a dipped loop in its flame: what it holds, its temperature, its drop's water
	f.push_back(tuple<Item>("flame_loop", { num<Item>("kelvin", IN(flame_bead.kelvin)), num<Item>("water_mol", IN(flame_bead.water_mol)) })
			.when([](const Item &x) { return !x.flame_bead.metals.empty(); })
			.since(1575));
	f.push_back(num<Item>("collar", ITEM(collar)).when([](const Item &x) { return x.collar >= 0.0; })); // (Stage 523) a Bunsen's air set apart from its gas

	// out of the world (Stage 61); poured (Stage 47); standing in a vessel (Stage 71); its wall (Stage 53)
	f.push_back(truth<Item>("retired", ITEM(retired)).since(61));
	f.push_back(whole<Item>("landed", ITEM(landed)).since(47));
	f.push_back(whole<Item>("stands_in", ITEM(stands_in)).since(71));
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") its mouth tied over with a membrane (data/walls.json's), and
	// how far over the other's floor it stands: a lab with neither saves as before
	f.push_back(text<Item>("membrane", ITEM(membrane)).when([](const Item &x) { return !x.membrane.empty(); }).since(900));
	f.push_back(whole<Item>("lining", ITEM(lining)).when([](const Item &x) { return x.lining >= 0; }).since(1858)); // (GAME_SPEC §13 The filter paper)
	f.push_back(whole<Item>("more_papers", ITEM(more_papers)).when([](const Item &x) { return x.more_papers > 0; }).since(1858));
	f.push_back(ref<Item>("seeps", ITEM(seeps)).when([](const Item &x) { return x.seeps.index >= 0; }).since(1858));
	f.push_back(truth<Item>("unlined_told", ITEM(unlined_told)).when([](const Item &x) { return x.unlined_told; }).since(1858).not_digested());
	f.push_back(num<Item>("lift_cm", ITEM(lift_cm)).when([](const Item &x) { return x.lift_cm != 0.0; }).since(900));
	f.push_back(truth<Item>("bath_held", ITEM(bath_held)).when([](const Item &x) { return x.bath_held; }).since(1752));
	// (Stage 423, GAME_SPEC §13 rack) what holds it and at which place: a lab with nothing held saves as before
	f.push_back(tuple<Item>("held", { whole<Item>("by", ITEM(held_by)), whole<Item>("at", ITEM(held_at)) }).when([](const Item &x) { return x.held_by >= 0; }).since(423));
	f.push_back(rings());
	f.push_back(bypass());
	f.push_back(truth<Item>("nucleating", ITEM(floor_nucleating)).when([](const Item &x) { return !x.rings.empty() && x.floor_nucleating; }).since(53));
	// (Stage 768, GAME_SPEC §11 Boiling over) the room its boiling liquid's vapour takes, worked out at the last step's end
	// (the next step's overflow reads it), and what it was warned of: a reading of its boiling, not digested
	f.push_back(num<Item>("swell", ITEM(swell)).when([](const Item &x) { return x.swell > 0.0; }).since(768).not_digested());
	// (Stage 802) its water's air and its solids' state, its liquid held from boiling, its warnings
	f.push_back(num<Item>("degassed_mol", ITEM(degassed_mol)).when([](const Item &x) { return x.degassed_mol > 0.0; }).since(802).not_digested());
	f.push_back(num<Item>("water_was", ITEM(water_was)).when([](const Item &x) { return x.water_was > 0.0; }).since(802).not_digested());
	f.push_back(num<Item>("swell_ratio", ITEM(swell_ratio)).when([](const Item &x) { return x.swell_ratio > 0.0; }).since(802).not_digested());
	f.push_back(num<Item>("swell_s", ITEM(swell_s)).when([](const Item &x) { return x.swell_s > 0.0; }).since(802).not_digested());
	f.push_back(num<Item>("boil_c", ITEM(boil_c)).when([](const Item &x) { return x.boil_c > 0.0; }).since(802).not_digested());
	f.push_back(num<Item>("solid_was", ITEM(solid_was)).when([](const Item &x) { return x.solid_was > 0.0; }).since(802).not_digested());
	f.push_back(truth<Item>("solids_fresh", ITEM(solids_fresh)).when([](const Item &x) { return x.solids_fresh; }).since(802).not_digested());
	f.push_back(truth<Item>("boiled_since", ITEM(boiled_since)).when([](const Item &x) { return x.boiled_since; }).since(802).not_digested());
	f.push_back(truth<Item>("bump_held", ITEM(bump_held)).when([](const Item &x) { return x.bump_held; }).since(802).not_digested());
	f.push_back(truth<Item>("bump_warned", ITEM(bump_warned)).when([](const Item &x) { return x.bump_warned; }).since(802).not_digested());
	f.push_back(whole<Item>("bumps", ITEM(bumps)).when([](const Item &x) { return x.bumps > 0; }).since(802).not_digested());
	f.push_back(truth<Item>("bump_hot", ITEM(bump_hot)).when([](const Item &x) { return x.bump_hot; }).since(802).not_digested());
	f.push_back(truth<Item>("boil_warned", ITEM(boil_warned)).when([](const Item &x) { return x.boil_warned; }).since(768).not_digested());
	f.push_back(truth<Item>("boil_near", ITEM(boil_near)).when([](const Item &x) { return x.boil_near; }).since(768).not_digested());
	f.push_back(truth<Item>("boiled_over", ITEM(boiled_over)).when([](const Item &x) { return x.boiled_over; }).since(768).not_digested());
	// (Stage 881, GAME_SPEC §11 Foam) the foam its soap holds up on its boiling liquid (state: it collapses in its own
	// time), and what it was warned of; a reading of its boiling, as its swell, not digested
	f.push_back(num<Item>("foam", ITEM(foam)).when([](const Item &x) { return x.foam > 0.0; }).since(881).not_digested());
	f.push_back(num<Item>("foam_swell", ITEM(foam_swell)).when([](const Item &x) { return x.foam_swell > 0.0; }).since(881).not_digested());
	f.push_back(truth<Item>("foam_near", ITEM(foam_near)).when([](const Item &x) { return x.foam_near; }).since(881).not_digested());
	f.push_back(truth<Item>("foamed_over", ITEM(foamed_over)).when([](const Item &x) { return x.foamed_over; }).since(881).not_digested());

	// a stirrer (Stage 32); a bell jar's pump (Stage 101); a syringe's plunger and tube (Stage 79)
	f.push_back(ref<Item>("stirs", ITEM(stirs)).since(32));
	f.push_back(tuple<Item>("pump", { ref<Item>("pump", ITEM(pump)), ref<Item>("pump_work", ITEM(pump_work)), truth<Item>("pumping", ITEM(pumping)) })
			.when([](const Item &x) { return x.pump.index >= 0; })
			.since(101)
			.refused_as("the save holds a pump that is none"));
	const auto plunges = [](const Item &x) { return x.plunges.index >= 0; };
	f.push_back(ref<Item>("plunges", ITEM(plunges)).when(plunges).since(79));
	f.push_back(tuple<Item>("plunger", { truth<Item>("hand", ITEM(hand)), truth<Item>("locked", ITEM(locked)), num<Item>("hand_m3", ITEM(hand_m3)), num<Item>("lock_m3", ITEM(lock_m3)) })
			.when(plunges)
			.since(79));
	f.push_back(tuple<Item>("tube", { whole<Item>("tube", ITEM(tube)), ref<Item>("tubing", ITEM(tubing)) }).when([](const Item &x) { return x.plunges.index >= 0 && x.tube >= 0; }).since(79));

	// a liquid's turning, and what it holds up (Stage 32)
	const auto swirls = [](const Item &x) { return x.swirl > 0.0 || x.suspended > 0.0; };
	f.push_back(num<Item>("swirl", ITEM(swirl)).when(swirls).since(32));
	f.push_back(num<Item>("suspended", ITEM(suspended)).when(swirls).since(32));
	// (Stage 1464: and where its brim is near, for its brim was worked out with them: a load that worked them out again
	// would work the brim out again too, from the liquid as it is then, not as it was)
	f.push_back(tuple<Item>("swirl_holds", { num<Item>("swirl_for", ITEM(swirl_for)), num<Item>("swirl_most", ITEM(swirl_most)), num<Item>("swirl_lifts", ITEM(swirl_lifts)), num<Item>("settles", ITEM(settles)) })
			.when([swirls](const Item &x) { return swirls(x) || x.brim_near || x.shaken > 0.0; }) // (Stage 890: kept while shaken)
			.since(32));
	// (Stage 1464) what the room to its brim allows its stir, worked out with swirl_most (none: room enough), and the share
	// that fits as last worked out and for what (asked again past a part in a hundred thousand: saved, so a save resumes as
	// the run went on)
	f.push_back(tuple<Item>("brim", { truth<Item>("near", ITEM(brim_near)), num<Item>("margin_cm", ITEM(brim_margin_cm)), num<Item>("deep", ITEM(brim_deep)), num<Item>("power", ITEM(brim_power)), num<Item>("cap_share", ITEM(cap_share)), num<Item>("cap_cm3", ITEM(cap_cm3)), num<Item>("cap_turn", ITEM(cap_turn)) })
			.when([](const Item &x) { return x.brim_near; })
			.since(1464));
	// (Stage 316) its sinking solids' zones (below 0: all lie, as a bench sets them out and a dry vessel holds them), and its
	// fine grains' flocs (what its solids are is read from it each step)
	f.push_back(num<Item>("lying_m3", ITEM(lying_m3)).when([](const Item &x) { return x.lying_m3 >= 0.0; }).since(316));
	f.push_back(num<Item>("cloud_m3", ITEM(cloud_m3)).when([](const Item &x) { return x.cloud_m3 > 0.0; }).since(316));
	f.push_back(num<Item>("bed_share", ITEM(bed_share)).when([](const Item &x) { return x.bed_share > 0.0; }).since(316));
	f.push_back(num<Item>("floc_m", ITEM(floc_m)).when([](const Item &x) { return x.floc_m > 0.0; }).since(316));
	// (Stage 591) what lies on its wall, at each of its knots: by species, quanta a knot
	f.push_back(custom<Item>(
		"lying", { "lying" }, schema::ANY, [](const Item &x) { return !x.lying.empty(); },
		[](const Item &x, const Ctx &ctx) {
			json out = json::array();
			for (const auto &[species, at] : x.lying) {
				json knots = json::array();
				for (const double q : at) {
					knots.push_back(ctx.exact ? json(bits(q)) : json(q));
				}
				out.push_back({ species, std::move(knots) });
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			bool read = j.is_array();
			for (size_t i = 0; read && i < j.size(); ++i) {
				const json &row = j.at(i);
				read = row.is_array() && row.size() == 2 && row.at(0).is_number_integer() && row.at(1).is_array() && row.at(1).size() == walls::KNOTS;
				std::vector<double> at(walls::KNOTS, 0.0);
				for (size_t k = 0; read && k < walls::KNOTS; ++k) {
					read = from_bits(row.at(1).at(k), at[k]) && at[k] >= 0.0;
				}
				if (read) {
					x.lying.emplace_back(row.at(0).get<int32_t>(), std::move(at));
				}
			}
			return read;
		}).since(591));
	// (Stage 591, question 76) of that, what lies outside, at each knot; and of its floor's, the outside's and the whole
	f.push_back(custom<Item>(
		"lying_out", { "lying_out" }, schema::ANY, [](const Item &x) { return std::any_of(x.lying_out.begin(), x.lying_out.end(), [](const auto &l) { return std::any_of(l.second.begin(), l.second.end(), [](double q) { return q != 0.0; }); }); },
		[](const Item &x, const Ctx &ctx) {
			json out = json::array();
			for (const auto &[species, at] : x.lying_out) {
				json knots = json::array();
				for (const double q : at) {
					knots.push_back(ctx.exact ? json(bits(q)) : json(q));
				}
				out.push_back({ species, std::move(knots) });
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			bool read = j.is_array();
			for (size_t i = 0; read && i < j.size(); ++i) {
				const json &row = j.at(i);
				read = row.is_array() && row.size() == 2 && row.at(0).is_number_integer() && row.at(1).is_array() && row.at(1).size() == walls::KNOTS;
				std::vector<double> at(walls::KNOTS, 0.0);
				for (size_t k = 0; read && k < walls::KNOTS; ++k) {
					read = from_bits(row.at(1).at(k), at[k]) && at[k] >= 0.0;
				}
				if (read) {
					x.lying_out.emplace_back(row.at(0).get<int32_t>(), std::move(at));
				}
			}
			return read;
		}).since(591));
	f.push_back(custom<Item>(
		"floor_out", { "floor_out" }, schema::ANY, [](const Item &x) { return !x.floor_out.empty(); },
		[](const Item &x, const Ctx &ctx) {
			json out = json::array();
			for (const auto &[species, two] : x.floor_out) {
				out.push_back({ species, ctx.exact ? json(bits(two[0])) : json(two[0]), ctx.exact ? json(bits(two[1])) : json(two[1]) });
			}
			return out;
		},
		[](const json &j, Item &x, const Ctx &) {
			bool read = j.is_array();
			for (size_t i = 0; read && i < j.size(); ++i) {
				const json &row = j.at(i);
				std::array<double, 2> two{};
				read = row.is_array() && row.size() == 3 && row.at(0).is_number_integer() && from_bits(row.at(1), two[0]) && from_bits(row.at(2), two[1]) && two[0] >= 0.0 && two[1] >= 0.0;
				if (read) {
					x.floor_out.emplace_back(row.at(0).get<int32_t>(), two);
				}
			}
			return read;
		}).since(591));
	f.push_back(num<Item>("grown", ITEM(grown)).when([](const Item &x) { return x.grown > 0.0; }).since(554));
	f.push_back(num<Item>("grown_m3", ITEM(grown_m3)).when([](const Item &x) { return x.grown > 0.0; }).since(554));
	f.push_back(truth<Item>("let_go", ITEM(let_go)).when([](const Item &x) { return x.let_go; }).since(661));
	f.push_back(num<Item>("melted_m3", ITEM(melted_m3)).when([](const Item &x) { return x.melted_m3 > 0.0; }).since(661));
	// (Stage 714, GAME_SPEC §6 "Glass that cracks") a vessel cracked: where, when, at what share of its glass's strength
	const auto cracked = [](const Item &x) { return x.cracked; };
	f.push_back(truth<Item>("cracked", ITEM(cracked)).when(cracked).since(714));
	f.push_back(num<Item>("crack_cm", ITEM(crack_cm)).when(cracked).since(714));
	f.push_back(time<Item>("crack_ticks", ITEM(crack_ticks)).when(cracked).since(714));
	f.push_back(num<Item>("cracked_at", ITEM(cracked_at)).when(cracked).since(714));
	// (Stage 714) what its glass carries of a sudden contact, the most it was strained and whether warned of it: a reading
	// of its glass, not digested
	const auto strained = [](const Item &x) { return x.strain_seen; };
	f.push_back(truth<Item>("strain_seen", ITEM(strain_seen)).when(strained).since(714).not_digested());
	f.push_back(nums<Item>("onset", ITEM(onset)).when(strained).since(714).not_digested());
	f.push_back(num<Item>("strain_most", ITEM(strain_most)).when(strained).since(714).not_digested());
	f.push_back(truth<Item>("strain_warned", ITEM(strain_warned)).when([](const Item &x) { return x.strain_warned; }).since(714).not_digested());
	// (Stage 513) a cloud of several sizes, let go: where it began, its clock, how far its flocs came, what it held up
	f.push_back(tuple<Item>("falling", { num<Item>("began_m3", IN(falling.began_m3)), num<Item>("clock_s", IN(falling.clock_s)), num<Item>("flocs_m3", IN(falling.flocs_m3)), num<Item>("held_m3", IN(falling.held_m3)), num<Item>("level_m3", IN(falling.level_m3)) })
			.when([](const Item &x) { return x.falling.began_m3 > 0.0; })
			.since(513));
	f.push_back(list<Item>("falling_sizes", IN(falling.sizes), falling_size_record).when([](const Item &x) { return !x.falling.sizes.empty(); }).since(513));
	f.push_back(tuple<Item>("rise_falling", { num<Item>("began_m3", IN(rise.falling.began_m3)), num<Item>("clock_s", IN(rise.falling.clock_s)), num<Item>("flocs_m3", IN(rise.falling.flocs_m3)), num<Item>("held_m3", IN(rise.falling.held_m3)), num<Item>("level_m3", IN(rise.falling.level_m3)) })
			.when([](const Item &x) { return x.rise.falling.began_m3 > 0.0; })
			.since(513));
	f.push_back(list<Item>("rise_falling_sizes", IN(rise.falling.sizes), falling_size_record).when([](const Item &x) { return !x.rise.falling.sizes.empty(); }).since(513));
	// (Stage 485) its rising solids' zones, alike (from its liquid's surface down: its cream, its cloud's foot)
	f.push_back(num<Item>("rise_lying_m3", IN(rise.lying_m3)).when([](const Item &x) { return x.rise.lying_m3 >= 0.0; }).since(485));
	f.push_back(num<Item>("rise_cloud_m3", IN(rise.cloud_m3)).when([](const Item &x) { return x.rise.cloud_m3 > 0.0; }).since(485));
	f.push_back(num<Item>("rise_bed_share", IN(rise.bed_share)).when([](const Item &x) { return x.rise.bed_share > 0.0; }).since(485));
	f.push_back(num<Item>("rise_floc_m", IN(rise.floc_m)).when([](const Item &x) { return x.rise.floc_m > 0.0; }).since(485));
	f.push_back(num<Item>("jet_j", ITEM(jet_j)).when([](const Item &x) { return x.jet_j > 0.0; }).since(316));
	f.push_back(num<Item>("shaken", ITEM(shaken)).when([](const Item &x) { return x.shaken > 0.0; }).since(560)); // a hand's shake, W/kg
	// (Stage 1663) whether its own solids are holding its tilt back. SAVED, not derived, though `set_swells` works it
	// out again every step: the telling is once a SHAKE, which means this step's value is read against the last one.
	// Derived, a bench saved mid-shake would load with it false and tell the player a second time, and so would differ
	// from the bench that was never saved (D2). Watch made that argument from a mid-shake save; it is right.
	f.push_back(truth<Item>("swell_capped", ITEM(swell_capped)).when([](const Item &x) { return x.swell_capped; }).since(1663));
	// (Stage 1637) and how hard the hand carrying it accelerates it, m/s^2: its liquid tilts by atan(a / g) and what rides over its lip is lost
	// (Stage 1637) a hand's carry IS the bench's own, because the lab carries it out: told once, with how long it lasts,
	// and counted down each step. So a bench saved in the middle of one loads with that much left and ends it itself
	// (Watch's review: dropped from the save, a loaded bench would stand level where the one never saved stays tilted,
	// and D2 asks that the two go on alike). What ends it early is the hand letting go, which the screen says
	f.push_back(num<Item>("carried", ITEM(carried_m_s2)).when([](const Item &x) { return x.carried_m_s2 > 0.0; }).since(1637));
	f.push_back(num<Item>("carried_for", ITEM(carried_for_s)).when([](const Item &x) { return x.carried_for_s > 0.0; }).since(1637));
	// (Stage 473) its sediment's strata, and what of its held-up solids arrived at a point: its shape, what the eye sees
	// (no step and no reading reads them, so the digest does not)
	f.push_back(list<Item>("strata", ITEM(strata), stratum_record).when([](const Item &x) { return !x.strata.empty(); }).since(473).not_digested());
	f.push_back(num<Item>("off_m3", ITEM(off_m3)).when([](const Item &x) { return x.off_m3 > 0.0; }).since(485).not_digested()); // (its solids off its floor)
	f.push_back(tuple<Item>("point", { num<Item>("m3", ITEM(point_m3)), num<Item>("u", ITEM(point_u)) }).when([](const Item &x) { return x.point_m3 > 0.0; }).since(473).not_digested());
	// (Stage 645) what floats, as it lay when it came off its floor
	f.push_back(tuple<Item>("afloat", { num<Item>("m3", IN(afloat.m3)), num<Item>("u", IN(afloat.u)), num<Item>("slope", IN(afloat.slope)), truth<Item>("rain", IN(afloat.rain)) })
					.when([](const Item &x) { return x.afloat.m3 > 0.0; })
					.since(645)
					.not_digested());
	// (Stage 650) what rises from its floor: its rise time, how far into it, the most of it a picture shows, when last
	// followed, its floor's strata as they lay
	f.push_back(tuple<Item>("lift", { num<Item>("rise_s", IN(lift.rise_s)), num<Item>("elapsed_s", IN(lift.elapsed_s)), num<Item>("share", IN(lift.share)), whole<Item>("at", IN(lift.at)) })
					.when([](const Item &x) { return x.lift.rise_s > 0.0; })
					.since(650)
					.not_digested());
	f.push_back(list<Item>("lift_strata", IN(lift.strata), stratum_record).when([](const Item &x) { return !x.lift.strata.empty(); }).since(650).not_digested());
	f.push_back(list<Item>("tipped", ITEM(tipped), stratum_solid_record).when([](const Item &x) { return !x.tipped.empty(); }).since(500).not_digested()); // (and its grains)

	// each instrument's own settings: a balance (Stage 50), an electrode (Stage 110), a resistor (Stage 140), a
	// supply (Stage 151), a spectrophotometer (Stage 55) and its holder (Stage 56)
	f.push_back(whole<Item>("tare_under", ITEM(tare_under)).when([](const Item &x) { return x.tare_under >= 0; }).since(1460).not_digested());
	f.push_back(num<Item>("tare_ml", ITEM(tare_ml)).when([](const Item &x) { return x.tare_under >= 0; }).since(1460).not_digested());
	f.push_back(object<Item>("balance", { text<Item>("model", ITEM(model)), num<Item>("tare", ITEM(tare)) })
			.when([](const Item &x) { return is(x, Kind::Balance); })
			.since(50)
			.refused_as("the save names a balance that there is not, or holds a number that is not one")
			.checked([](const Item &x, std::string &why) {
				if (is(x, Kind::Balance) && x.model.empty()) {
					why = "the save's balance has no model";
					return false;
				}
				if (!x.model.empty() && instruments::balance(x.model) == nullptr) {
					why = "the save names a balance that there is not, or holds a number that is not one";
					return false;
				}
				return true;
			}));
	f.push_back(text<Item>("material", ITEM(material))
			.when([](const Item &x) { return is(x, Kind::Electrode); })
			.since(110)
			.checked([](const Item &x, std::string &why) {
				// (Stage 478: that its table has the material is checked where the save's table is in reach, lab_save.cpp)
				if (!x.material.empty() && !is(x, Kind::Electrode)) {
					why = "the save names an electrode's material that there is not";
					return false;
				}
				return true;
			}));
	f.push_back(num<Item>("ohms", ITEM(ohms)).when([](const Item &x) { return is(x, Kind::Resistor); }).since(140).refused_as("the save's resistor has no ohms a save gives"));
	f.push_back(tuple<Item>("supply", { num<Item>("set_volts", ITEM(set_volts)), num<Item>("set_amps", ITEM(set_amps)) })
			.when([](const Item &x) { return is(x, Kind::Supply); })
			.since(151)
			.refused_as("the save's supply is not set as a save sets it"));
	f.push_back(tuple<Item>("spectro", { num<Item>("nm", ITEM(nm)), num<Item>("blank", ITEM(blank)), num<Item>("blank_nm", ITEM(blank_nm)) })
			.when([](const Item &x) { return is(x, Kind::Spectro); })
			.since(55));
	f.push_back(num<Item>("holder_c", ITEM(holder_c)).when([](const Item &x) { return is(x, Kind::Spectro) && std::isfinite(x.holder_c); }).since(56));
	// (Stage 546) an analytical ultracentrifuge's scan: its wavelength, its cursor's radius
	f.push_back(tuple<Item>("scan", { num<Item>("nm", ITEM(nm)), num<Item>("mm", ITEM(scan_mm)) }).when([](const Item &x) { return is(x, Kind::Analytical); }).since(546));
	// (Stage 468, GAME_SPEC §13 centrifuge) a centrifuge's lid, and its run: its speed set, its timer and its stop (s from
	// its start), whether it coasts, the tick it started; a tube it holds, its windage's edge
	f.push_back(truth<Item>("lid_open", ITEM(lid_open)).when([](const Item &x) { return spins(x.kind); }).since(468));
	f.push_back(object<Item>("run", { num<Item>("rpm", IN(run.rpm)), num<Item>("timer_s", IN(run.timer_s)), num<Item>("stop_s", IN(run.stop_s)), truth<Item>("coast", IN(run.coast)),
										  time<Item>("from", ITEM(spun_from)) })
			.when([](const Item &x) { return spins(x.kind) && x.run.running(); })
			.since(468));
	f.push_back(ref<Item>("windage", ITEM(windage)).when([](const Item &x) { return x.windage.index >= 0; }).since(468));
	f.push_back(truth<Item>("hangs", ITEM(hangs)).when([](const Item &x) { return x.kind == Kind::WaterTap; }).since(1386));
	f.push_back(ref<Item>("sink", ITEM(sink)).when([](const Item &x) { return x.sink.index >= 0; }).since(1373)); // (a water tap's)
	f.push_back(ref<Item>("drain", ITEM(drain)).when([](const Item &x) { return x.drain.index >= 0; }).since(1373));
	f.push_back(ref<Item>("sink_vapour", ITEM(sink_vapour)).when([](const Item &x) { return x.sink_vapour.index >= 0; }).since(1373));
	f.push_back(num<Item>("fill_to_ml", ITEM(fill_to_ml)).when([](const Item &x) { return x.fill_to_ml > 0.0; }).since(1378)); // (a tap's)
	f.push_back(num<Item>("fill_most", ITEM(fill_most)).when([](const Item &x) { return x.fill_to_ml > 0.0; }).since(1378));
	f.push_back(whole<Item>("fill_into", ITEM(fill_into)).when([](const Item &x) { return x.fill_to_ml > 0.0; }).since(1378));
	f.push_back(whole<Item>("held_under", ITEM(held_under)).when([](const Item &x) { return x.held_under >= 0; }).since(1398));

	// a vessel's label; a burette's stopcock and a thermometer by instruments (Stage 52)
	f.push_back(text<Item>("label", ITEM(label)).not_digested());
	// (Stage 1245) its declared labels
	f.push_back(list<Item>("labels", ITEM(labels), vessel_label_record).when([](const Item &x) { return !x.labels.empty(); }).since(1245).not_digested());
	// (Stage 1292) what a mystery's vessel held as the bench was opened
	f.push_back(list<Item>("started", ITEM(started), started_substance_record).when([](const Item &x) { return !x.started.empty(); }).since(1292).not_digested());
	// (Stage 1170) the player's own label
	f.push_back(text<Item>("second_label", ITEM(second_label)).when([](const Item &x) { return !x.second_label.empty(); }).since(1170).not_digested());
	f.push_back(num<Item>("stopcock", &Item::cap, "cap").when([](const Item &x) { return (outlet_of(x) != nullptr || x.kind == Kind::WaterTap) && x.pours_into < 0 && x.cap != 0.0; }).since(52));
	f.push_back(num<Item>("thermometer", ITEM(read_kelvin)).when([](const Item &x) { return !std::isnan(x.read_kelvin); }).since(52));

	// a thermal camera's frame and settings (Stage 48)
	f.push_back(object<Item>("thermal",
		{ truth<Item>("room", IN(thermal.frame_room)), tuple<Item>("at", { num<Item>("x", IN(thermal.frame_x)), num<Item>("y", IN(thermal.frame_y)) }),
			text<Item>("palette", IN(thermal.palette)), num<Item>("emissivity", IN(thermal.emissivity)), reflected(), truth<Item>("markers", IN(thermal.markers)),
			truth<Item>("locked", IN(thermal.locked)), num<Item>("level", IN(thermal.level_c)), num<Item>("span", IN(thermal.span_c)), text<Item>("gain", IN(thermal.gain)) })
			.when([](const Item &x) { return is(x, Kind::Thermal); })
			.since(48)
			.not_digested());
	// a viewer's probe (Stage 42)
	f.push_back(object<Item>("probe", { text<Item>("on", ITEM(probe_on)), truth<Item>("room", ITEM(probe_room)), tuple<Item>("at", { num<Item>("u", ITEM(probe_u)), num<Item>("v", ITEM(probe_v)) }) })
			.when([](const Item &x) { return is(x, Kind::Viewer) && (!x.probe_on.empty() || x.probe_room); })
			.since(42)
			.not_digested());
	// a pour (Stage 27): what it pours into, down which edge, upside down or held at a tilt, its cap
	// (Stage 172) and whether its lip has let go: a pour whose lip has not saves as before
	f.push_back(some<Item>("pours",
		{ whole<Item>("into", ITEM(pours_into)).always().req(), ref<Item>("edge", ITEM(pour)).always().req(), truth<Item>("inverted", ITEM(inverted)).always().req(),
			num<Item>("tilt", ITEM(tilt)).always().req(), num<Item>("cap", ITEM(cap)).always().req(), truth<Item>("runs", ITEM(runs)).since(172) })
			.when([](const Item &x) { return x.pours_into >= 0; })
			.since(27));
	// (Stage 174, GAME_SPEC §11 Drops, The air between) what its tip's law has passed toward a drop that has not left,
	// what has left it and not landed, and the air's own cell and drains: a lab that never let anything go through
	// the air saves as before
	f.push_back(some<Item>("air", { num<Item>("owed", ITEM(owed_m3)).always().req(), list<Item>("aloft", ITEM(aloft), aloft_record).always().req(),
										ref<Item>("cell", ITEM(aloft_cell)).always().req(), ref<Item>("exits", ITEM(exits)).always().req(), ref<Item>("lands", ITEM(lands)).always().req(),
										whole<Item>("into", ITEM(lands_into)).always().req(),
										whole<Item>("owed_began", ITEM(owed_began)).since(264), // (Stage 264: a lip's drop's way's start; written while one gathers)
										whole<Item>("let_go", ITEM(let_go)).since(265).not_digested() }) // (Stage 265: for the screen, written once a stream's length has landed)
			.when([](const Item &x) { return x.owed_m3 != 0.0 || !x.aloft.empty() || x.aloft_cell.index >= 0; })
			.since(174));
	// (Stage 264, GAME_SPEC §11 Over the brim) what ran over its brim: its coat, what is on its wall, its drain to where it
	// ends, and, held up, its foot's air: a lab in which nothing came to a brim saves as before
	f.push_back(some<Item>("coat", { ref<Item>("cell", ITEM(coat)).always().req(), list<Item>("runs", ITEM(coat_runs), aloft_record).always().req(),
										 num<Item>("owed", ITEM(coat_owed_m3)).always().req(), num<Item>("rate", ITEM(coat_rate)).always().req(),
										 ref<Item>("lands", ITEM(coat_lands)).always().req(), num<Item>("foot_owed", IN(foot.owed_m3)).always().req(),
										 list<Item>("foot_aloft", IN(foot.aloft), aloft_record).always().req(), ref<Item>("foot_cell", IN(foot.aloft_cell)).always().req(),
										 ref<Item>("foot_exits", IN(foot.exits)).always().req(), ref<Item>("foot_lands", IN(foot.lands)).always().req(),
										 whole<Item>("foot_into", IN(foot.lands_into)).always().req(),
										 whole<Item>("owed_began", ITEM(coat_owed_began)), whole<Item>("foot_owed_began", IN(foot.owed_began)),
										 // (Stage 265: its rivulet, what is on its way: written while it is wet)
										 nums<Item>("way", IN(coat_way.m3)).since(265), num<Item>("front", IN(coat_way.front)).since(265),
										 num<Item>("coming", IN(coat_way.coming)).since(265),
										 num<Item>("over_rate", ITEM(coat_over_rate)).when([](const Item &x) { return x.coat_over_rate >= 0.0; }).since(1707), // (Stage 1707: the last step's inflow, m^3/s)
										 whole<Item>("wet_last", ITEM(coat_wet_last)).since(633).not_digested(), // (Stage 633: what the notices read)
										 whole<Item>("foot_let_go", IN(foot.let_go)).since(265).not_digested() })
			.when([](const Item &x) { return x.coat.index >= 0; })
			.since(264));
	f.push_back(knobs_field<Item>().since(269)); // (Stage 269, GAME_SPEC §13.19) its own knobs: an item with none saves as before
	// not saved: made again as a lab loads, or worked out at each step (D6)
	f.push_back(derived<Item>({ "profile", "profile_from", "profile_wet_k", "profile_dry_k", "split_to", "laid_at", "burnt_at", "contact_span", "facing_span", "room_span", "facing_pieces", "face_knots" },
		"(Stage 591) its wall's profile, where its split goes, where what comes to it is laid, its faces' stretches and knots: worked out again at each step from what is saved"));
	f.push_back(derived<Item>({ "strain", "hoop_k", "hoop_cm", "hoop_made", "profile_made" }, "(Stage 714) its glass's stress read again from its cells each step, its hoop reading a cache of its profile"));
	f.push_back(derived<Item>({ "boil_safe_cm3", "boil_safe_w" }, "(Stage 989) a liquid and a heat under which the vessel was found not to boil over, for warn_boil_over (a cache: read again past either)"));
	f.push_back(derived<Item>({ "boil_read_step", "floor_read", "boil_read" }, "(Stage 953) its floor and its boil as swell_liquids read them this step, for bump_liquids after it in the same step (a cache: read again where its step is not this one)"));
	f.push_back(derived<Item>({ "brim_cm3", "cap_exact" }, "(Stage 1464) its glass's capacity to the brim, worked out once (a property of its glass); whether its cap is the halvings' or a share known to fit (a load takes it as the latter: what is drawn is the same either way)"));
	f.push_back(derived<Item>({ "walls_knobs" }, "its wall's knobs as its walls were last worked out at (Stage 271): worked out again at a loaded lab's first step"));
	f.push_back(derived<Item>({ "contacts", "contact_read", "outside", "outside_read", "wall_amounts", "walls_were", "facing", "room_faces", "oven_faces", "oven_cell", "sky", "sky_sought" },
		"a vessel's wall's contacts, found again from the world's edges at its first step (Stage 53, 71, 80)"));
	f.push_back(derived<Item>({ "share", "share_energy", "share_for", "share_held_up", "share_cm3" }, "a vortex's share as last worked out, and for what (a cache)"));
	f.push_back(derived<Item>({ "going" }, "(Stage 701) its floor's heap as the picture before drew it (the picture's alone, a cache)"));
	f.push_back(derived<Item>({ "grain_m", "grain_excess", "fine_share", "coarse_fall" }, "(Stage 316) what its solids are, read from it each step its zones settle (a cache)"));
	f.push_back(derived<Item>({ "many", "bed_field", "gelled" }, "(Stage 500) whether its solids are several, its bed's field and what its cloud gelled at, set as its zones settle, read by its strata in the same step"));
	f.push_back(derived<Item>({ "came_down" }, "(Stage 513) what came to lie in the step, each of its cloud's sizes its own: set as its zones settle, read by its strata in the same step"));
	f.push_back(derived<Item>({ "attaches" }, "(Stage 1166) what share of its grains' meetings hold, read from its salt as its zones settle (a cache)"));
	// (Stage 1754, GAME_SPEC §13 A pour's plan) the flow the plan means, its line and whether it has ended: kept by a pour until the hand's next command, so
	// a lab saved mid-pour goes on as its copy does (a lab that never had a planned pour saves as before); what ran past the law is counted for the tests
	f.push_back(some<Item>("plan", { num<Item>("flow", ITEM(plan_ml_s)).always().req(), num<Item>("keep", ITEM(plan_keep_m3)).always().req(), truth<Item>("ended", ITEM(plan_ended)).always().req() })
			.when([](const Item &x) { return x.plan_ml_s >= 0.0 || x.plan_keep_m3 >= 0.0 || x.plan_ended; })
			.since(1754));
	f.push_back(derived<Item>({ "forced_m3", "planned_m3", "law_last_ml_s", "plan_room_m3", "plan_over" }, "(Stage 1754) what ran past the law is counted for the tests; the plan's room over its line and its end within a step are worked out in the step"));
	f.push_back(derived<Item>({ "gentle", "pour_left_m3" }, "a scripted pour's while: a command waits it out, so no save is made in it"));
	f.push_back(derived<Item>({ "aired", "drips_m3_s", "streams_m3_s", "drop_for", "drop_m3", "jets_m3_s", "drop_rim_cm", "drop_share", "landed_drops_m3", "landed_else_m3", "fell" },
		"what its tip does and what a drop of its liquid is, worked out again at each step (Stage 174)"));
	f.push_back(derived<Item>({ "foot.aired", "foot.drips_m3_s", "foot.streams_m3_s", "foot.drop_for", "foot.drop_m3", "foot.jets_m3_s", "foot.drop_rim_cm", "foot.drop_share", "foot.landed_drops_m3", "foot.landed_else_m3", "foot.fell" },
		"what a coat's foot does and what a drop of it is, worked out again at each step (Stage 264)"));
	f.push_back(derived<Item>({ "landed_m3", "landed_w", "landed_cm", "landed_from", "landed_m_s", "landed_drops" }, "(Stage 716) what has landed in it from a stream or as drops, for the screen's plumes: counted from nought at a load"));
	f.push_back(derived<Item>({ "coat_hangs_along" }, "a brim's drop's way round it, as the screen draws it: worked out again at each step (Stage 264)"));
	f.push_back(derived<Item>({ "stem_faces", "stem_found" }, "a thermometer's stem's edges, found again from the world's at its first step (Stage 100)"));
	f.push_back(text<Item>("sampled_from", ITEM(sampled_from)).not_digested().since(1027));
	return Record<Item>("item", std::move(f));
}

#undef ITEM

// ------------------------------------------------------------- the signals (GAME_SPEC §13.3)

#define PART(m) &Part::m, #m

const char *op_name(Comparison::Op op) {
	static const char *const OPS[] = { "above", "below", "at_least", "at_most", "reaches", "between", "outside" };
	return OPS[static_cast<int>(op)];
}

bool part_is(const Part &p, std::initializer_list<PartKind> kinds) {
	for (const PartKind k : kinds) {
		if (p.kind == k) {
			return true;
		}
	}
	return false;
}

// a notice part's or a writer's level (§13.4), by its name
Field<Part> notice_level() {
	Field<Part> f = custom<Part>(
		"level", { "notice_level" }, schema::STRING, [](const Part &p) { return part_is(p, { PartKind::Notice, PartKind::Writer }); },
		[](const Part &p, const Ctx &) { return json(level_name(static_cast<Notice::Level>(p.notice_level))); },
		[](const json &j, Part &p, const Ctx &) {
			Notice::Level level = Notice::Warning;
			if (!j.is_string() || !level_of(j.get<std::string>(), level)) {
				return false;
			}
			p.notice_level = static_cast<int>(level);
			return true;
		});
	f.refused_as("the save holds a part that cannot be read");
	return f;
}

Record<Part> make_part_record() {
	const auto sensing = [](const Part &p) { return part_is(p, { PartKind::Controller, PartKind::Monitor }); };
	const auto controller = [](const Part &p) { return p.kind == PartKind::Controller; };
	const auto tuned = [](const Part &p) { return p.kind == PartKind::Controller && p.tuned; };
	const auto monitor = [](const Part &p) { return p.kind == PartKind::Monitor; };
	const auto timer = [](const Part &p) { return p.kind == PartKind::Timer; };
	const auto rings = [](const Part &p) { return !part_is(p, { PartKind::Controller, PartKind::Monitor, PartKind::Timer }); };
	const auto writer = [](const Part &p) { return p.kind == PartKind::Writer; };
	const auto notice = [](const Part &p) { return part_is(p, { PartKind::Notice, PartKind::Writer }); };
	const char *const unread = "the save holds a controller that cannot be read";
	std::vector<Field<Part>> f;
	f.push_back(text<Part>("id", PART(id)).always().req());
	f.push_back(word<Part>("kind", PART(kind), part_kind_name, part_kind_of).always().req().refused_as("the save holds a part of no kind"));
	f.push_back(tuple<Part>("at", { whole<Part>("col", PART(col)), whole<Part>("row", PART(row)) }).always().req().not_digested());
	f.push_back(text<Part>("in", PART(in)).always().not_digested());
	f.push_back(truth<Part>("own", PART(own)).always().req());
	f.push_back(truth<Part>("out", PART(out)).always().req());
	f.push_back(tuple<Part>("inner", { whole<Part>("w", PART(inner_w)), whole<Part>("h", PART(inner_h)) }).when([](const Part &p) { return p.kind == PartKind::Circuit; }).not_digested()); // (where: a circuit's own grid)
	// a notice part's and a writer's (Stage 28)
	f.push_back(notice_level());
	f.push_back(text<Part>("about", IN(quantity.item)).when(notice));
	f.push_back(text<Part>("says", PART(says)).when(writer).not_digested());
	f.push_back(word<Part>("writes", PART(writes), writes_name, writes_of).when([](const Part &p) { return p.kind == PartKind::Writer && p.writes != 0; }));
	const auto heard = [](const Part &p) { return p.kind == PartKind::Notice && (!p.contains.empty() || p.hold != chem::STEP_TICKS || p.held != 0); };
	f.push_back(text<Part>("contains", PART(contains)).when(heard).since(28));
	f.push_back(time<Part>("hold", PART(hold)).when(heard).since(28).absent([](Part &p) { p.hold = chem::STEP_TICKS; }));
	f.push_back(time<Part>("held", PART(held)).when(heard).since(28));
	// a monitor's and a controller's (Stage 26): what it watches
	f.push_back(truth<Part>("watching", PART(watching)).when(sensing).req(sensing));
	f.push_back(object<Part>("quantity", { text<Part>("item", IN(quantity.item)), text<Part>("what", IN(quantity.what)), text<Part>("measure", IN(quantity.measure)) }).when(sensing).req(sensing));
	// a controller's (Stage 26): its target, its process and gains, its state; what it was tuned on (Stage 28)
	f.push_back(num<Part>("target", PART(target)).when(controller).req(controller).refused_as(unread));
	f.push_back(whole<Part>("speed", PART(speed)).when(controller).req(controller));
	f.push_back(truth<Part>("tuned", PART(tuned)).when(controller).req(controller));
	f.push_back(tuple<Part>("process", { num<Part>("gain", PART(gain)), num<Part>("tau", PART(tau)), num<Part>("theta", PART(theta)) }).when(controller).req(controller).refused_as(unread));
	f.push_back(tuple<Part>("gains", { num<Part>("kc", PART(kc)), num<Part>("ti", PART(ti)) }).when(controller).req(controller).refused_as(unread));
	f.push_back(time<Part>("period", PART(period)).when(controller).req(controller));
	f.push_back(tuple<Part>("state", { num<Part>("integral", PART(integral)), num<Part>("level", PART(level)), num<Part>("duty", PART(duty)) }).when(controller).req(controller).refused_as(unread));
	f.push_back(tuple<Part>("pwm", { time<Part>("phase", PART(phase)), time<Part>("on", PART(on_ticks)) }).when(controller).req(controller));
	f.push_back(truth<Part>("pulse", PART(pulse)).when(controller).req(controller));
	f.push_back(tuple<Part>("basis", { num<Part>("g", PART(basis_g)), num<Part>("cp", PART(basis_cp)), whole<Part>("has", PART(basis_has)) }).when(tuned).since(28).refused_as(unread));
	f.push_back(tuple<Part>("pinned", { time<Part>("pinned", PART(pinned)), truth<Part>("said", PART(pinned_said)) }).when(tuned).since(28));
	// a monitor's: its comparison and its last reading
	f.push_back(word<Part>("compare", IN(comparison.op), op_name, op_of).when(monitor).req(monitor).refused_as("the save holds a monitor that cannot be read"));
	f.push_back(tuple<Part>("values", { num<Part>("a", IN(comparison.a)), num<Part>("b", IN(comparison.b)) }).when(monitor).req(monitor).refused_as("the save holds a monitor that cannot be read"));
	f.push_back(maybe<Part>("last", PART(last)).when(monitor).req(monitor).refused_as("the save holds a monitor that cannot be read"));
	// a timer's (Stage 115: in ticks)
	f.push_back(time<Part>("preset", PART(preset)).when(timer).req(timer));
	f.push_back(time<Part>("left", PART(left)).when(timer).req(timer));
	// an alarm's (and the other parts', which never ring)
	f.push_back(truth<Part>("ringing", PART(ringing)).when(rings).req(rings));
	f.push_back(whole<Part>("rang_at", PART(rang_at)).when(rings).req(rings));
	f.push_back(derived<Part>({ "trying" }, "a controller's trial running: set again from the bench's trials as a lab loads (Stage 39)"));
	return Record<Part>("part", std::move(f));
}

#undef PART

Record<Wire> make_wire_record() {
	return Record<Wire>("wire", { text<Wire>("from", &Wire::from, "from").always().req(), text<Wire>("to", &Wire::to, "to").always().req() });
}

Record<Rig> make_rig_record() {
	const char *const unread = "the save's signals hold a number that is not one";
	std::vector<Field<Rig>> f;
	f.push_back(text<Rig>("from", &Rig::from, "from").always().req());
	f.push_back(text<Rig>("item", &Rig::item, "item").always().req());
	f.push_back(text<Rig>("control", &Rig::control, "control").always().req());
	f.push_back(truth<Rig>("change", &Rig::change, "change").always().req());
	f.push_back(maybe<Rig>("on", &Rig::on, "on").always().req().refused_as(unread));
	f.push_back(maybe<Rig>("off", &Rig::off, "off").always().req().refused_as(unread));
	f.push_back(maybe<Rig>("any", &Rig::any, "any").always().req().refused_as(unread));
	f.push_back(truth<Rig>("seen", &Rig::seen, "seen").always().req());
	f.push_back(truth<Rig>("follow", &Rig::follow, "follow"));
	return Record<Rig>("rig", std::move(f));
}

Record<ControlSetting> make_control_record() {
	std::vector<Field<ControlSetting>> f;
	f.push_back(text<ControlSetting>("item", &ControlSetting::item, "item").always().req());
	f.push_back(text<ControlSetting>("control", &ControlSetting::control, "control").always().req());
	f.push_back(num<ControlSetting>("value", &ControlSetting::value, "value").always().req().refused_as("the save's signals hold a number that is not one"));
	f.push_back(text<ControlSetting>("by", &ControlSetting::by, "by").always().req());
	f.push_back(whole<ControlSetting>("step", &ControlSetting::step, "step").always().req());
	// (Stage 117) when on the clock, only where it is not its steps' whole sixtieths
	f.push_back(whole<ControlSetting>("ticks", &ControlSetting::ticks, "ticks")
			.when([](const ControlSetting &x) { return x.ticks != x.step * chem::STEP_TICKS; })
			.since(117)
			.absent([](ControlSetting &x) { x.ticks = x.step * chem::STEP_TICKS; }));
	return unread<ControlSetting>("control's setting", std::move(f));
}

// ------------------------------------------------------------- the world (GAME_SPEC §4)

// (Stage 882; Stage 900: a mouth's too) a membrane's own solutes, [species, reflection, permeability] each
json solutes_json(const std::vector<chem::CellMeta::Divider::Solute> &solutes) {
	json out = json::array();
	for (const chem::CellMeta::Divider::Solute &x : solutes) {
		out.push_back(json::array({ x.species, bits(x.reflection), bits(x.permeability) }));
	}
	return out;
}

bool solutes_from(const json &j, std::vector<chem::CellMeta::Divider::Solute> &solutes) {
	if (!j.is_array()) {
		return false;
	}
	solutes.clear();
	for (const json &x : j) {
		chem::CellMeta::Divider::Solute s;
		if (!x.is_array() || x.size() != 3 || !x.at(0).is_number_integer() || x.at(0).get<int64_t>() < 0 || !from_bits(x.at(1), s.reflection) || !from_bits(x.at(2), s.permeability)) {
			return false;
		}
		s.species = static_cast<int32_t>(x.at(0).get<int64_t>());
		solutes.push_back(s);
	}
	return true;
}

#define META(m) [](auto &x) -> auto & { return x.meta.m; }, "meta." #m

Record<SavedCell> make_cell_record() {
	using C = SavedCell;
	const auto side = [](const C &c) { return c.meta.layer && c.meta.share > 0.0; };
	const auto bounded = [](const C &c) { return c.meta.frozen || c.meta.retired; };
	const auto column = [](const C &c) { return c.meta.column_volume > 0.0; };
	std::vector<Field<C>> f;
	f.push_back(text<C>("name", &C::name, "name").always().req().not_digested());
	f.push_back(truth<C>("reservoir", META(reservoir)).always().req());
	f.push_back(truth<C>("gravity", META(gravity)).since(94));
	f.push_back(truth<C>("passing", META(passing)).since(174)); // (Stage 174: the air of a pour)
	f.push_back(whole<C>("spill_to", META(spill_to)).when([](const C &c) { return c.meta.spill_to >= 0; }).since(264)); // (Stage 264: its vessel's coat)
	f.push_back(truth<C>("surface", META(surface)).since(100));
	f.push_back(truth<C>("stirs", META(stirs)).since(316)); // (Stage 316: the stirrers' work)
	f.push_back(num<C>("reservoir_temperature", META(reservoir_temperature)).always().req());
	f.push_back(truth<C>("rigid", META(rigid)).always().req());
	f.push_back(num<C>("volume", META(volume)).always().req());
	f.push_back(whole<C>("tube", META(tube)).when([](const C &c) { return c.meta.tube >= 0; }).since(97));
	f.push_back(num<C>("mixing", META(mixing)).always().req());
	f.push_back(truth<C>("layer", META(layer)).since(47));
	f.push_back(tuple<C>("side", { num<C>("share", META(share)), whole<C>("side", META(side)), truth<C>("held", META(held)) })
			.when(side)
			.since(112)
			.refused_as("the save holds a side that is none")
			.checked([](const C &c, std::string &why) {
				if (c.meta.share != 0.0 && !(c.meta.share > 0.0 && c.meta.share < 1.0)) {
					why = "the save holds a side that is none";
					return false;
				}
				return true;
			}));
	f.push_back(tuple<C>("divider", { num<C>("thickness", META(divider.thickness)), num<C>("formation", META(divider.formation)), num<C>("conductivity", META(divider.conductivity)) })
			.when([](const C &c) { return c.meta.layer && c.meta.share > 0.0 && c.meta.divider.thickness > 0.0; })
			.since(112)
			.refused_as("the save holds a divider that is none"));
	// (Stage 785) a membrane's own terms
	f.push_back(tuple<C>("membrane", { num<C>("water_permeability", META(divider.water_permeability)), num<C>("holds_above_g", META(divider.holds_above_g)), num<C>("reflection", META(divider.reflection)) })
			.when([](const C &c) { return c.meta.layer && c.meta.share > 0.0 && c.meta.divider.water_permeability > 0.0; })
			.since(785)
			.refused_as("the save holds a membrane that is none"));
	// (Stage 882) a membrane's own solutes: [species, reflection, permeability] each, the species by its place (as amounts)
	f.push_back(custom<C>(
		"membrane_solutes", { "meta.divider.solutes" }, schema::ARRAY, [](const C &c) { return c.meta.layer && c.meta.share > 0.0 && !c.meta.divider.solutes.empty(); },
		[](const C &c, const Ctx &) { return solutes_json(c.meta.divider.solutes); }, [](const json &j, C &c, const Ctx &) { return solutes_from(j, c.meta.divider.solutes); }).since(882));
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") a top's mouth set in another's liquid: the other's top, its
	// height and area, its membrane's terms and own solutes (785's and 882's)
	f.push_back(tuple<C>("mouth", { whole<C>("into", META(mouth.into)), num<C>("height", META(mouth.height)), num<C>("area", META(mouth.area)),
									  num<C>("thickness", META(mouth.membrane.thickness)), num<C>("formation", META(mouth.membrane.formation)),
									  num<C>("conductivity", META(mouth.membrane.conductivity)), num<C>("water_permeability", META(mouth.membrane.water_permeability)),
									  num<C>("holds_above_g", META(mouth.membrane.holds_above_g)), num<C>("reflection", META(mouth.membrane.reflection)) })
			.when([](const C &c) { return c.meta.mouth.into >= 0; })
			.since(900)
			.refused_as("the save holds a mouth that is none"));
	f.push_back(custom<C>(
		"mouth_solutes", { "meta.mouth.membrane.solutes" }, schema::ARRAY, [](const C &c) { return c.meta.mouth.into >= 0 && !c.meta.mouth.membrane.solutes.empty(); },
		[](const C &c, const Ctx &) { return solutes_json(c.meta.mouth.membrane.solutes); }, [](const json &j, C &c, const Ctx &) { return solutes_from(j, c.meta.mouth.membrane.solutes); }).since(900));
	{
		Field<C> over = tuple<C>("over", { num<C>("over", META(over)), num<C>("cushion", META(cushion)) });
		over.when([](const C &c) { return c.meta.layer && c.meta.pressed && (c.meta.over != 0.0 || c.meta.volume != 0.0 || c.meta.cushion != 0.0); }).since(88);
		over.members.push_back("meta.pressed"); // a layer at its sealed vessel's pressure is one with this
		over.get = [get = over.get](const json &j, C &c, const Ctx &ctx) {
			c.meta.pressed = true;
			return get(j, c, ctx);
		};
		f.push_back(std::move(over));
	}
	// (Stage 428, GAME_SPEC §6 The head in a column) a layer's head, kept by the simulation as a step begins and ends: saved,
	// so a lab loaded reads what one played on reads (a save with none saves and digests as before)
	f.push_back(num<C>("head", META(head)).when([](const C &c) { return c.meta.layer && c.meta.head != 0.0; }).since(428));
	// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") when a column was last mixed, the world's ticks: what its layers'
	// profiles are aged from (a reading's, Simulation::profile); saved, not digested (the step reads none of it)
	f.push_back(whole<C>("mixed", META(mixed_ticks)).when([](const C &c) { return c.meta.mixed_ticks != 0; }).not_digested().since(444));
	// (Stage 560, GAME_SPEC §6 "Drops") a column's drops: a save with none saves and digests as before
	f.push_back(tuple<C>("drops", { num<C>("size", META(drop)), num<C>("share", META(drops)), num<C>("packed", META(grown)) }).when([](const C &c) { return c.meta.drop > 0.0; }).since(560));
	f.push_back(truth<C>("drops_sink", [](auto &x) -> auto & { return x.meta.drops_sink; }, "meta.drops_sink").since(560));
	// (Stage 474, GAME_SPEC §6 "a profile keeps its field") when a column's field last moved, and the field its profiles formed
	// in before it: what a reading's profile relaxes from; saved, not digested (the step reads none of it)
	f.push_back(tuple<C>("field", { num<C>("surface", META(field)), num<C>("gradient", META(field_gradient)) })
			.when([](const C &c) { return c.meta.field != chem::STANDARD_GRAVITY || c.meta.field_gradient != 0.0; })
			.not_digested()
			.since(474));
	f.push_back(whole<C>("field_since", META(field_since)).when([](const C &c) { return c.meta.field_since != 0; }).not_digested().since(474));
	f.push_back(tuple<C>("held", { num<C>("field", META(held_field)), num<C>("gradient", META(held_gradient)), num<C>("age", META(held_age)) })
			.when([](const C &c) { return c.meta.held_field != 0.0 || c.meta.held_gradient != 0.0 || c.meta.held_age != 0.0; })
			.not_digested()
			.since(474));
	f.push_back(whole<C>("held_ticks", META(held_ticks)).when([](const C &c) { return c.meta.held_ticks != 0; }).not_digested().since(474));
	f.push_back(truth<C>("frozen", META(frozen)).when(bounded).since(61));
	// (Stage 266, GAME_SPEC §4.7) the step's parts held off in it: a save with none set saves and digests as before
	f.push_back(whole<C>("off", META(off)).when([](const C &c) { return c.meta.off != 0; }).since(266));
	// (Stage 270, GAME_SPEC §4.7) the ideal limits its rates are read at (its knobs'): with none, as before
	f.push_back(whole<C>("ideal", META(ideal)).when([](const C &c) { return c.meta.ideal != 0; }).since(270));
	f.push_back(truth<C>("retired", META(retired)).when(bounded).since(61));
	f.push_back(tuple<C>("column", { num<C>("volume", META(column_volume)), num<C>("area", META(column_area)) }).when(column).since(47));
	f.push_back(custom<C>(
		"column_shape", { "meta.column_rise", "meta.column_shape" }, schema::ARRAY, [column](const C &c) { return column(c) && !c.meta.column_shape.empty(); },
		[](const C &c, const Ctx &) {
			json shape = json::array({ bits(c.meta.column_rise) });
			for (const double v : c.meta.column_shape) {
				shape.push_back(bits(v));
			}
			return shape;
		},
		[](const json &j, C &c, const Ctx &) {
			if (!j.is_array() || j.size() < 3) {
				return true; // (as it was read: a shape of fewer than three is none)
			}
			c.meta.column_shape.clear();
			bool read = from_bits(j.at(0), c.meta.column_rise);
			for (size_t k = 1; k < j.size() && read; ++k) {
				double v = 0.0;
				read = from_bits(j.at(k), v);
				c.meta.column_shape.push_back(v);
			}
			return read;
		}).since(51));
	f.push_back(tuple<C>("piston",
		{ num<C>("area", META(piston.area)), num<C>("friction", META(piston.friction)), num<C>("drag", META(piston.drag)), num<C>("least", META(piston.least)),
			num<C>("most", META(piston.most)), truth<C>("held", META(piston.held)), num<C>("target", META(piston.target)), num<C>("hand_most", META(piston.hand_most)),
			ref<C>("work", META(piston.work)), num<C>("force", META(piston.force)), num<C>("pressure", META(piston.pressure)), num<C>("moved", META(piston.moved)),
			num<C>("hand_speed", META(piston.hand_speed)) })
			.when([](const C &c) { return c.meta.piston.area > 0.0; })
			.since(79)
			.refused_as("the save's piston is not one"));
	f.push_back(plain<C>("amount", IN(state.amount), schema::ARRAY).always().req().refused_as("the save's cells do not match the species table"));
	f.push_back(plain<C>("energy", IN(state.energy), schema::INTEGER).always().req());
	f.push_back(plain<C>("particles", IN(state.particles), schema::ARRAY).always().req().refused_as("the save's cells do not match the species table"));
	// (Stage 509, GAME_SPEC §9 Sizes) its solids of more than one size: each class its species' place, its grains, what they
	// hold (a save of solids of one size each, and its digest, as before)
	f.push_back(custom<C>(
		"grades", { "state.grades" }, schema::ARRAY, [](const C &c) { return !c.state.grades.empty(); },
		[](const C &c, const Ctx &) {
			json classes = json::array();
			for (const chem::Grade &g : c.state.grades) {
				classes.push_back({ g.species, g.count, bits(g.quanta) });
			}
			return classes;
		},
		[](const json &j, C &c, const Ctx &) {
			c.state.grades.clear();
			bool read = j.is_array();
			for (size_t k = 0; read && k < j.size(); ++k) {
				const json &g = j.at(k);
				chem::Grade of;
				read = g.is_array() && g.size() == 3 && g.at(0).is_number_integer() && g.at(1).is_number_integer() && from_bits(g.at(2), of.quanta);
				if (read) {
					of.species = g.at(0).get<int32_t>();
					of.count = g.at(1).get<int64_t>();
					c.state.grades.push_back(of);
				}
			}
			return read;
		}).since(509));
	// (Stage 181) to the digest, what a cell holds as it holds it: each species it has, by its place, with its amount
	// and its grains (a save writes every place of the table)
	for (Field<C> &x : f) {
		if (std::strcmp(x.key, "amount") == 0 || std::strcmp(x.key, "particles") == 0) {
			auto put = x.put;
			const bool grains = std::strcmp(x.key, "particles") == 0;
			x.put = [put, grains](const C &c, const Ctx &ctx) {
				if (!ctx.digest) {
					return put(c, ctx);
				}
				json held = json::array();
				(grains ? c.state.particles : c.state.amount).each([&](size_t k, int64_t n) { held.push_back({ k, n }); });
				return held;
			};
		}
	}
	f.push_back(derived<C>({ "meta.room" }, "the room's pressure, set by the world for every cell from the bench's (Stage 101)"));
	f.push_back(derived<C>({ "meta.stirring", "meta.stirrer", "meta.landing" }, "a stirrer's power and length and a stream's landing: set before each step by whoever acts (Stage 49, 697, 51)"));
	// (Stage 753) a gas's layer's gases, its gas's height, its mouth's and its mixing: set by whoever holds the vessel
	// before a step, but only where they moved past what it reads (and not at all for a vessel stoppered, or tipped into
	// another): what the step reads of them is what was set last, so saved, not made again. Written while it has a layer's
	// gases (none: nothing reads the rest)
	f.push_back(custom<C>(
		"gas_layer_at", { "meta.layer_species", "meta.gas_height", "meta.gas_mouth", "meta.gas_mixing" }, schema::ARRAY,
		[](const C &c) { return c.meta.layer_species[0] >= 0; },
		[](const C &c, const Ctx &ctx) {
			json out = json::array();
			for (const int32_t s : c.meta.layer_species) {
				out.push_back(s);
			}
			for (const double v : { c.meta.gas_height, c.meta.gas_mouth, c.meta.gas_mixing }) {
				out.push_back(ctx.exact ? json(bits(v)) : json(v));
			}
			return out;
		},
		[](const json &j, C &c, const Ctx &) {
			const size_t n = c.meta.layer_species.size();
			bool read = j.is_array() && j.size() == n + 3;
			for (size_t i = 0; read && i < n; ++i) {
				read = j.at(i).is_number_integer() && j.at(i).get<int64_t>() >= -1;
				c.meta.layer_species[i] = read ? j.at(i).get<int32_t>() : -1;
			}
			return read && from_bits(j.at(n), c.meta.gas_height) && from_bits(j.at(n + 1), c.meta.gas_mouth) && from_bits(j.at(n + 2), c.meta.gas_mixing);
		}));
	f.back().since(753);
	// (Stage 753, GAME_SPEC §6 Gas layers) a gas's layer: what lies as it, how long since, and what of its gases there were as
	// the last exchange began: a save with none saves and digests as before
	f.push_back(tuple<C>("gas_layer", { num<C>("layered", META(layered)), num<C>("age", META(layer_age)), num<C>("seen", META(layer_seen)) })
			.when([](const C &c) { return c.meta.layered != 0.0 || c.meta.layer_age != 0.0 || c.meta.layer_seen != 0.0; })
			.since(753));
	f.push_back(derived<C>({ "meta.brim" }, "what a vessel's liquid may stand over its brim: set by the lab before each step from the liquid it holds (Stage 264)"));
	f.push_back(derived<C>({ "meta.swell" }, "the room a boiling liquid's vapour takes in it: set by the lab before each step from its item's swell (Stage 768)"));
	f.push_back(derived<C>({ "meta.sealed" }, "kept by the world from its edges (V3, Stage 28)"));
	f.push_back(derived<C>({ "meta.height" }, "a floor's height, set by the lab from where its vessel stands (Stage 94)"));
	return Record<C>("cell", std::move(f));
}

#undef META
#define EDGE(m) &chem::Edge::m, #m

// a conduit's pieces (Stage 89), each its bore and its length
Field<chem::Edge> conduit() {
	return custom<chem::Edge>(
		"conduit", { "conduit" }, schema::ARRAY, [](const chem::Edge &e) { return e.conduit.count > 0; },
		[](const chem::Edge &e, const Ctx &) {
			json pieces = json::array();
			for (int k = 0; k < e.conduit.count; ++k) {
				pieces.push_back({ bits(e.conduit.pieces[static_cast<size_t>(k)].bore), bits(e.conduit.pieces[static_cast<size_t>(k)].length) });
			}
			return pieces;
		},
		[](const json &j, chem::Edge &e, const Ctx &) {
			if (!j.is_array() || j.size() > static_cast<size_t>(MAX_PIECES)) {
				return false;
			}
			e.conduit = Conduit{};
			for (const json &piece : j) {
				Piece &made = e.conduit.pieces[static_cast<size_t>(e.conduit.count++)];
				if (!piece.is_array() || piece.size() != 2 || !from_bits(piece.at(0), made.bore) || !from_bits(piece.at(1), made.length)) {
					return false;
				}
			}
			return good(e.conduit);
		})
		.since(89)
		.refused_as("the save holds a conduit that is none");
}

Record<chem::Edge> make_edge_record() {
	using E = chem::Edge;
	const auto carries = [](const E &e) { return e.carried > 0.0 || e.solids_rate > 0.0; };
	std::vector<Field<E>> f;
	f.push_back(ref<E>("a", EDGE(a)).always().req());
	f.push_back(ref<E>("b", EDGE(b)).always().req());
	f.push_back(plain<E>("phases", EDGE(phases), schema::INTEGER).always().req());
	f.push_back(truth<E>("open", EDGE(open)).always().req());
	f.push_back(truth<E>("drain", EDGE(drain)).always().req());
	f.push_back(truth<E>("column", EDGE(column)).since(47));
	f.push_back(truth<E>("side", EDGE(side)).since(112));
	// (Stage 909) a column's edge's always (its front's: nought a sharp step); one a save from before the stage holds
	// none of is SETTLED, as its layers exchanged then
	f.push_back(num<E>("age", EDGE(age))
			.when([](const E &e) { return e.age > 0.0 || e.column; })
			.absent([](E &e) { e.age = e.column ? chem::SETTLED : 0.0; })
			.since(112)
			.refused_as("the save holds a gradient's age that is none")
			.checked([](const E &e, std::string &why) { return e.age >= 0.0 || (why = "the save holds a gradient's age that is none", false); }));
	// (Stage 1045) what has reacted in its front: [species, species, upper, lower] each, the species by their places (as amounts)
	f.push_back(custom<E>(
		"front", { "front" }, schema::ARRAY, [](const E &e) { return !e.front.empty(); },
		[](const E &e, const Ctx &) {
			json out = json::array();
			for (const chem::FrontUse &u : e.front) {
				out.push_back(json::array({ u.a.index, u.b.index, bits(u.upper), bits(u.lower) }));
			}
			return out;
		},
		[](const json &j, E &e, const Ctx &) {
			e.front.clear();
			if (!j.is_array()) {
				return false;
			}
			for (const json &x : j) {
				chem::FrontUse u;
				if (!x.is_array() || x.size() != 4 || !x[0].is_number_integer() || !x[1].is_number_integer() || x[0].get<int64_t>() < 0 || x[1].get<int64_t>() < 0 || !from_bits(x[2], u.upper) || !from_bits(x[3], u.lower) || !(u.upper >= 0.0) || !(u.lower >= 0.0)) {
					return false;
				}
				u.a = chem::SpeciesId{ x[0].get<int32_t>() };
				u.b = chem::SpeciesId{ x[1].get<int32_t>() };
				e.front.push_back(u);
			}
			return true;
		}).since(1045));
	f.push_back(truth<E>("frozen", EDGE(frozen)).since(61));
	f.push_back(whole<E>("off", EDGE(off)).when([](const E &e) { return e.off != 0; }).since(266)); // (Stage 266, as a cell's)
	f.push_back(whole<E>("exhaust", EDGE(exhaust)).when([](const E &e) { return e.exhaust >= 0; }).since(302)); // (Stage 302: a burner's, H10 off)
	// (Stage 79's bits, read only: a save from before Stage 94) its ends at a foot; with none, at the top
	f.push_back(custom<E>(
		"foot", {}, schema::INTEGER, [](const E &) { return false; }, [](const E &, const Ctx &) { return json(0); },
		[](const json &j, E &e, const Ctx &) {
			const int foot = j.is_number_integer() ? j.get<int>() & 3 : 0;
			e.port_a = (foot & 1) != 0 ? 0.0 : PORT_TOP;
			e.port_b = (foot & 2) != 0 ? 0.0 : PORT_TOP;
			return true;
		}));
	f.back().absent([](E &e) { e.port_a = e.port_b = PORT_TOP; });
	f.push_back(tuple<E>("ports", { num<E>("a", EDGE(port_a)), num<E>("b", EDGE(port_b)) })
			.when([](const E &e) { return e.conduit.count > 0; })
			.since(94)
			.refused_as("the save holds a port's height that is none")
			.checked([](const E &e, std::string &why) { return (e.port_a >= 0.0 && e.port_b >= 0.0) || (why = "the save holds a port's height that is none", false); }));
	f.push_back(num<E>("rate", EDGE(rate)).when([](const E &e) { return e.rate >= 0.0; }).since(27));
	f.push_back(num<E>("carried", EDGE(carried)).when(carries).since(31));
	f.push_back(num<E>("solids_rate", EDGE(solids_rate)).when(carries).since(31));
	f.push_back(plain<E>("solids_from", EDGE(solids_from), schema::ARRAY).when([](const E &e) { return !e.solids_from.empty(); }).since(482)); // (a sediment's top)
	// (Stage 485) each solid's own share with its liquid (what floats leaves with it)
	f.push_back(custom<E>(
		"carried_of", { "carried_of" }, schema::ARRAY, [](const E &e) { return !e.carried_of.empty(); },
		[](const E &e, const Ctx &) {
			json out = json::array();
			for (const double share : e.carried_of) {
				out.push_back(bits(share));
			}
			return out;
		},
		[](const json &j, E &e, const Ctx &) {
			bool read = j.is_array();
			for (size_t i = 0; read && i < j.size(); ++i) {
				e.carried_of.push_back(0.0);
				read = from_bits(j.at(i), e.carried_of.back()) && e.carried_of.back() >= 0.0;
			}
			return read;
		}));
	f.back().since(485);
	// (Stage 513) and of which sizes that is
	f.push_back(custom<E>(
		"carried_sizes", { "carried_sizes" }, schema::ARRAY, [](const E &e) { return !e.carried_sizes.empty(); },
		[](const E &e, const Ctx &) {
			json out = json::array();
			for (const chem::SizeShare &of : e.carried_sizes) {
				out.push_back(json::array({ of.species, bits(of.size_m), bits(of.share) }));
			}
			return out;
		},
		[](const json &j, E &e, const Ctx &) {
			bool read = j.is_array();
			for (size_t i = 0; read && i < j.size(); ++i) {
				chem::SizeShare of;
				read = j.at(i).is_array() && j.at(i).size() == 3 && j.at(i).at(0).is_number_integer() && from_bits(j.at(i).at(1), of.size_m) && from_bits(j.at(i).at(2), of.share) && of.size_m > 0.0 && of.share >= 0.0;
				of.species = read ? j.at(i).at(0).get<int32_t>() : -1;
				e.carried_sizes.push_back(of);
			}
			return read;
		}));
	f.back().since(513);
	f.push_back(num<E>("power", EDGE(power)).when([](const E &e) { return e.power != 0.0; }).since(32));
	f.push_back(num<E>("exchange", EDGE(exchange)).when([](const E &e) { return e.exchange > 0.0; }).since(50));
	f.push_back(num<E>("convection", EDGE(convection)).when([](const E &e) { return e.convection > 0.0; }).since(111));
	// (Stage 721) a wet vessel's own gases, crossing by buoyancy at all of it, every other at a share (Edge::buoyant,
	// damped_share)
	f.push_back(custom<E>(
		"buoyant", { "buoyant" }, schema::ARRAY, [](const E &e) { return e.damped_share < 1.0; },
		[](const E &e, const Ctx &) {
			json out = json::array();
			for (const int32_t d : e.buoyant) {
				out.push_back(d);
			}
			return out;
		},
		[](const json &j, E &e, const Ctx &) {
			bool read = j.is_array() && j.size() == e.buoyant.size();
			for (size_t i = 0; read && i < j.size(); ++i) {
				read = j.at(i).is_number_integer() && j.at(i).get<int64_t>() >= -1;
				e.buoyant[i] = read ? j.at(i).get<int32_t>() : -1;
			}
			return read;
		}));
	f.back().since(721);
	f.push_back(num<E>("damped_share", EDGE(damped_share)).when([](const E &e) { return e.damped_share < 1.0; }).since(721));
	f.push_back(num<E>("deposit", EDGE(deposit)).when([](const E &e) { return e.deposit > 0.0; }).since(425)); // (a wall's face to a gas)
	f.push_back(num<E>("soot", EDGE(soot)).when([](const E &e) { return e.soot > 0.0; }).since(538)); // (a wall in a flame, mol/s of carbon)
	f.push_back(truth<E>("glass", EDGE(glass)).when([](const E &e) { return e.glass; }).since(591)); // (along one wall's glass: its split moved by it)
	f.push_back(truth<E>("membrane", EDGE(membrane)).when([](const E &e) { return e.membrane; }).since(900)); // (Stage 900: a mouth's membrane between two vessels)
	f.push_back(num<E>("burnt", EDGE(burnt)).when([](const E &e) { return e.burnt > 0.0; }).since(538)); // (a hot wall's soot burning off, a share a second)
	f.push_back(conduit());
	// (read only: a save from before Stage 89 kept a tube as Poiseuille's one number) its pieces again from the
	// glassware: the one syringe there is, nozzle to nozzle on a tube where both ends are feet, else its nozzle alone
	f.push_back(custom<E>(
		"flow", {}, schema::ANY, [](const E &) { return false; }, [](const E &, const Ctx &) { return json(nullptr); },
		[](const json &, E &e, const Ctx &) {
			const glass::Vessel *g = glass::find("gas_syringe", 100.0);
			if (e.conduit.count == 0 && g != nullptr) {
				e.conduit = e.port_a == 0.0 && e.port_b == 0.0 ? tubed(*g, *g) : nozzle_alone(*g);
			}
			return true;
		}));
	f.push_back(num<E>("conductance", EDGE(conductance)).always().req());
	{
		Field<E> pump = tuple<E>("pump", { num<E>("sweep", EDGE(pump)), num<E>("least", EDGE(pump_least)), num<E>("efficiency", EDGE(pump_efficiency)), plain<E>("work", EDGE(pump_work), schema::INTEGER) });
		pump.when([](const E &e) { return e.pumps; }).since(101).refused_as("the save holds a pump that is none");
		pump.members.push_back("pumps");
		pump.get = [get = pump.get](const json &j, E &e, const Ctx &ctx) {
			e.pumps = true;
			return get(j, e, ctx) && e.pump >= 0.0 && e.pump_least >= 0.0 && e.pump_efficiency > 0.0 && e.pump_efficiency <= 1.0 && e.phases == PHASES_NONE;
		};
		f.push_back(std::move(pump));
	}
	{
		Field<E> feeds = tuple<E>("feeds", { num<E>("mol_s", EDGE(feed)), plain<E>("air", EDGE(feed_air), schema::INTEGER) }); // (Stage 514) a burner's gas
		feeds.when([](const E &e) { return e.feeds; }).since(514).refused_as("the save holds a burner's feed that is none");
		feeds.members.push_back("feeds");
		feeds.get = [get = feeds.get](const json &j, E &e, const Ctx &ctx) {
			e.feeds = true;
			return get(j, e, ctx) && e.feed >= 0.0 && e.feed <= 1.0 && e.phases == PHASES_NONE;
		};
		f.push_back(std::move(feeds));
	}
	f.push_back(derived<E>({ "tube" }, "a tube's own edge: marked again as its tubing is adopted (Stage 95, 97)"));
	return Record<E>("edge", std::move(f));
}

#undef EDGE

// a list of cells or edges, each by its record
template <class T>
Field<SavedLab> records(const char *key, std::vector<T> SavedLab::*at, const char *member, const Record<T> &(*record)()) {
	return list<SavedLab>(key, at, member, record).always().req();
}

// (Stage 1215, docs/TDD_1215_A_REACTION_MOVES_NO_DIGEST.md) a list of one number a reaction, cell after cell, to the digest:
// its numbers not nought, each by its cell and its reaction's id. By its place and with the list's length (Stage 181) a
// reaction added to the tables, which no bench runs, moved every digest once a lab had stepped. A save is as it was
template <class T>
Field<SavedLab> by_reaction(Field<SavedLab> f, std::vector<T> SavedLab::*of, bool equilibria) {
	f.put = [put = f.put, of, equilibria](const SavedLab &l, const Ctx &ctx) {
		const std::vector<T> &values = l.*of;
		const size_t rated = l.rated.size(), width = rated + (equilibria ? l.equilibria.size() : 0);
		if (!ctx.digest || width == 0 || values.size() % width != 0) {
			return put(l, ctx);
		}
		json out = json::array();
		for (size_t k = 0; k < values.size(); ++k) {
			uint64_t u = 0;
			static_assert(sizeof(T) == sizeof u);
			std::memcpy(&u, &values[k], sizeof u);
			if (values[k] != T{}) { // (a remainder of -0 is nought too: a reaction that has nothing to run leaves one)
				const size_t r = k % width;
				out.push_back({ k / width, r < rated ? l.rated[r] : l.equilibria[r - rated], u });
			}
		}
		return out;
	};
	return f;
}

Record<SavedLab> make_saved_record() {
	using L = SavedLab;
	std::vector<Field<L>> f;
	f.push_back(custom<L>(
		"format", {}, schema::STRING, nullptr, [](const L &, const Ctx &ctx) { return json(ctx.format == 1 ? "chem-save/1" : "chem-save/2"); },
		[](const json &, L &, const Ctx &) { return true; }));
	f.push_back(custom<L>(
		"build", {}, schema::STRING, nullptr, [](const L &, const Ctx &) { return json(build_name()); }, [](const json &, L &, const Ctx &) { return true; }));
	f.push_back(plain<L>("step", &L::step, "step", schema::UNSIGNED).always().req());
	f.push_back(whole<L>("ticks", &L::ticks, "ticks")
			.when([](const L &l) { return l.ticks != static_cast<int64_t>(l.step) * chem::STEP_TICKS; })
			.since(115)
			.absent([](L &l) { l.ticks = static_cast<int64_t>(l.step) * chem::STEP_TICKS; }));
	// its species (chem-save/1: how many of the tables' first; /2: their ids, in order) and its reactions, by id
	f.push_back(custom<L>(
		"species", { "species", "species_ids" }, schema::ARRAY, nullptr,
		[](const L &l, const Ctx &ctx) { return ctx.format == 1 ? json(l.species) : json(l.species_ids); },
		[](const json &j, L &l, const Ctx &) {
			if (j.is_number_integer()) {
				l.species = j.get<int>();
				return true;
			}
			if (!j.is_array()) {
				return false;
			}
			for (const json &id : j) {
				if (!id.is_string()) {
					return false;
				}
				l.species_ids.push_back(id.get<std::string>());
			}
			l.species = static_cast<int>(l.species_ids.size());
			return true;
		})
			.req()
			.refused_as("the save's species are not ids"));
	f.push_back(object<L>("reactions", { plain<L>("rated", &L::rated, "rated", schema::ARRAY), plain<L>("equilibria", &L::equilibria, "equilibria", schema::ARRAY) })
			.always()
			.req()
			.since(177)
			.refused_as("the save's reactions are not ids"));
	f.push_back(text<L>("tables", &L::tables, "tables").always().since(177).not_digested());
	// (Stage 1225, MODELS.md §6) the model it was made on, written where it is not the official (so a save on the
	// official is the same, byte for byte, as before): its engine, id, version and hash. A save without: the official
	f.push_back(object<L>("model", { text<L>("engine", &L::model_engine, "model_engine"), text<L>("id", &L::model_id, "model_id"), text<L>("version", &L::model_version, "model_version"),
										 text<L>("hash", &L::model_hash, "model_hash") })
			.when([](const L &l) { return !l.model_id.empty(); })
			.since(1225)
			.not_digested()
			.refused_as("the save's model is not {engine, id, version, hash}"));
	f.push_back(records<SavedCell>("cells", &L::cells, "cells", cell_record));
	f.push_back(records<chem::Edge>("edges", &L::edges, "edges", edge_record));
	// (Stage 591) each wall face's knots as the world reads them: [edge, [[share, kelvin]...], [[species, [share...]]...]]
	// (set from the lab's saved walls before each step; kept here for a step that goes on from a save mid-way, where they
	// are refused as its conductances are: not digested, the walls they are read from are)
	f.push_back(custom<L>(
		"face_knots", {}, schema::ARRAY, [](const L &l) { return !l.face_knots.empty(); },
		[](const L &l, const Ctx &) {
			json out = json::array();
			for (const auto &[edge, k] : l.face_knots) {
				json knots = json::array(), lies = json::array();
				for (const chem::FaceKnot &kn : k.knots) {
					knots.push_back(json::array({ bits(kn.share), bits(kn.kelvin) }));
				}
				for (const auto &[species, shares] : k.lies) {
					json row = json::array();
					for (const double q : shares) {
						row.push_back(bits(q));
					}
					lies.push_back(json::array({ species, row }));
				}
				out.push_back(json::array({ edge, knots, lies }));
			}
			return out;
		},
		[](const json &j, L &l, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &e : j) {
				if (!e.is_array() || e.size() != 3 || !e.at(0).is_number_integer() || !e.at(1).is_array() || !e.at(2).is_array()) {
					return false;
				}
				chem::FaceKnots k;
				for (const json &kn : e.at(1)) {
					chem::FaceKnot one;
					if (!kn.is_array() || kn.size() != 2 || !from_bits(kn.at(0), one.share) || !from_bits(kn.at(1), one.kelvin)) {
						return false;
					}
					k.knots.push_back(one);
				}
				for (const json &row : e.at(2)) {
					if (!row.is_array() || row.size() != 2 || !row.at(0).is_number_integer() || !row.at(1).is_array()) {
						return false;
					}
					std::vector<double> shares;
					for (const json &q : row.at(1)) {
						double v = 0.0;
						if (!from_bits(q, v)) {
							return false;
						}
						shares.push_back(v);
					}
					k.lies.emplace_back(row.at(0).get<int32_t>(), std::move(shares));
				}
				l.face_knots.emplace_back(e.at(0).get<int32_t>(), std::move(k));
			}
			return true;
		}));
	f.back().since(591).not_digested();
	f.push_back(some<L>("remainders",
		{ nums<L>("heat", &L::heat, "heat").always().req(), by_reaction(nums<L>("reaction", &L::reaction, "reaction"), &L::reaction, false).always().req(),
			by_reaction(nums<L>("nucleation", &L::nucleation, "nucleation"), &L::nucleation, false).always().req(),
			nums<L>("work", &L::work, "work"),
			// (Stage 202) the bubbles' stirring the next step's surfaces read (Stage 92): written where any cell bubbles
			nums<L>("bubbling", &L::bubbling, "bubbling")
				.when([](const L &l) { return std::any_of(l.bubbling.begin(), l.bubbling.end(), [](double b) { return b != 0.0; }); })
				.since(202),
			// (Stage 441) the sealed vessels sized as they stand (Simulation::sized_tops): written where any is
			plain<L>("sized", &L::sized, "sized", schema::ARRAY).when([](const L &l) { return !l.sized.empty(); }).since(441),
			custom<L>(
				"carried", { "carried" }, schema::ARRAY, [](const L &l) { return !l.carried.empty(); },
				[](const L &l, const Ctx &) {
					json out = json::array();
					for (const auto &[key, rest] : l.carried) {
						out.push_back({ key, bits(rest) });
					}
					return out;
				},
				[](const json &j, L &l, const Ctx &) {
					if (!j.is_array()) {
						return false;
					}
					for (const json &c : j) {
						double rest = 0.0;
						if (!c.is_array() || c.size() != 2 || !c.at(0).is_number_unsigned() || !from_bits(c.at(1), rest)) {
							return false;
						}
						l.carried.emplace_back(c.at(0).get<uint64_t>(), rest);
					}
					return true;
				})
				.since(116) })
			.always()
			.req());
	f.push_back(custom<L>(
			"profiles", { "profiles" }, schema::ARRAY, [](const L &l) { return !l.profiles.empty(); },
			[](const L &l, const Ctx &) {
				json out = json::array();
				for (const L::Profile &f : l.profiles) {
					json a = json::array();
					for (const double x : f.a) {
						a.push_back(bits(x));
					}
					out.push_back({ f.cell, f.species, bits(f.field), bits(f.gradient), bits(f.sb), bits(f.h), std::move(a) });
				}
				return out;
			},
			[](const json &j, L &l, const Ctx &) {
				if (!j.is_array()) {
					return false;
				}
				for (const json &f : j) {
					if (!f.is_array() || f.size() != 7 || !f.at(0).is_number_integer() || !f.at(1).is_number_integer() || !f.at(6).is_array() ||
							f.at(6).size() > static_cast<size_t>(chem::sediment::MOST_GALERKIN)) { // (Stage 1041: N by its bound, to 32)
						return false;
					}
					L::Profile profile{ f.at(0).get<int32_t>(), f.at(1).get<int32_t>(), 0.0, 0.0, 0.0, 0.0, {} };
					if (!from_bits(f.at(2), profile.field) || !from_bits(f.at(3), profile.gradient) || !from_bits(f.at(4), profile.sb) || !from_bits(f.at(5), profile.h) || !(profile.h > 0.0)) {
						return false;
					}
					for (const json &x : f.at(6)) {
						double a = 0.0;
						if (!from_bits(x, a)) {
							return false;
						}
						profile.a.push_back(a);
					}
					l.profiles.push_back(std::move(profile));
				}
				return true;
			})
			.since(1041));
	// (Stage 1041) Stage 546's fronts, its 512-part grid's shares, gone with it: never written, read past (an older save
	// loads, its column's profiles made again from its cells, uniform from its last mixing where it held a front)
	f.push_back(custom<L>(
			"fronts", { "fronts" }, schema::ARRAY, [](const L &) { return false; }, [](const L &, const Ctx &) { return json::array(); },
			[](const json &j, L &, const Ctx &) { return j.is_array(); })
			.since(546));
	f.push_back(object<L>("flows",
		{ plain<L>("energy", IN(flows.energy), schema::ARRAY), nums<L>("grams", IN(flows.grams)), by_reaction(plain<L>("extent", IN(extent), schema::ARRAY), &L::extent, true),
			plain<L>("reactions", IN(flows.reactions), schema::UNSIGNED).not_digested() })
			.when([](const L &l) { return !l.flows.energy.empty(); })
			.since(69)
			.refused_as("the save's flows are not flows"));
	// (Stage 233) the seconds of the step that made them, what a rate read from them divides by (a save from before: none,
	// the step's length set); not digested: the steps' lengths the journal gives decide it
	f.push_back(num<L>("flows_seconds", IN(flows.seconds)).when([](const L &l) { return !l.flows.energy.empty() && l.flows.seconds > 0.0; }).since(233).not_digested());
	for (Field<L> &x : f) { // (Stage 181) the save's own head is not the lab's state: its format, its build, its tables
		if (std::strcmp(x.key, "format") == 0 || std::strcmp(x.key, "build") == 0 || std::strcmp(x.key, "species") == 0 || std::strcmp(x.key, "reactions") == 0) {
			x.not_digested();
		}
	}
	return Record<L>("save", std::move(f));
}

// ------------------------------------------------------------- the bench's moments (§13.4, §13.5, Stage 54)

// a moment's time on the clock beside its step, where it is not the step's whole sixtieths (Stage 115)
template <class S>
Field<S> ticks_beside(int64_t S::*ticks, int64_t S::*step) {
	return whole<S>("ticks", ticks, "ticks")
		.when([ticks, step](const S &x) { return x.*ticks != x.*step * chem::STEP_TICKS; })
		.since(115)
		.absent([ticks, step](S &x) { x.*ticks = x.*step * chem::STEP_TICKS; });
}

Record<Event> make_event_record() {
	return unread<Event>("event", { whole<Event>("step", &Event::step, "step").always().req(), text<Event>("what", &Event::what, "what").always().req(),
		text<Event>("item", &Event::item, "item").always().req(), ticks_beside<Event>(&Event::ticks, &Event::step) });
}

Record<Notice> make_notice_record() {
	return unread<Notice>("notice", { whole<Notice>("step", &Notice::step, "step").always().req(),
		word<Notice>("level", &Notice::level, "level", level_name, level_of).always().req().refused_as("the save holds a notice of no level"),
		text<Notice>("item", &Notice::item, "item").always().req(), text<Notice>("says", &Notice::says, "says").always().req(), ticks_beside<Notice>(&Notice::ticks, &Notice::step) });
}

// (Stage 1027) whose sample an entry read: written where it says (an empty name: nothing in the instrument)
Field<NoteEntry> sample_of() {
	Field<NoteEntry> f;
	f.key = "of";
	f.members = { "of" };
	f.present = [](const NoteEntry &e) { return e.of.has_value(); };
	f.shape.name = "of";
	f.shape.types = schema::STRING;
	f.put = [](const NoteEntry &e, const Ctx &) { return json(*e.of); };
	f.get = [](const json &j, NoteEntry &e, const Ctx &) {
		if (!j.is_string()) {
			return false;
		}
		e.of = j.get<std::string>();
		return true;
	};
	return f.since(1027);
}

Record<NoteEntry> make_page_record() {
	using N = NoteEntry;
	return unread<N>("notebook's page",
		{ whole<N>("step", &N::step, "step").always().req(), text<N>("label", &N::label, "label").always().req(), text<N>("item", IN(quantity.item)).always().req(),
			text<N>("what", IN(quantity.what)).always().req(), text<N>("measure", IN(quantity.measure)).always().req(), num<N>("value", &N::value, "value").always().req(),
			text<N>("unit", &N::unit, "unit").always().req(), truth<N>("instrument", &N::instrument, "instrument").always().req(), ticks_beside<N>(&N::ticks, &N::step), sample_of() });
}

Record<NoteLogger> make_logger_record() {
	using N = NoteLogger;
	return unread<N>("notebook's logger",
		{ text<N>("label", &N::label, "label").always().req(), text<N>("item", IN(quantity.item)).always().req(), text<N>("what", IN(quantity.what)).always().req(),
			text<N>("measure", IN(quantity.measure)).always().req(), num<N>("every", &N::every_s, "every_s").always().req(), time<N>("next", &N::next, "next").always().req() });
}

Record<Binned> make_binned_record() {
	return Record<Binned>("trash's element", { text<Binned>("id", &Binned::id, "id").always().req(), truth<Binned>("part", &Binned::part, "part").always().req(),
		tuple<Binned>("at", { whole<Binned>("col", &Binned::col, "col"), whole<Binned>("row", &Binned::row, "row") }).always().req() });
}

Record<GoalTerm> make_term_record() {
	using T = GoalTerm;
	const auto two = [](const T &t) { return t.comparison.op == Comparison::Between || t.comparison.op == Comparison::Outside; };
	return unread<T>("goal's term",
		{ object<T>("quantity", { text<T>("what", IN(quantity.what)), text<T>("measure", IN(quantity.measure)), text<T>("item", IN(quantity.item)).when([](const T &t) { return !t.quantity.item.empty(); }).since(1840) }).always().req(),
			word<T>("compare", IN(comparison.op), op_name, op_of).always().req(), num<T>("value", IN(comparison.a)).when([two](const T &t) { return !two(t); }),
			tuple<T>("values", { num<T>("a", IN(comparison.a)), num<T>("b", IN(comparison.b)) }).when(two),
			truth<T>("started", &T::started, "started").when([](const T &t) { return t.started; }).since(1227),
			num<T>("from", &T::from, "from").when([](const T &t) { return t.started; }).since(1227),
			num<T>("worst", &T::worst, "worst").when([](const T &t) { return t.worst >= 0.0; }).since(1644),
			num<T>("put", &T::put, "put").when([](const T &t) { return t.put >= 0.0; }).since(1758),
			num<T>("seen", &T::seen, "seen").when([](const T &t) { return t.seen >= 0.0; }).since(1758) });
}

Record<Goal> make_goal_record() {
	return unread<Goal>("goal", { text<Goal>("id", &Goal::id, "id").always().req(), text<Goal>("name", &Goal::name, "name").always().req(), text<Goal>("label", &Goal::label, "label").when([](const Goal &g) { return !g.label.empty(); }).since(1722),
		whole<Goal>("slot", &Goal::slot, "slot").always().req(), truth<Goal>("game", &Goal::game, "game").always().req(),
		list<Goal>("terms", &Goal::terms, "terms", term_record).always().req(), truth<Goal>("met", &Goal::met, "met").always().req(),
		text<Goal>("item", &Goal::item, "item").when([](const Goal &g) { return !g.item.empty(); }).since(1169),
		num<Goal>("for_s", &Goal::for_s, "for_s").when([](const Goal &g) { return g.for_s > 0.0; }).since(1169),
		whole<Goal>("since", &Goal::since, "since").when([](const Goal &g) { return g.for_s > 0.0; }).since(1169),
		text<Goal>("hint", &Goal::hint, "hint").when([](const Goal &g) { return !g.hint.empty(); }).since(1209),
		truth<Goal>("spoilt", &Goal::spoilt, "spoilt").when([](const Goal &g) { return g.spoilt; }).since(1209),
		truth<Goal>("kept", &Goal::kept, "kept").when([](const Goal &g) { return g.kept; }).since(1802),
		truth<Goal>("reached", &Goal::reached, "reached").when([](const Goal &g) { return g.reached; }).since(1802),
		text<Goal>("after", &Goal::after, "after").when([](const Goal &g) { return !g.after.empty(); }).since(1829),
		object<Goal>("sort", { text<Goal>("place", IN(sort.place)), plain<Goal>("of", IN(sort.of), schema::ARRAY), plain<Goal>("right", IN(sort.right), schema::ARRAY), num<Goal>("left", IN(sort.left)),
			nums<Goal>("first", IN(sort.first)), truth<Goal>("judged", IN(sort.judged)), plain<Goal>("in", IN(sort.in), schema::ARRAY), plain<Goal>("few", IN(sort.few), schema::ARRAY).when([](const Goal &g) { return !g.sort.few.empty(); }).since(1837) }).when([](const Goal &g) { return !g.sort.place.empty(); }).since(1825),
		text<Goal>("shown", &Goal::shown, "shown").when([](const Goal &g) { return g.shown != "bar"; }).since(1513),
		derived<Goal>({ "progress", "shares" }, "(Stage 1227) how near it is and (Stage 1814) each term's share of it, worked out again from its terms' readings each step and after a load"),
		// (Stage 1644) lost for good, and the lab's words for why: both made again every step by detect_goals from the
		// terms' own `worst`, which IS saved -- a loaded bench remembers what reached the person and says so again
		derived<Goal>({ "lost", "lost_says", "open_says" }, "(Stage 1644) made again each step from the terms' worst readings, which are saved (Stage 1825: or from a sort's own judgement, saved)") });
}

// ------------------------------------------------------------- the bench (GAME_SPEC §13)

#define LAB(m) &Lab::Impl::m, #m

Record<SavedTrial> make_trial_record() {
	using T = SavedTrial;
	return Record<T>("controller's trial",
		{ text<T>("part", &T::part, "part").always().req(), plain<T>("copies", &T::copies, "copies", schema::ARRAY).always().req(), nums<T>("t", &T::t, "t").always().req(),
			nums<T>("r", &T::r, "r").always().req(), num<T>("distance", &T::distance, "distance").always().req(),
			tuple<T>("basis", { num<T>("g", &T::basis_g, "basis_g"), num<T>("cp", &T::basis_cp, "basis_cp"), whole<T>("has", &T::basis_has, "basis_has") }).always().req(),
			truth<T>("again", &T::again, "again").always().req() });
}

Record<SavedSupply> make_supply_record() {
	using S = SavedSupply;
	return Record<S>("supply", { text<S>("id", &S::id, "id").always().req(), whole<S>("copies", &S::copies, "copies").always().req(),
		plain<S>("bench", &S::bench, "bench", schema::OBJECT).always().req(), whole<S>("stock", &S::stock, "stock").when([](const S &s) { return s.stock >= 0; }) });
}

Record<SavedTubing> make_tubing_record() {
	using T = SavedTubing;
	std::vector<Field<T>> f;
	f.push_back(text<T>("id", IN(tubing.id)).always().req().not_digested());
	f.push_back(custom<T>(
		"path", { "tubing.points" }, schema::ARRAY, nullptr,
		[](const T &t, const Ctx &) {
			json points = json::array();
			for (const tubing::Point &p : t.tubing.points) {
				points.push_back({ bits(p.x), bits(p.z) });
			}
			return points;
		},
		[](const json &j, T &t, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &p : j) {
				tubing::Point at;
				if (!p.is_array() || p.size() != 2 || !from_bits(p.at(0), at.x) || !from_bits(p.at(1), at.z)) {
					return false;
				}
				t.tubing.points.push_back(at);
			}
			return true;
		}).req());
	f.push_back(num<T>("bend", &T::bend, "bend").always().req());
	f.push_back(num<T>("bore", &T::bore, "bore").always().req());
	f.push_back(plain<T>("cells", &T::cells, "cells", schema::ARRAY).always().req());
	f.push_back(plain<T>("runs", &T::runs, "runs", schema::ARRAY).always().req());
	f.push_back(tuple<T>("ends", { plain<T>("a", &T::end_a, "end_a", schema::INTEGER), plain<T>("b", &T::end_b, "end_b", schema::INTEGER) }).always().req());
	f.push_back(truth<T>("off", IN(tubing.off)).always().req());
	f.push_back(whole<T>("layer", IN(tubing.layer)).always().req());
	f.push_back(tuple<T>("flex", { whole<T>("from", IN(tubing.from)), whole<T>("to", IN(tubing.to)) }).always().since(98));
	f.push_back(tuple<T>("in", { whole<T>("a", IN(tubing.a.item)), whole<T>("b", IN(tubing.b.item)) }).always().req());
	f.push_back(tuple<T>("ports", { num<T>("a", IN(tubing.a.port)), num<T>("b", IN(tubing.b.port)) }).always().req());
	f.push_back(tuple<T>("rims", { num<T>("a", IN(tubing.a.rim)), num<T>("b", IN(tubing.b.rim)) }).always().req());
	f.push_back(truth<T>("gel", &T::gel, "gel").since(110));
	f.push_back(truth<T>("stem", IN(tubing.stem)).since(100));
	f.push_back(tuple<T>("closed", { truth<T>("a", IN(tubing.closed_a)), truth<T>("b", IN(tubing.closed_b)) })
			.when([](const T &t) { return t.tubing.closed_a || t.tubing.closed_b; })
			.since(102));
	f.push_back(derived<T>({ "tubing.tube" }, "its tube in the world: adopted again from its cells and edges as a lab loads (Stage 97)"));
	return Record<T>("tubing", std::move(f));
}

const Record<SavedTrial> &trial_record() {
	static const Record<SavedTrial> record = make_trial_record();
	return record;
}
const Record<SavedSupply> &supply_record() {
	static const Record<SavedSupply> record = make_supply_record();
	return record;
}
const Record<SavedTubing> &tubing_record() {
	static const Record<SavedTubing> record = make_tubing_record();
	return record;
}

// a list kept to be made once the world is (`what` in the staging), each as its record has it
template <class T>
Field<Lab::Impl> staged(const char *key, std::vector<T> Staging::*what, const Record<T> &(*record)(), std::function<std::vector<T>(const Lab::Impl &)> of,
	std::function<bool(const Lab::Impl &)> present) {
	return custom<Lab::Impl>(
		key, { key }, schema::ARRAY, std::move(present),
		[of = std::move(of), record](const Lab::Impl &m, const Ctx &ctx) {
			json out = json::array();
			for (const T &x : of(m)) {
				json o = json::object();
				record().write(x, o, ctx);
				out.push_back(std::move(o));
			}
			return out;
		},
		[what, record](const json &j, Lab::Impl &, const Ctx &ctx) {
			if (!j.is_array() || ctx.stage == nullptr) {
				return false;
			}
			for (const json &o : j) {
				T x;
				std::string why;
				if (!o.is_object() || !record().read(o, x, ctx, why)) {
					return false;
				}
				(ctx.stage->*what).push_back(std::move(x));
			}
			return true;
		});
}

// a ledger's totals (C9): its atoms of each element (the table's places), its exact mass, its charge and energy
json totals_json(const chem::Totals &t) {
	return { { "atoms", t.atoms }, { "mass", { t.mass.hi, t.mass.lo } }, { "charge", t.charge }, { "energy", t.energy } };
}
bool totals_from(const json &j, chem::Totals &t) {
	try {
		const auto atoms = j.at("atoms").get<std::vector<int64_t>>();
		if (atoms.size() != t.atoms.size() || !j.at("mass").is_array() || j.at("mass").size() != 2) {
			return false;
		}
		std::copy(atoms.begin(), atoms.end(), t.atoms.begin());
		t.mass.hi = j.at("mass").at(0).get<int64_t>();
		t.mass.lo = j.at("mass").at(1).get<int64_t>();
		t.charge = j.at("charge").get<int64_t>();
		t.energy = j.at("energy").get<int64_t>();
	} catch (const std::exception &) {
		return false;
	}
	return true;
}

// (Stage 181) the parts that signal: a circuit is where parts are kept, as where things stand, not the lab's state
std::vector<Part> signalling(const std::vector<Part> &parts) {
	std::vector<Part> out;
	for (const Part &p : parts) {
		if (p.kind != PartKind::Circuit) {
			out.push_back(p);
		}
	}
	return out;
}

// (Stage 181) records of a list, each written with the context (the digest's: only what it reads)
template <class T>
json records_of(const std::vector<T> &list, const Record<T> &record, const Ctx &ctx) {
	json out = json::array();
	for (const T &x : list) {
		json o = json::object();
		record.write(x, o, ctx);
		out.push_back(std::move(o));
	}
	return out;
}

Record<Lab::Impl> make_bench_record() {
	using M = Lab::Impl;
	std::vector<Field<M>> f;
	f.push_back(tuple<M>("grid", { whole<M>("cols", LAB(cols)), whole<M>("rows", LAB(rows)) }).always().req().not_digested());
	f.push_back(truth<M>("mid_step", LAB(mid_step)).always().req());
	f.push_back(custom<M>(
		"guide", { "guide" }, schema::INTEGER, [](const M &m) { return m.guide != chem::STEP_TICKS; }, [](const M &m, const Ctx &) { return json(m.guide); },
		[](const json &j, M &m, const Ctx &) {
			if (!j.is_number_integer()) {
				return false;
			}
			m.guide = std::clamp(j.get<int64_t>(), GUIDE_LEAST, GUIDE_MOST);
			return true;
		}).since(117));
	f.back().absent([](M &m) { m.guide = chem::STEP_TICKS; });
	// (Stage 404) a watched run's last step: its watches, what they read before it, its length (Lab::Impl::run_for)
	f.push_back(custom<M>(
		"watched", { "last_watch" }, schema::OBJECT, [](const M &m) { return !m.last_watch.until.empty(); },
		[](const M &m, const Ctx &) {
			json until = json::array(), before = json::array();
			for (const Watch &w : m.last_watch.until) {
				until.push_back({ w.quantity.item, w.quantity.what, w.quantity.measure, static_cast<int>(w.comparison.op), bits(w.comparison.a), bits(w.comparison.b) });
			}
			for (const double v : m.last_watch.before) {
				before.push_back(bits(v));
			}
			return json{ { "until", until }, { "before", before }, { "h", m.last_watch.h } };
		},
		[](const json &j, M &m, const Ctx &) {
			if (!j.is_object() || !j.contains("until") || !j.at("until").is_array() || !j.contains("before") || !j.at("before").is_array() || !j.contains("h") ||
					!j.at("h").is_number_integer()) {
				return false;
			}
			M::LastWatch w;
			for (const json &e : j.at("until")) {
				Watch x;
				if (!e.is_array() || e.size() != 6 || !e.at(0).is_string() || !e.at(1).is_string() || !e.at(2).is_string() || !e.at(3).is_number_integer() ||
						!from_bits(e.at(4), x.comparison.a) || !from_bits(e.at(5), x.comparison.b)) {
					return false;
				}
				x.quantity = Quantity{ e.at(0).get<std::string>(), e.at(1).get<std::string>(), e.at(2).get<std::string>() };
				x.comparison.op = static_cast<Comparison::Op>(e.at(3).get<int>());
				w.until.push_back(std::move(x));
			}
			for (const json &e : j.at("before")) {
				double v = 0.0;
				if (!from_bits(e, v)) {
					return false;
				}
				w.before.push_back(v);
			}
			w.h = j.at("h").get<int64_t>();
			m.last_watch = std::move(w);
			return true;
		}).since(404));
	f.back().absent([](M &m) { m.last_watch = M::LastWatch{}; });
	f.push_back(ref<M>("air", LAB(air)).always().req());
	f.push_back(ref<M>("room", LAB(room)).always().req());
	f.push_back(custom<M>(
		"room_pa", { "world.room_pressure" }, schema::STRING, [](const M &m) { return m.world().room_pressure() != P_ATMOSPHERE; },
		[](const M &m, const Ctx &ctx) { return ctx.exact ? json(bits(m.world().room_pressure())) : json(m.world().room_pressure()); },
		[](const json &j, M &, const Ctx &ctx) {
			double pa = 0.0;
			if (ctx.stage == nullptr || !from_bits(j, pa)) {
				return false;
			}
			ctx.stage->room_pa = pa;
			return true;
		}).since(101));
	f.push_back(ref<M>("mains", LAB(mains)).always());
	const auto readings = [](const M &m) { return m.instruments || m.seed != 0; };
	f.push_back(custom<M>(
		"readings", { "instruments" }, schema::STRING, readings, [](const M &m, const Ctx &) { return json(m.instruments ? "instruments" : "truth"); },
		[](const json &j, M &m, const Ctx &) {
			m.instruments = j.is_string() && j.get<std::string>() == "instruments";
			return j.is_string();
		}).since(50));
	f.push_back(whole<M>("seed", LAB(seed)).when(readings).since(50));
	// (Stage 1367, GAME_SPEC §13.24) a puzzle's bench hiding what its reactions form: a bench without saves as before
	f.push_back(truth<M>("products_hidden", LAB(products_hidden)).when([](const M &m) { return m.products_hidden; }).since(1367).not_digested());
	// (Stage 340) the hand's count of amounts, its misses' key: a lab without one saves as before
	f.push_back(whole<M>("hands", LAB(hands)).when([](const M &m) { return m.hands != 0; }).since(340));
	// (Stage 1220, GAME_SPEC §13.24) the person at the bench: their lungs' health and the level each bar has spoken at
	// (the room's own is the air's, worked out again each step). A bench where nothing was breathed saves as before
	f.push_back(num<M>("lungs", LAB(lungs)).when([](const M &m) { return m.lungs != 1.0; }).since(1220));
	f.push_back(whole<M>("lungs_said", LAB(lungs_said)).when([](const M &m) { return m.lungs_said != 0; }).since(1220));
	f.push_back(whole<M>("room_said", LAB(room_said)).when([](const M &m) { return m.room_said != 0; }).since(1220));
	// (Stage 1550, GAME_SPEC §13.24) the person's other three bars and what they wear. Saved as bar_* because `hands`
	// is already the hand's count of amounts (Stage 340). A bench where nobody was hurt and nothing worn saves as
	// before, so every save made until now reads unchanged.
	f.push_back(num<M>("bar_eyes", LAB(eyes_bar)).when([](const M &m) { return m.eyes_bar != 1.0; }).since(1550));
	f.push_back(num<M>("bar_body", LAB(body_bar)).when([](const M &m) { return m.body_bar != 1.0; }).since(1550));
	f.push_back(num<M>("bar_hands", LAB(hands_bar)).when([](const M &m) { return m.hands_bar != 1.0; }).since(1550));
	f.push_back(num<M>("bar_caution", LAB(caution_bar)).when([](const M &m) { return m.caution_bar != 1.0; }).since(1874));
	f.push_back(whole<M>("eyes_said", LAB(eyes_said)).when([](const M &m) { return m.eyes_said != 0; }).since(1550));
	f.push_back(whole<M>("body_said", LAB(body_said)).when([](const M &m) { return m.body_said != 0; }).since(1550));
	f.push_back(whole<M>("hands_said", LAB(hands_said)).when([](const M &m) { return m.hands_said != 0; }).since(1550));
	f.push_back(custom<M>(
			"worn", { "worn" }, schema::ARRAY, [](const M &m) { return !m.worn.empty(); },
			[](const M &m, const Ctx &) {
				json out = json::array();
				for (const std::string &g : m.worn) { // (a set: in its own order, so two equal labs save alike)
					out.push_back(g);
				}
				return out;
			},
			[](const json &j, M &m, const Ctx &) {
				if (!j.is_array()) {
					return false;
				}
				m.worn.clear();
				for (const json &g : j) {
					if (!g.is_string()) {
						return false;
					}
					m.worn.insert(g.get<std::string>());
				}
				return true;
			})
					.since(1550));
	// (Stage 1550) and what the bench OFFERS to wear, or a loaded lab could take its goggles off and never put them on
	// again
	f.push_back(custom<M>(
			"gear", { "gear" }, schema::ARRAY, [](const M &m) { return !m.gear.empty(); },
			[](const M &m, const Ctx &) {
				json out = json::array();
				for (const std::string &g : m.gear) {
					out.push_back(g);
				}
				return out;
			},
			[](const json &j, M &m, const Ctx &) {
				if (!j.is_array()) {
					return false;
				}
				m.gear.clear();
				for (const json &g : j) {
					if (!g.is_string()) {
						return false;
					}
					m.gear.insert(g.get<std::string>());
				}
				return true;
			})
					.since(1550));
	f.push_back(knobs_field<M>().since(269)); // (Stage 269, GAME_SPEC §13.19) the bench's knobs: a lab with none saves as before
	// (Stage 360, GAME_SPEC §13.19) the bench's areas, in their order (the later over one it overlaps): a lab with none
	// saves as before
	f.push_back(custom<M>(
		"areas", { "areas" }, schema::ARRAY, [](const M &m) { return !m.areas.empty(); },
		[](const M &m, const Ctx &) {
			json out = json::array();
			for (const M::Area &a : m.areas) {
				json one{ { "at", { a.col, a.row } }, { "size", { a.w, a.h } } };
				if (!a.knobs.empty()) {
					one["knobs"] = knobs::to_json(a.knobs);
				}
				out.push_back(std::move(one));
			}
			return out;
		},
		[](const json &j, M &m, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			m.areas.clear();
			for (const json &one : j) {
				M::Area a;
				if (!one.is_object() || !one.contains("at") || !one.contains("size")) {
					return false;
				}
				a.col = one.at("at").at(0).get<int>();
				a.row = one.at("at").at(1).get<int>();
				a.w = one.at("size").at(0).get<int>();
				a.h = one.at("size").at(1).get<int>();
				std::string why;
				if (one.contains("knobs") && !knobs::read(one.at("knobs"), a.knobs, why)) {
					return false;
				}
				m.areas.push_back(std::move(a));
			}
			return true;
		})
			.refused_as("the save's areas are not rectangles of squares with data/knobs.json's knobs")
			.since(360));
	// (Stage 386, GAME_SPEC §7 "Instant and inert reactions") each reaction's law where a person set it, by its id: a lab
	// with none saves as before
	f.push_back(custom<M>(
		"laws", { "laws" }, schema::OBJECT, [](const M &m) { return !m.laws.empty(); },
		[](const M &m, const Ctx &) {
			json out = json::object();
			for (const auto &[id, law] : m.laws) {
				out[id] = Lab::Impl::law_name(law);
			}
			return out;
		},
		[](const json &j, M &m, const Ctx &ctx) {
			if (!j.is_object()) {
				return false;
			}
			m.laws.clear();
			for (auto it = j.begin(); it != j.end(); ++it) {
				const std::optional<Lab::Impl::Law> law = it->is_string() ? Lab::Impl::law_of(it->get<std::string>()) : std::nullopt;
				const bool known = std::any_of(m.opened_reactions.begin(), m.opened_reactions.end(), [&](const Reaction &r) { return r.id() == it.key(); });
				if (!law || (!known && ctx.stage == nullptr)) {
					return false;
				}
				if (!known) { // (Stage 544)
					ctx.stage->laws_lost.push_back(it.key());
					continue;
				}
				m.laws[it.key()] = *law;
			}
			return true;
		})
			.refused_as("the save's laws are not reactions, each \"rated\", \"instant\" or \"inert\"")
			.since(386));
	// (Stage 214, GAME_SPEC §13.10) a file's limits: the screen's change only what is shown, not digested; `sensing`
	// changes what parts read, digested
	f.push_back(custom<M>(
		"limits", { "limits" }, schema::OBJECT,
		[](const M &m) {
			Limits shown = m.limits;
			shown.sensing = false;
			return !shown.none();
		},
		[](const M &m, const Ctx &) {
			json j = limits_json(m.limits);
			j.erase("sensing");
			return j;
		},
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			const bool sensing = m.limits.sensing;
			if (!limits_from(j, m.limits, why)) {
				return false;
			}
			m.limits.sensing = sensing;
			return true;
		}).since(214).not_digested());
	f.push_back(custom<M>(
		"sensing", { "limits.sensing" }, schema::STRING, [](const M &m) { return m.limits.sensing; }, [](const M &, const Ctx &) { return json("instruments"); },
		[](const json &j, M &m, const Ctx &) {
			m.limits.sensing = j == "instruments";
			return j.is_string();
		}).since(214));
	// (Stage 1170, R-LESSON-2) a secret bench solved: written once it is
	f.push_back(truth<M>("solved", LAB(secret_solved)).when([](const M &m) { return m.secret_solved; }).since(1170).not_digested());
	// (Stage 1644) the bench was once solved, whatever a later loss unmeets: read where a lost safety goal is worded,
	// so a solved player is never told to start the puzzle again. Written once it is true, and never cleared.
	f.push_back(truth<M>("solved_once", LAB(solved_once)).when([](const M &m) { return m.solved_once; }).since(1644).not_digested());
	f.push_back(object<M>("notebook", { list<M>("pages", LAB(notebook), page_record), list<M>("loggers", LAB(loggers), logger_record) })
			.when([](const M &m) { return !m.notebook.empty() || !m.loggers.empty(); })
			.since(54)
			.not_digested());
	f.push_back(list<M>("items", LAB(items), item_record).always().req());
	// (Stage 265, GAME_SPEC §11 The floor and its puddles) the floor's puddles, and the merges the screen draws still: a
	// lab in which nothing reached the floor saves as before
	f.push_back(list<M>("puddles", LAB(puddles), puddle_record).when([](const M &m) { return !m.puddles.empty(); }).since(265));
	f.push_back(list<M>("merges", LAB(merges), merge_record).when([](const M &m) { return !m.merges.empty(); }).since(265).not_digested());
	f.push_back(list<M>("events", LAB(events), event_record).always().req().not_digested());
	f.push_back(custom<M>(
		"signals", { "parts", "wires", "rigs", "controls", "made" }, schema::OBJECT, nullptr, [](const M &m, const Ctx &ctx) {
			if (ctx.digest) { // (Stage 181) the parts, their wires and rigs: not the controls' log, not the names' count
				return json{ { "parts", records_of(signalling(m.parts), part_record(), ctx) }, { "wires", records_of(m.wires, wire_record(), ctx) }, { "rigs", records_of(m.rigs, rig_record(), ctx) } };
			}
			return m.signals_json(ctx.exact);
		},
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			return m.signals_from(j, why);
		}).since(26));
	f.push_back(custom<M>(
		"trash", { "trash", "binned", "binned_wires", "binned_rigs" }, schema::OBJECT, [](const M &m) { return !m.trash.empty(); },
		[](const M &m, const Ctx &ctx) {
			if (ctx.digest) { // (Stage 181) its elements and its parts as they will be restored
				return json{ { "list", records_of(m.trash, binned_record(), ctx) }, { "parts", records_of(signalling(m.binned), part_record(), ctx) },
					{ "wires", records_of(m.binned_wires, wire_record(), ctx) }, { "rigs", records_of(m.binned_rigs, rig_record(), ctx) } };
			}
			return m.trash_json(ctx.exact);
		},
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			return m.trash_from(j, why);
		}).since(34).refused_as("the save's trash holds what is not in it"));
	f.push_back(staged<SavedTrial>(
		"trials", &Staging::trials, trial_record,
		[](const M &m) {
			std::vector<SavedTrial> out;
			for (const M::Trial &t : m.trials) {
				out.push_back(SavedTrial{ t.part, json::array({ json::parse(t.copies[0]->save()), json::parse(t.copies[1]->save()) }), t.t, t.r, t.distance, t.basis_g, t.basis_cp, t.basis_has, t.again });
			}
			return out;
		},
		[](const M &m) { return !m.trials.empty(); }));
	f.back().since(39).refused_as("the save holds a controller's trial that cannot be read");
	{ // (Stage 181) a trial's copies, to the digest, by their own digests (not their whole saves)
		auto put = f.back().put;
		f.back().put = [put](const M &m, const Ctx &ctx) {
			if (!ctx.digest) {
				return put(m, ctx);
			}
			json out = json::array();
			for (const M::Trial &t : m.trials) {
				SavedTrial s{ t.part, json::array({ t.copies[0]->digest(), t.copies[1]->digest() }), t.t, t.r, t.distance, t.basis_g, t.basis_cp, t.basis_has, t.again };
				json o = json::object();
				trial_record().write(s, o, ctx);
				out.push_back(std::move(o));
			}
			return out;
		};
	}
	// (Stage 300, GAME_SPEC §13.20) a pair's ideal lab: how it was made and its own save (to the digest, its digest),
	// written where there is one
	f.push_back(custom<M>(
		"shadow", { "shadow" }, schema::OBJECT, [](const M &m) { return m.shadow.lab != nullptr; },
		[](const M &m, const Ctx &ctx) {
			return ctx.digest ? json{ { "made", m.shadow.made }, { "digest", m.shadow.lab->digest() } } : json{ { "made", m.shadow.made }, { "save", json::parse(m.shadow.lab->save()) } };
		},
		[](const json &j, M &m, const Ctx &) {
			if (!j.is_object() || !j.contains("save") || !j.contains("made") || !j.at("made").is_object()) {
				return false;
			}
			std::string why;
			m.shadow.lab = Lab::load(j.at("save").dump(), why, m.tables());
			m.shadow.made = j.at("made");
			return m.shadow.lab != nullptr && m.shadow.lab->ideal() == nullptr;
		}).since(300).refused_as("the save holds an ideal lab that cannot be read"));
	f.push_back(derived<M>({ "pair_taken", "pair_given" }, "(Stage 300, D32) the commands an ideal lab was given and its real lab gave it, counted from nought as a pair is made, copied or loaded: not state"));
	f.push_back(derived<M>({ "person_said", "person_said_n" }, "(Stage 1713) the last words about the person's gear at a hazardous hold, and how many were said: for the screen's notice line to tell each once, not state (the notice itself is saved)"));
	f.push_back(derived<M>({ "ideal_refused" }, "(Stage 300) the ideal lab's reason for refusing the last command: for the screen, not state"));
	f.push_back(custom<M>(
		"notices", { "notices", "notices_read", "present", "running", "boiling", "full", "touched", "tray_g", "pressed", "flowing", "water_g", "untested" }, schema::OBJECT | schema::ARRAY, nullptr,
		[](const M &m, const Ctx &ctx) { return m.notices_json(ctx.exact); },
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			return m.notices_from(j, why);
		}).since(28).not_digested());
	f.push_back(custom<M>(
		"goals", { "goals", "goals_made" }, schema::OBJECT, nullptr, [](const M &m, const Ctx &ctx) { return json{ { "list", m.goals_json(ctx.exact) }, { "made", m.goals_made } }; },
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			return j.is_object() && j.contains("list") && j.contains("made") && m.goals_from(j.at("list"), j.at("made").get<int64_t>(), why);
		}).not_digested());
	f.push_back(custom<M>(
		"spoils", { "spoils" }, schema::ARRAY, nullptr, [](const M &m, const Ctx &ctx) { return m.spoils_json(ctx.exact); },
		[](const json &j, M &m, const Ctx &) {
			std::string why;
			return m.spoils_from(j, why);
		}).when([](const M &m) { return !m.spoils.empty(); }).since(1209).not_digested());
	f.push_back(staged<SavedSupply>(
		"supplies", &Staging::supplies, supply_record,
		[](const M &m) {
			std::vector<SavedSupply> out;
			for (const M::Supply &s : m.supplies) {
				out.push_back(SavedSupply{ s.id, s.copies, s.alone, s.stock });
			}
			return out;
		},
		[](const M &m) { return !m.supplies.empty(); }));
	f.back().since(61);
	f.push_back(staged<SavedTubing>(
		"tubings", &Staging::tubings, tubing_record,
		[](const M &m) {
			std::vector<SavedTubing> out;
			for (const M::Tubing &t : m.tubings) {
				const chem::Tube &tube = m.world().tubes()[static_cast<size_t>(t.tube)];
				SavedTubing s{ t, 0.0, tube.bore, {}, {}, tube.end_a.index, tube.end_b.index, tube.gel };
				for (const chem::PathVertex &vertex : tube.path.vertices()) {
					s.bend = std::max(s.bend, vertex.fillet * 100.0);
				}
				for (const CellId c : tube.cells) {
					s.cells.push_back(c.index);
				}
				for (const EdgeId e : tube.runs) {
					s.runs.push_back(e.index);
				}
				out.push_back(std::move(s));
			}
			return out;
		},
		[](const M &m) { return !m.tubings.empty(); }));
	f.back().since(97);
	f.push_back(custom<M>(
		"leads", { "leads" }, schema::ARRAY, [](const M &m) { return !m.leads.empty(); },
		[](const M &m, const Ctx &) {
			json out = json::array();
			for (const M::Lead &l : m.leads) {
				out.push_back({ l.a, l.b });
			}
			return out;
		},
		[](const json &j, M &m, const Ctx &) {
			if (!j.is_array()) {
				return false;
			}
			for (const json &l : j) {
				if (!l.is_array() || l.size() != 2 || !l.at(0).is_string() || !l.at(1).is_string()) {
					return false;
				}
				m.leads.push_back(M::Lead{ l.at(0).get<std::string>(), l.at(1).get<std::string>() });
			}
			return true;
		}).since(110).refused_as("the save's leads are malformed"));
	// (Stage 177) the ledger of the world's boundary (C9, Stage 61): what the world began with, what was supplied to
	// it and what retired from it; a lab that took nothing in and let nothing out saves as before
	f.push_back(custom<M>(
		"ledger", { "genesis", "supplied", "retired" }, schema::OBJECT,
		[](const M &m) { return !(m.supplied == chem::Totals{}) || !(m.retired == chem::Totals{}); },
		[](const M &m, const Ctx &) { return json{ { "genesis", totals_json(m.genesis) }, { "supplied", totals_json(m.supplied) }, { "retired", totals_json(m.retired) } }; },
		[](const json &j, M &m, const Ctx &ctx) {
			if (!j.is_object() || !j.contains("genesis") || !j.contains("supplied") || !j.contains("retired") || !totals_from(j.at("genesis"), m.genesis) ||
					!totals_from(j.at("supplied"), m.supplied) || !totals_from(j.at("retired"), m.retired)) {
				return false;
			}
			if (ctx.stage != nullptr) {
				ctx.stage->ledger = true;
			}
			return true;
		})
			.since(177)
			.refused_as("the save's ledger is not one")
			.not_digested());
	// not saved (D6): what a lab is made of as it loads, the host's settings and measures, and what a step works out
	f.push_back(derived<M>({ "sim" }, "the simulation: made of the save's cells, edges and remainders"));
	f.push_back(derived<M>({ "opened_table", "opened_reactions", "opened_model", "deposits", "deposits_of" }, "the tables the lab is opened on (Stage 148): the caller's, named by the save's ids (Stage 1225: and the model they are of, by its own \"model\")"));
	f.push_back(derived<M>({ "own_table", "own_reactions", "models", "own_laws", "phase_changes", "tested_salts" },
		"(Stage 362) the tables it runs on: those opened on, or their model's, from the bench's model knobs (saved); (Stage 386) each reaction at its law, from K1 and `laws` (saved)"));
	f.push_back(derived<M>({ "check", "unchecked", "cost_lab", "cost_check", "stamp", "trial", "journal" }, "the host's settings and measures, and a copy's own name and role: of the lab object, not of what it holds"));
	f.push_back(derived<M>({ "broken" }, "an invariant failed: the lab takes no more commands; a save of it loads as the state it holds"));
	f.push_back(derived<M>({ "failure", "step_began" }, "(Stage 822) what stopped the lab, where an invariant failed, and where the last step began: for the export and the log, not state"));
	f.push_back(derived<M>({ "untraced", "rang", "step_trace", "stems_busy" }, "the last step's: worked out at each step"));
	f.push_back(derived<M>({ "bath" }, "the lab's bath for isothermal vessels (Stage 271): found again by its cell's name"));
	f.push_back(derived<M>({ "knob_revision", "knobs_were", "knobbed" }, "what the knobs' masks were last resolved for (Stage 269): resolved again at a loaded lab's first step"));
	f.push_back(derived<M>({ "refusal_kept" }, "the last command's reason, where it was refused (Stage 180): for the screen and a replay's reader, not state"));
	f.push_back(derived<M>({ "opened", "arranged", "arranged_made" }, "the bench a lab was opened from, the commands it took before any time passed (Stage 198) and what each made (Stage 220): Lab::bench's, not state; a save holds the lab itself"));
	f.push_back(derived<M>({ "last_taken" }, "the last copy taken out of Supplies: a command's answer to the screen, right after it"));
	f.push_back(derived<M>({ "restored_notices", "restored_tally" }, "what a load hands on to the step after it (the notices' tally)"));
	f.push_back(derived<M>({ "fuels_known", "critical_known" }, "(Stage 770) each spirit's fuel as its liquid's vapour, and the critical flame temperature: worked out once from the tables (caches)"));
	f.push_back(derived<M>({ "sign_quarters", "sign_now" }, "(Stage 1165) the reaction signs' last lab second of extents, summed from each step's flows: a loaded lab's from its first step"));
	f.push_back(derived<M>({ "sign_untold" }, "(Stage 1542) what each sign judged too small last turned, for the view only: a loaded lab starts it empty, and a sign is told once as before"));
	f.push_back(derived<M>({ "sign_total" }, "(Stage 1391) the calculator's whole run of extents, summed from each step's flows since Lab::keep_totals: none in a save or a copy's state"));
	f.push_back(derived<M>({ "read_view", "speciated", "in_water", "above_of", "above_version", "above_edges", "below_of", "shaped_with", "laws_view", "laws_view_of" }, "caches of what the state implies"));
	f.push_back(derived<M>({ "inside_made" }, "(Stage 589) each species' grains' conductivity and its emittance, from the tables: made at the walls' first need"));
	f.push_back(derived<M>({ "stood", "spilled_ml" }, "what the tubings saw stand, and the room's spilt liquid as told: found again as a lab loads (Stage 97)"));
	f.push_back(derived<M>({ "contents_only" }, "(Stage 1041) a view asked for its contents alone, while load_of reads it: false between calls"));
	f.push_back(derived<M>({ "unlit" }, "(Stage 1287) a view asked for a reading that is no colour, while item_view makes it: false between calls"));
	return Record<M>("bench", std::move(f));
}

#undef LAB

#undef IN

} // namespace

const schema::Object &save_format() {
	static const schema::Object format = [] {
		schema::Object o = saved_record().schema();
		o.name = "a save";
		o.doc = "a lab as the game saves it (Stage 177: made from the state's records, docs/TDD_177_DECLARED_STATE.md)";
		schema::Key bench;
		bench.name = "bench";
		bench.types = schema::OBJECT;
		bench.required = true;
		bench.of = &bench_record().schema();
		o.keys.push_back(bench);
		return o;
	}();
	return format;
}

void migrate_save(json &saved, const TableIds &ids) {
	const int count = saved.value("species", 0);
	json species = json::array();
	for (int k = 0; k < count && k < static_cast<int>(ids.species.size()); ++k) {
		species.push_back(ids.species[static_cast<size_t>(k)]);
	}
	saved["species"] = species;
	saved["reactions"] = { { "rated", ids.rated }, { "equilibria", ids.equilibria } };
	saved["format"] = "chem-save/2";
	// (Stage 544) a /1 save does not name its reactions: its lists by them are read only where they are as many as the
	// tables', and begin at nought else (each is under a quantum; they were read a reaction for another)
	const size_t rows = saved.contains("cells") && saved.at("cells").is_array() ? saved.at("cells").size() * ids.rated.size() : 0;
	if (saved.contains("remainders") && saved.at("remainders").is_object()) {
		for (const char *key : { "reaction", "nucleation" }) {
			if (saved["remainders"].contains(key) && saved["remainders"][key].is_array() && saved["remainders"][key].size() != rows) {
				saved["remainders"][key] = json::array();
			}
		}
	}
	if (saved.contains("bench") && saved.at("bench").is_object() && saved.at("bench").contains("notices") && saved.at("bench").at("notices").is_object()) {
		json &notices = saved["bench"]["notices"];
		if (notices.contains("tally") && notices.at("tally").is_array() && notices.at("tally").size() != rows) {
			notices["tally"] = json::array();
		}
	}
	if (saved.contains("bench") && saved.at("bench").contains("items") && saved.at("bench").at("items").is_array()) {
		for (json &item : saved["bench"]["items"]) {
			const auto name = [&item](const char *key, std::span<const char *const> names) {
				if (item.contains(key) && item.at(key).is_number_integer()) {
					const int v = item.at(key).get<int>();
					if (v >= 0 && v < static_cast<int>(names.size())) {
						item[key] = names[static_cast<size_t>(v)];
					}
				}
			};
			name("kind", kind_names());
			name("place", place_names());
		}
	}
}

const Record<Item::Aloft> &aloft_record() {
	static const Record<Item::Aloft> record = make_aloft_record();
	return record;
}
const Record<Item::Stratum::Solid> &stratum_solid_record() {
	static const Record<Item::Stratum::Solid> record = make_stratum_solid_record();
	return record;
}

const Record<StartedSubstance> &started_substance_record() {
	static const Record<StartedSubstance> record = make_started_substance_record();
	return record;
}

const Record<VesselLabel> &vessel_label_record() {
	static const Record<VesselLabel> record = make_vessel_label_record();
	return record;
}
const Record<Item::Stratum> &stratum_record() {
	static const Record<Item::Stratum> record = make_stratum_record();
	return record;
}
const Record<Item::Aloft::Part> &aloft_part_record() {
	static const Record<Item::Aloft::Part> record = make_aloft_part_record();
	return record;
}
const Record<Lab::Impl::Puddle> &puddle_record() {
	static const Record<Lab::Impl::Puddle> record = make_puddle_record();
	return record;
}
const Record<Lab::Impl::PuddleMerge> &merge_record() {
	static const Record<Lab::Impl::PuddleMerge> record = make_merge_record();
	return record;
}
const Record<Item> &item_record() {
	static const Record<Item> record = make_item_record();
	return record;
}
const Record<Part> &part_record() {
	static const Record<Part> record = make_part_record();
	return record;
}
const Record<Wire> &wire_record() {
	static const Record<Wire> record = make_wire_record();
	return record;
}
const Record<Rig> &rig_record() {
	static const Record<Rig> record = make_rig_record();
	return record;
}
const Record<ControlSetting> &control_record() {
	static const Record<ControlSetting> record = make_control_record();
	return record;
}

#define RECORD(T, name, make)                    \
	const Record<T> &name() {                    \
		static const Record<T> record = make();  \
		return record;                           \
	}
RECORD(Event, event_record, make_event_record)
RECORD(Notice, notice_record, make_notice_record)
RECORD(NoteEntry, page_record, make_page_record)
RECORD(NoteLogger, logger_record, make_logger_record)
RECORD(Binned, binned_record, make_binned_record)
RECORD(GoalTerm, term_record, make_term_record)
RECORD(Goal, goal_record, make_goal_record)
RECORD(SavedCell, cell_record, make_cell_record)
RECORD(chem::Edge, edge_record, make_edge_record)
RECORD(SavedLab, saved_record, make_saved_record)
RECORD(Lab::Impl, bench_record, make_bench_record)
#undef RECORD

namespace {

template <class S>
void declared(std::vector<DeclaredField> &out, const Record<S> &record) {
	for (const Field<S> &f : record.fields()) {
		out.push_back(DeclaredField{ record.name(), f.key, f.members,
			f.digest == Digest::Digested ? "digested" : f.digest == Digest::NotDigested ? "not digested" : "derived", f.digest == Digest::Derived ? f.shape.doc : "", f.stage });
	}
}

} // namespace

} // namespace lab::state

namespace lab {

std::vector<DeclaredField> declared_state() {
	using namespace state;
	std::vector<DeclaredField> out;
	declared(out, saved_record());
	declared(out, cell_record());
	declared(out, edge_record());
	declared(out, bench_record());
	declared(out, item_record());
	declared(out, part_record());
	declared(out, wire_record());
	declared(out, rig_record());
	declared(out, control_record());
	declared(out, event_record());
	declared(out, notice_record());
	declared(out, page_record());
	declared(out, logger_record());
	declared(out, binned_record());
	declared(out, goal_record());
	declared(out, term_record());
	declared(out, aloft_record());
	declared(out, aloft_part_record());
	declared(out, puddle_record());
	declared(out, merge_record());
	declared(out, trial_record());
	declared(out, supply_record());
	declared(out, tubing_record());
	return out;
}

} // namespace lab
