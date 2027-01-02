// supplies, taking, finding, readings, notes, loggers, goals (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "chem/math.hpp"
#include "kinds.hpp"
#include "lab_impl.hpp"
#include "lab/conditions.hpp"
#include "lab/reasons.hpp"
#include "state_tables.hpp"

#include <bit>
#include <cstdio>
#include <map>
#include <set>

namespace lab {

// ------------------------------------------------------------- supplies' templates as patterns (Stage 188)

namespace {

std::atomic<uint64_t> patterns_built{ 0 };

void put_u64(std::string &out, uint64_t v) {
	out.append(reinterpret_cast<const char *>(&v), sizeof v);
}
void put_double(std::string &out, double v) {
	put_u64(out, std::bit_cast<uint64_t>(v));
}

} // namespace

uint64_t supply_templates_built() {
	return patterns_built.load();
}

auto Lab::Impl::tables_key() const -> std::string {
	std::string out;
	put_u64(out, static_cast<uint64_t>(reinterpret_cast<uintptr_t>(opened_table))); // (Stage 362: a pattern on the tables opened on)
	put_u64(out, opened_reactions.size());
	for (const Reaction &r : opened_reactions) {
		put_u64(out, r.id().size());
		out.append(r.id());
		const Kinetics &k = r.kinetics();
		put_u64(out, static_cast<uint64_t>(k.law));
		put_u64(out, static_cast<uint64_t>(static_cast<uint32_t>(k.in.index)));
		put_u64(out, static_cast<uint64_t>(static_cast<uint32_t>(k.driver.index)));
		if (k.nuclei_share > 0.0) { // (Stage 914: an autocatalytic law's alone, so that the others' stand as they were)
			put_u64(out, std::bit_cast<uint64_t>(k.nuclei_share));
		}
		if (k.film > 0.0) { // (Stage 1168: a scale's alone)
			put_u64(out, std::bit_cast<uint64_t>(k.film));
		}
		if (k.catalyst_full > 0.0) { // (Stage 911: a catalysed law's alone)
			put_u64(out, std::bit_cast<uint64_t>(k.catalyst_full));
		}
		if (k.share_order > 0.0) { // (Stage 1037)
			put_u64(out, std::bit_cast<uint64_t>(k.share_order));
		}
		for (const double v : { k.prefactor, k.activation, k.nucleation, k.nucleation_order, k.driver_order, k.secondary, k.secondary_order, k.nucleation_barrier }) {
			put_double(out, v);
		}
		put_u64(out, r.terms().size());
		for (const Term &t : r.terms()) {
			put_u64(out, static_cast<uint64_t>(static_cast<uint32_t>(t.species.index)));
			put_u64(out, static_cast<uint64_t>(static_cast<uint32_t>(t.nu)));
		}
	}
	return out;
}

auto Lab::Impl::pattern_of(const json &alone, const std::string &key, std::string &why) const -> std::shared_ptr<const Pattern> {
	// the process's patterns by their tables and their bench, each kept while a lab holds it
	static std::mutex guard;
	static std::map<std::string, std::weak_ptr<const Pattern>> kept;
	const std::string text = alone.dump();
	const std::string whole = key + '\0' + text;
	{
		const std::lock_guard<std::mutex> lock(guard);
		const auto at = kept.find(whole);
		if (at != kept.end()) {
			if (std::shared_ptr<const Pattern> held = at->second.lock()) {
				return held;
			}
		}
	}
	std::unique_ptr<Lab> built = Lab::build(text, why, tables());
	if (!built) {
		return nullptr;
	}
	auto pattern = std::make_shared<Pattern>();
	pattern->lab = std::move(built);
	patterns_built.fetch_add(1);
	const std::lock_guard<std::mutex> lock(guard);
	std::weak_ptr<const Pattern> &slot = kept[whole];
	if (std::shared_ptr<const Pattern> other = slot.lock()) {
		return other; // (built meanwhile on another thread: one is kept)
	}
	slot = pattern;
	std::erase_if(kept, [](const auto &entry) { return entry.second.expired(); });
	return pattern;
}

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
	if (sup.stock >= 0 && sup.copies >= sup.stock) { // (Stage 1206, GAME_SPEC §13.10) the bench gave all it gives
		why = refuse("supply_none_left", "none of \"{id}\" is left: the bench gives {n}", { { "id", sup.id }, { "n", std::to_string(sup.stock) } });
		return -1;
	}
	const int made_at = graft(*sup.made, sup.id, why);
	supplies[s].copies += made_at >= 0 ? 1 : 0;
	return made_at;
}

auto Lab::Impl::graft(const Pattern &pattern, const std::string &of, std::string &why) -> int {
	if (!boundary(why)) {
		return -1;
	}
	const Impl &t = *pattern.lab->impl_; // (Stage 188: shared, only read)
	// (Stage 188) its items' caches are filled by a view of it on another thread: read under the same lock
	const std::lock_guard<std::mutex> viewing(pattern.viewing);
	const int ti = t.find(of);
	if (ti < 0) {
		why = refuse("supply_has_no_template", "the supply \"{id}\" has no template", { { "id", of } });
		return -1;
	}
	std::string id = of;
	const auto ever = [&](const std::string &name) { return std::any_of(items.begin(), items.end(), [&](const Item &x) { return x.id == name; }); };
	for (int n = 2; ever(id) || find_part(id) >= 0 || find_binned(id) >= 0 || find_goal(id) >= 0 || (id != of && find_supply(id) >= 0); ++n) {
		id = of + std::to_string(n);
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
	const auto renamed = [&](const std::string &name) { return name.rfind(of, 0) == 0 ? id + name.substr(of.size()) : id + "." + name; };
	for (size_t c = 0; c < cells; ++c) {
		if (cell[c] >= 0 || skip[c] || tw.meta(CellId{ static_cast<int32_t>(c) }).layer) {
			continue;
		}
		Refusal r = Refusal::None;
		const CellId added = w.add_cell(renamed(tw.cell_name(CellId{ static_cast<int32_t>(c) })), tw.meta(CellId{ static_cast<int32_t>(c) }), &r);
		if (r != Refusal::None) {
			why = refuse("supply_cannot_taken_out_cell_refused", "the supply \"{id}\" cannot be taken out: a cell is refused", { { "id", of } });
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
					why = refuse("supply_cannot_taken_out_layer_refused", "the supply \"{id}\" cannot be taken out: a layer is refused", { { "id", of } });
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
			why = refuse("supply_cannot_taken_out_what_holds", "the supply \"{id}\" cannot be taken out: what it holds is refused", { { "id", of } });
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
		// (Stage 780) with its conduit and feet, as the template's: a syringe's nozzle and pinhole are no gas path
		const uint8_t foot = static_cast<uint8_t>((e.port_a == 0.0 ? 1u : 0u) | (e.port_b == 0.0 ? 2u : 0u));
		const Refusal r = e.drain ? w.connect_drain(CellId{ a }, CellId{ b }, &joined) : w.connect(CellId{ a }, CellId{ b }, e.phases, e.conduit, foot, &joined, e.conductance);
		if (r != Refusal::None) {
			why = refuse("supply_cannot_taken_out_edge_refused", "the supply \"{id}\" cannot be taken out: an edge is refused", { { "id", of } });
			return -1;
		}
		if (e.conduit.count > 0) {
			w.set_ports(joined, e.port_a, e.port_b); // (where its conduit meets each vessel, as the template's)
		}
		if (e.drain) {
			drain_set(w.set_drain(joined, e.rate, e.carried, e.solids_rate));
			drain_set(w.set_drain_from(joined, e.solids_from)); // (Stage 482)
			drain_set(w.set_drain_carried(joined, e.carried_of, e.carried_sizes)); // (Stage 485)
			w.set_conductance(joined, e.conductance);
		}
		if (e.exchange > 0.0) {
			w.set_exchange(joined, e.exchange);
		}
		if (e.convection > 0.0) { // (Stage 111)
			w.set_convection(joined, e.convection);
		}
		if (e.damped_share < 1.0) { // (Stage 721)
			w.set_damped(joined, e.buoyant, e.damped_share);
		}
		if (e.deposit > 0.0) { // (Stage 425)
			w.set_deposit(joined, e.deposit);
		}
		if (e.soot > 0.0) { // (Stage 538)
			w.set_soot(joined, e.soot);
		}
		if (e.glass) { // (Stage 591)
			w.set_glass(joined, true);
		}
		if (e.power != 0.0) {
			w.set_power(joined, e.power);
		}
		edge[i] = joined.index;
	}
	for (size_t i = 0; i < tw.edges().size(); ++i) { // (Stage 514) a burner's feed, once its edge to the air is
		const Edge &e = tw.edges()[i];
		if (e.feeds && edge[i] >= 0 && e.feed_air >= 0 && edge[static_cast<size_t>(e.feed_air)] >= 0) {
			w.set_feed(EdgeId{ edge[i] }, e.feed, EdgeId{ edge[static_cast<size_t>(e.feed_air)] });
		}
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
	if (x.gas.on) { // (Stage 514) a Bunsen's
		x.gas.main = cell_of(x.gas.main);
		x.gas.ideal = cell_of(x.gas.ideal);
		for (EdgeId *e : { &x.gas.feed, &x.gas.air, &x.gas.plume, &x.gas.radiates }) {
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

auto Lab::Impl::level_grams(SpeciesId s, bool stored) const -> double {
	double g = 0.0;
	for (const Item &x : items) {
		g += x.kind == Kind::Vessel && !x.retired && (stored || x.place != Place::Cabinet) && x.place != Place::Trash ? grams(x, s) : 0.0;
	}
	return g;
}

auto Lab::Impl::reading(const Quantity &q) const -> std::optional<double> {
	// (Stage 1550, GAME_SPEC §13.24) the person's four bars: theirs, not any item's, so they are read before any item
	// is looked for and whatever item a goal is judged on is ignored.
	if (q.what == "lungs") {
		return lungs;
	}
	if (q.what == "eyes") {
		return eyes_bar;
	}
	if (q.what == "body") {
		return body_bar;
	}
	if (q.what == "hands") {
		return hands_bar;
	}
	if (q.what == "caution") { // (Stage 1874)
		return caution_bar;
	}
	// (Stage 1550) where a vessel STANDS: on the bench only, not in the cabinet, the outbox or the trash, not on
	// another's mouth, not standing in one, and (Stage 1559) not in the hand: the screen tells the lab of a carry
	// (`lift`, `set_down`), so a vessel carried reads nothing, never the square it is over: a goal asking for a mark
	// is not met by carrying a cup across it, and is met once it is put down.
	if (q.what == "square_x" || q.what == "square_y") {
		for (const Item &i : items) {
			if (i.id == q.item) {
				if (i.place != Place::Bench || i.col < 0 || i.row < 0 || i.in_hand) { // (Stage 1559: nor what is in the hand)
					return std::nullopt;
				}
				return static_cast<double>(q.what == "square_x" ? i.col : i.row);
			}
		}
		return std::nullopt;
	}
	// (Stage 1559, GAME_SPEC §13.24) a thing in the person's hand (lift, set_down); a vessel standing on a mark
	if (q.what == "in_hand") {
		const int at = find(q.item);
		return at < 0 ? std::nullopt : std::optional<double>(items[static_cast<size_t>(at)].in_hand ? 1.0 : 0.0);
	}
	// (Stage 1713) the piece `measure` names is on the person now: 1 or 0
	if (q.what == "worn") {
		return worn.count(q.measure) > 0 ? 1.0 : 0.0;
	}
	// (Stage 1708) the piece `measure` names was worn through the item's last hazardous hold: 1 where that hold asked it
	// and it was on at every step, or the hold asked nothing of it; 0 where it was not, and where the item never had a hazardous hold
	if (q.what == "worn_throughout") {
		const int at = find(q.item);
		if (at < 0) {
			return std::nullopt;
		}
		const Item &i = items[static_cast<size_t>(at)];
		return i.hazard_hold && i.unguarded.count(q.measure) == 0 ? 1.0 : 0.0;
	}
	if (q.what == "on_mark") {
		const int at = find(q.item), m = q.measure.empty() ? -1 : find(q.measure);
		if (at < 0 || m < 0 || items[static_cast<size_t>(m)].kind != Kind::Mark) {
			return std::nullopt;
		}
		const Item &i = items[static_cast<size_t>(at)], &mark = items[static_cast<size_t>(m)];
		const bool stands = i.place == Place::Bench && i.col >= 0 && i.row >= 0 && !i.in_hand;
		if (mark.w > 1 || mark.h > 1) { // (Stage 1799) a mark of a rectangle: the thing stands whole inside it
			return stands && i.col >= mark.col && i.row >= mark.row && i.col + i.w <= mark.col + mark.w && i.row + i.h <= mark.row + mark.h ? 1.0 : 0.0;
		}
		return stands && stands_on_square(i.col, i.row, i.w, i.h, mark.col, mark.row) ? 1.0 : 0.0;
	}
	if (q.what == "met") { // a goal (§13.5)
		const int g = find_goal(q.item);
		return g >= 0 ? std::optional<double>(goal_met(goals[static_cast<size_t>(g)]) ? 1.0 : 0.0) : std::nullopt;
	}
	if (of_level(table(), q)) { // (Stage 1783) a goal of the level: its grams in every vessel, as `measure` reads them of the view
		return level_grams(table().find(q.what), false);
	}
	if (!item_read_view(q)) {
		return std::nullopt;
	}
	if (limits.sensing) {
		// (Stage 214, GAME_SPEC §13.10) a file's sensing by instruments: what an instrument reads, nothing where none does
		read_view.view.instruments = true;
		read_view.view.seed = seed;
		read_view.view.limits = limits;
		bool instrument = false;
		return lab::reading(read_view.view, q, instrument);
	}
	return measure(read_view.view, q);
}

// (Stage 404) what a run's watch reads: the quantity itself, as the tutorial's conditions measure it (no instrument's)
auto Lab::Impl::watch_reading(const Quantity &q) const -> std::optional<double> {
	if (!item_read_view(q)) {
		return std::nullopt;
	}
	read_view.view.instruments = false;
	read_view.view.limits = Limits{};
	return measure(read_view.view, q);
}

// the view of the one item a quantity reads, built once a step for each item and kind (Stage 53: monitors that read one
// item at one step read one view); false where there is no such item
auto Lab::Impl::item_read_view(const Quantity &q) const -> bool {
	const int i = find(q.item);
	if (i < 0) {
		return false;
	}
	const bool bubbling = q.what == "bubbles_cm", lit = coloured(q); // (Stage 288: its liquid's light, only where read)
	if (!read_view.valid || read_view.step != world().step() || read_view.item != i || read_view.bubbling != bubbling || read_view.lit != lit) {
		read_view.view.table = own_table; // (Stage 148)
		read_view.view.items.clear();
		read_view.view.items.push_back(item_view(items[static_cast<size_t>(i)], false, bubbling, lit));
		read_view.lit = lit;
		read_view.valid = true;
		read_view.step = world().step();
		read_view.item = i;
		read_view.bubbling = bubbling;
	}
	return true;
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
	one.limits = limits; // (Stage 214: a quantity the open file withholds is noted by none)
	one.items.push_back(item_view(items[static_cast<size_t>(i)], false, q.what == "bubbles_cm", coloured(q)));
	return lab::reading(one, q, instrument);
}

auto Lab::Impl::record_note(const Quantity &q, const std::string &label, std::string &why) -> bool {
	bool instrument = false;
	const std::optional<double> v = note_reading(q, instrument);
	if (!v) {
		why = instruments ? refuse("no_instrument_reads_student_sees_only", "no instrument reads {value}: a student sees only what instruments read", { { "value", label_of(q) } }) : refuse("no_read", "there is no {value} to read", { { "value", label_of(q) } });
		return false;
	}
	notebook.push_back(NoteEntry{ static_cast<int64_t>(world().step()), world().ticks(), label.empty() ? label_of(q) : label, q, *v, unit(q), instrument });
	// (Stage 1027) whose sample was read, where the instrument takes one (its kind's entry)
	if (const int at = find(q.item); at >= 0) {
		const Item &x = items[static_cast<size_t>(at)];
		if (const KindDef *k = kind_def(x.kind); k != nullptr && k->sample_of != nullptr) {
			notebook.back().of = k->sample_of(*this, x);
		}
	}
	if (notebook.size() > NOTEBOOK_MOST) {
		notebook.erase(notebook.begin());
	}
	return true;
}

auto Lab::Impl::quantity_of_command(const json &c, Quantity &q, std::string &why) -> bool {
	if (!c.contains("item") || !c.at("item").is_string() || !c.contains("what") || !c.at("what").is_string()) {
		why = refuse("reading_names_item_what", "a reading names its \"item\" and \"what\"");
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

// (Stage 1829, GAME_SPEC §13.5 "A goal in its turn")
auto Lab::Impl::goal_turn(const Goal &g) const -> bool {
	const int before = g.after.empty() ? -1 : find_goal(g.after);
	return g.after.empty() || (before >= 0 && goals[static_cast<size_t>(before)].reached);
}

// (Stage 1825, GAME_SPEC §13.5 "A sorting goal") what stands in its rectangle, and the one judgement of it. What is still in the hand
// stands nowhere (on_mark), so the last one is judged as it is let go, not as it is carried over
auto Lab::Impl::sort_goal(Goal &g, bool quiet, bool judge) -> void { // (`judge` false, after a load: read again, never judged by it)
	GoalSort &s = g.sort;
	const auto held = [&](const std::string &id) { return reading(Quantity{ id, "mass_g", "" }).value_or(0.0); }; // (Stage 1864: all it holds, by mass: a jar of powder too)
	if (s.first.size() != s.of.size()) { // as the bench is opened
		s.first.clear();
		for (const std::string &id : s.of) {
			s.first.push_back(held(id));
		}
	}
	s.standing.clear();
	s.low.clear();
	for (size_t k = 0; k < s.of.size(); ++k) {
		// (Stage 1837; the user, 2027-01-01: three in a rectangle and nothing was said) one stands there by its middle, not whole inside, and
		// whatever it still holds: three that stand there are always judged
		const int at = find(s.of[k]), m = find(s.place);
		if (at < 0 || m < 0) {
			continue;
		}
		const Item &i = items[static_cast<size_t>(at)], &mark = items[static_cast<size_t>(m)];
		if (i.place == Place::Bench && i.col >= 0 && i.row >= 0 && !i.in_hand && middle_in(i.col, i.row, i.w, i.h, mark.col, mark.row, mark.w, mark.h)) {
			s.standing.push_back(s.of[k]);
			if (held(s.of[k]) < s.left * s.first[k]) {
				s.low.push_back(s.of[k]);
			}
		}
	}
	const bool told = s.judged; // (said once, as it is judged)
	if (judge && !s.judged && s.standing.size() >= s.right.size()) {
		s.judged = true;
		s.in = s.standing;
		s.few = s.low;
	}
	g.lost = s.judged && !s.passed();
	if (g.lost) {
		const size_t good = s.good(), few = s.few.size(), bad = s.in.size() - good - few;
		std::string &says = g.lost_says;
		says = good == 0 && few == 0 ? (s.in.size() == 1 ? "This does not belong here" : "None of these belongs here") : good == 0 ? "" : std::to_string(good) + (good == 1 ? " of these belongs here" : " of these belong here");
		const auto add = [&](const std::string &part) { says += (says.empty() ? "" : ", ") + part; };
		if (bad > 0 && good > 0) {
			add(std::to_string(bad) + (bad == 1 ? " does not" : " do not"));
		} else if (bad > 0 && few > 0) {
			add(std::to_string(bad) + (bad == 1 ? " of these does not belong here" : " of these do not belong here"));
		}
		if (few > 0) { // (Stage 1837)
			add(std::to_string(few) + (few == 1 ? " has too little left" : " have too little left"));
		}
		says += ". Start the puzzle again.";
		if (!told && !quiet) {
			note(Notice::Warning, g.id, g.name + ": " + g.lost_says);
		}
	}
}

auto Lab::Impl::goal_holds(const Goal &g) const -> bool {
	if (!goal_turn(g)) {
		return false;
	}
	if (!g.sort.place.empty()) {
		return g.sort.passed();
	}
	if (g.item == ANY_VESSEL) { // (Stage 1840) a spoil's: some one vessel, wherever it is, of which all its terms hold
		return std::any_of(items.begin(), items.end(), [&](const Item &x) {
			if (x.kind != Kind::Vessel || x.retired || x.place == Place::Trash) {
				return false;
			}
			return std::all_of(g.terms.begin(), g.terms.end(), [&](const GoalTerm &t) {
				const std::optional<double> v = reading(Quantity{ t.quantity.item.empty() ? x.id : t.quantity.item, t.quantity.what, t.quantity.measure });
				return v && meets(t.comparison, *v, std::nullopt);
			});
		});
	}
	const int i = g.item.empty() ? held_in(g.slot) : find(g.item); // (Stage 1169) a bench vessel where it stands
	// (Stage 1644) A GOAL ABOUT THE PERSON NEEDS NO VESSEL. The four bars (§13.24) are the person's, not a vessel's:
	// `reading` takes them whatever item is named, so a goal or spoil that names no item and no slot was asking about
	// the person all along -- and until now could never hold, since `i` was -1 and it returned false here. A bench
	// could therefore declare "no heat reaches the hands" and be told nothing. With no item named, the terms are read
	// with no item, which is what the person's own quantities want.
	const bool of_person = g.item.empty() && g.slot <= 0;
	if ((i < 0 && !of_person) || g.terms.empty()) {
		return false;
	}
	const std::string of = i >= 0 ? items[static_cast<size_t>(i)].id : std::string();
	for (const GoalTerm &t : g.terms) {
		// (Stage 1840) a spoil's term may name its own thing; and what a spoil's term reads of the whole level counts Storage too: what is
		// put away is not lost
		const Quantity q{ t.quantity.item.empty() ? of : t.quantity.item, t.quantity.what, t.quantity.measure };
		const std::optional<double> v = !g.hint.empty() && of_level(table(), q) ? std::optional<double>(level_grams(table().find(q.what), true)) : reading(q);
		// (Stage 1644) A SAFETY TERM IS JUDGED BY THE WORST ITS BAR HAS READ, not by its reading now. The four bars
		// fill again when nothing is harming the person (Stage 1550), so a goal read in the moment is met again a few
		// minutes after a burn -- Watch played puzzle 2a bare-handed and found exactly that: the hands emptied, and
		// 330 s of standing still took every goal back to met. What a safety goal asks is that nothing reached the
		// person AT ALL, so it asks of the worst. Only the person's bars: a beaker lifted off its mark and put back
		// is not a mistake remembered for ever.
		if (!v) {
			return false; // (read it before reading from it: `worst` may be kept where nothing reads now)
		}
		const double judged = safety_bar(t.quantity.what) && t.worst >= 0.0 ? std::min(*v, t.worst) : *v;
		if (!meets(t.comparison, judged, std::nullopt)) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::goal_met(const Goal &g) const -> bool {
	if (g.kept && g.reached) {
		return true; // (Stage 1802) done, and it stays done
	}
	if (!goal_holds(g)) {
		return false;
	}
	// (Stage 1169) held this long without a break, on the lab's clock (the clock's speed does not change it)
	return g.for_s <= 0.0 || (g.since >= 0 && static_cast<double>(world().ticks() - g.since) >= g.for_s * TICKS_PER_SECOND - 0.5);
}

// (Stage 1170, GAME_SPEC §13, R-LESSON-2) a secret bench is opened once it has game goals and every one is met: a
// latch, never shut again
auto Lab::Impl::open_if_solved() -> void {
	if (!secret_now()) {
		return;
	}
	bool any = false;
	for (const Goal &g : goals) {
		if (g.game && !goal_met(g)) {
			return;
		}
		any = any || g.game;
	}
	secret_solved = any;
}

// (Stage 1227, GAME_SPEC §13.5 "A goal's progress") a term's way from where it was first read to what it compares with:
// 1 where it is met; 0 where it has not moved toward it, or cannot (outside two values: met or not)
//
// (Stage 1758) ONE RULE for every limit, no list of puzzles: a term that BEGAN within what it asks (an at_most that starts
// under its limit) has no way to go -- met at the start, 100; and when it breaks it reads 0 %,
// so a term that began over its limit is progress (the way from the start to the limit), and one that began within it is
// held or broken. Before this a broken limit that began within read "1.0" (v - from over limit - from, clamped), which
// is a goal not met drawn as nearly there.
static double term_progress(const GoalTerm &t, double v, bool *broke = nullptr) {
	if (meets(t.comparison, v, std::nullopt)) {
		return 1.0;
	}
	const Comparison &c = t.comparison;
	if (t.started && meets(c, t.from, std::nullopt) && c.op != Comparison::Reaches) {
		if (broke != nullptr) {
			*broke = true;
		}
		return 0.0; // (a broken limit has no way to go: 0 %, as it began within it)
	}
	double target = c.a;
	if (c.op == Comparison::Outside) {
		return 0.0;
	}
	if (c.op == Comparison::Between) {
		target = v < c.a ? c.a : c.b; // the nearer bound
	}
	const double way = target - t.from;
	return way == 0.0 ? 0.0 : std::clamp((v - t.from) / way, 0.0, 1.0);
}

// (Stage 1513) a term asking for at least an amount: a species' mass, count or moles, or a volume
static bool amount_asked(const GoalTerm &t) {
	const Quantity &q = t.quantity;
	const bool amount = q.measure == "g" || q.measure == "count" || q.measure == "mol" || q.measure == "mL" ||
						(q.what.size() > 3 && q.what.compare(q.what.size() - 3, 3, "_ml") == 0);
	// (what is not an amount, whatever its measure's default: a temperature, a setting, a reading of a kind)
	static const std::set<std::string> not_amounts{ "celsius", "valve", "fill", "ph", "kpa", "pressure", "colour", "labelled", "conductivity", "us_cm", "tap", "holder", "hand_n", "tubes" };
	const bool kept_out = not_amounts.count(q.what) > 0;
	return amount && !kept_out && (t.comparison.op == Comparison::AtLeast || t.comparison.op == Comparison::Above);
}

// (Stage 1814, GAME_SPEC §13.5 "A goal of several parts") a term's share of what it asks, 0 to 1: met 1; an upper limit broken, what
// is asked over what is there; at least an amount, what is there over what is asked. What has no zero to share from (a
// temperature, a pH), or two bounds, keeps its way from where it began
static double term_share(const GoalTerm &t, double v) {
	if (meets(t.comparison, v, std::nullopt)) {
		return 1.0;
	}
	static const std::set<std::string> no_zero{ "celsius", "reading_c", "holder", "ph" };
	const Comparison &c = t.comparison;
	const bool most = c.op == Comparison::AtMost || c.op == Comparison::Below, least = c.op == Comparison::AtLeast || c.op == Comparison::Above;
	if ((!most && !least) || no_zero.count(t.quantity.what) > 0 || c.a < 0.0 || v < 0.0) {
		return term_progress(t, v);
	}
	const double over = most ? v : c.a, under = most ? c.a : v;
	return over > 0.0 ? std::clamp(under / over, 0.0, 0.9999) : 0.0; // (1 only when met)
}

auto Lab::Impl::goal_progress(Goal &g, bool track) const -> void {
	if (!goal_turn(g)) { // (Stage 1829) not its turn: no way yet, and where its terms begin is read when its turn comes
		g.progress = 0.0;
		g.shares.clear();
		return;
	}
	const int i = g.item.empty() ? held_in(g.slot) : find(g.item);
	const bool level = of_level(table(), g); // (Stage 1783) of no one vessel: what every vessel holds
	const bool there = i >= 0 || level;
	const std::string of = i >= 0 ? items[static_cast<size_t>(i)].id : std::string();
	double least = there && !g.terms.empty() ? 1.0 : 0.0;
	// (Stage 1758, the Judge's rule) a broken upper limit on a SOLID (by the kernel's table) lies there and is not gone yet: its way
	// is how much of what came in has gone, not 0, so a salt dissolving rises with it; a heap that just lies reads 0
	bool solid_broke = false;
	double solid_way = 1.0;
	double least_rest = there && !g.terms.empty() ? 1.0 : 0.0;
	const bool several = g.terms.size() > 1;
	double product = 1.0; // (Stage 1814) of the terms' shares
	g.shares.clear();
	for (GoalTerm &t : g.terms) {
		const std::optional<double> v = there ? reading(Quantity{ of, t.quantity.what, t.quantity.measure }) : std::nullopt;
		if (v && !t.started) {
			t.started = true;
			// (Stage 1513, PUZZLES.md §8 rule 3) a slot goal asking for at least an amount measures from what an empty slot
			// holds, 0: 0.54 g of the 0.9 asked handed in at once is 60 %, not where its first hand-in stood
			t.from = !level && g.item.empty() && amount_asked(t) ? 0.0 : *v;
		}
		// (Stage 1644) a safety bar's progress is judged by its WORST, as goal_holds judges it: read as it stands, the
		// chip on a lost goal climbed back as the bar healed -- to a half for 2a's held goals, with the beaker on its
		// mark and the goal unmeetable for ever. The two must answer from the same reading or the screen contradicts itself
		const std::optional<double> judged = v && t.worst >= 0.0 && safety_bar(t.quantity.what) ? std::optional<double>(std::min(*v, t.worst)) : v;
		bool broke = false;
		const bool solid = solid_upper_limit(table(), t);
		double put = t.put;
		if (solid) {
			// (the Judge's rule, round 3) what has been PUT IN so far: every rise of the reading adds (the first reading is all of it), so
			// salt tipped in two portions reads the second portion's way from its tip, not 0; emptied (nothing in the slot) starts afresh
			const double cur = v.value_or(0.0);
			// `track` false (after a load): the history stays as saved, so the saved lab saves again as the same text (D2, D7)
			if (!there) {
				put = -1.0;
				if (track) {
					t.put = t.seen = -1.0;
				}
			} else {
				put = t.seen < 0.0 ? cur : t.put + std::max(0.0, cur - t.seen);
				if (track) {
					t.put = put;
					t.seen = cur;
				}
			}
		}
		const double way = judged ? term_progress(t, *judged, &broke) : 0.0;
		double share = judged ? term_share(t, *judged) : 0.0; // (Stage 1814)
		if (broke && solid) {
			solid_broke = true;
			// how much of what came in has gone: the last grains of a dissolving salt read 99 %, a heap that just lies 0 %
			const double gone = put > t.comparison.a ? std::clamp((put - *judged) / (put - t.comparison.a), 0.0, 1.0) : 0.0;
			solid_way = std::min(solid_way, gone);
			share = std::max(share, std::min(gone, 0.9999)); // (Stage 1814: a salt dissolving climbs to its end, its last grains not a fall to a tenth)
		} else {
			least = std::min(least, way);
			least_rest = std::min(least_rest, way);
		}
		if (several && there) {
			product *= share;
			g.shares.push_back(share);
		}
	}
	if (solid_broke) {
		least = std::min(least_rest, solid_way); // the solid reads how much of it has gone of what came in (the weakest term sets the row): 12 g tipped in for 0.17 mol never falls when the ions are met and 2 g still lie there
	}
	if (several && there) { // (Stage 1814) every term counts, and one at nothing keeps the whole at nothing
		least = chem::portable::pow(product, 1.0 / static_cast<double>(g.terms.size()));
	}
	if (g.lost) {
		g.progress = 0.0; // (Stage 1644) nothing is nearer than nothing when it can never be met again
	} else if (g.met) {
		g.progress = 1.0;
	} else if (g.for_s > 0.0) { // (Stage 1169's held goals) half its terms, half its time
		const double held = g.since >= 0 ? std::clamp(static_cast<double>(world().ticks() - g.since) / (g.for_s * TICKS_PER_SECOND), 0.0, 1.0) : 0.0;
		g.progress = std::min(0.5 * least + 0.5 * held, 0.999);
	} else {
		g.progress = std::min(least, 0.999); // (1 only when met)
	}
}

// every game goal of the bench met, as this detection leaves them (Stage 1644): what the `solved_once` latch is set
// from. A bench with no game goals is never "solved", so it keeps the sentence.
auto Lab::Impl::all_goals_met() const -> bool {
	bool any = false;
	for (const Goal &g : goals) {
		if (!g.game) {
			continue;
		}
		any = true;
		if (!g.met) {
			return false;
		}
	}
	return any;
}

// (Stage 1644) why a safety goal is lost, in one place: said as a notice when it first falls, and drawn under the goal
// strip for as long as it stands, so the screen can never word it differently from the lab (inbox q1793).
//
// NO FIGURE. It was "down to 89 %", and read off the screen it said 97 %: the words are made at the first frame past
// what is asked, while the bar goes on falling. A share said once at a crossing is wrong a frame later, and the bar
// drawn beside these words is where a share belongs. Saying none also spares "Your body ARE down to".
//
// AND NOT "START AGAIN" OF A BENCH ALREADY SOLVED (Stage 1644, found in review twice): a player who solves 2a in
// gloves and then picks the hot beaker up bare-handed kept the solve, and telling them to start the puzzle again is
// untrue. The loss still stands and is still said; only the last sentence goes. `solved` is the `solved_once` LATCH
// and not the goals as they stand: the lift that scalds the hand takes the beaker off its mark in the same command,
// so the goals read "not met" at every fall and reading them here told a solved player to start again anyway.
auto Lab::Impl::said_fell(const std::string &what, bool solved) -> std::string {
	const std::string said = what == "caution" // (Stage 1874: nothing reached anyone)
			? std::string("You held something dangerous without the gear it asks, and this puzzle asks that you never do. Waiting does not take it back.")
			: "Something reached your " + what + ", and this puzzle asks that nothing does. Waiting does not take it back.";
	return solved ? said : said + " Start the puzzle again.";
}

// (Stage 1644, GAME_SPEC §13.24) the person's own four, which fill again and so are judged by their worst
auto Lab::Impl::safety_bar(const std::string &what) -> bool {
	return what == "hands" || what == "eyes" || what == "body" || what == "lungs" || what == "caution";
}

// (Stage 1644) every safety term's worst reading kept, before the goals and spoils are judged by it
auto Lab::Impl::keep_worst(Goal &g, std::map<std::string, std::pair<bool, bool>> &fell) -> void {
	const int i = g.item.empty() ? held_in(g.slot) : find(g.item);
	const std::string of = i >= 0 ? items[static_cast<size_t>(i)].id : std::string();
	if (g.kept && g.reached) {
		return; // (Stage 1802) what is done cannot be lost
	}
	for (GoalTerm &t : g.terms) {
		if (!safety_bar(t.quantity.what)) {
			continue;
		}
		const std::optional<double> v = reading(Quantity{ of, t.quantity.what, t.quantity.measure });
		if (!v) {
			continue;
		}
		const double was = t.worst;
		t.worst = was < 0.0 ? *v : std::min(was, *v);
		// (Stage 1644) whether this bar has fallen past what is asked of it, and whether it had already: ONE bar can
		// carry a term in every goal on the bench (2a's three all ask of all four), so the telling below is per bar
		// and not per term, or a player would be told the same thing three times in the same frame.
		std::pair<bool, bool> &seen = fell[t.quantity.what];
		// FALLEN PAST, not merely unmet. A worst is the LOWEST the bar has read, so it tells of a fall only where the
		// term asks the bar to be HIGH: at_least, above, or between (its lower bound). Read for any comparison -- which
		// is where dropping the first round's operator guard left it -- a goal asking hands `below` or `at_most` 0.5,
		// or `between` 0.5 and 0.8, is marked lost at the quiet check on opening with the bar whole at 1, the screen
		// says "Something reached your hands" of a bench where nothing has, and `seen.first` swallows the real telling
		// for that bar. No bench in data/ writes such a goal; the stage's own review found it by reading, twice over.
		const auto fallen = [&](double worst) {
			switch (t.comparison.op) {
				case Comparison::AtLeast:
				case Comparison::Above:
					return !meets(t.comparison, worst, std::nullopt);
				case Comparison::Between:
					return worst < t.comparison.a; // under the range's floor; over its top is no fall
				default:
					return false; // a term asking the bar to be low is met by its worst, and cannot be fallen past
			}
		};
		seen.first = seen.first || (was >= 0.0 && fallen(was));
		const bool past = fallen(t.worst);
		seen.second = seen.second || past;
		// (Stage 1644) and the goal itself is lost for good, with the lab's own words for why (drawn under the strip)
		if (past) {
			g.lost = true;
			g.lost_says = said_fell(t.quantity.what, solved_once);
		}
	}
}

auto Lab::Impl::detect_goals(bool quiet) -> void {
	// (Stage 1644) the worsts kept, and the player told ONCE for each of their bars that has just fallen past what
	// the bench asks of it. Without the telling a player who has failed sees every bar back at 100 %, every vessel on
	// its mark, every goal "not met" and nothing said at all, which in one of the first puzzles reads as a broken
	// game (Watch played exactly that). The bars fill again; the goals do not forget; so the lab says so.
	std::map<std::string, std::pair<bool, bool>> fell;
	for (Goal &g : goals) {
		g.lost = false; // (Stage 1644) judged afresh from the worsts, which are what is kept
		g.lost_says.clear();
	}
	// (Stage 1644) THE WORSTS ARE GOALS' OWN. A spoil keeps none: its terms state the MISTAKE -- "hands below 0.99" --
	// so `meets` is true for a spoil exactly when the bench has gone wrong, and reading one the same way would mark it
	// lost at the quiet check on opening, with four whole bars read as already fallen, and swallow the once-only telling
	// for the bench's real goals on those bars. The first mend read only `at_least` and `above` terms, which took the
	// symptom for the cause: it also cost a GOAL asking a bar to be `between` 0.99 and 1 its worst, and the spec says
	// every goal term on one of the four bars is judged by its worst. Both rounds of the stage's own review found this.
	for (Goal &g : goals) {
		keep_worst(g, fell);
	}
	for (const auto &[what, seen] : fell) {
		const auto &[before, now] = seen;
		if (now && !before && !quiet) {
			note(Notice::Warning, std::string(), said_fell(what, solved_once));
		}
	}
	// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench") a declared mistake: met once, the bench spoilt for good (until it is
	// opened afresh), said once
	for (Goal &g : spoils) {
		if (g.for_s > 0.0) {
			const bool holds = goal_holds(g);
			g.since = !holds ? -1 : g.since >= 0 ? g.since : world().ticks();
		}
		g.met = goal_met(g);
		if (g.met && !g.spoilt) {
			g.spoilt = true;
			if (!quiet) {
				note(Notice::Warning, g.id, "the bench is spoilt: " + g.name);
			}
		}
	}
	for (Goal &g : goals) {
		if (!g.sort.place.empty()) { // (Stage 1825)
			sort_goal(g, quiet);
		}
		if (g.for_s > 0.0) { // (Stage 1169) since when its terms hold
			const bool holds = goal_holds(g);
			g.since = !holds ? -1 : g.since >= 0 ? g.since : world().ticks();
		}
		const bool now = goal_met(g);
		g.reached = g.reached || (g.kept && now); // (Stage 1802)
		if (now != g.met) {
			g.met = now;
			if (!quiet) {
				note(now ? Notice::Event : Notice::Warning, g.id, (now ? "goal met: " : "goal no longer met: ") + g.name);
			}
		}
		goal_progress(g); // (Stage 1227)
		// (Stage 1799) WHY IT STANDS OPEN: the thing is where the goal wants it, only the gear it was carried in is short; said while it stands so
		g.open_says.clear();
		if (!g.met && !g.lost && !g.item.empty()) {
			const int at = find(g.item);
			bool rest = at >= 0, short_gear = false;
			std::string pieces;
			for (const GoalTerm &t : g.terms) {
				const std::optional<double> v = rest ? reading(Quantity{ g.item, t.quantity.what, t.quantity.measure }) : std::nullopt;
				if (!v) {
					rest = false;
				} else if (t.quantity.what == "worn_throughout") {
					if (!meets(t.comparison, *v, std::nullopt) && items[static_cast<size_t>(at)].unguarded.count(t.quantity.measure) > 0) {
						std::string piece = t.quantity.measure;
						std::replace(piece.begin(), piece.end(), '_', ' ');
						pieces += (pieces.empty() ? "" : " and ") + piece;
						short_gear = true;
					}
				} else if (!meets(t.comparison, *v, std::nullopt)) {
					rest = false;
				}
			}
			if (rest && short_gear && !items[static_cast<size_t>(at)].in_hand) {
				std::string noun = g.item;
				std::replace(noun.begin(), noun.end(), '_', ' ');
				g.open_says = "The " + noun + " was carried without " + pieces + ". Put " + (pieces == "lab coat" ? "it" : "them") + " on and carry it again.";
			}
		}
	}
	// (Stage 1644, found in review) the latch: once every game goal has been met at one detection, the bench stays
	// SOLVED for the rest of the run, whatever a later loss unmeets. It is read where the loss is worded, and nothing
	// clears it: a solve is not undone by scalding a hand.
	if (all_goals_met()) {
		solved_once = true;
	}
}

// (Stage 1825) a bench's "sort": {"place", "of", "right", "left"}
auto Lab::Impl::sort_from(const json &j, GoalSort &out, std::string &why) const -> bool {
	const auto ids = [&](const char *key, std::vector<std::string> &into) {
		if (!j.contains(key) || !j.at(key).is_array() || j.at(key).empty()) {
			return false;
		}
		for (const json &x : j.at(key)) {
			const int at = x.is_string() ? find(x.get<std::string>()) : -1;
			if (at < 0 || items[static_cast<size_t>(at)].kind != Kind::Vessel || std::find(into.begin(), into.end(), x.get<std::string>()) != into.end()) {
				return false;
			}
			into.push_back(x.get<std::string>());
		}
		return true;
	};
	const int m = j.is_object() && j.contains("place") && j.at("place").is_string() ? find(j.at("place").get<std::string>()) : -1;
	if (m < 0 || items[static_cast<size_t>(m)].kind != Kind::Mark) {
		why = "its sort's \"place\" is a mark of the bench";
		return false;
	}
	out.place = j.at("place").get<std::string>();
	if (!ids("of", out.of) || !ids("right", out.right) || !std::all_of(out.right.begin(), out.right.end(), [&](const std::string &id) { return std::find(out.of.begin(), out.of.end(), id) != out.of.end(); })) {
		why = "its sort's \"of\" are vessels of the bench, each once, and its \"right\" some of those";
		return false;
	}
	if (j.contains("left") && !(j.at("left").is_number() && j.at("left").get<double>() >= 0.0 && j.at("left").get<double>() <= 1.0)) {
		why = "its sort's \"left\" is a share, 0 to 1";
		return false;
	}
	out.left = j.value("left", 0.0);
	return true;
}

auto Lab::Impl::terms_from(const json &j, std::vector<GoalTerm> &out, std::string &why, bool own_items) const -> bool {
	if (!j.is_array() || j.empty() || j.size() > 8) {
		why = refuse("goal_has_terms_one_eight_quantity", "a goal has \"terms\": one to eight of {{\"quantity\": {{\"what\", \"measure\"}}, \"compare\", \"value\" | \"values\"}}");
		return false;
	}
	out.clear();
	for (const json &t : j) {
		GoalTerm term;
		if (!t.is_object() || !t.contains("quantity") || !t.at("quantity").is_object() || !t.at("quantity").contains("what") || !t.at("quantity").at("what").is_string()) {
			why = refuse("goal_s_term_names_quantity_what", "a goal's term names a \"quantity\": {{\"what\", \"measure\"}}");
			return false;
		}
		term.quantity.what = t.at("quantity").at("what").get<std::string>();
		term.quantity.measure = t.at("quantity").value("measure", std::string("g"));
		if (t.at("quantity").contains("item")) { // (Stage 1840) a spoil's alone
			const json &of = t.at("quantity").at("item");
			if (!own_items || !of.is_string() || find(of.get<std::string>()) < 0) {
				why = own_items ? "a spoil's term reads an \"item\" of the bench" : "only a spoil's term names its own \"item\"";
				return false;
			}
			term.quantity.item = of.get<std::string>();
		}
		if (term.quantity.what == "met" || !valid(table(), term.quantity, why)) {
			why = why.empty() ? refuse("goal_s_term_quantity_what_handed", "a goal's term is a quantity of what is handed in") : why;
			return false;
		}
		if (!t.contains("compare") || !t.at("compare").is_string() || !op_of(t.at("compare").get<std::string>(), term.comparison.op) || term.comparison.op == Comparison::Reaches) {
			why = refuse("goal_s_term_compares_compare_above", "a goal's term compares: \"compare\" is above, below, at_least, at_most, between or outside");
			return false;
		}
		const char *key = two_values(term.comparison.op) ? "values" : "value";
		if (two_values(term.comparison.op) ? !(t.contains("values") && t.at("values").is_array() && t.at("values").size() == 2 && t.at("values")[0].is_number() && t.at("values")[1].is_number())
										   : !(t.contains("value") && t.at("value").is_number())) {
			why = refuse("goal_s_term_compares", "a goal's term compares with \"{key}\"", { { "key", key } });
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
		why = refuse("slot_outbox_1_6", "a \"slot\" of the outbox is 1 to 6");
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
	return list;
}

auto Lab::Impl::spoils_json(bool exact) const -> json {
	json list = json::array();
	for (const Goal &g : spoils) {
		json o = json::object();
		state::goal_record().write(g, o, state::Ctx{ 1, exact });
		list.push_back(std::move(o));
	}
	return list;
}

auto Lab::Impl::spoils_from(const json &list, std::string &why) -> bool {
	if (!list.is_array()) {
		why = "the save's spoils are not a list";
		return false;
	}
	spoils.clear();
	for (const json &x : list) {
		Goal g;
		if (!x.is_object() || !state::goal_record().read(x, g, state::Ctx{}, why)) {
			why = why.empty() ? "the save holds a spoil that cannot be read" : why;
			return false;
		}
		spoils.push_back(std::move(g));
	}
	return true;
}

auto Lab::Impl::goals_from(const json &list, int64_t count, std::string &why) -> bool {
	if (!list.is_array()) {
		why = refuse("save_s_goals_are_not_list", "the save's goals are not a list");
		return false;
	}
	for (const json &x : list) {
		Goal g;
		if (!x.is_object() || !state::goal_record().read(x, g, state::Ctx{}, why)) {
			why = why.empty() ? refuse("save_holds_goal_cannot_read", "the save holds a goal that cannot be read") : why;
			return false;
		}
		goals.push_back(std::move(g));
	}
	goals_made = count;
	return true;
}


} // namespace lab
