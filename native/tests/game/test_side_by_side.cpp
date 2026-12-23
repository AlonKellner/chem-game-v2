// Side-by-side replays (Stage 250, GAME_SPEC §13.17, §18 D26; docs/TDD_250_SIDE_BY_SIDE.md; the roadmap's T-COM-4): two
// runs on one transport, in step by their steps or by their labs' clocks, each where the transport says (D26); the
// screen around them at a person's pace.
#include "lab/optics_scene.hpp"
#include "lab/side_by_side.hpp"
#include "lab/ui.hpp"
#include "fixtures.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <chem/world.hpp>

#include <set>
#include <sstream>
#include <string>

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

std::unique_ptr<lab::RunReading> read_through(const std::string &journal) {
	std::string why;
	std::unique_ptr<lab::RunReading> r = lab::RunReading::open(journal, 0, with_catalogue, why);
	REQUIRE_MESSAGE(r != nullptr, why);
	for (int k = 0; k < 100000 && !r->work(0.5); ++k) {
	}
	REQUIRE(r->done());
	return r;
}

struct Two {
	std::string a = fixtures::read("compare", "a.jsonl"), b = fixtures::read("compare", "b.jsonl");
	std::unique_ptr<lab::RunReading> ra = read_through(a), rb = read_through(b);
	std::unique_ptr<lab::SideBySide> side;
	Two() {
		std::string why;
		side = lab::SideBySide::open(a, *ra, b, *rb, with_catalogue, why);
		REQUIRE_MESSAGE(side != nullptr, why);
	}
	bool holds() {
		std::string why;
		const bool ok = lab::side_holds(a, b, *side, with_catalogue, why);
		INFO(why);
		return ok;
	}
};

size_t inputs_in(const std::string &journal) {
	size_t n = 0;
	std::istringstream in(journal);
	for (std::string line; std::getline(in, line);) {
		n += line.find("\"r\":\"in\"") != std::string::npos ? 1 : 0;
	}
	return n;
}

} // namespace

// ctest: fixture compare
TEST_CASE("side by side: two runs in step by their steps: the same step of each begun together, each stretch the longer's, each where the transport says however it got there (Stage 250: D26)") {
	Two t;
	lab::SideBySide &s = *t.side;
	CHECK(s.sync() == lab::SideBySide::Sync::Step);
	// where they begin a step together: each the same step, at its frame (Bo's extra step is not one)
	const std::vector<double> together = s.together();
	CHECK(together.size() + 1 == t.rb->steps().size());
	for (const double at : together) {
		CHECK(at > 0.0);
		CHECK(at < s.length());
	}
	CHECK(s.frame_at(0, together.front()) == t.ra->steps()[0].frame);
	CHECK(s.frame_at(1, together.front()) == t.rb->steps()[1].frame);
	// each stretch the longer's: as long as the longer run, at least
	for (int k = 0; k < 2; ++k) {
		const lab::ReplayLevel &l = s.reading(k).level();
		CHECK(s.length() >= l.end_seconds - l.seconds - 1e-9);
	}
	// at its start, both where their level begins; sought to each step begun together, then back; D26 each time
	CHECK(s.replay(0).frame() == t.ra->level().frame);
	CHECK(t.holds());
	for (const double at : { together.front(), together.back(), s.length(), together.front() / 2.0, 0.0 }) {
		REQUIRE(s.seek(at));
		CHECK(t.holds());
	}
	REQUIRE(s.seek(together.back()));
	CHECK(s.replay(0).frame() == s.frame_at(0, together.back()));
	CHECK(s.step_words(0) == s.step_words(1)); // (the same step just done by each)
	// played, a frame at a time: where the transport says; to the end, where it stops
	REQUIRE(s.seek(0.0));
	REQUIRE(s.length() > 1.0);
	s.set_playing(true);
	for (int n = 0; n < 40; ++n) {
		s.watch(1.0 / 60.0);
	}
	CHECK(s.at() == doctest::Approx(40.0 / 60.0));
	CHECK(t.holds());
	for (int n = 0; n < 100000 && s.playing(); ++n) {
		s.watch(0.5);
	}
	CHECK(s.at() == doctest::Approx(s.length()));
	CHECK(s.replay(0).frame() == t.ra->level().end_frame);
	CHECK(s.replay(1).frame() == t.rb->level().end_frame);
	CHECK(s.difference().empty());
	CHECK(t.holds());
}

// ctest: fixture compare
TEST_CASE("side by side: by their labs' clocks: each where its clock reaches the transport's, or where its level was left; the other way kept where the first run stands (Stage 250: D26)") {
	Two t;
	lab::SideBySide &s = *t.side;
	REQUIRE(s.seek(s.together().back()));
	const int64_t first_ticks = s.replay(0).ui().lab().ticks();
	s.set_sync(lab::SideBySide::Sync::Clock);
	CHECK(s.sync() == lab::SideBySide::Sync::Clock);
	// the first run where it stood (its clock read again as the transport's)
	CHECK(s.replay(0).ui().lab().ticks() == first_ticks);
	CHECK(t.holds());
	double longest = 0.0;
	for (int k = 0; k < 2; ++k) {
		longest = std::max(longest, static_cast<double>(s.reading(k).end_ticks() - s.reading(k).moments().front().ticks) / chem::TICKS_PER_SECOND);
	}
	CHECK(s.length() == doctest::Approx(longest));
	for (const double at : { s.length() / 3.0, s.length() * 0.9, 0.0, s.length() }) {
		REQUIRE(s.seek(at));
		CHECK(t.holds());
		for (int k = 0; k < 2; ++k) {
			const bool ended = s.replay(k).frame() >= s.reading(k).level().end_frame;
			CHECK((ended || s.replay(k).ui().lab().ticks() >= s.ticks_at(k, at)));
		}
	}
	// back in step by steps
	s.set_sync(lab::SideBySide::Sync::Step);
	CHECK(t.holds());
}

// ctest: fixture compare
TEST_CASE("side by side: D26's self-test: a run a frame off where the transport says, by step or by clock, is found (Stage 250)") {
	Two t;
	lab::SideBySide &s = *t.side;
	REQUIRE(s.seek(s.together().front()));
	REQUIRE(t.holds());
	s.replay(1).to_frame(s.replay(1).frame() + 1);
	std::string why;
	CHECK_FALSE(lab::side_holds(t.a, t.b, s, with_catalogue, why));
	CHECK_MESSAGE(why.find("B stands at frame") != std::string::npos, why);
	s.set_sync(lab::SideBySide::Sync::Clock);
	REQUIRE(s.seek(s.length() / 2.0));
	REQUIRE(t.holds());
	s.replay(0).to_frame(s.replay(0).frame() + 3);
	CHECK_FALSE(lab::side_holds(t.a, t.b, s, with_catalogue, why));
	CHECK_MESSAGE(why.find("A stands at frame") != std::string::npos, why);
}

// ctest: fixture compare
TEST_CASE("side by side: each screen's scene is made at its pass's half the pixels each way, a seek's new screen too; the digest the screen's own (Stage 255)") {
	Two t;
	lab::SideBySide &s = *t.side;
	REQUIRE(s.seek(s.length() / 2.0));
	for (int k = 0; k < 2; ++k) {
		lab::Ui &ui = s.replay(k).ui();
		CHECK(ui.pass_scale() == lab::SIDE_PASS_SCALE);
		CHECK(lab::check_O1(ui.optics()) == "");
	}
	REQUIRE(s.seek(0.0)); // (back: each replay's screen made again from a save)
	for (int k = 0; k < 2; ++k) {
		CHECK(s.replay(k).ui().pass_scale() == lab::SIDE_PASS_SCALE);
	}
	REQUIRE(t.holds()); // (D26: a fresh replay at the screen's own pixels stands where each does, digest for digest)
}

// ctest: fixture compare
TEST_CASE("side by side at a person's pace: from the comparison, the two screens and their transport; played, the other way, the track dragged, back to the comparison; none of it recorded (Stage 250)") {
	const std::string a = fixtures::read("compare", "a.jsonl"), b = fixtures::read("compare", "b.jsonl");
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	p.ui->record("test");
	REQUIRE_MESSAGE(p.ui->set_journals(R"([["a.jsonl","2026-12-06 10:00:00"],["/friends/b.jsonl","2026-12-05 09:00:00","friends"]])", why), why);
	REQUIRE(p.ui->read_journal("a.jsonl", a, why));
	REQUIRE(p.ui->read_journal("/friends/b.jsonl", b, why));
	p.click("menu:experiments");
	p.frames(20);
	float x = 0, y = 0;
	if (!p.ui->locate("library:filter", x, y)) {
		p.click("menu:replays");
		p.frames(20);
	}
	p.click("library:compare:0");
	p.frames(5);
	p.click("library:compare:1");
	p.frames(5);
	CHECK(!p.ui->take_compare_asked().empty());
	REQUIRE_MESSAGE(p.ui->open_comparison(a, 0, b, 0, with_catalogue, why), why);
	CHECK_FALSE(p.ui->locate("compare:side", x, y)); // (not until both are read)
	for (int k = 0; k < 20000 && !p.ui->comparison_ready(); ++k) {
		p.frames(1);
	}
	REQUIRE(p.ui->comparison_ready());
	p.frames(2);
	p.ui->take_journal(); // (what was before)
	p.click("compare:side");
	p.ui->take_journal(); // (the press that opened it)
	p.frames(2);
	// the two screens, each in its place at half its size, playing; this screen the frame around them
	REQUIRE(p.ui->side_by_side() != nullptr);
	REQUIRE(p.ui->side_screen(0) != nullptr);
	REQUIRE(p.ui->side_screen(1) != nullptr);
	CHECK(p.ui->side_screen(2) == nullptr);
	float sx = 0, sy = 0, scale = 0;
	lab::Ui::side_place(1, sx, sy, scale);
	CHECK(sx == 960.0f);
	CHECK(scale == 0.5f);
	CHECK(p.ui->optics().body_slot.empty());
	CHECK(p.drawn("Side by side"));
	CHECK(p.drawn("A: Ada - Diluting an acid"));
	CHECK(p.drawn("in step: steps"));
	CHECK(p.ui->side_by_side()->playing());
	{
		// (Stage 262, D28) the tree while it is open: its transport's alone, each where the screen finds it
		std::set<std::string> listed;
		for (const lab::a11y::Element &e : p.ui->elements()) {
			listed.insert(e.name);
			float ex = 0, ey = 0;
			CHECK((p.ui->locate(e.name, ex, ey) && ex >= e.x && ex <= e.x + e.w && ey >= e.y && ey <= e.y + e.h));
			CHECK(e.group == "side by side");
		}
		CHECK(listed == std::set<std::string>{ "side:back", "side:play", "side:speed", "side:sync", "side:track" });
	}
	p.frames(30);
	CHECK(p.ui->side_by_side()->at() > 0.0);
	// paused; the other way; the track dragged to its middle
	p.click("side:play");
	p.frames(2);
	CHECK_FALSE(p.ui->side_by_side()->playing());
	p.click("side:sync");
	p.frames(2);
	CHECK(p.ui->side_by_side()->sync() == lab::SideBySide::Sync::Clock);
	CHECK(p.drawn("by the labs' clocks"));
	REQUIRE(reach::locate(*p.ui, "side:track", x, y));
	p.ui->pointer(x - 300, y, true);
	p.frames(3);
	p.ui->pointer(x, y, true);
	p.frames(3);
	p.ui->pointer(x, y, false);
	p.frames(2);
	CHECK(p.ui->side_by_side()->at() == doctest::Approx(p.ui->side_by_side()->length() / 2.0).epsilon(0.02));
	CHECK_MESSAGE(lab::side_holds(a, b, *p.ui->side_by_side(), with_catalogue, why), why);
	// Escape: back to the comparison, as it was
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	CHECK(p.ui->side_by_side() == nullptr);
	CHECK(reach::locate(*p.ui, "compare:side", x, y));
	// none of it in the journal: what this screen's replay would press is the comparison's alone
	CHECK(inputs_in(p.ui->take_journal()) == 0);
}
