// The lab's steps on a thread of their own (Stage 164, GAME_SPEC §13.1): a frame asks its steps of the stepping
// thread and returns; whoever next looks at the screen or its lab finds them run. The same steps (D1), the same
// screen.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace lab;

namespace {

void press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the demo's bench with the flask heated, its malachite decomposing
std::unique_ptr<lab::Ui> busy(bool threaded) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_threaded(threaded);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	return ui;
}

} // namespace

TEST_CASE("threaded: a free bench's frames hold the same steps on the stepping thread, frame for frame, at 1x and at 600x (Stage 164)") {
	std::unique_ptr<lab::Ui> plain = busy(false), threaded = busy(true);
	CHECK(threaded->threaded());
	CHECK_FALSE(plain->threaded());
	for (int phase = 0; phase < 2; ++phase) {
		for (int frame = 0; frame < 40; ++frame) {
			plain->frame(1.0 / 120.0);
			threaded->frame(1.0 / 120.0);
			// (asking the lab collects the frame's steps: the frame is run for whoever looks)
			REQUIRE(threaded->lab().step() == plain->lab().step());
			REQUIRE(threaded->lab().ticks() == plain->lab().ticks());
		}
		CHECK(threaded->lab().digest() == plain->lab().digest());
		CHECK(threaded->message() == plain->message());
		CHECK(threaded->speed() == plain->speed());
		if (phase == 0) {
			press(*plain, "speed:600");
			press(*threaded, "speed:600");
		}
	}
	CHECK(plain->lab().step() > 100);
	CHECK_FALSE(threaded->lab().failed());
}

TEST_CASE("threaded: a pair side by side is painted and composed while its frame's steps run, waiting for none; each half shows what it shows with no thread (Stage 502)") {
	std::unique_ptr<lab::Ui> ui = busy(true), plain = busy(false);
	std::string why;
	for (lab::Ui *u : { ui.get(), plain.get() }) {
		REQUIRE_MESSAGE(u->lab().command(R"({"do": "shadow", "preset": "no_losses"})", why), why);
		u->frame(1.0 / 60.0);
		press(*u, "shadow:both");
	}
	for (int f = 0; f < 3; ++f) {
		const int64_t before = ui->lab().step();
		ui->frame(1.0 / 60.0);
		// (the halves as a host asks for them: the view the frame began with)
		const int64_t waited = ui->waits();
		for (const int k : { 0, 1 }) {
			lab::Ui *half = ui->side_screen(k), *one = plain->side_screen(k);
			REQUIRE(half != nullptr);
			REQUIRE(one != nullptr);
			CHECK(half->draw().text == one->draw().text);
			CHECK_FALSE(half->optics().table.empty());
			CHECK(half->optics().table == one->optics().table);
			(void)half->view();
			(void)half->scene_view();
			(void)half->view_moving();
			(void)half->pass_scale();
		}
		CHECK(ui->waits() == waited);
		plain->frame(1.0 / 60.0); // (the steps the thread runs: the next look is after them)
		CHECK(ui->lab().step() > before);
		CHECK(ui->lab().digest() == plain->lab().digest());
	}
}

TEST_CASE("threaded: a host asking each frame whether two screens stand side by side waits for none of the frame's steps (Stage 512)") {
	// (the host's frame, in its order: the frame, the question, the scene, the painting. The question once waited for
	// the steps, so every frame of every experiment had them on the screen's time)
	std::unique_ptr<lab::Ui> ui = busy(true);
	press(*ui, "speed:60");
	for (int f = 0; f < 5; ++f) {
		const int64_t before = ui->lab().step();
		ui->frame(1.0 / 120.0);
		const int64_t waited = ui->waits();
		CHECK(ui->side_screen(0) == nullptr);
		CHECK(ui->side_screen(1) == nullptr);
		CHECK_FALSE(ui->optics().table.empty());
		CHECK_FALSE(ui->draw().commands.empty());
		CHECK(ui->waits() == waited);
		CHECK(ui->lab().step() > before);
	}
}

TEST_CASE("threaded: the lab's view is made where its steps run, and is the view the screen would make: none made on the screen's thread, a tutorial's, a pair's and a plain bench's (Stage 512)") {
	const auto held = [](lab::Ui &on, lab::Ui &off) {
		for (int f = 0; f < 4; ++f) {
			const int64_t made = on.views_made();
			on.frame(1.0 / 60.0);
			off.frame(1.0 / 60.0);
			(void)on.lab(); // (collected)
			CHECK(on.views_made() == made);
			CHECK(on.lab().step() == off.lab().step());
			CHECK(on.draw().text == off.draw().text);
			CHECK(on.optics().table == off.optics().table);
			CHECK_FALSE(on.draw().text.empty());
		}
	};
	std::unique_ptr<lab::Ui> on = busy(true), off = busy(false);
	std::string why;
	for (lab::Ui *u : { on.get(), off.get() }) {
		u->frame(1.0 / 60.0); // (the bench's commands given behind the screen: this frame makes its view again itself)
	}
	held(*on, *off);
	for (lab::Ui *u : { on.get(), off.get() }) {
		REQUIRE_MESSAGE(u->lab().command(R"({"do": "shadow", "preset": "no_losses"})", why), why);
		u->frame(1.0 / 60.0);
	}
	held(*on, *off);
	pupil::Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json"), q("data/benches/dilution.json", "data/tutorials/dilution.json");
	p.ui->set_threaded(true);
	held(*p.ui, *q.ui);
}

TEST_CASE("threaded: the screen is painted while a frame's steps run, and they are collected by whatever is asked next (Stage 164)") {
	std::unique_ptr<lab::Ui> ui = busy(true);
	press(*ui, "speed:60");
	const int64_t before = ui->lab().step();
	ui->frame(1.0 / 120.0);
	// painting and the optical scene ask nothing of the lab: they are made of the screen's own view
	const int64_t waited = ui->waits();
	const size_t drawn = ui->draw().commands.size();
	const size_t bodies = ui->optics().table.size();
	(void)ui->view();
	(void)ui->scene_view();
	(void)ui->view_moving();
	CHECK(drawn > 0);
	CHECK(bodies > 0);
	CHECK(ui->waits() == waited); // (nothing a host paints with waited for the steps)
	// a pointer's move, a key, a reading: each finds the frame's steps run
	ui->pointer(10.0f, 10.0f, false);
	CHECK(ui->waits() == waited + 1);
	CHECK(ui->lab().step() > before);
	const int64_t at = ui->lab().step();
	ui->frame(1.0 / 120.0);
	CHECK(ui->paused() == false);
	CHECK(ui->lab().step() > at);
	// a command between frames lands between whole steps, after the frame's
	std::string why;
	const int64_t then = ui->lab().step();
	ui->frame(1.0 / 120.0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0.5})", why), why);
	CHECK(ui->lab().step() > then);
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("threaded: the optical scene made frame after frame while the lab changes is the scene made without the thread, and a painting that asks the lab (the debug panel) waits for the steps and leaves its view standing (Stage 164)") {
	// (the suite's own finding: a collection inside compose() once made the view again under it)
	std::unique_ptr<lab::Ui> plain = busy(false), threaded = busy(true);
	for (lab::Ui *ui : { plain.get(), threaded.get() }) {
		press(*ui, "speed:60");
	}
	for (int frame = 0; frame < 240; ++frame) {
		plain->frame(1.0 / 120.0);
		threaded->frame(1.0 / 120.0);
		// (the scene a frame late on the thread: compared once the steps are collected)
		const size_t made = threaded->optics().table.size();
		CHECK(made > 0);
		REQUIRE(threaded->lab().step() == plain->lab().step());
		if (threaded->optics().table != plain->optics().table) {
			const auto &ta = threaded->optics().table, &pa = plain->optics().table;
			size_t k = 0;
			while (k < ta.size() && k < pa.size() && ta[k] == pa[k]) {
				++k;
			}
			MESSAGE("PROBE frame " << frame << ": first difference at float " << k << " (body " << (static_cast<int>(k / 4) - lab::optics_layout::HEADER_VECS) / lab::optics_layout::BODY_VECS << ", vec " << (static_cast<int>(k / 4) - lab::optics_layout::HEADER_VECS) % lab::optics_layout::BODY_VECS << "): " << (k < ta.size() ? ta[k] : -1.0f) << " against " << (k < pa.size() ? pa[k] : -1.0f) << "; sizes " << ta.size() << " " << pa.size() << "; counts " << ta[0] << " " << pa[0]);
		}
		REQUIRE(threaded->optics().table == plain->optics().table);
	}
	// the debug panel open on the flask: its lines are the lab's own, asked while the screen is painted
	press(*threaded, "item:flask");
	press(*threaded, "debug");
	const int64_t before = threaded->lab().step();
	threaded->frame(1.0 / 120.0);
	threaded->frame(1.0 / 120.0); // (Stage 514: a step of this flask is longer than one frame's half second)
	const int64_t waited = threaded->waits();
	CHECK(threaded->draw().commands.size() > 0);
	CHECK(threaded->waits() == waited + 1); // (the panel's lines waited; the view is made after the painting)
	CHECK(threaded->draw().commands.size() > 0);
	CHECK(threaded->waits() == waited + 1);
	CHECK(threaded->lab().step() > before);
	CHECK_FALSE(threaded->lab().failed());
}

TEST_CASE("threaded: under a budget the steps have it though the screen asks for its lab at once, and past it go on to the thread's most while nobody waits (Stage 164)") {
	// (a clock of the lab's own steps, a millisecond each, read on whichever thread steps: a budget of 3 is three
	// steps, a most of 8 eight)
	std::unique_ptr<lab::Ui> plain = busy(false), threaded = busy(true);
	for (lab::Ui *ui : { plain.get(), threaded.get() }) {
		press(*ui, "speed:600");
		ui->set_clock([ui] { return 1.0 * static_cast<double>(ui->lab().step()); });
		ui->set_budget(3.0);
	}
	threaded->set_threaded(true, 8.0);
	// asked at once, frame after frame: never fewer steps than the frame runs on the screen's own thread (the suite's
	// own finding: a screen whose frames came one upon another once left its steps one piece a frame), never more
	// than the most holds
	for (int frame = 0; frame < 40; ++frame) {
		const int64_t before_plain = plain->lab().step(), before = threaded->lab().step();
		plain->frame(1.0 / 120.0);
		threaded->frame(1.0 / 120.0);
		const int64_t ran_plain = plain->lab().step() - before_plain, ran = threaded->lab().step() - before;
		CHECK(ran_plain >= 3);
		CHECK(ran >= ran_plain);
		CHECK(ran <= 8 + 1);
	}
	// left alone a while, the steps go on to the most
	const int64_t before = threaded->lab().step();
	threaded->frame(1.0 / 120.0);
	std::this_thread::sleep_for(std::chrono::milliseconds(200));
	CHECK(threaded->lab().step() - before >= 8);
	CHECK(threaded->lab().step() - before <= 8 + 1);
	CHECK_FALSE(threaded->lab().failed());
}

TEST_CASE("threaded: an experiment followed with its own gestures, strict, ends as it ends without the thread: the same lab, the same report (Stage 164)") {
	std::string digests[2];
	int64_t steps[2] = { 0, 0 };
	for (int threaded = 0; threaded < 2; ++threaded) {
		pupil::Pupil p("data/benches/neutralisation.json", "data/tutorials/neutralisation.json");
		p.ui->set_threaded(threaded != 0);
		CHECK(pupil::follow_through(p, 600) > 10);
		REQUIRE(p.tutorial().state == TutorialView::Complete);
		REQUIRE(p.item("beaker").ph);
		CHECK(*p.item("beaker").ph > 11.0);
		digests[threaded] = p.ui->lab().digest();
		steps[threaded] = p.ui->lab().step();
	}
	CHECK(steps[1] == steps[0]);
	CHECK(digests[1] == digests[0]);
}

TEST_CASE("threaded: under a budget a tutorial's frames run on the stepping thread and the experiment completes; a screen closed with a frame in flight closes clean (Stage 164)") {
	{
		pupil::Pupil p("data/benches/dilution.json", "data/tutorials/dilution.json");
		p.ui->set_threaded(true);
		p.ui->set_budget(2.0); // (the real clock's: what a frame holds is the machine's)
		CHECK(pupil::follow_through(p, 600) > 10);
		CHECK(p.tutorial().state == TutorialView::Complete);
		CHECK_FALSE(p.ui->lab().failed());
	}
	{
		std::unique_ptr<lab::Ui> ui = busy(true);
		press(*ui, "speed:600");
		ui->frame(1.0 / 120.0);
		ui.reset(); // (its steps in flight: collected, then the thread joined)
	}
	CHECK(true);
}
