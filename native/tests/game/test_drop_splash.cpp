// A drop's splash where it lands (Stage 1186, GAME_SPEC §11 A splash): a small crater under the surface, its ring and a
// Worthington jet, drawn over what is there from the frame the liquid takes the drop, and gone after its time. Read off
// the draw list alone, on the drop plumes' bench.
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace {

namespace L = lab::optics_layout;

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

struct Shape {
	uint32_t rgba = 0;
	float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
	std::vector<float> xy;
};
// the polygons over the pass within a box of the screen; a falling drop's mask (eighteen points) left out
std::vector<Shape> shapes(const lab::DrawList &list, float left, float top, float right, float bottom, bool falls = false) {
	std::vector<Shape> out;
	for (size_t k = static_cast<size_t>(std::max(list.above, 0)); k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type != lab::DrawCommand::Polygon || (!falls && c.count == 18)) {
			continue;
		}
		Shape m;
		m.rgba = c.color;
		for (int p = 0; p < c.count; ++p) {
			const float x = list.points[static_cast<size_t>(c.first + p) * 2], y = list.points[static_cast<size_t>(c.first + p) * 2 + 1];
			m.xy.push_back(x), m.xy.push_back(y);
			m.left = std::min(m.left, x), m.right = std::max(m.right, x);
			m.top = std::min(m.top, y), m.bottom = std::max(m.bottom, y);
		}
		if (m.left >= left && m.right <= right && m.top >= top && m.bottom <= bottom) {
			out.push_back(std::move(m));
		}
	}
	return out;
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

// (a look: SPLASH_SHOTS=dir writes the frames of a drop's fall and splash as the truth draws them with the masks laid
// over, a strip of them side by side, a PPM)
struct Strip {
	std::string name;
	std::vector<std::vector<uint8_t>> frames;
	int w = 0, h = 0;
	void add(lab::Ui &ui, float column, float from_row, float to_row) {
		if (std::getenv("SPLASH_SHOTS") == nullptr) {
			return;
		}
		constexpr int UP = 6, HALF = 22;
		const lab::OpticsScene &scene = ui.optics();
		const lab::DrawList &list = ui.draw();
		const int x0 = static_cast<int>(column) - HALF, y0 = static_cast<int>(from_row) - 4;
		const int wide = 2 * HALF, high = static_cast<int>(to_row - from_row) + 30;
		const std::vector<Shape> laid = shapes(list, column - 60.0f, from_row - 8.0f, column + 60.0f, to_row + 60.0f, true);
		w = wide * UP;
		h = high * UP;
		std::vector<uint8_t> out(static_cast<size_t>(w * h) * 3);
		std::vector<double> behind(static_cast<size_t>(wide * high) * 3);
		for (int y = 0; y < high; ++y) {
			for (int x = 0; x < wide; ++x) {
				lab::optics_area_truth(scene, x0 + x, y0 + y, 2, &behind[static_cast<size_t>(y * wide + x) * 3]);
			}
		}
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				double c[3];
				for (int k = 0; k < 3; ++k) {
					const double v = behind[static_cast<size_t>(y / UP * wide + x / UP) * 3 + static_cast<size_t>(k)];
					c[k] = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				}
				const float px = static_cast<float>(x0) + (static_cast<float>(x) + 0.5f) / UP, py = static_cast<float>(y0) + (static_cast<float>(y) + 0.5f) / UP;
				for (const Shape &m : laid) {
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
		const char *dir = std::getenv("SPLASH_SHOTS");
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

// the tap of a burette opened a little over its vessel, frame by frame at 1/60 s, and shut as the first drop lands: what
// is drawn at the surface from then
void drip(const std::string &burette, const std::string &vessel, const std::string &shots, bool clear) {
	const double frame = 1.0 / 60.0;
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(p.ui->choose("drop_plumes", why), why);
	p.ui->whole_view();
	p.click("item:" + burette);
	for (int k = 0; k < 60; ++k) {
		p.ui->frame(frame);
	}
	p.click("cap:" + burette + "@0.05");
	REQUIRE(p.item(burette).cap > 0.0);

	Strip strip;
	strip.name = shots;
	const auto at_surface = [&](float &column, float &from, float &to) {
		const lab::OpticsScene &scene = p.ui->optics();
		const Box tip = box(scene, burette);
		column = tip.x + 0.5f * tip.w, from = tip.y + tip.h, to = surface_row(scene, vessel);
		return shapes(p.ui->draw(), column - 40.0f, to - 30.0f, column + 40.0f, to + 30.0f);
	};
	float column = 0, from = 0, to = 0;
	int waited = 0;
	bool falling = false;
	while (!(p.item(vessel).landed_ml > 0.0) && waited < 60 * 60) {
		p.ui->frame(frame);
		++waited;
		const std::vector<Shape> now = at_surface(column, from, to);
		if (p.item(vessel).landed_ml > 0.0) {
			break;
		}
		CHECK(now.empty()); // (nothing at the surface before a drop has landed)
		const bool in_air = !p.item(burette).aloft.empty();
		if (in_air || falling) {
			strip.add(*p.ui, column, from, to);
		}
		falling = in_air;
	}
	REQUIRE(p.item(vessel).landed_ml > 0.0);
	p.click("cap:" + burette + "@0");

	// the frame it landed in, and on: until nothing is drawn there
	int frames = 0, landed_last = 0, seen = 0, crater = 0, last_seen = 0;
	float deepest = 0.0f, highest = 0.0f;
	double landed = p.item(vessel).landed_ml, first_alpha = 0.0, last_alpha = 0.0;
	for (; frames < 60; ++frames) {
		if (frames > 0) {
			p.ui->frame(frame);
		}
		if (p.item(vessel).landed_ml > landed) {
			landed = p.item(vessel).landed_ml;
			landed_last = frames;
		}
		const std::vector<Shape> now = at_surface(column, from, to);
		if (frames < 16) {
			strip.add(*p.ui, column, from, to);
		}
		if (frames == 0) {
			CHECK_FALSE(now.empty()); // from the very frame the liquid takes the drop
		}
		double alpha = 0.0;
		for (const Shape &m : now) {
			alpha = std::max(alpha, (m.rgba & 0xff) / 255.0);
			CHECK(std::fabs(0.5f * (m.left + m.right) - column) < 30.0f);
			deepest = std::max(deepest, m.bottom - to);
			highest = std::max(highest, to - m.top);
			crater += m.xy.size() == 26 && std::fabs(m.top - to) < 2.0f ? 1 : 0;
			const uint32_t r = m.rgba >> 24, b = (m.rgba >> 8) & 0xff;
			if (clear) {
				CHECK(b < r + 40); // (a clear liquid's: no tint)
			}
		}
		if (!now.empty()) {
			++seen;
			last_seen = frames;
			first_alpha = first_alpha > 0.0 ? first_alpha : alpha;
			last_alpha = alpha;
		}
	}
	strip.write();
	MESSAGE(vessel << ": seen " << seen << " frames, last " << last_seen << " (last landing " << landed_last << "), deepest " << deepest << " px, highest " << highest << " px, alpha " << first_alpha << " to " << last_alpha);
	CHECK(crater > 0); // a crater under the surface
	CHECK(deepest >= 3.0f);
	CHECK(highest >= 1.0f); // and something over it
	CHECK(seen >= 6); // the following frames
	CHECK(last_seen - landed_last <= 12); // and gone after its time (0.18 s)
	CHECK(last_alpha < 0.5 * first_alpha); // (SM1: it has faded as it goes)
}

} // namespace

TEST_CASE("drop splash: person-paced, a burette's copper sulfate drop into still water splashes at the surface from the frame it lands, on the frames after, and is gone (Stage 1186)") {
	drip("burette_cu_weak", "still", "copper_sulfate", false);
}

TEST_CASE("drop splash: person-paced, a clear drop, ethanol into water, splashes as a lens does (Stage 1186)") {
	drip("burette_ethanol", "for_ethanol", "ethanol", true);
}
