// Lab::Impl::save, Lab::save, Lab::load (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13). Stage 177:
// made from the state's records (state_tables.cpp); what is here is the order a save is built in
#include "lab/reasons.hpp"
#include "lab_impl.hpp"
#include "kinds.hpp"
#include "schema_check.hpp"
#include "state_tables.hpp"

#include "chem/builtin_ids.hpp"
#include "chemdata/model.hpp"

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string_view>
#include <utility>

namespace lab {

// ------------------------------------------------------------- save and load

std::string Lab::save() const {
	return impl_->save().dump();
}

std::unique_ptr<Lab> Lab::load(std::string_view save_json, std::string &why) {
	return load(save_json, why, builtin_tables());
}

std::unique_ptr<Lab> Lab::load(std::string_view save_json, std::string &why, const Tables &tables) {
	return load(save_json, why, tables, nullptr);
}

// ------------------------------------------------------------- a bench written back (Stage 198)

// (Stage 198, GAME_SPEC §13, A bench written back; D7) the bench as opened, its setup the bench's own and then every
// command taken since: opened, the same commands on the same bench, the same lab
namespace {

// (Stage 220, GAME_SPEC §13.11) the bench's item named, one that stands on the bench (its "at"): null for a supply or none
json *standing(json &items, const std::string &id) {
	for (json &j : items) {
		if (j.is_object() && j.value("id", "") == id && j.contains("at")) {
			return &j;
		}
	}
	return nullptr;
}

const json *supply_spec(const json &items, const std::string &id) {
	for (const json &j : items) {
		if (j.is_object() && j.value("id", "") == id && !j.contains("at")) {
			return &j;
		}
	}
	return nullptr;
}

bool only_keys(const json &c, std::initializer_list<const char *> keys) {
	for (const auto &[key, value] : c.items()) {
		if (std::none_of(keys.begin(), keys.end(), [&](const char *k) { return key == k; })) {
			return false;
		}
	}
	return true;
}

bool square(const json &at) {
	return at.is_array() && at.size() == 2 && at.at(0).is_number_integer() && at.at(1).is_number_integer();
}

// a command folded into the bench's items, or false (the items as they were): a copy alone taken onto a square, its
// supply's spec there by the copy's id; one taken into Storage, held (`held`) until a place puts it on a square; a
// place or a move of the bench's items along it, their squares
bool fold(json &items, std::vector<std::pair<std::string, json>> &held, const json &c, const std::vector<std::string> &made) {
	const std::string what = c.value("do", "");
	const auto copy_of = [&](const std::string &supply) -> std::optional<json> {
		const json *spec = made.size() == 1 && !made.front().empty() ? supply_spec(items, supply) : nullptr;
		if (spec == nullptr) {
			return std::nullopt;
		}
		json item = *spec;
		item["id"] = made.front();
		return item;
	};
	// (Stage 1386) a tap put on a square by a command: its "at" what hangs over its sink, as the lab has it
	const auto hung = [](json &item) {
		if (item.value("kind", "") == "water_tap") {
			item["hangs"] = true;
		}
	};
	const auto put = [&](json item, const json &at) {
		item["at"] = at;
		hung(item);
		items.push_back(std::move(item));
		return true;
	};
	if (what == "take" && only_keys(c, { "do", "supply", "at" }) && c.at("supply").is_string()) {
		std::optional<json> item = copy_of(c.at("supply").get<std::string>());
		if (!item || (c.contains("at") && !square(c.at("at")))) {
			return false;
		}
		if (!c.contains("at")) {
			held.emplace_back(made.front(), std::move(*item)); // into Storage: folded once it is put on a square
			return true;
		}
		return put(std::move(*item), c.at("at"));
	}
	if (what == "place" && only_keys(c, { "do", "item", "at" }) && c.contains("item") && c.at("item").is_string() && c.contains("at") && square(c.at("at"))) {
		const std::string id = c.at("item").get<std::string>();
		if (!made.empty()) { // a supply none of whose copies was out, taken out onto the square
			std::optional<json> item = copy_of(id);
			return item && put(std::move(*item), c.at("at"));
		}
		for (auto k = held.begin(); k != held.end(); ++k) {
			if (k->first == id) {
				json item = std::move(k->second);
				held.erase(k);
				return put(std::move(item), c.at("at"));
			}
		}
		json *x = standing(items, id);
		if (x == nullptr) {
			return false;
		}
		(*x)["at"] = c.at("at");
		hung(*x);
		return true;
	}
	if (what == "move" && made.empty() && only_keys(c, { "do", "items", "by" }) && c.contains("items") && c.contains("by") && square(c.at("by"))) {
		std::vector<json *> moving;
		for (const json &name : c.at("items")) {
			json *x = name.is_string() ? standing(items, name.get<std::string>()) : nullptr;
			if (x == nullptr || !square(x->at("at"))) {
				return false; // a part, or one placed by the setup: not of the items
			}
			moving.push_back(x);
		}
		for (json *x : moving) {
			(*x)["at"] = json::array({ x->at("at").at(0).get<int>() + c.at("by").at(0).get<int>(), x->at("at").at(1).get<int>() + c.at("by").at(1).get<int>() });
		}
		return true;
	}
	return false;
}

// the first `most` commands folded into the items while each can be: how many were, and where a copy taken into Storage
// was never put on a square, the first such take (or -1)
std::pair<size_t, long> fold_prefix(json &items, const std::vector<json> &arranged, const std::vector<std::vector<std::string>> &made, size_t most) {
	std::vector<std::pair<std::string, json>> held;
	std::vector<std::pair<std::string, size_t>> held_at;
	size_t n = 0;
	while (n < most && n < made.size()) {
		const size_t was = held.size();
		if (!fold(items, held, arranged[n], made[n])) {
			break;
		}
		if (held.size() > was) {
			held_at.emplace_back(held.back().first, n);
		}
		++n;
	}
	long first = -1;
	for (const auto &[id, at] : held_at) {
		if (std::any_of(held.begin(), held.end(), [&](const auto &h) { return h.first == id; })) {
			first = first < 0 ? static_cast<long>(at) : std::min(first, static_cast<long>(at));
		}
	}
	return { n, first };
}

} // namespace

// (Stage 198, GAME_SPEC §13, A bench written back; D8) the bench as opened, its setup the bench's own and then every
// command taken since: opened, the same commands on the same bench, the same lab. (Stage 220, §13.11; D14) Its items
// form: the commands folded into its items while each can be, the rest in its setup.
std::string Lab::bench(std::string &why, BenchForm form) const {
	const Impl &m = *impl_;
	if (m.opened.is_null()) {
		why = refuse("bench_of_loaded_lab", "the lab was loaded from a save, not opened from a bench: its save holds it");
		return {};
	}
	if (m.world().step() != 0 || m.world().ticks() != 0) {
		why = refuse("bench_after_time", "time has passed in the lab ({steps} steps): a bench is a lab before it runs; its save holds it as it is",
				{ { "steps", std::to_string(m.world().step()) } });
		return {};
	}
	json out = m.opened;
	size_t from = 0;
	if (form == BenchForm::items && out.contains("items") && out.at("items").is_array()) {
		// folded while each can be; where a copy taken into Storage was never put on a square, the fold ends before its take
		size_t most = m.arranged.size();
		for (;;) {
			json items = out.at("items");
			const auto [n, held] = fold_prefix(items, m.arranged, m.arranged_made, most);
			if (held < 0) {
				out["items"] = std::move(items);
				from = n;
				break;
			}
			most = static_cast<size_t>(held);
		}
	}
	if (from < m.arranged.size()) {
		json setup = out.contains("setup") ? out.at("setup") : json::array();
		for (size_t i = from; i < m.arranged.size(); ++i) {
			setup.push_back(m.arranged[i]);
		}
		out["setup"] = std::move(setup);
	}
	return out.dump(1, '\t');
}

// ------------------------------------------------------------- a copy (Stage 188)

std::unique_ptr<Lab> Lab::copy() const {
	return impl_->copied();
}

// (Stage 188) the lab member by member: the world and the simulation with all it keeps from step to step (what a save
// holds and what it makes again, the same), the items, parts and notices; a trial's copies copied in turn; the tables
// (the caller's) and the supplies' templates shared. What is of the lab object, not of its state (state_tables.cpp's
// derived "host's settings", the last command's and the last step's answers), as Lab::load leaves it.
std::unique_ptr<Lab> Lab::Impl::copied() const {
	auto impl = std::make_unique<Impl>(*this);
	Impl &m = *impl;
	m.stamp = next_stamp(); // (Stage 68: no two labs' alike)
	m.journal = nullptr; // (Stage 186: a copy is not journaled unless a journal is set on it)
	m.cost_clock = nullptr;
	m.after_step = nullptr; // (Stage 1306: bound to the original's command; a copy's own command sets its own)
	m.cost_lab = m.cost_check = 0.0;
	m.check = checks_allowed();
	m.unchecked = false; // (Stage 1155: a copy checks)
	m.trial = false; // (a trial's copies are made so by their trial: Trial's copy)
	m.broken = false;
	m.failure = nullptr; // (Stage 822)
	m.refusal_kept.reset();
	m.pair_taken = m.pair_given = 0; // (Stage 300, D32: counted from the copy; its ideal lab copied with it, Shadow's copy)
	m.ideal_refused.reset();
	m.last_taken.clear();
	m.rang = false;
	m.stems_busy = false;
	m.above_of = above_of == &world() ? &m.world() : nullptr; // (a cache of this lab's world: the copy's own)
	Simulation &s = *m.sim;
	s.set_cost_clock(nullptr);
	s.clear_costs();
	s.set_settle_observer(nullptr);
	s.clear_counts();
	s.set_checking(false);
	s.set_guiding(true); // (Stage 117)
	s.set_solving(solve_asked()); // (Stage 158)
	s.set_guide_limits(Simulation::GuideLimits{});
	scale_guide(s); // (Stage 161)
	if (s.step_ticks() != STEP_TICKS) { // (Stage 115: a step's length is the host's, as opened)
		s.set_step_ticks(STEP_TICKS);
	}
	return std::unique_ptr<Lab>(new Lab(std::move(impl)));
}

// (Stage 188) a trial copied: its copies copied, unchecked, each a trial's (as Lab::load makes a saved trial's)
Lab::Impl::Trial::Trial(const Trial &other) :
		part(other.part), t(other.t), r(other.r), distance(other.distance), basis_g(other.basis_g), basis_cp(other.basis_cp), basis_has(other.basis_has), again(other.again) {
	for (size_t k = 0; k < 2; ++k) {
		copies[k] = other.copies[k] ? other.copies[k]->copy() : nullptr;
		if (copies[k]) {
			copies[k]->set_checking(false);
			copies[k]->impl_->trial = true;
		}
	}
}



// ------------------------------------------------------------- the save from its records (Stage 177)

namespace {

// (Stage 177) the lab's world as its save holds it
state::SavedLab saved_of(const Lab::Impl &m) {
	const World &w = m.world();
	state::SavedLab out;
	out.step = w.step();
	out.ticks = w.ticks();
	const TableIds ids = table_ids(m.tables()); // (Stage 177) a save names the tables it was made on, by their ids
	out.species = static_cast<int>(ids.species.size());
	out.species_ids = ids.species;
	out.rated = ids.rated;
	out.equilibria = ids.equilibria;
	out.tables = ids.hash;
	if (m.opened_model != nullptr) { // (Stage 1225, MODELS.md §6) a model not the official, named
		out.model_engine = m.opened_model->engine;
		out.model_id = m.opened_model->id;
		out.model_version = m.opened_model->version;
		out.model_hash = m.opened_model->hash;
	}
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
	for (const auto &[of, modes] : m.sim->profiles()) { // (Stage 1041)
		out.profiles.push_back({ of.first, of.second, modes.field, modes.gradient, modes.shape.sb, modes.shape.h, modes.shape.a });
	}
	out.flows = m.sim->flows();
	out.extent = out.flows.extents();
	out.bubbling = m.sim->bubbling(); // (Stage 202)
	out.sized = m.sim->sized_tops(); // (Stage 441)
	for (size_t e = 0; e < m.world().edges().size(); ++e) { // (Stage 591; a closed edge's, a trashed vessel's, are read by no step)
		if (const chem::FaceKnots *k = m.world().face_knots(EdgeId{ static_cast<int32_t>(e) }); k != nullptr && m.world().edges()[e].open) {
			out.face_knots.emplace_back(static_cast<int32_t>(e), *k);
		}
	}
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
		if (meta.passing) { // (Stage 174) the air of a pour
			b.set_passing(id);
		}
		if (meta.spill_to >= 0) { // (Stage 264) its vessel's coat
			b.set_spill_to(id, CellId{ meta.spill_to });
		}
		if (meta.surface) { // (Stage 100)
			b.set_surface(id);
		}
		if (meta.stirs) { // (Stage 316) the stirrers' work
			b.set_stirs(id);
		}
		if (meta.layer && meta.pressed) { // (Stage 88) a sealed vessel's layer, at its pressure
			b.set_layer_pressure(id, meta.over, meta.volume, meta.cushion);
		}
		if (meta.layer && meta.head != 0.0) { // (Stage 428) a layer's head
			b.set_head(id, meta.head);
		}
		if (meta.drop > 0.0) { // (Stage 560) a column's drops
			b.set_drops(id, meta.drop, meta.drops, meta.grown, meta.drops_sink);
		}
		if (meta.mixed_ticks != 0) { // (Stage 444) when a column was last mixed
			b.set_mixed(id, meta.mixed_ticks);
		}
		if (meta.field != chem::STANDARD_GRAVITY || meta.field_gradient != 0.0 || meta.field_since != 0 || meta.held_ticks != 0 ||
				meta.held_field != 0.0 || meta.held_gradient != 0.0 || meta.held_age != 0.0) { // (Stage 474) its field and the one held
			b.set_held(id, meta.field, meta.field_gradient, meta.field_since, meta.held_field, meta.held_gradient, meta.held_age, meta.held_ticks);
		}
		if (meta.layer && meta.share > 0.0) { // (Stage 112) a side of a split vessel
			b.set_side(id, meta.share, static_cast<uint8_t>(meta.side & 1), meta.held);
			if (meta.divider.thickness > 0.0) {
				b.set_divider(id, meta.divider);
			}
		}
		if (meta.mouth.into >= 0) { // (Stage 900) its mouth a membrane in another's liquid
			b.set_mouth(id, meta.mouth);
		}
		if (meta.column_volume > 0.0) { // a column's top (Stage 47), its shape (Stage 51)
			b.set_column(id, meta.column_area, meta.column_volume);
			if (!meta.column_shape.empty()) {
				b.set_column_shape(id, meta.column_rise, meta.column_shape);
			}
		}
		SparseCounts amount = cell.state.amount, particles = cell.state.particles;
		if (amount.size() > species || particles.size() != amount.size()) {
			why = "the save's cells do not match the species table";
			return false;
		}
		amount.resize(species, 0); // (a retired formula unit's amount the builder takes as its ions: Stage 63)
		particles.resize(species, 0);
		amount.each([&](size_t s, int64_t n) { b.set_amount(id, SpeciesId{ static_cast<int32_t>(s) }, Amount{ n }); });
		particles.each([&](size_t s, int64_t n) { b.set_particles(id, SpeciesId{ static_cast<int32_t>(s) }, n); });
		if (!cell.state.grades.empty()) {
			b.set_grades(id, cell.state.grades); // (Stage 509)
		}
		b.set_energy(id, Energy{ cell.state.energy });
		b.set_mixing(id, meta.mixing);
		b.set_boundary(id, meta.frozen, meta.retired); // (Stage 61)
		if (meta.off != 0) {
			b.set_off(id, meta.off); // (Stage 266)
		}
		if (meta.ideal != 0) {
			b.set_ideal(id, meta.ideal); // (Stage 270)
		}
		if (meta.layer_species[0] >= 0 || meta.layered != 0.0 || meta.layer_age != 0.0 || meta.layer_seen != 0.0) {
			b.set_gas_layer(id, meta.layer_species, meta.gas_height, meta.gas_mouth, meta.gas_mixing, meta.layered, meta.layer_age, meta.layer_seen); // (Stage 753)
		}
	}
	for (const Edge &e : saved.edges) {
		b.add_edge_as(e);
	}
	return true;
}

// (Stage 544) a list by reaction, a row a cell, laid from the save's reactions to the lab's: `to` where each of the
// save's stands now (-1: the tables have it no more), `now` how many there are. A list of no whole rows is none
template <class T>
void by_reaction(std::vector<T> &list, const std::vector<int32_t> &to, size_t now) {
	const size_t was = to.size();
	if (was == 0 || list.size() % was != 0) {
		list.clear();
		return;
	}
	std::vector<T> out(list.size() / was * now, T{});
	for (size_t k = 0; k < list.size(); ++k) {
		if (to[k % was] >= 0) {
			out[k / was * now + static_cast<size_t>(to[k % was])] = list[k];
		}
	}
	list = std::move(out);
}

// (Stage 544) reactions as a person reads them: the first three by name (an id's words), the rest counted
std::string named_reactions(const std::vector<std::string> &ids) {
	std::string out;
	for (size_t k = 0; k < ids.size() && k < 3; ++k) {
		std::string name = ids[k];
		std::replace(name.begin(), name.end(), '_', ' ');
		out += (k == 0 ? "" : ", ") + name;
	}
	return ids.size() > 3 ? out + " and " + std::to_string(ids.size() - 3) + " more" : out;
}

// (Stage 544, GAME_SPEC §13, Save and load) a save's lists by reaction laid in the lab's reactions, by their ids: each
// reaction's remainders, what it had run as the notices count it, its last step's extents. A reaction the save was
// made before starts from nought; one the tables have no more is left out. What differs is told, not refused: matter
// is in no reaction, so none is lost
void to_reactions(state::SavedLab &top, Lab::Impl &m, const TableIds &ids, std::string *told) {
	if (top.rated == ids.rated && top.equilibria == ids.equilibria) {
		return;
	}
	const auto laid = [](const std::vector<std::string> &from, const std::vector<std::string> &into) {
		std::map<std::string_view, int32_t> at;
		for (size_t k = 0; k < into.size(); ++k) {
			at.emplace(into[k], static_cast<int32_t>(k));
		}
		std::vector<int32_t> to;
		for (const std::string &id : from) {
			const auto found = at.find(id);
			to.push_back(found == at.end() ? -1 : found->second);
		}
		return to;
	};
	const std::vector<int32_t> rated = laid(top.rated, ids.rated);
	by_reaction(top.reaction, rated, ids.rated.size());
	by_reaction(top.nucleation, rated, ids.rated.size());
	by_reaction(m.restored_tally, rated, ids.rated.size());
	std::vector<std::string> was = top.rated, now = ids.rated; // (a step's extents: the rated ones, then the equilibria)
	was.insert(was.end(), top.equilibria.begin(), top.equilibria.end());
	now.insert(now.end(), ids.equilibria.begin(), ids.equilibria.end());
	if (top.flows.reactions == was.size()) {
		by_reaction(top.extent, laid(was, now), now.size());
		top.flows.reactions = now.size();
	}
	if (told == nullptr) {
		return;
	}
	const auto missing = [](const std::vector<std::string> &of, const std::vector<std::string> &from) {
		const std::set<std::string_view> in(from.begin(), from.end());
		std::vector<std::string> out;
		std::copy_if(of.begin(), of.end(), std::back_inserter(out), [&](const std::string &id) { return in.count(id) == 0; });
		return out;
	};
	const std::vector<std::string> added = missing(now, was), gone = missing(was, now);
	if (!added.empty()) {
		*told += (told->empty() ? "" : " ") + std::string("An older save: reactions new to the game since act in it from now on: ") + named_reactions(added) + ".";
	}
	if (!gone.empty()) {
		*told += (told->empty() ? "" : " ") + std::string("Reactions of this save that the game does not have act in it no more: ") + named_reactions(gone) + ".";
	}
}

// (Stage 177) a save's lists by species laid in the lab's tables, by their ids: a cell's amounts and grains, what is
// carried (its key's low 24 bits a species; a circuit's, what its interface is: left as it is, Stage 544), what each
// item held as the notices saw it. (Stage 1225, MODELS.md §6: warned, never refused) A species the save holds and the
// tables have not is left out, each list's rows of it with it, and told by name: what it is made of and its charge are
// not known, so its matter can be neither kept nor laid elsewhere. The lab opened is a new world from there, and every
// law holds from it (until a save carries its foreign species' rows: T-PACK-1).
bool to_tables(state::SavedLab &top, Lab::Impl &m, const TableIds &ids, std::string &why, std::string *told) {
	to_reactions(top, m, ids, told);
	const size_t saved = top.species_ids.size(), now = ids.species.size();
	if (saved < 1) {
		why = "the save was made with other data: it names no species";
		return false;
	}
	if (top.species_ids == ids.species) {
		return true;
	}
	std::vector<int32_t> to(saved, -1);
	for (size_t k = 0; k < saved; ++k) {
		to[k] = m.table().find(top.species_ids[k]).index;
	}
	std::set<size_t> left; // (Stage 1225) the save's species the tables have not, of which it held something
	const auto known = [&](int64_t k) {
		if (k < 0 || static_cast<size_t>(k) >= saved) {
			return false;
		}
		if (to[static_cast<size_t>(k)] < 0) {
			left.insert(static_cast<size_t>(k));
			return false;
		}
		return true;
	};
	for (state::SavedCell &cell : top.cells) {
		SparseCounts &amount = cell.state.amount, &particles = cell.state.particles;
		if (amount.size() > saved || particles.size() != amount.size()) {
			why = "the save's cells do not match the species table";
			return false;
		}
		SparseCounts a(now), p(now);
		for (size_t k = either_from(amount, particles, 0); k < amount.size(); k = either_from(amount, particles, k + 1)) {
			if ((amount[k] != 0 || particles[k] != 0) && known(static_cast<int64_t>(k))) {
				a[static_cast<size_t>(to[k])] = amount[k];
				p[static_cast<size_t>(to[k])] = particles[k];
			}
		}
		amount = std::move(a);
		particles = std::move(p);
		std::vector<chem::Grade> grades; // (Stage 509)
		for (chem::Grade &g : cell.state.grades) {
			if (g.species < 0 || static_cast<size_t>(g.species) >= saved) {
				why = "the save's cells do not match the species table";
				return false;
			}
			if (known(g.species)) {
				g.species = to[static_cast<size_t>(g.species)];
				grades.push_back(g);
			}
		}
		cell.state.grades = std::move(grades);
		std::stable_sort(cell.state.grades.begin(), cell.state.grades.end(), [](const chem::Grade &x, const chem::Grade &y) { return x.species < y.species; });
	}
	for (const auto &[key, rest] : top.carried) {
		if (Simulation::carries_species(key) && static_cast<size_t>(key & 0xffffu) >= saved) {
			why = "the save's carried flows do not match the species table";
			return false;
		}
	}
	std::erase_if(top.carried, [&](const std::pair<uint64_t, double> &c) { return Simulation::carries_species(c.first) && !known(static_cast<int64_t>(c.first & 0xffffu)); });
	for (auto &[key, rest] : top.carried) {
		if (Simulation::carries_species(key)) { // (Stage 591) a wall face's knot over the species (bits 16 to 23), kept
			key = (key & ~uint64_t{ 0xffffu }) | static_cast<uint64_t>(to[static_cast<size_t>(key & 0xffffu)]);
		}
	}
	for (const auto &profile : top.profiles) { // (Stage 1041)
		if (profile.species < 0 || static_cast<size_t>(profile.species) >= saved) {
			why = "the save's profiles do not match the species table";
			return false;
		}
	}
	std::erase_if(top.profiles, [&](const auto &profile) { return !known(profile.species); });
	for (auto &profile : top.profiles) {
		profile.species = to[static_cast<size_t>(profile.species)];
	}
	// (Stage 591) what lies at each face's knots, by species; and at a wall's knots (and outside, and on its floor outside)
	const auto laid = [&](auto &rows) {
		for (const auto &row : rows) {
			if (row.first < 0 || static_cast<size_t>(row.first) >= saved) {
				return false;
			}
		}
		std::erase_if(rows, [&](const auto &row) { return !known(row.first); });
		for (auto &row : rows) {
			row.first = to[static_cast<size_t>(row.first)];
		}
		return true;
	};
	for (auto &[edge, knots] : top.face_knots) {
		if (!laid(knots.lies)) {
			why = "the save's wall faces do not match the species table";
			return false;
		}
	}
	for (auto &x : m.items) {
		if (!laid(x.lying) || !laid(x.lying_out) || !laid(x.floor_out)) {
			why = "the save's walls do not match the species table";
			return false;
		}
	}
	if (!left.empty() && told != nullptr) {
		std::string names;
		size_t n = 0;
		for (const size_t k : left) {
			names += (n == 0 ? "" : n + 1 == left.size() ? " and " : ", ") + top.species_ids[k];
			++n;
		}
		*told += (told->empty() ? "" : " ") + std::string("The save holds ") + names + ", which this model has not: left out, and the lab opened from here as a new world.";
	}
	if (!m.present.empty()) {
		const size_t items = m.present.size() / saved;
		std::vector<uint8_t> present(items * now, 0);
		for (size_t i = 0; i < items && items * saved == m.present.size(); ++i) {
			for (size_t k = 0; k < saved; ++k) {
				if (m.present[i * saved + k] != 0 && to[k] >= 0) {
					present[i * now + static_cast<size_t>(to[k])] = m.present[i * saved + k];
				}
			}
		}
		m.present = std::move(present);
	}
	return true;
}

} // namespace

json Lab::Impl::save() const {
	const state::Ctx ctx{ 2, true };
	json out = json::object();
	state::saved_record().write(saved_of(*this), out, ctx);
	json bench = json::object();
	state::bench_record().write(*this, bench, ctx);
	out["bench"] = std::move(bench);
	return out;
}

// (Stage 181, GAME_SPEC §18 D4, D6) the digest: SHA-256 of the lab's state as its records write it for the digest,
// every field declared digested (state_tables.cpp: all but where things stand, names, what happened and the save's
// own head), a trial's copies by their own digests
std::string Lab::digest() const {
	const state::Ctx ctx{ 2, true, nullptr, true };
	json out = json::object();
	state::saved_record().write(saved_of(*impl_), out, ctx);
	json bench = json::object();
	state::bench_record().write(*impl_, bench, ctx);
	out["bench"] = std::move(bench);
	const std::string text = out.dump();
	Sha256 hash;
	hash.update(text.data(), text.size());
	return hash.hex();
}

std::unique_ptr<Lab> Lab::load(std::string_view save_json, std::string &why, const Tables &tables, std::string *told) {
	if (told != nullptr) {
		told->clear();
	}
	json saved;
	try {
		saved = json::parse(save_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the save is not JSON: ") + e.what();
		return nullptr;
	}
	const std::string format = saved.is_object() ? saved.value("format", "") : "";
	if (format != "chem-save/1" && format != "chem-save/2") {
		why = "the save's \"format\" is not \"chem-save/2\" (nor an older \"chem-save/1\")";
		return nullptr;
	}
	auto impl = std::make_unique<Impl>();
	if (!impl->take_tables(tables, why)) { // (Stage 148)
		return nullptr;
	}
	const TableIds ids = table_ids(impl->tables());
	if (format == "chem-save/1") { // (Stage 177) made /2: what it names by place, named by id
		if (!saved.contains("species") || !saved.at("species").is_number_integer()) {
			why = "the save has no \"species\"";
			return nullptr;
		}
		if (saved.at("species").get<int>() < 1 || saved.at("species").get<int>() > static_cast<int>(ids.species.size())) { // (Stage 43: the tables grow only at their end)
			why = "the save was made with other data: it counts more species than the tables have";
			return nullptr;
		}
		state::migrate_save(saved, ids);
	}
	if (!schema::check(saved, state::save_format(), why)) { // (Stage 177) checked against its declared format
		why = "the save is not one: " + why;
		return nullptr;
	}
	const SpeciesTable &table = impl->table();
	state::SavedLab top;
	state::Staging stage;
	const state::Ctx ctx{ 2, true, &stage };
	bool vent_made = false; // (Stage 1280) whether this load had to make the vent, which decides whether its flow is set
	std::optional<World> world;
	try {
		if (!state::saved_record().read(saved, top, ctx, why) || !saved.contains("bench") || !state::bench_record().read(saved.at("bench"), *impl, ctx, why)) {
			why = why.empty() ? "the save has no bench" : why;
			return nullptr;
		}
		if (told != nullptr) { // (Stage 1225, MODELS.md §6) made on another model: warned, never refused
			const chemdata::ModelName made = top.model_id.empty() ? chemdata::official_name() : chemdata::ModelName{ top.model_engine, top.model_id, top.model_version, top.model_hash };
			*told += model_warning("the save", made, model_of(impl->tables()));
		}
		if (!to_tables(top, *impl, ids, why, told)) { // (Stage 177) its lists by species, and by reaction, laid in the lab's tables
			return nullptr;
		}
		if (told != nullptr && !stage.laws_lost.empty()) { // (Stage 544)
			*told += (told->empty() ? "" : " ") + std::string("A law was set for a reaction the game does not have, and is left out: ") + named_reactions(stage.laws_lost) + ".";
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
		for (Item &x : impl->items) { // (Stage 1386) a save from before it: its tap's spout where it was
			if (x.kind == Kind::WaterTap && !x.hangs) {
				x.col += x.col >= 0 ? Impl::tap_shift_squares() : 0;
				x.home_col += x.home_col >= 0 ? Impl::tap_shift_squares() : 0; // (where the trash puts it back)
				x.hangs = true;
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
		if (!build_cells(b, top, ids.species.size(), why)) {
			return nullptr;
		}
		// (Stage 1280, q1429) A SAVE FROM BEFORE THE ROOM'S VENT is given one as it opens, at the lab's own rate.
		// Such a save carries no `outdoors` and no `vent` field, and a save does not go through Lab::build, which makes
		// them for every bench: Lab::load builds the world from the save's own cells. The inbox chose this over leaving
		// an old save sealed, on the rule it set for the tap (q1399, old benches migrated at load): the vent is the
		// room's own equipment, as a sink is the tap's, and a save records the state of the bench, not a different
		// room. A player who wants the room as it was picks the model, not the day they saved.
		// The outside is a hundred rooms of THE SAME ATMOSPHERE AND NONE OF THE FUMES: nitrogen, oxygen, carbon dioxide
		// and water as the room holds them, and nothing the experiment has added. That is what makes a vent clear the
		// room rather than stir it -- fill the outside with the room's own air and the mole fractions match, so
		// nothing crosses and the vent does nothing at all.
		if (impl->outdoors.index < 0 && impl->air.index >= 0 && impl->room.index >= 0 &&
				static_cast<size_t>(impl->air.index) < top.cells.size() && static_cast<size_t>(impl->room.index) < top.cells.size()) {
			const state::SavedCell &indoors = top.cells[static_cast<size_t>(impl->air.index)];
			// the room is a reservoir (lab.cpp:307), so the save carries the temperature it was made at, exactly
			const double room_kelvin = top.cells[static_cast<size_t>(impl->room.index)].meta.reservoir_temperature;
			impl->outdoors = b.add_cell("outdoors");
			double air_mol = 0.0;
			// (Stage 1280) a hundred rooms of THE ATMOSPHERE'S air, not of this room's: the room's own carbon dioxide
			// multiplied a hundredfold would overflow the cell's enthalpy (its hf, at a quarter of a 1000 mol room:
			// -9.8 GJ against the integer range's 9.2) and would leave the vent swapping the room's air for a copy of
			// itself. Lab::build takes the same care (lab.cpp, air_of's co2_share), and the two must agree: a bench
			// built and the same bench loaded are one world.
			int64_t dry = 0;
			for (const SpeciesId s : { builtin::nitrogen, builtin::oxygen, builtin::carbon_dioxide }) {
				const auto at = static_cast<size_t>(s.index);
				dry += s.index >= 0 && at < indoors.state.amount.size() ? indoors.state.amount[at] : 0;
			}
			for (const SpeciesId s : { builtin::nitrogen, builtin::oxygen, builtin::carbon_dioxide, builtin::steam }) {
				const auto at = static_cast<size_t>(s.index);
				const int64_t in_room = s.index >= 0 && at < indoors.state.amount.size() ? indoors.state.amount[at] : 0;
				// carbon dioxide comes from the air outside, whatever this room has made of its own
				const int64_t held = s.index == builtin::carbon_dioxide.index
						? static_cast<int64_t>(static_cast<double>(dry) * ROOM_CO2_PPM * 1e-6)
						: in_room;
				if (held > 0) {
					b.set_amount(impl->outdoors, s, Amount{ held * OUTSIDE_ROOMS });
					air_mol += static_cast<double>(held) * chem::MOL_PER_QUANTUM;
				}
			}
			b.set_temperature(impl->outdoors, room_kelvin);
			// (Stage 1280) NO heat edge from the outdoors to the room here either: Lab::build leaves it out on purpose
			// and says why (lab.cpp, "NO HEAT EDGE FROM THE OUTDOORS TO THE ROOM"), and a loaded bench that carried one
			// was a second world -- the same save opening two ways. merges_keep_lines caught its loss from lab.cpp;
			// what it had found was this copy left behind.
			impl->vent = b.add_edge(impl->air, impl->outdoors, PHASES_GAS, 0.0);
			// its volume, as Lab::build works it out: the room's air at its own pressure and temperature
			const double room_pa = stage.room_pa ? *stage.room_pa : P_ATMOSPHERE;
			impl->room_m3 = room_pa > 0.0 ? air_mol * chem::GAS_CONSTANT * room_kelvin / room_pa : 0.0;
			vent_made = true;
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
		const bool refs = ((kind_def(item.kind) != nullptr && !kind_def(item.kind)->cell) ? item.cell.index < 0 : item.cell.index >= 0 && item.cell.index < cells) && item.mouth.index < edge_count && item.heats.index < edge_count && item.windage.index < edge_count && item.joint.index < edge_count && item.stirs.index < edge_count && item.plunges.index < edge_count && item.pump.index < edge_count && item.pump_work.index < edge_count && item.tubing.index < edge_count && item.tube < item_count &&
				item.under < item_count && item.on < item_count && item.holds < item_count && item.drains_to < item_count;
		const Item::Spirit &sp = item.spirit; // (Stage 124)
		const bool spirit = !sp.on ||
				(sp.fuel.index >= 0 && sp.fuel.index < cells && sp.wick.index >= 0 && sp.wick.index < cells && sp.air.index >= 0 && sp.air.index < edge_count && sp.plume.index >= 0 &&
						sp.plume.index < edge_count && sp.radiates.index >= 0 && sp.radiates.index < edge_count && sp.match.index < edge_count && sp.feed.index >= 0 && sp.feed.index < edge_count);
		if (!refs || !spirit) {
			why = "the save's items point outside the world";
			return nullptr;
		}
		// (Stage 478) an electrode's material is one of the lab's table's (the save's own check has no table in reach)
		if (!item.material.empty() && impl->table().electrodes().material_of(item.material) < 0) {
			why = "the save names an electrode's material that there is not";
			return nullptr;
		}
	}
	if (impl->air.index < 0 || impl->air.index >= cells || impl->room.index < 0 || impl->room.index >= cells || impl->mains.index >= cells) {
		why = "the save's room is not in its world";
		return nullptr;
	}
	impl->sim.emplace(std::move(*world), impl->own_reactions); // (a copy: the lab keeps its own, in their order)
	impl->retable(); // (Stage 362) its model's tables, as its knobs say
	impl->sim->set_guiding(true); // (Stage 117)
	impl->sim->set_checking(false);
	impl->sim->set_solving(solve_asked()); // (Stage 158)
	scale_guide(*impl->sim); // (Stage 161)
	impl->sim->restore_remainders(std::move(top.heat), std::move(top.reaction), std::move(top.nucleation), std::move(top.work));
	if (!top.carried.empty()) { // (Stage 116)
		impl->sim->restore_carried(std::map<uint64_t, double>(top.carried.begin(), top.carried.end()));
	}
	if (!top.profiles.empty()) { // (Stage 1041; a save's Stage 546 fronts are read and dropped)
		Simulation::Profiles profiles;
		for (auto &f : top.profiles) {
			profiles[{ f.cell, f.species }] = Simulation::Modes{ f.field, f.gradient, chem::sediment::Galerkin{ f.sb, f.h, std::move(f.a) } };
		}
		impl->sim->restore_profiles(std::move(profiles));
	}
	if (!top.bubbling.empty()) { // (Stage 202: D2)
		impl->sim->restore_bubbling(std::move(top.bubbling));
	}
	impl->sim->restore_sized(top.sized); // (Stage 441: before anything touches its cells)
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
	if (vent_made) {
		// (Stage 1280) the flow of the vent this load has just made, and ONLY of that one. A save that already carries
		// its vent carries the edge's convection with it, which is saved state and is the authority: `room_m3` is
		// derived and saved nowhere, so it stands at 0 for such a save, and calling set_vent() for all of them would
		// work a flow out of that 0 and stop the vent of every save ever written by this stage. Checked rather than
		// assumed: the save/load rule (lab.14.x) is what would have caught it, and it is a case in test_vent.cpp.
		impl->set_vent();
		// (Stage 1280, q1429) and the person is told, because the room they come back to is not the room they left: it
		// vents now, so what it has been holding since they saved will thin out as they watch. An Event, not a Warning:
		// nothing is wrong and nothing of theirs is lost.
		impl->note(Notice::Event, "", "this lab was saved before the room had a vent: it is ventilated from now on");
	}
	for (size_t c = 0; c < top.cells.size(); ++c) { // (Stage 79) the pistons
		const Piston &p = top.cells[c].meta.piston;
		if (p.area > 0.0 && impl->world().set_piston(CellId{ static_cast<int32_t>(c) }, p) != Refusal::None) {
			why = "the save's piston is not one";
			return nullptr;
		}
	}
	if (!top.flows.energy.empty()) {
		impl->sim->restore_flows(top.flows.take_extents(top.extent) ? std::move(top.flows) : chem::StepFlows{});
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
	for (auto &[edge, knots] : top.face_knots) { // (Stage 591: before a step goes on from where it was)
		if (impl->world().set_face_knots(EdgeId{ edge }, std::move(knots)) != Refusal::None) {
			why = "the save's wall faces do not match its edges";
			return nullptr;
		}
	}
	if (impl->mid_step) {
		impl->world().resume_step();
	}
	if (!stage.ledger) { // (Stage 177: a save that held its ledger keeps it; else, what the world holds from now on)
		impl->genesis = totals(table, impl->world().snapshot());
	}
	const std::string pattern_key = stage.supplies.empty() ? std::string() : impl->tables_key();
	for (const state::SavedSupply &st : stage.supplies) {
		Impl::Supply s;
		s.id = st.id;
		s.copies = st.copies;
		s.stock = st.stock; // (Stage 1206)
		s.alone = st.bench;
		s.spec = s.alone.at("items").at(0);
		s.spec.erase("at");
		std::string no;
		s.made = impl->pattern_of(s.alone, pattern_key, no); // (Stage 148; Stage 188: the process's, where a lab holds it)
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
		impl->sim->restore_tally(impl->restored_tally);
		impl->restored_tally = {};
	}
	for (Goal &g : impl->goals) {
		impl->goal_progress(g); // (Stage 1227) derived, not saved: from the terms' readings and where they began
	}
	return std::unique_ptr<Lab>(new Lab(std::move(impl)));
}

} // namespace lab
