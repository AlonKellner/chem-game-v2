// (Stage 1836, GAME_SPEC §13.1; the user, 2027-01-01, look B option A) the property icons of a vessel's readings: a rounded square of the property's colour
// with its shape in white (cup, kettlebell, sun, drop) around a circle that holds the figure and its unit in black; below it, where the reading changes,
// the trend's section in the property's pale tint with 1 to 3 dark triangles. Every number is `look_b`'s.
#include "chem/math.hpp"
#include "lab/look_b.hpp"
#include "lab/text_metrics.hpp"
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace lab {

namespace {
namespace B = look_b;
constexpr float PI = 3.14159265358979f;

uint32_t weak(uint32_t colour, float share) {
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f)));
}

float pf_hypot(float x, float y) { return static_cast<float>(chem::portable::hypot(x, y)); }
float pf_atan2(float y, float x) { return static_cast<float>(chem::portable::atan2(y, x)); }
float pf_acos(float x) { return static_cast<float>(chem::portable::acos(x)); }
float pf_cos(float x) { return static_cast<float>(chem::portable::cos(x)); }
float pf_sin(float x) { return static_cast<float>(chem::portable::sin(x)); }

struct P {
	float x, y;
};

// the point of the circle (centre c, radius r) where a tangent from `from` touches: `sign` picks the side
P tangent(P c, float r, P from, int sign) {
	const float dx = from.x - c.x, dy = from.y - c.y, d = pf_hypot(dx, dy), a = pf_atan2(dy, dx), b = pf_acos(r / d);
	const float t = a + static_cast<float>(sign) * b;
	return P{ c.x + r * pf_cos(t), c.y + r * pf_sin(t) };
}
} // namespace

auto Ui::Impl::paint_icon(float x, float y, int property, const std::string &figure, const std::string &unit, float share, float section, int trend) -> void {
	const float S = B::ICON_SQUARE, M = B::ICON_MARGIN, R = B::ICON_CIRCLE / 2.0f, C = S / 2.0f;
	const uint32_t white = weak(0xffffffffu, share), ink = weak(B::ICON_INK, share);
	const auto kind = static_cast<B::Property>(property);
	// the trend's section first: under the square, whose own corners then lie over it
	if (section > 0.01f) {
		const float h = B::TREND_SECTION_H * section;
		card(Rect{ x, y + S - 4.0f, S, 4.0f + h }, weak(B::icon_tint(kind), share), B::corner_of(h));
		if (trend != 0 && section > 0.6f) {
			const int n = std::min(3, std::abs(trend));
			const float w = static_cast<float>(n) * B::TREND_TRIANGLE_W + static_cast<float>(n - 1) * B::TREND_PAD;
			const uint32_t colour = weak(trend > 0 ? 0xa51d2bffu : 0x1d4f9cffu, share * std::clamp((section - 0.6f) / 0.4f, 0.0f, 1.0f));
			for (int k = 0; k < n; ++k) {
				const float tx = x + (S - w) / 2.0f + static_cast<float>(k) * (B::TREND_TRIANGLE_W + B::TREND_PAD), ty = y + S + B::TREND_PAD;
				if (trend > 0) {
					polygon({ tx, ty + B::TREND_TRIANGLE_H, tx + B::TREND_TRIANGLE_W / 2.0f, ty, tx + B::TREND_TRIANGLE_W, ty + B::TREND_TRIANGLE_H }, colour);
				} else {
					polygon({ tx, ty, tx + B::TREND_TRIANGLE_W, ty, tx + B::TREND_TRIANGLE_W / 2.0f, ty + B::TREND_TRIANGLE_H }, colour);
				}
			}
		}
	}
	card(Rect{ x, y, S, S }, weak(B::icon_colour(kind), share), B::corner_of(S));
	const P c{ x + C, y + C };
	const float lo = M, hi = S - M;
	const auto line_w = [&](P a, P b, float w) {
		line(a.x, a.y, b.x, b.y, white, w);
		circle(a.x, a.y, w / 2.0f, white);
		circle(b.x, b.y, w / 2.0f, white);
	};
	if (kind == B::Property::Volume) { // the cup: its two upper corners joined to the circle by tangents
		const P p1{ x + lo + B::CUP_CORNER_X, y + lo + B::CUP_CORNER_Y }, p2{ x + hi - B::CUP_CORNER_X, y + lo + B::CUP_CORNER_Y };
		const P l = tangent(c, R, p1, +1).y > tangent(c, R, p1, -1).y ? tangent(c, R, p1, +1) : tangent(c, R, p1, -1);
		const P r = tangent(c, R, p2, +1).y > tangent(c, R, p2, -1).y ? tangent(c, R, p2, +1) : tangent(c, R, p2, -1);
		std::vector<float> pts{ p1.x, p1.y, l.x, l.y };
		const float al = pf_atan2(l.y - c.y, l.x - c.x), ar = pf_atan2(r.y - c.y, r.x - c.x);
		constexpr int ARC = 32; // (the bowl's arc: no corner over 8 degrees)
		for (int k = 1; k < ARC; ++k) { // (from the left tangent to the right one, through the bottom)
			const float t = al + (ar - al) * static_cast<float>(k) / static_cast<float>(ARC);
			pts.push_back(c.x + R * pf_cos(t));
			pts.push_back(c.y + R * pf_sin(t));
		}
		pts.insert(pts.end(), { r.x, r.y, p2.x, p2.y });
		polygon(pts.data(), pts.size(), white);
		for (size_t k = 0; k + 3 < pts.size(); k += 2) { // the whole outline has the 2 px stroke, as the design's (the arc too: the bowl is a pixel wider than the circle)
			line(pts[k], pts[k + 1], pts[k + 2], pts[k + 3], white, 2.0f);
		}
		line(p2.x, p2.y, p1.x, p1.y, white, 2.0f);
		for (const P q : { p1, l, r, p2 }) { // (the corners round; the arc's joints are under 8 degrees)
			circle(q.x, q.y, 1.0f, white);
		}
	} else if (kind == B::Property::Mass) { // the kettlebell's handle over the circle: the design's path, its corners curves (each Q in 8 parts)
		const auto at = [&](float px, float py) { return P{ x + px, y + py }; };
		std::vector<P> h{ at(14.5f, 12.0f), at(16.0f, 6.7f) };
		const auto quad = [&](P a, P q, P b) {
			for (int k = 1; k <= 8; ++k) {
				const float t = static_cast<float>(k) / 8.0f, u = 1.0f - t;
				h.push_back(P{ u * u * a.x + 2.0f * u * t * q.x + t * t * b.x, u * u * a.y + 2.0f * u * t * q.y + t * t * b.y });
			}
		};
		quad(at(16.0f, 6.7f), at(16.5f, 4.9f), at(18.5f, 4.9f));
		h.push_back(at(27.5f, 4.9f));
		quad(at(27.5f, 4.9f), at(29.5f, 4.9f), at(30.0f, 6.7f));
		h.push_back(at(31.5f, 12.0f));
		for (size_t k = 0; k + 1 < h.size(); ++k) {
			line_w(h[k], h[k + 1], 2.8f);
		}
	} else if (kind == B::Property::Temperature) { // the sun's eight rays, the even ones shorter
		for (int k = 0; k < 8; ++k) {
			const float q = static_cast<float>(k) * PI / 4.0f, a = R + 1.9f + 0.9f, e = (hi - C) + (k % 2 == 0 ? -1.1f : 0.2f);
			line_w(P{ c.x + a * pf_cos(q), c.y + a * pf_sin(q) }, P{ c.x + e * pf_cos(q), c.y + e * pf_sin(q) }, 2.4f);
		}
	} else { // the drop: its tip at the upper right corner, tangents to the circle and the long way round
		const P tip{ x + hi - B::DROP_TIP, y + lo + B::DROP_TIP };
		const P ta = tangent(c, R, tip, +1), tb = tangent(c, R, tip, -1);
		const float dx = tip.x - c.x, dy = tip.y - c.y, a0 = pf_atan2(dy, dx), bb = pf_acos(R / pf_hypot(dx, dy));
		std::vector<float> pts{ tip.x, tip.y, ta.x, ta.y };
		const float t0 = a0 + bb, t1 = a0 - bb + 2.0f * PI;
		constexpr int ARC = 48; // (the long way round: no corner over 8 degrees)
		for (int k = 1; k < ARC; ++k) {
			const float t = t0 + (t1 - t0) * static_cast<float>(k) / static_cast<float>(ARC);
			pts.push_back(c.x + R * pf_cos(t));
			pts.push_back(c.y + R * pf_sin(t));
		}
		pts.insert(pts.end(), { tb.x, tb.y });
		polygon(pts.data(), pts.size(), white);
		for (size_t k = 0; k + 3 < pts.size(); k += 2) { // the whole outline has the 2 px stroke (the arc too)
			line(pts[k], pts[k + 1], pts[k + 2], pts[k + 3], white, 2.0f);
		}
		line(tb.x, tb.y, tip.x, tip.y, white, 2.0f);
		for (const P q : { tip, ta, tb }) {
			circle(q.x, q.y, 1.0f, white);
		}
	}
	circle(c.x, c.y, R, white);
	// the figure and its unit, black, centred in the circle
	const float size = figure.size() <= 3 ? 11.0f : figure.size() == 4 ? 9.8f : 8.6f;
	const float fw = static_cast<float>(lab::typeset::width(figure, size, lab::typeset::Face::Bold));
	const float uw = static_cast<float>(lab::typeset::width(unit, B::ICON_UNIT_SIZE, lab::typeset::Face::Regular));
	bold(c.x - fw / 2.0f, c.y + 0.8f, figure, ink, size);
	text(c.x - uw / 2.0f, c.y + 9.3f, unit, ink, B::ICON_UNIT_SIZE);
}

} // namespace lab
