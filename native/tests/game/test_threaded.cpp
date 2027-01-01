// The lab's steps on a thread of their own (Stage 164, GAME_SPEC §13.1): a frame asks its steps of the stepping
// thread and returns; whoever next looks at the screen or its lab finds them run. The same steps (D1), the same
// screen.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include "../support/pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace lab;

namespace {

void press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), what);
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

// a hand on one screen, what it did kept to be done on another
struct Hand {
	struct Did {
		float x = 0.0f, y = 0.0f;
		bool down = false;
		int mods = 0;
	};
	lab::Ui &ui;
	std::vector<Did> did;
	void point(float x, float y, bool down, int mods = 0) {
		did.push_back({ x, y, down, mods });
		ui.pointer(x, y, down, mods);
	}
	void click(const std::string &what, int mods = 0) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(ui, what, x, y), what);
		point(x, y, false);
		point(x, y, true, mods);
		point(x, y, false, mods);
	}
	// one vessel carried over another, the pour panel opened on it
	void over(const std::string &from, const std::string &to) {
		click("item:" + from);
		click("item:" + to, lab::Ui::ModRight);
	}
};

// the demo's bench as it is laid out: its acid, a flask and a beaker to pour about
std::unique_ptr<lab::Ui> poured_about(bool threaded, double most_ms) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_threaded(threaded, most_ms);
	ui->frame(1.0 / 120.0);
	return ui;
}

bool writes(lab::Ui &ui, const std::string &what) {
	return ui.draw().text.find(what) != std::string::npos;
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
		// (Stage 764) both from a scene of the view they begin with: a scene is made against the last (a heap held until it
		// has moved a 64th of a pixel, Stage 431), and the threaded screen's first frame is made, under its painting, of the
		// view its steps began from, which the plain screen never composes (the malachite tipped in at once is drawn
		// coming, so the jar's heap moves in that frame by less than the hold)
		ui->frame(0.0);
		(void)ui->optics();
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

TEST_CASE("threaded: the pour panel's pour runs beside the frames: the panel away, the pour drawn as it goes, nothing waited for; a pointer and keys meanwhile done after it in their order, a second pour among them, as on a screen that waits (Stage 527)") {
	std::unique_ptr<lab::Ui> plain = poured_about(false, 0.0), beside = poured_about(true, 6.0);
	plain->set_standing_tags(false); // (Stage 1792: a screen that was not framed has no tags eased in, one that was has: the standing tags are timed by frames, this is about the work)
	beside->set_standing_tags(false);
	press(*plain, "pause"); // (no step but the pours' own)
	press(*beside, "pause");
	Hand hand{ *plain, {} };
	hand.over("acid", "flask");
	REQUIRE(writes(*plain, "pour"));
	const size_t opened = hand.did.size();
	hand.click("panel:pour");
	const size_t poured = hand.did.size();
	const int64_t first = plain->lab().step();
	REQUIRE(first > 60);
	hand.over("flask", "beaker"); // (what a quick hand does next: another vessel's pour)
	hand.click("panel:pour");
	hand.click("item:acid");
	REQUIRE(plain->lab().step() > first + 60);
	for (size_t k = 0; k < opened; ++k) {
		beside->pointer(hand.did[k].x, hand.did[k].y, hand.did[k].down, hand.did[k].mods);
	}
	const std::vector<float> stood = beside->optics().table;
	const std::string panel = beside->draw().text;
	int64_t waited = beside->waits();
	for (size_t k = opened; k < poured; ++k) {
		beside->pointer(hand.did[k].x, hand.did[k].y, hand.did[k].down, hand.did[k].mods);
	}
	REQUIRE(beside->command_running());
	beside->key(lab::Ui::KeyText, '+'); // (and keys, a wheel)
	beside->zoom(900.0f, 500.0f, 1.2f);
	beside->reset_view();
	for (size_t k = poured; k < hand.did.size(); ++k) {
		beside->pointer(hand.did[k].x, hand.did[k].y, hand.did[k].down, hand.did[k].mods);
	}
	plain->key(lab::Ui::KeyText, '+');
	plain->zoom(900.0f, 500.0f, 1.2f);
	plain->reset_view();
	int frames = 0, moved = 0;
	std::vector<float> was = stood;
	while (beside->command_running() && frames < 200000) {
		beside->frame(1.0 / 120.0);
		++frames;
		const std::vector<float> &now = beside->optics().table;
		moved += now != was ? 1 : 0;
		was = now;
		if (frames == 1) {
			CHECK(beside->draw().text != panel); // (the panel is away)
		}
	}
	CHECK(frames > 3);
	CHECK(moved > 3); // (seen as it goes)
	CHECK(beside->waits() == waited);
	CHECK(beside->lab().step() == plain->lab().step());
	CHECK(beside->lab().digest() == plain->lab().digest());
	CHECK(beside->message() == plain->message());
	CHECK(beside->selection() == plain->selection());
	for (int k = 0; k < 240; ++k) { // (Stage 1812: a vessel in the hand keeps its tags, which ease with the frames: both screens rest a few seconds first)
		beside->frame(1.0 / 120.0);
		plain->frame(1.0 / 120.0);
	}
	CHECK(beside->draw().text == plain->draw().text);
	CHECK_FALSE(beside->lab().failed());
}

TEST_CASE("threaded: the pour panel's vessel goes to the other's mouth, turns there, and goes back to its place, none of it at once (Stage 557)") {
	std::unique_ptr<lab::Ui> ui = poured_about(true, 6.0);
	press(*ui, "pause");
	struct Seen {
		float x = 0.0f, y = 0.0f, angle = 0.0f;
	};
	const auto seen = [&]() {
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "acid");
		REQUIRE(b >= 0);
		const float *rect = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
		return Seen{ rect[0] + 0.5f * rect[2], rect[1] + 0.5f * rect[3], rect[2] };
	};
	const Seen home = seen();
	Hand hand{ *ui, {} };
	hand.over("acid", "flask");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "panel:pour", x, y));
	ui->pointer(x, y, false); // (in hand it goes with the pointer to the panel's button)
	ui->frame(1.0 / 120.0);
	const Seen held = seen();
	hand.click("panel:pour");
	REQUIRE(ui->command_running());
	Seen last = seen();
	CHECK(std::hypot(last.x - held.x, last.y - held.y) < 1.0f); // from the hand
	float step = 0.0f, widest = 0.0f, wider = 0.0f, way = 0.0f;
	int running = 0;
	for (int k = 0, after = 0; after < 40 && k < 200000; ++k) {
		const bool was = ui->command_running();
		running += was ? 1 : 0;
		after += was ? 0 : 1;
		ui->frame(1.0 / 120.0);
		const Seen now = seen();
		step = std::max(step, std::hypot(now.x - last.x, now.y - last.y));
		way = std::max(way, std::hypot(now.x - home.x, now.y - home.y));
		wider = std::max(wider, std::fabs(now.angle - last.angle)); // (turned, its rectangle is the wider)
		widest = std::max(widest, now.angle);
		last = now;
	}
	MESSAGE("seen over " << running << " frames of the pour: " << way << " px from its place at most, " << step << " px in a frame; " << widest << " px wide, upright " << home.angle << ", by " << wider << " in a frame");
	CHECK(running >= 18); // (its way there alone: 0.15 s)
	CHECK(step < 0.25f * way);
	CHECK(widest > 1.1f * home.angle); // it was seen turned
	CHECK(wider < 0.4f * home.angle);
	CHECK(last.x == doctest::Approx(home.x));
	CHECK(last.y == doctest::Approx(home.y));
	CHECK(last.angle == doctest::Approx(home.angle));
}

TEST_CASE("threaded: a pour the lab refuses, given beside the frames, leaves the panel open and says why, as one waited for; asked for the lab at once, or closed, a screen waits for the pour's end (Stage 527)") {
	std::unique_ptr<lab::Ui> plain = poured_about(false, 0.0), beside = poured_about(true, 6.0);
	for (lab::Ui *ui : { plain.get(), beside.get() }) {
		ui->set_standing_tags(false); // (Stage 1792: as above)
		press(*ui, "pause");
		Hand hand{ *ui, {} };
		hand.over("acid", "flask");
		hand.click("panel:amount");
		for (const char c : std::string("99999")) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		}
		hand.click("panel:pour");
		CHECK(ui->message().size() > 0); // (asked: waited for)
		CHECK_FALSE(ui->command_running());
		float x = 0.0f, y = 0.0f;
		CHECK(reach::locate(*ui, "panel:pour", x, y));
	}
	CHECK(beside->message() == plain->message());
	for (lab::Ui *ui : { plain.get(), beside.get() }) {
		for (int k = 0; k < 5; ++k) {
			ui->key(lab::Ui::KeyBackspace);
		}
		ui->key(lab::Ui::KeyText, '4');
		ui->key(lab::Ui::KeyText, '0');
		ui->key(lab::Ui::KeyEnter); // (the panel's own key: the same press)
	}
	CHECK(beside->lab().digest() == plain->lab().digest());
	CHECK(beside->draw().text == plain->draw().text);
	{
		Hand hand{ *beside, {} };
		hand.over("acid", "beaker");
		hand.click("panel:pour");
		beside->key(lab::Ui::KeyText, '+');
		beside->frame(1.0 / 120.0);
		CHECK(beside->command_running());
		beside.reset(); // (the pour in flight, a key kept for after it)
	}
	CHECK(true);
}

TEST_CASE("threaded: a frame that finds its steps still running gives its time to them and waits for none, and the lab comes to the same steps; a hand at work keeps none; off, as before (Stage 586)") {
	std::unique_ptr<lab::Ui> plain = busy(false), unwaited = busy(true), waited = busy(true);
	unwaited->set_unwaited(true);
	// a host's frames one upon another, faster than the steps: most find the last still with the thread
	for (int frame = 0; frame < 240; ++frame) {
		if (frame == 239) {
			unwaited->set_unwaited(false); // (Stage 999) the last waits: time kept as a batch ended is owed to the next
		}
		plain->frame(1.0 / 120.0);
		unwaited->frame(1.0 / 120.0);
		waited->frame(1.0 / 120.0);
	}
	unwaited->set_unwaited(true);
	CHECK(unwaited->frames_kept() > 0);
	CHECK(waited->frames_kept() == 0);
	CHECK(unwaited->waits() < waited->waits()); // (a frame that keeps its time asks nothing of the lab)
	// the time kept went to the steps then running: the lab, its steps collected, is where the plain one's is
	CHECK(unwaited->lab().ticks() == plain->lab().ticks());
	CHECK(unwaited->lab().step() == plain->lab().step());
	CHECK(unwaited->lab().digest() == plain->lab().digest());
	// a hand at work: every frame its own, though the steps run on
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*unwaited, "item:flask", x, y));
	unwaited->pointer(x, y, true);
	const int64_t kept = unwaited->frames_kept();
	for (int frame = 0; frame < 60; ++frame) {
		unwaited->frame(1.0 / 120.0);
	}
	CHECK(unwaited->frames_kept() == kept);
	unwaited->pointer(x, y, false);
}

TEST_CASE("threaded: a frame keeps none of its time while the notice line stands or eases (Stage 1698)") {
	std::unique_ptr<lab::Ui> unwaited = busy(true);
	unwaited->set_unwaited(true);
	for (int frame = 0; frame < 120; ++frame) {
		unwaited->frame(1.0 / 120.0);
	}
	CHECK(unwaited->frames_kept() > 0); // (it does keep, when nothing moves: or the case below proves nothing)
	for (int k = 0; k < 12 && unwaited->message().find("empty") == std::string::npos; ++k) {
		unwaited->key(lab::Ui::KeyUndo); // (nothing left to undo: the reason is told)
	}
	REQUIRE(unwaited->message().find("empty") != std::string::npos);
	unwaited->frame(1.0 / 120.0);
	const int64_t kept = unwaited->frames_kept();
	for (int frame = 0; frame < 240; ++frame) { // (two seconds, the line standing)
		unwaited->frame(1.0 / 120.0);
	}
	CHECK_MESSAGE(unwaited->frames_kept() == kept, "frames kept their time while the notice line was on the screen");
}

// (Stage 1749) the white of a vessel's outline below its middle (the source, turned above its mouth, does not reach there)
static int outline_below(lab::Ui &ui, float cx, float cy) {
	int top = 0;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f && std::fabs(c.x + c.w / 2.0f - cx) < 60.0f && c.y + c.h / 2.0f > cy + 8.0f && c.y + c.h / 2.0f < cy + 120.0f) {
			top = std::max(top, static_cast<int>(c.color & 0xffu));
		}
	}
	return top;
}

TEST_CASE("threaded: the pour panel's target keeps its full outline while the pour runs beside the frames, and none jumps in a frame, the frame where the command ends included (Stage 1749)") {
	std::unique_ptr<lab::Ui> ui = poured_about(true, 6.0);
	press(*ui, "pause");
	Hand hand{ *ui, {} };
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(reach::locate(*ui, "item:acid", sx, sy)); // (where the source stood on the bench, before the hand took it)
	hand.over("acid", "flask");
	for (int k = 0; k < 30; ++k) { // (the pointer rests; the target has its ring)
		ui->frame(1.0 / 120.0);
	}
	int was = outline_below(*ui, fx, fy);
	hand.click("panel:amount"); // (a longer pour than the default's: the thread has time to be outrun)
	for (const char c : std::string("240")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	hand.click("panel:pour");
	REQUIRE(ui->command_running());
	int frames = 0, jump = 0, least = 255, at_home = 0;
	while (ui->command_running() && frames < 200000) {
		ui->frame(1.0 / 120.0);
		++frames;
		// (review of e8519e662: the panel's source goes to the target's mouth, its ring with it: none stands on its empty place on the bench)
		for (const lab::DrawCommand &c : ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && c.w <= 1900.0f && std::min(c.w, c.h) <= 6.0f && (c.color & 0xffu) > 60 &&
					std::fabs(c.x + c.w / 2.0f - sx) < 45.0f && std::fabs(c.y + c.h / 2.0f - sy) < 45.0f) {
				++at_home;
			}
		}
		const int now = outline_below(*ui, fx, fy);
		jump = std::max(jump, std::abs(now - was));
		was = now;
		least = std::min(least, now); // (the pointer is away from it: only the pour holds it)
	}
	for (int k = 0; k < 3; ++k) { // (the frame where the command ends, and the ones after)
		ui->frame(1.0 / 120.0);
		const int now = outline_below(*ui, fx, fy);
		jump = std::max(jump, std::abs(now - was));
		was = now;
	}
	CHECK(frames > 30);
	CHECK_MESSAGE(at_home == 0, "the pour's source had its outline on its empty place on the bench in " << at_home << " pieces");
	CHECK_MESSAGE(least > 200, "the pour's target lost its outline while the command ran: " << least);
	CHECK_MESSAGE(jump < 100, "an outline changed in a frame by " << jump);
}
