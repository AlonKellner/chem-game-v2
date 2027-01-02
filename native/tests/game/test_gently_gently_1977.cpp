// (Stage 1977, docs/TDD_1977_GENTLY_GENTLY.md) puzzle 19b: salt water, fresh water and oil laid in one glass, the two waters
// unmixed, told by where a bead rests.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/gently_gently.json";
const std::map<std::string, double> ML = { { "salt", 26.0 }, { "fresh", 29.5 }, { "oil", 18.5 } };

struct Pour {
	std::string from;
	bool gentle = true;
};

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }
std::unique_ptr<lab::Lab> played(const std::vector<Pour> &pours) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const Pour &p : pours) {
		must(*l, { { "do", "pour" }, { "from", p.from }, { "to", "glass" }, { "ml", ML.at(p.from) }, { "gentle", p.gentle } });
		wait(*l, 10);
	}
	wait(*l, 75);
	return l;
}
double bead(const lab::Lab &l) {
	for (const lab::ItemView &v : l.view().items) {
		for (const lab::SubstanceView &s : v.contents) {
			if (v.id == "glass" && s.species == "nylon_66") {
				return s.rests_ml;
			}
		}
	}
	FAIL("no bead");
	return 0.0;
}
bool won(const lab::Lab &l) {
	const auto goals = l.view().goals;
	REQUIRE(goals.size() == 2); // (all three in, and the bead)
	return goals[0].met && goals[1].met;
}
bool told(const lab::Lab &l) {
	for (const auto &s : l.view().spoils) {
		if (s.spoilt) {
			return true;
		}
	}
	return false;
}

// the puzzle on the screen, played by the mouse, half a second and more between two things done
struct Hand {
	std::unique_ptr<lab::Ui> ui;
	Hand() {
		std::string why;
		ui = lab::Ui::open(pupil::read(BENCH), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(30);
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60);
		}
	}
	void click(const std::string &what, int mods = 0) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what);
		ui->pointer(x, y, false, mods);
		frames(6);
		ui->pointer(x, y, true, mods);
		frames(3);
		ui->pointer(x, y, false, mods);
		frames(30);
	}
	// all of a cup, by the pour panel over the glass
	void pour(const std::string &cup, bool gently) {
		click("item:" + cup);
		click("item:glass", lab::Ui::ModRight);
		click("panel:slider@1.0");
		click(gently ? "panel:gentle" : "panel:pour");
		frames(120);
		ui->key(lab::Ui::KeyEscape); // (the cup in hand, put back)
		frames(60);
	}
};

} // namespace

TEST_CASE("gently: the salt water before the water, each laid gently, wins, the oil first, second or last; and stands an hour (Stage 1977)") {
	for (const std::vector<Pour> &way : std::vector<std::vector<Pour>>{ { { "salt" }, { "fresh" }, { "oil" } }, { { "salt" }, { "oil" }, { "fresh" } }, { { "oil" }, { "salt" }, { "fresh" } }, { { "salt", false }, { "fresh" }, { "oil" } } }) {
		auto l = played(way);
		MESSAGE(way[0].from, way[0].gentle ? std::string() : std::string(" (plain)"), ", ", way[1].from, ", ", way[2].from, ": the bead at ", bead(*l), " mL");
		CHECK(won(*l));
		CHECK(!told(*l));
	}
	auto l = played({ { "salt" }, { "fresh" }, { "oil" } });
	wait(*l, 3600);
	CHECK(bead(*l) > 27.0);
	CHECK(won(*l));
}

TEST_CASE("gently: poured plainly, or the water before the salt water, the bead hangs too low, and the card says that they are mixed (Stage 1977)") {
	for (const std::vector<Pour> &way : std::vector<std::vector<Pour>>{ { { "salt", false }, { "fresh", false }, { "oil", false } }, { { "fresh", false }, { "salt", false }, { "oil", false } }, { { "fresh" }, { "salt" }, { "oil" } }, { { "fresh" }, { "oil" }, { "salt" } }, { { "salt" }, { "fresh", false }, { "oil" } }, { { "salt" }, { "fresh" }, { "oil", false } } }) {
		auto l = played(way);
		MESSAGE(way[0].from, ", ", way[1].from, way[1].gentle ? std::string() : std::string(" (plain)"), ", ", way[2].from, way[2].gentle ? std::string() : std::string(" (plain)"), ": the bead at ", bead(*l), " mL");
		CHECK(!won(*l));
		CHECK(told(*l));
	}
}

TEST_CASE("gently: without the fresh water, or without the oil, the bead's place alone does not win (Stage 1977)") {
	CHECK(!won(*played({ { "salt" }, { "oil" } })));
	CHECK(!won(*played({ { "salt" }, { "fresh" } })));
	const auto l = played({ { "salt" } }); // (the bead at its place: the other goal says what is missing)
	CHECK(bead(*l) > 25.0);
	CHECK(!l->view().goals[0].met);
	CHECK(!l->view().goals[1].met);
}

TEST_CASE("gently: on the screen, by the mouse: the pour panel's \"pour gently\" for the water and the oil wins, its \"pour\" does not (Stage 1977)") {
	for (const bool gently : { true, false }) {
		Hand h;
		h.pour("salt", gently);
		h.pour("fresh", gently);
		h.pour("oil", gently);
		h.frames(75 * 60);
		MESSAGE(std::string(gently ? "gently" : "plainly"), ": the bead at ", bead(h.ui->lab()), " mL");
		CHECK(won(h.ui->lab()) == gently);
		CHECK(told(h.ui->lab()) == !gently);
	}
}
