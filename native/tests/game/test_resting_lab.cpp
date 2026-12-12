// A vessel resting on another's mouth (GAME_SPEC §13 "Places", §6, §11 "Deposits"; Stage 437): a round flask of ice
// water on a warm beaker of iodine, sunk in its mouth till its outside meets it; its cold floor under the rim takes the
// vapour as crystals, nothing over the rim; the beaker's mouth open to the room through the gap all round its rim.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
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

double on(const lab::ItemView &v, bool outside_only = false) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == "iodine" && (!outside_only || d.outside) ? d.mol : 0.0;
	}
	return mol;
}

double held(const lab::ItemView &v, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		mol += s.species == species && !s.wall ? s.mol : 0.0;
	}
	return mol;
}

// a 250 mL beaker at 60 C with 2 g of iodine powder (or none), a 250 mL round flask of ice water at 0 C beside it, a
// test tube, and a 50 mL beaker
std::string bench(bool iodine) {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 60, "contents": )") +
		(iodine ? R"({"iodine": {"g": 2, "particles": 1000000}})" : "{}") + R"(},
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "round_flask", "wall_g": 60, "at": [16, 7], "celsius": 0, "contents": {"ice": {"g": 60}, "water": {"g": 60}}},
		{"id": "tube", "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "at": [20, 7]},
		{"id": "small", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 30, "at": [23, 7]}]})";
}

std::unique_ptr<lab::Lab> open(bool iodine) {
	std::string why;
	auto l = lab::Lab::open(bench(iodine), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

double iodine_in_all(const lab::LabView &view) {
	const lab::ItemView *b = find(view, "beaker"), *f = find(view, "flask");
	REQUIRE(b != nullptr);
	REQUIRE(f != nullptr);
	return held(*b, "iodine") + held(*b, "iodine_vapour") + on(*b) + on(*f);
}

} // namespace

TEST_CASE("resting: how deep a vessel sinks in a mouth: a sphere's cap, a flat floor wider than the mouth on its rim, one narrower goes in (Stage 437)") {
	const lab::glass::Vessel *flask = lab::glass::find("round_flask", 250), *beaker = lab::glass::find("beaker", 250), *small = lab::glass::find("beaker", 50),
							 *tube = lab::glass::find("test_tube", 18);
	REQUIRE(flask != nullptr);
	REQUIRE(beaker != nullptr);
	REQUIRE(small != nullptr);
	REQUIRE(tube != nullptr);
	const double m = beaker->mouth(), depth = lab::glass::rests_at(*flask, m);
	MESSAGE("a 250 mL round flask sinks " << depth << " cm into a 250 mL beaker's mouth (" << 2.0 * m << " cm across)");
	CHECK(depth > 1.0);
	CHECK(depth < 2.5);
	CHECK(flask->radius_outside(depth) == doctest::Approx(m).epsilon(1e-4));
	CHECK(flask->radius_outside(0.9 * depth) < m);
	CHECK(lab::glass::rests_at(*beaker, small->mouth()) == 0.0); // its flat floor on the small one's rim
	CHECK(lab::glass::rests_at(*tube, m) < 0.0); // it would go in
}

TEST_CASE("resting: a round flask of ice water rests on a warm beaker of iodine: sunk in its mouth, its floor under the rim takes the vapour as crystals on its outside, none over the rim; the iodine adds up, and lifted off it is as it was (Stage 437)") {
	auto l = open(true);
	ok(*l, R"({"do": "wait", "seconds": 1})");
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "attach", "item": "tube", "to": "beaker"})", why)); // it would go in
	CHECK(why.find("stand it in") != std::string::npos);
	ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
	{
		const lab::LabView view = l->view();
		const lab::ItemView *f = find(view, "flask"), *b = find(view, "beaker");
		REQUIRE(f != nullptr);
		REQUIRE(b != nullptr);
		CHECK(f->place == "on");
		CHECK(b->holds >= 0);
	}
	const double before = iodine_in_all(l->view());
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *f = find(view, "flask"), *b = find(view, "beaker");
	REQUIRE(f != nullptr);
	REQUIRE(b != nullptr);
	const double flask_mg = on(*f, true) * 253.809e3;
	MESSAGE("in two minutes: " << flask_mg << " mg on the flask's floor (" << f->wall_c.front() << " C there, " << f->wall_c.back() << " C at its neck), "
							   << on(*b) * 253.809e3 << " mg on the beaker's walls; the beaker's air " << b->celsius << " C");
	CHECK(flask_mg > 1.0);
	CHECK(on(*f) == doctest::Approx(on(*f, true))); // all of it on its outside
	// only the rings under the rim: a 250 mL flask's sunk 1.7 cm of its 14
	const lab::glass::Vessel *g = lab::glass::find("round_flask", 250), *gb = lab::glass::find("beaker", 250);
	const double depth = lab::glass::rests_at(*g, gb->mouth());
	for (const lab::ItemView::Deposit &d : f->deposits) {
		CHECK(d.ring <= static_cast<size_t>(std::ceil(depth)) + 1);
	}
	const double after = iodine_in_all(view);
	CHECK(after <= before);
	CHECK(after > 0.95 * before);
	// lifted off: its mouth open again, the flask beside it with its crystals
	ok(*l, R"({"do": "detach", "item": "flask"})");
	const lab::LabView off = l->view();
	CHECK(find(off, "flask")->place == "bench");
	CHECK(find(off, "beaker")->holds < 0);
	ok(*l, R"({"do": "wait", "seconds": 1})");
}

TEST_CASE("resting: the beaker's mouth under a resting flask passes the room's air through the gap: less of its vapour leaves than open, more than none (Stage 437)") {
	const auto left = [](bool rest) {
		auto l = open(true);
		ok(*l, R"({"do": "wait", "seconds": 1})");
		if (rest) {
			ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
		}
		const double before = iodine_in_all(l->view());
		ok(*l, R"({"do": "wait", "seconds": 60})");
		return before - iodine_in_all(l->view());
	};
	const double open_mol = left(false), rested_mol = left(true);
	MESSAGE("lost to the room in a minute: " << open_mol * 253.809e3 << " mg open, " << rested_mol * 253.809e3 << " mg under the resting flask");
	CHECK(rested_mol > 0.0);
	CHECK(rested_mol < 0.5 * open_mol);
}

TEST_CASE("resting: a flat floor wider than the mouth sits on its rim, its base's disc over the mouth facing the gas under it; with no iodine nothing deposits (Stage 437)") {
	auto l = open(false);
	ok(*l, R"({"do": "attach", "item": "beaker", "to": "small"})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const lab::LabView view = l->view();
	CHECK(find(view, "beaker")->place == "on");
	CHECK(find(view, "beaker")->deposits.empty());
	ok(*l, R"({"do": "detach", "item": "beaker"})");
}

TEST_CASE("resting: saved and loaded with a flask resting, the lab goes on as it would have, digest for digest (Stage 437)") {
	auto l = open(true);
	ok(*l, R"({"do": "attach", "item": "flask", "to": "beaker"})");
	ok(*l, R"({"do": "wait", "seconds": 5})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "wait", "seconds": 10})");
	ok(*again, R"({"do": "wait", "seconds": 10})");
	CHECK(again->digest() == l->digest());
	CHECK(find(again->view(), "flask")->place == "on");
}
