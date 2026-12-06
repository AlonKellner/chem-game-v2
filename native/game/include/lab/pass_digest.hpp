// The optical pass's digest (Stage 242; GAME_SPEC §12.3, The pass's digest): a sample's pixels as the renderer's
// frames left them, bit for bit. What a change of the per-pixel source that says it moves no picture is held to
// (`chem_tool study pass`, tools/pass_ab.py). Not one of the renderer's files: it reads the frames through their face.
#pragma once

#include "lab/optics_scene.hpp"

#include <string>
#include <vector>

namespace lab {

// Every pixel of the sample (every `step`-th from (x0, y0), the frames' own sample) as it stands: its history,
// estimate and aux, and its colour before the display; 32 hexadecimal digits. Two builds of the per-pixel source
// stepped through the same scenes that come to the same digest came to the same bits. `colours`: each pixel's colour
// appended (three doubles a pixel, the sample's order), for holding one build's picture to another's on the eye
// metric where the bits moved.
std::string optics_frames_digest(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, std::vector<double> *colours = nullptr);

} // namespace lab
