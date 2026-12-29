#include <cstdlib>
#include <unordered_map>
// What moves is shown where it is (Stage 578, GAME_SPEC §12.3, §18 O50): lab/tear.hpp
#include "lab/tear.hpp"

#include "chem/math.hpp"
#include "lab/colour.hpp"
#include "optics_frames.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {
bool (*probe_traced)(int, int) = nullptr;
long long probe_jumps[4] = { 0, 0, 0, 0 };
long long probe_where[2][6] = {}; // (changed, jumped) by where: 0 outside the moved, 1 within 3 px of the surface (up or down), 2 liquid, 3 liquid's side at the glass, 4 glass, 5 bare
long long probe_age[2][2][6] = {}; // (traced?, changed/jumped) by frames since its last trace: 1, 2-3, 4-6, 7-9, 10+, never
std::unordered_map<uint32_t, int> probe_last;

namespace {

namespace L = optics_layout;

constexpr int SCREEN_W = 1920, SCREEN_H = 1080;
constexpr int BESIDE = 2; // pixels about a moved body's rectangle judged with it (its edge's own pixels)

int bodies_of(const OpticsScene &scene) {
	return scene.table.empty() ? 0 : std::min(static_cast<int>(scene.table[0]), L::MAX_BODIES);
}

const float *rect_of(const OpticsScene &scene, int body) {
	return &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
}

float id_of(const OpticsScene &scene, int body) {
	return scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::IDS) * 4];
}

// the body of a scene that is the n-th with an id (as the scene's own composing tells a body from frame to frame: bodies
// of one thing share its id), -1 with none
int body_of(const OpticsScene &scene, float id, int nth) {
	for (int b = 0; b < bodies_of(scene); ++b) {
		if (id_of(scene, b) == id && nth-- == 0) {
			return b;
		}
	}
	return -1;
}

bool rect_holds(const OpticsScene &scene, float id, int nth, int x, int y) {
	const int body = body_of(scene, id, nth);
	if (body < 0) {
		return false;
	}
	const float *r = rect_of(scene, body);
	return x + 0.5 >= r[0] && x + 0.5 < r[0] + r[2] && y + 0.5 >= r[1] && y + 0.5 < r[1] + r[3];
}

// (Stage 583) whether the rectangle of a body that bends the view, and is none of `moved`, holds a place
bool other_holds(const OpticsScene &scene, const std::vector<std::pair<float, int>> &moved, int x, int y) {
	for (int b = 0; b < bodies_of(scene); ++b) {
		if (!(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::REFRACT) * 4 + 3] > 0.5f)) {
			continue;
		}
		const float *r = rect_of(scene, b);
		if (!(x + 0.5 >= r[0] && x + 0.5 < r[0] + r[2] && y + 0.5 >= r[1] && y + 0.5 < r[1] + r[3])) {
			continue;
		}
		const float id = id_of(scene, b);
		int nth = 0;
		for (int e = 0; e < b; ++e) {
			nth += id_of(scene, e) == id ? 1 : 0;
		}
		if (std::find(moved.begin(), moved.end(), std::make_pair(id, nth)) == moved.end()) {
			return true;
		}
	}
	return false;
}

// one scene: nothing a frame draws from differs (the frame's phase apart: the mean scene is held, as smooth_same)
bool one_scene(const OpticsScene &a, const OpticsScene &b) {
	return a.revision == b.revision && a.wall_revision == b.wall_revision && a.shapes_revision == b.shapes_revision && a.images_revision == b.images_revision && a.exposure == b.exposure &&
			a.lights_level == b.lights_level && a.table.empty() == b.table.empty();
}

// what the screen shows (sRGB-encoded) as L*a*b*
std::array<float, 3> lab_of(const double rgba[4]) {
	double lin[3];
	for (int c = 0; c < 3; ++c) {
		const double e = std::clamp(rgba[c], 0.0, 1.0);
		lin[c] = e <= 0.04045 ? e / 12.92 : chem::portable::pow((e + 0.055) / 1.055, 2.4);
	}
	const CieLab v = to_lab(chem::optics::Xyz{ 0.4124564 * lin[0] + 0.3575761 * lin[1] + 0.1804375 * lin[2], 0.2126729 * lin[0] + 0.7151522 * lin[1] + 0.0721750 * lin[2],
			0.0193339 * lin[0] + 0.1191920 * lin[1] + 0.9503041 * lin[2] });
	return { static_cast<float>(v.l), static_cast<float>(v.a), static_cast<float>(v.b) };
}

double apart(const std::array<float, 3> &p, const std::array<float, 3> &q) {
	return p == q ? 0.0 : eye_difference(CieLab{ p[0], p[1], p[2] }, CieLab{ q[0], q[1], q[2] });
}

uint32_t key_of(int x, int y) {
	return static_cast<uint32_t>(y) * static_cast<uint32_t>(SCREEN_W) + static_cast<uint32_t>(x);
}

} // namespace

std::vector<TearMove> tear_moves(const OpticsScene &before, const OpticsScene &now) {
	std::vector<TearMove> out;
	if (before.table.empty() || now.table.empty() || before.table.size() != now.table.size()) {
		return out;
	}
	for (int b = 0; b < bodies_of(now); ++b) {
		const float id = id_of(now, b);
		int nth = 0;
		for (int e = 0; e < b; ++e) {
			nth += id_of(now, e) == id ? 1 : 0;
		}
		const int o = body_of(before, id, nth);
		if (o < 0) {
			continue; // (a body come: its coming is SM1's to hold)
		}
		const float *was = rect_of(before, o), *is = rect_of(now, b);
		if (std::equal(was, was + 4, is)) {
			continue;
		}
		TearMove m;
		m.id = id;
		m.nth = nth;
		std::copy(was, was + 4, m.was.begin());
		std::copy(is, is + 4, m.is.begin());
		out.push_back(m);
	}
	return out;
}

TearFrame Tear::frame(const OpticsScene &scene, const Shown &shown) {
	TearFrame out;
	++frame_;
	const bool same = have_ && one_scene(before_, scene);
	// the bodies whose rectangles moved since the scene before, as they were and as they are
	if (have_ && !same) {
		// (Stage 621) a view's change moves every body on the screen: judged as long as an arrival's turns take
		const bool view = before_.table.size() > 5 * 4 + 2 && scene.table.size() > 5 * 4 + 2 &&
				!std::equal(&before_.table[5 * 4], &before_.table[5 * 4] + 3, &scene.table[5 * 4]);
		if (view) {
			// (Stage 621) and the whole of the room's part of the screen: what a view's move shows where no body is (the
			// wall it reveals) is held to the view now as much as its bodies are
			out.moved = true;
			boxes_.push_back(Box{ room_[0], room_[1], room_[2], room_[3], frame_, VIEW_HELD });
		}
		for (const TearMove &m : tear_moves(before_, scene)) {
			out.moved = true;
			for (const float *r : { &m.was[0], &m.is[0] }) {
				boxes_.push_back(Box{ static_cast<int>(std::floor(r[0])) - BESIDE, static_cast<int>(std::floor(r[1])) - BESIDE, static_cast<int>(std::ceil(r[0] + r[2])) + BESIDE, static_cast<int>(std::ceil(r[1] + r[3])) + BESIDE, frame_, view ? VIEW_HELD : HELD });
			}
			if (std::find(moved_.begin(), moved_.end(), std::make_pair(m.id, m.nth)) == moved_.end()) {
				moved_.emplace_back(m.id, m.nth);
			}
		}
	}
	boxes_.erase(std::remove_if(boxes_.begin(), boxes_.end(), [&](const Box &b) { return frame_ - b.frame > b.held; }), boxes_.end());
	if (boxes_.empty()) {
		moved_.clear();
		places_.clear();
		box_ = { 0, 0, 0, 0 };
		before_ = scene;
		have_ = true;
		return out;
	}
	// the places judged: the sample's within the boxes
	box_ = { SCREEN_W, SCREEN_H, 0, 0 };
	std::vector<uint32_t> keys;
	for (const Box &b : boxes_) {
		const int x0 = std::max({ b.x0, 0, within_[0] }), y0 = std::max({ b.y0, 0, within_[1] }), x1 = std::min({ b.x1, SCREEN_W, within_[2] }), y1 = std::min({ b.y1, SCREEN_H, within_[3] });
		if (x1 <= x0 || y1 <= y0) {
			continue;
		}
		box_ = { std::min(box_[0], x0), std::min(box_[1], y0), std::max(box_[2], x1), std::max(box_[3], y1) };
		const auto first = [&](int from) { return from + ((step_ / 2 - from) % step_ + step_) % step_; };
		for (int y = first(y0); y < y1; y += step_) {
			for (int x = first(x0); x < x1; x += step_) {
				keys.push_back(key_of(x, y));
			}
		}
	}
	std::sort(keys.begin(), keys.end());
	keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
	for (auto it = places_.begin(); it != places_.end();) {
		it = std::binary_search(keys.begin(), keys.end(), it->first) ? std::next(it) : places_.erase(it);
	}
	std::vector<uint32_t> fresh; // the places come into the boxes at this frame
	for (const uint32_t k : keys) {
		if (places_.find(k) == places_.end()) {
			fresh.push_back(k);
		}
	}
	// a place's moment in a scene: its truth as the screen shows it, and whether a moved body is there
	const auto read = [&](const OpticsScene &of, const std::vector<uint32_t> &at) {
		std::vector<Moment> moments(at.size());
		constexpr int PIECE = 64;
		in_pieces(static_cast<int>((at.size() + PIECE - 1) / PIECE), [&](int piece) {
			const size_t end = std::min(at.size(), static_cast<size_t>(piece + 1) * PIECE);
			for (size_t i = static_cast<size_t>(piece) * PIECE; i < end; ++i) {
				const int x = static_cast<int>(at[i] % SCREEN_W), y = static_cast<int>(at[i] / SCREEN_W);
				double rgba[4];
				optics_pixel(of, x, y, rgba);
				moments[i].lab = lab_of(rgba);
				bool held = false;
				for (const auto &[id, nth] : moved_) {
					held = held || rect_holds(of, id, nth, x, y);
				}
				moments[i].in_moved = held && optics_cover(of, x, y) > 0.0;
				moments[i].over = moments[i].in_moved && other_holds(of, moved_, x, y);
			}
		});
		truths_ += static_cast<int64_t>(at.size());
		return moments;
	};
	if (have_ && !same && !fresh.empty()) {
		const std::vector<Moment> were = read(before_, fresh);
		for (size_t i = 0; i < fresh.size(); ++i) {
			Place &p = places_[fresh[i]];
			p.ring[0] = were[i];
			p.count = 1;
		}
	}
	const std::vector<uint32_t> &now_at = same ? fresh : keys;
	if (!now_at.empty()) {
		const std::vector<Moment> are = read(scene, now_at);
		for (size_t i = 0; i < now_at.size(); ++i) {
			Place &p = places_[now_at[i]];
			// (a scene that shows the same here is the same moment: the places it left alone keep the moments they had)
			if (p.count > 0 && (apart(p.ring[0].lab, are[i].lab) > 0.5 || p.ring[0].in_moved != are[i].in_moved)) {
				for (int k = std::min(p.count, KEPT); k >= 1; --k) {
					p.ring[static_cast<size_t>(k)] = p.ring[static_cast<size_t>(k - 1)];
				}
				p.count = std::min(p.count + 1, KEPT + 1);
			}
			p.ring[0] = are[i];
			p.count = std::max(p.count, 1);
		}
	}
	// each place: what is shown against the truth now; where visibly off it, against the moments before
	out.judged = true;
	for (const uint32_t k : keys) {
		Place &p = places_[k];
		const int x = static_cast<int>(k % SCREEN_W), y = static_cast<int>(k / SCREEN_W);
		double rgba[4] = { 0.0, 0.0, 0.0, 1.0 };
		shown(x, y, rgba);
		p.kind = 0;
		if (rgba[3] < 0.5) {
			p.judged_last = false;
			continue; // (what the pass leaves clear is a panel's, painted over it: not the pass's to show)
		}
		const std::array<float, 3> seen = lab_of(rgba);
		++out.pixels;
		const bool jumped = p.judged_last && apart(seen, p.seen_last) > apart(p.ring[0].lab, p.truth_last) + EYE_VISIBLE;
		p.seen_last = seen;
		p.truth_last = p.ring[0].lab;
		p.judged_last = true;
		out.covered += p.ring[0].in_moved ? 1 : 0;
		bool changed = false;
		for (int m = 1; m < p.count; ++m) {
			changed = changed || apart(p.ring[0].lab, p.ring[static_cast<size_t>(m)].lab) > CHANGED;
		}
		out.changed += changed ? 1 : 0;
		const bool over = p.ring[0].over;
		out.over += over ? 1 : 0;
		out.over_changed += over && changed ? 1 : 0;
		out.jumps += changed && jumped ? 1 : 0;
		p.jumped_now = changed && jumped;
		if (probe_traced != nullptr) {
			const bool tr = probe_traced(x, y);
			const auto lt = probe_last.find(k);
			const int age = lt == probe_last.end() ? -1 : frame_ - lt->second;
			if (changed) {
				int where = 0;
				if (p.ring[0].in_moved) {
					const auto wet = [&](int xx, int yy, int *bent) {
						const OpticsRay r = optics_ray(scene, xx + 0.5, yy + 0.5, 550.0);
						if (bent != nullptr) {
							*bent = r.bent;
						}
						return r.chord[0] + r.chord[1] + r.chord[2] > 0.0;
					};
					int bent = 0;
					const bool w = wet(x, y, &bent);
					const bool up = wet(x, y - 3, nullptr) != w || wet(x, y + 3, nullptr) != w;
					const bool side = wet(x - 3, y, nullptr) != w || wet(x + 3, y, nullptr) != w;
					where = up ? 1 : w ? (side ? 3 : 2) : side ? 3 : bent > 0 ? 4 : 5;
				}
				const int bin = age < 0 ? 5 : age <= 1 ? 0 : age <= 3 ? 1 : age <= 6 ? 2 : age <= 9 ? 3 : 4;
				for (int j = 0; j < (jumped ? 2 : 1); ++j) {
					++probe_where[j][where];
					++probe_age[tr ? 0 : 1][j][bin];
				}
			}
			if (tr) {
				probe_last[k] = frame_;
			}
		}
		if (changed && jumped && probe_traced != nullptr) {
			++(probe_traced(x, y) ? probe_jumps[0] : probe_jumps[1]);
		}
		if (changed && probe_traced != nullptr) {
			++(probe_traced(x, y) ? probe_jumps[2] : probe_jumps[3]);
		}
		out.over_jumps += over && changed && jumped ? 1 : 0;
		p.kind = 0;
		const double off = apart(seen, p.ring[0].lab);
		if (!(off > EYE_VISIBLE)) {
			continue;
		}
		int best = 0;
		double least = off;
		for (int m = 1; m < p.count; ++m) {
			const double d = apart(seen, p.ring[static_cast<size_t>(m)].lab);
			if (d < least) {
				least = d;
				best = m;
			}
		}
		const bool then = best > 0 && least < 0.5 * off; // it shows an earlier moment
		const bool was_in = then && p.ring[static_cast<size_t>(best)].in_moved, is_in = p.ring[0].in_moved;
		p.kind = !then || (!was_in && !is_in) ? 4 : is_in && was_in ? 3 : is_in ? 2 : 1;
		++(p.kind == 1 ? out.ghost : p.kind == 2 ? out.hole : p.kind == 3 ? out.lagging : out.off);
		if (over) {
			++(p.kind == 4 ? out.over_off : out.over_torn);
		}
	}
	before_ = scene;
	have_ = true;
	return out;
}

Tear::Shot Tear::shot(const Shown &shown) const {
	Shot out;
	out.box = box_;
	const int bw = box_[2] - box_[0], bh = box_[3] - box_[1];
	if (bw <= 0 || bh <= 0) {
		return out;
	}
	out.shown.resize(static_cast<size_t>(bw) * static_cast<size_t>(bh) * 3);
	out.kinds.resize(static_cast<size_t>(bw) * static_cast<size_t>(bh));
	for (int row = 0; row < bh; ++row) {
		for (int col = 0; col < bw; ++col) {
			const int x = box_[0] + col, y = box_[1] + row;
			const size_t i = static_cast<size_t>(row) * static_cast<size_t>(bw) + static_cast<size_t>(col);
			double rgba[4] = { 0.0, 0.0, 0.0, 1.0 };
			shown(x, y, rgba);
			for (int c = 0; c < 3; ++c) {
				out.shown[i * 3 + static_cast<size_t>(c)] = rgba[3] < 0.5 ? 96 : static_cast<uint8_t>(std::lround(std::clamp(rgba[c], 0.0, 1.0) * 255.0)); // (a panel's: grey)
			}
			// the place of the sample this pixel is nearest
			const int sx = x - ((x - step_ / 2) % step_ + step_) % step_, sy = y - ((y - step_ / 2) % step_ + step_) % step_;
			const auto found = places_.find(key_of(std::clamp(sx, 0, SCREEN_W - 1), std::clamp(sy, 0, SCREEN_H - 1)));
			out.kinds[i] = found == places_.end() ? 0 : std::getenv("PROBE_JUMPS") != nullptr ? (found->second.jumped_now ? 1 : found->second.kind != 0 ? 3 : 0) : found->second.kind;
		}
	}
	return out;
}

std::vector<uint8_t> tear_strip(const OpticsScene &scene, const Tear::Shot &shot, int &w, int &h, int every) {
	every = std::max(every, 1);
	const int bw = shot.box[2] - shot.box[0], bh = shot.box[3] - shot.box[1];
	constexpr int GAP = 6;
	w = bw > 0 && bh > 0 ? 3 * bw + 2 * GAP : 0;
	h = w > 0 ? bh : 0;
	std::vector<uint8_t> out(static_cast<size_t>(w) * static_cast<size_t>(h) * 3, 255);
	if (w == 0) {
		return out;
	}
	static constexpr uint8_t KINDS[5][3] = { { 0, 0, 0 }, { 230, 40, 40 }, { 50, 90, 240 }, { 240, 200, 30 }, { 150, 150, 150 } };
	in_pieces(bh, [&](int row) {
		uint8_t *px = &out[static_cast<size_t>(row) * static_cast<size_t>(w) * 3];
		double last[4] = { 0.0, 0.0, 0.0, 1.0 };
		for (int col = 0; col < bw; ++col) {
			const size_t i = static_cast<size_t>(row) * static_cast<size_t>(bw) + static_cast<size_t>(col);
			double rgba[4];
			if (col % every == 0 || col == 0) {
				optics_pixel(scene, shot.box[0] + col, shot.box[1] + row - row % every, rgba);
				std::copy(rgba, rgba + 4, last);
			}
			std::copy(last, last + 4, rgba);
			const uint8_t kind = shot.kinds[i];
			for (int c = 0; c < 3; ++c) {
				const uint8_t t = static_cast<uint8_t>(std::lround(std::clamp(rgba[c], 0.0, 1.0) * 255.0));
				px[static_cast<size_t>(col) * 3 + static_cast<size_t>(c)] = shot.shown[i * 3 + static_cast<size_t>(c)];
				px[static_cast<size_t>(bw + GAP + col) * 3 + static_cast<size_t>(c)] = t;
				px[static_cast<size_t>(2 * (bw + GAP) + col) * 3 + static_cast<size_t>(c)] = kind == 0 ? static_cast<uint8_t>(128 + t / 2) : KINDS[kind][c];
			}
		}
	});
	return out;
}

std::string check_O50(const TearFrame &frame, const TearLimits &limits) {
	if (!frame.judged) {
		return "";
	}
	char text[240];
	const double changed = static_cast<double>(frame.changed);
	if (frame.ghost > limits.few && static_cast<double>(frame.ghost) > limits.ghosts * changed) {
		std::snprintf(text, sizeof text, "O50: %lld of the %lld pixels a move changed show a body that has moved away (%.1f %% allowed)", static_cast<long long>(frame.ghost), static_cast<long long>(frame.changed), 100.0 * limits.ghosts);
		return text;
	}
	if (frame.hole > limits.few && static_cast<double>(frame.hole) > limits.holes * changed) {
		std::snprintf(text, sizeof text, "O50: %lld of the %lld pixels a move changed show what was there before a body moved over them (%.1f %% allowed)", static_cast<long long>(frame.hole), static_cast<long long>(frame.changed),
				100.0 * limits.holes);
		return text;
	}
	if (frame.torn() > limits.few && frame.share() > limits.share) {
		std::snprintf(text, sizeof text, "O50: %.1f %% of the %lld pixels a move changed show an earlier frame (%lld ghost, %lld hole, %lld lagging; %.1f %% allowed)", 100.0 * frame.share(), static_cast<long long>(frame.changed),
				static_cast<long long>(frame.ghost), static_cast<long long>(frame.hole), static_cast<long long>(frame.lagging), 100.0 * limits.share);
		return text;
	}
	return "";
}

void TearMarks::add(const std::string &mark, int frame, const TearFrame &t) {
	auto at = std::find_if(marks_.begin(), marks_.end(), [&](const Mark &m) { return m.name == mark; });
	if (at == marks_.end()) {
		marks_.emplace_back();
		marks_.back().name = mark;
		at = marks_.end() - 1;
	}
	Mark &own = *at;
	// a move's end: its last moved frame, and the frames from it until under a hundredth of what it changed is torn
	if (t.moved) {
		own.moving = true;
		own.since_move = 0;
	} else if (own.since_move >= 0) {
		++own.since_move;
	}
	own.after_move = t.moved ? 0 : own.after_move >= 0 ? own.after_move + 1 : -1;
	const bool rest = t.judged && own.after_move >= REST;
	const bool clean = t.judged && t.share() < 0.01;
	const bool ended = own.moving && !t.moved && own.since_move >= 0 && (clean || !t.judged);
	for (Mark *m : { &own, &all_ }) {
		++m->frames;
		m->moves += t.moved ? 1 : 0;
		if (ended) {
			m->clean_sum += own.since_move;
			++m->cleans;
			m->clean_most = std::max(m->clean_most, own.since_move);
		}
		if (!t.judged) {
			continue;
		}
		++m->judged;
		m->pixels += t.pixels;
		m->covered += t.covered;
		m->changed += t.changed;
		m->ghost += t.ghost;
		m->hole += t.hole;
		m->lagging += t.lagging;
		m->off += t.off;
		m->share_sum += t.share();
		m->jump_sum += t.jump_share();
		m->jump_worst = std::max(m->jump_worst, t.changed > TearLimits{}.few ? t.jump_share() : 0.0);
		m->ghost_worst = std::max(m->ghost_worst, t.ghost);
		m->hole_worst = std::max(m->hole_worst, t.hole);
		m->lagging_worst = std::max(m->lagging_worst, t.lagging);
		m->off_worst = std::max(m->off_worst, t.off);
		if (t.share() > m->share_worst) {
			m->share_worst = t.share();
			m->worst_frame = frame;
		}
		if (const std::string broken = check_O50(t, TearLimits{}); !broken.empty()) {
			if (m->o50++ == 0) {
				m->o50_first = "frame " + std::to_string(frame) + ": " + broken;
			}
			// every clause the frame breaks (check_O50 tells the first alone), and the holes' share where they are one
			const TearLimits l{};
			const double changed = static_cast<double>(t.changed);
			const bool ghost = t.ghost > l.few && static_cast<double>(t.ghost) > l.ghosts * changed;
			const bool hole = t.hole > l.few && static_cast<double>(t.hole) > l.holes * changed;
			const bool share = t.torn() > l.few && t.share() > l.share;
			std::string clauses = std::string(ghost ? "+ghost" : "") + (hole ? "+hole" : "") + (share ? "+share" : "");
			clauses = clauses.empty() ? std::string("share") : clauses.substr(1);
			m->o50_frames.push_back({ frame, clauses, 100.0 * (hole ? static_cast<double>(t.hole) : ghost ? static_cast<double>(t.ghost) : t.share() * changed) / std::max(changed, 1.0) });
		}
		if (rest) {
			++m->rest_frames;
			m->rest_share_sum += t.share();
			if (t.over_changed > 0) {
				++m->rest_over_frames;
				m->rest_over_share_sum += t.over_share();
			}
		}
		if (t.over_changed > 0) {
			++m->over_frames;
			m->over += t.over;
			m->over_changed += t.over_changed;
			m->over_torn += t.over_torn;
			m->over_off += t.over_off;
			m->over_share_sum += t.over_share();
			m->over_jump_sum += t.over_jump_share();
			// (the worst of the frames with enough of it to tell: a handful of places is one row of an edge)
			if (t.over_changed > TearLimits{}.few && t.over_share() > m->over_share_worst) {
				m->over_share_worst = t.over_share();
				m->over_worst_frame = frame;
			}
		}
	}
	if (ended) {
		own.moving = false;
		own.since_move = -1;
	}
}

std::vector<TearMarks::Mark> TearMarks::rows() const {
	std::vector<Mark> rows = marks_;
	rows.push_back(all_);
	rows.back().name = "all";
	for (Mark &m : rows) {
		std::replace(m.name.begin(), m.name.end(), ' ', '_');
	}
	return rows;
}

std::string TearMarks::lines(const std::string &id) const {
	std::string out;
	for (const Mark &m : rows()) {
		const double n = static_cast<double>(std::max<int64_t>(m.judged, 1));
		char line[900];
		std::snprintf(line, sizeof line, "carry %s %s frames %lld (moved in %lld, judged %lld): torn %.1f %% of what a move changed in the mean, %.1f %% at the worst (frame %d); a frame: changed %.0f of %.0f judged, ghost %.1f (most %lld), hole %.1f (most %lld), lagging %.1f (most %lld), off %.1f (most %lld); clean %.1f frames after a move (most %d, %lld moves)\n",
				id.c_str(), m.name.c_str(), static_cast<long long>(m.frames), static_cast<long long>(m.moves), static_cast<long long>(m.judged), 100.0 * m.share_sum / n, 100.0 * m.share_worst, m.worst_frame, static_cast<double>(m.changed) / n,
				static_cast<double>(m.pixels) / n, static_cast<double>(m.ghost) / n, static_cast<long long>(m.ghost_worst), static_cast<double>(m.hole) / n, static_cast<long long>(m.hole_worst), static_cast<double>(m.lagging) / n,
				static_cast<long long>(m.lagging_worst), static_cast<double>(m.off) / n, static_cast<long long>(m.off_worst), m.cleans > 0 ? static_cast<double>(m.clean_sum) / static_cast<double>(m.cleans) : 0.0, m.clean_most,
				static_cast<long long>(m.cleans));
		out += line;
		if (m.over_frames > 0) {
			const double o = static_cast<double>(m.over_frames);
			std::snprintf(line, sizeof line, "carry %s %s: over another body, %lld frames: torn %.1f %% of what a move changed there in the mean, %.1f %% at the worst (frame %d); a frame: changed %.0f of %.0f there, torn %.1f, off %.1f\n",
					id.c_str(), m.name.c_str(), static_cast<long long>(m.over_frames), 100.0 * m.over_share_sum / o, 100.0 * m.over_share_worst, m.over_worst_frame, static_cast<double>(m.over_changed) / o,
					static_cast<double>(m.over) / o, static_cast<double>(m.over_torn) / o, static_cast<double>(m.over_off) / o);
			out += line;
		}
		std::snprintf(line, sizeof line, "carry %s %s: jumps, %.1f %% of what a move changed shown changed in a frame by visibly more than its truth did, in the mean, %.1f %% at the worst (over another body %.1f %%): a picture that catches up at once, in strips\n",
				id.c_str(), m.name.c_str(), 100.0 * m.jump_sum / n, 100.0 * m.jump_worst, m.over_frames > 0 ? 100.0 * m.over_jump_sum / static_cast<double>(m.over_frames) : 0.0);
		out += line;
		if (m.rest_frames > 0) {
			std::snprintf(line, sizeof line, "carry %s %s: at rest (%d frames and more after a move), %lld frames: %.1f %% of what the move changed still nearer an earlier picture than the truth (over another body %.1f %%): what the pass shows apart from the truth where nothing moves\n",
					id.c_str(), m.name.c_str(), REST, static_cast<long long>(m.rest_frames), 100.0 * m.rest_share_sum / static_cast<double>(m.rest_frames),
					m.rest_over_frames > 0 ? 100.0 * m.rest_over_share_sum / static_cast<double>(m.rest_over_frames) : 0.0);
			out += line;
		}
		if (m.o50 > 0) {
			out += "carry " + id + " " + m.name + ": O50 does not hold in " + std::to_string(m.o50) + " frames, the first " + m.o50_first + "\n";
		}
	}
	return out;
}

std::string TearMarks::record(const std::string &id, int step) const {
	std::string record = "{\"format\": \"chem-carry/1\", \"play\": \"" + id + "\", \"step\": " + std::to_string(step) + ", \"marks\": {";
	bool first = true;
	for (const Mark &m : rows()) {
		const double n = static_cast<double>(std::max<int64_t>(m.judged, 1));
		char row[900];
		std::snprintf(row, sizeof row, "%s\"%s\": {\"judged\": %lld, \"share\": %.2f, \"share_worst\": %.2f, \"ghost_most\": %lld, \"hole_most\": %lld, \"lagging_most\": %lld, \"off_most\": %lld, \"clean_most\": %d, \"o50\": %lld, \"over_frames\": %lld, \"over_share\": %.2f, \"over_share_worst\": %.2f, \"rest_frames\": %lld, \"rest_share\": %.2f, \"rest_over_share\": %.2f, \"jump_share\": %.2f, \"jump_share_worst\": %.2f, \"over_jump_share\": %.2f}", first ? "" : ", ",
				m.name.c_str(), static_cast<long long>(m.judged), 100.0 * m.share_sum / n, 100.0 * m.share_worst, static_cast<long long>(m.ghost_worst), static_cast<long long>(m.hole_worst), static_cast<long long>(m.lagging_worst),
				static_cast<long long>(m.off_worst), m.clean_most, static_cast<long long>(m.o50), static_cast<long long>(m.over_frames),
				m.over_frames > 0 ? 100.0 * m.over_share_sum / static_cast<double>(m.over_frames) : 0.0, 100.0 * m.over_share_worst, static_cast<long long>(m.rest_frames),
				m.rest_frames > 0 ? 100.0 * m.rest_share_sum / static_cast<double>(m.rest_frames) : 0.0, m.rest_over_frames > 0 ? 100.0 * m.rest_over_share_sum / static_cast<double>(m.rest_over_frames) : 0.0,
				100.0 * m.jump_sum / n, 100.0 * m.jump_worst, m.over_frames > 0 ? 100.0 * m.over_jump_sum / static_cast<double>(m.over_frames) : 0.0);
		record += row;
		if (m.o50 > 0) { // (Stage 1597) the frames O50 does not hold in, before the row's closing brace
			std::string frames = ", \"o50_frames\": [";
			for (size_t k = 0; k < m.o50_frames.size(); ++k) {
				char one[96];
				std::snprintf(one, sizeof one, "%s[%d, \"%s\", %.2f]", k ? ", " : "", m.o50_frames[k].frame, m.o50_frames[k].clause.c_str(), m.o50_frames[k].percent);
				frames += one;
			}
			record.insert(record.size() - 1, frames + "]");
		}
		first = false;
	}
	return record + "}}\n";
}

} // namespace lab
