// Every vapour condenses on a cold wall (GAME_SPEC §11 "Deposits", Stage 441): the room's humid air on a cold vessel's
// outside (dew), as frost under 0 C; a hot vessel's steam on its own cooler upper walls, its drops held on the glass up to
// their hold and the rest run back; nothing made or lost.
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_print.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"
#include "sparse.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>

namespace {

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

// what its walls hold of a species, mol: outside, inside, or both
double on(const lab::ItemView &v, const std::string &species, int side = 0) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == species && (side == 0 || (side > 0) == d.outside) ? d.mol : 0.0;
	}
	return mol;
}

// what it holds of water in any phase, mol (not on its walls)
double water_in(const lab::ItemView &v) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		mol += (s.species == "water" || s.species == "ice" || s.species == "steam") && !s.wall ? s.mol : 0.0;
	}
	return mol;
}

std::string bench(const std::string &contents, double celsius) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": )" +
		std::to_string(celsius) + R"(, "contents": )" + contents + "}]}";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

constexpr double WATER_G = 18.01528;

// two linear sRGB colours apart on the eye metric (test_things.cpp's)
double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

// a print's strokes in the scene, by its body's id (ui_compose.cpp's `thing`, its tag optics_scene.cpp's): each one's half
// width and how much it lets through (none: no such body); its rectangle
struct Drawn {
	std::vector<std::pair<float, float>> strokes;
	float rect[4] = {};
	bool found = false;
};
Drawn drawn(const lab::OpticsScene &scene, const std::string &id) {
	namespace L = lab::optics_layout;
	Drawn out;
	const float tag = static_cast<float>(1 + (std::hash<std::string>{}(id) % ((1u << 20) - 1)));
	if (scene.table.empty()) {
		return out;
	}
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		const float *form = &scene.table[at + static_cast<size_t>(L::FORM) * 4];
		if (scene.table[at + static_cast<size_t>(L::IDS) * 4] != tag || form[0] != 4.0f || form[3] > -0.5f) {
			continue;
		}
		const int start = static_cast<int>(scene.table[at + static_cast<size_t>(L::MORE) * 4] + 0.5f);
		const float n = scene.images[static_cast<size_t>(start) * 4];
		if (n < 0.0f) {
			out.found = true;
			std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, out.rect);
			const size_t strokes = static_cast<size_t>(start + 2 + L::PRINT_BUCKETS / 4);
			for (int k = 0; k < static_cast<int>(-n); ++k) {
				const float *own = &scene.images[(strokes + static_cast<size_t>(k) * 2 + 1) * 4];
				out.strokes.emplace_back(own[0], own[1]);
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("measured: the hold of a liquid's dew on glass: Beysens's coverage, caps of its angle sliding at a share of its capillary length (Stage 441)") {
	// water at 27 degrees (glass as it comes): some 0.1 mm held, its drops covering 86 % of the glass
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	CHECK(lab::walls::dew_cos("water", 1.0) == doctest::Approx(c));
	CHECK(lab::walls::dew_cos("ethanol", 1.0) == 1.0); // (its own: it wets glass)
	CHECK(lab::walls::dew_coverage(0.0) == doctest::Approx(0.55)); // hemispheres (Beysens's 55 %)
	CHECK(lab::walls::dew_coverage(c) == doctest::Approx(0.865));
	const double hold = lab::walls::dew_hold_m(0.0728, 998.2, c);
	MESSAGE("water's dew holds " << hold * 1e6 << " g/m^2 before it runs");
	CHECK(hold > 0.8e-4);
	CHECK(hold < 1.4e-4);
	CHECK(lab::walls::dew_hold_m(0.0223, 789.0, 1.0) == 0.0); // a liquid that wets it wholly holds none: a film runs
	// the drops' mean radius at the hold: the sliding radius (Leonard and Vandewalle's 1 mm, at their water's 2.67 mm
	// capillary length: water's at 20 C, 2.72 mm, gives 1.02 mm)
	CHECK(lab::walls::dew_radius_m(hold, c) == doctest::Approx(0.3745 * std::sqrt(0.0728 / (998.2 * 9.80665))).epsilon(1e-9));
	CHECK(std::fabs(lab::walls::dew_radius_m(hold, c) - 1.0e-3) < 0.05e-3);
}

TEST_CASE("condensation: a beaker of ice water in the room's humid air takes dew on its outside, as the analogy has it, from the room's air; none inside (Stage 441)") {
	auto l = open(bench(R"({"ice": {"g": 60}, "water": {"g": 60}})", 0.0));
	const auto air_steam = [&] {
		const lab::LabView view = l->view();
		return view.air_mol.count("steam") != 0 ? view.air_mol.at("steam") : 0.0;
	};
	ok(*l, R"({"do": "wait", "seconds": 1})");
	const double steam_before = air_steam(), water_before = water_in(*find(l->view(), "beaker"));
	ok(*l, R"({"do": "wait", "seconds": 600})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	const double out_g = on(*b, "water", 1) * WATER_G, in_g = on(*b, "water", -1) * WATER_G, frost_g = on(*b, "ice") * WATER_G;
	MESSAGE("in ten minutes: " << out_g * 1e3 << " mg of dew on its outside, " << in_g * 1e3 << " mg inside, " << frost_g * 1e3 << " mg of frost; its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C; the room's steam " << (steam_before - air_steam()) * WATER_G * 1e3 << " mg less");
	// 20 C at 45 %: a dew point of 7.7 C; glass near 0 C takes some 40 g/m^2 an hour over its cold part (some 150 cm^2)
	CHECK(out_g > 0.05);
	CHECK(out_g < 1.0);
	CHECK(frost_g == 0.0); // (its glass over 0 C)
	// what the room's air lost is its dew and what went into the beaker by its mouth
	const double mouth_g = (water_in(*b) - water_before) * WATER_G;
	MESSAGE("by its mouth: " << mouth_g * 1e3 << " mg");
	CHECK((steam_before - air_steam()) * WATER_G == doctest::Approx(out_g + in_g + mouth_g).epsilon(0.01));
}

TEST_CASE("condensation: a beaker of hot water: its steam condenses on its own cooler upper walls, held there up to its hold, the rest run back into it; nothing made or lost (Stage 441)") {
	auto l = open(bench(R"({"water": {"g": 100}})", 90.0));
	ok(*l, R"({"do": "wait", "seconds": 1})");
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	MESSAGE("in two minutes: " << on(*b, "water", -1) * WATER_G * 1e3 << " mg of dew inside its walls, " << on(*b, "water", 1) * WATER_G * 1e3 << " mg outside; its water " << b->celsius << " C, its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C");
	CHECK(on(*b, "water", -1) > 0.0);
	// no ring holds more than its hold (and a step's condensing)
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	const double hold_m = lab::walls::dew_hold_m(0.0608, 965.0, std::cos(27.0 * 3.14159265358979323846 / 180.0));
	for (const lab::ItemView::Deposit &d : b->deposits) {
		if (d.species == "water" && !d.outside) {
			CHECK(d.cm3 <= 1.5 * rings[d.ring].inside_cm2 * hold_m * 1e2);
		}
	}
}

// (Stage 441, found by the demo's golden run: its monitor closed the valve "below 12 g of water" counting the flask's
// walls' 2 g of dew, so it boiled 2 g further and its crystals overheated) a vessel's water as a tutorial, a monitor or
// a readout reads it is its contents', not what its walls hold
TEST_CASE("condensation: a vessel's water as its checks and monitors read it is its contents', not its walls' dew; with \"walls\", its walls' too (Stage 441)") {
	auto l = open(bench(R"({"water": {"g": 100}})", 90.0));
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	REQUIRE(on(*b, "water", -1) > 0.0);
	double contents = 0.0, mol = 0.0;
	for (const lab::SubstanceView &s : b->contents) {
		contents += s.species == "water" && !s.wall ? s.g : 0.0;
		mol += s.species == "water" && !s.wall ? s.mol : 0.0;
	}
	CHECK(lab::grams(*b, "water") == contents);
	CHECK(lab::mol_of(b->contents, "water") == mol);
	const lab::SubstanceView *row = lab::substance(*b, "water");
	REQUIRE(row != nullptr);
	CHECK(!row->wall);
	// and with "walls": a vessel dry to its glass (a crucible dried for weighing: the gravimetric experiment's "dry")
	CHECK(lab::grams_on_walls(*b, "water") == doctest::Approx(on(*b, "water", 0) * WATER_G).epsilon(1e-4)); // (the table's 18.015 g/mol)
	CHECK(lab::grams_on_walls(*b, "water") > 0.0);
}

TEST_CASE("condensation: a beaker of ice at -15 C takes frost, not dew, on its outside (Stage 441)") {
	auto l = open(bench(R"({"ice": {"g": 120}})", -15.0));
	ok(*l, R"({"do": "wait", "seconds": 300})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	MESSAGE("in five minutes: " << on(*b, "ice", 1) * WATER_G * 1e3 << " mg of frost on its outside, " << on(*b, "water", 1) * WATER_G * 1e3 << " mg of dew; its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C");
	CHECK(on(*b, "ice", 1) > 0.0);
}

TEST_CASE("condensation: saved and loaded with dew on its walls, the lab goes on as it would have, digest for digest (Stage 441)") {
	auto l = open(bench(R"({"water": {"g": 100}})", 90.0));
	ok(*l, R"({"do": "wait", "seconds": 60})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "wait", "seconds": 30})");
	ok(*again, R"({"do": "wait", "seconds": 30})");
	CHECK(again->digest() == l->digest());
}

// (Stage 441, decision 6; the user's "beads growing from mist") a ring of dew on a test tube grown in small steps of its depth
// from nothing to past its hold: every site's drop moves, widens and clears a little at each step, none comes but from
// nothing; what the face stops (its drops' area by how much each stops) whitens fast as a mist, then clears as its drops
// grow to beads; at the hold its drops are beads of their mean radius, fewer than its sites
TEST_CASE("dew's drops: a smooth change of its depth is a smooth change of every drop, from a whitening mist to fewer, larger, clearer beads (R-LIQ-8's row for dew) (Stage 441)") {
	const lab::glass::Vessel *g = lab::glass::find("test_tube", 18.0);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	REQUIRE(rings.size() > 3);
	const lab::walls::Ring &r = rings[2];
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	const double hold_cm = lab::walls::dew_hold_m(0.0728, 998.2, c) * 100.0;
	const double area = r.outside_cm2;
	const auto by_site = [&](double depth_cm) {
		std::map<long long, lab::print::Stroke> out;
		for (const lab::print::Stroke &st : lab::print::deposit(*g, rings, { { 2, depth_cm * area, true, true, c } }, lab::print::seed_of("tube"))) {
			out[std::llround(st.y0 * 1e9)] = st;
		}
		return out;
	};
	// what the face as seen stops: each drop's disc by what it stops, over the face's width by its height
	const double seen = 2.0 * g->radius_outside(0.5 * (r.from + r.to)) * (r.to - r.from);
	const auto stopped = [&](const std::map<long long, lab::print::Stroke> &drops) {
		double sum = 0.0;
		for (const auto &[y, st] : drops) {
			CHECK(st.clear > 0.0); // (every drop lets some light through)
			CHECK(st.clear <= 1.0);
			sum += M_PI * st.half * st.half * (1.0 - st.clear);
		}
		return sum / seen;
	};
	CHECK(by_site(0.0).empty());
	// from a nm to twice the hold, each step `factor` times the last's depth
	struct Sweep {
		double peak = 0.0, peak_at = 0.0, last = 0.0, move = 0.0, came = 0.0, gone = 0.0, step = 0.0;
	};
	const auto sweep = [&](double factor) {
		Sweep out;
		std::map<long long, lab::print::Stroke> was;
		for (double depth = 1e-7; depth < 2.0 * hold_cm; depth *= factor) {
			const std::map<long long, lab::print::Stroke> now = by_site(depth);
			for (const auto &[y, st] : now) {
				const auto before = was.find(y);
				if (before == was.end()) {
					out.came = was.empty() ? out.came : std::max(out.came, (1.0 - st.clear) * st.half); // one that comes: as faint and small as a step's growth
					continue;
				}
				const lab::print::Stroke &b = before->second;
				out.move = std::max({ out.move, std::abs(st.x0 - b.x0), std::abs(st.y0 - b.y0), std::abs(st.half - b.half), std::abs(st.clear - b.clear) });
			}
			for (const auto &[y, st] : was) {
				if (now.find(y) == now.end()) {
					out.gone = std::max(out.gone, (1.0 - st.clear) * st.half); // one that leaves: through nothing
				}
			}
			const double s = stopped(now);
			out.step = std::max(out.step, std::abs(s - out.last));
			if (s > out.peak) {
				out.peak = s;
				out.peak_at = depth;
			}
			out.last = s;
			was = now;
		}
		return out;
	};
	const Sweep coarse = sweep(1.004), fine = sweep(1.002);
	MESSAGE("dew on a test tube's ring: whitest " << coarse.peak << " of the face stopped at " << coarse.peak_at * 1e4 << " g/m^2; at twice its hold " << coarse.last << "; the most a step of 0.4 % moves a drop " << coarse.move << " cm (of 0.2 %: " << fine.move << "), one comes " << coarse.came << ", one goes " << coarse.gone);
	// a step moves a drop by an eighth of a pixel at most (6 px a cm), and half the step half as far: continuous
	CHECK(coarse.move < 0.02);
	CHECK(fine.move < 0.6 * coarse.move);
	CHECK(coarse.came < 0.002);
	CHECK(fine.came <= 0.6 * coarse.came);
	CHECK(coarse.gone < 0.002);
	CHECK(fine.gone <= 0.6 * coarse.gone);
	CHECK(coarse.step < 0.01);
	CHECK(fine.step < 0.6 * coarse.step);
	CHECK(coarse.peak > 0.3); // a whitening mist
	CHECK(coarse.peak_at < 0.1 * hold_cm); // early
	CHECK(coarse.last < 0.5 * coarse.peak); // then clearer beads
	// at the hold: beads of the mean radius (1 mm), fewer than the sites the mist was
	const std::map<long long, lab::print::Stroke> mist = by_site(0.01 * hold_cm), beads = by_site(hold_cm);
	CHECK(beads.size() < mist.size());
	double widest = 0.0;
	for (const auto &[y, st] : beads) {
		widest = std::max(widest, st.half);
	}
	CHECK(widest == doctest::Approx(lab::walls::dew_radius_m(hold_cm * 0.01, c) * 100.0).epsilon(0.05));
}

// (Stage 441) the pass reads up to 96 strokes that begin within the longest's reach of a place (PRINT_TRIED): every
// glassware vessel's dew, each ring held full inside and out, holds fewer
TEST_CASE("dew's drops: fewer than the pass reads at any place, on every vessel, at every depth to its hold (Stage 441)") {
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	const double hold_cm = lab::walls::dew_hold_m(0.0728, 998.2, c) * 100.0;
	size_t vessels = 0;
	for (const lab::glass::Offer &o : lab::glass::offered()) {
		for (const double ml : o.ml) {
			const lab::glass::Vessel *g = lab::glass::find(o.kind, ml);
			if (g == nullptr || g->height <= 0.0) {
				continue;
			}
			const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
			for (const bool outside : { false, true }) {
				for (const double share : { 0.01, 0.3, 1.0 }) {
					std::vector<lab::print::Coat> coats;
					for (size_t k = 0; k < rings.size(); ++k) {
						coats.push_back({ k, share * hold_cm * (outside ? rings[k].outside_cm2 : rings[k].inside_cm2), outside, true, c });
					}
					const std::vector<lab::print::Stroke> strokes = lab::print::deposit(*g, rings, coats, lab::print::seed_of("tube"));
					if (strokes.empty()) {
						continue;
					}
					++vessels;
					std::vector<double> lo;
					double longest = 0.0;
					for (const lab::print::Stroke &st : strokes) {
						lo.push_back(std::min(st.y0, st.y1) - st.half);
						longest = std::max(longest, std::abs(st.y1 - st.y0) + 2.0 * st.half);
					}
					std::sort(lo.begin(), lo.end());
					size_t most = 0;
					for (size_t a = 0, b = 0; b < lo.size(); ++b) {
						while (lo[b] - lo[a] > longest) {
							++a;
						}
						most = std::max(most, b - a + 1);
					}
					INFO(o.kind << " " << ml << " mL, " << (outside ? "outside" : "inside") << ", " << share << " of its hold: " << strokes.size() << " drops");
					CHECK(most < 80);
				}
			}
		}
	}
	CHECK(vessels > 30);
}

// (Stage 441, test at a person's pace) the experiment on the screen, watched as a person does: the clock sped up to 10x for
// a minute and a half of the lab's. The ice water's outside takes dew, drawn as drops that let light through, whitening
// a little at each frame and never at once; the freezer's ice takes white frost, opaque crystals; the hot water's steam
// its own upper walls inside; the pass draws the dew as the truth
TEST_CASE("condensation: the dew experiment at a person's pace: dew drawn on the ice water's outside, whitening a little each frame; frost on the freezer's ice; the steam on the hot beaker's walls inside; the pass as the truth (Stage 441)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/dew.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto pause = [&](double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	// what a print stops of the face it is on, in px^2: each drop's disc by what it stops
	const auto stopped = [](const Drawn &d) {
		double sum = 0.0;
		for (const auto &[half, clear] : d.strokes) {
			sum += 3.14159265358979323846 * half * half * (1.0 - clear);
		}
		return sum;
	};
	std::string missed;
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:10", missed), missed);
	double was = stopped(drawn(ui->optics(), "sweating/deposit/water")), most = 0.0;
	for (int k = 0; k < 9 * 60; ++k) {
		ui->frame(1.0 / 60.0);
		const double now = stopped(drawn(ui->optics(), "sweating/deposit/water"));
		most = std::max(most, std::abs(now - was));
		was = now;
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *sweating = find(view, "sweating"), *frosted = find(view, "frosted"), *steamed = find(view, "steamed");
	REQUIRE(sweating != nullptr);
	REQUIRE(frosted != nullptr);
	REQUIRE(steamed != nullptr);
	const Drawn dew = drawn(ui->optics(), "sweating/deposit/water"), frost = drawn(ui->optics(), "frosted/deposit/ice"), steam = drawn(ui->optics(), "steamed/deposit/water");
	MESSAGE("after 90 s of the lab's: " << on(*sweating, "water", 1) * WATER_G * 1e3 << " mg of dew on the ice water's outside (" << dew.strokes.size() << " drops, " << was << " px^2 stopped, at most " << most << " a frame); "
			<< on(*frosted, "ice", 1) * WATER_G * 1e3 << " mg of frost (" << frost.strokes.size() << " crystals); " << on(*steamed, "water", -1) * WATER_G * 1e3 << " mg inside the hot beaker (" << steam.strokes.size() << " drops)");
	CHECK(on(*sweating, "water", 1) > 0.0);
	CHECK(on(*frosted, "ice", 1) > 0.0);
	CHECK(on(*steamed, "water", -1) > 0.0);
	REQUIRE(dew.found);
	REQUIRE(frost.found);
	CHECK(steam.found);
	for (const auto &[half, clear] : dew.strokes) {
		CHECK(clear > 0.0f); // dew lets light through
	}
	for (const auto &[half, clear] : frost.strokes) {
		CHECK(clear == 0.0f); // frost is opaque
	}
	CHECK(was > 0.0);
	CHECK(most < 0.05 * was); // a little at each frame
	// the pass as the truth over the dew (a pixel in four each way, at most 150; under the sanitizers sparsely, as Stage
	// 443's coat: every third of those each way, at most a ninth as many, half the rays across)
	const lab::OpticsScene &scene = ui->optics();
	const int stride = 4 * sparse(), sampled = 150 / (sparse() * sparse()), rays = 8 / std::min(sparse(), 2);
	int compared = 0, over = 0;
	for (int y = static_cast<int>(dew.rect[1]); y < static_cast<int>(dew.rect[1] + dew.rect[3]) && compared < sampled; y += stride) {
		for (int x = static_cast<int>(dew.rect[0]); x < static_cast<int>(dew.rect[0] + dew.rect[2]) && compared < sampled; x += stride) {
			if (lab::optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			double shown[3], truth[3];
			lab::optics_truth(scene, x, y, shown);
			lab::optics_area_truth(scene, x, y, rays, truth);
			over += eye(shown, truth) >= lab::EYE_VISIBLE ? 1 : 0;
			++compared;
		}
	}
	MESSAGE(compared << " pixels of the dew, " << over << " over the eye's least");
	CHECK(compared > 0);
	CHECK(over * 20 <= compared);
}
