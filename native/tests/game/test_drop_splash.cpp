// A drop's splash where it lands (Stage 1186, GAME_SPEC §11 A splash, §18 SM1), as a person watches one drop on the drop
// plumes' bench, frame by frame at 1/60 s: from the frame the liquid takes the drop, a crater of air where it met the
// surface (still water's level, or a stirred liquid's cone where the drop's upright crosses it), as deep as the measured
// law says for that drop, its fall and its liquid; once the crater has closed, a Worthington jet of the drop's liquid; then
// nothing. Drawn by the screen's own pass (no polygon laid over it), and seen there; the hand-overs from the tip through the
// air into the plume as smooth as Stage 1190's (its limits). Every limit was set before a number was read.
#include "drop_bench.hpp"

#include "lab/drops.hpp"

using namespace drop_bench;

namespace {

constexpr double G_CM = 980.665;

// what one frame of the splash is: the screen's note of it and the pass's scene (its crater in the vessel's lie), and how
// much of what is seen it changes
struct Frame {
	int since = 0; // frames since the liquid took the drop
	bool noted = false; // the screen notes a splash for it (Ui::splashes)
	lab::DropSplash s;
	double crater_half_cm = 0.0, crater_depth_cm = 0.0; // as the scene has it
	bool jet_body = false; // a jet's body in the scene
	int crater_px = 0, crater_changed = 0; // pixels inside the crater's outline, and of them those it changes as seen
	int jet_px = 0, jet_changed = 0; // pixels inside the jet's outline, and of them those it changes from the picture before
	float column = 0.0f, surface_at = 0.0f, px_per_cm = 0.0f;
};

// the most any channel of two colours differs
double apart(const Rgb &a, const Rgb &b) {
	return std::max({ std::fabs(a[0] - b[0]), std::fabs(a[1] - b[1]), std::fabs(a[2] - b[2]) });
}

constexpr double SEEN = 0.03; // (a change of 3 % of full scale in a channel: about 8 of 255, seen by a person close)

struct Watch {
	std::vector<Frame> frames;
	std::map<std::pair<int, int>, Rgb> before; // the pass's picture about the surface before the tap was opened
	int wide = 0, high = 0, low = 0;

	explicit Watch(Drip &d) {
		const lab::OpticsScene &s = d.p.ui->optics();
		const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
		wide = static_cast<int>(std::ceil(2.5f * d.drop_px)) + 2;
		high = static_cast<int>(std::ceil(sf.at - 4.0f * d.drop_px));
		low = static_cast<int>(std::ceil(sf.at + 3.0f * d.drop_px));
		for (int y = high; y <= low; ++y) {
			for (int x = d.column - wide; x <= d.column + wide; ++x) {
				before[{ x, y }] = shown(s, x, y);
			}
		}
	}

	void read(Drip &d, int since) {
		Frame f;
		f.since = since;
		const lab::OpticsScene &s = d.p.ui->optics();
		const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
		f.column = static_cast<float>(d.column), f.surface_at = sf.at, f.px_per_cm = sf.px_per_cm;
		for (const lab::DropSplash &n : d.p.ui->splashes()) {
			if (n.into == d.beaker && n.id.rfind(d.burette + "~", 0) == 0) {
				f.noted = true;
				f.s = n;
			}
		}
		if (f.noted) { // (the surface where the splash is, its own column: a stirred cone's slope is steep at its foot)
			f.surface_at = surface(s, d.beaker, f.s.x).at;
		}
		const Box b = box(s, d.beaker);
		const double *lie = &s.shapes_exact[static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4];
		f.crater_half_cm = lie[L::CRATER_LIE];
		f.crater_depth_cm = lie[L::CRATER_LIE + 1];
		f.jet_body = lab::optics_body(s, d.burette + "~jet") >= 0;
		if (f.noted && f.crater_half_cm > 0.0) {
			// the crater seen: each pixel inside its outline (a half ellipse under where the drop met the surface) against the
			// same scene with no crater, as the pass draws both
			lab::OpticsScene without = s;
			for (std::vector<double> *v : { &without.shapes_exact, &without.lies }) {
				if (v->size() >= static_cast<size_t>(b.body + 1) * L::SHAPE_BLOCK * 4) {
					std::fill_n(v->begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4 + L::CRATER_LIE), 4, 0.0);
				}
			}
			if (without.shapes.size() >= static_cast<size_t>(b.body + 1) * L::SHAPE_BLOCK * 4) {
				std::fill_n(without.shapes.begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(b.body) * L::SHAPE_BLOCK * 4 + L::CRATER_LIE), 4, 0.0f);
			}
			const float half = static_cast<float>(f.crater_half_cm) * sf.px_per_cm, depth = static_cast<float>(f.crater_depth_cm) * sf.px_per_cm;
			for (int y = static_cast<int>(std::floor(f.s.y)); y <= static_cast<int>(std::ceil(f.s.y + depth)); ++y) {
				for (int x = static_cast<int>(std::floor(f.s.x - half)); x <= static_cast<int>(std::ceil(f.s.x + half)); ++x) {
					const float q = (static_cast<float>(x) + 0.5f - f.s.x) / half, v = (static_cast<float>(y) + 0.5f - f.s.y) / depth;
					if (v < 0.0f || q * q + v * v > 1.0f) {
						continue;
					}
					++f.crater_px;
					f.crater_changed += apart(shown(s, x, y), shown(without, x, y)) > SEEN ? 1 : 0;
				}
			}
		}
		if (f.noted && f.s.jet > 0.0f) {
			// the jet seen: each pixel inside its outline (an ellipse standing on where the drop met the surface) against the
			// picture before the tap was opened (nothing over the surface there but air and the glass behind)
			const float a = std::max(f.s.jet_half, 0.5f), c = 0.5f * f.s.jet, middle = f.s.y - c;
			for (int y = static_cast<int>(std::floor(middle - c)); y <= static_cast<int>(std::ceil(middle + c)); ++y) {
				for (int x = static_cast<int>(std::floor(f.s.x - a)); x <= static_cast<int>(std::ceil(f.s.x + a)); ++x) {
					const float q = (static_cast<float>(x) + 0.5f - f.s.x) / a, v = (static_cast<float>(y) + 0.5f - middle) / c;
					const auto then = before.find({ x, y });
					if (q * q + v * v > 1.0f || then == before.end() || static_cast<float>(y) + 0.5f > f.s.y - 1.0f) {
						continue;
					}
					++f.jet_px;
					f.jet_changed += apart(shown(s, x, y), then->second) > SEEN ? 1 : 0;
				}
			}
		}
		frames.push_back(f);
	}
};

// the measured law's greatest crater depth and jet height for this drop, fallen as far as the screen shows (cm)
struct Law {
	double depth = 0.0, jet = 0.0;
};
Law law_for(Drip &d) {
	const lab::OpticsScene &s = d.p.ui->optics();
	const Surface sf = surface(s, d.beaker, static_cast<float>(d.column));
	const double across = 2.0 * std::cbrt(0.75 * d.p.item(d.burette).drop_ml / 3.14159265358979);
	const double fall = std::max(static_cast<double>(sf.at - d.tip) / static_cast<double>(sf.px_per_cm) - across, 0.0);
	const double u = std::sqrt(2.0 * G_CM * fall);
	Law out;
	for (double age = 0.0; age < 1.0; age += 2.0e-4) {
		const lab::drops::Splash at = lab::drops::splash(across, u, d.p.item(d.burette).capillary_cm, age);
		out.depth = std::max(out.depth, at.depth);
		out.jet = std::max(out.jet, at.jet);
		if (at.over) {
			break;
		}
	}
	MESSAGE("  the law for this drop: " << across * 10.0 << " mm fallen " << fall << " cm at " << u / 100.0 << " m/s: crater " << out.depth * 10.0 << " mm deep, jet " << out.jet * 10.0 << " mm");
	return out;
}

void report(const Watch &w) {
	for (const Frame &f : w.frames) {
		MESSAGE("  frame " << f.since << ": noted " << f.noted << " age " << f.s.age_s * 1000.0 << " ms at (" << f.s.x << ", " << f.s.y << ") (column " << f.column << ", surface " << f.surface_at << "); crater " << f.s.depth << " px deep " << 2.0f * f.s.half
				    << " wide (scene " << f.crater_depth_cm * 10.0 << " x " << 2.0 * f.crater_half_cm * 10.0 << " mm), changed " << f.crater_changed << " of " << f.crater_px << "; jet " << f.s.jet << " px (body " << f.jet_body << "), changed " << f.jet_changed << " of " << f.jet_px);
	}
}

// what every splash holds to (limits set before any number was read)
void held(const Watch &w, const Law &law, bool clear) {
	REQUIRE(w.frames.size() > 12);
	const Frame &first = w.frames.front();
	// from the frame the liquid takes the drop: its crater, in the pass's scene, where the drop met the surface
	CHECK(first.noted);
	CHECK(first.crater_half_cm > 0.0);
	CHECK(first.crater_depth_cm > 0.0);
	CHECK(first.s.age_s <= 1.0 / 60.0 + 1.0e-9);
	CHECK(std::fabs(first.s.x - (first.column + 0.5f)) <= 1.0f);
	CHECK(std::fabs(first.s.y - first.surface_at) <= 1.0f);
	// as deep as the measured law says for this drop and fall (its frames sample it: within a fifth, or a pixel)
	double deepest = 0.0, jet = 0.0;
	int deepest_at = -1, jet_at = -1, last_noted = -1;
	for (const Frame &f : w.frames) {
		if (f.noted) {
			last_noted = f.since;
			if (f.crater_depth_cm > deepest) {
				deepest = f.crater_depth_cm, deepest_at = f.since;
			}
			if (f.s.jet > jet) {
				jet = f.s.jet, jet_at = f.since;
			}
			// the screen's note is the scene's crater
			CHECK(std::fabs(f.s.depth - static_cast<float>(f.crater_depth_cm) * f.px_per_cm) <= 0.5f);
			CHECK(f.jet_body == (f.s.jet > 0.0f));
		} else {
			CHECK(!(f.crater_half_cm > 0.0)); // (nothing left of it in the scene)
			CHECK(!f.jet_body);
		}
	}
	const double px = 1.0 / static_cast<double>(first.px_per_cm);
	CHECK(deepest >= std::min(0.8 * law.depth, law.depth - px));
	CHECK(deepest <= std::max(1.2 * law.depth, law.depth + px));
	// SM1: it opens and closes once (no frame where the crater is gone between two where it is); its jet only once it
	// has closed, up and down once; and at its last frame drawn nothing much is left (no more than a fifth of its most,
	// or a pixel), and nothing after
	bool gone = false;
	for (const Frame &f : w.frames) {
		if (gone) {
			CHECK(!(f.crater_depth_cm > 0.0));
		}
		gone = gone || (f.since > deepest_at && !(f.crater_depth_cm > 0.0));
		if (f.noted && f.s.jet > 0.0f) {
			CHECK(!(f.crater_depth_cm > 0.0));
		}
	}
	REQUIRE(last_noted >= 0);
	const Frame &end = w.frames[static_cast<size_t>(last_noted)];
	CHECK(end.s.depth <= std::max(1.0f, 0.2f * static_cast<float>(deepest) * end.px_per_cm));
	CHECK(end.s.jet <= std::max(1.0f, 0.2f * static_cast<float>(jet)));
	CHECK(last_noted < static_cast<int>(w.frames.size()) - 1);
	if (law.jet * static_cast<double>(first.px_per_cm) >= 2.0) { // (a jet of two pixels or more: drawn, and as high as the law's)
		CHECK(jet_at > 0);
		CHECK(static_cast<double>(jet) >= std::min(0.6 * law.jet, law.jet - px) * static_cast<double>(first.px_per_cm));
		CHECK(static_cast<double>(jet) <= std::max(1.2 * law.jet, law.jet + px) * static_cast<double>(first.px_per_cm));
	}
	// seen: at its deepest the crater changes over a third of the pixels inside it; the jet, where it stands, half of its
	// (a clear drop's jet bends what is behind it, which changes less where little is behind: a third)
	REQUIRE(deepest_at >= 0);
	const Frame &deep = w.frames[static_cast<size_t>(deepest_at)];
	CHECK(deep.crater_px > 4);
	CHECK(deep.crater_changed * 3 >= deep.crater_px);
	if (jet_at >= 0 && w.frames[static_cast<size_t>(jet_at)].jet_px > 4) {
		const Frame &up = w.frames[static_cast<size_t>(jet_at)];
		CHECK(up.jet_changed * (clear ? 3 : 2) >= up.jet_px);
	}
}

void watch(const char *from, const char *into, bool stirred, bool clear, const char *shots, const char *what) {
	Drip d(from, into, stirred);
	Watch w(d);
	Law law;
	bool lawful = false;
	const Handovers h = follow(d, shots, 24, false, {}, [&](Drip &at, int since) {
		if (!lawful) { // (the drop's size as its tip makes it, read while it is open: a shut burette tells none)
			law = law_for(at);
			lawful = true;
		}
		w.read(at, since);
	});
	REQUIRE(law.depth > 0.0);
	report(h, what);
	report(w);
	held(w, law, clear);
	// the hand-overs from the tip through the air into the plume, as smooth as Stage 1190's
	drop_bench::held(h);
	if (stirred) {
		CHECK(h.surface_at - h.level > 3.0f); // (a cone it met)
	}
}

} // namespace

TEST_CASE("drop splash, person-paced: a copper sulfate drop into still water opens a crater where it meets the surface from the frame it lands, as deep as the measured law, then a jet, then nothing (Stage 1186)") {
	watch("burette_cu_weak", "still", false, false, "splash_still", "0.2 M copper sulfate into still water");
}

TEST_CASE("drop splash, person-paced: over stirred water the crater opens where the drop meets the stir's cone (Stage 1186)") {
	watch("burette_cu_strong", "stirred", true, false, "splash_stirred", "1 M copper sulfate into stirred water");
}

TEST_CASE("drop splash, person-paced: a clear drop, ethanol into water, opens a crater seen by what it bends (Stage 1186)") {
	watch("burette_ethanol", "for_ethanol", false, true, "splash_clear", "ethanol into water");
}
