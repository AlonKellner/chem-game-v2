// The tutorial recorder (Stage 234, GAME_SPEC §13.11; §18 D18; the redesign's T-ED-4): the screen's names found back
// from their places (Ui::name_at, the inverse of locate), every tutorial recorded as it is played, the checks
// proposed at a step's end, and a recording made on the screen, played back, kept.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "lab/play.hpp"
#include "lab/recorder.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "legs.hpp"
#include "part.hpp"
#include "pupil.hpp"
#include "authoring.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <thread>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

struct Tutorial {
	std::string id, bench, tutorial;
};

// every experiment of the game with a tutorial
std::vector<Tutorial> tutorials() {
	std::vector<Tutorial> out;
	const json catalogue = json::parse(pupil::read("data/experiments.json")); // (bound: a temporary's member dies before the loop, Stage 232)
	for (const json &e : catalogue.at("experiments")) {
		if (e.contains("tutorial") && e.at("tutorial").is_string() && e.contains("bench") && e.at("bench").is_string()) {
			out.push_back({ e.at("id").get<std::string>(), "data/" + e.at("bench").get<std::string>(), "data/" + e.at("tutorial").get<std::string>() });
		}
	}
	return out;
}

// whether `found` names what `n` does: the same name, or one of its family and item located within a few pixels (a
// valued name's value rounded to what a person places)
bool same_place(lab::Ui &ui, const std::string &n, const std::string &found) {
	if (found == n) {
		return true;
	}
	const auto stem = [](const std::string &s) { return s.substr(0, s.find('@')); };
	float ax = 0, ay = 0, bx = 0, by = 0;
	return stem(found) == stem(n) && ui.locate(n, ax, ay) && ui.locate(found, bx, by) && std::hypot(ax - bx, ay - by) <= 3.0f;
}

// a gesture as text, typings in a row as one (as the recorder writes them)
std::vector<std::string> written(const std::vector<lab::TutorialGesture> &gestures) {
	std::vector<std::string> out;
	bool typing = false;
	for (const lab::TutorialGesture &g : gestures) {
		if (!g.type.empty()) {
			if (typing) {
				out.back() += g.type;
			} else {
				out.push_back("type " + g.type);
			}
			typing = true;
			continue;
		}
		typing = false;
		out.push_back(g.drag ? "drag " + g.what + " -> " + g.to : "click " + g.what);
	}
	return out;
}

// whether a recorded gesture is the played one: the same, or a valued name's value rounded (its stem the same)
bool same_gesture(const std::string &played, const std::string &recorded) {
	if (played == recorded) {
		return true;
	}
	const auto stems = [](const std::string &s) {
		std::string out;
		bool value = false;
		for (const char c : s) {
			value = c == '@' ? true : (c == ' ' || c == '>') ? false : value;
			out += value && c != '@' ? std::string() : std::string(1, c);
		}
		return out;
	};
	return played.find('@') != std::string::npos && stems(played) == stems(recorded);
}

} // namespace

// ctest: parts 8
TEST_CASE("recorder: every tutorial played while recorded: each name its gestures use is the name found where it is (name_at, the inverse of locate); what is recorded is its gestures; each step's checks proposed false as it began and true as it ends, its own changed checks among them (Stage 234; Stage 299: a parted record's legs, shared by weight; a long wait on from its last point)") {
	const std::vector<Tutorial> tutorials_all = tutorials();
	REQUIRE(tutorials_all.size() >= 70);
	// (Stage 299) each tutorial's legs (its golden record's parts, each from its point), shared among the parts by the
	// lab's steps they play, the dearest first
	std::vector<Tutorial> all;
	std::vector<legs::Leg> leg_of;
	std::vector<double> weights;
	for (const Tutorial &tu : tutorials_all) {
		for (const legs::Leg &l : legs::of(tu.id)) {
			all.push_back(tu);
			leg_of.push_back(l);
			weights.push_back(l.weight);
		}
	}
	const std::vector<int> share = legs::balanced(weights, part().count);
	std::ostringstream wrong, unproposed;
	int checked = 0, missed = 0, proposals = 0, owns = 0, owns_missed = 0;
	static const char *const FAMILIES[] = { "place", "under", "on", "stands_in", "above_g", "below_g", "above_c", "below_c", "valve_at_least", "valve_at_most", "stirred",
		"shaken", "cloudy", "capped", "lit", "recorded", "noted", "logging", "speed_at_least" };
	for (size_t t = 0; t < all.size(); ++t) {
		if (share[t] != part().index) {
			continue;
		}
		const Tutorial &tu = all[t];
		const legs::Leg &leg = leg_of[t];
		CAPTURE(leg.part);
		pupil::Pupil p(tu.bench, tu.tutorial);
		if (!leg.from.empty()) {
			std::string no;
			REQUIRE_MESSAGE(p.from_point(leg.from, no), tu.id << " part " << leg.part << ": " << no);
		}
		const json steps_json = json::parse(pupil::read(tu.tutorial)).at("steps");
		p.ui->record_tutorial(true);
		std::vector<lab::TutorialGesture> played;
		std::string why;
		const auto check = [&](const std::string &n, const std::string &from) {
			float x = 0, y = 0;
			if (n.rfind("depth:", 0) == 0) {
				return; // (Stage 508: where the hand puts a pipette's tip, once it holds it: what is recorded, below, holds it)
			}
			if (!p.ui->locate(n, x, y)) {
				return; // (not on the screen until a gesture before it: the play finds it then)
			}
			++checked;
			const std::string found = p.ui->name_at(x, y, from);
			if (!same_place(*p.ui, n, found)) {
				if (++missed <= 40) {
					wrong << tu.id << " step " << p.tutorial().step + 1 << ": " << n << (from.empty() ? "" : " (from " + from + ")") << " found as \"" << found << "\"\n";
				}
			}
		};
		bool ok = true;
		while (ok && p.tutorial().state == lab::TutorialView::Running && p.tutorial().step < p.tutorial().steps) {
			const int step = p.tutorial().step;
			const lab::LabView before_view = p.ui->lab().view();
			const double before_speed = p.ui->speed();
			for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
				if (g.type.empty()) {
					check(g.what, "");
					if (g.drag) {
						check(g.to, g.what);
					}
				}
				played.push_back(g);
				if (!p.lab::Pupil::play(g, why)) {
					ok = false;
					break;
				}
			}
			if (const auto w = leg.wait_from.find(step); ok && w != leg.wait_from.end()) {
				// (Stage 299) a long wait: on from the golden record's last point in it (verify's parts play the rest)
				std::string no;
				REQUIRE_MESSAGE(p.from_point(w->second, no), tu.id << " step " << step + 1 << ": " << no);
			}
			ok = ok && p.lab::Pupil::watch([&] { return p.tutorial().step != step || p.tutorial().state != lab::TutorialView::Running; }, lab::VerifyOptions{}.wait_s, 1.0 / 3.0, why);
			if (!ok) {
				break;
			}
			const bool leg_ends = step == leg.last_step; // (Stage 299: this leg's last step)
			// the step's checks proposed: each false as it began, true as it ends; the tutorial's own that changed among them
			const lab::LabView after_view = p.ui->lab().view();
			const lab::StepEnd before{ before_view, before_speed }, after{ after_view, p.ui->speed() };
			const std::vector<json> proposed = lab::propose(before, after);
			for (const json &c : proposed) {
				++proposals;
				std::string no;
				CHECK_MESSAGE((!lab::holds_when(c, before, no) && lab::holds_when(c, after, no)), tu.id << " step " << step + 1 << ": " << c.dump());
			}
			const json own_checks = steps_json.at(static_cast<size_t>(step)).value("checks", json::array());
			for (const json &own : own_checks) {
				const json when = own.value("when", json());
				std::string family;
				for (const char *f : FAMILIES) {
					family = when.is_object() && when.contains(f) ? f : family;
				}
				std::string why_before, why_after;
				if (family.empty() || lab::holds_when(when, before, why_before) || !why_before.empty() || !lab::holds_when(when, after, why_after)) {
					continue; // (not one the recorder proposes, or not changed over the step)
				}
				if (family == "above_c" || family == "below_c") {
					const lab::ItemView *b = lab::item_of(before_view, when.value("item", "")), *a = lab::item_of(after_view, when.value("item", ""));
					if (a != nullptr && b != nullptr && std::fabs(a->celsius - b->celsius) <= 2.0) {
						continue; // (a change of 2 K or less: not one the recorder proposes)
					}
				}
				++owns;
				const bool among = std::any_of(proposed.begin(), proposed.end(), [&](const json &c) {
					// (a retired salt's change is proposed by its ions: its item and key the same)
					return c.contains(family) && c.value("item", "") == when.value("item", "");
				});
				if (!among && ++owns_missed <= 40) {
					unproposed << tu.id << " step " << step + 1 << ": " << when.dump() << " (proposed: " << json(proposed).dump() << ")\n";
				}
			}
			if (leg_ends) {
				break;
			}
		}
		CHECK_MESSAGE(ok, tu.id << ": " << why);
		// what was recorded is what was played
		std::vector<std::string> b = written(p.ui->tutorial_recorded());
		const std::vector<std::string> a = written(played);
		for (size_t j = 0; j < b.size(); ++j) {
			if (b[j] == "click pause" && (j >= a.size() || a[j] != b[j])) {
				b.erase(b.begin() + static_cast<std::ptrdiff_t>(j--)); // (the clock started again after an alarm held it: the pupil's click, as a person's)
			}
		}
		size_t k = 0;
		while (k < a.size() && k < b.size() && same_gesture(a[k], b[k])) {
			++k;
		}
		CHECK_MESSAGE((k == a.size() && k == b.size()), tu.id << ": recorded " << b.size() << " gestures of " << a.size() << " played; the first apart, gesture " << k + 1 << ": played \""
								 << (k < a.size() ? a[k] : std::string("(none)")) << "\", recorded \"" << (k < b.size() ? b[k] : std::string("(none)")) << "\"");
	}
	MESSAGE(checked << " names checked; " << proposals << " checks proposed; " << owns << " of the tutorials' own changed");
	CHECK_MESSAGE(owns_missed == 0, owns_missed << " of the tutorials' own checks not proposed:\n" << unproposed.str());
	CHECK_MESSAGE(missed == 0, missed << " names not found back:\n" << wrong.str());
}

namespace {

// the demo's bench in a catalogue, authored
void author_demo(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	p.click("menu:experiments");
	p.frames(10);
	p.click("menu:author:demo");
	p.frames(3);
	REQUIRE(p.ui->authoring());
}

// frames, the playback's thread given time between them, until the screen says how it played back (at most a minute)
std::string played_back(pupil::Pupil &p) {
	for (int i = 0; i < 1200; ++i) {
		p.frames(1);
		const std::string said = p.ui->message();
		if (said.find("not kept") != std::string::npos || said.find("plays to its end") != std::string::npos) {
			return said;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	return "(no verdict in a minute)";
}

double celsius(pupil::Pupil &p, const std::string &id) {
	const lab::LabView view = p.ui->lab().view(); // (bound: item_of points into it)
	const lab::ItemView *v = lab::item_of(view, id);
	return v != nullptr ? v->celsius : -273.15;
}

} // namespace

TEST_CASE("recorder: an item chosen by the right button, whose press opens the details over it, is recorded as that click: its release there is the item's, not the details' (seed, gesture 8: item:stirred; Stage 1028 lost it) (Stage 1191)") {
	Tutorial seed;
	for (const Tutorial &tu : tutorials()) {
		seed = tu.id == "seed" ? tu : seed;
	}
	REQUIRE(seed.id == "seed");
	pupil::Pupil p(seed.bench, seed.tutorial);
	p.ui->record_tutorial(true);
	std::vector<lab::TutorialGesture> played;
	std::string why;
	bool reached = false;
	while (!reached && p.tutorial().state == lab::TutorialView::Running) {
		const int step = p.tutorial().step;
		for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
			if (g.what == "item:stirred" && !g.drag) {
				float x = 0, y = 0;
				REQUIRE(p.ui->locate(g.what, x, y));
				CHECK_MESSAGE(p.ui->name_at(x, y, "") == "item:stirred", "found as \"" << p.ui->name_at(x, y, "") << "\"");
				reached = true;
			}
			played.push_back(g);
			REQUIRE_MESSAGE(p.lab::Pupil::play(g, why), why);
			if (reached) {
				break;
			}
		}
		if (!reached) {
			REQUIRE_MESSAGE(p.lab::Pupil::watch([&] { return p.tutorial().step != step; }, lab::VerifyOptions{}.wait_s, 1.0 / 3.0, why), why);
		}
	}
	REQUIRE(reached);
	p.frames(30); // (a press a frame owes is played at the next)
	const std::vector<std::string> a = written(played), b = written(p.ui->tutorial_recorded());
	REQUIRE(!b.empty());
	CHECK_MESSAGE(same_gesture(a.back(), b.back()), "played \"" << a.back() << "\", recorded last \"" << b.back() << "\" (" << b.size() << " of " << a.size() << ")");
}

TEST_CASE("recorder: a tutorial recorded on the author's bar: the file played with its clock running, each step ended and its checks proposed and ticked, stopped, played back from the bench and kept with it; listed and played (Stage 234)") {
	pupil::Pupil p;
	author_demo(p);
	REQUIRE(authoring::on_screen(*p.ui, "author:record"));
	CHECK(!authoring::on_screen(*p.ui, "recorder:end"));
	p.click("author:record");
	p.frames(3);
	CHECK(!p.ui->authoring());
	CHECK(!p.ui->paused()); // (the clock runs, as played)
	REQUIRE(authoring::on_screen(*p.ui, "recorder:end"));
	CHECK(authoring::on_screen(*p.ui, "recorder:stop"));
	CHECK(!authoring::on_screen(*p.ui, "recorder:next"));
	CHECK(p.drawn("recording step 1"));

	// step 1: the burner under the flask; the step ended, its checks proposed, the first ticked
	p.drag("item:burner", "item:flask");
	p.frames(5);
	p.click("recorder:end");
	p.frames(3);
	CHECK(p.ui->paused());
	REQUIRE(authoring::on_screen(*p.ui, "recorder:check:0"));
	CHECK(authoring::on_screen(*p.ui, "recorder:next"));
	CHECK(p.drawn("[x] "));
	CHECK(p.drawn("Put the burner under the flask")); // (drafted)
	p.click("recorder:next");
	p.frames(3);
	CHECK(!p.ui->paused());
	CHECK(!authoring::on_screen(*p.ui, "recorder:next"));
	CHECK(p.drawn("recording step 2"));

	// step 2: the burner lit; stopped (the step closed as "end step" closes it)
	p.click("item:burner");
	p.frames(3);
	p.click("valve:burner@1");
	p.frames(3);
	p.click("recorder:stop");
	p.frames(1);
	CHECK(p.ui->authoring());
	const std::string said = played_back(p);
	REQUIRE_MESSAGE(said.find("plays to its end") != std::string::npos, said);
	CHECK(authoring::on_screen(*p.ui, "author:record"));
	CHECK(p.ui->lab().view().ticks == 0); // (the author's bench again, its clock held)

	// kept: the bench, its tutorial beside it, and the catalogue naming both
	p.click("author:keep");
	p.frames(6);
	authoring::typed(p, "recorded");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	const std::vector<lab::exports::File> files = p.ui->take_authored();
	const auto file = [&](const std::string &name) -> std::string {
		for (const lab::exports::File &f : files) {
			if (f.name == name) {
				return f.text;
			}
		}
		FAIL("no " << name << " kept");
		return {};
	};
	const json tutorial = json::parse(file("recorded/tutorial.json"));
	CHECK(tutorial.at("format") == "chem-tutorial/1");
	CHECK(tutorial.at("bench") == "bench.json");
	REQUIRE(tutorial.at("steps").size() == 2);
	CHECK(tutorial.at("steps").at(0).at("play") == json::array({ { { "drag", { "item:burner", "item:flask" } } } }));
	CHECK(tutorial.at("steps").at(1).at("play") == json::array({ { { "click", "item:burner" } }, { { "click", "valve:burner@1" } } }));
	REQUIRE(tutorial.at("steps").at(0).at("checks").size() == 1);
	CHECK(tutorial.at("steps").at(0).at("checks").at(0).at("when") == json{ { "item", "burner" }, { "under", "flask" } });
	CHECK(tutorial.at("steps").at(0).at("checks").at(0).at("text") == "the burner is under the flask");
	REQUIRE(tutorial.at("steps").at(1).at("checks").size() == 1);
	CHECK(tutorial.at("steps").at(1).at("checks").at(0).at("when").contains("valve_at_least"));
	CHECK(!tutorial.at("steps").at(1).at("text").get<std::string>().empty());
	const json catalogue = json::parse(file("experiments.json"));
	CHECK(catalogue.at("experiments").at(0).at("tutorial") == "recorded/tutorial.json");

	// a host's next run: listed, played with its tutorial to its end
	pupil::Pupil next;
	std::string why;
	REQUIRE_MESSAGE(next.ui->authored(file("experiments.json"), why, [&](const std::string &path) -> std::optional<std::string> {
		for (const lab::exports::File &f : files) {
			if (f.name == path) {
				return f.text;
			}
		}
		return std::nullopt;
	}),
			why);
	REQUIRE_MESSAGE(next.ui->choose("recorded", why), why);
	REQUIRE(next.ui->tutorial() != nullptr);
	CHECK(next.tutorial().steps == 2);
	CHECK_MESSAGE(lab::follow_through(next, lab::VerifyOptions{}.wait_s, why), why);
	CHECK(next.tutorial().state == lab::TutorialView::Complete);
}

TEST_CASE("recorder: a recording whose playback does not reach its end is not kept, its step said: the flask heated and the burner put out within one step, its warmth ticked; discard leaves (Stage 234)") {
	pupil::Pupil p;
	author_demo(p);
	p.click("author:record");
	p.frames(3);
	p.drag("item:burner", "item:flask");
	p.frames(3);
	p.click("item:burner");
	p.frames(3);
	p.click("valve:burner@1");
	p.frames(3);
	const double was = celsius(p, "flask");
	p.click("speed:" + std::string("100")); // (the clock faster while the flask warms: recorded, played back too)
	p.frames(3);
	for (int i = 0; i < 3000 && celsius(p, "flask") <= was + 10.0; ++i) {
		p.ui->frame(1.0 / 3.0); // (the clock running: the screen's own, no tutorial on it)
	}
	REQUIRE(celsius(p, "flask") > was + 10.0);
	p.click("valve:burner@0");
	p.frames(3);
	p.click("recorder:end");
	p.frames(3);
	for (int k = 1; authoring::on_screen(*p.ui, "recorder:check:" + std::to_string(k)); ++k) {
		p.click("recorder:check:" + std::to_string(k)); // (every one ticked: its warmth among them)
		p.frames(2);
	}
	CHECK(p.drawn("[x] the flask is above"));
	p.click("recorder:stop");
	p.frames(1);
	const std::string said = played_back(p);
	CHECK_MESSAGE(said.find("not kept") != std::string::npos, said);
	CHECK_MESSAGE(said.find("step 1") != std::string::npos, said);
	CHECK(p.ui->authoring());
	p.click("author:keep");
	p.frames(6);
	authoring::typed(p, "unkept");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	for (const lab::exports::File &f : p.ui->take_authored()) {
		CHECK(f.name.find("tutorial") == std::string::npos);
	}

	// discard: back to the author's bench, nothing recorded
	p.click("author:record");
	p.frames(3);
	p.drag("item:flask", "square:25,27");
	p.frames(3);
	p.click("recorder:discard");
	p.frames(3);
	CHECK(p.ui->authoring());
	CHECK(!authoring::on_screen(*p.ui, "recorder:end"));
	CHECK(json::parse(p.ui->authored_bench()).at("items").at(0).at("at") == json::array({ 23, 23 }));
}

TEST_CASE("recorder: played at a person's pace (data/plays/recorder.json): the burner carried under the flask by hand, the step ended, the burner lit, stopped, played back and kept; the recording is the gestures a person made (Stage 234)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/recorder.json"), play, why), why);
	std::map<std::string, std::string> said; // the screen's message at each mark's last frame
	std::vector<lab::exports::File> files;
	for (int i = 0; i < 6000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (play.mark() == "stopped") {
			std::this_thread::sleep_for(std::chrono::milliseconds(20)); // (the playback's thread given its time, as a person waits)
		}
		if (!play.mark().empty()) {
			said[play.mark()] = p.ui->message();
		}
		for (lab::exports::File &f : p.ui->take_authored()) {
			files.push_back(std::move(f));
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	CHECK(said["still_held"].find("not kept") == std::string::npos);
	CHECK_MESSAGE(said["stopped"].find("plays to its end") != std::string::npos, said["stopped"]);
	json tutorial;
	for (const lab::exports::File &f : files) {
		tutorial = f.name == "lit/tutorial.json" ? json::parse(f.text) : tutorial;
	}
	REQUIRE_MESSAGE(tutorial.is_object(), "no tutorial kept");
	REQUIRE(tutorial.at("steps").size() == 2);
	CHECK(tutorial.at("steps").at(0).at("play") == json::array({ { { "drag", { "item:burner", "item:flask" } } } }));
	CHECK(tutorial.at("steps").at(0).at("checks").at(0).at("when") == json{ { "item", "burner" }, { "under", "flask" } });
	CHECK(tutorial.at("steps").at(1).at("play") == json::array({ { { "click", "item:burner" } }, { { "click", "valve:burner@1" } } }));
}

TEST_CASE("RECDBG emulsion screw (Stage 1191)") {
	Tutorial em;
	for (const Tutorial &tu : tutorials()) {
		em = tu.id == "emulsion" ? tu : em;
	}
	pupil::Pupil p(em.bench, em.tutorial);
	p.ui->record_tutorial(true);
	std::string why;
	bool reached = false;
	for (int guard = 0; guard < 200 && !reached && p.tutorial().state == lab::TutorialView::Running; ++guard) {
		const int step = p.tutorial().step;
		for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
			if (g.what == "screw:tube_a") {
				float x = 0, y = 0, hx = 0, hy = 0;
				const bool loc = p.ui->locate(g.what, x, y);
				const bool held = p.ui->right_details_held(hx, hy);
				MESSAGE("RECDBG locate " << loc << " at " << x << "," << y << " held " << held << " at " << hx << "," << hy << " name_at(tube) ");
				for (const lab::a11y::Element &e : p.ui->elements()) {
					if (e.name.find("tube_a") != std::string::npos || e.name.rfind("panel", 0) == 0 || e.name.rfind("readout", 0) == 0) {
						MESSAGE("RECDBG el " << e.name << " " << e.x << "," << e.y << " " << e.w << "x" << e.h);
					}
				}
				float tx = 0, ty = 0;
				if (p.ui->locate("item:tube_a", tx, ty)) {
					MESSAGE("RECDBG tube at " << tx << "," << ty << " named " << p.ui->name_at(tx, ty, ""));
				}
				reached = true;
				break;
			}
			if (p.tutorial().step >= 6) {
				float hx = 0, hy = 0;
				MESSAGE("RECDBG before " << g.what << (g.drag ? " -> " + g.to : "") << ": selected " << p.ui->selected() << " held " << p.ui->right_details_held(hx, hy));
			}
			REQUIRE_MESSAGE(p.lab::Pupil::play(g, why), why);
			if (p.tutorial().step >= 6) {
				float hx = 0, hy = 0;
				MESSAGE("RECDBG after: selected " << p.ui->selected() << " held " << p.ui->right_details_held(hx, hy) << " recorded " << p.ui->tutorial_recorded().size());
			}
		}
		if (!reached) {
			REQUIRE_MESSAGE(p.lab::Pupil::watch([&] { return p.tutorial().step != step; }, lab::VerifyOptions{}.wait_s, 1.0 / 3.0, why), why);
		}
	}
	CHECK(reached);
}
