// (Stage 244, T-GPU-1, docs/roadmap/GPU_QUALITY.md §3.1) The room flat: what takes space drawn on the host's 2D
// canvas, without the optical pass, for a machine that has none (a browser, Godot's Compatibility renderer, a
// machine without Vulkan or D3D12) and while the pass compiles. The same bodies compose() gives the pass, each in
// one flat colour: a slab its surface's in the room's light (or its light's, lit), a bar a line, a flame its light,
// a screen its picture, a vessel its glass's outline and its contents, each part the colour of the room's light
// through a chord of it. Everything else the screen draws is as it is over the pass.
#include "ui_kinds.hpp"
#include "chem/math.hpp"

#include "lab/colour.hpp"
#include "lab/flame_field.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

// 0xRRGGBBAA of a colour (on the scale where the room's light is white), gamut-mapped as the pass's screen does
uint32_t flat_code(const chem::optics::Xyz &xyz, uint32_t alpha = 0xff) {
	int c[3] = { 0, 0, 0 };
	shown(xyz, c);
	return static_cast<uint32_t>(c[0]) << 24 | static_cast<uint32_t>(c[1]) << 16 | static_cast<uint32_t>(c[2]) << 8 | alpha;
}

// a light's colour, at its brightest channel's full (a flame, a lit lamp: what it is, not how bright); (Stage 313)
// with what is added to it (a flame's metals')
uint32_t light_code(const char *name, const std::array<double, 401> *added = nullptr, uint32_t alpha = 0xff) {
	const chem::optics::Spectrum *e = name != nullptr ? chem::optics::emitter(name) : nullptr;
	if (e == nullptr) {
		return 0xfff0c0ff;
	}
	chem::optics::Spectrum sum = *e;
	for (size_t i = 0; added != nullptr && i < sum.size(); ++i) {
		sum[i] += (*added)[i];
	}
	chem::optics::Xyz xyz = chem::optics::colour_emitted(sum);
	double rgb[3];
	to_linear_srgb(xyz, rgb);
	const double most = std::max({ rgb[0], rgb[1], rgb[2], 1e-9 });
	xyz.x /= most;
	xyz.y /= most;
	xyz.z /= most;
	return flat_code(xyz, alpha);
}

// the room's light through `chord_cm` of a set's row (1/cm, natural, 1 nm from 380): the colour of what is behind it
uint32_t through_code(const float *row, double chord_cm, uint32_t alpha) {
	chem::optics::Spectrum t{};
	for (int i = 0; i < chem::optics::COUNT; ++i) {
		t[static_cast<size_t>(i)] = chem::portable::exp(-static_cast<double>(row[i]) * chord_cm);
	}
	return flat_code(chem::optics::colour(t), alpha);
}

// (Stage 1967) the same as a veil over what is behind it: as opaque as the light it takes of the channel it takes most of, so
// (on a white wall) what shows is the wall through it; a gas that takes next to nothing is clear
uint32_t veil_code(const float *row, double chord_cm) {
	const uint32_t through = through_code(row, chord_cm, 0);
	const uint32_t r = through >> 24 & 0xff, g = through >> 16 & 0xff, b = through >> 8 & 0xff, least = std::min({ r, g, b }), takes = 255 - least;
	const auto of = [&](uint32_t c) { return takes == 0 ? 0u : (c - least) * 255 / takes; };
	return of(r) << 24 | of(g) << 16 | of(b) << 8 | takes;
}

// (Stage 955) erfc, Abramowitz and Stegun's 7.1.26 (within 1.5e-7), as the per-pixel source's erfc_of
double erfc_of(double x) {
	const double a = std::abs(x), t = 1.0 / (1.0 + 0.3275911 * a);
	const double e = t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429)))) * chem::portable::exp(-a * a);
	return x >= 0.0 ? e : 2.0 - e;
}

// a reflectance row's colour in the room's light (a sediment)
uint32_t reflected_code(const float *row) {
	chem::optics::Spectrum r{};
	double sum = 0.0;
	for (int i = 0; i < chem::optics::COUNT; ++i) {
		r[static_cast<size_t>(i)] = std::clamp(static_cast<double>(row[i]), 0.0, 1.0);
		sum += r[static_cast<size_t>(i)];
	}
	return sum > 0.0 ? flat_code(chem::optics::colour(r)) : 0xb8b0a0ffu; // (Ui::Impl::BED_COLOUR)
}

// glass's line: a blue-grey that reads on the room's light wall and on the dark cabinet
constexpr uint32_t FLAT_GLASS = 0x6f8aa3ffu;
// a liquid's surface's line
constexpr uint32_t FLAT_SURFACE = 0x6f8aa3b0u;

} // namespace

auto Ui::Impl::scene_row(int set, int which) const -> const float * {
	using namespace optics_layout;
	const size_t at = static_cast<size_t>((set * ROWS_PER_SET + which) * ROW);
	return set >= 0 && at + ROW <= scene.rows.size() ? &scene.rows[at] : nullptr;
}

auto Ui::Impl::body_set(size_t b) const -> int {
	using namespace optics_layout;
	if (b >= scene.body_slot.size() || scene.body_slot[b] < 0) {
		return -1;
	}
	const size_t at = static_cast<size_t>(HEADER_VECS + scene.body_slot[b] * BODY_VECS + SET) * 4;
	return at < scene.table.size() ? static_cast<int>(scene.table[at]) : -1;
}

// (Stage 345, GAME_SPEC §13, To a mark) the pour bar's colours: the vessel in hand's liquid as the pass has it, its
// layers' each (its bands' sets, from the bottom), through its inside's width where its liquid's middle stands; (Stage
// 381) and the target bar's, the vessel it pours into
auto Ui::Impl::bar_capture(const std::vector<OpticsBody> &bodies) -> void {
	using namespace optics_layout;
	const auto capture = [&](int index, std::vector<uint32_t> &colours, uint32_t &bed) {
		if (index < 0 || index >= static_cast<int>(view.items.size())) {
			return;
		}
		const ItemView &v = view.items[static_cast<size_t>(index)];
		const glass::Vessel *g = glass_of(v);
		for (size_t b = 0; b < bodies.size() && g != nullptr; ++b) {
			// (Stage 381) its own body, by its id: while it fills or empties its body is a copy of it at the frame's time
			// (`drawn_item`), not it (not a stream of it, nor its print, nor a supply's box named for it)
			if (bodies[b].shape != OpticsBody::Item || bodies[b].item == nullptr || bodies[b].named != nullptr || bodies[b].item->id != v.id) {
				continue;
			}
			const int set = body_set(b);
			const double chord = 2.0 * g->radius_inside(std::clamp(g->level(v.solid_ml + 0.5 * v.liquid_ml), g->floor, g->height));
			const float *bands = scene_row(set, BANDS_ROW);
			const int count = bands != nullptr ? static_cast<int>(bands[0]) : 0;
			colours.clear();
			for (int j = 0; j < count && j < MAX_BANDS; ++j) {
				const float *row = scene_row(static_cast<int>(bands[1 + BAND_STRIDE * j]), LIQUID_ROW);
				colours.push_back(row != nullptr ? through_code(row, chord, 0xff) : 0xc8dcf0ffu);
			}
			if (count <= 0) {
				const float *row = scene_row(set, LIQUID_ROW);
				colours.push_back(row != nullptr ? through_code(row, chord, 0xff) : 0xc8dcf0ffu);
			}
			// (Stage 475) its bed's, as the flat picture's sediment is
			const float *solid = scene_row(set, SOLID_ROW);
			bed = solid != nullptr ? reflected_code(solid) : BED_COLOUR;
			return;
		}
	};
	// (Stage 779) each card's bar, as a pour's
	card_colours.clear();
	for (const int k : hud_items()) {
		auto &[colours, bed] = card_colours[view.items[static_cast<size_t>(k)].id];
		bed = BED_COLOUR;
		capture(k, colours, bed);
	}
	if (faint_bars()) { // (Stage 1745: the faint pair shows each liquid's own colour, the layers' boundary seen before the press)
		capture(drag, bar_colours, bar_bed);
		return;
	}
	if (!(pouring || tap_fill >= 0) || !bar_on || drag < 0 || drag >= static_cast<int>(view.items.size())) { // (Stage 1398: a tap's fill too)
		return;
	}
	capture(drag, bar_colours, bar_bed);
	capture(pour_over, into_colours, into_bed);
}

// (Stage 345) an enamel's colour in the room's light (a vessel's print, as drawn on its bar)
auto Ui::Impl::ink_colour(const std::string &ink) -> uint32_t {
	return surface_colour(ink.c_str());
}

namespace {

// (Stage 1967) a polygon's part on one side of a line across (`axis` 0) or up (1): what lies under `at`, or over it
std::vector<float> part_beside(const std::vector<float> &xy, size_t axis, float at, bool under) {
	std::vector<float> out;
	const size_t n = xy.size() / 2;
	const auto in = [&](size_t k) { return under ? xy[2 * k + axis] <= at : xy[2 * k + axis] >= at; };
	for (size_t k = 0; k < n; ++k) {
		const size_t m = (k + 1) % n;
		if (in(k)) {
			out.insert(out.end(), { xy[2 * k], xy[2 * k + 1] });
		}
		if (in(k) != in(m)) {
			const float u = (at - xy[2 * k + axis]) / (xy[2 * m + axis] - xy[2 * k + axis]);
			float q[2] = { xy[2 * k] + (xy[2 * m] - xy[2 * k]) * u, xy[2 * k + 1] + (xy[2 * m + 1] - xy[2 * k + 1]) * u };
			q[axis] = at;
			out.insert(out.end(), { q[0], q[1] });
		}
	}
	return out;
}

// its area (pixels), its turns' sign dropped
double area_of(const std::vector<float> &xy) {
	double sum = 0.0;
	for (size_t k = 0, n = xy.size() / 2; k < n; ++k) {
		const size_t m = (k + 1) % n;
		sum += 0.5 * (static_cast<double>(xy[2 * k]) * xy[2 * m + 1] - static_cast<double>(xy[2 * m]) * xy[2 * k + 1]);
	}
	return std::fabs(sum);
}

} // namespace

// (Stage 1967) the commands from `since` on, less what of each lies within `gap`: a rectangle in up to four, a
// line in up to two, a polygon in the parts at its left, its right, over it and under it; a picture has no part of it
// drawn alone, so what of it is left is its screen's dark glass
auto Ui::Impl::flat_cut(DrawList &drawn, size_t since, const Rect &gap) const -> void {
	const float l = gap.x, t = gap.y, r = gap.x + gap.w, foot_y = gap.y + gap.h;
	std::vector<DrawCommand> was(drawn.commands.begin() + static_cast<std::ptrdiff_t>(since), drawn.commands.end());
	drawn.commands.resize(since);
	const auto rest_of = [&](const DrawCommand &c, uint32_t color) {
		const float x0 = c.x, y0 = c.y, x1 = c.x + c.w, y1 = c.y + c.h, top = std::max(y0, t), foot = std::min(y1, foot_y);
		const auto part = [&](float ax, float ay, float bx, float by) {
			if (bx > ax && by > ay) {
				drawn.commands.push_back(DrawCommand{ DrawCommand::Rect, color, 1, 0, 0, ax, ay, bx - ax, by - ay });
			}
		};
		part(x0, y0, x1, top);
		part(x0, foot, x1, y1);
		part(x0, top, std::min(x1, l), foot);
		part(std::max(x0, r), top, x1, foot);
	};
	for (const DrawCommand &c : was) {
		if (c.type == DrawCommand::Rect || c.type == DrawCommand::Image) {
			if (c.x >= r || c.x + c.w <= l || c.y >= foot_y || c.y + c.h <= t) {
				drawn.commands.push_back(c);
			} else {
				rest_of(c, c.type == DrawCommand::Image ? 0x101418ff : c.color);
			}
		} else if (c.type == DrawCommand::Line) {
			// (where it goes in and where it comes out, as shares of its length, its own half width clear of the edge)
			const float half = c.width / 2.0f, dx = c.w - c.x, dy = c.h - c.y;
			float in = 0.0f, out = 1.0f;
			const auto between = [&](float at, float d, float lo, float hi) {
				if (d == 0.0f) {
					if (at <= lo || at >= hi) {
						out = -1.0f;
					}
					return;
				}
				const float a = (lo - at) / d, b = (hi - at) / d;
				in = std::max(in, std::min(a, b));
				out = std::min(out, std::max(a, b));
			};
			between(c.x, dx, l - half, r + half);
			between(c.y, dy, t - half, foot_y + half);
			if (out <= in) {
				drawn.commands.push_back(c);
				continue;
			}
			DrawCommand part = c;
			if (in > 0.0f) {
				part.w = c.x + dx * in;
				part.h = c.y + dy * in;
				drawn.commands.push_back(part);
			}
			if (out < 1.0f) {
				part = c;
				part.x = c.x + dx * out;
				part.y = c.y + dy * out;
				drawn.commands.push_back(part);
			}
		} else if (c.type == DrawCommand::Polygon) {
			const size_t base = list.points.size() / 2; // (`drawn`'s points stand after the list's)
			const auto first = drawn.points.begin() + static_cast<std::ptrdiff_t>((static_cast<size_t>(c.first) - base) * 2);
			const std::vector<float> xy(first, first + static_cast<std::ptrdiff_t>(c.count) * 2);
			const std::vector<float> middle = part_beside(part_beside(xy, 0, l, false), 0, r, true);
			if (area_of(part_beside(part_beside(middle, 1, t, false), 1, foot_y, true)) <= 0.1) {
				drawn.commands.push_back(c);
				continue;
			}
			for (const std::vector<float> &part : { part_beside(xy, 0, l, true), part_beside(xy, 0, r, false), part_beside(middle, 1, t, true), part_beside(middle, 1, foot_y, false) }) {
				if (part.size() >= 6 && area_of(part) > 0.1) {
					DrawCommand cut = c;
					cut.first = static_cast<int32_t>(base + drawn.points.size() / 2);
					cut.count = static_cast<int32_t>(part.size() / 2);
					drawn.points.insert(drawn.points.end(), part.begin(), part.end());
					drawn.commands.push_back(cut);
				}
			}
		} else {
			drawn.commands.push_back(c);
		}
	}
}

auto Ui::Impl::paint_flat(bool only_rays) -> void {
	using namespace optics_layout;
	// what is drawn flat goes where the pass's picture would be: after what is under it, before what is over it
	DrawList drawn;
	const auto poly = [&](const std::vector<float> &xy, uint32_t color) {
		if (xy.size() < 6) {
			return;
		}
		const auto first = static_cast<int32_t>((list.points.size() + drawn.points.size()) / 2);
		drawn.points.insert(drawn.points.end(), xy.begin(), xy.end());
		drawn.commands.push_back(DrawCommand{ DrawCommand::Polygon, color, 1, first, static_cast<int32_t>(xy.size() / 2), 0, 0, 0, 0 });
	};
	const auto fill = [&](float x, float y, float w, float h, uint32_t color) {
		drawn.commands.push_back(DrawCommand{ DrawCommand::Rect, color, 1, 0, 0, x, y, w, h });
	};
	const auto line = [&](float x1, float y1, float x2, float y2, uint32_t color, float width) {
		drawn.commands.push_back(DrawCommand{ DrawCommand::Line, color, width, 0, 0, x1, y1, x2, y2 });
	};
	const auto row_of = [&](int set, int which) { return scene_row(set, which); };
	const auto set_of = [&](size_t b) { return body_set(b); };
	std::vector<size_t> order(flat_bodies.size());
	for (size_t i = 0; i < order.size(); ++i) {
		order[i] = i;
	}
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return flat_bodies[a].layer < flat_bodies[b].layer; });
	// (Stage 349) only the bodies read by their own rays (each rectangle's: the table's slot, each body given found by
	// its own), their passes not ready: the rest is the pass's
	std::vector<char> traced;
	if (only_rays) {
		traced.assign(flat_bodies.size(), 0);
		for (size_t b = 0; b < traced.size() && b < scene.body_slot.size(); ++b) {
			traced[b] = scene.body_slot[b] >= 0 && std::find(scene.rectangle_bodies.begin(), scene.rectangle_bodies.end(), scene.body_slot[b]) != scene.rectangle_bodies.end() ? 1 : 0;
		}
	}
	flat_painted.assign(flat_bodies.size(), 0);
	for (const size_t b : order) {
		if (only_rays && traced[b] == 0) {
			continue;
		}
		const size_t commands_before = drawn.commands.size();
		const OpticsBody &body = flat_bodies[b];
		switch (body.shape) {
		case OpticsBody::Slab:
		case OpticsBody::Grating:
			fill(body.x, body.y, body.w, body.h, body.light != nullptr ? light_code(body.light) : surface_colour(body.surface));
			break;
		case OpticsBody::Bar:
			line(body.x0, body.y0, body.x1, body.y1, surface_colour(body.surface), std::max(body.size, 1.0f));
			break;
		case OpticsBody::Print: // (Stage 345) a vessel's print: its strokes, each a line no thinner than a pixel
			for (const std::array<float, 8> &st : body.print != nullptr ? body.print->strokes : std::vector<std::array<float, 8>>{}) {
				line(st[0], st[1], st[2], st[3], surface_colour(body.surface), std::max(2.0f * st[4], 1.0f));
			}
			if (body.print != nullptr && body.print->coat.size() >= static_cast<size_t>(coat::HEAD_VECS) * 4) {
				// (Stage 441) a coat's texture: each ring's face its colour, as much as its mean stops (lab/coat.hpp's block)
				const std::vector<float> &k = body.print->coat;
				const bool drops = k[0] < 1.5f;
				const auto at = [&](float x_cm, float y_cm, std::vector<float> &xy) {
					const float ux = k[4] + x_cm * k[6], uy = k[5] - y_cm * k[6], dx = ux - k[8], dy = uy - k[9];
					xy.push_back(k[8] + k[10] * dx - k[11] * dy);
					xy.push_back(k[9] + k[11] * dx + k[10] * dy);
				};
				const uint32_t tint = surface_colour(body.surface) & 0xffffff00u;
				for (int r = 0; r < static_cast<int>(k[1]); ++r) {
					const float *ring = &k[static_cast<size_t>(coat::HEAD_VECS + coat::RING_VECS * r) * 4];
					const float stop = drops ? ring[5] * ring[6] : ring[7];
					const float low = std::max(ring[0], k[7]);
					if (!(stop > 0.0f) || !(ring[1] > low)) {
						continue;
					}
					std::vector<float> xy;
					at(-ring[2], low, xy);
					at(ring[2], low, xy);
					at(ring[3], ring[1], xy);
					at(-ring[3], ring[1], xy);
					poly(xy, tint | static_cast<uint32_t>(std::clamp(stop, 0.0f, 1.0f) * 255.0f + 0.5f));
				}
				if (drawn.commands.size() == commands_before) {
					line(body.x, body.y, body.x, body.y, tint, 1.0f); // (bare: a speck, so it is seen to be painted)
				}
			}
			break;
		case OpticsBody::Cone: // a flame: its apex at the top's middle, its base the bottom
			if (body.field != nullptr) {
				// (Stage 648) its channel, and a flame's parts each as a body of it alone would be drawn
				const auto channel_drawn = [&](int channel, const char *light, const std::array<double, 401> *glow_add) {
					// (Stage 313) a flame's field: the outline where its channel's column passes a sixth of its most (each
					// row's reach across, linear between the grid's cells), its emitter's colour with its metals' light
					using namespace flame_field;
					const auto mean = [&](int x, int z) { return (*body.field)[static_cast<size_t>((z * GRID_X + x) * CHANNELS + channel)]; };
					float most = 0.0f;
					for (int z = 0; z < GRID_Z; ++z) {
						for (int x = 0; x < GRID_X; ++x) {
							most = std::max(most, mean(x, z));
						}
					}
					// (Stage 314, GAME_SPEC §12.5 "A flame moves") at the frame's phase, as the pass draws it: its outline
					// moves with its puffs, its level the mean's
					Field at_phase_now;
					const std::array<float, flame_field::GRID> *grid = body.field;
					if (body.field_wave != nullptr && scene.phase >= 0.0f && body.field_hz > 0.0) {
						Field f;
						f.grid = *body.field;
						f.wave = *body.field_wave;
						at_phase_now = f.at_phase(scene.phase * body.field_hz, scene.phase_span * body.field_hz);
						grid = &at_phase_now.grid;
					}
					const auto col = [&](int x, int z) { return (*grid)[static_cast<size_t>((z * GRID_X + x) * CHANNELS + channel)]; };
					// (Stage 369) a cloud's grid spans its whole width, its rows at the square root of the height's share
					const bool cloud = body.field_cloud;
					std::vector<float> right, left;
					// (Stage 425) a plume past the screen's top (a warm beaker's dense iodine) cut there: the row it crosses the
					// top at, the rows over it left out
					float was_y = 0.0f, was_reach = 0.0f;
					bool any = false;
					for (int z = 0; z < GRID_Z && most > 0.0f; ++z) {
						int x = GRID_X - 1;
						while (x >= 0 && col(x, z) < most / 6.0f) {
							--x;
						}
						if (x < 0) {
							continue;
						}
						const float past = x + 1 < GRID_X ? (col(x, z) - most / 6.0f) / std::max(col(x, z) - col(x + 1, z), 1e-12f) : 0.5f;
						const float cell = (static_cast<float>(x) + 0.5f + std::clamp(past, 0.0f, 1.0f)) / GRID_X;
						const float u = (static_cast<float>(z) + 0.5f) / GRID_Z;
						// (Stage 382: a cloud's rows the wider the higher)
						const float row = cloud && body.field_foot < 1.0 ? static_cast<float>(body.field_foot + (1.0 - body.field_foot) * u * u) : 1.0f;
						const float reach = std::max(cloud ? 2.0f * cell - 1.0f : cell, 0.0f) * body.w * 0.5f * row;
						float y = body.y + body.h - (cloud ? u * u : u) * body.h, at = reach;
						const bool over = y < 0.0f;
						if (over) {
							if (!any || !(was_y > 0.0f)) {
								break;
							}
							at = was_reach + (reach - was_reach) * was_y / (was_y - y);
							y = 0.0f;
						}
						right.insert(right.end(), { body.x + body.w * 0.5f + at, y });
						left.insert(left.begin(), { body.x + body.w * 0.5f - at, y });
						if (over) {
							break;
						}
						any = true;
						was_y = y;
						was_reach = reach;
					}
					right.insert(right.end(), left.begin(), left.end());
					// (a cloud: a pale haze, the fog's white half seen through; Stage 382: a coloured gas's, what half its most
					// column takes)
					const bool tinted = cloud && body.field_absorb != nullptr && body.field_absorb->size() >= static_cast<size_t>(ROW);
					poly(right, tinted ? through_code(body.field_absorb->data(), 0.5 * most * body.field_scale, 0xc0u)
							   : cloud ? 0xeef2f670u
									   : light_code(light, glow_add, channel == MANTLE ? 0xa0u : 0xffu));
				};
				channel_drawn(body.field_channel, body.light != nullptr ? body.light : body.thermal, body.glow_add);
				for (int k = 0; k < body.field_part_count && k < optics_layout::FIELD_PARTS_MOST; ++k) {
					const OpticsBody::FieldPart &part = body.field_parts[static_cast<size_t>(k)];
					channel_drawn(part.channel, part.light != nullptr ? part.light : part.thermal, nullptr);
				}
				break;
			}
			poly({ body.x, body.y + body.h, body.x + body.w, body.y + body.h, body.x + body.w / 2, body.y }, light_code(body.light));
			break;
		case OpticsBody::Screen:
			if (body.image != nullptr && body.image_w > 0 && body.image_h > 0) {
				drawn.commands.push_back(DrawCommand{ DrawCommand::Image, 0xffffffff, 1, static_cast<int32_t>(list.images.size() + drawn.images.size()), 0, body.x, body.y, body.w, body.h });
				drawn.images.push_back(DrawImage{ body.image_w, body.image_h, body.image, body.image_hash });
			} else {
				fill(body.x, body.y, body.w, body.h, 0x101418ff);
			}
			break;
		case OpticsBody::Sensor:
			fill(body.x, body.y, body.w, body.h, 0x101418ff);
			break;
		case OpticsBody::Item: {
			const ItemView *v = body.item;
			const glass::Vessel *g = v != nullptr ? glass_of(*v) : nullptr;
			if (v != nullptr && v->kind == "balloon") {
				// a balloon: its rubber's simulated shape (Stage 1429, body.shaped), its outline turned both ways about its axis
				// and filling its rectangle; burst or on nothing, an ellipse
				std::vector<float> xy;
				if (body.shaped != nullptr && body.shaped->height > 0.0 && !body.shaped->outside.empty()) {
					const glass::Vessel &rubber = *body.shaped;
					std::vector<glass::Point> half;
					for (const glass::Piece &piece : rubber.outside) {
						for (int k = 0; k < (piece.arc ? 4 : 1); ++k) {
							half.push_back(piece.at(k / 4.0));
						}
					}
					half.push_back(rubber.outside.back().b);
					const double sx = body.w / std::max(rubber.diameter, 1e-9), sy = body.h / rubber.height, cx = body.x + body.w / 2.0;
					for (int side = -1; side <= 1; side += 2) {
						for (size_t k = 0; k < half.size(); ++k) {
							const glass::Point &q = half[side < 0 ? half.size() - 1 - k : k];
							xy.push_back(static_cast<float>(cx + side * q.r * sx));
							xy.push_back(static_cast<float>(body.y + q.y * sy));
						}
					}
				} else {
					constexpr int STEPS = 32;
					for (int k = 0; k < STEPS; ++k) {
						const double a = 2.0 * 3.14159265358979 * k / STEPS;
						xy.push_back(static_cast<float>(body.x + body.w * (0.5 + 0.5 * chem::portable::cos(a))));
						xy.push_back(static_cast<float>(body.y + body.h * (0.5 + 0.5 * chem::portable::sin(a))));
					}
				}
				poly(xy, (surface_colour("rubber") & 0xffffff00u) | 0xd0u);
				break;
			}
			if (g == nullptr || !(g->height > 0.0) || body.tubing != nullptr) {
				// a tube's stretch, anything else of glass with no shape here: its rectangle's outline (TDD 244, Open)
				line(body.x, body.y, body.x + body.w, body.y, FLAT_GLASS, 2);
				line(body.x + body.w, body.y, body.x + body.w, body.y + body.h, FLAT_GLASS, 2);
				line(body.x + body.w, body.y + body.h, body.x, body.y + body.h, FLAT_GLASS, 2);
				line(body.x, body.y + body.h, body.x, body.y, FLAT_GLASS, 2);
				break;
			}
			// its frame: cm up from its base on its axis, to the screen; upside down, from its rectangle's top; turned
			// about its pivot by its angle
			const double s = body.h / g->height, cx = body.x + body.w / 2.0;
			const double ca = chem::portable::cos(body.angle), sa = chem::portable::sin(body.angle);
			const auto at = [&](double r_cm, double y_cm, std::vector<float> &out) {
				double px = cx + r_cm * s, py = body.flipped ? body.y + y_cm * s : body.y + body.h - y_cm * s;
				if (body.angle != 0.0f) {
					const double dx = px - body.pivot_x, dy = py - body.pivot_y;
					px = body.pivot_x + dx * ca - dy * sa;
					py = body.pivot_y + dx * sa + dy * ca;
				}
				out.push_back(static_cast<float>(px));
				out.push_back(static_cast<float>(py));
			};
			// a part of its inside between two heights (cm over its base), as a polygon
			const auto inside = [&](double lo, double hi, uint32_t color) {
				if (!((hi - lo) * s > 0.25)) { // (Stage 261: a part thinner than a quarter pixel has no area to cut)
					return;
				}
				constexpr int STEPS = 16;
				std::vector<float> xy;
				for (int k = 0; k <= STEPS; ++k) {
					const double y = lo + (hi - lo) * k / STEPS;
					at(-g->radius_inside(std::clamp(y, g->floor, g->height)), y, xy);
				}
				for (int k = STEPS; k >= 0; --k) {
					const double y = lo + (hi - lo) * k / STEPS;
					at(g->radius_inside(std::clamp(y, g->floor, g->height)), y, xy);
				}
				poly(xy, color);
			};
			const int set = set_of(b);
			const double lies_ml = v->off_ml > 0.0 ? v->sediment_ml() : v->solid_ml; // (Stage 485: what floats is drawn where it floats)
			const double solid_top = lies_ml > 0.0 ? g->level(lies_ml) : g->floor;
			const double liquid_top = v->liquid_ml > 0.0 ? g->level(std::max(v->condensed_ml, v->solid_ml + v->liquid_ml)) : solid_top; // (Stage 485: its solutes' volume too, as its bands')
			const double chord = 2.0 * g->radius_inside(std::clamp(0.5 * (solid_top + liquid_top), g->floor, g->height));
			const float *bands = row_of(set, BANDS_ROW);
			const int band_count = bands != nullptr ? static_cast<int>(bands[0]) : 0;
			if (band_count > 0) { // its layers, each its own set, from the bottom
				const int count = std::min(band_count, MAX_BANDS);
				std::vector<float> blend(static_cast<size_t>(ROW));
				for (int j = 0; j < count; ++j) {
					const float *e = bands + 1 + BAND_STRIDE * j;
					// (Stage 261) its levels over the base, as the tracer reads them; the lowest's bottom and the top one's
					// top are no end there (-1e9, 1e9): here the sediment's top and the liquid's
					const double lo = std::clamp(static_cast<double>(e[1]), solid_top, liquid_top);
					const double hi = std::clamp(static_cast<double>(e[2]), solid_top, liquid_top);
					const float *row = row_of(static_cast<int>(e[0]), LIQUID_ROW);
					// (Stage 455) its colour running on into its neighbours' (its profile about its middle), as the tracer reads
					// it: in slices, each its blend at its own middle
					// (Stage 955) a front between two (a run below 0, its scale) by its error function about their boundary
					const int slices = row != nullptr && (e[4] != 0.0f || e[5] != 0.0f) ? 8 : 1;
					for (int k = 0; k < slices; ++k) {
						const double slice_lo = lo + (hi - lo) * k / slices, slice_hi = lo + (hi - lo) * (k + 1) / slices, z = 0.5 * (slice_lo + slice_hi);
						const float *seen = row;
						const float alpha = z < e[3] ? e[4] : e[5];
						if (slices > 1 && alpha != 0.0f) {
							const float *beside = z < e[3] ? e - BAND_STRIDE : e + BAND_STRIDE;
							const float *other = row_of(static_cast<int>(beside[0]), LIQUID_ROW);
							const double w = other == nullptr ? 0.0 : alpha > 0.0f ? alpha * std::clamp((z - e[3]) / (beside[3] - e[3]), 0.0, 1.0) : 0.5 * erfc_of(std::abs(z - (z < e[3] ? e[1] : e[2])) / -alpha);
							for (size_t i = 0; i < blend.size(); ++i) {
								blend[i] = static_cast<float>((1.0 - w) * row[i] + w * (other != nullptr ? other[i] : row[i]));
							}
							seen = blend.data();
						}
						inside(slice_lo, slice_hi, seen != nullptr ? through_code(seen, 2.0 * g->radius_inside(std::clamp(z, g->floor, g->height)), 0xe0) : 0xc8dcf0a0);
					}
				}
			} else if (liquid_top > solid_top) {
				const float *row = row_of(set, LIQUID_ROW);
				inside(solid_top, liquid_top, row != nullptr ? through_code(row, chord, 0xe0) : 0xc8dcf0a0);
			}
			// (Stage 382) the gas over its contents, where it takes any light (iodine's violet)
			if (const float *gas = row_of(set, GAS_ROW); gas != nullptr && *std::max_element(gas, gas + ROW) > 1e-4f && g->height > liquid_top) {
				inside(liquid_top, g->height, veil_code(gas, 2.0 * g->radius_inside(std::clamp(0.5 * (liquid_top + g->height), g->floor, g->height))));
			}
			// its surface: a line, so a clear liquid reads as one
			const double surface = liquid_top; // (Stage 261: layered too; the top band's top is no end)
			if (surface > solid_top) {
				const double r = g->radius_inside(std::clamp(surface, g->floor, g->height));
				std::vector<float> xy;
				at(-r, surface, xy);
				at(r, surface, xy);
				line(xy[0], xy[1], xy[2], xy[3], FLAT_SURFACE, 2);
			}
			// (Stage 485) what lies off its floor, each slab its own solids' colour (the scene's first SLABS_MOST)
			if (v->slabs.size() <= static_cast<size_t>(SLABS_MOST)) {
				const float *temps = row_of(set, TEMPS_ROW);
				for (size_t k = 0; k < v->slabs.size(); ++k) {
					const int key = temps != nullptr ? static_cast<int>(temps[static_cast<size_t>(SEDIMENT_AT + SEDIMENT_SLABS) + k]) : 0;
					const float *row = row_of(key > 0 ? static_cast<int>(temps[SEDIMENT_AT + 1]) + key - 1 : set, SOLID_ROW);
					const double lo = std::clamp(g->level(v->slabs[k].from_ml), solid_top, liquid_top), hi = std::clamp(g->level(v->slabs[k].to_ml), solid_top, liquid_top);
					inside(lo, hi, row != nullptr ? reflected_code(row) : BED_COLOUR);
				}
			}
			if (solid_top > g->floor) {
				const float *row = row_of(set, SOLID_ROW);
				inside(g->floor, solid_top, row != nullptr ? reflected_code(row) : BED_COLOUR);
			}
			// its glass: the outside's line on each side, and its base
			constexpr int STEPS = 24;
			for (const int side : { -1, 1 }) {
				std::vector<float> xy;
				for (int k = 0; k <= STEPS; ++k) {
					const double y = g->height * k / STEPS;
					at(side * g->radius_outside(y), y, xy);
				}
				for (size_t k = 2; k < xy.size(); k += 2) {
					line(xy[k - 2], xy[k - 1], xy[k], xy[k + 1], FLAT_GLASS, 2);
				}
			}
			std::vector<float> base;
			at(-g->radius_outside(0.0), 0.0, base);
			at(g->radius_outside(0.0), 0.0, base);
			line(base[0], base[1], base[2], base[3], FLAT_GLASS, 2);
			break;
		}
		default:
			break;
		}
		flat_painted[b] = static_cast<int32_t>(drawn.commands.size() - commands_before); // (Stage 349)
		// (Stage 1967) an open panel stands over the room, as in the passes: only its own and what is in hand lie over it
		if (body.layer != 1 && (static_cast<uint32_t>(body.hidden) & PANEL_BIT) == 0) {
			for (const Drawer d : { Drawer::Supplies, Drawer::Storage }) {
				if (const Rect open = drawn_open(d); open.w > 0.0f && open.h > 0.0f) {
					flat_cut(drawn, commands_before, open);
				}
			}
		}
	}
	// spliced in at `above`: the flat picture is under what is painted over the pass; (Stage 349) the rectangles' bodies,
	// their passes not ready, the first of what is painted over it (the pass's picture is there, plain under them)
	const auto at = static_cast<std::ptrdiff_t>(std::clamp<int32_t>(list.above, 0, static_cast<int32_t>(list.commands.size())));
	list.points.insert(list.points.end(), drawn.points.begin(), drawn.points.end());
	list.images.insert(list.images.end(), drawn.images.begin(), drawn.images.end());
	list.commands.insert(list.commands.begin() + at, drawn.commands.begin(), drawn.commands.end());
	if (at <= static_cast<std::ptrdiff_t>(list.panel_first)) { // (Stage 1714) the panel's commands stand that much later
		list.panel_first += static_cast<int32_t>(drawn.commands.size());
		list.panel_end += static_cast<int32_t>(drawn.commands.size());
	}
	if (only_rays) {
		rays_flat_count = static_cast<int32_t>(drawn.commands.size());
		return;
	}
	list.above += static_cast<int32_t>(drawn.commands.size());
}

} // namespace lab
