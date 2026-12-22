// Comparisons (Stage 249, GAME_SPEC §13.16, §18 D25; docs/TDD_249_COMPARISONS.md; the roadmap's T-COM-5): two runs'
// steps aligned and where they part; each run read by playing it, its moments held to a replay from the start (D25);
// the comparison in the library, at a person's pace.
#include "lab/compare.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"
#include "fixtures.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <map>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::string game_catalogue() {
	return pupil::read("data/experiments.json");
}

const lab::ScreenReplay::Prepare with_catalogue = [](lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(game_catalogue(), why, data_file), why);
};

// the dilution played through, and the last beaker's temperature and liquid written down; `early`: the second
// beaker's temperature written down first, free of the tutorial (a step the other run does not take)
std::string play_dilution(const std::string &player, bool early) {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->set_settings(json{ { "format", "chem-settings/1" }, { "player", player } }.dump(), why), why);
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->choose("dilution", why), why);
	p.ui->record("test");
	p.frames(30);
	if (early) {
		p.click("tutorial:strict"); // (free: a step the tutorial does not ask for is taken)
		p.frames(10);
		p.click("item:tenth");
		p.frames(10);
		p.click("record:tenth:celsius");
		p.frames(30);
	}
	pupil::follow_through(p, 600.0);
	p.frames(30);
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	p.click("item:thousandth");
	p.frames(10);
	p.click("record:thousandth:celsius");
	p.frames(20);
	p.click("record:thousandth:liquid_ml");
	p.frames(30);
	p.ui->mark_journal();
	return p.ui->take_journal();
}

std::unique_ptr<lab::RunReading> read_through(const std::string &journal, int level) {
	std::string why;
	std::unique_ptr<lab::RunReading> r = lab::RunReading::open(journal, level, with_catalogue, why);
	REQUIRE_MESSAGE(r != nullptr, why);
	for (int k = 0; k < 100000 && !r->work(0.5); ++k) {
	}
	REQUIRE(r->done());
	CHECK_MESSAGE(r->failed().empty(), r->failed());
	return r;
}

} // namespace

TEST_CASE("compare: two procedures aligned, a row a step of each or of one alone; where they part is the first row not the same, and the rows not the same are the distance (Stage 249)") {
	const std::vector<std::string> a{ "take jar", "pour jar flask", "stir flask", "record flask" };
	const std::vector<std::string> b{ "take jar", "pour jar beaker", "stir flask", "heat flask", "record flask" };
	const std::vector<lab::StepRow> rows = lab::procedure_alignment(a, b);
	REQUIRE(rows.size() == 5);
	CHECK(rows[0] == lab::StepRow{ 0, 0, true });
	CHECK(rows[1] == lab::StepRow{ 1, 1, false }); // (one for another)
	CHECK(rows[2] == lab::StepRow{ 2, 2, true });
	CHECK(rows[3] == lab::StepRow{ -1, 3, false }); // (b's alone)
	CHECK(rows[4] == lab::StepRow{ 3, 4, true });
	CHECK(lab::procedure_parting(rows) == 1);
	// every step of each in order, once
	for (const bool first : { true, false }) {
		int next = 0;
		for (const lab::StepRow &r : rows) {
			const int i = first ? r.a : r.b;
			if (i >= 0) {
				CHECK(i == next++);
			}
		}
		CHECK(next == static_cast<int>((first ? a : b).size()));
	}
	const lab::ProcedureDistance d = lab::procedure_distance(a, b);
	CHECK(d.distance == 2);
	CHECK(d.missed == std::vector<std::string>{ "pour jar beaker", "heat flask" });
	CHECK(d.added == std::vector<std::string>{ "pour jar flask" });
	// the same steps: no row parts
	CHECK(lab::procedure_parting(lab::procedure_alignment(a, a)) == a.size());
	CHECK(lab::procedure_alignment({}, {}).empty());
	CHECK(lab::procedure_alignment({}, b).size() == b.size());
	// the notebook's plot as the panel pairs it: y with the x of its moment, or the last before
	std::vector<lab::NoteEntry> book;
	const auto note = [&](int64_t step, const std::string &label, double v) {
		lab::NoteEntry e;
		e.step = step;
		e.ticks = step * 60'000'000;
		e.label = label;
		e.value = v;
		book.push_back(e);
	};
	note(1, "c", 0.1);
	note(2, "a", 0.5);
	note(3, "c", 0.2);
	note(3, "a", 0.9);
	CHECK(lab::plot_pairs(book, "c", "a") == std::vector<std::pair<double, double>>{ { 0.1, 0.5 }, { 0.2, 0.9 } });
	CHECK(lab::plot_pairs(book, "", "a") == std::vector<std::pair<double, double>>{ { 2.0, 0.5 }, { 3.0, 0.9 } });
}

// ctest: fixture setup compare
TEST_CASE("compare: each run read by playing it: its steps the summary's, its notebook where it was left, its lab kept as each step begins and as its clock runs, each the lab a replay from the start plays to (Stage 249: D25)") {
	const std::string a = play_dilution("Ada", false), b = play_dilution("Bo", true);
	fixtures::fresh("compare");
	fixtures::write("compare", "a.jsonl", a);
	fixtures::write("compare", "b.jsonl", b);
	const std::unique_ptr<lab::RunReading> ra = read_through(a, 0), rb = read_through(b, 0);
	CHECK(ra->summary().player == "Ada");
	CHECK(ra->level().level.id == "dilution");
	// its steps: the level's chapters, the level begun not counted
	std::vector<std::string> chapters;
	for (size_t k = ra->level().chapters_from; k < ra->level().chapters_to; ++k) {
		if (!ra->summary().chapters[k].level) {
			chapters.push_back(ra->summary().chapters[k].words);
		}
	}
	CHECK(ra->words() == chapters);
	REQUIRE(!ra->words().empty());
	// Bo wrote the second beaker's temperature down first: the one step more, where they part
	CHECK(rb->words().size() == ra->words().size() + 1);
	CHECK(rb->words().front() == "record tenth celsius");
	const std::vector<lab::StepRow> rows = lab::procedure_alignment(ra->words(), rb->words());
	CHECK(lab::procedure_parting(rows) == 0);
	CHECK(lab::procedure_distance(ra->words(), rb->words()).distance == 1);
	// the notebooks where each was left: Ada's two readings, Bo's three; the labels of either, Ada's first
	CHECK(ra->notebook().size() == 2);
	CHECK(rb->notebook().size() == 3);
	const auto labels = lab::compared_labels(ra->notebook(), rb->notebook());
	REQUIRE(labels.size() == 3);
	CHECK(labels[0].first == ra->notebook()[0].label);
	CHECK(labels[2].first == rb->notebook()[0].label);
	fixtures::write("compare", "labels.json", json{ labels[0].first, labels[1].first, labels[2].first }.dump());
	// a moment as each step begins and where it was left; of the clock, at most the kept number, in the order played
	for (size_t k = 0; k <= ra->steps().size(); ++k) {
		REQUIRE(ra->at_step(k) != nullptr);
	}
	CHECK(ra->at_step(0)->frame == ra->steps()[0].frame);
	size_t clock = 0;
	for (size_t k = 0; k < ra->moments().size(); ++k) {
		clock += ra->moments()[k].step < 0 ? 1 : 0;
		if (k > 0) {
			CHECK(ra->moments()[k].frame >= ra->moments()[k - 1].frame);
		}
	}
	CHECK(clock > 1);
	CHECK(clock <= lab::RunReading::CLOCK_MOMENTS);
	// the clock's moment: the last kept at or before it; where it was left, the notebook's last reading of the liquid
	CHECK(ra->at_ticks(-1) == &ra->moments().front());
	CHECK(ra->at_ticks(ra->end_ticks())->ticks == ra->end_ticks());
	const int64_t half = ra->end_ticks() / 2;
	CHECK(ra->at_ticks(half)->ticks <= half);
	const lab::NoteEntry &liquid = ra->notebook().back();
	bool instrument = false;
	const std::optional<double> now = lab::reading(ra->moments().back().lab->view(), liquid.quantity, instrument);
	REQUIRE(now.has_value());
	CHECK(*now == doctest::Approx(liquid.value).epsilon(1e-3));

	// D25: each moment is the lab a replay from the start plays to
	std::string why;
	CHECK_MESSAGE(lab::moments_hold(a, *ra, ra->moments(), with_catalogue, why), why);
	CHECK_MESSAGE(lab::moments_hold(b, *rb, rb->moments(), with_catalogue, why), why);
}

// ctest: fixture compare
TEST_CASE("compare: D25's self-test: a moment whose lab, clock or frame is not its journal's is found (Stage 249)") {
	const std::string a = fixtures::read("compare", "a.jsonl");
	const std::unique_ptr<lab::RunReading> r = read_through(a, 0);
	std::string why;
	REQUIRE_MESSAGE(lab::moments_hold(a, *r, r->moments(), with_catalogue, why), why);
	REQUIRE(r->moments().size() > 2);
	// another moment's lab
	std::vector<lab::RunReading::Moment> wrong = r->moments();
	wrong[1].lab = wrong.back().lab;
	CHECK_FALSE(lab::moments_hold(a, *r, wrong, with_catalogue, why));
	CHECK_MESSAGE(why.find("its lab is not") != std::string::npos, why);
	// its clock said otherwise
	wrong = r->moments();
	wrong.back().ticks += 1;
	CHECK_FALSE(lab::moments_hold(a, *r, wrong, with_catalogue, why));
	// a step's moment at another frame than its chapter begins
	wrong = r->moments();
	for (lab::RunReading::Moment &m : wrong) {
		if (m.step == 0) {
			m.frame += 1;
			break;
		}
	}
	CHECK_FALSE(lab::moments_hold(a, *r, wrong, with_catalogue, why));
	CHECK_MESSAGE(why.find("begins at frame") != std::string::npos, why);
	// out of the order played
	wrong = r->moments();
	std::swap(wrong[1], wrong[2]);
	if (wrong[1].frame != wrong[2].frame) {
		CHECK_FALSE(lab::moments_hold(a, *r, wrong, with_catalogue, why));
	}
}

// ctest: fixture compare
TEST_CASE("compare: in the library at a person's pace: two rows chosen, read, their steps aligned with where they part, the plots overlaid, the readings at a step and on the clock, one watched from there (Stage 249)") {
	const std::map<std::string, std::string> journals{ { "2026-12-06_10-00-00.jsonl", fixtures::read("compare", "a.jsonl") }, { "/friends/bo.jsonl", fixtures::read("compare", "b.jsonl") } };
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->set_journals(R"([["2026-12-06_10-00-00.jsonl","2026-12-06 10:00:00"],["/friends/bo.jsonl","2026-12-05 09:00:00","friends"]])", why), why);
	for (const auto &[name, text] : journals) {
		REQUIRE_MESSAGE(p.ui->read_journal(name, text, why), why);
	}
	p.click("menu:experiments");
	p.frames(20);
	float x = 0, y = 0;
	if (!p.ui->locate("library:filter", x, y)) {
		p.click("menu:replays");
		p.frames(20);
	}
	// the first row chosen, then chosen again (let go), then the first and the second
	p.click("library:compare:0");
	p.frames(5);
	CHECK(p.drawn("compared: A"));
	p.click("library:compare:0");
	p.frames(5);
	CHECK_FALSE(p.drawn("compared: A"));
	p.click("library:compare:0");
	p.frames(20);
	CHECK(p.drawn("with this"));
	p.click("library:compare:1");
	p.frames(5);
	const json asked = json::parse(p.ui->take_compare_asked());
	CHECK(p.ui->take_compare_asked().empty()); // (once)
	REQUIRE(asked.size() == 2);
	CHECK(asked[0][0] == "2026-12-06_10-00-00.jsonl"); // (newest first)
	CHECK(asked[1][0] == "/friends/bo.jsonl");
	CHECK(asked[0][1] == 0);
	CHECK(p.drawn("reading the two journals"));
	CHECK_FALSE(p.ui->locate("library:filter", x, y)); // (the comparison in the library's place)

	// the host reads both; each is read a little each frame
	REQUIRE_MESSAGE(p.ui->open_comparison(journals.at(asked[0][0].get<std::string>()), asked[0][1].get<int>(), journals.at(asked[1][0].get<std::string>()), asked[1][1].get<int>(), with_catalogue, why), why);
	p.frames(2);
	CHECK(p.drawn("A: Ada - Diluting an acid"));
	CHECK(p.drawn("B: Bo - Diluting an acid"));
	for (int k = 0; k < 20000 && !p.ui->comparison_ready(); ++k) {
		p.frames(1);
	}
	REQUIRE(p.ui->comparison_ready());
	p.frames(2);
	CHECK(p.drawn("1 apart"));
	CHECK(p.drawn("parting at row 1"));
	CHECK(p.drawn("record tenth celsius"));
	// the plot: a label of the notebooks on y, the clock on x; another chosen
	CHECK(p.drawn("x: time (s)"));
	const json labels = json::parse(fixtures::read("compare", "labels.json"));
	CHECK(p.drawn("y: " + labels[0].get<std::string>()));
	p.click("compare:x");
	p.frames(3);
	CHECK_FALSE(p.drawn("x: time (s)"));
	// the readings at the end (the clock's whole): the second beaker's temperature Bo alone wrote down, both read
	CHECK(p.drawn("on the clock"));
	CHECK(p.drawn(labels[2].get<std::string>()));
	// as the second row begins: Bo has written the second beaker's down, Ada has done nothing yet
	p.click("compare:row:1");
	p.frames(3);
	CHECK(p.drawn("as row 2 begins"));
	// on the clock again, at its start
	REQUIRE(reach::locate(*p.ui, "compare:clock", x, y));
	p.ui->pointer(x - 250, y, true);
	p.frames(2);
	p.ui->pointer(x - 250, y, false);
	p.frames(2);
	CHECK(p.drawn("on the clock: A at 0:00"));
	// watched from there: Bo's replay asked, from where the level begins
	p.click("compare:watch:b");
	p.frames(2);
	CHECK(p.ui->take_replay_asked() == "/friends/bo.jsonl");
	// back: the library again
	p.click("menu:experiments");
	p.frames(20);
	if (!p.ui->locate("compare:back", x, y)) {
		p.click("menu:replays");
		p.frames(20);
	}
	p.click("compare:back");
	p.frames(5);
	CHECK(reach::locate(*p.ui, "library:filter", x, y));
}
