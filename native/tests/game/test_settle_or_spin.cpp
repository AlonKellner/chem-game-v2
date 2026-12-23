// Settle or spin (Stage 474, T-SEP-4; docs/TDD_474_COLUMN_READ_BY_HEIGHT.md §3): copper hydroxide brought out in two
// centrifuge tubes, one spun, one left standing; the liquid over each read by a density meter and a refractometer.
#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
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
double mol(const lab::ItemView &v, const std::string &species) {
	double n = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		n += !s.wall && s.species == species ? s.mol : 0.0;
	}
	return n;
}
std::string tube(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [)" + std::to_string(col) +
		R"(, 22], "contents": )" + contents + "}";
}
std::string beaker(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [)" + std::to_string(col) +
		R"(, 22], "contents": )" + contents + "}";
}
const std::string COPPER = R"({"water": {"g": 10}, "copper_sulfate_aq": {"mol": 0.002}})";
const std::string BASE = R"({"water": {"g": 4.5}, "sodium_hydroxide_aq": {"mol": 0.0045}})";

std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments", "items": [)"
		   R"({"id": "spinner", "kind": "centrifuge", "at": [4, 20]}, {"id": "meter", "kind": "density_meter", "at": [44, 22]}, {"id": "refractometer", "kind": "refractometer", "at": [48, 22]}, )" +
		tube("standing", 20, COPPER) + ", " + tube("spun", 22, COPPER) + ", " + tube("balance", 24, R"({"water": {"g": 14.6}})") + ", " + beaker("base_a", 28, BASE) + ", " +
		beaker("base_b", 32, BASE) + "]}";
}

} // namespace

TEST_CASE("settle or spin: copper hydroxide spun for a minute leaves clear liquid over it, the liquid over the one left standing still cloudy and denser by its solid; both clear liquids' index the same (Stage 474)") {
	auto l = open(bench());
	ok(*l, json{ { "do", "pour" }, { "from", "base_a" }, { "to", "standing" }, { "all", true } });
	ok(*l, json{ { "do", "pour" }, { "from", "base_b" }, { "to", "spun" }, { "all", true } });
	ok(*l, json{ { "do", "wait" }, { "seconds", 5.0 } });
	REQUIRE(item(*l, "standing").suspended > 0.5);
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "spun" } });
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "balance" } });
	CHECK(item(*l, "balance").held_at == 4); // (no place named: opposite tube B, where it balances it)
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, json{ { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 }, { "seconds", 60 } });
	// how the one left standing clears, as the other spins: its suspended share by the minute
	for (int k = 1; k <= 2; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 50.0 } });
		MESSAGE("at " << 5 + 50 * k << " s: standing " << item(*l, "standing").suspended << " suspended, spun " << item(*l, "spun").suspended);
	}
	REQUIRE(!item(*l, "spinner").spin.turning);
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, json{ { "do", "unload" }, { "centrifuge", "spinner" }, { "place", 1 } });
	ok(*l, json{ { "do", "unload" }, { "centrifuge", "spinner" }, { "place", 4 } });
	// the liquid over each, by the density meter and the refractometer
	auto read = [&](const std::string &from, double &g_cm3, double &nd) {
		auto c = l->copy();
		ok(*c, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", from } });
		ok(*c, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", from } });
		ok(*c, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", from } });
		const lab::ItemView m = item(*c, "meter"), r = item(*c, "refractometer");
		REQUIRE(m.sample.g_cm3);
		REQUIRE(r.sample.nd);
		g_cm3 = *m.sample.g_cm3;
		nd = *r.sample.nd;
	};
	double rho_standing = 0, nd_standing = 0, rho_spun = 0, nd_spun = 0;
	read("standing", rho_standing, nd_standing);
	read("spun", rho_spun, nd_spun);
	MESSAGE("over the standing one: " << rho_standing << " g/cm3, nD " << nd_standing << "; over the spun one: " << rho_spun << " g/cm3, nD " << nd_spun);
	CHECK(item(*l, "spun").suspended < 0.01);
	CHECK(rho_standing > rho_spun + 2.0e-3); // (twice the meter's accuracy)
	CHECK(std::fabs(nd_standing - nd_spun) <= 4.0e-4);
	// and later, left long enough, the standing one clears too
	for (int k = 0; k < 6; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 600.0 } });
		MESSAGE("at " << 115 + 600 * (k + 1) << " s: standing " << item(*l, "standing").suspended << " suspended");
	}
}

TEST_CASE("settle or spin: by hand at a person's pace on its own bench: base poured into both tubes, one spun against its balance, each tube carried onto the density meter and the refractometer, the prism wiped (Stage 474)") {
	std::string why;
	const std::string text = [] {
		std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/settle_or_spin.json");
		return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	}();
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what); };
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 30.0);
		}
	};
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 30.0);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		frames(10); // (a third of a second between a person's clicks)
	};
	std::string said; // what the screen said as it was put down
	// a click to pick it up, frames while it is carried, a click to put it down (a right-click onto a vessel: what to pour)
	const auto carry = [&](const std::string &what, const std::string &to, bool right = false) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(what, x0, y0);
		at(to, x1, y1);
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		for (int k = 1; k <= 20; ++k) {
			const float s = static_cast<float>(k) / 20.0f;
			ui->pointer(x0 + s * (x1 - x0), y0 + s * (y1 - y0), false);
			ui->frame(1.0 / 30.0);
		}
		const int mods = right ? lab::Ui::ModRight : 0;
		ui->pointer(x1, y1, false, mods);
		ui->pointer(x1, y1, true, mods);
		ui->pointer(x1, y1, false, mods);
		said = ui->message();
		frames(10);
	};
	const lab::Lab &l = ui->lab();
	carry("item:base_a", "item:standing", true);
	click("panel:pour");
	carry("item:base_b", "item:spun", true);
	click("panel:pour");
	frames(60);
	CHECK(mol(item(l, "standing"), "copper_hydroxide") > 0.0015);
	CHECK(mol(item(l, "spun"), "copper_hydroxide") > 0.0015);
	carry("item:spun", "item:centrifuge");
	carry("item:balance", "item:centrifuge");
	CHECK(item(l, "spun").place == "held");
	CHECK(item(l, "balance").held_at == item(l, "spun").held_at + 3); // (opposite it)
	click("item:centrifuge");
	click("lid:centrifuge");
	click("rpm:centrifuge:-");
	click("rpm:centrifuge:-");
	click("timer:centrifuge:+");
	click("spin:centrifuge");
	click("item:centrifuge"); // (a click took it up with its controls: another sets it back on its place)
	const lab::ItemView started = item(l, "centrifuge");
	CHECK(started.spin.turning);
	CHECK(started.spin.set_rpm == 3000.0);
	CHECK(started.spin.imbalance_g < 2.0);
	std::string w;
	REQUIRE(ui->lab().command(R"({"do": "wait", "seconds": 90})", w));
	CHECK_FALSE(item(l, "centrifuge").spin.turning);
	click("item:centrifuge");
	click("lid:centrifuge");
	click("unload:centrifuge");
	click("unload:centrifuge");
	click("item:centrifuge");
	CHECK(item(l, "spun").place == "bench");
	// the density meter: tube B, then tube A (B's sample pushed out first)
	carry("item:spun", "item:meter");
	const lab::ItemView b = item(l, "meter");
	INFO("said: " << said);
	REQUIRE(b.sample.g_cm3);
	carry("item:standing", "item:meter");
	const lab::ItemView a = item(l, "meter");
	REQUIRE(a.sample.g_cm3);
	MESSAGE("by hand: over tube B " << *b.sample.g_cm3 << " g/cm3, over tube A " << *a.sample.g_cm3);
	CHECK(*a.sample.g_cm3 > *b.sample.g_cm3 + 2.0e-3);
	// the refractometer: tube B's drops, wiped, tube A's
	carry("item:spun", "item:refractometer");
	const std::optional<double> nd_b = item(l, "refractometer").sample.nd;
	REQUIRE(nd_b);
	click("item:refractometer");
	click("wipe:refractometer");
	click("item:refractometer");
	CHECK(item(l, "refractometer").sample.ml == 0.0);
	carry("item:standing", "item:refractometer");
	const std::optional<double> nd_a = item(l, "refractometer").sample.nd;
	REQUIRE(nd_a);
	CHECK(std::fabs(*nd_a - *nd_b) <= 4.0e-4);
}
