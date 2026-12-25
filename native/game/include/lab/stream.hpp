// A stream as it leaves a lip or a tip, and how its liquid moves from there (GAME_SPEC §11, The air between; Stage
// 174): pure. One model for the simulation, which lands what left when its fall is over, and for the screen, which
// draws it where its fall has brought it.
#pragma once

#include "chem/quantity.hpp"

namespace lab::glass {
struct Vessel;
}

namespace lab::stream {

inline constexpr double GRAVITY = 100.0 * chem::STANDARD_GRAVITY; // cm/s^2, standard (Stage 420: one constant; 980.665 to its bit)

// Where a stream leaves and the way it goes (cm, radians). Its section there is an ellipse, `a0` into the depth and
// `b0` across; its speed there is that of a fall through `head` (v^2 = 2 g head). Its path, from the place it leaves:
// `lead` straight on the way it leaves, `dip` under level; round a shoulder of radius `bend` until it points
// straight down; then straight down. A tip's stream leaves straight down (no lead, no shoulder). Behind where it
// leaves it reaches `back` into its vessel's liquid (a lip's: one body with it); its depth comes to a round thread's
// over `draws` along it.
struct Exit {
	double a0 = 0.0, b0 = 0.0, head = 0.02, draws = 1.0;
	double dip = 1.5707963267948966, lead = 0.0, bend = 0.0, back = 0.0;
	// how high its centre-line is over the lip's edge where it leaves, and how far across from that edge it comes
	// down (a tip's: nothing)
	double rise = 0.0, reach = 0.0;
};

// A lip's stream: a vessel turned by `turn` with its liquid `head_cm` over its lip, `ml_s` running (nothing running:
// as it will begin). As deep as the mouth is wet and as thick as the liquid stands over the lip.
Exit lip(const glass::Vessel &vessel, int side, double turn, double head_cm, double ml_s);
// A tip's: a round bore, `ml_s` running.
Exit tip(double bore_cm, double ml_s);

// its speed where it leaves, cm/s
double leaves_cm_s(const Exit &exit);
// how far along it, from where it leaves, it begins to fall straight; and the height fallen there
double foot(const Exit &exit);
double foot_fallen(const Exit &exit);
// the height fallen at a place along it (from where it leaves)
double fallen(const Exit &exit, double along_cm);
// the time to come to a place along it, and where what left a time ago is: each the other's inverse. `from_cm_s`
// under nought: at the speed it leaves at; else at that speed (a drop's, which leaves slowly)
double seconds_to(const Exit &exit, double along_cm, double from_cm_s = -1.0);
double along(const Exit &exit, double seconds, double from_cm_s = -1.0);
// how far along it a surface `under_cm` under the lip's edge (a tip: under the tip) is
double along_to(const Exit &exit, double under_cm);
// (Stage 264, GAME_SPEC §11 Pouring) how long ago a bit's front left, drawn at a frame's clock `ahead` of the lab's
// (below nought: behind it): the bit `began_s` ago by the lab, whose fall to where it lands takes `falls_s`. Landed by the
// lab, it is drawn landed, though the frame is behind (the bit ahead of it is gone from the air); within the time the
// frame is behind it comes down the rest of its way at twice the lab's pace, never a leap (Stage 1425, SM1)
double front_seconds(double began_s, double ahead_s, double falls_s);

} // namespace lab::stream
