// Every vapour condenses on a cold wall (GAME_SPEC §11 "Deposits", Stage 441): the room's humid air on a cold vessel's
// outside (dew), as frost under 0 C; a hot vessel's steam on its own cooler upper walls, its drops held on the glass up to
// their hold and the rest run back; nothing made or lost.
#include "chem/optics.hpp"
#include "chem/thermo.hpp"
#include "lab/coat.hpp"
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
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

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

std::string bench(const std::string &contents, double celsius, bool sealed = false) {
	const std::string shut = sealed ? R"(, "air_changes_per_h": 0)" : "";
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000)" + shut + R"(}, "items": [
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

// a coat texture's block in the scene, by its body's id (ui_compose.cpp's `thing`, its tag optics_scene.cpp's), and its
// rectangle (none: no such body, or not a texture)
struct Drawn {
	std::vector<float> block;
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
	int b = static_cast<int>(scene.table[0]) - 1;
	while (b >= 0 && scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4] != tag) {
		--b;
	}
	if (b < 0) {
		return out;
	}
	const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
	const float *form = &scene.table[at + static_cast<size_t>(L::FORM) * 4];
	if (form[0] != 4.0f || form[3] > -1.5f) {
		return out;
	}
	const size_t start = static_cast<size_t>(scene.table[at + static_cast<size_t>(L::MORE) * 4] + 0.5f) * 4;
	const size_t rings = static_cast<size_t>(scene.images[start + 1]);
	out.block.assign(scene.images.begin() + static_cast<std::ptrdiff_t>(start),
			scene.images.begin() + static_cast<std::ptrdiff_t>(start + static_cast<size_t>(lab::coat::HEAD_VECS + lab::coat::RING_VECS * static_cast<int>(rings)) * 4));
	std::copy_n(&scene.table[at + static_cast<size_t>(L::RECT) * 4], 4, out.rect);
	out.found = true;
	return out;
}

// what a coat's texture is at a place of the screen: cover, stopped, its turn of a ray (across, down)
struct Seen {
	double cover = 0.0, stopped = 0.0, tx = 0.0, ty = 0.0;
};
Seen seen(const std::vector<float> &block, double x, double y, double fine = 0.25) {
	double o[4];
	lab::optics_coat(block, x, y, fine, o);
	return { o[0], o[1], o[2], o[3] };
}

// a beaker's dew as a block: every ring of its outside (or inside) holding `depth_cm` of water, its foot at the screen's
// (0, 0), `px_cm` pixels a cm, upright; `above`: an inside's liquid's top, cm over its foot
std::vector<float> dew_block(const lab::glass::Vessel &g, double depth_cm, double px_cm, bool outside = true, double above = 0.0) {
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(g);
	std::vector<lab::print::Coat> coats;
	for (size_t k = 0; k < rings.size(); ++k) {
		coats.push_back({ k, depth_cm * (outside ? rings[k].outside_cm2 : rings[k].inside_cm2), outside, true, c });
	}
	const lab::coat::Texture t = lab::coat::of(g, rings, coats, lab::coat::Kind::Drops, 12345u, above, 1.333, 0.0);
	lab::coat::Placed p;
	p.px_cm = px_cm;
	return lab::coat::block(t, p);
}


} // namespace

TEST_CASE("condensation: a coat's change says every height where what is drawn of it changed, its drawn box's ends too: a ring wet where its neighbours are dry reaches their far ends (Stage 1070, O12)") {
	// (O12, Stage 924's bowl: a flask's first ring 0.604 cm tall; a ray through its foot met the coat once the ring above
	// it was wet, while the change said only from that ring's neighbour's middle, so the beam kept there was traced with
	// none: biased, not noisy)
	constexpr size_t HEAD = static_cast<size_t>(lab::coat::HEAD_VECS) * 4, RING = static_cast<size_t>(lab::coat::RING_VECS) * 4;
	for (const auto &[name, ml] : std::vector<std::pair<std::string, int>>{ { "conical_flask", 250 }, { "beaker", 250 }, { "round_flask", 250 }, { "test_tube", 18 } }) {
		CAPTURE(name);
		const lab::glass::Vessel *g = lab::glass::find(name, ml);
		REQUIRE(g != nullptr);
		const std::vector<float> wet = dew_block(*g, 20.0e-4, 60.0, false);
		const size_t rings = (wet.size() - HEAD) / RING;
		REQUIRE(rings >= 3);
		std::vector<float> dry = wet;
		for (size_t k = 0; k < rings; ++k) {
			std::fill_n(dry.begin() + static_cast<std::ptrdiff_t>(HEAD + k * RING + 4), 4, 0.0f);
		}
		for (size_t k = 0; k < rings; ++k) {
			CAPTURE(k);
			// ring k alone wet, the rest dry; and dry again
			std::vector<float> one = dry;
			std::copy_n(wet.begin() + static_cast<std::ptrdiff_t>(HEAD + k * RING + 4), 4, one.begin() + static_cast<std::ptrdiff_t>(HEAD + k * RING + 4));
			for (const auto &[was, now] : std::vector<std::pair<const std::vector<float> *, const std::vector<float> *>>{ { &dry, &one }, { &one, &dry } }) {
				double from = 0.0, to = 0.0, lo = 0.0, hi = 0.0, lo0 = 0.0, hi0 = 0.0;
				REQUIRE(lab::coat::changed(*was, *now, from, to));
				const bool drawn = lab::coat::heights(*now, lo, hi), drawn0 = lab::coat::heights(*was, lo0, hi0);
				REQUIRE(drawn != drawn0);
				if (!drawn) {
					lo = lo0;
					hi = hi0;
				}
				CHECK(from <= lo);
				CHECK(to >= hi);
			}
		}
	}
}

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

TEST_CASE("condensation: a growing coat is drawn ring by ring, each as it was until it can be told from that, and says between which heights it changed (Stage 441)") {
	constexpr size_t HEAD = static_cast<size_t>(lab::coat::HEAD_VECS) * 4, RING = static_cast<size_t>(lab::coat::RING_VECS) * 4;
	constexpr double PX_CM = 60.0;
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	const std::vector<float> was = dew_block(*g, 20.0e-4, PX_CM, false); // (its drops over half a pixel)
	REQUIRE(was.size() >= HEAD + 4 * RING);
	REQUIRE(static_cast<double>(was[HEAD + 4]) * PX_CM > lab::coat::MIST_PX);
	const size_t at = HEAD + 2 * RING;
	// a ten-thousandth more on every ring: none is drawn anew, however the rest goes
	std::vector<float> now = was;
	for (size_t k = HEAD; k < now.size(); k += RING) {
		now[k + 4] *= 1.0001f;
		now[k + 6] *= 0.9999f;
	}
	CHECK(lab::coat::held(was, now, PX_CM) == was);
	// and one ring's drops grown half as large again: that ring alone, and the heights its drops reach
	now[at + 4] = was[at + 4] * 1.5f;
	const std::vector<float> drawn = lab::coat::held(was, now, PX_CM);
	for (size_t k = 0; k < was.size(); ++k) {
		CHECK(drawn[k] == (k >= at && k < at + RING ? now[k] : was[k]));
	}
	double from = 0.0, to = 0.0;
	REQUIRE(lab::coat::changed(was, drawn, from, to));
	const auto middle = [&](size_t ring) { return 0.5 * (static_cast<double>(was[HEAD + ring * RING]) + static_cast<double>(was[HEAD + ring * RING + 1])); };
	CHECK(from < middle(1)); // (what lies between two rings' middles is of both)
	CHECK(to > middle(3));
	CHECK(from > middle(0));
	CHECK_FALSE(lab::coat::changed(was, was, from, to));
	// a mist, its drops under half a pixel, is seen by the light through it alone: more of the glass covered by drops that
	// stop less each is the same mist; more light stopped is not
	std::vector<float> mist = was;
	for (size_t k = HEAD; k < mist.size(); k += RING) {
		mist[k + 4] = 0.005f;
		mist[k + 5] = 0.50f;
		mist[k + 6] = 0.20f;
	}
	std::vector<float> same = mist;
	same[at + 4] = 0.006f;
	same[at + 5] = 0.60f;
	same[at + 6] = 0.50f * 0.20f / 0.60f;
	CHECK(lab::coat::held(mist, same, PX_CM) == mist);
	same[at + 6] = 0.25f;
	CHECK(lab::coat::held(mist, same, PX_CM) != mist);
	// turned, or stood elsewhere, it says nothing of where: all of it changed
	std::vector<float> moved = drawn;
	moved[4] += 1.0f;
	CHECK_FALSE(lab::coat::changed(was, moved, from, to));
}

TEST_CASE("condensation: a beaker of ice water in the room's humid air takes dew on its outside, as the analogy has it, from the room's air; none inside (Stage 441)") {
	auto l = open(bench(R"({"ice": {"g": 60}, "water": {"g": 60}})", 0.0));
	const auto air_steam = [&] {
		const lab::LabView view = l->view();
		return view.air_mol.count("steam") != 0 ? view.air_mol.at("steam") : 0.0;
	};
	// (Stage 1280) the outdoors too: the room's air is vented, so what the room loses is not all that moved. The sum
	// below is the WORLD's air, and it is a stronger claim than the room's alone -- it holds across the vent.
	const auto out_steam = [&] {
		const lab::LabView view = l->view();
		return view.outdoors_mol.count("steam") != 0 ? view.outdoors_mol.at("steam") : 0.0;
	};
	ok(*l, R"({"do": "wait", "seconds": 1})");
	const double steam_before = air_steam(), outside_before = out_steam(),
				 water_before = water_in(*find(l->view(), "beaker"));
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
	// what the air lost -- the room's and the outdoors' together, since the vent moves steam between them -- is its dew
	// and what went into the beaker by its mouth
	const double mouth_g = (water_in(*b) - water_before) * WATER_G;
	const double lost_g = ((steam_before - air_steam()) + (outside_before - out_steam())) * WATER_G;
	MESSAGE("by its mouth: " << mouth_g * 1e3 << " mg; the room's air lost " << (steam_before - air_steam()) * WATER_G * 1e3
							 << " mg and the outdoors " << (outside_before - out_steam()) * WATER_G * 1e3 << " mg");
	CHECK(lost_g == doctest::Approx(out_g + in_g + mouth_g).epsilon(0.01));
}

// (Stage 1280) the two halves of the claim above, which the Inbox asked for because its number was seen first: the old
// form is still exactly true where it was true before, and the new form still catches steam that really goes missing.
TEST_CASE("condensation: in a SEALED room the dew is the room's air alone, as it was before the vent (Stage 1280)") {
	auto l = open(bench(R"({"ice": {"g": 60}, "water": {"g": 60}})", 0.0, true));
	const auto air_steam = [&] {
		const lab::LabView view = l->view();
		return view.air_mol.count("steam") != 0 ? view.air_mol.at("steam") : 0.0;
	};
	const auto out_steam = [&] {
		const lab::LabView view = l->view();
		return view.outdoors_mol.count("steam") != 0 ? view.outdoors_mol.at("steam") : 0.0;
	};
	ok(*l, R"({"do": "wait", "seconds": 1})");
	const double steam_before = air_steam(), outside_before = out_steam(),
				 water_before = water_in(*find(l->view(), "beaker"));
	ok(*l, R"({"do": "wait", "seconds": 600})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	const double out_g = on(*b, "water", 1) * WATER_G, in_g = on(*b, "water", -1) * WATER_G;
	const double mouth_g = (water_in(*b) - water_before) * WATER_G;
	const double room_lost = (steam_before - air_steam()) * WATER_G;
	MESSAGE("sealed: the room's air lost " << room_lost * 1e3 << " mg, the outdoors "
										   << (outside_before - out_steam()) * WATER_G * 1e3 << " mg");
	CHECK(out_g > 0.05); // the dew still forms: a sealed room is not a still one
	// the vent shut, the outdoors gives nothing and takes nothing, so the OLD form holds exactly
	CHECK(outside_before - out_steam() == doctest::Approx(0.0).epsilon(0.01).scale(1e-6));
	CHECK(room_lost == doctest::Approx(out_g + in_g + mouth_g).epsilon(0.01));
}

TEST_CASE("condensation: the dew's balance catches steam that really goes missing (Stage 1280)") {
	// the catalogue's rule (GAME_SPEC §18): a check earns its place by firing on a corrupted trace. Here the trace is
	// corrupted by hand -- the air is told it gave up a twentieth less than it did -- and the balance must refuse it.
	auto l = open(bench(R"({"ice": {"g": 60}, "water": {"g": 60}})", 0.0));
	const auto air_steam = [&] {
		const lab::LabView view = l->view();
		return view.air_mol.count("steam") != 0 ? view.air_mol.at("steam") : 0.0;
	};
	const auto out_steam = [&] {
		const lab::LabView view = l->view();
		return view.outdoors_mol.count("steam") != 0 ? view.outdoors_mol.at("steam") : 0.0;
	};
	ok(*l, R"({"do": "wait", "seconds": 1})");
	const double steam_before = air_steam(), outside_before = out_steam(),
				 water_before = water_in(*find(l->view(), "beaker"));
	ok(*l, R"({"do": "wait", "seconds": 600})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	const double out_g = on(*b, "water", 1) * WATER_G, in_g = on(*b, "water", -1) * WATER_G;
	const double mouth_g = (water_in(*b) - water_before) * WATER_G;
	const double lost_g = ((steam_before - air_steam()) + (outside_before - out_steam())) * WATER_G;
	const double dew_g = out_g + in_g + mouth_g;
	REQUIRE(dew_g > 0.0);
	CHECK(lost_g == doctest::Approx(dew_g).epsilon(0.01)); // the true trace balances
	// and a trace short by a twentieth does not: the balance is tight enough to see a real loss, not only a gross one
	CHECK_FALSE(lost_g * 0.95 == doctest::Approx(dew_g).epsilon(0.01));
	CHECK_FALSE(lost_g * 1.05 == doctest::Approx(dew_g).epsilon(0.01));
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
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_at(*g, b->wall_split_cm); // (Stage 591: its three cells)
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

// (Stage 441, decision 6; the user's "tiny drops that grow, merge and grow fewer") a beaker's dew grown in small steps of
// its depth, from nothing to past its hold, read on the screen at pixels across its face as the pass reads one (4 x 4
// places): every place's cover, what it stops and its turn of a ray change a little at each step, and less at
// half the step (no snap: a drop never comes or
// goes at once; at an octave's end its winner is its parent cell's drop); and its drops coarsen: the edges between them
// along a line are fewer as their mean radius grows, about as one over it
TEST_CASE("dew's drops: a smooth change of its depth is a smooth change of every place, from a mist to fewer, larger drops that turn light (R-LIQ-8's row for dew) (Stage 441)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	const double hold_cm = lab::walls::dew_hold_m(0.0728, 998.2, c) * 100.0;
	const double px_cm = 60.0; // (zoomed some 7 times: drops from under a pixel to some 60 across)
	// points across a 1 cm square at the face's front, 2 to 3 cm up
	std::vector<std::pair<double, double>> at;
	for (int j = 0; j < 20; ++j) {
		for (int i = 0; i < 20; ++i) {
			at.emplace_back((-0.5 + 0.05 * i + 0.013) * px_cm, -(2.0 + 0.05 * j + 0.007) * px_cm);
		}
	}
	const auto read = [&](double depth) {
		const std::vector<float> block = dew_block(*g, depth, px_cm);
		std::vector<Seen> out;
		for (const auto &[x, y] : at) {
			// (a pixel as the pass reads it: 4 x 4 places, each one's edge a quarter of a pixel wide)
			Seen pixel;
			for (int j = 0; j < 4; ++j) {
				for (int i = 0; i < 4; ++i) {
					const Seen one = seen(block, x + (i - 1.5) * 0.25, y + (j - 1.5) * 0.25, 0.25);
					pixel.cover += one.cover / 16.0;
					pixel.stopped += one.stopped / 16.0;
					pixel.tx += one.tx / 16.0;
					pixel.ty += one.ty / 16.0;
				}
			}
			out.push_back(pixel);
		}
		return out;
	};
	CHECK(read(0.0)[0].cover == 0.0);
	struct Sweep {
		double cover = 0.0, stop = 0.0, turn = 0.0, turned = 0.0, at_depth = 0.0;
		size_t at_place = 0;
	};
	const auto sweep = [&](double factor) {
		Sweep out;
		std::vector<Seen> was = read(1e-6);
		for (double depth = 1e-6 * factor; depth < 2.0 * hold_cm; depth *= factor) {
			const std::vector<Seen> now = read(depth);
			for (size_t k = 0; k < now.size(); ++k) {
				if (std::hypot(now[k].tx - was[k].tx, now[k].ty - was[k].ty) > out.turn) {
					out.at_depth = depth;
					out.at_place = k;
				}
				out.cover = std::max(out.cover, std::abs(now[k].cover - was[k].cover));
				out.stop = std::max(out.stop, std::abs(now[k].stopped - was[k].stopped));
				out.turn = std::max(out.turn, std::hypot(now[k].tx - was[k].tx, now[k].ty - was[k].ty));
				out.turned = std::max(out.turned, std::hypot(now[k].tx, now[k].ty));
			}
			was = now;
		}
		return out;
	};
	const Sweep coarse = sweep(1.02), fine = sweep(1.01);
	MESSAGE("dew on a beaker, its depth in steps of 2 %: the most a place's cover changes " << coarse.cover << " (of 1 %: " << fine.cover << "), what it stops " << coarse.stop << " (" << fine.stop << "), its turn " << coarse.turn << " rad (" << fine.turn << "); the most turned " << coarse.turned << " rad; its turn's most at " << fine.at_depth * 1e4 << " um, place " << fine.at_place << " (" << at[fine.at_place].first << ", " << at[fine.at_place].second << ")");
	CHECK(coarse.turned > 0.1); // its drops turn light, as lenses
	// (a drop's edge moves 2 % of its radius a step: past the hold, drops some 100 px across, more than a pixel, so a pixel's
	// cover may pass from none to whole; what it stops and its turn are held, and every change halves with the step)
	CHECK(coarse.stop < 0.25);
	CHECK(coarse.turn < 0.25);
	CHECK(fine.cover < 0.65 * coarse.cover);
	CHECK(fine.stop < 0.65 * coarse.stop);
	CHECK(fine.turn < 0.65 * coarse.turn);
	// coarsening: along lines up the face, sampled finer than any drop's edge, the edges between drops (a jump in the
	// turn) a cm, at three depths whose mean radii are 0.2, 0.4 and 0.8 mm
	const auto edges = [&](double radius_cm) {
		const double depth = hold_cm * radius_cm / (lab::walls::dew_radius_m(hold_cm * 0.01, c) * 100.0);
		const double px = 400.0;
		const std::vector<float> block = dew_block(*g, depth, px);
		double count = 0.0, cm = 0.0;
		for (int line = 0; line < 8; ++line) {
			const double x = (-0.4 + 0.1 * line) * px;
			Seen last = seen(block, x, -2.0 * px, 0.5);
			for (double y = 2.0025; y < 7.0; y += 0.0025) {
				const Seen now = seen(block, x, -y * px, 0.5);
				count += std::hypot(now.tx - last.tx, now.ty - last.ty) > 0.15 ? 1.0 : 0.0;
				last = now;
			}
			cm += 5.0;
		}
		return count / cm;
	};
	const double small = edges(0.02), middle = edges(0.04), large = edges(0.08);
	MESSAGE("edges between drops a cm, at a mean radius of 0.2, 0.4, 0.8 mm: " << small << ", " << middle << ", " << large);
	CHECK(small > 1.4 * middle);
	CHECK(middle > 1.4 * large);
	CHECK(large > 0.0);
}

// (Stage 441; the user's "the fog below the water") a hot beaker's steam on its walls inside: none of its drops under its
// liquid's top, where the glass is the liquid's, and its drops there from just over it
TEST_CASE("dew's drops: a coat inside never reaches under its liquid's top (Stage 441)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	const double hold_cm = lab::walls::dew_hold_m(0.0728, 998.2, c) * 100.0;
	const double px_cm = 100.0, above = 3.5;
	const std::vector<float> block = dew_block(*g, hold_cm, px_cm, false, above);
	double under = 0.0, over = 0.0;
	for (int i = 0; i < 200; ++i) {
		for (int j = 0; j < 60; ++j) {
			const double x = (-3.0 + 0.03 * i) * px_cm, y_cm = above - 0.6 + 0.02 * j + 0.001;
			const Seen s = seen(block, x, -y_cm * px_cm);
			(y_cm < above ? under : over) += s.cover + std::hypot(s.tx, s.ty);
		}
	}
	MESSAGE("inside a hot beaker: under its water " << under << ", over it " << over);
	CHECK(under == 0.0);
	CHECK(over > 0.0);
}

// (Stage 441; the user's "based on actual data") frost's layer as measured: its thickness from its mass by Okoroafor and
// Newborough's thickness and Hermes et al.'s density, its optical depth by its grains, the frozen drops' size; and a
// freezing mixture's glass in humid air takes as much frost as a cold plate is measured to (docs/DATA_SOURCES.md
// "Frost's layer")
TEST_CASE("measured: frost's layer: its thickness and density as measured; a freezing mixture's glass in a humid room frosts as a cold plate does (Stage 441)") {
	// Okoroafor and Newborough at 80 % (Sommers et al. eq. 7): 0.20 t^0.5 mm; Hermes's density 2.2 Ja^-1.5 sqrt(t), Ja 1.15
	for (const double minutes : { 1.0, 5.0, 10.0, 30.0 }) {
		const double rho = 2.2 * std::pow(1.15, -1.5) * std::sqrt(60.0 * minutes), delta_m = 0.20e-3 * std::sqrt(minutes);
		const double g_m2 = rho * delta_m * 1e3;
		CHECK(lab::coat::frost_layer_cm(g_m2) == doctest::Approx(delta_m * 100.0).epsilon(0.01));
	}
	// grains of the frozen drops' radius (63.0 um across): tau 1 at 19.3 g/m^2
	CHECK(lab::coat::frost_tau(19.26) == doctest::Approx(1.0).epsilon(0.01));
	CHECK(lab::coat::frost_stop(lab::coat::frost_layer_cm(19.26), 1.0) == doctest::Approx(1.0 - std::exp(-1.0)).epsilon(0.15));
	// a beaker of ice and salt in a room at 20 C and 80 % humidity: its frost's layer after 5 and 10 minutes where its
	// mixture stands, against a plate at -10 C at 80 % (0.45, 0.63 mm) and one at -15 C at 60 % (Song et al.: 0.76 mm at 10)
	auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "humidity_pct": 80, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 0,
		 "contents": {"ice": {"g": 110, "particles": 2000}, "water": {"g": 15}, "sodium_chloride": {"g": 40, "particles": 1000000}}}]})");
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const auto layer_mm = [&](const lab::ItemView &b) {
		const std::vector<lab::walls::Ring> rings = lab::walls::rings_at(*g, b.wall_split_cm); // (Stage 591: its wall as it stands)
		double most = 0.0; // (its thickest ring's)
		for (size_t k = 0; k < rings.size(); ++k) {
			double cm3 = 0.0;
			for (const lab::ItemView::Deposit &d : b.deposits) {
				cm3 += d.ring == k && d.species == "ice" && d.outside ? d.cm3 : 0.0;
			}
			most = std::max(most, lab::coat::frost_layer_cm(cm3 * lab::coat::ICE_G_CM3 / rings[k].outside_cm2 * 1e4) * 10.0);
		}
		return most;
	};
	ok(*l, R"({"do": "wait", "seconds": 300})");
	const double at5 = layer_mm(*find(l->view(), "beaker"));
	const double c5 = find(l->view(), "beaker")->celsius;
	ok(*l, R"({"do": "wait", "seconds": 300})");
	const double at10 = layer_mm(*find(l->view(), "beaker"));
	const double c10 = find(l->view(), "beaker")->celsius;
	MESSAGE("a freezing mixture's frost: " << at5 << " mm at 5 minutes (" << c5 << " C), " << at10 << " mm at 10 (" << c10 << " C)");
	CHECK(c10 < -10.0); // (still a freezing mixture)
	CHECK(at5 > 0.5 * 0.45);
	CHECK(at5 < 2.0 * 0.45);
	CHECK(at10 > 0.5 * 0.63);
	CHECK(at10 < 2.0 * 0.76);
}

// (Stage 441; the user's "frost like iodine's, as ice crystals, with some refraction") a frost's texture: six-armed
// crystals on the glass, each letting some light through and turning it, more of the glass as more is grown
TEST_CASE("frost's crystals: translucent, turning light; more of the glass as more is grown (Stage 441)") {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	const auto block_of = [&](double cm3_per_cm2) {
		std::vector<lab::print::Coat> coats;
		for (size_t k = 0; k < rings.size(); ++k) {
			coats.push_back({ k, cm3_per_cm2 * rings[k].outside_cm2, true, false, 1.0 });
		}
		const lab::coat::Texture t = lab::coat::of(*g, rings, coats, lab::coat::Kind::Crystals, 777u, 0.0, 1.31, 0.0);
		lab::coat::Placed p;
		p.px_cm = 400.0;
		return lab::coat::block(t, p);
	};
	const auto read = [&](const std::vector<float> &block) {
		double cover = 0.0, stopped = 0.0, turned = 0.0;
		int n = 0;
		for (int i = 0; i < 120; ++i) {
			for (int j = 0; j < 120; ++j) {
				const Seen s = seen(block, (-0.6 + 0.01 * i) * 400.0, -(3.0 + 0.01 * j) * 400.0, 0.5);
				cover += s.cover;
				stopped += s.stopped;
				turned += std::hypot(s.tx, s.ty) > 0.01 ? 1.0 : 0.0;
				++n;
			}
		}
		return std::array<double, 3>{ cover / n, stopped / n, turned / n };
	};
	const std::array<double, 3> thin = read(block_of(2e-4)), thick = read(block_of(2e-3));
	MESSAGE("frost: covering " << thin[0] << " then " << thick[0] << " of the glass, stopping " << thin[1] << " then " << thick[1] << ", turning light at " << thin[2] << " then " << thick[2]);
	CHECK(thin[0] > 0.0);
	CHECK(thick[0] > 1.5 * thin[0]);
	CHECK(thick[1] < 0.9); // (translucent: a thin layer lets some through)
	CHECK(thick[1] > 0.0);
	CHECK(thick[2] > 0.0); // and turns it
}
// (Stage 441, test at a person's pace) the experiment on the screen, watched as a person does: the clock sped up to 10x for
// a minute and a half of the lab's. The ice water's outside takes dew, drawn as drops that let light through and turn it,
// its mist a little more at each frame and never at once; the freezing mixture takes frost, a layer of crystals; the hot
// water's steam its own upper walls inside, none under its water's top; the pass draws the dew as the truth
TEST_CASE("condensation: the dew experiment at a person's pace: dew drawn on the ice water's outside, a little more each frame; frost on the freezing mixture's glass; the steam on the hot beaker's walls inside, over its water; the pass as the truth (Stage 441)") {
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
	// what a coat stops over its rectangle, px^2: its texture read at a pixel in three each way
	const auto stopped = [](const Drawn &d) {
		double sum = 0.0;
		for (float y = d.rect[1]; y < d.rect[1] + d.rect[3]; y += 3.0f) {
			for (float x = d.rect[0]; x < d.rect[0] + d.rect[2]; x += 3.0f) {
				sum += 9.0 * seen(d.block, x + 0.5, y + 0.5, 1.0).stopped;
			}
		}
		return sum;
	};
	std::string missed;
	pause(1.5);
	REQUIRE_MESSAGE(lab::tap(*ui, "speed:10", missed), missed);
	double was = 0.0, most = 0.0;
	for (int k = 0; k < 9 * 60; ++k) {
		ui->frame(1.0 / 60.0);
		if (k % 6 != 5) {
			continue; // (read every tenth of a second's frame: a person's glance)
		}
		const double now = stopped(drawn(ui->optics(), "sweating/deposit/water"));
		most = std::max(most, std::abs(now - was) / 6.0);
		was = now;
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *sweating = find(view, "sweating"), *frosted = find(view, "frosted"), *steamed = find(view, "steamed");
	REQUIRE(sweating != nullptr);
	REQUIRE(frosted != nullptr);
	REQUIRE(steamed != nullptr);
	const Drawn dew = drawn(ui->optics(), "sweating/deposit/water"), frost = drawn(ui->optics(), "frosted/deposit/ice"), steam = drawn(ui->optics(), "steamed/deposit/water/in");
	MESSAGE("after 90 s of the lab's: " << on(*sweating, "water", 1) * WATER_G * 1e3 << " mg of dew on the ice water's outside (" << was << " px^2 stopped, at most " << most << " a frame); "
			<< on(*frosted, "ice", 1) * WATER_G * 1e3 << " mg of frost; " << on(*steamed, "water", -1) * WATER_G * 1e3 << " mg inside the hot beaker");
	CHECK(on(*sweating, "water", 1) > 0.0);
	CHECK(on(*frosted, "ice", 1) > 0.0);
	CHECK(on(*steamed, "water", -1) > 0.0);
	REQUIRE(dew.found);
	REQUIRE(frost.found);
	REQUIRE(steam.found);
	CHECK(dew.block[0] == 1.0f); // drops
	CHECK(steam.block[0] == 1.0f); // drops, as the dew's
	CHECK(frost.block[0] == 2.0f); // crystals
	float frost_most = 0.0f; // (its rings' mean stops: white, and translucent in a minute and a half)
	for (int k = 0; k < static_cast<int>(frost.block[1]); ++k) {
		frost_most = std::max(frost_most, frost.block[static_cast<size_t>((lab::coat::HEAD_VECS + lab::coat::RING_VECS * k) * 4 + 7)]);
	}
	MESSAGE("the frost stops at most " << frost_most << " of the glass");
	CHECK(frost_most > 0.0f);
	CHECK(frost_most < 0.95f);
	CHECK(was > 0.0);
	CHECK(most < 0.05 * was); // a little at each frame
	// the hot beaker's drops: none under its water's top (its block's, over its foot), on the screen
	const double above = steam.block[7], foot = steam.block[5], px_cm = steam.block[6], axis = steam.block[4];
	CHECK(above > 1.0);
	double under = 0.0;
	for (double y_cm = 0.1; y_cm < above; y_cm += 0.05) {
		for (double x = -3.0; x <= 3.0; x += 0.1) {
			under += seen(steam.block, axis + x * px_cm, foot - y_cm * px_cm).cover;
		}
	}
	CHECK(under == 0.0);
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

// (Stage 670) Tsuchikawa, Ohsawa, Mizutani and Miyano (AIVC airbase 4338), a wetted wall 1.8 m high of sixteen strips in
// still air at 20 C and 35 % RH, each strip's evaporation weighed. The strip the air meets first has nothing up its flow:
// a wall of its own height, a beaker's (Fig. 6, read: 13.2 and 15.2 g/m^2 h mmHg at the top and the bottom); the whole
// wall's mean (Fig. 8, read: 5.3). Fig. 8 puts the differences reached at -4.75 and 9 K
constexpr double STRIP_M = 1.8 / 16.0, STRIP_COLD = 13.2;

// what a wall gives by the lab's law, g/m^2 h mmHg of water, at a height and two temperatures
double water_given(double height_m, double wall_k, double air_k) {
	const chem::SpeciesTable &table = chem::builtin_species();
	const double film = 0.5 * (wall_k + air_k);
	const double h_m = lab::walls::mass_coefficient_in_air(lab::walls::into_air(height_m, wall_k, air_k), film, chem::DEPOSIT_DIFFUSION) *
			chem::deposit_share(table, table.find("steam"), film);
	return h_m * WATER_G * 133.322 / (chem::GAS_CONSTANT * film) * 3600.0;
}

TEST_CASE("measured: a wet wall dries into still air at the rate a wetted wall's strips were weighed at (Tsuchikawa et al., AIVC 4338) (Stage 670)") {
	const double cold = water_given(STRIP_M, 293.15 - 4.75, 293.15), warm = water_given(STRIP_M, 293.15 + 9.0, 293.15);
	MESSAGE("the strip met first, g/m^2 h mmHg: " << cold << " at -4.75 K (13.2 measured), " << warm << " at +9 K (15.2 measured)");
	CHECK(cold == doctest::Approx(STRIP_COLD).scale(0.0).epsilon(0.25)); // (the strips beside one another scatter by a quarter)
	CHECK(warm == doctest::Approx(15.2).scale(0.0).epsilon(0.25));
}

// (Stage 670, the user: "I expect liquid hanging on glass to evaporate realistically over time, but it just stays
// forever") the room's dew on a vessel's outside goes back to the room once its glass is warm, whatever its inside holds:
// each face its own side's, though the gas inside, over its water, holds the more steam
TEST_CASE("condensation: the dew ice water drew onto a beaker's outside dries at a wetted wall's measured rate once its ice is gone, and is gone within hours, back to the room's air (Stage 670)") {
	auto l = open(bench(R"({"ice": {"g": 20}, "water": {"g": 60}})", 0.0));
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> &knots = lab::walls::knots_of(*g); // (its floor first)
	const auto mmhg = [](double celsius) { return 4.584 * std::exp(17.625 * celsius / (243.04 + celsius)); }; // (Magnus)
	const auto outside_mg = [&] { return on(*find(l->view(), "beaker"), "water", 1) * WATER_G * 1e3; };
	const auto wall_mg = [&] { // (its wall's alone, at its knots: what lies under its floor is no standing wall's)
		const lab::LabView view = l->view();
		double mol = 0.0;
		for (const lab::ItemView::Deposit &d : find(view, "beaker")->deposits) {
			mol += d.outside && d.species == "water" && !d.knots.empty() ? d.mol : 0.0;
		}
		return mol * WATER_G * 1e3;
	};
	ok(*l, R"({"do": "wait", "seconds": 3600})");
	const double most = outside_mg();
	ok(*l, R"({"do": "wait", "seconds": 1500})");
	// a minute of its drying, against the strip's measured coefficient over the glass that holds dew, at its temperatures
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	double air = 0.0;
	for (const auto &[name, mol] : view.air_mol) {
		air += mol;
	}
	const double room = view.air_mol.at("steam") / air * 760.0;
	const auto celsius_at = [&](double y) {
		size_t n = 1;
		while (n + 1 < b->wall_profile.size() && b->wall_profile[n].first < y) {
			++n;
		}
		return b->wall_profile[n].second;
	};
	REQUIRE(b->wall_profile.size() > 2);
	double expected = 0.0, cm2 = 0.0; // mg a minute
	for (size_t j = 0; j + 1 < knots.size(); ++j) {
		double here = 0.0;
		for (const lab::ItemView::Deposit &d : b->deposits) {
			here += d.outside && d.species == "water" && j < d.knots.size() ? d.knots[j] : 0.0;
		}
		if (here * WATER_G * 1e3 > 1e-3) { // (dew, not the last quanta of one gone)
			const lab::walls::Ring &r = knots[j + 1];
			cm2 += r.outside_cm2;
			expected += STRIP_COLD * r.outside_cm2 * 1e-4 * (mmhg(celsius_at(0.5 * (r.from + r.to))) - room) * 1e3 / 60.0;
		}
	}
	const double before = wall_mg();
	ok(*l, R"({"do": "wait", "seconds": 60})");
	const double dried = before - wall_mg();
	MESSAGE("at 85 min: " << before << " mg on its wall's outside (" << most << " outside in all at an hour); in a minute " << dried << " mg dried off " << cm2 << " cm^2, " << expected << " by the measured strip; its glass " << b->wall_c[1] << " and " << b->wall_c[2] << " C, the room's steam " << room << " mmHg");
	CHECK(most > 50.0);
	CHECK(dried == doctest::Approx(expected).scale(0.0).epsilon(0.2));
	ok(*l, R"({"do": "wait", "seconds": 4500})");
	const double last = outside_mg();
	MESSAGE("at 161 min: " << last << " mg outside");
	CHECK(last < 1e-3);
}
