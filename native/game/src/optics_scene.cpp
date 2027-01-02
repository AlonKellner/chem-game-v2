// The renderer's table, from the state (GAME_SPEC §12).
#include "lab/optics_scene.hpp"
#include "lab/coat.hpp"
#include "lab/shimmer.hpp"
#include "lab/bubbles.hpp"
#include "lab/balloon.hpp"
#include "lab/glassware.hpp"

#include "chem/math.hpp"
#include "chem/optics.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "lab/colour.hpp"
#include "lab/contents.hpp"
#include "lab/flocs.hpp"
#include "lab/mie.hpp"
#include "lab/optics_trace.hpp"
#include "lab/tables.hpp"
#include "lab/walls.hpp"

#include <optional>
#include <algorithm>
#include <atomic>
#include <array>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <unordered_map>

namespace lab {

namespace {

// a vessel's wall as rings (Stage 53: lab/walls.hpp), cut once for each shape (Stage 570: walls::rings_kept)
const std::vector<lab::walls::Ring> &rings_cut(const lab::glass::Vessel *made) {
	static const std::vector<lab::walls::Ring> none;
	return made != nullptr ? lab::walls::rings_kept(*made) : none;
}

// A revision names what it is of across every scene (Stage 47): a host that shows one scene and then another (the
// lab, then the prism) uploads what changed by its revision, and two scenes' counts from 0 would name different
// tables alike.
uint64_t next_revision() {
	static std::atomic<uint64_t> last{ 0 };
	return ++last;
}

using namespace optics_layout;
constexpr double FIRST_NM_D = chem::optics::FIRST_NM;
using chem::optics::Kind;
using chem::optics::Spectrum;

constexpr double PI = 3.14159265358979323846;
constexpr double LN10 = 2.302585092994046;
constexpr double REPOSE = 0.7; // a heap's slope: tan 35 degrees, a dry powder's angle of repose
constexpr double PACKING = 0.5; // how much of a heap is solid
constexpr double FOAM_BUBBLE_CM = 0.05; // (Stage 881) a foam's bubbles' radius, cm: a millimetre across (a design: opaque in a few millimetres whatever it is)
constexpr double FOAM_WIDE_PX = 1.0e6; // (Stage 881) a foam's plume's half width: past every pixel
// (Stage 316, zone settling) how much bulkier than a heap of grains what lies in it is: a sludge of flocs, at its own share
// (ItemView::bed_share), packing as it drains; to a thousandth in its log, so a sludge packing by a hair keeps its pixels
double bulky(const lab::ItemView &v) {
	// (Stage 554: one whose pores fill, to a 32,768th: its white top stands against the room, where a thousandth of a tube's
	// is an eighth of a pixel, seen)
	const double parts = v.bed_share > PACKING ? 32768.0 : 1000.0;
	return v.bed_share > 0.0 && v.bed_share != PACKING ? std::exp(std::round(parts * std::log(PACKING / v.bed_share)) / parts) : 1.0;
}
// (Stage 316, the sixth look) the steepest what lies in it stands: a dry powder's angle of repose; a sludge of flocs none,
// level across the floor, as it settled (rained onto the whole floor, and flowing: Kynch's bed, its top the bed's front,
// the cloud resting on it). The lab's pour reads its solids as a heap's, as it reads their bulk (GAME_SPEC §20)
double slope_of(const lab::ItemView &v) {
	return bulky(v) > 1.0 ? 0.0 : REPOSE * v.heaps(); // (Stage 554: a bed whose pores filled, level)
}
// (Stage 490) what lies at rest of its solids (mL), the bulk it makes and the pores in that bulk
struct Bed {
	double resting = 0.0, bulk = 0.0, pores = 0.0;
};
Bed bed_of(const lab::ItemView &v) {
	Bed b;
	b.resting = (v.off_ml > 0.0 ? v.sediment_ml() : (1.0 - std::min(std::max(v.suspended, 0.0), 1.0)) * v.solid_ml) + v.going_ml;
	b.bulk = b.resting * bulky(v) / PACKING;
	b.pores = b.bulk - b.resting;
	return b;
}
// (Stage 1753, SM1) the share of its bed its liquid wets: the bulk under the level its liquid fills the pores to, as the bed is
// drawn (Stage 490), all of it once they are full or in a block (Stage 554). Its liquid as drawn (Stage 1746: what arrives
// comes over 0.3 s), so a heap darkens as its liquid comes and a trace on it wets a trace of it; to a 128th, so a liquid
// warming by a hair keeps its pixels
double wet_share(const lab::ItemView &v, double liquid_ml, bool to_128th = true) {
	if (v.block) {
		return 1.0;
	}
	if (!(liquid_ml > 0.0)) {
		return 0.0;
	}
	const Bed b = bed_of(v);
	const double share = b.pores > 0.0 ? std::min(liquid_ml / b.pores, 1.0) : 1.0;
	return to_128th ? std::ceil(128.0 * share) / 128.0 : share;
}
// (and as drawn: the screen's, while what comes eases it in, ItemView::wet)
double wet_share(const lab::ItemView &v) {
	return v.wet >= 0.0 && !v.block ? std::min(v.wet, 1.0) : wet_share(v, v.liquid_ml);
}
constexpr float HEAP_HELD_PX = 1.0f / 64.0f; // (Stage 431) a heap's move under which it is drawn as it was
constexpr double SURFACE_HELD_PX = 1.0 / 32.0; // (Stage 518) how far a carried vessel's surface may be drawn from where it was in it
constexpr double MOVED_BESIDE = 3.0; // (Stage 518) a body's rectangle's margin, pixels: a ray meets it up to two beside it
constexpr float SLUDGE_FOOT_PX = 65536.0f; // (Stage 316) a level sludge's foot: its height over it falls by a 65,536th of itself a pixel
constexpr double EXTINCTION_EFFICIENCY = 2.0; // of a particle much larger than the wavelength
constexpr double GREY = 0.5; // the reflectance of a solid with no spectrum
// (Stage 490) a bed is seen through unless what it turns aside within a millimetre is past e^-16, in its liquid and in air.
// Its transport scattering a cm in each as one number (a vessel's MORE y): 1 + wet + 4096 dry, each a code of 1 to 4000
// from BED_LEAST a cm in steps of BED_STEP in its log, 4000 opaque; 0: opaque in both (a sediment, as before). Exact in a
// float (under 2^24); the per-pixel source reads it back (bed_depth)
constexpr double BED_SEEN_CM = 0.1, BED_OPAQUE = 16.0, BED_LEAST = 1e-4, BED_STEP = 0.0035;
// (Stage 891, GAME_SPEC §11 A thin sediment covers by its depth) an opaque sediment lying level over its floor covers the
// share of it its grains' shadows do: 1 - e^-(phi S/V h), S/V its grains' shadows over their volume, h its depth; all of it
// past BED_OPAQUE (a thick one as before, bit for bit). Its share uncovered in lie 19's fraction (1 + COVER_SPAN of it,
// the pass's and the truth's `covers`), to a COVER_STEPS-th (a growing film retraced by steps, not at every frame)
constexpr double COVER_SPAN = 0.49, COVER_STEPS = 1024.0;
// (Stage 1962, GAME_SPEC §12.3, SM1) the share of its liquid's refraction a film over an upright vessel's floor bends by, as a
// falling drop's (OpticsBody::bends): none thinner than the longest wavelength seen, which no ray turns in, all of it from ten
// of them; to a 64th, so a film drying slowly keeps its pixels between. Its surface's two sides met the glass in one frame else
constexpr double FILM_NONE_CM = 0.78e-4, FILM_WHOLE_CM = 7.8e-4;
double film_share(double deep) {
	const double u = std::clamp((deep - FILM_NONE_CM) / (FILM_WHOLE_CM - FILM_NONE_CM), 0.0, 1.0);
	return std::round(64.0 * u * u * (3.0 - 2.0 * u)) / 64.0;
}
double bed_code(double wet_cm, double dry_cm) {
	const auto code = [](double per_cm) {
		return per_cm * BED_SEEN_CM >= BED_OPAQUE ? 4000.0 : std::min(std::max(std::round(std::log(std::max(per_cm, BED_LEAST) / BED_LEAST) / BED_STEP) + 1.0, 1.0), 3999.0);
	};
	const double wet = code(wet_cm), dry = code(dry_cm);
	return wet >= 4000.0 && dry >= 4000.0 ? 0.0 : 1.0 + wet + 4096.0 * dry;
}

// the numbers of a body's lie that say where its liquid's surface is, all lengths (cm): its level, its vortex, its shape
constexpr int SURFACE_PARTS[] = { 15, 16, 17, 18, 20, 21, SURFACE_LIE + 1, SURFACE_LIE + 2, SURFACE_LIE + 4, SURFACE_LIE + 5, SURFACE_LIE + 6, SURFACE_LIE + 7, SURFACE_LIE + 8, SURFACE_LIE + 9, SURFACE_LIE + 10, SURFACE_LIE + 11 };
// (Stage 568) how far from there it may be drawn, pixels: what is stirred by more, its vortex hanging over many rows (both of them one)
double surface_held(const double *was, const double *now) {
	return was[16] > 0.0 && now[16] > 0.0 ? OPTICS_VORTEX_HELD_PX : OPTICS_SURFACE_HELD_PX;
}
// (Stage 536) and those that say where its sediment is (cm: its level, its pile), and where its bed is drawn (its table's
// numbers, pixels: its top, its foot's radius, what lies level under it)
constexpr int BED_LIE = 22, BED_LIE_END = 28;
constexpr int BED_PARTS[] = { FORM * 4 + 3, MORE * 4 + 2, MORE * 4 + 3 };
// Whether what else a set's BANDS_ROW holds, past its `bands`, is the same: (Stage 568) what is held up by height apart, where either
// draws it where it was (held_up_stands's)
bool beside_alike(const float *was, const float *now, int bands) {
	if (was[HELD_FLOOR] == 0.0f && now[HELD_FLOOR] == 0.0f) {
		return std::equal(was + 1 + BAND_STRIDE * bands, was + ROW, now + 1 + BAND_STRIDE * bands);
	}
	return std::equal(was + 1 + BAND_STRIDE * bands, was + HELD_FLOOR, now + 1 + BAND_STRIDE * bands) && std::equal(was + HELD_AT + HELD_SAMPLES, was + ROW, now + HELD_AT + HELD_SAMPLES);
}

// (Stage 568) What a vessel holds up at a row of the screen, 1/cm (the per-pixel source's held_at times its haze): `body` its
// vec4s, `table` its set's BANDS_ROW
double held_haze(const float *body, const float *table, double row) {
	const double per_row = static_cast<double>(body[FLOCS_DRAWN * 4 + 3]), haze = static_cast<double>(body[MORE * 4]);
	if (!(per_row > 0.0)) {
		return haze;
	}
	const double h = std::clamp(table[HELD_FLOOR] != 0.0f ? (static_cast<double>(table[HELD_FLOOR]) - row) * per_row - 0.5 : HELD_SAMPLES - 0.5 - (row - static_cast<double>(body[FORM * 4 + 2])) * per_row, 0.0, HELD_SAMPLES - 1.0);
	const int j = std::min(static_cast<int>(h), HELD_SAMPLES - 2);
	const double a = static_cast<double>(table[HELD_AT + j]), b = static_cast<double>(table[HELD_AT + j + 1]);
	return haze * (a + (b - a) * (h - j));
}
// whether one haze would be seen no different from another across a body: a colour's limit
bool haze_alike(double x, double y, double across_cm, double most = OPTICS_COLOUR_HELD) {
	return std::abs(x - y) * across_cm * std::exp(-std::min(x, y) * across_cm / 3.0) <= most;
}

// (Stage 553) Whether a column's bands as they are now would be seen no different from those drawn: the same bands (their
// sets, their edges and their middles, to the bit, and what else the row holds), each one's shares of the differences to
// its neighbours' (Stage 455) moved by no more than moves its colour as seen_alike has it; its index's shares (Stage 537) by no
// more than turns a ray through the column by `index_most`, across as much of the width as it stays in the gradient for
// (`fronts` times that where it does not stay for the width: Stage 564).
bool bands_alike(const float *was, const float *now, const std::vector<float> &rows, double across_cm, double index_most, double most, double fronts = 1.0) {
	const int bands = static_cast<int>(now[0]);
	if (was[0] != now[0] || bands < 1 || bands > MAX_BANDS || !beside_alike(was, now, bands)) {
		return false;
	}
	const auto set_at = [&](int k) { return static_cast<size_t>(now[1 + BAND_STRIDE * k]) * static_cast<size_t>(ROWS_PER_SET * ROW); };
	for (int k = 0; k < bands; ++k) {
		const float *a = was + 1 + BAND_STRIDE * k, *b = now + 1 + BAND_STRIDE * k;
		if (!std::equal(a, a + 4, b)) {
			return false;
		}
		for (int j = 4; j < BAND_STRIDE; ++j) {
			double moved = std::abs(static_cast<double>(b[j]) - static_cast<double>(a[j]));
			if (moved == 0.0) {
				continue;
			}
			if (j < BAND_INDEX_RUNS && (a[j] < 0.0f || b[j] < 0.0f)) {
				// (Stage 955) a front's scale (below 0): what its share moves at any height, 0.5 erfc(x / l) moving by at most a
				// quarter of l's change by its own; a front come or gone is no likeness
				if (!(a[j] < 0.0f && b[j] < 0.0f)) {
					return false;
				}
				moved = 0.25 * moved / std::max(std::abs(static_cast<double>(a[j])), std::abs(static_cast<double>(b[j])));
			}
			const int other = j % 2 == 0 ? k - 1 : k + 1; // (its run down, its run up)
			const size_t row = static_cast<size_t>((j < BAND_INDEX_RUNS ? LIQUID_ROW : LIQUID_INDEX_ROW) * ROW), all = static_cast<size_t>(ROWS_PER_SET * ROW);
			if (other < 0 || other >= bands || set_at(k) + all > rows.size() || set_at(other) + all > rows.size()) {
				return false;
			}
			const float *its = &rows[set_at(k) + row], *next = &rows[set_at(other) + row];
			const double gap_cm = std::abs(static_cast<double>(now[1 + BAND_STRIDE * other + 3]) - static_cast<double>(b[3]));
			for (int i = 0; i < ROW; ++i) {
				const double steep = std::abs(static_cast<double>(next[i]) - static_cast<double>(its[i])), apart = moved * steep;
				// (Stage 564) no ray stays in a steep gradient for the column's width: one in level at its edge is bent out of its
				// other side after gap sqrt(2 n / dn) (a front 0.3 mm deep: 6 mm of a beaker's 87)
				const double through_cm = std::min(across_cm, gap_cm * std::sqrt(2.8 / std::max(steep, 1.0e-12)));
				if (j < BAND_INDEX_RUNS ? !(apart * across_cm * std::exp(-static_cast<double>(std::min(its[i], next[i])) * across_cm / 3.0) <= most) : !(apart * through_cm <= index_most * gap_cm * (through_cm < across_cm ? fronts : 1.0))) {
					return false;
				}
			}
		}
	}
	return true;
}

// (Stage 553) Whether a body's steam (its vec4 6: extinction at its floor b.x, gone b.y cm up by (1 - z / b.y)^b.z) would be seen
// no different from that drawn, its end alone having moved: at no height across the body does the light through it, weighed
// by its cube root as seen_alike's, move by more
bool steam_alike(const float *was, const float *now, double across_cm, double most = OPTICS_COLOUR_HELD) {
	if (was[1] == now[1]) {
		return true;
	}
	if (was[0] != now[0] || was[2] != now[2] || was[3] != now[3] || !(was[1] > 0.0f) || !(now[1] > 0.0f)) {
		return false;
	}
	constexpr int HEIGHTS = 64;
	const double far = static_cast<double>(std::max(was[1], now[1]));
	const auto at = [&](const float *b, double z) { return z < static_cast<double>(b[1]) ? static_cast<double>(b[0]) * std::pow(1.0 - z / static_cast<double>(b[1]), static_cast<double>(b[2])) : 0.0; };
	for (int k = 1; k < HEIGHTS; ++k) {
		const double z = far * k / HEIGHTS, a = at(was, z), c = at(now, z);
		if (!(std::abs(a - c) * across_cm * std::exp(-std::min(a, c) * across_cm / 3.0) <= most)) {
			return false;
		}
	}
	return true;
}

// (Stage 564) Whether the liquids of two layers (a set's rows each, `row` numbers a row) are within a step of what they are
// rounded to: their absorption within BAND_NEAR of itself (a concentration is told to 0.2 %), their index by no more than its
// own step; every other row the same.
bool bands_near(const float *a, const float *b, int row) {
	constexpr float BAND_NEAR = 2.5e-3f, INDEX_NEAR = 5e-5f;
	for (int i = 0; i < ROWS_PER_SET * row; ++i) {
		if (a[i] == b[i]) {
			continue;
		}
		const float most = i / row == LIQUID_ROW ? BAND_NEAR * std::max(a[i], b[i]) : i / row == LIQUID_INDEX_ROW ? INDEX_NEAR : 0.0f;
		if (!(std::abs(a[i] - b[i]) <= most)) {
			return false;
		}
	}
	return true;
}

// (Stage 496) Whether a set's rows as they are now would be seen no different from those drawn: what absorbs (its liquid's
// and its gas's extinction, 1/cm) over the body's width, a solid's reflectance as it is; every other row (its indices, its
// glass, its glow, its bands) the same to the bit. The change of light weighed by its cube root, as lightness is: what
// hardly any light gets through may move by more. (Stage 537) Its liquid's index by no more than `index_most`.
// (Stage 553) Its bands by bands_alike, `now_rows` every set's as they are now.
bool seen_alike(const float *was, const float *now, const std::vector<float> &now_rows, double across_cm, double index_most, double most = OPTICS_COLOUR_HELD, double fronts = 1.0) {
	for (int row = 0; row < TEMPS_ROW; ++row) {
		const float *a = was + row * ROW, *b = now + row * ROW;
		if (std::equal(a, a + ROW, b)) {
			continue;
		}
		if (row == BANDS_ROW) {
			if (a[0] == 0.0f && b[0] == 0.0f && (a[HELD_FLOOR] != 0.0f || b[HELD_FLOOR] != 0.0f) && beside_alike(a, b, 0)) {
				continue; // (Stage 568: no bands; what is held up, held_up_stands's)
			}
			if (!bands_alike(a, b, now_rows, across_cm, index_most, most, fronts)) {
				return false;
			}
			continue;
		}
		if (row == LIQUID_INDEX_ROW) {
			for (int i = 0; i < ROW; ++i) {
				if (!(std::abs(static_cast<double>(b[i]) - static_cast<double>(a[i])) <= index_most)) {
					return false;
				}
			}
			continue;
		}
		if (row != LIQUID_ROW && row != GAS_ROW && row != SOLID_ROW) {
			return false;
		}
		for (int i = 0; i < ROW; ++i) {
			const double x = a[i], y = b[i], moved = std::abs(y - x);
			if (moved == 0.0) {
				continue;
			}
			// (the light's share that moves, dT / T = moved * across, times the cube root of what gets through)
			const double light = row == SOLID_ROW ? moved / std::cbrt(std::max(std::min(x, y), 1e-6) * std::max(std::min(x, y), 1e-6)) : moved * across_cm * std::exp(-std::min(x, y) * across_cm / 3.0);
			if (!(light <= most)) {
				return false;
			}
		}
	}
	return true;
}

// (Stage 564) Whether a set's way of bending light as it is now stands within the hold of that drawn, whatever its colours did:
// its liquid's index by `index_most`, its glass's and its k to the bit; its bands the same ones where they were, each one's
// index running on into its neighbours' by shares that turn a ray by no more.
bool bends_alike(const float *was, const float *now, const std::vector<float> &now_rows, double across_cm, double index_most, double fronts) {
	for (const int row : { WALL_INDEX_ROW, LIQUID_K_ROW }) {
		if (!std::equal(was + row * ROW, was + (row + 1) * ROW, now + row * ROW)) {
			return false;
		}
	}
	for (int i = LIQUID_INDEX_ROW * ROW; i < (LIQUID_INDEX_ROW + 1) * ROW; ++i) {
		if (!(std::abs(static_cast<double>(now[i]) - static_cast<double>(was[i])) <= index_most)) {
			return false;
		}
	}
	const float *a = was + BANDS_ROW * ROW, *b = now + BANDS_ROW * ROW;
	if (a[0] == 0.0f && b[0] == 0.0f) {
		return true; // (no bands)
	}
	std::vector<float> runs(b, b + ROW); // (its colours' runs and the row's other tenants as they are drawn: asked of by seen_alike)
	const int bands = static_cast<int>(b[0]);
	if (a[0] != b[0] || bands < 1 || bands > MAX_BANDS) {
		return false;
	}
	for (int k = 0; k < bands; ++k) {
		std::copy_n(a + 1 + BAND_STRIDE * k + 4, BAND_INDEX_RUNS - 4, runs.begin() + 1 + BAND_STRIDE * k + 4);
	}
	std::copy(a + 1 + BAND_STRIDE * bands, a + ROW, runs.begin() + 1 + BAND_STRIDE * bands);
	return bands_alike(a, runs.data(), now_rows, across_cm, index_most, 0.0, fronts);
}

// (Stage 1818) how wide a vessel is to be a wide one (cm): a tube's or a jar's crossings and changes are kept apart from a
// bath's or a beaker's (Traced.span). Any width holds (which range a crossing is in, its body's change is held against the
// same); at this one the lab's test tubes are narrow, and what they stand in wide
constexpr double WIDE_CM = 4.0;

// (Stage 1818) a range of rows in one float, as the pass's span_pack
double packed_rows(double lo, double hi) {
	if (hi < lo) {
		return -1.0;
	}
	const double first = std::clamp(std::floor(lo) + 1024.0, 0.0, 4095.0), last = std::clamp(std::ceil(hi) + 1024.0, 0.0, 4095.0);
	return first * 4096.0 + (4095.0 - last);
}

// (Stage 537) How far a liquid's index may stand from the one drawn: what moves a ray's landing by OPTICS_BENT_HELD_PX at
// the most, its way bent by the change (a ray through a round body's middle half turns by no more than the change itself)
// over twice the body's width, through it and as far behind it. `cm_px`: how much of the room a pixel shows.
double index_held(double across_cm, double cm_px) {
	return across_cm > 0.0 ? OPTICS_BENT_HELD_PX * cm_px / (2.0 * across_cm) : 0.0;
}

// (Stage 568, GAME_SPEC §12.3 "What is held up, drawn where it was") What a vessel holds up by height, drawn as the scene before drew it
// wherever it would be seen no different, from a grid that stands on its floor. Its samples reached from its floor to its
// level: one step of a level had every one of them elsewhere, and a fine ice forming at one height had every pixel that looks
// through its vessel, or past it, coloured again. `body` its vec4s and `table` its set's BANDS_ROW as they are, made over, `exact` its samples; `anew`
// takes the cells of rows it is drawn anew on. `before`: what the scene before drew of it (null: nothing).
constexpr double HELD_ROOM = 1.04; // (how much deeper than its liquid its grid is made, for its level to rise in)
void held_up_stands(const OpticsScene &scene, const OpticsScene::Held *before, float *body, float *table, const std::array<float, HELD_SAMPLES> &exact, double across_cm, std::array<uint32_t, 4> &anew) {
	const double level = static_cast<double>(body[FORM * 4 + 2]), floor_row = level + HELD_SAMPLES / static_cast<double>(body[FLOCS_DRAWN * 4 + 3]);
	std::vector<float> is_table(table, table + ROW);
	std::copy(exact.begin(), exact.end(), is_table.begin() + HELD_AT); // (not the table's, to 3 %: each step of those is seen)
	const std::array<float, BODY_VECS * 4> is_body = [&] {
		std::array<float, BODY_VECS * 4> out{};
		std::copy_n(body, BODY_VECS * 4, out.begin());
		return out;
	}();
	const float *was = nullptr, *was_table = nullptr;
	if (before != nullptr && !before->sets.empty()) {
		const size_t from = static_cast<size_t>(HEADER_VECS + before->body * BODY_VECS) * 4, rows_from = static_cast<size_t>((before->sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW);
		if (from + BODY_VECS * 4 <= scene.table.size() && rows_from + ROW <= scene.rows.size()) {
			was = &scene.table[from];
			was_table = &scene.rows[rows_from];
		}
	}
	// (the same grid: its vessel where it was, and deep enough for its liquid, and not much deeper)
	const bool stands = was != nullptr && was_table[HELD_FLOOR] != 0.0f && std::abs(static_cast<double>(was_table[HELD_FLOOR]) - floor_row) < 0.01 && was[FORM * 4 + 1] == body[FORM * 4 + 1] && std::equal(was, was + 4, body) &&
			was[MORE * 4] > 0.0f && was[FLOCS_DRAWN * 4] == 0.0f && HELD_SAMPLES / static_cast<double>(was[FLOCS_DRAWN * 4 + 3]) >= floor_row - level && HELD_SAMPLES / static_cast<double>(was[FLOCS_DRAWN * 4 + 3]) <= 1.25 * (floor_row - level);
	const double foot = stands ? static_cast<double>(was_table[HELD_FLOOR]) : floor_row, per_row = stands ? static_cast<double>(was[FLOCS_DRAWN * 4 + 3]) : HELD_SAMPLES / (HELD_ROOM * (floor_row - level));
	body[FLOCS_DRAWN * 4 + 3] = static_cast<float>(per_row);
	if (stands) {
		body[MORE * 4] = was[MORE * 4];
	}
	table[HELD_FLOOR] = static_cast<float>(foot);
	const double unit = static_cast<double>(body[MORE * 4]);
	for (int k = 0; k < HELD_SAMPLES; ++k) {
		const double row = foot - (k + 0.5) / per_row, is = held_haze(is_body.data(), is_table.data(), row);
		if (stands && haze_alike(unit * static_cast<double>(was_table[HELD_AT + k]), is, across_cm)) {
			table[HELD_AT + k] = was_table[HELD_AT + k];
			continue;
		}
		table[HELD_AT + k] = unit > 0.0 ? static_cast<float>(is / unit) : 0.0f;
		if (stands) { // (between its neighbours' middles; the lowest to the floor and under it, the highest to the level and over it)
			const double from = k + 1 == HELD_SAMPLES ? -1.0e30 : foot - (k + 1.5) / per_row, to = k == 0 ? 1.0e30 : foot - (k - 0.5) / per_row;
			const auto cell = [](double y) { return static_cast<int>(std::floor(std::clamp((y + TINT_FROM) / TINT_CELL, 0.0, 95.0))); };
			for (int c = cell(from - 2.0); c <= cell(to + 2.0); ++c) {
				anew[static_cast<size_t>(c / 24)] |= 1u << (c % 24);
			}
		}
	}
	if (!stands) {
		anew.fill((1u << 24) - 1u);
	}
}

// a small whole number for a text or a body's contents: equal when they are, and exact as a float
float tag(uint64_t h) {
	return static_cast<float>(1 + (h % ((1u << 20) - 1)));
}
uint64_t fnv_made(const void *data, size_t size, uint64_t h) {
	const auto *b = static_cast<const unsigned char *>(data);
	for (size_t i = 0; i < size; ++i) {
		h = (h ^ b[i]) * 1099511628211ull;
	}
	return h;
}
// (Stage 412) A long run (a set's rows: 16 KB, and 12 KB of its long-wave's) is hashed eight bytes at a time in four
// lanes (xxHash64's round and mix, from the hash it goes on from), not a byte at a time: FNV's every byte waits on the
// last byte's multiply. Composing activity series' waiting scene, where a tube's rows change at every step, spent 29 % of
// its time hashing them (Stage 312's store of the bytes each hash was made of, compared and copied, helps only where
// they stand still: hashing now costs about what comparing them did). A hash here is asked only to be equal where its
// bytes are (a tag, GAME_SPEC §12.2): another number for a run, the same scene. Words are read in the machine's order:
// little-endian on every target (Arm, x86-64, WebAssembly), so a run's hash is the same on each.
constexpr size_t FNV_RUN_LEAST = 1024; // bytes
uint64_t run_hash(const unsigned char *b, size_t size, uint64_t h) {
	constexpr uint64_t P1 = 0x9e3779b185ebca87ull, P2 = 0xc2b2ae3d27d4eb4full, P3 = 0x165667b19e3779f9ull, P4 = 0x85ebca77c2b2ae63ull, P5 = 0x27d4eb2f165667c5ull;
	const auto rotl = [](uint64_t x, int r) { return (x << r) | (x >> (64 - r)); };
	const auto round = [&](uint64_t acc, uint64_t in) { return rotl(acc + in * P2, 31) * P1; };
	const auto word = [](const unsigned char *p) {
		uint64_t w;
		std::memcpy(&w, p, sizeof w);
		return w;
	};
	uint64_t lane[4] = { h + P1 + P2, h + P2, h, h - P1 };
	size_t i = 0;
	for (; i + 32 <= size; i += 32) {
		for (int k = 0; k < 4; ++k) {
			lane[k] = round(lane[k], word(b + i + 8 * static_cast<size_t>(k)));
		}
	}
	uint64_t out = rotl(lane[0], 1) + rotl(lane[1], 7) + rotl(lane[2], 12) + rotl(lane[3], 18);
	for (const uint64_t l : lane) {
		out = (out ^ round(0, l)) * P1 + P4;
	}
	out += static_cast<uint64_t>(size);
	for (; i + 8 <= size; i += 8) {
		out = rotl(out ^ round(0, word(b + i)), 27) * P1 + P4;
	}
	for (; i < size; ++i) {
		out = rotl(out ^ (b[i] * P5), 11) * P1;
	}
	out ^= out >> 33;
	out *= P2;
	out ^= out >> 29;
	out *= P3;
	out ^= out >> 32;
	return out;
}
uint64_t fnv(const void *data, size_t size, uint64_t h = 1469598103934665603ull) {
	return size < FNV_RUN_LEAST ? fnv_made(data, size, h) : run_hash(static_cast<const unsigned char *>(data), size, h);
}
constexpr uint64_t FNV_FROM = 1469598103934665603ull;
// (Stage 564) A signature of what a set shows but for how its liquid bends light (its index, its bands' index runs): that is in its
// body's shape tag, which a pixel takes up at its tile's turn. `most` rows of it.
// (Stage 568) nor what is held up by height where it is drawn where it was (`HELD_FLOOR`): that is in its content, which says on which
// rows it changed
uint64_t shown_rows(const float *set, int most, uint64_t h) {
	h = fnv(set, LIQUID_INDEX_ROW * ROW * sizeof(float), h);
	h = fnv(set + (LIQUID_INDEX_ROW + 1) * ROW, (BANDS_ROW - LIQUID_INDEX_ROW - 1) * ROW * sizeof(float), h);
	const float *table = set + BANDS_ROW * ROW;
	const int bands = std::clamp(static_cast<int>(table[0]), 0, MAX_BANDS);
	h = fnv(table, sizeof(float), h);
	for (int k = 0; k < bands; ++k) {
		h = fnv(table + 1 + BAND_STRIDE * k, BAND_INDEX_RUNS * sizeof(float), h);
	}
	if (table[HELD_FLOOR] != 0.0f) {
		h = fnv(table + 1 + BAND_STRIDE * bands, static_cast<size_t>(HELD_FLOOR - 1 - BAND_STRIDE * bands) * sizeof(float), h);
		h = fnv(table + HELD_AT + HELD_SAMPLES, static_cast<size_t>(ROW - HELD_AT - HELD_SAMPLES) * sizeof(float), h);
	} else {
		h = fnv(table + 1 + BAND_STRIDE * bands, static_cast<size_t>(ROW - 1 - BAND_STRIDE * bands) * sizeof(float), h);
	}
	return fnv(table + ROW, static_cast<size_t>(most - BANDS_ROW - 1) * ROW * sizeof(float), h);
}

// what a body at `kelvin` emits, as linear sRGB against the room's white:
// Planck's law times its emissivity, 1 - reflectance (Kirchhoff), at 1 nm
void glow_of(double kelvin, const Spectrum &reflectance, double rgb[3]) {
	rgb[0] = rgb[1] = rgb[2] = 0.0;
	if (kelvin < 500.0) {
		return; // not a millionth of the room's light
	}
	chem::optics::Xyz xyz;
	for (size_t i = 0; i < reflectance.size(); ++i) {
		const double metres = (chem::optics::FIRST_NM + static_cast<double>(i)) * 1e-9;
		// W / m2 / sr / nm
		const double radiance = 1.191042972e-16 / (metres * metres * metres * metres * metres) / (std::exp(0.014387769 / (metres * kelvin)) - 1.0) * 1e-9;
		const double emitted = radiance * (1.0 - reflectance[i]) * 683.002 / ROOM_WHITE_CD_M2;
		xyz.x += chem::optics::xbar()[i] * emitted;
		xyz.y += chem::optics::ybar()[i] * emitted;
		xyz.z += chem::optics::zbar()[i] * emitted;
	}
	to_linear_srgb(xyz, rgb);
	for (int c = 0; c < 3; ++c) {
		rgb[c] = rgb[c] < 0.0 ? 0.0 : rgb[c];
	}
}

// (Stage 553) the most a thing at `kelvin` gives off in the visible (a black one's, the greatest of its three), from a table every
// 10 K, between them by its logarithm
double glow_most(double kelvin) {
	constexpr int FROM = 500, STEP = 10, MANY = 251;
	static const std::array<double, MANY> table = [] {
		std::array<double, MANY> o{};
		const Spectrum black{}; // (it reflects nothing)
		for (int i = 0; i < MANY; ++i) {
			double rgb[3];
			glow_of(FROM + STEP * i, black, rgb);
			o[static_cast<size_t>(i)] = std::log(std::max({ rgb[0], rgb[1], rgb[2], 1e-300 }));
		}
		return o;
	}();
	if (kelvin < FROM) {
		return 0.0;
	}
	const double at = std::min((kelvin - FROM) / STEP, static_cast<double>(MANY - 1));
	const int i = std::min(static_cast<int>(at), MANY - 2);
	return std::exp(table[static_cast<size_t>(i)] + (at - i) * (table[static_cast<size_t>(i + 1)] - table[static_cast<size_t>(i)]));
}

// (Stage 553) whether a thing that goes from one temperature to another would be seen to change by its own light, as a solid's
// colour would (seen_alike): over 3000 K the table ends, and any change is one
bool glows_alike(double was, double now, double most = OPTICS_COLOUR_HELD) {
	if (was == now) {
		return true;
	}
	if (std::max(was, now) > 3000.0) {
		return false;
	}
	const double a = glow_most(was), b = glow_most(now), least = std::max(std::min(a, b), 1e-6);
	return std::abs(b - a) <= most * std::cbrt(least * least);
}

// (Stage 553) and a vessel's parts (its set's TEMPS_ROW: its wall's rings, its layers, each where it was)
bool temps_alike(const float *was, const float *now, double most = OPTICS_COLOUR_HELD) {
	for (const int from : { 0, TEMPS_CONTENTS }) {
		const int n = static_cast<int>(now[from]), room_for = from == 0 ? MAX_RINGS : MAX_BANDS;
		if (was[from] != now[from] || n < 0 || n > room_for) {
			return false;
		}
		for (int k = 0; k < n; ++k) {
			if (was[from + 1 + 2 * k] != now[from + 1 + 2 * k] || !glows_alike(static_cast<double>(was[from + 2 + 2 * k]), static_cast<double>(now[from + 2 + 2 * k]), most)) {
				return false;
			}
		}
	}
	return glows_alike(static_cast<double>(was[TEMPS_HOTTEST]), static_cast<double>(now[TEMPS_HOTTEST]), most);
}

// ---- the long-wave range (GAME_SPEC §12.4, Stage 46)

// Water's and glass's absorption (1/cm) and the index the pass bends and turns by, at each point of a row's long-wave
// segment, from their measured n + ik (data/optics; glass's as fused silica's)
struct LwirMedia {
	std::array<double, LWIR_ROW> water_alpha{}, water_n{}, glass_alpha{}, glass_n{};
};
// (Stage 148) Made once for every lab, by the built-in table (lab/tables.hpp: builtin_table, uncounted): the long-wave
// index data are generated by the built-in ids, and water and glass are the built-in table's whatever table a lab
// is opened on.
const LwirMedia &lwir_media() {
	static const LwirMedia m = [] {
		LwirMedia o;
		const auto fill = [](const char *name, std::array<double, LWIR_ROW> &alpha, std::array<double, LWIR_ROW> &n) {
			const chem::SpeciesId id = builtin_table().find(name);
			const chem::optics::Media &built = builtin_table().media();
			const chem::optics::LwirSpectrum *nn = id.index >= 0 ? built.lwir_n(id) : nullptr, *kk = id.index >= 0 ? built.lwir_k(id) : nullptr;
			for (int i = 0; i < LWIR_ROW; ++i) {
				const size_t j = static_cast<size_t>(i);
				alpha[j] = nn && kk ? chem::optics::absorption_per_cm((*kk)[j], chem::optics::lwir_nm(i)) : 0.0;
				n[j] = nn && kk ? chem::optics::effective_index((*nn)[j], (*kk)[j]) : 1.0;
			}
		};
		fill("water", o.water_alpha, o.water_n);
		fill("glass", o.glass_alpha, o.glass_n);
		return o;
	}();
	return m;
}
// (Stage 99, GAME_SPEC §20) A body's own liquid row bends light by one index, its liquids' mean by volume: with mercury
// under water that mean was half a metal, and all of it black. So a liquid metal (one with an extinction index) lying
// under another liquid is left out of that mean, and its own layer's band takes its extinction, 4 pi k / lambda: a
// level band no light crosses (as mercury was drawn before Stage 78); alone in its vessel it is the mirror Stage 78
// made it. (Stage 127, §12.3) Where its layers stand apart each stratum has its own index and the tracers read those
// (below, with the bands): the mercury is then a mirror under the water, no ray goes into it, and what is here is
// read only where nothing is traced (refraction off) and while two liquids are in one layer, before they part.
bool is_metal(const chem::optics::Media &lit, chem::SpeciesId id) {
	const Spectrum &k = lit.extinction_index(id);
	return k[k.size() / 2] > 0.0;
}

bool metal_liquid(const chem::SpeciesTable &species_table, const SubstanceView &s) {
	if (s.wall || s.phase != 'l' || !(s.ml > 0.0)) {
		return false;
	}
	const chem::SpeciesId id = species_table.find(s.species);
	return id.index >= 0 && is_metal(species_table.media(), id);
}

bool metal_under_liquid(const chem::SpeciesTable &species_table, const ItemView &v) {
	bool metal = false, other = false;
	for (const SubstanceView &s : v.contents) {
		if (!s.wall && s.phase == 'l' && s.ml > 0.0) {
			(metal_liquid(species_table, s) ? metal : other) = true;
		}
	}
	return metal && other;
}

// what a liquid metal adds to the absorption of the liquid it is `share` of, 1/cm at each nanometre from 380. Under a
// thousandth it is what another liquid has dissolved of it (dodecane holds two parts in a million of mercury), atoms
// apart, which take no light as the metal does: nothing.
void add_metal(const chem::SpeciesTable &species_table, const SubstanceView &s, double share, float *row) {
	if (share < 1e-3) {
		return;
	}
	const Spectrum &k = species_table.media().extinction_index(species_table.find(s.species));
	for (size_t i = 0; i < k.size(); ++i) {
		row[i] += static_cast<float>(share * 4.0 * PI * k[i] / ((380.0 + static_cast<double>(i)) * 1e-7));
	}
}

// (Stage 127) A liquid's weight in the mean index of the liquid it is part of: its share of the volume, to a
// thousandth. Volumes drift in their last digits at every step (a liquid warming, one evaporating): with the shares as
// they come the mean moved by a float's last digit every dozen frames, and each time every pixel of the vessel began
// again (the index is of the body's shape tag): a beaker of oil over water was never read to the end.
double index_share(double ml, double all) {
	return all > 0.0 ? std::round(1000.0 * ml / all) / 1000.0 : 0.0;
}

// (Stage 460, GAME_SPEC §12.3 "A solution's index") What a liquid's solutes add to its index, by Lorentz and Lorenz: the
// solution's (n^2 - 1) / (n^2 + 2) is its liquids' (as they are mixed) by their volume, and each solute's molar refraction
// a mole, over the solution's volume (its liquids' own, its solutes' apparent at infinite dilution, and what they take
// beyond: Stage 427's volume of mixing, its solutes' part).
// A solute's refraction is measured at the sodium D line (chem::optics::molar_refraction) and runs across the visible
// as water's (n^2 - 1) / (n^2 + 2) does; one with none known is left out, its volume too (it is as though water).
struct Solutes {
	double refraction = 0.0, solute_ml = 0.0, liquid_ml = 0.0; // cm3 (mol x cm3/mol), and ml
	double shrink_ml = 0.0; // (Stage 558) what its liquids take beyond their own volumes, mixed (ethanol and water: less)
};
void count_solutes(const chem::SpeciesTable &table, const std::vector<SubstanceView> &contents, double mixing_ml, double liquids_mixing_ml, Solutes &into) {
	const double refraction = into.refraction;
	into.shrink_ml += liquids_mixing_ml;
	for (const SubstanceView &s : contents) {
		if (s.wall) {
			continue;
		}
		if (s.phase == 'l' && s.ml > 0.0) {
			into.liquid_ml += s.ml;
		} else if (s.phase == 'a' && s.mol > 0.0) {
			const chem::SpeciesId id = table.find(s.species);
			const double r = id.index >= 0 ? table.media().molar_refraction(id) : 0.0;
			if (r != 0.0) {
				into.refraction += s.mol * r;
				into.solute_ml += s.ml;
			}
		}
	}
	if (into.refraction != refraction) {
		into.solute_ml += mixing_ml;
	}
}
// `n`: the liquids' index, made the solution's. The liquids' share of its volume to a ten-thousandth and the solutes'
// refraction a cm3 to 2.5e-5 (an index's 5e-5: a gradient spreading slowly keeps its pixels' histories between steps).
void add_solutes(const Solutes &with, const Spectrum &water_n, float *n) {
	const double all_ml = with.liquid_ml + with.shrink_ml + with.solute_ml;
	if ((with.refraction == 0.0 && with.shrink_ml == 0.0) || !(with.liquid_ml > 0.0) || !(all_ml > 0.0)) {
		return;
	}
	const auto lorenz = [](double v) { return (v * v - 1.0) / (v * v + 2.0); };
	// water's at 589.3 nm (the table is a nanometre a place from 380 nm)
	const double water_d = lorenz(water_n[209] + 0.3 * (water_n[210] - water_n[209]));
	const double liquids = std::round(with.liquid_ml / all_ml * 1.0e4) / 1.0e4;
	const double strength = std::round(with.refraction / all_ml / 2.5e-5) * 2.5e-5;
	for (size_t i = 0; i < water_n.size(); ++i) {
		const double l = lorenz(static_cast<double>(n[i])) * liquids + strength * lorenz(water_n[i]) / water_d;
		n[i] = static_cast<float>(std::sqrt((1.0 + 2.0 * l) / (1.0 - l)));
	}
}

// a surface's or a solid's long-wave reflectance: what it does not emit (a non-metal's 0.9 where none is tabled)
double lwir_reflectance(std::string_view name) {
	return 1.0 - chem::optics::lwir_emissivity(name).value_or(0.9);
}
// (Stage 478) a solid species', by its table's media
double lwir_reflectance(const chem::optics::Media &lit, std::string_view name) {
	return 1.0 - lit.lwir_emissivity(name).value_or(0.9);
}

// (Stage 457) each reflecting solid with its grains' index, by mass: under a liquid, its colour its wet one (wet_powders)
struct Grains {
	chem::SpeciesId id;
	double g = 0.0, darker = 1.0, size_um = 0.0, n = 0.0, particles = 0.0, placed = 1.0;
	double inner = 0.0; // (Stage 490) what it turns aside within it, a µm of its size (`mie::inner_per_um`)
	bool absorbs = false; // (Stage 490) its k given: its colour its own in what is around it (`mie::grain_reflectance`)
	std::string species;
};

// (Stage 476: a vessel's solids and each of its strata's) a solid's part in a mixture of powders, by its mass: its
// reflectance in the visible and in the long-wave, and (reflecting) its grains
void add_powder(const chem::optics::Media &lit, chem::SpeciesId id, Kind kind, const std::string &species, double g, double size_um, int64_t particles, Spectrum &reflectance, double &solid_lw, double &solid_g, std::vector<Grains> &grains) {
	// (Stage 92) a metal as fine grains (a spongy deposit) reflects less: its own factor under its size
	const chem::optics::Fine *fine = kind == Kind::Reflect ? lit.fine(id) : nullptr;
	const double darker = fine != nullptr && size_um < fine->below_um ? fine->factor : 1.0;
	for (size_t i = 0; i < reflectance.size(); ++i) {
		reflectance[i] += g * (kind == Kind::Reflect ? darker * lit.spectrum(id)[i] : GREY);
	}
	solid_lw += g * lwir_reflectance(lit, species); // (by mass, below)
	solid_g += g;
	if (kind == Kind::Reflect) {
		grains.push_back({ id, g, darker, size_um, mie::index_of(species.c_str()), static_cast<double>(particles), mie::placed_in(species.c_str()), mie::inner_per_um(species.c_str()), mie::absorbs(species.c_str()), species });
	}
}

// (Stage 457, docs/TDD_457_THIN_HAZE.md) a powder whose grains' index is known is seen in what lies around it: its
// row was placed in air (a dry powder's) or, a precipitate's placed by eye, in water; under a liquid (not a metal)
// or dry its grains turn aside more or less where their index is farther from or nearer to that around them (Mie,
// at the sodium D line), what they take the same. Mixed by mass as before. `around`: the index around its grains
void seen_in(const chem::optics::Media &lit, const std::vector<Grains> &grains, double solid_g, double around, float *solid) {
	bool moved = false;
	for (const Grains &gr : grains) {
		moved = moved || (gr.n > 0.0 && gr.size_um > 0.0 && (gr.placed != around || gr.absorbs));
	}
	if (!moved) {
		return;
	}
	Spectrum mixed{};
	const int nm_count = static_cast<int>(mixed.size());
	const double first = static_cast<double>(chem::optics::FIRST_NM);
	for (const Grains &gr : grains) {
		const Spectrum &row = lit.spectrum(gr.id);
		// (Stage 490) its k given: its deep reflectance in what is around it, from what it takes in and turns aside
		const std::vector<double> own = gr.absorbs && gr.n > 0.0 && gr.size_um > 0.0 ? mie::grain_reflectance(gr.species.c_str(), gr.n, gr.size_um, around, first, nm_count, gr.inner) : std::vector<double>();
		if (!own.empty()) {
			for (size_t i = 0; i < mixed.size(); ++i) {
				mixed[i] += gr.g * gr.darker * own[i];
			}
		} else if (gr.n > 0.0 && gr.size_um > 0.0 && gr.placed != around) { // (its grains' scattering in that medium over where it was placed)
			const std::vector<double> &as_seen = mie::wet_row(row.data(), nm_count, gr.darker, gr.n, gr.size_um, around, gr.placed, first, gr.inner);
			for (size_t i = 0; i < mixed.size(); ++i) {
				mixed[i] += gr.g * as_seen[i];
			}
		} else {
			for (size_t i = 0; i < mixed.size(); ++i) {
				mixed[i] += gr.g * (gr.darker * row[i]);
			}
		}
	}
	double grey_g = solid_g; // (what reflects as no species: its grey, as before)
	for (const Grains &gr : grains) {
		grey_g -= gr.g;
	}
	for (size_t i = 0; i < mixed.size(); ++i) {
		solid[i] = static_cast<float>((mixed[i] + std::max(grey_g, 0.0) * GREY) / solid_g);
	}
}

// (Stage 457) its row seen in what lies around it: dry in air, under its liquid in that. `liquid_n`: its liquid's index (none:
// 0, a metal: -1); `wet` (Stage 1753): the share of its bed its liquid wets (`wet_share`), its row the dry one and the wet
// one by it, so that a heap darkens as its liquid comes (SM1)
void wet_powders(const chem::optics::Media &lit, const std::vector<Grains> &grains, double solid_g, double liquid_n, double wet, float *solid) {
	if (!(solid_g > 0.0) || !(liquid_n >= 0.0)) { // (under a metal: as placed)
		return;
	}
	const double share = liquid_n > 1.0 ? std::clamp(wet, 0.0, 1.0) : 0.0;
	std::vector<float> dry(solid, solid + ROW), wetted(solid, solid + ROW);
	if (share < 1.0) {
		seen_in(lit, grains, solid_g, 1.0, dry.data());
	}
	if (share > 0.0) {
		seen_in(lit, grains, solid_g, liquid_n, wetted.data());
	}
	for (int i = 0; i < ROW; ++i) {
		solid[i] = static_cast<float>((1.0 - share) * dry[static_cast<size_t>(i)] + share * wetted[static_cast<size_t>(i)]);
	}
}

// the depth of liquid of volume `ml` at the bottom of a ball of radius `r` cm
double pool_depth(double ml, double r) {
	double lo = 0.0, hi = 2.0 * r;
	for (int i = 0; i < 40; ++i) {
		const double h = (lo + hi) / 2.0;
		(PI * h * h * (3.0 * r - h) / 3.0 < ml ? lo : hi) = h;
	}
	return (lo + hi) / 2.0;
}

// ---- the spectral viewer's screen (Stage 42)

// the screen's light at full weight, over a whole pixel: each subpixel's share of it
constexpr double SUBPIXEL_SHARE = SCREEN_FILL_X * SCREEN_FILL_Y / 3.0;

// the room's white (D65 at Y = 1): its X, Y and Z, and the sum it is normalised by
struct White {
	double x = 0.0, z = 0.0, norm = 1.0;
};
const White &white_of() {
	static const White w = [] {
		White o;
		double x = 0.0, y = 0.0, z = 0.0;
		for (size_t i = 0; i < chem::optics::d65().size(); ++i) {
			x += chem::optics::d65()[i] * chem::optics::xbar()[i];
			y += chem::optics::d65()[i] * chem::optics::ybar()[i];
			z += chem::optics::d65()[i] * chem::optics::zbar()[i];
		}
		o.x = x / y;
		o.z = z / y;
		o.norm = y;
		return o;
	}();
	return w;
}

// a 3 x 3 matrix's inverse
bool invert3(const double m[3][3], double o[3][3]) {
	const double d = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
	if (!(std::fabs(d) > 1e-300)) {
		return false;
	}
	o[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) / d;
	o[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) / d;
	o[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / d;
	o[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) / d;
	o[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / d;
	o[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) / d;
	o[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) / d;
	o[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) / d;
	o[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / d;
	return true;
}

// The screen's primaries and what a weight of each makes, over a pixel (X, Y, Z against the room's white), and
// the way back
struct Panel {
	std::array<std::array<double, 401>, 3> primaries{};
	double make[3][3] = {}, back[3][3] = {};
};
const Panel &panel() {
	static const Panel p = [] {
		Panel o;
		const char *const names[3] = { "led_red", "led_green", "led_blue" };
		const White &w = white_of();
		double m[3][3] = {};
		for (int c = 0; c < 3; ++c) {
			const Spectrum *e = chem::optics::emitter(names[c]);
			for (size_t i = 0; i < 401; ++i) {
				const double g = e != nullptr ? (*e)[i] : 0.0;
				o.primaries[static_cast<size_t>(c)][i] = g;
				const double light = SUBPIXEL_SHARE * g * chem::optics::d65()[i] / w.norm;
				m[0][c] += light * chem::optics::xbar()[i];
				m[1][c] += light * chem::optics::ybar()[i];
				m[2][c] += light * chem::optics::zbar()[i];
			}
		}
		// each scaled so that all three full are the room's white
		double inv[3][3];
		if (!invert3(m, inv)) {
			return o;
		}
		const double target[3] = { w.x, 1.0, w.z };
		for (int c = 0; c < 3; ++c) {
			const double a = inv[c][0] * target[0] + inv[c][1] * target[1] + inv[c][2] * target[2];
			for (size_t i = 0; i < 401; ++i) {
				o.primaries[static_cast<size_t>(c)][i] *= a;
			}
			for (int r = 0; r < 3; ++r) {
				o.make[r][c] = m[r][c] * a;
			}
		}
		invert3(o.make, o.back);
		return o;
	}();
	return p;
}

double srgb_decoded(uint8_t code) {
	static const std::array<double, 256> table = [] {
		std::array<double, 256> t{};
		for (int i = 0; i < 256; ++i) {
			const double v = i / 255.0;
			t[static_cast<size_t>(i)] = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
		}
		return t;
	}();
	return table[code];
}

// (Stage 550, GAME_SPEC §12.3 "A tile at rest") What each square of the screen's grid says of itself, into the table `t`
// (SQUARES_BASE): a signature of everything the pass reads there to find what a pixel looks through (the per-pixel
// source's path_of), and of where the rays' passes run. A body's is its vec4s, its shape's head (its shape's tag says
// its surfaces), what it holds up by height and, where it is drawn from them, the images; its temperature only where its
// light depends on it (in the long-wave, and from 500 K), as a pixel's key has it: a bath that warms by a thousandth of a
// degree a step says what it said. What the air's shimmer is of is in none: the pass asks the sources themselves.
void squares_signed(OpticsScene &scene, std::vector<float> &t, const std::vector<float> &rows) {
	const auto vec = [&](int v) { return &t[static_cast<size_t>(v) * 4]; };
	const int count = std::clamp(static_cast<int>(t[0]), 0, MAX_BODIES);
	const bool infrared = vec(4)[3] > 0.5f;
	std::vector<uint64_t> told(static_cast<size_t>(count), 0);
	for (int b = 0; b < count; ++b) {
		float own[BODY_VECS * 4];
		std::copy(vec(HEADER_VECS + b * BODY_VECS), vec(HEADER_VECS + b * BODY_VECS) + BODY_VECS * 4, own);
		const size_t set = static_cast<size_t>(std::max(own[SET * 4], 0.0f)) * static_cast<size_t>(ROWS_PER_SET) * static_cast<size_t>(ROW);
		const size_t temps = set + static_cast<size_t>(TEMPS_ROW) * static_cast<size_t>(ROW);
		float kelvin = own[KELVIN_VEC * 4 + KELVIN_PART], hottest = kelvin;
		if (temps + ROW <= rows.size() && (rows[temps] > 0.5f || rows[temps + TEMPS_CONTENTS] > 0.5f)) {
			hottest = rows[temps + TEMPS_HOTTEST];
			kelvin = rows[temps + TEMPS_HOTTEST + 1];
		}
		own[KELVIN_VEC * 4 + KELVIN_PART] = infrared || hottest >= 500.0f ? kelvin : 0.0f;
		// (Stage 559: its own and its shape's as one run, hashed in words: a byte at a time they were most of the signing)
		float said[(BODY_VECS + SHAPE_BLOCK) * 4];
		std::copy(own, own + BODY_VECS * 4, said);
		size_t saying = static_cast<size_t>(BODY_VECS) * 4;
		const size_t head = static_cast<size_t>(b) * SHAPE_BLOCK * 4;
		for (size_t k = 2; k < static_cast<size_t>(SHAPE_BLOCK) * 4 && head + k < scene.lies.size(); ++k) { // (its first two, where its surfaces lie in the shapes' table, are the laying out's)
			if ((k >= 31 && k <= 33) || (k >= 35 && k <= 37) || k >= static_cast<size_t>(TINTS_LIE)) {
				continue; // (its content as it was before its last change, and where that was: read only where its content is another than now)
			}
			said[saying++] = static_cast<float>(scene.lies[head + k]);
		}
		uint64_t h = run_hash(reinterpret_cast<const unsigned char *>(said), saying * sizeof(float), 1469598103934665603ull);
		const size_t held = set + static_cast<size_t>(BANDS_ROW) * static_cast<size_t>(ROW) + HELD_AT;
		if (own[FLOCS_DRAWN * 4 + 3] > 0.0f && own[FORM * 4] < 2.5f && held + HELD_SAMPLES <= rows.size()) {
			h = fnv(&rows[held - 1], (1 + HELD_SAMPLES) * sizeof(float), h); // (Stage 568: and where they stand from)
		}
		if (own[FORM * 4] > 2.5f) {
			if (scene.images_told_at != scene.images_revision) { // (by what they hold: another screen's revision is another number)
				scene.images_told = fnv(scene.images.data(), scene.images.size() * sizeof(float));
				scene.images_told_at = scene.images_revision;
			}
			h = fnv(&scene.images_told, sizeof scene.images_told, h); // (a print's strokes, a flame's field)
		}
		told[static_cast<size_t>(b)] = h;
	}
	// what every square's pixels read: the bench and the light behind it, the range, where the squares, the panels and the
	// view are, the wall's tables
	uint64_t all = fnv(vec(0) + 1, 2 * sizeof(float));
	all = fnv(vec(1), 4 * sizeof(float), all);
	all = fnv(vec(4) + 3, sizeof(float), all);
	all = fnv(vec(5), 6 * 4 * sizeof(float), all); // (5 to 10)
	all = scene.wall.size() > 2 ? fnv(&scene.wall[2], sizeof(float), all) : all;
	const double side = vec(5)[2], ox = vec(5)[0], oy = vec(5)[1];
	std::vector<uint64_t> squares(static_cast<size_t>(GRID_COLS) * GRID_ROWS, all);
	for (int square = 0; square < GRID_COLS * GRID_ROWS; ++square) {
		const float *cell = vec(GRID_BASE + GRID_VECS * square);
		const int n = std::clamp(static_cast<int>(cell[0]), 0, GRID_SLOTS);
		for (int k = 1; k <= n; ++k) {
			const int b = static_cast<int>(cell[k]);
			if (b >= 0 && b < count) {
				// (Stage 591: and which body it is: a pixel's key names its refractor by its index, and a print drawn
				// before it, a deposit's inside one appearing, moved a body that said what it said to the next index)
				uint64_t &of = squares[static_cast<size_t>(square)];
				of = fnv(&b, sizeof b, fnv(&told[static_cast<size_t>(b)], sizeof(uint64_t), of));
			}
		}
	}
	for (size_t i = 0; i + 3 < scene.rectangles.size() && side > 0.0; i += 4) {
		const float *r = &scene.rectangles[i];
		const int32_t grouped = i / 4 < scene.rectangle_groups.size() ? scene.rectangle_groups[i / 4] : 0;
		uint64_t h = fnv(r, 4 * sizeof(float));
		h = fnv(&grouped, sizeof grouped, h);
		const auto at = [&](double v, double origin, int most) { return std::clamp(static_cast<int>(std::floor((v - origin) / side)), 0, most - 1); };
		for (int row = at(r[1] - 1.0, oy, GRID_ROWS); row <= at(r[3] + 1.0, oy, GRID_ROWS); ++row) {
			for (int col = at(r[0] - 1.0, ox, GRID_COLS); col <= at(r[2] + 1.0, ox, GRID_COLS); ++col) {
				uint64_t &of = squares[static_cast<size_t>(row * GRID_COLS + col)];
				of = fnv(&h, sizeof h, of);
			}
		}
	}
	const size_t base = static_cast<size_t>(SQUARES_BASE) * 4;
	for (size_t square = 0; square < squares.size(); ++square) {
		uint64_t h = squares[square];
		h = (h ^ (h >> 33)) * 0xff51afd7ed558ccdull;
		h ^= h >> 33;
		t[base + 2 * square] = static_cast<float>(1 + (h & 0xffffffu) % 0xfffffeu);
		t[base + 2 * square + 1] = static_cast<float>((h >> 24) & 0xffffffu);
	}
	const size_t waits = static_cast<size_t>(STOOD_BASE + 1) * 4 + 3; // (Stage 564: and as much of the screen takes a slight move up)
	if (scene.table.size() != t.size() || t[waits] != scene.table[waits] || !std::equal(t.begin() + static_cast<std::ptrdiff_t>(base), t.end(), scene.table.begin() + static_cast<std::ptrdiff_t>(base))) {
		scene.squares_revision = next_revision();
	}
}

} // namespace

double optics_wet_share(const ItemView &v, double liquid_ml, bool to_128th) {
	return wet_share(v, liquid_ml, to_128th);
}

const std::array<std::array<double, 401>, 3> &optics_screen_primaries() {
	return panel().primaries;
}

void optics_screen_drive(const uint8_t code[3], float weights[3]) {
	const Panel &p = panel();
	const double r = srgb_decoded(code[0]), g = srgb_decoded(code[1]), b = srgb_decoded(code[2]);
	// the colour's light (sRGB's primaries, D65 white at Y = 1)
	const double t[3] = { 0.4124564 * r + 0.3575761 * g + 0.1804375 * b, 0.2126729 * r + 0.7151522 * g + 0.0721750 * b, 0.0193339 * r + 0.1191920 * g + 0.9503041 * b };
	const White &w = white_of();
	const double grey[3] = { w.x * t[1], t[1], w.z * t[1] };
	const auto drive = [&](double share, double out[3]) {
		const double m[3] = { grey[0] + (t[0] - grey[0]) * share, t[1], grey[2] + (t[2] - grey[2]) * share };
		bool fits = true;
		for (int c = 0; c < 3; ++c) {
			out[c] = p.back[c][0] * m[0] + p.back[c][1] * m[1] + p.back[c][2] * m[2];
			fits = fits && out[c] >= -1e-9 && out[c] <= 1.0 + 1e-9;
		}
		return fits;
	};
	double out[3];
	if (!drive(1.0, out)) {
		// toward the grey of its luminance, as far as the primaries reach
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 30; ++i) {
			const double mid = 0.5 * (lo + hi);
			(drive(mid, out) ? lo : hi) = mid;
		}
		drive(lo, out);
	}
	for (int c = 0; c < 3; ++c) {
		weights[c] = static_cast<float>(std::clamp(out[c], 0.0, 1.0));
	}
}

// (Stage 500, GAME_SPEC §11 Each deposit its own packing) a deposit's or a cloud's solid's grains, um across: their own (to
// 2 % in their logarithm: they shrink by a hair a step) where they are apart from its solid's mean in the vessel by more
// than twice (the lab's GRAINS_APART), else that mean
static double own_size(const SedimentLie::Solid &s, double mean_um) {
	if (!(s.grains > 0.0) || !(s.cm3 > 0.0)) {
		return mean_um;
	}
	const double um = std::cbrt(s.cm3 / s.grains * 6.0 / PI) * 1e4;
	if (!(mean_um > 0.0)) {
		return std::exp(std::round(std::log(um) / 0.02) * 0.02); // (Stage 513: a size of several: its own)
	}
	return um > 2.0 * mean_um || mean_um > 2.0 * um ? std::exp(std::round(std::log(um) / 0.02) * 0.02) : mean_um;
}

SedimentLie sediment_lie(const glass::Vessel &vessel, const ItemView &v, double sediment_cm3, double slope, bool bands) {
	SedimentLie out;
	out.slope = slope;
	if (v.strata.empty() || !(sediment_cm3 > 0.0)) {
		return out;
	}
	std::vector<contents::Deposit> deposits;
	deposits.reserve(v.strata.size());
	// (Stage 500, GAME_SPEC §11 Each deposit its own packing) each at its own bulk (as the heap that would fill it), a sludge
	// level whatever it arrived as: a heap of grains stands while a sludge rises about it
	const auto bulk_of = [](const ItemView::Stratum &s) { return s.share > 0.0 && s.share != PACKING ? s.cm3 * PACKING / s.share : s.cm3; };
	for (const ItemView::Stratum &s : v.strata) {
		deposits.push_back(contents::Deposit{ bulk_of(s), s.apex, s.level ? 0.0 : s.slope, s.rain || s.level });
	}
	const contents::Stack st = contents::stack_of(vessel, deposits);
	if (!(st.solid_cm3 > 0.0)) {
		return out;
	}
	// (what stands over its level to a 1024th of itself, and its apex to a 1024th of its room: a deposit growing by a hair
	// keeps its pixels. Of itself, not of all that lies: a heap going under a deep sludge stood a fifth of its height when it
	// was a 1024th of both, and vanished from there; none under a millionth, a hundredth of it)
	const double over = std::clamp(1.0 - st.level_cm3 / st.solid_cm3, 0.0, 1.0);
	const double level = over > 1e-6 ? 1.0 - std::min(std::exp(std::round(1024.0 * std::log(over)) / 1024.0), 1.0) : 1.0;
	out.level_cm3 = level * sediment_cm3;
	out.apex = std::round(1024.0 * st.apex) / 1024.0;
	out.slope = level >= 1.0 ? 0.0 : st.slope; // (a sludge level, as before)
	if (bands) {
		// (Stage 476) what each part is made of, as stack_of stacked it
		const auto add = [](SedimentLie::Solids &to, const SedimentLie::Solids &from, double share) {
			for (const SedimentLie::Solid &s : from) {
				const auto at = std::find_if(to.begin(), to.end(), [&](const auto &e) { return e.species == s.species; });
				if (at != to.end()) {
					at->cm3 += s.cm3 * share;
					at->grains += s.grains * share;
				} else {
					to.push_back({ s.species, s.cm3 * share, s.grains * share });
				}
			}
		};
		const auto solids_of = [](const ItemView::Stratum &s) {
			SedimentLie::Solids out_of;
			for (size_t k = 0; k < s.solids.size(); ++k) {
				out_of.push_back({ s.solids[k].first, s.solids[k].second, k < s.grains.size() ? s.grains[k] : 0.0 });
			}
			return out_of;
		};
		const bool all_level = out.slope <= 0.0;
		double pile_cm3 = 0.0, pile_slope = contents::REPOSE;
		std::vector<double> held; // (each band's cm^3, as a heap of its bulk)
		// (Stage 500) what of the pile a sludge about it buries is not seen: the sludge stands between it and the glass, and
		// its band is as high as both (at Stage 476 they were mixed in it). Only where the pile is as wide as the vessel
		// does it lie against the glass, a band of its own under the sludge's, as high as it stands at the wall
		const double wall_cm = vessel.radius_inside(vessel.floor + 0.05 * vessel.height);
		for (size_t i = 0; i < v.strata.size(); ++i) {
			const ItemView::Stratum &s = v.strata[i];
			if (!(s.cm3 > 0.0)) {
				continue;
			}
			const bool point = !s.rain && !s.level;
			// (all of it level: a point no sludge buried is a band as the rest)
			const bool to_bury = point && std::any_of(st.covered.begin() + static_cast<std::ptrdiff_t>(i), st.covered.end(), [](double c) { return c > 0.0; });
			if ((all_level && point && !to_bury) || (!point && !(st.covered[i] > 0.0))) {
				out.bands.push_back({ 0.0, solids_of(s) });
				held.push_back(bulk_of(s));
			} else if (point) {
				pile_slope = pile_cm3 > 0.0 ? std::min(pile_slope, s.slope) : s.slope;
				add(out.pile, solids_of(s), 1.0);
				pile_cm3 += bulk_of(s);
			} else {
				// it buried the pile: what of it is under it
				const double share = pile_cm3 > 0.0 ? std::min(st.covered[i] / pile_cm3, 1.0) : 0.0;
				const double at_wall = std::cbrt(3.0 * pile_cm3 / PACKING * pile_slope * pile_slope / PI) - pile_slope * wall_cm; // (cm)
				const double seen = at_wall > 0.0 ? std::min(at_wall * PI * wall_cm * wall_cm * PACKING, st.covered[i]) : 0.0;
				if (seen > 0.0) {
					out.bands.push_back({ 0.0, {} });
					held.push_back(seen);
					add(out.bands.back().solids, out.pile, pile_cm3 > 0.0 ? seen / pile_cm3 : 0.0);
				}
				for (auto &e : out.pile) {
					e.cm3 *= 1.0 - share;
					e.grains *= 1.0 - share;
				}
				pile_cm3 -= st.covered[i];
				out.bands.push_back({ 0.0, solids_of(s) });
				held.push_back(bulk_of(s) + st.covered[i] - seen);
			}
		}
		double total = 0.0;
		for (const double h : held) {
			total += h;
		}
		double under = 0.0;
		for (size_t j = 0; j < out.bands.size(); ++j) {
			under += held[j];
			out.bands[j].top = j + 1 == out.bands.size() ? 1.0 : std::round(1024.0 * under / total) / 1024.0;
		}
		// (Stage 567) a band that stands no higher than the one under it, to that 1024th, is not seen: none. A tube's frozen
		// water took a hair of frost from its vapour now and then, nanolitres, each a stratum of the lab's that came and went
		// with the next; each took a set, the bands under SEDIMENT_SETS were joined anew, and every pixel through the tube was
		// coloured again (Stage 568's freezing_point seen close)
		for (size_t j = out.bands.size(); j-- > 0;) {
			const double floor_of = j > 0 ? out.bands[j - 1].top : 0.0;
			if (out.bands.size() > 1 && !(out.bands[j].top > floor_of)) {
				if (j + 1 == out.bands.size()) {
					out.bands[j - 1].top = 1.0; // (the top one's: the band under it reaches the top)
				}
				out.bands.erase(out.bands.begin() + static_cast<std::ptrdiff_t>(j));
			}
		}
		if (all_level) {
			out.pile.clear();
		} else if (!(out.level_cm3 > 0.0)) {
			out.bands.clear(); // (none of it level, to a 1024th)
		}
	}
	return out;
}

surface::Liquid optics_liquid(double capillary_cm, double wall_cos, double dry_cos, bool runs) {
	const auto stepped = [](double x) { return std::round(x * 1000.0) / 1000.0; };
	return surface::Liquid{ capillary_cm > 0.0 ? std::exp(stepped(std::log(capillary_cm))) : 0.0, stepped(wall_cos), stepped(dry_cos), runs };
}

// (Stage 549) the rectangles less what opaque boxes over the pass cover
void optics_leave_out(OpticsScene &scene, const std::vector<std::array<float, 4>> &boxes) {
	scene.covers.clear();
	for (const std::array<float, 4> &c : boxes) {
		scene.covers.insert(scene.covers.end(), c.begin(), c.end());
		std::vector<float> parts;
		std::vector<int> bodies;
		std::vector<int32_t> groups;
		for (size_t k = 0; k * 4 + 3 < scene.rectangles.size(); ++k) {
			const float l = scene.rectangles[k * 4], t = scene.rectangles[k * 4 + 1], r = scene.rectangles[k * 4 + 2], b = scene.rectangles[k * 4 + 3];
			const auto part = [&](float x0, float y0, float x1, float y1) {
				if (x1 > x0 && y1 > y0) {
					parts.insert(parts.end(), { x0, y0, x1, y1 });
					bodies.push_back(scene.rectangle_bodies[k]);
					groups.push_back(k < scene.rectangle_groups.size() ? scene.rectangle_groups[k] : 0);
				}
			};
			if (!(c[0] < r && l < c[2] && c[1] < b && t < c[3])) {
				part(l, t, r, b);
				continue;
			}
			part(l, t, r, std::min(b, c[1])); // above it, under it, and beside it between the two
			part(l, std::max(t, c[3]), r, b);
			part(l, std::max(t, c[1]), std::min(r, c[0]), std::min(b, c[3]));
			part(std::max(l, c[2]), std::max(t, c[1]), r, std::min(b, c[3]));
		}
		scene.rectangles = std::move(parts);
		scene.rectangle_bodies = std::move(bodies);
		scene.rectangle_groups = std::move(groups);
	}
}

void optics_compose(OpticsScene &scene, const OpticsRoom &room, const std::vector<OpticsBody> &as_given) {
	// (Stage 148, GAME_SPEC §13, A lab's tables) the table a substance's name is found in (its id: what the generated
	// optical data are read by): the room's lab's
	const chem::SpeciesTable &species_table = table_of(room.table);
	const chem::optics::Media &lit = species_table.media(); // (Stage 478) what the lab's own species do to light
	// (Stage 96, the user's rule for a tubing's bridge) A tube's section of a run of layers is in the scene once in each
	// of them, at the same place in the room, the same vessel (its `span`): the one nearest the eye is the one the
	// screen lists, the others its echoes, there for the rays that come to their layers. The bodies as given keep
	// their places in the list (what stands in what is said by them); the echoes follow.
	std::vector<OpticsBody> spread = as_given;
	{
		int spans = 0;
		for (size_t i = 0; i < as_given.size(); ++i) {
			spread[i].span = 0;
			spread[i].echo = false;
			const OpticsBody &b = as_given[i];
			const auto held = [](int layer) { return layer < 0 ? 0 : layer >= OPTICS_LAYERS ? OPTICS_LAYERS - 1 : layer; };
			if (b.tubing == nullptr || b.shape != OpticsBody::Item || b.layer_to < 0 || held(b.layer_to) == held(b.layer) || spans >= 30) {
				continue;
			}
			const int near = std::max(held(b.layer), held(b.layer_to)), far = std::min(held(b.layer), held(b.layer_to));
			const double z = -held(b.layer) * room.gap_px + b.depth; // where it stands in the room
			spread[i].layer = near;
			spread[i].depth = static_cast<float>(z + near * room.gap_px);
			spread[i].span = ++spans;
			for (int layer = far; layer < near; ++layer) {
				OpticsBody echo = spread[i];
				echo.layer = layer;
				echo.depth = static_cast<float>(z + layer * room.gap_px);
				echo.echo = true;
				echo.within = -1;
				spread.push_back(echo);
			}
		}
	}
	const std::vector<OpticsBody> &bodies = spread;
	// (Stage 422) whether anything reads the long-wave rows: a band past 7000 nm is read in the debug infrared view and at
	// a sensor's display (a thermal camera's), nowhere else. Where neither is in the scene, a body's signature and its
	// light's tag leave its long-wave rows out: they drift with what a liquid holds and how warm it is (ammine's flasks at
	// every step, by a ten-thousandth), and every pixel that looked through it started again and was traced again for a
	// change it could not show. With either in, they are in, as before.
	bool long_wave_seen = room.range != 0;
	for (const OpticsBody &b : bodies) {
		long_wave_seen = long_wave_seen || (b.shape == OpticsBody::Sensor && b.relay != nullptr);
	}
	std::vector<float> t(static_cast<size_t>(SIZE_VECS) * 4, 0.0f), rows, lines(static_cast<size_t>(MAX_LINES) * 4, 0.0f);
	std::vector<float> lwir; // each set's long-wave rows (Stage 46), appended to `rows` at the end
	// (Stage 559) as much room as the last frame's took, the long-wave's after the visible's: grown a set at a time, what was
	// written was copied again at every doubling
	rows.reserve(scene.rows.size());
	lwir.reserve(scene.rows.size() / static_cast<size_t>(ROW + LWIR_ROW) * static_cast<size_t>(LWIR_ROW));
	const LwirMedia &media = lwir_media();
	const double px_per_cm = room.px_per_cm > 0.0 ? room.px_per_cm : room.wall_px / 20.0; // the room's scale at the view: the wall is 20 cm behind the bench (Stage 97: or the bench's glassware's own)
	std::vector<uint64_t> lay_ids(static_cast<size_t>(MAX_BODIES), 0); // (Stage 553) a vessel's signature but for where what it holds lies (0: any other's, its IDS's y)
	std::vector<std::vector<float>> coats(static_cast<size_t>(MAX_BODIES)); // (Stage 441) each coat's block, as it is drawn now
	// (Stage 564, GAME_SPEC §12.3 "A slight move of the rays") how much of the screen has the last one still to take up, by this
	// frame; and the bodies whose index this scene draws anew by as little
	double bent_waits = room.held ? std::max(scene.bent_waits - scene.bent_pace, 0.0) : 0.0;
	const double waited_before = room.held ? std::max(scene.bent_waits, 0.0) : 0.0;
	std::vector<char> slight(static_cast<size_t>(MAX_BODIES), 0);
	// (Stage 568, GAME_SPEC §12.3 "What is held up, drawn where it was") each body's signature of what it holds up by height, drawn where it
	// was (0: none so drawn), and the cells of rows this scene draws it anew on (TINTS_LIE)
	std::vector<uint64_t> held_up_ids(static_cast<size_t>(MAX_BODIES), 0);
	std::vector<std::array<uint32_t, 4>> held_up_rows(static_cast<size_t>(MAX_BODIES), { 0u, 0u, 0u, 0u });
	std::vector<uint64_t> look_ids(static_cast<size_t>(MAX_BODIES), 0); // (Stage 518) a flat body's look, wherever it stands (0: a vessel's, its IDS's y)
	const auto put = [&](int vec, int part, double v) { t[static_cast<size_t>(vec) * 4 + static_cast<size_t>(part)] = static_cast<float>(v); };
	// how each body lies (Stage 30): the shapes' head carries it to the tracers
	std::vector<double> lies(static_cast<size_t>(MAX_BODIES) * SHAPE_BLOCK * 4, 0.0);
	put(0, 1, room.bench);
	put(0, 2, room.elsewhere);
	put(1, 0, room.x);
	put(1, 1, room.y);
	put(1, 2, room.w);
	put(1, 3, room.h);
	put(2, 0, room.wall_px);
	put(3, 0, room.gap_px);
	put(3, 2, room.cube);
	put(3, 3, room.cube_cell);
	put(4, 0, room.cube_x);
	put(4, 1, room.cube_y);
	put(4, 2, room.kelvin); // Stage 46
	put(5, 0, room.pixel_x0); // the grid, on the room's squares at the view
	put(5, 1, room.pixel_y0);
	put(5, 2, GRID_SQUARE * room.pixel);
	put(4, 3, room.range);
	put(8, 0, room.face_white); // (Stage 78) the faces' ruling
	put(8, 1, room.face_ruled);
	put(8, 2, room.face_line);
	put(8, 3, room.face_pitch);
	for (int c = 0; c < 4; ++c) { // (Stage 290) the view's part of the screen, while zoomed
		put(9, c, room.view_rect[c]);
	}
	put(10, 0, room.panel_wall_px); // (Stage 290) the depths past it
	put(10, 1, room.panel_gap_px);
	for (int k = 0; k < 2; ++k) { // (Stage 61) the screen's panels
		for (int c = 0; c < 4; ++c) {
			put(6 + k, c, room.panels[k][c]);
		}
	}
	put(2, 1, room.front);
	put(2, 2, room.refraction ? 1.0 : 0.0);
	put(2, 3, room.cuts ? 1.0 : 0.0);
	scene.vessels.assign(static_cast<size_t>(MAX_BODIES), nullptr);
	scene.shaped.clear(); // (Stage 1429)
	const std::vector<OpticsSection> sections_was = std::move(scene.sections); // (Stage 96: the scene before, for what moved)
	scene.sections.clear();
	std::vector<std::pair<double, double>> section_lifts; // each section's frame's origin under the path's (cm), and its glass's radius

	// what the wall's table is made from: the room and everything drawn on it
	uint64_t wall_key = fnv(&room.x, 4 * sizeof(float));
	wall_key = fnv(&room.bench, 2 * sizeof(double), wall_key);
	wall_key = fnv(&room.level, sizeof room.level, wall_key); // (Stage 90: the room's lights: every pixel's history again)
	for (const OpticsShape &sh : room.shapes) {
		wall_key = fnv(&sh.x, 4 * sizeof(float), wall_key);
		wall_key = fnv(&sh.radiance, sizeof(double), wall_key);
	}
	for (const OpticsShape &sh : room.glass_shapes) { // (Stage 61)
		wall_key = fnv(&sh.x, 4 * sizeof(float), wall_key ^ 0x9e3779b97f4a7c15ull);
		wall_key = fnv(&sh.radiance, sizeof(double), wall_key);
	}
	if (room.screen) { // (Stage 294) and the screen's own wall, a ray from past the view's
		const OpticsRoom &sc = *room.screen;
		wall_key = fnv(&sc.x, 4 * sizeof(float), wall_key ^ 0x51ed27f3a1c4b6d9ull);
		for (const std::vector<OpticsShape> *list : { &sc.shapes, &sc.glass_shapes }) {
			for (const OpticsShape &sh : *list) {
				wall_key = fnv(&sh.x, 4 * sizeof(float), wall_key);
				wall_key = fnv(&sh.radiance, sizeof(double), wall_key);
			}
			wall_key = fnv(&wall_key, sizeof wall_key, wall_key ^ 0x2545f4914f6cdd1dull); // (where one list ends)
		}
	}
	wall_key |= 1u; // never 0: a scene with no table yet
	// (Stage 83) a body standing in another is on that one's layer, at its depth: by the chain of what it stands in
	std::vector<OpticsBody> resolved = bodies;
	const auto stands_in = [&](size_t i) {
		const int j = bodies[i].within;
		return j >= 0 && static_cast<size_t>(j) < bodies.size() && static_cast<size_t>(j) != i ? j : -1;
	};
	for (size_t i = 0; i < bodies.size(); ++i) {
		int j = stands_in(i);
		for (int hop = 0; hop < 8 && j >= 0; ++hop) {
			resolved[i].layer = bodies[static_cast<size_t>(j)].layer;
			resolved[i].depth = bodies[static_cast<size_t>(j)].depth;
			j = stands_in(static_cast<size_t>(j));
		}
	}
	// (Stage 96) a tube's section: its shape from its path's stretch; its rectangle the shape's box as seen, at the
	// room's scale, about where the path's own origin stands (one with no shape, a corner glass cannot make: not drawn)
	std::vector<trace::Shape> tube_shapes(resolved.size());
	// and its footprints on the screen (pixels: left, top, right, bottom): rectangles close about it as seen, where its
	// box would take in everything it goes round
	std::vector<std::vector<std::array<float, 4>>> tube_prints(resolved.size()), body_prints(static_cast<size_t>(MAX_BODIES));
	std::vector<char> echoes(static_cast<size_t>(MAX_BODIES), 0); // (a bridge's copies the screen does not list)
	for (size_t i = 0; i < resolved.size(); ++i) {
		OpticsBody &b = resolved[i];
		if (b.tubing == nullptr || b.shape != OpticsBody::Item) {
			b.tubing = nullptr;
			continue;
		}
		trace::Shape &s = tube_shapes[i];
		if (!(b.tubing->stream.a0 > 0.0 ? trace::stream(b.tubing->path, b.tubing->stream, s, nullptr, b.tubing_to, b.tubing_from) : trace::tube(b.tubing->path, b.tubing->bore, b.tubing->wall, s, nullptr, b.tubing_from, b.tubing_to))) {
			b.tubing = nullptr;
			b.w = b.h = 0.0f;
			continue;
		}
		const double datum_x = b.x, datum_y = b.y;
		b.w = static_cast<float>((s.box_hi.x - s.box_lo.x) * px_per_cm);
		b.h = static_cast<float>((s.box_hi.y - s.box_lo.y) * px_per_cm);
		b.x = static_cast<float>(datum_x + (s.box_lo.x - s.datum.x) * px_per_cm);
		b.y = static_cast<float>(datum_y - (s.box_hi.y - s.datum.y) * px_per_cm);
		b.angle = 0.0f;
		b.flipped = false;
		const double axis = static_cast<double>(b.x) + 0.5 * b.w, foot = static_cast<double>(b.y) + b.h;
		for (const trace::Footprint &f : trace::tube_footprints(s, 1.0)) {
			tube_prints[i].push_back({ static_cast<float>(axis + f.x0 * px_per_cm), static_cast<float>(foot - f.y1 * px_per_cm), static_cast<float>(axis + f.x1 * px_per_cm), static_cast<float>(foot - f.y0 * px_per_cm) });
		}
	}
	std::vector<int> placed(bodies.size(), -1); // each one's index in the scene
	// a nearer layer's bodies are painted over a further one's: by layer, each layer in the order given
	std::vector<const OpticsBody *> ordered;
	for (const OpticsBody &body : resolved) {
		ordered.push_back(&body);
	}
	const auto layer_of = [](const OpticsBody &b) { return b.layer < 0 ? 0 : b.layer >= OPTICS_LAYERS ? OPTICS_LAYERS - 1 : b.layer; };
	// (Stage 114) complexes: the bodies of one layer that bend and stand in one another, or whose rectangles on the screen
	// overlap, traced at once (a vessel complex: GAME_SPEC §12.3); four at most, by how deep each stands and then as
	// given. Each complex's bodies together in the scene, its first first (the pass finds a complex as that one and the
	// bodies after it). A body that stands in another stands as deep as that one and one more; one that only overlaps
	// another stands as deep as it would alone.
	// (glassware alone: a body made to no standard, a pour's stream's piece, is a cylinder with no ends, bounded by its rows
	// alone, as the walk finds it: traced with others its surfaces would be met past them)
	const auto bends_in = [&](size_t i) {
		const OpticsBody &b = resolved[i];
		if (b.apart) {
			return false; // (Stage 172: a stream's shoulder, by itself)
		}
		if (room.refraction && b.shape == OpticsBody::Item && b.item != nullptr && b.tubing != nullptr) {
			return true; // (Stage 96: a tube's section is closed at its ends, as glassware is)
		}
		if (room.refraction && b.shape == OpticsBody::Item && b.item != nullptr && b.shaped != nullptr) {
			return true; // (Stage 1429: a balloon's rubber, as glassware)
		}
		return room.refraction && b.shape == OpticsBody::Item && b.item != nullptr && b.item->kind != "balloon" && !b.item->glassware.empty() && glass::find(b.item->glassware, b.item->nominal_ml) != nullptr;
	};
	// its rectangle on the screen at its turn (Stage 30: about its pivot; upside down is half a turn about its middle)
	const auto box_of = [&](size_t i) {
		const OpticsBody &b = resolved[i];
		std::array<float, 4> r{ b.x, b.y, b.x + b.w, b.y + b.h };
		if (b.angle != 0.0f && !b.flipped) {
			const float c = std::cos(b.angle), sn = std::sin(b.angle);
			r = { 1e30f, 1e30f, -1e30f, -1e30f };
			for (int corner = 0; corner < 4; ++corner) {
				const float dx = b.x + (corner % 2 == 1 ? b.w : 0.0f) - b.pivot_x, dy = b.y + (corner / 2 == 1 ? b.h : 0.0f) - b.pivot_y;
				const float x = b.pivot_x + dx * c - dy * sn, y = b.pivot_y + dx * sn + dy * c;
				r = { std::min(r[0], x), std::min(r[1], y), std::max(r[2], x), std::max(r[3], y) };
			}
		}
		return r;
	};
	// (where two bodies' rectangles overlap: Stage 96 may judge a body made from a path by its pieces' rectangles)
	const auto overlaps = [&](size_t i, size_t j) {
		// (Stage 96) a tube's section by its footprints: its box takes in what it only goes round
		const std::vector<std::array<float, 4>> one{ box_of(i) }, other{ box_of(j) };
		const std::vector<std::array<float, 4>> &as = tube_prints[i].empty() ? one : tube_prints[i], &bs = tube_prints[j].empty() ? other : tube_prints[j];
		for (const std::array<float, 4> &a : as) {
			for (const std::array<float, 4> &b : bs) {
				if (a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3]) {
					return true;
				}
			}
		}
		return false;
	};
	const size_t many = bodies.size();
	std::vector<size_t> joined(many);
	for (size_t i = 0; i < many; ++i) {
		joined[i] = i;
	}
	const auto find = [&](size_t i) {
		while (joined[i] != i) {
			joined[i] = joined[joined[i]];
			i = joined[i];
		}
		return i;
	};
	// (Stage 1616, inbox q1736: a layer only a depth) what is on the hand's layer and meets something of the bench's, over
	// it and as deep in the room as some of it, is on the bench's, as far in front of it as it is (its depth less the gap);
	// and so is all of its own that meets it so: what meets another is traced with it, wherever it is held. What is in
	// front of all it is over stays on the hand's layer: the layer walk traces it, then what is behind. Tubing keeps its
	// layers (the user's Stage 96 rule).
	{
		const auto plain = [&](size_t i) { return resolved[i].tubing == nullptr && resolved[i].shaped == nullptr; };
		const auto z_of = [&](size_t i) { return -static_cast<double>(resolved[i].layer) * room.gap_px + resolved[i].depth; };
		const auto deep = [&](size_t i) { return resolved[i].shape == OpticsBody::Bar ? static_cast<double>(resolved[i].size) : 0.5 * static_cast<double>(resolved[i].w); };
		const auto box = [&](size_t i) { // (a bar by its two ends, as wide as it is)
			const OpticsBody &b = resolved[i];
			return b.shape == OpticsBody::Bar ? std::array<float, 4>{ std::min(b.x0, b.x1) - b.size, std::min(b.y0, b.y1) - b.size, std::max(b.x0, b.x1) + b.size, std::max(b.y0, b.y1) + b.size } : box_of(i);
		};
		const auto meets = [&](size_t i, size_t j) {
			// (glassware and bars alone: what bends the light, and what holds it; the bench's top and an instrument's case are
			// met by their depth wherever they are, Stage 1616's flat things)
			const bool solid_i = bends_in(i) || resolved[i].shape == OpticsBody::Bar, solid_j = bends_in(j) || resolved[j].shape == OpticsBody::Bar;
			if (!solid_i || !solid_j) {
				// a flat thing (the bench's top, an instrument's case: met by its plane) meets what its plane passes through
				if (!solid_i && !solid_j) {
					return false;
				}
				const size_t f = solid_i ? j : i, g = solid_i ? i : j;
				const std::array<float, 4> a = box(f), b = box(g);
				return a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3] && std::fabs(z_of(f) - z_of(g)) < deep(g);
			}
			// (seen from above, a round body's foot a disc about its axis; a bar's a box: where they could touch in the room)
			const std::array<float, 4> a = box(i), b = box(j);
			const bool bars = resolved[i].shape == OpticsBody::Bar || resolved[j].shape == OpticsBody::Bar;
			if (bars ? !(a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3]) : !overlaps(i, j)) {
				return false;
			}
			const double dz = std::fabs(z_of(i) - z_of(j)), dx = 0.5 * (static_cast<double>(a[0]) + a[2] - b[0] - b[2]);
			return bars ? dz < deep(i) + deep(j) : std::hypot(dx, dz) < deep(i) + deep(j);
		};
		// (a vessel's stream, its tails and its foot's streams, "<id>~...", are where it is: on its layer at every frame,
		// Stage 1354)
		const auto family = [&](size_t i) -> std::string {
			if (resolved[i].item == nullptr) {
				return std::string();
			}
			const std::string &id = resolved[i].item->id;
			return id.substr(0, id.find('~'));
		};
		// (Stage 1636) what stood on the bench's layer in the scene before, lifted from it or let down by the rule above,
		// stays there while its picture is over a bar of the bench's (a rod, a clamp, a probe's cable): it goes up to the
		// hand's layer only where none is under it, as a bar seen through glass is traced one way within a layer and
		// another from the layer in front (flames: the barium lifted from under the probe's cable, 12 against 35). Not
		// over glassware: a held body over the bench's vessels is traced alike from either layer (Stage 1616's tests),
		// and joined to them it would make the bench's complexes the hand's (Stage 114's walks)
		const auto tag_of = [&](size_t i) {
			const OpticsBody &b = resolved[i];
			return b.named != nullptr ? tag(fnv(b.named, std::strlen(b.named))) : tag(fnv(b.item->id.data(), b.item->id.size()));
		};
		const auto was_down = [&](size_t i) {
			if (resolved[i].item == nullptr || scene.table.empty()) {
				return false;
			}
			const float wanted = tag_of(i);
			const int before = static_cast<int>(scene.table[0]);
			for (int b = 0; b < before; ++b) {
				if (scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + IDS) * 4] == wanted) {
					return scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1] < 0.5f;
				}
			}
			return false;
		};
		const auto over = [&](size_t i, size_t j) {
			if (resolved[j].shape != OpticsBody::Bar) {
				return false;
			}
			const std::array<float, 4> a = box(i), b = box(j);
			return a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3];
		};
		std::vector<char> down(many, 0), kept(many, 0);
		for (size_t i = 0; i < many; ++i) {
			kept[i] = resolved[i].layer == 1 && plain(i) && was_down(i) ? 1 : 0;
		}
		for (bool more = true; more;) {
			more = false;
			for (size_t i = 0; i < many; ++i) {
				if (down[i] || resolved[i].layer != 1 || family(i).empty()) {
					continue;
				}
				for (size_t j = 0; j < many && !down[i]; ++j) {
					if (j != i && down[j] && family(j) == family(i)) {
						down[i] = 1;
						more = true;
					}
				}
			}
			for (size_t i = 0; i < many; ++i) {
				if (down[i] || resolved[i].layer != 1 || !plain(i)) {
					continue;
				}
				for (size_t j = 0; j < many && !down[i]; ++j) {
					if (j != i && plain(j) && (resolved[j].layer == 0 || down[j]) && (meets(i, j) || (kept[i] && family(j) != family(i) && over(i, j)))) {
						down[i] = 1;
						more = true;
					}
				}
			}
		}
		for (size_t i = 0; i < many; ++i) {
			if (down[i]) {
				resolved[i].layer = 0;
				resolved[i].depth -= static_cast<float>(room.gap_px);
			}
		}
	}
	std::vector<int> level(many, 0);
	for (size_t i = 0; i < many; ++i) {
		for (int j = stands_in(i); j >= 0 && level[i] < 8; j = stands_in(static_cast<size_t>(j))) {
			++level[i];
		}
	}
	for (size_t i = 0; i < many; ++i) {
		if (!bends_in(i)) {
			continue;
		}
		for (size_t j = i + 1; j < many; ++j) {
			// (Stage 97) a vessel's tube is of its vessel's complex alone: the stretch of the same tube that goes on from
			// its cut touches it there and is no member for that (two vessels joined by one tube in the placed layer would
			// be one complex of five; across the cut, flat and seen edge on, the tube goes on as it is)
			const bool cut = resolved[i].tubing != nullptr && resolved[i].tubing == resolved[j].tubing && (stands_in(i) >= 0 || stands_in(j) >= 0);
			// (Stage 1429) a balloon's rubber is a complex of its own: it stands on its vessel's mouth and in nothing, and what
			// its rays reach behind it they reach as any complex's do; traced with its vessel, every change of either
			// traced both again
			if (resolved[i].shaped != nullptr || resolved[j].shaped != nullptr) {
				continue;
			}
			if (bends_in(j) && resolved[j].layer == resolved[i].layer && (stands_in(i) == static_cast<int>(j) || stands_in(j) == static_cast<int>(i) || (!cut && overlaps(i, j)))) {
				joined[find(i)] = find(j);
			}
		}
	}
	// each complex's bodies by how deep they stand, then as many, four to a complex
	std::vector<size_t> complex_of(many), earliest(many, many);
	{
		std::map<size_t, std::vector<size_t>> sets;
		for (size_t i = 0; i < many; ++i) {
			sets[find(i)].push_back(i);
		}
		for (auto &[key, members] : sets) {
			(void)key;
			std::stable_sort(members.begin(), members.end(), [&](size_t a, size_t b) { return level[a] < level[b]; });
			for (size_t k = 0; k < members.size(); ++k) {
				complex_of[members[k]] = members[k - k % 4];
				// (Stage 652) where all of it is in the scene: at the earliest given of it, whichever that is
				earliest[members[k - k % 4]] = std::min(earliest[members[k - k % 4]], members[k]);
			}
		}
	}
	const auto order_of = [&](const OpticsBody *b) {
		const size_t i = static_cast<size_t>(b - resolved.data());
		const size_t first = complex_of[i];
		// (Stage 652: a beaker given before the bath it stands in was in the scene by its own place, the bath and what is
		// given between them after it: no body of the bath's complex to the pass, met by no ray, drawn with nothing in it)
		return std::tuple<int, size_t, int, size_t>{ layer_of(*b), earliest[first], first == i ? -1 : level[i], i };
	};
	std::stable_sort(ordered.begin(), ordered.end(), [&](const OpticsBody *a, const OpticsBody *b) { return order_of(a) < order_of(b); });
	int count = 0, line_count = 0, nearest = 0;
	std::map<std::string, int> shared; // the sets of spectra things share, by what they are made of
	// the screens (Stage 42), and where each one's image begins in the images' buffer
	struct ScreenAt {
		const OpticsBody *body;
		int start;
	};
	std::vector<ScreenAt> screens;
	std::vector<ScreenAt> relays; // the sensor displays (Stage 46), and where each one's block begins
	std::vector<int> relay_bodies;
	int image_next = 0;
	// (Stage 313) the flames' fields, and where each begins in the images' buffer
	struct FieldAt {
		const std::array<float, 3072> *grid;
		const std::array<std::array<float, 3072>, 6> *wave;
		uint64_t hash;
		int start, body;
	};
	std::vector<FieldAt> fields;
	// (Stage 345) the vessels' prints, and where each begins in the images' buffer (its strokes written apart, below)
	struct PrintAt {
		const OpticsPrint *print;
		int start;
	};
	std::vector<PrintAt> print_blocks;
	constexpr int FIELD_VECS = 16 * 48 * FIELD_BLOCKS; // (Stage 314: its mean and its harmonics)
	std::vector<OpticsScene::Held> held_now; // (Stage 496) each body that holds something, its sets
	std::vector<char> heaped(static_cast<size_t>(MAX_BODIES), 0); // (Stage 431) the bodies that drew a heap (FORM w, MORE z)
	std::vector<double> film_cm(static_cast<size_t>(MAX_BODIES), 0.0); // (Stage 1962)
	// a thing's set of spectra (Stage 22: the sets things share, by what they are made of), made where no thing made one
	// of the same before: its key and its set (Stage 648: a flame's parts' too, each as a body of its own)
	const auto thing_set = [&](const OpticsBody &body, bool screen) -> std::pair<std::string, int> {
		const std::string made = screen ? "screen|" + std::to_string(screens.size()) + "|" + (body.surface ? body.surface : "")
										: std::string(body.surface ? body.surface : "") + "|" + (body.light ? body.light : "") + "|" + (body.light_to ? body.light_to : "") + "|" + std::to_string(body.toward) + "|" + std::to_string(body.strength) +
					  (body.glow_add != nullptr ? "|" + std::to_string(fnv(body.glow_add->data(), body.glow_add->size() * sizeof(double))) : std::string()) + // (Stage 82: a flame's metals' light)
					  (body.thermal != nullptr ? std::string("|t") + body.thermal + "|" + std::to_string(body.kelvin) : std::string()) + // (Stage 313)
					  (body.field != nullptr ? "|f" + std::string(body.field_lwir_row ? body.field_lwir_row : "") + "|" + std::to_string(body.field_lwir_factor) : std::string()) +
					  (body.scatter != nullptr ? std::string("|s") + body.scatter : std::string()) + // (Stage 369)
					  (body.field_absorb != nullptr ? "|g" + std::to_string(fnv(body.field_absorb->data(), body.field_absorb->size() * sizeof(float))) : std::string()) + // (Stage 382)
					  (body.print != nullptr ? "|p" : ""); // (Stage 584: a print's faces' index is its own)
		auto found = shared.find(made);
		if (found == shared.end()) {
			const int set = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW);
			rows.resize(static_cast<size_t>((set + 1) * ROWS_PER_SET * ROW), 0.0f);
			lwir.resize(static_cast<size_t>((set + 1) * ROWS_PER_SET * LWIR_ROW), 0.0f);
			{
				// its long-wave rows (Stage 46): air's indices; what its face does not emit; a flame's absorption per
				// pixel of path (its gas's and its soot's, from the one light toward the other as its own light is)
				float *lw = &lwir[static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW)];
				const chem::optics::LwirFlame *fa = body.light ? chem::optics::lwir_flame(body.light) : nullptr, *fb = body.light_to ? chem::optics::lwir_flame(body.light_to) : nullptr;
				if (body.field != nullptr) {
					fa = body.field_lwir_row ? chem::optics::lwir_flame(body.field_lwir_row) : nullptr; // (Stage 313: a field's channel's own)
					fb = nullptr;
				}
				const double r = body.surface ? lwir_reflectance(body.surface) : 0.0;
				for (int i = 0; i < LWIR_ROW; ++i) {
					const double nm = chem::optics::lwir_nm(i);
					lw[LIQUID_INDEX_ROW * LWIR_ROW + i] = lw[WALL_INDEX_ROW * LWIR_ROW + i] = 1.0f;
					lw[SOLID_ROW * LWIR_ROW + i] = static_cast<float>(r);
					if (body.shape == OpticsBody::Cone && (fa != nullptr || fb != nullptr)) {
						const double from = fa ? fa->per_cm(nm) : 0.0, to = fb ? fb->per_cm(nm) : from;
						lw[LIQUID_ROW * LWIR_ROW + i] = static_cast<float>((from + (to - from) * body.toward) / (room.lwir_px_per_cm > 0.0 ? room.lwir_px_per_cm : room.wall_px / 20.0) * (body.field != nullptr ? body.field_lwir_factor : 1.0)); // (the wall's scale, as before a tube had one of its own; Stage 313: a field's long-wave channel's; Stage 319: its own, the wall's as it was)
					}
				}
			}
			float *base = &rows[static_cast<size_t>(set * ROWS_PER_SET * ROW)];
			for (int i = 0; i < ROW; ++i) {
				base[LIQUID_INDEX_ROW * ROW + i] = base[WALL_INDEX_ROW * ROW + i] = 1.0f; // air
			}
			if (const Spectrum *r = body.surface ? chem::optics::surface(body.surface) : nullptr) {
				for (int i = 0; i < ROW; ++i) {
					base[SOLID_ROW * ROW + i] = static_cast<float>((*r)[static_cast<size_t>(i)]);
				}
			}
			// (Stage 584, GAME_SPEC §12.3 "A crystal's face is a mirror") a print's crystals whose surface names its faces'
			// index: n and k where a liquid's are (a print holds none); a k over nought makes it a mirror (its pixels
			// follow every body its faces may show, as a metal's)
			if (const std::pair<const Spectrum *, const Spectrum *> faces = body.surface && body.print != nullptr ? chem::optics::faces(body.surface) : std::pair<const Spectrum *, const Spectrum *>{}; faces.first != nullptr && faces.second != nullptr) {
				for (int i = 0; i < ROW; ++i) {
					base[LIQUID_INDEX_ROW * ROW + i] = static_cast<float>((*faces.first)[static_cast<size_t>(i)]);
					base[LIQUID_K_ROW * ROW + i] = static_cast<float>((*faces.second)[static_cast<size_t>(i)]);
				}
			}
			// (Stage 369) a cloud's: what its haze turns back, its droplets' single-scattering albedo
			if (const chem::optics::Scatterer *sc = body.scatter ? chem::optics::scatterer(body.scatter) : nullptr) {
				for (int i = 0; i < ROW; ++i) {
					base[SOLID_ROW * ROW + i] = static_cast<float>((*sc->albedo)[static_cast<size_t>(i)]);
				}
			}
			// (Stage 382) a cloud whose gas absorbs: what it takes at each nm, a share of its most
			for (int i = 0; body.field_absorb != nullptr && i < ROW && static_cast<size_t>(i) < body.field_absorb->size(); ++i) {
				base[GAS_ROW * ROW + i] = (*body.field_absorb)[static_cast<size_t>(i)];
			}
			const Spectrum *a = body.light ? chem::optics::emitter(body.light) : nullptr, *b = body.light_to ? chem::optics::emitter(body.light_to) : nullptr;
			for (int i = 0; i < ROW && screen; ++i) {
				base[GLOW_ROW * ROW + i] = -1.0f; // its light is its image's
			}
			for (int i = 0; i < ROW && (a != nullptr || b != nullptr) && !screen; ++i) {
				const double from = a ? (*a)[static_cast<size_t>(i)] : 0.0, to = b ? (*b)[static_cast<size_t>(i)] : from;
				base[GLOW_ROW * ROW + i] = static_cast<float>(body.strength * (from + (to - from) * body.toward) / room.level); // (Stage 90: against the room's lights)
			}
			// (Stage 82) and what the metals in a flame add, each nanometre's light (lab/flame.hpp)
			for (int i = 0; i < ROW && body.glow_add != nullptr && !screen; ++i) {
				base[GLOW_ROW * ROW + i] += static_cast<float>((*body.glow_add)[static_cast<size_t>(i)] / room.level);
			}
			// (Stage 313, GAME_SPEC §12.4) what it gives off by heat: its absorption a pixel of path, Kirchhoff's (its
			// emission over Planck's law at its temperature, both against the room's white at full light), which the
			// pass reads back as its emission there (the light it neither passes nor turns back, at its temperature)
			const Spectrum *heat = body.thermal ? chem::optics::emitter(body.thermal) : nullptr;
			if (heat != nullptr && body.kelvin > 500.0 && !screen) {
				for (int i = 0; i < ROW; ++i) {
					const double e = (*heat)[static_cast<size_t>(i)] * body.strength;
					const double um = (chem::optics::FIRST_NM + i) * 1e-3;
					const double black = 1.191042972e5 / (um * um * um * um * um) / (chem::portable::exp(14387.769 / (um * body.kelvin)) - 1.0); // as the pass's theta_of
					const double white = chem::optics::d65()[static_cast<size_t>(i)] / white_of().norm * ROOM_WHITE_CD_M2 / 683.002;
					base[LIQUID_ROW * ROW + i] = static_cast<float>(e * white / black);
				}
			}
			found = shared.emplace(made, set).first;
		}
		return { made, found->second };
	};
	for (const OpticsBody *each : ordered) {
		const OpticsBody &body = *each;
		const bool thing = body.shape != OpticsBody::Item;
		if (count == MAX_BODIES || (body.item == nullptr && !thing) || (body.shape != OpticsBody::Bar && (!(body.w > 0.0f) || !(body.h > 0.0f)))) {
			continue;
		}
		nearest = std::max(nearest, layer_of(bodies[static_cast<size_t>(each - resolved.data())])); // (Stage 1616: as given: one of the hand's in a complex of the bench's is the hand's still)
		if (thing) {
			// a thing of the lab that is no vessel (Stage 22): a shape, of a set of spectra things share
			const int at = HEADER_VECS + count * BODY_VECS;
			placed[static_cast<size_t>(each - resolved.data())] = count;
			++count;
			const bool screen = body.shape == OpticsBody::Screen && body.image != nullptr && body.image_w > 0 && body.image_h > 0;
			const bool sensor = body.shape == OpticsBody::Sensor && body.relay != nullptr;
			const auto [made, set_index] = thing_set(body, screen);
			std::array<int, FIELD_PARTS_MOST> part_sets{ -1, -1 }; // (Stage 648) a flame's parts' sets
			float x = body.x, y = body.y, w = body.w, h = body.h;
			if (body.shape == OpticsBody::Bar) {
				x = std::min(body.x0, body.x1) - body.size * 0.5f;
				y = std::min(body.y0, body.y1) - body.size * 0.5f;
				w = std::fabs(body.x1 - body.x0) + body.size;
				h = std::fabs(body.y1 - body.y0) + body.size;
				put(at + MORE, 0, body.x0);
				put(at + MORE, 1, body.y0);
				put(at + MORE, 2, body.x1);
				put(at + MORE, 3, body.y1);
				put(at + FORM, 3, body.dash);
			}
			if (body.shape == OpticsBody::Grating) {
				put(at + MORE, 0, body.size); // its ruling's pitch, nm (Stage 29)
			}
			if (body.shape == OpticsBody::Print && body.print != nullptr) {
				// (Stage 345) a vessel's print: read as a bar of many strokes (its dash under nought), from where its block
				// begins in the images' buffer (written below)
				put(at + MORE, 0, image_next);
				put(at + FORM, 3, body.print->coat.empty() ? -1.0 : -2.0);
				print_blocks.push_back(PrintAt{ body.print, image_next });
				// (Stage 441) a coat's texture: its block (lab/coat.hpp), its vec4s
				image_next += !body.print->coat.empty() ? static_cast<int>(body.print->coat.size() / 4) : 2 + PRINT_BUCKETS / 4 + static_cast<int>(body.print->strokes.size()) * (body.print->own ? 2 : 1);
			}
			if (body.shape == OpticsBody::Cone && body.field != nullptr) {
				// (Stage 313) a flame's field: where its grid begins in the images' buffer (one for the bodies that share it)
				// (Stage 369: `count` has counted this body already; its own index is one less. Before, a flame's first body
				// was the body after it: a flame's next part, the same box and cycle, so it held; a cloud, last, read nothing)
				int start = -1, first = count - 1;
				for (const FieldAt &f : fields) {
					if (f.grid == body.field) {
						start = f.start;
						first = f.body;
					}
				}
				if (start < 0) {
					start = image_next;
					fields.push_back(FieldAt{ body.field, body.field_wave, body.field_hash, start, first });
					image_next += FIELD_VECS;
				}
				put(at + MORE, 0, start);
				put(at + MORE, 1, body.field_absorb != nullptr ? 5.0 : body.field_cloud ? 4.0 : 3.0); // (Stage 369: a cloud's grid, across its whole width; Stage 382: 5, a gas that absorbs)
				put(at + MORE, 2, body.field_channel + 4 * (body.field_lwir + 1));
				put(at + MORE, 3, body.field_scale);
				// (Stage 314) its cycle: its flame's first body, how fast it puffs (none: it stands still); each channel's weight
				put(at + FLAME_CYCLE, 0, first);
				put(at + FLAME_CYCLE, 1, body.field_wave != nullptr ? body.field_hz : 0.0);
				for (int c = 0; c < 4; ++c) {
					put(at + FLAME_WEIGHTS, c, body.field_weights[static_cast<size_t>(c)]);
				}
				if (!body.field_cloud) { // (Stage 498) and its hue's
					const bool hued = body.field_x != std::array<float, 4>{};
					for (int c = 0; c < 4; ++c) {
						put(at + FLAME_X, c, (hued ? body.field_x : body.field_weights)[static_cast<size_t>(c)]);
						put(at + FLAME_Z, c, (hued ? body.field_z : body.field_weights)[static_cast<size_t>(c)]);
					}
				}
				// (Stage 648, GAME_SPEC §12.5 A flame's fields) its parts, its other channels: each one's set of spectra as
				// a body of it alone would have (its light, or its heat, and its long-wave rows), its code and its scale
				const int parts = body.field_cloud ? 0 : std::clamp(body.field_part_count, 0, FIELD_PARTS_MOST);
				put(at + FLAME_CYCLE, 2, parts);
				for (int k = 0; k < parts; ++k) {
					const OpticsBody::FieldPart &part = body.field_parts[static_cast<size_t>(k)];
					OpticsBody alone = body;
					alone.light = part.light;
					alone.light_to = part.light_to;
					alone.toward = part.toward;
					alone.thermal = part.thermal;
					alone.glow_add = nullptr; // (its metals' light is its own channel's)
					alone.field_lwir_row = part.lwir_row;
					alone.field_lwir_factor = part.lwir_factor;
					part_sets[static_cast<size_t>(k)] = thing_set(alone, false).second;
					put(at + FLAME_PARTS, 2 * k, part_sets[static_cast<size_t>(k)] * FIELD_PART_SETS + part.channel + 4 * (part.lwir + 1));
					put(at + FLAME_PARTS, 2 * k + 1, part.scale);
				}
			}
			put(at + RECT, 0, x);
			put(at + RECT, 1, y);
			put(at + RECT, 2, w);
			put(at + RECT, 3, h);
			if (screen) {
				// a slab whose light is its image (Stage 42): where its image will begin in the images' buffer
				put(at + MORE, 0, image_next);
				put(at + MORE, 1, 1.0);
				screens.push_back(ScreenAt{ &body, image_next });
				image_next += IMAGE_HEAD_VECS + (3 * ROW + 3) / 4 + body.image_h * (body.image_w + 1);
			}
			if (sensor) {
				// a sensor's display (Stage 46): where its block begins in the images' buffer
				put(at + MORE, 0, image_next);
				put(at + MORE, 1, 2.0);
				relays.push_back(ScreenAt{ &body, image_next });
				relay_bodies.push_back((at - HEADER_VECS) / BODY_VECS);
				const bool overlaid = body.relay->lcd_w > 0 && body.relay->lcd_h > 0 && body.relay->overlay.size() == static_cast<size_t>(body.relay->lcd_w * body.relay->lcd_h * 3) &&
						body.relay->overlay_mask.size() == static_cast<size_t>(body.relay->lcd_w * body.relay->lcd_h);
				image_next += RELAY_VECS + (overlaid ? body.relay->lcd_w * body.relay->lcd_h : 0);
			}
			put(at + KELVIN_VEC, KELVIN_PART, body.kelvin > 0.0 ? body.kelvin : room.kelvin); // Stage 46
			put(at + HIDDEN_VEC, HIDDEN_PART, body.hidden);
			put(at + FORM, 0, body.shape == OpticsBody::Screen || body.shape == OpticsBody::Sensor ? static_cast<int>(OpticsBody::Slab) : body.shape == OpticsBody::Print ? static_cast<int>(OpticsBody::Bar) : static_cast<int>(body.shape));
			put(at + FORM, 1, 1.0);
			put(at + FORM, 2, body.size);
			if (body.shape == OpticsBody::Cone && body.field_cloud && body.field_foot < 1.0) {
				put(at + FORM, 2, body.field_foot); // (Stage 382) a cloud's rows the wider the higher: its foot's share (0: as wide)
			}
			if (body.shape == OpticsBody::Cone && body.tube) {
				put(at + FORM, 3, 1.0); // (Stage 85) a tube
			}
			put(at + REFRACT, 1, layer_of(body));
			put(at + SET, 0, set_index);
			put(at + IDS, 0, tag(body.id != 0 ? body.id : fnv(made.data(), made.size())));
			const uint64_t rows_told = fnv(&rows[static_cast<size_t>(set_index * ROWS_PER_SET * ROW)], ROWS_PER_SET * ROW * sizeof(float));
			uint64_t h_sig = rows_told;
			if (long_wave_seen) { // (Stage 422)
				h_sig = fnv(&lwir[static_cast<size_t>(set_index * ROWS_PER_SET * LWIR_ROW)], ROWS_PER_SET * LWIR_ROW * sizeof(float), h_sig);
			}
			h_sig = fnv(&t[static_cast<size_t>(at) * 4], 3 * 4 * sizeof(float), h_sig);
			h_sig = fnv(&wall_key, sizeof wall_key, h_sig);
			if (screen) {
				h_sig = fnv(&body.image_hash, sizeof body.image_hash, h_sig); // a new picture is a new colour
			}
			if (body.field != nullptr) {
				h_sig = fnv(&body.field_hash, sizeof body.field_hash, h_sig); // (Stage 313) a new field is a new shape
			}
			uint64_t parts_told = 0; // (Stage 648) a flame's parts: their codes, their scales and their sets' rows
			for (const int part : part_sets) {
				if (part >= 0) {
					parts_told = fnv(&rows[static_cast<size_t>(part * ROWS_PER_SET * ROW)], ROWS_PER_SET * ROW * sizeof(float), parts_told);
					if (long_wave_seen) {
						parts_told = fnv(&lwir[static_cast<size_t>(part * ROWS_PER_SET * LWIR_ROW)], ROWS_PER_SET * LWIR_ROW * sizeof(float), parts_told);
					}
				}
			}
			if (part_sets[0] >= 0) {
				parts_told = fnv(&t[static_cast<size_t>(at + FLAME_PARTS) * 4], 4 * sizeof(float), parts_told);
				h_sig = fnv(&parts_told, sizeof parts_told, h_sig);
			}
			if (body.print != nullptr) {
				if (!body.print->coat.empty()) {
					// (Stage 441, by Stage 553's rule) a coat on a vessel's glass: where it grew says which rows changed (below,
					// zone_lo), and a pixel whose rays pass none of them goes on as it was
					const auto which = static_cast<size_t>((at - HEADER_VECS) / BODY_VECS);
					lay_ids[which] = h_sig;
					coats[which] = body.print->coat;
					if (!body.print->over.empty()) {
						coats[which][coat::EDGE] = coat::EDGE_OVER; // (its liquid's edge its vessel's to say)
					}
				}
				h_sig = fnv(&body.print->hash, sizeof body.print->hash, h_sig); // (Stage 345) and a new print
			}
			put(at + IDS, 1, tag(h_sig));
			{
				// (Stage 518) and how it looks wherever it stands: the same of it but its place (a bar's ends from its rectangle's
				// corner, to a 256th of a pixel)
				const float *own = &t[static_cast<size_t>(at) * 4];
				uint64_t h_look = fnv(own + 2, (FORM * 4 + 4 - 2) * sizeof(float), rows_told);
				const bool bar = body.shape == OpticsBody::Bar;
				for (int k = 0; k < 4; ++k) {
					const double part = bar ? std::round((static_cast<double>(own[MORE * 4 + k]) - static_cast<double>(own[k % 2])) * 256.0) : static_cast<double>(own[MORE * 4 + k]);
					h_look = fnv(&part, sizeof part, h_look);
				}
				for (const uint64_t more : { wall_key, screen ? body.image_hash : 0, body.field != nullptr ? body.field_hash : 0, body.print == nullptr ? 0 : body.print->look != 0 ? body.print->look : body.print->hash, parts_told }) {
					h_look = fnv(&more, sizeof more, h_look);
				}
				look_ids[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = h_look;
			}
			if (body.glow_spikes != nullptr && !body.glow_spikes->empty()) {
				// (Stage 82) a flame's narrow lines, as lines of no depth: the pass cuts its bands about them (each its
				// own point, every frame), and they absorb nothing
				const int first = line_count;
				for (const auto &[from, to] : *body.glow_spikes) {
					if (line_count < MAX_LINES) {
						const size_t o = static_cast<size_t>(line_count++) * 4;
						lines[o] = static_cast<float>(0.5 * (from + to));
						lines[o + 1] = static_cast<float>((to - from) / 3.0); // the cuts at 1.5 widths each side: [from, to]
						lines[o + 2] = 0.0f;
					}
				}
				put(at + IDS, 2, first);
				put(at + IDS, 3, line_count - first);
			}
			continue;
		}
		const ItemView &v = *body.item;
		const bool under = metal_under_liquid(species_table, v); // (Stage 99) a liquid metal lying under another liquid: a band, not the body's index
		std::vector<int> right_sets; // (Stage 112) a split vessel's right's table's set and every band's set, for its signature
		SedimentLie sediment_parts; // (Stage 476) what each part of its sediment is made of, where it keeps strata
		std::vector<double> sediment_tops; // and each band's top in its lie's frame
		std::vector<const ItemView::Slab *> slabs; // (Stage 485) what lies off its floor, as its lie holds it
		const int at = HEADER_VECS + count * BODY_VECS;
		// its own set of spectra
		const int set = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW);
		rows.resize(static_cast<size_t>((set + 1) * ROWS_PER_SET * ROW), 0.0f);
		lwir.resize(static_cast<size_t>((set + 1) * ROWS_PER_SET * LWIR_ROW), 0.0f);
		float *lw = &lwir[static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW)];
		for (int i = 0; i < LWIR_ROW; ++i) {
			lw[LIQUID_INDEX_ROW * LWIR_ROW + i] = lw[WALL_INDEX_ROW * LWIR_ROW + i] = 1.0f; // air
		}
		put(at + KELVIN_VEC, KELVIN_PART, body.kelvin > 0.0 ? body.kelvin : v.celsius + 273.15); // Stage 46: its cell's
		put(at + HIDDEN_VEC, HIDDEN_PART, body.hidden);
		put(at + SET, 0, set);
		put(at + SET, 3, body.flipped ? 1.0 : 0.0); // upside down (Stage 27)
		float *liquid = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
		float *solid = &rows[static_cast<size_t>((set * ROWS_PER_SET + SOLID_ROW) * ROW)];
		float *wall = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_ROW) * ROW)];
		float *liquid_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
		float *wall_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW)];
		for (int i = 0; i < ROW; ++i) {
			liquid_index[i] = wall_index[i] = 1.0f; // air
		}
		placed[static_cast<size_t>(each - resolved.data())] = count;
		++count;
		const bool ball = v.kind == "balloon" && body.shaped == nullptr; // (Stage 1429: a balloon with a shape is drawn as glassware)
		const double bottom = static_cast<double>(body.y) + body.h;
		// a vessel made as glassware stands with its axis on a whole pixel (GAME_SPEC §12.3, Stage 24)
		// (Stage 290: a panel's on the screen's own pixels, as it is at any view)
		const bool panel_px = room.panel_pixel > 0.0 && (static_cast<uint32_t>(body.hidden) & (1u << 23)) != 0; // (the pixel source's PANEL_BIT)
		const double px = panel_px ? room.panel_pixel : room.pixel, px0 = panel_px ? 0.0 : room.pixel_x0;
		put(at + RECT, 0, v.glassware.empty() ? body.x : body.on_its_way ? static_cast<double>(body.x) + body.axis_off : px0 + std::round((body.x + body.w / 2.0 - px0) / px) * px - body.w / 2.0);
		put(at + RECT, 1, body.y);
		put(at + RECT, 2, body.w);
		put(at + RECT, 3, body.h);
		{
			// Where it stands upright, and how it is turned (Stage 30): upside down is half a turn about its middle.
			// Turned, its rectangle in the scene is the one that holds all of it (the screen's squares and a pixel's
			// path go by it); the tracers go by where it stands upright, turned back.
			double *lie = &lies[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS) * SHAPE_BLOCK * 4];
			const double upright_x = body.angle != 0.0f && !body.flipped ? body.x : t[static_cast<size_t>(at + RECT) * 4], angle = body.flipped ? PI : body.angle;
			const double pivot_x = body.flipped ? upright_x + body.w / 2.0 : body.pivot_x, pivot_y = body.flipped ? body.y + body.h / 2.0 : body.pivot_y;
			lie[3] = angle;
			lie[4] = pivot_x;
			lie[5] = pivot_y;
			lie[6] = std::cos(angle);
			lie[7] = std::sin(angle);
			lie[8] = upright_x;
			lie[9] = body.y;
			lie[10] = body.w;
			lie[11] = body.h;
			lie[12] = -lie[7];
			lie[13] = lie[6];
			if (body.angle != 0.0f && !body.flipped) {
				double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
				for (int corner = 0; corner < 4; ++corner) {
					const double dx = upright_x + (corner % 2 == 1 ? body.w : 0.0f) - pivot_x, dy = body.y + (corner / 2 == 1 ? body.h : 0.0f) - pivot_y;
					const double x = pivot_x + dx * lie[6] - dy * lie[7], y = pivot_y + dx * lie[7] + dy * lie[6];
					x0 = std::min(x0, x);
					y0 = std::min(y0, y);
					x1 = std::max(x1, x);
					y1 = std::max(y1, y);
				}
				put(at + RECT, 0, x0);
				put(at + RECT, 1, y0);
				put(at + RECT, 2, x1 - x0);
				put(at + RECT, 3, y1 - y0);
			}
		}
		put(at + FORM, 0, ball ? 1.0 : 0.0);
		put(at + FORM, 2, bottom + 2.0); // no liquid: its surface is under the floor
		put(at + REFRACT, 1, layer_of(body));
		if (v.kind == "prism") {
			// an equilateral triangle of flint glass, turned; its rectangle is its silhouette
			const double cm_per_px = PRISM_SIDE_CM / body.w, r = PRISM_SIDE_CM / std::sqrt(3.0);
			double cx[3], cz[3], lo = 1e9, hi = -1e9;
			for (int k = 0; k < 3; ++k) {
				const double a = body.turn + PI / 2.0 + 2.0 * PI * k / 3.0;
				cx[k] = r * std::cos(a);
				cz[k] = r * std::sin(a);
				lo = std::min(lo, cx[k]);
				hi = std::max(hi, cx[k]);
			}
			const double centre = body.x + body.w / 2.0, left = centre + lo / cm_per_px, width = (hi - lo) / cm_per_px;
			put(at + RECT, 0, left);
			put(at + RECT, 2, width);
			put(at + FORM, 0, 2.0);
			put(at + FORM, 1, cm_per_px);
			put(at + MORE, 0, cx[0]);
			put(at + MORE, 1, cz[0]);
			put(at + MORE, 2, cx[1]);
			put(at + MORE, 3, cz[1]);
			put(at + GLOW, 0, cx[2]);
			put(at + GLOW, 1, cz[2]);
			put(at + GLOW, 2, centre - (left + width / 2.0));
			if (const Spectrum *n = chem::optics::material_index("n_sf11")) {
				for (size_t i = 0; i < n->size(); ++i) {
					wall_index[i] = static_cast<float>((*n)[i]);
				}
			}
			for (int i = 0; i < LWIR_ROW; ++i) {
				// in the long-wave, its flint glass as fused silica (no long-wave table for it: every oxide glass is opaque there)
				lw[WALL_ROW * LWIR_ROW + i] = static_cast<float>(media.glass_alpha[static_cast<size_t>(i)]);
				lw[WALL_INDEX_ROW * LWIR_ROW + i] = static_cast<float>(media.glass_n[static_cast<size_t>(i)]);
			}
			put(at + REFRACT, 3, room.refraction ? 1.0 : 0.0);
			put(at + IDS, 0, body.named != nullptr ? tag(fnv(body.named, std::strlen(body.named))) : tag(fnv(v.id.data(), v.id.size()))); // (Stage 61: its own name, a supply's box)
			uint64_t h = fnv(&t[static_cast<size_t>(at) * 4], static_cast<size_t>(BODY_VECS) * 4 * sizeof(float));
			h = fnv(&wall_key, sizeof wall_key, h); // what it sees behind it
			put(at + IDS, 1, tag(h));
			continue;
		}

		// ---- what is in it, at 1 nm, and its liquid's narrow lines
		Spectrum reflectance{};
		// (Stage 487, GAME_SPEC §11 A sediment's strata coloured) what it holds up: each solid but what its strata hold of it
		// (the lab's own reckoning of what is held up, follow_strata's), where it keeps strata and holds some up
		SedimentLie::Solids cloud;
		if ((!v.strata.empty() || !v.slabs.empty()) && v.liquid_ml > 0.0 && v.suspended > 0.0) {
			for (const SubstanceView &sv : v.contents) {
				if (sv.wall || sv.phase != 's' || !(sv.ml > 0.0)) {
					continue;
				}
				double lying = 0.0, grains_lying = 0.0;
				for (const ItemView::Stratum &st : v.strata) {
					for (size_t k = 0; k < st.solids.size(); ++k) {
						if (st.solids[k].first == sv.species) {
							lying += st.solids[k].second;
							grains_lying += k < st.grains.size() ? st.grains[k] : 0.0;
						}
					}
				}
				for (const ItemView::Slab &slab : v.slabs) { // (Stage 485: what lies off its floor, its grains its solid's mean)
					for (const auto &[species, cm3] : slab.solids) {
						if (species == sv.species) {
							lying += cm3;
							grains_lying += static_cast<double>(sv.particles) * cm3 / sv.ml;
						}
					}
				}
				if (sv.ml - lying > 1e-9 * sv.ml) {
					const double n = static_cast<double>(sv.particles) - grains_lying;
					cloud.push_back({ sv.species, sv.ml - lying, n >= 1.0 ? n : 0.0 });
				}
			}
		}
		// (Stage 513) of several sizes, each of them
		if (!v.held_sizes.empty() && v.liquid_ml > 0.0 && v.suspended > 0.0 && !(v.rise_held > 0.0)) {
			cloud.clear();
			for (const ItemView::Held &h : v.held_sizes) {
				cloud.push_back({ h.species, h.cm3, h.grains });
			}
		}
		// (Stage 500) whether the cloud's grains are another mix than all of them: several solids, or one's in two sizes
		const bool own_cloud = !cloud.empty() && (!v.held_sizes.empty() || std::count_if(v.contents.begin(), v.contents.end(), [](const SubstanceView &sv) { return !sv.wall && sv.phase == 's' && sv.ml > 0.0; }) > 1 ||
				std::any_of(v.contents.begin(), v.contents.end(), [&](const SubstanceView &sv) { return !sv.wall && sv.phase == 's' && sv.species == cloud[0].species && own_size(cloud[0], sv.size_um) != sv.size_um; }));
		double solid_g = 0.0, cross_section_cm2 = 0.0;
		// (Stage 316) its solids' long-wave reflectance by mass, summed in double as the visible's: summed in float, a mixture
		// of like reflectances (a hydroxide turning oxide by a quantum a step) moved its row's last bit, and its tag with it,
		// every few steps: every pixel through it started its history again
		double solid_lw = 0.0;
		std::vector<Grains> grains; // (Stage 457: under a liquid, its colour its wet one, below)
		double liquid_n = 0.0; // (its liquid's index at the sodium D line, below; none: 0, a metal: -1)
		double filmed = 1.0; // (Stage 1962) the share of it what meets its surface is given (film_share)
		bool glass = false;
		const int first_line = line_count;
		for (const SubstanceView &s : v.contents) {
			const chem::SpeciesId id = species_table.find(s.species);
			const Kind kind = id.index >= 0 ? lit.kind(id) : Kind::None;
			if (s.wall) {
				if (id.index >= 0 && lit.index_density(id) > 0.0) {
					// a wall with an index: glass (GAME_SPEC §12.3)
					const Spectrum &n = lit.refractive_index(id);
					for (size_t i = 0; i < n.size(); ++i) {
						wall_index[i] = static_cast<float>(n[i]);
					}
					glass = true;
				}
				if (kind == Kind::Transmit) {
					// (traced, Stage 1429: a balloon's rubber, per cm of it: its curve is of the thickness balloon::curve_cm)
					const Spectrum &tr = lit.spectrum(id);
					const double per = body.shaped != nullptr ? 1.0 / balloon::curve_cm() : 1.0;
					for (size_t i = 0; i < tr.size(); ++i) {
						wall[i] = static_cast<float>(-std::log(tr[i]) * per);
					}
				}
				// its long-wave rows (Stage 46): glass's absorption and index; a membrane's depth
				for (int i = 0; i < LWIR_ROW; ++i) {
					if (lit.index_density(id) > 0.0) {
						lw[WALL_ROW * LWIR_ROW + i] = static_cast<float>(media.glass_alpha[static_cast<size_t>(i)]);
						lw[WALL_INDEX_ROW * LWIR_ROW + i] = static_cast<float>(media.glass_n[static_cast<size_t>(i)]);
					} else if (kind == Kind::Transmit) {
						lw[WALL_ROW * LWIR_ROW + i] = static_cast<float>(-std::log(std::max(lit.lwir_transmittance(s.species).value_or(1.0), 1e-30)));
					}
				}
				continue;
			}
			if (s.species == "water" && v.liquid_ml > 0.0 && s.phase != 's' && s.phase != 'g') {
				// water in the long-wave (Stage 46): its absorption by its share of the liquid's volume
				for (int i = 0; i < LWIR_ROW; ++i) {
					lw[LIQUID_ROW * LWIR_ROW + i] += static_cast<float>(media.water_alpha[static_cast<size_t>(i)] * (s.ml > 0.0 ? std::min(s.ml / v.liquid_ml, 1.0) : 1.0)); // (no volume given: the liquid is its water)
				}
			}
			if (under && v.layers.size() < 2 && v.liquid_ml > 0.0 && metal_liquid(species_table, s)) { // (Stage 99) by its share of the liquid's volume, where no layer has it yet
				add_metal(species_table, s, std::min(s.ml / v.liquid_ml, 1.0), liquid);
			}
			if (kind == Kind::Absorb && v.liquid_ml > 0.0 && s.phase != 's' && s.phase != 'g') {
				// (a concentration to 0.2 %, as a layer's: its liquid's volume follows its temperature, Stage 67, and a
				// pixel's history is kept while it drifts by less)
				const double exact = s.mol / (v.liquid_ml / 1000.0);
				const double molar = exact > 0.0 ? std::exp(std::round(std::log(exact) / 0.002) * 0.002) : 0.0;
				const Spectrum &e = lit.spectrum(id);
				for (size_t i = 0; i < e.size(); ++i) {
					liquid[i] += static_cast<float>(e[i] * LN10 * molar);
				}
				for (const chem::optics::Line &l : lit.lines(id)) {
					if (line_count < MAX_LINES) {
						const size_t o = static_cast<size_t>(line_count++) * 4;
						lines[o] = static_cast<float>(l.centre_nm);
						lines[o + 1] = static_cast<float>(l.fwhm_nm);
						lines[o + 2] = static_cast<float>(l.peak * LN10 * molar);
					}
				}
			}
			if (kind == Kind::Absorb && s.phase == 'g' && v.gas_ml > 0.0 && s.mol > 0.0) {
				// (Stage 382, GAME_SPEC §12 A gas's colour) the gas over its contents, by its moles over the gas's volume
				// (to 0.2 %, as a liquid's)
				const double exact = s.mol / (v.gas_ml / 1000.0);
				const double molar = std::exp(std::round(std::log(exact) / 0.002) * 0.002);
				const Spectrum &e = lit.spectrum(id);
				float *gas = &rows[static_cast<size_t>((set * ROWS_PER_SET + GAS_ROW) * ROW)];
				for (size_t i = 0; i < e.size(); ++i) {
					gas[i] += static_cast<float>(e[i] * LN10 * molar);
				}
			}
			if (s.phase == 's' && s.g > 0.0) {
				add_powder(lit, id, kind, s.species, s.g, s.size_um, s.particles, reflectance, solid_lw, solid_g, grains);
				const double cm = s.size_um * 1e-4;
				cross_section_cm2 += static_cast<double>(s.particles) * PI * cm * cm / 4.0;
			}
		}
		for (const SubstanceView &s : v.going) { // (Stage 701) what of its heap goes, drawn going: its colour as last drawn
			const chem::SpeciesId id = species_table.find(s.species);
			if (id.index >= 0 && s.g > 0.0) {
				add_powder(lit, id, lit.kind(id), s.species, s.g, s.size_um, s.particles, reflectance, solid_lw, solid_g, grains);
			}
		}
		if (solid_g > 0.0) { // a mixture of powders: by mass
			for (size_t i = 0; i < reflectance.size(); ++i) {
				reflectance[i] /= solid_g;
				solid[i] = static_cast<float>(reflectance[i]);
			}
			for (int i = 0; i < LWIR_ROW; ++i) {
				lw[SOLID_ROW * LWIR_ROW + i] = static_cast<float>(solid_lw / solid_g);
			}
		} else if (v.drops) { // (Stage 560) its haze drops of a liquid: they turn light aside and take in none, as bubbles do
			const chem::optics::Spectrum &albedo = *chem::optics::scatterer("bubbles")->albedo;
			for (size_t i = 0; i < albedo.size(); ++i) {
				solid[i] = static_cast<float>(albedo[i]);
			}
		}
		const double solid_ml = v.solid_ml; // its solids alone: a solute's volume is the solution's (Stage 26)
		if (v.liquid_ml > 0.0 || !v.glassware.empty()) {
			// a liquid's index is its liquids', by their volumes (Stage 78): water's for a solution, mercury's (n + ik)
			// for mercury; the solutes' share is not modelled (GAME_SPEC §20); a glassware vessel's liquid core is
			// water's even while empty (Stage 24): what lies in it says where its liquid is (Stage 30)
			Spectrum n_sum{}, k_sum{};
			double weight = 0.0, weighed_ml = 0.0;
			const auto weighed = [&](const SubstanceView &s) {
				const chem::SpeciesId id = s.wall || s.phase != 'l' || !(s.ml > 0.0) ? chem::SpeciesId{ -1 } : species_table.find(s.species);
				// (none known: a liquid of no index is not weighed; Stage 99: nor a metal under another liquid)
				return id.index < 0 || lit.refractive_index(id)[0] == 1.0 || (under && is_metal(lit, id)) ? chem::SpeciesId{ -1 } : id;
			};
			for (const SubstanceView &s : v.contents) {
				weighed_ml += weighed(s).index >= 0 ? s.ml : 0.0;
			}
			for (const SubstanceView &s : v.contents) {
				const chem::SpeciesId id = weighed(s);
				if (id.index < 0) {
					continue;
				}
				const double share = index_share(s.ml, weighed_ml); // (Stage 127: to a thousandth)
				const Spectrum &n = lit.refractive_index(id), &k = lit.extinction_index(id);
				for (size_t i = 0; i < n.size(); ++i) {
					n_sum[i] += share * n[i];
					k_sum[i] += share * k[i];
				}
				weight += share;
			}
			const Spectrum &water_n = lit.refractive_index(species_table.find("water"));
			float *liquid_k = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_K_ROW) * ROW)];
			for (size_t i = 0; i < water_n.size(); ++i) {
				liquid_index[i] = static_cast<float>(weight > 0.0 ? n_sum[i] / weight : water_n[i]);
				liquid_k[i] = static_cast<float>(weight > 0.0 ? k_sum[i] / weight : 0.0);
			}
			// in the long-wave water's; a metal, known only in the visible, its reddest measured index there (Stage 78,
			// GAME_SPEC §20: liquid mercury turns back 0.78 at 780 nm, more in the long-wave)
			const bool metal = liquid_k[water_n.size() - 1] > 0.0f;
			if (!metal) { // (Stage 460) and its solutes' share (in the visible)
				Solutes solutes;
				count_solutes(species_table, v.contents, v.solutes_mixing_ml, v.liquids_mixing_ml, solutes);
				add_solutes(solutes, water_n, liquid_index);
				if (body.bends < 1.0f) { // (Stage 1190: a falling drop's share of its liquid's refraction)
					for (size_t i = 0; i < water_n.size(); ++i) {
						liquid_index[i] = 1.0f + (liquid_index[i] - 1.0f) * std::max(body.bends, 0.0f);
					}
				}
			}
			liquid_n = metal ? -1.0 : liquid_index[static_cast<size_t>(589 - chem::optics::FIRST_NM)]; // (Stage 457: its solutes' with it)
			// (Stage 1962) and a film's, for what meets its surface: what lies between grains is no film, and wets them by its own (liquid_n)
			const glass::Vessel *film_in = !metal && v.liquid_ml > 0.0 && !body.flipped && body.tubing == nullptr && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr;
			const double film_deep = film_in != nullptr ? film_in->level(v.liquid_ml) - film_in->floor : 0.0;
			film_cm[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = film_deep;
			filmed = film_in != nullptr ? film_share(film_deep) : 1.0;
			if (filmed < 1.0) {
				for (size_t i = 0; i < water_n.size(); ++i) {
					liquid_index[i] = 1.0f + (liquid_index[i] - 1.0f) * static_cast<float>(filmed);
				}
			}
			for (int i = 0; i < LWIR_ROW; ++i) {
				lw[LIQUID_INDEX_ROW * LWIR_ROW + i] = metal ? liquid_index[water_n.size() - 1] : static_cast<float>(media.water_n[static_cast<size_t>(i)]);
				lw[LIQUID_K_ROW * LWIR_ROW + i] = metal ? liquid_k[water_n.size() - 1] : 0.0f;
			}
		}
		// (Stage 457) a powder whose grains' index is known is seen in what lies around it (wet_powders)
		wet_powders(lit, grains, solid_g, liquid_n, wet_share(v), solid); // (Stage 554: in a block, none of its grains stand in air; Stage 1753: by the share wet)

		// (Stage 490, docs/TDD_490_WET_POWDERS.md) the bed its solids lie in, packed as a heap is (a sludge at its own share),
		// seen through where it is thin: its transport scattering a centimetre, 1.5 phi t / D by each grain's count and size,
		// each grain's t by Mie against what is around it (its liquid under its level, air over it) and what it turns aside
		// within it (`mie::grain_transport`). Opaque, as before (none): a solid of no index known, a metal's grains or under a
		// metal, a bed past e^-16 within a millimetre in both (every precipitate's), one upside down or tipped. Its two in one
		// number (`bed_code`), each to 0.35 % in its log: a melting bed keeps its pixels a while
		std::array<float, HELD_SAMPLES> held_exact{}; // (Stage 568) what it holds up by height, its samples not rounded
		double bed = 0.0;
		if (solid_g > 0.0 && liquid_n >= 0.0 && !grains.empty() && !body.flipped && body.angle == 0.0f) {
			const double around = v.liquid_ml > 0.0 && liquid_n > 1.0 ? 1.0 + (liquid_n - 1.0) * filmed : 1.0; // (Stage 1962: under a film's level by its share)
			double wet = 0.0, dry = 0.0, volume = 0.0, known_g = 0.0;
			bool all = true;
			for (const Grains &gr : grains) {
				all = all && gr.n > 0.0 && gr.size_um > 0.0 && gr.particles > 0.0 && gr.darker == 1.0;
				const double d = gr.size_um * 1e-4, shadows = gr.particles * PI * d * d / 4.0;
				wet += shadows * mie::grain_transport(gr.n, gr.size_um, around, gr.inner);
				dry += shadows * mie::grain_transport(gr.n, gr.size_um, 1.0, gr.inner);
				volume += gr.particles * PI * d * d * d / 6.0;
				known_g += gr.g;
			}
			if (all && known_g >= solid_g * (1.0 - 1e-12) && volume > 0.0) {
				const double phi = std::min(PACKING / bulky(v), PACKING);
				// (Stage 554) what grows fast in its pores shuts the liquid's air in between its grains: white by the time it is a
				// block (a fast-frozen tube's), as what floats is drawn, and as it is when tipped; on the way there between, in its log
				const double heaps = v.heaps(), most = BED_OPAQUE / BED_SEEN_CM;
				const auto shut = [&](double per_cm) { return heaps < 1.0 && per_cm < most ? most * std::pow(std::max(per_cm, BED_LEAST) / most, heaps) : per_cm; };
				bed = bed_code(shut(phi * wet / volume), shut(phi * dry / volume));
			}
		}

		// ---- where it is
		if (ball) {
			const double ml = v.gas_ml + v.condensed_ml;
			const double r_cm = std::cbrt(3.0 * (ml > 1.0 ? ml : 1.0) / (4.0 * PI));
			const double cm_per_px = r_cm / (body.w / 2.0);
			put(at + FORM, 1, cm_per_px);
			if (v.condensed_ml > 0.0) {
				put(at + FORM, 2, bottom - pool_depth(v.condensed_ml, r_cm) / cm_per_px);
			}
			// its rubber thins as it stretches: the same rubber over a larger ball
			const double stretch = 30.0 / (body.w / 2.0);
			const double thickness = stretch * stretch;
			put(at + MORE, 1, thickness < 0.125 ? 0.125 : thickness > 2.0 ? 2.0 : thickness);
		} else {
			// glassware in its standard's shape (GAME_SPEC §12.3, Stage 24): its rectangle is its widest by its
			// height; or, made to no standard, a cylinder of its volume and of the proportions it is drawn with
			const glass::Vessel *made = body.shaped != nullptr ? body.shaped.get() : v.glassware.empty() || body.tubing != nullptr ? nullptr : glass::find(v.glassware, v.nominal_ml);
			scene.vessels[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = made;
			if (body.shaped != nullptr) {
				scene.shaped.push_back(body.shaped); // (Stage 1429: kept while it is drawn)
			}
				// a layer's own rows (Stage 47; and, Stage 96, a tube's slug's): a set of its own, whose liquid row is the layer's
			// liquid's (the rows grow: the body's own rows are then elsewhere)
			const auto band_set_of = [&](const LayerView &layer) {
				const int band_set = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW);
				rows.resize(static_cast<size_t>((band_set + 1) * ROWS_PER_SET * ROW), 0.0f);
				lwir.resize(static_cast<size_t>((band_set + 1) * ROWS_PER_SET * LWIR_ROW), 0.0f);
				lw = &lwir[static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW)]; // (the resize moves it)
				float *band_lw = &lwir[static_cast<size_t>(band_set * ROWS_PER_SET * LWIR_ROW)];
				for (int i = 0; i < LWIR_ROW; ++i) {
					// (only its liquid's rows are read: Stage 460, its index too, water's in the long-wave as the body's)
					band_lw[LIQUID_INDEX_ROW * LWIR_ROW + i] = static_cast<float>(media.water_n[static_cast<size_t>(i)]);
					band_lw[WALL_INDEX_ROW * LWIR_ROW + i] = 1.0f;
				}
				float *band_liquid = &rows[static_cast<size_t>((band_set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
				for (int i = 0; i < ROW; ++i) {
					band_liquid[LIQUID_INDEX_ROW * ROW + i] = band_liquid[WALL_INDEX_ROW * ROW + i] = 1.0f;
				}
				if (layer.liquid_ml > 0.0) {
					for (const SubstanceView &sv : layer.contents) {
						if (sv.species == "water" && sv.phase != 's' && sv.phase != 'g') {
							// its water in the long-wave (Stage 46), by its share of the layer's volume
							for (int i = 0; i < LWIR_ROW; ++i) {
								band_lw[LIQUID_ROW * LWIR_ROW + i] += static_cast<float>(media.water_alpha[static_cast<size_t>(i)] * (sv.ml > 0.0 ? std::min(sv.ml / layer.liquid_ml, 1.0) : 1.0));
							}
						}
						if (under && metal_liquid(species_table, sv)) { // (Stage 99) a liquid metal's layer: no light crosses it
							add_metal(species_table, sv, std::min(sv.ml / layer.liquid_ml, 1.0), band_liquid);
						}
						const chem::SpeciesId id = species_table.find(sv.species);
						if (id.index < 0 || sv.phase == 's' || lit.kind(id) != Kind::Absorb) {
							continue;
						}
						// (a concentration to 0.2 %: a gradient spreading slowly keeps its pixels' histories between steps)
						const double molar = sv.mol / (layer.liquid_ml / 1000.0);
						const double kept = molar > 0.0 ? std::exp(std::round(std::log(molar) / 0.002) * 0.002) : 0.0;
						const Spectrum &e = lit.spectrum(id);
						for (size_t i = 0; i < e.size(); ++i) {
							band_liquid[i] += static_cast<float>(e[i] * LN10 * kept);
						}
					}
					// (Stage 460) its index: its clear liquids' by their volumes (to a thousandth each, as the body's), and its
					// solutes' share; water's where it holds no clear liquid of an index known (a metal's layer is its stratum's)
					const Spectrum &water_n = lit.refractive_index(species_table.find("water"));
					Spectrum n_sum{};
					double clear_ml = 0.0, weight = 0.0;
					const auto clear = [&](const SubstanceView &sv) {
						const chem::SpeciesId id = sv.wall || sv.phase != 'l' || !(sv.ml > 0.0) ? chem::SpeciesId{ -1 } : species_table.find(sv.species);
						return id.index < 0 || lit.refractive_index(id)[0] == 1.0 || is_metal(lit, id) ? chem::SpeciesId{ -1 } : id;
					};
					for (const SubstanceView &sv : layer.contents) {
						clear_ml += clear(sv).index >= 0 ? sv.ml : 0.0;
					}
					for (const SubstanceView &sv : layer.contents) {
						const chem::SpeciesId id = clear(sv);
						if (id.index >= 0) {
							const double share = index_share(sv.ml, clear_ml);
							const Spectrum &n = lit.refractive_index(id);
							for (size_t i = 0; i < n.size(); ++i) {
								n_sum[i] += share * n[i];
							}
							weight += share;
						}
					}
					float *band_n = &band_liquid[LIQUID_INDEX_ROW * ROW];
					for (size_t i = 0; i < water_n.size(); ++i) {
						band_n[i] = static_cast<float>(weight > 0.0 ? n_sum[i] / weight : water_n[i]);
					}
					Solutes solutes;
					count_solutes(species_table, layer.contents, layer.solutes_mixing_ml, layer.liquids_mixing_ml, solutes);
					add_solutes(solutes, water_n, band_n);
				}
				return band_set;
			};
			if (body.tubing != nullptr) {
				// (Stage 96) a tube's section: what lies in it is given, along its path: its slugs, each end drawn to a
				// sixteenth of a pixel (a front that creeps keeps its pixels' histories between steps). (Stage 445) Not a
				// sixty-fourth: a thermometer's column creeping a hundred-and-twenty-eighth of a pixel a frame crossed one every
				// other frame, and each time the beams of its bath's pixels whose rays pass the column's end were traced
				// again, their histories halved before they settled (Stage 440), their corrections asked again at every
				// frame. A sixteenth of a pixel's front (a 32nd's error at most, a pixel's coverage) shows nothing.
				double *lie = &lies[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS) * SHAPE_BLOCK * 4];
				const trace::Shape &shape = tube_shapes[static_cast<size_t>(each - resolved.data())];
				OpticsSection section;
				section.body = (at - HEADER_VECS) / BODY_VECS;
				section.path = body.tubing->path;
				section.bore = body.tubing->bore;
				section.wall = body.tubing->wall;
				section.stream = body.tubing->stream;
				section.from = shape.from / 100.0;
				section.to = (shape.from + shape.length) / 100.0;
				const double grain = 1.0 / (px_per_cm * 16.0), whole = 100.0 * body.tubing->path.length();
				bool wet = false;
				for (const OpticsTube::Slug &slug : body.tubing->slugs) {
					const double to = std::min(std::round(100.0 * slug.to / grain) * grain, whole);
					if (!section.slugs.empty() && section.slugs.back().second == slug.liquid) {
						section.slugs.back().first = to; // (two alike, one after the other, are one to a ray: one liquid a section)
					} else if (section.slugs.size() < static_cast<size_t>(trace::SLUGS_MOST)) {
						section.slugs.emplace_back(to, slug.liquid);
					}
					wet = wet || slug.liquid;
				}
				if (section.slugs.empty()) {
					section.slugs.emplace_back(whole, v.liquid_ml > 0.0);
					wet = v.liquid_ml > 0.0;
				}
				section.slugs.back().first = whole; // (the last to the path's end)
				lie[2] = 1.0;
				lie[14] = wet ? 1.0 : 0.0;
				lie[20] = body.span; // (a bridge: which vessel it is, in every layer it is a member of; 0: no bridge)
				echoes[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = body.echo ? 1 : 0;
				scene.sections.push_back(std::move(section));
				section_lifts.emplace_back(shape.datum.y, shape.outer);
				body_prints[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = tube_prints[static_cast<size_t>(each - resolved.data())];
				// its slugs' own liquids (OpticsTube::Slug::layer): each liquid slug a band, as a layered vessel's layer
				// (Stage 47), lying along the path: its set, then from where along the path to where, cm (the whole
				// path's, whichever section shows it); a slug with no layer of its own, the item's liquid
				bool own = false;
				for (const OpticsTube::Slug &slug : body.tubing->slugs) {
					own = own || (slug.liquid && slug.layer >= 0 && slug.layer < static_cast<int>(v.layers.size()));
				}
				if (own) {
					std::vector<float> table(1, 0.0f);
					double from = 0.0;
					int bands = 0;
					for (size_t j = 0; j < body.tubing->slugs.size(); ++j) {
						const OpticsTube::Slug &slug = body.tubing->slugs[j];
						const double to = j + 1 == body.tubing->slugs.size() ? whole : std::min(std::round(100.0 * slug.to / grain) * grain, whole);
						if (slug.liquid && bands < trace::SLUGS_MOST) {
							const bool its = slug.layer >= 0 && slug.layer < static_cast<int>(v.layers.size());
							const int band_set = its ? band_set_of(v.layers[static_cast<size_t>(slug.layer)]) : set;
							table.insert(table.end(), { static_cast<float>(band_set), static_cast<float>(from), static_cast<float>(to), static_cast<float>(0.5 * (from + to)), 0.0f, 0.0f, 0.0f, 0.0f }); // (a slug meets the next at a step)
							if (its) {
								right_sets.push_back(band_set); // (each band's colour is in the body's signature)
							}
							++bands;
						}
						from = to;
					}
					table[0] = static_cast<float>(bands);
					std::copy(table.begin(), table.end(), &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)]);
					// (the rows grew: the body's own rows are where they are now, not where they were)
					liquid = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
					solid = &rows[static_cast<size_t>((set * ROWS_PER_SET + SOLID_ROW) * ROW)];
					wall = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_ROW) * ROW)];
					liquid_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
					wall_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW)];
				}
			}
			double foam_foot_cm = -1.0; // (Stage 881) its foam's foot, cm over its floor (-1: none)
			if (made != nullptr) {
				// What lies in it (Stage 30; lab/contents.hpp), in its own frame: its liquid's level in the room and
				// the vortex hanging from it, its sediment's flat section and pile. What is stirred up is in the
				// liquid, not on the floor.
				double *lie = &lies[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS) * SHAPE_BLOCK * 4];
				// (Stage 316, zone settling) a sludge of flocs is bulkier than a heap of grains: drawn as the heap its bulk would
				// make (its liquid in its pores; what is condensed, and so the level, as it is)
				const double sediment = (v.sediment_ml() + v.going_ml) * bulky(v); // (Stage 485: what lies on its floor; Stage 701: and what of it goes, drawn going)
				// (Stage 71) what stands in it displaces its liquid: the level the beaker alone would have with that more
				// (Stage 165) with its surface's shape, its liquid's own (to a part in a thousand of its length and of its
				// angles' cosines: a liquid warming keeps its pixels' histories between steps)
				const surface::Liquid of = optics_liquid(v.capillary_cm, v.wall_cos, v.dry_cos,
						v.pours_into >= 0 && !v.inverted && (v.pours_ml_s > 0.0 || v.drips_ml_s > 0.0)); // (Stage 172: a lip a stream runs over; Stage 174: or drops leave)
				sediment_parts = sediment_lie(*made, v, sediment, slope_of(v), true); // (Stage 473: its strata; Stage 476: what each is made of)
				const SedimentLie &lies_as = sediment_parts;
				contents::Lying l = contents::lying(*made, lie[3], std::max(v.condensed_ml - v.over_ml - sediment, 0.0) + v.displaced_ml + v.swell_ml, sediment, body.vortex, body.side, of, lies_as.slope, lies_as.apex, lies_as.level_cm3);
				// (Stage 554) a block whose liquid is all in its pores has none over it (none past a 200th of what it holds). Its
				// white stands up the glass as far as the liquid in it still climbs: as high as a floating pile's, drawn to its
				// surface's rim, as it comes to be a block, and no higher than itself once its pores are full
				double climbs = 0.0; // (cm; at the glass as the pass reads an edge there, EDGE_LEAST from it)
				if (v.block && l.solid && v.condensed_ml + v.displaced_ml - sediment / contents::PACKING < v.condensed_ml / 200.0) {
					l.liquid = false;
					if (v.liquid_ml > 0.0) {
						const contents::Lying afloat = contents::lying(*made, 0.0, v.condensed_ml + v.displaced_ml, 0.0, 0.0, body.side, of);
						const double rim = afloat.liquid_level + std::max({ afloat.edge_lo.over(5.0e-4), afloat.edge_hi.over(5.0e-4), 0.0 }) - contents::level_of(*made, 0.0, sediment / contents::PACKING);
						climbs = std::max(rim, 0.0) * std::clamp((1.0 - v.bed_share) / lab::flocs::constants().porosity, 0.0, 1.0);
					}
				}
				// Drawn to a sixty-fourth of a pixel (Stage 33): what lies in a vessel moves by less at every step of
				// the lab (a vortex nearing its size, a liquid losing vapour), and a pixel's rays are followed again
				// whenever what it looks through has moved at all. Nothing a sixty-fourth of a pixel can show is lost.
				const double grain = 2.0 * made->widest() / body.w / 64.0;
				const auto drawn = [&](double cm) { return std::round(cm / grain) * grain; };
				// layered (Stage 47): each layer a band of its own liquid, from the bottom. The layers lie level in the
				// room at any turn, as its surface does: a band's top is the level that holds the liquid of the layers
				// under it, as the surface is the one that holds all of it (in its frame, as lie[15]); tipped to pour,
				// its top layer is the one at the lip, and each under it reaches the lip as the level falls to it.
				std::vector<std::pair<double, double>> held; // (Stage 53) each layer's middle and its temperature, from the bottom
				int graded_set = 0; // (Stage 460) its band table's set and one, where its liquid's index is graded
				std::vector<std::pair<double, double>> right_kelvin; // (Stage 112) a split vessel's right's
				if (v.layers.size() > 1 && l.liquid) {
					// (Stage 112) a split vessel: its left's bands in its own set's table, its right's in a table of their
					// own, each side's level that which holds what lies under it at its share of the cross-section (its
					// surface film over both: each side's top band); its own table's last place names the right's set,
					// whose last place holds the partition's offset across (over the radius)
					const bool split = v.split > 0.0 && v.layers_right.size() > 1;
					double layered_ml = 0.0;
					for (const LayerView &layer : v.layers) {
						layered_ml += layer.solution_ml() + layer.off_ml; // (Stage 485: its solutes' volume, and what floats in it)
					}
					for (size_t k = 1; split && k < v.layers_right.size(); ++k) {
						layered_ml += v.layers_right[k].solution_ml();
					}
					layered_ml = std::max(layered_ml - v.over_ml, 0.0); // (Stage 645: what floats over its surface is in no band)
					const double liquid_cm3 = std::max(v.condensed_ml - v.over_ml - sediment, 0.0) + v.displaced_ml, scale = layered_ml > 0.0 ? liquid_cm3 / layered_ml : 0.0;
					// (Stage 208) each band's top the level of the surface's own shape holding what lies under it, as the surface
					// is that holding all of it: a lip it runs over stands its head over a flat surface's level, and a top
					// layer thinner than that was drawn under the ones beneath it, and came back as they merged
						// (Stage 455, GAME_SPEC §12.1 "A column drawn graded") and each band's colour within it: a profile by height, linear
						// about its middle, its slope its neighbours' differences limited (minmod: van Leer's MUSCL), so a band's mean colour is
						// its layer's and no height is past both neighbours. It runs on into a neighbour's by a share of that difference, (z -
						// middle) / (the neighbour's middle - its) times `alpha`, one for the band under it and one for the band over it,
						// fitted over the wavelengths (exact where one colour's amount varies). None into a neighbour across a boundary of
						// liquids that do not mix, nor past the column's ends: there a step, as before.
						// (Stage 537) Neighbouring layers of one liquid whose rows are the same to the bit are one band: how many layers
						// the simulation keeps an even part in changes from step to step (they split and join), what is there does not,
						// and every beam through the column was traced again at each. A band of several is known even: its colour and
						// its index run on into no neighbour's. `band_of`: each layer's band, from the bottom.
						std::vector<float> edges_drawn; // (Stage 564) the edges its column was drawn with in the scene before
						if (const float named = body.named != nullptr ? tag(fnv(body.named, std::strlen(body.named))) : tag(fnv(v.id.data(), v.id.size())); room.held) {
							const auto was = std::find_if(scene.held.begin(), scene.held.end(), [&](const OpticsScene::Held &e) { return e.id == named && !e.sets.empty(); });
							const size_t from = was != scene.held.end() ? static_cast<size_t>((was->sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW) : scene.rows.size();
							for (int k = 1; from + ROW <= scene.rows.size() && k < std::min(static_cast<int>(scene.rows[from]), MAX_BANDS); ++k) {
								edges_drawn.push_back(scene.rows[from + 2 + static_cast<size_t>(BAND_STRIDE * k)]);
							}
						}
						const auto bands_of = [&](const std::vector<LayerView> &side, double share, std::vector<float> &table, std::vector<std::pair<double, double>> &its_held, std::vector<size_t> &band_of) {
							// (Stage 758) a split side's film (its top cell, no liquid in it) is in no band: its liquid's top band runs on
							// over its level, as a whole vessel's does. As a band of its own (nothing in it), a column graded under it (Stage
							// 460) was traced without its surface, which came back as the sides joined (SM1: sides)
							const size_t film = share < 1.0 && side.size() > 1 && !(side.front().liquid_ml > 0.0) && !(side.front().off_ml > 0.0) ? 1 : 0;
							const size_t layers = std::min(side.size() - film, static_cast<size_t>(MAX_BANDS));
							table.assign(1 + BAND_STRIDE * layers, 0.0f);
							band_of.clear();
							std::vector<bool> joined(layers, false), even(layers, false); // (a band's colour may run on into the band's under it)
							std::vector<double> middles;
							std::vector<double> fronts(layers, 0.0); // (Stage 955) the front under each band, its half-width, mm (0: a step)
							double below = 0.0, under = -1e9, bottom = 0.0; // the layers' liquid under the layer, and its bottom level; its band's
							for (size_t k = 0; k < layers; ++k) {
								const LayerView &layer = side[side.size() - 1 - k]; // (the view lists them from the top)
								const int band_set = band_set_of(layer);
								below += layer.solution_ml() + layer.off_ml;
								const double over = k + 1 == layers ? 1e9 : drawn(contents::lying(*made, lie[3], (share < 1.0 ? below / share : below) * scale, sediment, 0.0, body.side, of, lies_as.slope, lies_as.apex, lies_as.level_cm3).liquid_level);
								// (its middle between its bottom and its top; the lowest's bottom the floor's, or its top where it is tipped
								// so far that its level lies under the floor's height)
								const double top = k + 1 == layers ? std::max(drawn(l.liquid_level), under) : std::max(over, under);
								const double from = k == 0 ? std::min(made->floor, top) : under;
								its_held.emplace_back(0.5 * (from + top), layer.celsius + 273.15);
								const LayerView *beneath = k > 0 ? &side[side.size() - k] : nullptr;
								const bool joins = beneath != nullptr && layer.liquid_ml > 0.0 && beneath->liquid_ml > 0.0 && !layer.apart;
								// (the band under it: only where it joins one; the lowest layer has none, and its index read past the table,
								// main's sanitizers, lay.8)
								const int under_set = joins && !middles.empty() ? static_cast<int>(table[1 + BAND_STRIDE * (middles.size() - 1)]) : band_set;
								const auto its = [&](const std::vector<float> &of_sets, int row, int which) { return of_sets.begin() + static_cast<std::ptrdiff_t>(which) * ROWS_PER_SET * row; };
								const float *here = &*its(rows, ROW, band_set), *there = &*its(rows, ROW, under_set);
								const float *here_lw = &*its(lwir, LWIR_ROW, band_set), *there_lw = &*its(lwir, LWIR_ROW, under_set);
								const bool same = joins && std::equal(here, here + ROWS_PER_SET * ROW, there) && std::equal(here_lw, here_lw + ROWS_PER_SET * LWIR_ROW, there_lw);
								// (Stage 564) and those a step of their rounding apart: a trace (nickel at 0.00014 M, a 10,000th apart) was one
								// number on both sides at one step of the lab and two at the next. An edge the scene before drew there stands
								// until its sides are the same
								const bool near = joins && !same && bands_near(here, there, ROW) && bands_near(here_lw, there_lw, LWIR_ROW) &&
										!(share == 1.0 && std::any_of(edges_drawn.begin(), edges_drawn.end(), [&](float e) { return std::abs(static_cast<double>(e) - under) < 0.5 * grain; }));
								if (same || near) {
									rows.resize(static_cast<size_t>(band_set * ROWS_PER_SET * ROW)); // (the last set, its own)
									lwir.resize(static_cast<size_t>(band_set * ROWS_PER_SET * LWIR_ROW));
									even[middles.size() - 1] = true; // (the band under it, which it joins)
								} else {
									bottom = from;
									middles.push_back(0.0);
									const size_t band = middles.size() - 1;
									table[1 + BAND_STRIDE * band] = static_cast<float>(band_set);
									table[2 + BAND_STRIDE * band] = static_cast<float>(under);
									joined[band] = joins;
									fronts[band] = joins ? layer.front_mm : 0.0;
								}
								const size_t band = middles.size() - 1;
								band_of.push_back(band);
								middles[band] = 0.5 * (bottom + top);
								table[3 + BAND_STRIDE * band] = static_cast<float>(std::max(over, under));
								table[4 + BAND_STRIDE * band] = static_cast<float>(middles[band]);
								under = std::max(over, under);
							}
							const size_t bands = middles.size();
							table.resize(1 + BAND_STRIDE * bands);
							table[0] = static_cast<float>(bands);
							for (size_t k = 0; k < bands; ++k) {
								const bool down = joined[k], up = k + 1 < bands && joined[k + 1];
								if (!down || !up || even[k]) {
									continue; // (an end, or a step beside it: its slope limited to none; or known even)
								}
								const float *at = &rows[static_cast<size_t>((static_cast<int>(table[1 + BAND_STRIDE * k]) * ROWS_PER_SET + LIQUID_ROW) * ROW)];
								const float *lo = &rows[static_cast<size_t>((static_cast<int>(table[1 + BAND_STRIDE * (k - 1)]) * ROWS_PER_SET + LIQUID_ROW) * ROW)];
								const float *hi = &rows[static_cast<size_t>((static_cast<int>(table[1 + BAND_STRIDE * (k + 1)]) * ROWS_PER_SET + LIQUID_ROW) * ROW)];
								const double m = middles[k], m_lo = middles[k - 1], m_hi = middles[k + 1];
								if (!(m_hi > m && m > m_lo)) {
									continue;
								}
								// (to a thousandth: a pixel's history is kept while a column stands)
								const auto alpha = [](double fit, double norm) { return norm > 0.0 ? std::round(std::clamp(fit / norm, 0.0, 1.0) * 1000.0) / 1000.0 : 0.0; };
								// (Stage 460: its index's too; Stage 537: by a fit of its own. One share for both moved with the colour of a
								// column whose solutes spread, and every ray through it was traced again at each step, its index as it was)
								for (const bool index : { false, true }) {
									const int from = index ? LIQUID_INDEX_ROW * ROW : 0; // (from its colour's row)
									double fit_up = 0.0, norm_up = 0.0, fit_down = 0.0, norm_down = 0.0;
									for (int i = 0; i < ROW; ++i) {
										const int j = from + i;
										const double d_up = (static_cast<double>(hi[j]) - at[j]) / (m_hi - m), d_down = (static_cast<double>(at[j]) - lo[j]) / (m - m_lo);
										const double slope = d_up * d_down > 0.0 ? (std::fabs(d_up) < std::fabs(d_down) ? d_up : d_down) : 0.0; // (minmod)
										fit_up += slope * d_up;
										norm_up += d_up * d_up;
										fit_down += slope * d_down;
										norm_down += d_down * d_down;
									}
									const size_t its_runs = 1 + static_cast<size_t>(index ? BAND_INDEX_RUNS : 4) + static_cast<size_t>(BAND_STRIDE) * k;
									table[its_runs] = static_cast<float>(alpha(fit_down, norm_down));
									table[its_runs + 1] = static_cast<float>(alpha(fit_up, norm_up));
								}
							}
							// (Stage 955, GAME_SPEC §12.1 "A front drawn") a front between two bands (Stage 909: held on their link) is drawn as
							// its profile: each band's colour runs on into the other's by 0.5 erfc(|z - boundary| / l) about it, l = 2
							// sqrt(D age) (the gradient across's, Stage 112), in place of the linear runs on that side. Its half-width is held
							// to an eighth of the thinner band's thickness (a band's middle then takes under a quarter of a percent of its
							// neighbour's, where the run on one side gives way to the other's), and l to 2 % (its pixels' histories kept while
							// it spreads slowly). A run below 0 is such a front's -l, cm.
							for (size_t k = 1; k < bands; ++k) {
								const double boundary = table[2 + BAND_STRIDE * k];
								const double thinner = 2.0 * std::min(middles[k] - boundary, boundary - middles[k - 1]);
								const double half = std::min(fronts[k] * 0.1, thinner / 8.0);
								if (!joined[k] || !(fronts[k] > 0.0) || !(half > 0.0)) {
									continue;
								}
								const float spread = static_cast<float>(std::exp(std::round(std::log(2.0 * half) / 0.02) * 0.02));
								table[5 + BAND_STRIDE * k] = -spread;
								table[6 + BAND_STRIDE * (k - 1)] = -spread;
							}
						};
					std::vector<float> table;
					std::vector<size_t> band_of; // (Stage 537: each layer's band, from the bottom)
					bands_of(v.layers, split ? v.split : 1.0, table, held, band_of);
					float *band_table = &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)];
					std::copy(table.begin(), table.end(), band_table);
					// (Stage 460, GAME_SPEC §12.3 "A gradient bends light") graded where two bands of one liquid (no boundary of
					// liquids that do not mix between them, neither a metal) differ in index: its rays then go by its bands' index
					for (size_t k = 1; k < band_of.size() && graded_set == 0; ++k) {
						const LayerView &layer = v.layers[v.layers.size() - 1 - k], &beneath = v.layers[v.layers.size() - k];
						if (!(layer.liquid_ml > 0.0) || !(beneath.liquid_ml > 0.0) || layer.apart) {
							continue;
						}
						const size_t a = static_cast<size_t>(table[1 + BAND_STRIDE * band_of[k]]) * ROWS_PER_SET * ROW, b = static_cast<size_t>(table[1 + BAND_STRIDE * band_of[k - 1]]) * ROWS_PER_SET * ROW;
						const float *k_a = &rows[a + LIQUID_K_ROW * ROW], *k_b = &rows[b + LIQUID_K_ROW * ROW];
						if (std::any_of(k_a, k_a + ROW, [](float x) { return x > 0.0f; }) || std::any_of(k_b, k_b + ROW, [](float x) { return x > 0.0f; })) {
							continue;
						}
						graded_set = std::equal(&rows[a + LIQUID_INDEX_ROW * ROW], &rows[a + LIQUID_INDEX_ROW * ROW] + ROW, &rows[b + LIQUID_INDEX_ROW * ROW]) ? 0 : set + 1;
					}
					// (Stage 127, GAME_SPEC §12.3: A vessel's liquids, each its own medium) its strata, from the bottom: a new one
					// where a layer meets the liquid under it at a boundary of liquids that do not mix (the layer's `apart`);
					// each one's index its own liquids' mean by volume, in its lowest band's set (its index row and its k row).
					// A liquid under a thousandth of a stratum is dissolved in it and not weighed; a stratum half a liquid
					// metal or more is the metal. A split vessel's are its left's.
					{
						struct Stratum {
							std::vector<std::pair<chem::SpeciesId, double>> ml;
							double all = 0.0, top = 0.0;
							int set = -1;
							Solutes solutes; // (Stage 460)
						};
						std::vector<Stratum> strata;
						for (size_t k = 0; k < band_of.size(); ++k) {
							const LayerView &layer = v.layers[v.layers.size() - 1 - k];
							if (!(layer.liquid_ml > 0.0)) {
								continue;
							}
							if (strata.empty() || (layer.apart && strata.size() < static_cast<size_t>(trace::STRATA_MOST))) {
								strata.emplace_back();
								strata.back().set = static_cast<int>(table[1 + BAND_STRIDE * band_of[k]]);
							}
							Stratum &stratum = strata.back();
							stratum.top = table[3 + BAND_STRIDE * band_of[k]]; // (a stratum ends where a band does: a boundary joins none)
							count_solutes(species_table, layer.contents, layer.solutes_mixing_ml, layer.liquids_mixing_ml, stratum.solutes);
							for (const SubstanceView &sv : layer.contents) {
								const chem::SpeciesId id = sv.wall || sv.phase != 'l' || !(sv.ml > 0.0) ? chem::SpeciesId{ -1 } : species_table.find(sv.species);
								if (id.index < 0) {
									continue;
								}
								auto held_ml = std::find_if(stratum.ml.begin(), stratum.ml.end(), [&](const auto &e) { return e.first.index == id.index; });
								if (held_ml == stratum.ml.end()) {
									stratum.ml.emplace_back(id, sv.ml);
								} else {
									held_ml->second += sv.ml;
								}
								stratum.all += sv.ml;
							}
						}
						if (strata.size() > 1) {
							const Spectrum &water_n = lit.refractive_index(species_table.find("water"));
							lie[STRATA_LIE] = static_cast<double>(strata.size());
							for (size_t j = 0; j < strata.size(); ++j) {
								const Stratum &stratum = strata[j];
								Spectrum clear_n{}, metal_n{}, metal_k{};
								double clear = 0.0, metal = 0.0;
								for (const auto &[id, ml] : stratum.ml) {
									const Spectrum &n = lit.refractive_index(id), &k = lit.extinction_index(id);
									if (ml < 1e-3 * stratum.all || n[0] == 1.0) {
										continue; // (dissolved in it; or of no index known)
									}
									const bool is = is_metal(lit, id);
									const double share = index_share(ml, stratum.all); // (to a thousandth: a pixel's history is kept while it stands)
									for (size_t i = 0; i < n.size(); ++i) {
										(is ? metal_n : clear_n)[i] += share * n[i];
										metal_k[i] += is ? share * k[i] : 0.0;
									}
									(is ? metal : clear) += share;
								}
								const bool is = metal > 0.0 && metal >= clear;
								float *stratum_n = &rows[static_cast<size_t>((stratum.set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
								float *stratum_k = &rows[static_cast<size_t>((stratum.set * ROWS_PER_SET + LIQUID_K_ROW) * ROW)];
								for (size_t i = 0; i < water_n.size(); ++i) {
									stratum_n[i] = static_cast<float>(is ? metal_n[i] / metal : clear > 0.0 ? clear_n[i] / clear : water_n[i]);
									stratum_k[i] = static_cast<float>(is ? metal_k[i] / metal : 0.0);
								}
								if (!is) {
									add_solutes(stratum.solutes, water_n, stratum_n); // (Stage 460)
								}
								// (in the long-wave water's; a metal's its reddest measured, as the body's own: Stage 78)
								float *stratum_lw = &lwir[static_cast<size_t>(stratum.set * ROWS_PER_SET * LWIR_ROW)];
								for (int i = 0; i < LWIR_ROW; ++i) {
									stratum_lw[LIQUID_INDEX_ROW * LWIR_ROW + i] = is ? stratum_n[water_n.size() - 1] : static_cast<float>(media.water_n[static_cast<size_t>(i)]);
									stratum_lw[LIQUID_K_ROW * LWIR_ROW + i] = is ? stratum_k[water_n.size() - 1] : 0.0f;
								}
								if (j + 1 < strata.size()) {
									lie[STRATA_LIE + 1 + j] = stratum.top;
								}
								lie[STRATA_SETS + j] = static_cast<double>(stratum.set);
							}
						}
					}
					if (split) {
						std::vector<float> right;
						std::vector<std::pair<double, double>> right_held;
						std::vector<size_t> right_band_of;
						bands_of(v.layers_right, 1.0 - v.split, right, right_held, right_band_of);
						const int right_set = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW);
						rows.resize(static_cast<size_t>((right_set + 1) * ROWS_PER_SET * ROW), 0.0f);
						lwir.resize(static_cast<size_t>((right_set + 1) * ROWS_PER_SET * LWIR_ROW), 0.0f);
						lw = &lwir[static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW)]; // (the resize moves it)
						float *right_table = &rows[static_cast<size_t>((right_set * ROWS_PER_SET + BANDS_ROW) * ROW)];
						std::copy(right.begin(), right.end(), right_table);
						right_table[ROW - 1] = static_cast<float>(chem::split_offset(v.split));
						// its gradient across (Stage 112): the profile's scale, cm (to 2 %: a gradient spreading slowly keeps its
						// pixels' histories between steps), and the share of the difference in each side's liquid
						float *profile = &rows[static_cast<size_t>((right_set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
						profile[0] = static_cast<float>(v.across_mm > 0.0 ? std::exp(std::round(std::log(v.across_mm * 0.1) / 0.02) * 0.02) : 0.0);
						profile[1] = static_cast<float>(std::round(v.across_left * 1000.0) / 1000.0);
						profile[2] = static_cast<float>(std::round(v.across_right * 1000.0) / 1000.0);
						rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW + ROW - 1)] = static_cast<float>(right_set);
						// its right's temperatures by height (Stage 53's contents' table, in the right's set)
						if (right_held.size() > 1) {
							const size_t temps = static_cast<size_t>((right_set * ROWS_PER_SET + TEMPS_ROW) * ROW);
							rows[temps + TEMPS_CONTENTS] = static_cast<float>(right_held.size());
							for (size_t k = 0; k < right_held.size(); ++k) {
								rows[temps + TEMPS_CONTENTS + 1 + 2 * k] = static_cast<float>(right_held[k].first);
								rows[temps + TEMPS_CONTENTS + 2 + 2 * k] = static_cast<float>(right_held[k].second);
							}
							right_kelvin = right_held;
						}
						right_sets = { right_set };
						for (size_t k = 0; k < right.size() / BAND_STRIDE; ++k) {
							right_sets.push_back(static_cast<int>(right[1 + BAND_STRIDE * k]));
						}
						for (size_t k = 0; k < table.size() / BAND_STRIDE; ++k) {
							right_sets.push_back(static_cast<int>(table[1 + BAND_STRIDE * k])); // (the left's bands too: each band's colour is in the body's signature)
						}
					} else { // (Stage 564) one column's bands as well: their colours drifted with no pixel told, their indices held by nothing
						for (size_t k = 0; k < table.size() / BAND_STRIDE; ++k) {
							right_sets.push_back(static_cast<int>(table[1 + BAND_STRIDE * k]));
						}
					}
					// (the rows grew: the body's own rows are where they are now, not where they were)
					liquid = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
					solid = &rows[static_cast<size_t>((set * ROWS_PER_SET + SOLID_ROW) * ROW)];
					wall = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_ROW) * ROW)];
					liquid_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
					wall_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW)];
				}
				// (Stage 716, GAME_SPEC §13.4 What it brings, where it lands) its drops' plumes: their mixes' sets, and sets of their
				// own: the first's liquid row holds the grid's size, where it lies (its left from the vessel's axis, its cells' width
				// and height, cm, from the surface's level down), the vessel's half width about it (cm), its mixes' sets; from its
				// next row on, each cell's four bands' columns (cm, [z][x][band]). Its own band table's last place names that set
				// under nought (a split vessel's right's over it: a split vessel draws none)
				if (!v.plume.columns.empty() && l.liquid && !(v.split > 0.0) && v.plume.mixes.size() == PLUME_SHARES.size() &&
				    v.plume.columns.size() == static_cast<size_t>(v.plume.nx * v.plume.nz * 4)) {
					std::array<int, PLUME_SHARES.size()> knots{};
					for (size_t k = 0; k < knots.size(); ++k) {
						knots[k] = band_set_of(v.plume.mixes[k]);
					}
					const int own = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW);
					const int sets = static_cast<int>((ROW + v.plume.columns.size() + ROWS_PER_SET * ROW - 1) / (ROWS_PER_SET * ROW));
					rows.resize(static_cast<size_t>((own + sets) * ROWS_PER_SET * ROW), 0.0f);
					lwir.resize(static_cast<size_t>((own + sets) * ROWS_PER_SET * LWIR_ROW), 0.0f);
					lw = &lwir[static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW)]; // (the resize moves it)
					float *head = &rows[static_cast<size_t>((own * ROWS_PER_SET + LIQUID_ROW) * ROW)];
					head[0] = static_cast<float>(v.plume.nx);
					head[1] = static_cast<float>(v.plume.nz);
					head[2] = static_cast<float>(v.plume.left_cm);
					head[3] = static_cast<float>(v.plume.cell_cm);
					head[4] = static_cast<float>(drawn(l.liquid_level - v.plume.top_cm)); // (Stage 1190: a stirred one's from its cone)
					head[5] = static_cast<float>(v.plume.cell_h_cm);
					head[6] = static_cast<float>(v.plume.half_cm);
					for (size_t k = 0; k < knots.size(); ++k) {
						head[7 + k] = static_cast<float>(knots[k]);
						right_sets.push_back(knots[k]);
					}
					std::copy(v.plume.columns.begin(), v.plume.columns.end(), head + ROW);
					rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW + ROW - 1)] = static_cast<float>(-own);
					for (int k = 0; k < sets; ++k) {
						right_sets.push_back(own + k); // (its grid's rows in the body's signature: it moves as its plumes do)
					}
					liquid = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
					solid = &rows[static_cast<size_t>((set * ROWS_PER_SET + SOLID_ROW) * ROW)];
					wall = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_ROW) * ROW)];
					liquid_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
					wall_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW)];
				}
				lie[2] = 1.0;
				lie[12] = l.up_x;
				lie[13] = l.up_y;
				lie[14] = l.liquid ? 1.0 : 0.0;
				// (Stage 636, O52) a liquid's level and vortex are laid only where there is a liquid: nothing reads them else, and
				// a block's ice and brine moved them by a hair at every step, its whole body then told it had changed
				const double wet = l.liquid ? 1.0 : 0.0;
				lie[15] = wet * drawn(l.liquid_level);
				lie[16] = wet * drawn(l.vortex.height);
				lie[17] = wet * drawn(l.vortex.across);
				lie[18] = wet * drawn(l.vortex.deep);
				lie[19] = l.solid && !(bed > 0.0) ? 1.0 : 0.0; // (Stage 490: a bed seen through is no sediment to a ray, but a haze)
				if (lie[19] > 0.5 && !v.block && !grains.empty() && [&] { double g = 0.0; for (const Grains &gr : grains) { g += gr.g; } return g >= solid_g * (1.0 - 1e-12); }()) {
					// (Stage 891) a thin one covers its floor by its depth: its first grains not all of it at once
					double shadows = 0.0, volume = 0.0;
					bool all = true;
					for (const Grains &gr : grains) {
						const double d = gr.size_um * 1e-4;
						all = all && d > 0.0 && gr.particles > 0.0;
						shadows += gr.particles * PI * d * d / 4.0;
						volume += gr.particles * PI * d * d * d / 6.0;
					}
					const double depth = std::max(l.solid_level - l.lowest, 0.0);
					const double thick = all && volume > 0.0 ? std::min(PACKING / bulky(v), PACKING) * shadows / volume * depth : BED_OPAQUE;
					if (thick < BED_OPAQUE) {
						const double open = std::round(chem::portable::exp(-thick) * COVER_STEPS) / COVER_STEPS;
						lie[19] = 1.0 + COVER_SPAN * open;
					}
				}
				lie[20] = wet * drawn(l.vortex.x);
				lie[21] = wet * drawn(l.vortex.y);
				lie[22] = drawn(l.solid_level + climbs);
				lie[23] = drawn(l.pile.height);
				lie[24] = drawn(l.pile.across);
				lie[25] = drawn(l.pile.deep);
				lie[26] = drawn(l.pile.x);
				lie[27] = drawn(l.pile.y);
				// (Stage 554) a block turns with its vessel: level in its own frame, as it froze
				const double bed_turn = v.block && lie[3] != 0.0 ? 0.0 : lie[3];
				if (v.block && lie[3] != 0.0 && l.solid) {
					lie[19] = 2.0;
					lie[22] = drawn(contents::level_of(*made, bed_turn, sediment / contents::PACKING) + climbs);
					std::fill(lie + 23, lie + 28, 0.0);
				}
				// (Stage 485, GAME_SPEC §11 What floats) what lies off its floor: each slab between the levels that hold what its
				// span stands over (its solids' gaps and all), the surface's own the liquid's; past SLABS_MOST, the thinnest not drawn
				slabs.clear();
				for (const ItemView::Slab &slab : v.slabs) {
					slabs.push_back(&slab);
				}
				while (slabs.size() > static_cast<size_t>(SLABS_MOST)) {
					slabs.erase(std::min_element(slabs.begin(), slabs.end(), [](const auto *a, const auto *b) { return a->to_ml - a->from_ml < b->to_ml - b->from_ml; }));
				}
				std::fill(lie + RAFT_LIE, lie + RAFT_LIE + 8, 0.0);
				lie[RAFT_LIE + 7] = l.liquid && v.over_ml > 0.0 ? 1.0 : 0.0; // (its slabs' levels their own over its surface)
				for (size_t k = 0; l.liquid && k < slabs.size(); ++k) {
					// (as its bands' tops are found: the level that holds what lies under it over the sediment, with what stands in
					// it, so that a slab on an interface lies where its picture's is)
					const double over_floor = v.condensed_ml - v.over_ml - v.sediment_ml(), stands = over_floor > 0.0 ? (std::max(v.condensed_ml - v.over_ml - sediment, 0.0) + v.displaced_ml) / over_floor : 0.0;
					const double waterline = v.condensed_ml - v.over_ml; // (Stage 645: what floats over its surface stands over it)
					const auto holds = [&](double ml) {
						if (ml + 1e-6 * v.condensed_ml >= waterline) {
							// (Stage 645) over its surface: as much more of the vessel's room over it (else as before, over all)
							return v.over_ml > 0.0 ? contents::level_of(*made, lie[3], contents::below(*made, lie[3], l.liquid_level) + std::max(ml - waterline, 0.0)) : l.liquid_level + 1.0;
						}
						const double under_ml = (ml - v.sediment_ml()) * stands;
						if (l.vortex.height > 0.0 && under_ml > 0.0) {
							// (Stage 554) stirred, its surface stands higher round its vortex, and so does what floats in it: the level
							// with this much under it, but the vortex's own part of it (a cone, its tip down), as its surface is found.
							// (As if flat, the first speck to float in a slowing bath was drawn a centimetre thick)
							const double cone = PI / 3.0 * l.vortex.across * l.vortex.deep * l.vortex.height, every_ml = std::max(v.condensed_ml - v.over_ml - sediment, 0.0) + v.displaced_ml;
							const auto held_under = [&](double level) {
								const double part = std::clamp(1.0 - (l.liquid_level - level) / l.vortex.height, 0.0, 1.0);
								return contents::below(*made, lie[3], level) - cone * part * part * part;
							};
							const double most = held_under(l.liquid_level) - (every_ml - under_ml);
							double lo = l.lowest, hi = l.liquid_level;
							for (int i = 0; i < 40; ++i) {
								const double mid = 0.5 * (lo + hi);
								(held_under(mid) > most ? hi : lo) = mid;
							}
							return hi;
						}
						return under_ml > 0.0 ? contents::lying(*made, lie[3], under_ml, sediment, 0.0, body.side, of, lies_as.slope, lies_as.apex, lies_as.level_cm3).liquid_level : contents::level_of(*made, lie[3], ml);
					};
					lie[SLABS_LIE + 2 * static_cast<int>(k)] = drawn(holds(slabs[k]->from_ml));
					lie[SLABS_LIE + 2 * static_cast<int>(k) + 1] = drawn(holds(slabs[k]->to_ml));
					// (Stage 1752, SM1) one that stands on the floor, its top come down to its liquid's rim at the glass: white to the
					// rim from there on, as it is with nothing over its surface, and as the block it comes to be (Stage 554)
					if (v.over_ml > 0.0 && !(slabs[k]->from_ml > 0.0) && slabs[k]->to_ml > waterline && !(slabs[k]->slope > 0.0)) {
						const double rim = std::max({ l.edge_lo.over(5.0e-4), l.edge_hi.over(5.0e-4), 0.0 });
						lie[SLABS_LIE + 2 * static_cast<int>(k) + 1] = std::max(lie[SLABS_LIE + 2 * static_cast<int>(k) + 1], drawn(l.liquid_level + rim));
					}
					// (Stage 645, GAME_SPEC §11 What floats) floating at its surface, the heap it stood as on its floor (a heap's
					// angle of repose is its grains' friction, not their weight): its flat part and the cone over it, as it would
					// lie alone on the floor, lifted to where it floats
					if (slabs[k]->slope > 0.0 && slabs[k]->to_ml > slabs[k]->from_ml) {
						const double solids_cm3 = (slabs[k]->to_ml - slabs[k]->from_ml) * contents::PACKING;
						const contents::Stack st = contents::stack_of(*made, { contents::Deposit{ solids_cm3, slabs[k]->apex, slabs[k]->slope, false } });
						const contents::Lying alone = contents::lying(*made, lie[3], 0.0, solids_cm3, 0.0, body.side, of, st.slope, st.apex, st.level_cm3);
						if (alone.solid && alone.pile.height > 0.0) {
							const double flat = holds(slabs[k]->from_ml + contents::below(*made, lie[3], alone.solid_level)), lift = flat - alone.solid_level;
							lie[SLABS_LIE + 2 * static_cast<int>(k) + 1] = drawn(flat);
							lie[RAFT_LIE + 3] = drawn(flat);
							lie[RAFT_LIE + 6] = static_cast<double>(k);
							lie[RAFT_LIE] = drawn(alone.pile.height);
							lie[RAFT_LIE + 1] = drawn(alone.pile.across);
							lie[RAFT_LIE + 2] = drawn(alone.pile.deep);
							lie[RAFT_LIE + 4] = drawn(alone.pile.x + alone.up_x * lift);
							lie[RAFT_LIE + 5] = drawn(alone.pile.y + alone.up_y * lift);
						}
					}
				}
				if (!l.liquid) {
					slabs.clear();
				}
				if (l.solid && (!sediment_parts.bands.empty() || !sediment_parts.pile.empty())) {
					// (Stage 476) each band's top: the level that holds its bulk and every band's under it, as the sediment's
					// level holds all of them (the top band's that); past SEDIMENT_SETS - 1 bands, the lowest made one
					while (sediment_parts.bands.size() > static_cast<size_t>(SEDIMENT_SETS - 1)) {
						for (const SedimentLie::Solid &s : sediment_parts.bands[0].solids) {
							sediment_parts.bands[1].solids.push_back(s);
						}
						sediment_parts.bands.erase(sediment_parts.bands.begin());
					}
					const double level_cm3 = sediment_parts.slope <= 0.0 ? sediment : sediment_parts.level_cm3;
					for (size_t j = 0; j < sediment_parts.bands.size(); ++j) {
						sediment_tops.push_back(j + 1 == sediment_parts.bands.size() ? lie[22] : drawn(contents::level_of(*made, bed_turn, sediment_parts.bands[j].top * level_cm3 / contents::PACKING)));
					}
				} else {
					sediment_parts = SedimentLie{};
				}
				// (Stage 165) its liquid's surface's shape (an arc is as wide as it is high at least, drawn too)
				const bool shaped_surface = l.liquid && (l.pooled || l.edge_lo.height != 0.0 || l.edge_hi.height != 0.0);
				double *surface = lie + SURFACE_LIE;
				std::fill(surface, surface + 12, 0.0);
				if (shaped_surface) {
					surface[0] = l.pooled ? 2.0 : 1.0;
					surface[10] = drawn(l.foot_x);
					surface[11] = drawn(l.foot_y);
					// (Stage 215: a foot slid to the glass is drawn within it, its grain down, not past it; and its edge no
					// wider than it, so a narrow vessel's cap ends at its axis)
					const auto within = [&](double cm) { return l.sliding ? std::floor(cm / grain) * grain : drawn(cm); };
					surface[4] = std::max(within(l.foot_across), grain);
					surface[5] = std::max(within(l.foot_deep), grain);
					surface[6] = drawn(l.edge_lo.height);
					surface[7] = std::max(drawn(l.edge_lo.width), std::fabs(surface[6]));
					surface[8] = drawn(l.edge_hi.height);
					surface[9] = std::max(drawn(l.edge_hi.width), std::fabs(surface[8]));
					if (l.sliding) {
						surface[7] = std::min(surface[7], std::max(surface[4], std::fabs(surface[6])));
						surface[9] = std::min(surface[9], std::max(surface[4], std::fabs(surface[8])));
					}
					surface[1] = std::min(std::min(surface[6], surface[8]), 0.0);
					surface[2] = std::max(std::max(surface[6], surface[8]), 0.0);
					// (and whether it holds liquid says which: 2 a surface nowhere under its level, 3 one that may be)
					lie[14] = l.pooled || surface[1] < 0.0 ? 3.0 : 2.0;
				}
				surface[3] = static_cast<double>(graded_set); // (Stage 460: its spare number)
				// (Stage 53) its parts' temperatures by height: its wall's rings, each at its own; its layers, each at its
				// own (a vessel of one layer: its one temperature, the body's)
				if (!(body.kelvin > 0.0)) {
					const size_t temps = static_cast<size_t>((set * ROWS_PER_SET + TEMPS_ROW) * ROW);
					// (the signature a weighted mean, on the scale of one temperature: a pixel's key is a float's sum, and a
					// larger term would drown its others)
					double hottest = v.celsius + 273.15, signature = hottest, weights = 1.0;
					int n = 0;
					const std::vector<walls::Ring> rings = made != nullptr && v.wall_split_cm > 0.0 ? walls::rings_at(*made, v.wall_split_cm) : rings_cut(made); // (Stage 591)
					if (!v.wall_profile.empty() && v.wall_profile.size() <= static_cast<size_t>(MAX_RINGS) + 1) {
						// (Stage 591) its glass by its profile, height by height
						rows[temps] = static_cast<float>(v.wall_profile.size());
						for (size_t k = 0; k < v.wall_profile.size(); ++k) {
							const double kelvin = v.wall_profile[k].second + 273.15;
							rows[temps + 1 + 2 * k] = static_cast<float>(v.wall_profile[k].first);
							rows[temps + 2 + 2 * k] = static_cast<float>(kelvin);
							hottest = std::max(hottest, kelvin);
							signature += kelvin * (1.0 + 0.0137 * ++n);
							weights += 1.0 + 0.0137 * n;
						}
					} else if (!rings.empty() && v.wall_c.size() == rings.size() && rings.size() <= static_cast<size_t>(MAX_RINGS) + 1) {
						rows[temps] = static_cast<float>(rings.size());
						for (size_t k = 0; k < rings.size(); ++k) {
							const double kelvin = v.wall_c[k] + 273.15;
							rows[temps + 1 + 2 * k] = static_cast<float>(0.5 * (rings[k].from + rings[k].to));
							rows[temps + 2 + 2 * k] = static_cast<float>(kelvin);
							hottest = std::max(hottest, kelvin);
							signature += kelvin * (1.0 + 0.0137 * ++n);
							weights += 1.0 + 0.0137 * n;
						}
					}
					if (held.size() > 1) {
						rows[temps + TEMPS_CONTENTS] = static_cast<float>(held.size());
						for (size_t k = 0; k < held.size(); ++k) {
							rows[temps + TEMPS_CONTENTS + 1 + 2 * k] = static_cast<float>(held[k].first);
							rows[temps + TEMPS_CONTENTS + 2 + 2 * k] = static_cast<float>(held[k].second);
							hottest = std::max(hottest, held[k].second);
							signature += held[k].second * (1.0 + 0.0137 * ++n);
							weights += 1.0 + 0.0137 * n;
						}
					}
					for (const auto &[middle, kelvin] : right_kelvin) { // (Stage 112) a split vessel's right's layers
						hottest = std::max(hottest, kelvin);
						signature += kelvin * (1.0 + 0.0137 * ++n);
						weights += 1.0 + 0.0137 * n;
					}
					rows[temps + TEMPS_HOTTEST] = static_cast<float>(hottest);
					rows[temps + TEMPS_HOTTEST + 1] = static_cast<float>(signature / weights);
				}
				// (Stage 881, GAME_SPEC §11 Foam) a soap's foam: the top of its swollen contents as deep as its foam, from its foot
				// (cm over its floor) up
				if (v.foam_ml > 0.0 && l.liquid) {
					// (the level its contents would stand at without it, found as its surface is: it lies on what is under it)
					const contents::Lying unfoamed = contents::lying(*made, lie[3], std::max(std::max(v.condensed_ml - v.over_ml - sediment, 0.0) + v.displaced_ml + v.swell_ml - v.foam_ml, 0.0), sediment, body.vortex, body.side, of, lies_as.slope, lies_as.apex, lies_as.level_cm3);
					foam_foot_cm = std::max(drawn(unfoamed.liquid_level) - v.floor_mm / 10.0, 0.0);
				}
			}
			const double aspect = static_cast<double>(body.h) / body.w;
			const double d_cm = made ? 2.0 * made->widest() : std::cbrt(4.0 * (v.volume_ml > 0.0 ? v.volume_ml : 1.0) / (PI * aspect));
			const double cm_per_px = body.tubing != nullptr ? 1.0 / px_per_cm : d_cm / body.w; // (Stage 96: a tube at the room's scale)
			const double floor_cm2 = PI * d_cm * d_cm / 4.0;
			put(at + FORM, 1, cm_per_px);
			if (room.refraction && glass) {
				// its glass: as thick as its vessel is made (ISO 3819's walls, docs/DATA_SOURCES.md), not its
				// heat's mass spread thin; a wall as thick as the vessel is wide is glass all through
				put(at + REFRACT, 0, body.tubing != nullptr ? 100.0 * body.tubing->wall : made != nullptr && body.shaped != nullptr ? made->wall : v.wall_mm / 10.0);
			}
			// its floor: glass all through, as high as it is thick (at most the vessel's height); what it holds
			// rests on it
			const double floor_cm = glass && body.tubing == nullptr ? std::min(made != nullptr && body.shaped != nullptr ? made->floor : v.floor_mm / 10.0, d_cm * aspect) : 0.0;
			put(at + REFRACT, 2, floor_cm);
			put(at + REFRACT, 3, room.refraction ? 1.0 : 0.0);
			if (v.liquid_ml > 0.0 && body.tubing == nullptr) { // (a tube's liquid lies along it: its slugs)
				// its level: where the inside below holds what is condensed (a cone fills faster as it narrows)
				// upside down (Stage 27), it lies from its mouth, now at the bottom
				// (Stage 171) drawn to a sixty-fourth of a pixel, as what lies in it is (Stage 33): a warming liquid's
				// condensed volume moves it by some 5e-5 of a row a frame, and every move traced again the beams of the
				// pixels whose rays pass near it and started their histories again (the steaming bath's 900 a frame)
				double level_row = bottom - (made && body.flipped ? made->head_inverted(v.condensed_ml) : made ? made->level(v.condensed_ml) : floor_cm + v.condensed_ml / floor_cm2) / cm_per_px;
				// (Stage 490) a bed seen through whose pores its liquid does not fill: wet under the level its liquid stands at in
				// them (the bed's bulk that holds it), dry over it (an opaque bed hid the liquid wherever it was)
				const Bed laid = bed_of(v);
				const double bulk = laid.bulk, pores = laid.pores;
				if (bed > 0.0 && made && !body.flipped && pores > 0.0 && v.liquid_ml < pores) {
					// (its capillary fringe within that: in a vessel that does not drain, Jurin's rise is over a water table its
					// pores' water stands over, not over this level; a drained bed's, a filter cake's, is its liquid's, the lab's)
					level_row = bottom - std::min(made->level(v.liquid_ml * bulk / pores), made->level(bulk)) / cm_per_px;
				}
				put(at + FORM, 2, std::round(level_row * 64.0) / 64.0);
			}
			// what the liquid holds up of its solids (Stage 32), and what lies at rest
			const double held_up = v.liquid_ml > 0.0 ? std::min(std::max(v.suspended, 0.0), 1.0) : 0.0, at_rest = ((v.off_ml > 0.0 ? v.sediment_ml() : (1.0 - held_up) * solid_ml) + v.going_ml) * bulky(v); // (a sludge's bulk, above; Stage 701: and what goes)
			if (solid_ml > 0.0 && held_up > 0.0) {
				// stirred up: every particle shades its own cross-section, twice over. (Stage 316) Let go, they settle as
				// their column's layers hold them: by height, each sample a share of their mean (to 3 % in its logarithm,
				// none under a ten-thousandth: a cloud settling by a hair keeps its pixels' histories)
				// (Stage 485) its sinking solids' and its rising ones', each by its part of what is held up (none given: mixed
				// through)
				std::vector<float> by_height = v.held_by_height;
				if (v.rise_held > 0.0 && (!v.held_by_height.empty() || !v.rise_by_height.empty())) {
					by_height.assign(static_cast<size_t>(ItemView::HELD_SAMPLES), 0.0f);
					const auto at_k = [](const std::vector<float> &s, size_t k) { return s.empty() ? 1.0f : s[k * s.size() / static_cast<size_t>(ItemView::HELD_SAMPLES)]; };
					for (size_t k = 0; k < by_height.size(); ++k) {
						by_height[k] = static_cast<float>((1.0 - v.rise_held) * at_k(v.held_by_height, k) + v.rise_held * at_k(v.rise_by_height, k));
					}
				}
				if (!by_height.empty() && !body.flipped) {
					float *held = &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW + HELD_AT)];
					for (int k = 0; k < HELD_SAMPLES; ++k) {
						const double x = by_height[static_cast<size_t>(k) * by_height.size() / HELD_SAMPLES];
						held[k] = x > 1e-4 ? static_cast<float>(std::exp(std::round(std::log(x) / 0.03) * 0.03)) : 0.0f;
						held_exact[static_cast<size_t>(k)] = x > 1e-4 ? static_cast<float>(x) : 0.0f;
					}
					// its w its samples a row (> 0: drawn by height): HELD_SAMPLES over its liquid's depth in rows, its floor's
					// row and its level's as the pass reads them (so held_at reads its level alone)
					const auto got = [&](int vec, int part) { return t[static_cast<size_t>(vec) * 4 + static_cast<size_t>(part)]; };
					const float floor_row = got(at + RECT, 1) + got(at + RECT, 3) - got(at + REFRACT, 2) / got(at + FORM, 1);
					put(at + FLOCS_DRAWN, 3, static_cast<float>(HELD_SAMPLES) / std::max(floor_row - got(at + FORM, 2), 1.0e-3f));
				}
				// (zone settling) clumped, its fine grains shade less than apart: a floc of fractal dimension D over 2 shades its
				// own cross-section, (d/a)^(2 - D) of its grains' (to a hundredth in the exponent: a floc growing by a hair keeps
				// its pixels' histories)
				const double clumped = v.floc_um > v.grain_um && v.grain_um > 0.0 ? std::exp(std::round(100.0 * (2.0 - lab::flocs::constants().fractal) * std::log(v.floc_um / v.grain_um)) / 100.0) : 1.0;
				const double shades = 1.0 - std::clamp(v.flocs_shade >= 0.0 ? v.flocs_shade : v.fine_share, 0.0, 1.0) * (1.0 - std::min(clumped, 1.0));
				// (Stage 457) each solid whose grains' index is known by Mie in its liquid at 550 nm, its extinction less what its
				// grains throw forward (Q_ext - g Q_sca: Stage 45's for bubbles, Joseph, Wiscombe and Weinman's delta scaling): what
				// goes on with the light within the forward peak is not taken from it. To a thousandth, by the grain's size
				double extinction_cm2 = EXTINCTION_EFFICIENCY * cross_section_cm2;
				std::vector<Grains> up; // (Stage 500: each of the cloud's solids, its own grains)
				if (own_cloud) {
					extinction_cm2 = 0.0;
					for (const SedimentLie::Solid &s : cloud) {
						const auto in = std::find_if(v.contents.begin(), v.contents.end(), [&](const SubstanceView &sv) { return !sv.wall && sv.phase == 's' && sv.species == s.species && sv.particles > 0; });
						if (in == v.contents.end()) {
							continue;
						}
						const double size = own_size(s, v.held_sizes.empty() ? in->size_um : 0.0), cm = size * 1e-4;
						const double n = cm > 0.0 ? s.cm3 / (PI / 6.0 * cm * cm * cm) : 0.0;
						extinction_cm2 += EXTINCTION_EFFICIENCY * n * PI * cm * cm / 4.0;
						const auto of = std::find_if(grains.begin(), grains.end(), [&](const Grains &gr) { return std::string_view(species_table.species(gr.id).id) == s.species; });
						if (of != grains.end()) {
							up.push_back(*of);
							up.back().size_um = size;
							up.back().particles = n;
						}
					}
				}
				for (const Grains &gr : own_cloud ? up : grains) {
					if (gr.n > 0.0 && gr.size_um > 0.0 && liquid_n > 1.0) {
						const double cm = gr.size_um * 1e-4, area = gr.particles * PI * cm * cm / 4.0;
						const mie::Scattering m = mie::sphere_kept(PI * std::min(gr.size_um, mie::RAYS_UM) * 1000.0 * liquid_n / 550.0, gr.n / liquid_n);
						const double q = std::round((m.q_ext - m.g * m.q_sca) * 1000.0) / 1000.0;
						extinction_cm2 += area * (q - EXTINCTION_EFFICIENCY);
					}
				}
				// (Stage 500: of several solids, what is held up is the cloud's own grains, not a share of all of theirs)
				// (Stage 1746: a first liquid part of its way in has as much of them, as thick as the lab's; all of them in the
				// first of it were black)
				const double haze = (own_cloud ? 1.0 : held_up) * shades * std::max(extinction_cm2, 0.0) * v.brought / v.liquid_ml;
				// (Stage 316, GAME_SPEC §11 A precipitate's flocs) clumped, its flocs drawn falling, each at its true size: its
				// solids' haze (MORE's x, under its front) is then theirs, drawn as bubbles are, at their number, radius and
				// fall (as finely as bubbles')
				const double floc_cm = v.floc_um * 1e-4;
				if (!body.flipped && v.flocs_per_ml > 0.0 && v.floc_um > 2.0 * v.grain_um && v.fine_share > 0.5 && v.floc_mm_s > 0.0) {
					const auto fine = [](double x) { return x > 0.0 ? std::exp(std::round(std::log(x) / 0.001) * 0.001) : 0.0; };
					put(at + FLOCS_DRAWN, 0, fine(v.flocs_per_ml));
					put(at + FLOCS_DRAWN, 1, std::round(0.5 * floc_cm * 1e5) / 1e5);
					put(at + FLOCS_DRAWN, 2, std::round(v.floc_mm_s * 0.1 * 1e5) / 1e5);
				}
				put(at + MORE, 0, haze);
			}
			// (Stage 560, GAME_SPEC §11 A cloud of drops) two liquids, one in drops in the other: a haze where they are, by height,
			// of their transport scattering (1.5 phi (1 - phi) / d by each zone's drops, times Q_ext - g Q_sca by Mie in the liquid
			// around them: drops all but touching turn aside as little as drops all but none); what was shaken in and, at the
			// boundary they merge over, what their front has gathered. With solids held up, over theirs
			if (v.drops && !body.flipped && made != nullptr && v.condensed_ml > 0.0) {
				const ItemView::Drops &d = *v.drops;
				const double around_n = d.rising ? d.dense_n : d.light_n, drop_n = d.rising ? d.light_n : d.dense_n;
				const auto turned = [&](double share, double mm) { // 1/cm
					if (!(mm > 0.0) || !(around_n > 0.0) || !(drop_n > 0.0)) {
						return 0.0;
					}
					const double um = std::exp(std::round(std::log(mm * 1e3) / 0.02) * 0.02); // (Mie's series kept by size)
					const mie::Scattering m = mie::sphere_kept(PI * std::min(um, mie::RAYS_UM) * 1000.0 * around_n / 550.0, drop_n / around_n);
					return 1.5 * share * (1.0 - share) / (mm * 0.1) * std::max(m.q_ext - m.g * m.q_sca, 0.0);
				};
				const double packed = std::clamp(d.packed_ml, 0.0, d.ml()), loose = d.ml() - packed;
				const double in_loose = turned(d.share, d.drop_mm), in_packed = turned(0.5 * (d.share + chem::emulsion::PACKED), d.packed_mm);
				const double floor_at = made->level(0.0), deep = made->level(v.condensed_ml) - floor_at;
				const auto height = [&](double ml) { return (made->level(std::clamp(ml, 0.0, v.condensed_ml)) - floor_at) / deep; }; // (a share of its depth)
				const double bottom_ml = v.condensed_ml - d.over_ml - d.ml(), low = height(bottom_ml), top = height(v.condensed_ml - d.over_ml);
				const double meets = d.rising ? height(bottom_ml + loose) : height(bottom_ml + packed); // where the two zones meet
				float *held = &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW + HELD_AT)];
				const double solids = t[static_cast<size_t>(at + MORE) * 4], by_height = t[static_cast<size_t>(at + FLOCS_DRAWN) * 4 + 3];
				std::array<double, HELD_SAMPLES> haze{};
				double mean = 0.0;
				for (int k = 0; k < HELD_SAMPLES; ++k) {
					const double from = static_cast<double>(k) / HELD_SAMPLES, to = static_cast<double>(k + 1) / HELD_SAMPLES;
					const auto in = [&](double a, double b) { return std::max(std::min(b, to) - std::max(a, from), 0.0) * HELD_SAMPLES; };
					haze[static_cast<size_t>(k)] = solids * (by_height > 0.0 ? held[k] : 1.0) + in(low, meets) * (d.rising ? in_loose : in_packed) + in(meets, top) * (d.rising ? in_packed : in_loose);
					mean += haze[static_cast<size_t>(k)] / HELD_SAMPLES;
				}
				if (mean > 0.0 && deep > 0.0) {
					for (int k = 0; k < HELD_SAMPLES; ++k) {
						const double x = haze[static_cast<size_t>(k)] / mean;
						held[k] = x > 1e-4 ? static_cast<float>(std::exp(std::round(std::log(x) / 0.01) * 0.01)) : 0.0f;
					}
					put(at + MORE, 0, mean);
					// and drawn one by one, at their number, size and speed (below 0: rising), where no solid is held up among them
					if (!(solids > 0.0) && d.drop_mm > 0.0 && d.front_mm_s > 0.0) {
						const auto fine = [](double x) { return x > 0.0 ? std::exp(std::round(std::log(x) / 0.001) * 0.001) : 0.0; };
						const double cm = d.drop_mm * 0.1;
						put(at + FLOCS_DRAWN, 0, fine(d.share / (PI / 6.0 * cm * cm * cm)));
						put(at + FLOCS_DRAWN, 1, std::round(0.5 * cm * 1e5) / 1e5);
						put(at + FLOCS_DRAWN, 2, (d.rising ? -1.0 : 1.0) * std::round(d.front_mm_s * 0.1 * 1e5) / 1e5);
					}
					const auto got = [&](int vec, int part) { return t[static_cast<size_t>(vec) * 4 + static_cast<size_t>(part)]; };
					const float floor_row = got(at + RECT, 1) + got(at + RECT, 3) - got(at + REFRACT, 2) / got(at + FORM, 1);
					put(at + FLOCS_DRAWN, 3, static_cast<float>(HELD_SAMPLES) / std::max(floor_row - got(at + FORM, 2), 1.0e-3f));
				}
			}
			// boiling's bubbles (Stage 45): steam's from the floor up to where they end, a reaction's gas's all the way
			// up; each a haze, white, of their extinction times 1 - g (they scatter mostly forward). Quantised (steps of 3 % in extinction, a twentieth in the exponent, a hundredth
			// of a millimetre in height), so a pixel keeps its history while a boil stands still (GAME_SPEC §12.2)
			if (!body.flipped && (v.bubble_extinction > 0.0 || v.gas_extinction > 0.0 || v.plume_extinction > 0.0 || foam_foot_cm >= 0.0)) {
				// what they turn back at each wavelength: their albedo, as the optics has them
				const chem::optics::Spectrum &albedo = *chem::optics::scatterer("bubbles")->albedo;
				float *bubble_row = &rows[static_cast<size_t>((set * ROWS_PER_SET + BUBBLE_ROW) * ROW)];
				for (int i = 0; i < ROW; ++i) {
					bubble_row[i] = static_cast<float>(albedo[static_cast<size_t>(i)]);
				}
				const auto steps = [](double x) { return x > 0.0 ? std::exp(std::round(std::log(x) / 0.03) * 0.03) : 0.0; };
				const double back = 1.0 - bubbles::asymmetry();
				put(at + STEAM_VEC, 0, steps(v.bubble_extinction * back));
				put(at + STEAM_VEC, 1, std::round(v.bubbles_end_cm * 1000.0) / 1000.0);
				put(at + STEAM_VEC, 2, std::round(v.bubble_exponent * 20.0) / 20.0);
				put(at + STEAM_VEC, 3, steps(v.gas_extinction * back));
				if (v.plume_extinction > 0.0 && body.plume_x > 0.0f) { // (Stage 159) the plume about its electrode
					put(at + 8, 0, steps(v.plume_extinction * back));
					put(at + 8, 1, std::round(body.plume_x * 4.0) / 4.0);
					put(at + 8, 2, std::round(v.plume_radius_cm / cm_per_px * 100.0) / 100.0);
					put(at + 8, 3, std::round(v.plume_foot_cm * 1000.0) / 1000.0);
				}
				// (Stage 233, GAME_SPEC §11 Bubbles as a texture) each bubble as the picture draws it: the steam's number a
				// cubic cm at the floor, radius (cm) and rise (cm/s); the gas's, and the plume's number. Finer than the
				// extinctions (a thousandth in number, a micrometre, a hundredth of a mm/s): the texture's mean is one
				// whatever they are, so they keep no history, and a step in them moves no bubble by more than a hair
				const auto fine = [](double x) { return x > 0.0 ? std::exp(std::round(std::log(x) / 0.001) * 0.001) : 0.0; };
				put(at + BUBBLES_DRAWN, 0, fine(v.bubble_number));
				put(at + BUBBLES_DRAWN, 1, std::round(v.bubble_radius_cm * 1e4) / 1e4);
				put(at + BUBBLES_DRAWN, 2, std::round(v.bubble_rise_cm_s * 1e3) / 1e3);
				put(at + GAS_DRAWN, 0, fine(v.gas_number));
				put(at + GAS_DRAWN, 1, std::round(v.gas_radius_cm * 1e4) / 1e4);
				put(at + GAS_DRAWN, 2, std::round(v.gas_rise_cm_s * 1e3) / 1e3);
				put(at + GAS_DRAWN, 3, v.plume_extinction > 0.0 && body.plume_x > 0.0f ? fine(v.plume_number) : 0.0);
				if (foam_foot_cm >= 0.0) {
					// (Stage 881, GAME_SPEC §11 Foam) a soap's foam as a plume as wide as everything, from its foot up through its
					// surface: its bubbles' haze, white, their extinction the scatterer's efficiency over their cross-sections, 3
					// times its gas share over 4 radii (its bubbles a millimetre across: opaque in a few, whatever their size)
					const double foam_cm = chem::optics::scatterer("bubbles")->efficiency * 3.0 * bubbles::foam_gas_share() / (4.0 * FOAM_BUBBLE_CM);
					put(at + 8, 0, steps(foam_cm * back));
					put(at + 8, 1, 0.0);
					put(at + 8, 2, FOAM_WIDE_PX);
					put(at + 8, 3, std::round(foam_foot_cm * 1000.0) / 1000.0);
				}
			}
			if (at_rest > 0.0) {
				// at rest: a heap at its angle of repose, a cone until it reaches the wall; (Stage 316) a sludge level, a
				// heap whose foot is past any vessel (SLUDGE_FOOT_PX), as high as the inside holds it
				// (Stage 473, GAME_SPEC §11 A sediment as strata) as its strata stack: what lies level under its heap (MORE w, its
				// height over the floor; 0: none), the heap at its repose over it (its apex on the axis: every point lands there)
				const double whole_ml = at_rest / PACKING;
				const SedimentLie upright = made ? sediment_lie(*made, v, at_rest, slope_of(v)) : SedimentLie{ slope_of(v), 0.0, 0.0, {}, {} };
				const double repose = REPOSE * v.heaps(); // (Stage 554: less of a heap as its pores fill, none once a block)
				const bool flat = upright.slope <= 0.0 || !(repose > 0.0);
				const double level_ml = flat ? 0.0 : whole_ml * std::clamp(upright.level_cm3 / at_rest, 0.0, 1.0);
				const double level_cm = level_ml > 0.0 ? (made ? made->level(level_ml) - made->floor : level_ml / floor_cm2) : 0.0;
				const double heap_ml = whole_ml - level_ml;
				const double r_wall = made ? made->radius_inside(made->floor + std::max(0.25 * made->height, level_cm)) : d_cm / 2.0;
				double r_base = std::cbrt(3.0 * heap_ml / (PI * repose));
				if (r_base > r_wall) {
					r_base = (heap_ml / (2.0 * PI * repose) + r_wall * r_wall * r_wall / 3.0) * 2.0 / (r_wall * r_wall);
				}
				const double height_cm = flat ? (made ? made->level(whole_ml) - made->floor : whole_ml / floor_cm2) : level_cm + r_base * repose;
				// (Stage 347) drawn to a 1,024th of a pixel, as what lies in a vessel is drawn to a grain (Stage 33): a heap that
				// grows by a hair at every step of the lab (a seed crystal) had every pixel whose rays pass it traced again at
				// every step. (A 64th, the vessel's grain, moved pixels of the study's plays: this one moves none.)
				put(at + FORM, 3, std::round(height_cm / cm_per_px * 1024.0) / 1024.0);
				put(at + MORE, 2, flat ? SLUDGE_FOOT_PX : std::round(r_base / cm_per_px * 1024.0) / 1024.0);
				put(at + MORE, 1, bed); // (Stage 490: seen through as a haze; none: opaque)
				put(at + MORE, 3, flat ? 0.0 : std::round(level_cm / cm_per_px * 1024.0) / 1024.0); // (Stage 473)
				heaped[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = 1;
			}
		}
		bool sediment_keyed = false; // (Stage 476) whether its strata's table holds a set its own colour does not
		// (Stage 490) a bed seen through is in its haze, with what is held up: both the whole's mix, its own set's
		const bool bed_drawn = bed > 0.0 && t[static_cast<size_t>(at + MORE) * 4 + 1] > 0.0f; // (Stage 568: and there is one: ice that floats, all of it off the floor, makes none)
		if (bed > 0.0) {
			sediment_tops.clear();
			sediment_parts = SedimentLie{};
			cloud.clear();
		}
		if (!sediment_tops.empty() || !sediment_parts.pile.empty() || !cloud.empty() || !slabs.empty()) {
			// (Stage 476, GAME_SPEC §11 A sediment's strata coloured) each band of its level, and its pile, its own solids'
			// rows, mixed as its own are (by mass, each solid's density and grains as the vessel holds it, seen in what lies
			// around it), each solid's share to a 1024th (a stratum growing alike keeps its pixels' histories). A pile that is
			// none (all of it under the level's top) its top band's. A part whose rows are its own's (to a millionth) is
			// coloured by its own set (its key 0: a sediment of one colour is traced as it was); the others by sets of their
			// own, one a colour (a copy of its own set, its solids' rows theirs; keys from 1)
			const size_t own = static_cast<size_t>(set * ROWS_PER_SET * ROW), own_lw = static_cast<size_t>(set * ROWS_PER_SET * LWIR_ROW);
			const int parts_count = static_cast<int>(sediment_tops.size()) + 1;
			std::vector<std::vector<float>> colours; // (each set's: its visible solid row, then its long-wave one)
			std::vector<int> keys;
			const auto alike = [](const std::vector<float> &a, const float *b) {
				for (size_t i = 0; i < a.size(); ++i) {
					if (!(std::abs(static_cast<double>(a[i]) - static_cast<double>(b[i])) <= 1e-6 * std::max(std::abs(static_cast<double>(b[i])), 1e-3))) {
						return false;
					}
				}
				return true;
			};
			std::vector<float> own_colour(static_cast<size_t>(ROW + LWIR_ROW));
			std::copy_n(&rows[own + static_cast<size_t>(SOLID_ROW * ROW)], ROW, own_colour.begin());
			std::copy_n(&lwir[own_lw + static_cast<size_t>(SOLID_ROW * LWIR_ROW)], LWIR_ROW, own_colour.begin() + ROW);
			// its parts (none: its sediment is not drawn by strata), then what it holds up (none: as its whole)
			const int sediment_count = !sediment_tops.empty() || !sediment_parts.pile.empty() ? parts_count : 0;
			// (Stage 485) and each slab of what lies off its floor
			for (int k = 0; k < sediment_count + 1 + static_cast<int>(slabs.size()); ++k) {
				if (k == sediment_count && cloud.empty()) {
					keys.push_back(0);
					continue;
				}
				SedimentLie::Solids slab; // (its grains its solids' mean)
				for (size_t in = 0; k > sediment_count && in < slabs[static_cast<size_t>(k - sediment_count - 1)]->solids.size(); ++in) {
					const auto &[species, cm3] = slabs[static_cast<size_t>(k - sediment_count - 1)]->solids[in];
					slab.push_back({ species, cm3, 0.0 });
				}
				const SedimentLie::Solids &mix = k > sediment_count ? slab : k == sediment_count ? cloud : k + 1 < parts_count ? sediment_parts.bands[static_cast<size_t>(k)].solids : (sediment_parts.pile.empty() ? sediment_parts.bands.back().solids : sediment_parts.pile);
				std::vector<std::pair<const SubstanceView *, double>> parts;
				double whole_g = 0.0;
				std::vector<double> sizes; // (Stage 500: each one's grains as they are in this part)
				for (const SedimentLie::Solid &s : mix) {
					const auto in = std::find_if(v.contents.begin(), v.contents.end(), [&](const SubstanceView &sv) { return !sv.wall && sv.phase == 's' && sv.species == s.species && sv.g > 0.0 && sv.ml > 0.0; });
					if (in != v.contents.end() && s.cm3 > 0.0) {
						parts.emplace_back(&*in, s.cm3 * in->g / in->ml);
						whole_g += parts.back().second;
						sizes.push_back(own_size(s, in->size_um));
					}
				}
				Spectrum part_reflectance{};
				double part_lw = 0.0, part_g = 0.0;
				std::vector<Grains> part_grains;
				for (size_t p = 0; p < parts.size(); ++p) {
					const auto &[sv, g] = parts[p];
					const double share = std::round(1024.0 * g / whole_g) / 1024.0;
					if (share > 0.0) {
						const chem::SpeciesId id = species_table.find(sv->species);
						add_powder(lit, id, id.index >= 0 ? lit.kind(id) : Kind::None, sv->species, share, sizes[p], sv->particles, part_reflectance, part_lw, part_g, part_grains);
					}
				}
				if (!(part_g > 0.0)) {
					keys.push_back(0); // (none known: its own colour)
					continue;
				}
				std::vector<float> colour(static_cast<size_t>(ROW + LWIR_ROW));
				for (size_t i = 0; i < part_reflectance.size(); ++i) {
					colour[i] = static_cast<float>(part_reflectance[i] / part_g);
				}
				for (int i = 0; i < LWIR_ROW; ++i) {
					colour[static_cast<size_t>(ROW + i)] = static_cast<float>(part_lw / part_g);
				}
				wet_powders(lit, part_grains, part_g, liquid_n, wet_share(v), colour.data());
				int key = alike(colour, own_colour.data()) ? 0 : -1;
				for (size_t c = 0; key < 0 && c < colours.size(); ++c) {
					key = alike(colour, colours[c].data()) ? static_cast<int>(c) + 1 : -1;
				}
				if (key < 0) {
					colours.push_back(std::move(colour));
					key = static_cast<int>(colours.size());
				}
				keys.push_back(key);
			}
			if (!colours.empty()) {
				sediment_keyed = true;
				const int first_set = static_cast<int>(rows.size()) / (ROWS_PER_SET * ROW), sets = static_cast<int>(colours.size());
				rows.resize(static_cast<size_t>((first_set + sets) * ROWS_PER_SET * ROW), 0.0f);
				lwir.resize(static_cast<size_t>((first_set + sets) * ROWS_PER_SET * LWIR_ROW), 0.0f);
				for (int c = 0; c < sets; ++c) {
					const size_t to = static_cast<size_t>((first_set + c) * ROWS_PER_SET * ROW), to_lw = static_cast<size_t>((first_set + c) * ROWS_PER_SET * LWIR_ROW);
					std::copy_n(rows.begin() + static_cast<std::ptrdiff_t>(own), ROWS_PER_SET * ROW, rows.begin() + static_cast<std::ptrdiff_t>(to));
					std::copy_n(lwir.begin() + static_cast<std::ptrdiff_t>(own_lw), ROWS_PER_SET * LWIR_ROW, lwir.begin() + static_cast<std::ptrdiff_t>(to_lw));
					const std::vector<float> &colour = colours[static_cast<size_t>(c)];
					std::copy_n(colour.begin(), ROW, rows.begin() + static_cast<std::ptrdiff_t>(to + static_cast<size_t>(SOLID_ROW * ROW)));
					std::copy_n(colour.begin() + ROW, LWIR_ROW, lwir.begin() + static_cast<std::ptrdiff_t>(to_lw + static_cast<size_t>(SOLID_ROW * LWIR_ROW)));
					right_sets.push_back(first_set + c); // (its colour in the body's signature)
				}
				float *table = &rows[own + static_cast<size_t>(TEMPS_ROW * ROW + SEDIMENT_AT)];
				table[0] = static_cast<float>(sediment_count);
				table[1] = static_cast<float>(first_set);
				for (size_t j = 0; sediment_count > 0 && j < sediment_tops.size(); ++j) {
					table[2 + j] = static_cast<float>(sediment_tops[j]);
				}
				for (int k = 0; k < sediment_count; ++k) {
					table[SEDIMENT_KEYS + k] = static_cast<float>(keys[static_cast<size_t>(k)]);
				}
				table[SEDIMENT_CLOUD] = static_cast<float>(keys[static_cast<size_t>(sediment_count)]);
				for (size_t k = 0; k < slabs.size(); ++k) {
					table[static_cast<size_t>(SEDIMENT_SLABS) + k] = static_cast<float>(keys[static_cast<size_t>(sediment_count) + 1 + k]);
				}
				// (the rows grew: the body's own rows are where they are now, not where they were)
				liquid = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_ROW) * ROW)];
				solid = &rows[static_cast<size_t>((set * ROWS_PER_SET + SOLID_ROW) * ROW)];
				wall = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_ROW) * ROW)];
				liquid_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW)];
				wall_index = &rows[static_cast<size_t>((set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW)];
				lw = &lwir[own_lw];
			}
		}
		if (solid_g > 0.0) {
			double rgb[3];
			glow_of((v.layers.empty() ? v.celsius : v.layers.back().celsius) + 273.15, reflectance, rgb); // (its solids lie in its lowest layer)
			for (int c = 0; c < 3; ++c) {
				put(at + GLOW, c, rgb[c]); // its colour: a pixel's history follows it
			}
		}
		// which body this is, and a signature of what it holds and sees: a pixel's history follows them (GAME_SPEC §12.2)
		put(at + IDS, 0, body.named != nullptr ? tag(fnv(body.named, std::strlen(body.named))) : tag(fnv(v.id.data(), v.id.size()))); // (Stage 61: its own name, a supply's box)
		// (Stage 496, GAME_SPEC §12.3) its colours drawn as they were until they have moved visibly from those drawn (not from
		// the frame before's: a slow drift adds up): a liquid warming by a hair a step (an equilibrium's colour) had every
		// pixel that looks through it, or past it, coloured again at every step, and the beams that bring its light traced
		// again. All of its sets or none, so that its bands and their table stay one another's.
		{
			const glass::Vessel *its_shape = body.shaped != nullptr ? body.shaped.get() : v.glassware.empty() || body.tubing != nullptr ? nullptr : glass::find(v.glassware, v.nominal_ml);
			OpticsScene::Held now;
			now.id = t[static_cast<size_t>(at + IDS) * 4];
			now.body = static_cast<int>((at - HEADER_VECS) / BODY_VECS);
			now.across_cm = static_cast<float>(its_shape != nullptr ? 2.0 * its_shape->widest() : body.tubing != nullptr ? 200.0 * body.tubing->bore : std::cbrt(4.0 * std::max(v.volume_ml, 1.0) / PI));
			now.sets.push_back(set);
			now.sets.insert(now.sets.end(), right_sets.begin(), right_sets.end());
			int nth = 0; // (Stage 347: the n-th body with its id is the n-th with it before)
			for (const OpticsScene::Held &other : held_now) {
				nth += other.id == now.id ? 1 : 0;
			}
			for (const int other : right_sets) { // (Stage 568: what is held up is read of its own set alone: a copy's says nothing)
				if (room.held && other != set) {
					float *copy = &rows[static_cast<size_t>((other * ROWS_PER_SET + BANDS_ROW) * ROW)];
					std::fill(copy + HELD_FLOOR, copy + HELD_AT + HELD_SAMPLES, 0.0f);
				}
			}
			if (const size_t own = static_cast<size_t>(at) * 4; room.held && t[own + FLOCS_DRAWN * 4 + 3] > 0.0f && !(t[own + FLOCS_DRAWN * 4] > 0.0f) && !bed_drawn) {
				const OpticsScene::Held *before = nullptr;
				int which = nth;
				for (const OpticsScene::Held &was : scene.held) {
					if (was.id == now.id && which-- == 0) {
						before = &was;
					}
				}
				held_up_stands(scene, before, &t[own], &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)], held_exact, static_cast<double>(now.across_cm), held_up_rows[static_cast<size_t>(now.body)]);
				const float *table = &rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)];
				uint64_t its = fnv(table + HELD_FLOOR, (1 + HELD_SAMPLES) * sizeof(float));
				its = fnv(&t[own + MORE * 4], sizeof(float), its);
				its = fnv(&t[own + FLOCS_DRAWN * 4 + 3], sizeof(float), its);
				held_up_ids[static_cast<size_t>(now.body)] = its != 0 ? its : 1;
			}
			for (const OpticsScene::Held &was : scene.held) {
				if (!room.held || was.id != now.id || nth-- != 0) {
					continue;
				}
				// (Stage 1887) What it holds up mixed through (no samples by height, Stage 568's), its haze drawn as it was until it has
				// moved visibly from the one drawn: every pixel whose rays may cross it is keyed by it (bubbles_told), and a powder
				// dissolving thins at every step. Gone, it is none at once.
				if (const size_t its = static_cast<size_t>(at) * 4, from = static_cast<size_t>(HEADER_VECS + was.body * BODY_VECS) * 4; from + BODY_VECS * 4 <= scene.table.size()) {
					const float *drawn = &scene.table[from];
					float &haze = t[its + MORE * 4];
					if (haze > 0.0f && drawn[MORE * 4] > 0.0f && t[its + FORM * 4] < 0.5f && drawn[FORM * 4] < 0.5f && !(t[its + FLOCS_DRAWN * 4 + 3] > 0.0f) && !(drawn[FLOCS_DRAWN * 4 + 3] > 0.0f) &&
							std::equal(&t[its + FLOCS_DRAWN * 4], &t[its + FLOCS_DRAWN * 4] + 4, drawn + FLOCS_DRAWN * 4) && haze_alike(static_cast<double>(drawn[MORE * 4]), static_cast<double>(haze), static_cast<double>(now.across_cm))) {
						haze = drawn[MORE * 4];
					}
				}
				const bool same_sets = was.sets.size() == now.sets.size();
				const size_t all = static_cast<size_t>(ROWS_PER_SET * ROW);
				const auto from_of = [&](size_t k) { return static_cast<size_t>(was.sets[k]) * all; };
				const auto to_of = [&](size_t k) { return static_cast<size_t>(now.sets[k]) * all; };
				// (Stage 1753, q2028: the inbox for the user) a heap whose wetting eases or whose grains fall (ItemView::wet set: the
				// screen's ease) is drawn as it is at every frame, not held: the hold's step on top of a steady change showed past
				// the law of a smoothstep's most. At rest it is held again, by no more than the hold
				bool alike = same_sets && !(v.wet >= 0.0 && v.solid_ml > 0.0 && !v.block);
				for (size_t k = 0; alike && k < now.sets.size(); ++k) {
					alike = from_of(k) + all <= scene.rows.size() && seen_alike(&scene.rows[from_of(k)], &rows[to_of(k)], rows, static_cast<double>(now.across_cm), INFINITY);
				}
				// (Stage 564) What bends its light on its own: a colour that moved visibly (an acid spreading up a column, a salt
				// dissolving) had its index drawn anew with it, however little that had moved (0.04 to 0.07 of a pixel), and every
				// ray through it was traced again. All of its sets' indices or none; by how many pixels the most moves a ray
				const auto bends = [&](double most_px) {
					const double most = most_px / OPTICS_BENT_HELD_PX * index_held(static_cast<double>(now.across_cm), static_cast<double>(t[static_cast<size_t>(at + FORM) * 4 + 1]));
					for (size_t k = 0; k < now.sets.size(); ++k) {
						if (!(from_of(k) + all <= scene.rows.size() && bends_alike(&scene.rows[from_of(k)], &rows[to_of(k)], rows, static_cast<double>(now.across_cm), most, most_px > OPTICS_BENT_HELD_PX ? OPTICS_FRONT_TURN_PX / OPTICS_BENT_TURN_PX : 1.0))) {
							return false;
						}
					}
					return true;
				};
				// (while the last such move is being taken up in turns, the next one waits: GAME_SPEC §12.3 "A slight move of the rays")
				const bool as_bent = same_sets && bends(bent_waits > 0.0 ? OPTICS_BENT_TURN_PX : OPTICS_BENT_HELD_PX);
				slight[static_cast<size_t>(now.body)] = same_sets && !as_bent && !(bent_waits > 0.0) && bends(OPTICS_BENT_TURN_PX) ? 1 : 0;
				for (size_t k = 0; (alike || as_bent) && k < now.sets.size(); ++k) {
					const float *from = &scene.rows[from_of(k)];
					float *to = &rows[to_of(k)];
					const auto keep = [&](int row) { std::copy_n(from + row * ROW, ROW, to + row * ROW); };
					if (as_bent) {
						keep(LIQUID_INDEX_ROW);
					}
					for (int row = 0; alike && row < TEMPS_ROW; ++row) {
						if (row != LIQUID_INDEX_ROW && row != BANDS_ROW) {
							keep(row);
						}
					}
					const float *drawn = from + BANDS_ROW * ROW;
					float *table = to + BANDS_ROW * ROW;
					if (table[0] == 0.0f || table[0] != drawn[0]) {
						if (alike) {
							if (table[HELD_FLOOR] != 0.0f) { // (Stage 568: what is held up by height drawn anew already, where it is seen to have moved)
								std::copy_n(drawn, HELD_FLOOR, table);
								std::copy_n(drawn + HELD_AT + HELD_SAMPLES, ROW - HELD_AT - HELD_SAMPLES, table + HELD_AT + HELD_SAMPLES);
							} else {
								keep(BANDS_ROW); // (no bands: what is held up by height)
							}
						}
						continue;
					}
					for (int j = 0; j < std::min(static_cast<int>(table[0]), MAX_BANDS); ++j) { // (the same bands: what each runs on by)
						const int its = 1 + BAND_STRIDE * j;
						if (alike) {
							std::copy_n(drawn + its + 4, BAND_INDEX_RUNS - 4, table + its + 4);
						}
						if (as_bent) {
							std::copy_n(drawn + its + BAND_INDEX_RUNS, BAND_STRIDE - BAND_INDEX_RUNS, table + its + BAND_INDEX_RUNS);
						}
					}
				}
				// (Stage 553) Its temperatures, where its own light is in its key (from 500 K) and no range reads them: as they were
				// until what it gives off has moved visibly. A flask's wall at 589 K gives off a hundred-millionth of the room's
				// light, and a hundredth of a kelvin a step had every pixel of it coloured again.
				if (!long_wave_seen && alike) {
					const size_t its = static_cast<size_t>((set * ROWS_PER_SET + TEMPS_ROW) * ROW), from = static_cast<size_t>((was.sets[0] * ROWS_PER_SET + TEMPS_ROW) * ROW);
					float &kelvin = t[static_cast<size_t>(at + KELVIN_VEC) * 4 + KELVIN_PART];
					const size_t kelvin_was = static_cast<size_t>(HEADER_VECS + was.body * BODY_VECS + KELVIN_VEC) * 4 + KELVIN_PART;
					if (kelvin_was < scene.table.size() && std::max(rows[its + TEMPS_HOTTEST], kelvin) >= 500.0f && temps_alike(&scene.rows[from], &rows[its]) && glows_alike(static_cast<double>(scene.table[kelvin_was]), static_cast<double>(kelvin))) {
						std::copy_n(scene.rows.begin() + static_cast<std::ptrdiff_t>(from), SEDIMENT_AT, rows.begin() + static_cast<std::ptrdiff_t>(its));
						std::copy_n(scene.rows.begin() + static_cast<std::ptrdiff_t>(from + TEMPS_HOTTEST), 2, rows.begin() + static_cast<std::ptrdiff_t>(its + TEMPS_HOTTEST));
						kelvin = scene.table[kelvin_was];
					}
				}
				// (Stage 553) and how far up its bubbles last, whose haze over its floor every pixel there is keyed by
				{
					const float *steam = &scene.table[static_cast<size_t>(HEADER_VECS + was.body * BODY_VECS + STEAM_VEC) * 4];
					if (alike && static_cast<size_t>(HEADER_VECS + was.body * BODY_VECS + STEAM_VEC) * 4 + 4 <= scene.table.size() && steam_alike(steam, &t[static_cast<size_t>(at + STEAM_VEC) * 4], static_cast<double>(now.across_cm))) {
						t[static_cast<size_t>(at + STEAM_VEC) * 4 + 1] = steam[1];
					}
				}
				// Its liquid's surface, drawn as it was until some part of it has moved a 16th of a pixel from where it is drawn
				// (its level, its vortex, its shape, its surface's row: all of them or none): a level creeping by a 64th a step (a
				// bath's water going, its tubes' warming) had every pixel that looks through the vessel coloured again at each,
				// and the closer the view the more of them. Standing and seen as it was then (its rectangle, its scale, its
				// turn); not a layered liquid's, whose bands' tops are read against its level. (Stage 568) A stirred one's by a quarter
				// of a pixel: its vortex hangs over many rows, and every ray that crosses them is traced again when it is drawn anew.
				const size_t here = static_cast<size_t>(at) * 4, there = static_cast<size_t>(HEADER_VECS + was.body * BODY_VECS) * 4;
				double *lie = &lies[static_cast<size_t>(now.body) * SHAPE_BLOCK * 4];
				if (scene.table.size() != t.size() || scene.lies.size() != lies.size() || !(lie[2] > 0.5) || !(lie[14] > 0.5)) {
					break;
				}
				const double *drawn = &scene.lies[static_cast<size_t>(was.body) * SHAPE_BLOCK * 4];
				const double most = OPTICS_SURFACE_HELD_PX * static_cast<double>(t[here + FORM * 4 + 1]);
				const double surface_px = surface_held(drawn, lie), surface_most = surface_px * static_cast<double>(t[here + FORM * 4 + 1]);
				const float row_drawn = scene.table[there + FORM * 4 + 2];
				bool near_it = std::equal(&t[here + RECT * 4], &t[here + RECT * 4] + 4, &scene.table[there + RECT * 4]) && t[here + FORM * 4 + 1] == scene.table[there + FORM * 4 + 1] &&
						std::equal(lie + 2, lie + 15, drawn + 2) && lie[SURFACE_LIE] == drawn[SURFACE_LIE] && lie[SURFACE_LIE + 3] == 0.0 && drawn[SURFACE_LIE + 3] == 0.0 &&
						rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)] == 0.0f && std::abs(static_cast<double>(t[here + FORM * 4 + 2]) - static_cast<double>(row_drawn)) < surface_px;
				for (const int k : SURFACE_PARTS) {
					near_it = near_it && std::abs(lie[k] - drawn[k]) < surface_most;
				}
				if (near_it) {
					for (const int k : SURFACE_PARTS) {
						lie[k] = drawn[k];
					}
					t[here + FORM * 4 + 2] = row_drawn;
				}
				// (Stage 553) And what lies off its floor (Stage 485), where its liquid's surface is drawn as it was: each slab's edges
				if (near_it) {
					bool near_slabs = true;
					for (int k = SLABS_LIE; k < SLABS_LIE + 2 * SLABS_MOST; ++k) {
						near_slabs = near_slabs && std::abs(lie[k] - drawn[k]) < most;
					}
					for (int k = RAFT_LIE; k < RAFT_LIE + 8; ++k) { // (Stage 645: and the heap of what floats)
						near_slabs = near_slabs && std::abs(lie[k] - drawn[k]) < most;
					}
					if (near_slabs) {
						std::copy(drawn + SLABS_LIE, drawn + SLABS_LIE + 2 * SLABS_MOST, lie + SLABS_LIE);
						std::copy(drawn + RAFT_LIE, drawn + RAFT_LIE + 8, lie + RAFT_LIE);
					}
				}
				// (Stage 536) And a bed seen through (Stage 490: crushed ice), by the same rule: its level and its pile, its top,
				// its foot and what lies level under it, all of them or none. Ice melts by a 64th of a pixel every few steps, and
				// at each every ray through the bath was traced again: seen close, a frame's whole cost, though nothing was
				// seen to move. Whatever its liquid's surface does (they move apart).
				if (bed > 0.0 && static_cast<double>(scene.table[there + MORE * 4 + 1]) > 0.0 && std::equal(&t[here + RECT * 4], &t[here + RECT * 4] + 4, &scene.table[there + RECT * 4]) &&
						t[here + FORM * 4 + 1] == scene.table[there + FORM * 4 + 1] && std::equal(lie + 2, lie + 14, drawn + 2)) {
					bool near_bed = true;
					for (int k = BED_LIE; k < BED_LIE_END; ++k) {
						near_bed = near_bed && std::abs(lie[k] - drawn[k]) < most;
					}
					for (const int k : BED_PARTS) {
						near_bed = near_bed && std::abs(t[here + static_cast<size_t>(k)] - scene.table[there + static_cast<size_t>(k)]) < static_cast<float>(OPTICS_SURFACE_HELD_PX);
					}
					if (near_bed) {
						std::copy(drawn + BED_LIE, drawn + BED_LIE_END, lie + BED_LIE);
						for (const int k : BED_PARTS) {
							t[here + static_cast<size_t>(k)] = scene.table[there + static_cast<size_t>(k)];
						}
					}
				}
				break;
			}
			held_now.push_back(std::move(now));
		}
		uint64_t h = shown_rows(liquid, ROWS_PER_SET - 1, FNV_FROM); // (its temperatures not: its key follows them where they show, Stage 53)
		if (long_wave_seen) { // (Stage 422)
			h = fnv(lw, ROWS_PER_SET * LWIR_ROW * sizeof(float), h);
		}
		for (const int other : right_sets) { // (Stage 112) a split vessel's right's table, and each band's own rows
			h = shown_rows(&rows[static_cast<size_t>(other * ROWS_PER_SET * ROW)], ROWS_PER_SET - 1, h);
			if (long_wave_seen) { // (Stage 422)
				h = fnv(&lwir[static_cast<size_t>(other * ROWS_PER_SET * LWIR_ROW)], ROWS_PER_SET * LWIR_ROW * sizeof(float), h);
			}
		}
		if (sediment_keyed) { // (Stage 476) its strata's table (in the temperatures' row, left out above)
			h = fnv(&rows[static_cast<size_t>((set * ROWS_PER_SET + TEMPS_ROW) * ROW + SEDIMENT_AT)], SEDIMENT_TABLE * sizeof(float), h);
		}
		h = fnv(&t[static_cast<size_t>(at + REFRACT) * 4], 4 * sizeof(float), h);
		h = fnv(&wall_key, sizeof wall_key, h); // what it sees behind it
		h = fnv(&lines[static_cast<size_t>(first_line) * 4], static_cast<size_t>(line_count - first_line) * 4 * sizeof(float), h);
		{
			// how it lies (Stage 30): its turn, and what lies in it (the liquid's level, the vortex, the sediment)
			const double *lie = &lies[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS) * SHAPE_BLOCK * 4];
			h = fnv(&lie[2], 2 * sizeof(double), h);
			// (Stage 553) But for where what it holds lies: not where its colour is read by height from there (a graded liquid's
			// bands, what is held up) or through a bed (Stage 490), whose light a level that moves changes on every row
			const bool by_height = lie[SURFACE_LIE + 3] != 0.0 || rows[static_cast<size_t>((set * ROWS_PER_SET + BANDS_ROW) * ROW)] != 0.0f ||
					(t[static_cast<size_t>(at + FLOCS_DRAWN) * 4 + 3] > 0.0f && held_up_ids[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] == 0) || bed_drawn; // (Stage 568: drawn where it was, its level moves none of it)
			if (lie[2] > 0.5 && !by_height) {
				lay_ids[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = fnv(&t[static_cast<size_t>(at + STEAM_VEC) * 4], 4 * sizeof(float), fnv(&lie[12], 2 * sizeof(double), h)); // (its steam's haze too: in no signature, its pixels keyed by what they see of it)
			}
			h = fnv(&lie[12], 16 * sizeof(double), h);
			h = fnv(&lie[SURFACE_LIE], 12 * sizeof(double), h); // (Stage 172: and its surface's shape, Stage 165's)
			// (Stage 564) read by height, its light changes on every row with its level, but with what lies off its floor only where
			// that lies: a bath of two temperatures had every pixel coloured again at each tenth of a row its ice moved by
			if (lie[2] > 0.5 && by_height) {
				lay_ids[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)] = fnv(&t[static_cast<size_t>(at + STEAM_VEC) * 4], 4 * sizeof(float), h);
			}
			if (!slabs.empty()) {
				h = fnv(&lie[SLABS_LIE], 2 * SLABS_MOST * sizeof(double), h); // (Stage 485)
			}
			if (const uint64_t its = held_up_ids[static_cast<size_t>((at - HEADER_VECS) / BODY_VECS)]; its != 0) { // (Stage 568: past what it was but for where things lie)
				h = fnv(&its, sizeof its, h);
			}
		}
		put(at + IDS, 1, tag(h));
		put(at + IDS, 2, first_line);
		put(at + IDS, 3, line_count - first_line);
	}
	put(0, 0, count);
	// (Stage 319, Stage 380) each source of heat's shimmer, a block of the header's (up to SOURCES_MOST): a flame's on its
	// first body (its field read from it), a vessel's on its own. In no body's vec4s: drawn as its pixels are shown, read by
	// no ray, it moves with the heat at every step, and a body's tags follow its vec4s
	{
		int sources = 0;
		// (flames first, then vessels: a flame's the most a frame shows)
		std::vector<size_t> order;
		for (const bool flames : { true, false }) {
			for (size_t i = 0; i < resolved.size() && i < placed.size(); ++i) {
				if ((resolved[i].field != nullptr) == flames) {
					order.push_back(i);
				}
			}
		}
		for (const size_t i : order) {
			if (sources == SOURCES_MOST) {
				break;
			}
			const OpticsBody &body = resolved[i];
			const int b = placed[i];
			if (b < 0 || !(body.shimmer[1] > 0.0)) {
				continue;
			}
			const int at = HEADER_VECS + b * BODY_VECS;
			const bool flame = body.field != nullptr;
			if (flame && static_cast<int>(t[static_cast<size_t>(at + FLAME_CYCLE) * 4]) != b) {
				continue; // (a flame's first body alone; Stage 369: FLAME_CYCLE's x its own index)
			}
			const int block = SOURCE_BASE + sources * SOURCE_VECS;
			for (int c = 0; c < 4; ++c) {
				// (Stage 721: or its own box, a tipped vessel's lip)
				t[static_cast<size_t>(block + S_RECT) * 4 + static_cast<size_t>(c)] = body.shimmer_box[2] > 0.0f ? body.shimmer_box[static_cast<size_t>(c)] : t[static_cast<size_t>(at + RECT) * 4 + static_cast<size_t>(c)];
				put(block + S_PLUME, c, body.shimmer[static_cast<size_t>(c)]);
				put(block + S_MORE, c, body.shimmer[static_cast<size_t>(4 + c)]);
			}
			put(block + S_WHERE, 0, flame ? b + 1 : 0);
			put(block + S_WHERE, 1, flame ? body.shimmer[8] : body.shimmer[13]);
			put(block + S_WHERE, 2, body.shimmer[9]);
			put(block + S_WHERE, 3, body.shimmer[10]);
			put(block + S_SIDE, 0, t[static_cast<size_t>(at + REFRACT) * 4 + 1]);
			put(block + S_SIDE, 1, body.shimmer[11]);
			put(block + S_SIDE, 2, body.shimmer[12]);
			put(block + S_SIDE, 3, body.shimmer[14]);
			for (int c = 0; c < 4; ++c) {
				put(block + S_TINT, c, body.shimmer_tint[static_cast<size_t>(c)]);
				put(block + S_GROUND, c, body.shimmer_ground[static_cast<size_t>(c)]);
			}
			++sources;
		}
		put(SHIMMER_VEC, 0, sources);
	}
	scene.body_slot.assign(placed.begin(), placed.begin() + static_cast<std::ptrdiff_t>(std::min(placed.size(), as_given.size()))); // (Stage 244) for the flat painter
	// (Stage 83, 114) each body's depth, and on a body of a complex not its first, that complex's first (its index in the
	// scene) and how deep it stands: 1 + first + 1024 level (on a complex's first, what is said of it below; 0, alone)
	for (size_t i = 0; i < resolved.size(); ++i) {
		const int b = placed[i];
		if (b < 0) {
			continue;
		}
		double *lie = &lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
		lie[DEPTH_LIE] = resolved[i].depth;
		const size_t first = complex_of[i];
		lie[WITHIN_LIE] = first != i && placed[first] >= 0 ? 1.0 + placed[first] + 1024.0 * level[i] : 0.0;
	}
	// The images (Stage 42): made again only when one has changed, or where they lie
	{
		uint64_t key = 1469598103934665603ull;
		for (const ScreenAt &sc : screens) {
			key = fnv(&sc.body->image_hash, sizeof sc.body->image_hash, key);
			key = fnv(&sc.body->image_w, sizeof sc.body->image_w, key);
			key = fnv(&sc.body->image_h, sizeof sc.body->image_h, key);
			key = fnv(&sc.start, sizeof sc.start, key);
		}
		for (const ScreenAt &sc : relays) {
			key = fnv(&sc.start, sizeof sc.start, key); // (a sensor display's block is written below, every time)
			key = fnv(&sc.body->relay->lcd_w, 2 * sizeof(int), key);
		}
		for (const FieldAt &f : fields) {
			key = fnv(&f.hash, sizeof f.hash, key); // (Stage 313: a flame's field)
			key = fnv(&f.start, sizeof f.start, key);
		}
		for (const PrintAt &pr : print_blocks) {
			key = fnv(&pr.start, sizeof pr.start, key); // (Stage 345: a print's strokes are written below, every time)
		}
		key = fnv(&image_next, sizeof image_next, key);
		key = fnv(&room.level, sizeof room.level, key); // (Stage 90: a screen's light against the room's lights)
		// (Stage 312: or never made. With none to make, they are one empty place, never empty: asked whether there were
		// none as they were empty, they were made again at every frame, and their revision moved with them)
		if (key != scene.images_key || scene.images.empty()) {
			scene.images.assign(static_cast<size_t>(std::max(image_next, 1)) * 4, 0.0f);
			scene.image_weights.clear();
			const std::array<std::array<double, 401>, 3> &light = panel().primaries;
			for (const ScreenAt &sc : screens) {
				const OpticsBody &b = *sc.body;
				const int w = b.image_w, h = b.image_h;
				float *head = &scene.images[static_cast<size_t>(sc.start) * 4];
				const int channels = sc.start + IMAGE_HEAD_VECS, sums = channels + (3 * ROW + 3) / 4;
				head[0] = static_cast<float>(w);
				head[1] = static_cast<float>(h);
				head[2] = static_cast<float>(SCREEN_FILL_X);
				head[3] = static_cast<float>(SCREEN_FILL_Y);
				head[4] = static_cast<float>(channels);
				head[5] = static_cast<float>(sums);
				head[6] = static_cast<float>(scene.image_weights.size());
				for (int c = 0; c < 3; ++c) {
					for (int i = 0; i < ROW; ++i) {
						scene.images[static_cast<size_t>(channels) * 4 + static_cast<size_t>(c * ROW + i)] = static_cast<float>(light[static_cast<size_t>(c)][static_cast<size_t>(i)] / room.level);
					}
				}
				// (what the panel drives its primaries to for each colour, worked out once a colour: a picture has few)
				thread_local std::unordered_map<uint32_t, std::array<float, 3>> drives;
				if (drives.size() > 65536) {
					drives.clear();
				}
				const size_t weights = scene.image_weights.size();
				scene.image_weights.resize(weights + static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
				float *weight = &scene.image_weights[weights];
				// (Stage 559) looked up again only where the next pixel is another colour: a plot's rows are runs of a few
				uint32_t last = 0;
				const float *drive = nullptr;
				for (int y = 0; y < h; ++y) {
					float *row = &scene.images[static_cast<size_t>(sums + y * (w + 1)) * 4];
					double run[3] = { 0.0, 0.0, 0.0 };
					for (int x = 0; x < w; ++x) {
						const uint8_t *code = &b.image[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3];
						const uint32_t colour = static_cast<uint32_t>(code[0]) << 16 | static_cast<uint32_t>(code[1]) << 8 | code[2];
						if (drive == nullptr || colour != last) {
							auto found = drives.find(colour);
							if (found == drives.end()) {
								std::array<float, 3> d{};
								optics_screen_drive(code, d.data());
								found = drives.emplace(colour, d).first;
							}
							drive = found->second.data(); // (a map's values stay where they are as it grows)
							last = colour;
						}
						for (int c = 0; c < 3; ++c) {
							*weight++ = drive[c];
							run[c] += drive[c];
							row[static_cast<size_t>(x + 1) * 4 + static_cast<size_t>(c)] = static_cast<float>(run[c]);
						}
					}
				}
			}
			for (const FieldAt &f : fields) {
				std::copy(f.grid->begin(), f.grid->end(), scene.images.begin() + static_cast<std::ptrdiff_t>(f.start) * 4);
				for (size_t w = 0; f.wave != nullptr && w < f.wave->size(); ++w) {
					std::copy((*f.wave)[w].begin(), (*f.wave)[w].end(), scene.images.begin() + (static_cast<std::ptrdiff_t>(f.start) + static_cast<std::ptrdiff_t>(w + 1) * 16 * 48) * 4);
				}
			}
			scene.images_key = key;
			scene.images_revision = next_revision();
		}
		// The sensor displays' blocks (Stage 46), written whenever anything in them changes: where their frames are,
		// their settings, and a tag of what lies under each frame (a pixel of the display follows it)
		bool changed = false;
		int pool = 0;
		for (size_t r = 0; r < relays.size(); ++r) {
			const OpticsBody &b = *relays[r].body;
			const OpticsRelay &relay = *b.relay;
			const int body = relay_bodies[r];
			const float *rect = &t[static_cast<size_t>(HEADER_VECS + body * BODY_VECS + RECT) * 4];
			const bool overlaid = relay.lcd_w > 0 && relay.lcd_h > 0 && relay.overlay.size() == static_cast<size_t>(relay.lcd_w * relay.lcd_h * 3) &&
					relay.overlay_mask.size() == static_cast<size_t>(relay.lcd_w * relay.lcd_h);
			const int lcd = overlaid ? relay.lcd_w * relay.lcd_h : 0;
			std::vector<float> block(static_cast<size_t>(RELAY_VECS + lcd) * 4, 0.0f);
			const double room_signal = chem::optics::band_signal(room.kelvin);
			const double reflected = relay.reflected_kelvin > 0.0 ? relay.reflected_kelvin : room.kelvin;
			block[0] = relay.frame_x - rect[0];
			block[1] = relay.frame_y - rect[1];
			block[2] = static_cast<float>(relay.emissivity);
			block[3] = static_cast<float>(chem::optics::band_signal(reflected) / room_signal);
			block[4] = static_cast<float>(relay.low_kelvin);
			block[5] = static_cast<float>(relay.high_kelvin);
			block[6] = static_cast<float>(relay.bit);
			block[7] = static_cast<float>(room.pixel);
			// its pixels' records: its rectangle as far as it is on the screen
			const int left = std::clamp(static_cast<int>(std::floor(rect[0])), 0, WALL_COLUMNS), top = std::clamp(static_cast<int>(std::floor(rect[1])), 0, WALL_ROWS);
			const int right = std::clamp(static_cast<int>(std::ceil(rect[0] + rect[2])), 0, WALL_COLUMNS), bottom = std::clamp(static_cast<int>(std::ceil(rect[1] + rect[3])), 0, WALL_ROWS);
			block[8] = static_cast<float>(pool);
			block[9] = static_cast<float>(left);
			block[10] = static_cast<float>(top);
			block[11] = static_cast<float>(right - left);
			block[13] = static_cast<float>(bottom - top);
			block[14] = static_cast<float>(SCREEN_FILL_X); // its subpixels, as the viewer's
			block[15] = static_cast<float>(SCREEN_FILL_Y);
			if (overlaid) {
				// what it shows over its picture (Stage 48): each LCD pixel's drive, and how much of it the overlay is
				block[16] = static_cast<float>(relay.lcd_w);
				block[17] = static_cast<float>(relay.lcd_h);
				block[18] = static_cast<float>(relays[r].start + RELAY_VECS);
				thread_local std::unordered_map<uint32_t, std::array<float, 3>> drives;
				for (int k = 0; k < lcd; ++k) {
					float *to = &block[static_cast<size_t>(RELAY_VECS + k) * 4];
					to[3] = relay.overlay_mask[static_cast<size_t>(k)];
					if (!(to[3] > 0.0f)) {
						continue;
					}
					const uint8_t *code = &relay.overlay[static_cast<size_t>(k) * 3];
					const uint32_t colour = static_cast<uint32_t>(code[0]) << 16 | static_cast<uint32_t>(code[1]) << 8 | code[2];
					auto found = drives.find(colour);
					if (found == drives.end()) {
						std::array<float, 3> d{};
						optics_screen_drive(code, d.data());
						found = drives.emplace(colour, d).first;
					}
					to[0] = found->second[0];
					to[1] = found->second[1];
					to[2] = found->second[2];
				}
			}
			pool += (right - left) * (bottom - top);
			// what lies under its frame: each body there, where it is, what it is and holds, how hot (none hidden from it)
			// (what its sensor reads: what lies under its frame, where its frame is, the room; not how it shows it, which
			// changes what it shows and reads nothing again: Stage 48)
			uint64_t under = fnv(&relay.frame_x, 2 * sizeof(float));
			under = fnv(&room.kelvin, sizeof room.kelvin, under);
			under = fnv(&relay.bit, sizeof relay.bit, under);
			for (int o = 0; o < count; ++o) {
				const size_t at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				const float *other = &t[at + RECT * 4];
				const bool hidden = (static_cast<uint32_t>(t[at + HIDDEN_VEC * 4 + HIDDEN_PART]) & relay.bit) != 0;
				if (!hidden && other[0] < relay.frame_x + rect[2] + 2.0f && other[0] + other[2] + 2.0f > relay.frame_x && other[1] < relay.frame_y + rect[3] + 2.0f && other[1] + other[3] + 2.0f > relay.frame_y) {
					under = fnv(&t[at], 4 * 4 * sizeof(float), under); // its rectangle, form, more and glow
					under = fnv(&t[at + IDS * 4], 2 * sizeof(float), under);
					under = fnv(&t[at + KELVIN_VEC * 4 + KELVIN_PART], sizeof(float), under);
				}
			}
			block[12] = tag(under);
			// what its primaries are driven to for each colour of its palette
			for (int k = 0; k < RELAY_PALETTE; ++k) {
				uint8_t code[3];
				for (int c = 0; c < 3; ++c) {
					const double v = std::clamp(static_cast<double>(relay.palette[static_cast<size_t>(k)][static_cast<size_t>(c)]), 0.0, 1.0);
					code[c] = static_cast<uint8_t>(std::lround(255.0 * (v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055)));
				}
				optics_screen_drive(code, &block[static_cast<size_t>(RELAY_HEAD_VECS + k) * 4]);
			}
			const std::array<std::array<double, 401>, 3> &light = panel().primaries;
			for (int c = 0; c < 3; ++c) {
				for (int i = 0; i < ROW; ++i) {
					block[static_cast<size_t>(RELAY_HEAD_VECS + RELAY_PALETTE) * 4 + static_cast<size_t>(c * ROW + i)] = static_cast<float>(light[static_cast<size_t>(c)][static_cast<size_t>(i)]);
				}
			}
			float *to = &scene.images[static_cast<size_t>(relays[r].start) * 4];
			if (!std::equal(block.begin(), block.end(), to)) {
				std::copy(block.begin(), block.end(), to);
				changed = true;
			}
			// its pixels follow what lies under its frame, and how it shows it (its settings, its span, its overlay)
			const size_t ids = static_cast<size_t>(HEADER_VECS + body * BODY_VECS + IDS) * 4 + 1;
			uint64_t shows = fnv(&block[12], sizeof(float), static_cast<uint64_t>(t[ids]));
			shows = fnv(&relay.hash, sizeof relay.hash, shows);
			shows = fnv(&relay.overlay_hash, sizeof relay.overlay_hash, shows);
			t[ids] = tag(shows);
		}
		scene.relay_pool = pool;
		// (Stage 345) the prints' strokes, written whenever they move (a vessel carried, turned). A print's block: a head
		// (how many strokes, the way up its vessel's axis as seen, the longest a stroke reaches along it), a second (half a
		// stroke's width, the widest's: a print's strokes are as wide as each other; where its first stroke begins along
		// the axis, its buckets' length, how many), its buckets (each the first stroke that begins at or past its start),
		// then a vec4 a stroke (its ends) in order of where each begins
		for (const PrintAt &pr : print_blocks) {
			const OpticsPrint &print = *pr.print;
			if (!print.coat.empty()) {
				// (Stage 441) a coat's texture: its block as it is
				float *to = &scene.images[static_cast<size_t>(pr.start) * 4];
				float edge = print.coat[coat::EDGE];
				if (!print.over.empty()) {
					// its liquid's surface as it is drawn, up to the top of its edge at the glass: between the heights its vessel
					// says changed whenever this does (the rows below, zone_lo)
					const float in = tag(fnv(print.over.data(), print.over.size()));
					for (int b = 0; b < count; ++b) {
						const double *lie = &lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
						if (t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + IDS) * 4] == in && lie[2] > 0.5 && lie[14] > 0.5) {
							edge = static_cast<float>(lie[15] + (lie[SURFACE_LIE] > 0.5 ? std::max({ lie[SURFACE_LIE + 6], lie[SURFACE_LIE + 8], 0.0 }) : 0.0));
							break;
						}
					}
				}
				if (!std::equal(print.coat.begin(), print.coat.begin() + coat::EDGE, to) || edge != to[coat::EDGE] || !std::equal(print.coat.begin() + coat::EDGE + 1, print.coat.end(), to + coat::EDGE + 1)) {
					std::copy(print.coat.begin(), print.coat.end(), to);
					to[coat::EDGE] = edge;
					changed = true;
				}
				continue;
			}
			const size_t n = print.strokes.size();
			float half = 0.0f;
			for (const std::array<float, 8> &st : print.strokes) {
				half = std::max(half, st[4]);
			}
			std::vector<size_t> order(n);
			std::vector<float> lo(n);
			float longest = 0.0f;
			for (size_t k = 0; k < n; ++k) {
				const std::array<float, 8> &st = print.strokes[k];
				const float a = st[0] * print.up_x + st[1] * print.up_y, b = st[2] * print.up_x + st[3] * print.up_y;
				lo[k] = std::min(a, b) - half;
				longest = std::max(longest, std::max(a, b) + half - lo[k]);
				order[k] = k;
			}
			std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return lo[a] < lo[b]; });
			const float base = n > 0 ? lo[order[0]] : 0.0f, last = n > 0 ? lo[order[n - 1]] : 0.0f;
			const float step = std::max({ longest, (last - base) / static_cast<float>(PRINT_BUCKETS - 1), 1e-3f });
			const size_t stride = print.own ? 2 : 1; // (Stage 425) each stroke's own half after its ends
			std::vector<float> block(static_cast<size_t>(2 + PRINT_BUCKETS / 4) * 4 + n * stride * 4, 0.0f);
			block[0] = print.own ? -static_cast<float>(n) : static_cast<float>(n);
			block[1] = print.up_x;
			block[2] = print.up_y;
			block[3] = longest;
			block[4] = half;
			block[5] = base;
			block[6] = step;
			block[7] = static_cast<float>(PRINT_BUCKETS);
			size_t k = 0;
			for (int i = 0; i < PRINT_BUCKETS; ++i) {
				while (k < n && lo[order[k]] < base + static_cast<float>(i) * step) {
					++k;
				}
				block[8 + static_cast<size_t>(i)] = static_cast<float>(k);
			}
			for (size_t j = 0; j < n; ++j) {
				const size_t to = (2 + PRINT_BUCKETS / 4 + j * stride) * 4;
				std::copy(print.strokes[order[j]].begin(), print.strokes[order[j]].begin() + 4, &block[to]);
				if (print.own) {
					// (and, Stage 584, its face's normal: none 0)
					std::copy(print.strokes[order[j]].begin() + 4, print.strokes[order[j]].end(), &block[to + 4]);
				}
			}
			float *to = &scene.images[static_cast<size_t>(pr.start) * 4];
			if (!std::equal(block.begin(), block.end(), to)) {
				std::copy(block.begin(), block.end(), to);
				changed = true;
			}
		}
		if (changed) {
			scene.images_revision = next_revision();
		}
	}

	if (scene.lights.empty() || scene.lights_kelvin != room.kelvin || scene.lights_level != room.level) {
		scene.lights.assign(static_cast<size_t>(LIGHTS * LIGHT_SIZE) * 4, 0.0f);
		// the visible room's light; and (Stage 46) the long-wave room's, at the room's temperature
		const chem::optics::EnergyTable lwir_light = chem::optics::lwir_energy_table(room.kelvin);
		for (int light = 0; light < LIGHTS; ++light) {
			const chem::optics::EnergyTable &table = light == 0 ? chem::optics::room_light() : lwir_light;
			float *at = &scene.lights[static_cast<size_t>(light * LIGHT_SIZE) * 4];
			// (the long-wave light's colour is its signal as the room's white: a grey, so a pixel's sum in linear sRGB is
			// its signal in each channel)
			const double wx = light == 0 ? 1.0 : white_of().x, wz = light == 0 ? 1.0 : white_of().z;
			for (size_t j = 0; j < static_cast<size_t>(LIGHT_ENTRIES); ++j) {
				const chem::optics::EnergyEntry &e = table.entry[j];
				at[4 * j] = static_cast<float>(e.nm - chem::optics::FIRST_NM);
				at[4 * j + 1] = static_cast<float>(e.up_to.x * wx);
				at[4 * j + 2] = static_cast<float>(e.up_to.y);
				at[4 * j + 3] = static_cast<float>(e.up_to.z * wz);
			}
			// the table the other way: the share of the energy up to each whole nm (each 20 nm from 8000 nm in the
			// long-wave; the entries ascend in both), and the light's radiance there, W / m2 / sr / nm
			const int points = light == 0 ? ROW : LWIR_ROW;
			size_t j = 0;
			for (int i = 0; i < points; ++i) {
				const double nm = light == 0 ? FIRST_NM_D + i : chem::optics::lwir_nm(i), x = nm - chem::optics::FIRST_NM;
				while (j + 2 < static_cast<size_t>(LIGHT_ENTRIES) && at[4 * (j + 1)] <= x) {
					++j;
				}
				const double lo = at[4 * j], hi = at[4 * (j + 1)];
				const double part = hi > lo ? std::min(std::max((x - lo) / (hi - lo), 0.0), 1.0) : 0.0;
				float *back = &at[4 * (static_cast<size_t>(LIGHT_ENTRIES) + static_cast<size_t>(i))];
				back[0] = static_cast<float>((static_cast<double>(j) + part) / (LIGHT_ENTRIES - 1));
				// (Stage 90: the room's white at its lights' level, so a hot thing's own light is brighter against them)
				back[1] = static_cast<float>(light == 0 ? chem::optics::d65()[static_cast<size_t>(i)] / white_of().norm * ROOM_WHITE_CD_M2 * room.level / 683.002 : chem::optics::planck(nm, room.kelvin));
			}
			if (light == 0) {
				// (Stage 498) over the last entry, 65 nm wide, its colour up to each whole nanometre: what the pass reads there
				// (share), the light's own a tenth of a nanometre at a time down from the whole
				chem::optics::Xyz left = table.entry[static_cast<size_t>(LIGHT_ENTRIES) - 1].up_to;
				for (int i = ROW - 1; i >= 0; --i) {
					float *back = &at[4 * (static_cast<size_t>(LIGHT_ENTRIES) + static_cast<size_t>(i))];
					back[2] = static_cast<float>(left.x);
					back[3] = static_cast<float>(left.y);
					for (int k = 0; k < 10 && i > 0; ++k) {
						const double nm = FIRST_NM_D + i - 0.05 - 0.1 * k, e = chem::optics::d65_at(nm) * 0.1 / white_of().norm;
						const chem::optics::Xyz o = chem::optics::observer_at(nm);
						left.x -= o.x * e;
						left.y -= o.y * e;
					}
				}
			}
		}
		{
			// the temperature of a signal (on the room's scale), at 400 places evenly in its logarithm from 0.01 to 1000:
			// the debug infrared view's (after the long-wave light's table the other way)
			float *t_of = &scene.lights[static_cast<size_t>(LIGHT_SIZE + LIGHT_ENTRIES + LWIR_ROW) * 4];
			const double room_signal = chem::optics::band_signal(room.kelvin);
			for (int k = 0; k < 400; ++k) {
				const double signal = 0.01 * std::exp(std::log(1.0e5) * k / 399.0);
				t_of[k] = static_cast<float>(chem::optics::brightness_kelvin(signal * room_signal, 1.0, room.kelvin));
			}
		}
		scene.lights_kelvin = room.kelvin;
		scene.lights_level = room.level;
		scene.revision = next_revision();
	}
	// the wall's table (GAME_SPEC §12.3): made again only when what is drawn on it changes
	if (scene.wall_key != wall_key || scene.wall.empty()) {
		// (Stage 61) a room's wall as drawn, then (with anything drawn behind glass only) the wall behind glass after it:
		// in scene.wall and scene.drawn, what is drawn behind glass in `glass_drawn`; where the second begins (0: none)
		const auto tables = [&](const OpticsRoom &r, std::vector<float> &glass_drawn) {
			glass_drawn.clear();
			if (r.glass_shapes.empty()) {
				optics_wall(scene, r);
				return 0;
			}
			OpticsRoom behind = r;
			behind.shapes.insert(behind.shapes.end(), r.glass_shapes.begin(), r.glass_shapes.end());
			optics_wall(scene, behind);
			const std::vector<float> glass = scene.wall;
			for (const OpticsShape &sh : r.glass_shapes) {
				glass_drawn.insert(glass_drawn.end(), { sh.x, sh.y, sh.w, sh.h, static_cast<float>(sh.radiance) });
			}
			optics_wall(scene, r);
			const int base = static_cast<int>(scene.wall.size() / 4);
			scene.wall.insert(scene.wall.end(), glass.begin(), glass.end());
			return base;
		};
		// (Stage 294) while zoomed, the screen's own wall after the room's: a ray from past the view reads it
		std::vector<float> screen_wall;
		int screen_glass = 0;
		if (room.screen) {
			screen_glass = tables(*room.screen, scene.screen_drawn_glass);
			screen_wall = std::move(scene.wall);
			scene.screen_drawn = scene.drawn;
			for (int c = 0; c < 4; ++c) {
				scene.screen_bench[c] = (&room.screen->x)[c];
			}
		} else {
			scene.screen_drawn.clear();
			scene.screen_drawn_glass.clear();
			std::fill(std::begin(scene.screen_bench), std::end(scene.screen_bench), 0.0f);
		}
		scene.wall_glass_base = tables(room, scene.drawn_glass); // (last: the room's own in scene.drawn)
		scene.screen_wall_base = room.screen ? static_cast<int>(scene.wall.size() / 4) : 0;
		scene.screen_glass_base = room.screen ? scene.screen_wall_base + screen_glass : 0;
		scene.wall.insert(scene.wall.end(), screen_wall.begin(), screen_wall.end());
		scene.wall_key = wall_key;
		scene.wall[2] = tag(wall_key); // the pixels that show the wall alone follow it
	}
	put(5, 3, scene.wall_glass_base); // (Stage 61)
	put(10, 2, scene.screen_wall_base); // (Stage 294)
	put(10, 3, scene.screen_glass_base);
	put(3, 1, nearest);
	// The rectangles the passes over the pixels read by their own rays run over (Stage 29): one for every body that
	// bends, and every grating; with the table, so the scene's revision covers them
	scene.rectangles.clear();
	scene.covers.clear();
	scene.rectangle_bodies.clear();
	scene.rectangle_groups.clear();
	// (Stage 114) where a complex of more than one body may be reached: the box of its bodies' rectangles, grown by half
	// its width either way (as far as a ray bent by a body in front of it may come from)
	std::vector<std::array<float, 4>> reach;
	{
		std::map<int, std::array<float, 4>> boxes;
		for (int b = 0; b < count; ++b) {
			const double v = lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + WITHIN_LIE];
			if (!(v > 0.5)) {
				continue;
			}
			const int first = static_cast<int>(v - 1.0 + 0.5) % 1024;
			for (const int k : { first, b }) {
				const float *rect = &t[static_cast<size_t>(HEADER_VECS + k * BODY_VECS + RECT) * 4];
				auto found = boxes.find(first);
				if (found == boxes.end()) {
					boxes[first] = { rect[0], rect[1], rect[0] + rect[2], rect[1] + rect[3] };
				} else {
					found->second = { std::min(found->second[0], rect[0]), std::min(found->second[1], rect[1]), std::max(found->second[2], rect[0] + rect[2]), std::max(found->second[3], rect[1] + rect[3]) };
				}
			}
		}
		for (const auto &[first, box] : boxes) {
			(void)first;
			const float grow = 0.5f * (box[2] - box[0]) + 2.0f;
			reach.push_back({ box[0] - grow, box[1] - grow, box[2] + grow, box[3] + grow });
		}
	}
	std::vector<float> plain;
	std::vector<int> plain_bodies;
	for (int b = 0; b < count; ++b) {
		const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4], *refract = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4];
		const float *form = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + FORM) * 4];
		if (echoes[static_cast<size_t>(b)] != 0) {
			continue; // (a bridge's echo: its pixels are its nearest copy's)
		}
		if (form[0] > 5.5f || (refract[3] > 0.5f && (form[0] < 0.5f || form[0] > 1.5f))) {
			// (Stage 96) a tube's section: a rectangle each of its footprints, not its box
			const std::vector<std::array<float, 4>> whole{ { rect[0], rect[1], rect[0] + rect[2], rect[1] + rect[3] } };
			for (const std::array<float, 4> &part : body_prints[static_cast<size_t>(b)].empty() ? whole : body_prints[static_cast<size_t>(b)]) {
				const std::array<float, 4> r{ std::floor(part[0] - 2.0f), std::floor(part[1] - 2.0f), std::ceil(part[2] + 2.0f), std::ceil(part[3] + 2.0f) };
				bool near = false;
				for (const std::array<float, 4> &g : reach) {
					near = near || (r[0] < g[2] && g[0] < r[2] && r[1] < g[3] && g[1] < r[3]);
				}
				if (near) {
					scene.rectangles.insert(scene.rectangles.end(), r.begin(), r.end());
					scene.rectangle_bodies.push_back(b);
					scene.rectangle_groups.push_back(1);
				} else {
					plain.insert(plain.end(), r.begin(), r.end());
					plain_bodies.push_back(b);
				}
			}
		}
	}
	scene.rectangles.insert(scene.rectangles.end(), plain.begin(), plain.end());
	scene.rectangle_bodies.insert(scene.rectangle_bodies.end(), plain_bodies.begin(), plain_bodies.end());
	scene.rectangle_groups.resize(scene.rectangle_bodies.size(), 0);
	// (Stage 78) a body whose liquid is a metal: a mirror, whose rays may come to any other body in the room
	const auto mirror = [&](int b) {
		const size_t set = static_cast<size_t>(t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + SET) * 4]);
		if ((set + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) > rows.size()) {
			return false;
		}
		const float *k = &rows[(set * ROWS_PER_SET + LIQUID_K_ROW) * ROW];
		return k[0] > 0.0f || k[ROW / 2] > 0.0f || k[ROW - 1] > 0.0f;
	};
	// (Stage 83) each body's group: the one it stands in, and in that, to the one that stands in none; a group's rows
	// (all its bodies'), and whether it holds a mirror
	std::vector<int> root(static_cast<size_t>(count));
	for (int b = 0; b < count; ++b) {
		const double v = lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + WITHIN_LIE];
		root[static_cast<size_t>(b)] = v > 0.5 ? static_cast<int>(v - 1.0 + 0.5) % 1024 : b;
	}
	std::vector<std::array<float, 4>> group_rect(static_cast<size_t>(count));
	std::vector<bool> group_mirror(static_cast<size_t>(count), false);
	// (Stage 109) and whether it bends rays (a clear surface, whose first reflection is a ray of its own, as a mirror's)
	std::vector<bool> group_clear(static_cast<size_t>(count), false);
	const auto bends = [&](int b) {
		const float shape = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + FORM) * 4];
		return t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 3] > 0.5f && (shape < 0.5f || shape > 1.5f) && shape < 2.5f;
	};
	for (int b = 0; b < count; ++b) {
		const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		group_rect[static_cast<size_t>(b)] = { rect[0], rect[1], rect[2], rect[3] };
	}
	for (int b = 0; b < count; ++b) {
		const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		std::array<float, 4> &g = group_rect[static_cast<size_t>(root[static_cast<size_t>(b)])];
		const float top = std::min(g[1], rect[1]), foot = std::max(g[1] + g[3], rect[1] + rect[3]);
		g[1] = top;
		g[3] = foot - top;
		if (mirror(b)) {
			group_mirror[static_cast<size_t>(root[static_cast<size_t>(b)])] = true;
		}
		if (bends(b)) {
			group_clear[static_cast<size_t>(root[static_cast<size_t>(b)])] = true;
		}
	}
	// (Stage 133, the user's choice) each body's colour: its rows of light (what it lets through, takes in, glows, hazes), and
	// its strata's. A pixel's kept beams carry its reflections' light, which a colour changing alone changes: a clear
	// vessel's own colour is in its shape (its later branch goes back through its liquid), and the colour of what its
	// reflections may meet, in another layer, in what its pixels follow. (Every fourth wavelength: a colour changes
	// smoothly across the spectrum.)
	std::vector<float> colour_tag(static_cast<size_t>(count), 0.0f);
	std::vector<float> colour_ids(static_cast<size_t>(count), 0.0f);
	std::vector<std::vector<float>> colour_rows(static_cast<size_t>(count));
	for (int b = 0; b < count; ++b) {
		const double *lie = &lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
		std::vector<float> &now = colour_rows[static_cast<size_t>(b)];
		const auto rows_of = [&](size_t its) {
			if ((its + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) <= rows.size()) {
				// (Stage 568: but for what is held up by height where it is drawn where it was: that is in its content, which says on
				// which rows it changed)
				constexpr size_t EVERY = 4, PART = (static_cast<size_t>(ROWS_PER_SET * ROW) + EVERY - 1) / EVERY;
				const size_t had = now.size(), base = its * ROWS_PER_SET * ROW, table = (its * ROWS_PER_SET + BANDS_ROW) * ROW;
				const size_t held_from = rows[table + HELD_FLOOR] != 0.0f ? table + HELD_FLOOR : 0, held_to = held_from != 0 ? table + HELD_AT + HELD_SAMPLES : 0;
				now.resize(had + PART);
				const float *from = &rows[base];
				float *to = &now[had];
				for (size_t i = 0; i < PART; ++i) { // (Stage 559: written in place, not pushed one by one)
					const size_t at = base + i * EVERY;
					to[i] = at >= held_from && at < held_to ? 0.0f : from[i * EVERY];
				}
			}
		};
		rows_of(static_cast<size_t>(t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + SET) * 4]));
		for (int j = 0; lie[2] > 0.5 && j < static_cast<int>(lie[STRATA_LIE]) && j < trace::STRATA_MOST; ++j) {
			rows_of(static_cast<size_t>(lie[STRATA_SETS + j]));
		}
		// (Stage 137) as it was last tagged, where its rows have not moved visibly since: a hundredth of each, and a
		// ten-thousandth of what light there is (the reflections it changes are a few hundredths of a pixel's light)
		const float id = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + IDS) * 4];
		colour_ids[static_cast<size_t>(b)] = id;
		bool kept = false;
		for (size_t o = 0; o < scene.colour_ids.size() && !kept; ++o) {
			if (scene.colour_ids[o] != id || scene.colour_rows[o].size() != now.size()) {
				continue;
			}
			bool same = true;
			for (size_t i = 0; i < now.size() && same; ++i) {
				const float was = scene.colour_rows[o][i];
				same = std::fabs(now[i] - was) <= 0.01f * std::fabs(was) + 1.0e-4f;
			}
			if (same) {
				colour_tag[static_cast<size_t>(b)] = scene.colour_tags[o];
				now = scene.colour_rows[o]; // (what it is held to stays the rows it was tagged with: a slow drift adds up)
				kept = true;
			}
		}
		if (!kept) {
			colour_tag[static_cast<size_t>(b)] = tag(fnv(now.data(), now.size() * sizeof(float)));
		}
	}
	scene.colour_ids = colour_ids;
	scene.colour_tags = colour_tag;
	scene.colour_rows = std::move(colour_rows);
	// (Stage 281) each body's light as a ray past it reads it, a tag (its BUBBLES_DRAWN's w): everything of it the pass's
	// shading reads (every row of its sets exactly, the long-wave's; its strata's; its glow, its bubbles; its temperatures
	// where they show; what it holds and sees). A kept beam whose legs brought a body's light as light is
	// traced again where that body's tag changes (the per-pixel source's guard_tag): exact, as O12 holds it.
	std::vector<uint64_t> glowing(static_cast<size_t>(count), 0); // (Stage 553) its temperatures' signature where they show (0: they do not)
	for (int b = 0; b < count; ++b) {
		const double *lie = &lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
		const int at = HEADER_VECS + b * BODY_VECS;
		const size_t vec = static_cast<size_t>(at) * 4;
		uint64_t h = fnv(&t[vec + IDS * 4 + 1], sizeof(float));
		// its temperatures where its light depends on them, as a pixel's key has them (Stage 46): in the long-wave, and in the
		// visible from 500 K (a bath warming by a hair at every step traced again every beam whose branch met it)
		const size_t own_set = static_cast<size_t>(t[vec + SET * 4]);
		const size_t temps = (own_set * ROWS_PER_SET + TEMPS_ROW) * ROW;
		double hottest = t[vec + KELVIN_VEC * 4 + KELVIN_PART];
		if (temps + ROW <= rows.size() && (rows[temps] > 0.5f || rows[temps + TEMPS_CONTENTS] > 0.5f)) {
			hottest = rows[temps + TEMPS_HOTTEST];
		}
		const bool warm = t[4 * 4 + 3] > 0.5f || hottest >= 500.0;
		const auto sets_rows = [&](size_t its) {
			if ((its + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) <= rows.size()) {
				h = shown_rows(&rows[its * ROWS_PER_SET * ROW], warm ? ROWS_PER_SET : TEMPS_ROW, h);
			}
			if (long_wave_seen && (its + 1) * static_cast<size_t>(ROWS_PER_SET * LWIR_ROW) <= lwir.size()) { // (Stage 422: where it is read)
				h = fnv(&lwir[its * ROWS_PER_SET * LWIR_ROW], static_cast<size_t>(ROWS_PER_SET * LWIR_ROW) * sizeof(float), h);
			}
		};
		sets_rows(own_set);
		for (int j = 0; lie[2] > 0.5 && j < static_cast<int>(lie[STRATA_LIE]) && j < trace::STRATA_MOST; ++j) {
			sets_rows(static_cast<size_t>(lie[STRATA_SETS + j]));
		}
		h = fnv(&t[vec + GLOW * 4], 3 * sizeof(float), h);
		h = fnv(&t[vec + 6 * 4], 4 * sizeof(float), h); // (its boiling's bubbles, Stage 45)
		h = fnv(&t[vec + 8 * 4], 4 * sizeof(float), h); // (an electrode's plume, Stage 159)
		h = fnv(&t[vec + BUBBLES_DRAWN * 4], 3 * sizeof(float), h);
		h = fnv(&t[vec + GAS_DRAWN * 4], 4 * sizeof(float), h);
		h = fnv(&t[vec + FLOCS_DRAWN * 4], 4 * sizeof(float), h); // (Stage 316: its flocs and its solids' front)
		for (int k = 0; k < static_cast<int>(t[vec + FLAME_CYCLE * 4 + 2] + 0.5f) && k < FIELD_PARTS_MOST; ++k) {
			// (Stage 648) a flame's parts: their codes and scales, and their sets' rows
			h = fnv(&t[vec + FLAME_PARTS * 4 + static_cast<size_t>(2 * k)], 2 * sizeof(float), h);
			sets_rows(static_cast<size_t>(static_cast<int>(t[vec + FLAME_PARTS * 4 + static_cast<size_t>(2 * k)] + 0.5f) / FIELD_PART_SETS));
		}
		if (warm) {
			h = fnv(&t[vec + KELVIN_VEC * 4 + KELVIN_PART], sizeof(float), h);
			uint64_t g = fnv(&t[vec + KELVIN_VEC * 4 + KELVIN_PART], sizeof(float));
			g = temps + ROW <= rows.size() ? fnv(&rows[temps], ROW * sizeof(float), g) : g;
			glowing[static_cast<size_t>(b)] = g == 0 ? 1 : g;
		}
		put(at + BUBBLES_DRAWN, 3, tag(h));
	}
	// Which bodies a body's pixels follow (GAME_SPEC §12.3): those on a layer further from the eye that share its rows, and
	// (Stage 114) those of its own complex, where they stand and what lies in them. A ray goes on to no other body of its
	// own layer; one turned back toward the eye meets the layers in front, whose bodies its pixel then does not follow:
	// it is traced at every read (the per-pixel source's ray_chained). A mirror's follow every body; (Stage 109) a clear
	// surface's, every body of another layer (its first reflection's ray walks them, in front and behind).
	// (Stage 1616) the layers where glassware stands off its plane, and the beams there follow them. (Stage 1690) Wider than the
	// pass's own rule, which asks of the bodies a ray met (stands_apart, stands_off), not of the layer: a beam kept for a layer
	// is kept for more than the pass's flats need, so no beam is missed; the two are not one test
	std::array<char, 8> layer_apart{};
	for (int b = 0; b < count; ++b) {
		const size_t r = static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4;
		const int l = static_cast<int>(t[r + 1] + 0.5f);
		if (t[r + 3] > 0.5f && std::abs(lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + DEPTH_LIE]) > 1.0e-3 && l >= 0 && l < 8) {
			layer_apart[static_cast<size_t>(l)] = 1;
		}
	}
	const auto apart_at = [&](float layer) { const int l = static_cast<int>(layer + 0.5f); return l >= 0 && l < 8 && layer_apart[static_cast<size_t>(l)] != 0; };
	const auto reaches = [&](int o, int b, float layer, const float *, const float *other) {
		const float there = t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + REFRACT) * 4 + 1];
		const std::array<float, 4> &rect = group_rect[static_cast<size_t>(root[static_cast<size_t>(b)])];
		if (!(other[1] < rect[1] + rect[3] + 1.0f && other[1] + other[3] + 1.0f > rect[1]) || o == b) {
			return false;
		}
		// (Stage 1616) a flat thing of its own layer where glassware stands off its plane: its rays meet it by its depth,
		// bent (as they meet one of another layer)
		const bool flat = !(t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + REFRACT) * 4 + 3] > 0.5f) && apart_at(layer);
		if (there != layer || root[static_cast<size_t>(o)] == root[static_cast<size_t>(b)] || flat) {
			return true;
		}
		// (Stage 441) and a coat on glass of its own layer, its own glass's first: its drops and crystals turn the line where
		// it arrives (ray_met), though it is a flat thing of no complex
		const float *form = &t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4];
		return form[0] > 3.5f && form[0] < 4.5f && form[3] < -1.5f && other[0] < rect[0] + rect[2] + 1.0f && other[0] + other[2] + 1.0f > rect[0];
	};
	const auto mirrored = [&](int o, int b, float layer) {
		const float there = t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + REFRACT) * 4 + 1];
		const bool flat = !(t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + REFRACT) * 4 + 3] > 0.5f) && apart_at(layer); // (Stage 1616: its own layer's too, off its plane)
		return group_clear[static_cast<size_t>(root[static_cast<size_t>(b)])] && (there != layer || flat);
	};
	// (Stage 1818) which of a span's two ranges a body's crossings and changes are in: 1, a wide vessel's (its width on the
	// screen by its scale); 0, a narrow one's; 2, both: what is no vessel (a print or a dew on a tube's glass), which no ray's crossing
	// is kept under, so that its change is held against every row the ray crossed
	const auto side_of = [&](int b) {
		const float *of = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4];
		return of[FORM * 4] > 0.5f ? 2 : static_cast<double>(of[RECT * 4 + 2]) * static_cast<double>(of[FORM * 4 + 1]) >= WIDE_CM ? 1 : 0;
	};
	const auto every = [&](int b) { return group_mirror[static_cast<size_t>(root[static_cast<size_t>(b)])]; };
	bool groups = false; // (Stage 114) whether any complex has more than one body
	// (Stage 83, 114) on each complex's first, in its head's WITHIN_LIE: how many bodies of the complex follow it (three at
	// most) and eight more if the complex holds a mirror, negated: -(n + 8 m)
	for (int b = 0; b < count; ++b) {
		double &lie = lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + WITHIN_LIE];
		if (root[static_cast<size_t>(b)] != b) {
			continue;
		}
		int n = 0;
		for (int o = b + 1; o < count && n < 3 && root[static_cast<size_t>(o)] == b; ++o) {
			++n;
		}
		lie = -(n + (group_mirror[static_cast<size_t>(b)] ? 8.0 : 0.0));
		groups = groups || n > 0;
	}
	// What stands behind each body, in its rows, on a layer further from the eye: a signature of it (where it
	// stands, what it is and what it holds), which a pixel's history follows (GAME_SPEC §12.3): a pixel of a held
	// vessel whose rays reach a body that has changed colour is read again (Stage 78: a mirror's, every other body)
	for (int b = 0; b < count; ++b) {
		const bool all = every(b);
		const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		const float layer = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1];
		bool lower = false;
		uint64_t h = 1469598103934665603ull;
		for (int o = 0; o < count; ++o) {
			const float *other = &t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + RECT) * 4];
			if (all ? o != b : (reaches(o, b, layer, rect, other) || mirrored(o, b, layer))) {
				lower = true;
				if (mirrored(o, b, layer)) {
					h = fnv(&colour_tag[static_cast<size_t>(o)], sizeof(float), h); // (Stage 133: what its reflections may meet)
				}
				h = fnv(other, 4 * sizeof(float), h);
				h = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4], 4 * sizeof(float), h);
				h = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + IDS) * 4], 2 * sizeof(float), h);
				// (Stage 1293) and its bubbles (its vec4s 6 and 8): in no signature of its own, its pixels keyed by what they see of
				// them, and the rays that reach it from here see them wherever they meet it
				h = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + STEAM_VEC) * 4], 4 * sizeof(float), h);
				h = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + 8) * 4], 4 * sizeof(float), h);
				h = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + MORE) * 4], sizeof(float), h); // (Stage 1887: and what it holds up, its haze: the same)
			}
		}
		put(HEADER_VECS + b * BODY_VECS + SET, 2, lower ? tag(h) : 0.0);
	}
	// Each body's tags (Stage 33; the shapes' head, its vec4s 7 to 9). Its shape tag: everything the way of a
	// ray through its glass depends on, and nothing of its colour: where it stands and how (its rectangle, form,
	// glass, layer), how it lies, its glass's and its liquid's indices, the vessel it is made as. Its content
	// tag, where what lies in it is given: the liquid's level and its vortex, the sediment and its pile; now,
	// and as the scene before this had it, with the rows of the screen between which the two differ (a level
	// that rises changes nothing under where it was or over where it is). And for what stands behind it, in its
	// rows, on a layer further from the eye, which its rays can reach: a signature of the shape tags, one of the
	// content tags now and before, and all the rows that changed. A pixel's beams are kept while the shape tags
	// of what it looks through are the same and what lies there has changed only on rows its rays do not pass.
	{
		const auto lie_of = [&](const std::vector<double> &from, int b) { return &from[static_cast<size_t>(b) * SHAPE_BLOCK * 4]; };
		std::vector<float> bent_was(static_cast<size_t>(count), -1.0f); // (Stage 564) its shape tag before a slight move of its rays (-1: none waits)
		std::vector<char> bent_new(static_cast<size_t>(count), 0);
		std::vector<uint64_t> shape_rest(static_cast<size_t>(count), 0);
		std::vector<float> shape_tag(static_cast<size_t>(count), 0.0f), content_tag(static_cast<size_t>(count), 0.0f), content_was(static_cast<size_t>(count), 0.0f);
		std::vector<double> surfaces(static_cast<size_t>(count), 0.0);
		std::vector<double> zone_lo(static_cast<size_t>(count), 1.0e30), zone_hi(static_cast<size_t>(count), -1.0e30);
		// the scene before: each body by its id
		const bool had = scene.table.size() == t.size() && scene.lies.size() == lies.size();
		const int count_was = had ? std::min(static_cast<int>(scene.table[0]), MAX_BODIES) : 0;
		std::vector<int> before(static_cast<size_t>(count), -1);
		bool as_before = had && count_was == count;
		for (int b = 0; b < count; ++b) {
			const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
			const double *lie = lie_of(lies, b);
			const bool given = lie[2] > 0.5; // what lies in it is traced: its liquid's surface and its heap are not the glass's
			// (Stage 347) the n-th body with its id is the n-th with it before: bodies of one thing share its id (a
			// thermometer's), and each found the first's, its content's tag before never its own, and every pixel through it
			// was traced again at every step of the lab
			int nth = 0;
			for (int e = 0; e < b; ++e) {
				nth += t[static_cast<size_t>(HEADER_VECS + e * BODY_VECS + IDS) * 4] == t[at + IDS * 4] ? 1 : 0;
			}
			for (int o = 0; o < count_was; ++o) {
				if (scene.table[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + IDS) * 4] == t[at + IDS * 4] && nth-- == 0) {
					before[static_cast<size_t>(b)] = o;
					break;
				}
			}
			const int o = before[static_cast<size_t>(b)];
			// (Stage 431) a heap drawn as it was until it has moved a 64th of a pixel (its height and its foot's radius): a
			// heap that dissolves by a 1,024th a step (fizz's malachite) changed its vessel's rows from its foot to its top at
			// every step, and every beam through them was traced again. One that stands is drawn as it is, to the bit.
			if (o >= 0 && heaped[static_cast<size_t>(b)] != 0 && static_cast<size_t>(o) < scene.heaped.size() && scene.heaped[static_cast<size_t>(o)] != 0) {
				const size_t was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				const float height_was = scene.table[was_at + FORM * 4 + 3], foot_was = scene.table[was_at + MORE * 4 + 2], level_was = scene.table[was_at + MORE * 4 + 3];
				if (std::abs(t[at + FORM * 4 + 3] - height_was) < HEAP_HELD_PX && std::abs(t[at + MORE * 4 + 2] - foot_was) < HEAP_HELD_PX &&
						std::abs(t[at + MORE * 4 + 3] - level_was) < HEAP_HELD_PX) { // (Stage 473: and its level)
					t[at + FORM * 4 + 3] = height_was;
					t[at + MORE * 4 + 2] = foot_was;
					t[at + MORE * 4 + 3] = level_was;
				}
			}
			uint64_t h = fnv(&t[at + RECT * 4], 4 * sizeof(float));
			h = fnv(&t[at + FORM * 4], (given ? 2 : 4) * sizeof(float), h);
			if (!given) {
				h = fnv(&t[at + MORE * 4], 4 * sizeof(float), h);
			}
			h = fnv(&t[at + REFRACT * 4], 4 * sizeof(float), h);
			if (t[at + FORM * 4] > 1.5f) {
				h = fnv(&t[at + GLOW * 4], 4 * sizeof(float), h); // (a prism's third corner)
			}
			if (t[at + FORM * 4] > 3.5f && t[at + FORM * 4] < 4.5f && t[at + FORM * 4 + 3] < -1.5f) {
				// (Stage 518) a coat's drops and crystals turn the rays that cross it (Stage 441): its block, which is its content (below)
				h = fnv(coats[static_cast<size_t>(b)].data(), std::min(coats[static_cast<size_t>(b)].size(), static_cast<size_t>(coat::HEAD_VECS) * 4) * sizeof(float), h);
			}
			uint64_t bent = FNV_FROM; // (Stage 564: its liquid's index apart, which a slight move of changes alone)
			const size_t set = static_cast<size_t>(t[at + SET * 4]);
			if ((set + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) <= rows.size()) {
				bent = fnv(&rows[(set * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW], ROW * sizeof(float), bent); // its liquid's index
				h = fnv(&rows[(set * ROWS_PER_SET + WALL_INDEX_ROW) * ROW], ROW * sizeof(float), h); // and its glass's
				h = fnv(&rows[(set * ROWS_PER_SET + LIQUID_K_ROW) * ROW], ROW * sizeof(float), h); // and its liquid's k (Stage 78)
			}
			for (int j = 0; given && j < static_cast<int>(lie[STRATA_LIE]) && j < trace::STRATA_MOST; ++j) { // (Stage 127) each stratum's index and k
				const size_t its = static_cast<size_t>(lie[STRATA_SETS + j]);
				if ((its + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) <= rows.size()) {
					bent = fnv(&rows[(its * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW], ROW * sizeof(float), bent);
					h = fnv(&rows[(its * ROWS_PER_SET + LIQUID_K_ROW) * ROW], ROW * sizeof(float), h);
				}
			}
			// (Stage 460) a graded liquid's bands and their indices: the way its rays bend
			if (given && lie[SURFACE_LIE + 3] > 0.5) {
				const size_t its = static_cast<size_t>(lie[SURFACE_LIE + 3]) - 1, table = (its * ROWS_PER_SET + BANDS_ROW) * ROW;
				// (Stage 537: where each lies and what its index runs on by; not what its colour does, nor which set is its, nor
				// the row's other tenants: what is held up by height)
				h = fnv(&rows[table], sizeof(float), h);
				for (int k = 0; k < static_cast<int>(rows[table]) && k < MAX_BANDS; ++k) {
					const size_t entry = table + 1 + static_cast<size_t>(BAND_STRIDE * k);
					h = fnv(&rows[entry + 1], 3 * sizeof(float), h);
					bent = fnv(&rows[entry + BAND_INDEX_RUNS], 2 * sizeof(float), bent);
					const size_t band = static_cast<size_t>(rows[entry]);
					if ((band + 1) * static_cast<size_t>(ROWS_PER_SET * ROW) <= rows.size()) {
						bent = fnv(&rows[(band * ROWS_PER_SET + LIQUID_INDEX_ROW) * ROW], ROW * sizeof(float), bent);
					}
				}
			}
			h = fnv(lie + 2, (given ? 12 : 26) * sizeof(double), h);
			const glass::Vessel *made = scene.vessels[static_cast<size_t>(b)];
			if (made != nullptr && made->kind == "balloon") {
				// (Stage 1429) a balloon's shape by what it is (it is made afresh as it fills)
				const double shape[4] = { made->height, made->diameter, made->wall, made->floor };
				h = fnv(shape, sizeof shape, h);
			} else {
				// (Stage 1953) by its shape, not by where it lies in memory: a tag made of an address was another at every run
				const uint64_t shape = made != nullptr ? glass::shape_key_kept(*made) : 0;
				h = fnv(&shape, sizeof shape, h);
			}
			h = fnv(lie + DEPTH_LIE, 2 * sizeof(double), h); // (Stage 83: its depth, and what it stands in)
			// (Stage 96) a tube's section: its path, bore, wall and stretch are its shape (two paths may have one box); its
			// slugs are what lies in it, never its shape
			uint64_t lying = fnv(lie + 14, 14 * sizeof(double));
			lying = fnv(lie + STRATA_LIE, 4 * sizeof(double), lying); // (Stage 127) its strata: how many, where they meet
			lying = fnv(lie + SURFACE_LIE, 12 * sizeof(double), lying); // (Stage 165) its surface's shape
			lying = fnv(lie + SLABS_LIE, 2 * SLABS_MOST * sizeof(double), lying); // (Stage 485) what lies off its floor
			// (Stage 174) and its heap as the flat read has it (FORM w, MORE z): what a ray from a vessel in front of it meets
			// there (a malachite heap dissolving under a bottle held over it left kept beams through it as they were, O12)
			lying = fnv(&t[at + FORM * 4 + 3], sizeof(float), lying);
			lying = fnv(&t[at + MORE * 4 + 2], sizeof(float), lying);
			if (t[at + FORM * 4] < 0.5f && t[at + MORE * 4 + 1] > 0.0f) { // (Stage 490: and its bed seen through)
				lying = fnv(&t[at + MORE * 4 + 1], sizeof(float), lying);
			}
			for (const OpticsSection &section : scene.sections) {
				if (section.body != b) {
					continue;
				}
				h = fnv(section.path.vertices().data(), section.path.vertices().size() * sizeof(chem::PathVertex), h);
				h = fnv(&section.bore, 4 * sizeof(double), h); // (its bore, wall, from and to)
				h = fnv(&section.stream, sizeof section.stream, h); // (Stage 172: a stream's form)
				for (const auto &[to, liquid] : section.slugs) {
					const double is[2] = { to, liquid ? 1.0 : 0.0 };
					lying = fnv(is, sizeof is, lying);
				}
			}
			// (Stage 169) not its colours: its later branches' light, through it, is kept as their geometry and coloured where
			// it is read (Stage 133 put its colour tag here); what they meet of other bodies is in the signature of what
			// stands behind (below), as a mirror's is
			// (Stage 564) and where its liquid's index alone has moved, slightly: its tag as it was, which the tiles whose turn has
			// not come go on by; until every one has taken the new one up
			// (Stage 1616) its layer, and the bodies of its complex (one carried may join it, or leave it, where it meets it)
			h = fnv(&t[at + REFRACT * 4 + 1], sizeof(float), h);
			for (int c = 0; c < count; ++c) {
				const double within = lie_of(lies, c)[WITHIN_LIE];
				if (c != b && within > 0.5 && static_cast<int>(within - 1.0 + 0.5) % 1024 == b) {
					h = fnv(&t[static_cast<size_t>(HEADER_VECS + c * BODY_VECS + IDS) * 4], sizeof(float), h); // (by its name: a view culls, indices move)
				}
			}
			shape_rest[static_cast<size_t>(b)] = h;
			shape_tag[static_cast<size_t>(b)] = tag(fnv(&bent, sizeof bent, h));
			if (o >= 0 && static_cast<size_t>(o) < scene.shape_rest.size() && scene.shape_rest[static_cast<size_t>(o)] == h) {
				const float was = static_cast<float>(lie_of(scene.lies, o)[28]), waited = scene.table[static_cast<size_t>(BENT_BASE) * 4 + static_cast<size_t>(o)];
				if (was == shape_tag[static_cast<size_t>(b)]) {
					bent_was[static_cast<size_t>(b)] = bent_waits > 0.0 ? waited : -1.0f;
				} else if (slight[static_cast<size_t>(b)] != 0 && !(bent_waits > 0.0)) {
					bent_was[static_cast<size_t>(b)] = was;
					bent_new[static_cast<size_t>(b)] = 1;
				}
			}
			// (Stage 65: and its liquid's surface row, FORM z, which says where a ray is in its liquid's core; it
			// follows the vessel's condensed volume, not what lies in it, so a level that stands while the volume
			// moves left a kept ray's route as it was)
			// (Stage 518: from its rectangle's top; and a vessel carried holds what it held: its surface is drawn on a 64th of the
			// screen's pixels, and lay a 64th higher or lower in it at every move of the hand)
			double surface = static_cast<double>(t[at + FORM * 4 + 2]) - static_cast<double>(t[at + RECT * 4 + 1]);
			if (o >= 0 && scene.surfaces.size() > static_cast<size_t>(o)) {
				const size_t was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				const bool carried = scene.table[was_at + RECT * 4] != t[at + RECT * 4] || scene.table[was_at + RECT * 4 + 1] != t[at + RECT * 4 + 1];
				// (and set down or held still, what it was said to be until it is drawn elsewhere)
				const bool still_drawn = !carried && scene.table[was_at + FORM * 4 + 2] == t[at + FORM * 4 + 2];
				if (still_drawn || (carried && std::abs(surface - scene.surfaces[static_cast<size_t>(o)]) < SURFACE_HELD_PX)) {
					surface = scene.surfaces[static_cast<size_t>(o)];
				}
			}
			surfaces[static_cast<size_t>(b)] = surface;
			if (held_up_ids[static_cast<size_t>(b)] != 0) { // (Stage 568)
				lying = fnv(&held_up_ids[static_cast<size_t>(b)], sizeof(uint64_t), lying);
			}
			const std::vector<float> &coated = coats[static_cast<size_t>(b)];
			content_tag[static_cast<size_t>(b)] = given ? tag(fnv(&surface, sizeof surface, lying)) : coated.empty() ? 0.0f : tag(fnv(coated.data(), coated.size() * sizeof(float)));
			as_before = as_before && o == b && static_cast<float>(lie_of(scene.lies, o)[30]) == content_tag[static_cast<size_t>(b)];
		}
		// (Stage 518) Whether each body is the one it was (the same things in the same order, the layers where they were),
		// and where any moved, came or went: the box of their rectangles, as they were and as they are. A complex one of
		// whose bodies did is all in it, with those it had: a ray inside it may meet any of them.
		bool stood = had && static_cast<int>(scene.table[0]) == count && scene.table[3 * 4 + 1] == t[3 * 4 + 1] && scene.table[3 * 4] == t[3 * 4] && scene.table[2 * 4] == t[2 * 4];
		for (int b = 0; b < count && stood; ++b) {
			const size_t layer_at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1;
			stood = before[static_cast<size_t>(b)] == b && scene.table[layer_at] == t[layer_at]; // (Stage 1616: and on the layer it was)
		}
		std::array<double, 4> moved_in = { 1.0e30, 1.0e30, -1.0e30, -1.0e30 };
		const double gap = t[3 * 4], front = t[3 * 4 + 1], deep = FRONT_DEEP * gap;
		bool in_front = front > 0.5; // (whether only bodies of the nearest layer moved, as deep as it is read)
		if (!stood) { // (Stage 564: other bodies: nothing waits)
			bent_waits = 0.0;
			std::fill(bent_was.begin(), bent_was.end(), -1.0f);
			std::fill(bent_new.begin(), bent_new.end(), char(0));
		}
		if (stood) {
			const auto first_of = [&](const std::vector<double> &from, int b) {
				const double v = lie_of(from, b)[WITHIN_LIE];
				return v > 0.5 ? static_cast<int>(v - 1.0 + 0.5) % 1024 : b;
			};
			std::vector<char> of_moved(static_cast<size_t>(count), 0); // (by a complex's first, as it is or as it was)
			for (int b = 0; b < count; ++b) {
				if (static_cast<float>(lie_of(scene.lies, b)[28]) != shape_tag[static_cast<size_t>(b)] && bent_new[static_cast<size_t>(b)] == 0) { // (Stage 564: not a slight move: it is taken up in turns)
					of_moved[static_cast<size_t>(first_of(lies, b))] = 1;
					of_moved[static_cast<size_t>(first_of(scene.lies, b))] = 1;
				}
			}
			for (int b = 0; b < count; ++b) {
				if (of_moved[static_cast<size_t>(first_of(lies, b))] == 0 && of_moved[static_cast<size_t>(first_of(scene.lies, b))] == 0) {
					continue;
				}
				const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4;
				for (const bool now : { true, false }) {
					const float *rect = now ? &t[at] : &scene.table[at];
					const double *lie = lie_of(now ? lies : scene.lies, b);
					// (a body of revolution is as deep as it is wide stood upright, and a thing that bends nothing is met as a box so
					// deep; any other, at most as its longer side)
					const bool round = rect[FORM * 4] < 0.5f, laid = lie[2] > 0.5, flat = !(rect[REFRACT * 4 + 3] > 0.5f);
					const double across = round && laid ? lie[10] : flat || (round && lie[3] == 0.0) ? static_cast<double>(rect[2]) : static_cast<double>(std::max(rect[2], rect[3]));
					const double half = 0.5 * across + 2.0 + std::abs(lie[DEPTH_LIE]);
					in_front = in_front && static_cast<double>(rect[REFRACT * 4 + 1]) == front && half <= deep;
				}
				for (const OpticsSection &section : scene.sections) {
					in_front = in_front && section.body != b; // (a tube's path may go in depth)
				}
				for (const float *rect : { &t[at], &scene.table[at] }) {
					moved_in[0] = std::min(moved_in[0], static_cast<double>(rect[0]) - MOVED_BESIDE);
					moved_in[1] = std::min(moved_in[1], static_cast<double>(rect[1]) - MOVED_BESIDE);
					moved_in[2] = std::max(moved_in[2], static_cast<double>(rect[0]) + static_cast<double>(rect[2]) + MOVED_BESIDE);
					moved_in[3] = std::max(moved_in[3], static_cast<double>(rect[1]) + static_cast<double>(rect[3]) + MOVED_BESIDE);
				}
			}
		}
		in_front = in_front && moved_in[0] > -MOVED_OFF && moved_in[1] > -MOVED_OFF && moved_in[2] < 1920.0 + MOVED_OFF && moved_in[3] < 1080.0 + MOVED_OFF;
		std::array<double, 4> cells = { 0.0, 0.0, 0.0, 0.0 };
		if (in_front && moved_in[2] >= moved_in[0]) {
			const auto cell = [](double v, double side, int most) { return std::clamp(static_cast<int>(std::floor(v / side)), 0, most - 1); };
			for (int r = cell(moved_in[1], 1080.0 / MOVED_ROWS, MOVED_ROWS); r <= cell(moved_in[3], 1080.0 / MOVED_ROWS, MOVED_ROWS); ++r) {
				for (int c = cell(moved_in[0], 1920.0 / MOVED_COLS, MOVED_COLS); c <= cell(moved_in[2], 1920.0 / MOVED_COLS, MOVED_COLS); ++c) {
					cells[static_cast<size_t>(r / 2)] += static_cast<double>(1 << (c + (r % 2) * MOVED_COLS));
				}
			}
		}
		const bool still = stood && moved_in[2] < moved_in[0]; // (nothing moved since the scene before: what moved before it stands)
		const std::array<double, 4> where = { in_front ? 1.0 : 0.0, -front * gap - deep, -front * gap + deep, 0.0 };
		for (int k = 0; k < 3 * 4; ++k) { // (Stage 1241: the fourth, the slight move's wait before, put below)
			const size_t part = static_cast<size_t>(k % 4);
			put(STOOD_BASE, k, still ? static_cast<double>(scene.table[static_cast<size_t>(STOOD_BASE) * 4 + static_cast<size_t>(k)]) : k < 4 ? moved_in[part] : k < 8 ? where[part] : cells[part]);
		}
		// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") the carries: each body that bends the view and stands
		// elsewhere than it did, as wide, as high and as turned as it was, the view the same: its pixels' picture goes with it by
		// the whole pixels between its places, each rounded (so the pictures of many moves never drift from it). Said for the
		// frames that stepped the scene before, by its revision; a scene in which nothing moved says what the last said.
		if (!still) {
			const bool same_view = had && scene.table[5 * 4] == t[5 * 4] && scene.table[5 * 4 + 1] == t[5 * 4 + 1] && scene.table[5 * 4 + 2] == t[5 * 4 + 2];
			int carries = 0;
			double carried_in[4] = { 1.0e30, 1.0e30, -1.0e30, -1.0e30 };
			for (int b = 0; b < count && same_view && carries < CARRY_MOST; ++b) {
				const int o = before[static_cast<size_t>(b)];
				const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
				if (o < 0 || !(t[at + REFRACT * 4 + 3] > 0.5f)) {
					continue;
				}
				const size_t was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				const float *is = &t[at + RECT * 4], *was = &scene.table[was_at + RECT * 4];
				const double *lie_is = lie_of(lies, b), *lie_was = lie_of(scene.lies, o);
				if (t[at + FORM * 4] != scene.table[was_at + FORM * 4]) {
					continue;
				}
				if (lie_is[3] != lie_was[3]) {
					// (Stage 1737, "What moves is shown where it is": turned) a body that turned (and went, both at once: a pour), as
					// wide and as high upright as it was: each pixel it bends takes the state of the pixel its part was at, under
					// the turn and the shift between its two lies (its frame's pivot, cosine and sine, its upright rectangle's corner;
					// GAME_SPEC §12.3). Said as where a pixel's part was, about the middle of its rectangle now: m + R(p - m) + d, R
					// the turn back by its sine (marked: 8 more; its cosine its root), d said here. Each frame's map is found from
					// the two lies themselves, never added up frame by frame, so its outline never drifts from it; what a pixel
					// shows within comes from the nearest pixel (near the pivot, under half a pixel a frame, its own: it lags
					// half a pixel a frame it waits, at most seven), and is traced again on its tile's turn as before
					if (lie_is[10] != lie_was[10] || lie_is[11] != lie_was[11]) {
						continue; // (its size changed too: lifted nearer, or out of the cabinet while zoomed)
					}
					struct Frame {
						double px, py, c, s, x0, y0;
					};
					const auto frame_of = [](const double *lie) {
						return lie[3] != 0.0 ? Frame{ lie[4], lie[5], lie[6], lie[7], lie[8], lie[9] } : Frame{ 0.0, 0.0, 1.0, 0.0, lie[8], lie[9] };
					};
					const Frame now = frame_of(lie_is), then = frame_of(lie_was);
					const double sine = then.s * now.c - then.c * now.s; // the turn from now back to then
					if (std::abs(sine) > TURN_CARRIED || then.c * now.c + then.s * now.s <= 0.0) {
						continue; // (turned too far in a frame to carry its picture)
					}
					const double mx = static_cast<double>(is[0]) + 0.5 * static_cast<double>(is[2]), my = static_cast<double>(is[1]) + 0.5 * static_cast<double>(is[3]);
					// the middle's part: upright now, the same place of the body upright then, and on the screen then
					const double ux = now.px + now.c * (mx - now.px) + now.s * (my - now.py) - now.x0 + then.x0;
					const double uy = now.py - now.s * (mx - now.px) + now.c * (my - now.py) - now.y0 + then.y0;
					const double sx = then.px + then.c * (ux - then.px) - then.s * (uy - then.py), sy = then.py + then.s * (ux - then.px) + then.c * (uy - then.py);
					// (Stage 1759) how many scenes in a row it has turned: one more than the scene before said, if it said this body turned
					// and was the compose just before this one (a still scene's carries, or a pause's, are the turn's before it: not in a row)
					double turning = 1.0;
					const int said_count = scene.frame <= scene.carries_frame + 1 ? static_cast<int>(scene.table[static_cast<size_t>(CARRY_BASE) * 4]) : 0;
					for (int c = 0; c < std::min(said_count, CARRY_MOST); ++c) {
						const float *said = &scene.table[static_cast<size_t>(CARRY_BASE + 1 + c) * 4];
						if (static_cast<int>(said[0]) == o && said[3] > CARRY_TURNED - 1.0) {
							turning = std::min(TURNING_PARTS - 1.0, 1.0 + std::round((static_cast<double>(said[0]) - o) * TURNING_PARTS));
						}
					}
					put(CARRY_BASE + 1 + carries, 0, b + turning / TURNING_PARTS);
					put(CARRY_BASE + 1 + carries, 1, sx - mx);
					put(CARRY_BASE + 1 + carries, 2, sy - my);
					put(CARRY_BASE + 1 + carries, 3, CARRY_TURNED + sine);
					++carries;
					for (const float *r : { is, was }) {
						carried_in[0] = std::min(carried_in[0], static_cast<double>(r[0]) - 2.0);
						carried_in[1] = std::min(carried_in[1], static_cast<double>(r[1]) - 2.0);
						carried_in[2] = std::max(carried_in[2], static_cast<double>(r[0]) + r[2] + 2.0);
						carried_in[3] = std::max(carried_in[3], static_cast<double>(r[1]) + r[3] + 2.0);
					}
					continue;
				}
				if (is[2] != was[2] || is[3] != was[3]) {
					continue;
				}
				const double dx = std::round(static_cast<double>(is[0])) - std::round(static_cast<double>(was[0]));
				const double dy = std::round(static_cast<double>(is[1])) - std::round(static_cast<double>(was[1]));
				if (dx == 0.0 && dy == 0.0) {
					continue;
				}
				put(CARRY_BASE + 1 + carries, 0, b);
				put(CARRY_BASE + 1 + carries, 1, dx);
				put(CARRY_BASE + 1 + carries, 2, dy);
				put(CARRY_BASE + 1 + carries, 3, 0.0);
				++carries;
				for (const double back : { 0.0, 1.0 }) {
					carried_in[0] = std::min(carried_in[0], static_cast<double>(is[0]) - back * dx - 2.0);
					carried_in[1] = std::min(carried_in[1], static_cast<double>(is[1]) - back * dy - 2.0);
					carried_in[2] = std::max(carried_in[2], static_cast<double>(is[0]) + is[2] - back * dx + 2.0);
					carried_in[3] = std::max(carried_in[3], static_cast<double>(is[1]) + is[3] - back * dy + 2.0);
				}
			}
			// (Stage 1429, "What moves is shown where it is": reshaped) and each body that bends the view, as turned and of the
			// same form as it was, whose shape changed in its own frame (a balloon filling; not a body carried, nor one growing
			// on the screen as it is lifted nearer, which is its motion): its rectangle and its made height and width (cm) in
			// the last RESHAPE_KEPT scenes kept, and the fewest scenes back its own size differed and its outline stood more than
			// RESHAPED_PX from where it is (`behind`). A pixel last traced that
			// long ago or longer shows a shape that is not this one by more than a pixel, a tile's turn up to 8 frames apart, at
			// whatever pace it grows; as a pixel's over another when a carry moved what shows through it, it takes the same turns
			// of their own and the fill (Stage 583) until traced. Said as a carry of no distance, marked (its w), `behind` its y
			std::vector<std::vector<float>> outlines(static_cast<size_t>(count));
			for (int b = 0; b < count; ++b) {
				const int o = before[static_cast<size_t>(b)];
				const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
				std::vector<float> &kept = outlines[static_cast<size_t>(b)];
				const glass::Vessel *made = scene.vessels[static_cast<size_t>(b)];
				kept.assign(&t[at + RECT * 4], &t[at + RECT * 4] + 4);
				kept.push_back(made != nullptr ? static_cast<float>(made->height) : 0.0f);
				kept.push_back(made != nullptr ? static_cast<float>(made->diameter) : 0.0f);
				if (o < 0 || !same_view || !(t[at + REFRACT * 4 + 3] > 0.5f) || static_cast<size_t>(o) >= scene.outlines.size()) {
					continue;
				}
				const size_t was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				if (t[at + FORM * 4] != scene.table[was_at + FORM * 4] || lie_of(lies, b)[3] != lie_of(scene.lies, o)[3]) {
					continue; // (another form, or turned: what it was is no outline of it)
				}
				const std::vector<float> &was = scene.outlines[static_cast<size_t>(o)];
				kept.insert(kept.end(), was.begin(), was.begin() + static_cast<std::ptrdiff_t>(std::min(was.size(), static_cast<size_t>(OUTLINE_FLOATS * (RESHAPE_KEPT - 1)))));
				const float *is = &t[at + RECT * 4];
				const double tall = kept[4], wide = kept[5];
				int behind = 0;
				for (size_t k = OUTLINE_FLOATS; k + OUTLINE_FLOATS <= kept.size() && behind == 0 && tall > 0.0 && wide > 0.0; k += OUTLINE_FLOATS) {
					const float *then = &kept[k];
					// (how far its outline's edges stood from where they are, where its own size differed: a body of one size,
					// carried or lifted nearer, none)
					const double drift = std::max({ std::abs(static_cast<double>(is[0]) - then[0]), std::abs(static_cast<double>(is[1]) - then[1]),
							std::abs(static_cast<double>(is[0]) + is[2] - then[0] - then[2]), std::abs(static_cast<double>(is[1]) + is[3] - then[1] - then[3]) });
					if (drift > RESHAPED_PX && (static_cast<float>(tall) != then[4] || static_cast<float>(wide) != then[5])) {
						behind = static_cast<int>(k / OUTLINE_FLOATS);
					}
				}
				bool carried = false;
				for (int c = 0; c < carries; ++c) {
					carried = carried || static_cast<int>(t[static_cast<size_t>(CARRY_BASE + 1 + c) * 4]) == b;
				}
				if (behind == 0 || carried || carries >= CARRY_MOST) {
					continue;
				}
				put(CARRY_BASE + 1 + carries, 0, b);
				put(CARRY_BASE + 1 + carries, 1, behind);
				put(CARRY_BASE + 1 + carries, 2, 0.0);
				put(CARRY_BASE + 1 + carries, 3, 1.0);
				++carries;
				const float *then = &kept[static_cast<size_t>(behind) * OUTLINE_FLOATS];
				for (const float *r : { is, then }) {
					carried_in[0] = std::min(carried_in[0], static_cast<double>(r[0]) - 2.0);
					carried_in[1] = std::min(carried_in[1], static_cast<double>(r[1]) - 2.0);
					carried_in[2] = std::max(carried_in[2], static_cast<double>(r[0]) + r[2] + 2.0);
					carried_in[3] = std::max(carried_in[3], static_cast<double>(r[1]) + r[3] + 2.0);
				}
			}
			// (Stage 1737, "What moves is shown where it is": reshaped, small) and each body that bends the view, of the same form
			// as it was and carried by none of the above, whose rectangle changed its size and is small (a stream as it narrows):
			// the pixels that look through it are traced afresh in this frame (CARRY_FRESH), as few as it is small
			double fresh_px = 0.0; // (the frame's fresh bodies' pixels together: at most FRESH_MOST_PX, the first come the first taken)
			for (int b = 0; b < count && same_view && carries < CARRY_MOST; ++b) {
				const int o = before[static_cast<size_t>(b)];
				const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
				if (o < 0 || !(t[at + REFRACT * 4 + 3] > 0.5f)) {
					continue;
				}
				const size_t was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
				const float *is = &t[at + RECT * 4], *was = &scene.table[was_at + RECT * 4];
				if (t[at + FORM * 4] != scene.table[was_at + FORM * 4] || (is[2] == was[2] && is[3] == was[3]) || fresh_px + static_cast<double>(is[2]) * is[3] > FRESH_MOST_PX) {
					continue;
				}
				bool carried = false;
				for (int c = 0; c < carries; ++c) {
					carried = carried || static_cast<int>(t[static_cast<size_t>(CARRY_BASE + 1 + c) * 4]) == b;
				}
				if (carried) {
					continue;
				}
				put(CARRY_BASE + 1 + carries, 0, b);
				put(CARRY_BASE + 1 + carries, 1, 0.0);
				put(CARRY_BASE + 1 + carries, 2, 0.0);
				put(CARRY_BASE + 1 + carries, 3, CARRY_FRESH);
				++carries;
				fresh_px += static_cast<double>(is[2]) * is[3];
				for (const float *r : { is, was }) {
					carried_in[0] = std::min(carried_in[0], static_cast<double>(r[0]) - 2.0);
					carried_in[1] = std::min(carried_in[1], static_cast<double>(r[1]) - 2.0);
					carried_in[2] = std::max(carried_in[2], static_cast<double>(r[0]) + r[2] + 2.0);
					carried_in[3] = std::max(carried_in[3], static_cast<double>(r[1]) + r[3] + 2.0);
				}
			}
			scene.outlines = std::move(outlines);
			put(CARRY_BASE, 0, carries);
			scene.carry_count = carries;
			scene.carry_from = scene.revision;
			scene.carries_frame = scene.frame;
			for (size_t k = 0; k < 4; ++k) {
				scene.carry_box[k] = carries > 0 ? static_cast<float>(k < 2 ? std::floor(carried_in[k]) : std::ceil(carried_in[k])) : 0.0f;
			}
		} else {
			std::copy_n(&scene.table[static_cast<size_t>(CARRY_BASE) * 4], static_cast<size_t>(1 + CARRY_MOST) * 4, &t[static_cast<size_t>(CARRY_BASE) * 4]);
		}
		for (int b = 0; b < count && !as_before; ++b) {
			const double *lie = lie_of(lies, b);
			const int o = before[static_cast<size_t>(b)];
			if (const std::vector<float> &now = coats[static_cast<size_t>(b)]; !now.empty()) {
				// (Stage 441) a coat: between the heights what lies on a ring that changed reaches, as it was and as it is
				content_was[static_cast<size_t>(b)] = o < 0 ? -1.0f : static_cast<float>(lie_of(scene.lies, o)[30]);
				if (o >= 0 && content_was[static_cast<size_t>(b)] != content_tag[static_cast<size_t>(b)]) {
					double from = 0.0, to = 0.0;
					const bool told = static_cast<size_t>(o) < scene.coats.size() && coat::changed(scene.coats[static_cast<size_t>(o)], now, from, to);
					zone_lo[static_cast<size_t>(b)] = told ? static_cast<double>(now[5]) - to * static_cast<double>(now[6]) - 1.0 : -1.0e30;
					zone_hi[static_cast<size_t>(b)] = told ? static_cast<double>(now[5]) - from * static_cast<double>(now[6]) + 1.0 : 1.0e30;
				}
				continue;
			}
			if (!(lie[2] > 0.5)) {
				continue;
			}
			if (o < 0) {
				content_was[static_cast<size_t>(b)] = -1.0f; // (new to the scene: nothing kept is its)
				continue;
			}
			const double *was = lie_of(scene.lies, o);
			content_was[static_cast<size_t>(b)] = static_cast<float>(was[30]);
			if (content_was[static_cast<size_t>(b)] == content_tag[static_cast<size_t>(b)]) {
				continue;
			}
			// The rows between which it differs. A place h cm up the room from its frame's origin is h / cm rows
			// above where the origin is on the screen (the room's up in its frame is its turn's own).
			const bool turned = lie[3] != 0.0;
			const double c = turned ? lie[6] : 1.0, sn = turned ? lie[7] : 0.0, px = turned ? lie[4] : 0.0, py = turned ? lie[5] : 0.0;
			const double cm = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + FORM) * 4 + 1];
			const double origin = py + (lie[8] + 0.5 * lie[10] - px) * sn + (lie[9] + lie[11] - py) * c;
			double low = 1.0e300, high = -1.0e300;
			if (!(cm > 0.0) || std::abs(lie[12] + sn) > 1.0e-6 || std::abs(lie[13] - c) > 1.0e-6) {
				low = -1.0e300; // (not laid as this reads it: everywhere)
				high = 1.0e300;
			} else {
				// its liquid: [14] whether, [15] its level, [16] to [18] its vortex, [20] and [21] the vortex's middle
				if (was[14] != lie[14] || was[15] != lie[15] || was[16] != lie[16] || was[17] != lie[17] || was[18] != lie[18] || was[20] != lie[20] || was[21] != lie[21]) {
					const bool both = was[14] > 0.5 && lie[14] > 0.5;
					low = both ? std::min(was[15] - std::abs(was[16]), lie[15] - std::abs(lie[16])) : -1.0e300;
					high = std::max(was[14] > 0.5 ? was[15] : -1.0e300, lie[14] > 0.5 ? lie[15] : -1.0e300);
				}
				// (Stage 165) its surface's shape: between the lowest and the highest it stood and stands (a pool's, from
				// the floor it lies on: the foot of its edge)
				if (!std::equal(was + SURFACE_LIE, was + SURFACE_LIE + 12, lie + SURFACE_LIE) || was[14] != lie[14] || was[15] != lie[15]) {
					for (const double *each : { was, lie }) {
						if (each[14] > 0.5 && each[SURFACE_LIE] > 0.5) {
							low = std::min(low, each[15] + std::min(std::min(each[SURFACE_LIE + 6], each[SURFACE_LIE + 8]), 0.0));
							high = std::max(high, each[15] + std::max(std::max(each[SURFACE_LIE + 6], each[SURFACE_LIE + 8]), 0.0));
						}
					}
				}
				// its sediment: [19] whether, [22] its level, [23] to [27] its pile
				// (Stage 536: a bed seen through is none to a ray, before and now: nothing reads where it lies here)
				if ((was[19] > 0.5 || lie[19] > 0.5) && (was[19] != lie[19] || was[22] != lie[22] || was[23] != lie[23] || was[24] != lie[24] || was[25] != lie[25] || was[26] != lie[26] || was[27] != lie[27])) {
					const bool both = was[19] > 0.5 && lie[19] > 0.5 && was[19] == lie[19] && !(lie[19] > 1.5); // (Stage 554: a block's level is of its own frame: everywhere)
					low = std::min(low, both ? std::min(was[22], lie[22]) : -1.0e300);
					high = was[19] > 1.5 || lie[19] > 1.5 ? 1.0e300 : std::max(high, std::max(was[19] > 0.5 ? was[22] + std::abs(was[23]) : -1.0e300, lie[19] > 0.5 ? lie[22] + std::abs(lie[23]) : -1.0e300));
				}
				// (Stage 174) its heap as the flat read has it: from its foot up to the higher of the two
				{
					const size_t now_at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4, was_at = static_cast<size_t>(HEADER_VECS + o * BODY_VECS) * 4;
					const float heap = t[now_at + FORM * 4 + 3], heap_was = scene.table[was_at + FORM * 4 + 3];
					// (Stage 542) One seen through (Stage 490) moves no ray: none bends in it or ends there, and how deep a ray
					// passes it is read where the ray is coloured (the per-pixel source's bed_depth), not where it is traced
					const bool through = t[now_at + MORE * 4 + 1] > 0.0f && scene.table[was_at + MORE * 4 + 1] > 0.0f;
					if (!through && (heap != heap_was || t[now_at + MORE * 4 + 2] != scene.table[was_at + MORE * 4 + 2] || t[now_at + MORE * 4 + 3] != scene.table[was_at + MORE * 4 + 3])) { // (Stage 473: or its level)
						low = std::min(low, 0.0);
						high = std::max(high, static_cast<double>(t[now_at + REFRACT * 4 + 2]) + cm * static_cast<double>(std::max(heap, heap_was)));
					}
				}
				// (Stage 485) what lies off its floor: between the lowest and the highest each slab that moved stood and stands
				for (int k = 0; k < SLABS_MOST; ++k) {
					const double *a = was + SLABS_LIE + 2 * k, *b_now = lie + SLABS_LIE + 2 * k;
					if (a[1] > a[0] && b_now[1] > b_now[0]) {
						// (Stage 553: one that was there and is, its edges that moved alone: a ray within it, or beside it, goes as it did)
						for (int e = 0; e < 2; ++e) {
							low = static_cast<float>(a[e]) != static_cast<float>(b_now[e]) ? std::min(low, std::min(a[e], b_now[e])) : low;
							high = static_cast<float>(a[e]) != static_cast<float>(b_now[e]) ? std::max(high, std::max(a[e], b_now[e])) : high;
						}
					} else if (a[0] != b_now[0] || a[1] != b_now[1]) {
						for (const double *each : { a, b_now }) {
							low = each[1] > each[0] ? std::min(low, each[0]) : low;
							high = each[1] > each[0] ? std::max(high, each[1]) : high;
						}
					}
				}
				// (Stage 127) its strata: [40] how many, [41] to [43] where they meet: a boundary that moved, between where
				// it was and where it is; one come or gone, everywhere
				if (was[STRATA_LIE] != lie[STRATA_LIE]) {
					low = -1.0e300;
					high = 1.0e300;
				}
				for (int j = 1; j < trace::STRATA_MOST && was[STRATA_LIE] == lie[STRATA_LIE]; ++j) {
					if (was[STRATA_LIE + j] != lie[STRATA_LIE + j]) {
						low = std::min(low, std::min(was[STRATA_LIE + j], lie[STRATA_LIE + j]));
						high = std::max(high, std::max(was[STRATA_LIE + j], lie[STRATA_LIE + j]));
					}
				}
			}
			// (Stage 96) a tube's section: an interface that moved changes what its rays meet over the stretch of the path
			// it moved along: the heights of that stretch, the glass's radius about them. A slug come or gone, or one
			// turned from a liquid or to one: everywhere.
			for (size_t k = 0; k < scene.sections.size(); ++k) {
				const OpticsSection &now = scene.sections[k];
				if (now.body != b) {
					continue;
				}
				const OpticsSection *then = nullptr;
				for (const OpticsSection &each : sections_was) {
					then = each.body == o ? &each : then;
				}
				if (then == nullptr || then->slugs.size() != now.slugs.size() || !(then->path == now.path)) {
					low = -1.0e300;
					high = 1.0e300;
					break;
				}
				const double lift = section_lifts[k].first, about = section_lifts[k].second;
				for (size_t j = 0; j < now.slugs.size(); ++j) {
					if (then->slugs[j].second != now.slugs[j].second) {
						low = -1.0e300;
						high = 1.0e300;
					} else if (then->slugs[j].first != now.slugs[j].first) {
						const double s0 = std::min(then->slugs[j].first, now.slugs[j].first) / 100.0, s1 = std::max(then->slugs[j].first, now.slugs[j].first) / 100.0;
						low = std::min(low, 100.0 * now.path.lowest(s0, s1) + lift - about);
						high = std::max(high, 100.0 * now.path.highest(s0, s1) + lift + about);
					}
				}
			}
			// (Stage 65) the rows between its liquid's surface row as it was and as it is
			const double form_was = scene.table[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4 + 2];
			const double form_now = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + FORM) * 4 + 2];
			double rows_lo = 1.0e30, rows_hi = -1.0e30;
			if (form_was != form_now) {
				rows_lo = std::min(form_was, form_now) - 0.02;
				rows_hi = std::max(form_was, form_now) + 0.02;
			}
			if (high < low) {
				zone_lo[static_cast<size_t>(b)] = rows_lo;
				zone_hi[static_cast<size_t>(b)] = rows_hi;
			}
			if (high >= low) {
				zone_lo[static_cast<size_t>(b)] = std::min(std::max(origin - high / std::max(cm, 1.0e-12) - 0.02, -1.0e30), rows_lo);
				zone_hi[static_cast<size_t>(b)] = std::max(std::min(origin - low / std::max(cm, 1.0e-12) + 0.02, 1.0e30), rows_hi);
			}
		}
		std::vector<uint64_t> looks(static_cast<size_t>(count), 0);
		// (Stage 553, GAME_SPEC §12.3 "A level that moves") each body's signature but for where what it holds lies, and whether
		// it is what it was in the scene before (`stood`: the same bodies)
		std::vector<uint64_t> lays(static_cast<size_t>(count), 0), lay_looks(static_cast<size_t>(count), 0);
		for (int b = 0; b < count; ++b) {
			const float *vecs = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4];
			const uint64_t its = lay_ids[static_cast<size_t>(b)] != 0 ? lay_ids[static_cast<size_t>(b)] : fnv(&vecs[FORM * 4 + 2], 2 * sizeof(float), fnv(&vecs[IDS * 4 + 1], sizeof(float)));
			lays[static_cast<size_t>(b)] = glowing[static_cast<size_t>(b)] != 0 ? fnv(&glowing[static_cast<size_t>(b)], sizeof(uint64_t), its) : its;
			const bool same = stood && scene.lays.size() == lays.size() && scene.lays[static_cast<size_t>(b)] == lays[static_cast<size_t>(b)];
			// (the scene composed again with nothing lying elsewhere: what it was before that change stands)
			const size_t was = as_before ? static_cast<size_t>(LAY_BASE) * 4 + static_cast<size_t>(b) : static_cast<size_t>(HEADER_VECS + b * BODY_VECS + IDS) * 4 + 1;
			put(LAY_BASE + b / 4, b % 4, same ? static_cast<double>(scene.table[was]) : -1.0);
		}
		double bent_px = 0.0; // (Stage 564) the pixels whose rays a slight move has to turn
		for (int b = 0; b < count; ++b) {
			double *lie = &lies[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
			if (as_before) {
				// (the scene composed again with nothing in it changed: what changed before it stands)
				const double *was = lie_of(scene.lies, b);
				lie[28] = shape_tag[static_cast<size_t>(b)];
				for (int k = 29; k < DEPTH_LIE; ++k) {
					lie[k] = was[k];
				}
				std::copy_n(was + TINTS_LIE, 4, lie + TINTS_LIE);
				// (what stands behind it may have moved: its signature of their shapes is made again below)
			}
			const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
			const float layer = t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + REFRACT) * 4 + 1];
			bool lower = false;
			uint64_t h = 1469598103934665603ull, now = h, was = h, look = h, lay = h, h_was = h;
			bool waits = bent_was[static_cast<size_t>(b)] > -0.5f, behind_waits = false; // (Stage 564)
			double low[2] = { 1.0e30, 1.0e30 }, high[2] = { -1.0e30, -1.0e30 };
			const bool all = every(b);
			for (int o = 0; o < count; ++o) {
				const float *other = &t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + RECT) * 4];
				const bool near = all ? o != b : reaches(o, b, layer, rect, other);
				if (near || mirrored(o, b, layer)) {
					if (all) {
						h = fnv(other, 4 * sizeof(float), h); // (a mirror's: where each stands, not only its shape)
						h_was = fnv(other, 4 * sizeof(float), h_was);
					}
					lower = true;
					// (Stage 281) not their colours: a kept beam whose legs brought their light as light keeps their light's
					// tags and is traced again where those change (Stage 133 put the colours of what its reflections may meet
					// here: every beam of the body traced again at a change of any of them, and those of its own layer in none)
					h = fnv(&shape_tag[static_cast<size_t>(o)], sizeof(float), h);
					const bool its = bent_was[static_cast<size_t>(o)] > -0.5f;
					h_was = fnv(its ? &bent_was[static_cast<size_t>(o)] : &shape_tag[static_cast<size_t>(o)], sizeof(float), h_was);
					behind_waits = behind_waits || its;
					// (Stage 518) and how it looks, wherever it stands: what else of it SET's z signs, and what it holds
					look = fnv(&o, sizeof o, look);
					look = fnv(&colour_tag[static_cast<size_t>(o)], sizeof(float), look);
					const float *ids = &t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + IDS) * 4];
					look = fnv(ids, sizeof(float), look);
					look = look_ids[static_cast<size_t>(o)] != 0 ? fnv(&look_ids[static_cast<size_t>(o)], sizeof(uint64_t), look) : fnv(ids + 1, sizeof(float), look);
					look = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4], 2 * sizeof(float), look);
					look = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4 + 3], sizeof(float), look);
					look = fnv(&content_tag[static_cast<size_t>(o)], sizeof(float), look);
					look = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + STEAM_VEC) * 4], 4 * sizeof(float), look); // (Stage 1293: its bubbles, as SET's z)
					look = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + 8) * 4], 4 * sizeof(float), look);
					lay = fnv(&o, sizeof o, lay); // (Stage 553: all of it but where what it holds lies, and where it stands)
					lay = fnv(&colour_tag[static_cast<size_t>(o)], sizeof(float), lay);
					lay = fnv(ids, sizeof(float), lay);
					lay = fnv(&lays[static_cast<size_t>(o)], sizeof(uint64_t), lay);
					lay = fnv(&t[static_cast<size_t>(HEADER_VECS + o * BODY_VECS + FORM) * 4], 2 * sizeof(float), lay);
					now = fnv(&content_tag[static_cast<size_t>(o)], sizeof(float), now);
					was = fnv(&content_was[static_cast<size_t>(o)], sizeof(float), was);
					// (Stage 347) what a reflection meets changed only on its own rows: since Stage 133 a beam's rows are its
					// reflections' too, the rows they crossed in bodies (Stage 109 took every row: a beaker's every pixel was
					// traced again at each step of a thermometer's column standing in it)
					// (Stage 1818: a wide body's rows and a narrow one's, apart)
					for (size_t side = 0; side < 2; ++side) {
						if (const int in = side_of(o); in == 2 || (in == 1) == (side == 0)) {
							low[side] = std::min(low[side], zone_lo[static_cast<size_t>(o)]);
							high[side] = std::max(high[side], zone_hi[static_cast<size_t>(o)]);
						}
					}
				}
			}
			lie[28] = shape_tag[static_cast<size_t>(b)];
			lie[29] = lower ? tag(h) : 0.0;
			// (Stage 564) what a tile whose turn has not come goes by: its shape's tag, its surroundings' signature, and that
			// signature as the scene before had it for such a tile (STOOD's, for the others)
			put(BENT_BASE + b / 4, b % 4, bent_was[static_cast<size_t>(b)]);
			put(BENT_BASE + MAX_BODIES / 4 + b / 4, b % 4, behind_waits ? tag(h_was) : -1.0);
			{
				const size_t its = static_cast<size_t>(BENT_BASE + MAX_BODIES / 4) * 4 + static_cast<size_t>(b), before_it = static_cast<size_t>(BENT_BASE + MAX_BODIES / 2) * 4 + static_cast<size_t>(b);
				const double was_then = !stood ? -1.0 : scene.table[its] > -0.5f ? static_cast<double>(scene.table[its]) : lie_of(scene.lies, b)[29];
				put(BENT_BASE + MAX_BODIES / 2 + b / 4, b % 4, !behind_waits ? -1.0 : still && scene.table[before_it] > -0.5f ? static_cast<double>(scene.table[before_it]) : was_then);
			}
			if (waits || behind_waits) {
				bent_px += std::max(0.0, std::min(1920.0, static_cast<double>(rect[0]) + rect[2]) - std::max(0.0, static_cast<double>(rect[0]))) *
						std::max(0.0, std::min(1080.0, static_cast<double>(rect[1]) + rect[3]) - std::max(0.0, static_cast<double>(rect[1])));
			}
			put(STOOD_BASE + STOOD_VECS + b / 4, b % 4, !stood ? -1.0 : still ? static_cast<double>(scene.table[static_cast<size_t>(STOOD_BASE + STOOD_VECS) * 4 + static_cast<size_t>(b)]) : lie_of(scene.lies, b)[29]);
			looks[static_cast<size_t>(b)] = look;
			const bool looked = stood && scene.looks.size() == looks.size() && scene.looks[static_cast<size_t>(b)] == look;
			put(STOOD_BASE + STOOD_VECS + MAX_BODIES / 4 + b / 4, b % 4, !looked ? -1.0 : static_cast<double>(scene.table[still ? static_cast<size_t>(STOOD_BASE + STOOD_VECS + MAX_BODIES / 4) * 4 + static_cast<size_t>(b) : static_cast<size_t>(HEADER_VECS + b * BODY_VECS + SET) * 4 + 2]));
			lay_looks[static_cast<size_t>(b)] = lay;
			const bool laid = stood && scene.lay_looks.size() == lay_looks.size() && scene.lay_looks[static_cast<size_t>(b)] == lay;
			put(LAY_BASE + MAX_BODIES / 4 + b / 4, b % 4, !laid ? -1.0 : static_cast<double>(scene.table[as_before && still ? static_cast<size_t>(LAY_BASE + MAX_BODIES / 4) * 4 + static_cast<size_t>(b) : static_cast<size_t>(HEADER_VECS + b * BODY_VECS + SET) * 4 + 2]));
			if (as_before) {
				continue;
			}
			lie[30] = content_tag[static_cast<size_t>(b)];
			lie[31] = content_was[static_cast<size_t>(b)];
			lie[32] = packed_rows(zone_lo[static_cast<size_t>(b)], zone_hi[static_cast<size_t>(b)]);
			lie[33] = side_of(b);
			lie[34] = lower ? tag(now) : 0.0;
			// (Stage 518) as the scene before signed it, where its bodies are these: one that has come into reach or left it
			// since is in what moved (above), and a beam that met neither goes on from the signature it had
			lie[35] = stood ? lie_of(scene.lies, b)[34] : lower ? tag(was) : 0.0;
			lie[36] = packed_rows(low[0], high[0]);
			lie[37] = packed_rows(low[1], high[1]);
			for (size_t k = 0; k < 4; ++k) { // (Stage 568)
				lie[static_cast<size_t>(TINTS_LIE) + k] = static_cast<double>(held_up_rows[static_cast<size_t>(b)][k]);
			}
		}
		scene.looks = std::move(looks);
		scene.coats = std::move(coats);
		// (Stage 564) a slight move begun: none of the screen has taken it up in this frame, and a tile's turn comes by how many
		// pixels there are; none waits where what moved has gone, or moved otherwise since
		if (std::any_of(bent_new.begin(), bent_new.end(), [](char c) { return c != 0; })) {
			bent_waits = 1.0;
			scene.bent_pace = OPTICS_BENT_A_FRAME / std::max(bent_px, OPTICS_BENT_A_FRAME);
		} else if (std::none_of(bent_was.begin(), bent_was.end(), [](float was) { return was > -0.5f; })) {
			bent_waits = 0.0;
		}
		put(STOOD_BASE + 1, 3, bent_waits);
		put(STOOD_BASE + 3, 0, waited_before); // (Stage 1241) and as the scene before had it: a tile turned in this frame between them
		scene.bent_waits = bent_waits;
		scene.shape_rest = std::move(shape_rest);
		scene.lays = std::move(lays);
		scene.lay_looks = std::move(lay_looks);
		scene.surfaces = std::move(surfaces);
	}
	// the screen's squares: each the bodies that reach into it, in painting order, the nearest kept
	for (int b = 0; b < count; ++b) {
		if (echoes[static_cast<size_t>(b)] != 0) {
			continue; // (a bridge's echo is no body of the screen's: its nearest copy is listed)
		}
		const float *rect = &t[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
		const double side = t[5 * 4 + 2], ox = t[5 * 4], oy = t[5 * 4 + 1];
		const auto square = [&](double v, double origin, int most) { return std::min(std::max(static_cast<int>(std::floor((v - origin) / side)), 0), most - 1); };
		const int c0 = square(rect[0] - 1.5, ox, GRID_COLS), c1 = square(static_cast<double>(rect[0]) + rect[2] + 1.5, ox, GRID_COLS);
		const int r0 = square(rect[1] - 1.5, oy, GRID_ROWS), r1 = square(static_cast<double>(rect[1]) + rect[3] + 1.5, oy, GRID_ROWS);
		const std::vector<std::array<float, 4>> &prints = body_prints[static_cast<size_t>(b)];
		for (int r = r0; r <= r1; ++r) {
			for (int c = c0; c <= c1; ++c) {
				if (!prints.empty()) {
					// (Stage 96) a tube's section: only the squares one of its footprints reaches
					const double x0 = ox + c * side, y0 = oy + r * side;
					bool reached = false;
					for (const std::array<float, 4> &f : prints) {
						reached = reached || (f[0] - 1.5 < x0 + side && f[2] + 1.5 > x0 && f[1] - 1.5 < y0 + side && f[3] + 1.5 > y0);
					}
					if (!reached) {
						continue;
					}
				}
				float *cell = &t[static_cast<size_t>(GRID_BASE + GRID_VECS * (r * GRID_COLS + c)) * 4];
				int n = static_cast<int>(cell[0]);
				if (n == GRID_SLOTS) {
					for (int k = 1; k < GRID_SLOTS; ++k) {
						cell[k] = cell[k + 1]; // the furthest goes
					}
					--n;
				}
				cell[1 + n] = static_cast<float>(b);
				cell[0] = static_cast<float>(n + 1);
			}
		}
	}
	scene.lies = std::move(lies);
	scene.heaped = std::move(heaped);
	scene.film_cm = std::move(film_cm);
	scene.held = std::move(held_now);
	scene.groups = groups;
	// the long-wave rows after the visible ones (Stage 46), and where they begin
	put(0, 3, static_cast<double>(rows.size()));
	rows.insert(rows.end(), lwir.begin(), lwir.end());
	squares_signed(scene, t, rows);
	// (Stage 559: as bytes first. Most frames' rows are the last's, and floats compared one by one took a tenth of composing
	// such a frame; a frame whose bytes differ is asked again as floats, where a nought is a nought of either sign)
	const auto differ = [](const std::vector<float> &a, const std::vector<float> &b) {
		return a.size() != b.size() || (!a.empty() && std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) != 0 && a != b);
	};
	if (differ(t, scene.table) || differ(rows, scene.rows) || differ(lines, scene.lines)) {
		scene.table = std::move(t);
		scene.rows = std::move(rows);
		scene.lines = std::move(lines);
		scene.revision = next_revision();
	}
	optics_shapes(scene);
}

void optics_squares(OpticsScene &scene) {
	if (scene.table.size() != static_cast<size_t>(SIZE_VECS) * 4) {
		return;
	}
	std::vector<float> t = scene.table;
	squares_signed(scene, t, scene.rows);
	if (t != scene.table) {
		scene.table = std::move(t);
		scene.revision = next_revision();
	}
}

// The shapes (GAME_SPEC §12.3, Stage 29): [b], b < MAX_BODIES: where body b's shape begins (x), or -1 (it bends
// nothing); then each shape once: [s] its patches (x) and how far from its axis it reaches (y), and six vec4s a patch: a and c; l and whether it is a
// torus; its heights and its rings (lo.y, hi.y, rho_lo, rho_hi); its box across and in depth (lo.x, hi.x, lo.z,
// hi.z); a torus's major, cy, minor, t_lo; its t_hi, the medium below it and the one above.
void optics_shapes(OpticsScene &scene) {
	if (scene.table.size() != static_cast<size_t>(SIZE_VECS) * 4) {
		return;
	}
	const std::vector<float> &t = scene.table;
	const int count = static_cast<int>(t[0]);
	constexpr size_t HEAD = static_cast<size_t>(MAX_BODIES) * SHAPE_BLOCK * 4;
	std::vector<double> out(HEAD, 0.0);
	if (scene.lies.size() == HEAD) {
		out = scene.lies;
	}
	for (int b = 0; b < MAX_BODIES; ++b) {
		double *block = &out[static_cast<size_t>(b) * SHAPE_BLOCK * 4];
		block[0] = -1.0;
		if (block[6] == 0.0 && block[7] == 0.0) {
			block[6] = 1.0; // (a body laid out by no compose: upright)
			block[13] = 1.0;
		}
	}
	const auto capped = [](double v) { return std::min(std::max(v, -1.0e30), 1.0e30); };
	const auto put = [&](const trace::Shape &shape, const OpticsSection *slugs = nullptr) {
		const double at = static_cast<double>(out.size() / 4);
		// Each patch's heights and rings as the pass culls by them (Stage 33): where the truth's patch leaves one
		// open because its surface already says it (a flat ring's height; a cone's rings between its heights), it
		// is given here, a hundredth of a millimetre wide of the surface, so that a ray tries only the surfaces
		// at its own heights and distance from the axis. Nothing the truth's bounds let through is ruled out.
		constexpr double WIDE = 1.0e-3;
		struct Bounds {
			double y_lo, y_hi, rho_lo, rho_hi;
		};
		std::vector<Bounds> bounds;
		double reach = 0.0; // how far from its axis the shape reaches
		for (const trace::Patch &p : shape.patches) {
			Bounds b{ p.lo.y, p.hi.y, p.rho_lo, p.rho_hi };
			const bool about_axis = !p.torus && !p.stream && p.l.x == 0.0 && p.l.z == 0.0 && p.a.x == p.a.z; // (Stage 172: a stream's surface keeps its numbers where a quadric's are)
			if (about_axis && p.a.x == 0.0 && p.a.y == 0.0 && p.l.y != 0.0) {
				// a flat ring: y = -c / l.y
				b.y_lo = std::max(b.y_lo, -p.c / p.l.y - WIDE);
				b.y_hi = std::min(b.y_hi, -p.c / p.l.y + WIDE);
			} else if (about_axis && p.a.x > 0.0 && p.rho_lo <= 0.0 && p.rho_hi > 1.0e29 && ((p.lo.y > -1.0e29 && p.hi.y < 1.0e29) || (p.a.y == 0.0 && p.l.y == 0.0))) {
				// turned about the axis: rho^2 = -(a.y y^2 + l.y y + c) / a.x, between its heights
				const auto rho2 = [&](double y) { return -(p.a.y * y * y + p.l.y * y + p.c) / p.a.x; };
				const bool level = p.a.y == 0.0 && p.l.y == 0.0;
				double least = level ? rho2(0.0) : std::min(rho2(p.lo.y), rho2(p.hi.y)), most = level ? rho2(0.0) : std::max(rho2(p.lo.y), rho2(p.hi.y));
				const double turn = p.a.y != 0.0 ? -p.l.y / (2.0 * p.a.y) : 0.0;
				if (!level && p.a.y != 0.0 && turn > p.lo.y && turn < p.hi.y) {
					least = std::min(least, rho2(turn));
					most = std::max(most, rho2(turn));
				}
				b.rho_lo = std::max(0.0, std::sqrt(std::max(least, 0.0)) - WIDE);
				b.rho_hi = std::sqrt(std::max(most, 0.0)) + WIDE;
				// (a cone's other nappe lies within the same rings: where rho would be below zero it is its mirror)
				if (least < 0.0) {
					b.rho_lo = 0.0;
				}
			}
			double r = b.rho_hi;
			if (r > 1.0e29 && std::abs(p.lo.x) < 1.0e29 && std::abs(p.hi.x) < 1.0e29 && std::abs(p.lo.z) < 1.0e29 && std::abs(p.hi.z) < 1.0e29) {
				r = std::hypot(std::max(std::abs(p.lo.x), std::abs(p.hi.x)), std::max(std::abs(p.lo.z), std::abs(p.hi.z)));
			}
			reach = std::max(reach, r);
			bounds.push_back(b);
		}
		reach = reach < 1.0e29 ? reach * (1.0 + 1.0e-6) + 1.0e-4 : 1.0e30;
		// Its outline (Stage 33): a shape turned about its axis is seen from the side as its profile, so a pixel
		// beyond the profile is not the body's, and follows no ray. The furthest from the axis any surface comes
		// in each of OUTLINE_BANDS bands of its height, a hundredth of a millimetre wide; none (the heights both
		// 0) for a shape with a surface not about the axis, or one without an end.
		double foot = 1.0e300, top = -1.0e300;
		bool outlined = !shape.patches.empty() && shape.pieces.empty(); // (Stage 96: a path's shape is turned about no one axis)
		for (size_t i = 0; i < shape.patches.size(); ++i) {
			const trace::Patch &p = shape.patches[i];
			const bool about_axis = p.torus || (p.l.x == 0.0 && p.l.z == 0.0 && p.a.x == p.a.z);
			outlined = outlined && about_axis && bounds[i].y_lo > -1.0e29 && bounds[i].y_hi < 1.0e29 && (p.torus || p.a.x != 0.0 || bounds[i].rho_hi < 1.0e29);
			foot = std::min(foot, bounds[i].y_lo);
			top = std::max(top, bounds[i].y_hi);
		}
		outlined = outlined && top > foot;
		double outline[OUTLINE_BANDS] = {};
		for (int band = 0; outlined && band < OUTLINE_BANDS; ++band) {
			const double y0 = foot + (top - foot) * band / OUTLINE_BANDS - WIDE, y1 = foot + (top - foot) * (band + 1) / OUTLINE_BANDS + WIDE;
			for (size_t i = 0; i < shape.patches.size(); ++i) {
				const trace::Patch &p = shape.patches[i];
				const double lo = std::max(y0, bounds[i].y_lo), hi = std::min(y1, bounds[i].y_hi);
				if (lo > hi) {
					continue;
				}
				double most = bounds[i].rho_hi;
				if (p.torus) {
					const double off = p.cy < lo ? lo - p.cy : (p.cy > hi ? p.cy - hi : 0.0);
					most = std::min(most, p.major + std::sqrt(std::max(p.minor * p.minor - off * off, 0.0)));
				} else if (p.a.x != 0.0) {
					const auto rho2 = [&](double y) { return -(p.a.y * y * y + p.l.y * y + p.c) / p.a.x; };
					double most2 = std::max(rho2(lo), rho2(hi));
					const double turn = p.a.y != 0.0 ? -p.l.y / (2.0 * p.a.y) : lo;
					if (turn > lo && turn < hi) {
						most2 = std::max(most2, rho2(turn));
					}
					most = std::min(most, std::sqrt(std::max(most2, 0.0)));
				}
				outline[band] = std::max(outline[band], most + WIDE);
			}
		}
		// (Stage 96: a shape made from a path says so by a top under its foot, and has no reach about an axis)
		const bool pieced = !shape.pieces.empty();
		out.insert(out.end(), { static_cast<double>(shape.patches.size()), pieced ? 1.0e30 : reach, outlined ? foot : 0.0, pieced ? -1.0 : outlined ? top : 0.0 });
		size_t k = 0;
		for (const trace::Patch &p : shape.patches) {
			const Bounds &b = bounds[k++];
			out.insert(out.end(), { capped(p.a.x), capped(p.a.y), capped(p.a.z), capped(p.c), capped(p.l.x), capped(p.l.y), capped(p.l.z), p.stream ? 2.0 : p.torus ? 1.0 : 0.0, capped(b.y_lo), capped(b.y_hi),
										  capped(b.rho_lo), capped(b.rho_hi), capped(p.lo.x), capped(p.hi.x), capped(p.lo.z), capped(p.hi.z), capped(p.major), capped(p.cy), capped(p.minor), capped(p.t_lo),
										  capped(p.t_hi), static_cast<double>(p.below), static_cast<double>(p.above), static_cast<double>(p.piece + 1) }); // (Stage 96: its piece and one more; 0: none)
		}
		for (const double v : outline) {
			out.push_back(capped(v));
		}
		if (!shape.pieces.empty()) {
			// (Stage 96) a path's shape: after its outline's place (it has none), its pieces: how many, the tube's bore's
			// and glass's radius and where along the path it begins; then each piece's PIECE_VECS vec4s: its frame's three
			// rows, each with its place's part; its ball; where along the path it begins, its length, an arc's radius
			// and its sweep
			out.insert(out.end(), { static_cast<double>(shape.pieces.size()), shape.bore, shape.outer, shape.from });
			// and: half its box's diagonal (how far from its box's middle it reaches), how many slugs lie in it, its box's
			// middle up its frame and into the depth (across, its frame's own origin)
			const double dx = shape.box_hi.x - shape.box_lo.x, dy = shape.box_hi.y - shape.box_lo.y, dz = shape.box_hi.z - shape.box_lo.z;
			out.insert(out.end(), { 0.5 * std::sqrt(dx * dx + dy * dy + dz * dz), slugs != nullptr ? static_cast<double>(slugs->slugs.size()) : 0.0, 0.5 * (shape.box_lo.y + shape.box_hi.y), 0.5 * (shape.box_lo.z + shape.box_hi.z) });
			for (const trace::Piece &piece : shape.pieces) {
				out.insert(out.end(), { piece.r[0][0], piece.r[0][1], piece.r[0][2], piece.o.x, piece.r[1][0], piece.r[1][1], piece.r[1][2], piece.o.y, piece.r[2][0], piece.r[2][1], piece.r[2][2], piece.o.z, piece.centre.x, piece.centre.y, piece.centre.z, piece.radius, piece.from, piece.length,
											  piece.major, piece.sweep });
			}
			// then its slugs, a vec4 each: where along the path it ends (cm), whether it is a liquid
			for (size_t j = 0; slugs != nullptr && j < slugs->slugs.size(); ++j) {
				out.insert(out.end(), { slugs->slugs[j].first, slugs->slugs[j].second ? 1.0 : 0.0, 0.0, 0.0 });
			}
		}
		return at;
	};
	std::map<const glass::Vessel *, double> made_at;
	for (int b = 0; b < count && b < MAX_BODIES; ++b) {
		const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
		const float *rect = &t[at + RECT * 4], *form = &t[at + FORM * 4], *more = &t[at + MORE * 4], *glow = &t[at + GLOW * 4], *refract = &t[at + REFRACT * 4];
		const bool bends = refract[3] > 0.5f && (form[0] < 0.5f || form[0] > 1.5f) && form[0] < 2.5f;
		if (!bends) {
			continue;
		}
		const glass::Vessel *made = static_cast<size_t>(b) < scene.vessels.size() ? scene.vessels[static_cast<size_t>(b)] : nullptr;
		double where = -1.0;
		const OpticsSection *section = nullptr; // (Stage 96) a tube's section: its shape from its path's stretch
		for (const OpticsSection &each : scene.sections) {
			section = each.body == b ? &each : section;
		}
		trace::Shape of_path;
		if (section != nullptr && (section->stream.a0 > 0.0 ? trace::stream(section->path, section->stream, of_path, nullptr, section->to, section->from) : trace::tube(section->path, section->bore, section->wall, of_path, nullptr, section->from, section->to))) {
			where = put(of_path, section);
		} else if (made != nullptr) {
			const auto found = made_at.find(made);
			// (Stage 1429) a balloon's shape is its own and changes as it fills: made afresh, never kept by its place in memory
			where = found != made_at.end() ? found->second : (made_at[made] = put(made->kind == "balloon" ? trace::revolved(*made) : trace::revolved_of(*made)));
		} else if (form[0] > 1.5f) {
			const double corners[3][2] = { { more[0], more[1] }, { more[2], more[3] }, { glow[0], glow[1] } };
			where = put(trace::prism(corners));
		} else {
			where = put(trace::cylinder(static_cast<double>(rect[2]) * 0.5 * form[1], refract[0]));
		}
		out[static_cast<size_t>(b) * SHAPE_BLOCK * 4] = where;
		out[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + 1] = !of_path.pieces.empty() ? 2.0 : made != nullptr ? 1.0 : 0.0; // (2: made from a path)
		if (out[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + 10] == 0.0) {
			// (a scene whose table was set by hand: it stands as its rectangle says)
			for (int k = 0; k < 4; ++k) {
				out[static_cast<size_t>(b) * SHAPE_BLOCK * 4 + 8 + static_cast<size_t>(k)] = rect[k];
			}
		}
	}
	if (out != scene.shapes_exact) {
		scene.shapes.assign(out.size(), 0.0f);
		for (size_t i = 0; i < out.size(); ++i) {
			scene.shapes[i] = static_cast<float>(out[i]);
		}
		scene.shapes_exact = std::move(out);
		scene.shapes_revision = next_revision();
	}
}

namespace {

int body_tagged(const OpticsScene &scene, float wanted) {
	if (scene.table.empty()) {
		return -1;
	}
	const int count = static_cast<int>(scene.table[0]);
	for (int b = 0; b < count; ++b) {
		if (scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + IDS) * 4] == wanted) {
			return b;
		}
	}
	return -1;
}

} // namespace

int optics_body(const OpticsScene &scene, const std::string &id) {
	return body_tagged(scene, tag(fnv(id.data(), id.size())));
}

int optics_part(const OpticsScene &scene, const std::string &who_role) {
	return body_tagged(scene, tag(std::hash<std::string>{}(who_role))); // (ui_compose's bodies' ids)
}

// The wall as a table (GAME_SPEC §12.3; lab/optics_scene.hpp lays it out).
namespace {
constexpr double FAR_OFF = 50000.0; // (pixels: half as far as a ray that never reaches the wall is put)
} // namespace

void optics_wall(OpticsScene &scene, const OpticsRoom &room) {
	scene.drawn.clear();
	// the breakpoints: every edge of the bench and of what is drawn, across and down
	// (and far off to each side, FAR_OFF: beyond it is where a ray that never reaches the wall is put)
	std::vector<double> xs{ room.x, static_cast<double>(room.x) + room.w, -FAR_OFF, FAR_OFF }, ys{ room.y, static_cast<double>(room.y) + room.h };
	if (room.beyond >= 0.0) {
		xs.push_back(0.0); // (the screen's own edges: beyond them is the endless plane)
		xs.push_back(static_cast<double>(WALL_COLUMNS));
	}
	for (const OpticsShape &sh : room.shapes) {
		if (!(sh.w > 0.0f) || !(sh.h > 0.0f)) {
			continue;
		}
		xs.push_back(sh.x);
		xs.push_back(static_cast<double>(sh.x) + sh.w);
		ys.push_back(sh.y);
		ys.push_back(static_cast<double>(sh.y) + sh.h);
		for (const double v : { static_cast<double>(sh.x), static_cast<double>(sh.y), static_cast<double>(sh.w), static_cast<double>(sh.h), sh.radiance }) {
			scene.drawn.push_back(static_cast<float>(v));
		}
	}
	for (std::vector<double> *v : { &xs, &ys }) {
		std::sort(v->begin(), v->end());
		v->erase(std::unique(v->begin(), v->end()), v->end());
	}
	const int m = static_cast<int>(xs.size()), my = static_cast<int>(ys.size());
	// cell j across is from breakpoint j - 1 to breakpoint j; painted in order, the topmost shape's radiance
	const auto cells_of = [](const std::vector<double> &v, double lo, double hi, int &from, int &to) {
		from = static_cast<int>(std::lower_bound(v.begin(), v.end(), lo) - v.begin()) + 1;
		to = static_cast<int>(std::lower_bound(v.begin(), v.end(), hi) - v.begin());
	};
	std::vector<float> grid(static_cast<size_t>(my + 1) * static_cast<size_t>(m + 1), static_cast<float>(room.elsewhere));
	const auto paint = [&](double x, double y, double w, double h, double radiance) {
		int x0 = 0, x1 = 0, y0 = 0, y1 = 0;
		cells_of(xs, x, x + w, x0, x1);
		cells_of(ys, y, y + h, y0, y1);
		for (int r = y0; r <= y1; ++r) {
			std::fill(grid.begin() + static_cast<std::ptrdiff_t>(r) * (m + 1) + x0, grid.begin() + static_cast<std::ptrdiff_t>(r) * (m + 1) + x1 + 1, static_cast<float>(radiance));
		}
	};
	if (room.w > 0.0f && room.h > 0.0f) {
		paint(room.x, room.y, room.w, room.h, room.bench);
	}
	for (const OpticsShape &sh : room.shapes) {
		if (sh.w > 0.0f && sh.h > 0.0f) {
			paint(sh.x, sh.y, sh.w, sh.h, sh.radiance);
		}
	}
	// (in a room: far to the left is where a ray that comes to a black cell of a face is put, far to the right
	// one that comes to any other cell off the wall; with no room, both are the room in front)
	const double far_left = room.cube > 0.0 ? room.edge : room.front, far_right = room.cube > 0.0 && room.beyond >= 0.0 ? room.beyond : room.front;
	// A ray that leaves a body sideways or back toward the eye never reaches the wall: it is put far off to the
	// side it goes (100,000 pixels), and what it shows is the room in front of the bench, which is what glass
	// reflects (Stage 33). It read the wall's table there, which is the darkness beside the bench: grey patches
	// where a vortex or a surface turned rays back, beside reflections of a room four times as bright.
	// And the wall beyond the screen is an endless plane of one radiance, where the room says so (Stage 33, the
	// user's word: the planes behind and in front are endless and white): every cell left of the screen and right
	// of it, and (below) the rows over and under it.
	for (int r = 0; r <= my; ++r) {
		for (int j = 0; room.beyond >= 0.0 && j <= m; ++j) {
			const bool left = j < m && xs[static_cast<size_t>(j)] <= 0.0, right = j > 0 && xs[static_cast<size_t>(j - 1)] >= static_cast<double>(WALL_COLUMNS);
			if (left || right) {
				grid[static_cast<size_t>(r) * static_cast<size_t>(m + 1) + static_cast<size_t>(j)] = static_cast<float>(room.beyond);
			}
		}
		grid[static_cast<size_t>(r) * static_cast<size_t>(m + 1)] = static_cast<float>(far_left);
		grid[static_cast<size_t>(r) * static_cast<size_t>(m + 1) + static_cast<size_t>(m)] = static_cast<float>(far_right);
	}
	scene.far_left = far_left;
	scene.far_right = far_right;
	scene.wall_beyond = room.beyond;
	// each row of pixels: the cells down that it crosses, each by its share of the row's height
	std::vector<std::vector<float>> profiles;
	std::map<std::vector<float>, int> known;
	std::vector<int> row_profile(static_cast<size_t>(WALL_ROWS + 2), 0); // (from the row over the screen to the row under it)
	std::vector<float> blend(static_cast<size_t>(m + 1));
	for (int y = -1; y <= WALL_ROWS; ++y) {
		std::fill(blend.begin(), blend.end(), 0.0f);
		const int first = static_cast<int>(std::upper_bound(ys.begin(), ys.end(), static_cast<double>(y)) - ys.begin());
		for (int r = first; r <= my; ++r) {
			const double lo = std::max(static_cast<double>(y), r == 0 ? -1.0e300 : ys[static_cast<size_t>(r - 1)]), hi = std::min(y + 1.0, r == my ? 1.0e300 : ys[static_cast<size_t>(r)]);
			if (hi <= lo) {
				break;
			}
			for (int j = 0; j <= m; ++j) {
				blend[static_cast<size_t>(j)] += static_cast<float>((hi - lo) * grid[static_cast<size_t>(r) * static_cast<size_t>(m + 1) + static_cast<size_t>(j)]);
			}
		}
		if (room.beyond >= 0.0 && (y == -1 || y == WALL_ROWS)) {
			// the row over the screen and the row under it, which every row beyond them is read as: the endless plane
			std::fill(blend.begin(), blend.end(), static_cast<float>(room.beyond));
			blend[0] = static_cast<float>(far_left);
			blend[static_cast<size_t>(m)] = static_cast<float>(far_right);
		}
		const auto found = known.emplace(blend, static_cast<int>(profiles.size()));
		if (found.second) {
			profiles.push_back(blend);
		}
		row_profile[static_cast<size_t>(y + 1)] = found.first->second;
	}
	std::vector<float> &w = scene.wall;
	const size_t cells = static_cast<size_t>(WALL_BREAK_BASE + m);
	w.assign((cells + profiles.size() * static_cast<size_t>(m + 1)) * 4, 0.0f);
	w[0] = static_cast<float>(m);
	w[1] = static_cast<float>(profiles.size());
	for (int y = -1; y <= WALL_ROWS; ++y) {
		w[static_cast<size_t>(WALL_ROW_BASE + y) * 4] = static_cast<float>(row_profile[static_cast<size_t>(y + 1)]);
	}
	for (int c = 0; c < WALL_COLUMNS; ++c) {
		w[static_cast<size_t>(WALL_COLUMN_BASE + c) * 4] = static_cast<float>(std::upper_bound(xs.begin(), xs.end(), static_cast<double>(c)) - xs.begin());
	}
	for (int j = 0; j < m; ++j) {
		w[static_cast<size_t>(WALL_BREAK_BASE + j) * 4] = static_cast<float>(xs[static_cast<size_t>(j)]);
	}
	for (size_t p = 0; p < profiles.size(); ++p) {
		double integral = 0.0; // from breakpoint 0 to the cell's left end
		for (int j = 0; j <= m; ++j) {
			float *cell = &w[(cells + p * static_cast<size_t>(m + 1) + static_cast<size_t>(j)) * 4];
			if (j >= 2) {
				// the breakpoints as the table holds them, in float: the integral is of what the renderer reads
				integral += static_cast<double>(profiles[p][static_cast<size_t>(j - 1)]) * (static_cast<double>(static_cast<float>(xs[static_cast<size_t>(j - 1)])) - static_cast<double>(static_cast<float>(xs[static_cast<size_t>(j - 2)])));
			}
			const double coarse = std::round(integral * 64.0) / 64.0;
			cell[0] = profiles[p][static_cast<size_t>(j)];
			cell[1] = static_cast<float>(coarse);
			cell[2] = static_cast<float>(integral - coarse);
		}
	}
	scene.wall_revision = next_revision();
}

void optics_wall_tiles(OpticsScene &scene, const std::vector<OpticsRoom> &tiles) {
	// (Stage 333; Stage 621: the rooms a view in motion draws) what the tables are made from, as the wall's own key
	// (optics_compose): each room and its shapes
	uint64_t key = fnv(tiles.empty() ? "none" : "tiles", 5);
	for (const OpticsRoom &r : tiles) {
		key = fnv(&r.x, 4 * sizeof(float), key ^ 0x9e3779b97f4a7c15ull);
		key = fnv(&r.bench, 2 * sizeof(double), key);
		key = fnv(&r.level, sizeof r.level, key);
		key = fnv(&r.beyond, sizeof r.beyond, key);
		for (const OpticsShape &sh : r.shapes) {
			key = fnv(&sh.x, 4 * sizeof(float), key);
			key = fnv(&sh.radiance, sizeof(double), key);
		}
	}
	key |= 1u;
	if (key == scene.wall_tiles_key && !scene.wall_tiles.empty()) {
		return;
	}
	// (Stage 621) one vec4 a room first (its table's first vec4 among these), then the tables
	std::vector<float> out(tiles.size() * 4, 0.0f);
	OpticsScene made; // (a table of its own: the scene's `drawn`, its far cells and its revision are the screen's)
	for (size_t k = 0; k < tiles.size(); ++k) {
		optics_wall(made, tiles[k]);
		out[4 * k] = static_cast<float>(out.size() / 4);
		out.insert(out.end(), made.wall.begin(), made.wall.end());
	}
	scene.wall_tiles = std::move(out);
	scene.wall_tiles_key = key;
	scene.wall_tiles_revision = next_revision();
}

// (Stage 622, GAME_SPEC §18 O51) a second colour taken by ratio within `bound` of the exact one on the eye metric, and
// never more than `most` changes after an exact read
std::string check_O51(const OpticsRatioHeld &held, double bound, int most) {
	char line[200];
	if (held.taken == 0) {
		return "O51: no second colour was taken by ratio (nothing held)";
	}
	if (held.over > 0 || held.worst > bound) {
		std::snprintf(line, sizeof line, "O51: %lld of %lld second colours by ratio lie over %.2f from the exact one (the worst %.2f)", static_cast<long long>(held.over), static_cast<long long>(held.taken), bound, held.worst);
		return line;
	}
	if (held.most_since > most) {
		std::snprintf(line, sizeof line, "O51: a second colour went %d changes by ratio after an exact read (at most %d)", held.most_since, most);
		return line;
	}
	return "";
}

std::string check_O45(const double *colours, const double *points, size_t pixels, double settled) {
	constexpr double LEAST = -0.05;
	size_t under = 0, first = 0;
	double least = 0.0;
	for (size_t p = 0; p < pixels; ++p) {
		if (points[p] < settled) {
			continue;
		}
		const double *c = colours + 3 * p;
		const double light = std::min({ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
		if (!(light >= LEAST)) { // (not a number: no light either)
			first = under == 0 ? p : first;
			++under;
			least = std::min(least, light);
		}
	}
	return under == 0 ? "" : "O45: " + std::to_string(under) + " pixels show less than no light (the least " + std::to_string(least) + " of the room's white; the first, pixel " + std::to_string(first) + ")";
}

std::string check_O45(const float *history, const float *estimate, size_t pixels, double settled) {
	std::vector<double> colours(3 * pixels), points(pixels);
	for (size_t p = 0; p < pixels; ++p) {
		for (size_t c = 0; c < 3; ++c) {
			colours[3 * p + c] = double(history[4 * p + c]) + double(estimate[4 * p + c]);
		}
		points[p] = double(history[4 * p + 3]);
	}
	return check_O45(colours.data(), points.data(), pixels, settled);
}

// (Stage 636) O52: what a body does not hold, it lays nothing of
std::string check_O52(const OpticsScene &scene) {
	const size_t block = static_cast<size_t>(SHAPE_BLOCK) * 4;
	for (size_t b = 0; (b + 1) * block <= scene.lies.size(); ++b) {
		const double *lie = &scene.lies[b * block];
		if (lie[2] > 0.5 && lie[1] < 1.5 && lie[14] < 0.5) {
			for (const int k : { 15, 16, 17, 18, 20, 21 }) {
				if (lie[k] != 0.0) {
					return "O52: body " + std::to_string(b) + " holds no liquid, yet lays its liquid's field " + std::to_string(k) + " as " + std::to_string(lie[k]);
				}
			}
		}
	}
	return "";
}

std::string check_O43(const OpticsScene &drawn, const OpticsScene &there) {
	const auto say = [](const std::string &what) { return "O43: " + what; };
	if (drawn.held.size() != there.held.size()) {
		return say("the bodies that hold something are not those that are there");
	}
	for (size_t k = 0; k < there.held.size(); ++k) {
		const OpticsScene::Held &a = drawn.held[k], &b = there.held[k];
		if (a.id != b.id || a.sets.size() != b.sets.size()) {
			return say("body " + std::to_string(k) + " that holds something is another, or of other sets");
		}
		for (size_t j = 0; j < b.sets.size(); ++j) {
			const size_t from = static_cast<size_t>(a.sets[j] * ROWS_PER_SET * ROW), to = static_cast<size_t>(b.sets[j] * ROWS_PER_SET * ROW);
			if (from + static_cast<size_t>(ROWS_PER_SET * ROW) > drawn.rows.size() || to + static_cast<size_t>(ROWS_PER_SET * ROW) > there.rows.size()) {
				return say("a set is not in its scene's rows");
			}
			// (a float's rounding past the limit, no more)
			if (!seen_alike(&there.rows[to], &drawn.rows[from], drawn.rows, static_cast<double>(b.across_cm), 1.001 * (drawn.bent_waits > 0.0 ? OPTICS_BENT_TURN_PX / OPTICS_BENT_HELD_PX : 1.0) * index_held(static_cast<double>(b.across_cm), static_cast<double>(there.table[static_cast<size_t>(HEADER_VECS + b.body * BODY_VECS + FORM) * 4 + 1])), 1.001 * OPTICS_COLOUR_HELD, drawn.bent_waits > 0.0 ? OPTICS_FRONT_TURN_PX / OPTICS_BENT_TURN_PX : 1.0)) {
				return say("body " + std::to_string(k) + "'s colours (its set " + std::to_string(j) + ") are drawn visibly from what they are, or its index");
			}
		}
		if (!b.sets.empty()) { // (Stage 553) and its own light
			const size_t from = static_cast<size_t>((a.sets[0] * ROWS_PER_SET + TEMPS_ROW) * ROW), to = static_cast<size_t>((b.sets[0] * ROWS_PER_SET + TEMPS_ROW) * ROW);
			const size_t kelvin = static_cast<size_t>(KELVIN_VEC) * 4 + KELVIN_PART;
			if (!temps_alike(&there.rows[to], &drawn.rows[from], 1.001 * OPTICS_COLOUR_HELD) ||
					!glows_alike(static_cast<double>(there.table[static_cast<size_t>(HEADER_VECS + b.body * BODY_VECS) * 4 + kelvin]), static_cast<double>(drawn.table[static_cast<size_t>(HEADER_VECS + a.body * BODY_VECS) * 4 + kelvin]), 1.001 * OPTICS_COLOUR_HELD)) {
				return say("body " + std::to_string(k) + "'s own light is drawn visibly from what it is");
			}
		}
	}
	const int count = there.table.empty() || drawn.table.empty() ? 0 : static_cast<int>(there.table[0]);
	if (count != (drawn.table.empty() ? 0 : static_cast<int>(drawn.table[0]))) {
		return say("the bodies are not those that are there");
	}
	const size_t block = static_cast<size_t>(SHAPE_BLOCK) * 4;
	for (int b = 0; b < count; ++b) {
		const size_t at = static_cast<size_t>(HEADER_VECS + b * BODY_VECS) * 4;
		const double *is = &there.lies[static_cast<size_t>(b) * block], *as = &drawn.lies[static_cast<size_t>(b) * block];
		if (!(is[2] > 0.5)) {
			continue;
		}
		if (is[14] != as[14]) {
			return say("body " + std::to_string(b) + " holds a liquid in one scene and not in the other");
		}
		const double cm_px = static_cast<double>(there.table[at + FORM * 4 + 1]);
		const double most = 1.001 * OPTICS_SURFACE_HELD_PX * cm_px, surface_most = 1.001 * surface_held(as, is) * cm_px;
		for (const int part : SURFACE_PARTS) {
			if (!(std::abs(is[part] - as[part]) <= surface_most)) {
				return say("body " + std::to_string(b) + "'s liquid's surface (its lie's " + std::to_string(part) + ") is drawn " + std::to_string(std::abs(is[part] - as[part]) / std::max(static_cast<double>(there.table[at + FORM * 4 + 1]), 1e-12)) + " px from where it is");
			}
		}
		if (!(std::abs(static_cast<double>(there.table[at + FORM * 4 + 2]) - static_cast<double>(drawn.table[at + FORM * 4 + 2])) <= 1.001 * surface_held(as, is)) && is[14] > 0.5) {
			return say("body " + std::to_string(b) + "'s liquid's row is drawn over a 16th of a pixel from where it is");
		}
		{ // (Stage 568) what it holds up, at each of the rows it is drawn by
			const auto held = std::find_if(there.held.begin(), there.held.end(), [&](const OpticsScene::Held &e) { return e.body == b; });
			const auto drawn_held = std::find_if(drawn.held.begin(), drawn.held.end(), [&](const OpticsScene::Held &e) { return e.body == b; });
			if (held != there.held.end() && drawn_held != drawn.held.end() && !held->sets.empty() && !drawn_held->sets.empty()) {
				const float *body_is = &there.table[at], *body_as = &drawn.table[at];
				const float *table_is = &there.rows[static_cast<size_t>((held->sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW)], *table_as = &drawn.rows[static_cast<size_t>((drawn_held->sets[0] * ROWS_PER_SET + BANDS_ROW) * ROW)];
				for (int k = 0; table_as[HELD_FLOOR] != 0.0f && k < HELD_SAMPLES; ++k) {
					const double row = static_cast<double>(table_as[HELD_FLOOR]) - (k + 0.5) / static_cast<double>(body_as[FLOCS_DRAWN * 4 + 3]);
					// (what is there is told to 3 % in its logarithm: half a step of that more)
					const double hazed = held_haze(body_is, table_is, row), across = static_cast<double>(held->across_cm);
					if (!haze_alike(held_haze(body_as, table_as, row), hazed, across, 1.01 * OPTICS_COLOUR_HELD + 0.016 * hazed * across)) {
						return say("what body " + std::to_string(b) + " holds up is drawn visibly from what it is at the row " + std::to_string(row));
					}
				}
				// (Stage 1887) and mixed through: its haze alone
				if (body_is[FORM * 4] < 0.5f && !(body_is[FLOCS_DRAWN * 4 + 3] > 0.0f) && !(body_as[FLOCS_DRAWN * 4 + 3] > 0.0f) && body_is[MORE * 4] > 0.0f &&
						!haze_alike(static_cast<double>(body_as[MORE * 4]), static_cast<double>(body_is[MORE * 4]), static_cast<double>(held->across_cm), 1.001 * OPTICS_COLOUR_HELD)) {
					return say("what body " + std::to_string(b) + " holds up, mixed through, is drawn visibly from what it is");
				}
			}
		}
		{ // (Stage 553) its steam's end
			const float *steam_is = &there.table[at + STEAM_VEC * 4], *steam_as = &drawn.table[at + STEAM_VEC * 4];
			const auto held = std::find_if(there.held.begin(), there.held.end(), [&](const OpticsScene::Held &e) { return e.body == b; });
			if (held != there.held.end() && steam_is[1] != steam_as[1] && !steam_alike(steam_is, steam_as, static_cast<double>(held->across_cm), 1.001 * OPTICS_COLOUR_HELD)) {
				return say("body " + std::to_string(b) + "'s steam is drawn visibly from where it ends");
			}
		}
		for (int part = SLABS_LIE; part < SLABS_LIE + 2 * SLABS_MOST; ++part) { // (Stage 553)
			if (!(std::abs(is[part] - as[part]) <= most)) {
				return say("body " + std::to_string(b) + "'s layer off its floor (its lie's " + std::to_string(part) + ") is drawn over a 16th of a pixel from where it is");
			}
		}
		// (Stage 536) and a bed seen through: its level and its pile, its top, its foot and what lies level under it
		const float *bed_is = &there.table[at], *bed_as = &drawn.table[at];
		if (bed_is[FORM * 4] < 0.5f && bed_is[MORE * 4 + 1] > 0.0f && bed_as[MORE * 4 + 1] > 0.0f) {
			for (int part = BED_LIE; part < BED_LIE_END; ++part) {
				if (!(std::abs(is[part] - as[part]) <= most)) {
					return say("body " + std::to_string(b) + "'s bed (its lie's " + std::to_string(part) + ") is drawn over a 16th of a pixel from where it is");
				}
			}
			for (const int part : BED_PARTS) {
				if (!(std::abs(static_cast<double>(bed_is[part]) - static_cast<double>(bed_as[part])) <= 1.001 * OPTICS_SURFACE_HELD_PX)) {
					return say("body " + std::to_string(b) + "'s bed (its table's " + std::to_string(part) + ") is drawn over a 16th of a pixel from where it is");
				}
			}
		}
	}
	return "";
}

} // namespace lab
