// Painting a draw list (cg_draw_list) on a canvas item: the part under the
// optical pass, or the part over it. Shared by the game (ChemLab) and the
// optics demo (ChemOpticsDemo).
#pragma once

#include "chem_api.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/image_texture.hpp>

#include <cstdint>
#include <unordered_map>

namespace chem_godot {

// (Stage 61) the pictures' textures a painter keeps, by their hash: its owner's (a node's), freed with it
using Textures = std::unordered_map<uint64_t, godot::Ref<godot::ImageTexture>>;

void paint_list(godot::CanvasItem *on, const cg_draw_list &list, bool above, Textures *textures = nullptr);

// (Stage 1240, GAME_SPEC §13.24) the screen's font a CG_DRAW_TEXT's w names (0 the screen's own text, 1 a run's regular,
// 2 a run's bold), as paint_list draws it: the bundled Open Sans, kerning off; made once, let go by release_fonts (as the
// extension is unloaded)
godot::Ref<godot::Font> screen_font(int32_t w);
void release_fonts();

} // namespace chem_godot
