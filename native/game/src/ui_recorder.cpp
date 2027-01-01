// The tutorial recorder on the screen (Stage 234, GAME_SPEC §13.11; docs/TDD_234_RECORDER.md §3.4): from the author's
// bar, the file played as a player would (its limits applied, the clock running) and every gesture recorded by its
// name; "end step" holds the clock and proposes the step's checks, ticked in the readout; "next step" goes on; "stop"
// plays the recording back strictly from the bench on a thread of its own, and the tutorial is the file's where it
// plays to its end; "discard" leaves it.
#include "ui_impl.hpp"

#include "lab/play.hpp"
#include "lab/verify.hpp"

namespace lab {

namespace {

using json = nlohmann::json;

json gesture_json(const TutorialGesture &g) {
	if (!g.type.empty()) {
		return { { "type", g.type } };
	}
	return g.drag ? json{ { "drag", json::array({ g.what, g.to }) } } : json{ { "click", g.what } };
}

constexpr const char *BAR[] = { "recorder:end", "recorder:stop", "recorder:discard" };
constexpr float CHECK_ROW = 40;
constexpr int CHECKS_MOST = 18;

Rect check_row(int k) {
	return Rect{ READOUT.x + 16, READOUT.y + 150 + static_cast<float>(k) * CHECK_ROW, READOUT.w - 32, CHECK_ROW - 6 };
}

Rect next_button(int checks) {
	return Rect{ READOUT.x + 16, READOUT.y + 166 + static_cast<float>(std::min(checks, CHECKS_MOST)) * CHECK_ROW, 200, 36 };
}

} // namespace

auto Ui::Impl::recorder_locate(std::string_view what, Rect &r) const -> bool {
	if (what == "author:record") {
		r = record_button();
		return author.on && !rec.playback.valid();
	}
	if (!rec.on) {
		return false;
	}
	for (int k = 0; k < 3; ++k) {
		if (what == BAR[k]) {
			r = recorder_button(k);
			return true;
		}
	}
	if (!rec.ending) {
		return false;
	}
	if (what == "recorder:next") {
		r = next_button(static_cast<int>(rec.proposed.size()));
		return true;
	}
	if (what.substr(0, 15) == "recorder:check:") {
		const int k = std::atoi(std::string(what.substr(15)).c_str());
		if (k >= 0 && k < std::min(static_cast<int>(rec.proposed.size()), CHECKS_MOST)) {
			r = check_row(k);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::make_recorder() -> std::unique_ptr<TutorialRecorder> {
	return std::make_unique<TutorialRecorder>([this](float x, float y, std::string_view begun) { return name_at(x, y, begun); },
			[this](const std::string &carried, const std::string &onto) { return carried_onto_vessel(lab->view(), carried, onto); });
}

auto Ui::Impl::record_start() -> void {
	std::string why;
	std::unique_ptr<Lab> played = Lab::open(author.file.dump(), why, lab->tables()); // (its limits applied, as played)
	if (!played) {
		message = why;
		return;
	}
	begin(std::move(played), "author"); // (the author's file kept)
	author.on = false; // the author mode set aside: the screen is play's
	paused = false;
	rec = Recording{};
	rec.on = true;
	rec.before = lab->view();
	rec.before_speed = speed_now();
	tutor_rec = make_recorder();
	message = "recording: play it as a student would; \"end step\" closes each step";
}

auto Ui::Impl::record_end_step() -> void {
	if (!rec.on || rec.ending || !tutor_rec) {
		return;
	}
	std::vector<TutorialGesture> gestures = tutor_rec->take();
	const LabView now = lab->view();
	std::vector<json> proposed = propose(StepEnd{ rec.before, rec.before_speed }, StepEnd{ now, speed_now() });
	if (gestures.empty() && proposed.empty()) {
		message = "nothing done in this step yet, and nothing changed";
		return;
	}
	rec.gestures = std::move(gestures);
	rec.proposed = std::move(proposed);
	rec.ticked.assign(rec.proposed.size(), false);
	if (!rec.ticked.empty()) {
		rec.ticked.front() = true;
	}
	rec.drafted = lab::draft(rec.gestures, now);
	rec.ending = true;
	paused = true; // (held while its checks are chosen)
}

auto Ui::Impl::record_next() -> void {
	if (!rec.ending) {
		return;
	}
	json checks = json::array();
	for (size_t k = 0; k < rec.proposed.size(); ++k) {
		if (rec.ticked[k]) {
			checks.push_back({ { "text", described(rec.proposed[k]) }, { "when", rec.proposed[k] } });
		}
	}
	json play = json::array();
	for (const TutorialGesture &g : rec.gestures) {
		play.push_back(gesture_json(g));
	}
	rec.steps.push_back({ { "title", rec.drafted.title }, { "text", rec.drafted.text }, { "checks", checks }, { "play", play } });
	rec.ending = false;
	rec.proposed.clear();
	rec.ticked.clear();
	rec.gestures.clear();
	rec.before = lab->view();
	rec.before_speed = speed_now();
	paused = false;
}

auto Ui::Impl::record_leave() -> void {
	tutor_rec.reset();
	rec.on = false;
	rec.ending = false;
	author.on = true;
	std::string why;
	if (!author_reopen(author.file, why)) {
		message = why;
	}
}

auto Ui::Impl::record_stop() -> void {
	if (!rec.on) {
		return;
	}
	if (!rec.ending) {
		record_end_step(); // (the step open closed as "end step" closes it, its first check ticked)
	}
	if (rec.ending) {
		record_next();
	}
	if (rec.steps.empty()) {
		message = "nothing recorded: no tutorial";
		record_leave();
		return;
	}
	rec.tutorial = { { "format", "chem-tutorial/1" }, { "note", "Recorded in the author mode (Stage 234, GAME_SPEC §13.11): its texts drafted from the gestures." },
		{ "title", author.name.empty() ? std::string("A recorded tutorial") : author.name }, { "bench", "bench.json" }, { "steps", rec.steps } };
	const std::string bench_text = author.file.dump(), tutorial_text = rec.tutorial.dump();
	rec.playback = std::async(std::launch::async, [bench_text, tutorial_text]() -> std::pair<bool, std::string> {
		std::string why;
		std::unique_ptr<Pupil> p = Pupil::open(bench_text, tutorial_text, true, why);
		if (!p) {
			return { false, why };
		}
		if (!follow_through(*p, VerifyOptions{}.wait_s, why)) {
			return { false, why };
		}
		return { p->tutorial().state == TutorialView::Complete, p->tutorial().state == TutorialView::Complete ? std::string() : "it did not end" };
	});
	record_leave();
	message = "checking the recording: played back from the bench, strictly ...";
}

auto Ui::Impl::record_follow() -> void {
	if (!rec.playback.valid() || rec.playback.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
		return;
	}
	const auto [ok, why] = rec.playback.get();
	if (ok) {
		author.tutorial = rec.tutorial;
		author.changed = true;
		author.leaving = false;
		message = "the recording plays to its end: the tutorial is the bench's (\"keep\" keeps both)";
	} else {
		message = "not kept: the recording played back " + why;
	}
	rec.tutorial = json();
}

auto Ui::Impl::recorder_press(float x, float y) -> bool {
	if (!rec.on) {
		return false;
	}
	for (int k = 0; k < 3; ++k) {
		if (recorder_button(k).has(x, y)) {
			if (k == 0) {
				record_end_step();
			} else if (k == 1) {
				record_stop();
			} else {
				record_leave();
				message = "the recording discarded";
			}
			return true;
		}
	}
	if (rec.ending) {
		for (int k = 0; k < std::min(static_cast<int>(rec.proposed.size()), CHECKS_MOST); ++k) {
			if (check_row(k).has(x, y)) {
				rec.ticked[static_cast<size_t>(k)] = !rec.ticked[static_cast<size_t>(k)];
				return true;
			}
		}
		if (next_button(static_cast<int>(rec.proposed.size())).has(x, y)) {
			record_next();
			return true;
		}
		return READOUT.has(x, y); // (the panel's own)
	}
	return false;
}

auto Ui::Impl::paint_recorder_bar() -> void {
	const char *const LABELS[] = { "end step", "stop", "discard" };
	for (int k = 0; k < 3; ++k) {
		button(recorder_button(k), LABELS[k], k == 0 && rec.ending);
	}
	const Rect r = recorder_button(0);
	text(r.x, r.y + r.h + 14, "recording step " + std::to_string(rec.steps.size() + 1) + ": " + std::to_string(tutor_rec ? tutor_rec->gestures().size() : 0) + " gestures so far", GUIDE, 14);
}

auto Ui::Impl::paint_recorder_panel() -> void {
	outline(READOUT, GRID, 1);
	const float x = READOUT.x + 16;
	text(x, READOUT.y + 34, "step " + std::to_string(rec.steps.size() + 1) + ": " + rec.drafted.title, INK, 20);
	text(x, READOUT.y + 64, rec.drafted.text.size() > 70 ? typeset::start_of(rec.drafted.text, 67) + "..." : rec.drafted.text, DIM, 14);
	text(x, READOUT.y + 104, rec.proposed.empty() ? "nothing changed that a check reads: the step completes at once" : "its checks, from what changed: tick those it waits on", INK, 16);
	text(x, READOUT.y + 126, "(the text is drafted: the text panels write it over)", DIM, 13);
	for (int k = 0; k < std::min(static_cast<int>(rec.proposed.size()), CHECKS_MOST); ++k) {
		button(check_row(k), (rec.ticked[static_cast<size_t>(k)] ? "[x] " : "[ ] ") + described(rec.proposed[static_cast<size_t>(k)]), rec.ticked[static_cast<size_t>(k)], 15);
	}
	button(next_button(static_cast<int>(rec.proposed.size())), "next step", true);
}

} // namespace lab
