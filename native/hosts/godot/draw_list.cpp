#include "draw_list.hpp"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <algorithm>
#include <cmath>
#include <godot_cpp/variant/rect2.hpp>

#include <cstring>
#include <unordered_map>

namespace chem_godot {

namespace {

godot::Color colour(uint32_t rgba) {
	return godot::Color(static_cast<float>((rgba >> 24) & 0xff) / 255.0f, static_cast<float>((rgba >> 16) & 0xff) / 255.0f, static_cast<float>((rgba >> 8) & 0xff) / 255.0f,
			static_cast<float>(rgba & 0xff) / 255.0f);
}

// (Stage 61) a picture's texture, made once for its hash
godot::Ref<godot::ImageTexture> texture_of(const cg_draw_image &picture, Textures &kept) {
	auto found = kept.find(picture.hash);
	if (found != kept.end()) {
		return found->second;
	}
	godot::PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(picture.w) * picture.h * 3);
	std::memcpy(bytes.ptrw(), picture.rgb, static_cast<size_t>(bytes.size()));
	const godot::Ref<godot::Image> image = godot::Image::create_from_data(picture.w, picture.h, false, godot::Image::FORMAT_RGB8, bytes);
	const godot::Ref<godot::ImageTexture> texture = godot::ImageTexture::create_from_image(image);
	kept.emplace(picture.hash, texture);
	return texture;
}

// (Stage 779, inbox request 587) a rounded outline's look, made once for its colour, radius and width: nothing filled
godot::Ref<godot::StyleBoxFlat> ring_of(uint32_t rgba, int radius, int width) {
	static auto &kept = *new std::unordered_map<uint64_t, godot::Ref<godot::StyleBoxFlat>>(); // (never freed: as card_of's)
	const uint64_t key = (static_cast<uint64_t>(rgba) << 32) ^ (static_cast<uint64_t>(radius & 0xffff) << 16) ^ static_cast<uint64_t>(width & 0xffff);
	auto found = kept.find(key);
	if (found != kept.end()) {
		return found->second;
	}
	godot::Ref<godot::StyleBoxFlat> box;
	box.instantiate();
	box->set_draw_center(false);
	box->set_border_color(colour(rgba));
	box->set_border_width_all(std::max(width, 1));
	box->set_corner_radius_all(radius);
	box->set_corner_detail(8);
	box->set_anti_aliased(true);
	kept.emplace(key, box);
	return box;
}

// (Stage 779, the mockup) a rounded card's look, made once for its colour, radius and shadow
godot::Ref<godot::StyleBoxFlat> card_of(uint32_t rgba, int radius, int shadow) {
	// (never freed: a static Ref outlives the engine at exit, and its release then crashed the headless run)
	static auto &kept = *new std::unordered_map<uint64_t, godot::Ref<godot::StyleBoxFlat>>();
	const uint64_t key = (static_cast<uint64_t>(rgba) << 32) ^ (static_cast<uint64_t>(radius & 0xffff) << 16) ^ static_cast<uint64_t>(shadow & 0xffff);
	auto found = kept.find(key);
	if (found != kept.end()) {
		return found->second;
	}
	godot::Ref<godot::StyleBoxFlat> box;
	box.instantiate();
	box->set_bg_color(colour(rgba));
	box->set_corner_radius_all(radius);
	box->set_corner_detail(8);
	box->set_anti_aliased(true);
	if (shadow > 0) {
		box->set_shadow_size(shadow);
		box->set_shadow_offset(godot::Vector2(0.0f, 0.4f * static_cast<float>(shadow)));
		box->set_shadow_color(godot::Color(0.0f, 0.0f, 0.0f, 0.28f));
	}
	kept.emplace(key, box);
	return box;
}

// (Stage 779) the bold face: the fallback font made heavier
godot::Ref<godot::Font> bold_of(const godot::Ref<godot::Font> &font) {
	static auto &kept = *new godot::Ref<godot::FontVariation>(); // (never freed: as the cards')
	static uint64_t of = 0;
	if (kept.is_null() || of != font->get_instance_id()) {
		of = font->get_instance_id();
		kept.instantiate();
		kept->set_base_font(font);
		kept->set_variation_embolden(0.7f);
	}
	return kept;
}

} // namespace

void paint_list(godot::CanvasItem *on, const cg_draw_list &list, bool above, Textures *textures) {
	const godot::Ref<godot::Font> font = godot::ThemeDB::get_singleton()->get_fallback_font();
	// (Stage 502) the font keeps the last texts it shaped, 128 of them unless told: two screens side by side hold more, and
	// each text was then shaped again at every frame
	static uint64_t held = 0;
	if (font.is_valid() && held != font->get_instance_id()) {
		held = font->get_instance_id();
		font->set_cache_capacity(2048, 32);
	}
	for (int32_t i = above ? list.above : 0; i < (above ? list.command_count : list.above); ++i) {
		const cg_draw_command &c = list.commands[i];
		const godot::Color color = colour(c.color);
		switch (c.type) {
			case CG_DRAW_RECT:
				if (c.width >= 2.0f) { // (Stage 779) a card: rounded, its soft shadow
					on->draw_style_box(card_of(c.color, static_cast<int>(c.width), c.count), godot::Rect2(c.x, c.y, c.w, c.h));
				} else {
					on->draw_rect(godot::Rect2(c.x, c.y, c.w, c.h), color, true);
				}
				break;
			case CG_DRAW_OUTLINE:
				if (c.count > 0) { // (Stage 779) its corners rounded by `count` px
					on->draw_style_box(ring_of(c.color, c.count, static_cast<int>(std::lround(c.width))), godot::Rect2(c.x, c.y, c.w, c.h));
				} else {
					on->draw_rect(godot::Rect2(c.x, c.y, c.w, c.h), color, false, c.width);
				}
				break;
			case CG_DRAW_LINE:
				on->draw_line(godot::Vector2(c.x, c.y), godot::Vector2(c.w, c.h), color, c.width);
				break;
			case CG_DRAW_POLYGON: {
				godot::PackedVector2Array points;
				points.resize(c.count);
				for (int32_t p = 0; p < c.count; ++p) {
					points.set(p, godot::Vector2(list.points[2 * (c.first + p)], list.points[2 * (c.first + p) + 1]));
				}
				on->draw_colored_polygon(points, color);
				break;
			}
			case CG_DRAW_CIRCLE:
				on->draw_circle(godot::Vector2(c.x, c.y), c.w, color);
				break;
			case CG_DRAW_TEXT:
				if (font.is_valid()) {
					const int style = static_cast<int>(c.width + 0.5f); // (Stage 779) 1 plain, 2 bold, 3 turned, 4 both
					const godot::Ref<godot::Font> face = style == 2 || style == 4 ? bold_of(font) : font;
					const godot::String said = godot::String::utf8(list.text + c.first, c.count);
					if (style >= 3) {
						on->draw_set_transform(godot::Vector2(c.x, c.y), -1.5707963267948966f);
						on->draw_string(face, godot::Vector2(0.0f, 0.0f), said, godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, static_cast<int>(c.h), color);
						on->draw_set_transform(godot::Vector2(0.0f, 0.0f), 0.0f);
					} else {
						on->draw_string(face, godot::Vector2(c.x, c.y), said, godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, static_cast<int>(c.h), color);
					}
				}
				break;
			case CG_DRAW_IMAGE:
				if (textures != nullptr && c.first >= 0 && c.first < list.image_count && list.images[c.first].rgb != nullptr) {
					on->draw_texture_rect(texture_of(list.images[c.first], *textures), godot::Rect2(c.x, c.y, c.w, c.h), false);
				}
				break;
			default:
				break;
		}
	}
}

} // namespace chem_godot
