// chem_tool study bent (Stage 96, GAME_SPEC §12.3, Bent cylinders): tubes by the truth's tracer alone, before the
// scene and the pass know them. Each a picture: rays straight in from the eye through the tube onto a ruled wall
// behind it (parallel rays, no room: what the glass and what lies in it do to a ray, nothing else), written as PNGs
// to $BENT_OUT (build/screenshots). And the closed forms it is held to (O30), printed.
#include "chem/path.hpp"
#include "lab/optics_trace.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <string>
#include <vector>

namespace {

using namespace lab;
using trace::Vec3;

constexpr double N_GLASS = 1.47, N_WATER = 1.33;
constexpr double BORE = 0.004, WALL = 0.001; // m
constexpr double PX_PER_CM = 80.0, MARGIN = 0.6, BEHIND = 4.0; // the wall this far behind the tube's box, cm
// a blue solution's absorption per cm in red, green and blue (copper sulfate's, about)
constexpr double TAKES[3] = { 0.9, 0.22, 0.05 };

// --- a PNG, its pixels stored as they are (no compression: zlib's stored blocks)
uint32_t crc_of(const std::vector<uint8_t> &bytes, size_t from) {
	static uint32_t table[256];
	static bool made = false;
	if (!made) {
		for (uint32_t n = 0; n < 256; ++n) {
			uint32_t c = n;
			for (int k = 0; k < 8; ++k) {
				c = (c & 1u) != 0u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			}
			table[n] = c;
		}
		made = true;
	}
	uint32_t c = 0xFFFFFFFFu;
	for (size_t i = from; i < bytes.size(); ++i) {
		c = table[(c ^ bytes[i]) & 0xFFu] ^ (c >> 8);
	}
	return c ^ 0xFFFFFFFFu;
}
void put32(std::vector<uint8_t> &out, uint32_t v) {
	for (int shift = 24; shift >= 0; shift -= 8) {
		out.push_back(static_cast<uint8_t>((v >> shift) & 0xFFu));
	}
}
void chunk(std::vector<uint8_t> &out, const char *type, const std::vector<uint8_t> &data) {
	put32(out, static_cast<uint32_t>(data.size()));
	const size_t from = out.size();
	out.insert(out.end(), type, type + 4);
	out.insert(out.end(), data.begin(), data.end());
	put32(out, crc_of(out, from));
}
} // namespace

// (Stage 526: chem_tool smooth writes its pictures by it too)
bool write_png(const std::string &path, int w, int h, const std::vector<uint8_t> &rgb) {
	std::vector<uint8_t> raw; // each row: a filter byte (none), then its pixels
	raw.reserve(static_cast<size_t>(h) * (static_cast<size_t>(w) * 3 + 1));
	for (int y = 0; y < h; ++y) {
		raw.push_back(0);
		raw.insert(raw.end(), rgb.begin() + static_cast<std::ptrdiff_t>(y) * w * 3, rgb.begin() + static_cast<std::ptrdiff_t>(y + 1) * w * 3);
	}
	std::vector<uint8_t> z{ 0x78, 0x01 };
	uint32_t a = 1, b = 0;
	for (const uint8_t v : raw) {
		a = (a + v) % 65521u;
		b = (b + a) % 65521u;
	}
	for (size_t at = 0; at < raw.size();) {
		const size_t n = std::min<size_t>(65535, raw.size() - at);
		z.push_back(at + n == raw.size() ? 1 : 0);
		z.push_back(static_cast<uint8_t>(n & 0xFFu));
		z.push_back(static_cast<uint8_t>(n >> 8));
		z.push_back(static_cast<uint8_t>(~n & 0xFFu));
		z.push_back(static_cast<uint8_t>((~n >> 8) & 0xFFu));
		z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(at), raw.begin() + static_cast<std::ptrdiff_t>(at + n));
		at += n;
	}
	put32(z, (b << 16) | a);
	std::vector<uint8_t> out{ 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
	std::vector<uint8_t> head;
	put32(head, static_cast<uint32_t>(w));
	put32(head, static_cast<uint32_t>(h));
	head.insert(head.end(), { 8, 2, 0, 0, 0 });
	chunk(out, "IHDR", head);
	chunk(out, "IDAT", z);
	chunk(out, "IEND", {});
	std::FILE *f = std::fopen(path.c_str(), "wb");
	if (f == nullptr) {
		return false;
	}
	const bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
	std::fclose(f);
	return ok;
}

namespace {

// --- the wall behind: white paper ruled every half centimetre, a red band across it and a green one up it (so a
// picture turned over by a tube of water shows it)
void wall_at(double x, double y, double rgb[3]) {
	const auto ruled = [](double v, double every, double width) {
		const double d = std::fabs(v / every - std::round(v / every)) * every;
		return d < 0.5 * width;
	};
	rgb[0] = rgb[1] = rgb[2] = 0.93;
	const double slant = y - 0.6 * x;
	if (std::fabs(slant - std::round(slant / 2.0) * 2.0) < 0.22) { // a red band, slanting, every 2 cm
		rgb[0] = 0.85;
		rgb[1] = 0.2;
		rgb[2] = 0.15;
	}
	if (ruled(x + 0.9, 3.0, 0.35)) { // a green band upright, every 3 cm
		rgb[0] = 0.15;
		rgb[1] = 0.6;
		rgb[2] = 0.25;
	}
	if (ruled(x, 0.5, 0.035) || ruled(y, 0.5, 0.035)) {
		rgb[0] = rgb[1] = rgb[2] = 0.3;
	}
}

struct Slugs {
	std::vector<std::pair<double, bool>> to; // each to a share of the path's length, a liquid or not
};

// one picture: the tube of `path` holding `slugs` (none: water all along), by rays straight in
bool picture(const char *name, const chem::Path &path, const Slugs &slugs, const std::string &dir) {
	trace::Shape shape;
	std::string why;
	if (!trace::tube(path, BORE, WALL, shape, &why)) {
		std::fprintf(stderr, "%s: %s\n", name, why.c_str());
		return false;
	}
	trace::Inside inside;
	const bool given = !slugs.to.empty();
	if (given) {
		inside.tube = &shape;
		inside.slug_count = static_cast<int>(slugs.to.size());
		for (size_t j = 0; j < slugs.to.size(); ++j) {
			inside.slugs[j] = trace::Slug{ slugs.to[j].first * shape.length, slugs.to[j].second, slugs.to[j].second ? N_WATER : 1.0, 0.0, 0.0 };
		}
	}
	const std::array<double, trace::MAX_MEDIA> index{ 1.0, N_GLASS, N_WATER, 1.0 };
	const double x0 = shape.box_lo.x - MARGIN, y1 = shape.box_hi.y + MARGIN, wall = shape.box_hi.z + BEHIND;
	const int w = static_cast<int>(std::ceil((shape.box_hi.x - shape.box_lo.x + 2.0 * MARGIN) * PX_PER_CM)), h = static_cast<int>(std::ceil((shape.box_hi.y - shape.box_lo.y + 2.0 * MARGIN) * PX_PER_CM));
	std::vector<uint8_t> rgb(static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
	constexpr int SUB = 3;
	long bent = 0;
	for (int py = 0; py < h; ++py) {
		for (int px = 0; px < w; ++px) {
			double sum[3] = { 0.0, 0.0, 0.0 };
			for (int sy = 0; sy < SUB; ++sy) {
				for (int sx = 0; sx < SUB; ++sx) {
					const double x = x0 + (px + (sx + 0.5) / SUB) / PX_PER_CM, y = y1 - (py + (sy + 0.5) / SUB) / PX_PER_CM;
					const trace::Landing l = trace::trace(shape, Vec3{ x, y, shape.box_lo.z - 1.0 }, Vec3{ 0.0, 0.0, 1.0 }, wall, index, given ? &inside : nullptr);
					double back[3] = { 0.45, 0.45, 0.45 }; // (a ray that leaves sideways or back: the room, taken grey)
					if (l.meetings == 0) {
						wall_at(x, y, back);
					} else if (l.lands) {
						wall_at(l.x, l.y, back);
					}
					bent += l.meetings > 0 ? 1 : 0;
					const double wet = l.chord[trace::CORE];
					for (int c = 0; c < 3; ++c) {
						sum[c] += back[c] * l.pass * std::exp(-TAKES[c] * wet) + 0.8 * l.turned; // what comes through, and the room's light turned back
					}
				}
			}
			for (int c = 0; c < 3; ++c) {
				const double v = std::clamp(sum[c] / (SUB * SUB), 0.0, 1.0);
				const double srgb = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				rgb[(static_cast<size_t>(py) * static_cast<size_t>(w) + static_cast<size_t>(px)) * 3 + static_cast<size_t>(c)] = static_cast<uint8_t>(std::lround(255.0 * srgb));
			}
		}
	}
	const std::string file = dir + "/bent_" + name + ".png";
	if (!write_png(file, w, h, rgb)) {
		std::fprintf(stderr, "%s: cannot write %s\n", name, file.c_str());
		return false;
	}
	std::printf("  %-10s %4d x %4d px, %2zu pieces, %5.1f cm of tube, %5.1f %% of its rays through it: %s\n", name, w, h, shape.pieces.size(), shape.length, 100.0 * static_cast<double>(bent) / (static_cast<double>(w) * h * SUB * SUB),
			file.c_str());
	return true;
}

} // namespace

int bent_study() {
	const char *env = std::getenv("BENT_OUT");
	const std::string dir = env != nullptr ? env : "build/screenshots";
	std::printf("bent cylinders by the truth's tracer (a 4 mm bore, a 1 mm wall; rays straight in, a ruled wall %.0f cm behind):\n", BEHIND);
	bool ok = true;
	// a straight tube of the blue solution, upright
	ok = picture("straight", chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.07 }), Slugs{}, dir) && ok;
	// a quarter turn in the screen's plane (its axis the eye's: what no shape before could be)
	const chem::Point3 turn[3] = { { 0, 0, 0 }, { 0, 0, 0.07 }, { 0.07, 0, 0.07 } };
	ok = picture("turn", chem::bent_path(turn, 0.02), Slugs{}, dir) && ok;
	// an S in depth: up, toward the eye and over, away again and up
	const chem::Point3 depth[5] = { { 0, 0, 0 }, { 0, 0, 0.035 }, { 0.03, -0.03, 0.05 }, { 0.06, 0.02, 0.065 }, { 0.06, 0.02, 0.1 } };
	ok = picture("depth", chem::bent_path(depth, 0.012), Slugs{}, dir) && ok;
	// an arch half full: the solution up one leg and over the first turn, air beyond, a drop of the solution at the far end
	const chem::Point3 arch[4] = { { 0, 0, 0 }, { 0, 0, 0.07 }, { 0.06, 0, 0.07 }, { 0.06, 0, 0.01 } };
	ok = picture("front", chem::bent_path(arch, 0.02), Slugs{ { { 0.45, true }, { 0.85, false }, { 1.0, true } } }, dir) && ok;
	// the closed forms (O30), on the straight one
	trace::Shape upright;
	if (!trace::tube(chem::straight_path(chem::Point3{ 0, 0, 0 }, chem::Point3{ 0, 0, 0.07 }), BORE, WALL, upright)) {
		return 1;
	}
	const std::array<double, trace::MAX_MEDIA> index{ 1.0, N_GLASS, N_WATER, 1.0 };
	const double r = 50.0 * BORE, outer = r + 100.0 * WALL;
	std::printf("\na tube of water seen across (Bouguer: n r sin i the same through its four circles):\n   off its axis   chord in the water, cm    the angle it is turned through, rad\n     of its bore     traced     closed        traced       closed\n");
	for (const double share : { 0.0, 0.25, 0.5, 0.75, 0.95 }) {
		const double b = share * r;
		const trace::Landing l = trace::trace(upright, Vec3{ upright.datum.x + b, upright.datum.y + 3.5, -5.0 }, Vec3{ 0.0, 0.0, 1.0 }, 10.0, index);
		const double chord = 2.0 * std::sqrt(r * r - b * b / (N_WATER * N_WATER));
		const double turned = std::fabs(2.0 * (std::asin(b / outer) - std::asin(b / (N_GLASS * outer)) + std::asin(b / (N_GLASS * r)) - std::asin(b / (N_WATER * r))));
		const double traced = std::atan2(std::hypot(l.toward.x, l.toward.y), l.toward.z);
		std::printf("     %8.2f   %9.6f  %9.6f     %10.7f   %10.7f\n", share, l.chord[trace::CORE], chord, traced, turned);
		ok = ok && std::fabs(l.chord[trace::CORE] - chord) < 1e-9 && std::fabs(traced - turned) < 1e-9;
	}
	std::printf("\n  %s\n", ok ? "every picture written, every closed form held" : "FAILED");
	return ok ? 0 : 1;
}
