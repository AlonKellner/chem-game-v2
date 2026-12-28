// (Stage 1708, GAME_SPEC §13.24; the user's note 3, 2026-12-27: "'Carry safely' doesn't ask or require me to put on my safety
// gear".) A goal quantity for what was worn through a hazardous hold: the hazard is read from the lab (a wall that burns a bare
// hand, a liquid of pH <= 2 or >= 11.5: UN GHS Rev. 10 3.2.2.5), the pieces it asks are GHS P280's (data/burn.json), and puzzle
// 2a's acid asks the gloves, the coat and the goggles of whoever carries it. The mask is asked by no hold hazard.
#include "lab/burn.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/quantity.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> opened() {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

void wear(lab::Lab &l, const std::vector<std::string> &pieces) {
	for (const std::string &p : pieces) {
		ok(l, R"({"do": "wear", "gear": ")" + p + R"("})");
	}
}

// the acid carried from where it stands to mark B, as a player does: lifted, held while they cross, set down and left its 2 s
void carry_acid(lab::Lab &l) {
	ok(l, R"({"do": "lift", "item": "acid"})");
	run(l, 6.0);
	ok(l, R"({"do": "move", "items": ["acid"], "by": [22, 0]})");
	ok(l, R"({"do": "set_down", "item": "acid"})");
	run(l, 3.0);
}

bool met(const lab::Lab &l, const std::string &goal) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == goal) {
			return g.met;
		}
	}
	FAIL("no such goal: " << goal);
	return false;
}

double worn_through(const lab::Lab &l, const std::string &item, const std::string &piece) {
	lab::Quantity q;
	q.item = item;
	q.what = "worn_throughout";
	q.measure = piece;
	const std::optional<double> v = lab::measure(l.view(), q);
	REQUIRE(v.has_value());
	return *v;
}

bool said(const lab::Lab &l, const std::string &part) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("worn_throughout: puzzle 2a's own acid is at pH 2 or below on the opened bench, read from the lab (Stage 1708)") {
	auto l = opened();
	lab::Quantity q;
	q.item = "acid";
	q.what = "ph";
	const std::optional<double> ph = lab::measure(l->view(), q);
	REQUIRE(ph.has_value());
	MESSAGE("2a's acid reads pH " << *ph);
	CHECK(lab::burn::corrosive(*ph));
	// and what GHS P280 asks of a corrosive is the gloves, the coat and the goggles, not the mask (P284's)
	CHECK(lab::burn::guards("corrosive") == std::vector<std::string>{ "gloves", "lab_coat", "goggles" });
	CHECK(lab::burn::guards("heat") == std::vector<std::string>{ "gloves" });
	// the extremes are GHS 3.2.2.5's own: pH 2 and 11.5 are corrosive, what lies between is not
	CHECK(lab::burn::corrosive(2.0));
	CHECK(lab::burn::corrosive(11.5));
	CHECK_FALSE(lab::burn::corrosive(2.01));
	CHECK_FALSE(lab::burn::corrosive(11.49));
}

TEST_CASE("worn_throughout: the acid carried with gloves only is not solved; with the gloves, coat and goggles it is, the mask unneeded (Stage 1708)") {
	auto gloves = opened();
	wear(*gloves, { "gloves" });
	carry_acid(*gloves);
	CHECK_FALSE(met(*gloves, "acid_on_b")); // what the user met: the puzzle solved with the gloves alone
	CHECK(worn_through(*gloves, "acid", "gloves") == 1.0);
	CHECK(worn_through(*gloves, "acid", "lab_coat") == 0.0);
	CHECK(worn_through(*gloves, "acid", "goggles") == 0.0);
	CHECK(said(*gloves, "not worn: goggles, lab coat"));

	auto all = opened();
	wear(*all, { "gloves", "lab_coat", "goggles" });
	carry_acid(*all);
	CHECK(met(*all, "acid_on_b")); // without the mask
	CHECK_FALSE(said(*all, "not worn"));
}

TEST_CASE("worn_throughout: each piece left out once fails (Stage 1708)") {
	for (const char *left : { "gloves", "lab_coat", "goggles" }) {
		auto l = opened();
		for (const char *piece : { "gloves", "lab_coat", "goggles" }) {
			if (std::string(piece) != left) {
				wear(*l, { piece });
			}
		}
		carry_acid(*l);
		CHECK_FALSE_MESSAGE(met(*l, "acid_on_b"), "without " << left);
		CHECK_MESSAGE(worn_through(*l, "acid", left) == 0.0, left);
	}
}

TEST_CASE("worn_throughout: bare hands fail; the gear put on after the lift does not count for that hold, a later hold with it does (Stage 1708)") {
	auto l = opened();
	ok(*l, R"({"do": "lift", "item": "acid"})");
	CHECK(said(*l, "You lifted \"acid\" without: gloves, goggles, lab coat")); // at the lift, once, nothing refused
	run(*l, 2.0);
	wear(*l, { "gloves", "lab_coat", "goggles" }); // too late for this hold
	run(*l, 4.0);
	ok(*l, R"({"do": "move", "items": ["acid"], "by": [22, 0]})");
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	run(*l, 3.0);
	CHECK_FALSE(met(*l, "acid_on_b"));
	// lifted again with all of it on: a new hold, and it is the one that counts
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 2.0);
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	run(*l, 3.0);
	CHECK(worn_through(*l, "acid", "goggles") == 1.0);
	CHECK(met(*l, "acid_on_b"));
}

TEST_CASE("worn_throughout: taking the gear off after the carry does not undo it (Stage 1708)") {
	auto l = opened();
	wear(*l, { "gloves", "lab_coat", "goggles" });
	carry_acid(*l);
	REQUIRE(met(*l, "acid_on_b"));
	ok(*l, R"({"do": "take_off", "gear": "goggles"})");
	run(*l, 3.0);
	CHECK(worn_through(*l, "acid", "goggles") == 1.0);
	CHECK(met(*l, "acid_on_b"));
}

TEST_CASE("worn_throughout: a later hold of the emptied beaker does not overwrite the bare hold (Stage 1708)") {
	auto l = opened();
	ok(*l, R"({"do": "lift", "item": "acid"})"); // bare
	run(*l, 1.0);
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	run(*l, 1.0);
	// tipped out as far as the lab lets it be (the most it will pour, from the whole down), what is left is a film
	for (int ml = 160; ml >= 100; --ml) {
		std::string why;
		if (l->command(R"({"do": "pour", "from": "acid", "to": "empty", "ml": )" + std::to_string(ml) + "})", why)) {
			break;
		}
	}
	run(*l, 3.0);
	wear(*l, { "gloves", "lab_coat", "goggles" });
	lab::Quantity q;
	q.item = "acid";
	q.what = "ph";
	const std::optional<double> ph = lab::measure(l->view(), q);
	REQUIRE_MESSAGE(ph.has_value(), "no pH read of the beaker");
	MESSAGE("the tipped beaker reads pH " << *ph);
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 1.0);
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	// where what is left no longer asks the gear, this later, geared hold must not replace the bare one's record; where it still
	// does (a film of the acid), it is a hold of its own, and the gear it was lifted in counts
	CHECK(worn_through(*l, "acid", "goggles") == (lab::burn::corrosive(*ph) ? 1.0 : 0.0));
}

TEST_CASE("worn_throughout: a hazardous vessel never held reads 0, and a harmless one's reading is 0 too (Stage 1708)") {
	auto l = opened();
	CHECK(worn_through(*l, "acid", "gloves") == 0.0);
	CHECK(worn_through(*l, "empty", "gloves") == 0.0);
}

TEST_CASE("worn_throughout: the hot water asks the gloves alone (Stage 1708)") {
	auto l = opened();
	ok(*l, R"({"do": "lift", "item": "hot"})");
	run(*l, 2.0);
	CHECK(said(*l, "You lifted \"hot\" without: gloves"));
	ok(*l, R"({"do": "set_down", "item": "hot"})");
	CHECK(worn_through(*l, "hot", "gloves") == 0.0);
	CHECK(worn_through(*l, "hot", "goggles") == 1.0); // not asked of the hot water: the hold is clear of it
}

TEST_CASE("worn_throughout: a save holds the record, and one from before loads with none (Stage 1708)") {
	auto l = opened();
	wear(*l, { "gloves" });
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 1.0);
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	const std::string saved = l->save();
	std::string why;
	std::unique_ptr<lab::Lab> back = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(back != nullptr, why);
	CHECK(worn_through(*back, "acid", "gloves") == 1.0);
	CHECK(worn_through(*back, "acid", "goggles") == 0.0);
	// a save with no record (a bench where nothing hazardous was held) writes no "hold" and reads as never held
	const nlohmann::json fresh = nlohmann::json::parse(opened()->save());
	CHECK(fresh.dump().find("\"hold\"") == std::string::npos);
}
