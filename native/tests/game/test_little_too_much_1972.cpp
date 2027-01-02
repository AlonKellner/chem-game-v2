// (Stage 1972, GAME_SPEC §13.5 "A spoilt bench"; docs/TDD_1972_A_LITTLE_TOO_MUCH_ACID.md, finding F90) puzzles 67 and 68: a little too much acid
// loses the white already, and the card says so there, not only far past it. Short of that, and with soda still to give, it says nothing.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

struct Bench {
	const char *puzzle, *cup;
	double short_of, past; // mL of acid: the goal's white still there; lost
	double asked; // g
};
const Bench BENCHES[] = { { "white_vanishes", "zinc", 47.0, 50.0, 0.38 }, { "too_much", "water", 28.5, 30.5, 0.31 } };

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
// the soda into the cup but for KEEP mL, stirred, and then ACID mL of the acid
std::unique_ptr<lab::Lab> played(const Bench &b, double acid, bool stirred = true, double keep = 0.0) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(std::string("data/puzzles/") + b.puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	if (keep > 0.0) {
		must(*l, { { "do", "pour" }, { "from", "soda" }, { "to", b.cup }, { "ml", 50.0 - keep } });
	} else {
		must(*l, { { "do", "pour" }, { "from", "soda" }, { "to", b.cup }, { "all", true } });
	}
	must(*l, { { "do", "stir" }, { "vessel", b.cup }, { "on", true } });
	must(*l, { { "do", "wait" }, { "seconds", 600 } });
	must(*l, { { "do", "stir" }, { "vessel", b.cup }, { "on", stirred } });
	must(*l, { { "do", "pour" }, { "from", "acid" }, { "to", b.cup }, { "ml", acid } });
	return l;
}
bool told(const lab::Lab &l) {
	const lab::LabView seen = l.view();
	for (const lab::Goal &s : seen.spoils) {
		if (s.spoilt) {
			return true;
		}
	}
	return false;
}
double white(const lab::Lab &l, const std::string &cup) {
	const lab::LabView seen = l.view();
	for (const lab::ItemView &i : seen.items) {
		if (i.id == cup) {
			return lab::grams(i, "zinc_hydroxide");
		}
	}
	FAIL("no " << cup);
	return 0.0;
}

} // namespace

TEST_CASE("a little too much acid: the white is under what is asked with no soda to bring it back, and the card says so (Stage 1972)") {
	for (const Bench &b : BENCHES) {
		CAPTURE(std::string(b.puzzle));
		auto l = played(b, b.past);
		must(*l, { { "do", "wait" }, { "seconds", 600 } });
		MESSAGE(std::string(b.puzzle), ": ", white(*l, b.cup), " g of white after ", b.past, " mL of acid");
		CHECK(white(*l, b.cup) < b.asked);
		CHECK(told(*l));
	}
}

TEST_CASE("a little too much acid: while enough white is there the card says nothing, stirred or not, as the acid goes in or after (Stage 1972)") {
	for (const Bench &b : BENCHES) {
		for (const bool stirred : { true, false }) {
			CAPTURE(std::string(b.puzzle));
			CAPTURE(stirred);
			auto l = played(b, b.short_of, stirred);
			for (int k = 0; k < 60; ++k) {
				must(*l, { { "do", "wait" }, { "seconds", 10 } });
				REQUIRE_FALSE(told(*l));
			}
			if (stirred) {
				CHECK(white(*l, b.cup) >= b.asked);
			}
		}
	}
}

TEST_CASE("a little too much acid: with soda kept in its jug the white can come back, so the card waits (Stage 1972)") {
	for (const Bench &b : BENCHES) {
		CAPTURE(std::string(b.puzzle));
		auto l = played(b, b.past - 3.0, true, 3.0); // (3 mL less of each: as far past the white as above)
		must(*l, { { "do", "wait" }, { "seconds", 600 } });
		CHECK_FALSE(told(*l));
		must(*l, { { "do", "pour" }, { "from", "soda" }, { "to", b.cup }, { "all", true } });
		must(*l, { { "do", "wait" }, { "seconds", 600 } });
		CHECK(white(*l, b.cup) >= b.asked);
	}
}
