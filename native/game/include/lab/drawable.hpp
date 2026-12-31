#pragma once
// DL1 (GAME_SPEC §18; Stage 1778; the user's play, 2026-12-31): every polygon the screen gives its host can be cut into triangles.
// Godot refuses one that cannot ("Invalid polygon data, triangulation failed") and draws nothing of it
#include <cstdint>
#include <functional>
#include <string>

namespace lab {

struct DrawList;

// Whether Godot 4.7 cuts these `n` points (x, y pairs) into triangles: core/math/triangulate.cpp's own arithmetic, in floats as it is
// there, because it is its rounding that refuses a sliver: at x and y in the hundreds the area it sums may come out with the wrong sign,
// and then no corner is an ear
bool triangulates(const float *xy, int n);

// A piece of a polygon the view's edge has cut is drawn from this area up (px²): under it Godot may refuse it, and nobody sees it.
// (Refused in 1.7 million random cuts of a turned outline: none over 0.15)
constexpr double CUT_LEAST_PX2 = 0.25;
bool cut_is_drawn(const float *xy, int n);

// "" where every polygon of the list can be cut into triangles, else "DL1: ..." naming the first: its place in the list, colour, points
std::string check_DL1(const DrawList &list);

// Where Ui::draw tells a fault of DL1 (the first of a screen): the core's error sink, so that a host's log names
// the painter; lab_tests' main has it fail the test case that drew it. An empty one restores the first
using DrawableFault = std::function<void(const std::string &)>;
void set_drawable_fault(DrawableFault told);
void tell_drawable_fault(const std::string &fault);

} // namespace lab
