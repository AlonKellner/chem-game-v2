// The knobs' areas on the screen (GAME_SPEC §13.19, Stage 360; docs/TDD_360_KNOB_AREAS.md): "+ an area" in the
// settings' knobs, a rectangle of squares dragged over the bench at a person's pace (or a corner pressed and let go in
// place, then the other: the keys' twin), its knobs set from the same rows; each area a faint outline, its label where
// its outline is hovered; held in a published level; the author mode's inspector makes one in the file.
#include "authoring.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <cstdio>
#include <map>
#include <string>

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

void open_settings(pupil::Pupil &p) {
	p.click("menu:experiments");
	p.frames(20);
	p.click("menu:settings");
	p.frames(20);
}

void free_lab(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why, data_file), why);
	REQUIRE(p.ui->level().standing == lab::LevelStanding::Free);
	p.frames(10);
}

// the pointer pressed on one square, carried to another a frame at a time, let go there: a person's drag
void drag_squares(pupil::Pupil &p, const std::string &from, const std::string &to) {
	float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
	p.at(from, x0, y0);
	p.at(to, x1, y1);
	p.ui->pointer(x0, y0, false, 0);
	p.frames(6);
	p.ui->pointer(x0, y0, true, 0);
	p.frames(6);
	for (int k = 1; k <= 20; ++k) {
		const float t = static_cast<float>(k) / 20.0f;
		p.ui->pointer(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, true, 0);
		p.frames(2);
	}
	p.ui->pointer(x1, y1, false, 0);
	p.frames(6);
}

} // namespace

TEST_CASE("knob areas on the screen: \"+ an area\", a rectangle dragged at a person's pace, its knob set from the rows; its outline hovered shows its label; journalled, kept by a reset, taken away (Stage 360)") {
	pupil::Pupil p;
	free_lab(p);
	p.ui->record("test");
	open_settings(p);
	CHECK(p.drawn("knobs of"));
	CHECK(p.drawn("the bench"));
	p.click("settings:scope:new");
	p.frames(5);
	CHECK(p.drawn("drag over the bench's squares for the area"));
	drag_squares(p, "square:30,12", "square:35,15");
	const lab::LabView v = p.ui->lab().view();
	REQUIRE(v.areas.size() == 1);
	CHECK(v.areas[0].col == 30);
	CHECK(v.areas[0].row == 12);
	CHECK(v.areas[0].w == 6);
	CHECK(v.areas[0].h == 4);
	// the settings again, on the new area: its knob set there, not the bench's
	p.frames(10);
	CHECK(p.drawn("area 1 of 1"));
	p.click("settings:knob:loss.room");
	p.frames(3);
	CHECK(p.ui->lab().view().areas[0].knobs == std::map<std::string, bool>{ { "loss.room", false } });
	CHECK(p.ui->lab().view().knobs.empty());
	CHECK(p.drawn("off: ideal"));
	CHECK(p.drawn("on (bench)"));
	// the bench's scope again: its rows the bench's
	p.click("settings:scope");
	p.frames(3);
	CHECK(p.drawn("the bench"));
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(5);
	// its outline hovered: its label; inside it, away from its edge: none
	float x = 0.0f, y = 0.0f, next = 0.0f, ny = 0.0f;
	p.at("square:31,13", next, ny);
	p.at("square:30,13", x, y);
	const float left = x - (next - x) / 2.0f; // (a square's centre, less half a square: its left edge)
	p.ui->pointer(left + 1.0f, y, false, 0);
	p.frames(3);
	CHECK(p.drawn("1 off: heat lost to the room"));
	p.at("square:32,13", x, y);
	p.ui->pointer(x, y, false, 0);
	p.frames(3);
	CHECK(!p.drawn("1 off: heat lost to the room"));
	// journalled: a replay of it is the same lab
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	CHECK(journal.find(R"("do":"area")") != std::string::npos);
	std::string why;
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	// a reset keeps it (the screen's bench has it), and "remove" takes it away
	p.click("reset");
	p.frames(5);
	REQUIRE(p.ui->lab().view().areas.size() == 1);
	CHECK(p.ui->lab().view().areas[0].knobs.size() == 1);
	open_settings(p);
	p.click("settings:scope");
	p.frames(3);
	p.click("settings:scope:remove");
	p.frames(3);
	CHECK(p.ui->lab().view().areas.empty());
	CHECK(p.drawn("the bench"));
}

TEST_CASE("knob areas on the screen: a corner pressed and let go in place is in hand, the next press ends the area; by the keys, Enter on a square, the arrows, Enter; Esc lets the brush go (Stage 360, D30)") {
	pupil::Pupil p;
	free_lab(p);
	open_settings(p);
	p.click("settings:scope:new");
	p.frames(3);
	p.click("square:24,8");
	p.frames(3);
	CHECK(p.ui->lab().view().areas.empty()); // (in hand)
	p.click("square:26,9");
	p.frames(3);
	REQUIRE(p.ui->lab().view().areas.size() == 1);
	CHECK(p.ui->lab().view().areas[0].col == 24);
	CHECK(p.ui->lab().view().areas[0].w == 3);
	CHECK(p.ui->lab().view().areas[0].h == 2);
	// by the keys
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	open_settings(p);
	p.click("settings:scope:new");
	p.frames(3);
	p.ui->focus("square:10,20");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	p.ui->key(lab::Ui::KeyRight);
	p.ui->key(lab::Ui::KeyRight);
	p.ui->key(lab::Ui::KeyDown);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	REQUIRE(p.ui->lab().view().areas.size() == 2);
	CHECK(p.ui->lab().view().areas[1].col == 10);
	CHECK(p.ui->lab().view().areas[1].row == 20);
	CHECK(p.ui->lab().view().areas[1].w == 3);
	CHECK(p.ui->lab().view().areas[1].h == 2);
	// Esc: no area
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	open_settings(p);
	p.click("settings:scope:new");
	p.frames(3);
	p.click("square:20,20");
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	p.click("square:22,22");
	p.frames(3);
	CHECK(p.ui->lab().view().areas.size() == 2);
}

TEST_CASE("knob areas on the screen: held in a published challenge, as its knobs are (Stage 360)") {
	pupil::Pupil q;
	std::string why;
	REQUIRE_MESSAGE(q.ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(q.ui->choose("dilution", why), why);
	REQUIRE(q.ui->level().standing == lab::LevelStanding::Published);
	open_settings(q);
	q.click("settings:scope:new");
	q.frames(3);
	CHECK(q.drawn("held while this level is played as published"));
	CHECK(q.ui->lab().view().areas.empty());
	CHECK(q.ui->level().standing == lab::LevelStanding::Published);
}

TEST_CASE("knob areas on the screen: the author mode's inspector makes an area in the file, sets its knob and a preset there, and takes it away (Stage 360)") {
	using namespace authoring;
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(inspector_catalogue(), why), why);
	p.click("menu:experiments");
	p.frames(10);
	p.click("menu:author:vinegar");
	p.frames(3);
	REQUIRE(p.ui->authoring());
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	REQUIRE(on_screen(*p.ui, "inspect:bench:scope:new"));
	p.click("inspect:bench:scope:new");
	p.frames(3);
	{ // TRACE (Stage 1669, to be taken out)
		float tx = 0, ty = 0;
		const bool loc = p.ui->locate("square:22,14", tx, ty);
		std::fprintf(stderr, "TRACE author: view %g (%g, %g) square:22,14 located %d (%g, %g) past_view %d view:whole %d fit %d\n", p.ui->view().scale, p.ui->view().x, p.ui->view().y, loc ? 1 : 0, tx, ty, p.ui->past_view("square:22,14") ? 1 : 0, p.ui->locate("view:whole", tx, ty) ? 1 : 0, p.ui->locate("view:fit", tx, ty) ? 1 : 0);
		std::fprintf(stderr, "TRACE author: view:whole at (%g, %g); square:20,14 %d square:30,14 %d square:22,10 %d square:22,20 %d\n", tx, ty, p.ui->locate("square:20,14", tx, ty) ? 1 : 0, p.ui->locate("square:30,14", tx, ty) ? 1 : 0, p.ui->locate("square:22,10", tx, ty) ? 1 : 0, p.ui->locate("square:22,20", tx, ty) ? 1 : 0);
	}
	drag_squares(p, "square:22,14", "square:25,16");
	json file = json::parse(p.ui->authored_bench());
	REQUIRE(file.contains("areas"));
	CHECK(file.at("areas") == json::array({ { { "at", { 22, 14 } }, { "size", { 4, 3 } } } }));
	REQUIRE(p.ui->lab().view().areas.size() == 1);
	CHECK(p.drawn("area 1 of 1"));
	p.click("inspect:bench:knob:loss.room");
	p.frames(3);
	file = json::parse(p.ui->authored_bench());
	CHECK(file.at("areas").at(0).at("knobs") == json{ { "loss.room", false } });
	CHECK(!file.contains("knobs"));
	p.click("inspect:bench:knob:loss.room");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).at("areas").at(0).contains("knobs"));
	p.click("inspect:bench:knobs:presets");
	p.frames(3);
	p.click("inspect:bench:preset:closed");
	p.frames(3);
	CHECK(json::parse(p.ui->authored_bench()).at("areas").at(0).at("knobs").size() == 2);
	p.click("inspect:bench:scope:remove");
	p.frames(3);
	CHECK(!json::parse(p.ui->authored_bench()).contains("areas"));
	CHECK(p.ui->lab().view().areas.empty());
}
