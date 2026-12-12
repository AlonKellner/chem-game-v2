// A vapour on a cold wall, on the bench (GAME_SPEC §11 "Deposits", Stage 425): iodine's vapour in a warm beaker
// deposits on a cold test tube stood in it (a cold finger) and on the beaker's own cooler walls; nothing moves where
// there is no iodine.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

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

double on(const lab::ItemView &v, size_t from = 0, size_t to = 1000) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == "iodine" && d.ring >= from && d.ring < to ? d.mol : 0.0;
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

// a 250 mL beaker at 60 C with 2 g of iodine powder, a test tube of ice water at 0 C beside it (`finger`: stood in it)
std::string bench(bool iodine) {
	return std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": 60, "contents": )") +
		(iodine ? R"({"iodine": {"g": 2, "particles": 1000000}})" : "{}") + R"(},
		{"id": "finger", "kind": "vessel", "volume_ml": 18, "wall": "glass", "glassware": "test_tube", "wall_g": 25, "at": [16, 7], "celsius": 0, "contents": {"water": {"g": 10}}}]})";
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

} // namespace

TEST_CASE("deposits: a cold test tube stood in a warm beaker of iodine takes its vapour as crystals on its outside in the beaker's air, none over the beaker's brim; the beaker's iodine, its air's and its walls' and the tube's add up (Stage 425)") {
	auto l = open(true);
	ok(*l, R"({"do": "wait", "seconds": 1})");
	ok(*l, R"({"do": "stand", "item": "finger", "in": "beaker"})");
	const auto total = [&](const lab::LabView &view) {
		const lab::ItemView *b = find(view, "beaker"), *f = find(view, "finger");
		REQUIRE(b != nullptr);
		REQUIRE(f != nullptr);
		return held(*b, "iodine") + held(*b, "iodine_vapour") + on(*b) + on(*f);
	};
	const double before = total(l->view());
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker"), *f = find(view, "finger");
	REQUIRE(b != nullptr);
	REQUIRE(f != nullptr);
	const double tube = on(*f) * 253.809e3, walls = on(*b) * 253.809e3;
	MESSAGE("in two minutes: " << tube << " mg on the tube (" << f->wall_c.front() << " C at its floor), " << walls << " mg on the beaker's walls (" << b->wall_c.back()
			<< " C at its brim, its air " << b->celsius << " C); the iodine in all " << before * 253.809e3 << " mg then, " << total(view) * 253.809e3 << " now");
	CHECK(tube > 0.1);
	// the tube's rings over the beaker's brim face the room, which takes nothing
	size_t over = 0;
	for (const lab::ItemView::Deposit &d : f->deposits) {
		over = std::max(over, d.ring);
	}
	CHECK(over + 1 < f->wall_c.size());
	// what left is what its mouth let out: no more than it had
	CHECK(total(view) <= before);
	CHECK(total(view) > 0.9 * before);
	// the deposit a row of its wall, not its contents
	bool row = false;
	for (const lab::SubstanceView &s : f->contents) {
		row = row || (s.species == "iodine" && s.wall);
	}
	CHECK(row);
}

TEST_CASE("deposits: with no iodine nothing deposits and no face is set: the save as it was (Stage 425)") {
	auto l = open(false);
	ok(*l, R"({"do": "stand", "item": "finger", "in": "beaker"})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const std::string saved = l->save();
	REQUIRE(!saved.empty());
	CHECK(saved.find("\"deposit\"") == std::string::npos);
	for (const lab::ItemView &v : l->view().items) {
		CHECK(v.deposits.empty());
	}
}
