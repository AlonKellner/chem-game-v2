// (Stage 177, GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md) The lab's records: every field of
// its state, once. A field added to a struct of the lab's state is declared here (or named derived, with what makes
// it again as a lab loads), so a save writes and reads it with no other edit.
#include "state_tables.hpp"

#include <cmath>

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

Record<Item> make_item_record() {
	std::vector<Field<Item>> f;
	// what every item is, and where it stands: always written
	f.push_back(text<Item>("id", ITEM(id)).always().req().not_digested());
	f.push_back(named<Item>("kind", ITEM(kind), kind_names()).always().req().not_digested().refused_as("the save names a kind of item or a place that there is not"));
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
	f.push_back(whole<Item>("col", ITEM(col)).always().req().not_digested());
	f.push_back(whole<Item>("row", ITEM(row)).always().req().not_digested());
	// (written always since they came; read where they are, an older save without them taking their defaults)
	f.push_back(whole<Item>("w", ITEM(w)).always().not_digested());
	f.push_back(whole<Item>("h", ITEM(h)).always().not_digested());
	f.push_back(whole<Item>("slot", ITEM(slot)).always().not_digested());
	f.push_back(num<Item>("wall_mm", ITEM(wall_mm)).always().since(20));
	f.push_back(num<Item>("floor_mm", ITEM(floor_mm)).always().since(20));
	f.push_back(text<Item>("glassware", ITEM(glassware)).always().since(24));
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
	f.push_back(flame_load());

	// out of the world (Stage 61); poured (Stage 47); standing in a vessel (Stage 71); its wall (Stage 53)
	f.push_back(truth<Item>("retired", ITEM(retired)).since(61));
	f.push_back(whole<Item>("landed", ITEM(landed)).since(47));
	f.push_back(whole<Item>("stands_in", ITEM(stands_in)).since(71));
	f.push_back(rings());
	f.push_back(truth<Item>("nucleating", ITEM(floor_nucleating)).when([](const Item &x) { return !x.rings.empty() && x.floor_nucleating; }).since(53));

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
	f.push_back(tuple<Item>("swirl_holds", { num<Item>("swirl_for", ITEM(swirl_for)), num<Item>("swirl_most", ITEM(swirl_most)), num<Item>("swirl_lifts", ITEM(swirl_lifts)), num<Item>("settles", ITEM(settles)) })
			.when(swirls)
			.since(32));

	// each instrument's own settings: a balance (Stage 50), an electrode (Stage 110), a resistor (Stage 140), a
	// supply (Stage 151), a spectrophotometer (Stage 55) and its holder (Stage 56)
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
				if (!x.material.empty() && (!is(x, Kind::Electrode) || chem::material_of(x.material) < 0)) {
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

	// a vessel's label; a burette's stopcock and a thermometer by instruments (Stage 52)
	f.push_back(text<Item>("label", ITEM(label)).not_digested());
	f.push_back(num<Item>("stopcock", &Item::cap, "cap").when([](const Item &x) { return outlet_of(x) != nullptr && x.pours_into < 0 && x.cap != 0.0; }).since(52));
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
	f.push_back(object<Item>("pours", { whole<Item>("into", ITEM(pours_into)), ref<Item>("edge", ITEM(pour)), truth<Item>("inverted", ITEM(inverted)), num<Item>("tilt", ITEM(tilt)), num<Item>("cap", ITEM(cap)) })
			.when([](const Item &x) { return x.pours_into >= 0; })
			.since(27));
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
	f.push_back(tuple<Part>("inner", { whole<Part>("w", PART(inner_w)), whole<Part>("h", PART(inner_h)) }).when([](const Part &p) { return p.kind == PartKind::Circuit; }).not_digested());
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
	return Record<ControlSetting>("control's setting", std::move(f));
}

#undef IN

} // namespace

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

} // namespace lab::state
