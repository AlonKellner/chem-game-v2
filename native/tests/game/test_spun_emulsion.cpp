// An emulsion spun (GAME_SPEC §6 Drops, §13 the centrifuge; Stage 581, docs/TDD_581_EMULSION_SPUN.md): a shaken tube of oil
// and water clears in the field its rotor gives, as it would at 1 g, the sooner the stronger.
#include "chem/world.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

// a capped 15 mL centrifuge tube of 8 g of water and 3 g of cyclohexane
std::string tube(const std::string &id, int col) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [)" + std::to_string(col) +
		R"(, 8], "contents": {"water": {"g": 8}, "cyclohexane": {"g": 3}}})";
}
std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "items": [{"id": "spinner", "kind": "centrifuge", "at": [1, 7]}, )" +
		tube("a", 14) + ", " + tube("b", 16) +
		R"(, {"id": "balance", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [18, 8], "contents": {"water": {"g": 11}}}]})";
}
std::unique_ptr<lab::Lab> open() {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(std::llround(seconds * chem::TICKS_PER_SECOND), why), why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

} // namespace

TEST_CASE("an emulsion spun: two capped tubes shaken alike, the one spun at 3000 rpm clears many times sooner than the one standing (Stage 581)") {
	auto l = open();
	for (const char *id : { "a", "b" }) {
		ok(*l, { { "do", "cap" }, { "item", id }, { "to", 0 } });
		ok(*l, { { "do", "shake" }, { "vessel", id } });
	}
	run(*l, 6.0);
	for (const char *id : { "a", "b" }) {
		ok(*l, { { "do", "shake" }, { "vessel", id }, { "on", false } });
	}
	REQUIRE(item(*l, "a").drops);
	REQUIRE(item(*l, "b").drops);
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "balance" } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 } });
	double spun = -1.0, standing = -1.0;
	for (double s = 0.0; s < 900.0 && (spun < 0.0 || standing < 0.0); s += 0.25) {
		run(*l, 0.25);
		spun = spun < 0.0 && !item(*l, "a").drops ? s + 0.25 : spun;
		standing = standing < 0.0 && !item(*l, "b").drops ? s + 0.25 : standing;
	}
	MESSAGE("spun at 3000 rpm: clear after " << spun << " s; standing: " << standing << " s; rcf " << item(*l, "spinner").spin.rcf);
	CHECK(spun > 0.0);
	CHECK(standing > 0.0);
	CHECK(spun * 5.0 < standing);
}

TEST_CASE("the S key on one stoppered tube, then on another while the first's shake still runs: the second is shaken at once and the first let be, with no frame between (a tutorial's clock stands until it is shaken) (Stage 581)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/emulsion.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const auto press = [&](const std::string &what, int mods) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, false, mods);
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
	};
	const auto shaken = [&](const std::string &id) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == id) {
				return v.shaken_w_kg > 0.0;
			}
		}
		FAIL("no item " << id);
		return false;
	};
	for (const char *id : { "tube_a", "tube_b" }) {
		press(std::string("item:") + id, lab::Ui::ModRight);
		press(std::string("screw:") + id, 0);
	}
	float bx0 = 0, by0 = 0;
	REQUIRE(reach::locate(*ui, "item:tube_b", bx0, by0));
	press("item:tube_a", lab::Ui::ModRight);
	{ // PROBE1191
		float px = 0, py = 0;
		MESSAGE("PROBE1191 tube_b at " << bx0 << "," << by0 << " named there now: " << ui->name_at(bx0, by0) << " locate " << reach::locate(*ui, "item:tube_b", px, py));
		for (float dy = -60; dy <= 60; dy += 20) {
			MESSAGE("PROBE1191   dy " << dy << ": " << ui->name_at(bx0, by0 + dy));
		}
	}
	for (int k = 0; k < 6; ++k) {
		ui->key(lab::Ui::KeyText, 's');
	}
	CHECK(shaken("tube_a"));
	press("item:tube_b", lab::Ui::ModRight);
	ui->key(lab::Ui::KeyText, 's');
	CHECK(shaken("tube_b"));
	CHECK_FALSE(shaken("tube_a"));
}
