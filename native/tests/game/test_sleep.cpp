// Asleep (Stage 1079, GAME_SPEC §13.23; docs/TDD_1079_SLEEP.md): the player away, the game spends next to nothing.
// Watched, it dozes after the settings' minutes with no input, or at once (Z, the settings' "sleep now"); then sleeps,
// its clock standing; any input wakes it and does nothing else, and nothing on the bench has moved (SM1).
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr double FRAME_S = 1.0 / 60.0;
constexpr int RATE = 48000;

// a beaker of hot water over a lit burner, and a cold one beside it: their temperatures move every second
std::unique_ptr<lab::Ui> bench() {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 150}}},
		{"id": "cold", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [20, 7], "contents": {"water": {"g": 100}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(FRAME_S);
	}
}

// the veil's alpha in the draw list (0: none)
int veil(lab::Ui &ui) {
	const lab::DrawList &list = ui.draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Rect && c.x == 0.0f && c.y == 0.0f && c.w == 1920.0f && c.h == 1080.0f && (c.color & 0xffffff00u) == 0u) {
			return static_cast<int>(c.color & 0xffu);
		}
	}
	return 0;
}

std::string placed(lab::Ui &ui) {
	std::string out;
	for (const lab::ItemView &v : ui.lab().view().items) {
		out += v.id + "@" + std::to_string(v.col) + "," + std::to_string(v.row) + " ";
	}
	return out;
}

double loudness(lab::Ui &ui, int frames_n) {
	std::vector<float> out(2 * 800);
	double sum = 0.0;
	for (int k = 0; k < frames_n; ++k) {
		ui.frame(FRAME_S);
		ui.sound(out.data(), 800, RATE);
		for (const float s : out) {
			sum += static_cast<double>(s) * s;
		}
	}
	return sum;
}

} // namespace

TEST_CASE("sleep: left alone for its minutes it dozes, the veil coming over half a second and the roar gliding to silence, then sleeps: its clock stands; a pointer's move wakes it, the clock runs again, nothing on the bench moved, the veil lifts (Stage 1079)") {
	auto ui = bench();
	std::string why;
	REQUIRE_MESSAGE(ui->set_settings(R"({"format": "chem-settings/1", "sleep_min": 1})", why), why);
	ui->watch_idle(true);
	ui->pointer(900.0f, 300.0f, false);
	frames(*ui, 59 * 60); // a minute less a second: awake
	CHECK_FALSE(ui->sleeping());
	CHECK(veil(*ui) == 0);
	CHECK(loudness(*ui, 30) > 0.0); // (the burner roars)
	loudness(*ui, 33); // (its minute's last frame, give or take a frame's rounding, and two more)
	CHECK(ui->sleeping()); // dozing
	CHECK_FALSE(ui->asleep());
	const int dozing = veil(*ui);
	CHECK(dozing > 0);
	CHECK(dozing < 153); // (the veil coming, not there at once)
	loudness(*ui, 31); // its half second
	CHECK(ui->asleep());
	CHECK(veil(*ui) == 153);
	loudness(*ui, 120); // (what rang rings out, as a host feeds its sound until it is silent)
	CHECK(loudness(*ui, 6) == 0.0); // glided to silence, exactly
	const int64_t ticks = ui->lab().ticks();
	const std::string where = placed(*ui);
	frames(*ui, 600); // ten seconds asleep
	CHECK(ui->lab().ticks() == ticks); // the clock stands
	CHECK(ui->asleep());
	ui->pointer(905.0f, 300.0f, false); // a hand back on the mouse
	CHECK_FALSE(ui->sleeping());
	CHECK(placed(*ui) == where);
	frames(*ui, 1);
	CHECK(ui->lab().ticks() > ticks); // runs again
	const int lifting = veil(*ui);
	CHECK(lifting > 0);
	CHECK(lifting < 153);
	frames(*ui, 12); // its fifth of a second
	CHECK(veil(*ui) == 0);
	frames(*ui, 30);
	CHECK(loudness(*ui, 30) > 0.0); // the roar back
}

TEST_CASE("sleep: a press that wakes it does nothing on the bench until the button is let go; a key that wakes it is not taken; Z and the settings' sleep now sleep at once; never where its minutes are 0, unwatched, or for input that keeps coming (Stage 1079)") {
	auto ui = bench();
	std::string why;
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:cold", x, y));
	// Z: at once
	ui->key(lab::Ui::KeyText, 'z');
	CHECK(ui->sleeping());
	frames(*ui, 31);
	CHECK(ui->asleep());
	// a click on the cold beaker: it wakes, and the beaker is not chosen; nor by the release
	ui->pointer(x, y, true);
	CHECK_FALSE(ui->sleeping());
	frames(*ui, 3);
	ui->pointer(x, y, false);
	frames(*ui, 3);
	CHECK(ui->selected().empty());
	// the next click is the bench's
	ui->pointer(x, y, true);
	frames(*ui, 2);
	ui->pointer(x, y, false);
	frames(*ui, 2);
	CHECK(ui->selected() == "cold");
	// M wakes it and does not mute
	ui->key(lab::Ui::KeyText, 'z');
	frames(*ui, 31);
	REQUIRE(ui->asleep());
	ui->key(lab::Ui::KeyText, 'm');
	CHECK_FALSE(ui->sleeping());
	CHECK_FALSE(ui->muted());
	// a wheel's zoom wakes it, the view as it was
	ui->key(lab::Ui::KeyText, 'Z');
	frames(*ui, 31);
	const lab::View before = ui->view();
	ui->zoom(900.0f, 500.0f, 1.25f);
	CHECK_FALSE(ui->sleeping());
	CHECK(ui->view().scale == before.scale);
	// sleep(true) and sleep(false): a host's window minimised and shown again
	ui->sleep(true);
	CHECK(ui->sleeping());
	ui->sleep(false);
	CHECK_FALSE(ui->sleeping());
	// unwatched (a test's, a tool's screen): never of itself
	frames(*ui, 6 * 60 * 60 / 4);
	frames(*ui, 6 * 60 * 60 / 4);
	frames(*ui, 6 * 60 * 60 / 4);
	frames(*ui, 6 * 60 * 60 / 4); // six minutes
	CHECK_FALSE(ui->sleeping());
	// watched, but its minutes 0: never
	REQUIRE_MESSAGE(ui->set_settings(R"({"format": "chem-settings/1", "sleep_min": 0})", why), why);
	ui->watch_idle(true);
	frames(*ui, 6 * 60 * 60);
	CHECK_FALSE(ui->sleeping());
	// watched at a minute, a pointer moved each half minute: never
	REQUIRE_MESSAGE(ui->set_settings(R"({"format": "chem-settings/1", "sleep_min": 1})", why), why);
	for (int k = 0; k < 6; ++k) {
		frames(*ui, 30 * 60);
		ui->pointer(900.0f + static_cast<float>(k), 300.0f, false);
	}
	CHECK_FALSE(ui->sleeping());
	// kept in the settings
	CHECK(ui->settings().find("\"sleep_min\":1.0") != std::string::npos);
}

TEST_CASE("sleep: the settings at a person's pace: the minutes stepped down and up, kept; \"sleep now\" pressed: asleep, its own button's release not waking it; a move of the pointer wakes it (Stage 1079)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) { return pupil::read("data/" + path); }), why);
	p.click("menu:experiments");
	p.frames(20);
	p.click("menu:settings");
	p.frames(20);
	CHECK(p.drawn("after 5 min"));
	p.click("settings:sleep_up");
	p.frames(3);
	CHECK(p.drawn("after 10 min"));
	p.click("settings:sleep_down");
	p.frames(3);
	p.click("settings:sleep_down");
	p.frames(3);
	CHECK(p.drawn("after 2 min"));
	CHECK(p.ui->take_settings_changed());
	CHECK(p.ui->settings().find("\"sleep_min\":2.0") != std::string::npos);
	p.click("settings:sleep");
	CHECK(p.ui->sleeping());
	p.frames(40);
	CHECK(p.ui->asleep());
	CHECK(p.drawn("asleep: any key or click wakes it"));
	float x = 0.0f, y = 0.0f;
	p.at("menu:experiments", x, y);
	p.ui->pointer(x + 30.0f, y + 200.0f, false);
	CHECK_FALSE(p.ui->sleeping());
}

// (Stage 1124, §13.23) the question of the window minimised, at a person's pace
namespace {

void minimise_and_back(pupil::Pupil &p) {
	p.ui->minimised(true);
	p.frames(40);
	p.ui->minimised(false);
	p.frames(5);
}

// a click by its name, as a person's: moved there, pressed, let go, a few frames between
void click(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(name, x, y), name);
	ui.pointer(x, y, false);
	frames(ui, 3);
	ui.pointer(x, y, true);
	frames(ui, 3);
	ui.pointer(x, y, false);
	frames(ui, 3);
}

bool drawn(lab::Ui &ui, const std::string &text) {
	return ui.draw().text.find(text) != std::string::npos;
}

} // namespace

TEST_CASE("minimised: asked (the default), it sleeps while minimised, its clock standing, and asks once shown again; a click on a beaker under the question chooses nothing; \"No\" with the box ticked keeps it running when minimised, kept as the setting; asked no more (Stage 1124)") {
	auto ui = bench();
	frames(*ui, 30);
	REQUIRE(ui->lab().view().ticks > 0);
	ui->minimised(true);
	CHECK(ui->sleeping());
	frames(*ui, 40);
	CHECK(ui->asleep());
	const int64_t ticks = ui->lab().view().ticks;
	frames(*ui, 60);
	CHECK(ui->lab().view().ticks == ticks); // (its clock stands while minimised)
	CHECK_FALSE(ui->asking_minimised());
	ui->minimised(false);
	CHECK_FALSE(ui->sleeping());
	CHECK(ui->asking_minimised());
	frames(*ui, 5);
	CHECK(drawn(*ui, "The game paused while it was minimised."));
	CHECK(drawn(*ui, "Should the game pause when minimised?"));
	CHECK(drawn(*ui, "Don't ask again (settings: \"when minimised\")"));
	// the bench under it takes no press while it stands
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:cold", x, y));
	ui->pointer(x, y, true);
	frames(*ui, 2);
	ui->pointer(x, y, false);
	frames(*ui, 2);
	CHECK(ui->asking_minimised());
	CHECK(ui->selected().empty());
	// the box ticked, then "No": runs on when minimised, kept
	click(*ui, "minimised:never");
	click(*ui, "minimised:no");
	CHECK_FALSE(ui->asking_minimised());
	CHECK_FALSE(drawn(*ui, "Should the game pause when minimised?"));
	CHECK(ui->take_settings_changed());
	CHECK(ui->settings().find("\"minimised\":\"run\"") != std::string::npos);
	// the press that answered it, and its release, were not the bench's: the next click on the beaker is
	click(*ui, "item:cold");
	CHECK(ui->selected() == "cold");
	// minimised again: awake, its clock running; shown again: no question
	ui->minimised(true);
	frames(*ui, 40);
	CHECK_FALSE(ui->sleeping());
	const int64_t now = ui->lab().view().ticks;
	frames(*ui, 60);
	CHECK(ui->lab().view().ticks > now);
	ui->minimised(false);
	frames(*ui, 3);
	CHECK_FALSE(ui->asking_minimised());
}

TEST_CASE("minimised: \"Yes\" without the box pauses this time and asks again next time; with it, paused when minimised and asked no more; by keys (Y, N, the space bar); the settings' button shows it and steps it, asked, paused, runs on (Stage 1124)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) { return pupil::read("data/" + path); }), why);
	// "Yes", the box not ticked: asked again the next time, the setting as it was
	minimise_and_back(p);
	REQUIRE(p.ui->asking_minimised());
	p.click("minimised:yes");
	p.frames(3);
	CHECK_FALSE(p.ui->asking_minimised());
	CHECK_FALSE(p.ui->take_settings_changed());
	CHECK(p.ui->settings().find("\"minimised\"") == std::string::npos);
	minimise_and_back(p);
	REQUIRE(p.ui->asking_minimised());
	// by keys: the space bar ticks the box (twice: ticked, unticked, ticked), Y answers: paused when minimised, kept
	p.ui->key(lab::Ui::KeyText, ' ');
	p.ui->key(lab::Ui::KeyText, ' ');
	p.ui->key(lab::Ui::KeyText, ' ');
	p.frames(2);
	p.ui->key(lab::Ui::KeyText, 'y');
	p.frames(2);
	CHECK_FALSE(p.ui->asking_minimised());
	CHECK(p.ui->take_settings_changed());
	CHECK(p.ui->settings().find("\"minimised\":\"pause\"") != std::string::npos);
	// minimised: asleep, and shown again, not asked
	p.ui->minimised(true);
	p.frames(40);
	CHECK(p.ui->asleep());
	p.ui->minimised(false);
	p.frames(3);
	CHECK_FALSE(p.ui->sleeping());
	CHECK_FALSE(p.ui->asking_minimised());
	// the settings show it, and step it: paused, runs on, asked
	p.click("menu:experiments");
	p.frames(20);
	p.click("menu:settings");
	p.frames(20);
	CHECK(p.drawn("when minimised: paused"));
	p.click("settings:minimised");
	p.frames(3);
	CHECK(p.drawn("when minimised: runs on"));
	p.click("settings:minimised");
	p.frames(3);
	CHECK(p.drawn("when minimised: asked"));
	CHECK(p.ui->settings().find("\"minimised\"") == std::string::npos);
	// asked again: N without the box: runs on this time only
	p.click("menu:experiments");
	p.frames(20);
	minimise_and_back(p);
	REQUIRE(p.ui->asking_minimised());
	p.ui->key(lab::Ui::KeyText, 'n');
	p.frames(2);
	CHECK_FALSE(p.ui->asking_minimised());
	CHECK(p.ui->settings().find("\"minimised\"") == std::string::npos);
}

// (Stage 1193) the host's window as it gives it each frame (its mode minimised, whether it can be drawn), for N frames
namespace {

void window_for(lab::Ui &ui, bool minimised_mode, bool drawn, int n) {
	for (int k = 0; k < n; ++k) {
		ui.window(minimised_mode, drawn);
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("minimised: at a person's pace, hidden (macOS's Cmd+H: its mode as it was, not drawn) is minimised: it pauses, its clock standing, and asks once in sight; behind another app, drawn, it runs on; answered, hidden again, it follows the answer, asked no more (the user: \"I minimise but nothing pops up\"; Stage 1193)") {
	auto ui = bench();
	window_for(*ui, false, true, 30);
	REQUIRE(ui->lab().view().ticks > 0);
	// another app in front, the window still drawn: it runs on, nothing asked
	int64_t ticks = ui->lab().view().ticks;
	window_for(*ui, false, true, 60);
	CHECK_FALSE(ui->sleeping());
	CHECK(ui->lab().view().ticks > ticks);
	// hidden: asleep, its clock standing
	window_for(*ui, false, false, 40);
	CHECK(ui->asleep());
	ticks = ui->lab().view().ticks;
	window_for(*ui, false, false, 60);
	CHECK(ui->lab().view().ticks == ticks);
	CHECK_FALSE(ui->asking_minimised());
	// in sight again: the card, drawn, its question
	window_for(*ui, false, true, 5);
	CHECK_FALSE(ui->sleeping());
	CHECK(ui->asking_minimised());
	CHECK(drawn(*ui, "The game paused while it was minimised."));
	CHECK(drawn(*ui, "Should the game pause when minimised?"));
	// the box ticked, then "No": kept as the setting
	click(*ui, "minimised:never");
	click(*ui, "minimised:no");
	CHECK_FALSE(ui->asking_minimised());
	CHECK(ui->settings().find("\"minimised\":\"run\"") != std::string::npos);
	// hidden again: its clock runs; in sight: no card
	window_for(*ui, false, false, 40);
	CHECK_FALSE(ui->sleeping());
	ticks = ui->lab().view().ticks;
	window_for(*ui, false, false, 60);
	CHECK(ui->lab().view().ticks > ticks);
	window_for(*ui, false, true, 5);
	CHECK_FALSE(ui->asking_minimised());
	// minimised by its button (its mode), hidden as well: the same, once (the window out of sight, said once)
	window_for(*ui, true, false, 40);
	CHECK_FALSE(ui->sleeping());
	window_for(*ui, false, true, 5);
	CHECK_FALSE(ui->asking_minimised());
}

TEST_CASE("minimised: at a person's pace, \"Yes\" with the box ticked: hidden or minimised, it pauses and asks no more; in sight, behind another app, it runs (Stage 1193)") {
	auto ui = bench();
	window_for(*ui, false, true, 30);
	window_for(*ui, true, true, 40); // (minimised by its button)
	CHECK(ui->asleep());
	window_for(*ui, false, true, 5);
	REQUIRE(ui->asking_minimised());
	click(*ui, "minimised:never");
	click(*ui, "minimised:yes");
	CHECK(ui->settings().find("\"minimised\":\"pause\"") != std::string::npos);
	window_for(*ui, false, false, 40); // (hidden)
	CHECK(ui->asleep());
	const int64_t ticks = ui->lab().view().ticks;
	window_for(*ui, false, false, 30);
	CHECK(ui->lab().view().ticks == ticks);
	window_for(*ui, false, true, 5);
	CHECK_FALSE(ui->asking_minimised());
	CHECK_FALSE(ui->sleeping());
	const int64_t now = ui->lab().view().ticks;
	window_for(*ui, false, true, 30); // (in sight, another app in front: drawn, it runs)
	CHECK(ui->lab().view().ticks > now);
}
