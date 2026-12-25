#include "draw_list.hpp"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/font_file.hpp>
#include <godot_cpp/classes/font_variation.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>

#include <algorithm>
#include <cmath>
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

// (Stage 1240, GAME_SPEC §13.25) a face of the screen's font, the bundled file (data/fonts/), drawn as Godot draws its
// own fallback (the same Open Sans SemiBold): its antialiasing and hinting; kerning off. Its glyphs placed as the
// fallback places them (`quarter` false: on whole pixels past 20 px, each advance as the hinter rounds it: the screen's
// own text, as it was), or on a quarter pixel at every size (a run: as wide as its advances, cg_text_width, within a
// pixel). The raw file where the project has it (a run from the tree), else its import (an exported game); neither,
// the fallback itself
godot::Ref<godot::Font> bundled(const char *file, bool quarter) {
	const godot::Ref<godot::Font> fallback = godot::ThemeDB::get_singleton()->get_fallback_font();
	const godot::String path = godot::String("res://data/fonts/") + file;
	godot::Ref<godot::FontFile> face;
	if (godot::FileAccess::file_exists(path)) {
		const godot::PackedByteArray bytes = godot::FileAccess::get_file_as_bytes(path);
		if (!bytes.is_empty()) {
			face.instantiate();
			face->set_data(bytes);
		}
	}
	if (face.is_null() && godot::ResourceLoader::get_singleton()->exists(path)) {
		face = godot::ResourceLoader::get_singleton()->load(path);
	}
	if (face.is_null()) {
		return fallback;
	}
	const godot::Ref<godot::FontFile> like = fallback;
	if (like.is_valid()) {
		face->set_antialiasing(like->get_antialiasing());
		face->set_hinting(like->get_hinting());
		face->set_subpixel_positioning(quarter ? godot::TextServer::SUBPIXEL_POSITIONING_ONE_QUARTER : like->get_subpixel_positioning());
		face->set_multichannel_signed_distance_field(like->is_multichannel_signed_distance_field());
		face->set_generate_mipmaps(like->get_generate_mipmaps());
		face->set_force_autohinter(like->is_force_autohinter());
		face->set_allow_system_fallback(like->is_allow_system_fallback());
	}
	godot::Ref<godot::FontVariation> drawn;
	drawn.instantiate();
	drawn->set_base_font(face);
	godot::Dictionary features;
	features[godot::TextServerManager::get_singleton()->get_primary_interface()->name_to_tag("kern")] = 0;
	drawn->set_opentype_features(features);
	// (Stage 502) the font keeps the last texts it shaped, 128 of them unless told: two screens side by side hold more, and
	// each text was then shaped again at every frame
	drawn->set_cache_capacity(2048, 32);
	return drawn;
}

} // namespace

namespace {
// (Stage 779, inbox request 587) a rounded outline's look, made once for its colour, radius and width: nothing filled
godot::Ref<godot::StyleBoxFlat> ring_of(Looks &looks, uint32_t rgba, int radius, int width) {
	const uint64_t key = (static_cast<uint64_t>(rgba) << 32) ^ (static_cast<uint64_t>(radius & 0xffff) << 16) ^ static_cast<uint64_t>(width & 0xffff);
	auto found = looks.rings.find(key);
	if (found != looks.rings.end()) {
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
	looks.rings.emplace(key, box);
	return box;
}

// (Stage 779, the mockup) a rounded card's look, made once for its colour, radius and shadow
godot::Ref<godot::StyleBoxFlat> card_of(Looks &looks, uint32_t rgba, int radius, int shadow) {
	const uint64_t key = (static_cast<uint64_t>(rgba) << 32) ^ (static_cast<uint64_t>(radius & 0xffff) << 16) ^ static_cast<uint64_t>(shadow & 0xffff);
	auto found = looks.cards.find(key);
	if (found != looks.cards.end()) {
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
	looks.cards.emplace(key, box);
	return box;
}

godot::Ref<godot::Font> fonts[3]; // (made at the first draw, let go as the extension is: release_fonts)
} // namespace

godot::Ref<godot::Font> screen_font(int32_t w) {
	if (fonts[0].is_null()) {
		fonts[0] = bundled("OpenSans-SemiBold.ttf", false);
		fonts[1] = bundled("OpenSans-SemiBold.ttf", true);
		fonts[2] = bundled("OpenSans-Bold.ttf", true);
	}
	return fonts[w == 1 || w == 2 ? w : 0];
}

void release_fonts() {
	for (godot::Ref<godot::Font> &f : fonts) {
		f.unref();
	}
}

void paint_list(godot::CanvasItem *on, const cg_draw_list &list, bool above, Textures *textures, Looks *looks) {
	Looks made_here; // (a painter that keeps none: made for this list alone, let go after it)
	Looks &kept = looks != nullptr ? *looks : made_here;
	const godot::Ref<godot::Font> own = screen_font(0), regular = screen_font(1), bold = screen_font(2);
	for (int32_t i = above ? list.above : 0; i < (above ? list.command_count : list.above); ++i) {
		const cg_draw_command &c = list.commands[i];
		const godot::Color color = colour(c.color);
		switch (c.type) {
			case CG_DRAW_RECT:
				if (c.width >= 2.0f) { // (Stage 779) a card: rounded, its soft shadow
					on->draw_style_box(card_of(kept, c.color, static_cast<int>(c.width), c.count), godot::Rect2(c.x, c.y, c.w, c.h));
				} else {
					on->draw_rect(godot::Rect2(c.x, c.y, c.w, c.h), color, true);
				}
				break;
			case CG_DRAW_OUTLINE:
				if (c.count > 0) { // (Stage 779) its corners rounded by `count` px
					on->draw_style_box(ring_of(kept, c.color, c.count, static_cast<int>(std::lround(c.width))), godot::Rect2(c.x, c.y, c.w, c.h));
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
			case CG_DRAW_TEXT: {
				const godot::Ref<godot::Font> &font = c.w >= 1.5f ? bold : c.w >= 0.5f ? regular : own; // (Stage 1240: w its font)
				if (font.is_valid()) {
					const int style = static_cast<int>(c.width + 0.5f); // (Stage 779) 1 plain, 2 bold, 3 turned, 4 both
					const godot::Ref<godot::Font> &face = (style == 2 || style == 4) && bold.is_valid() ? bold : font; // (Stage 1240's bold face)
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
			}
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
