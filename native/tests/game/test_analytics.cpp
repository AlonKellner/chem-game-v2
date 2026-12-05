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

#include <cstdlib>
#include <fstream>
#include <string>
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
std::string beer_submitted(bool person = false) {
	Pupil p("data/benches/beer.json", "data/tutorials/beer.json");
	p.ui->record("test");
	catalogue(*p.ui);
	if (person) {
		pupil::play_as_person(p, 600); // a person's pace: the timeline as a student lives it
	} else {
		pupil::follow_through(p, 600);
	}
	p.click("report:0");
	p.type("10.2");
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
	std::vector<lab::analytics::Student> at_once;
	for (const auto &[name, bundle] : bundles) {
		at_once.push_back(lab::analytics::analyse(bundle, name, WITH_CATALOGUE));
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

// what the replaying screen shows of an event or a step (D12)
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

TEST_CASE("analytics: watching is the analysis's moment: each step and event of Beer and Lambert's, the replay sought to its frame shows the moment before it and a frame on the moment itself; its self-test: a frame moved one on is found (Stage 218: D12)") {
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

TEST_CASE("instructor: the replays' \"a class's submissions...\"; a class read a little each frame over the bench: its table, a student, a step and an event asked to be watched from their frames (D12), a submission not verified watched to where it differs; none of the panel's presses journalled (Stage 218)") {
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
