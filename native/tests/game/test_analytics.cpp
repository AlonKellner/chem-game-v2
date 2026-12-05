// What the instructor sees (Stage 211, GAME_SPEC §13.9, §18 D11; docs/TDD_211_ANALYTICS.md): a submission verified and
// replayed, read along the way; a class's as one page and two CSVs
#include "lab/analytics.hpp"
#include "lab/play.hpp"
#include "lab/sha256.hpp"
#include "lab/zip.hpp"

#include "../support/doc_check.hpp"
#include "../support/pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace {

using nlohmann::json;
using pupil::Pupil;
using pupil::read;

void catalogue(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
}

std::string entry(const std::string &bundle, const std::string &name) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE_MESSAGE(lab::zip::read(bundle, entries, why), why);
	for (const lab::zip::Entry &e : entries) {
		if (e.name == name) {
			return e.data;
		}
	}
	FAIL("no " << name);
	return {};
}

// Beer and Lambert's tutorial followed through (or played at a person's pace), its report typed (the absorptivity within, the unknown's concentration
// not) and checked, then the notebook's "submit"
std::string beer_submitted(bool person = false, const std::string &absorptivity = "10.2") {
	Pupil p("data/benches/beer.json", "data/tutorials/beer.json");
	p.ui->record("test");
	catalogue(*p.ui);
	if (person) {
		pupil::play_as_person(p, 600); // a person's pace: the timeline as a student lives it
	} else {
		pupil::follow_through(p, 600);
	}
	p.click("report:0");
	p.type(absorptivity);
	p.click("report:1");
	p.type("0.5");
	p.click("report:check");
	for (int i = 0; i < 10; ++i) {
		p.ui->frame(1.0 / 60.0);
	}
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*p.ui, "notebook", missed), missed);
	p.ui->frame(1.0 / 60.0);
	REQUIRE_MESSAGE(lab::tap(*p.ui, "notebook:submit", missed), missed);
	p.ui->frame(1.0 / 60.0);
	std::string why;
	const std::string bundle = p.ui->submission(p.ui->take_journal(), why);
	REQUIRE_MESSAGE(!bundle.empty(), why);
	return bundle;
}

// the cost play's first 250 frames, then the notebook's "submit" (the catalogue given the screen or not)
std::string cost_submitted(bool with_catalogue = false) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	if (with_catalogue) {
		catalogue(*ui);
	}
	ui->record("test");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 250 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
	}
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*ui, "notebook", missed), missed);
	ui->frame(1.0 / 120.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "notebook:submit", missed), missed);
	ui->frame(1.0 / 120.0);
	const std::string bundle = ui->submission(ui->take_journal(), why);
	REQUIRE_MESSAGE(!bundle.empty(), why);
	return bundle;
}

// the bundle with one entry's text changed, its manifest's line for it made to agree
std::string edited(const std::string &bundle, const std::string &name, const std::string &from, const std::string &to) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE(lab::zip::read(bundle, entries, why));
	for (lab::zip::Entry &e : entries) {
		if (e.name == name) {
			const size_t at = e.data.find(from);
			REQUIRE_MESSAGE(at != std::string::npos, from);
			e.data.replace(at, from.size(), to);
			for (lab::zip::Entry &m : entries) {
				if (m.name == "manifest.json") {
					nlohmann::ordered_json j = nlohmann::ordered_json::parse(m.data);
					for (auto &l : j["entries"]) {
						if (l["name"] == name) {
							lab::Sha256 h;
							h.update(e.data.data(), e.data.size());
							l["bytes"] = e.data.size();
							l["sha256"] = h.hex();
						}
					}
					m.data = j.dump(1, '\t') + "\n";
				}
			}
		}
	}
	return lab::zip::stored(entries);
}

const lab::ScreenReplay::Prepare WITH_CATALOGUE = [](lab::Ui &ui) { catalogue(ui); };

// D11: what the analysis read is what the student's screen showed, as the bundle's own files have it
void as_the_bundle_says(const lab::analytics::Student &s, const std::string &bundle) {
	const json report = json::parse(entry(bundle, "report.json"));
	const json &items = report.at("items");
	REQUIRE(items.size() == s.items.size());
	for (size_t k = 0; k < s.items.size(); ++k) {
		const lab::analytics::Item &it = s.items[k];
		CAPTURE(it.label);
		CHECK(it.label == items[k].at("label").get<std::string>());
		CHECK(it.checked == items[k].at("checked").get<bool>());
		if (items[k].contains("answer")) {
			CHECK(it.answer == items[k].at("answer").get<std::string>());
		}
		if (it.checked) {
			CHECK(it.checked_within == items[k].at("within").get<bool>());
			CHECK(it.within == it.checked_within); // judged again at the mark, as the student's check judged it
			if (items[k].contains("truth") && !items[k].at("truth").is_null()) {
				REQUIRE(it.truth.has_value());
				CHECK(*it.truth == items[k].at("truth").get<double>());
			}
		}
	}
	const json screen = json::parse(entry(bundle, "resume.json")).at("screen");
	if (screen.contains("tutorial_state")) {
		CHECK(s.tutorial == screen.at("tutorial_state").value("state", "running"));
		CHECK(s.step == screen.at("tutorial_state").at("step").get<int>());
	}
	const json notebook = json::parse(entry(bundle, "notebook.json"));
	CHECK(s.notebook == static_cast<int>(notebook.at("entries").size()));
}

} // namespace

TEST_CASE("analytics: Beer and Lambert's submission read by replay: the report's items as the student's report.json has them, each truth, the tutorial's state and steps, the notebook, the time on task, played at a person's pace (Stage 211: D11)") {
	const std::string bundle = beer_submitted(true);
	const lab::analytics::Student s = lab::analytics::analyse(bundle, "beer.zip", WITH_CATALOGUE);
	REQUIRE_MESSAGE(s.verified, s.why);
	CHECK(s.same_build);
	CHECK(s.file == "beer.zip");
	CHECK(!s.experiment.empty());
	as_the_bundle_says(s, bundle);
	// the outcome: the absorptivity typed within its 4 %, the concentration not; both checked
	REQUIRE(s.items.size() == 2);
	CHECK(s.items[0].within);
	CHECK(s.items[0].checked);
	REQUIRE(s.items[0].truth.has_value());
	REQUIRE(s.items[0].distance.has_value());
	CHECK(*s.items[0].distance == doctest::Approx(10.2 - *s.items[0].truth));
	CHECK_FALSE(s.items[1].within);
	CHECK(s.within == 1);
	CHECK(s.checks == 1);
	CHECK(s.tutorial == "complete");
	CHECK(s.steps > 0);
	// the timeline: every step entered in order, each left before the next began; time on task within the screen's
	REQUIRE(static_cast<int>(s.timeline.size()) == s.steps);
	for (size_t k = 0; k < s.timeline.size(); ++k) {
		CHECK(s.timeline[k].index == static_cast<int>(k));
		CHECK(s.timeline[k].left_s >= s.timeline[k].entered_s);
		if (k > 0) {
			CHECK(s.timeline[k].entered_s == s.timeline[k - 1].left_s);
		}
	}
	CHECK(s.screen_s > 0.0);
	CHECK(s.active_s > 0.0);
	CHECK(s.active_s <= s.screen_s);
	CHECK(s.lab_s > 0.0);
	REQUIRE(s.first_reading_s.has_value());
	CHECK(*s.first_reading_s <= s.screen_s);
	CHECK(s.notebook > 0);
	CHECK(s.by_instruments > 0);
	CHECK(s.commands > 0);
	CHECK(s.invariants_held);
	bool reading = false, check = false, complete = false;
	for (size_t k = 0; k < s.events.size(); ++k) {
		reading |= s.events[k].kind == "reading";
		check |= s.events[k].kind == "check";
		complete |= s.events[k].kind == "complete";
		if (k > 0) {
			CHECK(s.events[k].s >= s.events[k - 1].s);
		}
	}
	CHECK(reading);
	CHECK(check);
	CHECK(complete);
	// the class: a function of the bundles alone, byte for byte
	const lab::analytics::Student again = lab::analytics::analyse(bundle, "beer.zip", WITH_CATALOGUE);
	CHECK(lab::analytics::class_csv({ s }) == lab::analytics::class_csv({ again }));
	CHECK(lab::analytics::items_csv({ s }) == lab::analytics::items_csv({ again }));
	const std::string html = lab::analytics::class_html({ s }, "A class");
	CHECK(html == lab::analytics::class_html({ again }, "A class"));
	CHECK_MESSAGE(doc_check::html(html).empty(), doc_check::html(html));
	CHECK(html.find("copper's molar absorptivity at 750 nm") != std::string::npos);
	CHECK(html.find("1 of 2") != std::string::npos);
	// LAB_CLASS_OUT: the class's files and the bundle written there, to look at
	if (const char *out = std::getenv("LAB_CLASS_OUT")) {
		const std::pair<const char *, std::string> files[] = { { "beer.zip", bundle }, { "class.html", html }, { "class.csv", lab::analytics::class_csv({ s }) },
			{ "items.csv", lab::analytics::items_csv({ s }) } };
		for (const auto &[name, text] : files) {
			std::ofstream(std::string(out) + "/" + name, std::ios::binary) << text;
		}
	}
}

TEST_CASE("analytics: D11's self-test: a bundle whose answer is edited (its hashes made to agree) is not verified and nothing else is read from it; an item's answer changed after the replay differs from the bundle's report.json (Stage 211)") {
	const std::string bundle = beer_submitted();
	// the student's answer edited in its report, its manifest made to agree
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE(lab::zip::read(bundle, entries, why));
	for (lab::zip::Entry &e : entries) {
		if (e.name == "report.json") {
			const size_t at = e.data.find("\"0.5\"");
			REQUIRE(at != std::string::npos);
			e.data.replace(at, 5, "\"0.02\"");
		}
	}
	for (lab::zip::Entry &m : entries) {
		if (m.name == "manifest.json") {
			nlohmann::ordered_json j = nlohmann::ordered_json::parse(m.data);
			for (auto &l : j["entries"]) {
				for (const lab::zip::Entry &e : entries) {
					if (l["name"] == e.name && e.name == "report.json") {
						lab::Sha256 h;
						h.update(e.data.data(), e.data.size());
						l["bytes"] = e.data.size();
						l["sha256"] = h.hex();
					}
				}
			}
			m.data = j.dump(1, '\t') + "\n";
		}
	}
	const lab::analytics::Student edited = lab::analytics::analyse(lab::zip::stored(entries), "edited.zip", WITH_CATALOGUE);
	CHECK_FALSE(edited.verified);
	CHECK_MESSAGE(edited.why.find("report.json") != std::string::npos, edited.why);
	CHECK(edited.items.empty());
	CHECK(edited.timeline.empty());
	CHECK(edited.screen_s == 0.0);
	CHECK(edited.commands == 0);
	const std::string csv = lab::analytics::class_csv({ edited });
	CHECK(csv.find("edited.zip") != std::string::npos);
	CHECK(csv.find(",no,") != std::string::npos);
	// the check fires: an analysis whose answer is not the student's is found
	lab::analytics::Student s = lab::analytics::analyse(bundle, "beer.zip", WITH_CATALOGUE);
	REQUIRE(s.verified);
	REQUIRE(s.items.size() == 2);
	s.items[1].answer = "0.02";
	const json items = json::parse(entry(bundle, "report.json")).at("items");
	CHECK(s.items[1].answer != items[1].at("answer").get<std::string>());
}

TEST_CASE("analytics: the cost play's, with no tutorial and no report: its timeline from the screen and the journal alone; read with another catalogue, said so; clock() (Stage 211)") {
	const std::string bundle = cost_submitted();
	const lab::analytics::Student s = lab::analytics::analyse(bundle, "cost.zip", {});
	REQUIRE_MESSAGE(s.verified, s.why);
	CHECK(s.tutorial == "none");
	CHECK(s.timeline.empty());
	CHECK(s.items.empty());
	CHECK(s.commands > 0);
	CHECK(s.screen_s > 0.0);
	CHECK(s.active_s <= s.screen_s);
	CHECK(s.active_s > 0.5 * s.screen_s); // never a minute without an input: active from the first
	// read with a catalogue the student's screen did not have: not verified, and said why
	const lab::analytics::Student other = lab::analytics::analyse(bundle, "cost.zip", WITH_CATALOGUE);
	CHECK_FALSE(other.verified);
	CHECK_MESSAGE(other.why.find("the catalogue given is not the student's") != std::string::npos, other.why);
	CHECK(lab::analytics::clock(0.0) == "0:00");
	CHECK(lab::analytics::clock(75.9) == "1:15");
	CHECK(lab::analytics::clock(3725.0) == "1:02:05");
}

TEST_CASE("analytics: a class read a little at a time is the class read at once, byte for byte; a submission not verified is watchable, and where its replay stopped agreeing is kept (Stage 218: D11)") {
	const std::string beer = beer_submitted(), cost = cost_submitted(true);
	const std::string report_edited = edited(beer, "report.json", "\"0.5\"", "\"0.02\""), journal_edited = edited(cost, "journal.jsonl", "\"supply\":\"jar\"", "\"supply\":\"flask\"");
	const std::vector<std::pair<std::string, std::string>> bundles{ { "a.zip", beer }, { "b.zip", cost }, { "c.zip", report_edited }, { "d.zip", journal_edited }, { "e.zip", "not a zip" } };
	lab::analytics::Class whole(WITH_CATALOGUE); // (Stage 222: a class, for its references; read in one call)
	for (const auto &[name, bundle] : bundles) {
		whole.add(name, bundle);
	}
	CHECK_FALSE(whole.work(1e10));
	whole.wait();
	const std::vector<lab::analytics::Student> at_once = whole.students();
	for (size_t i = 0; i < bundles.size(); ++i) { // each as analyse reads it
		lab::analytics::Student alone = lab::analytics::analyse(bundles[i].second, bundles[i].first, WITH_CATALOGUE);
		alone.deviation = at_once[i].deviation;
		CHECK(lab::analytics::class_csv({ alone }) == lab::analytics::class_csv({ at_once[i] }));
	}
	lab::analytics::Class c(WITH_CATALOGUE);
	for (const auto &[name, bundle] : bundles) {
		c.add(name, bundle);
	}
	CHECK(c.size() == 5);
	CHECK(c.read() == 0);
	int calls = 0;
	while (c.work(0.0002)) {
		++calls;
		REQUIRE(calls < 1000000);
	}
	CHECK(calls > 5); // (cut many times)
	CHECK(c.read() == 5);
	c.wait(); // (Stage 222: the tutorial's reference, played beside)
	const std::vector<lab::analytics::Student> sliced = c.students();
	REQUIRE(sliced.size() == 5);
	CHECK(lab::analytics::class_csv(sliced) == lab::analytics::class_csv(at_once));
	CHECK(lab::analytics::items_csv(sliced) == lab::analytics::items_csv(at_once));
	CHECK(lab::analytics::class_html(sliced, "A class") == lab::analytics::class_html(at_once, "A class"));
	for (size_t i = 0; i < 5; ++i) {
		CAPTURE(i);
		REQUIRE(sliced[i].events.size() == at_once[i].events.size());
		for (size_t k = 0; k < sliced[i].events.size(); ++k) {
			CHECK(sliced[i].events[k].frame == at_once[i].events[k].frame);
		}
	}
	// verified, both watchable; the report edited: its replay agreed to its end, a file differs; the journal edited: its
	// replay stopped where it differs; not a zip: nothing to watch
	CHECK(sliced[0].verified);
	CHECK(sliced[0].watchable);
	CHECK(sliced[1].verified);
	CHECK_FALSE(sliced[2].verified);
	CHECK(sliced[2].watchable);
	CHECK(sliced[2].differs_frame == -1);
	CHECK_FALSE(sliced[3].verified);
	CHECK(sliced[3].watchable);
	CHECK(sliced[3].differs_frame >= 0);
	CHECK(sliced[3].items.empty());
	CHECK_FALSE(sliced[4].watchable);
	CHECK(c.journal(0) == entry(beer, "journal.jsonl"));
}

namespace {

// what the replaying screen shows of an event or a step (D13)
bool shows(lab::Ui &ui, const std::string &kind, int index) {
	if (kind == "step") {
		return ui.tutorial() != nullptr && ui.tutorial()->view().step >= index;
	}
	if (kind == "reading") {
		return !ui.lab_view().notebook.empty();
	}
	if (kind == "check") {
		for (const lab::Ui::Judged &j : ui.report_judged()) {
			if (j.student.checked) {
				return true;
			}
		}
		return false;
	}
	if (kind == "complete") {
		return ui.tutorial() != nullptr && ui.tutorial()->view().state == lab::TutorialView::Complete;
	}
	return false;
}

// sought to `frame`, the screen shows the moment before; a frame on, the moment itself
bool watched_there(const std::string &journal, int64_t frame, const std::string &kind, int index, std::string &why) {
	std::unique_ptr<lab::ScreenReplay> r = lab::ScreenReplay::open(journal, why, WITH_CATALOGUE);
	if (!r) {
		return false;
	}
	if (!r->seek(frame) || shows(r->ui(), kind, index)) {
		why = kind + " at frame " + std::to_string(frame) + ": already shown";
		return false;
	}
	if (!r->to_frame(frame + 1) || !shows(r->ui(), kind, index)) {
		why = kind + " at frame " + std::to_string(frame) + ": not shown a frame on";
		return false;
	}
	return true;
}

} // namespace

TEST_CASE("analytics: watching is the analysis's moment: each step and event of Beer and Lambert's, the replay sought to its frame shows the moment before it and a frame on the moment itself; its self-test: a frame moved one on is found (Stage 218: D13)") {
	const std::string bundle = beer_submitted();
	const lab::analytics::Student s = lab::analytics::analyse(bundle, "beer.zip", WITH_CATALOGUE);
	REQUIRE(s.verified);
	const std::string journal = entry(bundle, "journal.jsonl");
	int held = 0;
	std::string why;
	for (const lab::analytics::Step &st : s.timeline) {
		if (st.index == 0) {
			continue; // (where the replay begins)
		}
		CHECK_MESSAGE(watched_there(journal, st.frame, "step", st.index, why), why);
		++held;
	}
	const lab::analytics::Event *reading = nullptr;
	for (const lab::analytics::Event &e : s.events) {
		if (e.kind == "reading" || e.kind == "check" || e.kind == "complete") {
			CHECK_MESSAGE(watched_there(journal, e.frame, e.kind, 0, why), why);
			++held;
			reading = e.kind == "reading" ? &e : reading;
		}
	}
	CHECK(held >= 10);
	// the self-test: the first reading's frame a frame later is already shown there
	REQUIRE(reading != nullptr);
	CHECK_FALSE(watched_there(journal, reading->frame + 1, "reading", 0, why));
	CHECK(why.find("already shown") != std::string::npos);
}

TEST_CASE("instructor: the replays' \"a class's submissions...\"; a class read a little each frame over the bench: its table, a student, a step and an event asked to be watched from their frames (D13), a submission not verified watched to where it differs; none of the panel's presses journalled (Stage 218)") {
	const std::string beer = beer_submitted(), journal_edited = edited(cost_submitted(true), "journal.jsonl", "\"supply\":\"jar\"", "\"supply\":\"flask\"");
	const lab::analytics::Student read_alone = lab::analytics::analyse(beer, "a.zip", WITH_CATALOGUE);
	REQUIRE(read_alone.timeline.size() > 3);
	REQUIRE(!read_alone.events.empty());
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	catalogue(*ui);
	ui->record("instructor");
	std::string missed;
	const auto tap = [&](const std::string &what) {
		REQUIRE_MESSAGE(lab::tap(*ui, what, missed), missed);
		ui->frame(1.0 / 60.0);
	};
	const auto drawn = [&](const std::string &text) { return ui->draw().text.find(text) != std::string::npos; };
	for (const char *what : { "menu:experiments", "menu:replays", "menu:class" }) {
		tap(what);
	}
	CHECK(ui->take_class_asked());
	CHECK_FALSE(ui->take_class_asked());
	ui->take_journal(); // (what was journalled so far)
	ui->class_open("A class", WITH_CATALOGUE);
	ui->class_add("a.zip", beer);
	ui->class_add("b.zip", journal_edited);
	ui->class_add("c.zip", "not a zip");
	CHECK(ui->class_shown());
	CHECK(ui->class_size() == 3);
	ui->frame(1.0 / 60.0);
	CHECK(drawn("reading the submissions by replay"));
	for (int i = 0; i < 20000 && ui->class_read() < 3; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(ui->class_read() == 3);
	CHECK(drawn("3 submissions, 1 verified by replay"));
	CHECK(drawn("not verified: journal.jsonl does not replay"));
	// a student: a step and an event, each asked to be watched from its frame; the start
	tap("class:row:0");
	CHECK(drawn("watch from the start"));
	CHECK(drawn("The tutorial's steps"));
	tap("class:step:3");
	std::optional<lab::Ui::ClassWatch> w = ui->take_class_watch();
	REQUIRE(w.has_value());
	CHECK(w->student == 0);
	CHECK(w->verified);
	CHECK(w->frame == read_alone.timeline[3].frame);
	CHECK(w->title.find("a.zip") == 0);
	CHECK_MESSAGE(watched_there(ui->class_journal(0), w->frame, "step", 3, why), why);
	tap("class:event:0");
	w = ui->take_class_watch();
	REQUIRE(w.has_value());
	CHECK(w->frame == read_alone.events[0].frame);
	tap("class:watch");
	w = ui->take_class_watch();
	REQUIRE(w.has_value());
	CHECK(w->frame == 0);
	CHECK_FALSE(ui->take_class_watch().has_value());
	CHECK(ui->class_journal(0) == entry(beer, "journal.jsonl"));
	// one not verified: watched to where it differs, said so; one that is not a submission: nothing to watch
	tap("class:back");
	tap("class:row:1");
	CHECK(drawn("watch up to where it differs"));
	CHECK(drawn("Not verified by replay"));
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("class:step:0", x, y));
	tap("class:watch");
	w = ui->take_class_watch();
	REQUIRE(w.has_value());
	CHECK_FALSE(w->verified);
	CHECK(w->title.find("not verified") != std::string::npos);
	tap("class:back");
	tap("class:row:2");
	CHECK_FALSE(ui->locate("class:watch", x, y));
	tap("class:back");
	tap("class:close");
	CHECK_FALSE(ui->class_shown());
	// the panel's presses: none in the journal
	const std::string journalled = ui->take_journal();
	CHECK_MESSAGE(journalled.find("\"r\":\"in\"") == std::string::npos, journalled.substr(journalled.find("\"r\":\"in\"") == std::string::npos ? 0 : journalled.rfind("\n", journalled.find("\"r\":\"in\"")) + 1, 200));
}

TEST_CASE("analytics: the class's figures are its students' (D15): the class's mistakes summed from its students, a power of ten found; the tutorial followed is 0 from the tutorial played, a marked submission 0 from itself, reference.zip before the tutorial; its self-test: a step dropped is distance 1, named as missed (Stage 222)") {
	const std::string a = beer_submitted(), b = beer_submitted(false, "1.02"), c = cost_submitted(true);
	lab::analytics::Class k(WITH_CATALOGUE);
	k.add("a.zip", a);
	k.add("b.zip", b);
	k.add("c.zip", c);
	while (k.work(0.05)) {
	}
	k.wait();
	REQUIRE(k.read() == 3);
	const std::vector<lab::analytics::Student> students = k.students();
	for (const lab::analytics::Student &s : students) {
		REQUIRE_MESSAGE(s.verified, s.file << ": " << s.why);
	}
	const std::string beer = students[0].experiment;
	CHECK(students[1].experiment == beer);
	// the tutorial followed by its own gestures is the tutorial's procedure: 0 apart
	REQUIRE(!students[0].procedure.empty());
	CHECK_MESSAGE(k.reference_why(beer).empty(), k.reference_why(beer));
	CHECK(k.reference_name(beer) == "the tutorial");
	for (size_t i : { 0, 1 }) {
		CAPTURE(i);
		REQUIRE(students[i].deviation.has_value());
		CHECK(students[i].deviation->reference == "the tutorial");
		CHECK(students[i].deviation->distance == 0);
		CHECK(students[i].deviation->missed.empty());
		CHECK(students[i].deviation->added.empty());
		CHECK(students[i].readings_by_instrument.count("spectrophotometer") == 1);
	}
	CHECK_FALSE(students[2].deviation.has_value()); // (the free lab: no tutorial, none marked)
	CHECK(k.reference_name(students[2].experiment).empty());
	// a submission marked: its experiment's reference, 0 from itself
	CHECK_FALSE(k.is_reference(1));
	CHECK(k.set_reference(1));
	CHECK(k.is_reference(1));
	CHECK(k.reference_name(beer) == "b.zip");
	REQUIRE(k.deviation(1).has_value());
	CHECK(k.deviation(1)->distance == 0);
	CHECK(k.deviation(0)->reference == "b.zip");

	// the class's mistakes: each count its students' summed
	const std::vector<lab::analytics::ExperimentMistakes> ms = lab::analytics::mistakes(students);
	REQUIRE(ms.size() == 2);
	CHECK(ms[0].experiment == beer);
	CHECK(ms[0].students == 2);
	int wrong = 0, entered = 0, failed = 0;
	for (size_t i : { 0, 1 }) {
		for (const lab::analytics::Item &it : students[i].items) {
			wrong += it.within || it.answer.empty() ? 0 : 1;
		}
		entered += static_cast<int>(students[i].timeline.size());
		for (const lab::analytics::Step &st : students[i].timeline) {
			failed += st.failed ? 1 : 0;
		}
	}
	int wrong_counted = 0, power = 0;
	for (const lab::analytics::Mistake &m : ms[0].answers) {
		wrong_counted += m.count;
		if (m.power_of_ten) {
			++power;
			CHECK(m.what.find("1") != std::string::npos);
			CHECK(m.count == 1);
		}
	}
	CHECK(wrong == 3); // (both concentrations, b's absorptivity)
	CHECK(wrong_counted == wrong);
	CHECK(power == 1); // b's 1.02: the truth over ten
	CHECK(ms[0].answers.front().count == 2); // the concentration both typed: most first
	CHECK(ms[0].answers.front().students == 2);
	int step_entered = 0, step_failed = 0;
	for (const lab::analytics::StepFigures &f : ms[0].steps) {
		step_entered += f.entered;
		step_failed += f.failed;
		CHECK(f.mean_s <= f.longest_s);
	}
	CHECK(step_entered == entered);
	CHECK(step_failed == failed);
	const std::string html = lab::analytics::class_html(students, "A class");
	CHECK_MESSAGE(doc_check::html(html).empty(), doc_check::html(html));
	CHECK(html.find("The class's mistakes") != std::string::npos);
	CHECK(html.find("a power of ten off") != std::string::npos);
	CHECK(html.find("Against the tutorial: ") != std::string::npos);
	CHECK(html.find("Instruments: spectrophotometer") != std::string::npos);
	const std::string csv = lab::analytics::mistakes_csv(students);
	CHECK(csv.find("wrong answer") != std::string::npos);
	CHECK(csv.find(",yes\r\n") != std::string::npos); // (the power of ten's row)
	// LAB_CLASS_OUT: the class's bundles and files written there, to open in the game or look at
	if (const char *out = std::getenv("LAB_CLASS_OUT")) {
		const std::pair<const char *, std::string> files[] = { { "a.zip", a }, { "b.zip", b }, { "c.zip", c }, { "class.html", html }, { "class.csv", lab::analytics::class_csv(students) },
			{ "mistakes.csv", csv } };
		for (const auto &[name, text] : files) {
			std::ofstream(std::string(out) + "/" + name, std::ios::binary) << text;
		}
	}

	// reference.zip: before the tutorial, and not among the students
	lab::analytics::Class r(WITH_CATALOGUE);
	r.add_reference("reference.zip", b);
	r.add("a.zip", a);
	while (r.work(1e10)) {
	}
	CHECK(r.size() == 1);
	CHECK_FALSE(r.references_pending()); // (none played: one was added)
	CHECK(r.reference_name(beer) == "reference.zip");
	REQUIRE(r.deviation(0).has_value());
	CHECK(r.deviation(0)->distance == 0);

	// D15's self-test: a step dropped from a's procedure is found, distance 1, named as missed; one added, named as added
	const std::vector<std::string> &steps = students[0].procedure;
	REQUIRE(steps.size() >= 3);
	for (size_t drop : { size_t{ 0 }, steps.size() / 2, steps.size() - 1 }) {
		CAPTURE(drop);
		std::vector<std::string> dropped = steps;
		dropped.erase(dropped.begin() + static_cast<std::ptrdiff_t>(drop));
		const lab::analytics::Student::Deviation d = lab::analytics::deviation(dropped, steps, "the tutorial");
		CHECK(d.distance == 1);
		CHECK(d.added.empty());
		REQUIRE(d.missed.size() == 1);
		CHECK(d.missed[0] == steps[drop]);
		CHECK(d.share == doctest::Approx(1.0 / static_cast<double>(steps.size())));
	}
	std::vector<std::string> more = steps;
	more.insert(more.begin() + 1, "stir flask");
	const lab::analytics::Student::Deviation d = lab::analytics::deviation(more, steps, "the tutorial");
	CHECK(d.distance == 1);
	CHECK(d.missed.empty());
	CHECK(d.added == std::vector<std::string>{ "stir flask" });
	CHECK(lab::analytics::deviation({}, {}, "none").distance == 0);
	CHECK(lab::analytics::deviation({}, {}, "none").share == 0.0);
}

TEST_CASE("analytics: the class's refusals and notices by what they were, summed over the students verified, most first; one not verified counts in none (Stage 222: D15)") {
	std::vector<lab::analytics::Student> students(3);
	for (size_t i = 0; i < 3; ++i) {
		students[i].file = "s" + std::to_string(i) + ".zip";
		students[i].experiment = "beer";
		students[i].verified = i < 2;
	}
	students[0].refused_by_reason = { { "no_item", 3 }, { "into_itself", 1 } };
	students[0].reason_words = { { "no_item", "there is no item \"x\"" }, { "into_itself", "a vessel into itself" } };
	students[1].refused_by_reason = { { "no_item", 2 } };
	students[1].reason_words = { { "no_item", "there is no item \"y\"" } };
	students[2].refused_by_reason = { { "no_item", 50 } }; // (not verified)
	students[0].events.push_back({ .kind = "danger", .text = "the flask boils dry" });
	students[1].events.push_back({ .kind = "danger", .text = "the flask boils dry" });
	students[1].events.push_back({ .kind = "reading", .text = "a reading" });
	students[0].invariants_held = false;
	students[1].rollbacks = 2;
	const std::vector<lab::analytics::ExperimentMistakes> ms = lab::analytics::mistakes(students);
	REQUIRE(ms.size() == 1);
	CHECK(ms[0].students == 2);
	REQUIRE(ms[0].refusals.size() == 2);
	CHECK(ms[0].refusals[0].what == "no_item");
	CHECK(ms[0].refusals[0].count == 5);
	CHECK(ms[0].refusals[0].students == 2);
	CHECK(ms[0].refusals[0].words == "there is no item \"x\""); // (the first student's words)
	CHECK(ms[0].refusals[1].what == "into_itself");
	CHECK(ms[0].refusals[1].count == 1);
	REQUIRE(ms[0].notices.size() == 1);
	CHECK(ms[0].notices[0].count == 2);
	CHECK(ms[0].notices[0].students == 2);
	CHECK(ms[0].invariant_stops == 1);
	CHECK(ms[0].rollbacks == 2);
	const std::string csv = lab::analytics::mistakes_csv(students);
	CHECK(csv.find("beer,refusal,no_item,") != std::string::npos);
	CHECK(csv.find("beer,invariant stop,") != std::string::npos);
}

TEST_CASE("instructor: the class's mistakes on the screen, an experiment a page; a student's instruments and its deviation from the tutorial played beside; \"use as the reference\" marks it, 0 from itself; reference.zip is not a student; none of it journalled (Stage 222: D15)") {
	const std::string a = beer_submitted(), b = beer_submitted(false, "1.02");
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	catalogue(*ui);
	ui->record("instructor");
	ui->take_journal();
	std::string missed;
	const auto tap = [&](const std::string &what) {
		REQUIRE_MESSAGE(lab::tap(*ui, what, missed), missed);
		ui->frame(1.0 / 60.0);
	};
	const auto drawn = [&](const std::string &text) { return ui->draw().text.find(text) != std::string::npos; };
	ui->class_open("A class", WITH_CATALOGUE);
	ui->class_add("a.zip", a);
	ui->class_add("b.zip", b);
	CHECK(ui->class_size() == 2);
	for (int i = 0; i < 20000 && ui->class_read() < 2; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(ui->class_read() == 2);
	// a student: its instruments; its deviation once the tutorial has played beside the screen
	tap("class:row:0");
	CHECK(drawn("Instruments: spectrophotometer"));
	for (int i = 0; i < 6000 && !drawn("Against the tutorial"); ++i) {
		ui->frame(1.0 / 60.0);
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
	CHECK(drawn("Against the tutorial"));
	CHECK(drawn("0 apart (0%)"));
	tap("class:reference");
	CHECK(drawn("the reference (marked)"));
	CHECK(drawn("Against a.zip"));
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("class:reference", x, y)); // (marked: nothing more to press)
	tap("class:back");
	// the class's mistakes: b's absorptivity a power of ten off, the concentration both typed
	tap("class:mistakes");
	CHECK(drawn("The class's mistakes: Beer and Lambert"));
	CHECK(drawn("2 students verified"));
	CHECK(drawn("the reference: a.zip"));
	CHECK(drawn("(a power of ten off)"));
	CHECK(drawn("2 x, 2 students"));
	CHECK(drawn("The tutorial's steps"));
	CHECK_FALSE(ui->locate("class:next", x, y)); // (one experiment)
	tap("class:back");
	CHECK(drawn("2 submissions, 2 verified by replay"));
	tap("class:close");
	CHECK_FALSE(ui->class_shown());
	// reference.zip: the reference, not a student
	ui->class_open("Another", WITH_CATALOGUE);
	ui->class_add("reference.zip", b);
	ui->class_add("a.zip", a);
	CHECK(ui->class_size() == 1);
	for (int i = 0; i < 20000 && ui->class_read() < 1; ++i) {
		ui->frame(1.0 / 60.0);
	}
	tap("class:row:0");
	CHECK(drawn("Against reference.zip"));
	tap("class:back");
	tap("class:close");
	const std::string journalled = ui->take_journal();
	CHECK(journalled.find("\"r\":\"in\"") == std::string::npos);
}
