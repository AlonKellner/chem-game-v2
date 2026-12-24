// An analytical ultracentrifuge (GAME_SPEC §13 analytical ultracentrifuge; Stage 546, T-SEP-10;
// docs/TDD_546_SCANNED_WHILE_IT_SPINS.md): its rotor's numbers (an An-60 Ti in an Optima XL-A), its sector cells, and what
// its scan reads of horse oxyhaemoglobin's boundary and of its rest, against Squire and Himmel's 1979.
#include "lab/centrifuge.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/scan.hpp"
#include "lab/spectro.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
namespace cf = lab::centrifuge;

constexpr double PI = 3.14159265358979323846, MASS = 64641.0;

json cell(const std::string &id, int col, double ml, double g_per_l) {
	json x = { { "id", id }, { "kind", "vessel" }, { "glassware", "sector_cell" }, { "volume_ml", 0.45 }, { "wall", "glass" }, { "wall_g", 1.5 }, { "at", { col, 8 } }, { "celsius", 20 },
		{ "contents", { { "water", { { "g", 0.9982 * ml } } } } } };
	if (g_per_l > 0.0) {
		x["contents"]["haemoglobin"] = { { "mol", g_per_l * ml * 1e-3 / MASS } };
	}
	return x;
}
std::unique_ptr<lab::Lab> bench(double ml, double g_per_l) {
	const json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "auc" }, { "kind", "analytical_ultracentrifuge" }, { "at", { 2, 16 } } }, cell("a", 40, ml, g_per_l), cell("b", 43, ml, 0.0) } } };
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::string refused(lab::Lab &l, const json &c) {
	std::string why;
	const std::string before = l.digest();
	CHECK_MESSAGE(!l.command(c.dump(), why), c.dump());
	CHECK(l.digest() == before);
	return why;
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
void start(lab::Lab &l, double rpm) {
	ok(l, { { "do", "load" }, { "analytical_ultracentrifuge", "auc" }, { "item", "a" } });
	ok(l, { { "do", "load" }, { "analytical_ultracentrifuge", "auc" }, { "item", "b" } });
	ok(l, { { "do", "lid" }, { "analytical_ultracentrifuge", "auc" }, { "open", false } });
	ok(l, { { "do", "spin" }, { "analytical_ultracentrifuge", "auc" }, { "rpm", rpm } });
}
void wait(lab::Lab &l, double seconds) {
	ok(l, { { "do", "wait" }, { "seconds", seconds } });
}
// y's slope against x, and where it crosses nought
std::pair<double, double> line(const std::vector<double> &x, const std::vector<double> &y) {
	double sx = 0, sy = 0, sxx = 0, sxy = 0;
	const double n = static_cast<double>(x.size());
	for (size_t i = 0; i < x.size(); ++i) {
		sx += x[i];
		sy += y[i];
		sxx += x[i] * x[i];
		sxy += x[i] * y[i];
	}
	const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
	return { slope, (sy - slope * sx) / n };
}

} // namespace

TEST_CASE("analytical ultracentrifuge: its rotor is an An-60 Ti's, its cell a sector's 0.45 mL and 14 mm (Stage 546)") {
	const cf::Rotor &r = cf::analytical();
	CHECK(r.places == 4);
	CHECK(r.most_rpm == 60000.0);
	CHECK(r.tip_m == doctest::Approx(0.072));
	const double w = 60000.0 * 2.0 * PI / 60.0;
	CHECK(w * w * 0.072 / 9.80665 == doctest::Approx(290000.0).epsilon(0.005)); // the maker's, at 72 mm
	CHECK(w * w * 0.065 / 9.80665 == doctest::Approx(262000.0).epsilon(0.005)); // and at 65 mm
	const lab::glass::Vessel *g = lab::glass::find("sector_cell", 0.45);
	REQUIRE(g != nullptr);
	// widening as a sector of the rotor does: its cross-section as its radius
	const auto area = [&](double cm) { return PI * g->radius_inside(g->floor + cm) * g->radius_inside(g->floor + cm); };
	const double low = area(0.1), high = area(1.2);
	CHECK(high / low == doctest::Approx((72.0 - 12.0) / (72.0 - 1.0)).epsilon(0.02));
	CHECK(low == doctest::Approx(2.5 * PI / 180.0 * 7.1 * 1.2).epsilon(0.03));
	CHECK(g->level(0.45) - g->floor == doctest::Approx(1.3).epsilon(0.06));
}

TEST_CASE("analytical ultracentrifuge: a scan of a still rotor reads nothing, one at speed its cell's absorbance (Stage 546)") {
	auto l = bench(0.42, 0.8);
	CHECK(item(*l, "auc").scan.a.empty());
	CHECK_FALSE(item(*l, "auc").absorbance);
	CHECK(refused(*l, { { "do", "scan" }, { "analytical_ultracentrifuge", "auc" }, { "nm", 280 } }).find("380") != std::string::npos);
	CHECK(refused(*l, { { "do", "scan" }, { "analytical_ultracentrifuge", "auc" }, { "mm", 80 } }).find("72") != std::string::npos);
	start(*l, 3000);
	wait(*l, 60);
	const lab::ItemView v = item(*l, "auc");
	REQUIRE_FALSE(v.scan.a.empty());
	REQUIRE(v.absorbance);
	// 0.8 g/L over 12 mm at 542 nm, by the table's 53292 L/mol/cm
	MESSAGE("A " << *v.absorbance << " at 65 mm, 542 nm");
	CHECK(*v.absorbance == doctest::Approx(0.8 / MASS * 53292.0 * 1.2).epsilon(0.01));
	CHECK_FALSE(v.scan.front_mm); // (no boundary yet)
	CHECK(v.scan.a.front() < 0.0); // (over the meniscus)
	ok(*l, { { "do", "scan" }, { "analytical_ultracentrifuge", "auc" }, { "nm", 560 }, { "mm", 68.5 } });
	const lab::ItemView w = item(*l, "auc");
	CHECK(w.scan.mm == 68.5);
	REQUIRE(w.absorbance);
	CHECK(*w.absorbance == doctest::Approx(*v.absorbance * 32613.2 / 53292.0).epsilon(0.01));
}

TEST_CASE("measured: haemoglobin absorbs as Prahl's table has it (Stage 546)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	const auto at = [&](double nm) {
		lab::spectro::Sample s;
		s.path_cm = 1.0;
		s.table = &table;
		s.molar = { { chem::builtin::haemoglobin, 1e-5 } };
		return lab::spectro::absorbance_at(s, lab::spectro::absorbance(s), nm) / 1e-5;
	};
	// L/mol/cm: two bands in the green and the yellow, a hollow between them, next to none in the red
	for (const auto &[nm, epsilon] : std::vector<std::pair<double, double>>{ { 416, 521880 }, { 500, 20932.8 }, { 542, 53292 }, { 560, 32613.2 }, { 576, 55540 }, { 600, 3200 } }) {
		MESSAGE(nm << " nm: " << at(nm) << ", Prahl's " << epsilon);
		CHECK(at(nm) == doctest::Approx(epsilon).epsilon(0.01));
	}
}

TEST_CASE("analytical ultracentrifuge: haemoglobin's mass from its boundary's speed and spread, read off the scan (Stage 546)") {
	auto l = bench(0.42, 0.8);
	start(*l, 60000);
	const double w = 60000.0 * 2.0 * PI / 60.0;
	std::vector<double> t, ln, over, share;
	wait(*l, 1800);
	for (int i = 0; i < 10; ++i) {
		wait(*l, 600);
		const lab::ItemView v = item(*l, "auc");
		if (!v.scan.front_mm) {
			continue;
		}
		const double s = 1800.0 + 600.0 * (i + 1);
		t.push_back(s);
		ln.push_back(std::log(*v.scan.front_mm));
		// (the field grows with the radius: it stretches the boundary as it carries it out, so its spread is taken as a share
		// of its radius: (spread / r)^2 = D / (w^2 s) (1 / r0^2 - 1 / r^2))
		const double r = *v.scan.front_mm * 0.1, wide = *v.scan.spread_mm * 0.1;
		over.push_back(-1.0 / (r * r));
		share.push_back(wide * wide / (r * r));
		// its plateau thins as the square of its radius's share: the sector widens, and the field grows, as it goes out
		const std::optional<lab::scan::Boundary> b = lab::scan::boundary(lab::scan::radii(), v.scan.a);
		REQUIRE(b);
		size_t first = 0;
		while (v.scan.a[first] < 0.0) {
			++first;
		}
		const double meniscus = lab::scan::radii()[first] - 0.05;
		CHECK(b->plateau == doctest::Approx(0.791 * (meniscus / *v.scan.front_mm) * (meniscus / *v.scan.front_mm)).epsilon(0.015));
		MESSAGE(s << " s: boundary " << *v.scan.front_mm << " mm, spread " << *v.scan.spread_mm << " mm");
	}
	REQUIRE(t.size() >= 8);
	const double svedberg = line(t, ln).first / (w * w) * 1e13;
	const double d = line(over, share).first * w * w * svedberg * 1e-13;
	const double mass = 8.314 * 293.15 * svedberg * 1e-13 / (d * 1e-4 * (1.0 - 0.750 * 0.9982)) * 1000.0;
	MESSAGE("s " << svedberg << " S, D " << d << " cm2/s, M " << mass);
	CHECK(svedberg == doctest::Approx(4.22).epsilon(0.06)); // Squire and Himmel's Table I, protein 18
	CHECK(d == doctest::Approx(6.02e-7).epsilon(0.05));
	CHECK(mass == doctest::Approx(64610.0).epsilon(0.08));
}

TEST_CASE("analytical ultracentrifuge: haemoglobin's mass from its rest at a lower speed, ln A against radius squared (Stage 546)") {
	auto l = bench(0.10, 0.4);
	start(*l, 12000);
	wait(*l, 48 * 3600.0);
	const lab::ItemView v = item(*l, "auc");
	REQUIRE_FALSE(v.scan.a.empty());
	std::vector<double> r2, ln;
	const std::vector<double> &mm = lab::scan::radii();
	for (size_t i = 0; i < mm.size(); ++i) {
		if (v.scan.a[i] > 0.02) {
			r2.push_back(mm[i] * mm[i] * 1e-2);
			ln.push_back(std::log(v.scan.a[i]));
		}
	}
	REQUIRE(r2.size() > 15);
	const double w = 12000.0 * 2.0 * PI / 60.0;
	const double mass = 2.0 * 8.314 * 293.15 * line(r2, ln).first * 1e4 / (w * w * (1.0 - 0.750 * 0.9982)) * 1000.0;
	MESSAGE("M " << mass << " over " << r2.size() << " radii");
	CHECK(mass == doctest::Approx(64610.0).epsilon(0.03));
}

TEST_CASE("analytical ultracentrifuge: saved and opened in the middle of a run, it goes on bit for bit (Stage 546)") {
	auto l = bench(0.42, 0.8);
	start(*l, 60000);
	wait(*l, 3600);
	ok(*l, { { "do", "scan" }, { "analytical_ultracentrifuge", "auc" }, { "mm", 63.2 } });
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "auc").scan.a == item(*l, "auc").scan.a);
	CHECK(item(*again, "auc").scan.mm == 63.2);
	wait(*l, 1800);
	wait(*again, 1800);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "auc").scan.a == item(*l, "auc").scan.a);
}

TEST_CASE("analytical ultracentrifuge: a save from before Stage 1041, its 512-part front with it, opens and goes on, its front the layer's profile (Stage 1041)") {
	auto l = bench(0.42, 0.8);
	start(*l, 60000);
	wait(*l, 3600);
	json saved = json::parse(l->save());
	CHECK_FALSE(saved.contains("fronts"));
	// Stage 546's form: [top, species, 512 shares' bits]
	saved["fronts"] = json::array({ json::array({ 0, static_cast<int>(chem::builtin::haemoglobin.index), json::array() }) });
	std::string why;
	auto again = lab::Lab::load(saved.dump(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	wait(*again, 1800);
	ok(*again, { { "do", "scan" }, { "analytical_ultracentrifuge", "auc" }, { "mm", 63.2 } });
	CHECK(item(*again, "auc").scan.a.size() > 0);
}

TEST_CASE("analytical ultracentrifuge: out of the rotor, its cell shows the boundary: clear over red, its whole amount kept (Stage 546)") {
	auto l = bench(0.42, 0.8);
	start(*l, 60000);
	wait(*l, 5400);
	CHECK(item(*l, "auc").scan.seen.size() == (lab::scan::radii().size() + lab::scan::SEEN_EVERY - 1) / lab::scan::SEEN_EVERY);
	ok(*l, { { "do", "stop" }, { "analytical_ultracentrifuge", "auc" } });
	wait(*l, 240);
	ok(*l, { { "do", "lid" }, { "analytical_ultracentrifuge", "auc" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "analytical_ultracentrifuge", "auc" }, { "item", "a" } });
	const lab::ItemView v = item(*l, "a");
	REQUIRE(v.layers.size() > 4);
	const auto held = [](const std::vector<lab::SubstanceView> &contents) {
		double mol = 0.0;
		for (const lab::SubstanceView &s : contents) {
			mol += s.species == "haemoglobin" ? s.mol : 0.0;
		}
		return mol;
	};
	double all = 0.0, ml = 0.0;
	for (const lab::LayerView &x : v.layers) {
		all += held(x.contents);
		ml += x.liquid_ml;
		MESSAGE(x.liquid_ml << " mL, " << held(x.contents) * 64641.0 / std::max(x.liquid_ml, 1e-12) * 1e3 << " g/L");
	}
	CHECK(all == doctest::Approx(held(v.contents)).epsilon(1e-9));
	CHECK(ml == doctest::Approx(v.liquid_ml).epsilon(1e-9));
	// its plateau the scan's: 0.8 g/L thinned as the square of the radii's ratio
	const lab::LayerView &flat = v.layers[v.layers.size() - 3];
	CHECK(held(flat.contents) * 64641.0 / flat.liquid_ml * 1e3 == doctest::Approx(0.68).epsilon(0.03));
	const lab::LayerView &top = v.layers.front().liquid_ml > 0.0 ? v.layers.front() : v.layers[1];
	CHECK(held(top.contents) * 64641.0 / top.liquid_ml * 1e3 < 0.02);
}

TEST_CASE("analytical ultracentrifuge: read exactly, a boundary's speed is the kernel's own s and its spread's growth its own D: the series' middle is its height's, not its volume's, in a sector's one cell (Stage 1041)") {
	// (the kernel's own: D 6.02e-7 cm2/s at 20 C, times haemoglobin's thermodynamic factor 1.0006 (its volume's share);
	// s = D M (1 - v rho) / RT with the kernel's water at 0.9971 g/mL: 4.024 S. Read with a middle by volume, a quarter
	// of a millimetre under the height's, the front left its meniscus 0.4 % fast: 4.042)
	auto l = bench(0.41924, 0.8);
	ok(*l, json{ { "do", "knob" }, { "id", "reading.resolution" }, { "on", false } });
	start(*l, 60000);
	const double w2 = 3.94784e7;
	std::vector<double> t, ln, over, share;
	for (double now = 30.0; now < 20000.0; now += 30.0) {
		wait(*l, 30.0);
		const lab::ItemView v = item(*l, "auc");
		if (!v.scan.front_mm || *v.scan.front_mm < 61.5) {
			continue;
		}
		if (*v.scan.front_mm > 67.0) {
			break;
		}
		const double r = *v.scan.front_mm, wide = *v.scan.spread_mm;
		t.push_back(now);
		ln.push_back(std::log(r));
		over.push_back(-1.0 / (r * r));
		share.push_back(wide * wide / (r * r));
	}
	REQUIRE(t.size() > 100);
	const double slope = line(t, ln).first, s = slope / w2 * 1e13, d = line(over, share).first * slope * 1e-6 * 1e11;
	MESSAGE(t.size() << " scans: s " << s << " S, D " << d << " 1e-7 cm2/s");
	CHECK(s == doctest::Approx(4.0243).epsilon(0.0015));
	CHECK(d == doctest::Approx(6.0236).epsilon(0.005));
}
