// Which panel the right of the screen holds at the place the notices and the tables share (Stage 1712, GAME_SPEC §13.33): ONE small function,
// state and event to the new state. The last thing the player asked for wins, whatever is pinned; a page opened always pins the tables; what was
// replaced comes back only when asked for again, never by itself. The tables open by a press (the handle's, a page's), never by a rest of the
// pointer. A press on the handle acts on what is SHOWN: the tables pinned but covered by another panel (the details) are not in sight, so one
// press brings them, and one press shuts them when they are in sight.
#pragma once

namespace lab::right_panel {

struct State {
	bool tables = false;  // the tables' panel pinned
	bool covered = false; // pinned, but another panel (the details) lies over it: not in sight
	bool notices = false; // the notices' panel open
	bool shown() const { return tables && !covered; }
	bool operator==(const State &) const = default;
};

enum class Event {
	HandlePressed,  // the tables' handle pressed (or Enter on it)
	PageOpened,     // a page opened from anywhere (a name, a link, a row, a slot)
	NoticesPressed, // the notices' button or their close pressed: opens them, or shuts them
	Escape,         // Escape with nothing else open to take it
	CoverOpened,    // another panel (the details) comes over the tables; sent by no screen code: the screen computes `covered` from drawer_shown (right_event), only the seeded test sends it
	CoverClosed,    // and goes (likewise: only the seeded test sends it)
};

inline State next(State s, Event e) {
	switch (e) {
	case Event::HandlePressed:
		if (s.shown()) {
			s.tables = false;
		} else {
			s.tables = true;
			s.covered = false;
			s.notices = false;
		}
		break;
	case Event::PageOpened:
		s.tables = true;
		s.covered = false;
		s.notices = false;
		break;
	case Event::NoticesPressed:
		s.notices = !s.notices;
		if (s.notices) {
			s.tables = false;
			s.covered = false;
		}
		break;
	case Event::Escape:
		if (s.shown()) {
			s.tables = false;
		}
		break;
	case Event::CoverOpened:
		s.covered = s.tables;
		break;
	case Event::CoverClosed:
		s.covered = false;
		break;
	}
	return s;
}

} // namespace lab::right_panel
