// Which panel the right of the screen holds at the place the notices and the tables share (Stage 1712, GAME_SPEC §13.33): ONE small function,
// state and event to the new state. The last thing the player asked for wins, whatever is pinned; a page opened always pins the tables; what was
// replaced comes back only when asked for again, never by itself. The tables open by a press (the handle's, a page's), never by a rest of the pointer.
#pragma once

namespace lab::right_panel {

struct State {
	bool tables = false;  // the tables' panel pinned open
	bool notices = false; // the notices' panel open
	bool operator==(const State &) const = default;
};

enum class Event {
	HandlePressed,  // the tables' handle pressed (or Enter on it): opens the panel, or shuts it
	PageOpened,     // a page opened from anywhere (a name, a link, a row, a slot)
	NoticesPressed, // the notices' button or their close pressed: opens them, or shuts them
	Escape,         // Escape with nothing else open to take it
};

inline State next(State s, Event e) {
	switch (e) {
	case Event::HandlePressed:
		s.tables = !s.tables;
		s.notices = s.notices && !s.tables;
		break;
	case Event::PageOpened:
		s.tables = true;
		s.notices = false;
		break;
	case Event::NoticesPressed:
		s.notices = !s.notices;
		s.tables = s.tables && !s.notices;
		break;
	case Event::Escape:
		s.tables = false;
		break;
	}
	return s;
}

} // namespace lab::right_panel
