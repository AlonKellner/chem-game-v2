#pragma once

#include "lab/glassware.hpp"

#include <array>
#include <cstdint>
#include <vector>

// A vessel's print (GAME_SPEC §12.3, "A vessel's print"; Stage 345): its graduations and their numbers, enamel on the
// outside of its glass, facing the eye. Each line and each stroke of a number is a straight stroke; the pass reads the
// print as one opaque thing of the lab whose outline is within half its width of its nearest stroke (OpticsBody::Print).
namespace lab::print {

// a stroke in the vessel's own frame: x across from its axis as seen (cm: the place on its outside's arc, as the
// eye sees it), y up from its foot (cm); `half` half its width (cm)
struct Stroke {
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0, half = 0.0;
};

// every stroke of a piece's print whose marks are off by its print's scale `scale` (a value P printed at its true volume
// P / scale: ItemView::print_scale); none for a piece without a print
std::vector<Stroke> strokes(const glass::Vessel &g, double scale);
// (Stage 401) how many prints `strokes` has made in this process: what a study or a test counts (a screen makes each
// piece's print once, not at every frame)
int64_t strokes_made();

// a number's strokes, its digits in a box `height` tall whose bottom left is at (x, y) along `x` across (a digit 0.6 of
// its height wide, one every 0.8): what the print writes its numbers with
void number(std::vector<Stroke> &out, double value, double x, double y, double height, double half);

} // namespace lab::print
