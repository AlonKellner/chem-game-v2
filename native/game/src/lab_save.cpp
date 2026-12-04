// Lab::Impl::save, Lab::save, Lab::load (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "state_tables.hpp"

#include <map>

namespace lab {

// ------------------------------------------------------------- save and load

namespace {

json doubles(const std::vector<double> &values) {
	json out = json::array();
	for (const double v : values) {
		out.push_back(bits(v));
	}
	return out;
}

bool to_doubles(const json &j, std::vector<double> &out) {
	if (!j.is_array()) {
		return false;
	}
	out.clear();
	for (const json &entry : j) {
		double v = 0.0;
		if (!from_bits(entry, v)) {
			return false;
		}
		out.push_back(v);
	}
	return true;
}


// (Stage 177) the item as the save wrote it by hand, until its record: LAB_SAVE_COMPARE holds the record to it
json item_by_hand(const Item &item) {
	json list = json::array();
	list.push_back({ { "id", item.id }, { "kind", static_cast<int>(item.kind) }, { "cell", item.cell.index }, { "mouth", item.mouth.index }, { "full", bits(item.full) },
			{ "heats", item.heats.index }, { "under", item.under }, { "valve", bits(item.valve) }, { "on", item.on }, { "joint", item.joint.index }, { "holds", item.holds },
			{ "drains_to", item.drains_to }, { "stirred", item.stirred }, { "submitted", item.submitted }, { "place", static_cast<int>(item.place) }, { "col", item.col },
			{ "row", item.row }, { "w", item.w }, { "h", item.h }, { "capacity", bits(item.capacity) }, { "burst", item.burst }, { "slot", item.slot },
			{ "wall_mm", bits(item.wall_mm) }, { "floor_mm", bits(item.floor_mm) }, { "glassware", item.glassware }, { "nominal_ml", bits(item.nominal_ml) } });
	if (item.kind == Kind::Stopper) { // a lab without a stopper or a cap on saves as before (Stage 28)
		list.back()["hold_n"] = bits(item.hold_n);
		if (item.bore_mm > 0.0) { // (Stage 108) a stopper with a hole through it
			list.back()["bore_mm"] = bits(item.bore_mm);
			list.back()["bore_length_mm"] = bits(item.bore_length_mm);
		}
		if (item.lid_mm > 0.0) { // (Stage 111) a lid
			list.back()["lid_mm"] = bits(item.lid_mm);
		}
	}
	if (!item.lamp.empty()) { // (Stage 85)
		list.back()["lamp"] = item.lamp;
	}
	if (item.oven) {
		list.back()["oven"] = true;
	}
	if (item.spirit.on) { // (Stage 124) a spirit burner: its cells, its edges, its glass, its match, its cap
		const Item::Spirit &sp = item.spirit;
		list.back()["spirit"] = { { "fuel", sp.fuel.index }, { "wick", sp.wick.index }, { "air", sp.air.index }, { "plume", sp.plume.index }, { "radiates", sp.radiates.index },
			{ "match", sp.match.index }, { "feed", sp.feed.index }, { "glass_g", bits(sp.glass_g) }, { "radiant_fraction", bits(sp.radiant_fraction) }, { "struck", sp.struck },
			{ "capped", sp.capped } };
	}
	if (!item.flame_load.empty()) { // (Stage 82) a flame with nothing in it saves as before
		json load = json::array();
		for (const auto &[el, mol] : item.flame_load) {
			load.push_back({ el, bits(mol) });
		}
		list.back()["flame_load"] = load;
	}
	if (item.retired) { // (Stage 61)
		list.back()["retired"] = true;
	}
	if (item.screwed) {
		list.back()["screwed"] = true;
	}
	if (item.landed != 0) { // (Stage 47)
		list.back()["landed"] = item.landed;
	}
	if (item.stands_in >= 0) { // (Stage 71) standing in a vessel: its facing edges are the world's
		list.back()["stands_in"] = item.stands_in;
	}
	if (!item.rings.empty()) { // its wall's rings (Stage 53)
		json rings = json::array();
		for (const CellId r : item.rings) {
			rings.push_back(r.index);
		}
		list.back()["rings"] = std::move(rings);
		if (item.floor_nucleating) {
			list.back()["nucleating"] = true;
		}
	}
	if (item.stirs.index >= 0) { // (Stage 32)
		list.back()["stirs"] = item.stirs.index;
	}
	if (item.pump.index >= 0) { // (Stage 101) a bell jar's pump
		list.back()["pump"] = { item.pump.index, item.pump_work.index, item.pumping };
	}
	if (item.plunges.index >= 0) { // (Stage 79) a syringe's plunger, and its tube
		list.back()["plunges"] = item.plunges.index;
		list.back()["plunger"] = { item.hand, item.locked, bits(item.hand_m3), bits(item.lock_m3) };
		if (item.tube >= 0) {
			list.back()["tube"] = { item.tube, item.tubing.index };
		}
	}

	if (item.swirl > 0.0 || item.suspended > 0.0) {
		list.back()["swirl"] = bits(item.swirl);
		list.back()["suspended"] = bits(item.suspended);
		list.back()["swirl_holds"] = { bits(item.swirl_for), bits(item.swirl_most), bits(item.swirl_lifts), bits(item.settles) };
	}
	if (item.kind == Kind::Balance) { // (Stage 50)
		list.back()["balance"] = { { "model", item.model }, { "tare", bits(item.tare) } };
	}
	if (item.kind == Kind::Electrode) { // (Stage 110)
		list.back()["material"] = item.material;
	}
	if (item.kind == Kind::Resistor) { // (Stage 140)
		list.back()["ohms"] = bits(item.ohms);
	}
	if (item.kind == Kind::Supply) { // (Stage 151)
		list.back()["supply"] = { bits(item.set_volts), bits(item.set_amps) };
	}
	if (item.kind == Kind::Spectro) { // (Stage 55)
		list.back()["spectro"] = { bits(item.nm), bits(item.blank), bits(item.blank_nm) };
		if (std::isfinite(item.holder_c)) { // (Stage 56)
			list.back()["holder_c"] = bits(item.holder_c);
		}
	}
	if (!item.label.empty()) {
		list.back()["label"] = item.label;
	}
	if (outlet_of(item) != nullptr && item.pours_into < 0 && item.cap != 0.0) { // a burette's stopcock (Stage 52)
		list.back()["stopcock"] = bits(item.cap);
	}
	if (!std::isnan(item.read_kelvin)) { // its thermometer by instruments (Stage 52)
		list.back()["thermometer"] = bits(item.read_kelvin);
	}
	if (item.kind == Kind::Thermal) { // a camera's frame and settings (Stage 48)
		const ThermalSettings &t = item.thermal;
		list.back()["thermal"] = { { "room", t.frame_room }, { "at", { bits(t.frame_x), bits(t.frame_y) } }, { "palette", t.palette }, { "emissivity", bits(t.emissivity) },
			{ "reflected", t.reflected_c ? json(bits(*t.reflected_c)) : json(nullptr) }, { "markers", t.markers }, { "locked", t.locked }, { "level", bits(t.level_c) },
			{ "span", bits(t.span_c) }, { "gain", t.gain } };
	}
	if (item.kind == Kind::Viewer && (!item.probe_on.empty() || item.probe_room)) { // a lab without a viewer saves as before (Stage 42)
		list.back()["probe"] = { { "on", item.probe_on }, { "room", item.probe_room }, { "at", { bits(item.probe_u), bits(item.probe_v) } } };
	}
	if (item.pours_into >= 0) { // a lab without a pour saves as before (Stage 27)
		list.back()["pours"] = { { "into", item.pours_into }, { "edge", item.pour.index }, { "inverted", item.inverted }, { "tilt", bits(item.tilt) }, { "cap", bits(item.cap) } };
	}
	return list.back();
}

// (Stage 177) and as the save read it by hand
bool item_by_hand(const json &j, Item &item, std::string &why) {
	item.id = j.at("id").get<std::string>();
	const int kind = j.at("kind").get<int>(), place = j.at("place").get<int>();
	if (kind < 0 || kind > static_cast<int>(Kind::Resistor) || place < 0 || place > static_cast<int>(Place::In)) {
		why = "the save names a kind of item or a place that there is not";
		return false;
	}
	item.kind = static_cast<Kind>(kind);
	item.place = static_cast<Place>(place);
	item.cell = CellId{ j.at("cell").get<int32_t>() };
	item.landed = j.value("landed", 0);
	if (j.contains("rings")) { // (Stage 53: its contacts found again from the edges at its first step)
		for (const json &r : j.at("rings")) {
			item.rings.push_back(CellId{ r.get<int32_t>() });
		}
	}
	item.floor_nucleating = j.value("nucleating", false);

	item.mouth = EdgeId{ j.at("mouth").get<int32_t>() };
	item.heats = EdgeId{ j.at("heats").get<int32_t>() };
	item.joint = EdgeId{ j.at("joint").get<int32_t>() };
	item.under = j.at("under").get<int>();
	item.on = j.at("on").get<int>();
	item.holds = j.at("holds").get<int>();
	item.drains_to = j.at("drains_to").get<int>();
	if (j.contains("pours")) {
		const json &pj = j.at("pours");
		item.pours_into = pj.at("into").get<int>();
		item.pour = EdgeId{ pj.at("edge").get<int32_t>() };
		item.inverted = pj.at("inverted").get<bool>();
		if (!from_bits(pj.at("tilt"), item.tilt) || !from_bits(pj.at("cap"), item.cap)) {
			why = "the save holds a number that is not one";
			return false;
		}
	}
	item.stirred = j.at("stirred").get<bool>();
	item.stirs = EdgeId{ j.value("stirs", -1) };
	item.plunges = EdgeId{ j.value("plunges", -1) }; // (Stage 79)
	if (j.contains("pump")) { // (Stage 101)
		const json &pj = j.at("pump");
		if (!pj.is_array() || pj.size() != 3 || !pj.at(0).is_number_integer() || !pj.at(1).is_number_integer() || !pj.at(2).is_boolean()) {
			why = "the save holds a pump that is none";
			return false;
		}
		item.pump = EdgeId{ pj.at(0).get<int32_t>() };
		item.pump_work = EdgeId{ pj.at(1).get<int32_t>() };
		item.pumping = pj.at(2).get<bool>();
	}
	if (j.contains("plunger")) {
		const json &pj = j.at("plunger");
		if (!pj.is_array() || pj.size() != 4 || !from_bits(pj.at(2), item.hand_m3) || !from_bits(pj.at(3), item.lock_m3)) {
			why = "the save holds a number that is not one";
			return false;
		}
		item.hand = pj.at(0).get<bool>();
		item.locked = pj.at(1).get<bool>();
	}
	if (j.contains("tube")) {
		item.tube = j.at("tube").at(0).get<int>();
		item.tubing = EdgeId{ j.at("tube").at(1).get<int32_t>() };
	}
	if ((j.contains("swirl") && !from_bits(j.at("swirl"), item.swirl)) || (j.contains("suspended") && !from_bits(j.at("suspended"), item.suspended)) ||
			(j.contains("swirl_holds") && (!from_bits(j.at("swirl_holds").at(0), item.swirl_for) || !from_bits(j.at("swirl_holds").at(1), item.swirl_most) ||
												  !from_bits(j.at("swirl_holds").at(2), item.swirl_lifts) || !from_bits(j.at("swirl_holds").at(3), item.settles)))) {
		why = "the save holds a number that is not one";
		return false;
	}
	item.submitted = j.at("submitted").get<bool>();
	item.stands_in = j.value("stands_in", -1); // (Stage 71)
	item.retired = j.value("retired", false); // (Stage 61)
	item.col = j.at("col").get<int>();
	item.row = j.at("row").get<int>();
	item.w = j.value("w", 1);
	item.h = j.value("h", 1);
	item.burst = j.at("burst").get<bool>();
	item.slot = j.value("slot", 0);
	item.glassware = j.value("glassware", "");
	item.screwed = j.value("screwed", false);
	item.label = j.value("label", "");
	if (j.contains("thermometer") && !from_bits(j.at("thermometer"), item.read_kelvin)) { // (Stage 52)
		why = "the save holds a number that is not one";
		return false;
	}
	if (j.contains("stopcock") && !from_bits(j.at("stopcock"), item.cap)) { // (Stage 52)
		why = "the save holds a number that is not one";
		return false;
	}
	if (j.contains("ohms") && !from_bits(j.at("ohms"), item.ohms)) {
		why = "the save's resistor \"" + item.id + "\" has no ohms a save gives"; // (Stage 140)
		return false;
	}
	if (j.contains("supply") && (!j.at("supply").is_array() || j.at("supply").size() != 2 || !from_bits(j.at("supply")[0], item.set_volts) || !from_bits(j.at("supply")[1], item.set_amps))) {
		why = "the save's supply \"" + item.id + "\" is not set as a save sets it"; // (Stage 151)
		return false;
	}
	if (j.contains("material")) { // (Stage 110) an electrode's
		item.material = j.at("material").get<std::string>();
		if (item.kind != Kind::Electrode || chem::material_of(item.material) < 0) {
			why = "the save names an electrode's material that there is not";
			return false;
		}
	}
	if (j.contains("balance")) { // (Stage 50)
		item.model = j.at("balance").at("model").get<std::string>();
		if (instruments::balance(item.model) == nullptr || !from_bits(j.at("balance").at("tare"), item.tare)) {
			why = "the save names a balance that there is not, or holds a number that is not one";
			return false;
		}
	}
	if (j.contains("spectro") && (!j.at("spectro").is_array() || j.at("spectro").size() != 3 || !from_bits(j.at("spectro").at(0), item.nm) ||
				!from_bits(j.at("spectro").at(1), item.blank) || !from_bits(j.at("spectro").at(2), item.blank_nm))) { // (Stage 55)
		why = "the save holds a number that is not one";
		return false;
	}
	if (j.contains("holder_c") && !from_bits(j.at("holder_c"), item.holder_c)) { // (Stage 56)
		why = "the save holds a number that is not one";
		return false;
	}
	if (item.kind == Kind::Balance && item.model.empty()) {
		why = "the save's balance has no model";
		return false;
	}
	if (j.contains("thermal")) {
		const json &tj = j.at("thermal");
		ThermalSettings &t = item.thermal;
		double reflected = 0.0;
		t.frame_room = tj.at("room").get<bool>();
		t.palette = tj.at("palette").get<std::string>();
		t.markers = tj.at("markers").get<bool>();
		t.locked = tj.at("locked").get<bool>();
		t.gain = tj.at("gain").get<std::string>();
		if (!from_bits(tj.at("at").at(0), t.frame_x) || !from_bits(tj.at("at").at(1), t.frame_y) || !from_bits(tj.at("emissivity"), t.emissivity) || !from_bits(tj.at("level"), t.level_c) ||
				!from_bits(tj.at("span"), t.span_c) || (!tj.at("reflected").is_null() && !from_bits(tj.at("reflected"), reflected))) {
			why = "the save holds a number that is not one";
			return false;
		}
		if (!tj.at("reflected").is_null()) {
			t.reflected_c = reflected;
		}
	}
	if (j.contains("probe")) {
		const json &pj = j.at("probe");
		item.probe_on = pj.at("on").get<std::string>();
		item.probe_room = pj.at("room").get<bool>();
		if (!from_bits(pj.at("at").at(0), item.probe_u) || !from_bits(pj.at("at").at(1), item.probe_v)) {
			why = "the save holds a number that is not one";
			return false;
		}
	}
	if ((j.contains("bore_mm") && !from_bits(j.at("bore_mm"), item.bore_mm)) || (j.contains("bore_length_mm") && !from_bits(j.at("bore_length_mm"), item.bore_length_mm)) ||
			(j.contains("lid_mm") && !from_bits(j.at("lid_mm"), item.lid_mm))) {
		why = "the save holds a number that is not one";
		return false;
	}
	if (j.contains("hold_n") && !from_bits(j.at("hold_n"), item.hold_n)) {
		why = "the save holds a number that is not one";
		return false;
	}
	if (j.contains("spirit")) { // (Stage 124)
		const json &sp = j.at("spirit");
		Item::Spirit &x = item.spirit;
		x.on = true;
		x.fuel = CellId{ sp.at("fuel").get<int32_t>() };
		x.wick = CellId{ sp.at("wick").get<int32_t>() };
		x.air = EdgeId{ sp.at("air").get<int32_t>() };
		x.plume = EdgeId{ sp.at("plume").get<int32_t>() };
		x.radiates = EdgeId{ sp.at("radiates").get<int32_t>() };
		x.match = EdgeId{ sp.at("match").get<int32_t>() };
		x.feed = EdgeId{ sp.at("feed").get<int32_t>() };
		x.struck = sp.at("struck").get<int64_t>();
		x.capped = sp.at("capped").get<bool>();
		if (!from_bits(sp.at("glass_g"), x.glass_g) || !from_bits(sp.at("radiant_fraction"), x.radiant_fraction)) {
			why = "the save holds a number that is not one";
			return false;
		}
	}
	item.oven = j.value("oven", false); // (Stage 85)
	if (j.contains("lamp")) { // (Stage 85)
		item.lamp = j.at("lamp").is_string() ? j.at("lamp").get<std::string>() : std::string();
		if (!lamps::has(item.lamp)) {
			why = "the save holds a lamp of no gas the tables have";
			return false;
		}
	}
	if (j.contains("flame_load")) { // (Stage 82)
		for (const json &e : j.at("flame_load")) {
			double mol = 0.0;
			if (!e.is_array() || e.size() != 2 || !e.at(0).is_string() || !from_bits(e.at(1), mol)) {
				why = "the save holds a flame's load that is not one";
				return false;
			}
			item.flame_load.emplace_back(e.at(0).get<std::string>(), mol);
		}
	}
	if ((j.contains("nominal_ml") && !from_bits(j.at("nominal_ml"), item.nominal_ml)) || !from_bits(j.at("full"), item.full) || !from_bits(j.at("valve"), item.valve) || !from_bits(j.at("capacity"), item.capacity)
			|| (j.contains("wall_mm") && !from_bits(j.at("wall_mm"), item.wall_mm)) || (j.contains("floor_mm") && !from_bits(j.at("floor_mm"), item.floor_mm))) {
		why = "the save holds a number that is not one";
		return false;
	}
	return true;
}

} // namespace

json Lab::Impl::save_by_hand() const {
	const World &w = world();
	json out;
	out["format"] = "chem-save/1";
	out["build"] = build_name();
	out["step"] = w.step();
	put_ticks(out, static_cast<int64_t>(w.step()), w.ticks()); // (Stage 115: the clock, where it is not the step's)
	out["species"] = w.species().species_count(); // a save is for the data it was made with
	json cells = json::array();
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		const CellId id{ c };
		const CellMeta &meta = w.meta(id);
		const CellState &state = w.snapshot_cell(id);
		json cell;
		cell["name"] = w.cell_name(id);
		cell["reservoir"] = meta.reservoir;
		if (meta.gravity) { // (Stage 94) gravity's reservoir
			cell["gravity"] = true;
		}
		if (meta.surface) { // (Stage 100) the surface's
			cell["surface"] = true;
		}
		cell["reservoir_temperature"] = bits(meta.reservoir_temperature);
		cell["rigid"] = meta.rigid;
		cell["volume"] = bits(meta.volume);
		if (meta.tube >= 0) { // (Stage 97) a tube's cell: its volume its span (none: nothing in it)
			cell["tube"] = meta.tube;
		}
		cell["mixing"] = bits(meta.mixing);
		if (meta.layer) { // (Stage 47)
			cell["layer"] = true;
			if (meta.share > 0.0) { // (Stage 112) a side of a split vessel: its share, its side, its hold; its divider
				cell["side"] = { bits(meta.share), meta.side, meta.held };
				if (meta.divider.thickness > 0.0) {
					cell["divider"] = { bits(meta.divider.thickness), bits(meta.divider.formation), bits(meta.divider.conductivity) };
				}
			}
			if (meta.pressed && (meta.over != 0.0 || meta.volume != 0.0 || meta.cushion != 0.0)) { // (Stage 88) at its sealed vessel's pressure, against its cushion
				cell["over"] = { bits(meta.over), bits(meta.cushion) };
			}
		}
		if (meta.frozen || meta.retired) { // (Stage 61)
			cell["frozen"] = meta.frozen;
			cell["retired"] = meta.retired;
		}
		if (meta.column_volume > 0.0) {
			cell["column"] = { bits(meta.column_volume), bits(meta.column_area) };
			if (!meta.column_shape.empty()) { // its shape (Stage 51): its rise, then its volumes
				json shape = json::array({ bits(meta.column_rise) });
				for (const double v : meta.column_shape) {
					shape.push_back(bits(v));
				}
				cell["column_shape"] = std::move(shape);
			}
		}
		if (meta.piston.area > 0.0) { // (Stage 79) a piston: its make, its hand, and its last step's
			const Piston &p = meta.piston;
			cell["piston"] = { bits(p.area), bits(p.friction), bits(p.drag), bits(p.least), bits(p.most), p.held, bits(p.target), bits(p.hand_most), p.work.index,
				bits(p.force), bits(p.pressure), bits(p.moved), bits(p.hand_speed) };
		}
		cell["amount"] = state.amount;
		cell["energy"] = state.energy;
		cell["particles"] = state.particles;
		cells.push_back(cell);
	}
	out["cells"] = cells;
	json edges = json::array();
	for (const Edge &e : w.edges()) {
		edges.push_back({ { "a", e.a.index }, { "b", e.b.index }, { "phases", e.phases }, { "open", e.open }, { "drain", e.drain }, { "conductance", bits(e.conductance) } });
		if (e.column) { // (Stage 47)
			edges.back()["column"] = true;
		}
		if (e.side) { // (Stage 112)
			edges.back()["side"] = true;
		}
		if (e.age > 0.0) { // its gradient's age (Stage 112: a side's; Stage 110: a tube's run's or a port's)
			edges.back()["age"] = bits(e.age);
		}
		if (e.rate >= 0.0) {
			edges.back()["rate"] = bits(e.rate);
		}
		if (e.carried > 0.0 || e.solids_rate > 0.0) {
			edges.back()["carried"] = bits(e.carried);
			edges.back()["solids_rate"] = bits(e.solids_rate);
		}
		if (e.power != 0.0) {
			edges.back()["power"] = bits(e.power);
		}
		if (e.conduit.count > 0) { // (Stage 89) a conduit's pieces, each its bore and its length
			json pieces = json::array();
			for (int k = 0; k < e.conduit.count; ++k) {
				pieces.push_back({ bits(e.conduit.pieces[static_cast<size_t>(k)].bore), bits(e.conduit.pieces[static_cast<size_t>(k)].length) });
			}
			edges.back()["conduit"] = std::move(pieces);
			edges.back()["ports"] = { bits(e.port_a), bits(e.port_b) }; // (Stage 94)
		}
		if (e.convection > 0.0) { // (Stage 111)
			edges.back()["convection"] = bits(e.convection);
		}
		if (e.exchange > 0.0) { // (Stage 50)
			edges.back()["exchange"] = bits(e.exchange);
		}
		if (e.pumps) { // (Stage 101) a pump: its sweep, least pressure, efficiency and its work's edge
			edges.back()["pump"] = { bits(e.pump), bits(e.pump_least), bits(e.pump_efficiency), e.pump_work };
		}
		if (e.frozen) { // (Stage 61)
			edges.back()["frozen"] = true;
		}
	}
	out["edges"] = edges;
	out["remainders"] = { { "heat", doubles(sim->heat_remainders()) }, { "reaction", doubles(sim->reaction_remainders()) }, { "nucleation", doubles(sim->nucleation_remainders()) } };
	// the last step's flows (Stage 69): not state, but what a vessel's bubbles and a reaction's rate are read from
	if (!sim->flows().energy.empty()) {
		const StepFlows &f = sim->flows();
		out["flows"] = { { "energy", f.energy }, { "grams", doubles(f.grams) }, { "extent", f.extent }, { "reactions", f.reactions } };
	}
	if (!sim->work_remainders().empty()) {
		out["remainders"]["work"] = doubles(sim->work_remainders());
	}
	if (!sim->carried().empty()) { // (Stage 116) each flow's carried part of a quantum, by its key
		json carried = json::array();
		for (const auto &[key, rest] : sim->carried()) {
			carried.push_back({ key, bits(rest) });
		}
		out["remainders"]["carried"] = carried;
	}
	json bench;
	bench["grid"] = { cols, rows };
	bench["mid_step"] = mid_step;
	if (guide != STEP_TICKS) { // (Stage 117) the guide's next step: a lab at 1/60 s saves as before
		bench["guide"] = guide;
	}
	bench["air"] = air.index;
	bench["room"] = room.index;
	if (world().room_pressure() != P_ATMOSPHERE) { // (Stage 101) a room at another pressure; at one atmosphere, as before
		bench["room_pa"] = bits(world().room_pressure());
	}
	bench["mains"] = mains.index;
	if (!notebook.empty() || !loggers.empty()) { // (Stage 54) a lab with nothing written down saves as before
		json pages = json::array(), logging = json::array();
		for (const NoteEntry &e : notebook) {
			pages.push_back({ { "step", e.step }, { "label", e.label }, { "item", e.quantity.item }, { "what", e.quantity.what }, { "measure", e.quantity.measure }, { "value", bits(e.value) },
				{ "unit", e.unit }, { "instrument", e.instrument } });
			put_ticks(pages.back(), e.step, e.ticks);
		}
		for (const NoteLogger &l : loggers) {
			logging.push_back({ { "label", l.label }, { "item", l.quantity.item }, { "what", l.quantity.what }, { "measure", l.quantity.measure }, { "every", bits(l.every_s) }, { "next", time_json(l.next) } });
		}
		bench["notebook"] = { { "pages", pages }, { "loggers", logging } };
	}
	if (instruments || seed != 0) { // a bench of the truth and no seed saves as before (Stage 50)
		bench["readings"] = instruments ? "instruments" : "truth";
		bench["seed"] = seed;
	}
	json list = json::array();
	for (const Item &item : items) {
		json o = json::object();
		state::item_record().write(item, o, state::Ctx{ 1 });
		if (state::save_compare() && o != item_by_hand(item)) { // (Stage 177) the record writes what the hand did
			std::fprintf(stderr, "LAB_SAVE_COMPARE: item %s: the record writes\n%s\nthe hand wrote\n%s\n", item.id.c_str(), o.dump().c_str(), item_by_hand(item).dump().c_str());
			std::abort();
		}
		list.push_back(std::move(o));
	}
	bench["items"] = list;
	json happened = json::array();
	for (const Event &e : events) {
		happened.push_back({ { "step", e.step }, { "what", e.what }, { "item", e.item } });
		put_ticks(happened.back(), e.step, e.ticks);
	}
	bench["events"] = happened;
	bench["signals"] = signals_json(true);
	if (!trash.empty()) { // a lab with an empty trash saves as before (Stage 34)
		bench["trash"] = trash_json(true);
	}
	if (!trials.empty()) { // a controller's trial as it runs (Stage 39): its two copies whole
		json list_of = json::array();
		for (const Trial &t : trials) {
			list_of.push_back({ { "part", t.part }, { "copies", { json::parse(t.copies[0]->save()), json::parse(t.copies[1]->save()) } }, { "t", doubles(t.t) }, { "r", doubles(t.r) },
					{ "distance", bits(t.distance) }, { "basis", { bits(t.basis_g), bits(t.basis_cp), t.basis_has } }, { "again", t.again } });
		}
		bench["trials"] = list_of;
	}
	bench["notices"] = notices_json(true);
	bench["goals"] = { { "list", goals_json(true) }, { "made", goals_made } };
	if (!supplies.empty()) { // (Stage 61) each supply's template, as the bench of it alone, and its copies so far
		json list_s = json::array();
		for (const Supply &s : supplies) {
			list_s.push_back({ { "id", s.id }, { "copies", s.copies }, { "bench", s.alone } });
		}
		bench["supplies"] = std::move(list_s);
	}
	if (!tubings.empty()) { // (Stage 97) glass tubing: a lab with none saves as before
		json laid = json::array();
		for (const Tubing &t : tubings) {
			const Tube &tube = w.tubes()[static_cast<size_t>(t.tube)];
			json points = json::array(), row = json::array(), runs = json::array();
			for (const tubing::Point &p : t.points) {
				points.push_back({ bits(p.x), bits(p.z) });
			}
			for (const CellId c : tube.cells) {
				row.push_back(c.index);
			}
			for (const EdgeId e : tube.runs) {
				runs.push_back(e.index);
			}
			double bend = 0.0;
			for (const chem::PathVertex &vertex : tube.path.vertices()) {
				bend = std::max(bend, vertex.fillet * 100.0);
			}
			laid.push_back({ { "id", t.id }, { "path", points }, { "bend", bits(bend) }, { "bore", bits(tube.bore) }, { "cells", row }, { "runs", runs }, { "ends", { tube.end_a.index, tube.end_b.index } },
				{ "off", t.off }, { "layer", t.layer }, { "flex", { t.from, t.to } }, { "in", { t.a.item, t.b.item } }, { "ports", { bits(t.a.port), bits(t.b.port) } }, { "rims", { bits(t.a.rim), bits(t.b.rim) } } });
		if (tube.gel) { // (Stage 110) a gel's: a salt bridge
			laid.back()["gel"] = true;
		}
		if (t.stem) { // (Stage 100) a thermometer's stem
			laid.back()["stem"] = true;
		}
		if (t.closed_a || t.closed_b) { // (Stage 102) its ends of sealed glass
			laid.back()["closed"] = { t.closed_a, t.closed_b };
		}
		}
		bench["tubings"] = std::move(laid);
	}
	if (!leads.empty()) { // (Stage 110) the leads: a lab with none saves as before
		json list_l = json::array();
		for (const Lead &l : leads) {
			list_l.push_back({ l.a, l.b });
		}
		bench["leads"] = std::move(list_l);
	}
	out["bench"] = bench;
	return out;
}

std::string Lab::save() const {
	return impl_->save().dump();
}

std::unique_ptr<Lab> Lab::load(std::string_view save_json, std::string &why) {
	return load(save_json, why, builtin_tables());
}

std::unique_ptr<Lab> Lab::load_by_hand(std::string_view save_json, std::string &why, const Tables &tables) {
	json saved;
	try {
		saved = json::parse(save_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the save is not JSON: ") + e.what();
		return nullptr;
	}
	if (!saved.is_object() || saved.value("format", "") != "chem-save/1") {
		why = "the save's \"format\" is not \"chem-save/1\"";
		return nullptr;
	}
	auto impl = std::make_unique<Impl>();
	if (!impl->take_tables(tables, why)) { // (Stage 148)
		return nullptr;
	}
	const SpeciesTable &table = impl->table();
	std::vector<double> heat, reaction, nucleation, work;
	std::optional<World> world;
	try {
		// the tables grow only at their end (Stage 43): a save made with fewer species is the same table's first,
		// and those added since are absent from it
		const int saved_species = saved.at("species").get<int>();
		if (saved_species < 1 || saved_species > table.species_count()) {
			why = "the save was made with other data: it counts more species than the tables have";
			return nullptr;
		}
		World::Builder b(table);
		if (saved.at("bench").contains("room_pa")) { // (Stage 101) its room's pressure
			double room_pa = 0.0;
			if (!from_bits(saved.at("bench").at("room_pa"), room_pa)) {
				why = "the save holds a number that is not one";
				return nullptr;
			}
			b.set_room_pressure(room_pa);
		}
		const auto species = static_cast<size_t>(saved_species);
		for (const json &cell : saved.at("cells")) {
			double reservoir_temperature = 0.0, volume = 0.0, mixing = 1.0;
			if (!from_bits(cell.at("reservoir_temperature"), reservoir_temperature) || !from_bits(cell.at("volume"), volume) || !from_bits(cell.at("mixing"), mixing)) {
				why = "the save holds a number that is not one";
				return nullptr;
			}
			const std::string name = cell.at("name").get<std::string>();
			const CellId id = cell.at("reservoir").get<bool>() ? b.add_reservoir(name, reservoir_temperature)
					: cell.at("rigid").get<bool>()			  ? b.add_rigid_cell(name, volume)
					: cell.value("layer", false)			  ? b.add_layer_cell(name)
															  : b.add_cell(name);
			if (cell.contains("tube")) { // (Stage 97, 98) a tube's cell: its span as it was saved (none, or a pressed slug's)
				b.set_slug(id);
			}
			if (cell.value("gravity", false)) { // (Stage 94)
				b.set_gravity(id);
			}
			if (cell.value("surface", false)) { // (Stage 100)
				b.set_surface(id);
			}
			if (cell.contains("over")) { // (Stage 88) a sealed vessel's layer, at its pressure, having taken its volume
				double over = 0.0, cushion = 0.0;
				if (!cell.at("over").is_array() || cell.at("over").size() != 2 || !from_bits(cell.at("over").at(0), over) || !from_bits(cell.at("over").at(1), cushion)) {
					why = "the save holds a number that is not one";
					return nullptr;
				}
				b.set_layer_pressure(id, over, volume, cushion);
			}
			if (cell.contains("side")) { // (Stage 112) a side of a split vessel
				double share = 0.0;
				const json &side = cell.at("side");
				if (!side.is_array() || side.size() != 3 || !from_bits(side.at(0), share) || !(share > 0.0 && share < 1.0)) {
					why = "the save holds a side that is none";
					return nullptr;
				}
				b.set_side(id, share, static_cast<uint8_t>(side.at(1).get<int>() & 1), side.at(2).get<bool>());
				if (cell.contains("divider")) {
					chem::CellMeta::Divider d;
					const json &dv = cell.at("divider");
					if (!dv.is_array() || dv.size() != 3 || !from_bits(dv.at(0), d.thickness) || !from_bits(dv.at(1), d.formation) || !from_bits(dv.at(2), d.conductivity)) {
						why = "the save holds a divider that is none";
						return nullptr;
					}
					b.set_divider(id, d);
				}
			}
			if (cell.contains("column")) { // a column's top (Stage 47)
				double whole = 0.0, area = 0.0;
				if (!from_bits(cell.at("column").at(0), whole) || !from_bits(cell.at("column").at(1), area)) {
					why = "the save holds a number that is not one";
					return nullptr;
				}
				b.set_column(id, area, whole);
				if (cell.contains("column_shape") && cell.at("column_shape").is_array() && cell.at("column_shape").size() >= 3) {
					std::vector<double> shape;
					double rise = 0.0;
					bool read = from_bits(cell.at("column_shape").at(0), rise);
					for (size_t k = 1; k < cell.at("column_shape").size() && read; ++k) {
						double v = 0.0;
						read = from_bits(cell.at("column_shape").at(k), v);
						shape.push_back(v);
					}
					if (!read) {
						why = "the save holds a number that is not one";
						return nullptr;
					}
					b.set_column_shape(id, rise, std::move(shape));
				}
			}
			auto amount = cell.at("amount").get<std::vector<int64_t>>();
			auto particles = cell.at("particles").get<std::vector<int64_t>>();
			if (amount.size() > species || particles.size() != amount.size()) {
				why = "the save's cells do not match the species table";
				return nullptr;
			}
			// a save made with fewer species (the table grows only at its end); a retired formula unit's amount the
			// builder takes as its ions (Stage 63)
			amount.resize(species, 0);
			particles.resize(species, 0);
			for (size_t s = 0; s < species; ++s) {
				const SpeciesId sp{ static_cast<int32_t>(s) };
				if (amount[s] != 0) {
					b.set_amount(id, sp, Amount{ amount[s] });
				}
				if (particles[s] != 0) {
					b.set_particles(id, sp, particles[s]);
				}
			}
			b.set_energy(id, Energy{ cell.at("energy").get<int64_t>() });
			b.set_mixing(id, mixing);
			b.set_boundary(id, cell.value("frozen", false), cell.value("retired", false)); // (Stage 61)
		}
		for (const json &e : saved.at("edges")) {
			Edge edge;
			edge.a = CellId{ e.at("a").get<int32_t>() };
			edge.b = CellId{ e.at("b").get<int32_t>() };
			edge.phases = e.at("phases").get<PhaseMask>();
			edge.open = e.at("open").get<bool>();
			edge.drain = e.at("drain").get<bool>();
			edge.column = e.value("column", false);
			edge.side = e.value("side", false); // (Stage 112)
			if (e.contains("age") && (!from_bits(e.at("age"), edge.age) || !(edge.age >= 0.0))) {
				why = "the save holds a gradient's age that is none";
				return nullptr;
			}
			edge.frozen = e.value("frozen", false); // (Stage 61)
			const int foot = e.value("foot", 0) & 3; // (Stage 79's bits: a save from before Stage 94)
			edge.port_a = (foot & 1) != 0 ? 0.0 : PORT_TOP;
			edge.port_b = (foot & 2) != 0 ? 0.0 : PORT_TOP;
			if (e.contains("ports") && (!from_bits(e.at("ports").at(0), edge.port_a) || !from_bits(e.at("ports").at(1), edge.port_b) || !(edge.port_a >= 0.0) || !(edge.port_b >= 0.0))) {
				why = "the save holds a port's height that is none";
				return nullptr;
			}
			if ((e.contains("rate") && !from_bits(e.at("rate"), edge.rate)) || (e.contains("carried") && !from_bits(e.at("carried"), edge.carried)) ||
					(e.contains("solids_rate") && !from_bits(e.at("solids_rate"), edge.solids_rate)) || (e.contains("power") && !from_bits(e.at("power"), edge.power)) ||
					(e.contains("exchange") && !from_bits(e.at("exchange"), edge.exchange)) || (e.contains("convection") && !from_bits(e.at("convection"), edge.convection))) {
				why = "the save holds a number that is not one";
				return nullptr;
			}
			if (e.contains("conduit")) { // (Stage 89)
				const json &pieces = e.at("conduit");
				if (!pieces.is_array() || pieces.size() > static_cast<size_t>(MAX_PIECES)) {
					why = "the save holds a conduit of too many pieces";
					return nullptr;
				}
				for (const json &piece : pieces) {
					Piece &made = edge.conduit.pieces[static_cast<size_t>(edge.conduit.count++)];
					if (!from_bits(piece.at(0), made.bore) || !from_bits(piece.at(1), made.length)) {
						why = "the save holds a number that is not one";
						return nullptr;
					}
				}
				if (!good(edge.conduit)) {
					why = "the save holds a conduit that is none";
					return nullptr;
				}
			} else if (e.contains("flow")) {
				// a save from before Stage 89 kept a tube as Poiseuille's one number: its pieces again from the glassware (the
				// one syringe there is: nozzle to nozzle on a tube where both ends are feet, else its nozzle alone)
				const glass::Vessel *g = glass::find("gas_syringe", 100.0);
				if (g != nullptr) {
					edge.conduit = foot == 3 ? tubed(*g, *g) : nozzle_alone(*g);
				}
			}
			if (!from_bits(e.at("conductance"), edge.conductance)) {
				why = "the save holds a number that is not one";
				return nullptr;
			}
			if (e.contains("pump")) { // (Stage 101)
				const json &p = e.at("pump");
				if (!p.is_array() || p.size() != 4 || !from_bits(p.at(0), edge.pump) || !from_bits(p.at(1), edge.pump_least) || !from_bits(p.at(2), edge.pump_efficiency) ||
						!p.at(3).is_number_integer() || !(edge.pump >= 0.0) || !(edge.pump_least >= 0.0) || !(edge.pump_efficiency > 0.0 && edge.pump_efficiency <= 1.0) || edge.phases != PHASES_NONE) {
					why = "the save holds a pump that is none";
					return nullptr;
				}
				edge.pumps = true;
				edge.pump_work = p.at(3).get<int32_t>();
			}
			b.add_edge_as(edge);
		}
		b.set_step(saved.at("step").get<uint64_t>());
		b.set_ticks(ticks_from(saved, saved.at("step").get<int64_t>()));
		const json &bench = saved.at("bench");
		impl->cols = bench.at("grid").at(0).get<int>();
		impl->rows = bench.at("grid").at(1).get<int>();
		impl->mid_step = bench.at("mid_step").get<bool>();
		impl->guide = std::clamp(bench.value("guide", STEP_TICKS), GUIDE_LEAST, GUIDE_MOST); // (Stage 117)
		impl->air = CellId{ bench.at("air").get<int32_t>() };
		impl->room = CellId{ bench.at("room").get<int32_t>() };
		impl->mains = CellId{ bench.value("mains", -1) };
		impl->instruments = bench.value("readings", "truth") == "instruments"; // (Stage 50)
		impl->seed = bench.value("seed", uint64_t{ 0 });
		if (bench.contains("notebook")) { // (Stage 54)
			for (const json &e : bench.at("notebook").at("pages")) {
				NoteEntry n{ e.at("step").get<int64_t>(), ticks_from(e, e.at("step").get<int64_t>()), e.at("label").get<std::string>(), Quantity{ e.at("item").get<std::string>(), e.at("what").get<std::string>(), e.at("measure").get<std::string>() },
					0.0, e.at("unit").get<std::string>(), e.at("instrument").get<bool>() };
				if (!from_bits(e.at("value"), n.value)) {
					why = "the save holds a number that is not one";
					return nullptr;
				}
				impl->notebook.push_back(n);
			}
			for (const json &e : bench.at("notebook").at("loggers")) {
				NoteLogger l{ e.at("label").get<std::string>(), Quantity{ e.at("item").get<std::string>(), e.at("what").get<std::string>(), e.at("measure").get<std::string>() }, 1.0,
					time_from(e.at("next")) };
				if (!from_bits(e.at("every"), l.every_s)) {
					why = "the save holds a number that is not one";
					return nullptr;
				}
				impl->loggers.push_back(l);
			}
		}
		for (const json &j : bench.at("items")) {
			Item item;
			if (!state::item_record().read(j, item, state::Ctx{ 1 }, why)) {
				return nullptr;
			}
			if (state::save_compare()) { // (Stage 177) and reads what the hand did
				Item by_hand;
				std::string hand_why;
				json a = json::object(), c = json::object();
				const bool read = item_by_hand(j, by_hand, hand_why);
				state::item_record().write(item, a, state::Ctx{ 1 });
				state::item_record().write(by_hand, c, state::Ctx{ 1 });
				if (!read || a != c || by_hand.spirit.on != item.spirit.on) {
					std::fprintf(stderr, "LAB_SAVE_COMPARE: item %s read: the record\n%s\nthe hand (%s)\n%s\n", item.id.c_str(), a.dump().c_str(), hand_why.c_str(), c.dump().c_str());
					std::abort();
				}
			}
			if (item.kind == Kind::Tray) {
				b.set_spill(item.cell);
			}
			impl->items.push_back(item);
		}
		for (const json &e : bench.at("events")) {
			impl->events.push_back(Event{ e.at("step").get<int64_t>(), ticks_from(e, e.at("step").get<int64_t>()), e.at("what").get<std::string>(), e.at("item").get<std::string>() });
		}
		if (bench.contains("signals") && !impl->signals_from(bench.at("signals"), why)) {
			return nullptr;
		}
		if (bench.contains("trash") && !impl->trash_from(bench.at("trash"), why)) {
			return nullptr;
		}
		for (const json &j : bench.value("trials", json::array())) { // (Stage 39)
			Lab::Impl::Trial t;
			t.part = j.at("part").get<std::string>();
			const int at = impl->find_part(t.part);
			for (size_t k = 0; k < 2; ++k) {
				t.copies[k] = Lab::load(j.at("copies").at(k).dump(), why, impl->tables()); // (Stage 148: on the lab's own tables)
				if (!t.copies[k]) {
					return nullptr;
				}
				t.copies[k]->set_checking(false);
				t.copies[k]->impl_->trial = true;
			}
			if (at < 0 || impl->parts[static_cast<size_t>(at)].kind != PartKind::Controller || !to_doubles(j.at("t"), t.t) || !to_doubles(j.at("r"), t.r) ||
					!from_bits(j.at("distance"), t.distance) || !from_bits(j.at("basis").at(0), t.basis_g) || !from_bits(j.at("basis").at(1), t.basis_cp)) {
				why = "the save holds a controller's trial that cannot be read";
				return nullptr;
			}
			t.basis_has = j.at("basis").at(2).get<uint64_t>();
			t.again = j.at("again").get<bool>();
			impl->parts[static_cast<size_t>(at)].trying = true;
			impl->trials.push_back(std::move(t));
		}
		for (const Item &x : impl->items) {
			if (x.place == Place::Trash && !x.retired && impl->trash_at(x.id) < 0) {
				why = "the save holds \"" + x.id + "\" in a trash that does not list it";
				return nullptr;
			}
		}
		if (bench.contains("notices") && !impl->notices_from(bench.at("notices"), why)) {
			return nullptr;
		}
		if (bench.contains("goals") && !impl->goals_from(bench.at("goals").at("list"), bench.at("goals").at("made").get<int64_t>(), why)) {
			return nullptr;
		}
		for (Item &x : impl->items) { // a save from before the slots: each in the first free one
			for (int k = 1; x.place == Place::Outbox && x.slot == 0 && k <= OUTBOX_SLOTS; ++k) {
				x.slot = impl->held_in(k) < 0 ? k : 0;
			}
		}
		const json &remainders = saved.at("remainders");
		if (!to_doubles(remainders.at("heat"), heat) || !to_doubles(remainders.at("reaction"), reaction) || !to_doubles(remainders.at("nucleation"), nucleation) ||
				(remainders.contains("work") && !to_doubles(remainders.at("work"), work))) {
			why = "the save holds a number that is not one";
			return nullptr;
		}
		world = b.set_saved().build(&why); // (Stage 132: a world mid-run)
	} catch (const std::exception &e) {
		why = std::string("the save is malformed: ") + e.what();
		return nullptr;
	}
	if (!world) {
		why = "the save cannot be restored: " + why;
		return nullptr;
	}
	const auto cells = static_cast<int32_t>(world->cell_count());
	const auto edge_count = static_cast<int32_t>(world->edges().size());
	const auto item_count = static_cast<int>(impl->items.size());
	for (const Item &item : impl->items) {
		const bool refs = (item.kind == Kind::Viewer || item.kind == Kind::Thermal || item.kind == Kind::Meter || item.kind == Kind::Supply || item.kind == Kind::Led || item.kind == Kind::Resistor || stands_under(item.kind) ? item.cell.index < 0 : item.cell.index >= 0 && item.cell.index < cells) && item.mouth.index < edge_count && item.heats.index < edge_count && item.joint.index < edge_count && item.stirs.index < edge_count && item.plunges.index < edge_count && item.pump.index < edge_count && item.pump_work.index < edge_count && item.tubing.index < edge_count && item.tube < item_count &&
				item.under < item_count && item.on < item_count && item.holds < item_count && item.drains_to < item_count;
		const Item::Spirit &sp = item.spirit; // (Stage 124)
		const bool spirit = !sp.on ||
				(sp.fuel.index >= 0 && sp.fuel.index < cells && sp.wick.index >= 0 && sp.wick.index < cells && sp.air.index >= 0 && sp.air.index < edge_count && sp.plume.index >= 0 &&
						sp.plume.index < edge_count && sp.radiates.index >= 0 && sp.radiates.index < edge_count && sp.match.index < edge_count && sp.feed.index >= 0 && sp.feed.index < edge_count);
		if (!refs || !spirit) {
			why = "the save's items point outside the world";
			return nullptr;
		}
	}
	if (impl->air.index < 0 || impl->air.index >= cells || impl->room.index < 0 || impl->room.index >= cells || impl->mains.index >= cells) {
		why = "the save's room is not in its world";
		return nullptr;
	}
	impl->sim.emplace(std::move(*world), impl->own_reactions); // (a copy: the lab keeps its own, in their order)
	impl->sim->set_guiding(true); // (Stage 117)
	impl->sim->set_checking(false);
	impl->sim->set_solving(solve_asked()); // (Stage 158)
	scale_guide(*impl->sim); // (Stage 161)
	impl->sim->restore_remainders(std::move(heat), std::move(reaction), std::move(nucleation), std::move(work));
	if (saved.at("remainders").contains("carried")) { // (Stage 116)
		std::map<uint64_t, double> carried;
		for (const json &c : saved.at("remainders").at("carried")) {
			double rest = 0.0;
			if (!from_bits(c.at(1), rest)) {
				why = "the save holds a number that is not one";
				return nullptr;
			}
			carried[c.at(0).get<uint64_t>()] = rest;
		}
		impl->sim->restore_carried(std::move(carried));
	}
	if (saved.at("bench").contains("leads")) { // (Stage 110)
		try {
			for (const json &l : saved.at("bench").at("leads")) {
				impl->leads.push_back(Impl::Lead{ l.at(0).get<std::string>(), l.at(1).get<std::string>() });
			}
		} catch (const std::exception &e) {
			why = std::string("the save's leads are malformed: ") + e.what();
			return nullptr;
		}
	}
	if (saved.at("bench").contains("tubings")) { // (Stage 97) glass tubing: each tube made again of its cells and edges
		try {
			for (const json &j : saved.at("bench").at("tubings")) {
				Impl::Tubing t;
				t.id = j.at("id").get<std::string>();
				double bend = 0.0, bore = 0.0;
				bool read = from_bits(j.at("bend"), bend) && from_bits(j.at("bore"), bore);
				for (const json &p : j.at("path")) {
					tubing::Point at;
					read = read && from_bits(p.at(0), at.x) && from_bits(p.at(1), at.z);
					t.points.push_back(at);
				}
				std::vector<CellId> row;
				std::vector<EdgeId> runs;
				std::vector<double> spans;
				for (const json &c : j.at("cells")) {
					row.push_back(CellId{ c.get<int32_t>() });
					double span = 0.0;
					read = read && row.back().index >= 0 && row.back().index < cells && from_bits(saved.at("cells").at(static_cast<size_t>(row.back().index)).at("volume"), span);
					spans.push_back(span);
				}
				for (const json &e : j.at("runs")) {
					runs.push_back(EdgeId{ e.get<int32_t>() });
				}
				t.off = j.at("off").get<bool>();
				if (j.contains("flex")) { // (Stage 98) flexible tubing: the syringes its ends are on
					t.from = j.at("flex").at(0).get<int>();
					t.to = j.at("flex").at(1).get<int>();
					t.stem = j.value("stem", false); // (Stage 100) a thermometer's stem: on its thermometer alone
					if (t.from >= item_count || t.to >= item_count || (t.stem ? t.from < 0 || t.to >= 0 : (t.from < 0) != (t.to < 0))) {
						why = "the save's tubing \"" + t.id + "\" is on no syringes";
						return nullptr;
					}
				}
				if (j.contains("closed")) { // (Stage 102)
					const json &closed = j.at("closed");
					if (!closed.is_array() || closed.size() != 2 || !closed.at(0).is_boolean() || !closed.at(1).is_boolean()) {
						why = "the save's tubing \"" + t.id + "\" has its closed ends wrong";
						return nullptr;
					}
					t.closed_a = closed.at(0).get<bool>();
					t.closed_b = closed.at(1).get<bool>();
				}
				t.layer = j.at("layer").get<int>();
				t.a.item = j.at("in").at(0).get<int>();
				t.b.item = j.at("in").at(1).get<int>();
				read = read && from_bits(j.at("ports").at(0), t.a.port) && from_bits(j.at("ports").at(1), t.b.port) && from_bits(j.at("rims").at(0), t.a.rim) && from_bits(j.at("rims").at(1), t.b.rim);
				read = read && t.a.item < item_count && t.b.item < item_count;
				if (read) {
					t.tube = impl->world().adopt_tube(tubing::plane_path(t.points, bend), bore, row, runs, spans, EdgeId{ j.at("ends").at(0).get<int32_t>() }, EdgeId{ j.at("ends").at(1).get<int32_t>() }, t.off);
				}
				if (t.tube < 0) {
					why = "the save's tubing \"" + t.id + "\" is not one";
					return nullptr;
				}
				if (j.value("gel", false) && impl->world().set_tube_gel(t.tube, true) != Refusal::None) { // (Stage 110)
					why = "the save's tubing \"" + t.id + "\" cannot hold a gel";
					return nullptr;
				}
				impl->tubings.push_back(std::move(t));
			}
		} catch (const std::exception &e) {
			why = std::string("the save's tubings are malformed: ") + e.what();
			return nullptr;
		}
		for (const tubing::Standing &s : impl->standing()) {
			impl->stood.push_back(Impl::Stood{ s.item, s.x, s.base });
		}
		impl->spilled_ml = impl->liquid_m3(impl->world().snapshot_cell(impl->air), impl->kelvin(impl->air)) * 1e6; // (told of already)
	}
	for (size_t c = 0; c < saved.at("cells").size(); ++c) { // (Stage 79) the pistons
		const json &cell = saved.at("cells").at(c);
		if (!cell.contains("piston")) {
			continue;
		}
		const json &pj = cell.at("piston");
		Piston p;
		bool read = pj.is_array() && pj.size() == 13 && from_bits(pj.at(12), p.hand_speed);
		read = read && from_bits(pj.at(0), p.area) && from_bits(pj.at(1), p.friction) && from_bits(pj.at(2), p.drag) && from_bits(pj.at(3), p.least) && from_bits(pj.at(4), p.most) &&
				from_bits(pj.at(6), p.target) && from_bits(pj.at(7), p.hand_most) && from_bits(pj.at(9), p.force) && from_bits(pj.at(10), p.pressure) && from_bits(pj.at(11), p.moved);
		if (read) {
			p.held = pj.at(5).get<bool>();
			p.work = EdgeId{ pj.at(8).get<int32_t>() };
		}
		if (!read || impl->world().set_piston(CellId{ static_cast<int32_t>(c) }, p) != Refusal::None) {
			why = "the save's piston is not one";
			return nullptr;
		}
	}
	if (saved.contains("flows")) {
		// (Stage 69) the last step's flows, so that its first view reads as the saved one's did: a boiling vessel's
		// bubbles were none until its first step
		StepFlows f;
		const json &j = saved.at("flows");
		if (!j.is_object() || !j.contains("energy") || !j.contains("grams") || !j.contains("extent") || !j.contains("reactions") ||
				!j.at("energy").is_array() || !j.at("extent").is_array() || !to_doubles(j.at("grams"), f.grams)) {
			why = "the save's flows are not flows";
			return nullptr;
		}
		try {
			f.energy = j.at("energy").get<std::vector<int64_t>>();
			f.extent = j.at("extent").get<std::vector<int64_t>>();
			f.reactions = j.at("reactions").get<size_t>();
		} catch (const std::exception &e) {
			why = std::string("the save's flows are malformed: ") + e.what();
			return nullptr;
		}
		impl->sim->restore_flows(std::move(f));
	}
	// (Stage 69) each vessel's contacts between its rings and what it holds, found from the world's edges now, not at
	// its first step: its first view reads the heat its floor passes from them (its bubbles)
	for (Item &x : impl->items) {
		if (!x.rings.empty() && x.contacts.empty()) {
			std::vector<CellId> column{ x.cell };
			for (const CellId c : impl->layers_of(x)) {
				column.push_back(c);
			}
			impl->find_contacts(x, column);
		}
	}
	if (impl->mid_step) {
		// saved in a step a command had moved matter in (a tip, a pour): its world refuses until the step closes
		// what the saved one refused, as that one did (Stage 69: D2; a loaded world's ledger is empty, and it set its
		// walls' contacts a step before the saved one could)
		impl->world().resume_step();
	}
	impl->genesis = totals(table, impl->world().snapshot());
	// (Stage 61) its supplies, each made again from the bench of it alone; what a save from before them kept in the
	// cabinet is in Storage now (it was in the world, and is)
	if (saved.at("bench").contains("supplies")) {
		for (const json &j : saved.at("bench").at("supplies")) {
			Impl::Supply s;
			s.id = j.at("id").get<std::string>();
			s.copies = j.at("copies").get<int>();
			s.alone = j.at("bench");
			s.spec = s.alone.at("items").at(0);
			s.spec.erase("at");
			std::string no;
			s.made = Lab::build(s.alone.dump(), no, impl->tables()); // (Stage 148)
			if (!s.made) {
				why = "the save's supply \"" + s.id + "\": " + no;
				return nullptr;
			}
			impl->supplies.push_back(std::move(s));
		}
	}
	for (Item &x : impl->items) {
		if (x.place == Place::Cabinet && x.kind != Kind::Tray) {
			impl->to_storage(x);
		}
	}
	if (!impl->restored_notices) {
		impl->detect(true); // a save from before notices: what the detectors see from now on
	} else {
		impl->sim->restore_tally(std::move(impl->restored_tally));
	}
	return std::unique_ptr<Lab>(new Lab(std::move(impl)));
}


// ------------------------------------------------------------- the save from its records (Stage 177)

namespace {

// (Stage 177) the lab's world as its save holds it
state::SavedLab saved_of(const Lab::Impl &m) {
	const World &w = m.world();
	state::SavedLab out;
	out.step = w.step();
	out.ticks = w.ticks();
	out.species = w.species().species_count(); // a save is for the data it was made with
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		const CellId id{ c };
		out.cells.push_back(state::SavedCell{ w.cell_name(id), w.meta(id), w.snapshot_cell(id) });
	}
	out.edges.assign(w.edges().begin(), w.edges().end());
	out.heat = m.sim->heat_remainders();
	out.reaction = m.sim->reaction_remainders();
	out.nucleation = m.sim->nucleation_remainders();
	out.work = m.sim->work_remainders();
	for (const auto &[key, rest] : m.sim->carried()) {
		out.carried.emplace_back(key, rest);
	}
	out.flows = m.sim->flows();
	return out;
}

// a save's world built again: its cells and edges (a save made with fewer species is the same table's first: Stage 43)
bool build_cells(World::Builder &b, const state::SavedLab &saved, size_t species, std::string &why) {
	for (const state::SavedCell &cell : saved.cells) {
		const CellMeta &meta = cell.meta;
		const CellId id = meta.reservoir ? b.add_reservoir(cell.name, meta.reservoir_temperature)
				: meta.rigid			 ? b.add_rigid_cell(cell.name, meta.volume)
				: meta.layer			 ? b.add_layer_cell(cell.name)
										 : b.add_cell(cell.name);
		if (meta.tube >= 0) { // (Stage 97, 98) a tube's cell: its span as it was saved
			b.set_slug(id);
		}
		if (meta.gravity) { // (Stage 94)
			b.set_gravity(id);
		}
		if (meta.surface) { // (Stage 100)
			b.set_surface(id);
		}
		if (meta.layer && meta.pressed) { // (Stage 88) a sealed vessel's layer, at its pressure
			b.set_layer_pressure(id, meta.over, meta.volume, meta.cushion);
		}
		if (meta.layer && meta.share > 0.0) { // (Stage 112) a side of a split vessel
			b.set_side(id, meta.share, static_cast<uint8_t>(meta.side & 1), meta.held);
			if (meta.divider.thickness > 0.0) {
				b.set_divider(id, meta.divider);
			}
		}
		if (meta.column_volume > 0.0) { // a column's top (Stage 47), its shape (Stage 51)
			b.set_column(id, meta.column_area, meta.column_volume);
			if (!meta.column_shape.empty()) {
				b.set_column_shape(id, meta.column_rise, meta.column_shape);
			}
		}
		std::vector<int64_t> amount = cell.state.amount, particles = cell.state.particles;
		if (amount.size() > species || particles.size() != amount.size()) {
			why = "the save's cells do not match the species table";
			return false;
		}
		amount.resize(species, 0); // (a retired formula unit's amount the builder takes as its ions: Stage 63)
		particles.resize(species, 0);
		for (size_t s = 0; s < species; ++s) {
			const SpeciesId sp{ static_cast<int32_t>(s) };
			if (amount[s] != 0) {
				b.set_amount(id, sp, Amount{ amount[s] });
			}
			if (particles[s] != 0) {
				b.set_particles(id, sp, particles[s]);
			}
		}
		b.set_energy(id, Energy{ cell.state.energy });
		b.set_mixing(id, meta.mixing);
		b.set_boundary(id, meta.frozen, meta.retired); // (Stage 61)
	}
	for (const Edge &e : saved.edges) {
		b.add_edge_as(e);
	}
	return true;
}

} // namespace

json Lab::Impl::save() const {
	const state::Ctx ctx{ 1, true };
	json out = json::object();
	state::saved_record().write(saved_of(*this), out, ctx);
	json bench = json::object();
	state::bench_record().write(*this, bench, ctx);
	out["bench"] = std::move(bench);
	if (state::save_compare() && out != save_by_hand()) { // (Stage 177) the records write what the hand did
		std::fprintf(stderr, "LAB_SAVE_COMPARE: save: the records write\n%s\nthe hand wrote\n%s\n", out.dump().c_str(), save_by_hand().dump().c_str());
		std::abort();
	}
	return out;
}

std::unique_ptr<Lab> Lab::load(std::string_view save_json, std::string &why, const Tables &tables) {
	json saved;
	try {
		saved = json::parse(save_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the save is not JSON: ") + e.what();
		return nullptr;
	}
	if (!saved.is_object() || saved.value("format", "") != "chem-save/1") {
		why = "the save's \"format\" is not \"chem-save/1\"";
		return nullptr;
	}
	auto impl = std::make_unique<Impl>();
	if (!impl->take_tables(tables, why)) { // (Stage 148)
		return nullptr;
	}
	const SpeciesTable &table = impl->table();
	state::SavedLab top;
	state::Staging stage;
	const state::Ctx ctx{ 1, true, &stage };
	std::optional<World> world;
	try {
		if (!saved.contains("species") || !saved.at("species").is_number_integer()) {
			why = "the save's save has no \"species\"";
			return nullptr;
		}
		// the tables grow only at their end (Stage 43): a save made with fewer species is the same table's first
		const int saved_species = saved.at("species").get<int>();
		if (saved_species < 1 || saved_species > table.species_count()) {
			why = "the save was made with other data: it counts more species than the tables have";
			return nullptr;
		}
		if (!state::saved_record().read(saved, top, ctx, why) || !saved.contains("bench") || !state::bench_record().read(saved.at("bench"), *impl, ctx, why)) {
			why = why.empty() ? "the save has no bench" : why;
			return nullptr;
		}
		for (const state::SavedTrial &st : stage.trials) { // (Stage 39) a controller's trial: its copies made again
			Lab::Impl::Trial t;
			t.part = st.part;
			const int at = impl->find_part(t.part);
			for (size_t k = 0; k < 2; ++k) {
				t.copies[k] = st.copies.is_array() && st.copies.size() == 2 ? Lab::load(st.copies.at(k).dump(), why, impl->tables()) : nullptr; // (Stage 148: on the lab's own tables)
				if (!t.copies[k]) {
					why = why.empty() ? "the save holds a controller's trial that cannot be read" : why;
					return nullptr;
				}
				t.copies[k]->set_checking(false);
				t.copies[k]->impl_->trial = true;
			}
			if (at < 0 || impl->parts[static_cast<size_t>(at)].kind != PartKind::Controller) {
				why = "the save holds a controller's trial that cannot be read";
				return nullptr;
			}
			t.t = st.t;
			t.r = st.r;
			t.distance = st.distance;
			t.basis_g = st.basis_g;
			t.basis_cp = st.basis_cp;
			t.basis_has = st.basis_has;
			t.again = st.again;
			impl->parts[static_cast<size_t>(at)].trying = true;
			impl->trials.push_back(std::move(t));
		}
		for (const Item &x : impl->items) {
			if (x.place == Place::Trash && !x.retired && impl->trash_at(x.id) < 0) {
				why = "the save holds \"" + x.id + "\" in a trash that does not list it";
				return nullptr;
			}
		}
		for (Item &x : impl->items) { // a save from before the slots: each in the first free one
			for (int k = 1; x.place == Place::Outbox && x.slot == 0 && k <= OUTBOX_SLOTS; ++k) {
				x.slot = impl->held_in(k) < 0 ? k : 0;
			}
		}
		World::Builder b(table);
		if (stage.room_pa) { // (Stage 101) its room's pressure
			b.set_room_pressure(*stage.room_pa);
		}
		if (!build_cells(b, top, static_cast<size_t>(saved_species), why)) {
			return nullptr;
		}
		b.set_step(top.step);
		b.set_ticks(top.ticks);
		for (const Item &item : impl->items) {
			if (item.kind == Kind::Tray) {
				b.set_spill(item.cell);
			}
		}
		world = b.set_saved().build(&why); // (Stage 132: a world mid-run)
	} catch (const std::exception &e) {
		why = std::string("the save is malformed: ") + e.what();
		return nullptr;
	}
	if (!world) {
		why = "the save cannot be restored: " + why;
		return nullptr;
	}
	const auto cells = static_cast<int32_t>(world->cell_count());
	const auto edge_count = static_cast<int32_t>(world->edges().size());
	const auto item_count = static_cast<int>(impl->items.size());
	for (const Item &item : impl->items) {
		const bool refs = (item.kind == Kind::Viewer || item.kind == Kind::Thermal || item.kind == Kind::Meter || item.kind == Kind::Supply || item.kind == Kind::Led || item.kind == Kind::Resistor || stands_under(item.kind) ? item.cell.index < 0 : item.cell.index >= 0 && item.cell.index < cells) && item.mouth.index < edge_count && item.heats.index < edge_count && item.joint.index < edge_count && item.stirs.index < edge_count && item.plunges.index < edge_count && item.pump.index < edge_count && item.pump_work.index < edge_count && item.tubing.index < edge_count && item.tube < item_count &&
				item.under < item_count && item.on < item_count && item.holds < item_count && item.drains_to < item_count;
		const Item::Spirit &sp = item.spirit; // (Stage 124)
		const bool spirit = !sp.on ||
				(sp.fuel.index >= 0 && sp.fuel.index < cells && sp.wick.index >= 0 && sp.wick.index < cells && sp.air.index >= 0 && sp.air.index < edge_count && sp.plume.index >= 0 &&
						sp.plume.index < edge_count && sp.radiates.index >= 0 && sp.radiates.index < edge_count && sp.match.index < edge_count && sp.feed.index >= 0 && sp.feed.index < edge_count);
		if (!refs || !spirit) {
			why = "the save's items point outside the world";
			return nullptr;
		}
	}
	if (impl->air.index < 0 || impl->air.index >= cells || impl->room.index < 0 || impl->room.index >= cells || impl->mains.index >= cells) {
		why = "the save's room is not in its world";
		return nullptr;
	}
	impl->sim.emplace(std::move(*world), impl->own_reactions); // (a copy: the lab keeps its own, in their order)
	impl->sim->set_guiding(true); // (Stage 117)
	impl->sim->set_checking(false);
	impl->sim->set_solving(solve_asked()); // (Stage 158)
	scale_guide(*impl->sim); // (Stage 161)
	impl->sim->restore_remainders(std::move(top.heat), std::move(top.reaction), std::move(top.nucleation), std::move(top.work));
	if (!top.carried.empty()) { // (Stage 116)
		impl->sim->restore_carried(std::map<uint64_t, double>(top.carried.begin(), top.carried.end()));
	}
	for (state::SavedTubing &st : stage.tubings) { // (Stage 97) glass tubing: each tube made again of its cells and edges
		Impl::Tubing t = std::move(st.tubing);
		std::vector<CellId> row;
		std::vector<EdgeId> runs;
		std::vector<double> spans;
		bool read = true;
		for (const int32_t c : st.cells) {
			row.push_back(CellId{ c });
			read = read && c >= 0 && c < cells;
			spans.push_back(read ? top.cells[static_cast<size_t>(c)].meta.volume : 0.0);
		}
		for (const int32_t e : st.runs) {
			runs.push_back(EdgeId{ e });
		}
		if (t.from >= item_count || t.to >= item_count || (t.stem ? t.from < 0 || t.to >= 0 : (t.from < 0) != (t.to < 0))) {
			why = "the save's tubing \"" + t.id + "\" is on no syringes";
			return nullptr;
		}
		read = read && t.a.item < item_count && t.b.item < item_count;
		if (read) {
			t.tube = impl->world().adopt_tube(tubing::plane_path(t.points, st.bend), st.bore, row, runs, spans, EdgeId{ st.end_a }, EdgeId{ st.end_b }, t.off);
		}
		if (t.tube < 0) {
			why = "the save's tubing \"" + t.id + "\" is not one";
			return nullptr;
		}
		if (st.gel && impl->world().set_tube_gel(t.tube, true) != Refusal::None) { // (Stage 110)
			why = "the save's tubing \"" + t.id + "\" cannot hold a gel";
			return nullptr;
		}
		impl->tubings.push_back(std::move(t));
	}
	if (!stage.tubings.empty()) {
		for (const tubing::Standing &s : impl->standing()) {
			impl->stood.push_back(Impl::Stood{ s.item, s.x, s.base });
		}
		impl->spilled_ml = impl->liquid_m3(impl->world().snapshot_cell(impl->air), impl->kelvin(impl->air)) * 1e6; // (told of already)
	}
	for (size_t c = 0; c < top.cells.size(); ++c) { // (Stage 79) the pistons
		const Piston &p = top.cells[c].meta.piston;
		if (p.area > 0.0 && impl->world().set_piston(CellId{ static_cast<int32_t>(c) }, p) != Refusal::None) {
			why = "the save's piston is not one";
			return nullptr;
		}
	}
	if (!top.flows.energy.empty()) {
		impl->sim->restore_flows(std::move(top.flows));
	}
	for (Item &x : impl->items) {
		if (!x.rings.empty() && x.contacts.empty()) {
			std::vector<CellId> column{ x.cell };
			for (const CellId c : impl->layers_of(x)) {
				column.push_back(c);
			}
			impl->find_contacts(x, column);
		}
	}
	if (impl->mid_step) {
		impl->world().resume_step();
	}
	impl->genesis = totals(table, impl->world().snapshot());
	for (const state::SavedSupply &st : stage.supplies) {
		Impl::Supply s;
		s.id = st.id;
		s.copies = st.copies;
		s.alone = st.bench;
		s.spec = s.alone.at("items").at(0);
		s.spec.erase("at");
		std::string no;
		s.made = Lab::build(s.alone.dump(), no, impl->tables()); // (Stage 148)
		if (!s.made) {
			why = "the save's supply \"" + s.id + "\": " + no;
			return nullptr;
		}
		impl->supplies.push_back(std::move(s));
	}
	for (Item &x : impl->items) {
		if (x.place == Place::Cabinet && x.kind != Kind::Tray) {
			impl->to_storage(x);
		}
	}
	if (!impl->restored_notices) {
		impl->detect(true); // a save from before notices: what the detectors see from now on
	} else {
		impl->sim->restore_tally(std::move(impl->restored_tally));
	}
	auto lab = std::unique_ptr<Lab>(new Lab(std::move(impl)));
	if (state::save_compare()) { // (Stage 177) the records read what the hand did: the same lab, by its text and digest
		std::string hand_why;
		const auto hand = load_by_hand(save_json, hand_why, tables);
		if (!hand || hand->impl_->save_by_hand() != lab->impl_->save_by_hand() || hand->digest() != lab->digest()) {
			std::fprintf(stderr, "LAB_SAVE_COMPARE: load: the records and the hand (%s) read other labs\n", hand_why.c_str());
			std::abort();
		}
	}
	return lab;
}

} // namespace lab
