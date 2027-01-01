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
	CHECK(said(*l, "You lifted \"acid, dangerous\" without: gloves, goggles, lab coat")); // at the lift, once, nothing refused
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
	// tipped out whole: what is left is under the pH reading's least volume, so it reads no pH and asks nothing
	ok(*l, R"({"do": "pour", "from": "acid", "to": "empty", "all": true})");
	run(*l, 3.0);
	wear(*l, { "gloves", "lab_coat", "goggles" });
	lab::Quantity q;
	q.item = "acid";
	q.what = "ph";
	CHECK_FALSE(lab::measure(l->view(), q).has_value()); // nothing left to read a pH of
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 1.0);
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	// the emptied beaker asks nothing, so this geared hold does not replace the bare one's record
	CHECK(worn_through(*l, "acid", "goggles") == 0.0);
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
	CHECK(said(*l, "You lifted \"very hot water\" without: gloves"));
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

namespace {
// a glass beaker of water at a temperature, on a bench offering the gloves; its gripped wall is the water's
std::unique_ptr<lab::Lab> warm_bench(double celsius, bool gear = true) {
	const std::string text = R"({"format": "chem-bench/2", "grid": [28, 15], )" + std::string(gear ? R"("gear": ["gloves"], )" : "") +
							 R"("room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "at": [6, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker",
		 "wall_g": 80, "celsius": )" + std::to_string(celsius) + R"(, "contents": {"water": {"g": 150}}}]})";
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
} // namespace

TEST_CASE("worn_throughout: heat asks the gloves only past CENELEC's 56 C one-minute glass threshold (Stage 1708)") {
	for (const double c : { 40.0, 54.0 }) { // a warm beaker: nothing asked, no notice, no record
		auto l = warm_bench(c);
		ok(*l, R"({"do": "lift", "item": "cup"})");
		run(*l, 2.0);
		CHECK_FALSE(said(*l, "You lifted"));
		ok(*l, R"({"do": "set_down", "item": "cup"})");
		CHECK_FALSE(said(*l, "While you carried"));
	}
	for (const double c : { 58.0, 80.0 }) {
		auto l = warm_bench(c);
		ok(*l, R"({"do": "lift", "item": "cup"})");
		run(*l, 2.0);
		CHECK(said(*l, "You lifted \"cup\" without: gloves"));
	}
}

TEST_CASE("worn_throughout: a bench that offers no gear asks nothing of any hold (Stage 1708)") {
	auto l = warm_bench(80.0, false);
	ok(*l, R"({"do": "lift", "item": "cup"})");
	run(*l, 2.0);
	CHECK_FALSE(said(*l, "You lifted"));
}

// (Stage 1799, Judge's point 1) WHY THE ACID'S GOAL STANDS OPEN: the acid is on B, and only the gear's term is short. The goal says so
// (open_says), not lost and not met; the bars' own goal is never made to say lost for it; carried again with the gear on it is met
TEST_CASE("the acid goal says why it stands open while it stands on B without the goggles (Stage 1799)") {
	const auto open_says = [](const lab::Lab &l, const std::string &goal) {
		for (const lab::Goal &g : l.view().goals) {
			if (g.id == goal) {
				return g.open_says;
			}
		}
		return std::string("no such goal");
	};
	const auto lost = [](const lab::Lab &l, const std::string &goal) {
		for (const lab::Goal &g : l.view().goals) {
			if (g.id == goal) {
				return g.lost;
			}
		}
		return true;
	};
	std::unique_ptr<lab::Lab> l = opened();
	CHECK(open_says(*l, "acid_on_b").empty()); // at the start: nothing carried
	wear(*l, { "gloves", "lab_coat" });
	carry_acid(*l);
	CHECK_FALSE(met(*l, "acid_on_b"));
	CHECK(open_says(*l, "acid_on_b") == "The acid was carried without goggles. Put them on and carry it again.");
	CHECK_FALSE(lost(*l, "acid_on_b"));
	CHECK_FALSE(lost(*l, "bars_full")); // every bar is full: that goal does not say lost
	CHECK(open_says(*l, "empty_on_a").empty());
	wear(*l, { "goggles" });
	run(*l, 1.0);
	CHECK_FALSE(met(*l, "acid_on_b")); // the gear now does not undo the carry
	CHECK_FALSE(open_says(*l, "acid_on_b").empty());
	// carried again with the gear on: to A's square and back to B's
	ok(*l, R"({"do": "lift", "item": "acid"})");
	run(*l, 6.0);
	ok(*l, R"({"do": "move", "items": ["acid"], "by": [-22, 0]})");
	ok(*l, R"({"do": "move", "items": ["acid"], "by": [22, 0]})");
	ok(*l, R"({"do": "set_down", "item": "acid"})");
	run(*l, 3.0);
	CHECK(met(*l, "acid_on_b"));
	CHECK(open_says(*l, "acid_on_b").empty());
}
