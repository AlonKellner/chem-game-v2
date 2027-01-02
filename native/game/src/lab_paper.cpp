// the filter paper: placed in a funnel, taken out with what lies on it, and its own seep (Stage 1858; GAME_SPEC §13 The
// filter paper)
#include "lab_impl.hpp"
#include "chem/math.hpp"
#include "lab/reasons.hpp"

namespace lab {

namespace {
constexpr double PAPER_G = 0.827; // a 110 mm circle of 87 g/m2 (data/glassware.json, the filter funnel's paper)
} // namespace

auto Lab::Impl::glass_of(const Item &x) const -> const glass::Vessel * {
	return x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
}

auto Lab::Impl::paper_holds_m3(const Item &x, const glass::Vessel &g) const -> double {
	return g.holds_ml * 1e-6 * (1.0 + x.more_papers);
}

// in a funnel, what a command may not name: it is taken out first
auto Lab::Impl::names_lining(const json &c, std::string &id) const -> bool {
	for (const char *key : { "item", "vessel", "burner", "from", "to", "over", "of" }) {
		const int k = c.contains(key) && c.at(key).is_string() ? find(c.at(key).get<std::string>()) : -1;
		if (k >= 0 && items[static_cast<size_t>(k)].place == Place::Lining) {
			id = items[static_cast<size_t>(k)].id;
			return true;
		}
	}
	return false;
}

// a warning the player reads as it comes: by the screen's notice line (Stage 1713's way), the notices' list being shut in play
void Lab::Impl::tell_person(const Item &x, const std::string &words) {
	person_said = words;
	++person_said_n;
	note(Notice::Warning, x.id, words);
}

// what `from` holds that goes with `solids` of its solids' share (1 or 0) and `liquid` of its liquid's, into `to`
auto Lab::Impl::hand_over(CellId from, CellId to, const std::string &from_id, const std::string &to_id, bool solids, double liquid, std::string &why) -> bool {
	const CellState &held = world().snapshot_cell(from);
	std::vector<SpeciesAmount> amounts;
	for (size_t s = held.amount.first(); s < held.amount.size(); s = held.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (held.amount[s] <= 0 || def.wall || def.phase == Phase::Gas) {
			continue;
		}
		const double share = def.phase == Phase::Solid ? (solids ? 1.0 : 0.0) : liquid;
		const int64_t moves = share >= 1.0 ? held.amount[s] : static_cast<int64_t>(static_cast<double>(held.amount[s]) * share);
		if (moves > 0) {
			amounts.push_back(SpeciesAmount{ id, Amount{ moves } });
		}
	}
	return amounts.empty() || move_cells(from, to, from_id, to_id, amounts, why);
}

// `line`, `unline` (GAME_SPEC §13 The filter paper)
bool Lab::Impl::cmd_line(const json &c, std::string &why) {
	if (c.at("do").get<std::string>() == "unline") {
		return unline(c, why);
	}
	// a paper cone into a funnel: the funnel is a filter funnel from here on, what was on the paper lies in it
	if (c.contains("item") && c.at("item").is_string() && find_or_take(c.at("item").get<std::string>(), why) < 0 && !why.empty()) {
		return false; // (a supply's copy taken out first)
	}
	int paper = -1, into = -1;
	if (!item(c, "item", Kind::Vessel, paper, why) || !item(c, "in", Kind::Vessel, into, why)) {
		return false;
	}
	const glass::Vessel *sheet = glass_of(items[static_cast<size_t>(paper)]), *cone = glass_of(items[static_cast<size_t>(into)]);
	if (sheet == nullptr || !sheet->is_paper()) {
		why = refuse("not_a_filter_paper", "\"{id}\" is no filter paper", { { "id", items[static_cast<size_t>(paper)].id } });
		return false;
	}
	if (cone == nullptr || !cone->takes_paper()) {
		why = refuse("paper_fits_no_cone", "a folded filter paper goes in a funnel: \"{id}\" is none", { { "id", items[static_cast<size_t>(into)].id } });
		return false;
	}
	if (items[static_cast<size_t>(paper)].place == Place::Trash || items[static_cast<size_t>(into)].place == Place::Trash) {
		why = refuse("trash", "\"{id}\" is in the trash", { { "id", items[static_cast<size_t>(items[static_cast<size_t>(paper)].place == Place::Trash ? paper : into)].id } });
		return false;
	}
	if (joined(items[static_cast<size_t>(paper)]) || items[static_cast<size_t>(paper)].holds >= 0 || items[static_cast<size_t>(into)].holds >= 0) {
		why = refuse("joined_something_take_off_first", "\"{id}\" is joined to something: take it off first", { { "id", items[static_cast<size_t>(items[static_cast<size_t>(into)].holds >= 0 ? into : paper)].id } });
		return false;
	}
	if (!take_off_drains(paper, why) || !boundary(why)) {
		return false;
	}
	stop_seep(items[static_cast<size_t>(paper)]);
	Item &p = items[static_cast<size_t>(paper)];
	Item &f = items[static_cast<size_t>(into)];
	if (!hand_over(p.cell, f.cell, p.id, f.id, true, 1.0, why)) {
		return false;
	}
	const Item was = p;
	p.place = Place::Lining;
	p.col = p.row = -1;
	p.lining = f.lining;
	p.more_papers = 0;
	f.lining = paper;
	if (cone->paper_herzberg_s > 0.0) { // (the user: warn, do not refuse)
		++f.more_papers;
		tell_person(f, f.id + " has a paper in it already: a second one in it halves how fast it runs, and keeps as much again wet");
	} else {
		f.glassware = "filter_funnel";
	}
	forget_ways(p);
	leave_balances(paper, was);
	read_view.valid = false;
	return true;
}

bool Lab::Impl::unline(const json &c, std::string &why) {
	int from = -1;
	if (!item(c, "item", Kind::Vessel, from, why)) {
		return false;
	}
	const glass::Vessel *g = glass_of(items[static_cast<size_t>(from)]);
	if (g == nullptr || !g->takes_paper() || !(g->paper_herzberg_s > 0.0)) {
		why = refuse("no_paper_in_it", "there is no paper in \"{id}\"", { { "id", items[static_cast<size_t>(from)].id } });
		return false;
	}
	if (items[static_cast<size_t>(from)].place == Place::Trash) {
		why = refuse("trash", "\"{id}\" is in the trash", { { "id", items[static_cast<size_t>(from)].id } });
		return false;
	}
	if (items[static_cast<size_t>(from)].holds >= 0) {
		why = refuse("joined_something_take_off_first", "\"{id}\" is joined to something: take it off first", { { "id", items[static_cast<size_t>(from)].id } });
		return false;
	}
	const glass::Vessel *sheet = glass::find("filter_paper", PAPER_ML);
	int col = -1, row = -1;
	if (c.contains("at")) {
		if (!c.at("at").is_array() || c.at("at").size() != 2 || !c.at("at").at(0).is_number_integer() || !c.at("at").at(1).is_number_integer()) {
			why = refuse("place_column_row", "a place is \"at\" [column, row]");
			return false;
		}
		int w = 0, h = 0;
		default_size("vessel", PAPER_ML, false, w, h, "filter_paper");
		col = c.at("at").at(0).get<int>();
		row = c.at("at").at(1).get<int>();
		if (const int there = on_grid(col, row, w, h) ? standing_in(col, row, w, h) : -1; !on_grid(col, row, w, h) || there >= 0) {
			why = there >= 0 ? refuse("stands", "\"{value}\" stands there", { { "value", name_of(there) } }) : refuse("off_bench", "that is off the bench");
			return false;
		}
	}
	if (!boundary(why)) {
		return false;
	}
	// what lies on it must fit in it: a cake heaped over its rim is scraped off first
	if (solid_m3(items[static_cast<size_t>(from)]) / (1.0 - sheet->cake_porosity) > sheet->capacity() * 1e-6) {
		why = refuse("more_than_paper_lifts", "more lies in \"{id}\" than its paper lifts: take some out first", { { "id", items[static_cast<size_t>(from)].id } });
		return false;
	}
	const double keeps = cake_keeps_m3(items[static_cast<size_t>(from)], *g) - g->holds_ml * 1e-6 * items[static_cast<size_t>(from)].more_papers;
	int paper = items[static_cast<size_t>(from)].lining;
	if (paper < 0) { // the one its bench set in it: it is a thing of its own from here on
		json alone = json::object();
		alone["format"] = "chem-bench/1";
		alone["room"] = { { "celsius", kelvin(room) - 273.15 }, { "kpa", world().room_pressure() / 1000.0 } };
		alone["template"] = true;
		alone["grid"] = { 60, 40 };
		alone["items"] = json::array({ json{ { "id", "paper" }, { "kind", "vessel" }, { "glassware", "filter_paper" }, { "volume_ml", PAPER_ML }, { "wall", "cellulose" }, { "wall_g", PAPER_G },
				{ "label", "filter paper" }, { "at", { 0, 0 } } } });
		const std::shared_ptr<const Pattern> pattern = pattern_of(alone, tables_key(), why);
		if (!pattern || (paper = graft(*pattern, "paper", why)) < 0) {
			return false;
		}
	}
	Item &f = items[static_cast<size_t>(from)];
	Item &p = items[static_cast<size_t>(paper)];
	// its solids, and of the liquid what wets them and the paper: the lowest layer's first
	std::vector<CellId> cells = holding(f);
	double left = keeps;
	for (size_t k = cells.size(); k-- > 0;) {
		const double has = liquid_m3(cells[k]);
		const double share = has > 0.0 ? std::clamp(left / has, 0.0, 1.0) : 1.0;
		if (!hand_over(cells[k], p.cell, f.id, p.id, true, share, why)) {
			return false;
		}
		left = std::max(left - has * share, 0.0);
	}
	f.lining = p.lining;
	p.lining = -1;
	if (f.more_papers > 0) {
		--f.more_papers;
	} else {
		f.glassware = "funnel";
	}
	f.strata.clear();
	f.tipped.clear();
	f.point_m3 = f.point_u = 0.0;
	f.grown = f.grown_m3 = 0.0;
	p.strata.clear();
	forget_ways(f);
	to_storage(p);
	if (col >= 0) {
		p.place = Place::Bench;
		p.slot = 0;
		p.col = col;
		p.row = row;
	}
	last_taken = p.id;
	note(Notice::Detail, p.id, p.id + " taken out of " + f.id);
	read_view.valid = false;
	return true;
}

// a thing whose glass or whose contents changed at once: what was worked out for it is worked out again
auto Lab::Impl::forget_ways(Item &x) -> void {
	forget_walls(x);
	x.contact_read.clear();
	x.lying_m3 = -1.0;
	x.cloud_m3 = x.bed_share = x.floc_m = x.suspended = 0.0;
	x.falling = Item::Falling{};
}

auto Lab::Impl::stop_seep(Item &x) -> void {
	if (x.seeps.index >= 0 && world().edges()[static_cast<size_t>(x.seeps.index)].open) {
		const Refusal parted = world().disconnect(x.seeps);
		CHEM_ASSERT(parted == Refusal::None, refusal_text(parted));
	}
	x.seeps = EdgeId{};
}

// a paper cone on its own: what stands over what it keeps wet seeps through it, by the funnel's own law with no stem's
// column hanging under it, onto what is under it
auto Lab::Impl::set_seeps() -> void {
	if (world().mid_step()) { // (what a command moved in this step is not settled yet: a drain made now could be given no rate and be closed
		return; // by none, and one with no rate lets all through. Its seep begins with the next step)
	}
	for (Item &x : items) {
		const glass::Vessel *g = glass_of(x);
		if (g == nullptr || !g->is_paper() || x.retired || x.place == Place::Lining || x.place == Place::Trash || world().meta(x.cell).frozen) {
			continue;
		}
		const double over = std::max(liquid_m3(x.cell) - cake_keeps_m3(x, *g), 0.0);
		const int tray_at = find("tray");
		const CellId onto = x.pours_into >= 0 ? poured_cell(items[static_cast<size_t>(x.pours_into)])
							: x.col >= 0 ? puddle_at(item_x_cm(x)) : tray_at >= 0 ? items[static_cast<size_t>(tray_at)].cell : CellId{};
		if (x.seeps.index >= 0) {
			const Edge &e = world().edges()[static_cast<size_t>(x.seeps.index)];
			if (!e.open || !(e.b == onto) || !(over > 0.0)) {
				stop_seep(x);
			}
		}
		if (!(over > 0.0) || onto.index < 0 || (x.seeps.index < 0 && world().connect_drain(x.cell, onto, &x.seeps) != Refusal::None)) {
			continue;
		}
		const Fill held = fill(x);
		const double h = held.defined ? std::clamp(g->level(held.condensed * 1e6) - g->floor, 0.0, g->paper_height) : 0.0; // cm
		const double k = 100.0 / (g->paper_herzberg_s * 10.0 * 10.0) * chem::solvent_viscosity(table(), 293.15) / chem::cell_liquid_viscosity(table(), world().snapshot_cell(x.cell), kelvin(x.cell));
		const double a = g->cone_half_angle;
		const double rate = k * 2.0 * PI * chem::portable::tan(a) / chem::portable::cos(a) * h * h * h / 6.0 * 1e-6;
		const Refusal set = world().set_drain(x.seeps, std::min(rate, over / sim->step_seconds()), 0.0, 0.0);
		CHEM_ASSERT(set == Refusal::None, refusal_text(set));
	}
}

} // namespace lab
