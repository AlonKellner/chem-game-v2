// An experiment verified by playing it (Stage 199, GAME_SPEC §13.7, Verified by playing; docs/TDD_199_VERIFY.md): the
// pupil (Stage 41's, the tests' until Stage 199) and the catalogue's experiments played through it.
#include "lab/verify.hpp"

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/signals.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

std::string step_of(const TutorialView &t) {
	return "step " + std::to_string(t.step + 1) + " (" + t.title + ")";
}

} // namespace

// ------------------------------------------------------------- the pupil

std::unique_ptr<Pupil> Pupil::open(std::string_view bench, std::string_view tutorial, bool strict, std::string &why) {
	auto p = std::make_unique<Pupil>();
	p->ui = Ui::open(bench, why);
	if (p->ui == nullptr) {
		why = "the bench: " + why;
		return nullptr;
	}
	p->ui->set_strict(strict);
	if (!p->ui->tutor(tutorial, why)) {
		why = "the tutorial: " + why;
		return nullptr;
	}
	return p;
}

std::string Pupil::where() const {
	return " (" + step_of(tutorial()) + ")";
}

bool Pupil::at(const std::string &what, float &x, float &y, std::string &why) {
	if (!ui->locate(what, x, y)) {
		why = "not on the screen: " + what + where();
		return false;
	}
	return true;
}

// (Stage 132: the gestures are the game layer's, lab::tap and lab::drag, shared with `chem_tool study pace`)
bool Pupil::click(const std::string &what, std::string &why) {
	std::string missed;
	if (!lab::tap(*ui, what, missed)) {
		why = "not on the screen: " + missed + where();
		return false;
	}
	return true;
}

// what a drag names: an item is carried, a click to pick it up and a click to put it down (Stage 27), a vessel onto a
// vessel with the right button (the menu: what to pour or tip); from a port, the drawer or a slider, a drag
bool Pupil::drag(const std::string &what, const std::string &to, std::string &why) {
	std::string missed;
	if (!lab::drag(*ui, what, to, missed)) {
		why = "not on the screen: " + missed + where();
		return false;
	}
	return true;
}

void Pupil::type(const std::string &text) {
	for (const char c : text) {
		ui->key(Ui::KeyText, static_cast<uint32_t>(c));
	}
}

bool Pupil::resume(std::string &why) {
	return !ui->paused() || click("pause", why);
}

bool Pupil::play(const TutorialGesture &g, std::string &why) {
	if (!g.type.empty()) {
		type(g.type);
		return true;
	}
	return g.drag ? drag(g.what, g.to, why) : click(g.what, why);
}

std::optional<ItemView> Pupil::item(const std::string &id) const {
	for (const ItemView &v : ui->lab().view().items) {
		if (v.id == id) {
			return v;
		}
	}
	return std::nullopt;
}

bool Pupil::supplied(const std::string &id) const {
	const LabView view = ui->lab().view();
	bool found = false;
	for (const ItemView &s : view.supplies) {
		found = found || s.id == id;
	}
	for (const ItemView &v : view.items) {
		found = found && !(v.id == id && v.place != "retired");
	}
	return found;
}

std::string Pupil::open_checks() const {
	std::string out;
	for (const TutorialCheck &c : tutorial().checks) {
		if (!c.done) {
			out += " [open: " + c.text + (c.now.empty() ? "" : ", now " + c.now) + "]";
		}
	}
	return out;
}

bool Pupil::watch(const std::function<bool()> &done, double seconds, double frame, std::string &why) {
	const int64_t until = ui->lab().ticks() + static_cast<int64_t>(seconds * TICKS_PER_SECOND); // (Stage 117: by the clock)
	while (!done()) {
		if (!resume(why)) {
			return false;
		}
		if (ui->lab().ticks() >= until) {
			why = "waited too long on " + step_of(tutorial()) + open_checks();
			return false;
		}
		if (ui->strict() && !ui->tutorial()->waiting() && tutorial().state == TutorialView::Running) {
			why = step_of(tutorial()) + ": the clock waits for a gesture its gestures did not make; " + ui->message() + open_checks();
			return false;
		}
		ui->frame(frame);
		if (ui->lab().failed()) {
			why = ui->message();
			return false;
		}
	}
	return true;
}

// ---- as a person plays: a second and a half to read and reach before each gesture, the pointer moved across the
// screen frame by frame, the clock running

void Pupil::frames(int n) {
	for (int i = 0; i < n; ++i) {
		ui->frame(1.0 / 60.0);
	}
}

bool Pupil::target(const std::string &what, float &x, float &y, std::string &why) {
	if (what == "outbox") {
		for (const ItemView &v : ui->lab().view().items) {
			if (v.place == "outbox" && ui->locate("item:" + v.id, x, y)) {
				return true; // over it
			}
		}
	}
	return at(what, x, y, why);
}

void Pupil::move(float x0, float y0, float x1, float y1, bool down) {
	for (int i = 1; i <= 20; ++i) {
		const float f = static_cast<float>(i) / 20.0f;
		ui->pointer(x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, down);
		ui->frame(1.0 / 60.0);
	}
}

bool Pupil::person(const TutorialGesture &g, std::string &why) {
	frames(90); // reading the card, finding the thing
	if (!g.type.empty()) {
		for (const char c : g.type) {
			ui->key(Ui::KeyText, static_cast<uint32_t>(c));
			frames(12);
		}
		return true;
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (!g.drag && g.what.rfind("valve:", 0) == 0) {
		// a slider: taken at its knob, where it is now, and dragged
		const std::string burner = g.what.substr(6, g.what.find('@') - 6);
		const std::optional<ItemView> b = item(burner);
		if (!b) {
			why = "no item " + burner + where();
			return false;
		}
		if (!at("valve:" + burner + "@" + std::to_string(b->valve), x0, y0, why) || !at(g.what, x1, y1, why)) {
			return false;
		}
	} else if (g.drag) {
		if (!at(g.what, x0, y0, why) || !target(g.to, x1, y1, why)) {
			return false;
		}
	} else {
		if (!at(g.what, x0, y0, why)) {
			return false;
		}
		x1 = x0;
		y1 = y0;
	}
	move(x0 - 200, y0 - 100, x0, y0, false);
	if (g.what.rfind("item:", 0) == 0) {
		// an item is carried (Stage 27): a click picks it up, it follows the pointer, a click puts it down (onto a vessel
		// it pours into, with the right button: the menu); a click on it alone, put back where it was
		ui->pointer(x0, y0, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(x0, y0, false);
		ui->frame(1.0 / 60.0);
		move(x0, y0, x1, y1, false);
		const int mods = g.drag && carried_onto_vessel(g.what.substr(5), g.to) ? Ui::ModRight : 0;
		ui->pointer(x1, y1, true, mods);
		ui->frame(1.0 / 60.0);
		ui->pointer(x1, y1, false, mods);
		ui->frame(1.0 / 60.0);
		return true;
	}
	ui->pointer(x0, y0, true);
	ui->frame(1.0 / 60.0);
	move(x0, y0, x1, y1, true);
	if (g.what.rfind("plunger:", 0) == 0) {
		// (Stage 89) a hand on a plunger holds it until it gets there or stands: what crosses a nozzle takes its time (a
		// third of a second moved 6 mL of water through two of them), and a person feels it still going
		const std::string id = g.what.substr(8);
		const std::optional<ItemView> start = item(id);
		double before = start ? start->plunger_ml : 0.0;
		for (int k = 0; k < 60; ++k) { // (ten seconds at the most)
			frames(10);
			const std::optional<ItemView> now = item(id);
			const double ml = now ? now->plunger_ml : before;
			if (std::fabs(ml - before) < 0.02) {
				break;
			}
			before = ml;
		}
	}
	ui->pointer(x1, y1, false);
	ui->frame(1.0 / 60.0);
	return true;
}

bool Pupil::drawn(const std::string &text) {
	return ui->draw().text.find(text) != std::string::npos;
}

// ------------------------------------------------------------- the whole run

// The lab waited on a third of a second's frame at a time (Stage 68: the screen's view taken once a frame; Stage 117:
// at 60x, twenty seconds of the clock, how soon a free run sees a step's end and plays the next)
bool follow_through(Pupil &p, double wait_s, std::string &why, int *played) {
	const double frame = 1.0 / 3.0;
	const int steps = p.tutorial().steps;
	int made = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::vector<TutorialGesture> gestures = p.ui->tutorial()->gestures();
		for (const TutorialGesture &g : gestures) {
			if (!p.play(g, why)) {
				return false;
			}
			if (!p.ui->message().empty()) {
				why = "step " + std::to_string(step + 1) + ": " + p.ui->message();
				return false;
			}
		}
		made += static_cast<int>(gestures.size());
		if (played != nullptr) {
			*played = made;
		}
		if (!p.watch([&] { return p.tutorial().step != step || p.tutorial().state != TutorialView::Running; }, wait_s, frame, why)) {
			return false;
		}
		if (p.tutorial().state == TutorialView::Failed) {
			why = "step " + std::to_string(step + 1) + " (" + p.tutorial().title + "): " + p.tutorial().failure;
			return false;
		}
	}
	return true;
}

bool play_as_person(Pupil &p, double wait_s, std::string &why, int *played) {
	const int steps = p.tutorial().steps;
	int made = 0;
	while (p.tutorial().state == TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		const std::string at = "step " + std::to_string(step + 1) + " (" + p.tutorial().title + ")";
		for (const TutorialGesture &g : std::vector<TutorialGesture>(p.ui->tutorial()->gestures())) {
			if (!p.person(g, why)) {
				return false;
			}
			if (played != nullptr) {
				*played = ++made;
			}
			const std::string gesture = std::string(g.drag ? "drag " : "click ") + g.what + (g.drag ? " to " + g.to : std::string());
			if (p.ui->lab().failed() || !p.ui->message().empty()) {
				why = at + ", " + gesture + ": " + p.ui->message();
				return false;
			}
			if (p.tutorial().state != TutorialView::Running) {
				break;
			}
		}
		const int64_t limit = p.ui->lab().ticks() + static_cast<int64_t>(wait_s * TICKS_PER_SECOND); // (Stage 117: by the clock)
		while (p.tutorial().step == step && p.tutorial().state == TutorialView::Running) {
			if (p.ui->lab().ticks() >= limit) {
				why = "waited too long on " + at;
				return false;
			}
			p.ui->frame(0.75);
			if (!p.resume(why)) {
				return false;
			}
			const int64_t before = p.ui->lab().step();
			p.ui->frame(0.5);
			if (p.ui->lab().failed()) {
				why = at + ": " + p.ui->message();
				return false;
			}
			if (p.ui->lab().step() == before && p.tutorial().step == step) {
				why = at + ": the clock stands, waiting for a gesture its gestures did not make; " + p.ui->message();
				return false;
			}
		}
		if (p.tutorial().state == TutorialView::Failed) {
			why = at + ": " + p.tutorial().failure;
			return false;
		}
	}
	return true;
}

// ------------------------------------------------------------- verified

const char *verify_mode_name(VerifyMode mode) {
	switch (mode) {
	case VerifyMode::Strict: return "strict";
	case VerifyMode::Person: return "person";
	case VerifyMode::Free: return "free";
	}
	return "";
}

namespace {

// an entry's file: a path read by `read`, or inlined (as a host hands a screen the catalogue)
std::optional<std::string> file_of(const nlohmann::json &e, const char *key, const std::function<std::optional<std::string>(const std::string &path)> &read) {
	if (!e.is_object() || !e.contains(key)) {
		return std::nullopt;
	}
	const nlohmann::json &f = e.at(key);
	if (f.is_string()) {
		return read ? read(f.get<std::string>()) : std::nullopt;
	}
	return f.is_object() ? std::optional<std::string>(f.dump()) : std::nullopt;
}

std::string named(const nlohmann::json &e, const char *key) {
	return e.is_object() && e.contains(key) && e.at(key).is_string() ? e.at(key).get<std::string>() : std::string("(inlined)");
}

// what a run's end must hold: the tutorial complete, the totals conserved, each of the report's truths worked out
std::string ended_well(const Pupil &p) {
	if (p.tutorial().state != TutorialView::Complete) {
		return "the tutorial did not end";
	}
	const LabView view = p.ui->lab().view();
	if (!view.conserved) {
		return "the totals are not what they were at the start";
	}
	for (const TutorialReport &r : p.ui->tutorial()->report()) {
		std::vector<std::string> truths;
		if (r.choices.empty()) {
			truths.push_back(r.truth);
		}
		for (const TutorialChoice &c : r.choices) {
			truths.push_back(c.truth);
		}
		for (const std::string &truth : truths) {
			double value = 0.0;
			std::string why;
			if (!evaluate(truth, view, value, why) || !std::isfinite(value)) {
				return "the report's \"" + r.label + "\": its truth " + truth + " is not worked out at the end" + (why.empty() ? std::string() : ": " + why);
			}
		}
	}
	return {};
}

VerifyRun run_in(VerifyMode mode, const std::string &bench, const std::string &tutorial, const VerifyOptions &options) {
	VerifyRun run;
	run.mode = mode;
	std::unique_ptr<Pupil> p = Pupil::open(bench, tutorial, mode != VerifyMode::Free, run.why);
	if (p == nullptr) {
		return run;
	}
	const bool played = mode == VerifyMode::Person ? play_as_person(*p, options.wait_s, run.why, &run.gestures) : follow_through(*p, options.wait_s, run.why, &run.gestures);
	run.seconds = seconds_of_ticks(p->ui->lab().ticks());
	if (played) {
		run.why = ended_well(*p);
	}
	run.ok = played && run.why.empty();
	return run;
}

} // namespace

bool verify(std::string_view catalogue_json, const std::function<std::optional<std::string>(const std::string &path)> &read, const std::vector<std::string> &ids,
		const VerifyOptions &options, std::vector<Verified> &out, std::string &why) {
	using json = nlohmann::json;
	out.clear();
	json catalogue;
	try {
		catalogue = json::parse(catalogue_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the catalogue is not JSON: ") + e.what();
		return false;
	}
	if (!catalogue.is_object() || catalogue.value("format", "") != "chem-experiments/1" || !catalogue.contains("experiments") || !catalogue.at("experiments").is_array()) {
		why = "the catalogue is not a \"chem-experiments/1\"";
		return false;
	}
	const json &list = catalogue.at("experiments");
	// the catalogue opened whole, as a screen opens it (its own checks: each entry's files opened)
	std::optional<std::string> first;
	for (const json &e : list) {
		if (e.is_object() && e.contains("bench") && !e.at("bench").is_null()) {
			first = file_of(e, "bench", read);
			break;
		}
	}
	if (!first) {
		why = "the catalogue names no bench that can be read";
		return false;
	}
	std::unique_ptr<Ui> screen = Ui::open(*first, why);
	if (screen == nullptr || !screen->experiments(catalogue_json, why, read)) {
		why = "the catalogue: " + why;
		return false;
	}
	for (const std::string &id : ids) {
		bool found = false;
		for (const json &e : list) {
			found = found || (e.is_object() && e.value("id", "") == id);
		}
		if (!found) {
			why = "the catalogue has no experiment \"" + id + "\"";
			return false;
		}
	}
	for (const json &e : list) {
		const std::string id = e.value("id", "");
		if (!ids.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) {
			continue;
		}
		Verified v;
		v.id = id;
		const bool has_bench = e.contains("bench") && !e.at("bench").is_null(), has_tutorial = e.contains("tutorial") && !e.at("tutorial").is_null();
		const std::string bench_path = named(e, "bench"), tutorial_path = named(e, "tutorial");
		std::optional<std::string> bench, tutorial;
		if (has_bench) {
			bench = file_of(e, "bench", read);
			if (!bench) {
				v.problems.push_back("the bench " + bench_path + " cannot be read");
			} else if (std::string no; Lab::open(*bench, no) == nullptr) {
				v.problems.push_back("the bench " + bench_path + ": " + no);
			}
		}
		if (has_tutorial) {
			tutorial = file_of(e, "tutorial", read);
			if (!tutorial) {
				v.problems.push_back("the tutorial " + tutorial_path + " cannot be read");
			}
		}
		if (v.problems.empty() && bench && tutorial) {
			for (const VerifyMode mode : options.modes) {
				v.runs.push_back(run_in(mode, *bench, *tutorial, options));
			}
		}
		v.ok = v.problems.empty();
		for (const VerifyRun &r : v.runs) {
			v.ok = v.ok && r.ok;
		}
		out.push_back(std::move(v));
	}
	return true;
}

std::string verified_json(const std::vector<Verified> &verified) {
	using json = nlohmann::json;
	json out = json::object();
	json list = json::array();
	bool ok = true;
	for (const Verified &v : verified) {
		json runs = json::array();
		for (const VerifyRun &r : v.runs) {
			runs.push_back({ { "mode", verify_mode_name(r.mode) }, { "ok", r.ok }, { "why", r.why }, { "gestures", r.gestures }, { "seconds", r.seconds } });
		}
		list.push_back({ { "id", v.id }, { "ok", v.ok }, { "problems", v.problems }, { "runs", runs } });
		ok = ok && v.ok;
	}
	out["ok"] = ok;
	out["experiments"] = std::move(list);
	return out.dump();
}

} // namespace lab
