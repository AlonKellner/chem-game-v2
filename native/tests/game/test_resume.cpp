// The screen's work kept (chem-screen/1) and the game resumed (chem-resume/1) (Stage 196, GAME_SPEC §13.9, §18: D7;
// docs/TDD_196_SCREEN_WORK.md): a screen opened from another's resume point continues as that one does.
#include "lab/journal.hpp"
#include "lab/schema.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <string>

namespace {

using json = nlohmann::json;
using namespace pupil;

// the demo's tutorial played through its first `steps` steps, as follow_through plays them
void play_steps(Pupil &p, int steps) {
	while (p.tutorial().state == lab::TutorialView::Running && p.tutorial().step < steps) {
		const int step = p.tutorial().step;
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			CHECK_MESSAGE(p.ui->message().empty(), "step " << step + 1 << ": " << p.ui->message());
		}
		p.watch([&] { return p.tutorial().step != step || p.tutorial().state != lab::TutorialView::Running; }, 900.0, 1.0 / 3.0);
		REQUIRE_MESSAGE(p.tutorial().state != lab::TutorialView::Failed, p.tutorial().failure);
	}
}

// a screen's work beyond the tutorial's: the notebook open on its calculator, the room zoomed, the clock at 10x
void some_work(lab::Ui &ui) {
	ui.zoom(900.0f, 500.0f, 2.0f); // (before the notebook covers that part of the room)
	float x = 0, y = 0;
	REQUIRE(reach::locate(ui, "notebook", x, y));
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
	REQUIRE(reach::locate(ui, "notebook:tab:calculator", x, y));
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the two screens alike: the lab, the tutorial's card, the screen's work
void alike(lab::Ui &a, lab::Ui &b) {
	CHECK(a.lab().digest() == b.lab().digest());
	CHECK(a.lab().save() == b.lab().save());
	REQUIRE(a.tutorial() != nullptr);
	REQUIRE(b.tutorial() != nullptr);
	CHECK(a.tutorial()->view().step == b.tutorial()->view().step);
	CHECK(a.tutorial()->view().state == b.tutorial()->view().state);
	CHECK(a.tutorial()->view().title == b.tutorial()->view().title);
	CHECK(a.screen_work() == b.screen_work());
}

} // namespace

TEST_CASE("resume: a screen opened from another's resume point (the demo's tutorial two steps in, the notebook on its calculator, the room zoomed) is that screen, and goes on as it does (Stage 196: D7)") {
	Pupil p;
	play_steps(p, 2);
	some_work(*p.ui);
	p.frames(10);
	const std::string point = p.ui->resume_point();
	// of its formats (GAME_SPEC §13.8)
	std::string why;
	const json r = json::parse(point);
	CHECK_MESSAGE(lab::schema::check(point, "chem-resume/1", why), why);
	CHECK(r.at("screen").at("tutorial_state").at("step") == 2);
	CHECK(r.at("screen").at("panels").at("notebook") == true);
	CHECK(r.at("screen").at("view").at("scale").get<double>() > 1.0);

	Pupil q;
	q.ui = lab::Ui::open(point, why);
	REQUIRE_MESSAGE(q.ui != nullptr, why);
	alike(*p.ui, *q.ui);
	// on, the same gestures on both (the notebook closed and the room zoomed out first, where the tutorial's gestures
	// fall): the next steps alike, frame for frame
	for (Pupil *s : { &p, &q }) {
		s->click("notebook");
		s->ui->zoom(900.0f, 500.0f, 0.5f);
	}
	alike(*p.ui, *q.ui);
	for (int step = 2; step < 4 && p.tutorial().state == lab::TutorialView::Running; ++step) {
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			q.play(g);
		}
		for (int i = 0; i < 2700 && p.tutorial().step == step; ++i) {
			p.ui->frame(1.0 / 3.0);
			q.ui->frame(1.0 / 3.0);
		}
		alike(*p.ui, *q.ui);
	}
	CHECK(p.tutorial().step >= 4);
}

TEST_CASE("resume: placed on a screen that is running (another lab, no tutorial), it replaces the lab and the work, and a journal records the lab as loaded (Stage 196: D7, D5)") {
	Pupil p;
	play_steps(p, 1);
	const std::string point = p.ui->resume_point();
	std::string why;
	std::unique_ptr<lab::Ui> other = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE(other != nullptr);
	other->record("test");
	REQUIRE_MESSAGE(other->resume(point, why), why);
	alike(*p.ui, *other);
	other->frame(1.0 / 60.0);
	// (the journal's checkpoints carry the screen's work: five minutes of the screen's clock, paused, then a frame)
	{
		json paused = json::parse(other->screen_work());
		paused["paused"] = true;
		REQUIRE_MESSAGE(other->set_screen_work(paused.dump(), why), why);
	}
	other->frame(301.0);
	other->frame(1.0 / 60.0);
	other->mark_journal();
	const std::string journal = other->take_journal();
	CHECK(journal.find(R"("why":"load")") != std::string::npos);
	bool carried = false;
	for (size_t at = 0, end = 0; at < journal.size(); at = end + 1) {
		end = journal.find('\n', at);
		end = end == std::string::npos ? journal.size() : end;
		const json r = json::parse(journal.substr(at, end - at), nullptr, false);
		if (r.is_object() && r.value("r", "") == "checkpoint") {
			carried = r.contains("screen") && r.at("screen").at("format") == "chem-screen/1" && r.at("screen").at("tutorial_state").at("step") == p.tutorial().step;
			CHECK_MESSAGE(lab::schema::check(r.dump(), "chem-journal-record", why), why);
		}
	}
	CHECK(carried);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), replay->difference());
}

TEST_CASE("resume: D7's self-test: a resume point whose tutorial's step or an answer was changed is found by the comparison; one of another tutorial, or a report of another length, is refused and changes nothing (Stage 196)") {
	Pupil p;
	play_steps(p, 2);
	const json point = json::parse(p.ui->resume_point());
	std::string why;
	// the tutorial's place changed (when its step began; a step set back is passed again by what holds): the screen
	// opens, and is not the one it was taken of
	{
		json bad = point;
		bad["screen"]["tutorial_state"]["began"] = point.at("screen").at("tutorial_state").at("began").get<int64_t>() + 1000;
		std::unique_ptr<lab::Ui> q = lab::Ui::open(bad.dump(), why);
		REQUIRE_MESSAGE(q != nullptr, why);
		CHECK(q->screen_work() != p.ui->screen_work());
	}
	// the notebook's row changed: found by the screen's work alone (the lab alike)
	{
		json bad = point;
		bad["screen"]["note"]["value"] = "12.5";
		std::unique_ptr<lab::Ui> q = lab::Ui::open(bad.dump(), why);
		REQUIRE(q != nullptr);
		CHECK(q->lab().digest() == p.ui->lab().digest());
		CHECK(q->screen_work() != p.ui->screen_work());
	}
	// another tutorial's state (another count of steps): refused, and the running screen as it was
	{
		json bad = point;
		bad["screen"]["tutorial_state"]["steps"] = 99;
		const std::string before = p.ui->screen_work(), digest = p.ui->lab().digest();
		CHECK(lab::Ui::open(bad.dump(), why) == nullptr);
		CHECK(why.find("not of this tutorial") != std::string::npos);
		CHECK_FALSE(p.ui->resume(bad.dump(), why));
		CHECK(p.ui->screen_work() == before);
		CHECK(p.ui->lab().digest() == digest);
	}
	// a report of another length than its tutorial's
	{
		json bad = point;
		bad["screen"]["report"]["answers"] = json::array({ "1" });
		CHECK(lab::Ui::open(bad.dump(), why) == nullptr);
		CHECK_MESSAGE(why.find("answers") != std::string::npos, why);
	}
	// not of its format: a key it does not hold, named
	{
		json bad = point;
		bad["screen"]["colour"] = "blue";
		CHECK(lab::Ui::open(bad.dump(), why) == nullptr);
		CHECK_MESSAGE(why.find("colour") != std::string::npos, why);
	}
}

TEST_CASE("resume: the report's answers, checks and predictions come back as they were, and its export with them (Stage 196)") {
	Pupil p("data/benches/beer.json", "data/tutorials/beer.json", false);
	const size_t items = p.ui->tutorial()->report().size();
	REQUIRE(items > 0);
	json point = json::parse(p.ui->resume_point());
	json answers = json::array();
	for (size_t k = 0; k < items; ++k) {
		answers.push_back(std::to_string(k + 1) + ".5");
	}
	point["screen"]["report"]["answers"] = answers;
	std::string why;
	std::unique_ptr<lab::Ui> q = lab::Ui::open(point.dump(), why);
	REQUIRE_MESSAGE(q != nullptr, why);
	CHECK(json::parse(q->screen_work()).at("report").at("answers") == answers);
	// the report's export reads them
	bool found = false;
	for (const lab::exports::File &f : q->exports()) {
		if (f.name == "report.csv") {
			found = f.text.find("1.5") != std::string::npos;
		}
	}
	CHECK(found);
}

TEST_CASE("resume: a save and a resume point older than one of the game's reactions open, and the screen says so once (Stage 544)") {
	Pupil p;
	json point = json::parse(p.ui->resume_point());
	json save = json::parse(point.at("save").get<std::string>());
	REQUIRE_FALSE(save.contains("flows")); // (no step yet: no list by equilibrium)
	json &equilibria = save["reactions"]["equilibria"];
	std::string added = equilibria.back().get<std::string>();
	std::replace(added.begin(), added.end(), '_', ' '); // (as the screen says it)
	equilibria.erase(equilibria.size() - 1);
	point["save"] = save.dump();
	std::string why;
	for (const std::string &text : { save.dump(), point.dump() }) {
		auto ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		CHECK(ui->message().find(added) != std::string::npos);
		CHECK(ui->lab().digest() == p.ui->lab().digest());
		auto again = lab::Ui::open(ui->resume_point(), why); // saved again: this game's own
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->message().empty());
	}
	Pupil other;
	REQUIRE_MESSAGE(other.ui->resume(point.dump(), why), why);
	CHECK(other.ui->message().find(added) != std::string::npos);
	CHECK(other.ui->lab().digest() == p.ui->lab().digest());
}
