// Limits a file declares (Stage 214, GAME_SPEC §13.10; §18 D12; the roadmap's T-ED-3): a bench's, a tutorial's or a
// catalogue entry's `limits`, the strictest of them held by the lab it opens (saved, written back), each applied while
// that file is open and no longer; a seed per student.
#include "lab/lab.hpp"
#include "lab/limits.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

json bench_file(const std::string &name) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/" + name + ".json");
	REQUIRE_MESSAGE(static_cast<bool>(in), name);
	return json::parse(in);
}

std::unique_ptr<lab::Lab> opened(const json &bench) {
	std::string why;
	auto made = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

lab::Limits parsed(const json &j) {
	lab::Limits l;
	std::string why;
	REQUIRE_MESSAGE(lab::limits_from(j, l, why), why);
	return l;
}

} // namespace

TEST_CASE("limits: a file's limits read, written back as they were, and joined by the strictest (Stage 214)") {
	const json all = { { "debug", false }, { "readings", "instruments" }, { "instruments", { { "ph", false } } }, { "card_values", false },
		{ "sensing", "instruments" }, { "report_truth", "never" }, { "speed_most", 10.0 }, { "supplies", { "burner" } }, { "seed", "per_student" },
		{ "course", "CHEM101" }, { "assignment", "hydrate" }, { "student", "s1" } };
	const lab::Limits l = parsed(all);
	CHECK(!l.debug);
	CHECK(l.instruments);
	CHECK(l.withholds("ph"));
	CHECK(!l.withholds("celsius"));
	CHECK(!l.card_values);
	CHECK(l.sensing);
	CHECK(!l.report_truth);
	CHECK(l.speed_most == 10.0);
	CHECK(l.per_student);
	CHECK(lab::limits_json(l) == all);
	CHECK(lab::limits_json(lab::Limits{}) == json::object());
	CHECK(parsed(json::object()).none());
	CHECK(parsed({ { "instruments", { { "ph", true } } } }).none()); // a quantity shown is no limit

	// the strictest: a limit on in either is on; the least speed; the supplies both list
	const lab::Limits a = parsed({ { "debug", false }, { "speed_most", 100.0 }, { "supplies", { "burner", "balloon" } }, { "course", "A" } });
	const lab::Limits b = parsed({ { "card_values", false }, { "speed_most", 10.0 }, { "supplies", { "balloon", "spec" } }, { "course", "B" } });
	const lab::Limits both = lab::strictest(a, b);
	CHECK(!both.debug);
	CHECK(!both.card_values);
	CHECK(both.report_truth);
	CHECK(both.speed_most == 10.0);
	CHECK(both.supplies == std::vector<std::string>{ "balloon" });
	CHECK(both.course == "A"); // a name: the first's where it has one
	CHECK(lab::strictest(lab::Limits{}, b) == b);
	CHECK(lab::strictest(a, lab::Limits{}) == a);

	std::string why;
	lab::Limits refused;
	CHECK(!lab::limits_from({ { "speed_most", 0.0 } }, refused, why));
	CHECK(!lab::limits_from({ { "report_truth", "sometimes" } }, refused, why));
	CHECK(why.find("report_truth") != std::string::npos);
}

TEST_CASE("limits: a student's seed is the course's, the assignment's and the student's, the same on every machine (Stage 214)") {
	const uint64_t one = lab::student_seed("CHEM101", "hydrate", "s1");
	CHECK(one == lab::student_seed("CHEM101", "hydrate", "s1"));
	CHECK(one != lab::student_seed("CHEM101", "hydrate", "s2"));
	CHECK(one != lab::student_seed("CHEM101", "alum", "s1"));
	CHECK(one != lab::student_seed("CHEM102", "hydrate", "s1"));
	CHECK(lab::student_seed("ab", "c", "d") != lab::student_seed("a", "bc", "d")); // each name ended, so none runs into the next
	// pinned: SHA-256 is the same everywhere, so a change here is a change of every student's bench
	CHECK(one == 18083896924826256397ULL); // hashlib.sha256(b"chem-student-seed/1\0CHEM101\0hydrate\0s1\0"), its first eight bytes little-endian
}

TEST_CASE("limits: a bench's limits are the lab's: saved, loaded, written back; the screen's not digested, sensing digested (Stage 214)") {
	json bench = bench_file("hydrate");
	auto plain = opened(bench);
	CHECK(plain->view().limits.none());

	bench["limits"] = { { "debug", false }, { "card_values", false }, { "report_truth", "never" }, { "speed_most", 10.0 }, { "instruments", { { "ph", false } } } };
	auto shown = opened(bench);
	CHECK(!shown->view().limits.debug);
	CHECK(shown->view().limits.withholds("ph"));
	CHECK(shown->digest() == plain->digest()); // the screen's limits change what is shown, not the lab

	std::string why;
	auto loaded = lab::Lab::load(shown->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().limits == shown->view().limits);
	CHECK(loaded->save() == shown->save());
	const std::string back = shown->bench(why);
	REQUIRE_MESSAGE(!back.empty(), why);
	CHECK(opened(json::parse(back))->view().limits == shown->view().limits);

	bench["limits"]["sensing"] = "instruments";
	auto sensed = opened(bench);
	CHECK(sensed->view().limits.sensing);
	CHECK(sensed->digest() != plain->digest()); // what parts read is the lab's
	auto sensed_again = lab::Lab::load(sensed->save(), why);
	REQUIRE_MESSAGE(sensed_again != nullptr, why);
	CHECK(sensed_again->view().limits == sensed->view().limits);
	CHECK(sensed_again->digest() == sensed->digest());
}

TEST_CASE("limits: a file's readings by instruments, and its supplies, from the limits (Stage 214)") {
	json bench = bench_file("fizz");
	REQUIRE(!opened(bench)->view().instruments);
	REQUIRE(opened(bench)->view().supplies.size() == 1);
	bench["limits"] = { { "readings", "instruments" }, { "supplies", json::array() } };
	auto l = opened(bench);
	CHECK(l->view().instruments);
	CHECK(l->view().supplies.empty());
	bench["limits"]["supplies"] = { "balloon" };
	CHECK(opened(bench)->view().supplies.size() == 1);
}

TEST_CASE("limits: a per-student bench draws its seed from the student the screen names, and opens at its own seed with none (Stage 214)") {
	json bench = bench_file("hydrate");
	const uint64_t own = bench.at("seed").get<uint64_t>();
	bench["limits"] = { { "seed", "per_student" }, { "course", "CHEM101" }, { "assignment", "hydrate" } };
	CHECK(opened(bench)->view().seed == own);
	bench["limits"]["student"] = "s1";
	auto s1 = opened(bench);
	CHECK(s1->view().seed == lab::student_seed("CHEM101", "hydrate", "s1"));
	CHECK(opened(bench)->digest() == s1->digest()); // the same student, the same lab
	bench["limits"]["student"] = "s2";
	auto s2 = opened(bench);
	CHECK(s2->view().seed == lab::student_seed("CHEM101", "hydrate", "s2"));
	CHECK(s2->digest() != s1->digest());
	std::string why;
	auto loaded = lab::Lab::load(s1->save(), why); // the save holds the student and the seed: it needs nothing else
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().seed == s1->view().seed);
	CHECK(loaded->view().limits.student == "s1");
}

// ---- the screen (Stage 214, GAME_SPEC §13.10) ---------------------------------------------------------------------

#include "lab/notebook.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

namespace {

// a tutorial's text with limits of its own
std::string tutorial_limited(const std::string &name, const json &limits) {
	json t = json::parse(pupil::read("data/tutorials/" + name + ".json"));
	t["limits"] = limits;
	return t.dump();
}

pupil::Pupil limited(const std::string &name, const json &limits) {
	pupil::Pupil p("data/benches/" + name + ".json", "data/tutorials/" + name + ".json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->tutor(tutorial_limited(name, limits), why), why);
	return p;
}

bool located(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return ui.locate(what, x, y);
}

// D12: what a screen keeps of a limit that its open file does not declare (empty: none); `declared` the open files'
// limits (the lab's own unless a test gives others: the self-test, a screen checked against a file it is not of)
std::string kept(lab::Ui &ui, const std::optional<lab::Limits> &declared = std::nullopt) {
	const lab::Limits l = declared ? *declared : ui.lab().view().limits;
	std::string out;
	if (l.debug && !located(ui, "debug")) {
		out += "the debug button withheld; ";
	}
	if (l.speed_most > 1.0 && ui.lab().view().limits.speed_most < l.speed_most) {
		out += "the clock held to " + std::to_string(ui.lab().view().limits.speed_most) + "; ";
	}
	if (l.report_truth && !ui.lab().view().limits.report_truth) {
		out += "the report's truth kept; ";
	}
	if (l.card_values && !ui.lab().view().limits.card_values) {
		out += "the cards' values kept; ";
	}
	return out;
}

} // namespace

TEST_CASE("limits: debug false: no debug button, no panel, no export while the file is open (Stage 214)") {
	pupil::Pupil open("data/benches/dilution.json", "data/tutorials/dilution.json");
	REQUIRE(located(*open.ui, "debug"));
	open.click("debug");
	CHECK(located(*open.ui, "debug:export"));

	pupil::Pupil p = limited("dilution", { { "debug", false } });
	CHECK(!p.ui->lab().view().limits.debug);
	CHECK(!located(*p.ui, "debug"));
	CHECK(!located(*p.ui, "debug:export"));
	float x = 0.0f, y = 0.0f;
	REQUIRE(open.ui->locate("debug", x, y));
	p.ui->pointer(x, y, true); // where the button would be: nothing opens
	p.ui->pointer(x, y, false);
	p.ui->frame(1.0 / 60.0);
	CHECK(!located(*p.ui, "debug:export"));
	CHECK(kept(*p.ui).empty());
}

TEST_CASE("limits: speed_most holds the clock, the slider and the keys to the file's most (Stage 214)") {
	pupil::Pupil p = limited("dilution", { { "speed_most", 10.0 } });
	p.click("speed:600");
	CHECK(p.ui->speed() == 10.0);
	p.ui->key(lab::Ui::KeyText, ']');
	CHECK(p.ui->speed() == 10.0);
	p.ui->key(lab::Ui::KeyText, '[');
	CHECK(p.ui->speed() < 10.0);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("at most: the file's"));
}

TEST_CASE("limits: card_values false: no tutorial card shows a live value, the run as it was (Stage 214)") {
	bool any_shown = false;
	{
		pupil::Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
		std::string why;
		REQUIRE_MESSAGE(lab::follow_through(p, 21600.0, why, nullptr, [&](int, const std::string &) {
			for (const lab::TutorialCheck &c : p.tutorial().checks) {
				any_shown = any_shown || !c.now.empty();
			}
		}), why);
	}
	REQUIRE(any_shown); // (else the case holds nothing)
	pupil::Pupil p = limited("dilution", { { "card_values", false } });
	bool none_shown = true;
	std::string why;
	REQUIRE_MESSAGE(lab::follow_through(p, 21600.0, why, nullptr, [&](int, const std::string &) {
		for (const lab::TutorialCheck &c : p.tutorial().checks) {
			none_shown = none_shown && c.now.empty();
		}
	}), why);
	CHECK(none_shown);
	CHECK(!p.drawn("(now "));
}

TEST_CASE("limits: report_truth never: a checked report says right or wrong, not the truth (Stage 214)") {
	const auto checked = [](pupil::Pupil &p, double typed) {
		pupil::follow_through(p, 21600.0);
		p.click("report:0");
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed);
		p.type(number);
		p.click("report:check");
		p.ui->frame(1.0 / 60.0);
	};
	pupil::Pupil open("data/benches/beer.json", "data/tutorials/beer.json");
	checked(open, 1.0);
	CHECK(open.drawn("the truth "));

	pupil::Pupil p = limited("beer", { { "report_truth", "never" } });
	checked(p, 1.0);
	CHECK(!p.drawn("the truth "));
	CHECK(p.drawn("yours is not within its tolerance"));
	CHECK(!p.drawn("the textbook's"));
	CHECK(p.tutorial().results.size() == 2); // the results kept, and the totals' line
}

TEST_CASE("limits: an instrument withheld: no readout line of it, and no notebook entry (Stage 214)") {
	pupil::Pupil open("data/benches/dilution.json", "data/tutorials/dilution.json");
	pupil::Pupil p = limited("dilution", { { "instruments", { { "celsius", false } } } });
	bool instrument = false;
	const lab::Quantity c{ "acid", "celsius", "g" };
	CHECK(lab::reading(open.ui->lab().view(), c, instrument).has_value());
	CHECK(!lab::reading(p.ui->lab().view(), c, instrument).has_value());
	open.click("item:acid");
	p.click("item:acid");
	open.ui->frame(1.0 / 60.0);
	p.ui->frame(1.0 / 60.0);
	CHECK(open.drawn(" C"));
	CHECK(!p.drawn("20.00 C"));
}

namespace {

// a catalogue of dilution twice: as homework (a seed per student, no debug, the clock at 10x at most) and as itself
std::string homework_catalogue() {
	const json bench = json::parse(pupil::read("data/benches/dilution.json"));
	const json tutorial = json::parse(pupil::read("data/tutorials/dilution.json"));
	json hw = { { "id", "dilution_hw" }, { "title", "Dilution, as homework" }, { "bench", bench }, { "tutorial", tutorial },
		{ "limits", { { "seed", "per_student" }, { "course", "CHEM101" }, { "debug", false }, { "speed_most", 10.0 } } } };
	json plain = { { "id", "dilution" }, { "title", "Dilution" }, { "bench", bench }, { "tutorial", tutorial } };
	return json{ { "format", "chem-experiments/1" }, { "experiments", { hw, plain } } }.dump();
}

void keys(pupil::Pupil &p, const std::string &text) { // at a person's pace: a key, then frames
	for (const char c : text) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(6);
	}
}

} // namespace

TEST_CASE("limits: a per-student experiment asks the student's id once, in the list, and opens as theirs; another file's limits gone with it (Stage 214)") {
	pupil::Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(homework_catalogue(), why), why);
	const uint64_t s42 = lab::student_seed("CHEM101", "dilution_hw", "s42");

	// chosen with no student: refused, named
	CHECK(!p.ui->choose("dilution_hw", why));
	CHECK(why.find("student id") != std::string::npos);

	// through the list, at a person's pace: the row, the field asks, the id typed, Enter
	p.click("menu:experiments");
	p.frames(20);
	p.click("experiment:dilution_hw");
	p.frames(20);
	CHECK(p.drawn("your student id"));
	keys(p, "s42");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(6);
	CHECK(p.ui->experiment() == "dilution_hw");
	CHECK(p.ui->student() == "s42");
	CHECK(p.ui->lab().view().seed == s42);
	CHECK(p.ui->lab().view().limits.student == "s42");
	CHECK(p.ui->lab().view().limits.assignment == "dilution_hw"); // (the entry's id: the file names none)
	CHECK(!located(*p.ui, "debug"));
	CHECK(kept(*p.ui).empty());
	const std::string first = p.ui->lab().digest();

	// the same student again: the same lab; reset: the same student's
	p.click("reset");
	CHECK(p.ui->lab().view().seed == s42);
	CHECK(p.ui->lab().digest() == first);
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(p.ui->lab().save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().seed == s42);

	// D12: the unlimited one after it is as a screen that never saw the homework
	REQUIRE_MESSAGE(p.ui->choose("dilution", why), why);
	CHECK(p.ui->lab().view().limits.none());
	CHECK(located(*p.ui, "debug"));
	p.click("speed:600");
	CHECK(p.ui->speed() == 600.0);
	pupil::Pupil fresh("data/benches/dilution.json", "data/tutorials/dilution.json");
	REQUIRE_MESSAGE(fresh.ui->experiments(homework_catalogue(), why), why);
	REQUIRE_MESSAGE(fresh.ui->choose("dilution", why), why);
	CHECK(p.ui->lab().digest() == fresh.ui->lab().digest());
	CHECK(p.ui->lab().save() == fresh.ui->lab().save());
	CHECK(kept(*p.ui).empty());

	// chosen again, the student known: asked no more, the same lab
	REQUIRE_MESSAGE(p.ui->choose("dilution_hw", why), why);
	CHECK(p.ui->lab().digest() == first);
	CHECK(p.ui->speed() == 10.0);

	// another student: another seed
	p.ui->set_student("s43");
	REQUIRE_MESSAGE(p.ui->choose("dilution_hw", why), why);
	CHECK(p.ui->lab().view().seed == lab::student_seed("CHEM101", "dilution_hw", "s43"));
	CHECK(p.ui->lab().digest() != first);
}

TEST_CASE("limits: D12's check catches a screen that keeps a limit its file does not declare (self-test, Stage 214)") {
	// corrupted on purpose: a screen limited by one file, checked as though its open file declared none
	pupil::Pupil p = limited("dilution", { { "debug", false }, { "speed_most", 10.0 }, { "report_truth", "never" }, { "card_values", false } });
	REQUIRE(kept(*p.ui).empty()); // its own file's limits are no fault
	const std::string found = kept(*p.ui, lab::Limits{});
	CHECK(found.find("debug button withheld") != std::string::npos);
	CHECK(found.find("clock held") != std::string::npos);
	CHECK(found.find("report's truth kept") != std::string::npos);
	CHECK(found.find("cards' values kept") != std::string::npos);
}

TEST_CASE("limits: sensing by instruments: a goal reads what an instrument reads, and nothing where none does (Stage 214)") {
	const json base = json::parse(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [0, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}},
		{"id": "burner", "at": [6, 0], "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	const json warm = json::parse(R"([{"id": "warm", "name": "warm water", "slot": 1, "terms": [{"quantity": {"what": "celsius"}, "compare": "above", "value": 40}]}])");
	const json wet = json::parse(R"([{"id": "wet", "name": "water in it", "slot": 1, "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}])");
	// the cup warmed and handed in, under a goal, by instruments or not: whether the goal is met, and the lab's digest
	const auto met = [&](const json &goals, bool sensing, std::string *digest = nullptr) {
		json b = base;
		b["goals"] = goals;
		if (sensing) {
			b["limits"] = { { "sensing", "instruments" } };
		}
		auto l = opened(b);
		std::string why;
		for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "cup"})", R"({"do": "valve", "burner": "burner", "to": 1})",
					 R"({"do": "wait_until", "item": "cup", "above_c": 60, "timeout": 600})", R"({"do": "submit", "item": "cup", "slot": 1})" }) {
			REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
		}
		if (digest != nullptr) {
			*digest = l->digest();
		}
		return l->view().goals.at(0).met;
	};
	CHECK(met(warm, false));
	CHECK(met(wet, false));
	std::string truth, sensed;
	CHECK(met(warm, true)); // a thermometer reads it
	CHECK(!met(wet, true, &sensed)); // no instrument reads a mass in a cup
	met(wet, false, &truth);
	CHECK(sensed != truth);
}

TEST_CASE("limits: chem_tool verify --student plays a per-student experiment as that student's bench, the entry's limits joined (Stage 214)") {
	const auto first_digest = [](const std::string &student) {
		lab::VerifyOptions options;
		options.modes = { lab::VerifyMode::Strict };
		options.record = true;
		options.student = student;
		std::vector<lab::Verified> out;
		std::string why;
		REQUIRE_MESSAGE(lab::verify(homework_catalogue(), {}, { "dilution_hw" }, options, out, why), why);
		REQUIRE(out.size() == 1);
		REQUIRE_MESSAGE(out[0].ok, (out[0].runs.empty() ? std::string() : out[0].runs[0].why));
		REQUIRE(!out[0].runs[0].digests.empty());
		return json::parse(out[0].runs[0].digests.front()).at("digest").get<std::string>();
	};
	const std::string s42 = first_digest("s42");
	CHECK(first_digest("s42") == s42);
	CHECK(first_digest("s43") != s42);

	// the screen's own: the same student's lab after the same step
	pupil::Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(homework_catalogue(), why), why);
	p.ui->set_student("s42");
	REQUIRE_MESSAGE(p.ui->choose("dilution_hw", why), why);
	std::string at_first;
	REQUIRE_MESSAGE(lab::follow_through(p, 21600.0, why, nullptr, [&](int step, const std::string &) {
		if (step == 0) {
			at_first = p.ui->lab().digest();
		}
	}), why);
	CHECK(at_first == s42);
}
