#pragma once

#include "lab/plume.hpp"

#include <span>
#include <utility>
#include <vector>

// The plumes' reader (T-SMELL-6, Stage 813; docs/roadmap/SMELL.md decision 32, GAME_SPEC §12.5 "A mouth's gas at a
// point"): the share of a mouth's gas at a point of the bench (and its mean over a disc), so that each gas there is the
// room's fraction plus that share of the mouth's excess, for every gas whether it is seen or not. The mean plume (no
// puffs: a reading does not flicker), continuous in place and time, exactly the room's where nothing is sent. Not
// `cloud::Rise` (decision 32: it counts only what condenses or absorbs light). Pure and portable: no state.
namespace lab::gas_share {

// data/shimmer.json "reader"
struct Constants {
	double eddy_m2_s = 0.0; // a still room's turbulent diffusion coefficient: a weak source spreads as c = Q / (4 pi K r)
	double air_changes_h = 0.0; // the room's air changes an hour, and the length its near field gives way to the room's
	double decay_m = 0.0; // mean over: exp(-r / decay), decay = (K / ACH)^(1/2) (Cheng et al. 2011's model)
	double reach = 4.0; // how many of those it reaches at all (its share there nought, smoothly)
};
const Constants &constants();

// One mouth, as the screen places it (metres, the bench's front elevation: x to the right, y up)
struct Emitter {
	double x = 0.0, y = 0.0; // its mouth's centre
	double radius_m = 0.0; // its mouth's
	double out_m3_s = 0.0; // what leaves it a second, at the room's (shimmer::Mouth::out_m3_s)
	// its plume: its heat over the room's, less its weight as heat (W: a light or warm gas's positive, rising from its
	// mouth; a heavy one's negative, sinking from its foot), the room's air (K)
	double plume_w = 0.0, room_k = 293.15;
	double foot_x = 0.0, foot_y = 0.0, foot_radius_m = 0.0; // where a sinking one leaves its vessel
	double floor_y = 0.0; // the bench under it: a sinking plume ends there
	// (Stage 721) its heavy gas's layer on the bench: its centre, radius and depth (m), and its mouth's gas's share of it
	double pool_x = 0.0, pool_radius_m = 0.0, pool_depth_m = 0.0, pool_share = 0.0;
	// each gas it sends: the species' index and its mouth's fraction less the room's (at its mouth's height: §6's layer)
	std::vector<std::pair<int32_t, double>> excess;
	// and its pool's, what it held as it landed
	std::vector<std::pair<int32_t, double>> pool_excess;
};

// its mouth's gas's share at a point (the plume's, the room's dispersal's, the larger), and its pool's there; each in [0, 1]
double share(const Emitter &e, double x, double y);
double pool_share(const Emitter &e, double x, double y);
// the gases at a point, and their mean over a disc of `radius_m` (0: the point): `room` the room's mole fractions by
// species index, `out` the same size, each the room's plus every emitter's share of its excess, kept in [0, 1]
void fractions_at(std::span<const double> room, std::span<const Emitter> emitters, double x, double y, double radius_m, std::vector<double> &out);

} // namespace lab::gas_share
