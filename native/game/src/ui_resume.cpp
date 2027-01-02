// The screen's work kept (chem-screen/1), and the game resumed (chem-resume/1) (Stage 196, GAME_SPEC §13.9,
// docs/TDD_196_SCREEN_WORK.md)
#include "ui_impl.hpp"

#include "lab/journal.hpp"
#include "lab/schema.hpp"

namespace lab {

namespace {

const char *transform_word(AxisTransform t) {
	return t == AxisTransform::Log ? "log" : t == AxisTransform::Inverse ? "inverse" : "plain";
}

AxisTransform transform_of(const std::string &w) {
	return w == "log" ? AxisTransform::Log : w == "inverse" ? AxisTransform::Inverse : AxisTransform::Plain;
}

} // namespace

auto Ui::Impl::screen_work() const -> json {
	json out{ { "format", "chem-screen/1" }, { "bench", bench } };
	if (tutorial) {
		out["tutorial"] = tutorial_json;
		out["tutorial_state"] = json::parse(tutorial->state());
	}
	if (const LevelView v = level_view(); v.standing != LevelStanding::Free) {
		// (Stage 236, §13.12) the level these files are, and its identity made from them
		json level{ { "id", v.id }, { "title", v.title }, { "sha256", v.sha256 } };
		if (!v.from_id.empty()) {
			level["from"] = json{ { "id", v.from_id }, { "sha256", v.from_sha256 } };
		}
		out["level"] = level;
	}
	out["strict"] = strict;
	json checks = json::array();
	for (const ReportCheck &c : report_checks) {
		json one{ { "done", c.done }, { "within", c.within }, { "truth", c.truth }, { "yours", c.yours } };
		if (!c.why.empty()) {
			one["why"] = c.why;
		}
		if (!c.held.empty()) {
			one["held"] = c.held;
		}
		checks.push_back(one);
	}
	json made = json::array();
	for (const std::optional<double> &p : predictions) {
		made.push_back(p ? json(*p) : json(nullptr));
	}
	out["report"] = json{ { "answers", answers }, { "guesses", guesses }, { "predictions", made }, { "checks", checks } };
	out["plot"] = json{ { "x", plot_x }, { "y", plot_y }, { "x_transform", transform_word(plot_tx) }, { "y_transform", transform_word(plot_ty) }, { "fit", plot_fit } };
	out["note"] = json{ { "label", note_label }, { "value", note_value } };
	out["calculator"] = json{ { "kind", calc_kind }, { "reaction", calc_reaction }, { "fields", calc_fields } };
	out["speed"] = speed;
	out["paused"] = paused;
	out["check_every_step"] = check_every_step;
	if (ideal_shown) {
		out["ideal_shown"] = true; // (Stage 300: a pair's ideal lab drawn)
	}
	if (pair_sides) {
		out["sides_shown"] = true; // (Stage 301: a pair's two labs side by side)
	}
	out["view"] = json{ { "scale", vw.scale }, { "x", vw.x }, { "y", vw.y } };
	out["panels"] = json{ { "notebook", notebook_open }, { "tab", notebook_tab }, { "notices", notices_open }, { "hear", hear }, { "cabinet_from", cabinet_from },
		{ "storage_from", storage_from }, { "supplies_query", supplies_query }, { "storage_query", storage_query } };
	if (cabinet_tab != themes::All) {
		out["panels"]["cabinet_tab"] = themes::KEYS[cabinet_tab]; // (Stage 241; "all" left out, as every work before it)
	}
	// (Stage 200) the items chosen, by id, the selected last
	json chosen = json::array();
	for (const int i : group) {
		if (i != selected) {
			chosen.push_back(id(i));
		}
	}
	if (selected >= 0) {
		chosen.push_back(id(selected));
	}
	out["selection"] = chosen;
	const std::vector<ProcedureEntry> steps = procedure();
	if (!steps.empty()) {
		out["procedure"] = json::parse(procedure_json(steps)); // (Stage 205)
	}
	return out;
}

auto Ui::Impl::set_screen_work(const json &w, std::unique_ptr<Lab> placed, std::string &why) -> bool {
	if (!schema::check(w.dump(), "chem-screen/1", why)) {
		why = "not the screen's work: " + why;
		return false;
	}
	bars_gone.clear(); // (Stage 1757: a kept pair of pour bars is of the lab put away)
	bars_gone_level = 0.0f;
	// the tutorial first, on the lab it is set on: refused, nothing is set and no lab placed
	const LabView on = placed ? placed->view() : lab->view();
	std::unique_ptr<Tutorial> t;
	if (w.contains("tutorial")) {
		t = Tutorial::open(w.at("tutorial").get<std::string>(), on, why);
		if (!t || !t->restore(w.at("tutorial_state").dump(), on, why)) {
			why = "the screen's tutorial: " + why;
			return false;
		}
	}
	// the report's lists: none yet, or one an item of the tutorial's report
	const size_t items = t ? t->report().size() : 0;
	for (const char *named : { "answers", "guesses", "predictions", "checks" }) {
		const size_t n = w.at("report").at(named).size();
		if (n != 0 && n != items) {
			why = std::string("the screen's report has ") + std::to_string(n) + " " + named + " for " + std::to_string(items) + " items";
			return false;
		}
	}
	if (placed) {
		begin(std::move(placed), "load");
	}
	bench = w.at("bench").get<std::string>();
	tutorial = std::move(t);
	tutorial_json = tutorial ? w.at("tutorial").get<std::string>() : std::string();
	// (Stage 236) the level it names, held while these files are shown
	level_record = w.contains("level") ? w.at("level") : json();
	level_record_files = level_record.is_object() ? level_files() : std::string();
	strict = w.value("strict", true);
	const json &r = w.at("report");
	answers = r.at("answers").get<std::vector<std::string>>();
	guesses = r.at("guesses").get<std::vector<std::string>>();
	predictions.clear();
	for (const json &p : r.at("predictions")) {
		predictions.push_back(p.is_null() ? std::nullopt : std::optional<double>(p.get<double>()));
	}
	report_checks.clear();
	for (const json &c : r.at("checks")) {
		ReportCheck one;
		one.done = c.at("done").get<bool>();
		one.within = c.at("within").get<bool>();
		one.truth = c.at("truth").get<double>();
		one.yours = c.at("yours").get<double>();
		one.why = c.value("why", "");
		one.held = c.value("held", std::vector<bool>{});
		report_checks.push_back(std::move(one));
	}
	report_focus = guess_focus = -1;
	const json &p = w.at("plot");
	plot_x = p.at("x").get<std::string>();
	plot_y = p.at("y").get<std::string>();
	plot_tx = transform_of(p.at("x_transform").get<std::string>());
	plot_ty = transform_of(p.at("y_transform").get<std::string>());
	plot_fit = p.at("fit").get<bool>();
	note_label = w.at("note").at("label").get<std::string>();
	note_value = w.at("note").at("value").get<std::string>();
	note_focus = 0;
	const json &c = w.at("calculator");
	calc_kind = c.at("kind").get<int>();
	calc_reaction = c.at("reaction").get<int>();
	calc_fields = c.at("fields").get<std::array<std::string, 8>>();
	calc_focus = -1;
	speed = w.at("speed").get<double>();
	paused = w.at("paused").get<bool>();
	check_every_step = w.at("check_every_step").get<bool>();
	// (Stage 300) the lab drawn; (Stage 301) the pair's faces made again from the lab placed, side by side as it was
	show_sides(false);
	if (faced && ideal_shown) {
		swap_face();
	}
	other_face = Face{};
	faced = false;
	ideal_shown = w.value("ideal_shown", false);
	const bool sides_shown = w.value("sides_shown", false);
	viewed = 0;
	// (Stage 290: within the view's part of the screen; one saved when the view was the whole room's, its nearest)
	set_view(view_within(View{ w.at("view").at("scale").get<float>(), w.at("view").at("x").get<float>(), w.at("view").at("y").get<float>() }, VIEW_ROOM));
	const json &panels = w.at("panels");
	notebook_open = panels.at("notebook").get<bool>();
	notebook_tab = panels.at("tab").get<int>();
	notices_open = panels.at("notices").get<bool>();
	hear = panels.at("hear").get<std::array<bool, 4>>();
	cabinet_tab = std::max(themes::find(panels.value("cabinet_tab", std::string("all"))), 0); // (Stage 241; refresh() keeps it to one shown)
	cabinet_from = panels.value("cabinet_from", 0);
	storage_from = panels.value("storage_from", 0);
	supplies_query = panels.value("supplies_query", "");
	storage_query = panels.value("storage_query", "");
	shown_scene.reset();
	shown_k = shown_now();
	refresh();
	show_sides(sides_shown);
	// (Stage 200) the items chosen, by id, on the lab as it is shown
	group.clear();
	selected = -1;
	for (const std::string &chosen : w.value("selection", std::vector<std::string>{})) {
		const int i = item_index(chosen);
		if (i >= 0) {
			group.push_back(i);
			selected = i;
		}
	}
	refresh();
	follow();
	// (Stage 205) the procedure: what was done before, the journal's own from here on (a journal's are this lab's no more)
	procedure_kept.clear();
	if (w.contains("procedure")) {
		std::string no;
		procedure_from_json(w.at("procedure").dump(), procedure_kept, no);
	}
	if (journal) {
		journal->clear_procedure();
	}
	return true;
}

std::vector<ProcedureEntry> Ui::procedure() const {
	impl_->collect();
	return impl_->procedure();
}

std::string Ui::screen_work() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->screen_work().dump();
}

bool Ui::set_screen_work(std::string_view text, std::string &why) {
	impl_->collect();
	const json w = json::parse(text, nullptr, false);
	if (!w.is_object()) {
		why = "the screen's work is not JSON";
		return false;
	}
	return impl_->set_screen_work(w, nullptr, why);
}

namespace {

// (Stage 822) a journal's last records, at least MOST of them where it has them, from the open or checkpoint before
// them (a replay begins there), its header first: what the export of a stopped lab replays
std::string journal_tail(const std::string &text, size_t most) {
	std::vector<size_t> starts; // where each line begins
	for (size_t at = 0; at < text.size();) {
		starts.push_back(at);
		const size_t nl = text.find('\n', at);
		at = nl == std::string::npos ? text.size() : nl + 1;
	}
	if (starts.size() < 2) {
		return text;
	}
	const auto begins = [&](size_t i, std::string_view r) { // (a record's keys are in order: "r" is not its first)
		const size_t end = i + 1 < starts.size() ? starts[i + 1] : text.size();
		const size_t at = text.find(r, starts[i]);
		return at != std::string::npos && at < end;
	};
	size_t from = 1; // (line 0 is the header)
	for (size_t i = 1; i < starts.size(); ++i) {
		if ((begins(i, R"("r":"open")") || begins(i, R"("r":"checkpoint")")) && starts.size() - i >= most) {
			from = i; // the latest place a replay begins with at least MOST records after it
		}
	}
	return text.substr(0, starts[1]) + text.substr(starts[from]);
}

} // namespace

json Ui::Impl::resume_json() const {
	json r{ { "format", "chem-resume/1" }, { "save", lab->save() }, { "screen", screen_work() } };
	if (const std::string f = lab->failure(); !f.empty()) {
		json failure = json::parse(f);
		// (Stage 822, the user, 2026-12-22: "Why doesn't the debug export include the invariant that failed with info
		// about it?") what replays to it: the journal's last records (every command, run and hand's input, with the
		// lab's clock), and the lab as the failing step began (a save that loads and fails on its next step)
		if (journal) {
			const std::string tail = journal_tail(journal->text(), FAILURE_RECORDS);
			failure["journal"] = tail;
			std::string why;
			if (std::unique_ptr<Replay> replay = Replay::open(tail, why, lab->tables()); replay && failure.contains("from_ticks")) { // (Stage 1225: on its own model)
				if (replay->run_to(failure.at("from_ticks").get<int64_t>()) && replay->lab() != nullptr) {
					failure["before"] = replay->lab()->save();
				} else {
					failure["before_why"] = replay->difference().empty() ? "the journal's records do not reach where the step began (a command's own steps passed it)" : replay->difference();
					if (replay->lab() != nullptr) {
						failure["before_command"] = replay->lab()->save(); // (the lab as the command whose steps failed began)
					}
				}
			} else {
				failure["before_why"] = why.empty() ? "no clock where the step began" : why;
			}
		} else {
			failure["before_why"] = "no journal kept (the screen does not record)";
		}
		r["failure"] = std::move(failure);
	}
	return r;
}

std::string Ui::resume_point() const {
	impl_->collect();
	return impl_->resume_json().dump();
}

// the lab of the resume point placed (a journal records it as `load`), and the screen's work set on it; either refused,
// the screen as it was
bool Ui::resume(std::string_view text, std::string &why) {
	Impl &m = *impl_;
	m.collect();
	const json r = json::parse(text, nullptr, false);
	if (!r.is_object()) {
		why = "the resume point is not JSON";
		return false;
	}
	if (!schema::check(r.dump(), "chem-resume/1", why)) {
		why = "not a resume point: " + why;
		return false;
	}
	std::string told; // (Stage 544) what of an older save the tables differ from
	std::unique_ptr<Lab> was = Lab::load(r.at("save").get<std::string>(), why, m.lab->tables(), &told);
	if (!was) {
		why = "the resume point's lab: " + why;
		return false;
	}
	if (!m.set_screen_work(r.at("screen"), std::move(was), why)) {
		return false;
	}
	m.tell_hand(); // (Stage 1803: as Ui::open's)
	if (!told.empty()) {
		m.message = told;
	}
	return true;
}

} // namespace lab
