// Nothing on the bench changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1): lab/smooth.hpp
#include "lab/smooth.hpp"

#include "lab/colour.hpp"
#include "lab/schema.hpp"
#include "optics_frames.hpp"

#include <algorithm>
#include <type_traits>
#include <limits>
#include <bit>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <nlohmann/json.hpp>
#include <set>

namespace lab {

namespace {

namespace L = optics_layout;

// what the screen shows of a linear sRGB colour, as L*a*b*
CieLab shown_of(const double rgb[3]) {
	return shown(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

int bodies_of(const OpticsScene &scene) {
	return scene.table.empty() ? 0 : std::min(static_cast<int>(scene.table[0]), L::MAX_BODIES);
}

struct Rect {
	int x0 = 0, y0 = 0, x1 = 0, y1 = 0; // (x1, y1 past it)
};

// a body's rectangle, whole pixels
Rect rect_of(const OpticsScene &scene, int body) {
	const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	return Rect{ static_cast<int>(std::floor(r[0])), static_cast<int>(std::floor(r[1])), static_cast<int>(std::ceil(r[0] + r[2])), static_cast<int>(std::ceil(r[1] + r[3])) };
}

// one scene: nothing a frame draws from differs
bool one_scene(const OpticsScene &a, const OpticsScene &b) {
	return a.revision == b.revision && a.wall_revision == b.wall_revision && a.shapes_revision == b.shapes_revision && a.images_revision == b.images_revision && a.phase == b.phase &&
			a.phase_span == b.phase_span && a.exposure == b.exposure && a.lights_level == b.lights_level && a.table.empty() == b.table.empty();
}

// where a body's lie begins to hold tags (optics_scene.cpp, Stage 33: what a kept beam is held to: its shape's, what lies
// in it, and those of the bodies its rays may reach), as far as its depth
constexpr int TAGS_LIE = 28;

// Whether a body's shape differs between two scenes: its head (but where its shape's numbers begin: another body's shape
// grown moves that) or the numbers themselves, from where they begin to where the next shape's do
bool shape_differs(const OpticsScene &a, const OpticsScene &b, int body) {
	const size_t head = static_cast<size_t>(L::MAX_BODIES) * L::SHAPE_BLOCK * 4, at = static_cast<size_t>(body) * L::SHAPE_BLOCK * 4;
	if (a.shapes_exact.size() < head || b.shapes_exact.size() < head) {
		return a.shapes_exact.size() != b.shapes_exact.size();
	}
	const double *p = &a.shapes_exact[at], *q = &b.shapes_exact[at];
	// (its strata's sets of spectra are held by what they are, not by their places: Sets; and its tags, which follow the
	// bodies its rays may reach, are what it may show of another, not its shape: Stage 529)
	if (!std::equal(p + 1, p + TAGS_LIE, q + 1) || !std::equal(p + L::DEPTH_LIE, p + L::STRATA_SETS, q + L::DEPTH_LIE) || !std::equal(p + L::STRATA_SETS + 4, p + L::SHAPE_BLOCK * 4, q + L::STRATA_SETS + 4) || (p[0] < 0.0) != (q[0] < 0.0)) {
		return true;
	}
	if (p[0] < 0.0) {
		return false; // (it bends nothing in either)
	}
	const auto span = [&](const OpticsScene &s, double from) {
		size_t end = s.shapes_exact.size();
		for (int k = 0; k < L::MAX_BODIES; ++k) {
			const double start = s.shapes_exact[static_cast<size_t>(k) * L::SHAPE_BLOCK * 4];
			if (start > from) {
				end = std::min(end, static_cast<size_t>(start) * 4);
			}
		}
		return std::make_pair(std::min(static_cast<size_t>(from) * 4, end), end);
	};
	const auto [a0, a1] = span(a, p[0]);
	const auto [b0, b1] = span(b, q[0]);
	return a1 - a0 != b1 - b0 || !std::equal(a.shapes_exact.begin() + static_cast<std::ptrdiff_t>(a0), a.shapes_exact.begin() + static_cast<std::ptrdiff_t>(a1), b.shapes_exact.begin() + static_cast<std::ptrdiff_t>(b0));
}

// whether a bar holds a pixel: within half its width of its line, and a pixel more (the pass's thing_at). (Stage 579) A bar
// across a vessel, a stirring rod or a tripod's leg, has a rectangle over much of the vessel and lies on little of it.
bool bar_holds(const OpticsScene &scene, int body, int x, int y) {
	const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	const float *form = at + L::FORM * 4, *more = at + L::MORE * 4;
	if (!(form[0] > 3.5f && form[0] < 4.5f)) {
		return true;
	}
	const double px = x + 0.5, py = y + 0.5, ux = more[2] - more[0], uy = more[3] - more[1];
	const double t = std::clamp(((px - more[0]) * ux + (py - more[1]) * uy) / std::max(ux * ux + uy * uy, 1e-9), 0.0, 1.0);
	const double ex = px - (more[0] + t * ux), ey = py - (more[1] + t * uy);
	const double reach = 0.5 * form[2] + 1.0;
	return ex * ex + ey * ey <= reach * reach;
}

// the body a pixel lies on: the smallest of those whose rectangles hold it (-1: none); a bar only where it lies
int body_at(const OpticsScene &scene, int x, int y) {
	int best = -1;
	int64_t least = 0;
	for (int b = 0; b < bodies_of(scene); ++b) {
		const Rect r = rect_of(scene, b);
		if (x < r.x0 || x >= r.x1 || y < r.y0 || y >= r.y1 || !bar_holds(scene, b, x, y)) {
			continue;
		}
		const int64_t area = static_cast<int64_t>(r.x1 - r.x0) * (r.y1 - r.y0);
		if (best < 0 || area < least) {
			best = b;
			least = area;
		}
	}
	return best;
}

// whether a body is a display: a slab whose light is its image (an instrument's screen, a sensor's)
bool is_display(const OpticsScene &scene, int body) {
	if (body < 0 || body >= bodies_of(scene)) {
		return false;
	}
	const float *q = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
	return q[L::FORM * 4] == 3.0f && (q[L::MORE * 4 + 1] == 1.0f || q[L::MORE * 4 + 1] == 2.0f);
}

// (Stage 1466) whether a body is an indicator lamp: its signature one of the lamps' ("<item>/lamp", as ui_compose's)
bool is_lamp(const SmoothMeasure &measure, const OpticsScene &scene, int body) {
	if (body < 0 || body >= bodies_of(scene) || measure.lamp_tags.empty()) {
		return false;
	}
	const float tag = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4];
	return std::find(measure.lamp_tags.begin(), measure.lamp_tags.end(), tag) != measure.lamp_tags.end();
}

} // namespace

void smooth_first(const OpticsScene &scene, int x, int y, double rgb[3]) {
	OpticsFrames frames(x, y, 1, 1);
	frames.frame(scene);
	frames.colour(scene, x, y, rgb);
}

void SmoothPicture::read(const std::vector<std::pair<int, int>> &at, const SmoothMeasure &measure) {
	std::vector<std::pair<int, int>> todo;
	todo.reserve(at.size());
	for (const auto &p : at) {
		if (read_.find(key(p.first, p.second)) == read_.end()) {
			todo.push_back(p);
		}
	}
	if (todo.empty()) {
		return;
	}
	std::vector<std::array<float, 3>> out(todo.size());
	constexpr int PIECE = 64; // (samples a piece: a thread takes a piece whole)
	const int pieces = static_cast<int>((todo.size() + PIECE - 1) / PIECE);
	in_pieces(pieces, [&](int piece) {
		const size_t end = std::min(todo.size(), static_cast<size_t>(piece + 1) * PIECE);
		OpticsFrames first(0, 0, 1, 1); // (Stage 529: one sample moved from pixel to pixel, its corners kept)
		for (size_t i = static_cast<size_t>(piece) * PIECE; i < end; ++i) {
			if (todo[i].first < 0 || todo[i].second < 0 || todo[i].first >= measure.screen_w || todo[i].second >= measure.screen_h) {
				out[i] = { 0.0f, 0.0f, 0.0f }; // (a tile's samples past the screen's edge: nothing is shown there)
				continue;
			}
			double rgb[3];
			if (measure.pixel) {
				measure.pixel(scene_, todo[i].first, todo[i].second, rgb);
			} else {
				first.move(todo[i].first, todo[i].second);
				first.frame(scene_);
				first.colour(scene_, todo[i].first, todo[i].second, rgb);
			}
			const CieLab c = shown_of(rgb);
			out[i] = { static_cast<float>(c.l), static_cast<float>(c.a), static_cast<float>(c.b) };
		}
	});
	for (size_t i = 0; i < todo.size(); ++i) {
		read_.emplace(key(todo[i].first, todo[i].second), out[i]);
	}
}

bool smooth_same(const OpticsScene &a, const OpticsScene &b) {
	// (the frame's phase apart: the mean scene is held)
	return a.revision == b.revision && a.wall_revision == b.wall_revision && a.shapes_revision == b.shapes_revision && a.images_revision == b.images_revision && a.exposure == b.exposure &&
			a.lights_level == b.lights_level && a.table.empty() == b.table.empty();
}

void SmoothPicture::carry(const SmoothPicture &from, const std::vector<std::pair<int, int>> &corners, int tile) {
	std::unordered_map<uint64_t, char> skip;
	skip.reserve(corners.size());
	tile = std::max(1, tile);
	for (const auto &c : corners) {
		skip.emplace(key(c.first / tile, c.second / tile), 1);
	}
	for (const auto &sample : from.read_) {
		const int x = static_cast<int>(static_cast<uint32_t>(sample.first)), y = static_cast<int>(static_cast<uint32_t>(sample.first >> 32));
		if (x < 0 || y < 0 || skip.find(key(x / tile, y / tile)) == skip.end()) {
			read_.emplace(sample.first, sample.second);
		}
	}
}

namespace {

// Where two scenes may differ on the screen: the whole of it, or the rectangles of what differs between them.
struct Differs {
	bool screen = false;
	std::vector<Rect> rects; // of what differs itself
	std::vector<Rect> seen; // (Stage 529) and of what does not, but may show through it or in it something that does
	std::vector<std::pair<float, uint64_t>> own; // SmoothMove::differ
};

std::map<std::string, int64_t> reasons;

// A scene's sets of spectra as its bodies have them, whatever their places among the rows (a body come or gone, a band
// more, and every set after it has another place): each body's own (its SET's), those it holds (its liquid's and its
// bands': OpticsScene::held), its strata's (its lie's).
struct Sets {
	size_t count = 0, size = 0, long_size = 0; // how many; a set's numbers, and its long-wave numbers
	std::vector<std::vector<int>> of; // each body's, in that order
	std::vector<char> known; // each set: whether some body's
};

Sets sets_of(const OpticsScene &s) {
	Sets out;
	out.size = static_cast<size_t>(L::ROWS_PER_SET) * L::ROW;
	out.long_size = static_cast<size_t>(L::ROWS_PER_SET) * L::LWIR_ROW;
	out.count = s.rows.size() / (out.size + out.long_size);
	const int count = bodies_of(s);
	out.of.resize(static_cast<size_t>(count));
	out.known.assign(out.count, 0);
	const auto add = [&](int body, double set) {
		if (body >= 0 && body < count && set >= 0.0 && set < static_cast<double>(out.count)) {
			out.of[static_cast<size_t>(body)].push_back(static_cast<int>(set));
			out.known[static_cast<size_t>(set)] = 1;
		}
	};
	for (int body = 0; body < count; ++body) {
		add(body, static_cast<double>(s.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]));
	}
	for (const OpticsScene::Held &h : s.held) {
		for (const int set : h.sets) {
			add(h.body, set);
		}
	}
	const size_t lie = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	for (int body = 0; body < count && s.lies.size() >= static_cast<size_t>(body + 1) * lie; ++body) {
		const double *l = &s.lies[static_cast<size_t>(body) * lie];
		for (int k = 0; l[L::STRATA_LIE] >= 2.0 && k < std::min(static_cast<int>(l[L::STRATA_LIE]), 4); ++k) {
			add(body, l[L::STRATA_SETS + k]);
		}
	}
	return out;
}

// one set of spectra in two scenes: the same light, visible and long-wave
bool set_same(const OpticsScene &a, const Sets &sa, int i, const OpticsScene &b, const Sets &sb, int j) {
	const auto at = [](const OpticsScene &s, size_t from) { return s.rows.begin() + static_cast<std::ptrdiff_t>(from); };
	const size_t ai = static_cast<size_t>(i), bj = static_cast<size_t>(j);
	return std::equal(at(a, ai * sa.size), at(a, (ai + 1) * sa.size), at(b, bj * sb.size)) &&
			std::equal(at(a, sa.count * sa.size + ai * sa.long_size), at(a, sa.count * sa.size + (ai + 1) * sa.long_size), at(b, sb.count * sb.size + bj * sb.long_size));
}

Differs differs(const OpticsScene &a, const OpticsScene &b) {
	Differs d;
	// (the wall by what it is: a screen made new gives the same wall a revision of its own)
	const bool walls = a.wall_revision != b.wall_revision && (a.wall != b.wall || a.drawn != b.drawn || a.drawn_glass != b.drawn_glass);
	if (walls || a.lights_level != b.lights_level || a.exposure != b.exposure || a.table.empty() || b.table.empty() || a.lights != b.lights) {
		d.screen = true;
		++reasons["the room's own (its wall, lights or exposure)"];
		d.own.emplace_back(0.0f, 1);
		return d;
	}
	const int count = bodies_of(a);
	const auto all = [&] {
		for (const OpticsScene *s : { &a, &b }) {
			for (int body = 0; body < bodies_of(*s); ++body) {
				d.rects.push_back(rect_of(*s, body));
			}
		}
	};
	const auto slice = [](const OpticsScene &s, int body) { return &s.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4]; };
	// (the images laid out as they were, one key: what is written into them at every scene, a print's strokes and a
	// sensor display's block, is each its body's, held below)
	const bool images_as_laid = a.images_revision == b.images_revision || (a.images_key == b.images_key && a.images.size() == b.images.size());
	// what the bodies are, one for one; the room's own numbers (the header up to its shimmer); the images, the lines
	bool one_for_one = count == bodies_of(b) && images_as_laid && a.lines == b.lines && a.lies.size() == b.lies.size() && a.sections.size() == b.sections.size();
	for (int body = 0; one_for_one && body < count; ++body) {
		one_for_one = slice(a, body)[L::IDS * 4] == slice(b, body)[L::IDS * 4];
	}
	bool room = true;
	for (size_t i = 1; room && i < static_cast<size_t>(L::SHIMMER_VEC) * 4; ++i) { // (the room's own numbers)
		room = a.table[i] == b.table[i];
	}
	if (!one_for_one || !room) {
		++reasons[count != bodies_of(b) ? "bodies come or gone" : !images_as_laid ? "the images" : a.lines != b.lines ? "the lines" : a.lies.size() != b.lies.size() || a.sections.size() != b.sections.size() ?
				"the tables' sizes" : !room ? "the room's numbers" : "the bodies' order"];
		d.own.emplace_back(0.0f, 2);
		all();
		return d;
	}
	// the sets of spectra no body is known to have: as they were, place for place, or every body's
	const Sets sa = sets_of(a), sb = sets_of(b);
	for (size_t set = 0; set < std::max(sa.count, sb.count); ++set) {
		const bool in_a = set < sa.count && sa.known[set] == 0, in_b = set < sb.count && sb.known[set] == 0;
		if ((in_a || in_b) && (!in_a || !in_b || !set_same(a, sa, static_cast<int>(set), b, sb, static_cast<int>(set)))) {
			++reasons["a set of spectra of no body known"];
			d.own.emplace_back(0.0f, 4);
			all();
			return d;
		}
	}
	const bool phased = a.phase != b.phase || a.phase_span != b.phase_span;
	std::vector<char> imaged(static_cast<size_t>(count), 0);
	if (a.images_revision != b.images_revision) {
		// each block that differs is its body's: the print or the sensor display whose block begins last before it
		std::vector<std::pair<size_t, int>> blocks; // (where a block begins, vec4s; its body)
		for (int body = 0; body < count; ++body) {
			const float *q = slice(b, body);
			const bool print = q[L::FORM * 4] == 4.0f && q[L::FORM * 4 + 3] == -1.0f, sensor = q[L::FORM * 4] == 3.0f && q[L::MORE * 4 + 1] == 2.0f;
			if ((print || sensor) && q[L::MORE * 4] >= 0.0f) {
				blocks.emplace_back(static_cast<size_t>(q[L::MORE * 4]), body);
			}
		}
		std::sort(blocks.begin(), blocks.end());
		for (size_t i = 0; i < a.images.size(); ++i) {
			if (a.images[i] == b.images[i]) {
				continue;
			}
			const auto past = std::upper_bound(blocks.begin(), blocks.end(), std::make_pair(i / 4, count));
			if (past == blocks.begin()) {
				++reasons["an image of no body known"];
				d.own.emplace_back(0.0f, 8);
				all();
				return d;
			}
			imaged[static_cast<size_t>((past - 1)->second)] = 1;
			// (on to where the next block begins: the rest of this one is the same body's)
			i = past == blocks.end() ? a.images.size() : past->first * 4 - 1;
		}
	}
	const size_t lie = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	for (int body = 0; body < count; ++body) {
		const float *p = slice(a, body), *q = slice(b, body);
		// what differs of the body itself, a bit a kind; and whether only what is seen through it or in it does (its tags of
		// the bodies its rays may reach: SET's z, its lie's 28 to 37)
		constexpr uint64_t STANDS = 1, HOLDS = 2, SHAPED = 4, IMAGED = 8, DRAWN = 16;
		uint64_t own = 0;
		bool sees = p[L::SET * 4 + 2] != q[L::SET * 4 + 2];
		for (int i = 0; i < L::BODY_VECS * 4; ++i) { // its numbers, but its set's place
			if (p[i] != q[i] && i != L::SET * 4 && i != L::SET * 4 + 2) {
				const int vec = i / 4;
				own |= vec == 6 || vec >= 8 ? DRAWN : vec == L::IDS || vec == L::SET ? HOLDS : STANDS;
			}
		}
		// its sets of spectra, each as it was
		const std::vector<int> &of_a = sa.of[static_cast<size_t>(body)], &of_b = sb.of[static_cast<size_t>(body)];
		bool spectra = of_a.size() == of_b.size();
		for (size_t k = 0; spectra && k < of_a.size(); ++k) {
			spectra = set_same(a, sa, of_a[k], b, sb, of_b[k]);
		}
		own |= spectra ? 0 : HOLDS;
		// how it lies and what lies in it (its strata's sets apart: held above), its shape
		if (a.lies.size() >= static_cast<size_t>(body + 1) * lie) {
			const double *la = &a.lies[static_cast<size_t>(body) * lie], *lb = &b.lies[static_cast<size_t>(body) * lie];
			for (int i = 0; i < L::SHAPE_BLOCK * 4; ++i) {
				if (la[i] == lb[i] || (i >= L::STRATA_SETS && i < L::STRATA_SETS + 4)) {
					continue;
				}
				if (i >= TAGS_LIE && i < L::DEPTH_LIE) {
					sees = true;
				} else {
					own |= STANDS;
				}
			}
		}
		own |= a.shapes_revision != b.shapes_revision && shape_differs(a, b, body) ? SHAPED : 0;
		own |= imaged[static_cast<size_t>(body)] != 0 ? IMAGED : 0;
		bool drawn = false;
		if (phased) { // what is drawn by the frame's phase: bubbles, a gas's, a plume's, flocs, a flame
			drawn = q[L::FORM * 4] == 5.0f;
			for (const int vec : { 6, 8, L::BUBBLES_DRAWN, L::GAS_DRAWN, L::FLOCS_DRAWN }) {
				for (int part = 0; part < 4; ++part) {
					drawn = drawn || q[vec * 4 + part] != 0.0f;
				}
			}
		}
		if (own != 0) {
			d.own.emplace_back(q[L::IDS * 4], own);
		}
		if (own != 0 || sees || drawn) {
			++reasons[own != 0 ? "a body's own" : sees ? "what a body may show of another" : "a body the phase draws"];
			(own != 0 || drawn ? d.rects : d.seen).push_back(rect_of(a, body));
			(own != 0 || drawn ? d.rects : d.seen).push_back(rect_of(b, body));
		}
	}
	// tubes' sections and streams, their own tables: each that differs, its body's
	for (size_t k = 0; k < a.sections.size(); ++k) {
		const OpticsSection &was = a.sections[k], &now = b.sections[k];
		if (was.body == now.body && was.path == now.path && was.slugs == now.slugs && std::memcmp(&was.bore, &now.bore, 4 * sizeof(double)) == 0 && std::memcmp(&was.stream, &now.stream, sizeof was.stream) == 0) {
			continue;
		}
		++reasons["sections (tubes, streams)"];
		for (const auto &[s, section] : { std::make_pair(&a, &was), std::make_pair(&b, &now) }) {
			if (section->body >= 0 && section->body < bodies_of(*s)) {
				d.rects.push_back(rect_of(*s, section->body));
				d.own.emplace_back((*s).table[static_cast<size_t>(L::HEADER_VECS + section->body * L::BODY_VECS + L::IDS) * 4], uint64_t{ 32 });
			}
		}
	}
	// heat's shimmer: what is over each source wavers with the phase, and moves with the source
	const size_t shimmer = static_cast<size_t>(L::SHIMMER_VEC) * 4, sources = static_cast<size_t>(L::SOURCE_BASE) * 4, sources_end = static_cast<size_t>(L::HEADER_VECS) * 4;
	const bool shimmer_differs = !std::equal(a.table.begin() + static_cast<std::ptrdiff_t>(shimmer), a.table.begin() + static_cast<std::ptrdiff_t>(sources_end), b.table.begin() + static_cast<std::ptrdiff_t>(shimmer));
	if (shimmer_differs || phased) {
		reasons["heat's shimmer"] += shimmer_differs ? 1 : 0;
		for (const OpticsScene *s : { &a, &b }) {
			const int n = std::min(static_cast<int>(s->table[shimmer]), L::SOURCES_MOST);
			for (int k = 0; k < n; ++k) {
				const float *box = &s->table[sources + static_cast<size_t>(k * L::SOURCE_VECS + L::S_RECT) * 4];
				// its box and the plume over it, as wide again on each side, to the screen's top
				d.rects.push_back(Rect{ static_cast<int>(std::floor(box[0] - box[2])), 0, static_cast<int>(std::ceil(box[0] + 2.0f * box[2])), static_cast<int>(std::ceil(box[1] + box[3])) });
			}
		}
	}
	std::sort(d.own.begin(), d.own.end());
	d.own.erase(std::unique(d.own.begin(), d.own.end()), d.own.end());
	return d;
}

// A tile's samples: one a cell, across by (i - j) and down by (i + j + 1) of the cell's pixels, so that each column and
// each row of pixels holds the samples of cells / cell_px cells of a tile
void samples_of(int x, int y, const SmoothMeasure &measure, std::vector<std::pair<int, int>> &at) {
	const int tile = std::max(1, measure.tile_px), cell = std::max(1, std::min(measure.cell_px, tile)), cells = tile / cell;
	for (int j = 0; j < cells; ++j) {
		for (int i = 0; i < cells; ++i) {
			at.emplace_back(x + i * cell + ((i - j) % cell + cell) % cell, y + j * cell + (i + j + 1) % cell);
		}
	}
}

// The tiles at these corners held between two pictures: each tile's samples that moved, and the most one did. A sample
// that differs is held again to the earlier picture's pixels about it (`reach` pixels each way): a picture that shifts
// by a pixel has moved, not changed.
std::vector<SmoothMove::Tile> judged(SmoothPicture &before, SmoothPicture &after, const std::vector<std::pair<int, int>> &corners, const SmoothMeasure &measure, int *hot_x = nullptr, int *hot_y = nullptr,
		int *on_displays = nullptr, bool held_about = true, int *on_lamps = nullptr) {
	const int tile = std::max(1, measure.tile_px), cell = std::max(1, std::min(measure.cell_px, tile)), cells = tile / cell, per = cells * cells;
	std::vector<std::pair<int, int>> at;
	at.reserve(corners.size() * static_cast<size_t>(per));
	for (const auto &c : corners) {
		samples_of(c.first, c.second, measure, at);
	}
	before.read(at, measure);
	after.read(at, measure);
	const auto apart = [](const std::array<float, 3> &p, const std::array<float, 3> &q) { return p == q ? 0.0 : eye_difference(CieLab{ p[0], p[1], p[2] }, CieLab{ q[0], q[1], q[2] }); };
	std::vector<double> eye(at.size(), 0.0);
	const int reach = std::max(0, measure.reach_px);
	for (size_t n = 0; n < at.size(); ++n) {
		eye[n] = apart(before.at(at[n].first, at[n].second), after.at(at[n].first, at[n].second));
		// (a display's pixels, where displays are declared to change at once: not judged, counted)
		if (eye[n] > measure.moved && !measure.displays &&
				(is_display(before.scene(), body_at(before.scene(), at[n].first, at[n].second)) || is_display(after.scene(), body_at(after.scene(), at[n].first, at[n].second)))) {
			eye[n] = 0.0;
			if (on_displays != nullptr) {
				++*on_displays;
			}
		}
		// (Stage 1466) an indicator lamp's pixels, where indicator lamps are declared: not judged, counted
		if (eye[n] > measure.moved && !measure.lamps &&
				(is_lamp(measure, before.scene(), body_at(before.scene(), at[n].first, at[n].second)) || is_lamp(measure, after.scene(), body_at(after.scene(), at[n].first, at[n].second)))) {
			eye[n] = 0.0;
			if (on_lamps != nullptr) {
				++*on_lamps;
			}
		}
	}
	std::vector<char> differs_at(at.size(), 0);
	for (size_t n = 0; n < at.size(); ++n) {
		differs_at[n] = eye[n] > measure.moved ? 1 : 0;
	}
	// A sample that differs is held to the pixels about it, both ways: what it shows now within what the earlier picture
	// showed there and about it (each of L*, a*, b* between the least and the most of them), and what it showed within
	// what the picture shows now. A picture that shifted by less than `reach` pixels, a whole pixel or a part of one, shows
	// at each pixel something between what its neighbours showed; what came from nowhere, or went, is outside them.
	if (reach > 0 && held_about) {
		// The four pixels beside a sample are asked first, and the rest of those about it only where they do not settle it:
		// more pixels widen what a picture shows there, so what is within these is within them all. What a picture does not
		// show about a pixel with them all has moved, whatever the other way says: the other is asked by the truth alone,
		// whose measure is told.
		struct Held {
			size_t n;
			std::array<std::array<float, 3>, 2> lo, hi; // what the earlier picture shows about it, and the later one
			std::array<double, 2> out;
		};
		std::vector<Held> open;
		std::vector<std::pair<int, int>> beside, rest;
		for (int dy = -reach; dy <= reach; ++dy) {
			for (int dx = -reach; dx <= reach; ++dx) {
				if (dx != 0 || dy != 0) {
					(std::abs(dx) + std::abs(dy) == 1 ? beside : rest).emplace_back(dx, dy);
				}
			}
		}
		for (size_t n = 0; n < at.size(); ++n) {
			if (eye[n] > measure.moved) {
				const std::array<float, 3> &was = before.at(at[n].first, at[n].second), &now = after.at(at[n].first, at[n].second);
				open.push_back({ n, { was, now }, { was, now }, { eye[n], eye[n] } });
			}
		}
		// what these pixels of one picture add, and how far the other's sample is then from all it shows
		const auto ask = [&](size_t which, const std::vector<std::pair<int, int>> &by) {
			SmoothPicture &of = which == 0 ? before : after, &other = which == 0 ? after : before;
			std::vector<std::pair<int, int>> about;
			about.reserve(open.size() * by.size());
			for (const Held &h : open) {
				for (const auto &o : by) {
					about.emplace_back(at[h.n].first + o.first, at[h.n].second + o.second);
				}
			}
			of.read(about, measure);
			size_t k = 0;
			for (Held &h : open) {
				for (size_t i = 0; i < by.size(); ++i, ++k) {
					const std::array<float, 3> &v = of.at(about[k].first, about[k].second);
					for (size_t c = 0; c < 3; ++c) {
						h.lo[which][c] = std::min(h.lo[which][c], v[c]);
						h.hi[which][c] = std::max(h.hi[which][c], v[c]);
					}
				}
				const std::array<float, 3> &c = other.at(at[h.n].first, at[h.n].second);
				std::array<float, 3> near = c;
				for (size_t i = 0; i < 3; ++i) {
					near[i] = std::clamp(c[i], h.lo[which][i], h.hi[which][i]);
				}
				h.out[which] = apart(c, near);
			}
		};
		const auto settled = [&](bool moved_too) {
			open.erase(std::remove_if(open.begin(), open.end(), [&](const Held &h) {
				const double out = std::max(h.out[0], h.out[1]);
				if (out > measure.moved && !moved_too) {
					return false;
				}
				eye[h.n] = std::min(eye[h.n], out);
				return true;
			}),
					open.end());
		};
		ask(0, beside);
		ask(1, beside);
		settled(false);
		ask(0, rest);
		if (!measure.exact) { // (outside all the earlier picture shows about it: it moved)
			open.erase(std::remove_if(open.begin(), open.end(), [&](const Held &h) {
				if (h.out[0] <= measure.moved) {
					return false;
				}
				eye[h.n] = std::min(eye[h.n], h.out[0]);
				return true;
			}),
					open.end());
		}
		ask(1, rest);
		settled(true);
	}
	std::vector<SmoothMove::Tile> tiles;
	tiles.reserve(corners.size());
	double hottest = -1.0;
	int hottest_samples = -1;
	for (size_t t = 0; t < corners.size(); ++t) {
		SmoothMove::Tile now{ corners[t].first, corners[t].second, 0, 0.0, 0, held_about || reach == 0 };
		int mx = 0, my = 0;
		for (int k = 0; k < per; ++k) {
			const size_t n = t * static_cast<size_t>(per) + static_cast<size_t>(k);
			now.samples += eye[n] > measure.moved ? 1 : 0;
			now.differ += differs_at[n];
			if (eye[n] > now.eye) {
				now.eye = eye[n];
				mx = at[n].first;
				my = at[n].second;
			}
		}
		if (hot_x != nullptr && (now.samples > hottest_samples || (now.samples == hottest_samples && now.eye > hottest))) {
			hottest_samples = now.samples;
			hottest = now.eye;
			*hot_x = mx;
			*hot_y = my;
		}
		tiles.push_back(now);
	}
	return tiles;
}

// those that moved most first, the sure before the rest
void by_move(std::vector<SmoothMove::Tile> &tiles) {
	std::stable_sort(tiles.begin(), tiles.end(), [](const SmoothMove::Tile &a, const SmoothMove::Tile &b) {
		return a.sure != b.sure ? a.sure : a.samples != b.samples ? a.samples > b.samples : a.eye > b.eye;
	});
}

// the tiles' most moved, and those moved by much, into a move (one that is not sure is not its most: how far it moved is
// not known)
void gathered(std::vector<SmoothMove::Tile> tiles, const SmoothMeasure &measure, bool any, SmoothMove &move) {
	by_move(tiles);
	for (const SmoothMove::Tile &t : tiles) {
		if (t.samples > measure.most) {
			move.much_tiles.push_back(t);
		}
		if (t.samples > 0) {
			move.moved_tiles.push_back(t);
		}
		if ((t.sure || any) && (t.samples > move.samples || (t.samples == move.samples && t.eye > move.eye))) {
			move.samples = t.samples;
			move.eye = t.eye;
			move.x = t.x;
			move.y = t.y;
		}
	}
	move.tiles = static_cast<int>(move.much_tiles.size());
}

} // namespace

const std::map<std::string, int64_t> &smooth_reasons() {
	return reasons;
}

SmoothMove smooth_move(SmoothPicture &before, SmoothPicture &after, const SmoothMeasure &measure, const std::vector<SmoothMove::Tile> *only, SmoothAbout about) {
	SmoothMove move;
	const OpticsScene &a = before.scene(), &b = after.scene();
	if (&before == &after || (a.table.empty() && b.table.empty())) {
		return move;
	}
	if (one_scene(a, b)) {
		after.carry(before, {}, measure.tile_px);
		return move;
	}
	const int tile = std::max(1, measure.tile_px);
	const Rect screen{ 0, 0, measure.screen_w, measure.screen_h };
	// the tiles under what differs
	std::set<std::pair<int, int>> tiles;
	const auto under = [&](Rect r, std::set<std::pair<int, int>> &into) {
		r.x0 = std::max(r.x0, screen.x0);
		r.y0 = std::max(r.y0, screen.y0);
		r.x1 = std::min(r.x1, screen.x1);
		r.y1 = std::min(r.y1, screen.y1);
		if (r.x0 >= r.x1 || r.y0 >= r.y1) {
			return;
		}
		for (int ty = r.y0 / tile; ty <= (r.y1 - 1) / tile; ++ty) {
			for (int tx = r.x0 / tile; tx <= (r.x1 - 1) / tile; ++tx) {
				into.emplace(ty, tx);
			}
		}
	};
	const Differs d = differs(a, b);
	if (d.screen) {
		under(screen, tiles);
	}
	for (const Rect &r : d.rects) {
		under(r, tiles);
	}
	// What does not differ itself, but may show something that does (through its glass, in its side), is asked first: four
	// samples of a tile, and the whole tile where one of them differs. What differs is read in full where it stands.
	std::set<std::pair<int, int>> seen;
	if (only == nullptr) {
		for (const Rect &r : d.seen) {
			under(r, seen);
		}
		for (const auto &t : tiles) {
			seen.erase(t);
		}
	} else {
		for (const Rect &r : d.seen) {
			under(r, tiles); // (asked for by its tile: read)
		}
	}
	std::vector<std::pair<int, int>> differing; // (every tile that may differ: what was read of it before is not what it is)
	for (const auto *each : { &tiles, &seen }) {
		for (const auto &t : *each) {
			differing.emplace_back(t.second * tile, t.first * tile);
		}
	}
	if (!seen.empty()) {
		std::vector<std::pair<int, int>> all, asked;
		for (const auto &t : seen) {
			all.clear();
			samples_of(t.second * tile, t.first * tile, measure, all);
			const size_t cells = static_cast<size_t>(std::lround(std::sqrt(static_cast<double>(all.size()))));
			for (const size_t j : { cells / 4, cells * 3 / 4 }) {
				for (const size_t i : { cells / 4, cells * 3 / 4 }) {
					asked.push_back(all[j * cells + i]);
				}
			}
		}
		before.read(asked, measure);
		after.read(asked, measure);
		size_t at = 0;
		for (const auto &t : seen) {
			bool same = true;
			for (int k = 0; k < 4; ++k, ++at) {
				const std::array<float, 3> &p = before.at(asked[at].first, asked[at].second), &q = after.at(asked[at].first, asked[at].second);
				same = same && (p == q || eye_difference(CieLab{ p[0], p[1], p[2] }, CieLab{ q[0], q[1], q[2] }) <= measure.moved);
			}
			if (!same) {
				tiles.insert(t);
			}
		}
	}
	move.differ = d.own;
	std::vector<std::pair<int, int>> corners;
	corners.reserve(tiles.size());
	if (only != nullptr) { // (of those, the tiles asked for alone, in the order asked)
		for (const SmoothMove::Tile &c : *only) {
			if (tiles.count({ c.y / tile, c.x / tile }) != 0) {
				corners.emplace_back(c.x, c.y);
			}
		}
	} else {
		for (const auto &t : tiles) {
			corners.emplace_back(t.second * tile, t.first * tile);
		}
		after.carry(before, differing, tile); // (what was read where nothing differs is as it was)
	}
	if (corners.empty()) {
		return move;
	}
	int hot_x = 0, hot_y = 0;
	std::vector<SmoothMove::Tile> read = judged(before, after, corners, measure, &hot_x, &hot_y, &move.on_displays, about == SmoothAbout::All, &move.on_lamps);
	if (about == SmoothAbout::Enough && measure.reach_px > 0) {
		// which tiles differ by much is read; whether what differs moved is asked of those that differ most, eight at a time,
		// until one of them moved by much. One that differs by no more than `most` samples moved by no more
		by_move(read);
		constexpr size_t SOME = 8;
		bool much = false;
		for (size_t from = 0; from < read.size() && !much && read[from].samples > measure.most; from += SOME) {
			std::vector<std::pair<int, int>> some;
			for (size_t k = from; k < std::min(read.size(), from + SOME); ++k) {
				some.emplace_back(read[k].x, read[k].y);
			}
			int x = 0, y = 0;
			const std::vector<SmoothMove::Tile> held = judged(before, after, some, measure, &x, &y);
			for (size_t k = 0; k < held.size(); ++k) {
				read[from + k] = held[k];
				much = much || held[k].samples > measure.most;
			}
			if (much || from == 0) {
				hot_x = x;
				hot_y = y;
			}
		}
		if (!much) {
			for (SmoothMove::Tile &t : read) {
				t.sure = true; // (none moved by much: there is nothing more to ask)
			}
		}
	}
	gathered(std::move(read), measure, about == SmoothAbout::None, move);
	if (move.samples > 0) {
		move.body = body_at(b, hot_x, hot_y);
		move.body_after = move.body >= 0;
		if (move.body < 0) {
			move.body = body_at(a, hot_x, hot_y);
		}
	}
	return move;
}

const std::vector<std::string> &smooth_known_causes() {
	static const std::vector<std::string> known{ "room_lights", "displays", "indicator_lamps" };
	return known;
}

bool smooth_excluded(const std::string &text, std::vector<SmoothExcluded> &excluded, std::string &refused) {
	excluded.clear();
	if (!schema::check(text, "chem-smooth/1", refused)) {
		return false;
	}
	const nlohmann::json doc = nlohmann::json::parse(text, nullptr, false);
	const std::vector<std::string> &known = smooth_known_causes();
	for (const nlohmann::json &e : doc["excluded"]) {
		SmoothExcluded one{ e.value("id", ""), e.value("what", ""), e.value("why", "") };
		if (std::find(known.begin(), known.end(), one.id) == known.end()) {
			refused = "\"" + one.id + "\" is excluded, and is no cause the game knows";
			return false;
		}
		excluded.push_back(std::move(one));
	}
	return true;
}

std::vector<std::string> smooth_causes(const OpticsScene &before, const OpticsScene &after) {
	std::vector<std::string> causes;
	if (before.lights_level != after.lights_level) {
		causes.emplace_back("room_lights");
	}
	return causes;
}

int SmoothReport::violations() const {
	int n = 0;
	for (const SmoothFound &f : found) {
		n += f.excluded.empty() ? 1 : 0;
	}
	return n;
}

namespace {

// the time a piece of the walk takes, added where it is counted
class Timed {
public:
	explicit Timed(double &to) : to_(to), began_(std::chrono::steady_clock::now()) {}
	~Timed() { to_ += std::chrono::duration<double>(std::chrono::steady_clock::now() - began_).count(); }
	Timed(const Timed &) = delete;
	Timed &operator=(const Timed &) = delete;

private:
	double &to_;
	std::chrono::steady_clock::time_point began_;
};

// whether a body came or went between two scenes, or the room's light changed: what may come and go again in a few frames
bool parts_differ(const OpticsScene &a, const OpticsScene &b) {
	if (bodies_of(a) != bodies_of(b) || a.lights_level != b.lights_level) {
		return true;
	}
	const auto ids = [](const OpticsScene &s) {
		std::vector<float> all;
		for (int body = 0; body < bodies_of(s); ++body) {
			all.push_back(s.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4]);
		}
		std::sort(all.begin(), all.end());
		return all;
	};
	return ids(a) != ids(b);
}

} // namespace

SmoothWalk::SmoothWalk(SmoothTimeline &timeline, SmoothMeasure measure, std::vector<std::string> excluded) :
		timeline_(timeline), measure_(std::move(measure)), excluded_(std::move(excluded)) {
	if (std::find(excluded_.begin(), excluded_.end(), "displays") != excluded_.end()) {
		measure_.displays = false;
	}
	if (std::find(excluded_.begin(), excluded_.end(), "indicator_lamps") != excluded_.end()) {
		measure_.lamps = false; // (Stage 1466)
	}
}

void SmoothWalk::hold(int mark) {
	++held_[mark];
}

void SmoothWalk::let_go(int mark) {
	const auto it = held_.find(mark);
	if (it != held_.end() && --it->second <= 0) {
		held_.erase(it);
		timeline_.drop(mark);
	}
}

SmoothMove SmoothWalk::moved(SmoothPicture &before, SmoothPicture &after, const std::vector<SmoothMove::Tile> *only, SmoothAbout about) {
	const Timed timed(report_.read_s);
	const size_t read = before.samples() + after.samples();
	if (!measure_.lamps) { // (Stage 1466) the lamps of what is drawn now: a part taken out since has its own
		measure_.lamp_tags.clear();
		for (const std::string &id : timeline_.things()) {
			measure_.lamp_tags.push_back(static_cast<float>(1 + (std::hash<std::string>{}(id + "/lamp") % ((1u << 20) - 1))));
		}
	}
	const SmoothMove move = smooth_move(before, after, measure_, only, about);
	report_.samples += static_cast<int64_t>(before.samples() + after.samples() - read);
	report_.on_displays += move.on_displays;
	report_.on_lamps += move.on_lamps;
	return move;
}

void SmoothWalk::frame(double seconds, bool halve) {
	if (!last_) {
		last_ = std::make_shared<SmoothPicture>(timeline_.scene());
	}
	Seen now;
	now.acts = timeline_.hand_acts();
	if (now.acts) {
		finish(); // (what the hand begins is looked at from where it begins, and afresh)
		alike_.clear();
	}
	now.mark = timeline_.keep();
	hold(now.mark);
	now.screen_s = screen_s_;
	now.lab_s = timeline_.lab_s();
	now.seconds = seconds;
	now.halve = halve;
	timeline_.frame(seconds);
	const std::shared_ptr<SmoothPicture> before = seen_.empty() ? last_ : seen_.back().after;
	now.after = pictured(before);
	++report_.frames;
	screen_s_ += seconds;
	report_.shown += bodies_of(now.after->scene()) > 0 ? 1 : 0;
	const bool parts = now.after != before && parts_differ(before->scene(), now.after->scene());
	seen_.push_back(std::move(now));
	if (parts || seen_.size() >= stride_) {
		finish();
	}
}

void SmoothWalk::finish() {
	if (seen_.empty()) {
		return;
	}
	const int64_t large_before = report_.large;
	looked(0, seen_.size());
	last_ = seen_.back().after;
	for (const Seen &f : seen_) {
		let_go(f.mark);
	}
	seen_.clear();
	stride_ = report_.large != large_before ? 1 : std::min(static_cast<size_t>(std::max(1, measure_.stride)), stride_ * 2);
}

void SmoothWalk::looked(size_t from, size_t to) {
	const std::shared_ptr<SmoothPicture> before = from == 0 ? last_ : seen_[from - 1].after;
	SmoothMove move = moved(*before, *seen_[to - 1].after);
	if (!move.much(measure_)) {
		return;
	}
	if (to - from == 1) {
		large(seen_[from], before, std::move(move));
		return;
	}
	const size_t middle = from + (to - from) / 2;
	looked(from, middle);
	looked(middle, to);
}

void SmoothWalk::large(const Seen &frame, const std::shared_ptr<SmoothPicture> &before, SmoothMove move) {
	++report_.large;
	if (!frame.halve) {
		++report_.held_whole;
		report_.held_whole_at.emplace_back(frame.screen_s, move);
		return;
	}
	const std::vector<std::pair<float, uint64_t>> differ = move.differ;
	const auto it = alike_.find(differ);
	if (measure_.alike && it != alike_.end()) {
		const int64_t seen = ++it->second.second;
		if ((seen & (seen - 1)) != 0) {
			++report_.alike;
			++report_.found[it->second.first].alike;
			return;
		}
	}
	Piece piece;
	piece.mark = frame.mark;
	hold(piece.mark); // (let go by its halving, and by the frames looked at)
	piece.screen_s = frame.screen_s;
	piece.lab_s = frame.lab_s;
	piece.seconds = frame.seconds;
	piece.before = before;
	piece.after = frame.after;
	piece.move = std::move(move);
	// the play goes on from where its last frame left it: kept while this one's pieces are played from before it
	const int end = timeline_.keep();
	if (refine(std::move(piece)) && !frame.acts && it == alike_.end()) {
		size_t at = report_.found.size() - 1; // (the violation of those found in it)
		while (at > 0 && !report_.found[at].excluded.empty()) {
			--at;
		}
		alike_.emplace(differ, std::make_pair(at, static_cast<int64_t>(1)));
	}
	timeline_.back(end);
	timeline_.drop(end);
}

std::shared_ptr<SmoothPicture> SmoothWalk::pictured(const std::shared_ptr<SmoothPicture> &before) {
	const OpticsScene &now = timeline_.scene();
	if (smooth_same(before->scene(), now)) {
		return before;
	}
	if (const std::string none = scene_no_number(now); !none.empty()) { // (Stage 1738: said, and not read)
		if (report_.no_numbers++ == 0) {
			report_.no_number = none + ", " + std::to_string(screen_s_) + " s into the play (the lab's " + std::to_string(timeline_.lab_s()) + " s)";
		}
		return before;
	}
	return std::make_shared<SmoothPicture>(now);
}

// The estimate's tiles that moved most, read by the truth in both scenes, one after another until one holds: the
// piece's move is then the truth's of that tile
bool SmoothWalk::held_to_truth(Piece &piece) {
	const Timed timed(report_.truth_s);
	std::vector<SmoothMove::Tile> tiles = piece.move.much_tiles;
	by_move(tiles);
	tiles.resize(std::min(tiles.size(), static_cast<size_t>(std::max(1, measure_.confirm_tiles))));
	SmoothMeasure truth = measure_;
	truth.pixel = optics_truth;
	truth.exact = true;
	SmoothPicture before(piece.before->scene()), after(piece.after->scene());
	bool held = false;
	for (size_t k = 0; k < tiles.size() && !held; ++k) {
		SmoothMove move;
		gathered(judged(before, after, { { tiles[k].x, tiles[k].y } }, truth), truth, false, move);
		if (move.much(truth)) {
			move.tiles = piece.move.tiles; // (as many as the estimate found)
			move.body = piece.move.body;
			move.body_after = piece.move.body_after;
			move.differ = piece.move.differ;
			move.much_tiles = piece.move.much_tiles;
			move.moved_tiles = piece.move.moved_tiles;
			piece.move = move;
			held = true;
		}
	}
	report_.samples += static_cast<int64_t>(before.samples() + after.samples());
	return held;
}

void SmoothWalk::let_go(const Played &played) {
	for (const int mark : played.marks) {
		let_go(mark);
	}
}

void SmoothWalk::given_up(std::vector<Halved> &open) {
	++report_.unresolved;
	report_.unresolved_at.emplace_back(open.back().screen_s(), open.back().seconds());
	open.clear();
}

// A frame that cannot be halved, played once more: what still moves the picture in it changed at once, if the truth
// says so too. Every tile its whole frame moved is read (a change at once seldom comes in one tile).
void SmoothWalk::shortest(Piece piece, const std::vector<SmoothMove::Tile> &whole, std::vector<Halved> &open, std::vector<SmoothFound> &found) {
	timeline_.frame(piece.seconds);
	piece.after = pictured(piece.before);
	piece.move = moved(*piece.before, *piece.after, &whole);
	++report_.frames;
	++report_.refined;
	if (!piece.move.much(measure_)) {
		++report_.afresh;
		return;
	}
	const std::vector<SmoothMove::Tile> seen = piece.move.much_tiles;
	bool broken = false;
	if (measure_.confirm && !held_to_truth(piece)) {
		++report_.estimate_only;
	} else {
		++report_.confirmed;
		SmoothFound f;
		f.screen_s = piece.screen_s;
		f.lab_s = piece.lab_s;
		f.frame_s = piece.seconds;
		f.move = piece.move;
		f.causes = smooth_causes(piece.before->scene(), piece.after->scene());
		for (const std::string &cause : f.causes) {
			if (std::find(excluded_.begin(), excluded_.end(), cause) != excluded_.end()) {
				f.excluded = cause;
				break;
			}
		}
		if (keep_scenes_) {
			f.before = std::make_shared<const OpticsScene>(piece.before->scene());
			f.after = std::make_shared<const OpticsScene>(piece.after->scene());
		}
		broken = f.excluded.empty();
		found.push_back(std::move(f));
	}
	if (broken) {
		// one frame of the play, one violation: the pieces of it not yet followed are left (counted)
		report_.left += static_cast<int64_t>(open.size());
		open.clear();
		return;
	}
	// (declared, or the estimate's alone: the tiles it moved are answered for, and are not followed here again)
	for (Halved &h : open) {
		h.follow.erase(std::remove_if(h.follow.begin(), h.follow.end(), [&](const SmoothMove::Tile &t) {
			return std::any_of(seen.begin(), seen.end(), [&](const SmoothMove::Tile &s) { return s.x == t.x && s.y == t.y; });
		}),
				h.follow.end());
	}
}

// A piece that is one frame as it was played, played again from before it in halves, or in halves of halves (the timeline
// stands at its beginning). The piece is then all of those.
bool SmoothWalk::played_again(Halved &at, int &spent) {
	const double seconds = at.seconds();
	int halvings = 1;
	while (at.depth > 0 && halvings < measure_.played_halvings && seconds / static_cast<double>(1 << (halvings + 1)) >= timeline_.least_s() && spent + (2 << halvings) <= budget_) {
		++halvings;
	}
	const size_t count = static_cast<size_t>(1) << halvings;
	if (spent + static_cast<int>(count) > budget_) {
		return false;
	}
	auto played = std::shared_ptr<Played>(new Played, [this](const Played *p) {
		let_go(*p); // (its beginnings kept for as long as a piece of it is open)
		delete p;
	});
	played->screen_s = at.screen_s();
	played->each_s = seconds / static_cast<double>(count);
	// A piece is held to the scene as the screen now standing where it begins shows it. A screen draws much as it drew it
	// until it has moved visibly (§12.3, O43), so a screen put back there, with another past, shows the same place a little
	// otherwise: two pictures are held to each other only where one screen drew both, one after the other.
	played->pictures.push_back(pictured(at.played->pictures[at.from]));
	const int began = at.played->marks[at.from];
	for (size_t k = 0; k < count; ++k) {
		const int mark = k == 0 ? began : timeline_.keep();
		hold(mark);
		played->marks.push_back(mark);
		played->lab_s.push_back(timeline_.lab_s());
		timeline_.frame(played->each_s);
		played->pictures.push_back(pictured(played->pictures.back()));
	}
	report_.frames += static_cast<int64_t>(count);
	report_.refined += static_cast<int64_t>(count);
	spent += static_cast<int>(count);
	at.played = std::move(played);
	at.from = 0;
	at.to = count;
	return true;
}

// The user's method, a few tiles at a time (Stage 529): the tiles the frame moved most are followed down first, into the
// half that still moves them, and from there into its halves; only once they come out smooth are the next ones read, in
// the halves as they were played. What is open is a stack, the deepest last.
bool SmoothWalk::refine(Piece first) {
	const std::vector<SmoothMove::Tile> whole = first.move.moved_tiles; // (those that moved most first)
	std::vector<Halved> open(1);
	{
		auto played = std::shared_ptr<Played>(new Played, [this](const Played *p) {
			let_go(*p);
			delete p;
		});
		played->marks = { first.mark };
		played->lab_s = { first.lab_s };
		played->pictures = { first.before, first.after };
		played->screen_s = first.screen_s;
		played->each_s = first.seconds;
		open[0].played = std::move(played);
		open[0].follow = whole;
	}
	int spent = 0;
	std::vector<SmoothFound> found;
	// (Stage 973) the pieces played again already, by what each is a piece of: the next tiles followed into one are held to
	// its pictures, not to another playing of the same frames (its parent is held too, so that no other takes its address)
	std::map<std::pair<std::shared_ptr<const Played>, size_t>, std::shared_ptr<const Played>> again;
	while (!open.empty()) {
		if (open.back().follow.empty()) {
			open.pop_back();
			continue;
		}
		if (open.back().to - open.back().from == 1) {
			Halved &at = open.back();
			const std::pair<std::shared_ptr<const Played>, size_t> piece_of(at.played, at.from);
			const auto had = again.find(piece_of);
			if (had != again.end()) {
				at.played = had->second;
				at.from = 0;
				at.to = at.played->marks.size();
				++report_.again;
			} else if (!timeline_.back(at.played->marks[at.from])) {
				++report_.unplaced; // it cannot be played again from before it: neither held nor broken, and said
				given_up(open);
				break;
			} else if (at.seconds() * 0.5 < timeline_.least_s()) {
				const Halved last = std::move(at);
				open.pop_back();
				Piece piece;
				piece.screen_s = last.screen_s();
				piece.lab_s = last.played->lab_s[last.from];
				piece.seconds = last.seconds();
				piece.before = pictured(last.played->pictures[last.from]);
				shortest(std::move(piece), whole, open, found);
				continue;
			} else if (!played_again(at, spent)) {
				given_up(open);
				break;
			} else {
				again.emplace(piece_of, at.played);
			}
		}
		// the next of its tiles, in both halves: those a half still moved by much, and by more than its share, go on into it
		std::vector<Halved> on;
		{
			Halved &at = open.back();
			const size_t take = measure_.follow > 0 ? std::min(at.follow.size(), static_cast<size_t>(measure_.follow)) : at.follow.size();
			const std::vector<SmoothMove::Tile> taken(at.follow.begin(), at.follow.begin() + static_cast<std::ptrdiff_t>(take));
			at.follow.erase(at.follow.begin(), at.follow.begin() + static_cast<std::ptrdiff_t>(take));
			const size_t middle = (at.from + at.to) / 2;
			const bool about = at.depth < measure_.about_depth;
			for (int k = 0; k < 2; ++k) {
				Halved h;
				h.played = at.played;
				h.from = k == 0 ? at.from : middle;
				h.to = k == 0 ? middle : at.to;
				h.depth = at.depth + 1;
				const SmoothMove move = moved(*at.played->pictures[h.from], *at.played->pictures[h.to], &taken, about ? SmoothAbout::All : SmoothAbout::None);
				for (const SmoothMove::Tile &t : move.much_tiles) {
					const auto was = std::find_if(taken.begin(), taken.end(), [&](const SmoothMove::Tile &w) { return w.x == t.x && w.y == t.y; });
					// (like held to like: what moved to what moved, where both are known; else what differs to what differed)
					const bool known = about && was != taken.end() && was->sure;
					const double now = known ? t.samples : t.differ, then = was == taken.end() ? 0.0 : known ? was->samples : was->differ;
					if (measure_.scaling <= 0.0 || now > measure_.scaling * then) {
						h.follow.push_back(t);
					}
				}
				if (!h.follow.empty()) {
					on.push_back(std::move(h));
				}
			}
		}
		// (the half that moved them most is gone into first: the last on the stack)
		if (on.size() == 2 && (on[0].follow[0].samples > on[1].follow[0].samples || (on[0].follow[0].samples == on[1].follow[0].samples && on[0].follow[0].eye > on[1].follow[0].eye))) {
			std::swap(on[0], on[1]);
		}
		for (Halved &h : on) {
			open.push_back(std::move(h));
		}
	}
	std::sort(found.begin(), found.end(), [](const SmoothFound &a, const SmoothFound &b) { return a.screen_s < b.screen_s; });
	bool broken = false;
	for (SmoothFound &f : found) {
		broken = broken || f.excluded.empty();
		report_.found.push_back(std::move(f));
	}
	return broken;
}

std::string scene_no_number(const OpticsScene &scene) {
	// (by the bits, an exponent all ones: a table a time, many numbers at once, and the place looked for only where one is)
	const auto none_in = [](const auto &of) -> int64_t {
		using Number = typename std::decay_t<decltype(of)>::value_type;
		using Bits = std::conditional_t<sizeof(Number) == 4, uint32_t, uint64_t>;
		constexpr Bits ONES = std::bit_cast<Bits>(std::numeric_limits<Number>::infinity());
		Bits any = 0;
		for (const Number x : of) {
			any |= static_cast<Bits>((std::bit_cast<Bits>(x) & ONES) == ONES);
		}
		return any == 0 ? -1 : std::find_if(of.begin(), of.end(), [](Number x) { return !std::isfinite(x); }) - of.begin();
	};
	if (const int64_t at = none_in(scene.table); at >= 0) {
		return "number " + std::to_string(at) + " of the scene's table is none (" + (at / 4 < L::HEADER_VECS ? "its header's" : "body " + std::to_string((at / 4 - L::HEADER_VECS) / L::BODY_VECS) + "'s") + ")";
	}
	if (const int64_t at = none_in(scene.shapes_exact); at >= 0) {
		return "number " + std::to_string(at % (L::SHAPE_BLOCK * 4)) + " of body " + std::to_string(at / (L::SHAPE_BLOCK * 4)) + "'s shape is none";
	}
	if (const int64_t at = none_in(scene.rows); at >= 0) {
		const int64_t row = at / L::ROW, set = row / L::ROWS_PER_SET;
		std::string whose;
		for (int b = 0; b < bodies_of(scene); ++b) {
			if (static_cast<int64_t>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]) == set) {
				whose = " (body " + std::to_string(b) + "'s)";
				break;
			}
		}
		return "row " + std::to_string(row % L::ROWS_PER_SET) + " of spectra set " + std::to_string(set) + whose + " holds no number at place " + std::to_string(at % L::ROW);
	}
	return "";
}

std::string check_SM1(const SmoothReport &report) {
	if (report.no_numbers > 0) {
		return "SM1: " + std::to_string(report.no_numbers) + " pictures could not be read, for a number of their scene is none: the first, " + report.no_number;
	}
	for (const SmoothFound &f : report.found) {
		if (f.excluded.empty()) {
			return "SM1: the picture changed at once, " + std::to_string(f.move.samples) + " samples of a tile at (" + std::to_string(f.move.x) + ", " + std::to_string(f.move.y) + ") by up to " +
					std::to_string(f.move.eye) + " on the eye metric in a frame of " + std::to_string(f.frame_s * 1.0e9) + " ns, " + std::to_string(f.screen_s) + " s into the play (the lab's " +
					std::to_string(f.lab_s) + " s); " + std::to_string(report.violations()) + " in all";
		}
	}
	if (report.frames > report.refined && report.shown == 0) {
		return "SM1: none of the play's frames showed a thing: there was nothing to judge (a screen whose picture is another's?)";
	}
	if (report.unplaced > 0) {
		return "SM1: " + std::to_string(report.unplaced) + " frames moved the picture by much and could not be played again from before them (the first " +
				std::to_string(report.unresolved_at.front().first) + " s into the play): neither held nor broken";
	}
	if (report.unresolved > 0) {
		return "SM1: " + std::to_string(report.unresolved) + " frames' halving spent its budget before the picture came out smooth or changed at once (the first " +
				std::to_string(report.unresolved_at.front().first) + " s into the play)";
	}
	return "";
}

} // namespace lab
