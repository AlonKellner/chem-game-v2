// parts, storage, goals, the editor (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::item_index(const std::string &name) const -> int {
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (view.items[static_cast<size_t>(i)].id == name) {
			return i;
		}
	}
	return -1;
}

auto Ui::Impl::short_name(const ItemView &v) -> std::string {
	std::string digits;
	for (const char ch : v.id) {
		if (ch >= '0' && ch <= '9') {
			digits += ch;
		}
	}
	return std::string(1, static_cast<char>(v.kind[0] - 'a' + 'A')) + digits;
}

auto Ui::Impl::port_rect(int index, Rect &r) const -> bool {
	if (!is_part(index) || !sends(view.items[static_cast<size_t>(index)].part.kind) || !visible(index)) {
		return false;
	}
	const Rect body = seen_now(index); // (Stage 1899: where it is seen, as all that ends on it)
	r = Rect{ body.x + body.w - 5, body.cy() - 6, 12, 12 };
	return true;
}

auto Ui::Impl::outlet_rect(int index, Rect &r) const -> bool {
	if (index < 0 || index >= static_cast<int>(view.items.size()) || !view.items[static_cast<size_t>(index)].condenser || index == drag) {
		return false;
	}
	const std::string &place = view.items[static_cast<size_t>(index)].place;
	if (place != "bench" && place != "on") {
		return false; // (in the cabinet its outlet leads nowhere)
	}
	const Rect body = rect(index);
	r = Rect{ body.x + body.w + 26 - 7, body.y + body.h + 14 - 7, 14, 14 };
	return true;
}

auto Ui::Impl::sense_rect(int index, Rect &r) const -> bool {
	if (!is_part(index) || !senses(view.items[static_cast<size_t>(index)].part.kind) || !visible(index)) {
		return false;
	}
	const Rect body = seen_now(index);
	r = Rect{ body.cx() - 6, body.y + body.h - 5, 12, 12 };
	return true;
}

auto Ui::Impl::sensed_point(int part, int item, float &x, float &y) const -> void {
	Rect port;
	sense_rect(part, port);
	// (Stage 1899, SM1) where the item is seen, on its way from the hand too; and on the side the port is on, by where the
	// port is over it: from one side to the other it was at once, as the item's middle passed under the port
	const Rect r = seen_now(item);
	x = std::clamp(port.cx(), r.x, r.x + r.w);
	y = r.y + r.h * (view.items[static_cast<size_t>(item)].kind == "vessel" ? 0.8f : 0.5f);
}

auto Ui::Impl::control_point(const std::string &item_id, const std::string &control, float &x, float &y) const -> void {
	const int i = item_index(item_id);
	if (i < 0) {
		x = y = 0;
		return;
	}
	// on the item itself (its controls are not on the bench: Stage 22): a burner's valve at its right side, a
	// vessel's stirring at its foot's right corner, a part's input at its corner
	const Rect body = seen_now(i); // (Stage 1899)
	if (control == "valve") {
		x = body.x + body.w;
		y = body.cy();
		return;
	}
	if (control == "stir") {
		x = body.x + body.w - 6;
		y = body.y + body.h - 8;
		return;
	}
	x = body.x + 4;
	y = control == "reset" ? body.y + body.h - 4 : body.y + 4;
}

auto Ui::Impl::storage_count() const -> int {
	int last = OUTBOX_SLOTS - 1;
	for (const ItemView &v : view.items) {
		last = v.place == "outbox" ? std::max(last, v.slot) : last;
	}
	for (const Goal &g : view.goals) {
		last = std::max(last, g.slot);
	}
	return last + 1;
}

auto Ui::Impl::shown_slots() const -> std::vector<int> {
	std::vector<int> out;
	for (int k = 1; k <= storage_count(); ++k) {
		const Goal *g = goal_of(k);
		bool shown = storage_query.empty();
		for (const ItemView &v : view.items) {
			if (!shown && v.place == "outbox" && v.slot == k) {
				shown = lab::search::matches(storage_query, lab::search::keywords(v, g != nullptr ? std::string_view(g->name) : std::string_view{}, lab_view.secret));
			}
		}
		if (!shown && g != nullptr) {
			std::vector<std::string> words{ "goal", std::to_string(k) };
			words.push_back(g->name);
			std::string w;
			for (const char c : g->name + " ") {
				if (c == ' ') {
					if (!w.empty()) {
						words.push_back(w);
					}
					w.clear();
				} else {
					w += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
				}
			}
			shown = lab::search::matches(storage_query, words);
		}
		if (shown) {
			out.push_back(k);
		}
	}
	return out;
}

auto Ui::Impl::slot_rect(int k) const -> Rect {
	const std::vector<int> shown = shown_slots();
	const auto at = std::find(shown.begin(), shown.end(), k);
	const int pos = at == shown.end() ? -1 : static_cast<int>(at - shown.begin()) - std::clamp(storage_from, 0, storage_most_from());
	if (pos < 0 || pos >= SHOWN_SLOTS) {
		return Rect{ -10000, -10000, 0, 0 };
	}
	return Rect{ OUTBOX.x + 8 + static_cast<float>(pos) * 104, OUTBOX.y + 36, 100, 250 };
}

auto Ui::Impl::storage_thumb() const -> Rect {
	const Rect t = storage_track();
	const float share = static_cast<float>(SHOWN_SLOTS) / static_cast<float>(std::max<size_t>(shown_slots().size(), 1));
	const float w = std::fmax(t.w * std::fmin(share, 1.0f), 24.0f);
	const float at = storage_most_from() > 0 ? static_cast<float>(std::clamp(storage_from, 0, storage_most_from())) / static_cast<float>(storage_most_from()) : 0.0f;
	return Rect{ t.x + (t.w - w) * at, t.y, w, t.h };
}

auto Ui::Impl::slot_at(float x, float y) const -> int {
	for (const int k : shown_slots()) {
		if (slot_rect(k).has(x, y)) {
			return k;
		}
	}
	return 0;
}

auto Ui::Impl::goal_of(int k) const -> const Goal * {
	for (const Goal &g : view.goals) {
		if (g.slot == k) {
			return &g;
		}
	}
	return nullptr;
}

auto Ui::Impl::free_slot() const -> int {
	for (const bool goal_ok : { false, true }) {
		for (int k = 1; k <= storage_count(); ++k) {
			bool held = false;
			for (const ItemView &v : view.items) {
				held = held || (v.place == "outbox" && v.slot == k);
			}
			if (!held && (goal_ok || goal_of(k) == nullptr)) {
				return k;
			}
		}
	}
	return storage_count();
}

auto Ui::Impl::goal_press(float x, float y) -> bool {
	for (const int k : shown_slots()) {
		const Goal *g = goal_of(k);
		if (goal_button(k).has(x, y) && (g == nullptr || !g->game || author_goals())) { // (Stage 240: the author's own)
			if (allowed_click("goal:" + std::to_string(k))) {
				edit_goal(k);
			}
			return true;
		}
	}
	return false;
}

auto Ui::Impl::what_name(const std::string &what) const -> std::string {
	const std::string full = label(view, Quantity{ "", what, "g" });
	const std::string name = full.substr(full.find(": ") + 2);
	const size_t unit_at = name.rfind(" (");
	return unit_at == std::string::npos || name.back() != ')' ? name : name.substr(0, unit_at);
}

auto Ui::Impl::edit_goal(int k) -> void {
	Draft d;
	d.edit = Draft::Goal;
	d.slot = k;
	const Goal *g = goal_of(k);
	if (g != nullptr) {
		d.existing = true;
		d.says = g->name;
		d.terms = g->terms;
	} else {
		d.terms = { default_term() };
	}
	for (size_t r = 0; r < d.terms.size() && r < 3; ++r) {
		d.values[r] = plain(d.terms[r].quantity, d.terms[r].comparison.a);
	}
	open_edit(d);
	pick_row = -1;
}

auto Ui::Impl::goal_edit_press(float x, float y) -> void {
	if (pick_row >= 0) {
		const std::vector<std::string> all = goal_quantities(lab_table());
		for (int i = 0; i < static_cast<int>(all.size()); ++i) {
			if (goal_pick(i).has(x, y) && allowed_click("edit:pick:" + all[static_cast<size_t>(i)])) {
				GoalTerm &t = draft.terms[static_cast<size_t>(pick_row)];
				t.quantity = Quantity{ "", all[static_cast<size_t>(i)], "g" };
			}
		}
		pick_row = -1; // a click anywhere closes the list
		return;
	}
	if (draft.existing && goal_remove().has(x, y)) {
		if (allowed_click("edit:remove") && (author_goals() ? author_goal(json{ { "do", "ungoal" }, { "slot", draft.slot } }) : act({ { "do", "ungoal" }, { "slot", draft.slot } }))) {
			close_edit();
		}
		return;
	}
	if (goal_name_field().has(x, y)) {
		if (allowed_click("edit:name")) {
			focus = 6;
			fresh = false;
		}
		return;
	}
	const std::string row = "edit:term:";
	for (int r = 0; r < static_cast<int>(draft.terms.size()); ++r) {
		GoalTerm &t = draft.terms[static_cast<size_t>(r)];
		const std::string at = row + std::to_string(r) + ":";
		if (term_what(r).has(x, y)) {
			if (allowed_click(at + "what")) {
				pick_row = r;
			}
			return;
		}
		if (goal_species(r) && term_measure(r).has(x, y)) {
			if (allowed_click(at + "measure")) {
				int k = 0;
				while (k < 4 && t.quantity.measure != SPECIES_MEASURES[k]) {
					++k;
				}
				t.quantity.measure = SPECIES_MEASURES[(k + 1) % 4];
			}
			return;
		}
		if (term_compare(r).has(x, y)) {
			if (allowed_click(at + "compare")) {
				int k = 0;
				while (k < 4 && t.comparison.op != GOAL_OPS[k]) {
					++k;
				}
				t.comparison.op = GOAL_OPS[(k + 1) % 4];
			}
			return;
		}
		if (term_value(r).has(x, y)) {
			if (allowed_click(at + "value")) {
				focus = 10 + r;
				fresh = true;
			}
			return;
		}
		if (draft.terms.size() > 1 && term_remove(r).has(x, y)) {
			if (allowed_click(at + "remove")) {
				draft.terms.erase(draft.terms.begin() + r);
				for (size_t k = static_cast<size_t>(r); k + 1 < draft.values.size(); ++k) {
					draft.values[k] = draft.values[k + 1];
				}
				focus = -1;
			}
			return;
		}
	}
	if (draft.terms.size() < 3 && term_add().has(x, y)) {
		if (allowed_click("edit:term:add")) {
			draft.values[draft.terms.size()] = "1";
			draft.terms.push_back(default_term());
		}
	}
}

auto Ui::Impl::goal_command(json &c) -> bool {
	json terms = json::array();
	for (size_t r = 0; r < draft.terms.size(); ++r) {
		char *end = nullptr;
		const double v = std::strtod(draft.values[r].c_str(), &end);
		if (draft.values[r].empty() || end == nullptr || *end != '\0') {
			message = "a value is not a number";
			return false;
		}
		const GoalTerm &t = draft.terms[r];
		terms.push_back({ { "quantity", { { "what", t.quantity.what }, { "measure", t.quantity.measure } } }, { "compare", OP_KEYS[static_cast<int>(t.comparison.op)] }, { "value", v } });
	}
	c = { { "do", "goal" }, { "slot", draft.slot }, { "name", draft.says }, { "terms", terms } };
	return true;
}

// (Stage 240, GAME_SPEC §13.11) the author mode's goals are the file's: a goal set or taken out by the outbox's editor
// is written into the bench's "goals" (its id kept, or "goal<slot>" made unique among its items and goals) and the
// file opened again; no command reaches the lab
auto Ui::Impl::author_goals() const -> bool {
	return author.on && !author.as_student;
}

auto Ui::Impl::author_goal(const json &c) -> bool {
	const int slot = c.at("slot").get<int>();
	return file_edit([&](json &file, std::string &why) {
		json goals = file.value("goals", json::array());
		auto there = std::find_if(goals.begin(), goals.end(), [&](const json &g) { return g.value("slot", 0) == slot; });
		if (c.at("do") == "ungoal") {
			if (there == goals.end()) {
				why = "slot " + std::to_string(slot) + " has no goal";
				return false;
			}
			goals.erase(there);
		} else {
			json g{ { "name", c.at("name") }, { "slot", slot }, { "terms", c.at("terms") } };
			if (there != goals.end()) {
				g["id"] = there->value("id", "");
				*there = g;
			} else {
				const auto taken = [&](const std::string &id) {
					for (const json &j : file.value("items", json::array())) {
						if (j.value("id", "") == id) {
							return true;
						}
					}
					return std::any_of(goals.begin(), goals.end(), [&](const json &o) { return o.value("id", "") == id; });
				};
				std::string id = "goal" + std::to_string(slot);
				for (int n = 2; taken(id); ++n) {
					id = "goal" + std::to_string(slot) + "_" + std::to_string(n);
				}
				g["id"] = id;
				goals.push_back(g);
			}
		}
		if (goals.empty()) {
			file.erase("goals");
		} else {
			file["goals"] = goals;
		}
		return true;
	});
}

auto Ui::Impl::watchable() const -> std::vector<int> {
	std::vector<int> out;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind != "tray" && !is_part_kind(v.kind) && out.size() < 8) {
			out.push_back(i);
		}
	}
	return out;
}

auto Ui::Impl::about_list() const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const int i : watchable()) {
		out.push_back(id(i));
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		if (view.items[static_cast<size_t>(i)].kind == "writer" && (draft.edit != Draft::Writer || id(i) != draft.part)) {
			out.push_back(id(i));
		}
	}
	for (const Goal &g : view.goals) {
		out.push_back(g.id);
	}
	out.resize(std::min<size_t>(out.size(), 15)); // after "any", or "itself": two rows
	return out;
}

auto Ui::Impl::choose_kind(QuantityKind k) -> void {
	draft.kind = static_cast<int>(k);
	draft.quantity.what.clear();
	draft.quantity.measure.clear();
	const std::vector<std::string> c = choices_now();
	if (c.size() == 1) {
		choose_quantity(c.front());
	}
}

auto Ui::Impl::choose_quantity(const std::string &what) -> void {
	Quantity q = draft.quantity;
	q.what = what;
	q.measure = material() ? std::string() : std::string("g");
	if (what == "absorbance_at") { // (Stage 288) at the liquid's peak first
		q.measure = sensed().spectrum.empty() ? std::string("550") : std::to_string(sensed().peak_nm);
	}
	draft.quantity = q;
	if (!q.measure.empty()) {
		set_quantity(q);
	}
}

auto Ui::Impl::choices() const -> std::vector<std::pair<std::string, std::optional<double>>> {
	if (draft.control == "stir") {
		return { { "stir", 1.0 }, { "stop", 0.0 }, { "leave", std::nullopt } };
	}
	if (draft.control == "reset") {
		return { { "reset", 1.0 }, { "leave", std::nullopt } };
	}
	return { { "leave", std::nullopt } }; // a valve: or a value, typed
}

auto Ui::Impl::plain(const Quantity &q, double v) -> std::string {
	const char *f = q.what == "lightness" ? "%.0f" // (Stage 288)
			: q.what == "celsius" || q.what == "valve" || q.what == "fill" ? "%.1f"
			: q.what == "gas_ml" || q.what == "condensed_ml" || q.what == "liquid_ml" ? "%.2f"
			: q.measure == "count"														? "%.0f"
			: q.measure == "size"														? "%.1f"
																						: "%.3f";
	return text_of(f, v);
}

auto Ui::Impl::open_edit(const Draft &d) -> void {
	const bool was_open = draft.edit != Draft::None;
	draft = d;
	focus = -1;
	message.clear();
	// the clock waits while it is written: at 600x the moment could pass first
	if (!was_open) {
		resume = !paused;
	}
	paused = true;
}

auto Ui::Impl::close_edit() -> void {
	draft = Draft{};
	focus = -1;
	if (resume && rung.empty()) {
		paused = false;
	}
	resume = false;
}

auto Ui::Impl::edit_part(int index) -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	Draft d;
	d.part = v.id;
	if (v.kind == "timer") {
		d.edit = Draft::Timer;
		d.preset = clock_text(seconds_of_ticks(v.part.preset));
		open_edit(d);
		return;
	}
	if (v.kind == "notice" || v.kind == "writer") {
		d.edit = v.kind == "notice" ? Draft::Notice : Draft::Writer;
		d.level = v.part.notice_level;
		d.quantity.item = v.part.quantity.item;
		d.says = v.kind == "notice" ? v.part.contains : v.part.says;
		d.writes = v.part.writes;
		d.preset = text_of("%g", seconds_of_ticks(v.part.hold)); // a notice part's seconds
		open_edit(d);
		return;
	}
	if (v.kind != "monitor" && v.kind != "controller") {
		return;
	}
	// it reads what it senses: one that senses nothing says how (§13.3, Stage 26)
	if (v.part.quantity.item.empty() || item_index(v.part.quantity.item) < 0) {
		message = v.id + " senses nothing yet: drag from its sensing port, at its foot, onto what it should watch";
		return;
	}
	d.edit = v.kind == "controller" ? Draft::Controller : Draft::Monitor;
	d.speed = v.part.speed;
	open_edit(d);
	draft.quantity = v.part.quantity;
	if (v.part.watching) {
		draft.kind = static_cast<int>(kind_of(v.part.quantity));
		draft.op = v.part.comparison.op;
		draft.text = { plain(v.part.quantity, v.kind == "controller" ? v.part.target : v.part.comparison.a), plain(v.part.quantity, v.part.comparison.b) };
		return;
	}
	draft.quantity.what.clear();
	draft.quantity.measure.clear();
	// a step with one choice is taken
	const std::vector<QuantityKind> kinds = kinds_of(sensed());
	if (kinds.size() == 1) {
		choose_kind(kinds.front());
	}
}

auto Ui::Impl::edit_rig(const std::string &source, const std::string &item_id, const std::string &control) -> void {
	Draft d;
	d.edit = Draft::Rig;
	d.part = source;
	d.item = item_id;
	d.control = control;
	if (control == "stir") {
		d.setting = { 1.0, 0.0, std::nullopt };
	} else if (control == "reset") {
		d.setting = { 1.0, std::nullopt, std::nullopt };
	}
	d.percent = { "0", "0", "0" };
	open_edit(d);
}

auto Ui::Impl::commit() -> void {
	if (draft.edit == Draft::Controller) {
		if (!allowed_click("edit:set")) {
			return;
		}
		char *end = nullptr;
		const double target = std::strtod(draft.text[0].c_str(), &end);
		if (draft.text[0].empty() || end == nullptr || *end != '\0') {
			message = "the target is not a number";
			return;
		}
		const json c = { { "do", "set" }, { "part", draft.part }, { "item", draft.quantity.item }, { "what", draft.quantity.what }, { "measure", draft.quantity.measure },
			{ "target", target }, { "speed", SPEEDS_NAMED[std::clamp(draft.speed, 0, 2)] } };
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	} else if (draft.edit == Draft::Monitor) {
		if (!allowed_click("edit:set")) {
			return;
		}
		json c = { { "do", "set" }, { "part", draft.part }, { "item", draft.quantity.item }, { "what", draft.quantity.what }, { "measure", draft.quantity.measure },
			{ "compare", OP_KEYS[static_cast<int>(draft.op)] } };
		double a = 0.0, b = 0.0;
		char *end = nullptr;
		a = std::strtod(draft.text[0].c_str(), &end);
		bool ok = !draft.text[0].empty() && end != nullptr && *end == '\0';
		if (two_values(draft.op)) {
			b = std::strtod(draft.text[1].c_str(), &end);
			ok = ok && !draft.text[1].empty() && end != nullptr && *end == '\0';
			c["values"] = { a, b };
		} else {
			c["value"] = a;
		}
		if (!ok) {
			message = "a value is not a number";
			return;
		}
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	} else if (draft.edit == Draft::Timer) {
		if (!allowed_click("edit:set")) {
			return;
		}
		double seconds = 0.0;
		if (!seconds_of(draft.preset, seconds)) {
			message = "the time is not a time: hh:mm:ss.mmm, mm:ss or seconds";
			return;
		}
		const json c = { { "do", "set" }, { "part", draft.part }, { "seconds", seconds } };
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	} else if (draft.edit == Draft::Notice) {
		if (!allowed_click("edit:set")) {
			return;
		}
		const double seconds = std::atof(draft.preset.c_str());
		if (!(seconds > 0.0)) {
			message = "it signals for some seconds after a notice: more than none";
			return;
		}
		const json c = { { "do", "set" }, { "part", draft.part }, { "level", level_name(static_cast<lab::Notice::Level>(draft.level)) }, { "item", draft.quantity.item },
			{ "contains", draft.says }, { "seconds", seconds } };
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	} else if (draft.edit == Draft::Goal) {
		json c;
		if (!allowed_click("edit:set") || !goal_command(c)) {
			return;
		}
		if (guided_commit(c) && (author_goals() ? author_goal(c) : act(c))) {
			close_edit();
		}
	} else if (draft.edit == Draft::Writer) {
		if (!allowed_click("edit:set")) {
			return;
		}
		const json c = { { "do", "set" }, { "part", draft.part }, { "level", level_name(static_cast<lab::Notice::Level>(draft.level)) }, { "item", draft.quantity.item },
			{ "says", draft.says }, { "writes", lab::writes_name(draft.writes) } };
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	} else if (draft.edit == Draft::Rig) {
		if (!allowed_click("edit:set")) {
			return;
		}
		json c = { { "do", "rig" }, { "from", draft.part }, { "item", draft.item }, { "control", draft.control } };
		for (const int side : sides()) {
			const std::optional<double> &v = draft.setting[static_cast<size_t>(side)];
			json value = nullptr;
			if (v) {
				value = draft.control == "stir" ? json(*v > 0.5) : draft.control == "reset" ? json(true) : json(*v);
			}
			c[SIDES[side]] = value;
		}
		if (guided_commit(c) && act(c)) {
			close_edit();
		}
	}
}

auto Ui::Impl::read_percent(int side) -> void {
	char *end = nullptr;
	const double v = std::strtod(draft.percent[static_cast<size_t>(side)].c_str(), &end);
	if (!draft.percent[static_cast<size_t>(side)].empty() && end != nullptr && *end == '\0' && v >= 0.0 && v <= 100.0) {
		draft.setting[static_cast<size_t>(side)] = v / 100.0;
	}
}

auto Ui::Impl::edit_press(float x, float y) -> void {
	if (draft.edit == Draft::Goal && pick_row >= 0) {
		goal_edit_press(x, y);
		return;
	}
	if (edit_cancel().has(x, y)) {
		if (allowed_click("edit:cancel")) {
			close_edit();
		}
		return;
	}
	if (draft.edit != Draft::Choose && edit_done().has(x, y)) {
		commit();
		return;
	}
	if (draft.edit == Draft::Choose) {
		if (choose_rect(0).has(x, y) || choose_rect(1).has(x, y)) {
			const bool into = choose_rect(0).has(x, y);
			if (!allowed_click(into ? "choose:wire" : "choose:reset")) {
				return;
			}
			const std::string source = draft.part, timer = draft.item;
			if (into) {
				close_edit();
				act({ { "do", "wire" }, { "from", source }, { "to", timer } });
			} else {
				edit_rig(source, timer, "reset");
			}
		}
		return;
	}
	if (sensing_edit()) {
		// guided (§13.3, Stage 26): the kind, a choice of it, a material's measure; then the comparison, or a
		// controller's speed and target
		const std::vector<QuantityKind> kinds = kinds_now();
		for (int k = 0; k < static_cast<int>(kinds.size()); ++k) {
			if (kind_rect(k).has(x, y)) {
				if (allowed_click(std::string("edit:kind:") + kind_name(kinds[static_cast<size_t>(k)]))) {
					choose_kind(kinds[static_cast<size_t>(k)]);
				}
				return;
			}
		}
		const std::vector<std::string> choices = choices_now();
		for (int i = 0; i < static_cast<int>(choices.size()); ++i) {
			if (choice_at(i).has(x, y)) {
				if (allowed_click(std::string(material() ? "edit:material:" : "edit:quantity:") + choices[static_cast<size_t>(i)])) {
					choose_quantity(choices[static_cast<size_t>(i)]);
				}
				return;
			}
		}
		const std::vector<std::string> measures = measures_now();
		for (int k = 0; k < static_cast<int>(measures.size()); ++k) {
			if (measure_at(k).has(x, y)) {
				if (allowed_click("edit:measure:" + measures[static_cast<size_t>(k)])) {
					Quantity q = draft.quantity;
					q.measure = measures[static_cast<size_t>(k)];
					set_quantity(q);
				}
				return;
			}
		}
		if (!quantity_chosen()) {
			return;
		}
		for (int k = 0; draft.edit == Draft::Controller && k < 3; ++k) {
			if (pace_rect(k).has(x, y)) {
				if (allowed_click(std::string("edit:speed:") + SPEEDS_NAMED[k])) {
					draft.speed = k;
				}
				return;
			}
		}
		for (int k = 0; draft.edit == Draft::Monitor && k < 7; ++k) {
			if (edit_compare(k).has(x, y)) {
				if (allowed_click(std::string("edit:compare:") + OP_KEYS[k])) {
					draft.op = OPS[k];
				}
				return;
			}
		}
		for (int f = 0; f < value_fields(); ++f) {
			if (edit_field(f).has(x, y)) {
				if (allowed_click("edit:value:" + std::to_string(f))) {
					focus = f;
					fresh = true;
				}
				return;
			}
		}
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			if (edit_nudge(k).has(x, y)) {
				if (!allowed_click("edit:nudge:" + std::to_string(k))) {
					return;
				}
				const int f = focus == 1 && value_fields() == 2 ? 1 : 0;
				std::string &field = draft.text[static_cast<size_t>(f)];
				double scale[3];
				scales(draft.quantity, scale);
				char *end = nullptr;
				double v = std::strtod(field.c_str(), &end);
				if (field.empty() || end == nullptr || *end != '\0') {
					v = now(draft.quantity);
				}
				field = plain(draft.quantity, v + (k < 0 ? -1.0 : 1.0) * scale[3 - (k < 0 ? -k : k)]);
				fresh = true;
				return;
			}
		}
	}
	if (draft.edit == Draft::Goal) {
		goal_edit_press(x, y);
		return;
	}
	if (draft.edit == Draft::Notice || draft.edit == Draft::Writer) {
		for (int k = 0; k < 4; ++k) {
			if (level_rect(k).has(x, y)) {
				if (allowed_click(std::string("edit:level:") + level_name(static_cast<lab::Notice::Level>(k)))) {
					draft.level = k;
				}
				return;
			}
		}
		const std::vector<std::string> items = about_list();
		for (int k = -1; k < static_cast<int>(items.size()); ++k) {
			if (edit_item(k + 1).has(x, y)) {
				const std::string about = k < 0 ? std::string() : items[static_cast<size_t>(k)];
				if (allowed_click("edit:item:" + (about.empty() ? std::string(draft.edit == Draft::Writer ? "itself" : "any") : about))) {
					draft.quantity.item = about;
				}
				return;
			}
		}
		if (says_field().has(x, y)) { // a writer's words; a notice part's text (Stage 28)
			if (allowed_click(draft.edit == Draft::Writer ? "edit:says" : "edit:contains")) {
				focus = 6;
				fresh = false; // words are added to, not replaced
			}
			return;
		}
		if (draft.edit == Draft::Notice && hold_field().has(x, y)) {
			if (allowed_click("edit:seconds")) {
				focus = 2;
				fresh = true;
			}
			return;
		}
		for (int k = 0; draft.edit == Draft::Writer && k < 3; ++k) {
			if (writes_rect(k).has(x, y)) {
				if (allowed_click(std::string("edit:writes:") + lab::writes_name(k))) {
					draft.writes = k;
				}
				return;
			}
		}
	}
	if (draft.edit == Draft::Timer) {
		if (preset_field().has(x, y)) {
			if (allowed_click("edit:value")) {
				focus = 2;
				fresh = true;
			}
			return;
		}
		for (int k : { -3, -2, -1, 1, 2, 3 }) {
			if (preset_nudge(k).has(x, y)) {
				if (!allowed_click("edit:nudge:" + std::to_string(k))) {
					return;
				}
				double t = 0.0;
				if (!seconds_of(draft.preset, t)) {
					t = 300.0;
				}
				const double step = (k == 3 || k == -3) ? 60.0 : (k == 2 || k == -2) ? 10.0 : 1.0;
				draft.preset = clock_text(std::max(0.0, t + (k < 0 ? -step : step)));
				fresh = true;
				return;
			}
		}
	}
	if (draft.edit == Draft::Rig) {
		for (int f = 0; f < 2; ++f) {
			if (form_button(f).has(x, y)) {
				if (allowed_click(f == 1 ? "edit:form:change" : "edit:form:onoff")) {
					draft.change = f == 1;
					focus = -1;
				}
				return;
			}
		}
		const auto options = choices();
		for (const int side : sides()) {
			for (int k = 0; k < static_cast<int>(options.size()); ++k) {
				if (choice_rect(side, k).has(x, y)) {
					if (!allowed_click(std::string("edit:") + SIDES[side] + ":" + options[static_cast<size_t>(k)].first)) {
						return;
					}
					draft.setting[static_cast<size_t>(side)] = options[static_cast<size_t>(k)].second;
					focus = -1;
					return;
				}
			}
			if (draft.control != "valve") {
				continue;
			}
			if (percent_field(side).has(x, y)) {
				if (!allowed_click(std::string("edit:") + SIDES[side] + ":value")) {
					return;
				}
				focus = 3 + side;
				fresh = true;
				read_percent(side);
				return;
			}
			for (int k : { -2, -1, 1, 2 }) {
				if (percent_nudge(side, k).has(x, y)) {
					if (!allowed_click(std::string("edit:") + SIDES[side] + ":nudge:" + std::to_string(k))) {
						return;
					}
					std::string &field = draft.percent[static_cast<size_t>(side)];
					const double v = std::clamp(std::atof(field.c_str()) + (k < 0 ? -1.0 : 1.0) * ((k == 2 || k == -2) ? 10.0 : 1.0), 0.0, 100.0);
					field = text_of("%g", v);
					read_percent(side);
					fresh = true;
					return;
				}
			}
		}
	}
	focus = -1;
}

auto Ui::Impl::part_buttons() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	if (!is_part(selected) || draft.edit != Draft::None) {
		return out;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	const float top = (tutorial ? TUTOR.y + TUTOR.h + 30 : READOUT.y + 30) + 110;
	if (v.kind == "circuit") {
		out.emplace_back("part:open", Rect{ READOUT.x + 16, top, 90, 30 });
		if (v.place == "bench") {
			out.emplace_back("part:give_back", Rect{ READOUT.x + 116, top, 120, 30 });
		}
		return out;
	}
	if (v.kind != "alarm") {
		out.emplace_back("part:edit", Rect{ READOUT.x + 16, top, 90, 30 });
	}
	if (v.kind == "timer") {
		out.emplace_back("part:reset", Rect{ READOUT.x + 116, top, 90, 30 });
	}
	float y = top + 70;
	for (const Wire &w : view.wires) {
		if (w.from == v.id) {
			out.emplace_back("part:unwire:" + w.to, Rect{ READOUT.x + READOUT.w - 60, y - 20, 44, 26 });
			y += 30;
		}
	}
	for (const Rig &r : view.rigs) {
		if (r.from == v.id) {
			out.emplace_back("part:unrig:" + r.item + ":" + r.control, Rect{ READOUT.x + READOUT.w - 60, y - 20, 44, 26 });
			y += 30;
		}
	}
	return out;
}

auto Ui::Impl::part_press(float x, float y) -> bool {
	for (const auto &[name, r] : part_buttons()) {
		if (!r.has(x, y)) {
			continue;
		}
		if (!allowed_click(name)) {
			return true;
		}
		const std::string part_id = id(selected);
		if (name == "part:open") {
			opened = part_id;
		} else if (name == "part:give_back") {
			if (act({ { "do", "uncircuit" }, { "circuit", part_id } })) {
				opened.clear();
				choose_only(-1);
			}
		} else if (name == "part:edit") {
			edit_part(selected);
		} else if (name == "part:reset") {
			act({ { "do", "reset" }, { "timer", part_id } });
		} else if (name.rfind("part:unwire:", 0) == 0) {
			act({ { "do", "unwire" }, { "from", part_id }, { "to", name.substr(12) } });
		} else {
			const std::string rest = name.substr(11);
			const size_t colon = rest.rfind(':');
			act({ { "do", "unrig" }, { "from", part_id }, { "item", rest.substr(0, colon) }, { "control", rest.substr(colon + 1) } });
		}
		return true;
	}
	return false;
}

} // namespace lab
