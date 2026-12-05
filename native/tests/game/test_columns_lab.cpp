// Columns of mercury (GAME_SPEC §13, Columns of mercury; Stage 102): glass tubing laid holding a liquid, an end
// closed; a Torricelli barometer, alone, in a room at 70 kPa and under a bell jar; U-tube manometers open and closed.
#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <memory>
#include <string>

using lab::ItemView;
using lab::TubingView;

namespace {

constexpr double G = 9.80665;

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

ItemView item(lab::Lab &l, const std::string &id) {
	for (const ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return ItemView{};
}

TubingView tubing_of(lab::Lab &l, const std::string &id) {
	for (const TubingView &t : l.view().tubings) {
		if (t.id == id) {
			return t;
		}
	}
	FAIL("no tubing " << id);
	return TubingView{};
}

// a bench of `rows` rows (a square 3.4 cm) at 20 C, at `kpa` (none: one atmosphere)
std::string bench(int rows, const std::string &kpa, const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, )" + std::to_string(rows) + R"(], "room": {"celsius": 20, "air_mol": 1000)" +
			(kpa.empty() ? std::string() : ", \"kpa\": " + kpa) + R"(}, "items": [)" + items + "]}";
}

// a dish of mercury: a 50 mL beaker holding 400 g, standing in the lowest rows at column 12
std::string dish(int rows) {
	return R"({"id": "dish", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 25, "at": [12, )" + std::to_string(rows - 6) +
			R"(], "contents": {"mercury": {"g": 400.0}}})";
}

// where a vessel's middle and its inside floor stand on the bench's plane, cm
double middle_cm(const ItemView &v) {
	return (static_cast<double>(v.col) + 0.5 * static_cast<double>(v.w)) * lab::glass::square_cm();
}
double floor_cm(const ItemView &v, int rows) {
	const lab::glass::Vessel *g = lab::glass::find(v.glassware, v.nominal_ml);
	REQUIRE(g != nullptr);
	return static_cast<double>(rows - (v.row + v.h)) * lab::glass::square_cm() + g->floor;
}

// mercury's column over its dish at `pa` and 20 C, by the model's own density and wetting: (P - p_void) / (rho g), less
// its depression in a bore of `bore` m, 4 |sigma cos theta| / (rho g D) (its void's vapour, 0.16 Pa, is nothing here)
double column_mm(double pa, double bore) {
	const chem::SpeciesTable &table = chem::builtin_species();
	const chem::SpeciesDef &hg = table.species(chem::builtin::mercury);
	const double rho = chem::liquid_density_at(table, hg.liquid, 293.15), wet = std::fabs(chem::liquid_wetting(table, hg.liquid, 293.15));
	return 1000.0 * (pa / (rho * G) - 4.0 * wet / (rho * G * bore));
}

// a barometer's tubing: from 1 cm over the dish's floor straight up 90 cm, of a 5 mm bore, full of mercury, closed at
// its top
std::string barometer(double x, double foot) {
	return R"({"do": "tubing", "id": "tube", "bore_mm": 5, "path": [[)" + std::to_string(x) + ", " + std::to_string(foot) + "], [" + std::to_string(x) + ", " +
			std::to_string(foot + 90.0) + R"(]], "fill": [{"species": "mercury", "from_cm": 0, "to_cm": 90}], "closed": ["b"]})";
}

} // namespace

TEST_CASE("columns: a tubing laid holding a liquid holds it where it was asked, the rest air, an end closed joined to nothing; a fill out of the tubing, overlapping or not a liquid, or an end that is not a or b, is refused (Stage 102)") {
	auto l = open(bench(15, "", dish(15)));
	const ItemView d = item(*l, "dish");
	const double x = middle_cm(d) + 8.0;
	ok(*l, R"({"do": "tubing", "id": "u", "bore_mm": 5, "path": [[)" + std::to_string(x) + R"(, 30], [)" + std::to_string(x) + R"(, 5], [)" + std::to_string(x + 6.0) +
					R"(, 5], [)" + std::to_string(x + 6.0) + R"(, 30]], "fill": [{"species": "mercury", "from_cm": 15, "to_cm": 41}], "closed": ["a"]})");
	const TubingView t = tubing_of(*l, "u");
	double mercury_ml = 0.0;
	for (const TubingView::Slug &s : t.slugs) {
		mercury_ml += s.liquid ? s.ml : 0.0;
	}
	MESSAGE(t.slugs.size() << " slugs, " << mercury_ml << " mL of liquid, " << t.length_cm << " cm long");
	CHECK(mercury_ml == doctest::Approx(26.0 * 0.25 * 3.14159265358979323846 * 0.5 * 0.5).epsilon(0.02));
	CHECK(t.a.item < 0);
	CHECK(t.b.item < 0);
	CHECK(l->view().conserved);
	std::string why;
	for (const char *wrong : { R"([{"species": "mercury", "from_cm": 40, "to_cm": 90}])", R"([{"species": "mercury", "from_cm": 5, "to_cm": 15}, {"species": "water", "from_cm": 10, "to_cm": 20}])",
				 R"([{"species": "nitrogen", "from_cm": 5, "to_cm": 15}])" }) {
		CHECK_FALSE(l->command(R"({"do": "tubing", "id": "v", "path": [[50, 30], [50, 10]], "fill": )" + std::string(wrong) + "}", why));
		MESSAGE(why);
	}
	CHECK_FALSE(l->command(R"({"do": "tubing", "id": "v", "path": [[50, 30], [50, 10]], "closed": ["c"]})", why));
}

TEST_CASE("columns: a Torricelli barometer, a tube of mercury 90 cm tall closed at its top, its foot in a dish of it, falls to stand the room's pressure over its weight under its void: 760.8 mm at 20 C in a 5 mm bore (by mercury's density there, less its depression); saved and loaded, the same; every invariant on every step (Stage 102)") {
	constexpr int ROWS = 32;
	auto l = open(bench(ROWS, "", dish(ROWS)));
	l->set_checking(true);
	const ItemView d = item(*l, "dish");
	ok(*l, barometer(middle_cm(d), floor_cm(d, ROWS) + 1.0));
	CHECK(tubing_of(*l, "tube").a.item >= 0); // (its foot in the dish)
	ok(*l, R"({"do":"wait","seconds":30})");
	const TubingView t = tubing_of(*l, "tube");
	REQUIRE(t.dips);
	const double told = column_mm(101325.0, 0.005);
	MESSAGE("the column " << 10.0 * t.rise_cm << " mm over the dish; told " << told << " mm; " << t.slugs.size() << " slugs");
	CHECK(10.0 * t.rise_cm == doctest::Approx(told).epsilon(1e-3));
	CHECK_FALSE(l->failed());
	CHECK(l->view().conserved);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do":"wait","seconds":5})");
	ok(*again, R"({"do":"wait","seconds":5})");
	CHECK(again->digest() == l->digest());
}

TEST_CASE("columns: in a room at 70 kPa the barometer stands 525 mm, the room's pressure over its weight (the mountain's laboratory) (Stage 102)") {
	constexpr int ROWS = 32;
	auto l = open(bench(ROWS, "70", dish(ROWS)));
	const ItemView d = item(*l, "dish");
	ok(*l, barometer(middle_cm(d), floor_cm(d, ROWS) + 1.0));
	ok(*l, R"({"do":"wait","seconds":30})");
	const double told = column_mm(70000.0, 0.005);
	MESSAGE("at 70 kPa the column " << 10.0 * tubing_of(*l, "tube").rise_cm << " mm; told " << told << " mm");
	CHECK(10.0 * tubing_of(*l, "tube").rise_cm == doctest::Approx(told).epsilon(1e-3));
}

TEST_CASE("columns: the dish stood under a bell jar and the barometer laid down through its neck: its foot in the dish, the column falls as the jar is pumped down, stands the jar's pressure, and climbs back as air is let in (Stage 102)") {
	constexpr int ROWS = 40;
	const std::string jar = R"({"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [3, )" + std::to_string(ROWS - 8) + "]}";
	auto l = open(bench(ROWS, "", jar + ", " + dish(ROWS)));
	ok(*l, R"({"do":"stand","item":"dish","in":"jar"})");
	const ItemView j = item(*l, "jar"), d = item(*l, "dish");
	// the dish stands a little left of the jar's middle, on its plate: up from it, over to the jar's middle, up through
	// its neck
	const double sq = lab::glass::square_cm(), jar_x = middle_cm(j), dish_x = (static_cast<double>(j.col) + 0.28 * static_cast<double>(j.w)) * sq;
	const double foot = floor_cm(j, ROWS) + lab::glass::find(d.glassware, d.nominal_ml)->floor + 1.0;
	ok(*l, R"({"do": "tubing", "id": "tube", "bore_mm": 5, "path": [[)" + std::to_string(dish_x) + ", " + std::to_string(foot) + "], [" + std::to_string(dish_x) + ", " + std::to_string(foot + 10.0) +
				   "], [" + std::to_string(jar_x) + ", " + std::to_string(foot + 16.0) + "], [" + std::to_string(jar_x) + ", " + std::to_string(foot + 100.0) +
				   R"(]], "fill": [{"species": "mercury", "from_cm": 0, "to_cm": 200}], "closed": ["b"]})");
	const TubingView t0 = tubing_of(*l, "tube");
	REQUIRE(t0.a.item >= 0);
	CHECK(l->view().items[static_cast<size_t>(t0.a.item)].id == "dish"); // (the deepest vessel whose hollow holds it)
	l->set_checking(true);
	ok(*l, R"({"do":"wait","seconds":30})");
	const double room = tubing_of(*l, "tube").rise_cm;
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	ok(*l, R"({"do":"wait","seconds":20})");
	ok(*l, R"({"do":"pump","item":"jar","on":false})");
	ok(*l, R"({"do":"wait","seconds":10})");
	const double jar_kpa = item(*l, "jar").pressure_kpa, pumped = tubing_of(*l, "tube").rise_cm;
	MESSAGE("at the room's the column " << 10.0 * room << " mm; the jar pumped to " << jar_kpa << " kPa: " << 10.0 * pumped << " mm (told " << column_mm(1000.0 * jar_kpa, 0.005) << ")");
	CHECK(10.0 * room == doctest::Approx(column_mm(101325.0, 0.005)).epsilon(2e-3));
	CHECK(10.0 * pumped == doctest::Approx(column_mm(1000.0 * jar_kpa, 0.005)).epsilon(0.03));
	ok(*l, R"({"do":"cap","item":"jar","to":1})");
	ok(*l, R"({"do":"wait","seconds":40})");
	MESSAGE("air let in: " << 10.0 * tubing_of(*l, "tube").rise_cm << " mm");
	CHECK(10.0 * tubing_of(*l, "tube").rise_cm == doctest::Approx(10.0 * room).epsilon(2e-3));
	CHECK_FALSE(l->failed());
	CHECK(l->view().conserved);
}

TEST_CASE("columns: an open U-tube manometer, mercury in its bend, one end in the bell jar through its neck, the other open to the room: its surfaces stand apart by the jar's pressure under the room's, over rho g (head_mm) (Stage 102)") {
	constexpr int ROWS = 20;
	const std::string jar = R"({"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [3, )" + std::to_string(ROWS - 8) + "]}";
	auto l = open(bench(ROWS, "", jar));
	const ItemView j = item(*l, "jar");
	const double x = middle_cm(j), in = floor_cm(j, ROWS) + 15.0, top = floor_cm(j, ROWS) + 35.0, low = floor_cm(j, ROWS) + 2.0;
	// a: in the jar, up out of its neck, over, down to the bend, up the other leg to b, open; mercury in the bend
	ok(*l, R"({"do": "tubing", "id": "u", "bore_mm": 5, "path": [[)" + std::to_string(x) + ", " + std::to_string(in) + "], [" + std::to_string(x) + ", " + std::to_string(top) + "], [" +
				   std::to_string(x + 15.0) + ", " + std::to_string(top) + "], [" + std::to_string(x + 15.0) + ", " + std::to_string(low) + "], [" + std::to_string(x + 21.0) + ", " +
				   std::to_string(low) + "], [" + std::to_string(x + 21.0) + ", " + std::to_string(top) + R"(]], "fill": [{"species": "mercury", "from_cm": 56, "to_cm": 86}]})");
	const TubingView t0 = tubing_of(*l, "u");
	REQUIRE(t0.a.item >= 0);
	CHECK(l->view().items[static_cast<size_t>(t0.a.item)].id == "jar");
	CHECK(t0.b.item < 0);
	ok(*l, R"({"do":"wait","seconds":20})");
	REQUIRE(tubing_of(*l, "u").headed);
	const double level = tubing_of(*l, "u").head_cm;
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	ok(*l, R"({"do":"wait","seconds":1})");
	ok(*l, R"({"do":"pump","item":"jar","on":false})");
	ok(*l, R"({"do":"wait","seconds":20})");
	const double jar_pa = 1000.0 * item(*l, "jar").pressure_kpa;
	const TubingView t = tubing_of(*l, "u");
	REQUIRE(t.headed);
	const double told = -column_mm(101325.0 - jar_pa, 1e9); // (the jar's side the higher: b's surface under a's; no pull: the two ends' cancel)
	MESSAGE("level " << 10.0 * level << " mm at the room's; the jar at " << jar_pa << " Pa: head " << 10.0 * t.head_cm << " mm, told " << told);
	CHECK(std::fabs(10.0 * level) < 0.5);
	CHECK(10.0 * t.head_cm == doctest::Approx(told).epsilon(0.02));
	CHECK_FALSE(l->failed());
}

TEST_CASE("columns: a closed U-tube, its closed leg full of mercury and its open end in the bell jar, a vacuum gauge: full at the room's pressure (no head to read), its mercury off the closed end once the jar is pumped under its leg's weight, and then the closed leg's surface over the open one's by the jar's pressure (Stage 102)") {
	constexpr int ROWS = 20;
	const std::string jar = R"({"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [3, )" + std::to_string(ROWS - 8) + "]}";
	auto l = open(bench(ROWS, "", jar));
	const ItemView j = item(*l, "jar");
	const double x = middle_cm(j), in = floor_cm(j, ROWS) + 15.0, top = floor_cm(j, ROWS) + 35.0, low = floor_cm(j, ROWS) + 2.0;
	// a: in the jar, out of its neck, down to the bend; b: up a closed leg 15 cm tall, full of mercury from the bend up
	ok(*l, R"({"do": "tubing", "id": "gauge", "bore_mm": 5, "path": [[)" + std::to_string(x) + ", " + std::to_string(in) + "], [" + std::to_string(x) + ", " + std::to_string(top) + "], [" +
				   std::to_string(x + 15.0) + ", " + std::to_string(top) + "], [" + std::to_string(x + 15.0) + ", " + std::to_string(low) + "], [" + std::to_string(x + 21.0) + ", " +
				   std::to_string(low) + "], [" + std::to_string(x + 21.0) + ", " + std::to_string(low + 15.0) + R"(]], "fill": [{"species": "mercury", "from_cm": 70, "to_cm": 200}], "closed": ["b"]})");
	ok(*l, R"({"do":"wait","seconds":10})");
	CHECK_FALSE(tubing_of(*l, "gauge").headed); // (full to its closed end: it reads nothing yet)
	ok(*l, R"({"do":"cap","item":"jar","to":0})");
	ok(*l, R"({"do":"pump","item":"jar","on":true})");
	ok(*l, R"({"do":"wait","seconds":20})");
	ok(*l, R"({"do":"pump","item":"jar","on":false})");
	ok(*l, R"({"do":"wait","seconds":10})");
	const double jar_pa = 1000.0 * item(*l, "jar").pressure_kpa;
	const TubingView t = tubing_of(*l, "gauge");
	REQUIRE(t.headed);
	const double told = column_mm(jar_pa, 1e9); // (the jar's pressure over rho g: its two surfaces in one bore pull alike)
	MESSAGE("the jar at " << jar_pa << " Pa: the gauge reads " << 10.0 * t.head_cm << " mm, told " << told);
	CHECK(10.0 * t.head_cm == doctest::Approx(told).epsilon(0.05));
	CHECK_FALSE(l->failed());
}

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
}

double reading(pupil::Pupil &p, const std::string &tubing, bool head) {
	for (const TubingView &t : p.ui->lab().view().tubings) {
		if (t.id == tubing) {
			return 10.0 * (head ? t.head_cm : t.rise_cm);
		}
	}
	FAIL("no tubing " << tubing);
	return 0.0;
}

} // namespace

TEST_CASE("experiment torricelli: followed with its own gestures, strict, it completes: the column stands 760.7 mm, falls under the pumped jar, climbs back; its report holds, read from the screen (Stage 102)") {
	pupil::Pupil p("data/benches/torricelli.json", "data/tutorials/torricelli.json");
	pupil::follow_through(p, 1800);
	completed(p);
	const double column = reading(p, "tube", false);
	MESSAGE("the column back at " << column << " mm");
	CHECK(column == doctest::Approx(column_mm(101325.0, 0.005)).epsilon(3e-3));
	char typed[32];
	p.click("report:0");
	std::snprintf(typed, sizeof typed, "%.1f", column);
	p.type(typed);
	p.click("report:1:0");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment torricelli: played as a person plays it, strict, it completes (Stage 102)") {
	pupil::Pupil p("data/benches/torricelli.json", "data/tutorials/torricelli.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}

TEST_CASE("experiment manometer: followed with its own gestures, strict, it completes: warmed, the open leg's mercury stands over the flask's by the flask's pressure over the room's, 133 Pa a millimetre; its report holds (Stage 102)") {
	pupil::Pupil p("data/benches/manometer.json", "data/tutorials/manometer.json");
	pupil::follow_through(p, 1800);
	completed(p);
	const double head = reading(p, "u", true);
	double kpa = 0.0;
	for (const ItemView &v : p.ui->lab().view().items) {
		kpa = v.id == "flask" ? v.pressure_kpa : kpa;
	}
	const double over = kpa - 101.325, told = column_mm(1000.0 * over, 1e9);
	MESSAGE("the head " << head << " mm; the flask " << over << " kPa over the room's: " << told << " mm of mercury");
	CHECK(head > 40.0);
	CHECK(head == doctest::Approx(told).epsilon(0.01));
	char typed[32];
	p.click("report:0");
	std::snprintf(typed, sizeof typed, "%.1f", head);
	p.type(typed);
	p.click("report:1");
	std::snprintf(typed, sizeof typed, "%.2f", over);
	p.type(typed);
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment manometer: played as a person plays it, strict, it completes (Stage 102)") {
	pupil::Pupil p("data/benches/manometer.json", "data/tutorials/manometer.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}
