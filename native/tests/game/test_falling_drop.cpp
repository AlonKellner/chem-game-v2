// A drop falling from a tip is seen (Stage 1087, GAME_SPEC §11 A falling drop seen): from the tip to the surface, gone in
// the very frame the liquid takes it. (Stage 1190: the pass's own body, the one that hung, drawn long by its frame's
// fall; no mask laid over the pass.)
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

// a burette of `dripped` over a beaker of water (the burette's tap shut, `attach`ed by the test)
std::unique_ptr<lab::Ui> bench(const std::string &dripped) {
	const std::string text = R"({"format": "chem-bench/2", "seed": 7, "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "burette", "kind": "vessel", "glassware": "burette", "volume_ml": 50, "wall": "glass", "wall_g": 60, "at": [15, 17],
			"contents": )" + dripped +
			R"(},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [22, 23],
			"contents": {"water": {"g": 100}}}]})";
	std::string why;
	auto ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (const char *command : { R"({"do": "attach", "item": "burette", "to": "beaker"})", R"({"do": "cap", "item": "burette", "to": 0.05})" }) {
		REQUIRE_MESSAGE(ui->lab().command(command, why), command << ": " << why);
	}
	return ui;
}

struct Box {
	float x = 0, y = 0, w = 0, h = 0;
	int body = -1;
};
Box box(const lab::OpticsScene &scene, const std::string &id) {
	Box out;
	out.body = lab::optics_body(scene, id);
	REQUIRE(out.body >= 0);
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + out.body * L::BODY_VECS + L::RECT) * 4];
	out.x = r[0], out.y = r[1], out.w = r[2], out.h = r[3];
	return out;
}
float surface_row(const lab::OpticsScene &scene, const std::string &id) {
	const Box b = box(scene, id);
	const double *lie = &scene.shapes_exact[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
	const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + b.body * L::BODY_VECS + L::FORM) * 4 + 1]);
	return b.y + b.h - static_cast<float>(lie[15] / cm_per_px);
}

// a mask's polygon over the pass, as the draw list has it: its colour and its bounds (a capsule's 18 points)
struct Mask {
	uint32_t rgba = 0;
	float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
	std::vector<float> xy;
};
std::vector<Mask> masks(const lab::DrawList &list, float column, float from_row, float to_row) {
	std::vector<Mask> out;
	for (size_t k = static_cast<size_t>(std::max(list.above, 0)); k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type != lab::DrawCommand::Polygon || c.count != 18) {
			continue;
		}
		Mask m;
		m.rgba = c.color;
		for (int p = 0; p < c.count; ++p) {
			const float x = list.points[static_cast<size_t>(c.first + p) * 2], y = list.points[static_cast<size_t>(c.first + p) * 2 + 1];
			m.xy.push_back(x), m.xy.push_back(y);
			m.left = std::min(m.left, x), m.right = std::max(m.right, x);
			m.top = std::min(m.top, y), m.bottom = std::max(m.bottom, y);
		}
		if (m.left < column && m.right > column && m.bottom > from_row && m.top < to_row) {
			out.push_back(m);
		}
	}
	return out;
}

double liquid_ml(lab::Ui &ui, const std::string &id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return v.liquid_ml;
		}
	}
	return 0.0;
}

bool inside(const std::vector<float> &xy, float x, float y) {
	bool in = false;
	for (size_t i = 0, j = xy.size() - 2; i < xy.size(); j = i, i += 2) {
		if ((xy[i + 1] > y) != (xy[j + 1] > y) && x < (xy[j] - xy[i]) * (y - xy[i + 1]) / (xy[j + 1] - xy[i + 1]) + xy[i]) {
			in = !in;
		}
	}
	return in;
}

// (a look: FALL_SHOTS=dir writes each frame of a drop's fall as the truth draws it with the mask laid over it, a strip
// of them side by side, a PPM)
struct Strip {
	std::string name;
	std::vector<std::vector<uint8_t>> frames;
	int w = 0, h = 0;
	void add(lab::Ui &ui, float column, float from_row, float to_row) {
		if (std::getenv("FALL_SHOTS") == nullptr) {
			return;
		}
		constexpr int UP = 6, HALF = 20;
		const lab::OpticsScene &scene = ui.optics();
		const lab::DrawList &list = ui.draw();
		const std::vector<Mask> laid = masks(list, column, from_row - 4.0f, to_row + 4.0f);
		const int x0 = static_cast<int>(column) - HALF, y0 = static_cast<int>(from_row) - 4;
		w = 2 * HALF * UP;
		h = (static_cast<int>(to_row - from_row) + 24) * UP;
		std::vector<uint8_t> out(static_cast<size_t>(w * h) * 3);
		std::vector<double> behind(static_cast<size_t>(w / UP * h / UP) * 3);
		for (int y = 0; y < h / UP; ++y) {
			for (int x = 0; x < w / UP; ++x) {
				lab::optics_area_truth(scene, x0 + x, y0 + y, 2, &behind[static_cast<size_t>(y * w / UP + x) * 3]);
			}
		}
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				double c[3];
				for (int k = 0; k < 3; ++k) {
					const double v = behind[static_cast<size_t>(y / UP * (w / UP) + x / UP) * 3 + static_cast<size_t>(k)];
					c[k] = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				}
				const float px = static_cast<float>(x0) + (static_cast<float>(x) + 0.5f) / UP, py = static_cast<float>(y0) + (static_cast<float>(y) + 0.5f) / UP;
				for (const Mask &m : laid) {
					if (inside(m.xy, px, py)) {
						const double a = (m.rgba & 0xff) / 255.0;
						for (int k = 0; k < 3; ++k) {
							c[k] = c[k] * (1.0 - a) + a * ((m.rgba >> (24 - 8 * k)) & 0xff) / 255.0;
						}
					}
				}
				for (int k = 0; k < 3; ++k) {
					out[static_cast<size_t>(y * w + x) * 3 + static_cast<size_t>(k)] = static_cast<uint8_t>(std::clamp(c[k] * 255.0 + 0.5, 0.0, 255.0));
				}
			}
		}
		frames.push_back(std::move(out));
	}
	void write() const {
		const char *dir = std::getenv("FALL_SHOTS");
		if (dir == nullptr || frames.empty()) {
			return;
		}
		std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
		constexpr int GAP = 6;
		out << "P6\n" << static_cast<int>(frames.size()) * (w + GAP) << " " << h << "\n255\n";
		for (int y = 0; y < h; ++y) {
			for (const auto &f : frames) {
				out.write(reinterpret_cast<const char *>(f.data()) + static_cast<std::ptrdiff_t>(y * w) * 3, static_cast<std::streamsize>(w) * 3);
				for (int k = 0; k < GAP * 3; ++k) {
					out.put(0);
				}
			}
		}
	}
};

// drips the burette into the beaker frame by frame at 1/60 s, as a person sees it: the first drops' frames
struct Fallen {
	int seen_frames = 0, landings = 0, lens = 0, tinted = 0;
	float lowest_short = 1e9f; // how short of the surface the mask's foot stood, at most, in the frame before it landed
	uint32_t colour = 0;
};
Fallen drip(lab::Ui &ui, const std::string &shots) {
	Fallen out;
	Strip strip;
	strip.name = shots;
	double held = liquid_ml(ui, "beaker");
	int since_seen = 0;
	float foot = 0.0f;
	bool was = false;
	for (int frame = 0; frame < 900 && out.landings < 3; ++frame) {
		ui.frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui.optics();
		const Box tip = box(scene, "burette");
		const float column = tip.x + 0.5f * tip.w, from = tip.y + tip.h, to = surface_row(scene, "beaker");
		REQUIRE(to > from);
		// (Stage 1190) nothing laid over the pass; each drop the screen places is a body of the pass, its liquid's own
		CHECK(masks(ui.draw(), column, from + 1.0f, to + 2.0f).empty());
		std::vector<Mask> now;
		for (const lab::FallingDrop &d : ui.falling_drops()) {
			if (d.id.rfind("burette~drop", 0) != 0) {
				continue;
			}
			CHECK(lab::optics_body(scene, d.id) >= 0);
			Mask m;
			m.rgba = d.lens ? 0xffffffffu : d.rgba;
			m.left = std::min(d.x, d.tail_x) - d.r, m.right = std::max(d.x, d.tail_x) + d.r;
			m.top = std::min(d.y, d.tail_y) - d.r, m.bottom = std::max(d.y, d.tail_y) + d.r;
			now.push_back(m);
		}
		const double holds = liquid_ml(ui, "beaker");
		const bool grew = holds > held + 0.01;
		held = holds;
		if (grew) {
			// (it is gone in the frame the liquid takes it, and was on the surface's edge the frame before)
			++out.landings;
			CAPTURE(frame);
			CHECK(was);
			CHECK(now.empty());
			out.lowest_short = std::min(out.lowest_short, to - foot);
			since_seen = 0;
		}
		if (!now.empty()) {
			float bottom = 0.0f;
			for (const Mask &m : now) {
				bottom = std::max(bottom, m.bottom);
				CHECK(m.top > from - 2.0f);
				CHECK(m.bottom < to + 2.0f);
				const uint32_t r = m.rgba >> 24, g = (m.rgba >> 16) & 0xff, b = (m.rgba >> 8) & 0xff;
				if (r == 255 && g == 255 && b == 255) {
					++out.lens;
				} else if (b > r + 40) {
					++out.tinted;
					out.colour = m.rgba;
				}
			}
			if (was) {
				CHECK(bottom >= foot - 0.5f); // (the same drop, or the next after it landed: never back up)
			}
			foot = bottom;
			++out.seen_frames;
			++since_seen;
		}
		if ((out.landings == 0 && (since_seen > 0 || grew))) {
			strip.add(ui, column, from, to);
		}
		was = !now.empty();
		if (!was) {
			foot = 0.0f;
		}
	}
	strip.write();
	return out;
}

} // namespace

TEST_CASE("falling drop: person-paced, a burette's drops of water into a beaker of water are seen on their way down, frame by frame, and are gone in the frame the beaker takes them (Stage 1087)") {
	auto ui = bench(R"({"water": {"g": 40}})");
	const Fallen out = drip(*ui, "water");
	MESSAGE("landed " << out.landings << ", seen " << out.seen_frames << " frames, " << out.lens << " lens layers, short of the surface at most " << out.lowest_short << " px");
	CHECK(out.landings >= 3);
	CHECK(out.seen_frames >= 3 * out.landings); // several frames a fall
	CHECK(out.lens > 0); // a clear liquid's: a lens
	CHECK(out.tinted == 0);
}

TEST_CASE("falling drop: a copper sulfate solution's drop is blue, its liquid's absorbance, not clear (Stage 1087)") {
	auto ui = bench(R"({"water": {"g": 30}, "copper_sulfate_aq": {"mol": 0.015}})");
	const Fallen out = drip(*ui, "copper_sulfate");
	MESSAGE("landed " << out.landings << ", seen " << out.seen_frames << " frames, colour " << std::hex << out.colour);
	CHECK(out.landings >= 3);
	CHECK(out.tinted > 0);
	CHECK(out.lens == 0);
}
