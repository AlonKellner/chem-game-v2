// A smell's disc (Stage 1992): smell_glyph.hpp.
#include "smell_glyph.hpp"

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/viewport.hpp>

namespace chem_godot {

void SmellGlyph::paint(godot::CanvasItem *on, const cg_draw_list &list) {
	godot::RenderingServer *rs = godot::RenderingServer::get_singleton();
	const cg_draw_command *c = nullptr;
	for (int32_t i = list.command_count - 1; i >= list.above && c == nullptr; --i) {
		c = list.commands[i].type == CG_DRAW_SMELL ? &list.commands[i] : nullptr;
	}
	if (rs == nullptr || (c == nullptr && !drawn_)) {
		return;
	}
	if (c == nullptr || c->count < 11) {
		rs->canvas_item_clear(item_);
		drawn_ = false;
		return;
	}
	if (!item_.is_valid()) {
		material_.instantiate();
		material_->set_shader(godot::ResourceLoader::get_singleton()->load("res://shaders/smell_glyph.gdshader"));
		item_ = rs->canvas_item_create();
		rs->canvas_item_set_material(item_, material_->get_rid());
	}
	rs->canvas_item_set_parent(item_, on->get_canvas_item());
	const float *n = list.points + 2 * c->first;
	godot::PackedFloat32Array knobs;
	knobs.resize(9);
	for (int k = 0; k < 9; ++k) {
		knobs.set(k, n[k]);
	}
	material_->set_shader_parameter("u_a", knobs);
	material_->set_shader_parameter("u_a_bg", godot::Vector3(n[9], n[10], n[11]));
	material_->set_shader_parameter("u_a_fg", godot::Vector3(n[12], n[13], n[14]));
	material_->set_shader_parameter("u_soft", n[15]);
	material_->set_shader_parameter("u_after", n[16]);
	material_->set_shader_parameter("u_pleasant", n[17]);
	material_->set_shader_parameter("u_level", n[18]);
	material_->set_shader_parameter("u_shift", godot::Vector2(n[19], n[20]));
	const float scale = on->get_viewport() != nullptr ? static_cast<float>(on->get_viewport()->get_screen_transform().get_scale().x) : 1.0f;
	material_->set_shader_parameter("u_unit", 0.5f * c->w * scale);
	rs->canvas_item_clear(item_);
	godot::PackedVector2Array at, uv;
	godot::PackedColorArray tint;
	for (const godot::Vector2 corner : { godot::Vector2(0, 0), godot::Vector2(1, 0), godot::Vector2(1, 1), godot::Vector2(0, 1) }) {
		at.push_back(godot::Vector2(c->x, c->y) + corner * godot::Vector2(c->w, c->h));
		uv.push_back(corner);
		tint.push_back(godot::Color(1.0f, 1.0f, 1.0f, static_cast<float>(c->color & 0xffu) / 255.0f));
	}
	rs->canvas_item_add_polygon(item_, at, tint, uv);
	drawn_ = true;
}

void SmellGlyph::clear() {
	if (godot::RenderingServer *rs = godot::RenderingServer::get_singleton(); rs != nullptr && item_.is_valid()) {
		rs->free_rid(item_);
	}
	item_ = godot::RID();
	material_.unref();
	drawn_ = false;
}

} // namespace chem_godot
