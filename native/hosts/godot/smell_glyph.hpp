// A smell's disc on a canvas item (Stage 1992, T-SMELL-7): CG_DRAW_SMELL by shaders/smell_glyph.gdshader, as an item of the
// rendering server's own over the item it is painted on (a canvas item has one material for all it draws).
#pragma once

#include "chem_api.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/shader_material.hpp>

namespace chem_godot {

class SmellGlyph {
public:
	~SmellGlyph() { clear(); }
	void paint(godot::CanvasItem *on, const cg_draw_list &list); // the list's disc, or none
	void clear(); // let go, before the engine ends

private:
	godot::RID item_;
	godot::Ref<godot::ShaderMaterial> material_;
	bool drawn_ = false;
};

} // namespace chem_godot
