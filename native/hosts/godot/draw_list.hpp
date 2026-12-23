// Painting a draw list (cg_draw_list) on a canvas item: the part under the
// optical pass, or the part over it. Shared by the game (ChemLab) and the
// optics demo (ChemOpticsDemo).
#pragma once

#include "chem_api.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

#include <cstdint>
#include <unordered_map>

namespace chem_godot {

// (Stage 61) the pictures' textures a painter keeps, by their hash: its owner's (a node's), freed with it
using Textures = std::unordered_map<uint64_t, godot::Ref<godot::ImageTexture>>;

// (Stage 779) the cards' and outlines' looks and the bold face a painter makes once and keeps: its owner's, let go with
// it before the engine ends (`clear`), so nothing of them (the bold face's shaped texts above all) is left at exit
struct Looks {
	std::unordered_map<uint64_t, godot::Ref<godot::StyleBoxFlat>> cards, rings;
	godot::Ref<godot::FontVariation> bold;
	uint64_t bold_of = 0;
	void clear() {
		cards.clear();
		rings.clear();
		bold.unref();
		bold_of = 0;
	}
};

void paint_list(godot::CanvasItem *on, const cg_draw_list &list, bool above, Textures *textures = nullptr, Looks *looks = nullptr);

} // namespace chem_godot
