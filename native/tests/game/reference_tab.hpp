// Stage 1649: what only the tab's tests use (the pins' file compiles on a base that has no tab, and does not include this): the tab given to
// the screen, and the commands it added to a draw list. Its own header, so that the one `refbody::Hand` of reference_hand.hpp is the same in
// every test file of the program (one definition).
#pragma once

#include "reference_hand.hpp"

#include <cstring>

namespace refbody {

// what the body added to the screen's draw list: the commands a tab's opening puts in (first, count), from two paints of the same state
struct Extra {
	lab::DrawList list; // the list WITH the body
	size_t first = 0, count = 0;
};

inline void tab(Hand &hand, const Box &b, bool open = true) { hand.ui->set_reference_tab(b.x, b.y, b.w, b.h, open); }

inline Extra body_of(Hand &hand, const Box &box) {
	tab(hand, box, false);
	const lab::DrawList without = hand.ui->draw();
	tab(hand, box, true);
	Extra out;
	out.list = hand.ui->draw();
	const auto same = [](const lab::DrawCommand &a, const lab::DrawCommand &b) { return std::memcmp(&a, &b, sizeof a) == 0; };
	const size_t n = without.commands.size(), m = out.list.commands.size();
	REQUIRE(m >= n);
	size_t i = 0;
	while (i < n && same(without.commands[i], out.list.commands[i])) {
		++i;
	}
	out.first = i;
	out.count = m - n;
	for (size_t k = i + out.count; k < m; ++k) { // (all else as it was)
		REQUIRE_MESSAGE(same(out.list.commands[k], without.commands[k - out.count]), "the tab changed more than its own commands, at " << k);
	}
	return out;
}

} // namespace refbody
