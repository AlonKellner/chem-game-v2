#pragma once
// What a gas does to the person at the bench (GAME_SPEC §13.24 "Safety", Stage 1220,
// docs/TDD_1220_WHAT_IS_BREATHED.md), pure: each gas's own exposure limits as NIOSH gives them (data/breath.json),
// and the law that turns the air breathed into the lungs' bar and the room's own.
//   the lungs: a bar full at 1, empty at 0. Over a gas's short-term limit it falls by how far over that limit the air
//     is, as a share of the way from it to what is immediately dangerous, over the law's empty_s; so air at the IDLH
//     empties it in empty_s, and twice as far over empties it twice as fast. Under the gas's long-term limit it fills
//     again, from empty over recover_s. Between the two it stands. Gases add (a mixture's exposures do).
//   the room: no dose, what its air is now: each gas's share of its own long-term limit, summed, the bar 1 less it.
#include <string>
#include <string_view>
#include <vector>

namespace lab::breath {

// a gas's limits, ppm by volume in air (NIOSH's REL TWA, its REL STEL, its IDLH; a ceiling's gas: that ceiling as both)
struct Limits {
	std::string id; // the species'
	double rel_ppm = 0.0, stel_ppm = 0.0, idlh_ppm = 0.0;
};
// the gases with limits of their own; a gas not among them harms nothing
const std::vector<Limits> &gases();
const Limits *of(std::string_view species);

// the law's own numbers: the seconds the lungs' bar empties in at a gas's IDLH and fills in under its long-term limit,
// and the shares of it the bench speaks at (warning, danger), with the band a bar climbs back over before it is spoken
// of again, so a bar resting on a line is not said twice a step
struct Law {
	double empty_s = 0.0, recover_s = 0.0, warn_share = 0.0, danger_share = 0.0, said_band = 0.0;
};
const Law &law();

// what one gas at `ppm` by volume takes from the lungs' bar, in shares of the whole bar a second: nothing under its
// short-term limit, and over it how far over, of the way from that limit to what is immediately dangerous, over empty_s
double harm_rate(const Limits &g, double ppm);
// what one gas at `ppm` by volume costs the room's bar: its share of its own long-term limit (1 at it)
double room_share(const Limits &g, double ppm);
// the lungs' bar's change a second, from the air's whole harm (its gases' harm_rate summed) and its whole share of
// their long-term limits (room_share summed): positive falls; where nothing harms and the air is under the limits,
// negative (it fills, whole in recover_s); between them zero, it stands
double lungs_rate(double harm, double share);

// (Stage 1550) whether a worn gas mask stops this gas. A simplification, declared as one (data/simplifications.json,
// gas_mask_stops): a mask takes ALL of a stopped gas's harm away, with no breakthrough time, no cartridge class and no
// face-seal leak, so it is too kind. What a filter cannot hold is named in the data and is never stopped: carbon
// dioxide passes a cartridge and too little oxygen is not cured by one.
bool mask_stops(std::string_view species);

} // namespace lab::breath
