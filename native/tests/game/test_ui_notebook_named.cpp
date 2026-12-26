// (Stage 1462, Playtest writing Stage 1438's scripts, GAME_SPEC §13.18) the notebook's buttons are told by the words painted
// on them: the buttons that log the last reading every 1, 5 and 30 s and the one that stops it were told "button (no
// name)" to whoever plays by a reader, the keyboard or by hand; and "submit" and "merge", names with no place (left since
// Stage 234), were told at 6,6 where nothing is painted
#include "lab/a11y_gaps.hpp"
#include "lab/hand_player.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>
#include <memory>
#include <string>

namespace {

std::string middle(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, name, x, y), "not on the screen: " << name);
	return std::to_string(static_cast<int>(x)) + "," + std::to_string(static_cast<int>(y));
}

// (Stage 779) the notebook in the clock's menu: the hand rests on its pill first, as a person's does, then goes to it
void open_notebook(lab::HandPlayer &p) {
	p.act("move " + middle(p.ui(), "booknote:clock") + " in 0.4");
	p.act("wait 0.4");
	p.act("move " + middle(p.ui(), "notebook") + " in 0.5");
	p.act("click");
}

} // namespace

TEST_CASE("notebook: at a person's pace, opened with a reading recorded, every button of it is told by its painted words (Stage 1462)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "record", "item": "flask", "what": "celsius"})", why), why);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	lab::HandPlayer p(std::move(ui), lab::TextLimits{}, "test");
	open_notebook(p);
	p.act("wait 0.5");
	int buttons = 0;
	for (const lab::a11y::Element &e : p.ui().elements()) {
		if (e.name.rfind("notebook:", 0) != 0 || e.role != lab::a11y::Role::Button) {
			continue;
		}
		CAPTURE(e.name);
		CAPTURE(e.label);
		CHECK(lab::a11y::named(e));
		++buttons;
	}
	CHECK(buttons > 4);
	for (const lab::a11y::Element &e : p.ui().elements()) { // (and no name told where nothing is painted: submit and merge had no place, told at 6,6)
		CHECK_MESSAGE(e.name != "notebook:submit", "told at " << e.x << "," << e.y);
		CHECK_MESSAGE(e.name != "notebook:merge", "told at " << e.x << "," << e.y);
	}
	const std::string told = p.act("move " + middle(p.ui(), "notebook:log:5") + " in 0.5");
	INFO(told);
	CHECK(told.find("\"5 s\"") != std::string::npos);
}

// (Stage 1462, Playtest on stage-1438: fizz freshly opened, the notebook opened by hand, four "button (no name)" where the
// log's buttons stand once a reading is recorded) with no reading, they are drawn nowhere and told nowhere
TEST_CASE("notebook: at a person's pace, opened with no reading recorded, tells no button that is not drawn (Stage 1462)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::HandPlayer p(std::move(ui), lab::TextLimits{}, "test");
	p.act("move " + middle(p.ui(), "booknote:clock") + " in 0.4"); // (Stage 779) its pill first
	p.act("wait 0.4");
	p.act("move " + middle(p.ui(), "notebook") + " in 0.5");
	const std::string told = p.act("click");
	INFO(told);
	CHECK(told.find("(no name)") == std::string::npos);
	p.act("wait 0.5");
	for (const lab::a11y::Element &e : p.ui().elements()) {
		CAPTURE(e.name);
		CHECK(e.name.rfind("notebook:log:", 0) != 0);
		CHECK(e.name != "notebook:unlog");
		if (e.name.rfind("notebook:", 0) == 0 && e.role == lab::a11y::Role::Button) {
			CHECK(lab::a11y::named(e));
		}
	}
}
