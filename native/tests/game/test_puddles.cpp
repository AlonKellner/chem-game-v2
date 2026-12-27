// The floor and its puddles (GAME_SPEC §11, Stage 265): what reaches the floor lies in a puddle of its own, a cell,
// where it lands; two that touch are one at once, drawn becoming one.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "lab/bubbles.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/surface.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

// two 50 mL beakers four squares apart, a bottle of water and one of copper sulfate's solution
const char *const BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "a", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 23]},
	{"id": "b", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [24, 23]},
	{"id": "water", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [30, 22], "contents": {"water": {"g": 300}}},
	{"id": "blue", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [36, 22], "contents": {"water": {"g": 300}, "copper_sulfate_aq": {"mol": 0.1}}}]})";

std::unique_ptr<lab::Ui> open() {
	std::string why;
	auto ui = lab::Ui::open(BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

lab::ItemView item(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double floor_ml(const lab::LabView &view) {
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : view.puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

// every liquid on the bench: in its vessels and on its floor
double everything(const lab::LabView &view) {
	double ml = floor_ml(view);
	for (const lab::ItemView &v : view.items) {
		ml += v.liquid_ml;
	}
	return ml;
}

bool holds(const lab::LayerView &made, const std::string &species) {
	return std::any_of(made.contents.begin(), made.contents.end(), [&](const lab::SubstanceView &s) { return s.species.find(species) != std::string::npos && s.mol > 0.0; });
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("puddles: the floor's top is the top of the bench's grid line a square up, the wall white right over it, and what stands on the floor stands on that top (Stage 265)") {
	namespace L = lab::optics_layout;
	auto ui = open();
	ui->whole_view(); // (Stage 779: an experiment's first view has the bench's front at the screen's foot, its last line under it)
	frames(*ui, 2);
	const lab::OpticsScene &scene = ui->optics();
	// the plate: the slab across the bench
	float plate_y = -1.0f, plate_h = 0.0f;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
		if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
			plate_y = at[L::RECT * 4 + 1];
			plate_h = at[L::RECT * 4 + 3];
		}
	}
	REQUIRE(plate_y > 0.0f);
	// the bench's grid: its lines across, each a pixel's strip of the layout (as the view scales it)
	std::vector<float> lines;
	float line_h = 0.0f, top = 1e9f, under = 0.0f;
	for (const lab::DrawCommand &c : ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.color == 0xc4c4c4ffu && c.h > 300.0f && c.w < 0.05f * c.h) { // (its first line down, the first painted: the bench's top and foot)
			top = c.y;
			under = c.y + c.h;
			break;
		}
	}
	for (const lab::DrawCommand &c : ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.color == 0xc4c4c4ffu && c.w > 300.0f && c.h < 0.05f * c.w && c.y >= top - 1e-3f && c.y + c.h <= under + 1e-3f) {
			lines.push_back(c.y);
			line_h = c.h;
		}
	}
	REQUIRE(lines.size() > 2);
	std::sort(lines.begin(), lines.end());
	const float square = lines[1] - lines[0];
	// the line a square over the bench's bottom edge (its last line's foot): the plate's top is that line's top, the
	// plate under all of it
	const float bottom = lines.back() + line_h, up = bottom - square - line_h;
	MESSAGE("plate from " << plate_y << ", " << plate_h << " px high; the line a square up from " << up << " to " << up + line_h << ", the bench's bottom " << bottom);
	CHECK(plate_y == doctest::Approx(up).epsilon(1e-6));
	CHECK(plate_y + plate_h >= bottom - 1e-3f); // (Stage 779, the mockup: under all of it, and on to the room's foot: no band under the bench)
	// a beaker two squares up stands on its line's top, as the floor does (its glass's foot, the body's box's)
	const int a = lab::optics_body(scene, "a");
	REQUIRE(a >= 0);
	const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + a * L::BODY_VECS + L::RECT) * 4];
	const float foot = rect[1] + rect[3];
	float nearest = 1e9f;
	for (const float y : lines) {
		nearest = std::fabs(foot - y) < std::fabs(nearest) ? foot - y : nearest;
	}
	MESSAGE("a's foot " << foot << ", " << nearest << " px under the nearest line's top");
	CHECK(std::fabs(nearest) < 1e-3f);
}

TEST_CASE("puddles: a beaker on the bench filled past its brim runs down its outside into one puddle of its own on the floor at its foot, as thick as water's puddle, holding all that ran over (Stage 265)") {
	auto ui = open();
	frames(*ui, 1);
	const double total = item(ui->lab().view(), "water").liquid_ml;
	must(*ui, R"({"do": "pour", "from": "water", "to": "a", "ml": 90})");
	frames(*ui, 60 * 15);
	const lab::LabView view = ui->lab().view();
	REQUIRE(view.puddles.size() == 1);
	const lab::LabView::PuddleView &p = view.puddles[0];
	const lab::ItemView a = item(view, "a");
	MESSAGE("a's puddle " << p.id << ": " << p.made.liquid_ml << " mL at " << p.x_cm << " cm, " << p.radius_cm << " cm round, " << p.thick_cm << " cm thick; a holds " << a.liquid_ml << " mL");
	CHECK(p.id == "floor~0");
	CHECK(p.made.liquid_ml > 5.0);
	CHECK(p.thick_cm == doctest::Approx(0.17).epsilon(0.15)); // (water on dry glass: 1.7 mm, Stage 165)
	CHECK(p.radius_cm == doctest::Approx(std::sqrt(p.made.liquid_ml / (3.14159265358979 * p.thick_cm))).epsilon(0.1));
	CHECK(holds(p.made, "water"));
	// nothing made or lost: what left the bottle is in the beaker or on the floor
	CHECK(a.liquid_ml + p.made.liquid_ml + item(view, "water").liquid_ml == doctest::Approx(total).epsilon(2e-3));
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("puddles: two puddles that touch are one at once, holding what both did, at the centre their volumes weigh to; the screen draws them becoming one for half a second; saved mid-merge, a lab goes on as it would (Stage 265)") {
	auto ui = open();
	frames(*ui, 1);
	const double total = everything(ui->lab().view());
	// two apart: water's at a's foot, the blue's at b's
	must(*ui, R"({"do": "pour", "from": "water", "to": "a", "ml": 90})");
	must(*ui, R"({"do": "pour", "from": "blue", "to": "b", "ml": 90})");
	frames(*ui, 60 * 10);
	lab::LabView view = ui->lab().view();
	REQUIRE(view.puddles.size() == 2);
	CHECK(view.merges.empty());
	const double before = floor_ml(view), a_x = view.puddles[0].x_cm, b_x = view.puddles[1].x_cm;
	MESSAGE("two: " << view.puddles[0].made.liquid_ml << " mL at " << a_x << " cm, " << view.puddles[1].made.liquid_ml << " mL at " << b_x << " cm, " << view.puddles[0].radius_cm << " and " << view.puddles[1].radius_cm << " cm round");
	CHECK(b_x - a_x > view.puddles[0].radius_cm + view.puddles[1].radius_cm);
	CHECK_FALSE(holds(view.puddles[0].made, "copper"));
	CHECK(holds(view.puddles[1].made, "copper"));
	// b's grows (all that is poured on runs over) until it meets a's: one, and drawn becoming one
	// (a held pour, stepped: a pour of an amount is waited out in its command, the merge long past when it returns)
	must(*ui, R"({"do": "pour", "from": "blue", "to": "b", "rate": 1})");
	view = ui->lab().view();
	std::string why;
	for (int s = 0; s < 20000 && view.puddles.size() != 1; ++s) {
		REQUIRE(ui->lab().run(chem::STEP_TICKS, why));
		view = ui->lab().view();
	}
	must(*ui, R"({"do": "pour", "from": "blue", "rate": 0})");
	REQUIRE(view.puddles.size() == 1);
	REQUIRE_FALSE(view.merges.empty());
	const lab::LabView::PuddleView &one = view.puddles[0];
	const lab::LabView::MergeView &first = view.merges.front(), &last = view.merges.back();
	MESSAGE("one: " << one.made.liquid_ml << " mL at " << one.x_cm << " cm; " << view.merges.size() << " merges drawn, the first " << first.kept.made.liquid_ml << " mL at " << first.kept.x_cm << " and " << first.gone.made.liquid_ml << " mL at " << first.gone.x_cm << ", " << first.since_s << " s ago");
	// the first: a's and b's, as they were
	CHECK(first.since_s < 0.5);
	CHECK(std::min(std::fabs(first.kept.x_cm - a_x), std::fabs(first.gone.x_cm - a_x)) < 1e-9);
	CHECK(std::min(std::fabs(first.kept.x_cm - b_x), std::fabs(first.gone.x_cm - b_x)) < 1e-9);
	CHECK(holds(first.kept.made, "copper") != holds(first.gone.made, "copper"));
	CHECK(first.kept.made.liquid_ml >= first.gone.made.liquid_ml); // (the less into the more)
	// the last: at the centre its two weigh to
	CHECK(one.x_cm == doctest::Approx((last.kept.made.liquid_ml * last.kept.x_cm + last.gone.made.liquid_ml * last.gone.x_cm) / (last.kept.made.liquid_ml + last.gone.made.liquid_ml)).epsilon(1e-3));
	// (what both held, and what ran into it in the same step after)
	CHECK(last.kept.made.liquid_ml + last.gone.made.liquid_ml <= one.made.liquid_ml * (1.0 + 1e-9));
	CHECK(last.kept.made.liquid_ml + last.gone.made.liquid_ml > 0.9 * one.made.liquid_ml);
	CHECK(holds(one.made, "copper"));
	CHECK(one.made.liquid_ml > before);
	// saved now, mid-merge: loaded, the same lab, and on as it would
	auto again = lab::Lab::load(ui->lab().save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == ui->lab().digest());
	CHECK(again->view().merges.size() == view.merges.size());
	const int64_t half = static_cast<int64_t>(0.5 * chem::TICKS_PER_SECOND);
	REQUIRE(again->run(half, why));
	REQUIRE(ui->lab().run(half, why));
	CHECK(again->digest() == ui->lab().digest());
	// half a second on: drawn as one
	CHECK(ui->lab().view().merges.empty());
	CHECK(ui->lab().view().puddles.size() == 1);
	// nothing made or lost: once what is in the air and on b's outside has come down, all of it is in the bottles, the
	// beakers or the one puddle
	REQUIRE(ui->lab().run(static_cast<int64_t>(20.0 * chem::TICKS_PER_SECOND), why));
	view = ui->lab().view();
	CHECK(view.puddles.size() == 1);
	CHECK(everything(view) == doctest::Approx(total).epsilon(5e-3));
	CHECK_FALSE(ui->lab().failed());
}

namespace {

struct Box {
	int body = -1;
	float x = 0, y = 0, w = 0, h = 0;
	float middle() const { return x + w / 2; }
	float foot() const { return y + h; }
};

Box box(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	Box out;
	out.body = lab::optics_body(scene, id);
	if (out.body >= 0) {
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + out.body * L::BODY_VECS + L::RECT) * 4];
		out.x = rect[0];
		out.y = rect[1];
		out.w = rect[2];
		out.h = rect[3];
	}
	return out;
}

// the floor's plate: the slab as wide as the bench
Box plate_of(const lab::OpticsScene &scene) {
	namespace L = lab::optics_layout;
	Box out;
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
		if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
			out.body = b;
			out.x = at[L::RECT * 4];
			out.y = at[L::RECT * 4 + 1];
			out.w = at[L::RECT * 4 + 2];
			out.h = at[L::RECT * 4 + 3];
		}
	}
	return out;
}

} // namespace

TEST_CASE("puddles: drawn at a person's pace, each puddle lies on the floor's plate as long as its round, and two becoming one are drawn going over to it, the one gone sliding into it and shrinking a little each frame, never back, until half a second on there is one (Stage 265)") {
	auto ui = open();
	frames(*ui, 1);
	const Box plate = plate_of(ui->optics());
	REQUIRE(plate.body >= 0);
	must(*ui, R"({"do": "pour", "from": "water", "to": "a", "ml": 90})");
	must(*ui, R"({"do": "pour", "from": "blue", "to": "b", "ml": 90})");
	frames(*ui, 60 * 10);
	// two, each on the plate, as long as its round
	lab::LabView view = ui->lab().view();
	REQUIRE(view.puddles.size() == 2);
	const double px_cm = plate.w / (56.0 * 3.404); // (the plate: the bench's 56 squares of 3.404 cm)
	for (const lab::LabView::PuddleView &p : view.puddles) {
		const Box b = box(ui->optics(), p.id);
		REQUIRE_MESSAGE(b.body >= 0, p.id);
		MESSAGE(p.id << " drawn " << b.w << " px long, " << b.h << " px high, its foot at " << b.foot() << ", the plate's top " << plate.y);
		CHECK(std::fabs(b.foot() - plate.y) < 1.5f);
		CHECK(b.w == doctest::Approx(2.0 * p.radius_cm * px_cm).epsilon(0.1));
		// (Stage 1669, the user, play note 4, 2026-12-27: the fit closer, the bench seen larger) a thin film: 4 px at the first view
		// fitted with a quarter's margin, 4 / (5.875 px per cm * 4, the most that view could be) = 0.1702 cm, the least it could
		// have meant; its thickness (0.169 cm) and the drawing a pixel of it: the same limit at any view
		CHECK(p.thick_cm < 4.0 / (5.875 * 4.0));
		CHECK(b.h < p.thick_cm * px_cm + 1.0);
	}
	// b's grows at a hand's pour until it meets a's: drawn, frame by frame
	must(*ui, R"({"do": "pour", "from": "blue", "to": "b", "rate": 1})");
	int merging = 0, back = 0, after = 0;
	float was_x = -1.0f, was_w = -1.0f;
	std::string into;
	for (int f = 0; f < 60 * 30 && after < 60; ++f) {
		ui->frame(1.0 / 60.0);
		view = ui->lab().view();
		if (into.empty() && view.puddles.size() == 1 && !view.merges.empty()) {
			into = view.puddles[0].id;
			must(*ui, R"({"do": "pour", "from": "blue", "rate": 0})");
		}
		if (into.empty()) {
			continue;
		}
		const lab::OpticsScene scene = ui->optics();
		const Box gone = box(scene, into + "~merging"), one = box(scene, into);
		REQUIRE(one.body >= 0);
		if (gone.body >= 0) {
			++merging;
			const float to = one.middle();
			if (was_x >= 0.0f && (std::fabs(gone.middle() - to) > std::fabs(was_x - to) + 0.01f || gone.w > was_w + 0.01f)) {
				++back;
			}
			was_x = gone.middle();
			was_w = gone.w;
		} else {
			++after;
		}
	}
	MESSAGE("merged into " << into << ": two drawn going over for " << merging << " frames, " << back << " a step back");
	REQUIRE_FALSE(into.empty());
	CHECK(merging >= 20); // (half a second at 60 frames: the last few too small to draw)
	CHECK(merging <= 31);
	CHECK(back == 0);
	CHECK(after >= 60);
	CHECK_FALSE(ui->lab().failed());
}

// (the user's look, 2026-12-08: "The rivulet still doesn't reach the actual floor, it stops near the bottom of the vessel,
// without falling further as a pour stream to hit the floor"; and the puddle "almost invisible": the pool's pancake, as
// thick all across as its puddle, not a lens)
TEST_CASE("puddles: a beaker standing a square over the floor and filled past its brim by hand: what runs down its outside falls from its foot to the plate, and lies there in a pancake as thick all along as its puddle (Stage 265)") {
	auto ui = open();
	frames(*ui, 30);
	const Box plate = plate_of(ui->optics());
	const Box a = box(ui->optics(), "a");
	REQUIRE(plate.body >= 0);
	REQUIRE(a.body >= 0);
	MESSAGE("a's foot at " << a.foot() << " px, the plate's top at " << plate.y);
	CHECK(plate.y - a.foot() > 20.0f); // (its footprint's bottom a square over the floor)
	float x = 0, y = 0, tx = 0, ty = 0;
	REQUIRE(reach::locate(*ui, "item:water", x, y));
	REQUIRE(reach::locate(*ui, "item:a", tx, ty));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true);
	// (the user's look, 2026-12-08: "I expect the rivulet to connect to the stream which leads down from it to the floor
	// ... The seam between the rivulet and the stream should be invisible": while one leaves its foot, the rivulet's own
	// body runs on down from its foot to the plate, one body; what falls on once the rivulet has gone, from its foot)
	int falls = 0, reaches = 0, joined = 0;
	Box pool;
	for (int f = 0; f < 600; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene scene = ui->optics();
		const Box c = box(scene, "a~coat0");
		if (c.body >= 0 && c.y < a.y + 0.5f * a.h && c.foot() >= plate.y - 2.0f) {
			++joined; // (from over its wall to the plate)
		}
		const Box s = box(scene, "a~footstream0");
		if (s.body >= 0) {
			CHECK(s.y >= a.foot() - 5.0f); // (from its foot)
		}
		const Box down = c.body >= 0 && c.foot() > a.foot() + 2.0f ? c : s;
		if (down.body >= 0) {
			++falls;
			reaches += down.foot() >= plate.y - 2.0f ? 1 : 0;
		}
		const Box p = box(scene, "floor~0");
		pool = p.body >= 0 ? p : pool;
	}
	MESSAGE("a stream from its foot drawn " << falls << " frames, down to the plate " << reaches << ", one body with the rivulet over it from its wall to the plate " << joined << "; the puddle " << pool.w << " by " << pool.h << " px");
	CHECK(falls > 30);
	CHECK(reaches > 30);
	CHECK(joined > 120); // (two seconds of its three's pour and more)
	// the puddle: on the plate, its height its thickness (no lens: its middle's height over its length's few rim pixels)
	REQUIRE(pool.body >= 0);
	const lab::LabView::PuddleView p = ui->lab().view().puddles.at(0);
	const double px_cm = plate.w / (56.0 * 3.404);
	CHECK(std::fabs(pool.foot() - plate.y) < 1.0f);
	CHECK(pool.h == doctest::Approx(p.thick_cm * px_cm).epsilon(0.25));
	CHECK_FALSE(ui->lab().failed());
}

namespace {

// (Stage 350) a 50 mL beaker on the bench and a bottle of `contents` (a bench's contents' JSON), in a room at `celsius`
// and `humidity` %
std::unique_ptr<lab::Ui> room_of(double celsius, double humidity, const std::string &contents) {
	const std::string bench = std::string(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": )") + std::to_string(celsius) + R"(, "humidity_pct": )" + std::to_string(humidity) + R"(, "air_mol": 1000}, "items": [
		{"id": "a", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 23]},
		{"id": "bottle", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [30, 22], "contents": )" + contents + "}]}";
	std::string why;
	auto ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

// what the beaker holds to its brim and what a liquid of a tension (N/m) and a density (kg/m^3) stands over it, mL
double brim_ml(double tension, double density) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	lab::surface::Liquid liquid;
	liquid.length = 100.0 * std::sqrt(tension / (density * 9.80665));
	return g->capacity() + lab::surface::brim(liquid, g->outside.back().b.r).volume;
}

// all the bottle holds poured into the beaker, past its brim (a pour of an amount pours until the beaker has had it:
// past a brim, the bottle's all), and waited for until what ran down its outside has reached the floor: the one puddle
lab::LabView::PuddleView puddle_made(lab::Ui &ui) {
	frames(ui, 1);
	must(ui, R"({"do": "pour", "from": "bottle", "to": "a", "all": true})");
	frames(ui, 60 * 15);
	if (ui.lab().failed()) { // (what stopped it, said)
		const lab::LabView failed = ui.lab().view();
		for (size_t n = failed.notices.size() > 3 ? failed.notices.size() - 3 : 0; n < failed.notices.size(); ++n) {
			MESSAGE(failed.notices[n].says);
		}
	}
	must(ui, R"({"do": "wait", "seconds": 60})");
	const lab::LabView view = ui.lab().view();
	REQUIRE(view.puddles.size() == 1);
	return view.puddles[0];
}

double mol_of(const lab::LayerView &made, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : made.contents) {
		mol += s.species == species ? s.mol : 0.0;
	}
	return mol;
}

} // namespace

TEST_CASE("puddles: a water puddle evaporates into the room's air at a sessile drop's rate, from its own radius, thickness and temperature, the table's saturation and water vapour's diffusivity in air; at 25 C and 38 % those are Hu and Larson's within 1 % and 3 % (Stage 350)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	// the lab's water at Hu and Larson's Figure 9 (25 C): its vapour's concentration at saturation, 2.32e-8 g/mm^3, and
	// its diffusivity in air, 26.1 mm^2/s
	const double room_k = 298.15;
	const double saturated_g_m3 = lab::bubbles::saturation_pressure(room_k, &table) * 18.015 / (chem::GAS_CONSTANT * room_k);
	CHECK(saturated_g_m3 == doctest::Approx(23.2).epsilon(0.01));
	CHECK(chem::gas_diffusion(table, chem::builtin::steam, room_k) == doctest::Approx(26.1e-6).epsilon(0.03));
	auto ui = room_of(25.0, 38.0, "{\"water\": {\"g\": " + std::to_string(0.997 * (brim_ml(0.0720, 997.0) + 8.0)) + "}}");
	const lab::LabView::PuddleView p0 = puddle_made(*ui);
	const double seconds = 120.0;
	must(*ui, R"({"do": "wait", "seconds": 120})");
	const lab::LabView::PuddleView p1 = ui->lab().view().puddles.at(0);
	const double lost = (mol_of(p0.made, "water") - mol_of(p1.made, "water")) / seconds;
	// the law at the puddle's own state, half way
	const double k = 273.15 + 0.5 * (p0.made.celsius + p1.made.celsius), r = 0.5 * (p0.radius_cm + p1.radius_cm), h = 0.5 * (p0.thick_cm + p1.thick_cm);
	const double over = lab::bubbles::saturation_pressure(k, &table) / (chem::GAS_CONSTANT * k);
	const double far = 0.38 * lab::bubbles::saturation_pressure(room_k, &table) / (chem::GAS_CONSTANT * room_k);
	const double d = chem::gas_diffusion(table, chem::builtin::steam, 0.5 * (k + room_k));
	const double law = lab::surface::sessile_rate(r * 1e-2, lab::surface::cap_angle(r, h), d, over - far);
	MESSAGE("a puddle of " << p0.made.liquid_ml << " mL, " << r << " cm round, " << h << " cm thick, at " << k - 273.15 << " C: loses " << lost << " mol/s; the law " << law << " (" << lost * 18.015 * 3600.0 << " g an hour)");
	CHECK(lost > 0.0);
	CHECK(lost == doctest::Approx(law).epsilon(0.02));
	// it cools as it evaporates, a little under the room
	CHECK(p1.made.celsius < 25.0);
	CHECK(p1.made.celsius > 24.0);
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("puddles: an acetone puddle, thin as it spreads, evaporates under the room's temperature; in dry air it is gone within the hour, the air it held dissolved with it, its cell free and every quantum in the room's air; in the room's damp air the room's water condenses into it as it goes (Stage 350)") {
	// (diffusion alone, still air: a real room's draughts take a spill of acetone in minutes, GAME_SPEC §20)
	const std::string acetone = "{\"acetone\": {\"g\": " + std::to_string(0.790 * (brim_ml(0.0237, 790.0) + 3.0)) + "}}";
	SUBCASE("dry air: it is gone") {
		auto ui = room_of(20.0, 0.0, acetone);
		puddle_made(*ui);
		// (the beaker poured back from its brim: brim-full, it cools by its own evaporation and warms again, and what it
		// grows by runs over, down to the puddle; what the pour drips on it, waited out)
		must(*ui, R"({"do": "pour", "from": "a", "to": "bottle", "ml": 5})");
		must(*ui, R"({"do": "wait", "seconds": 30})");
		const lab::LabView::PuddleView p0 = ui->lab().view().puddles.at(0);
		MESSAGE("an acetone puddle of " << p0.made.liquid_ml << " mL, " << p0.radius_cm << " cm round, " << p0.thick_cm << " cm thick");
		double was = p0.made.liquid_ml, coldest = p0.made.celsius;
		int seconds = 0;
		for (; seconds < 7200 && !ui->lab().view().puddles.empty(); seconds += 600) {
			must(*ui, R"({"do": "wait", "seconds": 600})");
			const lab::LabView view = ui->lab().view();
			if (!view.puddles.empty()) {
				CHECK(view.puddles[0].made.liquid_ml < was); // (never back)
				was = view.puddles[0].made.liquid_ml;
				coldest = std::min(coldest, view.puddles[0].made.celsius);
			}
		}
		MESSAGE("gone in " << seconds << " s; at its coldest " << coldest << " C");
		CHECK(ui->lab().view().puddles.empty());
		CHECK(seconds > 1200);
		CHECK(seconds <= 3600);
		CHECK(coldest < 19.95); // (the plate holds it: 0.25 K under the room as it spreads, more as it shrinks)
		CHECK_FALSE(ui->lab().failed()); // (M1, E1 at every step: what left it is in the room's air; T3 its cell emptied)
	}
	SUBCASE("damp air: the room's water condenses into it") {
		auto ui = room_of(20.0, 45.0, acetone);
		const lab::LabView::PuddleView p0 = puddle_made(*ui);
		must(*ui, R"({"do": "wait", "seconds": 900})");
		const lab::LabView::PuddleView p1 = ui->lab().view().puddles.at(0);
		MESSAGE("acetone " << mol_of(p0.made, "acetone") << " -> " << mol_of(p1.made, "acetone") << " mol, water " << mol_of(p0.made, "water") << " -> " << mol_of(p1.made, "water") << " mol, at " << p1.made.celsius << " C");
		CHECK(mol_of(p1.made, "acetone") < 0.7 * mol_of(p0.made, "acetone"));
		CHECK(mol_of(p1.made, "water") > mol_of(p0.made, "water"));
		CHECK(p1.made.celsius < 20.0);
		CHECK_FALSE(ui->lab().failed());
	}
}

TEST_CASE("puddles: at a person's pace, the clock at 600 times, a drying acetone puddle is drawn shrinking a little each frame, never growing, until it leaves through nothing (Stage 350)") {
	auto ui = room_of(20.0, 0.0, "{\"acetone\": {\"g\": " + std::to_string(0.790 * (brim_ml(0.0237, 790.0) + 3.0)) + "}}");
	puddle_made(*ui);
	must(*ui, R"({"do": "pour", "from": "a", "to": "bottle", "ml": 5})"); // (off its brim: see the test before)
	must(*ui, R"({"do": "wait", "seconds": 30})");
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "speed:600", x, y)); // pressed, as a person does
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	float was = box(ui->optics(), "floor~0").w, first = was, most_step = 0.0f, last = was;
	REQUIRE(was > 0.0f);
	int frame = 0, grew = 0;
	for (; frame < 60 * 60 && !ui->lab().view().puddles.empty(); ++frame) {
		ui->frame(1.0 / 60.0);
		const Box p = box(ui->optics(), "floor~0");
		if (p.body < 0) {
			break;
		}
		grew += p.w > was + 1e-3f ? 1 : 0;
		// (from its thirtieth frame: the lab catches the clock up as 600 times begins, a step of the whole bench's, 4 px
		// of this puddle at its sixth frame; docs/TDD_350_PUDDLES_DRY.md, Open)
		most_step = frame >= 30 ? std::max(most_step, was - p.w) : most_step;
		last = p.w;
		was = p.w;
	}
	MESSAGE("drawn " << first << " px wide, gone after " << frame << " frames (" << ui->lab().ticks() / chem::TICKS_PER_SECOND << " s of the lab); its most a frame " << most_step << " px, the last drawn " << last << " px");
	CHECK(ui->lab().view().puddles.empty());
	CHECK(grew == 0);
	CHECK(frame > 120); // (over two seconds of frames: seen going)
	CHECK(most_step < 0.01f * first); // (no frame takes a hundredth of it at once)
	CHECK(last < 0.05f * first); // (it leaves small: through nothing, not at once)
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("puddles: from a puddle of water and ethanol the ethanol leaves first, each liquid by its own vapour's pressure over the mixture and its own diffusivity (Stage 350)") {
	// (half and half by volume: about 0.93 g/mL, its tension about 0.03 N/m)
	const double ml = brim_ml(0.030, 930.0) + 8.0;
	auto ui = room_of(20.0, 45.0, "{\"water\": {\"g\": " + std::to_string(0.5 * ml * 0.998) + "}, \"ethanol\": {\"g\": " + std::to_string(0.5 * ml * 0.789) + "}}");
	const lab::LabView::PuddleView p0 = puddle_made(*ui);
	must(*ui, R"({"do": "wait", "seconds": 1800})");
	const lab::LabView::PuddleView p1 = ui->lab().view().puddles.at(0);
	const double ethanol0 = mol_of(p0.made, "ethanol"), water0 = mol_of(p0.made, "water");
	const double ethanol1 = mol_of(p1.made, "ethanol"), water1 = mol_of(p1.made, "water");
	MESSAGE("ethanol " << ethanol0 << " -> " << ethanol1 << " mol, water " << water0 << " -> " << water1 << " mol");
	CHECK(ethanol1 < ethanol0);
	CHECK(water1 < water0);
	CHECK(ethanol1 / ethanol0 < water1 / water0); // (a larger share of the ethanol gone)
	CHECK_FALSE(ui->lab().failed());
}

TEST_CASE("puddles: in saturated air, water condenses onto a puddle of copper sulfate's solution, whose water's activity is under one; in dry air, a water puddle cools under the room as it evaporates (Stage 350)") {
	SUBCASE("saturated air: the salt puddle gains water") {
		// (one molal: water's activity about 0.98)
		const double water_g = 0.95 * (brim_ml(0.0728, 1150.0) + 8.0);
		auto ui = room_of(20.0, 100.0, "{\"water\": {\"g\": " + std::to_string(water_g) + "}, \"copper_sulfate_aq\": {\"mol\": " + std::to_string(water_g / 1000.0) + "}}");
		const lab::LabView::PuddleView p0 = puddle_made(*ui);
		must(*ui, R"({"do": "wait", "seconds": 600})");
		const lab::LabView::PuddleView p1 = ui->lab().view().puddles.at(0);
		MESSAGE("water " << mol_of(p0.made, "water") << " -> " << mol_of(p1.made, "water") << " mol");
		CHECK(mol_of(p1.made, "water") > mol_of(p0.made, "water"));
		CHECK_FALSE(ui->lab().failed());
	}
	SUBCASE("dry air: the water puddle cools") {
		auto ui = room_of(20.0, 0.0, "{\"water\": {\"g\": " + std::to_string(0.998 * (brim_ml(0.0728, 998.0) + 8.0)) + "}}");
		puddle_made(*ui);
		must(*ui, R"({"do": "wait", "seconds": 600})");
		const lab::LabView::PuddleView p = ui->lab().view().puddles.at(0);
		MESSAGE("the puddle at " << p.made.celsius << " C in a room at 20 C");
		CHECK(p.made.celsius < 19.95);
		CHECK(p.made.celsius > 19.0); // (the plate under it holds it: 0.34 K under the room where its conduction pays the evaporation's heat)
		CHECK_FALSE(ui->lab().failed());
	}
}
