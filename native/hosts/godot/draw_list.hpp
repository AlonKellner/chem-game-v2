// Painting a draw list (cg_draw_list) on a canvas item: the part under the
// optical pass, or the part over it. Shared by the game (ChemLab) and the
// optics demo (ChemOpticsDemo).
#pragma once

#include "chem_api.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

#include <cstdint>
#include <unordered_map>

namespace chem_godot {

// (Stage 61) the pictures' textures a painter keeps, by their hash: its owner's (a node's), freed with it
using Textures = std::unordered_map<uint64_t, godot::Ref<godot::ImageTexture>>;

// (Stage 779) the cards' and outlines' looks a painter makes once and keeps: its owner's, let go with it before the engine
// ends (`clear`), so nothing of them is left at exit
struct Looks {
	std::unordered_map<uint64_t, godot::Ref<godot::StyleBoxFlat>> cards, rings;
	void clear() {
		cards.clear();
		rings.clear();
	}
};

void paint_list(godot::CanvasItem *on, const cg_draw_list &list, bool above, Textures *textures = nullptr, Looks *looks = nullptr);

// (Stage 1240, GAME_SPEC §13.25) the screen's font a CG_DRAW_TEXT's w names (0 the screen's own text, 1 a run's regular,
// 2 a run's bold), as paint_list draws it: the bundled Open Sans, kerning off; made once, let go by release_fonts (as the
// extension is unloaded)
godot::Ref<godot::Font> screen_font(int32_t w);
void release_fonts();

} // namespace chem_godot
