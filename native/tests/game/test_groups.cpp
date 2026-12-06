// Groups (Stage 229, GAME_SPEC §13.10, §13 the notebook, §13.7; §18 D17; docs/TDD_229_GROUPS.md; the roadmap's
// T-TEACH-7): a group's seed, one bench for every member; a member's notebook merged in; each experiment's time.
#include "lab/analytics.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "../support/pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using pupil::Pupil;
using pupil::read;

lab::Limits parsed(const json &j) {
	lab::Limits l;
	std::string why;
	REQUIRE_MESSAGE(lab::limits_from(j, l, why), why);
	return l;
}

std::unique_ptr<lab::Lab> opened(const json &bench) {
	std::string why;
	auto made = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

// dilution as a group's homework, and as itself
std::string group_catalogue() {
	const json bench = json::parse(read("data/benches/dilution.json"));
	const json tutorial = json::parse(read("data/tutorials/dilution.json"));
	json hw = { { "id", "dilution_group" }, { "title", "Dilution, in groups" }, { "bench", bench }, { "tutorial", tutorial },
		{ "limits", { { "seed", "per_group" }, { "course", "CHEM101" } } } };
	json plain = { { "id", "dilution" }, { "title", "Dilution" }, { "bench", bench }, { "tutorial", tutorial } };
	return json{ { "format", "chem-experiments/1" }, { "experiments", { hw, plain } } }.dump();
}

void keys(Pupil &p, const std::string &text) { // at a person's pace: a key, then frames
	for (const char c : text) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(6);
	}
}

} // namespace

TEST_CASE("groups: a group's seed is the course's, the assignment's and the group's, not a student's of the same name (Stage 229)") {
	const uint64_t g1 = lab::group_seed("CHEM101", "hydrate", "g1");
	CHECK(g1 == lab::group_seed("CHEM101", "hydrate", "g1"));
	CHECK(g1 != lab::group_seed("CHEM101", "hydrate", "g2"));
	CHECK(g1 != lab::group_seed("CHEM101", "alum", "g1"));
	CHECK(g1 != lab::student_seed("CHEM101", "hydrate", "g1")); // (its own tag: a group never draws a student's bench)
	CHECK(lab::group_seed("ab", "c", "d") != lab::group_seed("a", "bc", "d"));
	// pinned: hashlib.sha256(b"chem-group-seed/1\0CHEM101\0hydrate\0g1\0"), its first eight bytes little-endian
	CHECK(g1 == 10006751513264780428ULL);

	// the limits: per_group read and written back; a student's own seed the stricter; a word not a seed's refused
	const lab::Limits l = parsed({ { "seed", "per_group" }, { "group", "g1" }, { "student", "s1" } });
	CHECK(l.per_group);
	CHECK(!l.per_student);
	CHECK(l.group == "g1");
	CHECK(lab::limits_json(l) == json{ { "seed", "per_group" }, { "group", "g1" }, { "student", "s1" } });
	CHECK(parsed(lab::limits_json(l)) == l);
	const lab::Limits both = lab::strictest(l, parsed({ { "seed", "per_student" } }));
	CHECK(both.per_student);
	CHECK(!both.per_group);
	CHECK(lab::strictest(l, parsed({ { "seed", "shared" } })).per_group);
	lab::Limits no;
	std::string why;
	CHECK(!lab::limits_from({ { "seed", "per_class" } }, no, why));
	CHECK(why.find("per_group") != std::string::npos);
	CHECK(lab::asks_group(parsed({ { "seed", "per_group" } })));
	CHECK(lab::asks_student(parsed({ { "seed", "per_group" }, { "group", "g1" } })));
	CHECK(!lab::asks_group(parsed({ { "seed", "per_student" } })));
}

TEST_CASE("groups: D17, every member of a group opens the same bench whoever they are, two groups two benches; its self-test (Stage 229)") {
	json bench = json::parse(read("data/benches/hydrate.json"));
	const uint64_t own = bench.at("seed").get<uint64_t>();
	bench["limits"] = { { "seed", "per_group" }, { "course", "CHEM101" }, { "assignment", "hydrate" } };
	CHECK(opened(bench)->view().seed == own); // (no group named: its own seed)
	const auto member = [&](const std::string &group, const std::string &student) {
		return lab::bench_as(bench.dump(), student, group);
	};
	const auto a = opened(json::parse(member("g1", "s1"))), b = opened(json::parse(member("g1", "s2"))), c = opened(json::parse(member("g2", "s1")));
	CHECK(a->view().seed == lab::group_seed("CHEM101", "hydrate", "g1"));
	CHECK(a->view().limits.group == "g1");
	CHECK(a->view().limits.student == "s1");
	CHECK(b->view().limits.student == "s2");
	// D17: the members' benches the same at turn 0 (the digest reads no file's names: Stage 214)
	CHECK(a->digest() == b->digest());
	CHECK(a->digest() != c->digest());
	CHECK(a->view().seed != c->view().seed);
	// its self-test: a member's id fed into the seed (as a per-student bench does) gives the members two benches
	json per_student = bench;
	per_student["limits"]["seed"] = "per_student";
	const auto s1 = opened(json::parse(lab::bench_as(per_student.dump(), "s1", "g1"))), s2 = opened(json::parse(lab::bench_as(per_student.dump(), "s2", "g1")));
	CHECK(s1->view().seed != s2->view().seed);
	// a save holds the group, the student and the seed: it needs nothing else
	std::string why;
	auto loaded = lab::Lab::load(a->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->view().seed == a->view().seed);
	CHECK(loaded->view().limits.group == "g1");
}

TEST_CASE("groups: a per-group experiment asks the group's id, then the student's, in the list at a person's pace, and opens as the group's (Stage 229)") {
	Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(group_catalogue(), why), why);
	CHECK(!p.ui->choose("dilution_group", why));
	CHECK(why.find("group's id") != std::string::npos);

	p.click("menu:experiments");
	p.frames(20);
	p.click("experiment:dilution_group");
	p.frames(20);
	CHECK(p.drawn("your group's id"));
	keys(p, "g7");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(6);
	CHECK(p.ui->group() == "g7");
	CHECK(p.drawn("your student id"));
	CHECK(p.drawn("your group's"));
	keys(p, "s42");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(6);
	CHECK(p.ui->experiment() == "dilution_group");
	CHECK(p.ui->student() == "s42");
	const uint64_t g7 = lab::group_seed("CHEM101", "dilution_group", "g7");
	CHECK(p.ui->lab().view().seed == g7);
	CHECK(p.ui->lab().view().limits.group == "g7");
	CHECK(p.ui->lab().view().limits.student == "s42");

	// another member of the group, on another machine: the same seed
	Pupil other("data/benches/dilution.json", "data/tutorials/dilution.json");
	REQUIRE_MESSAGE(other.ui->experiments(group_catalogue(), why), why);
	other.ui->set_group("g7");
	other.ui->set_student("s43");
	REQUIRE_MESSAGE(other.ui->choose("dilution_group", why), why);
	CHECK(other.ui->lab().view().seed == g7);
	// the unlimited one after it: no group in it
	REQUIRE_MESSAGE(p.ui->choose("dilution", why), why);
	CHECK(p.ui->lab().view().limits.none());

	// chem_tool verify --group: the group's bench, whoever plays it
	const auto first_digest = [](const std::string &group, const std::string &student) {
		lab::VerifyOptions options;
		options.modes = { lab::VerifyMode::Strict };
		options.record = true;
		options.group = group;
		options.student = student;
		std::vector<lab::Verified> out;
		std::string no;
		REQUIRE_MESSAGE(lab::verify(group_catalogue(), {}, { "dilution_group" }, options, out, no), no);
		REQUIRE(out.size() == 1);
		REQUIRE_MESSAGE(out[0].ok, (out[0].runs.empty() ? std::string() : out[0].runs[0].why));
		return json::parse(out[0].runs[0].digests.front()).at("digest").get<std::string>();
	};
	CHECK(first_digest("g7", "") == first_digest("g7", ""));
	CHECK(first_digest("g7", "") != first_digest("g8", ""));
}

TEST_CASE("groups: a submission names its group and its student; the class's page and tables gather a group (Stage 229)") {
	// a member's work as a person does it: the list's row, the group's id and their own typed (the journal keeps the
	// keys, so its replay opens the group's bench as they did), the tutorial followed, the notebook's "submit"
	const auto submitted = [](const std::string &group, const std::string &student) {
		Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
		std::string why;
		REQUIRE_MESSAGE(p.ui->experiments(group_catalogue(), why), why);
		p.ui->record("test");
		p.click("menu:experiments");
		p.frames(20);
		p.click("experiment:dilution_group");
		p.frames(20);
		keys(p, group);
		p.ui->key(lab::Ui::KeyEnter);
		p.frames(6);
		keys(p, student);
		p.ui->key(lab::Ui::KeyEnter);
		p.frames(6);
		REQUIRE(p.ui->experiment() == "dilution_group");
		pupil::follow_through(p, 600);
		std::string missed;
		REQUIRE_MESSAGE(lab::tap(*p.ui, "notebook", missed), missed);
		p.ui->frame(1.0 / 60.0);
		REQUIRE_MESSAGE(lab::tap(*p.ui, "notebook:submit", missed), missed);
		p.ui->frame(1.0 / 60.0);
		const std::string bundle = p.ui->submission(p.ui->take_journal(), why);
		REQUIRE_MESSAGE(!bundle.empty(), why);
		return bundle;
	};
	const lab::ScreenReplay::Prepare prepare = [](lab::Ui &ui) {
		std::string why;
		REQUIRE_MESSAGE(ui.experiments(group_catalogue(), why), why);
	};
	const lab::analytics::Student a = lab::analytics::analyse(submitted("g1", "s1"), "a.zip", prepare);
	const lab::analytics::Student b = lab::analytics::analyse(submitted("g2", "s3"), "b.zip", prepare);
	const lab::analytics::Student c = lab::analytics::analyse(submitted("g1", "s2"), "c.zip", prepare);
	for (const lab::analytics::Student *s : { &a, &b, &c }) {
		REQUIRE_MESSAGE(s->verified, s->why);
	}
	CHECK(a.group == "g1");
	CHECK(a.student == "s1");
	CHECK(c.student == "s2");
	const std::string csv = lab::analytics::class_csv({ a, b, c });
	CHECK(csv.find("file,group,student,experiment") != std::string::npos);
	CHECK(csv.find("a.zip,g1,s1,dilution_group") != std::string::npos);
	const std::string html = lab::analytics::class_html({ a, b, c }, "CHEM101");
	CHECK(html.find("<h2>Groups</h2>") != std::string::npos);
	CHECK(html.find("<td>g1</td><td>s1, s2</td>") != std::string::npos);

	// the panel: the students of a group together, named by group and student; a row chosen is that student
	Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(group_catalogue(), why), why);
	p.ui->class_open("CHEM101", prepare);
	p.ui->class_add("a.zip", submitted("g1", "s1"));
	p.ui->class_add("b.zip", submitted("g2", "s3"));
	p.ui->class_add("c.zip", submitted("g1", "s2"));
	for (int i = 0; i < 20000 && p.ui->class_read() < 3; ++i) {
		p.ui->frame(1.0 / 60.0);
	}
	REQUIRE(p.ui->class_read() == 3);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("g1: s1"));
	CHECK(p.drawn("g1: s2"));
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0;
	REQUIRE(p.ui->locate("class:row:0", x0, y0));
	REQUIRE(p.ui->locate("class:row:1", x1, y1));
	REQUIRE(p.ui->locate("class:row:2", x2, y2));
	CHECK(y0 < y2); // g1's two first, then g2's
	CHECK(y2 < y1);
	p.click("class:row:2");
	p.frames(2);
	CHECK(p.drawn("g1: s2"));
}

// ---- a member's notebook merged (Stage 229, GAME_SPEC §13, the notebook) ------------------------------------------

#include "lab/export.hpp"

namespace {

// Beer and Lambert's line as a group's homework
std::string beer_group_catalogue() {
	const json bench = json::parse(read("data/benches/beer.json"));
	const json tutorial = json::parse(read("data/tutorials/beer.json"));
	json hw = { { "id", "beer_group" }, { "title", "Beer's line, in groups" }, { "bench", bench }, { "tutorial", tutorial },
		{ "limits", { { "seed", "per_group" }, { "course", "CHEM101" } } } };
	return json{ { "format", "chem-experiments/1" }, { "experiments", { hw } } }.dump();
}

// a member of group g1 who followed Beer's tutorial through, recording (the journal) from the start
std::unique_ptr<Pupil> beer_member(const std::string &student) {
	auto p = std::make_unique<Pupil>("data/benches/beer.json", "data/tutorials/beer.json");
	std::string why;
	REQUIRE_MESSAGE(p->ui->experiments(beer_group_catalogue(), why), why);
	p->ui->record("test");
	p->click("menu:experiments");
	p->frames(20);
	p->click("experiment:beer_group");
	p->frames(20);
	keys(*p, "g1");
	p->ui->key(lab::Ui::KeyEnter);
	p->frames(6);
	keys(*p, student);
	p->ui->key(lab::Ui::KeyEnter);
	p->frames(6);
	REQUIRE(p->ui->experiment() == "beer_group");
	pupil::follow_through(*p, 600);
	return p;
}

std::string exported(lab::Ui &ui, const std::string &name) {
	for (const lab::exports::File &f : ui.exports()) {
		if (f.name == name) {
			return f.text;
		}
	}
	FAIL("no " << name);
	return {};
}

// D17's second half: what a merge left of the merging lab: "" where its own entries and everything but the notebook are
// as they were, else what moved
std::string untouched(const std::string &before_save, const std::string &after_save) {
	json before = json::parse(before_save), after = json::parse(after_save);
	json &lab_before = before.at("bench"), &lab_after = after.at("bench"); // (a save's lab: its bench as it stands)
	const auto own = [](const json &lab) {
		json out = json::array();
		if (lab.contains("notebook")) {
			for (const json &e : lab.at("notebook").at("pages")) {
				if (!e.contains("member")) {
					out.push_back(e);
				}
			}
		}
		return out;
	};
	std::string moved;
	if (own(lab_before) != own(lab_after)) {
		moved += "an own entry; ";
	}
	lab_before.erase("notebook");
	lab_after.erase("notebook");
	if (before != after) {
		moved += "the lab beside its notebook; ";
	}
	return moved;
}

} // namespace

TEST_CASE("groups: a member's notebook merged through the notebook's \"merge\": its entries marked with them, the plot every member's, the lab's own untouched (D17), a replay merging it again (Stage 229)") {
	const std::unique_ptr<Pupil> a = beer_member("s1");
	const std::string a_notebook = exported(*a->ui, "notebook.json");
	const json a_file = json::parse(a_notebook);
	CHECK(a_file.at("student") == "s1");
	CHECK(a_file.at("group") == "g1");
	const size_t a_entries = a_file.at("entries").size();
	REQUIRE(a_entries > 4);

	const std::unique_ptr<Pupil> b = beer_member("s2");
	const size_t own = b->ui->lab().view().notebook.size();
	std::string missed;
	float nx = 0, ny = 0;
	if (!b->ui->locate("notebook:erase", nx, ny)) { // (open it, where the tutorial left it closed)
		REQUIRE_MESSAGE(lab::tap(*b->ui, "notebook", missed), missed);
	}
	b->frames(2);
	// the plot's axes chosen as a student does: x the concentration written ("c"), y the absorbance recorded
	for (int i = 0; i < 12 && !b->drawn("x: c"); ++i) {
		REQUIRE_MESSAGE(lab::tap(*b->ui, "notebook:x", missed), missed);
		b->frames(2);
	}
	for (int i = 0; i < 12 && (b->drawn("y: (choose y)") || b->drawn("y: c")); ++i) {
		REQUIRE_MESSAGE(lab::tap(*b->ui, "notebook:y", missed), missed);
		b->frames(2);
	}
	REQUIRE(b->drawn("x: c"));
	const std::string plot_before = exported(*b->ui, "plot.svg");
	REQUIRE_MESSAGE(lab::tap(*b->ui, "notebook:merge", missed), missed);
	CHECK(b->ui->take_merge_asked());
	CHECK(!b->ui->take_merge_asked()); // (once)
	std::string why;
	const std::string before = b->ui->lab().save(), digest_before = b->ui->lab().digest(); // (no frame between: the clock runs)
	REQUIRE_MESSAGE(b->ui->merge_notebook(a_notebook, why), why);
	CHECK(untouched(before, b->ui->lab().save()).empty());
	CHECK(b->ui->lab().digest() == digest_before); // (the notebook is not digested: Stage 181)
	b->frames(2);
	const std::vector<lab::NoteEntry> &notes = b->ui->lab().view().notebook;
	REQUIRE(notes.size() == own + a_entries);
	for (size_t i = 0; i < notes.size(); ++i) {
		CHECK(notes[i].member == (i < own ? "" : "s1"));
	}
	CHECK(b->drawn("(s1)")); // (a merged row on the page, whose)
	// the plot: every member's points, each pairing with their own x
	const auto points = [](const std::string &svg) {
		size_t n = 0;
		for (size_t at = svg.find("<circle"); at != std::string::npos; at = svg.find("<circle", at + 1)) {
			++n;
		}
		return n;
	};
	CHECK(points(plot_before) > 0);
	CHECK(points(exported(*b->ui, "plot.svg")) == 2 * points(plot_before));
	// the exports say whose
	CHECK(exported(*b->ui, "notebook.csv").find(",u,member\r\n") != std::string::npos);
	CHECK(exported(*b->ui, "notebook-wide.csv").find("step,seconds,member,") != std::string::npos);
	// merged again: nothing added twice
	const size_t merged_once = b->ui->lab().view().notebook.size();
	REQUIRE_MESSAGE(b->ui->merge_notebook(a_notebook, why), why);
	CHECK(b->ui->lab().view().notebook.size() == merged_once);
	// refused: a file not a notebook; a merge naming no member
	CHECK(!b->ui->merge_notebook("{\"format\": \"chem-session/1\"}", why));
	CHECK(why.find("not a notebook") != std::string::npos);
	{ // (a lab's own refusal: a merge naming no member; a lab apart, as no screen sends it)
		const std::unique_ptr<lab::Lab> apart = lab::Lab::open(read("data/benches/beer.json"), why);
		REQUIRE(apart != nullptr);
		CHECK(!apart->command(R"({"do": "merge", "member": "", "entries": []})", why));
		CHECK(!apart->command(R"({"do": "merge", "member": "s9", "entries": [{"label": "c"}]})", why));
	}

	// D17's self-test: an own entry rewritten, or the lab moved, is seen
	json corrupt = json::parse(b->ui->lab().save());
	corrupt["bench"]["notebook"]["pages"][0]["value"] = 12345.0;
	CHECK(untouched(before, corrupt.dump()).find("an own entry") != std::string::npos);
	corrupt = json::parse(b->ui->lab().save());
	corrupt["bench"]["seed"] = 1;
	CHECK(untouched(before, corrupt.dump()).find("beside its notebook") != std::string::npos);

	// the submission: its replay merges what was merged (the journal holds the file's text), and the instructor sees
	// the student's own entries apart from those merged
	REQUIRE_MESSAGE(lab::tap(*b->ui, "notebook:submit", missed), missed);
	b->ui->frame(1.0 / 60.0);
	const std::string bundle = b->ui->submission(b->ui->take_journal(), why);
	REQUIRE_MESSAGE(!bundle.empty(), why);
	const lab::analytics::Student s = lab::analytics::analyse(bundle, "b.zip", [](lab::Ui &ui) {
		std::string no;
		REQUIRE_MESSAGE(ui.experiments(beer_group_catalogue(), no), no);
	});
	REQUIRE_MESSAGE(s.verified, s.why);
	CHECK(s.merged == static_cast<int>(a_entries));
	CHECK(s.notebook == static_cast<int>(own));
	CHECK(lab::analytics::class_csv({ s }).find(",merged,") != std::string::npos);
}
