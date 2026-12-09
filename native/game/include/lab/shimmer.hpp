#pragma once
// Heat shimmer (GAME_SPEC §12.5, Heat shimmer; Stage 319; the roadmap's T-LIQ-10, R-LIQ-11). What is seen past a flame's
// hot gas is bent by it: air's index goes as its density (Gladstone and Dale's), so a line of sight through gas lighter
// than the room's is bent by its column's gradient, away from the hot core, and the wall it meets moves by that bend
// times its depth behind the flame. The column is the flame's field's hot channel (solved ahead of time: Stage 313), its
// puffs at the frame's phase (Stage 314); over its box its gas rises on as a plume, turbulent. Drawn at the frame's time
// as a closed form of it (any speed of the clock, either way: a frame of its own), at its true size, never state: the
// pass's shader draws it (optics_pixel.glsl, shimmer_bend) from what this gives each flame. Pure.

#include "lab/flame_field.hpp"

#include <array>

namespace lab::shimmer {

// dry air's refractivity, n - 1, at a temperature (K) and one atmosphere, at 589.3 nm: Edlén's standard air's
// (data/shimmer.json "air"), its density's share of it by the ideal gas's law (Gladstone and Dale's: n - 1 as the density)
double refractivity(double kelvin);

// data/shimmer.json: the plume over a flame's box and its turbulence
struct Constants {
	double refractivity = 0.0, kelvin = 288.15; // Edlén's standard air's, at its temperature
	double spread = 0.12, froude = 1.0; // the plume's width a height over its virtual origin; its rise at its box's top a sqrt(g H)
	double intensity = 0.4, path_share = 0.25; // its temperature fluctuations' share of its excess; its eddies' share of a line of sight
	double lit_share = 0.05; // where its light ends: the highest a row's light is this share of its brightest row's
	double draught_m_s = 0.1; // the room's air's wandering speed: its plume swayed by it over its rise
	double tilt_most = 0.3; // and no more than this (radians, rms)
	double least_px = 0.02; // a bend drawn while it is more than this (pixels), and more than what an eye sees:
	double eye_rad = 2.909e-4, eye_to_wall_m = 1.0; // the least a line moves that an eye resolves (radians), seen from this far
};
const Constants &constants();

// What the shader draws a flame's shimmer by, each a length in its drawn box's half widths (so free of the view's
// scale): its field's hot channel is a column (m) at its true size
struct Shape {
	double refractivity = 0.0; // the room's air's n - 1, times the flame's drawn scale
	double half_width_m = 0.0; // its drawn box's half width (m): its pixels a metre are its box's half width over it
	double origin = 0.0; // its plume's virtual origin under its box's top
	double rise = 0.0; // its gas's rise at its box's top, a second
	double turbulence = 0.0; // its plume's turbulence's most: intensity times sqrt(path_share)
	double steepest = 0.0; // its column's steepest at its box's top (m a half width): how far up its bend is drawn
	double tip = 0.0; // where its light ends, a share of its box's height: its gas turbulent from there, growing over that height
	double tilt = 0.0; // how far its plume sways (rms, radians): the room's draught over its rise
	double least = 0.0; // the least the wall moves that a person at the bench sees: an eye's resolution at the wall's distance
	// as the scene holds them on its first body (OpticsBody::shimmer): its refractivity a metre of its half width, its
	// tilt, origin and rise; its turbulence, steepest; its tip; the least it is drawn by
	std::array<double, 8> slots() const;
};
// a flame's, at its field, drawn as `look` draws it (its size, each channel's light) in a room at `room_kelvin`
Shape of(const flame_field::Field &f, const flame_field::Look &look, double room_kelvin);

// the least bend a flame's shimmer is drawn by (pixels), its box `half_width_px` pixels wide a half: what moves the
// wall by what a person at the bench resolves (its eye's resolution at the wall's distance), and never under least_px
// (what moves a sharp line by a level): the same height of it at every zoom
double least_px(const Shape &s, double half_width_px);

// how far over its box's top a flame's bend is drawn (in its half widths), where the wall stands `bend_px` pixels a
// metre of column a pixel (its refractivity times its pixels a metre times the wall's depth behind it): while its bend
// at its steepest (its turbulence's too, four times over), falling as its height's -7/3 power, is more than least_px
double reach(const Shape &s, double bend_px, double half_width_px);

} // namespace lab::shimmer
