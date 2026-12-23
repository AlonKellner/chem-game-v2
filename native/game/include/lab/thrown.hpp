#pragma once
// (Stage 839, GAME_SPEC §11 Bumping, The throw) a drop thrown out of a vessel's mouth: its flight through still air,
// pulled down by its weight and held back by its drag (a sphere's, as its square of speed: its terminal speed the
// speed at which the two are equal). Pure: the lab lands it by this, the screen draws it by the same
namespace lab::thrown {

struct Launch {
	double up_cm_s = 0.0, side_cm_s = 0.0; // its speed as it leaves the mouth: up, and out to its side
	double terminal_cm_s = 0.0; // its terminal speed in the room's air
	double from_cm = 0.0; // how high its mouth is over where it lands
};

struct At {
	double out_cm = 0.0, up_cm = 0.0; // out from its mouth's edge, and up from it (down negative)
};

// where it is `seconds` after it left (at most where it lands)
At at(const Launch &launch, double seconds);
// how long it is in the air, to the floor `from_cm` under its mouth
double lands_s(const Launch &launch);

} // namespace lab::thrown
