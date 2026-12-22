// A spirit burner carried onto a vessel with the right button (GAME_SPEC §13; Stage 783): the vessel-on-vessel panel
// with "stand it in" and "heat"; its plain drop heats, as before.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// a vessel of `glassware` and a spirit burner beside it
std::unique_ptr<lab::Ui> candle_screen(const char *glassware, int volume_ml) {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)"
		R"({"id": "catch", "kind": "vessel", "glassware": ")" + std::string(glassware) + R"(", "volume_ml": )" + std::to_string(volume_ml) + R"(, "wall": "glass", "wall_g": 180, "at": [30, 22]},)"
		R"({"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

lab::ItemView of(lab::Ui &ui, const char *id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

void click(lab::Ui &ui, const std::string &what, int mods = 0) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false, mods);
	ui.pointer(x, y, true, mods);
	ui.pointer(x, y, false, mods);
}

// the burner picked up, and put down on the beaker
void carry(lab::Ui &ui, int mods) {
	click(ui, "item:lamp");
	click(ui, "item:catch", mods);
}

} // namespace

TEST_CASE("a candle on the screen: a spirit burner right-dropped on a beaker opens the panel, and stands in it (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, lab::Ui::ModRight);
	float x = 0, y = 0;
	CHECK(ui->locate("panel:heat", x, y));
	CHECK_FALSE(ui->locate("panel:pour", x, y));
	CHECK_FALSE(ui->locate("panel:invert", x, y));
	CHECK_FALSE(ui->locate("panel:amount", x, y));
	CHECK(of(*ui, "lamp").place == "bench");
	click(*ui, "panel:stand");
	CHECK(of(*ui, "lamp").place == "in");
	CHECK(of(*ui, "lamp").stands_in == "catch");
	CHECK_FALSE(ui->locate("panel:cancel", x, y));
}

TEST_CASE("a candle on the screen: the panel's heat puts the burner under the beaker (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, lab::Ui::ModRight);
	click(*ui, "panel:heat");
	CHECK(of(*ui, "lamp").place == "under");
}

TEST_CASE("a candle on the screen: a burner's plain drop on a beaker heats it, with no panel (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, 0);
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("panel:stand", x, y));
	CHECK(of(*ui, "lamp").place == "under");
}

TEST_CASE("a candle on the screen: a burner that does not fit is told why, the panel left open (Stage 783)") {
	auto ui = candle_screen("test_tube", 18);
	carry(*ui, lab::Ui::ModRight);
	click(*ui, "panel:stand");
	CHECK(of(*ui, "lamp").place == "bench");
	float x = 0, y = 0;
	CHECK(ui->locate("panel:stand", x, y));
	CHECK_MESSAGE(ui->message().find("does not fit") != std::string::npos, ui->message());
}
