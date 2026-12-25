#pragma once
// The hood and the room's vent (GAME_SPEC §13.25 "Safety", Stage 1280, docs/TDD_1280_WHAT_TAKES_THE_AIR.md), pure:
// OSHA's own numbers for a laboratory's air (data/hood.json) and what they mean for the bench.
//   the room: its air is changed `changes_per_h` times an hour, so whatever the bench's own air is, that much of it
//     goes out of the vent and as much clean air comes in each hour; OSHA's range is its least and most.
//   the hood: air crosses its face at `face_m_s`, so a hood of a given face takes face area times that, in m^3/s,
//     and what a vessel under it gives off goes up its duct instead of into the room.
#include <string>

namespace lab::hood {

// the room's air changes an hour: the lab's own rate and the range OSHA calls normally adequate (C.4(f))
struct Room {
	double changes_per_h = 0.0, least = 0.0, most = 0.0;
};
const Room &room();

// the hood's face: the speed air crosses it at, the range OSHA calls typical (C.4(g)), the width of hood a person
// at the bench is owed (C.4(b)), and the height of its working opening (Stage 1329, NC State's Division 23)
struct Face {
	double m_s = 0.0, least = 0.0, most = 0.0, space_per_person_m = 0.0;
	// (Stage 1329) the opening the face is crossed at: the sash stop's own height, 18 in (data/hood.json face_h_m)
	double h_m = 0.0;
};
const Face &face();

// what a room changing its air `changes_per_h` times an hour lets out and takes in, as a share of its whole air a
// second: the rate over the seconds in an hour. A room of any size: the share is the same, the amount its own.
double vent_share_rate();
// how much air a hood draws, m^3/s, from the opening its sash leaves: its width and height in metres, times the face's
// own speed (0 for a face of no area, which draws nothing rather than drawing all)
double drawn_m3_s(double face_w_m, double face_h_m);

} // namespace lab::hood
