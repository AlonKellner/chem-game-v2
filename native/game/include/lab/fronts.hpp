#pragma once

// How a suspension of several grain sizes settles (GAME_SPEC §6, Sizes settling; Stage 513, docs/TDD_513_SIZES_SETTLE.md).
// A cloud mixed through and let go has a top for each size of grain, standing as far under where it began as that size has
// fallen; under its own top a size stands as thick as it began, over it there is none of it; the bed takes what is not
// held. Where every size stands follows from one number, the clock (seconds of free fall: the time, slowed by how crowded
// the cloud is), so no front is kept a size: sizes that grow, join or run out leave nothing to keep in step.
// A size out of a spread of them is every speed between its edges, evenly: its top is a ramp, and eight of them one smooth
// cloud. Heights are m^3 of the vessel's bulk from where the set rests (its floor; a rising set's surface), speeds m^3 a
// second (a speed times the section). Pure; no state.

#include <cstddef>
#include <vector>

namespace lab::fronts {

// one size: all there is of it (m^3), and the least and the most its grains fall at (alike: one speed)
struct Size {
	double m3 = 0.0, slow = 0.0, fast = 0.0;
};

// how far down a size's slowest and fastest grains have come
struct Fallen {
	double least = 0.0, most = 0.0;
};
// after `clock` seconds. `steeper`: how much stronger the field gets a unit of height down, over what it is where they began
// (a tube spinning; 0: even): a speed that grows with the field takes a grain (e^(steeper v t) - 1) / steeper
Fallen fallen(const Size &size, double clock, double steeper = 0.0);

// how deep a size still stands, of the `reach` from where it began down to the bed: the mean over its speeds. `over`: of that
// reach, what is over the surface now (poured off, drawn, dried away since): no grain stands there
double depth_left(const Fallen &f, double reach, double over = 0.0);
// the share of a size's speeds whose tops stand `under` where they began, or over it (1: all of them; 0: all have passed)
double still_at(const Fallen &f, double under);

// what of each size is held up, where `held` of them are in all and `had` of each were: fewer now (dissolved, poured off), each
// its share; more (born since, lifted by a liquid's turning), the slowest to fall first, as many as there are of it. The
// sizes' order is free
std::vector<double> held_of(const std::vector<Size> &sizes, const std::vector<double> &had, double held);

// the sizes let fall on, from `was` to `now`: what of each stays held up, and the bed, which rose to meet them by what it
// took, lying at `packing` of its bulk. `level`: the surface (under where they began, where the vessel was poured from since).
// `steeper` as in `fallen`: what stands lower falls faster, so a cloud thins as it falls (Stage 522)
struct Settled {
	std::vector<double> held;
	double bed = 0.0;
};
Settled settled(const std::vector<double> &held, const std::vector<Fallen> &was, const std::vector<Fallen> &now, double began, double level, double bed, double packing, double steeper = 0.0);

// how much of a second of free fall a second is, where solids fill `share` of the cloud (Richardson and Zaki's, every grain
// by all there are: `flocs::constants().hindered`)
double hindrance(double share);
// how crowded the grains of a cloud are: the share of its bulk solids fill where a grain stands, meant over the grains (the
// integral of the share squared over height, over what is held), `held` of each size (m^3) standing `deep` (m^3 of the bulk)
// from the bed up. One size: its own share, whatever clear liquid stands over it (Kynch's); sizes mixed through: all of them;
// one left behind by the rest: its own
double crowding(const std::vector<double> &held, const std::vector<double> &deep);

// a solid's sizes, the widest first, by their diameters and speeds: two within SPREAD of each other across are neighbours in
// one spread and share the edge between them (their speeds' geometric mean, and as far past the end ones); one alone is its
// one speed
inline constexpr double SPREAD = 2.0;
std::vector<Size> sizes_of(const std::vector<double> &m3, const std::vector<double> &diameter_m, const std::vector<double> &speed);

} // namespace lab::fronts
