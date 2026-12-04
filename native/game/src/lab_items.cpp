// supplies, taking, finding, readings, notes, loggers, goals (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "state_tables.hpp"

namespace lab {

auto Lab::Impl::find_supply(std::string_view id) const -> int {
	for (size_t s = 0; s < supplies.size(); ++s) {
		if (supplies[s].id == id) {
			return static_cast<int>(s);
		}
	}
	return -1;
}

auto Lab::Impl::storage_slot() const -> int {
	for (int k = 1;; ++k) {
		bool used = goal_in(k) >= 0;
		for (const Item &x : items) {
			used = used || (x.place == Place::Outbox && x.slot == k);
		}
		if (!used) {
			return k;
		}
	}
}

auto Lab::Impl::to_storage(Item &x) -> void {
	x.place = Place::Outbox;
	x.slot = 0;
	x.slot = storage_slot();
	x.col = x.row = -1;
}

auto Lab::Impl::take(size_t s, std::string &why) -> int {
	Supply &sup = supplies[s];
	if (!boundary(why)) {
		return -1;
	}
	Impl &t = *sup.made->impl_;
	const int ti = t.find(sup.id);
	if (ti < 0) {
		why = "the supply \"" + sup.id + "\" has no template";
		return -1;
	}
	std::string id = sup.id;
	const auto ever = [&](const std::string &name) { return std::any_of(items.begin(), items.end(), [&](const Item &x) { return x.id == name; }); };
	for (int n = 2; ever(id) || find_part(id) >= 0 || find_binned(id) >= 0 || find_goal(id) >= 0 || (id != sup.id && find_supply(id) >= 0); ++n) {
		id = sup.id + std::to_string(n);
	}
	World &w = world();
	const World &tw = t.world();
	const size_t cells = static_cast<size_t>(tw.cell_count());
	std::vector<int32_t> cell(cells, -1);
	std::vector<uint8_t> own(cells, 0);
	cell[static_cast<size_t>(t.room.index)] = room.index;
	cell[static_cast<size_t>(t.air.index)] = air.index;
	if (t.mains.index >= 0 && mains.index >= 0) {
		cell[static_cast<size_t>(t.mains.index)] = mains.index;
	}
	std::vector<uint8_t> skip(cells, 0); // (the template bench's own tray)
	for (const Item &x : t.items) {
		if (x.kind == Kind::Tray) {
			skip[static_cast<size_t>(x.cell.index)] = 1;
		}
	}
	const auto renamed = [&](const std::string &name) { return name.rfind(sup.id, 0) == 0 ? id + name.substr(sup.id.size()) : id + "." + name; };
	for (size_t c = 0; c < cells; ++c) {
		if (cell[c] >= 0 || skip[c] || tw.meta(CellId{ static_cast<int32_t>(c) }).layer) {
			continue;
		}
		Refusal r = Refusal::None;
		const CellId added = w.add_cell(renamed(tw.cell_name(CellId{ static_cast<int32_t>(c) })), tw.meta(CellId{ static_cast<int32_t>(c) }), &r);
		if (r != Refusal::None) {
			why = "the supply \"" + sup.id + "\" cannot be taken out: a cell is refused";
			return -1;
		}
		cell[c] = added.index;
		own[c] = 1;
	}
	for (bool grew = true; grew;) { // its column's layers, each under the one over it
		grew = false;
		for (const Edge &e : tw.edges()) {
			const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
			if (e.open && e.column && cell[a] < 0 && cell[b] >= 0) {
				Refusal r = Refusal::None;
				const CellId added = w.add_layer_under(CellId{ cell[b] }, &r);
				if (r != Refusal::None) {
					why = "the supply \"" + sup.id + "\" cannot be taken out: a layer is refused";
					return -1;
				}
				cell[a] = added.index;
				own[a] = 1;
				grew = true;
			}
		}
	}
	Snapshot in;
	for (size_t c = 0; c < cells; ++c) {
		const CellId from{ static_cast<int32_t>(c) };
		if (!own[c] || tw.meta(from).reservoir) {
			continue;
		}
		const CellState &st = tw.snapshot_cell(from);
		if (w.supply(CellId{ cell[c] }, st) != Refusal::None) {
			why = "the supply \"" + sup.id + "\" cannot be taken out: what it holds is refused";
			return -1;
		}
		in.cells.push_back(st);
	}
	supplied = plus(supplied, totals(table(), in));
	std::vector<int32_t> edge(tw.edges().size(), -1);
	for (size_t i = 0; i < tw.edges().size(); ++i) {
		const Edge &e = tw.edges()[i];
		const int32_t a = cell[static_cast<size_t>(e.a.index)], b = cell[static_cast<size_t>(e.b.index)];
		if (!e.open || a < 0 || b < 0 || (!own[static_cast<size_t>(e.a.index)] && !own[static_cast<size_t>(e.b.index)])) {
			continue; // (the template's own room: its air's edge to it is not the copy's)
		}
		if (e.column) {
			edge[i] = column_edge(CellId{ a }, CellId{ b }).index;
			continue;
		}
		EdgeId joined;
		const Refusal r = e.drain ? w.connect_drain(CellId{ a }, CellId{ b }, &joined) : w.connect(CellId{ a }, CellId{ b }, e.phases, &joined, e.conductance);
		if (r != Refusal::None) {
			why = "the supply \"" + sup.id + "\" cannot be taken out: an edge is refused";
			return -1;
		}
		if (e.drain) {
			w.set_drain(joined, e.rate, e.carried, e.solids_rate);
			w.set_conductance(joined, e.conductance);
		}
		if (e.exchange > 0.0) {
			w.set_exchange(joined, e.exchange);
		}
		if (e.convection > 0.0) { // (Stage 111)
			w.set_convection(joined, e.convection);
		}
		if (e.power != 0.0) {
			w.set_power(joined, e.power);
		}
		edge[i] = joined.index;
	}
	const auto cell_of = [&](CellId c) { return c.index < 0 ? c : CellId{ cell[static_cast<size_t>(c.index)] }; };
	const auto edge_of = [&](EdgeId e) { return e.index < 0 ? e : EdgeId{ edge[static_cast<size_t>(e.index)] }; };
	Item x = t.items[static_cast<size_t>(ti)];
	x.id = id;
	x.cell = cell_of(x.cell);
	for (CellId &r : x.rings) {
		r = cell_of(r);
	}
	for (Item::Contact &k : x.contacts) {
		k.cell = cell_of(k.cell);
		k.edge = edge_of(k.edge);
	}
	for (EdgeId &e : x.outside) {
		e = edge_of(e);
	}
	x.mouth = edge_of(x.mouth);
	x.heats = edge_of(x.heats);
	x.joint = edge_of(x.joint);
	x.pour = edge_of(x.pour);
	x.stirs = edge_of(x.stirs);
	x.plunges = edge_of(x.plunges);
	if (x.spirit.on) { // (Stage 124) a spirit burner's cells and edges
		x.spirit.fuel = cell_of(x.spirit.fuel);
		x.spirit.wick = cell_of(x.spirit.wick);
		for (EdgeId *e : { &x.spirit.air, &x.spirit.plume, &x.spirit.radiates, &x.spirit.match, &x.spirit.feed }) {
			*e = edge_of(*e);
		}
	}
	x.tube = -1;
	x.tubing = EdgeId{};
	x.under = x.on = x.holds = x.drains_to = x.pours_into = -1;
	x.wall_amounts.clear();
	x.walls_were.clear();
	forget_walls(x);
	to_storage(x);
	items.push_back(std::move(x));
	if (syringe_of(items.back()) != nullptr) { // (Stage 79) its plunger as the template's, its hand's edge the room's
		fit_piston(items.back());
	}
	if (chamber_of(items.back()) != nullptr) { // (Stage 101) a bell jar: its stopcock a conduit again, its pump's work from the mains
		Item &jar = items.back();
		if (jar.mouth.index >= 0 && w.disconnect(jar.mouth) == Refusal::None) {
			jar.mouth = EdgeId{};
		}
		if (!jar.screwed && jar.mouth.index < 0) {
			open_mouth(jar);
		}
		jar.pump = edge_of(jar.pump);
		jar.pump_work = EdgeId{};
		if (jar.pump.index >= 0) {
			w.connect(mains, air, PHASES_NONE, &jar.pump_work, 0.0);
		}
		set_pumping(jar, false);
	}
	if (thermometer_of(items.back()) != nullptr) { // (Stage 100) its glass's edge the room's, and its stem made here
		std::string no;
		fit_glass(items.back());
		lay_stem(static_cast<int>(items.size() - 1), true, no);
	}
	++sup.copies;
	last_taken = id;
	read_view.valid = false;
	return static_cast<int>(items.size() - 1);
}

auto Lab::Impl::find_or_take(const std::string &id, std::string &why) -> int {
	const int at = find(id);
	if (at >= 0 || find_part(id) >= 0) {
		return at;
	}
	const int s = find_supply(id);
	return s < 0 ? -1 : take(static_cast<size_t>(s), why);
}

auto Lab::Impl::find(const std::string &id) const -> int {
	for (size_t i = 0; i < items.size(); ++i) {
		if (items[i].id == id && !items[i].retired) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::find_part(const std::string &id) const -> int {
	for (size_t i = 0; i < parts.size(); ++i) {
		if (parts[i].id == id) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::find_binned(const std::string &id) const -> int {
	for (size_t i = 0; i < binned.size(); ++i) {
		if (binned[i].id == id) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::reading(const Quantity &q) const -> std::optional<double> {
	if (q.what == "met") { // a goal (§13.5)
		const int g = find_goal(q.item);
		return g >= 0 ? std::optional<double>(goal_met(goals[static_cast<size_t>(g)]) ? 1.0 : 0.0) : std::nullopt;
	}
	const int i = find(q.item);
	if (i < 0) {
		return std::nullopt;
	}
	// (Stage 53) a view is built once a step for each item and kind: monitors that read one item at one step read one view
	const bool bubbling = q.what == "bubbles_cm";
	if (!read_view.valid || read_view.step != world().step() || read_view.item != i || read_view.bubbling != bubbling) {
		read_view.view.table = own_table; // (Stage 148)
		read_view.view.items.clear();
		read_view.view.items.push_back(item_view(items[static_cast<size_t>(i)], false, bubbling));
		read_view.valid = true;
		read_view.step = world().step();
		read_view.item = i;
		read_view.bubbling = bubbling;
	}
	return measure(read_view.view, q);
}

auto Lab::Impl::note_reading(const Quantity &q, bool &instrument) const -> std::optional<double> {
	const int i = find(q.item);
	instrument = false;
	if (i < 0) {
		return std::nullopt;
	}
	LabView one = named_view();
	one.instruments = instruments;
	one.seed = seed;
	one.items.push_back(item_view(items[static_cast<size_t>(i)], false, q.what == "bubbles_cm"));
	return lab::reading(one, q, instrument);
}

auto Lab::Impl::record_note(const Quantity &q, const std::string &label, std::string &why) -> bool {
	bool instrument = false;
	const std::optional<double> v = note_reading(q, instrument);
	if (!v) {
		why = instruments ? "no instrument reads " + label_of(q) + ": a student sees only what instruments read" : "there is no " + label_of(q) + " to read";
		return false;
	}
	notebook.push_back(NoteEntry{ static_cast<int64_t>(world().step()), world().ticks(), label.empty() ? label_of(q) : label, q, *v, unit(q), instrument });
	if (notebook.size() > NOTEBOOK_MOST) {
		notebook.erase(notebook.begin());
	}
	return true;
}

auto Lab::Impl::quantity_of_command(const json &c, Quantity &q, std::string &why) -> bool {
	if (!c.contains("item") || !c.at("item").is_string() || !c.contains("what") || !c.at("what").is_string()) {
		why = "a reading names its \"item\" and \"what\"";
		return false;
	}
	q.item = c.at("item").get<std::string>();
	q.what = c.at("what").get<std::string>();
	q.measure = c.value("measure", "g");
	return true;
}

auto Lab::Impl::follow_loggers() -> void {
	for (NoteLogger &l : loggers) {
		if (world().ticks() >= l.next) {
			std::string no;
			record_note(l.quantity, l.label, no);
			const int64_t n = std::max<int64_t>(1, ticks_of(l.every_s));
			l.next = (world().ticks() / n + 1) * n; // (the next whole multiple)
		}
	}
}

auto Lab::Impl::find_goal(const std::string &id) const -> int {
	for (size_t g = 0; g < goals.size(); ++g) {
		if (goals[g].id == id) {
			return static_cast<int>(g);
		}
	}
	return -1;
}

auto Lab::Impl::goal_in(int slot) const -> int {
	for (size_t g = 0; g < goals.size(); ++g) {
		if (goals[g].slot == slot) {
			return static_cast<int>(g);
		}
	}
	return -1;
}

auto Lab::Impl::held_in(int slot) const -> int {
	for (size_t i = 0; i < items.size(); ++i) {
		if (items[i].place == Place::Outbox && items[i].slot == slot) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::goal_met(const Goal &g) const -> bool {
	const int i = held_in(g.slot);
	if (i < 0 || g.terms.empty()) {
		return false;
	}
	for (const GoalTerm &t : g.terms) {
		const std::optional<double> v = reading(Quantity{ items[static_cast<size_t>(i)].id, t.quantity.what, t.quantity.measure });
		if (!v || !meets(t.comparison, *v, std::nullopt)) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::detect_goals(bool quiet) -> void {
	for (Goal &g : goals) {
		const bool now = goal_met(g);
		if (now != g.met) {
			g.met = now;
			if (!quiet) {
				note(now ? Notice::Event : Notice::Warning, g.id, (now ? "goal met: " : "goal no longer met: ") + g.name);
			}
		}
	}
}

auto Lab::Impl::terms_from(const json &j, std::vector<GoalTerm> &out, std::string &why) const -> bool {
	if (!j.is_array() || j.empty() || j.size() > 8) {
		why = "a goal has \"terms\": one to eight of {\"quantity\": {\"what\", \"measure\"}, \"compare\", \"value\" | \"values\"}";
		return false;
	}
	out.clear();
	for (const json &t : j) {
		GoalTerm term;
		if (!t.is_object() || !t.contains("quantity") || !t.at("quantity").is_object() || !t.at("quantity").contains("what") || !t.at("quantity").at("what").is_string()) {
			why = "a goal's term names a \"quantity\": {\"what\", \"measure\"}";
			return false;
		}
		term.quantity.what = t.at("quantity").at("what").get<std::string>();
		term.quantity.measure = t.at("quantity").value("measure", std::string("g"));
		if (term.quantity.what == "met" || !valid(table(), term.quantity, why)) {
			why = why.empty() ? "a goal's term is a quantity of what is handed in" : why;
			return false;
		}
		if (!t.contains("compare") || !t.at("compare").is_string() || !op_of(t.at("compare").get<std::string>(), term.comparison.op) || term.comparison.op == Comparison::Reaches) {
			why = "a goal's term compares: \"compare\" is above, below, at_least, at_most, between or outside";
			return false;
		}
		const char *key = two_values(term.comparison.op) ? "values" : "value";
		if (two_values(term.comparison.op) ? !(t.contains("values") && t.at("values").is_array() && t.at("values").size() == 2 && t.at("values")[0].is_number() && t.at("values")[1].is_number())
										   : !(t.contains("value") && t.at("value").is_number())) {
			why = std::string("a goal's term compares with \"") + key + "\"";
			return false;
		}
		term.comparison.a = two_values(term.comparison.op) ? t.at("values")[0].get<double>() : t.at("value").get<double>();
		term.comparison.b = two_values(term.comparison.op) ? t.at("values")[1].get<double>() : 0.0;
		if (!valid(term.comparison, why)) {
			return false;
		}
		out.push_back(term);
	}
	return true;
}

auto Lab::Impl::terms_json(const std::vector<GoalTerm> &terms, bool exact) -> json {
	static const char *const OPS[] = { "above", "below", "at_least", "at_most", "reaches", "between", "outside" };
	json out = json::array();
	for (const GoalTerm &t : terms) {
		json j{ { "quantity", { { "what", t.quantity.what }, { "measure", t.quantity.measure } } }, { "compare", OPS[static_cast<int>(t.comparison.op)] } };
		const auto num = [exact](double v) { return exact ? json(bits(v)) : json(v); };
		if (two_values(t.comparison.op)) {
			j["values"] = { num(t.comparison.a), num(t.comparison.b) };
		} else {
			j["value"] = num(t.comparison.a);
		}
		out.push_back(j);
	}
	return out;
}

auto Lab::Impl::slot_of(const json &c, int &slot, std::string &why) -> bool {
	if (!c.contains("slot") || !c.at("slot").is_number_integer() || c.at("slot").get<int>() < 1 || c.at("slot").get<int>() > OUTBOX_SLOTS) {
		why = "a \"slot\" of the outbox is 1 to 6";
		return false;
	}
	slot = c.at("slot").get<int>();
	return true;
}

auto Lab::Impl::goals_json(bool exact) const -> json {
	json list = json::array();
	for (const Goal &g : goals) {
		json o = json::object();
		state::goal_record().write(g, o, state::Ctx{ 1, exact });
		if (!exact) {
			o["met"] = goal_met(g); // (a report: whether it is met now)
		}
		list.push_back(std::move(o));
	}
	if (state::save_compare()) { // (Stage 177) the records write what the hand did
		json hand = json::array();
		for (const Goal &g : goals) {
			hand.push_back({ { "id", g.id }, { "name", g.name }, { "slot", g.slot }, { "game", g.game }, { "terms", terms_json(g.terms, exact) }, { "met", exact ? g.met : goal_met(g) } });
		}
		if (hand != list) {
			std::fprintf(stderr, "LAB_SAVE_COMPARE: goals: the records write\n%s\nthe hand wrote\n%s\n", list.dump().c_str(), hand.dump().c_str());
			std::abort();
		}
	}
	return list;
}

auto Lab::Impl::goals_from(const json &list, int64_t count, std::string &why) -> bool {
	const size_t had = goals.size();
	if (!list.is_array()) {
		why = "the save's goals are not a list";
		return false;
	}
	for (const json &x : list) {
		Goal g;
		if (!x.is_object() || !state::goal_record().read(x, g, state::Ctx{}, why)) {
			why = why.empty() ? "the save holds a goal that cannot be read" : why;
			return false;
		}
		goals.push_back(std::move(g));
	}
	if (state::save_compare()) { // (Stage 177) and reads what the hand did
		std::vector<Goal> hand;
		std::string hand_why;
		if (!goals_by_hand(list, hand, hand_why) || !std::equal(hand.begin(), hand.end(), goals.begin() + static_cast<std::ptrdiff_t>(had), goals.end())) {
			std::fprintf(stderr, "LAB_SAVE_COMPARE: goals read differ (%s)\n", hand_why.c_str());
			std::abort();
		}
	}
	goals_made = count;
	return true;
}

// (Stage 177) the goals as the save read them by hand, until their records (LAB_SAVE_COMPARE)
auto Lab::Impl::goals_by_hand(const json &list, std::vector<Goal> &out, std::string &why) const -> bool {
	for (const json &x : list) {
		Goal g;
		g.id = x.at("id").get<std::string>();
		g.name = x.at("name").get<std::string>();
		g.slot = x.at("slot").get<int>();
		g.game = x.at("game").get<bool>();
		g.met = x.at("met").get<bool>();
		for (const json &t : x.at("terms")) {
			json plain = t; // the values back from their bits
			const auto back = [&](json &v) {
				double d = 0.0;
				if (!from_bits(v, d)) {
					return false;
				}
				v = d;
				return true;
			};
			if ((plain.contains("value") && !back(plain["value"])) || (plain.contains("values") && (!back(plain["values"][0]) || !back(plain["values"][1])))) {
				why = "the save holds a number that is not one";
				return false;
			}
			std::vector<GoalTerm> one;
			if (!terms_from(json::array({ plain }), one, why)) {
				return false;
			}
			g.terms.push_back(one[0]);
		}
		out.push_back(g);
	}
	return true;
}

} // namespace lab
