// A text is cut at a character, never inside one, and the check that says so fires (GAME_SPEC §18 TX2; Stage 1827)
#include "lab/text_metrics.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <string>

using namespace lab;

TEST_CASE("text cuts: the longest start and end of whole characters within so many bytes; the last character taken off whole (Stage 1827)") {
	const std::string s = "at 0 \xC2\xB0" "C, \xE2\x88\x92" "1"; // at 0 °C, −1
	for (size_t n = 0; n <= s.size() + 2; ++n) {
		CAPTURE(n);
		const std::string a = typeset::start_of(s, n), b = typeset::end_of(s, n);
		CHECK(a.size() <= n);
		CHECK(b.size() <= n);
		CHECK(s.rfind(a, 0) == 0);
		CHECK(s.substr(s.size() - b.size()) == b);
		CHECK(typeset::check_TX2(a).empty());
		CHECK(typeset::check_TX2(b).empty());
		CHECK(a.size() + 2 >= std::min(n, s.size())); // (at most a character's other bytes short)
		CHECK(b.size() + 2 >= std::min(n, s.size()));
	}
	CHECK(typeset::start_of(s, 6) == "at 0 ");
	CHECK(typeset::start_of(s, 7) == "at 0 \xC2\xB0");
	std::string t = s;
	size_t taken = 0;
	for (; !t.empty(); ++taken) {
		typeset::drop_last(t);
		CHECK(typeset::check_TX2(t).empty());
	}
	CHECK(taken == typeset::decode(s).size());
	typeset::drop_last(t); // (nothing left: nothing taken)
	CHECK(t.empty());
}

TEST_CASE("invariant self-test: TX2 fires on a text cut inside a character, on a byte of none, and on no whole text (Stage 1827)") {
	CHECK(typeset::check_TX2("").empty());
	CHECK(typeset::check_TX2("25 \xC2\xB0" "C \xE2\x86\x92 \xF0\x9F\x94\xA5").empty());
	CHECK(typeset::check_TX2("05:07.0  goal met: the cool water at 0 \xC2..").rfind("TX2", 0) == 0); // what the user's game drew
	CHECK(typeset::check_TX2("at 0 \xC2").rfind("TX2", 0) == 0);
	CHECK(typeset::check_TX2("\xB0" "C").rfind("TX2", 0) == 0);
	CHECK(typeset::check_TX2("\xE2\x88" "1").rfind("TX2", 0) == 0);
}
