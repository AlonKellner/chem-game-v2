// One pixel of the optical pass (GAME_SPEC §12, §12.2): the room's light carried
// through every body in front of the backdrop at a few moving wavelengths a
// frame, each the middle of a band of equal energy whose exact colour it
// scales; each pixel's history kept while its content is the same or a fixed
// estimate says its colour barely moved, and points spent only where a pixel
// still needs them.
//
// This file is the renderer. The Godot host compiles it inside a compute shader
// (GLSL 450: native/hosts/godot/optics_compute.cpp); the lab layer compiles the
// same text as C++ in float64 (native/game/src/optics_reference.cpp), and that
// build is the reference. So it keeps to what both languages read alike: no
// swizzles, no out or inout parameters, no constructors but vec2(a, b), vec3(a),
// vec3(a, b, c), vec4(a) and vec4(a, b, c, d); 32-bit unsigned arithmetic as uint.
//
// The includer provides (lab/optics_scene.hpp lays them out):
//   vec4 scene_vec(int i)    the header and the bodies
//   float row_value(int i)   each body's spectra at 1 nm from 380 nm: its liquid's optical
//                            depth per centimetre, its solids' reflectance, its wall's depth
//   vec4 line_vec(int i)     narrow lines: centre (nm), full width at half maximum, depth per cm at the peak
//   vec4 light_vec(int i)    the room light's energy table: nm - 380, and its colour up to there, X Y Z;
//                            and after its LIGHT_ENTRIES, the share of its energy up to each whole nm (x) and, over its
//                            last entry (Stage 498), its colour up to there, X Y (z, w)
//   vec4 wall_vec(int i)     the wall as a table (lab/optics_scene.hpp): what is drawn behind the bodies
//   vec4 shape_vec(int i)    each bending body's surfaces and how it lies (lab/optics_scene.hpp: the shapes)
//   vec4 corner_vec(int i), void corner_put(int i, vec4 v)   the lattice of pixel corners (below: corners shared)
//   vec4 kept_vec(int i), void kept_put(int i, vec4 v)       the record of the pixel being read (below: beams kept)
//   bool lean_missed         (Stage 201) a lean step met what only the full pass does: kept_put then writes nothing
//   vec4 image_vec(int i)    the images things emit by (lab/optics_scene.hpp: images; Stage 42, a screen's)
//   vec4 anchor_vec(int which, int x, int y)   (OPTICS_RESAMPLE_PASS, or the reference's) a pixel's state at the
//                            view the scene was made at before the view moved: its hist (0), prox (1), aux (2), or
//                            what it showed (3, linear); or what the room showed at 1x when last seen whole (4,
//                            linear); x and y clamped to the screen (below: a view's change)

const int HEADER_VECS = 68; // (Stage 319: its twelfth, how many sources of heat shimmer; Stage 380: from its thirteenth, their blocks; Stage 706: six vectors each; Stage 721: seven)
const int BODY_VECS = 13; // (Stage 159: its vec4 8, a vessel's bubble plume; Stage 233: 9 and 10, its bubbles drawn; Stage 316: 11, its flocs; Stage 648: 12, a flame's parts)
const int FLOCS_DRAWN = 11;
const int MAX_BODIES = 256;
const float GRID_SQUARE = 40.0;
const int GRID_COLS = 48;
const int GRID_ROWS = 27;
const int GRID_SLOTS = 31; // a square's bodies, at most
const int GRID_VECS = 8; // a square's vec4s: its count, then its bodies
const int GRID_BASE = HEADER_VECS + MAX_BODIES * BODY_VECS;
const int STOOD_BASE = GRID_BASE + GRID_COLS * GRID_ROWS * GRID_VECS; // (Stage 518) where bodies moved, then each body's surroundings' signature before
const int LAY_BASE = STOOD_BASE + 4 + MAX_BODIES / 2; // (Stage 553) each body's signature before what lies in it moved, then its surroundings'
const int BENT_BASE = LAY_BASE + MAX_BODIES / 2; // (Stage 564) each body's shape's tag before a slight move of its index, its surroundings' signature, and that as the scene before had it
const int SQUARES_BASE = BENT_BASE + 3 * (MAX_BODIES / 4); // (Stage 550) what each square says of itself: two numbers, two squares a vec4
const int CARRY_BASE = SQUARES_BASE + GRID_COLS * GRID_ROWS / 2; // (Stage 578) the bodies that moved straight since the scene before: how many, that scene; then each's body and how far
const int CARRY_MOST = 16;
const float CARRY_TURNED = 8.0; // (Stage 1737) a turned body's carry: w is CARRY_TURNED and its sine, either way (lab/optics_scene.hpp)
const float TURNING_PARTS = 32.0; // (Stage 1759) and its x's part past the body's index, in these, the scenes in a row it has turned
const float CARRY_FRESH = 2.0; // (Stage 1737) a small body reshaped: its pixels traced afresh (lab/optics_scene.hpp)
const int FIELD_X = 16; // (Stage 313) a flame's field's grid: across its half width (lab/flame_field.hpp GRID_X)
const int FIELD_Z = 48; // and up its height (GRID_Z)
const int FIELD_HARMONICS = 3; // (Stage 314) its cycle's harmonics, their cosine's and sine's grids after its mean (HARMONICS)
const int FLAME_CYCLE = 9; // (Stage 314) a flame's Cone's vec4s (lab/optics_scene.hpp): its flame's first body, how fast it puffs;
const int FLAME_WEIGHTS = 10; // each channel's light a unit of its column: its luminance, and (Stage 498) its CIE X and Z
const int FLAME_X = 11;
const int FLAME_Z = 8;
const int FLAME_PARTS = 12; // (Stage 648) a flame's other channels drawn in it: each its set and code (set FIELD_PART_SETS + code), its scale
const int FIELD_PART_SETS = 32;
const int ROW = 401;
const int LWIR_ROW = 301; // a row's long-wave segment (Stage 46): at 20 nm from 8000 nm, after every set's visible rows
const int ROWS_PER_SET = 11;
const int BUBBLE_ROW = 6; // what a vessel's bubbles turn back, their albedo (Stage 45)
const int BANDS_ROW = 7; // a layered vessel's bands (Stage 47)
const int BAND_STRIDE = 8; // (Stage 455) a band's entry: its set, bottom, top, middle, the shares it runs on into its neighbours by
const int BAND_INDEX_RUNS = 6; // (Stage 537) and from here those its index does
const int MAX_BANDS = 41; // (Stage 316: under HELD_AT)
const int LIQUID_K_ROW = 8; // its liquid's k: a metal's (Stage 78)
const int GAS_ROW = 9; // (Stage 382) what the gas over its contents takes from the light, 1/cm: iodine's violet
const int TEMPS_ROW = 10; // a vessel's temperatures by height, its wall's and its contents' (Stage 53)
const int TEMPS_CONTENTS = 49; // where its contents' begin in that row (after its wall's, at most 24 points)
const int TEMPS_HOTTEST = 399; // its hottest
const int HELD_AT = 336; // (Stage 316) where its held-up solids by height begin in its BANDS_ROW
const int HELD_SAMPLES = 64;
const int SEDIMENT_AT = 160; // (Stage 476) where a vessel's strata's table begins in its TEMPS_ROW: its sets, the first, its bands' tops
const int SEDIMENT_SETS = 9;
const int SEDIMENT_KEYS = 10; // (each part's key: 0 its own set's colour, k the first set's k-th)
const int SEDIMENT_CLOUD = 19; // (Stage 487) what it holds up's key: its solids but its strata's
const int SEDIMENT_SLABS = 20; // (Stage 485) each of its slabs' key (what lies off its floor)
const int SHAPE_BLOCK = 20; // a body's vec4s in the shapes (the lab's SHAPE_BLOCK, held to it as it is compiled)
const int LIGHT_ENTRIES = 4097;
const int LIGHT_SIZE = LIGHT_ENTRIES + ROW; // a light's table, then the way back (Stage 46: two lights, one a range)
const int MAX_LAYERS = 4; // bodies one pixel looks through
const int WALL_ROWS = 1080;
const int WALL_COLUMNS = 1920;
const int WALL_ROW_BASE = 2;
const int WALL_COLUMN_BASE = 1083;
const int WALL_BREAK_BASE = 3003;
const float WALL_MOST = 4.0; // a wall seen edge on is no thicker than this, in reference thicknesses
const float APART_PX = 4.0; // (Stage 1743) how far off its layer's plane a body stands clear of the layer's flat things (stands_apart)

// the method (GAME_SPEC §12.2, item 4 and item 5)
const int PROXY_POINTS = 8; // the fixed estimate: 8 bands, each read at its middle
#ifdef OPTICS_LEAST_BATCH_ASKED
const int LEAST_BATCH = OPTICS_LEAST_BATCH_ASKED; // (Stage 221) a study's batch, for timing alone (the host's LAB_LEAST_BATCH)
#else
const int LEAST_BATCH = 16; // a frame's batch is never smaller: fewer bands settle on a wrong colour
#endif
// (Stage 622, GAME_SPEC §12.2) a changed pixel's second colour taken from its first's change while its changes since an
// exact read count less than this, then read exactly (1: always read; LAB_SECOND_RATIO, a study's)
#ifdef OPTICS_SECOND_RATIO_ASKED
#define SECOND_RATIO_MOST OPTICS_SECOND_RATIO_ASKED
#else
const int SECOND_RATIO_MOST = 16;
#endif
const float SECOND_RATIO_STEP = 0.01; // (and a change counts one more for each hundredth its colour moves by)
const float FRESH_POINTS = 64.0; // a pixel whose history has just started
const float MOST_POINTS = 64.0; // in one frame
const float SETTLED_POINTS = 128.0; // a pixel may stop only after these, and after SETTLED_FRAMES
const float SETTLED_FRAMES = 4.0;
const float TARGET = 2.0; // the expected error a pixel's average is brought to, on the eye metric
const float DRIFT_MOST = 4.0; // how far the fixed estimate may move, summed, before the history starts again

struct Layer {
	// which body (body_of), and its set of spectra (set_in): one number, body + 256 times its set. A pixel
	// reads its set once, in its path; a field more on each layer cost the pass 0.1 ms (a pixel's state is
	// kept in the GPU's registers, and they are few)
	int body;
	float depth_cm; // the liquid crossed, in centimetres
	float haze; // how much of the room's light its suspended solids turn back
	float solid; // how much of the pixel a heap of solid fills
	float wall; // the wall crossed, in reference thicknesses
	float glowing; // the path through glowing gas (pixels, times how much of the sample it covers): a flame
	float cover; // how much of the pixel it covers
	float gas_cm; // (Stage 382) the gas over its contents crossed, in centimetres (its GAS_ROW's path)
};

// the layers are four named fields, not an array: written at a runtime index, an array lives in a GPU's
// slow scratch memory, and every point of every pixel reads it
// A record keeps each of a span's two ranges in one float: whole rows, the low edge down and the high up (a kept range holds
// the true one), row -1023 to 3070, and the ends of that for -1e30 and 1e30: an integer under 2^24, exact in a float. The
// high row is counted down from the top, so that 0 (a record never written) is every row; -1 is none
float span_pack(vec2 rows) {
	if (rows.y < rows.x) {
		return -1.0;
	}
	float lo = clamp(floor(rows.x) + 1024.0, 0.0, 4095.0);
	float hi = clamp(ceil(rows.y) + 1024.0, 0.0, 4095.0);
	return lo * 4096.0 + (4095.0 - hi);
}
vec2 span_unpack(float v) {
	if (v < 0.0) {
		return vec2(1.0e30, -1.0e30);
	}
	float lo = floor(v / 4096.0);
	float hi = 4095.0 - (v - lo * 4096.0);
	return vec2(lo < 0.5 ? -1.0e30 : lo - 1024.0, hi > 4094.5 ? 1.0e30 : hi - 1024.0);
}
// two packed-or-not ranges of rows as one
vec2 rows_union(vec2 a, vec2 b) {
	return vec2(min(a.x, b.x), max(a.y, b.y));
}

struct Path {
	Layer l0;
	Layer l1;
	Layer l2;
	Layer l3;
	int layers;
	float back; // the backdrop's radiance, a share of the room's white; or, where an opaque thing covers part of the pixel and no vessel bends it, the wall over the part it leaves uncovered (edge: 1)
	float edge;
	float cover; // how much of the pixel a body covers
	vec3 glow; // what hot solids emit, linear sRGB: for the key alone (the pass reads each body's glow at 1 nm)
	vec4 key; // everything the pixel's colour depends on that can change
	float key_lay; // (Stage 553) and as it was before what lies in its bodies moved (-1 and less: something else of them changed)
	float key_own; // (Stage 518) its w before what its rays may reach beyond its own bodies was added
	vec2 shape; // and of that, what its rays' ways depend on (Stage 33): its beams are kept while this is the same
	// and what lies in the bodies it looks through, apart (Stage 33): now (x) and at the frame before (y); and the
	// rows of the screen between which any of that changed since then (x to y; none: x above y). A ray that passes
	// none of those rows goes as it went.
	vec2 content;
	vec2 zone;
	// (Stage 1818) zone: the rows that changed in the wide bodies it looks through or its rays may reach, held against the rows
	// its rays crossed in such bodies (a span's x to y); zone_b: those of the narrow ones (z to w)
	vec2 zone_b;
	// where it looks from, how wide a sample it is, and the vessel that bends its view (GAME_SPEC §12.3), if
	// any: the nearest the eye of those it looks through
	float x;
	float y;
	float size;
	int refractor; // that body, or -1
	// a grating is in its way (Stage 29): its rays go on in several ways there, and are followed
	bool ways;
	// a sensor's display it looks at (Stage 46), or -1; and which of its layers that is (those after it are in front)
	int relay;
	int relay_k;
};

// a pixel's state between frames
struct PixelState {
	vec4 hist; // what the moving points add to the fixed estimate (linear sRGB, averaged), and the points behind it
	vec4 key; // the content key it belongs to
	vec4 prox; // the fixed estimate (linear sRGB), and how far it has moved since the history began
	vec4 aux; // the noise of one point (eye metric, squared), frames in the history, points asked for, points spent
	// (Stage 233) the bubbles its light passes, cached as two colours: its fixed estimate with none of that body's bubbles
	// less its estimate in the mean (linear sRGB), and that body plus one (0: none); and where it sees them (x, y on the
	// screen), the texture's blur there (cm), the chord (cm). What it shows at a phase: bubbles_shown.
	vec4 anim;
	vec4 tap;
};

// The range of the spectrum a point is read in (GAME_SPEC §12.4, Stage 46): 0 the visible, 1 the long-wave infrared,
// 8-14 um. Its light, its places along the spectrum, the wall and the room in front follow it; a row is read in the
// segment its wavelength falls in.
#ifndef OPTICS_THREAD
#define OPTICS_THREAD
#endif
OPTICS_THREAD int band_range = 0;
// the bodies a ray passes by (Stage 46: bits of a body's GLOW w; a sensor's rays do not see its own body)
OPTICS_THREAD int ray_hide = 0;
// (Stage 648, the inbox q359 A: a debug counter) the bodies path_of found reaching the pixel past MAX_LAYERS, dropped: the
// truth's (optics_dropped) reads it; the pass's own is never read, nothing
OPTICS_THREAD int dropped_bodies = 0;
OPTICS_THREAD bool range_fixed = false;
// (Stage 61) the wall's table read: the wall as drawn (0), or behind glass (the second table, from the header's vec4
// 5's w): a pixel within a body's outline reads it behind glass (path_of sets it), a bare one as drawn
OPTICS_THREAD int wall_base = 0;

// ---- the lean pass (GAME_SPEC §12.3, Stage 201)
//
// What a pass costs on the GPU follows how much there is in its shader a pixel could do, done or not (Stage 21): a
// pixel that only re-colours its kept beams runs as slowly as one that traces, for the tracer's registers (measured,
// Le Chatelier's bath seen close: 40 to 130 ms a re-colouring, 7 to 14 in a pass without the tracer). So the beams'
// pixels are stepped first by a lean pass, this source compiled with OPTICS_LEAN_PASS: there whatever traces a ray or
// reads the wall under a beam (ray_met, beam_trace, beam_cut, beam_correction, beam_fan) is a stub that says the step
// missed. A step that missed writes nothing (its record's writes are held back from the miss on, and its state is not
// stored), and the full pass, this source as ever, steps the pixel again: every choice in a step is the pixel's and
// the frame's, so it is the step the full pass alone would have made. A step that did not miss is the full pass's
// step, value for value (O36). On the CPU the lean step is asked at run time (OPTICS_LEAN_ASKED).
#if defined(OPTICS_LEAN_PASS)
const bool lean_pass = true;
#elif defined(OPTICS_LEAN_ASKED)
OPTICS_THREAD bool lean_pass = false;
#else
const bool lean_pass = false;
#endif
OPTICS_THREAD bool lean_blind = false; // (O36's self-test: a stub that does not say the step missed)
vec4 wall_of(int i) {
	return wall_vec(wall_base + i);
} // (a sensor's continuation reads in the range it set, whatever the pass's)
bool hidden(int body) {
	return ray_hide != 0 && (int(scene_vec(HEADER_VECS + body * BODY_VECS + 3).w) & ray_hide) != 0;
}

// a body's temperature (K; Stage 46)
float body_kelvin(int body) {
	return scene_vec(HEADER_VECS + body * BODY_VECS + 7).y; // (its SET's y)
}

// the shares of the light's energy at which a pixel's bands are cut (GAME_SPEC §12.2: cuts_of), ascending
const int MAX_CUTS = 24;
struct Cuts {
	float u[MAX_CUTS];
	int count;
};

// ---- where the pixel looks

// the square of the screen p is in: its two vec4s, (count, b0, b1, b2) and (b3, b4, b5, b6)
// (Stage 46: the squares are the room's own, at the view: where the layout's (0, 0) is on the screen and how wide a
// square is there, the header's vec4 5; so any place of the room finds its bodies, on the screen or off it)
int square_at(vec2 p) {
	vec4 grid = scene_vec(5);
	int c = clamp(int(floor((p.x - grid.x) / grid.z)), 0, GRID_COLS - 1);
	int r = clamp(int(floor((p.y - grid.y) / grid.z)), 0, GRID_ROWS - 1);
	return GRID_BASE + GRID_VECS * (r * GRID_COLS + c);
}

// the k-th body of a square
int square_body(int square, int k) {
	vec4 v = scene_vec(square + (k + 1) / 4);
	int c = (k + 1) - 4 * ((k + 1) / 4);
	return int(c == 0 ? v.x : (c == 1 ? v.y : (c == 2 ? v.z : v.w)));
}

// the set of spectra a body is made of
int set_of(int body) {
	return int(scene_vec(HEADER_VECS + body * BODY_VECS + 7).x);
}

// a layer's body, and where its set of spectra begins among the rows
int body_of(int packed) {
	return packed - 256 * (packed / 256);
}

int set_in(int packed) {
	return (packed / 256) * ROWS_PER_SET * ROW;
}

// (Stage 487, GAME_SPEC §11 A sediment's strata coloured) the set what a body holds up is coloured by: its strata's
// table's (SEDIMENT_CLOUD: its solids but what its strata hold), else its own
int cloud_set(int body) {
	int table = set_of(body) * ROWS_PER_SET * ROW + TEMPS_ROW * ROW + SEDIMENT_AT;
	float key = row_value(table + SEDIMENT_CLOUD);
	return key > 0.5 ? int(row_value(table + 1)) + int(key - 0.5) : set_of(body);
}


// A body set upside down (Stage 27: a placed pour): its glass's rows from the other end. Its liquid's surface
// and what rests on its cap stay the screen's own: they lie by the room, not by the glass.
bool flipped(int body) {
	return scene_vec(HEADER_VECS + body * BODY_VECS + 7).w > 0.5;
}

// (Stage 314, GAME_SPEC §12.5 "A flame moves") A flame's field read at a phase: its mean and its harmonics, each turned
// to its phase at the middle of the span the frame stands for and damped by sinc(pi n span) (the field's mean over that
// span, a closed form of the time: a span of a whole cycle its mean). Set where a layer's field is read at a phase.
OPTICS_THREAD bool field_moving = false;
OPTICS_THREAD vec4 field_cos = vec4(0.0);
OPTICS_THREAD vec4 field_sin = vec4(0.0);

// sin(pi x) / (pi x), exact near nought
float sinc_pi(float x) {
	float a = 3.14159265 * x;
	return abs(a) < 1.0e-3 ? 1.0 - a * a / 6.0 : sin(a) / a;
}

// its factors at `cycles` of its cycle, averaged over `span` cycles up to it
void field_factors(float cycles, float span) {
	float middle = cycles - 0.5 * span;
	middle = middle - floor(middle);
	for (int n = 0; n < FIELD_HARMONICS; n++) {
		float damp = sinc_pi(float(n + 1) * span);
		float angle = 6.28318531 * float(n + 1) * middle;
		field_cos[n] = damp * cos(angle);
		field_sin[n] = damp * sin(angle);
	}
}

// a field's four channels at a place of its grid (cell i, j, the shares ax, az past its centre), block b of it (0 its
// mean; 1 + 2 (n - 1) the n-th harmonic's cosine, then its sine)
vec4 field_quad(int start, int b, int i, int j, float ax, float az) {
	int at = start + b * FIELD_X * FIELD_Z + j * FIELD_X + i;
	return image_vec(at) * ((1.0 - ax) * (1.0 - az)) + image_vec(at + FIELD_X) * ((1.0 - ax) * az) + image_vec(at + 1) * (ax * (1.0 - az)) + image_vec(at + FIELD_X + 1) * (ax * az);
}

// its harmonics' part at that place, at the phase field_factors set
vec4 field_waves(int start, int i, int j, float ax, float az) {
	vec4 sum = vec4(0.0);
	for (int n = 0; n < FIELD_HARMONICS; n++) {
		sum = sum + field_quad(start, 1 + 2 * n, i, j, ax, az) * field_cos[n] + field_quad(start, 2 + 2 * n, i, j, ax, az) * field_sin[n];
	}
	return sum;
}

// none of a field's channels under nought
vec4 none_under(vec4 v) {
	return vec4(max(v.x, 0.0), max(v.y, 0.0), max(v.z, 0.0), max(v.w, 0.0));
}

// What body i is at the place p of the screen, for a sample `across` wide and `up` high (pixels): how much
// of the sample it covers (its outlines blend by that), and what the sample looks through there.
// A thing of the lab at the place p (Stage 22): how far inside its outline p is (pixels; negative outside),
// and for glowing gas the path through it there (pixels).
// (Stage 369, GAME_SPEC §11 Steam over a mouth) where a place across a field's box lies on its grid, a share: a flame's
// grid from its axis out (more.y 3), a cloud's across its whole width, left to right (4: its sway and its puffs lean)
float field_across(float from_axis, float half_w, float kind) {
	return kind > 3.5 ? clamp(from_axis / half_w * 0.5 + 0.5, 0.0, 1.0) : abs(from_axis) / half_w;
}

// (Stage 382) a cloud's row's half width at a share `up` of its box's height: its rows the wider the higher, its foot's
// share `foot` (its FORM.z; 0: every row as wide as its box)
float field_row_half(float half_w, float up, float foot) {
	return foot > 0.0 ? half_w * (foot + (1.0 - foot) * clamp(up, 0.0, 1.0)) : half_w;
}

// and up it: a flame's rows evenly over its height, a cloud's the closer the nearer its mouth (row at the square root
// of the height's share: its dense foot in more of them)
float field_up(float up, float kind) {
	return kind > 3.5 ? sqrt(clamp(up, 0.0, 1.0)) : up;
}

// (Stage 345, GAME_SPEC §12.3 A vessel's print) its block from more.x in the images (optics_scene.cpp): a head (how many
// strokes, the way up its vessel's axis, the longest a stroke reaches along it), a second (half a stroke's width, where
// its first begins along the axis, its buckets' length, how many), its buckets (each the first stroke that begins at or
// past its start), then a vec4 a stroke (its ends) in order of where each begins. (Stage 425) A count under
// nought: each stroke's own half its width in a second vec4 after its ends (a deposit's crystals, each grown from
// nothing; the second's half the widest's). The first stroke that begins at or past `from` along the axis: its
// bucket's, then on past those that begin before it
const int PRINT_TRIED = 96;
int print_first(vec4 more, float from) {
	int start = int(more.x + 0.5);
	vec4 head = image_vec(start);
	vec4 more_head = image_vec(start + 1);
	int count = int(abs(head.x) + 0.5);
	int stride = head.x < 0.0 ? 2 : 1;
	int buckets = int(more_head.w + 0.5);
	if (count == 0 || from <= more_head.y) {
		return 0;
	}
	int i = min(int(floor((from - more_head.y) / more_head.z)), buckets - 1);
	int k = int(image_vec(start + 2 + i / 4)[i - 4 * (i / 4)] + 0.5);
	int strokes = start + 2 + buckets / 4;
	for (int n = 0; n < PRINT_TRIED; n++) {
		if (k >= count) {
			break;
		}
		vec4 a = image_vec(strokes + k * stride);
		if (min(a.x * head.y + a.y * head.z, a.z * head.y + a.w * head.z) - more_head.x >= from) {
			break;
		}
		k = k + 1;
	}
	return k;
}

// how far within its nearest stroke a place is (pixels; under nought, outside every one): of the strokes from `first`
// on, those that begin before it and end past it along the axis (up to PRINT_TRIED); (Stage 584) and which it is (y: its
// index, -1 none)
vec2 print_near(vec4 more, int first, vec2 p) {
	int start = int(more.x + 0.5);
	vec4 head = image_vec(start);
	vec4 more_head = image_vec(start + 1);
	int count = int(abs(head.x) + 0.5);
	int stride = head.x < 0.0 ? 2 : 1;
	int strokes = start + 2 + int(more_head.w + 0.5) / 4;
	float half_width = more_head.x;
	float along = p.x * head.y + p.y * head.z;
	float best = -1.0e30;
	float best_k = -1.0;
	for (int i = 0; i < PRINT_TRIED; i++) {
		int k = first + i;
		if (k >= count) {
			break;
		}
		vec4 a = image_vec(strokes + k * stride);
		float at0 = a.x * head.y + a.y * head.z;
		float at1 = a.z * head.y + a.w * head.z;
		if (min(at0, at1) - half_width > along) {
			break;
		}
		if (max(at0, at1) + half_width < along) {
			continue;
		}
		float ux = a.z - a.x;
		float uy = a.w - a.y;
		float t = clamp(((p.x - a.x) * ux + (p.y - a.y) * uy) / max(ux * ux + uy * uy, 1.0e-12), 0.0, 1.0);
		float ex = p.x - (a.x + t * ux);
		float ey = p.y - (a.y + t * uy);
		float own = stride > 1 ? image_vec(strokes + k * stride + 1).x : half_width;
		float within = own - sqrt(ex * ex + ey * ey);
		if (within > best) {
			best = within;
			best_k = float(k);
		}
	}
	return vec2(best, best_k);
}

float print_from(vec4 more, int first, vec2 p) {
	return print_near(more, first, p).x;
}

// (Stage 584, GAME_SPEC §12.3 "A crystal's face is a mirror") the face of the crystal nearest a place: its normal as the
// screen has it (z away from the eye) and 1; nothing (w 0) where its print's strokes have no face
vec4 print_face(vec4 more, vec2 p) {
	int start = int(more.x + 0.5);
	vec4 head = image_vec(start);
	if (head.x >= 0.0) {
		return vec4(0.0);
	}
	vec2 near = print_near(more, print_first(more, p.x * head.y + p.y * head.z - head.w), p);
	if (near.y < -0.5) {
		return vec4(0.0);
	}
	vec4 more_head = image_vec(start + 1);
	vec4 own = image_vec(start + 2 + int(more_head.w + 0.5) / 4 + int(near.y + 0.5) * 2 + 1);
	return own.y * own.y + own.z * own.z + own.w * own.w > 0.5 ? vec4(own.y, own.z, own.w, 1.0) : vec4(0.0);
}

// how far within its nearest stroke one place is (a stroke that reaches a place begins within the longest below it)
float print_at(vec4 more, vec2 p) {
	vec4 head = image_vec(int(more.x + 0.5));
	return print_from(more, print_first(more, p.x * head.y + p.y * head.z - head.w), p);
}

vec2 thing_at(vec4 form, vec4 rect, vec4 more, vec2 p) {
	if (form.x > 5.5) {
		// a grating (Stage 29): a thin plate, its rectangle; it absorbs nothing and sends each ray on in its orders
		return vec2(min(min(p.x - rect.x, rect.x + rect.z - p.x), min(p.y - rect.y, rect.y + rect.w - p.y)), 0.0);
	}
	if (form.x < 3.5) {
		// a slab: its rectangle, the corners rounded
		float r = min(form.z, min(rect.z, rect.w) * 0.5);
		float qx = abs(p.x - (rect.x + rect.z * 0.5)) - (rect.z * 0.5 - r);
		float qy = abs(p.y - (rect.y + rect.w * 0.5)) - (rect.w * 0.5 - r);
		return vec2(r - sqrt(max(qx, 0.0) * max(qx, 0.0) + max(qy, 0.0) * max(qy, 0.0)) - min(max(qx, qy), 0.0), 0.0);
	}
	if (form.x < 4.5) {
		// a bar: within half its width of its line
		float ux = more.z - more.x;
		float uy = more.w - more.y;
		float t = clamp(((p.x - more.x) * ux + (p.y - more.y) * uy) / max(ux * ux + uy * uy, 1.0e-9), 0.0, 1.0);
		float ex = p.x - (more.x + t * ux);
		float ey = p.y - (more.y + t * uy);
		float across = 0.5 * form.z - sqrt(ex * ex + ey * ey);
		if (form.w <= 0.0) {
			return vec2(across, 0.0);
		}
		// dashed (Stage 26): on for 0.6 of each dash from its start; how far inside the dash it is, along
		float along = t * sqrt(ux * ux + uy * uy);
		float phase = along - form.w * floor(along / form.w);
		float on = 0.6 * form.w;
		float inside = phase <= on ? min(phase, on - phase) : -min(phase - on, form.w - phase);
		return vec2(min(across, inside), 0.0);
	}
	// a cone, its apex at the top's centre: its round section there, seen from the side; (Stage 85) a tube (form.w
	// over a half: a discharge lamp's) as wide at every height
	float from_axis = p.x - (rect.x + rect.z * 0.5);
	if (more.y > 2.5) {
		// (Stage 313, GAME_SPEC §12.5 A flame's fields) a flame's field: its columns over its rectangle, a grid of
		// FIELD_X across its half width by FIELD_Z up from its bottom at more.x in the images (each vec4 its four
		// channels), read between the cells' centres; its channel more.z's (in the long-wave its fourth part's, less
		// one: none under nought), times more.w (pixels of path a unit)
		float half_w = max(rect.z * 0.5, 1.0e-3);
		float up = (rect.y + rect.w - p.y) / max(rect.w, 1.0e-3);
		float row_half = more.y > 3.5 ? field_row_half(half_w, up, form.z) : half_w;
		up = field_up(up, more.y);
		float in_box = min(half_w - abs(from_axis), min(p.y - rect.y, rect.y + rect.w - p.y));
		int code = int(more.z + 0.5);
		int channel = band_range == 1 ? code / 4 - 1 : code - 4 * (code / 4);
		if (channel < 0 || in_box < 0.0) {
			return vec2(in_box, 0.0);
		}
		float fx = clamp(field_across(from_axis, row_half, more.y) * float(FIELD_X) - 0.5, 0.0, float(FIELD_X - 1));
		float fz = clamp(up * float(FIELD_Z) - 0.5, 0.0, float(FIELD_Z - 1));
		int i = min(int(fx), FIELD_X - 2);
		int j = min(int(fz), FIELD_Z - 2);
		float ax = fx - float(i);
		float az = fz - float(j);
		int at = int(more.x + 0.5) + j * FIELD_X + i;
		vec4 pick = vec4(channel == 0 ? 1.0 : 0.0, channel == 1 ? 1.0 : 0.0, channel == 2 ? 1.0 : 0.0, channel == 3 ? 1.0 : 0.0);
		float v00 = dot(image_vec(at), pick);
		float v10 = dot(image_vec(at + 1), pick);
		float v01 = dot(image_vec(at + FIELD_X), pick);
		float v11 = dot(image_vec(at + FIELD_X + 1), pick);
		float column = (1.0 - ax) * ((1.0 - az) * v00 + az * v01) + ax * ((1.0 - az) * v10 + az * v11);
		if (field_moving) {
			column = column + dot(field_waves(int(more.x + 0.5), i, j, ax, az), pick); // (Stage 314: at a phase)
		}
		return vec2(in_box, max(column, 0.0) * more.w);
	}
	float reach = rect.z * 0.5 * (form.w > 0.5 ? 1.0 : clamp((p.y - rect.y) / max(rect.w, 1.0e-3), 0.0, 1.0));
	float inside = min(reach - abs(from_axis), min(p.y - rect.y, rect.y + rect.w - p.y));
	return vec2(inside, 2.0 * sqrt(max(reach * reach - from_axis * from_axis, 0.0)));
}

// Boiling's bubbles (GAME_SPEC §11, Stage 45). A vessel's vec4 6 holds its steam bubbles' extinction a centimetre
// at its floor, the height over its floor where they end (cm), the exponent their extinction falls by up to there,
// (1 - z / end)^exponent, and a reaction's gas's extinction a centimetre, the same at every height. Their extinction
// a centimetre at height y of the screen: 0 for any other body, under its floor, and upside down.
// (Stage 159) And a plume of bubbles rising from an electrode: its vec4 8 holds the plume's extinction a centimetre, its
// axis's x (pixels), its radius (pixels) and the height over the floor it rises from (cm); a ray at x that crosses it
// meets its chord through the column, 2 sqrt(r^2 - (x - x0)^2), which over the ray's own chord through the liquid,
// `chord_cm`, is its share of that chord's extinction a centimetre
// (Stage 1293) What a body's bubbles are (its vec4s 6 and 8: its steam's and its gas's extinctions, where its steam ends and
// how it falls there, its electrode's plume), as a number of the key's small part: each quantised (3 % steps in an
// extinction), so it steps with them and stands while a boil stands. A pixel's own line keys what it crosses of them by
// its haze; the rays of a view a vessel bends cross them elsewhere, so such a pixel keys them all (a water bath's first
// bubbles under a tube stood in it: the tube's pixels over the bath's liquid went on at the step before)
// (Stage 1887) And what its liquid holds up (a vessel's MORE's x, its haze a centimetre; drawn as it was until it moves visibly,
// optics_compose): a pixel over the liquid's own surface, whose rays go down through it, has none on its own line, and showed
// a thinning powder as it was until the last grain of it was gone, and then clear at once
float bubbles_told(int body) {
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 b = scene_vec(at + 6);
	vec4 plume = scene_vec(at + 8);
	return (scene_vec(at + 1).x < 0.5 && scene_vec(at + 2).x > 0.0 ? 0.19 + 0.011 * log(scene_vec(at + 2).x) : 0.0) + (b.x > 0.0 ? 0.1 + 0.01 * log(b.x) : 0.0) + (b.w > 0.0 ? 0.07 + 0.007 * log(b.w) : 0.0) + 0.13 * b.y + 0.0011 * b.z +
			(plume.x > 0.0 ? 0.05 + 0.005 * log(plume.x) : 0.0) + 0.00029 * plume.y + 0.00017 * plume.z + 0.0023 * plume.w;
}

float bubbles_at(int body, float x, float y, float chord_cm) {
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 b = scene_vec(at + 6);
	vec4 plume = scene_vec(at + 8);
	if (b.x <= 0.0 && b.w <= 0.0 && plume.x <= 0.0) {
		return 0.0;
	}
	vec4 rect = scene_vec(at);
	vec4 form = scene_vec(at + 1);
	if (form.x > 0.5 || flipped(body)) {
		return 0.0;
	}
	float z = (rect.y + rect.w - scene_vec(at + 5).z / form.y - y) * form.y;
	if (z < 0.0) {
		return 0.0;
	}
	float steam = b.y > 0.0 && z < b.y ? b.x * pow(1.0 - z / b.y, b.z) : 0.0;
	float column = 0.0;
	if (plume.x > 0.0 && z >= plume.w) {
		float dx = x - plume.y;
		float half_cm = sqrt(max(plume.z * plume.z - dx * dx, 0.0)) * form.y;
		column = half_cm > 0.0 ? plume.x * min(2.0 * half_cm / max(chord_cm, 2.0 * half_cm), 1.0) : 0.0;
	}
	return steam + b.w + column;
}

// (Stage 316, GAME_SPEC §6 A settling suspension) its vessel's held-up solids at row y, a share of their mean (MORE's
// x): read by height where they are drawn so (FLOCS_DRAWN's w; HELD_SAMPLES from its floor to its level, each a
// sample's mean, between their middles linearly), 1 where they are mixed through
float held_at(int at, float y) {
	float per_row = scene_vec(at + FLOCS_DRAWN).w; // (its samples a row, from its floor up to its level: the scene's)
	if (!(per_row > 0.0)) {
		return 1.0;
	}
	int base = set_of((at - HEADER_VECS) / BODY_VECS) * ROWS_PER_SET * ROW + BANDS_ROW * ROW + HELD_AT;
	float floor_row = row_value(base - 1); // (Stage 568: where they stand from, whatever its level does; 0: up to its level)
	float h = clamp(floor_row != 0.0 ? (floor_row - y) * per_row - 0.5 : float(HELD_SAMPLES) - 0.5 - (y - scene_vec(at + 1).z) * per_row, 0.0, float(HELD_SAMPLES - 1));
	int j = min(int(h), HELD_SAMPLES - 2);
	return mix(row_value(base + j), row_value(base + j + 1), h - float(j));
}
// its flocs' extinction a centimetre at a height where `held` is held_at's there, in the mean: its held-up solids',
// where they are drawn as flocs (FLOCS_DRAWN's x); 0 where they are not. (Each caller reads held_at once and gives it:
// a call of held_at in here was written out in every copy of bubbles_seen, 52 in the screen's pass)
float flocs_at(int body, float held) {
	int at = HEADER_VECS + body * BODY_VECS;
	return scene_vec(at + FLOCS_DRAWN).x > 0.0 ? scene_vec(at + 2).x * held : 0.0;
}
// what is drawn moving in it, in the mean: its bubbles and its flocs
float animated_at(int body, float x, float y, float chord_cm, float held) {
	return bubbles_at(body, x, y, chord_cm) + flocs_at(body, held);
}

// ---- Bubbles as a texture (GAME_SPEC §11, Stage 233)
// The animation's phase: the lab's simulated seconds at the frame's clock, wrapped at BUBBLE_PERIOD_S (a frame's own
// setting, never state); negative, nothing is animated and every bubble is the haze it was (Stage 45).
OPTICS_THREAD float bubble_phase = -1.0;
// (Stage 314) the simulated seconds the frame stands for, up to its phase (what a flame's field is averaged over)
OPTICS_THREAD float bubble_span = 0.0;
#define OPTICS_SPAN 1 // (the host sets it where its source has it: make pass-ab's base may not)
// A lattice fixed in the vessel: lanes BUBBLE_LANE_CM wide across it from its axis, and on each slots of birth time
// BUBBLE_SLOT_S long, each with up to BUBBLE_EACH bubbles. Nothing in it depends on what the state gives: a rate, a
// size or a rise enters only the closed form below, so a smooth change of it is a smooth change of the picture.
const float BUBBLE_PERIOD_S = 64.0;
const float BUBBLE_SLOT_S = 0.0078125; // 1/128 s: BUBBLE_SLOTS of them a period
const int BUBBLE_SLOTS = 8192;
const float BUBBLE_LANE_CM = 0.5;
const int BUBBLE_EACH = 6;
// (Stage 316) flocs fall slowly: their lattice's clock runs FLOC_SLOW times slower (its slots that much longer), so a
// pixel's window holds every floc that reaches it down to a fiftieth of a mm/s; it is drawn twice, half a period apart,
// each faded out where its clock wraps with the phase (their sum's mean one, and no jump)
const float FLOC_SLOW = 256.0;
const int BUBBLE_WINDOW = 24; // slots a pixel reads, at most (a bubble that rises slower than its own size and a
// pixel's in this many slots, under some 2 cm/s, is drawn from the nearest of them: none of the model's do)
const float BUBBLE_EASE = 0.1; // a bubble grows from nothing as its slot's share rises this much of itself past its hash

// the numbers a lattice's slot and its bubbles are drawn from, the same on any machine (Wellons' lowbias32, each
// input folded in after the last is mixed: a sum mixed once left the lowest hashes, which say which bubbles a sparse
// source has, 2 to 3 % too few). A slot's number is mixed once for its source, its slot and its lane; a bubble's from
// it, its hash h (whether it is there, and its size) a mix of it, its birth within the slot and its place across the
// lane the two halves of one more (16 bits each: a 65536th of a slot or a lane). (Three numbers of four mixes each a
// bubble made the texture cost the boiling frame 15 ms on the GPU.)
uint bubble_mix(uint x) {
	x = x ^ (x >> 16u);
	x = x * 2146121005u;
	x = x ^ (x >> 15u);
	x = x * 2221713035u;
	x = x ^ (x >> 16u);
	return x;
}
uint bubble_slot_hash(int lane, int slot, int seed) {
	uint h = bubble_mix(uint(seed) + 4111u);
	h = bubble_mix(h + uint(slot));
	return bubble_mix(h + uint(lane + 1048576));
}

// A slot's j-th bubble, its hash h, is there where the slot's share P (its births on average) is over j + h, the share
// it comes at; its size clamp((P - j - h) / (EASE (j + h)), 0, 1) times its radius: as a rate rises past where a
// bubble comes it grows from nothing over a tenth of that rate, and as it falls shrinks to nothing; a rare bubble is
// whole. (Eased by a fixed share, the last bubbles of a falling rate were tiny and, the mean held, as dark as whole
// ones; eased by a share of what the slot's j-th holds, a bubble came whole as the rate passed j.)
float bubble_size(float per_slot, int j, float h) {
	float comes = float(j) + h;
	return comes > 0.0 ? clamp((per_slot - comes) / (BUBBLE_EASE * comes), 0.0, 1.0) : 1.0;
}
// Its squared size on average over its hash: with H = j + h, whole for H under P / (1 + EASE), then
// ((P / H - 1) / EASE)^2 up to P, whose integral is (-P^2 / H - 2 P ln H + H) / EASE^2
float bubble_ramp(float p, float h) {
	return -p * p / h - 2.0 * p * log(h) + h;
}
float bubble_share(float per_slot, int j) {
	float lo = float(j);
	float hi = lo + 1.0;
	float whole = per_slot / (1.0 + BUBBLE_EASE);
	float share = max(min(whole, hi) - lo, 0.0);
	float a = max(whole, lo);
	float b = min(per_slot, hi);
	if (b > a && a > 0.0) {
		share = share + (bubble_ramp(per_slot, b) - bubble_ramp(per_slot, a)) / (BUBBLE_EASE * BUBBLE_EASE);
	}
	return share;
}

// The weight a source's bubbles put on its mean extinction at a point (its mean over the lanes and the phase is one,
// so the mean is the state's): x_cm across from the source's axis, z_cm over where they are born, t the phase; n the
// bubbles a cubic cm where they are born, chord_cm the liquid the line of sight crosses (a lane's births are those of
// the floor under it: n u times its width times the chord), r0 their radius there, u their rise (cm/s); a bubble is
// gone end_cm up, its radius falling to there as (1 - z / end)^(shrink / 2) (the steam's extinction's profile at a
// constant count); sigma a pixel's width (cm); section_cm the radius of the round section it lies in at this height
// (0: a chord the same across, a prism's); seed a source's own lattice.
// Each bubble is drawn at its true size, as a pixel of width sigma sees it: (3 r^2 / p^2)(1 - d^2 / p^2)^2 within
// p^2 = r^2 + sigma^2, whose integral is pi r^2 whatever sigma is. What a slot holds past BUBBLE_EACH is spread evenly.
// In a round section the bubbles are spread through its volume: a bubble is there by the section's chord at its own
// place across, 2 sqrt(R^2 - x^2), and chord_cm is not read. So a round vessel shows more in its middle than at its
// sides, and a bubble is the same bubble from every pixel and every ray that asks of its place, whatever stretch of the
// line of sight it asks for (a refracting body's own rays ask by their parts' chords).
float bubble_weight(float x_cm, float z_cm, float t, float n, float chord_cm, float r0, float u, float end_cm, float shrink, float sigma, float section_cm, int seed) {
	float section2 = section_cm * section_cm;
	if (section_cm > 0.0) {
		chord_cm = 2.0 * sqrt(max(section2 - x_cm * x_cm, 0.0));
	}
	if (!(n > 0.0) || !(r0 > 0.0) || !(u > 0.0) || !(chord_cm > 0.0) || z_cm < 0.0 || z_cm >= end_cm) {
		return 1.0;
	}
	float per_slot = n * u * BUBBLE_LANE_CM * chord_cm * BUBBLE_SLOT_S;
	float per_most = section_cm > 0.0 ? n * u * BUBBLE_LANE_CM * 2.0 * section_cm * BUBBLE_SLOT_S : per_slot; // (at the section's middle)
	float rz = r0 * pow(max(1.0 - z_cm / end_cm, 0.0), 0.5 * shrink);
	float density = 3.14159265358979 * rz * rz / (BUBBLE_LANE_CM * u * BUBBLE_SLOT_S); // pi r^2 a bubble of a slot
	float expected = 0.0;
	for (int j = 0; j < BUBBLE_EACH; ++j) {
		if (per_slot <= float(j)) {
			break; // (Stage 537: nought from here on, its logarithms not taken)
		}
		expected = expected + bubble_share(per_slot, j);
	}
	expected = expected * density;
	float spread = max(per_slot - float(BUBBLE_EACH), 0.0) * density;
	if (!(expected + spread > 0.0)) {
		return 1.0;
	}
	float blur = min(sigma, 0.35 * BUBBLE_LANE_CM);
	float blur2 = blur * blur;
	float reach = sqrt(r0 * r0 + blur2);
	int lane = int(floor(x_cm / BUBBLE_LANE_CM));
	float last = floor((t - max(z_cm - reach, 0.0) / u) / BUBBLE_SLOT_S);
	float first = max(floor((t - (z_cm + reach) / u) / BUBBLE_SLOT_S), last - float(BUBBLE_WINDOW - 1));
	float sum = 0.0;
	for (int i = lane - 1; i <= lane + 1; ++i) {
		// (Stage 537) a lane beside whose nearest edge lies past a bubble's reach has none that reach here: seen close, a
		// pixel's width small, most (a hair more than the reach is left: the same sum, to the bit)
		if (i != lane && abs(x_cm - float(max(i, lane)) * BUBBLE_LANE_CM) > 1.001 * reach) {
			continue;
		}
		for (int k = 0; k < BUBBLE_WINDOW; ++k) {
			float slot = first + float(k);
			if (slot > last) {
				break;
			}
			int wrapped = int(slot - floor(slot / float(BUBBLE_SLOTS)) * float(BUBBLE_SLOTS));
			uint base = bubble_slot_hash(i, wrapped, seed);
			for (int j = 0; j < BUBBLE_EACH; ++j) {
				if (per_most <= float(j)) {
					break;
				}
				uint hj = bubble_mix(base + uint(j));
				uint where = bubble_mix(hj ^ 2654435769u);
				float xb = (float(i) + float(where & 65535u) / 65536.0) * BUBBLE_LANE_CM;
				float per_own = section_cm > 0.0 ? n * u * BUBBLE_LANE_CM * 2.0 * sqrt(max(section2 - xb * xb, 0.0)) * BUBBLE_SLOT_S : per_slot;
				float s = bubble_size(per_own, j, float(hj >> 8u) / 16777216.0);
				if (s <= 0.0) {
					continue;
				}
				float zb = u * (t - (slot + float(where >> 16u) / 65536.0) * BUBBLE_SLOT_S);
				if (zb < 0.0 || zb >= end_cm) {
					continue;
				}
				float r = s * r0 * pow(max(1.0 - zb / end_cm, 0.0), 0.5 * shrink);
				float dx = x_cm - xb;
				float dz = z_cm - zb;
				float p2 = r * r + blur2;
				float d2 = dx * dx + dz * dz;
				if (d2 < p2 && p2 > 0.0) {
					float f = 1.0 - d2 / p2;
					sum = sum + 3.0 * r * r / p2 * f * f;
				}
			}
		}
	}
	return (sum + spread) / (expected + spread);
}

// Its bubbles' extinction a centimetre as drawn at the frame's phase: each source's mean (bubbles_at) times its
// weight; at no phase, the mean. A pixel asks the same point again and again a frame, each band and each part of its
// rays, by three chords in turn (its layer's depth, its rays' longest, their own): the last four asked are kept (one
// kept missed nearly every time, and the boiling frame cost 15 ms more on the GPU).
OPTICS_THREAD vec4 seen_asked0 = vec4(-1.0);
OPTICS_THREAD vec4 seen_asked1 = vec4(-1.0);
OPTICS_THREAD vec4 seen_asked2 = vec4(-1.0);
OPTICS_THREAD vec4 seen_asked3 = vec4(-1.0);
OPTICS_THREAD vec4 seen_values = vec4(0.0);
OPTICS_THREAD int seen_next = 0;
OPTICS_THREAD float seen_phase = -1.0;
void bubbles_forget() {
	seen_asked0 = vec4(-1.0);
	seen_asked1 = vec4(-1.0);
	seen_asked2 = vec4(-1.0);
	seen_asked3 = vec4(-1.0);
	seen_next = 0;
	seen_phase = -1.0;
}
// (Stage 233, GAME_SPEC §12.2 "Bubbles cached as two colours") A pixel is stepped in the mean scene; while it is, the
// bubbly body its light passes is noted, and where (tap_*). Its fixed estimate is then read once more with that body's
// bubbles at force_w times their mean (none: 0): what it shows at any phase is a straight line between the two.
OPTICS_THREAD bool tap_on = false;
OPTICS_THREAD int tap_body = -1;
OPTICS_THREAD bool tap_many = false; // (two bubbly bodies: no line holds both)
OPTICS_THREAD vec4 tap_sum = vec4(0.0); // x, y, x^2 + y^2, chord: summed over what was asked
OPTICS_THREAD float tap_count = 0.0;
OPTICS_THREAD int force_body = -1;
OPTICS_THREAD float force_w = 1.0;
OPTICS_THREAD float bubble_sigma = -1.0; // (the texture's blur at a tap, cm; -1: the pixel's width)
void tap_reset() {
	tap_body = -1;
	tap_many = false;
	tap_sum = vec4(0.0);
	tap_count = 0.0;
}
void tap_note(int body, float x, float y, float chord_cm) {
	if (tap_body < 0) {
		tap_body = body;
	} else if (tap_body != body) {
		tap_many = true;
		return;
	}
	tap_sum = tap_sum + vec4(x, y, x * x + y * y, chord_cm);
	tap_count = tap_count + 1.0;
}
// (Stage 314, GAME_SPEC §12.5 "A flame moves") A flame's light is a layer of the pixel's path, read as the path is
// made: the moving flame (its first body) a layer glows with, -1 none
int flame_of_layer(Layer l) {
	int at = HEADER_VECS + body_of(l.body) * BODY_VECS;
	if (!(l.glowing > 0.0 || l.haze > 0.0 || l.gas_cm > 0.0) || scene_vec(at + 1).x < 4.5 || scene_vec(at + 2).y < 2.5) {
		return -1;
	}
	vec4 cycle = scene_vec(at + FLAME_CYCLE);
	return cycle.y > 0.0 ? int(cycle.x + 0.5) : -1;
}
// the pixel's: -1 none, -2 more than one
int flame_in(Path q) {
	int found = -1;
	for (int k = 0; k < 4; k++) {
		if (k >= q.layers) {
			break;
		}
		int f = flame_of_layer(k == 0 ? q.l0 : k == 1 ? q.l1 : k == 2 ? q.l2 : q.l3);
		if (f >= 0) {
			found = found >= 0 && found != f ? -2 : found == -2 ? -2 : f;
		}
	}
	return found;
}
// its path with that flame dark: the second of its two colours
Layer flame_dark(Layer l, int flame) {
	if (flame_of_layer(l) == flame) {
		l.glowing = 0.0;
		l.haze = 0.0; // (Stage 369: a cloud's)
		l.gas_cm = 0.0; // (Stage 382: a coloured gas's)
		l.wall = 0.0; // (Stage 648: a flame's parts')
	}
	return l;
}
// (Stage 491) its layers alone: one past its count is not set (on the CPU, what the stack held: a body past the table)
Path path_without(Path q, int flame) {
	if (q.layers > 0) {
		q.l0 = flame_dark(q.l0, flame);
	}
	if (q.layers > 1) {
		q.l1 = flame_dark(q.l1, flame);
	}
	if (q.layers > 2) {
		q.l2 = flame_dark(q.l2, flame);
	}
	if (q.layers > 3) {
		q.l3 = flame_dark(q.l3, flame);
	}
	return q;
}

float bubbles_seen(int body, float x, float y, float chord_cm, float held) {
	// (Stage 316) its flocs' mean at y (`held`: held_at's there), read once: the mean's and the lattice's
	float floc_mean = flocs_at(body, held);
	if (body == force_body || bubble_phase < 0.0) {
		// (Stage 436) a forced body's and a frame's with no phase by one call (written out once where this is inlined)
		float mean = bubbles_at(body, x, y, chord_cm);
		if (body == force_body) {
			return mean * force_w;
		}
		mean = mean + floc_mean;
		if (tap_on && mean > 0.0) {
			tap_note(body, x, y, chord_cm);
		}
		return mean;
	}
	if (seen_phase != bubble_phase) {
		bubbles_forget();
		seen_phase = bubble_phase;
	}
	vec4 asked = vec4(float(body), x, y, chord_cm);
	if (seen_asked0 == asked) {
		return seen_values.x;
	}
	if (seen_asked1 == asked) {
		return seen_values.y;
	}
	if (seen_asked2 == asked) {
		return seen_values.z;
	}
	if (seen_asked3 == asked) {
		return seen_values.w;
	}
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 b = scene_vec(at + 6);
	vec4 plume = scene_vec(at + 8);
	vec4 flocs = scene_vec(at + FLOCS_DRAWN);
	float value = 0.0;
	if ((b.x > 0.0 || b.w > 0.0 || plume.x > 0.0 || flocs.x > 0.0) && !(scene_vec(at + 1).x > 0.5) && !flipped(body)) {
		vec4 rect = scene_vec(at);
		vec4 form = scene_vec(at + 1);
		vec4 steam_drawn = scene_vec(at + 9);
		vec4 gas_drawn = scene_vec(at + 10);
		float z = (rect.y + rect.w - scene_vec(at + 5).z / form.y - y) * form.y;
		float x_cm = (x - (rect.x + rect.z * 0.5)) * form.y;
		float sigma = bubble_sigma >= 0.0 ? bubble_sigma : form.y;
		float section = rect.z * 0.5 * form.y; // (a cylinder's: its section the same at every height)
		// its three sources (steam's, a gas's through the liquid, an electrode's plume), each its own lattice, and (Stage
		// 316) its flocs', twice, by one call of the weight (the GPU writes a call out where it is made: one copy where
		// there were five)
		for (int source = 0; source < 5; source++) {
			if (z < 0.0 && source < 3) {
				continue; // (under its floor no bubble is born; (Stage 316) its flocs' mean reaches its floor, and there
				// they are their mean: their lattice's weight one past their fall's end)
			}
			float amount = 0.0;
			float across = x_cm;
			float up = z;
			float number = gas_drawn.x;
			float chord = chord_cm;
			float end_cm = 1.0e6;
			float shrink = 0.0;
			float own_section = section;
			float t = bubble_phase;
			vec2 size_rise = source == 0 ? vec2(steam_drawn.y, steam_drawn.z) : vec2(gas_drawn.y, gas_drawn.z);
			if (source >= 3) {
				// (Stage 316) its flocs: born at its surface, falling at their speed through its depth, drawn under its
				// solids' front; on a clock FLOC_SLOW times slower, each copy faded out where its clock wraps
				if (!(flocs.x > 0.0)) {
					break;
				}
				float shifted = source == 3 ? bubble_phase : bubble_phase + 0.5 * BUBBLE_PERIOD_S;
				shifted = shifted >= BUBBLE_PERIOD_S ? shifted - BUBBLE_PERIOD_S : shifted;
				float fade = 1.0 - abs(shifted - 0.5 * BUBBLE_PERIOD_S) / (0.5 * BUBBLE_PERIOD_S);
				amount = floc_mean * fade;
				if (!(amount > 0.0)) {
					continue;
				}
				up = flocs.z < 0.0 ? z : (y - form.z) * form.y; // (Stage 560: a lighter liquid's drops rise, born at its floor)
				end_cm = (rect.y + rect.w - scene_vec(at + 5).z / form.y - form.z) * form.y;
				number = flocs.x;
				t = shifted / FLOC_SLOW;
				size_rise = vec2(flocs.y, abs(flocs.z) * FLOC_SLOW);
			} else if (source == 0) {
				if (!(b.y > 0.0 && z < b.y && b.x > 0.0)) {
					continue;
				}
				amount = b.x * pow(1.0 - z / b.y, b.z);
				number = steam_drawn.x;
				end_cm = b.y;
				shrink = b.z;
			} else if (source == 1) {
				if (!(b.w > 0.0)) {
					continue;
				}
				amount = b.w;
			} else {
				if (!(plume.x > 0.0 && z >= plume.w)) {
					continue;
				}
				float dx = x - plume.y;
				float half_cm = sqrt(max(plume.z * plume.z - dx * dx, 0.0)) * form.y;
				if (!(half_cm > 0.0)) {
					continue;
				}
				amount = plume.x * min(2.0 * half_cm / max(chord_cm, 2.0 * half_cm), 1.0);
				across = dx * form.y;
				up = z - plume.w;
				number = gas_drawn.w;
				chord = 2.0 * half_cm;
				own_section = plume.z * form.y;
			}
			value = value + amount * bubble_weight(across, up, t, number, chord, size_rise.x, size_rise.y, end_cm, shrink, sigma, own_section, source);
		}
	}
	if (seen_next == 0) {
		seen_asked0 = asked;
		seen_values.x = value;
	} else if (seen_next == 1) {
		seen_asked1 = asked;
		seen_values.y = value;
	} else if (seen_next == 2) {
		seen_asked2 = asked;
		seen_values.z = value;
	} else {
		seen_asked3 = asked;
		seen_values.w = value;
	}
	seen_next = (seen_next + 1) % 4;
	return value;
}

// (Stage 233) a layer's haze as drawn: its key's (path_of's, the mean) with its bubbles' weight at the frame's phase
// (or as forced, or noted: bubbles_seen)
float haze_seen(Layer l, float x, float y) {
	if (l.haze <= 0.0 || l.depth_cm <= 0.0) {
		return l.haze;
	}
	int body = body_of(l.body);
	if (bubble_phase < 0.0 && body != force_body && !tap_on) {
		return l.haze;
	}
	float held = held_at(HEADER_VECS + body * BODY_VECS, y);
	float extra = bubbles_seen(body, x, y, l.depth_cm, held) - animated_at(body, x, y, l.depth_cm, held);
	if (extra == 0.0) {
		return l.haze; // (the mean's, to the bit: 1 - (1 - h) is not h in floating point, and a kept beam is held to the bit, O12)
	}
	return clamp(1.0 - (1.0 - l.haze) * exp(-extra * l.depth_cm), 0.0, 1.0);
}

// (Stage 490, GAME_SPEC §12 A bed seen through) the optical depth of a vessel's bed of grains seen through along the line
// of sight at (x, y): its transport scattering a centimetre under its liquid's level and over it (MORE's y, as
// optics_scene's bed_code packs them: 1 + wet + 4096 dry, each from 1e-4 a cm in steps of 0.0035 in its log, 4000
// opaque; 0: a sediment, as before) along its chord through what lies (Stage 473: level to MORE's w over its floor, a cone
// on it, MORE's z its foot's radius and FORM's w its top, pixels; a sludge's foot past any vessel: level) within the vessel's
// (`bent`: a traced ray's, met under its floor: bent up through its base into the bed's foot, as it ended in an opaque
// bed there; read at its floor)
float bed_depth(int body, float x, float y, bool bent) {
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 more = scene_vec(at + 2);
	if (!(more.y > 0.0)) {
		return 0.0;
	}
	vec4 rect = scene_vec(at);
	vec4 form = scene_vec(at + 1);
	float up = rect.y + rect.w - scene_vec(at + 5).z / form.y - y; // (over its floor, pixels)
	if (bent) {
		up = max(up, 0.0);
	}
	if (form.x > 0.5 || !(form.w > 0.0) || up < 0.0 || up > form.w) {
		return 0.0;
	}
	float radius = rect.z * 0.5;
	float from_axis = x - (rect.x + radius);
	float heap = up < more.w ? radius : more.z * (1.0 - (up - more.w) / max(form.w - more.w, 0.001));
	float half_chord = sqrt(max(min(radius * radius, heap * heap) - from_axis * from_axis, 0.0));
	float dry = floor((more.y - 1.0) / 4096.0);
	float code = y > form.z ? more.y - 1.0 - 4096.0 * dry : dry; // (under its liquid's surface, or over it)
	float per_cm = code > 3999.5 ? 1.0e4 : 1.0e-4 * exp((code - 1.0) * 0.0035);
	return per_cm * 2.0 * half_chord * form.y;
}

// the share of a body's haze at height y that is bubbles, which turn the room's light back white, rather than its
// stirred-up solids, which turn it back in their colour (Stage 490: and its bed seen through, its solids too)
float white_at(int body, float x, float y, float chord_cm) {
	int at = HEADER_VECS + body * BODY_VECS;
	float held = held_at(at, y);
	float solids = scene_vec(at + 2).x * held;
	// (Stage 316: where its flocs are drawn, its bubbles' share in the mean: what is drawn holds both)
	float bubbles = scene_vec(at + FLOCS_DRAWN).x > 0.0 ? bubbles_at(body, x, y, chord_cm) : bubbles_seen(body, x, y, chord_cm, held);
	float bed = bed_depth(body, x, y, false);
	if (bed > 0.0) {
		float c = max(chord_cm, 0.0);
		return bubbles * c > 0.0 ? bubbles * c / ((solids + bubbles) * c + bed) : 0.0;
	}
	return solids + bubbles > 0.0 ? bubbles / (solids + bubbles) : 0.0;
}

// ---- a coat drawn as a texture (GAME_SPEC §11 "Deposits", "Drawn as drops"; Stage 441, lab/coat.hpp)
//
// Dew's drops and frost's crystals on a vessel's glass, made at each place read from its block (coat::block: its kind,
// how it is placed, each ring's band of the face and what lies there). A place on the screen is taken back to the
// vessel's frame (cm over its foot, across from its axis), then onto its face: round its arc by s (cm along the face at
// that height) and up it by y. Drops and crystals sit at sites of a lattice in (s, y), each a disc or a crystal in the
// face's own measure there (along it, and up it by its slope), so a drop on a curved or a sloping face is seen as an
// ellipse turned as the face is there. Nothing in it depends on the frame's time: a coat changes as the lab's state does.
const float COAT_JITTER = 0.08; // (lab/coat.hpp DROP_JITTER: a drop's growth, its own)
const float COAT_ORDER = 0.04; // (DROP_ORDER: two drops' overlap passes from one to the other over this share of a radius)
const float COAT_FADE = 0.5; // (DROP_FADE: a loser gone after this share of its octave)
const float COAT_EDGE_STOP = 0.3; // (DROP_EDGE_STOP, DROP_EDGE_WIDTH: a drop's rim's white)
const float COAT_EDGE_WIDTH = 0.2;
const float FROST_BASE = 0.00688; // (lab/coat.hpp FROST_BASE_CM, FROST_ARM_SHARE, FROST_HALF_SHARE, FROST_AREA, FROST_GAIN,
const float FROST_ARM_SHARE = 0.5; // FROST_TILT: frost's crystals, from its layer's thickness)
const float FROST_HALF_SHARE = 0.0667;
const float FROST_AREA = 1.52;
const float FROST_GAIN = 2.0;
const float FROST_TILT = 0.15;
const int COAT_DIGITS = 10; // how many octaves under its own a site is placed by (the rest its last cell's middle)
const int COAT_RINGS_MOST = 32;
const float COAT_S0 = 64.0; // (s from here, cm: every lattice index positive)

struct CoatSeen {
	float cover; // its share of the place covered
	float stopped; // and of the light behind it stopped (turned back white)
	float tx; // how it turns a ray through it, across and down the screen (radians)
	float ty;
};

CoatSeen coat_none() {
	CoatSeen o;
	o.cover = 0.0;
	o.stopped = 0.0;
	o.tx = 0.0;
	o.ty = 0.0;
	return o;
}

// a lattice's number for a cell at an octave, the same on any machine (bubble_mix's)
uint coat_hash(int seed, int level, int i, int j) {
	uint h = bubble_mix(uint(seed) + 7919u);
	h = bubble_mix(h + uint(level + 4096));
	h = bubble_mix(h + uint(i));
	return bubble_mix(h + uint(j));
}
float coat_unit(uint h) {
	return float(h >> 8u) / 16777216.0;
}

// The face at height y (cm): its radius and its slope there (dr/dy), and what lies on it: each ring's at its middle,
// linear between the middles (a smooth change up the face). r < 0: no ring there.
struct CoatFace {
	float r;
	float slope;
	float size;
	float covered;
	float stop;
};
CoatFace coat_face(int start, float y) {
	CoatFace f;
	f.r = -1.0;
	f.slope = 0.0;
	f.size = 0.0;
	f.covered = 0.0;
	f.stop = 0.0;
	int n = int(image_vec(start).y + 0.5);
	int k = -1;
	for (int i = 0; i < COAT_RINGS_MOST; i++) {
		if (i >= n) {
			break;
		}
		vec4 band = image_vec(start + 4 + 2 * i);
		if (y >= band.x && y <= band.y) {
			k = i;
			break;
		}
	}
	if (k < 0) {
		return f;
	}
	vec4 band = image_vec(start + 4 + 2 * k);
	float tall = max(band.y - band.x, 1.0e-6);
	f.r = band.z + (y - band.x) / tall * (band.w - band.z);
	f.slope = (band.w - band.z) / tall;
	vec4 own = image_vec(start + 5 + 2 * k);
	float mid = 0.5 * (band.x + band.y);
	int other = y < mid ? k - 1 : k + 1;
	float w = 0.0;
	vec4 near = own;
	if (other >= 0 && other < n) {
		vec4 ob = image_vec(start + 4 + 2 * other);
		near = image_vec(start + 5 + 2 * other);
		float om = 0.5 * (ob.x + ob.y);
		w = abs(om - mid) > 1.0e-6 ? clamp((y - mid) / (om - mid), 0.0, 1.0) : 0.0;
	}
	f.size = own.x + w * (near.x - own.x);
	f.covered = own.y + w * (near.y - own.y);
	f.stop = own.z + w * (near.z - own.z);
	return f;
}

// a place of the screen in the vessel's frame: across from its axis and up from its foot, cm
vec2 coat_local(int start, vec2 p) {
	vec4 put = image_vec(start + 1);
	vec4 turn = image_vec(start + 2);
	float dx = p.x - turn.x;
	float dy = p.y - turn.y;
	float ux = turn.x + turn.z * dx + turn.w * dy;
	float uy = turn.y - turn.w * dx + turn.z * dy;
	return vec2((ux - put.x) / put.z, (put.y - uy) / put.z);
}

// a turn of a ray in the vessel's frame (across, up) as the screen has it (across, down)
vec2 coat_on_screen(int start, float vx, float vy) {
	vec4 turn = image_vec(start + 2);
	return vec2(turn.z * vx + turn.w * vy, turn.w * vx - turn.z * vy);
}

// The site of a cell of the dew's lattice at an octave (cells `size` cm): its place (s, y), from its digits: at each
// octave under its own, the child its hash chooses, COAT_DIGITS of them, then the last one's middle. A cell's site is
// so the site of the child its own hash chooses: the four of an octave's cells hold the next one's site (the winner)
vec2 coat_site(int seed, int level, int i, int j, float size) {
	float s = float(i) * size;
	float y = float(j) * size;
	int ci = i;
	int cj = j;
	float cell = size;
	for (int d = 0; d < COAT_DIGITS; d++) {
		uint h = coat_hash(seed, level - d, ci, cj);
		int oi = int(h & 1u);
		int oj = int((h >> 1u) & 1u);
		cell = cell * 0.5;
		s = s + float(oi) * cell;
		y = y + float(oj) * cell;
		ci = 2 * ci + oi;
		cj = 2 * cj + oj;
	}
	return vec2(s + 0.5 * cell, y + 0.5 * cell);
}

// a drop's growth, its own (1 +- COAT_JITTER / 2): its cell's at an octave
float coat_growth(int seed, int level, int i, int j) {
	return 1.0 + COAT_JITTER * (coat_unit(coat_hash(seed + 1, level, i, j)) - 0.5);
}

// How much of a light a drop's cap turns at its share rho of its radius out (radians), and whether it lets it through:
// the cap's normal there is turned asin(rho sin theta) from the glass's; light from behind leaves an outside drop through
// its cap (turned back wholly past the critical angle) and enters an inside one through it, then leaves the glass
vec2 coat_lens(float rho, float sin_theta, float n, bool outside) {
	float sin_tau = clamp(rho * sin_theta, 0.0, 1.0);
	float tau = asin(sin_tau);
	if (outside) {
		float leaves = n * sin_tau;
		return leaves >= 1.0 ? vec2(0.0, 1.0) : vec2(asin(leaves) - tau, 0.0);
	}
	return vec2(asin(clamp(n * sin(tau - asin(sin_tau / n)), -1.0, 1.0)), 0.0);
}

// three drops at a place, each (its share there, what it stops, its turn across, up), the first over the second over the
// third: what they cover, stop, and how they turn a ray
vec4 coat_over(vec4 a, vec4 b, vec4 c) {
	float wa = a.x;
	float wb = (1.0 - a.x) * b.x;
	float wc = (1.0 - a.x) * (1.0 - b.x) * c.x;
	return vec4(wa + wb + wc, wa * a.y + wb * b.y + wc * c.y, wa * a.z + wb * b.z + wc * c.z, wa * a.w + wb * b.w + wc * c.w);
}

// Dew at a place: its drops' cover, what they stop, how they turn a ray, each place's ramp `fine` pixels wide
CoatSeen coat_drops(int start, vec2 p, float fine) {
	CoatSeen o = coat_none();
	vec4 head = image_vec(start);
	vec4 put = image_vec(start + 1);
	vec4 optic = image_vec(start + 3);
	vec2 q = coat_local(start, p);
	if (q.y < put.w) {
		return o; // (under its liquid: the glass there is the liquid's)
	}
	CoatFace f = coat_face(start, q.y);
	if (!(f.r > 0.0) || !(f.size > 0.0) || !(f.covered > 0.0) || abs(q.x) >= f.r) {
		return o;
	}
	float eps = max(optic.w, 0.05);
	float px = put.z;
	float grown = sqrt(clamp(f.covered / eps, 0.0, 1.0)); // (a film's first drops the smaller)
	float big = f.size * grown;
	// its mean, as a fog of drops under a pixel is seen: what they cover, and what of that they stop
	float mean_cover = f.covered;
	float mean_stop = f.covered * f.stop;
	// as drops from a radius of half a pixel to two
	float w = clamp((big * px - 0.5) / 1.5, 0.0, 1.0);
	if (w <= 0.0) {
		o.cover = mean_cover;
		o.stopped = mean_stop;
		return o;
	}
	// the octave: cells KAPPA R wide, KAPPA = sqrt(pi / eps) (so many drops of R cover eps)
	float kappa = sqrt(3.14159265 / eps);
	float octave = log(kappa * f.size) / 0.69314718;
	float level_f = floor(octave);
	int level = int(level_f);
	float frac = octave - level_f;
	float cell = pow(2.0, level_f);
	float r_start = cell / kappa; // (its mean radius at the octave's start)
	float phi = asin(clamp(q.x / f.r, -1.0, 1.0));
	float stretch = sqrt(1.0 + f.slope * f.slope);
	float s = f.r * phi + COAT_S0;
	int ci = int(floor(s / cell));
	int cj = int(floor(max(q.y, 0.0) / cell));
	int seed = int(head.z + 0.5);
	bool outside = head.w > 0.0;
	// the three largest drops over the place: each larger drawn over the next. A winner at its octave's end is some 1.1 cells
	// across (cells KAPPA R, its radius twice R): the cells two away are read where one could reach the place
	float reach = 1.25 * f.size * (1.0 + 0.5 * COAT_JITTER) * grown;
	float s_in = s - float(ci) * cell;
	float y_in = max(q.y, 0.0) - float(cj) * cell;
	float r1 = 0.0;
	float c1 = 0.0;
	float s1 = 0.0;
	float x1 = 0.0;
	float y1 = 0.0;
	float r2 = 0.0;
	float c2 = 0.0;
	float s2 = 0.0;
	float x2 = 0.0;
	float y2 = 0.0;
	float r3 = 0.0;
	float c3 = 0.0;
	float s3 = 0.0;
	float x3 = 0.0;
	float y3 = 0.0;
	for (int dj = -2; dj <= 2; dj++) {
		for (int di = -2; di <= 2; di++) {
			int i = ci + di;
			int j = cj + dj;
			// (how far its cell is: past the reach of any drop, none read)
			float box_s = di < 0 ? s_in - float(di + 1) * cell : (di > 0 ? float(di) * cell - s_in : 0.0);
			float box_y = (dj < 0 ? y_in - float(dj + 1) * cell : (dj > 0 ? float(dj) * cell - y_in : 0.0)) * stretch;
			if (j < 0 || box_s * box_s + box_y * box_y >= reach * reach) {
				continue;
			}
			vec2 site = coat_site(seed, level, i, j, cell);
			int pi = i / 2;
			int pj = j / 2;
			uint ph = coat_hash(seed, level + 1, pi, pj);
			int wi = 2 * pi + int(ph & 1u);
			int wj = 2 * pj + int((ph >> 1u) & 1u);
			float g_own = coat_growth(seed, level, i, j);
			float g_up = coat_growth(seed, level + 1, pi, pj);
			float r = 0.0;
			if (i == wi && j == wj) {
				// the winner: on as its parent cell's (its growth toward that cell's over the octave)
				r = f.size * (g_own + frac * (g_up - g_own));
			} else {
				// a loser: it grows until it meets the winner (from the octave's start on), stops, and is covered as
				// the winner grows over it, gone by the octave's end
				vec2 win = coat_site(seed, level, wi, wj, cell);
				float g_win = coat_growth(seed, level, wi, wj);
				g_win = g_win + frac * (g_up - g_win);
				float ds_w = site.x - win.x;
				float dm_w = (site.y - win.y) * stretch;
				float meets = max(sqrt(ds_w * ds_w + dm_w * dm_w) / max(grown * (g_own + g_win), 1.0e-3), r_start);
				r = g_own * min(f.size, meets) * clamp((1.0 - frac) / (1.0 - COAT_FADE), 0.0, 1.0);
			}
			r = r * grown;
			if (put.w > 0.0) {
				r = min(r, max(site.y - put.w, 0.0) * stretch); // (none reaches under its liquid)
			}
			if (!(r > 0.0)) {
				continue;
			}
			// the face's radius at its site's height, its place round the arc (none round the far side)
			float rs = f.r + f.slope * (site.y - q.y);
			if (!(rs > 0.0)) {
				continue;
			}
			float phi_s = (site.x - COAT_S0) / rs;
			if (abs(phi_s) >= 1.5707963) {
				continue;
			}
			float ds = rs * (phi - phi_s);
			float dm = (q.y - site.y) * stretch;
			float dist = sqrt(ds * ds + dm * dm);
			float c = clamp((r - dist) * px / max(fine, 1.0e-3) + 0.5, 0.0, 1.0);
			if (c <= 0.0) {
				continue;
			}
			float rho = min(dist / r, 1.0);
			vec2 lens = coat_lens(rho, optic.z, optic.x, outside);
			float e = clamp((rho - (1.0 - COAT_EDGE_WIDTH)) / COAT_EDGE_WIDTH, 0.0, 1.0);
			float stop = max(lens.y, COAT_EDGE_STOP * e * e * (3.0 - 2.0 * e));
			// toward its middle as seen: the place less its middle, over its own distance on the face
			float k = -lens.x / max(dist, 1.0e-6);
			float vx = k * (q.x - rs * sin(phi_s));
			float vy = k * (q.y - site.y);
			if (r > r1) {
				r3 = r2;
				c3 = c2;
				s3 = s2;
				x3 = x2;
				y3 = y2;
				r2 = r1;
				c2 = c1;
				s2 = s1;
				x2 = x1;
				y2 = y1;
				r1 = r;
				c1 = c;
				s1 = stop;
				x1 = vx;
				y1 = vy;
			} else if (r > r2) {
				r3 = r2;
				c3 = c2;
				s3 = s2;
				x3 = x2;
				y3 = y2;
				r2 = r;
				c2 = c;
				s2 = stop;
				x2 = vx;
				y2 = vy;
			} else if (r > r3) {
				r3 = r;
				c3 = c;
				s3 = stop;
				x3 = vx;
				y3 = vy;
			}
		}
	}
	// (the three largest, each over the next: a place two larger drops' edges graze keeps the one it lies in). Which is
	// over which goes softly, over COAT_ORDER of a radius: each pair's order a share, each of the six orders of the three
	// weighed by its pairs' shares, so drops whose radii pass trade their overlap without a snap, whichever pass
	vec4 d1 = vec4(c1, s1, x1, y1);
	vec4 d2 = vec4(c2, s2, x2, y2);
	vec4 d3 = vec4(c3, s3, x3, y3);
	float p12 = clamp(0.5 + (r1 - r2) / (COAT_ORDER * max(r1 + r2, 1.0e-9)), 0.0, 1.0);
	float p13 = clamp(0.5 + (r1 - r3) / (COAT_ORDER * max(r1 + r3, 1.0e-9)), 0.0, 1.0);
	float p23 = clamp(0.5 + (r2 - r3) / (COAT_ORDER * max(r2 + r3, 1.0e-9)), 0.0, 1.0);
	float w123 = p12 * p13 * p23;
	float w132 = p12 * p13 * (1.0 - p23);
	float w213 = (1.0 - p12) * p13 * p23;
	float w231 = (1.0 - p12) * (1.0 - p13) * p23;
	float w312 = p12 * (1.0 - p13) * (1.0 - p23);
	float w321 = (1.0 - p12) * (1.0 - p13) * (1.0 - p23);
	float orders = max(w123 + w132 + w213 + w231 + w312 + w321, 1.0e-9);
	vec4 seen = (coat_over(d1, d2, d3) * w123 + coat_over(d1, d3, d2) * w132 + coat_over(d2, d1, d3) * w213 + coat_over(d2, d3, d1) * w231 +
						coat_over(d3, d1, d2) * w312 + coat_over(d3, d2, d1) * w321) *
				(1.0 / orders);
	o.cover = mean_cover + w * (seen.x - mean_cover);
	o.stopped = mean_stop + w * (seen.y - mean_stop);
	vec2 t = coat_on_screen(start, w * seen.z, w * seen.w);
	o.tx = t.x;
	o.ty = t.y;
	return o;
}

// Frost's crystals at its layer's thickness `layer` (cm, lab/coat.hpp): its octave's cells (FROST_BASE 2^level wide, the
// layer from one to two of them), how far through the octave, and their crystals' mean share of the glass. Each cell's
// crystal has arms FROST_ARM_SHARE of the layer; the one of each four the next octave keeps (its winner, coat_site's)
// grows on, the others fade as the octave passes: [1/4 + 3/4 (1 - f)] FROST_AREA (arm / cell)^2 of the glass, at random
vec3 frost_octave(float layer) {
	float level = 0.0;
	float cell = FROST_BASE;
	for (int k = 0; k < 24; k++) {
		if (cell * 2.0 > layer) {
			break;
		}
		cell = cell * 2.0;
		level = level + 1.0;
	}
	float f = layer > FROST_BASE ? clamp(log(layer / cell) / 0.69314718, 0.0, 1.0) : 0.0;
	float arm = FROST_ARM_SHARE * layer / cell;
	float share = 1.0 - exp(-(0.25 + 0.75 * (1.0 - f)) * FROST_AREA * arm * arm);
	return vec3(level, f, share);
}

// what the layer stops (its optical depth tau, its mean: lab/coat.hpp) on its crystals and between them, their share c:
// on a crystal FROST_GAIN times the mean (no more than all of it there), between them the rest
vec2 frost_taus(float tau, float c) {
	float on = tau * min(FROST_GAIN, 1.0 / max(c, 1.0e-6));
	float off = c < 1.0 ? max(tau - c * on, 0.0) / (1.0 - c) : 0.0;
	return vec2(on, off);
}

// how near a place folded onto one arm's half (X along it, Y across it, cm) is to a crystal's arm of length `arm` and its
// two side branches: (how far, the nearest's way, how far across it, signed)
vec4 frost_arm(float x, float y, float arm) {
	float ax = clamp(x, 0.0, arm);
	float best = sqrt((x - ax) * (x - ax) + y * y);
	vec4 o = vec4(best, 0.0, y, 0.0);
	for (int b = 0; b < 2; b++) {
		float at = arm * (b == 0 ? 0.35 : 0.65);
		float reach = 0.45 * (arm - at);
		float t = clamp((x - at) * 0.5 + y * 0.8660254, 0.0, reach);
		float ex = x - (at + 0.5 * t);
		float ey = y - 0.8660254 * t;
		float d = sqrt(ex * ex + ey * ey);
		if (d < o.x) {
			o = vec4(d, 1.0, -ex * 0.8660254 + ey * 0.5, 0.0);
		}
	}
	return o;
}

// Frost at a place: its crystals' cover, what they stop, how they turn a ray
CoatSeen coat_crystals(int start, vec2 p, float fine) {
	CoatSeen o = coat_none();
	vec4 head = image_vec(start);
	vec4 put = image_vec(start + 1);
	vec2 q = coat_local(start, p);
	if (q.y < put.w) {
		return o;
	}
	CoatFace f = coat_face(start, q.y);
	if (head.x > 2.5 && abs(q.x) < f.r) {
		// (Stage 538) soot's film: what it stops along the line of sight, deeper seen aslant (lab/coat.hpp FILM_ASLANT: by
		// as much at most). It turns nothing
		float off = q.x / f.r;
		o.cover = 1.0 - exp(-f.covered / max(sqrt((1.0 - off * off) / (1.0 + f.slope * f.slope)), 0.25));
		o.stopped = o.cover;
		return o;
	}
	float layer = f.size;
	float tau = f.covered;
	if (!(f.r > 0.0) || !(layer > 0.0) || abs(q.x) >= f.r) {
		return o;
	}
	float px = put.z;
	vec3 oct = frost_octave(layer);
	vec2 taus = frost_taus(tau, oct.z);
	float mean_stop = oct.z * (1.0 - exp(-taus.x)) + (1.0 - oct.z) * (1.0 - exp(-taus.y));
	float arm = FROST_ARM_SHARE * layer;
	float half_w = FROST_HALF_SHARE * arm;
	// as crystals from an arm of a pixel to four
	float w = clamp((arm * px - 1.0) / 3.0, 0.0, 1.0);
	if (w <= 0.0) {
		o.cover = mean_stop;
		o.stopped = mean_stop;
		return o;
	}
	int level = int(oct.x);
	float cell = FROST_BASE;
	for (int k = 0; k < 24; k++) {
		if (k >= level) {
			break;
		}
		cell = cell * 2.0;
	}
	float phi = asin(clamp(q.x / f.r, -1.0, 1.0));
	float stretch = sqrt(1.0 + f.slope * f.slope);
	float s = f.r * phi + COAT_S0;
	int ci = int(floor(s / cell));
	int cj = int(floor(max(q.y, 0.0) / cell));
	int seed = int(head.z + 0.5) + 3;
	float bare = 1.0;
	float tx = 0.0;
	float ty = 0.0;
	for (int dj = -1; dj <= 1; dj++) {
		for (int di = -1; di <= 1; di++) {
			int i = ci + di;
			int j = cj + dj;
			if (j < 0 || i < 0) {
				continue;
			}
			// the next octave's winner of its four grows on; the others fade as the octave passes
			uint hw = coat_hash(seed, level + 1, i / 2, j / 2);
			bool winner = (i - 2 * (i / 2)) == int(hw & 1u) && (j - 2 * (j / 2)) == int((hw >> 1u) & 1u);
			float here = winner ? 1.0 : 1.0 - oct.y;
			if (here <= 0.0) {
				continue;
			}
			vec2 site = coat_site(seed, level, i, j, cell);
			float sx = site.x;
			float sy = site.y;
			float rs = f.r + f.slope * (sy - q.y);
			if (!(rs > 0.0)) {
				continue;
			}
			float phi_s = (sx - COAT_S0) / rs;
			if (abs(phi_s) >= 1.5707963) {
				continue;
			}
			float ds = rs * (phi - phi_s);
			float dm = (q.y - sy) * stretch;
			float rad = sqrt(ds * ds + dm * dm);
			if (rad > arm + half_w + 2.0 * fine / px) {
				continue;
			}
			// turned by an angle smooth in its site's place (a winner's moves by a hair between octaves: its turn with it)
			float alpha = 1.04719755 * (1.5 + 0.5 * sin(41.0 * sx + 17.0 * sy) + 0.5 * sin(23.0 * sx - 97.0 * sy));
			float ca = cos(alpha);
			float sa = sin(alpha);
			float a = ds * ca + dm * sa;
			float b = -ds * sa + dm * ca;
			float ang = atan(b, a);
			ang = ang < 0.0 ? ang + 6.28318531 : ang;
			float sector = floor(ang / 1.04719755);
			float a1 = ang - sector * 1.04719755;
			bool mirrored = a1 > 0.52359878;
			float af = mirrored ? 1.04719755 - a1 : a1;
			vec4 near = frost_arm(rad * cos(af), rad * sin(af), arm);
			// its line, no thinner than its share of the ramp (its area kept)
			float drawn = max(half_w * px, 0.5 * fine);
			float c = here * clamp((drawn - near.x * px) / max(fine, 1.0e-3) + 0.5, 0.0, 1.0) * min(half_w * px / drawn, 1.0);
			if (c <= 0.0) {
				continue;
			}
			bare = bare * (1.0 - c);
			// a prism across it, toward its middle line: its way across the nearest (the arm's, or a branch's at 60
			// degrees), unfolded
			float across = clamp(near.z / max(half_w, 1.0e-6), -1.0, 1.0);
			float nx = near.y > 0.5 ? -0.8660254 : 0.0;
			float ny = near.y > 0.5 ? 0.5 : 1.0;
			float vx = -FROST_TILT * across * nx;
			float vy = -FROST_TILT * across * ny;
			if (mirrored) {
				float rx = 0.5 * vx + 0.8660254 * vy;
				vy = 0.8660254 * vx - 0.5 * vy;
				vx = rx;
			}
			float turn = sector * 1.04719755 + alpha;
			float ct = cos(turn);
			float st = sin(turn);
			float ts = vx * ct - vy * st;
			float tm = vx * st + vy * ct;
			// along the face and up it, as the screen sees them
			tx = tx + c * (ts * cos(phi) + tm * f.slope * sin(phi) / stretch);
			ty = ty + c * tm / stretch;
		}
	}
	float on = 1.0 - bare;
	float stop = on * (1.0 - exp(-taus.x)) + bare * (1.0 - exp(-taus.y));
	o.cover = mean_stop + w * (stop - mean_stop);
	o.stopped = o.cover;
	vec2 t = coat_on_screen(start, w * tx, w * ty);
	o.tx = t.x;
	o.ty = t.y;
	return o;
}

// a coat's texture at a place (its block's kind: 1 drops, 2 crystals, 3 soot's film)
CoatSeen coat_seen(int start, vec2 p, float fine) {
	float kind = image_vec(start).x;
	return kind < 1.5 ? coat_drops(start, p, fine) : coat_crystals(start, p, fine);
}

// (Stage 941) `parted`: a flame's parts' paths read too (Stage 648, FLAME_PARTS), where a pixel's path, a beam's layer and a
// slot's need them (layer_at); the tracer's other places ask only what a ray meets (its cover, its solid, its liquid:
// layer_bare)
Layer layer_of(int i, vec2 p, float across, float up, bool parted) {
	Layer l;
	l.body = i + 256 * set_of(i);
	l.depth_cm = 0.0;
	l.haze = 0.0;
	l.solid = 0.0;
	l.wall = 0.0;
	l.glowing = 0.0;
	l.cover = 0.0;
	l.gas_cm = 0.0;
	int at = HEADER_VECS + i * BODY_VECS;
	vec4 rect = scene_vec(at);
	vec4 form = scene_vec(at + 1);
	vec4 more = scene_vec(at + 2);
	float radius = rect.z * 0.5;
	float from_axis = p.x - (rect.x + radius);
	float dx = from_axis / radius;
	float ground = rect.y + rect.w; // where its solids rest, under this place
	float side = 1.0; // how much of the sample is within it, across
	float under = 0.0; // how much of the sample is under where its contents rest
	float within = 0.0; // samples inside its outline
	float chord = 0.0; // the path through it, in diameters
	float wall = 0.0; // the wall crossed, in reference thicknesses
	if (form.x > 2.5) {
		// a thing of the lab that is no vessel (Stage 22): it bends nothing. A slab (3) and a bar (4) are
		// opaque, lit by the room's light as a heap is; a cone (5) is glowing gas, which emits along the path
		// through it and absorbs nothing. Its outline and its path are read at 4 x 4 places in the sample, each
		// blended by its own share (a thin bar's edge, and a flame's path near its edge, change within a pixel)
		float covered = 0.0;
		float glowing = 0.0;
		float fine = max(across, up) * 0.25;
		if (form.x < 4.5 && form.w < -0.5) {
			// (Stage 345) a vessel's print: none of it a sample's width outside its strokes' box (each of the sample's places
			// there is more than its share's ramp from every stroke); a ray's point read once
			float margin = max(across, up);
			if (p.x < rect.x - margin || p.x > rect.x + rect.z + margin || p.y < rect.y - margin || p.y > rect.y + rect.w + margin) {
				return l;
			}
			if (form.w < -1.5) {
				// (Stage 441) a coat's texture (coat_seen): its 4 x 4 places, or the ray's point read once
				int block = int(more.x + 0.5);
				if (margin < 0.01) {
					CoatSeen at_p = coat_seen(block, p, fine);
					l.cover = at_p.cover;
					l.solid = at_p.stopped;
					return l;
				}
				CoatSeen at_p = coat_seen(block, p, margin);
				l.cover = at_p.cover;
				l.solid = at_p.stopped;
				return l;
			}
			if (margin < 0.01) {
				l.cover = clamp(print_at(more, p) / fine + 0.5, 0.0, 1.0);
				l.solid = l.cover;
				return l;
			}
			// its 4 x 4 places, from one search for them all: the first stroke that can reach the lowest of them along the axis
			vec4 head = image_vec(int(more.x + 0.5));
			float spread = 0.375 * (abs(across * head.y) + abs(up * head.z));
			int first = print_first(more, p.x * head.y + p.y * head.z - spread - head.w);
			for (int j = 0; j < 4; j++) {
				for (int k = 0; k < 4; k++) {
					vec2 at_k = vec2(p.x + (float(k) - 1.5) * 0.25 * across, p.y + (float(j) - 1.5) * 0.25 * up);
					covered = covered + clamp(print_from(more, first, at_k) / fine + 0.5, 0.0, 1.0);
				}
			}
			l.cover = covered / 16.0;
			l.solid = l.cover;
			return l;
		}
		// (Stage 314) a flame's field: read at the phase where one is drawn; its flame (its first body) noted where its
		// light is cached, forced to none where its second colour is read
		bool field = more.y > 2.5 && form.x > 4.5;
		vec4 cycle = field ? scene_vec(at + FLAME_CYCLE) : vec4(0.0);
		if (field && bubble_phase >= 0.0 && cycle.y > 0.0) {
			field_factors(bubble_phase * cycle.y, bubble_span * cycle.y);
			field_moving = true;
		}
		// (Stage 648, GAME_SPEC §12.5 A flame's fields) and a flame's parts, its other channels (FLAME_PARTS: each its set and
		// code, its scale; FLAME_CYCLE.z of them), where asked: each one's path by the same 4 x 4 places after its own, apart
		// (its first part's carried in its wall, its second's in its gas: a flame's have neither), the layer's path all of
		// them (flame_parts). (Stage 941) All by one loop whose length the compiler cannot see (16 a channel: i is never
		// under nought), so thing_at is written out once where this is inlined, not sixteen times a channel: written out, and
		// every channel read at once and picked by index, the full redraw took some 4.5 ms in 26 more than before Stage 648
		int places = 16 * (1 + (parted && field ? int(cycle.z + 0.5) : 0)) + min(i, 0);
		float sum = 0.0;
		for (int t = 0; t < places; t++) {
			int part = t / 16;
			vec4 read = more;
			if (part > 0) {
				vec4 parts = scene_vec(at + FLAME_PARTS);
				float set_code = part == 1 ? parts.x : parts.z;
				read.z = set_code - float(FIELD_PART_SETS * (int(set_code + 0.5) / FIELD_PART_SETS));
				read.w = part == 1 ? parts.y : parts.w;
			}
			vec2 at_k = vec2(p.x + (float(t % 4) - 1.5) * 0.25 * across, p.y + (float((t / 4) % 4) - 1.5) * 0.25 * up);
			vec2 seen = thing_at(form, rect, read, at_k);
			float share_k = clamp(seen.x / fine + 0.5, 0.0, 1.0);
			if (part == 0) {
				covered = covered + share_k;
			}
			sum = sum + seen.y * share_k;
			if (t % 16 == 15) {
				if (part == 0) {
					glowing = sum;
				} else if (part == 1) {
					l.wall = sum;
				} else {
					l.gas_cm = sum;
				}
				sum = 0.0;
			}
		}
		glowing = glowing + l.wall + l.gas_cm;
		l.wall = l.wall / 16.0;
		l.gas_cm = l.gas_cm / 16.0;
		field_moving = false;
		l.cover = covered / 16.0;
		l.solid = form.x < 4.5 ? l.cover : 0.0;
		l.glowing = glowing / 16.0;
		if (field && more.y > 4.5) {
			// (Stage 382, GAME_SPEC §11 A coloured gas) a cloud whose gas absorbs: its column times more.w is its optical
			// depth at its most, its set's gas row what it takes at each nm as a share of that (a path of gas_cm, row 1)
			l.gas_cm = l.glowing;
			l.glowing = 0.0;
		} else if (field && more.y > 3.5) {
			// (Stage 369, GAME_SPEC §11 Steam over a mouth) a cloud: its column is its fog's optical depth, which turns
			// the room's light back as a haze does (its colour its droplets' albedo) and glows with nothing
			l.haze = 1.0 - exp(-l.glowing);
			l.glowing = 0.0;
		}
		if (field && cycle.y > 0.0) {
			int flame = int(cycle.x + 0.5);
			if (flame == force_body) {
				l.glowing = 0.0;
				l.haze = 0.0;
				l.gas_cm = 0.0;
				l.wall = 0.0; // (Stage 648: its parts')
			} else if (tap_on && bubble_phase < 0.0 && (l.glowing > 0.0 || l.haze > 0.0 || l.gas_cm > 0.0)) {
				tap_note(flame, p.x, p.y, 1.0);
			}
		}
		return l;
	}
	if (form.x > 1.5) {
		// a prism standing upright: seen from the side its silhouette is its rectangle
		within = min(min(p.x - rect.x, rect.x + rect.z - p.x) / across, min(p.y - rect.y, ground - p.y) / up);
	} else if (form.x < 0.5) {
		// a cylinder seen from the side
		within = min(radius * (1.0 - abs(dx)) / across, min(p.y - rect.y, ground - p.y) / up);
		chord = sqrt(max(1.0 - dx * dx, 0.0));
		// what it holds rests on its floor, which is glass all through
		side = clamp(radius * (1.0 - abs(dx)) / across + 0.5, 0.0, 1.0);
		float floor_px = scene_vec(at + 5).z / form.y;
		if (flipped(i)) {
			// upside down: its floor is at the top; what it holds lies on its cap, at the bottom
			under = clamp((rect.y + floor_px - p.y) / up + 0.5, 0.0, 1.0);
		} else {
			ground = ground - floor_px;
			under = clamp((p.y - ground) / up + 0.5, 0.0, 1.0);
		}
	} else {
		// a ball: its skin is crossed twice, and aslant near the rim
		float half_height = rect.w * 0.5;
		float dy = (p.y - (rect.y + half_height)) / half_height;
		float d = sqrt(dx * dx + dy * dy);
		within = min(radius, half_height) * (1.0 - d) / max(across, up);
		chord = sqrt(max(1.0 - d * d, 0.0));
		wall = min(2.0 * more.y / max(chord, 0.001), WALL_MOST);
		ground = rect.y + half_height + half_height * sqrt(max(1.0 - dx * dx, 0.0));
	}
	float cover = clamp(within + 0.5, 0.0, 1.0);
	if (cover <= 0.0) {
		return l;
	}
	float cm = 2.0 * radius * chord * form.y;
	// a sample half under the surface is half as deep in it: T^coverage
	float below = clamp((p.y - form.z) / up + 0.5, 0.0, 1.0);
	float wet = form.x < 0.5 ? max(below - under, 0.0) * side : below * cover;
	// (Stage 473) a level under its heap (more.w: 0, none): the heap over it, its foot more.z from the axis
	float heap = form.x > 1.5 ? 0.0 : more.w + (form.w - more.w) * max(1.0 - abs(from_axis) / max(more.z, 0.001), 0.0);
	l.depth_cm = cm * wet;
	// (Stage 382) the gas over its contents: in it, over its surface and its floor, under its rim (upside down, pouring:
	// none)
	l.gas_cm = form.x < 0.5 ? (flipped(i) ? 0.0 : cm * max(1.0 - clamp((rect.y - p.y) / up + 0.5, 0.0, 1.0) - max(below, under), 0.0) * side) : cm * (cover - wet);
	l.haze = form.x > 1.5 ? 0.0 : 1.0 - exp(-(more.x * held_at(at, p.y) + bubbles_at(i, p.x, p.y, cm)) * cm * wet);
	l.solid = form.w <= 0.0 ? 0.0 : (form.x < 0.5 ? max(clamp((p.y - (ground - heap)) / up + 0.5, 0.0, 1.0) - under, 0.0) * side : clamp((p.y - (ground - heap)) / up + 0.5, 0.0, 1.0) * cover);
	if (form.x < 0.5 && more.y > 0.0) {
		// (Stage 490) its bed seen through: a haze of its grains along its chord, no sediment
		l.haze = 1.0 - (1.0 - l.haze) * exp(-bed_depth(i, p.x, p.y, false) * side);
		l.solid = 0.0;
	}
	l.wall = wall * cover;
	l.cover = cover;
	if (l.haze > 0.0 && l.solid <= 0.0) {
		l.body = i + 256 * cloud_set(i); // (Stage 487: none of it its sediment, what it holds up's colour)
	}
	return l;
}

// a body's layer at p, a flame's parts' paths in it (layer_of)
Layer layer_at(int i, vec2 p, float across, float up) {
	return layer_of(i, p, across, up, true);
}

// (Stage 941) and without them: what the tracer asks of a body a ray meets (its cover, its solid, its liquid)
Layer layer_bare(int i, vec2 p, float across, float up) {
	return layer_of(i, p, across, up, false);
}

float wall_span(int profile, float a, float b);
int wall_profile(float y);

// whether a layer is an opaque thing of the lab (a slab or a bar) that covers part of its sample, not all
bool opaque_edge_of(Layer l) {
	float kind = scene_vec(HEADER_VECS + body_of(l.body) * BODY_VECS + 1).x;
	return kind > 2.5 && kind < 4.5 && l.solid > 0.0 && l.solid < 1.0;
}

bool opaque_edge(Path q) {
	return (q.layers > 0 && opaque_edge_of(q.l0)) || (q.layers > 1 && opaque_edge_of(q.l1)) || (q.layers > 2 && opaque_edge_of(q.l2)) || (q.layers > 3 && opaque_edge_of(q.l3));
}

// how much of the c-th quarter of the sample, across, a layer leaves uncovered (an opaque thing's; others: all)
float column_open(Layer l, Path q, int c) {
	int at = HEADER_VECS + body_of(l.body) * BODY_VECS;
	vec4 form = scene_vec(at + 1);
	if (form.x < 2.5 || form.x > 4.5) {
		return 1.0;
	}
	vec4 rect = scene_vec(at);
	vec4 more = scene_vec(at + 2);
	float fine = q.size * 0.25;
	float covered = 0.0;
	if (form.w < -1.5) {
		// (Stage 441) a coat's texture, read as layer_at reads it: what it stops
		float x_c = q.x + (float(c) - 1.5) * fine;
		for (int j = 0; j < 4; j++) {
			covered = covered + coat_seen(int(more.x + 0.5), vec2(x_c, q.y + (float(j) - 1.5) * fine), fine).stopped;
		}
		return 1.0 - 0.25 * covered;
	}
	if (form.w < -0.5) {
		// (Stage 345) a vessel's print, read as layer_at reads it (not by thing_at): one search for the column's places
		vec4 head = image_vec(int(more.x + 0.5));
		float x = q.x + (float(c) - 1.5) * fine;
		int first = print_first(more, x * head.y + q.y * head.z - 1.5 * fine * abs(head.z) - head.w);
		for (int j = 0; j < 4; j++) {
			covered = covered + clamp(print_from(more, first, vec2(x, q.y + (float(j) - 1.5) * fine)) / fine + 0.5, 0.0, 1.0);
		}
		return 1.0 - 0.25 * covered;
	}
	for (int j = 0; j < 4; j++) {
		vec2 seen = thing_at(form, rect, more, vec2(q.x + (float(c) - 1.5) * fine, q.y + (float(j) - 1.5) * fine));
		covered = covered + clamp(seen.x / fine + 0.5, 0.0, 1.0);
	}
	return 1.0 - 0.25 * covered;
}

float uncovered(Path q, int c) {
	float u = 1.0;
	if (q.layers > 0) {
		u = u * column_open(q.l0, q, c);
	}
	if (q.layers > 1) {
		u = u * column_open(q.l1, q, c);
	}
	if (q.layers > 2) {
		u = u * column_open(q.l2, q, c);
	}
	if (q.layers > 3) {
		u = u * column_open(q.l3, q, c);
	}
	return u;
}

// Whether a sample of the screen `size` across at p lies wholly beyond body i's outline (Stage 33). A shape
// turned about its axis is seen from the side as its profile, however it is turned on the screen: the scene
// gives how far from its axis it reaches in each band of its height (lab/optics_scene.hpp: OUTLINE_BANDS, after
// the shape's patches). No ray of such a pixel meets the body, so the pixel is not the body's: it follows none.
bool tube_beyond(int s, vec2 at, float margin); // (Stage 96: below, with a path's shape)

bool beyond_outline(int i, vec2 p, float size) {
	int block = i * SHAPE_BLOCK;
	vec4 head = shape_vec(block);
	int s = int(head.x);
	if (s < 0) {
		return false;
	}
	vec4 shape = shape_vec(s);
	if (shape.w < -0.5) {
		// (Stage 96) made from a path (it stands as its rectangle says: never turned): the pixel beyond its glass as
		// seen, the sample's half diagonal and half a pixel about it
		vec4 tube_rect = shape_vec(block + 2);
		float tube_cm = scene_vec(HEADER_VECS + i * BODY_VECS + 1).y;
		return tube_beyond(s, vec2((p.x - (tube_rect.x + tube_rect.z * 0.5)) * tube_cm, (tube_rect.y + tube_rect.w - p.y) * tube_cm), (0.75 * size + 0.5) * tube_cm);
	}
	if (!(shape.w > shape.z)) {
		return false; // no outline: a prism, a plain cylinder (its rectangle is its outline)
	}
	vec4 form = scene_vec(HEADER_VECS + i * BODY_VECS + 1);
	vec4 turn = shape_vec(block + 1);
	vec4 rect = shape_vec(block + 2); // where it stands upright
	bool turned = head.w != 0.0;
	float c = turned ? turn.z : 1.0;
	float sn = turned ? turn.w : 0.0;
	vec2 pivot = turned ? vec2(turn.x, turn.y) : vec2(0.0, 0.0);
	vec2 back = vec2(pivot.x + (p.x - pivot.x) * c + (p.y - pivot.y) * sn, pivot.y - (p.x - pivot.x) * sn + (p.y - pivot.y) * c);
	float cm = form.y;
	float from_axis = abs(back.x - (rect.x + rect.z * 0.5)) * cm;
	float height = (rect.y + rect.w - back.y) * cm;
	float margin = (0.75 * size + 0.5) * cm; // the sample's half diagonal, and half a pixel
	float bands = 32.0 / (shape.w - shape.z);
	float lo = (height - margin - shape.z) * bands;
	float hi = (height + margin - shape.z) * bands;
	if (hi < 0.0 || lo >= 32.0) {
		return true; // above it, or under it
	}
	int first = int(clamp(floor(lo), 0.0, 31.0));
	int last = int(clamp(floor(hi), 0.0, 31.0));
	if (last - first > 3) {
		return false; // (a sample as tall as the body: not asked)
	}
	int at = (s + 1 + int(shape.x) * 6) * 4; // (6: SHAPE_PATCH) the outline's bands, a float each
	float most = 0.0;
	for (int k = first; k <= last; k++) {
		most = max(most, shape_vec((at + k) / 4)[(at + k) % 4]);
	}
	return from_axis - margin > most;
}

// what the pixel at p looks through; `size` is how wide a sample it is, in pixels: 1 for a pixel (its
// outlines blend by how much of it they cover), less for a sample of the truth (GAME_SPEC §12.3)
// (Stage 61) A body of the screen's panels (Supplies' pictures, what stands in Storage or the trash): the panels are
// the screen's, not things of the room, so what is in hand over them sees the room's wall through it, not them. Its
// bit among the hidden ones (cameras use the 23 below it).
const int PANEL_BIT = 8388608;
bool in_panel(int body) {
	return (int(scene_vec(HEADER_VECS + body * BODY_VECS + 3).w) & PANEL_BIT) != 0;
}
// whether something in hand (a layer nearer the eye) covers p, within its outline
bool hand_over(vec2 p) {
	int square = square_at(p);
	int listed = int(scene_vec(square).x);
	for (int k = 0; k < GRID_SLOTS; k++) {
		if (k >= listed) {
			break;
		}
		int i = square_body(square, k);
		if (scene_vec(HEADER_VECS + i * BODY_VECS + 5).y < 0.5) {
			continue;
		}
		vec4 rect = scene_vec(HEADER_VECS + i * BODY_VECS);
		if (p.x >= rect.x && p.x <= rect.x + rect.z && p.y >= rect.y && p.y <= rect.y + rect.w && !beyond_outline(i, p, 1.0)) {
			return true;
		}
	}
	return false;
}
// (Stage 61) within one of the screen's panels: a pixel there that sees only the wall is the screen's own drawing
bool in_panels(vec2 p) {
	for (int k = 6; k < 8; k++) {
		vec4 r = scene_vec(k);
		if (r.z > 0.0 && p.x >= r.x && p.x < r.x + r.z && p.y >= r.y && p.y < r.y + r.w) {
			return true;
		}
	}
	return false;
}
// (Stage 290) while zoomed, the view's part of the screen (the header's tenth vec4: x, y, w, h; w 0: none, all of it the
// view's): at a pixel beyond it the bench's bodies are not seen (what of the bench the view puts there, over the panels
// or the top bar), only the panels' own and what is in hand. (Stage 679) A panel open over the view is beyond it alike
bool beyond_view(vec2 p) {
	vec4 r = scene_vec(9);
	return in_panels(p) || (r.z > 0.0 && !(p.x >= r.x && p.x < r.x + r.z && p.y >= r.y && p.y < r.y + r.w));
}
// (Stage 290) the wall's depth and the layers' gap a ray from p walks by: past the view, the panels' (the header's
// eleventh vec4, while zoomed: as at 1x), within it the room's at the view
vec2 depths_at(vec2 p) {
	vec4 d = scene_vec(10);
	return d.x > 0.0 && beyond_view(p) ? vec2(d.x, d.y) : vec2(scene_vec(2).x, scene_vec(3).x);
}
// (Stage 294) the wall a ray from p reads, as drawn or behind glass: past the view (while zoomed) the screen's own, as at
// 1x (the header's eleventh vec4's z and w); within it the room's at the view, continued past it wherever the ray lands
int wall_from(vec2 p, bool glass) {
	vec4 d = scene_vec(10);
	if (d.z > 0.0 && beyond_view(p)) {
		return int(glass ? d.w : d.z);
	}
	return glass ? int(scene_vec(5).w) : 0;
}
bool of_view(int body) {
	return !in_panel(body) && scene_vec(HEADER_VECS + body * BODY_VECS + 5).y < 0.5;
}
// hidden from this ray (a sensor's), or a panel's under what is in hand at p, or the bench's beyond the view (Stage 290);
// (Stage 1130, SM1) what is in hand too beyond the view but over the panels, which it is carried over: over the top bar it
// is hidden as all else, so that letting it go (its layer the view's at once) shows nothing there change
bool hidden_at(int body, vec2 p) {
	return hidden(body) || (in_panel(body) && hand_over(p)) || (!in_panel(body) && beyond_view(p) && (of_view(body) || !in_panels(p)));
}

float key_summed(float own, float looks, float shape, float shapes, float content) {
	return own + 0.73 * looks + 0.61 * shape + 0.47 * shapes + 0.53 * content;
}
// a key's w with what its rays may reach: how it looks (its refractor's SET's z) and its shapes' signature
float key_around(Path q, float looks, float shapes) {
	return key_summed(q.key_own, looks, q.shape.x, shapes, q.content.x);
}

// (Stage 517) The shape tag of the vessel that bends a pixel's view (a whole number to 2^20, optics_scene's), with the range
// it is read in (Stage 46; `range` 1: the infrared, where its rays go other ways) and how often its rays' limits were
// lifted (Stage 484). What was kept of its rays is another's where this differs. The range turns it about zero, which no
// float loses; it was a 0.41 added to the sum of every body's tag, rounded away past eight million: by a run's tags, a
// kept beam of the visible stood for the infrared's, and the picture settled wrong.
float shape_told(float lie, int range, float lifts) {
	float told = lie + 0.173 * lifts;
	return range == 1 ? -1.0 - told : told;
}

// the tiles the pixels' turns are taken by: a group's own size on the GPU (Stage 33, 495)
#define BATCH_TILE_X 2
#define BATCH_TILE_Y 32

// (Stage 521, GAME_SPEC §12.3 "A lift is taken up in turns") How often the limits on the rays had been lifted where p is:
// the last lift is taken up tile by tile (BATCH_TILE), `share` of them so far, each by its own place in a random order;
// until its turn a tile is as it was before the lift (its kept rays, its colour as what it holds changes, its corrections).
// A corner of the pixels' lattice is of every tile it touches, and lifted with the first: a pixel traced for a lift never
// reads a corner from before it.
float lift_place(vec2 p) {
	uint turn = uint(int(p.x) / BATCH_TILE_X) * 3266489917u + uint(int(p.y) / BATCH_TILE_Y) * 668265263u;
	turn = (turn ^ (turn >> 15u)) * 2246822519u;
	turn = (turn ^ (turn >> 13u)) * 3266489917u;
	turn = turn ^ (turn >> 16u);
	return float(turn >> 8u) / 16777216.0;
}
float lift_first(vec2 p) {
	return min(min(lift_place(vec2(p.x - 0.25, p.y - 0.25)), lift_place(vec2(p.x + 0.25, p.y - 0.25))), min(lift_place(vec2(p.x - 0.25, p.y + 0.25)), lift_place(vec2(p.x + 0.25, p.y + 0.25))));
}
float lifts_at(vec2 p, int tag, float share) {
	if (share < 1.0) {
		if (!(lift_first(p) < share)) {
			return float((tag + 63) % 64); // (the tag's six bits go round)
		}
	}
	return float(tag);
}

// (Stage 564, GAME_SPEC §12.3 "A slight move of the rays") Whether p's tile has still to take up the last slight move of a
// liquid's index, in the same order as a lift's: until its turn it is as it was before the move (its kept rays, its colour
// as what it holds changes, its corrections), and a ray of it lands within OPTICS_BENT_TURN_PX of where it would.
bool bent_waits(vec2 p) {
	float waits = scene_vec(STOOD_BASE + 1).w;
	return waits > 0.0 && !(lift_first(p) < 1.0 - waits);
}

// (Stage 683, GAME_SPEC §12.3 "Four along a line") A line of sight keeps four things. Where a fifth is met, what shows
// least of them gives way: `seen` holds what each shows (a print's share of the line, by what stands before it: a coat's
// texture, thin, near nought; any other thing over 1, never to give way). The one that gives way where one that shows
// `shown` comes (-1: none shows less, and it is the one that comes that is not kept). Two that show as much
// need not look alike (frost is white, soot black), so none is swapped for another while it is seen: a kept print fades
// to nothing as it nears what gave way (`gone`), whole from twice that (print_kept). Nothing on the screen jumps.
const float SEEN_WHOLE = 2.0;
int gives_way(vec4 seen, float shown) {
	int k = 0;
	for (int j = 1; j < 4; j++) {
		if (seen[j] < seen[k]) {
			k = j;
		}
	}
	return seen[k] < shown ? k : -1;
}

// how much of a kept print is drawn: nothing where it shows no more than what gave way, all of it from twice that
float print_kept(float shown, float gone) {
	return gone > 0.0 && shown < SEEN_WHOLE ? clamp(shown / gone - 1.0, 0.0, 1.0) : 1.0;
}

// four in their order without the k-th, those after it a place nearer
vec4 four_without(vec4 v, int k, float none) {
	return vec4(k < 1 ? v.y : v.x, k < 2 ? v.z : v.y, k < 3 ? v.w : v.z, none);
}

// what a pixel's layer shows of it: a print, its share; any other thing, all
float layer_shown(Layer l) {
	float shape = scene_vec(HEADER_VECS + body_of(l.body) * BODY_VECS + 1).x;
	return shape > 3.5 && shape < 4.5 ? l.solid : SEEN_WHOLE;
}

// (Stage 665) a path's key.x where an opaque thing ends its view, or a part of it (the thing's edge): this, less what its layers make it (never more)
const float ENDED_KEY = -10.0;
Path path_of(vec2 p, float size) {
	wall_base = 0;
	Path q;
	if (!range_fixed) {
		band_range = scene_vec(4).w > 0.5 ? 1 : 0; // the range the whole pass is read in (Stage 46: the debug infrared view)
	}
	q.relay = -1;
	q.relay_k = -1;
	q.layers = 0;
	q.cover = 0.0;
	q.glow = vec3(0.0);
	q.key = vec4(0.0);
	q.key_own = 0.0;
	q.key_lay = 0.0;
	vec2 own = vec2(0.0, 0.0); // (Stage 553: its own bodies' signatures, and as they were before what lies in them moved: one sum, each as the other)
	bool lay = true;
	q.shape = vec2(0.0, 0.0);
	q.content = vec2(0.0, 0.0);
	q.zone = vec2(1.0e30, -1.0e30);
	q.zone_b = vec2(1.0e30, -1.0e30);
	q.x = p.x;
	q.y = p.y;
	q.size = size;
	q.refractor = -1;
	q.ways = false;
	vec4 head = scene_vec(0);
	vec4 bench = scene_vec(1);
	bool on_bench = p.x >= bench.x && p.x < bench.x + bench.z && p.y >= bench.y && p.y < bench.y + bench.w;
	q.back = band_range == 1 ? 1.0 : (on_bench ? head.y : head.z);
	q.edge = 0.0;
	// the bodies of the pixel's square of the screen (the scene lists them: a pixel looks at no other)
	int square = square_at(p);
	int listed = int(scene_vec(square).x);
	bool waits = bent_waits(p);
	float gone = 0.0; // (Stage 683) the most that a print which gave way showed
	float nearest = -1.0e30; // (Stage 665) the nearest layer of the bodies listed so far
	bool ended = false; // (Stage 665) and whether an opaque thing ended its view, or a part of it
	float bubbled = 0.0; // (Stage 1293) its layers' bubbles, told (bubbles_told)
	for (int k = 0; k < GRID_SLOTS; k++) {
		if (k >= listed) {
			break;
		}
		int i = square_body(square, k);
		int at = HEADER_VECS + i * BODY_VECS;
		vec4 rect = scene_vec(at);
		if (hidden_at(i, p)) {
			continue;
		}
		if (p.y < rect.y - 1.0 || p.y > rect.y + rect.w + 1.0 || p.x < rect.x - 1.0 || p.x > rect.x + rect.z + 1.0) {
			continue;
		}
		if (beyond_outline(i, p, size)) {
			continue; // within its rectangle and beyond its outline (Stage 33): not its pixel
		}
		Layer l = layer_at(i, p, size, size);
		vec4 form = scene_vec(at + 1);
		// (Stage 665, GAME_SPEC §12.3 "What moves is shown where it is": before a vessel) An opaque thing (a slab, a bar: no
		// print, coat or display) on a layer nearer the eye than every body listed before it, over the whole pixel, ends
		// the pixel's view there: what stands behind it is none of the pixel's layers, so nothing bends it and nothing
		// waits for its rays (as the truth's rays end on it). Over a part of the pixel (its edge) what stands behind is seen
		// too, by its rays, and the key alone is the ended one's: as the edge passes, the pixel waits for no turn.
		float layer = scene_vec(at + 5).y;
		bool ends = q.layers > 0 && layer > nearest && form.x > 2.5 && form.x < 4.5 && form.w > -0.5 && !(form.x < 3.5 && scene_vec(at + 2).y > 1.5) && l.cover > 0.0;
		ended = ended || ends;
		if (ends && l.cover >= 1.0 && l.solid >= 1.0) {
			q.layers = 0;
			q.cover = 0.0;
			q.glow = vec3(0.0);
			q.key = vec4(0.0);
			own = vec2(0.0, 0.0);
			lay = true;
			q.shape = vec2(0.0, 0.0);
			q.content = vec2(0.0, 0.0);
			q.zone = vec2(1.0e30, -1.0e30);
			q.zone_b = vec2(1.0e30, -1.0e30);
			q.refractor = -1;
			q.ways = false;
			q.relay = -1;
			q.relay_k = -1;
			gone = 0.0;
		}
		if (l.cover <= 0.0) {
			continue;
		}
		if (q.layers >= MAX_LAYERS) {
			dropped_bodies = dropped_bodies + 1; // (Stage 648: one of five is dropped, the new body or a print that gives way)
			// (Stage 683) of five, the print that shows least gives way (gives_way), as along a ray
			vec4 four = vec4(layer_shown(q.l0), layer_shown(q.l1), layer_shown(q.l2), layer_shown(q.l3));
			bool print = form.x > 3.5 && form.x < 4.5;
			int least = gives_way(four, print ? l.solid : 1.0);
			gone = max(gone, least >= 0 ? four[least] : (print ? l.solid : 0.0));
			if (least < 0) {
				continue;
			}
			q.l0 = least < 1 ? q.l1 : q.l0;
			q.l1 = least < 2 ? q.l2 : q.l1;
			q.l2 = least < 3 ? q.l3 : q.l2;
			q.relay_k = q.relay_k > least ? q.relay_k - 1 : q.relay_k;
			q.layers = q.layers - 1;
		}
		nearest = max(nearest, layer);
		if (form.x > 5.5) {
			q.ways = true;
		}
		if (scene_vec(at + 5).w > 0.5) {
			q.refractor = i; // a vessel bends the view: the nearest the eye of those the pixel looks through
		}
		if (form.x > 2.5 && form.x < 3.5 && scene_vec(at + 2).y > 1.5) {
			q.relay = i; // a sensor's display (Stage 46)
			q.relay_k = q.layers;
		}
		if (q.layers == 0) {
			q.l0 = l;
		} else if (q.layers == 1) {
			q.l1 = l;
		} else if (q.layers == 2) {
			q.l2 = l;
		} else {
			q.l3 = l;
		}
		q.layers = q.layers + 1;
		vec4 glow = form.x > 1.5 ? vec4(0.0) : scene_vec(at + 3);
		q.glow = mix(q.glow, vec3(glow.x, glow.y, glow.z), l.solid);
		q.cover = max(q.cover, l.cover);
		vec4 ids = scene_vec(at + 4);
		float w = 1.0 + 0.6180339887 * float(i);
		q.key = q.key + vec4((l.depth_cm + 3.0 * l.haze + 0.29 * l.cover) * w, (l.solid + 7.0 * l.wall + 0.13 * l.glowing) * w, ids.x, 0.0);
		bubbled = bubbled + bubbles_told(i) * w;
		float lay_was = scene_vec(LAY_BASE + i / 4)[i % 4];
		own = vec2(own.x + ids.y * w, own.y + lay_was * w);
		lay = lay && lay_was > -0.5;
		// its temperature, where its light depends on it (Stage 46): in the long-wave, and in the visible from 500 K
		float kelvin = body_kelvin(i);
		float hottest = kelvin;
		int temps = set_of(i) * ROWS_PER_SET * ROW + TEMPS_ROW * ROW;
		if (row_value(temps) > 0.5 || row_value(temps + TEMPS_CONTENTS) > 0.5) {
			hottest = row_value(temps + TEMPS_HOTTEST); // (Stage 53: its parts' temperatures, by a signature of them)
			kelvin = row_value(temps + TEMPS_HOTTEST + 1);
		}
		if (band_range == 1 || hottest >= 500.0) {
			q.key.x = q.key.x + 0.00137 * kelvin * w; // (Stage 517: by the key's small part, as the lifts' tag below)
		}
		// (its vec4s 7 and 8: the body's tags, and where what lies in it changed)
		vec4 tags = shape_vec(i * SHAPE_BLOCK + 7);
		float bent = waits ? scene_vec(BENT_BASE + i / 4)[i % 4] : -1.0; // (Stage 564)
		vec4 changed = shape_vec(i * SHAPE_BLOCK + 8);
		q.shape = vec2(q.shape.x + (bent > -0.5 ? bent : tags.x) * w, q.shape.y);
		q.content = vec2(q.content.x + tags.z * w, q.content.y + tags.w * w);
		// (Stage 1818) a wide body's rows that changed and a narrow one's, apart (Traced.span)
		vec2 rows = span_unpack(changed.x);
		if (changed.y > 0.5) {
			q.zone = rows_union(q.zone, rows);
		}
		if (changed.y < 0.5 || changed.y > 1.5) { // (2: no vessel's, a print's or a dew's: in both)
			q.zone_b = rows_union(q.zone_b, rows);
		}
	}
	if (gone > 0.0) { // (Stage 683) what shows little more than what gave way fades with it
		q.l0.solid = q.l0.solid * print_kept(layer_shown(q.l0), gone);
		q.l1.solid = q.l1.solid * print_kept(layer_shown(q.l1), gone);
		q.l2.solid = q.l2.solid * print_kept(layer_shown(q.l2), gone);
		q.l3.solid = q.l3.solid * print_kept(layer_shown(q.l3), gone);
	}
	q.key.w = own.x;
	q.key_lay = lay ? own.y : -1.0;
	// what glows is a light in the pass (each body's glow at 1 nm); its colour is in the key so that a pixel shows it anew
	q.key.y = q.key.y + 13.0 * q.back + 0.001 * (q.glow.x + 2.0 * q.glow.y + 3.0 * q.glow.z);
	// and the range it is read in (Stage 46): its rays go other ways there
	q.key.x = q.key.x + 0.37 * float(band_range);
	// (Stage 1293) and, where a vessel bends its view, the bubbles of every body it looks through: its rays cross them off its own line
	q.key.x = q.key.x + (q.refractor >= 0 ? bubbled : 0.0);
	// (Stage 665) and a view an opaque thing ended, apart from every other (ENDED_KEY and under): what such a pixel shows
	// is the thing's, nothing of what stands behind it, so uncovered it waits for no turn (record_waits)
	if (ended) {
		q.key.x = ENDED_KEY - q.key.x;
	}
	// Where an opaque thing covers part of the pixel and no vessel bends its view, the wall shows only where it
	// is uncovered: read over those parts (four across, each by its uncovered share), once, here (Stage 22: a
	// thin line under the covered part is not seen)
	if (q.refractor < 0 && q.layers > 0 && opaque_edge(q)) {
		int profile = wall_profile(q.y);
		float sum = 0.0;
		float open = 0.0;
		for (int c = 0; c < 4; c++) {
			float left = q.x - 0.5 * size + 0.25 * size * float(c);
			float u = uncovered(q, c);
			sum = sum + u * wall_span(profile, left, left + 0.25 * size);
			open = open + u;
		}
		if (open > 1.0e-6) {
			q.back = sum / open;
			q.edge = 1.0;
		}
	}
	if (q.refractor >= 0) {
		// What its rays can reach beyond the bodies over the pixel itself: those that stand behind the vessel, in
		// its rows, on a layer further from the eye. The scene's signature of them (where they stand, what they
		// are and hold) is in the key, so a pixel whose rays reach a body that has changed colour is read again;
		// and their shapes are in the shape key: a pixel whose rays may go another way is traced again.
		vec4 behind_changed = shape_vec(q.refractor * SHAPE_BLOCK + 8);
		vec4 behind_zone = shape_vec(q.refractor * SHAPE_BLOCK + 9);
		// and the range it is read in (Stage 46), where its rays go other ways
		float lifts = 0.0;
#ifdef OPTICS_LIMITS_TAG
		// (Stage 484) and the lifts' tag: the limits on its rays were lifted since (lab::Detail), so what was kept of them
		// (a lattice corner, a kept beam, its history) is traced again
		// (Stage 521: as its tile of the screen takes the last of them up)
		lifts = lifts_at(p, OPTICS_LIMITS_TAG, OPTICS_LIFT_SHARE);
		// (Stage 517) and by the key's small part: its last is a sum of tags, ten million and more where a pixel looks through
		// a few vessels, and a float there steps by one. The tag's share of it (0.08, by the shape) was rounded away, and
		// a pixel at rest was not told that its limits were lifted
		q.key.x = q.key.x + 0.173 * lifts;
#endif
		float around = waits ? scene_vec(BENT_BASE + MAX_BODIES / 4 + q.refractor / 4)[q.refractor % 4] : -1.0; // (Stage 564)
		q.shape = vec2(q.shape.x, shape_told(around > -0.5 ? around : shape_vec(q.refractor * SHAPE_BLOCK + 7).y, band_range, lifts));
		q.content = vec2(q.content.x + 1.37 * behind_changed.z, q.content.y + 1.37 * behind_changed.w);
		q.zone = rows_union(q.zone, span_unpack(behind_zone.x));
		q.zone_b = rows_union(q.zone_b, span_unpack(behind_zone.y));
		q.key_own = q.key.w;
		q.key.w = key_around(q, scene_vec(HEADER_VECS + q.refractor * BODY_VECS + 7).z, q.shape.y);
	}
	// (Stage 61) within a body's outline: every wall it reads, the wall behind glass
	wall_base = wall_from(p, q.layers > 0); // (Stage 294: a pixel's past the view, the screen's own)
	return q;
}

// whether any body's rectangle is near the pixel: most of the screen is not, and needs nothing more
bool near_any(vec2 p) {
	return scene_vec(square_at(p)).x > 0.5;
}

// ---- what gets through at one wavelength

float row_at(int start, float nm) {
	if (nm > 7000.0) {
		// the long-wave segment (Stage 46): row (start / ROW) of the long-wave rows, which begin at the header's base
		float y = clamp((nm - 8000.0) / 20.0, 0.0, 300.0);
		int j = min(int(floor(y)), 299);
		int base = int(scene_vec(0).w) + (start / ROW) * LWIR_ROW;
		return row_value(base + j) * (1.0 - (y - float(j))) + row_value(base + j + 1) * (y - float(j));
	}
	float x = clamp(nm - 380.0, 0.0, 400.0);
	int i = min(int(floor(x)), 399);
	float f = x - float(i);
	return row_value(start + i) * (1.0 - f) + row_value(start + i + 1) * f;
}

// (Stage 233) where a body's bubbles are read for the pixel being shaded: in the vessel the pixel looks into (its
// refractor) at the pixel itself, whatever ray asks, as its haze is read straight on; in one seen through it, where the
// ray meets it (its image through the lens). A pixel then reads one place of each body: its bubbles are one texture's,
// and what it shows is a straight line in that place's haze (bubbles_shown).
OPTICS_THREAD vec3 bubble_pixel = vec3(-1.0, -1.0, -1.0); // the pixel's x, y and its refractor (-1: none)
void bubbles_for(Path q) {
	bubble_pixel = vec3(q.x, q.y, float(q.refractor));
}
vec2 bubble_place(int body, vec2 met) {
	return bubble_pixel.z >= 0.0 && float(body) == bubble_pixel.z ? vec2(bubble_pixel.x, bubble_pixel.y) : met;
}

// what a body's haze at height y turns back at nm: its solids' reflectance and its bubbles' albedo, by their shares
float haze_colour(int body, int start, float x, float y, float chord_cm, float nm) {
	return mix(row_at(start + ROW, nm), row_at(start + BUBBLE_ROW * ROW, nm), white_at(body, x, y, chord_cm));
}

// The shapes' head (Stage 30; lab/optics_scene.hpp lays it out): SHAPE_BLOCK vec4s a body: its shape's start,
// whether it is made as glassware, whether what lies in it is given, its turn; the turn's pivot, cosine and
// sine; its rectangle upright; the room's up in its frame, whether it holds liquid, the liquid's level; its
// vortex's depth, half width and half depth, whether it holds sediment; the vortex's middle, the sediment's
// level, its pile's height; the pile's half width and half depth, its middle.

// A split vessel's side at a place p of the screen (Stage 112, GAME_SPEC §6, Side by side): its own band table's last
// place names its right's set (none: one column, its own), whose last place holds the partition's offset across
// over the radius. A place is on the right where, turned back to where the vessel stands upright, it lies further
// across from the axis than that share of the vessel's half-width (exact at the middle, for a split in halves).
int side_rows(int body, int rows, vec2 p) {
	float right = row_value(rows + BANDS_ROW * ROW + ROW - 1);
	if (right < 0.5) {
		return rows;
	}
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1); // its pivot, the turn's cosine and sine
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2); // its rectangle upright
	int other = int(right) * ROWS_PER_SET * ROW;
	float dx = p.x - turned.x;
	float dy = p.y - turned.y;
	float across = turned.x + turned.z * dx + turned.w * dy - (upright.x + 0.5 * upright.z);
	return across > row_value(other + BANDS_ROW * ROW + ROW - 1) * 0.5 * upright.z ? other : rows;
}

// (Stage 112) A split vessel's place across: cm from its partition (the right positive), the place turned back to
// where the vessel stands upright; and erfc, Abramowitz and Stegun's 7.1.26 (within 1.5e-7)
float across_cm(int body, int rows, vec2 p) {
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1); // its pivot, the turn's cosine and sine
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2); // its rectangle upright
	int other = int(row_value(rows + BANDS_ROW * ROW + ROW - 1)) * ROWS_PER_SET * ROW;
	float dx = p.x - turned.x;
	float dy = p.y - turned.y;
	float across = turned.x + turned.z * dx + turned.w * dy - (upright.x + 0.5 * upright.z);
	return (across - row_value(other + BANDS_ROW * ROW + ROW - 1) * 0.5 * upright.z) * scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
}

// (Stage 716) a place's distance across from a vessel's axis (cm), turned back to where it stands upright, and its level
// as its bands' are read (cm up the room from its frame's origin: band_in's)
float axis_cm(int body, vec2 p) {
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1); // its pivot, the turn's cosine and sine
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2); // its rectangle upright
	float dx = p.x - turned.x;
	float dy = p.y - turned.y;
	return (turned.x + turned.z * dx + turned.w * dy - (upright.x + 0.5 * upright.z)) * scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
}

float band_level(int body, vec2 p) {
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1);
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2);
	float origin = turned.y + (upright.x + 0.5 * upright.z - turned.x) * turned.w + (upright.y + upright.w - turned.y) * turned.z;
	return (origin - p.y) * scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
}

float erfc_of(float x) {
	float a = abs(x);
	float t = 1.0 / (1.0 + 0.3275911 * a);
	float e = t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429)))) * exp(-a * a);
	return x >= 0.0 ? e : 2.0 - e;
}

// A layered vessel's band at a place p of the screen (Stage 47: its column's layers, GAME_SPEC §6): the start of
// that band's set, whose liquid row is its layer's; a vessel of one layer, its own. The bands lie level in the room
// at any turn, as the liquid's surface does: a place's level is read in the vessel's frame as the surface's is, so
// many cm up the room from the frame's origin (the middle of its upright bottom, turned about its pivot). (Stage 112)
// A split vessel's bands are its side's there.
bool shape_pieced(int s); // (Stage 96: below, with a path's shape)
float tube_along(int s, vec2 at);

// (Stage 455, GAME_SPEC §12.1 "A column drawn graded") and its colour run on into a neighbour's: its profile linear about
// its middle, its slope limited by its neighbours' (lab/optics_scene.cpp), read as its neighbour's share there, the
// band's `alpha` toward it of (z - middle) / (its middle - the band's); a boundary of liquids that do not mix, a tube's
// slug against the next and a column's ends a step. `b` the neighbour's set (-1: none), `w` its share. (Stage 955) A
// front between two layers (an `alpha` below 0, its profile's scale) runs on by its error function about their boundary.
struct Band {
	int a;
	int b;
	float w;
};

Band band_in(int body, int rows, int table, vec2 p) {
	Band at;
	at.a = rows;
	at.b = -1;
	at.w = 0.0;
	float n = row_value(table + BANDS_ROW * ROW);
	if (n < 0.5) {
		return at;
	}
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1); // its pivot, the turn's cosine and sine
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2); // its rectangle upright
	float origin = turned.y + (upright.x + 0.5 * upright.z - turned.x) * turned.w + (upright.y + upright.w - turned.y) * turned.z;
	float z = (origin - p.y) * scene_vec(HEADER_VECS + body * BODY_VECS + 1).y; // its level, cm
	int made = int(shape_vec(body * SHAPE_BLOCK).x);
	if (made >= 0 && shape_pieced(made)) {
		// (Stage 96) a tube's bands are its slugs', lying along its path: the place's length along it, as seen
		float cm = scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
		z = tube_along(made, vec2((p.x - (upright.x + upright.z * 0.5)) * cm, (upright.y + upright.w - p.y) * cm));
	}
	int count = int(n);
	int e = table + BANDS_ROW * ROW + 1;
	for (int j = 0; j < MAX_BANDS; j++) {
		if (j >= count) {
			break;
		}
		e = table + BANDS_ROW * ROW + 1 + BAND_STRIDE * j;
		if (z < row_value(e + 2)) {
			break;
		}
	}
	at.a = int(row_value(e)) * ROWS_PER_SET * ROW;
	float middle = row_value(e + 3);
	float alpha = row_value(e + (z < middle ? 4 : 5));
	if (alpha != 0.0) {
		int beside = z < middle ? e - BAND_STRIDE : e + BAND_STRIDE; // (a share is none at the column's ends)
		at.b = int(row_value(beside)) * ROWS_PER_SET * ROW;
		// (Stage 955) a front between the two (its scale -alpha, cm): the neighbour's share 0.5 erfc(|z - boundary| / l)
		at.w = alpha > 0.0 ? alpha * clamp((z - middle) / (row_value(beside + 3) - middle), 0.0, 1.0) : 0.5 * erfc_of(abs(z - row_value(e + (z < middle ? 1 : 2))) / -alpha);
	}
	return at;
}

// (Stage 287, GAME_SPEC §12.2 "A place read once") Where a body's liquid is read at a place of the screen: which band's
// rows, a split vessel's other side's beside them and its share, how many narrow lines are added. None of it depends
// on the wavelength: a pixel that reads sixteen bands at a place found its band sixteen times (the split's profile,
// the search down its column's layers, a tube's length along its path).
struct Wet {
	int a; // the band's set there: its own side's
	int b; // a split vessel's other side's band there (-1: none)
	float w; // and that side's share of what is read
	int lines; // the narrow lines added in the visible (the body's)
	int a_on; // (Stage 455) the band a's colour runs on into there (-1: none), and its share
	float a_w;
	int b_on; // and b's
	float b_w;
	// (Stage 716) a drop's plumes there: each band's mix's set (lab::PLUME_SHARES; its first row's place, under nought:
	// none), and its share of the ray's chord
	vec4 plume;
	vec4 plume_w;
};

Wet liquid_place(int body, int rows, vec2 p) {
	Wet at;
	at.a = rows;
	at.b = -1;
	at.w = 0.0;
	at.lines = 0;
	at.a_on = -1;
	at.a_w = 0.0;
	at.b_on = -1;
	at.b_w = 0.0;
	at.plume = vec4(-1.0);
	at.plume_w = vec4(0.0);
	// (Stage 112) a split vessel's gradient across: each side's band at the place's height, mixed by the share of the
	// right's matter the error-function profile puts there (an absorbance is linear in what absorbs): on the left
	// a * erfc(-x / l), on the right 1 - b * erfc(x / l), a and b the shares of the difference in each side's liquid (a
	// divider's slab holds the rest, a step); none (l = 0), as each side's own
	float right = row_value(rows + BANDS_ROW * ROW + ROW - 1);
	int other = -1;
	if (right > 0.5) {
		int set = int(right) * ROWS_PER_SET * ROW;
		float l = row_value(set); // (its set's liquid row: the profile's scale, then each side's share)
		if (l > 0.0) {
			float x = across_cm(body, rows, p);
			at.w = x < 0.0 ? row_value(set + 1) * erfc_of(-x / l) : 1.0 - row_value(set + 2) * erfc_of(x / l);
			other = set;
		}
	}
	// (Stage 455) each side's band there and the neighbour it runs on into: the one side's, or a gradient across's two
	for (int k = 0; k < 2; k++) {
		if (k == 1 && other < 0) {
			break;
		}
		Band band = band_in(body, rows, other < 0 ? side_rows(body, rows, p) : (k == 0 ? rows : other), p);
		if (k == 0) {
			at.a = band.a;
			at.a_on = band.b;
			at.a_w = band.w;
		} else {
			at.b = band.a;
			at.b_on = band.b;
			at.b_w = band.w;
		}
	}
	// (Stage 716, GAME_SPEC §13.4 What it brings, where it lands) drops' plumes: each band's column along the ray (cm) read
	// between the grid's cells about the place (across from the vessel's axis, down from its surface), over the ray's
	// chord through the liquid (taken as a circle's, about the axis): each band's share of what the ray crosses there,
	// read as its mix's (an absorbance is linear in what absorbs), the rest the liquid's own
	if (right < -0.5) {
		int set = int(-right) * ROWS_PER_SET * ROW;
		float nx = row_value(set);
		float nz = row_value(set + 1);
		float gx = (axis_cm(body, p) - row_value(set + 2)) / row_value(set + 3) - 0.5;
		float gz = (row_value(set + 4) - band_level(body, p)) / row_value(set + 5) - 0.5;
		if (gx > -0.5 && gx < nx - 0.5 && gz > -0.5 && gz < nz - 0.5) {
			int x0 = clamp(int(floor(gx)), 0, int(nx) - 1);
			int z0 = clamp(int(floor(gz)), 0, int(nz) - 1);
			int x1 = min(x0 + 1, int(nx) - 1);
			int z1 = min(z0 + 1, int(nz) - 1);
			float fx = clamp(gx - float(x0), 0.0, 1.0);
			float fz = clamp(gz - float(z0), 0.0, 1.0);
			int grid = set + ROW;
			int width = int(nx) * 4;
			vec4 column = vec4(0.0);
			for (int b = 0; b < 4; b++) {
				float c00 = row_value(grid + z0 * width + x0 * 4 + b);
				float c10 = row_value(grid + z0 * width + x1 * 4 + b);
				float c01 = row_value(grid + z1 * width + x0 * 4 + b);
				float c11 = row_value(grid + z1 * width + x1 * 4 + b);
				column[b] = mix(mix(c00, c10, fx), mix(c01, c11, fx), fz);
			}
			float x = axis_cm(body, p);
			float half_w = row_value(set + 6);
			float chord = 2.0 * sqrt(max(half_w * half_w - x * x, 0.0));
			float all = column.x + column.y + column.z + column.w;
			if (chord > 0.0 && all > 0.0) {
				at.plume_w = column * (1.0 / max(chord, all));
				at.plume = vec4(row_value(set + 7), row_value(set + 8), row_value(set + 9), row_value(set + 10)) * float(ROWS_PER_SET * ROW);
			}
		}
	}
	if (other < 0 && at.a == rows) {
		// (narrow lines are the visible's; a layer's band: its narrow lines are not drawn, GAME_SPEC §20)
		at.lines = int(scene_vec(HEADER_VECS + body * BODY_VECS + 4).w);
	}
	return at;
}

// its optical depth a centimetre there at nm: each band read there by its share (a side's, and its share of the
// neighbour it runs on into: Stage 455), as an absorbance is linear in what absorbs; and its narrow lines
float liquid_read(Wet at, int body, float nm) {
	float side = at.b >= 0 ? 1.0 - at.w : 1.0;
	float depth = 0.0;
	// (Stage 716) a drop's plumes: each band's mix by its share of the chord, the liquid's own the rest
	float plumed = at.plume_w.x + at.plume_w.y + at.plume_w.z + at.plume_w.w;
	if (plumed > 0.0) {
		for (int b = 0; b < 4; b++) {
			if (at.plume[b] > -0.5 && at.plume_w[b] > 0.0) {
				depth = depth + at.plume_w[b] * row_at(int(at.plume[b] + 0.5), nm);
			}
		}
		side = side * (1.0 - plumed);
	}
	for (int i = 0; i < 4; i++) {
		int set = i == 0 ? at.a : (i == 1 ? at.a_on : (i == 2 ? at.b : at.b_on));
		float share = i == 0 ? side * (1.0 - at.a_w) : (i == 1 ? side * at.a_w : (i == 2 ? at.w * (1.0 - at.b_w) * (1.0 - plumed) : at.w * at.b_w * (1.0 - plumed)));
		if (set >= 0 && share > 0.0) {
			depth = depth + share * row_at(set, nm);
		}
	}
	if (nm > 7000.0 || at.lines <= 0) {
		return depth;
	}
	int first = int(scene_vec(HEADER_VECS + body * BODY_VECS + 4).z);
	for (int j = 0; j < 256; j++) {
		if (j >= at.lines) {
			break;
		}
		vec4 l = line_vec(first + j);
		float u = (nm - l.x) / l.y;
		depth = depth + l.z * exp(-2.7725887 * u * u);
	}
	return depth;
}

float liquid_at(int body, int rows, float nm, vec2 p) {
	return liquid_read(liquid_place(body, rows, p), body, nm);
}

// ---- the room's faces, ruled as the wall is (GAME_SPEC §12.3, Stage 78)
//
// A ray that comes to a face of the room's cube off its black edge cells (the front, the sides, the top and the
// bottom: a mirror shows them) is put at FACE_X + face * FACE_STRIDE + u, FACE_Y + v: the face's own place, from its
// corner (lab/optics_scene.hpp). The header's ninth vec4 says how each is ruled: its white, its lines' radiance, a
// line's width and the pitch (0: plain, each face its mean as the wall's table has it, far off to the right). Read
// exactly, as the wall's table is: a row's lines across by how much of it they cover (its profile, below 0), and the
// lines down the row in closed form.
const float FACE_X = 131072.0;
const float FACE_STRIDE = 65536.0;
const float FACE_Y = 131072.0;

bool faces_ruled() {
	return scene_vec(8).w > 0.0;
}

// how much of the way from 0 to a, along one way of a face, its lines cover
float face_lines(float a) {
	vec4 f = scene_vec(8);
	float n = floor(a / f.w);
	return n * f.z + clamp(a - n * f.w, 0.0, f.z);
}

// the black of the cube's edge cells (the wall's table, far off to the left)
float face_edge() {
	int m = int(wall_of(0).x);
	return wall_of(WALL_BREAK_BASE + m + int(wall_of(WALL_ROW_BASE).x) * (m + 1)).x; // (a row's first cell, far left)
}

// A face's row from y0 to y1 (the face's place, as put): its profile, below -1: how much of it lies in the black
// cells along the face's edges (b, of 64) and how much of the rest its lines across cover (a, of 64), as
// -2 - (a + 65 b)
int face_profile(float y0, float y1) {
	vec4 f = scene_vec(8);
	float side = scene_vec(3).z;
	float cell = scene_vec(3).w;
	float v0 = min(y0, y1) - FACE_Y;
	float v1 = max(y0, y1) - FACE_Y;
	float m0 = clamp(v0, cell, side - cell);
	float m1 = clamp(v1, cell, side - cell);
	float b = 0.0;
	float a = 0.0;
	if (v1 - v0 > 1.0e-5) {
		b = 1.0 - (m1 - m0) / (v1 - v0);
		a = m1 - m0 > 1.0e-5 ? (face_lines(m1) - face_lines(m0)) / (m1 - m0) : 0.0;
	} else {
		b = v0 < cell || v0 > side - cell ? 1.0 : 0.0;
		a = v0 - floor(v0 / f.w) * f.w < f.z ? 1.0 : 0.0;
	}
	return -2 - (int(floor(a * 64.0 + 0.5)) + 65 * int(floor(b * 64.0 + 0.5)));
}

// where along its face a place is put (u), and where its face begins
float face_origin(float x) {
	return FACE_X + floor((x - FACE_X) / FACE_STRIDE) * FACE_STRIDE;
}

// the integral along a face's row (its lines across covering `across` of it) from u0 to u1, u1 at least u0: the
// black cells at each end of it, its lines down it between
float face_integral(float across, float u0, float u1) {
	vec4 f = scene_vec(8);
	float side = scene_vec(3).z;
	float cell = scene_vec(3).w;
	float lit = mix(f.x, f.y, across);
	float m0 = clamp(u0, cell, side - cell);
	float m1 = clamp(u1, cell, side - cell);
	float middle = lit * (m1 - m0) + (f.y - lit) * (face_lines(m1) - face_lines(m0));
	return middle + face_edge() * ((u1 - u0) - (m1 - m0));
}

// the mean along a face's row of profile `profile` from a to b
float face_span(int profile, float a, float b) {
	vec4 f = scene_vec(8);
	float side = scene_vec(3).z;
	float cell = scene_vec(3).w;
	int k = -2 - profile;
	float across = float(k - 65 * (k / 65)) / 64.0;
	float edged = float(k / 65) / 64.0;
	float lo = min(a, b);
	float hi = max(a, b);
	float origin = face_origin(lo);
	float u0 = lo - origin;
	float u1 = hi - origin;
	float mean = 0.0;
	if (u1 - u0 < 1.0e-5) {
		bool edge = u0 < cell || u0 > side - cell;
		bool on = u0 - floor(u0 / f.w) * f.w < f.z;
		mean = edge ? face_edge() : (on ? f.y : mix(f.x, f.y, across));
	} else {
		mean = face_integral(across, u0, u1) / (u1 - u0);
	}
	return mix(mean, face_edge(), edged);
}

// swept_wall on a face: its footprint's two ends move from a0 and a to b0 and b; the mean over the sweep of what
// lies between them, at eight places along it (each read exactly)
float face_swept(int profile, float a0, float a, float b0, float b) {
	float w0 = a - a0;
	float w1 = b - b0;
	if (w0 * w1 < 0.0) {
		return 0.5 * (face_span(profile, a0, a) + face_span(profile, b0, b));
	}
	if (abs(w0 + w1) < 2.0e-4) {
		return face_span(profile, 0.5 * (a0 + a), 0.5 * (b0 + b));
	}
	float sum = 0.0;
	float widths = 0.0;
	for (int i = 0; i < 8; i++) {
		float t = (float(i) + 0.5) / 8.0;
		float lo = mix(a0, b0, t);
		float hi = mix(a, b, t);
		float w = abs(hi - lo);
		sum = sum + w * face_span(profile, lo, hi);
		widths = widths + w;
	}
	return widths > 0.0 ? sum / widths : face_span(profile, 0.5 * (a0 + b0), 0.5 * (a + b));
}

// ---- the wall behind the bodies (GAME_SPEC §12.3): a table, read exactly


// A place on a row of the wall: the cell it is in, how far it is from the cell's left end (the first cell
// has none: from breakpoint 0, behind it), the cell's radiance, the row's integral from breakpoint 0
// to that left end, in its two parts; and where the cell begins and ends, with the place `from` is counted
// from: a ray that moves within its cell reads nothing more.
struct WallAt {
	int cell;
	float from;
	float radiance;
	float coarse;
	float fine;
	float base;
	float left;
	float right;
};

// the profile of the row a place is on: a row of the screen, the row over it or the row under it (a ray that
// lands beyond the screen reads the wall as it is just past the screen's edge, Stage 30)
int wall_profile(float y) {
	if (y >= 0.5 * FACE_Y) {
		return face_profile(floor(y), floor(y) + 1.0); // (Stage 78) a face's row
	}
	return int(wall_of(WALL_ROW_BASE + clamp(int(floor(y)), -1, WALL_ROWS)).x);
}

WallAt wall_at(int profile, float x) {
	int m = int(wall_of(0).x);
	// the cell: how many breakpoints are at or left of x; from the column's, a few steps
	int j = x < 0.0 ? 0 : int(wall_of(WALL_COLUMN_BASE + min(int(x), WALL_COLUMNS - 1)).x);
	float right = x; // not known: a ray that moves looks again
	for (int k = 0; k < 64; k++) {
		if (j >= m) {
			right = 1.0e30;
			break;
		}
		float next = wall_of(WALL_BREAK_BASE + j).x;
		if (next > x) {
			right = next;
			break;
		}
		j = j + 1;
	}
	vec4 c = wall_of(WALL_BREAK_BASE + m + profile * (m + 1) + j);
	WallAt w;
	w.cell = j;
	w.base = wall_of(WALL_BREAK_BASE + max(j - 1, 0)).x;
	w.from = x - w.base;
	w.radiance = c.x;
	w.coarse = c.y;
	w.fine = c.z;
	w.left = j > 0 ? w.base : -1.0e30;
	w.right = right;
	return w;
}

// the place x, from a place near it on the same row
WallAt wall_move(int profile, WallAt w, float x) {
	if (x >= w.left && x < w.right) {
		w.from = x - w.base;
		return w;
	}
	return wall_at(profile, x);
}

// the row's integral from place r to place w: within a cell exactly its radiance times the way
float wall_between(WallAt r, WallAt w) {
	if (w.cell == r.cell) {
		return w.radiance * (w.from - r.from);
	}
	return (w.coarse - r.coarse) + (w.fine - r.fine) + w.radiance * w.from - r.radiance * r.from;
}

// the mean radiance of the row from a to b
float wall_span(int profile, float a, float b) {
	if (band_range == 1) {
		return 1.0; // the long-wave room is one black body (Stage 46): the wall is its light, wherever it is read
	}
	if (profile <= -2) {
		return face_span(profile, a, b); // (Stage 78)
	}
	float lo = min(a, b);
	float hi = max(a, b);
	WallAt w = wall_at(profile, lo);
	// (Stage 517) One cell's own radiance, not its integral's difference over the width: a cell's place is counted from
	// its left end, thousands of pixels off past the screen, and in single precision the difference of two such places is
	// a thousandth of a pixel at the least. Rays that land 0.00002 apart (a beam traced at one wavelength: every one of its
	// bands' ends lands there, the last bit apart) read 0, 32 or 64 times the wall: the black and coloured dots on the glass
	// seams seen close, by rays that land far off the screen. Over one edge, by the share each side of it.
	if (hi < w.right || hi - lo < 1.0e-5) {
		return w.radiance;
	}
	WallAt v = wall_at(profile, hi);
	if (v.cell == w.cell + 1) {
		return mix(v.radiance, w.radiance, (w.right - lo) / (hi - lo));
	}
	return wall_between(w, v) / (hi - lo);
}

// The mean, over the places from x0 to x1 (at0 and at1 are those places), of the row's integral from place
// r. Cell by cell, in each of which the integral is a straight line: exact, however many edges lie between.
float wall_mean(int profile, WallAt r, WallAt at0, float x0, WallAt at1, float x1) {
	WallAt a = at0;
	WallAt b = at1;
	float lo = x0;
	float hi = x1;
	if (x1 < x0) {
		a = at1;
		b = at0;
		lo = x1;
		hi = x0;
	}
	float s_a = wall_between(r, a);
	if (a.cell == b.cell || hi - lo < 1.0e-5) {
		return s_a + 0.5 * a.radiance * (hi - lo);
	}
	int m = int(wall_of(0).x);
	float sum = 0.0;
	float at = lo;
	float s_at = s_a;
	for (int k = 0; k < 4096; k++) {
		int cell = a.cell + k;
		if (cell > b.cell) {
			break;
		}
		float end = cell == b.cell ? hi : wall_of(WALL_BREAK_BASE + cell).x; // a cell ends at its own breakpoint
		float s_end = s_at + wall_of(WALL_BREAK_BASE + m + profile * (m + 1) + cell).x * (end - at);
		sum = sum + 0.5 * (s_at + s_end) * (end - at);
		at = end;
		s_at = s_end;
	}
	return sum / (hi - lo);
}

// ---- a place in the spectrum

// where a wavelength is along the spectrum: 0 at 380 nm, 1 at 780 nm, even in 1 / nm^2 (what glass and
// water disperse nearly straight in)
float map_place(float nm) {
	if (band_range == 1) {
		// the long-wave range (Stage 46): 0 at 8000 nm, 1 at 14000 nm, alike
		float l = 8000.0 / clamp(nm, 8000.0, 14000.0);
		return clamp((1.0 - l * l) / 0.6734693878, 0.0, 1.0);
	}
	float r = 380.0 / clamp(nm, 380.0, 780.0);
	return clamp((1.0 - r * r) / 0.7626561473, 0.0, 1.0);
}

// the cubic through four values at the thirds of a stretch, at g of the way through it: what each value weighs
vec4 thirds_weights(float g) {
	float s = 3.0 * g;
	return vec4(-(s - 1.0) * (s - 2.0) * (s - 3.0) / 6.0, s * (s - 2.0) * (s - 3.0) / 2.0, -s * (s - 1.0) * (s - 3.0) / 2.0, s * (s - 1.0) * (s - 2.0) / 6.0);
}

// ---- what reaches the eye

// The chord that absorbs as the rays of a part do, together (GAME_SPEC §12.3): their chords run from c0 to
// c1, the square straight across the part (as a chord's is, exactly, where it rises as a root at a rim),
// and the liquid's optical depth is `per_cm` a centimetre. The mean of e^(-per_cm c) over the part, in closed
// form, as one chord's.
// How much of the room's light what is stirred up in a vessel's liquid turns back, along a path through the
// liquid as long as `chord_cm`: its extinction (MORE.x, a centimetre) over that path (Stage 26: along the path its
// ray takes, the vessel's own shape, not its rectangle as a cylinder: a conical flask's stirred suspension was a
// grey rectangle past the cone's sides)
float haze_along(int body, float chord_cm, float x, float y, float held) {
	int at = HEADER_VECS + body * BODY_VECS;
	// (Stage 233: as drawn; Stage 316: its solids under their front (`held`: held_at's at y), and none where they are
	// drawn as flocs: those are in what is drawn moving)
	float solids = scene_vec(at + FLOCS_DRAWN).x > 0.0 ? 0.0 : scene_vec(at + 2).x * held;
	return scene_vec(at + 1).x < 0.5 ? 1.0 - exp(-(solids + bubbles_seen(body, x, y, chord_cm, held)) * max(chord_cm, 0.0) - bed_depth(body, x, y, true)) : 0.0;
}

float chord_of_part(float c0, float c1, float per_cm) {
	float lo = min(c0, c1);
	float hi = max(c0, c1);
	if (per_cm * (hi - lo) < 1.0e-3) {
		return 0.5 * (lo + hi);
	}
	// (2 / (b k^2)) ((k lo + 1) e^(-k lo) - (k hi + 1) e^(-k hi)), b = hi^2 - lo^2; e^(-k lo) taken out
	float through_part = 2.0 / ((hi * hi - lo * lo) * per_cm * per_cm) * (per_cm * lo + 1.0 - (per_cm * hi + 1.0) * exp(-per_cm * (hi - lo)));
	return lo - log(max(through_part, 1.0e-30)) / per_cm;
}

// What the bodies a pixel looks through do to the wall's light at one wavelength (GAME_SPEC §12.2): read
// once for the wavelength, then applied to each part of the pixel by arithmetic alone. The layers behind the
// refracting body and those in front of it each take what they are given to a times it plus b; the
// refracting body's own liquid is crossed along each part's own chords, so its spectra are kept as read.
struct Shade {
	float a_behind;
	float b_behind;
	float a_front;
	float b_front;
	bool own; // the refracting body is among the layers
	float per_cm; // its liquid's optical depth a centimetre
	float colour; // what its solids turn back
	float scatter; // what its haze turns back: its solids' colour and its bubbles' albedo, by their shares (Stage 45)
	float glow; // what its solids glow with
	float glass; // what its wall lets through
	float haze;
	float solid;
	float room; // the room in front, which the surfaces turn back
	int body; // the refracting one's
	float theta; // what it emits by (Stage 46): its contents
	float theta_wall; // and its wall where it is crossed (Stage 53)
};

// ---- what a body emits by its temperature (GAME_SPEC §12.4, Stage 46: Kirchhoff)

// the radiance of the room in front, which the surfaces turn back: in the long-wave the room's black body, 1
float room_front() {
	return band_range == 1 ? 1.0 : scene_vec(2).y;
}

// A black body's radiance at `kelvin` over the light's at nm: in the long-wave the ratio of two black bodies' (the
// room is one: exactly 1 at its temperature); in the visible Planck's law over the room's light there, nothing below
// 500 K (not a millionth of the room's light).
float theta_of(float nm, float kelvin) {
	float room = scene_vec(4).z;
	if (nm > 7000.0) {
		if (kelvin == room) {
			return 1.0;
		}
		float c = 14387769.0 / nm; // the second radiation constant, nm K, over the wavelength
		return (exp(c / room) - 1.0) / (exp(c / max(kelvin, 1.0)) - 1.0);
	}
	if (kelvin < 500.0) {
		return 0.0;
	}
	float x = clamp(nm - 380.0, 0.0, 400.0);
	int i = min(int(floor(x)), 399);
	float light = mix(light_vec(LIGHT_ENTRIES + i).y, light_vec(LIGHT_ENTRIES + i + 1).y, x - float(i));
	float m = nm * 1.0e-3; // micrometres
	// 2 h c^2 / wavelength^5 / (e^(c2 / wavelength T) - 1), W / m2 / sr / nm
	return 1.191042972e5 / (m * m * m * m * m) / (exp(14387.769 / (m * kelvin)) - 1.0) / max(light, 1.0e-30);
}

// A vessel's temperature at a height (Stage 53), from a list in its TEMPS row: a count, then (height, K) pairs
// rising: linear between them, held beyond the first and the last
float profile_at(int base, float z) {
	int n = int(row_value(base));
	float lo_z = row_value(base + 1);
	float lo_k = row_value(base + 2);
	if (n < 2 || z <= lo_z) {
		return lo_k;
	}
	for (int k = 1; k < 133; k++) {
		if (k >= n) {
			break;
		}
		float hz = row_value(base + 1 + 2 * k);
		float hk = row_value(base + 2 + 2 * k);
		if (z <= hz) {
			return mix(lo_k, hk, (z - lo_z) / max(hz - lo_z, 1.0e-6));
		}
		lo_z = hz;
		lo_k = hk;
	}
	return lo_k;
}

// What a body emits by at a place p of the screen (Stage 53, GAME_SPEC §12.4): its contents' (x) and its wall's
// (y) Planck ratios. A vessel's wall is its rings, each at its own temperature, read along its axis (the place
// turned back to where it stands upright, so many cm over its base); its contents are its layers, each at its
// own, read by the level in the room (as its bands lie, band_in). Both run continuously between their parts'
// middles: heat crosses from each to the next, and a temperature has no step there. A body without them emits
// by its one temperature; in the visible nothing under 500 K emits, so a vessel no part of which is that hot
// reads nothing more.
// (Stage 287, GAME_SPEC §12.2 "A place read once") All of that but the wavelength is the place's: its contents' and
// its wall's temperatures there, found once (heat_place) and read at each wavelength (heat_read). `kind`: 0 its one
// temperature; 1 it has lists and no part of it is 500 K, and they were left unread (`long_wave` false: it is asked
// in the visible alone, where it emits nothing); 2 its lists read; 3 read, and no part of it 500 K.
struct Warm {
	int kind;
	float k_in;
	float k_wall;
};

Warm heat_place(int body, int start, vec2 p, bool long_wave) {
	Warm h;
	h.kind = 0;
	h.k_in = body_kelvin(body);
	h.k_wall = h.k_in;
	int temps = start + TEMPS_ROW * ROW;
	float walls = row_value(temps);
	float held = row_value(temps + TEMPS_CONTENTS);
	int contents = temps + TEMPS_CONTENTS; // (Stage 112: a split vessel's, its side's there)
	int side = side_rows(body, start, p);
	if (side != start && row_value(side + TEMPS_ROW * ROW + TEMPS_CONTENTS) > 0.5) {
		contents = side + TEMPS_ROW * ROW + TEMPS_CONTENTS;
		held = row_value(contents);
	}
	if (walls < 0.5 && held < 0.5) {
		return h;
	}
	bool cold = row_value(temps + TEMPS_HOTTEST) < 500.0;
	h.kind = cold ? (long_wave ? 3 : 1) : 2;
	if (h.kind == 1) {
		return h;
	}
	vec4 turned = shape_vec(body * SHAPE_BLOCK + 1); // its pivot, the turn's cosine and sine
	vec4 upright = shape_vec(body * SHAPE_BLOCK + 2); // its rectangle upright
	float cm = scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
	if (held > 0.5) {
		float origin = turned.y + (upright.x + 0.5 * upright.z - turned.x) * turned.w + (upright.y + upright.w - turned.y) * turned.z;
		h.k_in = profile_at(contents, (origin - p.y) * cm);
	}
	h.k_wall = h.k_in;
	if (walls > 0.5) {
		float dx = p.x - turned.x;
		float dy = p.y - turned.y;
		h.k_wall = profile_at(temps, (upright.y + upright.w - (turned.y - turned.w * dx + turned.z * dy)) * cm);
	}
	return h;
}

vec2 heat_read(Warm h, float nm) {
	if (h.kind == 0) {
		float t = theta_of(nm, h.k_in);
		return vec2(t, t);
	}
	if (h.kind == 1 || (h.kind == 3 && nm < 7000.0)) {
		return vec2(0.0, 0.0);
	}
	return vec2(theta_of(nm, h.k_in), theta_of(nm, h.k_wall));
}

vec2 heat_of(int body, int start, vec2 p, float nm) {
	return heat_read(heat_place(body, start, p, !(nm < 7000.0)), nm);
}

// (Stage 287) All of a layer's shading that its place alone decides: its liquid's band, its temperatures, what is
// stirred up in it (its extinction a centimetre), and `haze`: 1 where a path through it has a haze (a cylinder), 2
// more where it has bubbles. A body without bubbles is not asked for them: none are its mean and none are drawn, so
// its haze is its solids' and what its haze turns back is its solids' colour.
struct Spot {
	Wet wet;
	Warm warm;
	float solids;
	int haze;
};

Spot spot_none() {
	Spot s;
	s.wet.a = 0;
	s.wet.b = -1;
	s.wet.w = 0.0;
	s.wet.lines = 0;
	s.wet.a_on = -1;
	s.wet.a_w = 0.0;
	s.wet.b_on = -1;
	s.wet.b_w = 0.0;
	s.wet.plume = vec4(-1.0);
	s.wet.plume_w = vec4(0.0);
	s.warm.kind = 0;
	s.warm.k_in = 0.0;
	s.warm.k_wall = 0.0;
	s.solids = 0.0;
	s.haze = 0;
	return s;
}

Spot spot_at(int body, int start, vec2 p, bool long_wave) {
	Spot s;
	s.wet = liquid_place(body, start, p);
	s.warm = heat_place(body, start, p, long_wave);
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 steam = scene_vec(at + 6);
	bool bubbly = !(steam.x <= 0.0 && steam.w <= 0.0 && scene_vec(at + 8).x <= 0.0 && scene_vec(at + FLOCS_DRAWN).x <= 0.0);
	s.solids = scene_vec(at + 2).x;
	s.haze = (scene_vec(at + 1).x < 0.5 ? 1 : 0) + (bubbly ? 2 : 0);
	return s;
}

// haze_along, by a spot
float spot_haze(Spot s, int body, float chord_cm, float x, float y) {
	if (s.haze != 1 && s.haze != 3) {
		return 0.0;
	}
	// (Stage 316: its solids under their front, and none where they are drawn as flocs, in what is drawn moving: a
	// body whose flocs are drawn is bubbly, haze 3)
	int at = HEADER_VECS + body * BODY_VECS;
	float held = held_at(at, y);
	float solids = scene_vec(at + FLOCS_DRAWN).x > 0.0 ? 0.0 : s.solids * held;
	return 1.0 - exp(-(solids + (s.haze == 3 ? bubbles_seen(body, x, y, chord_cm, held) : 0.0)) * max(chord_cm, 0.0) - bed_depth(body, x, y, true));
}

// a pixel's or a beam's layers' spots: four named fields, as the layers are (an array written at a runtime index lives
// in a GPU's slow scratch memory)
struct Spots {
	Spot s0;
	Spot s1;
	Spot s2;
	Spot s3;
};

Spots spots_none() {
	Spots sp;
	sp.s0 = spot_none();
	sp.s1 = sp.s0;
	sp.s2 = sp.s0;
	sp.s3 = sp.s0;
	return sp;
}

Spots spots_put(Spots sp, int k, Spot s) {
	if (k == 0) {
		sp.s0 = s;
	} else if (k == 1) {
		sp.s1 = s;
	} else if (k == 2) {
		sp.s2 = s;
	} else {
		sp.s3 = s;
	}
	return sp;
}

// ---- an image a thing emits by (GAME_SPEC §12.1: image weights; Stage 42, the spectral viewer's screen)
//
// A screen is a slab whose set's glow is -1 (no spectrum is less than nothing, O1): its light is its image's. Each
// pixel of the image is three subpixels side by side, red, green and blue, each a third of it across and `fill`
// of that lit, `fill` of it lit down; each lit by its weight (linear, 0 to 1) times its channel's light. Read
// exactly over any sample, from each row's running sums of its weights (lab/optics_scene.hpp: images).

// channel c's light at nm, of the image whose head is at img: a multiple of the room's light
float image_channel(int img, int c, float nm) {
	float x = clamp(nm - 380.0, 0.0, 400.0);
	int i = min(int(floor(x)), 399);
	int at = int(image_vec(img + 1).x) * 4 + c * ROW + i;
	float a = image_vec(at / 4)[at % 4];
	float b = image_vec((at + 1) / 4)[(at + 1) % 4];
	return mix(a, b, x - float(i));
}

// what one row of the image gives over [u0, u1] (its pixels' units, within the image): each channel's weights
// times how much of each of its subpixels the span covers
vec3 image_row_over(int img, int row, float u0, float u1) {
	vec4 head = image_vec(img);
	int w = int(head.x);
	float gap = (1.0 - head.z) / 6.0; // each side of a subpixel's third that is dark
	int sums = int(image_vec(img + 1).y) + row * (w + 1);
	int ia = clamp(int(floor(u0)), 0, w - 1);
	int ib = clamp(int(floor(u1)), 0, w - 1);
	vec4 pa = image_vec(sums + ia);
	vec4 pa1 = image_vec(sums + ia + 1);
	vec3 wa = vec3(pa1.x - pa.x, pa1.y - pa.y, pa1.z - pa.z);
	float fa = float(ia);
	vec3 oa = vec3(max(min(u1, fa + 1.0 / 3.0 - gap) - max(u0, fa + gap), 0.0), max(min(u1, fa + 2.0 / 3.0 - gap) - max(u0, fa + 1.0 / 3.0 + gap), 0.0),
			max(min(u1, fa + 1.0 - gap) - max(u0, fa + 2.0 / 3.0 + gap), 0.0));
	if (ib == ia) {
		return vec3(wa.x * oa.x, wa.y * oa.y, wa.z * oa.z);
	}
	vec4 pb = image_vec(sums + ib);
	vec4 pb1 = image_vec(sums + ib + 1);
	vec3 wb = vec3(pb1.x - pb.x, pb1.y - pb.y, pb1.z - pb.z);
	float fb = float(ib);
	vec3 ob = vec3(max(min(u1, fb + 1.0 / 3.0 - gap) - max(u0, fb + gap), 0.0), max(min(u1, fb + 2.0 / 3.0 - gap) - max(u0, fb + 1.0 / 3.0 + gap), 0.0),
			max(min(u1, fb + 1.0 - gap) - max(u0, fb + 2.0 / 3.0 + gap), 0.0));
	// the pixels between, whole: each subpixel a third of the pixel less its gaps
	float whole = 1.0 / 3.0 - 2.0 * gap;
	return vec3(wa.x * oa.x + wb.x * ob.x + (pb.x - pa1.x) * whole, wa.y * oa.y + wb.y * ob.y + (pb.y - pa1.y) * whole, wa.z * oa.z + wb.z * ob.z + (pb.z - pa1.z) * whole);
}

// A thing's image's light over the sample `across` by `up` about p, at nm: a multiple of the room's light over
// the part of the sample the thing covers (`cover`: what its layer's solid is, which its glow is weighed by). What
// the sample takes of each channel does not depend on the wavelength: it is found once for a sample and read again
// for each of its bands (a pixel reads its image's sample for every band of every point; Stage 42)
#ifndef OPTICS_THREAD
#define OPTICS_THREAD
#endif
OPTICS_THREAD vec4 image_sampled = vec4(-1.0, 0.0, 0.0, 0.0); // body, p, the sample's size
OPTICS_THREAD vec4 image_taken = vec4(0.0); // what it takes of each channel, as a share of the covered sample; its image
float image_glow(int body, vec2 p, float across, float up, float nm, float cover) {
	if (cover <= 0.0) {
		return 0.0;
	}
	if (image_sampled.x == float(body) && image_sampled.y == p.x && image_sampled.z == p.y && image_sampled.w == across * 4096.0 + up * cover) {
		int img = int(image_taken.w);
		return image_taken.x * image_channel(img, 0, nm) + image_taken.y * image_channel(img, 1, nm) + image_taken.z * image_channel(img, 2, nm);
	}
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 rect = scene_vec(at);
	int img = int(scene_vec(at + 2).x);
	vec4 head = image_vec(img);
	float sx = head.x / rect.z; // its pixels to a pixel of the screen
	float sy = head.y / rect.w;
	float u0 = clamp((p.x - 0.5 * across - rect.x) * sx, 0.0, head.x);
	float u1 = clamp((p.x + 0.5 * across - rect.x) * sx, 0.0, head.x);
	float v0 = clamp((p.y - 0.5 * up - rect.y) * sy, 0.0, head.y);
	float v1 = clamp((p.y + 0.5 * up - rect.y) * sy, 0.0, head.y);
	float gap = 0.5 * (1.0 - head.w);
	int r0 = clamp(int(floor(v0)), 0, int(head.y) - 1);
	int r1 = clamp(int(floor(v1)), 0, int(head.y) - 1);
	vec3 lit = vec3(0.0);
	for (int k = 0; k < 4096; k++) {
		int row = r0 + k;
		if (row > r1) {
			break;
		}
		float fr = float(row);
		float down = max(min(v1, fr + 1.0 - gap) - max(v0, fr + gap), 0.0);
		if (down > 0.0) {
			lit = lit + image_row_over(img, row, u0, u1) * down;
		}
	}
	// the sample's area in the image's pixels: what was lit, as a share of all of it, then of its covered part
	float share = 1.0 / (max(across * sx * up * sy, 1.0e-20) * cover);
	image_sampled = vec4(float(body), p.x, p.y, across * 4096.0 + up * cover);
	image_taken = vec4(share * lit.x, share * lit.y, share * lit.z, float(img));
	return image_taken.x * image_channel(img, 0, nm) + image_taken.y * image_channel(img, 1, nm) + image_taken.z * image_channel(img, 2, nm);
}

// what a layer's solid glows with at nm (a multiple of the room's light): its set's row, or where that is -1,
// its image's light over the sample (`cover`, the layer's solid)
float glow_of(int body, int start, vec2 p, float across, float up, float nm, float cover) {
	float glow = row_at(start + 5 * ROW, nm);
	return glow < 0.0 ? image_glow(body, p, across, up, nm, cover) : glow;
}

// (Stage 316, GAME_SPEC §12.2) how far into its liquid a haze turns the room's light back, a share of the liquid
// crossed: the mean depth of a first scattering, 1/tau - 1/(e^tau - 1) for its optical depth tau. Where it is thin, a
// half (Stage 45's "from half way in"); where it is thick, a scattering length: a cloud is its own colour from its first
// tenth of a millimetre, not its liquid's through half its chord. tau is read from the haze, 1 - haze kept to 1e-7 (so
// at most 16, what single precision holds of it: the same in the truth's double). Below tau a half its series (to
// 1e-8): the exact form there is two terms near 1/tau apart by a half, single precision's 6e-8 of 1/tau lost in each
// (at a haze of 1e-3, 0.06 of the half)
float haze_back(float haze) {
	if (haze < 1.0e-3) {
		return 0.5 - haze / 12.0; // (none: a half, to the bit)
	}
	if (haze < 0.39) {
		float tau = -log(1.0 - haze);
		float t2 = tau * tau;
		return 0.5 - tau * (1.0 / 12.0 - t2 * (1.0 / 720.0 - t2 / 30240.0));
	}
	float u = max(1.0 - haze, 1.0e-7);
	return 1.0 / -log(u) - u / (1.0 - u);
}

// (Stage 457, GAME_SPEC §12.2, docs/TDD_457_THIN_HAZE.md) the room's light a haze sends along a ray, a share of it.
// Kubelka and Munk's slab, lit diffusely by the room from both sides, reflects R and passes T and takes in A = 1 - R - T
// of the light it meets, 1 - e^-2tau of it (a diffuse beam's path is twice the normal's). The ray's line meets
// `haze` = 1 - e^-tau and sends on what of it is not taken in: haze (1 - A / (1 - e^-2tau)). Its grains' deep
// reflectance `r` (their row) gives K/S = 2 s^2 / (1 - s^2) with s = (1 - r) / (1 + r); its depth (its extinction, what
// goes forward with the light taken as not scattered, Stage 45's) S X = tau (1 - s^2). Deep, r (Stage 45's `scatter *
// haze` at one); a haze that takes nothing is not seen in a uniform room (A = 0: all it meets sent on); thin, haze (1 -
// s^2), paler than r. Against a slab's Monte Carlo of isotropic grains: within 0.11 at every depth (test_thin_haze.cpp)
float diffused(float haze, float r) {
	if (haze <= 0.0) {
		return 0.0;
	}
	float u = max(1.0 - haze, 1.0e-7);
	float tau = -log(u);
	float rr = clamp(r, 1.0e-6, 1.0);
	float s = (1.0 - rr) / (1.0 + rr);
	float s2 = s * s;
	if (tau < 1.0e-3) {
		return haze * (1.0 - s2); // (thin: of what it meets, what it does not take in)
	}
	float sx = tau * (1.0 - s2);
	float ks = 2.0 * s2 / max(1.0 - s2, 1.0e-6);
	float a = 1.0 + ks;
	float b = sqrt(ks * (ks + 2.0));
	float t = b * sx;
	float back = 1.0 / (a + b); // (deep: R∞, nothing through)
	float through = 0.0;
	if (t <= 30.0) {
		float e = exp(t);
		float sh = t < 1.0e-3 ? sx * (1.0 + t * t / 6.0) : (e - 1.0 / e) * 0.5 / b; // sinh(t) / b
		float d = a * sh + (e + 1.0 / e) * 0.5;
		back = sh / d;
		through = 1.0 / d;
	}
	// of the diffuse light the layer meets (1 - e^-2tau) what it takes in, the share of what this pixel's line meets
	float taken = (1.0 - back - through) / max(1.0 - u * u, 1.0e-7);
	return haze * max(1.0 - taken, 0.0);
}

// (Stage 382) the optical depth of the gas a layer crosses over its contents: its row read only where it crosses some
float gas_depth(Layer l, int start, float nm) {
	return l.gas_cm > 0.0 ? row_at(start + GAS_ROW * ROW, nm) * l.gas_cm : 0.0;
}

// (Stage 648, GAME_SPEC §12.5 A flame's fields) whether a layer is a flame's whose parts it holds (layer_at: their paths in
// its wall and its gas, which no other glowing layer has)
bool flame_parted(Layer l) {
	return l.glowing > 0.0 && (l.wall > 0.0 || l.gas_cm > 0.0);
}

// its light a pixel of its whole path at nm (x, what multiplies its path, as a body's glow does) and its optical depth (y),
// from its own channel's (`glow` and `per_cm`, its set's, read as any body's) and each part's set's: each one's path its
// own, its light passing the parts after it (as its bodies' each passed the bodies in front of it) and its depth theirs
// together (so what its soot gives off by heat, at its one temperature, is the three's)
vec2 flame_parts(Layer l, float glow, float per_cm, float nm) {
	vec4 parts = scene_vec(HEADER_VECS + body_of(l.body) * BODY_VECS + FLAME_PARTS);
	int one = (int(parts.x + 0.5) / FIELD_PART_SETS) * ROWS_PER_SET * ROW;
	int two = (int(parts.z + 0.5) / FIELD_PART_SETS) * ROWS_PER_SET * ROW;
	float own = max(l.glowing - l.wall - l.gas_cm, 0.0);
	float d_one = l.wall > 0.0 ? row_at(one, nm) * l.wall : 0.0;
	float d_two = l.gas_cm > 0.0 ? row_at(two, nm) * l.gas_cm : 0.0;
	float light = glow * own * exp(-(d_one + d_two));
	if (l.wall > 0.0) {
		light = light + row_at(one + 5 * ROW, nm) * l.wall * exp(-d_two);
	}
	if (l.gas_cm > 0.0) {
		light = light + row_at(two + 5 * ROW, nm) * l.gas_cm;
	}
	return vec2(light / l.glowing, per_cm * own + d_one + d_two);
}

// (Stage 287) `spot`: what the layer's place decides of all this, found once for the pixel (path_spots)
Shade shade_layer(Shade s, Path q, Layer l, Spot spot, int k, float nm) {
	if (k >= q.layers) {
		return s;
	}
	int start = set_in(l.body);
	float per_cm = liquid_read(spot.wet, body_of(l.body), nm);
	float colour = row_at(start + ROW, nm);
	float glass = exp(-row_at(start + 2 * ROW, nm) * l.wall);
	float glow = glow_of(body_of(l.body), start, vec2(q.x, q.y), q.size, q.size, nm, l.solid); // what its solids glow with, a multiple of the room's light
	vec2 heat = heat_read(spot.warm, nm);
	// (Stage 436) its haze as drawn, then what its haze turns back, each read once, before the refractor's own and the
	// rest part (one white_at, one haze_seen; in the order they were read: the bubbles' memo and tap see the same)
	bool own = body_of(l.body) == q.refractor && !s.own;
	float haze = !own && spot.haze >= 2 ? haze_seen(l, q.x, q.y) : l.haze; // (Stage 233: its bubbles as drawn at the frame's phase; its key's, the mean)
	float scatter = spot.haze >= 2 ? mix(colour, row_at(start + BUBBLE_ROW * ROW, nm), white_at(body_of(l.body), q.x, q.y, l.depth_cm)) : colour;
	if (own) {
		s.own = true;
		s.theta = heat.x;
		s.theta_wall = heat.y;
		s.per_cm = per_cm;
		s.colour = colour;
		s.scatter = scatter;
		s.glow = glow;
		s.glass = glass;
		s.haze = l.haze;
		s.solid = l.solid;
		s.body = body_of(l.body);
		return s;
	}
	// what one body does to the light that reaches it (Beer-Lambert through its liquid; what is suspended in it
	// turns the room's light back from where it first scatters (haze_back); what lies in it is lit and seen there and back; it glows; and
	// its wall), as a times what reaches it plus b
	float depth = per_cm * (l.depth_cm + l.glowing) + gas_depth(l, start, nm); // (a glowing thing's absorption is per pixel of its path: Stage 46; Stage 382: its gas's)
	if (flame_parted(l)) {
		vec2 f = flame_parts(l, glow, per_cm, nm); // (Stage 648)
		glow = f.x;
		depth = f.y;
	}
	float through = exp(-depth);
	float a = through * (1.0 - haze) * (1.0 - l.solid) * glass;
	float back = exp(-depth * haze_back(haze)); // (what its haze turns back crossed, Stage 316)
	float shed = diffused(haze, scatter) * back; // (Stage 457: by two fluxes; Stage 316: what its haze turns back crossed)
	float b = (shed * (1.0 - l.solid) + colour * through * l.solid + glow * (exp(-depth * 0.5) * l.solid + l.glowing)) * glass;
	// (Stage 53) what its contents neither pass nor turn back they emit at their temperature, what its wall takes
	// in at the wall's
	b = b + heat.x * (glass - a - (shed * (1.0 - l.solid) + colour * through * l.solid) * glass) + heat.y * (1.0 - glass);
	if (s.own) {
		s.b_front = a * s.b_front + b;
		s.a_front = a * s.a_front;
	} else {
		s.b_behind = a * s.b_behind + b;
		s.a_behind = a * s.a_behind;
	}
	return s;
}

// (Stage 287) a pixel's layers' places, each found once for every band it is read for where no vessel bends its view
Spots path_spots(Path q, bool long_wave) {
	Spots sp = spots_none();
	for (int k = 0; k < 4; k++) {
		if (k >= q.layers) {
			break;
		}
		Layer l = k == 0 ? q.l0 : (k == 1 ? q.l1 : (k == 2 ? q.l2 : q.l3));
		sp = spots_put(sp, k, spot_at(body_of(l.body), set_in(l.body), vec2(q.x, q.y), long_wave));
	}
	return sp;
}

Shade shade_by(Path q, Spots sp, float nm) {
	Shade s;
	s.a_behind = 1.0;
	s.b_behind = 0.0;
	s.a_front = 1.0;
	s.b_front = 0.0;
	s.own = false;
	s.per_cm = 0.0;
	s.colour = 0.0;
	s.scatter = 0.0;
	s.glow = 0.0;
	s.glass = 1.0;
	s.haze = 0.0;
	s.solid = 0.0;
	s.body = 0;
	s.room = room_front();
	s.theta = 0.0;
	s.theta_wall = 0.0;
	// (Stage 436) the layers by one call, in a loop (shade_layer written out once where this is inlined, not four times)
	for (int k = 0; k < 4; k++) {
		if (k >= q.layers) {
			break;
		}
		s = shade_layer(s, q, k == 0 ? q.l0 : (k == 1 ? q.l1 : (k == 2 ? q.l2 : q.l3)), k == 0 ? sp.s0 : (k == 1 ? sp.s1 : (k == 2 ? sp.s2 : sp.s3)), k, nm);
	}
	return s;
}

Shade shade_of(Path q, float nm) {
	return shade_by(q, path_spots(q, !(nm < 7000.0)), nm);
}

// what the rays of a part bring: off the wall (already read), through every body in front of it, the
// refracting one along their own chords of its liquid (c0 to c1; none, through its core as air), what its
// surfaces turn away showing the room in front; then what stands in front of it
float shaded(Shade s, Path q, float pass, float c0, float c1, bool liquid, float wall) {
	float seen = s.a_behind * wall + s.b_behind;
	if (s.own) {
		float depth = liquid ? s.per_cm * chord_of_part(c0, c1, s.per_cm) : 0.0;
		float through = exp(-depth);
		seen = seen * through;
		// its haze along these rays' own path through its liquid; none through its core as air
		float held = held_at(HEADER_VECS + s.body * BODY_VECS, q.y);
		float k = scene_vec(HEADER_VECS + s.body * BODY_VECS + 2).x + bubbles_seen(s.body, q.x, q.y, max(c0, c1), held);
		float haze = liquid ? haze_along(s.body, chord_of_part(c0, c1, max(k, 1.0e-6)), q.x, q.y, held) : 0.0;
		float back = exp(-depth * haze_back(haze));
		float shed = diffused(haze, s.scatter) * back; // (Stage 457: by two fluxes)
		seen = seen * (1.0 - haze) + shed;
		seen = mix(seen, s.colour * through + s.glow * exp(-depth * 0.5), s.solid);
		seen = seen * s.glass;
		// (Stage 46) what it passes and what it turns back, and the rest it emits
		float own_a = through * (1.0 - haze) * (1.0 - s.solid) * s.glass;
		float own_r = (shed * (1.0 - s.solid) + s.colour * through * s.solid) * s.glass;
		seen = seen + s.theta * (s.glass - own_a - own_r) + s.theta_wall * (1.0 - s.glass); // (Stage 53: its contents', its wall's)
	}
	if (q.refractor >= 0) {
		seen = pass * seen + (1.0 - pass) * s.room;
	}
	return s.a_front * seen + s.b_front;
}

float along(Path q, float nm, float pass, float c0, float c1, bool liquid, float wall) {
	return shaded(shade_of(q, nm), q, pass, c0, c1, liquid, wall);
}

// in how many straight steps a band of `nm` nanometres is swept, where the landing bends so: as many as keep
// the sweep within 0.02 pixels of the screen of the true landing; at most sixteen
int map_steps(float bend, float nm) {
	return int(clamp(ceil(nm * sqrt(bend / 0.16)), 1.0, 16.0));
}

vec4 share(float u);

// (Stage 1346, GAME_SPEC §12.2) Where a part of a band lies within one whole nanometre (its ends `lo_nm` and `hi_nm`, less
// 380, to a cut's own precision: 22 halvings of the share, a sixteenth of a nanometre in the light's last entry), every
// point reads it at its middle, the moving ones as the fixed estimate does: every row is straight between whole
// nanometres, so its middle is its mean (Stage 498: a flame's lines are cut at each of theirs), and a point anywhere
// else in it adds only scatter, a pixel's own (a line's two slopes, read at one offset, cancel but for the light's
// fall across them: a flat flame's pixels stood apart by 1.6 on the eye metric). Elsewhere the moving point, `offset`.
const float CUT_NM = 0.0625;
float straight_point(float lo_nm, float hi_nm, float offset) {
	return floor(lo_nm + CUT_NM) == floor(hi_nm - CUT_NM) && hi_nm - lo_nm <= 1.0 + 2.0 * CUT_NM ? 0.5 : offset;
}

// the wavelength at the share u of the light's energy; or `one_nm`, if one wavelength alone is asked for
float nm_at(float u, float one_nm) {
	return one_nm > 0.0 ? one_nm : share(u).x + 380.0;
}

// the share of the light's energy up to a wavelength: the table the other way
float share_of(float nm) {
	if (band_range == 1) {
		// the long-wave light's (Stage 46): at each 20 nm from 8000 nm
		float y = clamp((nm - 8000.0) / 20.0, 0.0, 300.0);
		int j = min(int(floor(y)), 299);
		return mix(light_vec(LIGHT_SIZE + LIGHT_ENTRIES + j).x, light_vec(LIGHT_SIZE + LIGHT_ENTRIES + j + 1).x, y - float(j));
	}
	float x = clamp(nm - 380.0, 0.0, 400.0);
	int i = min(int(floor(x)), 399);
	return mix(light_vec(LIGHT_ENTRIES + i).x, light_vec(LIGHT_ENTRIES + i + 1).x, x - float(i));
}

// what reaches the eye where no vessel bends the view: the bodies as they lie, before the backdrop
// (Stage 287) The wall behind such a pixel and its layers' places are the same at every wavelength: found once for
// the bands a frame reads (flat_wall, path_spots), each band then read by them (flat_band_by).
float flat_wall(Path q) {
	// the wall itself over the pixel's width (Stage 22: a flame and a balloon are seen through, and the bench's
	// drawing with them)
	int profile = wall_profile(q.y);
	return q.edge > 0.5 ? q.back : wall_span(profile, q.x - 0.5 * q.size, q.x + 0.5 * q.size); // at an opaque thing's edge, where it leaves the wall uncovered
}

float flat_band_by(Path q, Spots sp, float wall, float u0, float u1, float t, float one_nm) {
	return shaded(shade_by(q, sp, nm_at(mix(u0, u1, t), one_nm)), q, 1.0, 0.0, 0.0, false, wall);
}

float flat_band(Path q, float u0, float u1, float t, float one_nm) {
	return flat_band_by(q, path_spots(q, band_range == 1 || one_nm > 0.0), flat_wall(q), u0, u1, t, one_nm);
}

// The wall over a part's footprint as a step of a band's wavelengths is crossed: its two rays land at a0 and
// a at the step's beginning, at b0 and b at its end. The mean, along each ray's sweep, of the row's integral,
// the footprint's width taken as its mean: exact, however many edges the sweep crosses.
float swept_wall(int profile, float a0, float a, float b0, float b) {
	if (band_range == 1) {
		return 1.0;
	}
	if (profile <= -2) {
		return face_swept(profile, a0, a, b0, b); // (Stage 78)
	}
	float w0 = a - a0;
	float w1 = b - b0;
	if (w0 * w1 < 0.0) {
		// folded over on the way: each end's own footprint
		return 0.5 * (wall_span(profile, a0, a) + wall_span(profile, b0, b));
	}
	if (abs(w0 + w1) < 2.0e-4) {
		// no width: one ray, moving
		return wall_span(profile, 0.5 * (a0 + a), 0.5 * (b0 + b));
	}
	WallAt origin = wall_at(profile, a0);
	if (max(max(a0, a), max(b0, b)) < origin.right && min(min(a0, a), min(b0, b)) >= origin.left) {
		return origin.radiance; // (Stage 517: one cell's, as wall_span's)
	}
	WallAt wall_a = wall_move(profile, origin, a);
	float m0 = wall_mean(profile, origin, origin, a0, wall_move(profile, origin, b0), b0);
	float m = wall_mean(profile, origin, wall_a, a, wall_move(profile, wall_a, b), b);
	return (m - m0) / (0.5 * (w0 + w1));
}

// What one body does to the light that reaches it from behind, at one wavelength: it takes it to x times it
// plus y. Through `depth` (optical) of its liquid; its haze turns the room's light back from the mean depth of its
// first scattering (haze_back: half way in where it is thin); a
// heap in it is lit and seen through it, and glows (`glow`, a multiple of the room's light) through half of
// it; its wall; and its surfaces pass `pass` of all that, the rest showing the room in front.
// (Stage 46) What it neither passes nor turns away it emits, `theta` times (Kirchhoff, GAME_SPEC §12.4); and of what
// its surfaces do not pass, `absorbed` was taken in by its glass, which emits as much, the rest turned away.
// (Stage 53) Its contents emit by heat.x, its wall (what its skin and its surfaces take in) by heat.y.
// (Stage 109) `mirror`: of what its surfaces turned away, the first clear surface's share (x) and what it shows, the room
// read along the mirror, times that share (y): the rest shows the room in front
vec2 body_does(Layer l, float colour, float scatter, float glow, float skin_depth, float depth, float pass, float absorbed, float room, vec2 mirror, vec2 heat) {
	float skin = exp(-skin_depth * l.wall);
	float through = exp(-depth);
	float a = through * (1.0 - l.haze) * (1.0 - l.solid) * skin;
	float back = exp(-depth * haze_back(l.haze)); // (Stage 316: from the mean depth of its first scattering)
	float shed = diffused(l.haze, scatter) * back; // (Stage 457: by two fluxes)
	float b = (shed * (1.0 - l.solid) + colour * through * l.solid + glow * (exp(-depth * 0.5) * l.solid + l.glowing)) * skin;
	float r = (shed * (1.0 - l.solid) + colour * through * l.solid) * skin;
	b = b + heat.x * (skin - a - r) + heat.y * (1.0 - skin);
	return vec2(pass * a, pass * b + max(1.0 - pass - absorbed - mirror.x, 0.0) * room + mirror.y + absorbed * heat.y);
}



// ---- rays traced live (GAME_SPEC §12.3, Stage 29)
//
// A ray followed here, meeting by meeting, through each body's own surfaces: nothing made ahead. The includer's
// shape_vec lays the surfaces out (lab/optics_scene.hpp: the shapes): [b], b < MAX_BODIES: where body b's shape
// begins (x), or -1; whether it is made as glassware (y). Then each shape: [s] its patches (x) and how far
// from its axis it reaches (y; Stage 33), and six vec4s a
// patch: a and c; l and whether it is a torus; its heights and its rings (lo.y, hi.y, rho_lo, rho_hi); its box
// (lo.x, hi.x, lo.z, hi.z); a torus's major, cy, minor, t_lo; its t_hi, the medium where f < 0, the one where
// f > 0. The method is the truth's own tracer's (lab/optics_trace.hpp), step for step, so the two can be held
// to each other ray by ray; a ray keeps a fixed, small state (no arrays).

const int SHAPE_PATCH = 6;
// The meetings a ray is allowed in one shape, and how often it may be turned back in it (Stage 33;
// lab/optics_trace.hpp: MEETINGS_MOST, TURNS_MOST, and why). After either it goes straight on.
#ifdef OPTICS_LIMITS_LIVE
#define TRACE_MOST (OPTICS_TRACE_MOST_ASKED) // (Stage 484) a frame's value, not a constant
#define TRACE_TURNS (OPTICS_TRACE_TURNS_ASKED)
#else
#ifdef OPTICS_TRACE_MOST_ASKED
const int TRACE_MOST = OPTICS_TRACE_MOST_ASKED; // (Stage 221) a study's limit, for timing alone (the host's LAB_TRACE_MOST)
#else
const int TRACE_MOST = 16;
#endif
#ifdef OPTICS_TRACE_TURNS_ASKED
const int TRACE_TURNS = OPTICS_TRACE_TURNS_ASKED; // (Stage 465) a study's limit, as TRACE_MOST's (the host's LAB_TRACE_TURNS)
#else
const int TRACE_TURNS = 4;
#endif
#endif
// (Stage 96) a patch of a path's shape is bounded about its piece's y as well: from its x toward its z by this angle
// (0: all the way round; set while a piece's patches are tried, pieces_meet)
#ifndef OPTICS_THREAD
#define OPTICS_THREAD
#endif
OPTICS_THREAD float trace_sweep = 0.0;
// (Stage 96, the user's rule for a tubing's bridge) the bridges a ray has met, a bit each: a bridge is a member of
// every layer it goes through and one vessel, so a complex is traced without a member the ray met in another layer
OPTICS_THREAD int trace_spans = 0;

vec3 ray_point(vec3 o, vec3 u, float t) {
	return vec3(o.x + t * u.x, o.y + t * u.y, o.z + t * u.z);
}

float dot3(vec3 a, vec3 b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}


// whether what lies in a body is given (its liquid's surface, its sediment): then its core is traced by it
bool lies_in(int body) {
	return shape_vec(body * SHAPE_BLOCK).z > 0.5;
}

// (Stage 891, GAME_SPEC §11 A thin sediment covers by its depth) an opaque sediment lying level over its floor (its flag's
// fraction over 1: the share of the floor it leaves open, over COVER_SPAN) covers a cell of the floor COVER_CELL_CM
// across where the cell's number is over that share: as many of them as its grains' shadows cover, the pixel the mean
// of its places (lab/optics_trace.cpp: covers, the same)
const float COVER_SPAN = 0.49;
const float COVER_CELL_CM = 0.002;
const int COVER_SEED = 891;
bool covers(float flag, vec2 up, vec3 p) {
	if (!(flag > 1.0) || flag > 1.5) {
		return true;
	}
	float open = (flag - 1.0) / COVER_SPAN;
	int i = int(floor((p.x * up.y - p.y * up.x) / COVER_CELL_CM));
	int j = int(floor(p.z / COVER_CELL_CM));
	return coat_unit(coat_hash(COVER_SEED, 0, i, j)) >= open;
}

// What is at a place in a body's core (Stage 30): its liquid (2), the air over it (3), or its sediment (4). Its
// liquid lies under a level of the room, less the vortex's cone hanging from that surface; its sediment under
// another, and in the pile's cone standing on it. A cone's base is an ellipse about its middle, as wide as the
// level's line on the screen and reaching into the depth.
bool inside_cone(vec3 p, vec2 up, vec2 middle, float across, float deep, float narrowing) {
	if (!(narrowing >= 0.0) || !(across > 0.0) || !(deep > 0.0)) {
		return false;
	}
	float q = ((p.x - middle.x) * up.y - (p.y - middle.y) * up.x) / across;
	float w = p.z / deep;
	return q * q + w * w <= narrowing * narrowing;
}

// ---- a shape made from a path (GAME_SPEC §12.3, Bent cylinders; Stage 96; lab/optics_trace.hpp: Piece, trace::tube)
//
// Its patches lie in pieces, two a piece in order (a run's or an arc's outer and inner surface, an end's ring and
// disc), each read in its piece's own frame: a turn in space and a place. After its patches and its outline's place
// (it has none): [t] how many pieces, its bore's and its glass's radius, where along the path it begins; [t + 1] half
// its box's diagonal, how many slugs, its box's middle up its frame and into the depth; then PIECE_VECS vec4s a
// piece: its frame's three rows, each with its place's part; its ball; where along the path it begins, its length,
// an arc's radius and its sweep; then a vec4 a slug: where along the path it ends, whether it is a liquid.
const int PIECE_VECS = 5;

bool shape_pieced(int s) {
	return shape_vec(s).w < -0.5;
}

int pieces_table(int s) {
	return s + 1 + int(shape_vec(s).x) * SHAPE_PATCH + 8;
}

// a place and a way of the shape's frame in a piece's (its vec4s at `pat`), and a piece's way back in the shape's
vec3 piece_in(int pat, vec3 p) {
	vec4 r0 = shape_vec(pat);
	vec4 r1 = shape_vec(pat + 1);
	vec4 r2 = shape_vec(pat + 2);
	vec3 d = vec3(p.x - r0.w, p.y - r1.w, p.z - r2.w);
	return vec3(r0.x * d.x + r0.y * d.y + r0.z * d.z, r1.x * d.x + r1.y * d.y + r1.z * d.z, r2.x * d.x + r2.y * d.y + r2.z * d.z);
}

vec3 piece_way(int pat, vec3 v) {
	vec4 r0 = shape_vec(pat);
	vec4 r1 = shape_vec(pat + 1);
	vec4 r2 = shape_vec(pat + 2);
	return vec3(r0.x * v.x + r0.y * v.y + r0.z * v.z, r1.x * v.x + r1.y * v.y + r1.z * v.z, r2.x * v.x + r2.y * v.y + r2.z * v.z);
}

vec3 piece_back(int pat, vec3 v) {
	vec4 r0 = shape_vec(pat);
	vec4 r1 = shape_vec(pat + 1);
	vec4 r2 = shape_vec(pat + 2);
	return vec3(r0.x * v.x + r1.x * v.y + r2.x * v.z, r0.y * v.x + r1.y * v.y + r2.y * v.z, r0.z * v.x + r1.z * v.y + r2.z * v.z);
}

// The length along a tube's path of a place within its bore (-1: outside it): the piece that holds it, in a run
// how far along its y, in an arc how far round its axis.
float path_along(int s, vec3 p) {
	int table = pieces_table(s);
	vec4 head = shape_vec(table);
	int pieces = int(head.x);
	float slack = 8.0 * TRACE_SLACK;
	float reach = (head.y + slack) * (head.y + slack);
	for (int k = 0; k < 64; k++) {
		if (k >= pieces) {
			break;
		}
		int pat = table + 2 + k * PIECE_VECS;
		vec4 w = shape_vec(pat + 4); // where it begins, its length, an arc's radius, its sweep
		if (!(w.y > 0.0)) {
			continue;
		}
		vec3 q = piece_in(pat, p);
		if (w.z > 0.0) {
			float rho = sqrt(q.x * q.x + q.z * q.z);
			float a = atan(q.z, q.x);
			if (a >= -slack / w.z && a <= w.w + slack / w.z && (rho - w.z) * (rho - w.z) + q.y * q.y <= reach) {
				return w.x + w.z * min(max(a, 0.0), w.w);
			}
		} else if (q.y >= -slack && q.y <= w.y + slack && q.x * q.x + q.z * q.z <= reach) {
			return w.x + min(max(q.y, 0.0), w.y);
		}
	}
	return -1.0;
}

// Whether a place of a tube's frame (cm across from its origin and up) is beyond it as seen: further than its
// glass's radius and `margin` from every piece's centre-line (a run's a segment, an arc's a chain of chords a fifth of
// a radian each; lab/optics_trace.hpp: tube_over). Rays go straight in: one at a place beyond it does not meet it.
bool tube_beyond(int s, vec2 at, float margin) {
	int table = pieces_table(s);
	vec4 head = shape_vec(table);
	int pieces = int(head.x);
	float within = head.z + margin;
	for (int k = 0; k < 64; k++) {
		if (k >= pieces) {
			break;
		}
		int pat = table + 2 + k * PIECE_VECS;
		vec4 w = shape_vec(pat + 4);
		if (!(w.y > 0.0)) {
			continue;
		}
		vec4 ball = shape_vec(pat + 3);
		float reach = ball.w + margin;
		if ((at.x - ball.x) * (at.x - ball.x) + (at.y - ball.y) * (at.y - ball.y) > reach * reach) {
			continue;
		}
		vec4 r0 = shape_vec(pat);
		vec4 r1 = shape_vec(pat + 1);
		vec4 r2 = shape_vec(pat + 2);
		bool arc = w.z > 0.0;
		int chords = arc ? int(ceil(w.w / 0.2)) : 1;
		float each = arc ? w.w / float(chords) : 0.0;
		float near = within + (arc ? w.z * (1.0 - cos(0.5 * each)) : 0.0); // (a chord stands that far off its arc)
		vec2 a = arc ? vec2(r0.w + w.z * r0.x, r1.w + w.z * r0.y) : vec2(r0.w, r1.w);
		for (int c = 1; c <= 16; c++) {
			if (c > chords) {
				break;
			}
			float t = each * float(c);
			vec2 b = arc ? vec2(r0.w + w.z * (cos(t) * r0.x + sin(t) * r2.x), r1.w + w.z * (cos(t) * r0.y + sin(t) * r2.y)) : vec2(r0.w + w.y * r1.x, r1.w + w.y * r1.y);
			float dx = b.x - a.x;
			float dy = b.y - a.y;
			float l2 = dx * dx + dy * dy;
			float f = l2 > 0.0 ? min(max(((at.x - a.x) * dx + (at.y - a.y) * dy) / l2, 0.0), 1.0) : 0.0;
			float px = at.x - (a.x + f * dx);
			float py = at.y - (a.y + f * dy);
			if (px * px + py * py <= near * near) {
				return false;
			}
			a = b;
		}
	}
	return true;
}

// How far along its path (cm) a tube is nearest a place of its frame as seen (tube_beyond's centre-lines: a run's a
// segment, an arc's a chain of chords): which slug's colour a pixel there shows.
float tube_along(int s, vec2 at) {
	int table = pieces_table(s);
	int pieces = int(shape_vec(table).x);
	float best = 1.0e30;
	float along = 0.0;
	for (int k = 0; k < 64; k++) {
		if (k >= pieces) {
			break;
		}
		int pat = table + 2 + k * PIECE_VECS;
		vec4 w = shape_vec(pat + 4);
		if (!(w.y > 0.0)) {
			continue;
		}
		vec4 r0 = shape_vec(pat);
		vec4 r1 = shape_vec(pat + 1);
		vec4 r2 = shape_vec(pat + 2);
		bool arc = w.z > 0.0;
		int chords = arc ? int(ceil(w.w / 0.2)) : 1;
		float each = arc ? w.w / float(chords) : 0.0;
		vec2 a = arc ? vec2(r0.w + w.z * r0.x, r1.w + w.z * r0.y) : vec2(r0.w, r1.w);
		for (int c = 1; c <= 16; c++) {
			if (c > chords) {
				break;
			}
			float t = each * float(c);
			vec2 b = arc ? vec2(r0.w + w.z * (cos(t) * r0.x + sin(t) * r2.x), r1.w + w.z * (cos(t) * r0.y + sin(t) * r2.y)) : vec2(r0.w + w.y * r1.x, r1.w + w.y * r1.y);
			float dx = b.x - a.x;
			float dy = b.y - a.y;
			float l2 = dx * dx + dy * dy;
			float f = l2 > 0.0 ? min(max(((at.x - a.x) * dx + (at.y - a.y) * dy) / l2, 0.0), 1.0) : 0.0;
			float px = at.x - (a.x + f * dx);
			float py = at.y - (a.y + f * dy);
			if (px * px + py * py < best) {
				best = px * px + py * py;
				along = w.x + (arc ? w.z * each * (float(c - 1) + f) : w.y * f);
			}
			a = b;
		}
	}
	return along;
}

// what is at a place in a tube's core: a liquid slug (2) or one that is not (3)
int tube_medium(int block, vec3 p) {
	int s = int(shape_vec(block).x);
	float along = path_along(s, p);
	int table = pieces_table(s);
	int slugs = int(shape_vec(table + 1).y);
	if (along < 0.0 || slugs <= 0) {
		return 3;
	}
	int first = table + 2 + int(shape_vec(table).x) * PIECE_VECS;
	for (int j = 0; j < 16; j++) {
		vec4 slug = shape_vec(first + j);
		if (j + 1 >= slugs || along < slug.x) {
			return slug.y > 0.5 ? 2 : 3;
		}
	}
	return 3;
}

// where a ray of a piece's frame crosses the plane across the bore at a length along the path (-1: not within the
// bore there): in a run the plane across its y, in an arc the half-plane through its axis at that angle
float interface_meet(int pat, float bore, float s, vec3 q, vec3 v) {
	vec4 w = shape_vec(pat + 4);
	float reach = (bore + 8.0 * TRACE_SLACK) * (bore + 8.0 * TRACE_SLACK);
	if (w.z > 0.0) {
		float a = (s - w.x) / w.z;
		float cs = cos(a);
		float sn = sin(a);
		float falls = -sn * v.x + cs * v.z;
		if (!(abs(falls) > 1.0e-14)) {
			return -1.0;
		}
		float t = -(-sn * q.x + cs * q.z) / falls;
		vec3 p = ray_point(q, v, t);
		float rho = p.x * cs + p.z * sn;
		return rho > 0.0 && (rho - w.z) * (rho - w.z) + p.y * p.y <= reach ? t : -1.0;
	}
	if (!(abs(v.y) > 1.0e-14)) {
		return -1.0;
	}
	float t = (s - w.x - q.y) / v.y;
	vec3 p = ray_point(q, v, t);
	return p.x * p.x + p.z * p.z <= reach ? t : -1.0;
}

// the piece that holds a length along the path (its vec4s; -1: none): the first of two that meet there
int piece_at(int s, float along) {
	int table = pieces_table(s);
	int pieces = int(shape_vec(table).x);
	for (int k = 0; k < 64; k++) {
		if (k >= pieces) {
			break;
		}
		int pat = table + 2 + k * PIECE_VECS;
		vec4 w = shape_vec(pat + 4);
		if (w.y > 0.0 && along >= w.x && along <= w.x + w.y) {
			return pat;
		}
	}
	return -1;
}

// The nearest place before `within` where a ray in a tube's core crosses from one slug into another (x; -1:
// none), and which interface (y: 16 and the slug it ends)
vec2 tube_crossing(int block, vec3 o, vec3 u, float within) {
	int s = int(shape_vec(block).x);
	int table = pieces_table(s);
	vec4 head = shape_vec(table);
	int slugs = int(shape_vec(table + 1).y);
	int first = table + 2 + int(head.x) * PIECE_VECS;
	vec2 best = vec2(within, -1.0);
	for (int j = 0; j < 15; j++) {
		if (j + 1 >= slugs) {
			break;
		}
		float ends = shape_vec(first + j).x;
		int pat = piece_at(s, ends);
		if (pat < 0) {
			continue;
		}
		float t = interface_meet(pat, head.y, ends, piece_in(pat, o), piece_way(pat, u));
		if (t > TRACE_NEAR && t < best.x && tube_medium(block, ray_point(o, u, t - TRACE_NUDGE)) != tube_medium(block, ray_point(o, u, t + TRACE_NUDGE))) {
			best = vec2(t, float(16 + j));
		}
	}
	return vec2(best.y < -0.5 ? -1.0 : best.x, best.y);
}

// an interface's normal, in the shape's frame: along its run, or about its arc
vec3 tube_normal(int block, int which) {
	int s = int(shape_vec(block).x);
	int table = pieces_table(s);
	float ends = shape_vec(table + 2 + int(shape_vec(table).x) * PIECE_VECS + which - 16).x;
	int pat = piece_at(s, ends);
	if (pat < 0) {
		return vec3(0.0, 1.0, 0.0);
	}
	vec4 w = shape_vec(pat + 4);
	float a = w.z > 0.0 ? (ends - w.x) / w.z : 0.0;
	return piece_back(pat, w.z > 0.0 ? vec3(-sin(a), 0.0, cos(a)) : vec3(0.0, 1.0, 0.0));
}

// (Stage 165, GAME_SPEC §11: A liquid's surface as a shape; lab/surface.hpp) A liquid's surface is not level where it
// meets glass. The head's thirteenth to fifteenth vec4s (e0, e1, e2): whether (0 level, 1 an edge about the level's
// cut, 2 a pool that ends at its footprint), the lowest and the highest it stands over its level; its footprint's
// half width (along the level's line) and half depth, its edge's arc's height and width at the start of that line;
// and at its end, and the footprint's middle (x, y). Whether the body holds liquid (its fourth vec4's z) says it
// too: 1 a level surface, 2 one with a shape that is nowhere under its level, 3 one that may be (a pool; mercury's).
// So a place in a body with a level surface, or under the level of one that only climbs, is asked nothing more and
// reads nothing more of the head (most places, at every surface a ray meets: the pass pays for each read there);
// and a place over the highest the surface stands, or under its lowest, no more than those two.
// An arc: from the glass, where it stands `height` over the level, to `width` from it, where it lies along the level.
const float EDGE_STEP = 1.0e-3;
// An upright edge thins to nothing against the glass: within EDGE_LEAST of the glass (cm) it stands as it does at
// that distance, so the wedge of liquid a ray crosses there is never thinner than single precision's tolerances
// tell apart (a fifth of a millimetre off the top of water's meniscus).
const float EDGE_LEAST = 5.0e-4;

float arc_over(float height, float width, float from_edge) {
	if (height == 0.0 || from_edge >= width) {
		return 0.0;
	}
	float r = (width * width + height * height) / (2.0 * abs(height));
	float reach = width - max(from_edge, 0.0);
	float high = r - sqrt(max(r * r - reach * reach, 0.0));
	return height < 0.0 ? -high : high;
}

// the surface's height over the level at a place of its footprint: `along` and `into` from its middle, as shares of
// its half axes; its edge's arc there between its two ends' by the share (1 + cos phi) / 2
float edge_over(vec4 e1, vec4 e2, float along, float into) {
	float q = sqrt(along * along + into * into);
	float share = q > 0.0 ? 0.5 * (1.0 + along / q) : 0.5;
	return arc_over(e1.z + (e2.x - e1.z) * share, e1.w + (e2.y - e1.w) * share, max((1.0 - min(q, 1.0)) * e1.x, EDGE_LEAST));
}

// how far a place stands over the liquid's surface, by the room's up (under it: less than nothing)
float edge_gap(vec4 b3, vec4 e1, vec4 e2, vec3 p) {
	float along = ((p.x - e2.z) * b3.y - (p.y - e2.w) * b3.x) / e1.x;
	return b3.x * p.x + b3.y * p.y - b3.w - edge_over(e1, e2, along, p.z / e1.y);
}

// (Stage 485, GAME_SPEC §11 What floats) which of the slabs of solids in a body's liquid off its floor holds a level (-1:
// none), and where a ray comes to the first of them nearer than `best` (the face it comes to: a slab's surfaces are level,
// and nothing but its liquid is against them)
int slab_at(int block, float level) {
	vec4 a = shape_vec(block + 15);
	vec4 b = shape_vec(block + 16);
	return level > a.x && level < a.y ? 0 : level > a.z && level < a.w ? 1 : level > b.x && level < b.y ? 2 : level > b.z && level < b.w ? 3 : -1;
}
vec2 slab_met(vec2 slab, float level, float rising, vec2 best) {
	float t = ((rising > 0.0 ? slab.x : slab.y) - level) / rising;
	return slab.y > slab.x && t > TRACE_NEAR && t < best.x ? vec2(t, 1.0) : best;
}

int inside_medium(int block, vec3 p) {
	if (shape_vec(block).y > 1.5) {
		return tube_medium(block, p); // (Stage 96) made from a path: the slug that holds the place
	}
	vec4 b3 = shape_vec(block + 3);
	vec4 b4 = shape_vec(block + 4);
	vec4 b5 = shape_vec(block + 5);
	vec4 b6 = shape_vec(block + 6);
	vec2 up = vec2(b3.x, b3.y);
	float level = up.x * p.x + up.y * p.y;
	// (Stage 645, GAME_SPEC §11 What floats) what floats stands over its liquid's surface by what of it is lighter than
	// what it displaces (r1's w: its slabs' levels their own over the surface), and the heap it stood as on its floor
	// stands on its top slab, beside its floor's own pile, where that stands as high (Stage 1752: the first speck that floats
	// took the place of a pile that stood out of its liquid)
	vec4 r0 = shape_vec(block + 18);
	vec4 r1 = shape_vec(block + 19);
	// (Stage 554: one grown into a block (b4's w over 1.5) lies to a level of its vessel's own, up its frame)
	if ((b4.w > 0.5 && (b4.w > 1.5 ? p.y : level) <= b5.z && covers(b4.w, up, p)) || (b4.w > 0.5 && b5.w > 0.0 && level - b5.z <= b5.w && inside_cone(p, up, vec2(b6.z, b6.w), b6.x, b6.y, 1.0 - (level - b5.z) / b5.w)) ||
			(r0.x > 0.0 && level > r0.w && level - r0.w <= r0.x && inside_cone(p, up, vec2(r1.x, r1.y), r0.y, r0.z, 1.0 - (level - r0.w) / r0.x))) {
		return 4;
	}
	// (Stage 165) under its surface, where that is not level; a pool, within its footprint
	bool under = level <= b3.w;
	if (b3.z > 1.5 && (!under || b3.z > 2.5)) {
		vec4 e0 = shape_vec(block + 12);
		if (level <= b3.w + e0.z && (e0.x > 1.5 || level > b3.w + e0.y)) {
			vec4 e1 = shape_vec(block + 13);
			vec4 e2 = shape_vec(block + 14);
			float along = ((p.x - e2.z) * up.y - (p.y - e2.w) * up.x) / e1.x;
			float into = p.z / e1.y;
			under = level <= b3.w + edge_over(e1, e2, along, into) && (e0.x < 1.5 || along * along + into * into <= 1.0);
		} else {
			under = level <= b3.w + e0.y; // under all of it, or over all of it
		}
	}
	if (b3.z > 0.5 && (under || r1.w > 0.5) && !(b4.x > 0.0 && level <= b3.w && b3.w - level <= b4.x && inside_cone(p, up, vec2(b5.x, b5.y), b4.y, b4.z, 1.0 - (b3.w - level) / b4.x))) {
		return slab_at(block, level) >= 0 ? 4 : under ? 2 : 3; // (Stage 485: in its liquid, a slab of what floats; Stage 645: over it too)
	}
	return 3;
}

// (Stage 460, GAME_SPEC §12.3 "A gradient bends light") A graded liquid: its index by its bands (the head's thirteenth
// vec4's w: its band table's set and one; 0: none), the truth's own (lab/optics_trace.hpp: Graded, Bend), step for step.
// In each half of a band the index's square is linear in the level: the band's own at its middle, running on toward
// its neighbour's by its own share, as its colour does by its (band_in): n^2 = a + b * level over [lo, hi]; a half's end at its stratum's
// boundary is no end of it (that boundary is the strata's surface, met as it is).
const float BEND_SAG = 2.0e-3; // how far a ray's way bends from one chord of it, cm
const int TRACE_BENDS = 24; // the chords a ray's way through a graded liquid is allowed in one shape (then straight)
struct Graded {
	float a;
	float b;
	float lo;
	float hi;
};

Graded graded_at(int block, float level, float nm) {
	Graded g;
	int table = (int(shape_vec(block + 12).w + 0.5) - 1) * ROWS_PER_SET * ROW + BANDS_ROW * ROW;
	int count = int(row_value(table));
	int e = table + 1;
	for (int j = 0; j < MAX_BANDS; j++) {
		if (j >= count) {
			break;
		}
		e = table + 1 + BAND_STRIDE * j;
		if (level < row_value(e + 2)) {
			break;
		}
	}
	float middle = row_value(e + 3);
	bool below = level < middle;
	float alpha = row_value(e + BAND_INDEX_RUNS + (below ? 0 : 1)); // (Stage 537: its index's own)
	float own = row_at(int(row_value(e)) * ROWS_PER_SET * ROW + 3 * ROW, nm);
	g.a = own * own;
	g.b = 0.0;
	if (alpha > 0.0) {
		int beside = below ? e - BAND_STRIDE : e + BAND_STRIDE; // (a column's ends run on into none)
		float other = row_at(int(row_value(beside)) * ROWS_PER_SET * ROW + 3 * ROW, nm);
		g.b = alpha * (other * other - own * own) / (row_value(beside + 3) - middle);
		g.a = own * own - g.b * middle;
	}
	g.lo = below ? row_value(e + 1) : middle;
	g.hi = below ? middle : row_value(e + 2);
	vec4 strata = shape_vec(block + 10);
	for (int j = 1; j < 4; j++) {
		if (float(j) < strata.x - 0.5) {
			g.lo = g.lo == strata[j] ? -1.0e30 : g.lo;
			g.hi = g.hi == strata[j] ? 1.0e30 : g.hi;
		}
	}
	return g;
}

// (Stage 127, GAME_SPEC §12.3: A vessel's liquids, each its own medium) The index (x) and the k (y) of a body's liquid
// at a place in it: its stratum's there, where its liquid stands in strata (the head's eleventh vec4: how many, and the
// levels where they meet from the lowest; the twelfth: each one's set of spectra, whose liquid's index row and k row
// are its own); else the body's own, as given (`block` under nought: what lies in it is not given). (Stage 460) A
// graded liquid's index is its bands' there, where it is no metal.
vec2 liquid_media(int block, vec3 p, float nm, float n_core, float k_core) {
	if (block < 0) {
		return vec2(n_core, k_core);
	}
	vec4 strata = shape_vec(block + 10);
	vec4 b3 = shape_vec(block + 3);
	float level = b3.x * p.x + b3.y * p.y;
	vec2 media = vec2(n_core, k_core);
	if (strata.x > 1.5) {
		int j = level > strata.y ? (strata.x > 2.5 && level > strata.z ? (strata.x > 3.5 && level > strata.w ? 3 : 2) : 1) : 0;
		vec4 sets = shape_vec(block + 11);
		int start = int(sets[j]) * ROWS_PER_SET * ROW;
		media = vec2(row_at(start + 3 * ROW, nm), row_at(start + LIQUID_K_ROW * ROW, nm));
	}
	if (media.y == 0.0 && shape_vec(block + 12).w > 0.5) {
		Graded g = graded_at(block, level, nm);
		media.x = sqrt(max(g.a + g.b * level, 1.0e-6));
	}
	return media;
}

// (Stage 460) One chord of a ray's way through a graded liquid: from o along u (a unit vector) it goes along
// r(tau) = o + p tau + c up tau^2, p = n u, c = b / 4 (the ray equation where n^2 is linear in the level, exactly), to
// where it reaches an end of its half (`knot`) or has bent BEND_SAG from the chord; `reach` 1e30: none (straight, and
// it reaches no end). `k`: the core's k where it stands in no strata (a metal is not graded).
struct Bend {
	vec3 chord;
	float reach;
	vec3 p;
	float c;
	float tau;
	bool knot;
};

Bend bend_from(int block, vec3 o, vec3 u, float nm, float k) {
	Bend b;
	b.chord = u;
	b.reach = 1.0e30;
	b.p = u;
	b.c = 0.0;
	b.tau = 0.0;
	b.knot = false;
	vec4 b3 = shape_vec(block + 3);
	float level = b3.x * o.x + b3.y * o.y;
	float rising = b3.x * u.x + b3.y * u.y;
	vec4 strata = shape_vec(block + 10);
	if (strata.x > 1.5) {
		int j = level > strata.y ? (strata.x > 2.5 && level > strata.z ? (strata.x > 3.5 && level > strata.w ? 3 : 2) : 1) : 0;
		k = row_at(int(shape_vec(block + 11)[j]) * ROWS_PER_SET * ROW + LIQUID_K_ROW * ROW, nm);
	}
	if (k > 0.0) {
		return b;
	}
	Graded g = graded_at(block, level + (rising > 0.0 ? TRACE_NUDGE : (rising < 0.0 ? -TRACE_NUDGE : 0.0)), nm);
	float n = sqrt(max(g.a + g.b * level, 1.0e-6));
	b.p = vec3(n * u.x, n * u.y, n * u.z);
	b.c = 0.25 * g.b;
	float v = n * rising;
	// the first tau where its level reaches an end of the half: c tau^2 + v tau + (level - end) = 0 (the stable pair)
	float knot = 1.0e30;
	for (int i = 0; i < 2; i++) {
		float end = i == 0 ? g.lo : g.hi;
		if (!(abs(end) < 1.0e29)) {
			continue;
		}
		float cc = level - end;
		float r0 = -1.0;
		float r1 = -1.0;
		if (abs(b.c) < 1.0e-14) {
			r0 = abs(v) > 1.0e-14 ? -cc / v : -1.0;
		} else {
			float disc = v * v - 4.0 * b.c * cc;
			if (disc >= 0.0) {
				float q = -0.5 * (v + (v < 0.0 ? -1.0 : 1.0) * sqrt(disc));
				r0 = q / b.c;
				r1 = q != 0.0 ? cc / q : -1.0;
			}
		}
		knot = r0 > TRACE_NEAR && r0 < knot ? r0 : knot;
		knot = r1 > TRACE_NEAR && r1 < knot ? r1 : knot;
	}
	float sag = abs(g.b) > 0.0 ? 4.0 * sqrt(BEND_SAG / abs(g.b)) : 1.0e30;
	b.knot = knot <= sag;
	b.tau = min(knot, sag);
	if (!(b.tau < 1.0e29)) {
		return b;
	}
	float t2 = b.c * b.tau * b.tau;
	vec3 d = vec3(b.p.x * b.tau + t2 * b3.x, b.p.y * b.tau + t2 * b3.y, b.p.z * b.tau);
	float chord_cm = sqrt(dot3(d, d));
	if (chord_cm > TRACE_NEAR) {
		b.reach = chord_cm;
		b.chord = vec3(d.x / chord_cm, d.y / chord_cm, d.z / chord_cm);
	}
	return b;
}

// its way at a share of the chord (0 its start, 1 its end), a unit vector
vec3 bend_way(Bend b, int block, float share) {
	vec4 b3 = shape_vec(block + 3);
	float s = 2.0 * b.c * b.tau * share;
	vec3 q = vec3(b.p.x + s * b3.x, b.p.y + s * b3.y, b.p.z);
	return q * (1.0 / sqrt(dot3(q, q)));
}

// its way on past the chord's end `at`, a knot: the momentum along the level kept, across it from the next half's
// index; turned back whole where that is too little (`back`)
struct BendOn {
	vec3 way;
	bool back;
};

BendOn bend_on(int block, Bend b, vec3 at, float nm) {
	vec4 b3 = shape_vec(block + 3);
	float s = 2.0 * b.c * b.tau;
	vec3 q = vec3(b.p.x + s * b3.x, b.p.y + s * b3.y, b.p.z);
	float across = b3.x * q.x + b3.y * q.y;
	float level = b3.x * at.x + b3.y * at.y;
	vec3 level_way = vec3(q.x - across * b3.x, q.y - across * b3.y, q.z);
	Graded next = graded_at(block, level + (across > 0.0 ? TRACE_NUDGE : (across < 0.0 ? -TRACE_NUDGE : 0.0)), nm);
	float v2 = next.a + next.b * level - dot3(level_way, level_way);
	bool back = v2 < 0.0;
	float v = back ? -across : (across < 0.0 ? -sqrt(v2) : (across > 0.0 ? sqrt(v2) : 0.0));
	vec3 w = vec3(level_way.x + v * b3.x, level_way.y + v * b3.y, level_way.z);
	BendOn on;
	on.way = w * (1.0 / sqrt(dot3(w, w)));
	on.back = back;
	return on;
}

// a place along a ray within a core's liquid where two of its strata meet (a level `at`), if the liquid is on both
// sides of it there and it is nearer than `best`
vec2 inside_between(int block, vec3 o, vec3 u, float t, float which, vec2 best) {
	if (t > TRACE_NEAR && t < best.x && inside_medium(block, ray_point(o, u, t - TRACE_NUDGE)) == 2 && inside_medium(block, ray_point(o, u, t + TRACE_NUDGE)) == 2) {
		return vec2(t, which);
	}
	return best;
}

// a place along a ray within a core, if what the ray is in changes there and it is nearer than `best` (x: the
// nearest so far; y: which surface it is on)
vec2 inside_nearer(int block, vec3 o, vec3 u, float t, float which, vec2 best) {
	if (t > TRACE_NEAR && t < best.x && inside_medium(block, ray_point(o, u, t - TRACE_NUDGE)) != inside_medium(block, ray_point(o, u, t + TRACE_NUDGE))) {
		return vec2(t, which);
	}
	return best;
}

// (Stage 645) a place a ray meets the heap of what floats, its cone's own nappe between its base and its apex (`over`:
// how far the ray's start stands over its base, by the room's up; `height` the cone's): it goes into the solid or out
vec2 raft_met(float t, float over, float rising, float height, vec2 best) {
	float at = over + rising * t;
	return t > TRACE_NEAR && t < best.x && at > 0.0 && at < height ? vec2(t, 9.0) : best;
}

// the two places a ray meets a cone (q^2 + w^2 = h^2, each straight along the ray): x and y, or -1
vec2 cone_meets(vec3 o, vec3 u, vec2 up, vec2 middle, float across, float deep, float h0, float h1) {
	if (!(across > 0.0) || !(deep > 0.0)) {
		return vec2(-1.0, -1.0);
	}
	float q0 = ((o.x - middle.x) * up.y - (o.y - middle.y) * up.x) / across;
	float q1 = (u.x * up.y - u.y * up.x) / across;
	float w0 = o.z / deep;
	float w1 = u.z / deep;
	float a = q1 * q1 + w1 * w1 - h1 * h1;
	float b = 2.0 * (q0 * q1 + w0 * w1 - h0 * h1);
	float c = q0 * q0 + w0 * w0 - h0 * h0;
	if (abs(a) < 1.0e-14) {
		return vec2(abs(b) > 1.0e-14 ? -c / b : -1.0, -1.0);
	}
	float disc = b * b - 4.0 * a * c;
	if (disc < 0.0) {
		return vec2(-1.0, -1.0);
	}
	float q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * sqrt(disc));
	return vec2(q / a, q != 0.0 ? c / q : -1.0);
}

// the two places a ray meets a ring of a footprint (its own measure's circle of radius r): x and y, or -1
vec2 ring_meets(float a0, float a1, float w0, float w1, float r) {
	float a = a1 * a1 + w1 * w1;
	float b = 2.0 * (a0 * a1 + w0 * w1);
	float c = a0 * a0 + w0 * w0 - r * r;
	float disc = b * b - 4.0 * a * c;
	if (!(a > 1.0e-14) || disc < 0.0) {
		return vec2(-1.0, -1.0);
	}
	return vec2((-b - sqrt(disc)) / (2.0 * a), (-b + sqrt(disc)) / (2.0 * a));
}

// (Stage 165) Where a ray in a core crosses its liquid's surface's edge (7), or a pool's end (8), nearer than `best`.
// Over the footprint the surface is a height over the level that changes only in the ring its edge's arc is wide:
// along the ray, the places where it enters and leaves that ring and the footprint part stretches in each of which
// it crosses the surface once at most but for a graze. In each, and in its halves, a change of side is found and
// halved to the place.
// (Stage 1100, O9) half the bracket the edge's crossing was last found to (26 halvings): the crossing is within it of the
// point told, on either side. A ray that leaves that point (turned back, or on through it) is as far off the edge as that
// along the way it came, and comes back across it within that over how steeply it leaves: no crossing nearer than that
// is told, the next search's own start (edge_skip, taken by it). At a grazing turn one was, a crossing of no length.
OPTICS_THREAD float edge_settle = 0.0;
OPTICS_THREAD float edge_skip = 0.0;
vec2 edge_crossing(int block, vec3 o, vec3 u, float level, float rising, vec2 nearest) {
	vec2 best = nearest;
	vec4 b3 = shape_vec(block + 3);
	vec4 e0 = shape_vec(block + 12);
	// where the ray is between the lowest and the highest the surface stands (a pool: from its floor)
	float lowest = b3.w + e0.y;
	float highest = b3.w + e0.z;
	float from = max(TRACE_NEAR, edge_skip);
	edge_skip = 0.0;
	float to = best.x;
	if (abs(rising) > 1.0e-14) {
		float t_low = (lowest - level) / rising;
		float t_high = (highest - level) / rising;
		from = max(from, min(t_low, t_high) - TRACE_NEAR);
		to = min(to, max(t_low, t_high) + TRACE_NEAR);
	} else if (level < lowest || level > highest) {
		return best;
	}
	if (!(to > from)) {
		return best;
	}
	vec4 e1 = shape_vec(block + 13);
	vec4 e2 = shape_vec(block + 14);
	float a0 = ((o.x - e2.z) * b3.y - (o.y - e2.w) * b3.x) / e1.x;
	float a1 = (u.x * b3.y - u.y * b3.x) / e1.x;
	float w0 = o.z / e1.y;
	float w1 = u.z / e1.y;
	float flat_within = max(1.0 - max(e1.w, e2.y) / e1.x, 0.0);
	vec2 ring_in = ring_meets(a0, a1, w0, w1, flat_within);
	vec2 ring_out = ring_meets(a0, a1, w0, w1, 1.0);
	vec2 ring_far = ring_meets(a0, a1, w0, w1, 3.0);
	// (What the ray is in changes at each of these by what they are: asked of the surface itself, not of
	// inside_medium on either side. Each asking there is the whole of inside_medium written out again, and the pass
	// pays for its length at every pixel, Stage 165's measure.)
	if (e0.x > 1.5) { // a pool ends at its footprint, where the ray is under its surface there
		if (ring_out.x > TRACE_NEAR && ring_out.x < best.x && edge_gap(b3, e1, e2, ray_point(o, u, ring_out.x)) <= 0.0) {
			best = vec2(ring_out.x, 8.0);
		}
		if (ring_out.y > TRACE_NEAR && ring_out.y < best.x && edge_gap(b3, e1, e2, ray_point(o, u, ring_out.y)) <= 0.0) {
			best = vec2(ring_out.y, 8.0);
		}
	}
	// and no further than well past the footprint
	to = ring_far.y > 0.0 ? min(ring_far.y, to) : to;
	if (!(to > from) || to > 1.0e30) {
		return best;
	}
	float here = from;
	float gap_here = edge_gap(b3, e1, e2, ray_point(o, u, here));
	for (int i = 0; i < 8; i++) {
		if (!(here < to)) {
			break;
		}
		float next = to;
		if (ring_in.x > here + TRACE_NEAR && ring_in.x < next) {
			next = ring_in.x;
		}
		if (ring_in.y > here + TRACE_NEAR && ring_in.y < next) {
			next = ring_in.y;
		}
		if (ring_out.x > here + TRACE_NEAR && ring_out.x < next) {
			next = ring_out.x;
		}
		if (ring_out.y > here + TRACE_NEAR && ring_out.y < next) {
			next = ring_out.y;
		}
		// (a stretch within the ring's inner circle is over the level part of the surface: the level's own to meet,
		// surface 0, and not this one's too)
		float along_mid = a0 + a1 * 0.5 * (here + next);
		float into_mid = w0 + w1 * 0.5 * (here + next);
		bool level_part = along_mid * along_mid + into_mid * into_mid < flat_within * flat_within;
		for (int part = 0; part < 2; part++) {
			float stop = part == 0 ? 0.5 * (here + next) : next;
			float gap_stop = edge_gap(b3, e1, e2, ray_point(o, u, stop));
			if (!level_part && (gap_here > 0.0) != (gap_stop > 0.0)) {
				float lo = here;
				float hi = stop;
				for (int k = 0; k < 26; k++) { // (a float has no more to give)
					float mid = 0.5 * (lo + hi);
					if ((edge_gap(b3, e1, e2, ray_point(o, u, mid)) > 0.0) == (gap_here > 0.0)) {
						lo = mid;
					} else {
						hi = mid;
					}
				}
				// (a pool's surface is met within its footprint alone)
				float at = 0.5 * (lo + hi);
				float along_at = a0 + a1 * at;
				float into_at = w0 + w1 * at;
				if (at > TRACE_NEAR && at < best.x && (e0.x < 1.5 || along_at * along_at + into_at * into_at <= 1.0)) {
					best = vec2(at, 7.0);
					edge_settle = 0.5 * (hi - lo);
				}
			}
			here = stop;
			gap_here = gap_stop;
		}
	}
	return best;
}

// The nearest place before `within` where a ray in a core crosses from one thing into another (x; -1: none),
// and which surface that is (y: 0 the liquid's level, 1 the sediment's, 2 the vortex's cone, 3 the pile's; Stage 127:
// 4 to 6 the boundaries between its liquid's strata, from the lowest; Stage 165: 7 its surface's edge, 8 a pool's end).
vec2 inside_crossing(int block, vec3 o, vec3 u, float within) {
	if (shape_vec(block).y > 1.5) {
		return tube_crossing(block, o, u, within);
	}
	vec4 b3 = shape_vec(block + 3);
	vec4 b4 = shape_vec(block + 4);
	vec4 b5 = shape_vec(block + 5);
	vec4 b6 = shape_vec(block + 6);
	vec2 up = vec2(b3.x, b3.y);
	float level = up.x * o.x + up.y * o.y;
	float rising = up.x * u.x + up.y * u.y;
	vec2 best = vec2(within, -1.0);
	if (b3.z > 0.5 && abs(rising) > 1.0e-14) {
		best = inside_nearer(block, o, u, (b3.w - level) / rising, 0.0, best);
	}
	float over = b4.w > 1.5 ? u.y : rising; // (Stage 554: a block's top, across its vessel's axis)
	if (b4.w > 0.5 && abs(over) > 1.0e-14) {
		best = inside_nearer(block, o, u, (b5.z - (b4.w > 1.5 ? o.y : level)) / over, 1.0, best);
	}
	if (b3.z > 0.5 && abs(rising) > 1.0e-14) { // (Stage 485)
		vec4 a = shape_vec(block + 15);
		vec4 b = shape_vec(block + 16);
		best = slab_met(vec2(a.x, a.y), level, rising, best);
		best = slab_met(vec2(a.z, a.w), level, rising, best);
		best = slab_met(vec2(b.x, b.y), level, rising, best);
		best = slab_met(vec2(b.z, b.w), level, rising, best);
	}
	if (b3.z > 0.5 && b4.x > 0.0) {
		vec2 meets = cone_meets(o, u, up, vec2(b5.x, b5.y), b4.y, b4.z, 1.0 - (b3.w - level) / b4.x, rising / b4.x);
		best = inside_nearer(block, o, u, meets.x, 2.0, best);
		best = inside_nearer(block, o, u, meets.y, 2.0, best);
	}
	if (b4.w > 0.5 && b5.w > 0.0) {
		vec2 meets = cone_meets(o, u, up, vec2(b6.z, b6.w), b6.x, b6.y, 1.0 - (level - b5.z) / b5.w, -rising / b5.w);
		best = inside_nearer(block, o, u, meets.x, 3.0, best);
		best = inside_nearer(block, o, u, meets.y, 3.0, best);
	}
	if (b3.z > 0.5) { // (Stage 645) the heap of what floats
		vec4 r0 = shape_vec(block + 18);
		if (r0.x > 0.0) {
			vec4 r1 = shape_vec(block + 19);
			vec2 meets = cone_meets(o, u, up, vec2(r1.x, r1.y), r0.y, r0.z, 1.0 - (level - r0.w) / r0.x, -rising / r0.x);
			best = raft_met(meets.x, level - r0.w, rising, r0.x, best);
			best = raft_met(meets.y, level - r0.w, rising, r0.x, best);
		}
	}
	vec4 strata = shape_vec(block + 10);
	if (b3.z > 0.5 && strata.x > 1.5 && abs(rising) > 1.0e-14) {
		best = inside_between(block, o, u, (strata.y - level) / rising, 4.0, best);
		if (strata.x > 2.5) {
			best = inside_between(block, o, u, (strata.z - level) / rising, 5.0, best);
		}
		if (strata.x > 3.5) {
			best = inside_between(block, o, u, (strata.w - level) / rising, 6.0, best);
		}
	}
	if (b3.z > 1.5) {
		best = edge_crossing(block, o, u, level, rising, best);
	}
	return vec2(best.y < -0.5 ? -1.0 : best.x, best.y);
}

// the normal of a surface within a core, at a place on it
vec3 inside_normal(int block, int which, vec3 p) {
	if (which >= 16) {
		return tube_normal(block, which);
	}
	vec4 b3 = shape_vec(block + 3);
	vec2 up = vec2(b3.x, b3.y);
	if (which == 7 || which == 8) { // (Stage 165) its surface's edge: up, less how its height goes across; a pool's end: outward
		vec4 e1 = shape_vec(block + 13);
		vec4 e2 = shape_vec(block + 14);
		float along = ((p.x - e2.z) * up.y - (p.y - e2.w) * up.x) / e1.x;
		float into = p.z / e1.y;
		if (which == 8) {
			return vec3(2.0 * along * up.y / e1.x, -2.0 * along * up.x / e1.x, 2.0 * into / e1.y);
		}
		float by_along = (edge_over(e1, e2, along + EDGE_STEP, into) - edge_over(e1, e2, along - EDGE_STEP, into)) / (2.0 * EDGE_STEP);
		float by_into = (edge_over(e1, e2, along, into + EDGE_STEP) - edge_over(e1, e2, along, into - EDGE_STEP)) / (2.0 * EDGE_STEP);
		return vec3(up.x - by_along * up.y / e1.x, up.y + by_along * up.x / e1.x, -by_into / e1.y);
	}
	if (which < 2 || (which >= 4 && which != 9)) { // (a level surface: the top, the sediment's, a boundary between strata)
		return vec3(up.x, up.y, 0.0);
	}
	vec4 b4 = shape_vec(block + 4);
	vec4 b5 = shape_vec(block + 5);
	vec4 b6 = shape_vec(block + 6);
	bool vortex = which == 2;
	if (which == 9) { // (Stage 645) the heap of what floats, as the sediment's pile
		vec4 r0 = shape_vec(block + 18);
		vec4 r1 = shape_vec(block + 19);
		b5 = vec4(b5.x, b5.y, r0.w, r0.x);
		b6 = vec4(r0.y, r0.z, r1.x, r1.y);
	}
	vec2 middle = vortex ? vec2(b5.x, b5.y) : vec2(b6.z, b6.w);
	float across = vortex ? b4.y : b6.x;
	float deep = vortex ? b4.z : b6.y;
	float level = up.x * p.x + up.y * p.y;
	float q = ((p.x - middle.x) * up.y - (p.y - middle.y) * up.x) / across;
	float w = p.z / deep;
	float h = vortex ? 1.0 - (b3.w - level) / b4.x : 1.0 - (level - b5.z) / b5.w;
	float slope = vortex ? 1.0 / b4.x : -1.0 / b5.w;
	// the gradient of q^2 + w^2 - h^2
	return vec3(2.0 * q * up.y / across - 2.0 * h * slope * up.x, -2.0 * q * up.x / across - 2.0 * h * slope * up.y, 2.0 * w / deep);
}

bool patch_within(int at, vec3 p) {
	if (trace_sweep > 0.0) { // (Stage 96) about its piece's y, from x toward z
		float around = atan(p.z, p.x);
		if (around < -TRACE_SLACK || around > trace_sweep + TRACE_SLACK) {
			return false;
		}
	}
	vec4 hr = shape_vec(at + 2);
	vec4 box = shape_vec(at + 3);
	if (!(p.x >= box.x - TRACE_SLACK && p.x <= box.y + TRACE_SLACK && p.y >= hr.x - TRACE_SLACK && p.y <= hr.y + TRACE_SLACK && p.z >= box.z - TRACE_SLACK && p.z <= box.w + TRACE_SLACK)) {
		return false;
	}
	float kind = shape_vec(at + 1).w;
	bool torus = kind > 0.5 && kind < 1.5; // (Stage 172: 2 is a stream's surface, bounded as a quadric is)
	if (hr.z > 0.0 || hr.w < 1.0e29 || torus) {
		float rho = sqrt(p.x * p.x + p.z * p.z);
		if (rho < hr.z - TRACE_SLACK || rho > hr.w + TRACE_SLACK) {
			return false;
		}
		if (torus) {
			// on its own arc of the circle: how far round from the arc's start, in [0, 2 pi)
			vec4 ring = shape_vec(at + 4);
			float turn = 6.283185307179586;
			float d = atan(p.y - ring.y, rho - ring.x) - ring.w;
			d = d - turn * floor(d / turn);
			d = d > turn - TRACE_SLACK ? d - turn : d;
			return d <= shape_vec(at + 5).x - ring.w + TRACE_SLACK;
		}
	}
	return true;
}

// The real roots of x^4 + A x^3 + B x^2 + C x + D, in rising order, 1e30 for each it has not (Stage 33), in
// closed form (Ferrari's way): about the mean of its roots it is y^4 + p y^2 + q y + r, the product of
// y^2 + m y + k and y^2 - m y + l, where m^2 is a root of the cubic z^3 + 2 p z^2 + (p^2 - 4 r) z - q^2 (its
// largest, which is never below zero), k and l from p, q and m. Nothing is stepped or halved: a pixel's cost on
// the GPU is what the pixels run with it could do, and a search that runs until it is done there made five
// sixths of the pass's whole cost (measured). A quadratic's roots that just fail to be real are given as one
// (`rough`: how far below zero its discriminant may be, for the arithmetic's own error): what follows a root
// makes it exact, or finds it is none.
#ifndef STREAM_HALVES
#define STREAM_HALVES 22
#endif
#ifndef STREAM_NUDGE
#define STREAM_NUDGE 1.0e-3
#endif
#ifndef TRACE_ROUGH
#define TRACE_ROUGH 1.0e-4
#endif
vec4 quartic_roots(float A, float B, float C, float D) {
	float A2 = A * A;
	float p = B - 0.375 * A2;
	float q = C - 0.5 * A * B + 0.125 * A2 * A;
	float r = D - 0.25 * A * C + 0.0625 * A2 * B - 0.01171875 * A2 * A2;
	float a2 = 2.0 * p;
	float a1 = p * p - 4.0 * r;
	float a0 = -q * q;
	// the cubic's largest root: about -a2 / 3 it is v^3 + P v + Q
	float P = a1 - a2 * a2 / 3.0;
	float Q = 2.0 * a2 * a2 * a2 / 27.0 - a2 * a1 / 3.0 + a0;
	float half_q = 0.5 * Q;
	float third_p = P / 3.0;
	float disc = half_q * half_q + third_p * third_p * third_p;
	float v = 0.0;
	if (disc > 0.0) {
		float cube = pow(abs(half_q) + sqrt(disc), 1.0 / 3.0);
		float first = half_q > 0.0 ? -cube : cube;
		v = cube > 0.0 ? first - third_p / first : 0.0;
	} else {
		float m = sqrt(max(-third_p, 0.0));
		v = m > 0.0 ? 2.0 * m * cos(acos(clamp(-half_q / (m * m * m), -1.0, 1.0)) / 3.0) : 0.0;
	}
	float z = v - a2 / 3.0;
	// (one of Newton's steps on the cubic itself: the closed form loses digits where its roots are close)
	float slope = (3.0 * z + 2.0 * a2) * z + a1;
	if (slope != 0.0) {
		z = z - (((z + a2) * z + a1) * z + a0) / slope;
	}
	z = max(z, 0.0);
	vec4 roots = vec4(1.0e30, 1.0e30, 1.0e30, 1.0e30);
	float scale = abs(p) + abs(z) + sqrt(abs(r));
	if (z > 1.0e-12 * scale && scale > 0.0) {
		float m = sqrt(z);
		float k = 0.5 * (p + z - q / m);
		float l = 0.5 * (p + z + q / m);
		float d1 = z - 4.0 * k;
		float d2 = z - 4.0 * l;
		float slack = TRACE_ROUGH * scale;
		if (d1 >= -slack) {
			// y^2 + m y + k (the pair without cancellation)
			float h = -0.5 * (m + sqrt(max(d1, 0.0)));
			roots.x = h;
			roots.y = h != 0.0 ? k / h : 0.0;
		}
		if (d2 >= -slack) {
			// y^2 - m y + l
			float h = 0.5 * (m + sqrt(max(d2, 0.0)));
			roots.z = h;
			roots.w = h != 0.0 ? l / h : 0.0;
		}
	} else {
		// no y to the first power: a quadratic in y^2
		float dw = p * p - 4.0 * r;
		if (dw >= -TRACE_ROUGH * (p * p + abs(r))) {
			float root = sqrt(max(dw, 0.0));
			float w0 = 0.5 * (-p - root);
			float w1 = 0.5 * (-p + root);
			if (w0 >= 0.0) {
				roots.x = -sqrt(w0);
				roots.y = sqrt(w0);
			}
			if (w1 >= 0.0) {
				roots.z = -sqrt(w1);
				roots.w = sqrt(w1);
			}
		}
	}
	// back from about their mean, and in order (unused ones stay last)
	float shift = -0.25 * A;
	roots = vec4(roots.x < 1.0e29 ? roots.x + shift : 1.0e30, roots.y < 1.0e29 ? roots.y + shift : 1.0e30, roots.z < 1.0e29 ? roots.z + shift : 1.0e30, roots.w < 1.0e29 ? roots.w + shift : 1.0e30);
	float lo1 = min(roots.x, roots.y);
	float hi1 = max(roots.x, roots.y);
	float lo2 = min(roots.z, roots.w);
	float hi2 = max(roots.z, roots.w);
	float mid1 = max(lo1, lo2);
	float mid2 = min(hi1, hi2);
	return vec4(min(lo1, lo2), min(mid1, mid2), max(mid1, mid2), max(hi1, hi2));
}

// A torus patch's nearest crossing after `after` and before `before`, within its bounds (Stage 33). Along the
// ray the torus is a quartic in the distance along it, taken from where the ray is nearest the axis (its roots
// lie about there: no cancellation from a far origin); or (Stage 96), for a ray that goes more along the axis than
// across it, from where it is level with the tube's circle (a tube's turn lying in the screen's plane has the eye's
// own axis: the place nearest the axis is then far off, at the limit nowhere, and in single precision a piece's
// frame leaves a ray straight along the axis a hundred-millionth across it: some hundred million centimetres off).
// Its roots in closed form; each that may lie in a span
// of the ray within the patch's rings and heights is then made exact by three of Newton's steps on the
// distance to the torus itself (the distance from the circle its tube is about, less the tube's radius: far
// better kept in single precision than the quartic), and is a crossing if that distance is then nothing.
float torus_meet(int at, vec3 o, vec3 u, float after, float before) {
#ifdef OPTICS_WORK_HOOK
	OPTICS_WORK_HOOK(3);
#endif
	vec4 hr = shape_vec(at + 2);
	vec4 ring = shape_vec(at + 4);
	float r0 = max(0.0, hr.z - TRACE_SLACK);
	float r1 = hr.w + TRACE_SLACK;
	float a = u.x * u.x + u.z * u.z;
	float b = 2.0 * (o.x * u.x + o.z * u.z);
	float c = o.x * o.x + o.z * o.z;
	bool along = a < 0.5 && abs(u.y) > 1.0e-18;
	float level = along ? (ring.y - o.y) / u.y : 0.0;
	if (along) {
		// (its stretches within the rings too, counted from there)
		vec3 pl = ray_point(o, u, level);
		b = 2.0 * (pl.x * u.x + pl.z * u.z);
		c = pl.x * pl.x + pl.z * pl.z;
	}
	vec4 span = vec4(1.0, 0.0, 1.0, 0.0); // two stretches of the ray, each empty
	if (a < 1.0e-18) {
		if (!(c < r0 * r0 || c > r1 * r1)) {
			span = vec4(-1.0e30, 1.0e30, 1.0, 0.0);
		}
	} else {
		float disc1 = b * b - 4.0 * a * (c - r1 * r1);
		if (disc1 > 0.0) {
			float s1 = sqrt(disc1);
			float disc0 = b * b - 4.0 * a * (c - r0 * r0);
			if (r0 <= 0.0 || disc0 <= 0.0) {
				span = vec4((-b - s1) / (2.0 * a), (-b + s1) / (2.0 * a), 1.0, 0.0);
			} else {
				float s0 = sqrt(disc0);
				span = vec4((-b - s1) / (2.0 * a), (-b - s0) / (2.0 * a), (-b + s0) / (2.0 * a), (-b + s1) / (2.0 * a));
			}
		}
	}
	if (along) {
		span = vec4(span.x + level, span.y + level, span.z + level, span.w + level);
	}
	float y0 = -1.0e30;
	float y1 = 1.0e30;
	if (abs(u.y) > 1.0e-18) {
		float ya = (hr.x - TRACE_SLACK - o.y) / u.y;
		float yb = (hr.y + TRACE_SLACK - o.y) / u.y;
		y0 = min(ya, yb);
		y1 = max(ya, yb);
	} else if (o.y < hr.x - TRACE_SLACK || o.y > hr.y + TRACE_SLACK) {
		return -1.0;
	}
	float lo0 = max(max(span.x, after), y0);
	float hi0 = min(min(span.y, before), y1);
	float lo1 = max(max(span.z, after), y0);
	float hi1 = min(min(span.w, before), y1);
	if (!(hi0 > lo0) && !(hi1 > lo1)) {
		return -1.0;
	}
#ifdef OPTICS_WORK_HOOK
	OPTICS_WORK_HOOK(4);
#endif
	// from where the ray is nearest the axis (straight along the axis: from level with the tube's circle)
	float tc = along ? level : (a > 1.0e-18 ? -0.5 * b / a : 0.0);
	vec3 pc = ray_point(o, u, tc);
	float dy = pc.y - ring.y;
	float m2 = ring.x * ring.x;
	float a1 = 2.0 * (pc.x * u.x + pc.z * u.z);
	float a0 = pc.x * pc.x + pc.z * pc.z;
	float q2 = a + u.y * u.y;
	float q1 = a1 + 2.0 * dy * u.y;
	float q0 = a0 + dy * dy + m2 - ring.z * ring.z;
	float c4 = q2 * q2;
	if (!(c4 > 0.0)) {
		return -1.0;
	}
	vec4 roots = quartic_roots(2.0 * q2 * q1 / c4, (q1 * q1 + 2.0 * q2 * q0 - 4.0 * m2 * a) / c4, (2.0 * q1 * q0 - 4.0 * m2 * a1) / c4, (q0 * q0 - 4.0 * m2 * a0) / c4);
	float near = 0.05 * (ring.x + ring.z); // how far a root in closed form may be from where it is
	for (int i = 0; i < 4; i++) {
		float s = i == 0 ? roots.x : (i == 1 ? roots.y : (i == 2 ? roots.z : roots.w));
		float rough = tc + s;
		if (s > 1.0e29 || !((rough > lo0 - near && rough < hi0 + near) || (rough > lo1 - near && rough < hi1 + near))) {
			continue;
		}
#ifdef OPTICS_WORK_HOOK
		OPTICS_WORK_HOOK(5);
#endif
		float off = 0.0;
		for (int j = 0; j < 4; j++) {
			float rho = sqrt(max((a * s + a1) * s + a0, 0.0));
			float rise = dy + u.y * s;
			float from = sqrt((rho - ring.x) * (rho - ring.x) + rise * rise);
			off = from - ring.z;
			if (j == 3 || !(rho > 0.0) || !(from > 0.0)) {
				break;
			}
			float slope = ((rho - ring.x) * (a * s + 0.5 * a1) / rho + rise * u.y) / from;
			if (abs(slope) < 1.0e-6) {
				break;
			}
			s = s - clamp(off / slope, -near, near);
		}
		float t = tc + s;
		if (abs(off) <= 8.0 * TRACE_SLACK && t > after && t < before && ((t >= lo0 && t <= hi0) || (t >= lo1 && t <= hi1)) && patch_within(at, ray_point(o, u, t))) {
			return t;
		}
	}
	return -1.0;
}

// what becomes of one ray in one shape: where it last was and which way it went on (cm, the shape's frame),
// what its surfaces passed, its path in the core, how far it went before it met the shape, its route
#ifndef OPTICS_THREAD
#define OPTICS_THREAD
#endif
// How far down the screen a place of the shape's own frame is, from the frame's origin (Stage 33; trace_body
// sets it): a ray keeps the rows of the screen between which it meets the shape's surfaces and what lies in it
// (Traced.span), so that a change of what lies in a body is known to pass a ray by.
OPTICS_THREAD vec2 trace_level = vec2(0.0, 0.0);
// (Stage 1818, GAME_SPEC §12.3 the Stage 248 clause) A span is two ranges of rows, of a ray's crossings of bodies that
// something lies in: x to y, those of wide bodies (a bath, a beaker: span_side, by the body's own shape); z to w, those of
// narrow ones (a tube). A change of what lies in a body is met only by rays that cross that body on the rows that changed: a
// wide body's (a pixel's zone) is held against x to y, a narrow one's (zone_b) against z to w. A ray seen through a bath
// crosses it from its surface to its floor, and in one range with a tube's its rows took in every tube's change (TDD 1818).
// A crossing of a body not known (-1) is in both. span_body: the body trace_body traces (a group's members are the bodies
// after its root).
OPTICS_THREAD int span_body = -1;
// which range a body's crossings are in (optics_compose, its vec 8's y): 1, a wide one's (WIDE_CM across); 0, a narrow
// one's; 2, both: what is no vessel
float span_side(int body) {
	return body < 0 ? 2.0 : shape_vec(body * SHAPE_BLOCK + 8).y;
}
vec4 span_none() {
	return vec4(1.0e30, -1.0e30, 1.0e30, -1.0e30);
}
vec4 span_union(vec4 a, vec4 b) {
	return vec4(min(a.x, b.x), max(a.y, b.y), min(a.z, b.z), max(a.w, b.w));
}
// a crossing at `row` in body `body` (-1: not known, taken as one behind)
vec4 span_row(vec4 s, float row, int body) {
	float side = span_side(body);
	bool wide = side > 0.5;
	bool narrow = side < 0.5 || side > 1.5;
	return vec4(wide ? min(s.x, row) : s.x, wide ? max(s.y, row) : s.y, narrow ? min(s.z, row) : s.z, narrow ? max(s.w, row) : s.w);
}
// a crossing at `row` in a complex: in the member whose surface it met, and in each the chord that ends there lay in
// (`here`, its medium in each before the crossing): a chord in a bath's water ends at a tube's wall, and one in a tube's air
// goes out of its open mouth, where no surface says so, and ends at another body's
vec4 span_group(vec4 s, float row, int root, vec4 here, int hit) {
	vec4 t = s;
	for (int m = 0; m < 4; m++) {
		if (m == hit || here[m] > 0.5) {
			t = span_row(t, row, root + m);
		}
	}
	return t;
}
// whether rows and a zone are apart: a row and a quarter of the rows' own spread between (Stage 248), or no rows
bool rows_apart(vec2 rows, vec2 zone) {
	float beside = 1.0 + 0.25 * max(rows.y - rows.x, 0.0);
	return rows.y < rows.x || rows.y + beside < zone.x || rows.x - beside > zone.y;
}
// whether a span is apart from a pixel's two zones
bool span_apart(vec4 span, vec2 zone, vec2 zone_b) {
	return rows_apart(vec2(span.x, span.y), zone) && rows_apart(vec2(span.z, span.w), zone_b);
}
// a record's span (its vec's x and y)
vec4 span_of(vec4 passed) {
	vec2 a = span_unpack(passed.x);
	vec2 b = span_unpack(passed.y);
	return vec4(a.x, a.y, b.x, b.y);
}
// a record's vec with its span and `span` as one, its z and w as they were
vec4 span_into(vec4 passed, vec4 span) {
	vec4 s = span_union(span_of(passed), span);
	return vec4(span_pack(vec2(s.x, s.y)), span_pack(vec2(s.z, s.w)), passed.z, passed.w);
}

// (Stage 1429, GAME_SPEC §12.3) A wall's absorption in the visible (a balloon's latex) is read at each wavelength, as a
// liquid's is from its chord: the tracers carry the path in the glass (Traced's glass) and what its surfaces passed without
// it, and a ray's or a beam's reading takes exp(-alpha(nm) path) of that at its own wavelength (glass_kept). Folded into what
// the surfaces passed, a beam read at one node of its stretch (the GPU's limits) took one number for every wavelength. In the
// long-wave glass is all but opaque, and its rays end in it: folded in, as before.
bool glass_carried() {
	return band_range != 1;
}
// what the surfaces passed and the glass took in, its path's absorption at this wavelength taken (alpha per cm, path cm)
vec2 glass_kept(float pass, float absorbed, float alpha, float path) {
	float kept = exp(-alpha * path);
	return vec2(pass * kept, absorbed + pass * (1.0 - kept));
}

struct Traced {
	vec4 span; // (Stage 1818: its rows in wide bodies, x to y; in narrow ones, z to w)
	vec3 at;
	vec3 toward;
	float pass;
	float absorbed; // what its glass took in (Stage 46: glass is opaque in the long-wave)
	float turned; // what its surfaces turned away (pass + absorbed + turned = 1: O22)
	// (Stage 109) of that, the first clear surface's (the beam's mirror: what it shows of the room is read there), where it
	// was turned back and which way it went (the body's frame)
	float m_share;
	vec3 m_at;
	vec3 m_toward;
	int m_member; // (in a group: whose surface it was)
	// (Stage 133) a later clear surface's branch it keeps (a beam's ray the strongest, a correction's one drawn by its
	// share): its share, all the later surfaces' shares together, where, which way, the media each member held it in on
	// the side it came from (the body's frame), and whose surface (a branch is the tracer started there again)
	float s_share;
	float s_total;
	vec3 s_at;
	vec3 s_toward;
	vec4 s_here;
	int s_member;
	float chord;
	float glass; // (Stage 1429) its path in its glass, cm, whose absorption is read at each wavelength (the visible; glass_carried)
	float first;
	uint route;
	int meetings;
	bool left;
	bool solid; // it ended in the sediment (Stage 30)
#ifdef OPTICS_GROUPS
	// (Stage 83) a group's: each member's own (what its surfaces passed and turned away, what it took in, its core's chord
	// in its own cm, its meetings, its route), the members in the order the ray first met them (-1 after the last), how
	// many it met, and the one in whose sediment it ended (-1: none). The scalars above are the first member's. (Stage
	// 114: only where groups are compiled)
	vec4 g_pass;
	vec4 g_absorbed;
	vec4 g_turned;
	vec4 g_chord;
	vec4 g_gas; // (Stage 382) its core's chord in the gas over what lies in it (medium 3), its own cm
	vec4 g_glass; // (Stage 1429) its path in its glass, its own cm (glass_carried)
	vec4 g_meetings;
	vec4 g_order;
	int g_met;
	int g_solid;
	uint g_r0;
	uint g_r1;
	uint g_r2;
	uint g_r3;
#endif
};

#ifdef OPTICS_GROUPS
// (Stage 83) a member's route, one more mark on it
Traced route_mark(Traced r, int m, uint mark) {
	if (m == 0) {
		r.g_r0 = r.g_r0 * uint(31) + mark;
	} else if (m == 1) {
		r.g_r1 = r.g_r1 * uint(31) + mark;
	} else if (m == 2) {
		r.g_r2 = r.g_r2 * uint(31) + mark;
	} else {
		r.g_r3 = r.g_r3 * uint(31) + mark;
	}
	return r;
}

uint route_of(Traced r, int m) {
	return m == 0 ? r.g_r0 : (m == 1 ? r.g_r1 : (m == 2 ? r.g_r2 : r.g_r3));
}

// a member met: the first time, the next in the order
Traced member_met(Traced r, int m) {
	if (r.g_meetings[m] < 0.5) {
		r.g_order[r.g_met] = float(m);
		r.g_met = r.g_met + 1;
	}
	r.g_meetings[m] = r.g_meetings[m] + 1.0;
	return r;
}
#endif

float trace_index(int medium, float n_glass, float n_core) {
	return medium == 1 ? n_glass : (medium == 2 ? n_core : 1.0);
}

// (`block`: the body's place in the shapes' head, if what lies in its core is given there; else -1, and its core
// is one thing, of the index n_core)
// (`alpha_glass`, `alpha_core`: the glass's absorption per cm, and the core's where the core is glass, a prism's;
// Stage 46)
// Fresnel's unpolarised reflectance onto a metal (Stage 78; Born and Wolf §13.2): from a clear medium of index n1 onto
// one of n2 + i k2, the light arriving at cos_i; complex arithmetic by hand, a vec2 a number (the truth's is the core's
// chem::optics::fresnel_reflectance, written apart)
vec2 cx_mul(vec2 a, vec2 b) {
	return vec2(a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x);
}
vec2 cx_div(vec2 a, vec2 b) {
	float d = b.x * b.x + b.y * b.y;
	return vec2((a.x * b.x + a.y * b.y) / d, (a.y * b.x - a.x * b.y) / d);
}
vec2 cx_root(vec2 a) {
	float m = sqrt(a.x * a.x + a.y * a.y);
	float re = sqrt(max(0.0, 0.5 * (m + a.x)));
	float im = sqrt(max(0.0, 0.5 * (m - a.x)));
	return vec2(re, a.y < 0.0 ? -im : im);
}
float metal_reflectance(float n1, float n2, float k2, float cos_i) {
	vec2 a = vec2(n1, 0.0);
	vec2 b = vec2(n2, k2);
	vec2 ci = vec2(cos_i, 0.0);
	vec2 ratio = cx_div(a, b);
	vec2 r2 = cx_mul(ratio, ratio);
	vec2 ct = cx_root(vec2(1.0 - r2.x * (1.0 - cos_i * cos_i), -r2.y * (1.0 - cos_i * cos_i)));
	vec2 a_ci = cx_mul(a, ci);
	vec2 b_ct = cx_mul(b, ct);
	vec2 b_ci = cx_mul(b, ci);
	vec2 a_ct = cx_mul(a, ct);
	vec2 rs = cx_div(vec2(a_ci.x - b_ct.x, a_ci.y - b_ct.y), vec2(a_ci.x + b_ct.x, a_ci.y + b_ct.y));
	vec2 rp = cx_div(vec2(b_ci.x - a_ct.x, b_ci.y - a_ct.y), vec2(b_ci.x + a_ct.x, b_ci.y + a_ct.y));
	return min(1.0, 0.5 * (rs.x * rs.x + rs.y * rs.y + rp.x * rp.x + rp.y * rp.y));
}

// what a body is in a row: its floor (a cylinder's: glass all through), its liquid, or the air over it
int trace_core(int body, float row) {
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 rect = scene_vec(at);
	vec4 form = scene_vec(at + 1);
	float floor_px = scene_vec(at + 5).z / form.y;
	bool made = shape_vec(body * SHAPE_BLOCK).y > 0.5;
	return !made && floor_px > 0.0 && row >= rect.y + rect.w - floor_px ? 2 : (row >= form.z ? 0 : 1);
}

// ---- a group traced at once (GAME_SPEC §12.3, Stage 83)
//
// A complex (Stage 114): a vessel and the bodies of its layer that stand in it or overlap it, the bodies after it in the
// scene (optics_compose lays a complex's bodies together, by how deep they stand), four at most. The ray's place and
// way are in the first's frame (cm from its axis, y up from its foot); each member's surfaces are met in its own,
// p' = scale R (p - offset), R turning (x, y) by (c, s) to (c x + s y, -s x + c y). Where the ray is, is the deepest
// standing member it is in.

// whether a body is of a complex and not its first, and how deep it stands (the shapes' head: 1 + first + 1024 level;
// on a complex's first, -(n + 8 m): how many follow it and whether it holds a mirror)
bool in_complex(int body) {
	return shape_vec(body * SHAPE_BLOCK + 9).w > 0.5;
}

// (Stage 96) a body that is a member of several layers (a tubing's bridge): its bit among those a ray has met (0: no
// such body), from its head (a path-made body's own word)
int span_bit(int body) {
	if (!(shape_vec(body * SHAPE_BLOCK).y > 1.5)) {
		return 0;
	}
	int span = int(shape_vec(body * SHAPE_BLOCK + 5).x + 0.5);
	return span >= 1 && span <= 30 ? (1 << (span - 1)) : 0;
}

int level_in(int body) {
	float v = shape_vec(body * SHAPE_BLOCK + 9).w;
	return v > 0.5 ? int(v - 1.0 + 0.5) / 1024 : 0;
}

// a body's depth from its layer's plane (pixels)
float depth_of(int body) {
	return shape_vec(body * SHAPE_BLOCK + 9).z;
}

// how many bodies its group has: it, and those after it that stand in it (optics_compose counts them)
// (Stage 114: compiled without OPTICS_GROUPS, for a scene where none stands in another, a group is its one body: the
// group's tracer is no code of the pass, and no pixel pays for its registers. The host runs the passes compiled with it
// only while a body stands in another: cg_optics.groups.)
int group_count(int root) {
#ifdef OPTICS_GROUPS
	float v = shape_vec(root * SHAPE_BLOCK + 9).w;
	int c = v < -0.5 ? int(-v + 0.5) : 0;
	return 1 + (c >= 8 ? c - 8 : c);
#else
	return 1;
#endif
}

// A body's frame on the screen: its pivot (x, y) and its turn's cosine and sine (a); its axis's x, its foot's y, its cm
// a pixel, its axis's z (b)
struct Frame {
	vec4 a;
	vec4 b;
};

Frame frame_of(int body, float z_axis) {
	Frame f;
	int block = body * SHAPE_BLOCK;
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 head = shape_vec(block);
	vec4 turn = shape_vec(block + 1);
	vec4 rect = shape_vec(block + 2);
	vec4 form = scene_vec(at + 1);
	bool turned = head.w != 0.0;
	float axis = rect.x + rect.z * 0.5 + (form.x > 1.5 ? scene_vec(at + 3).z : 0.0);
	f.a = turned ? turn : vec4(0.0, 0.0, 1.0, 0.0);
	f.b = vec4(axis, rect.y + rect.w, form.y, z_axis);
	return f;
}

// a place of the screen in a frame, and back
vec3 frame_place(Frame f, vec3 w) {
	float bx = f.a.x + (w.x - f.a.x) * f.a.z + (w.y - f.a.y) * f.a.w;
	float by = f.a.y - (w.x - f.a.x) * f.a.w + (w.y - f.a.y) * f.a.z;
	return vec3((bx - f.b.x) * f.b.z, (f.b.y - by) * f.b.z, (w.z - f.b.w) * f.b.z);
}

vec3 frame_world(Frame f, vec3 p) {
	float bx = f.b.x + p.x / f.b.z;
	float by = f.b.y - p.y / f.b.z;
	return vec3(f.a.x + (bx - f.a.x) * f.a.z - (by - f.a.y) * f.a.w, f.a.y + (bx - f.a.x) * f.a.w + (by - f.a.y) * f.a.z, f.b.w + p.z / f.b.z);
}

// (Stage 83) a group's member m (the body m after its first) as the group's tracer reads it: its frame, its scale from
// the first's, a place and a way of the first's frame in its own and a way back, and its place in the shapes' head if
// what lies in it is given (-1: not)
Frame member_frame(int root, float z_root, int m) {
	return frame_of(root + m, z_root + depth_of(root + m) - depth_of(root));
}

vec3 frame_way(Frame f, vec3 v) {
	return vec3(f.a.z * v.x + f.a.w * v.y, f.a.w * v.x - f.a.z * v.y, v.z); // (its own inverse: from the screen and back)
}

float group_scale(int root, int m) {
	return m == 0 ? 1.0 : scene_vec(HEADER_VECS + (root + m) * BODY_VECS + 1).y / scene_vec(HEADER_VECS + root * BODY_VECS + 1).y;
}

vec3 group_in(int root, float z_root, int m, vec3 o) {
	return m == 0 ? o : frame_place(member_frame(root, z_root, m), frame_world(frame_of(root, z_root), o));
}

// (Stage 287) A member's two frames, the first's and its own, read once for a place and a way together and for the way
// back: group_in and group_way_in each read both from the scene (eleven of its vec4s a call), and the group's tracer
// asked the two of one member one after the other, at every surface it tried. Held no longer than the lines that use
// them (what the tracer's loop holds, every pixel's pass pays for in its registers); the first member's are not read.
struct FramePair {
	Frame first;
	Frame own;
};

FramePair group_frames(int root, float z_root, int m) {
	FramePair f;
	f.first.a = vec4(0.0);
	f.first.b = vec4(0.0);
	f.own = f.first;
	if (m != 0) {
		f.first = frame_of(root, z_root);
		f.own = member_frame(root, z_root, m);
	}
	return f;
}

vec3 frames_in(FramePair f, int m, vec3 o) {
	return m == 0 ? o : frame_place(f.own, frame_world(f.first, o));
}

vec3 frames_way_in(FramePair f, int m, vec3 u) {
	return m == 0 ? u : frame_way(f.own, frame_way(f.first, u));
}

vec3 frames_way_out(FramePair f, int m, vec3 v) {
	return m == 0 ? v : frame_way(f.first, frame_way(f.own, v));
}

int group_block(int root, int m, int block) {
	return m == 0 ? block : (lies_in(root + m) ? (root + m) * SHAPE_BLOCK : -1);
}

// a member's media at nm: its glass's index, its core's, its glass's absorption per cm, its core's (Stage 46); and its
// core's k (Stage 78), as trace_body takes a body's
vec4 member_media(int body, int core, float nm) {
	int start = set_of(body) * ROWS_PER_SET * ROW;
	bool prism = scene_vec(HEADER_VECS + body * BODY_VECS + 1).x > 1.5;
	bool lies = lies_in(body);
	float n_glass = row_at(start + 4 * ROW, nm);
	float n_in = core == 0 || lies ? row_at(start + 3 * ROW, nm) : (core == 2 ? n_glass : 1.0);
	float alpha = row_at(start + 2 * ROW, nm);
	return vec4(n_glass, prism ? n_glass : n_in, alpha, prism || core == 2 ? alpha : 0.0);
}

float member_k(int body, int core, float nm) {
	bool prism = scene_vec(HEADER_VECS + body * BODY_VECS + 1).x > 1.5;
	return (core == 0 || lies_in(body)) && !prism ? row_at(set_of(body) * ROWS_PER_SET * ROW + LIQUID_K_ROW * ROW, nm) : 0.0;
}

// (Stage 172, GAME_SPEC §12.3, A stream; the truth's stream_radii, stream_at, stream_hit and stream_normal) A stream's
// surface over a piece of its path: about the piece's centre-line (a run's y; an arc's circle about its frame's y) a
// section that is an ellipse, changing along the path. Its numbers lie where a quadric's do: a = (its half-depth and
// half-thickness where it leaves its vessel, its speed's head there), c the length it draws in over, l = (where along
// the path it leaves, the path's length, its least half-thickness); the ring's vec4 = (how far the frame's origin is under
// where it leaves, the room's up along the frame's y or x, along its z, where along the path the piece begins); then
// an arc's radius (0: a run).
// Its section at a length along the path where its centre-line has fallen so far: its half-depth, its half-thickness.
vec2 stream_radii(int at, float s, float fallen) {
	vec4 qa = shape_vec(at);
	vec4 ql = shape_vec(at + 1);
	if (ql.x < 0.0) {
		// (Stage 174) a drop: a ball, its middle half way along its path
		float x = ql.y > 0.0 ? (2.0 * s - ql.y) / ql.y : 2.0;
		float round = sqrt(max(1.0 - x * x, 0.0));
		return vec2(max(qa.x * round, 1.0e-6), max(qa.y * round, 1.0e-6));
	}
	float past = max(s - ql.x, 0.0);
	// (Stage 174) where it begins and its profile, in the patch after its own: its section's area as a share of the
	// law's at eight places evenly along it, straight between them
	vec4 n0 = shape_vec(at + 9);
	vec4 n1 = shape_vec(at + 10);
	float begins = shape_vec(at + 11).x;
	float place = ql.y > begins ? clamp((s - begins) / (ql.y - begins), 0.0, 1.0) * 7.0 : 0.0;
	float cell = min(floor(place), 6.0);
	float lo = cell < 0.5 ? n0.x : (cell < 1.5 ? n0.y : (cell < 2.5 ? n0.z : (cell < 3.5 ? n0.w : (cell < 4.5 ? n1.x : (cell < 5.5 ? n1.y : n1.z)))));
	float hi = cell < 0.5 ? n0.y : (cell < 1.5 ? n0.z : (cell < 2.5 ? n0.w : (cell < 3.5 ? n1.x : (cell < 4.5 ? n1.y : (cell < 5.5 ? n1.z : n1.w)))));
	float share = max(lo + (hi - lo) * (place - cell), 0.0);
	float area = share * qa.x * qa.y / sqrt(1.0 + (past > 0.0 ? max(fallen, 0.0) : 0.0) / qa.z);
	float deep = sqrt(area) + (qa.x - sqrt(qa.x * qa.y)) * exp(-past / qa.w);
	float thick = max(area / deep, ql.z);
	float first = clamp((s - begins) / qa.y, 0.0, 1.0);
	float last = clamp((ql.y - s) / 0.03, 0.0, 1.0); // (0.03: STREAM_TAPER)
	float nose = sqrt(first * last);
	return vec2(max(deep * nose, 1.0e-6), max(thick * nose, 1.0e-6));
}

// at a place of its piece's frame: f, its half-depth and its half-thickness there, and how far across its section the
// place is in the path's plane
vec4 stream_at(int at, vec3 q) {
	vec4 ring = shape_vec(at + 4);
	float arc = shape_vec(at + 5).x;
	float s = ring.w + q.y;
	float n = q.x;
	float d = q.z;
	float fallen = ring.x - ring.y * q.y;
	if (arc > 0.0) {
		float rho = sqrt(q.x * q.x + q.z * q.z);
		float c = rho > 0.0 ? q.x / rho : 1.0;
		float sn = rho > 0.0 ? q.z / rho : 0.0;
		s = ring.w + arc * atan(q.z, q.x);
		n = rho - arc;
		d = q.y;
		fallen = ring.x - arc * (ring.y * c + ring.z * sn);
	}
	vec2 r = stream_radii(at, s, fallen);
	return vec4(n * n / (r.y * r.y) + d * d / (r.x * r.x) - 1.0, r.x, r.y, n);
}

// Its nearest crossing after `after` and before `before`, within its bounds: along each stretch of the ray within the
// piece's reach (an arc's ring; its box), a step each time no longer than the surface can be near and no shorter than
// a share of the section's lesser radius (less outside it than in it), and halving where f changes sign.
const float STREAM_STEP = 0.35;
const float STREAM_LEAST = 0.05;
const float STREAM_WITHIN = 0.25;
const float STREAM_THIN = 0.02;
float stream_meet(int at, vec3 o, vec3 u, float after, float before) {
	vec4 hr = shape_vec(at + 2);
	vec4 box = shape_vec(at + 3);
	float arc = shape_vec(at + 5).x;
	vec4 span = vec4(-1.0e30, 1.0e30, 1.0, 0.0); // two stretches of the ray, the second empty
	// (a ray more along an arc's axis than across it, as every ray from the eye is to a bend in the screen's plane, is
	// held by the piece's box alone: its ring's quadratic is all rounding there in single precision, as a torus's)
	if (arc > 0.0 && u.x * u.x + u.z * u.z >= 0.25) {
		float r0 = max(0.0, hr.z - TRACE_SLACK);
		float r1 = hr.w + TRACE_SLACK;
		float a = u.x * u.x + u.z * u.z;
		float b = 2.0 * (o.x * u.x + o.z * u.z);
		float c = o.x * o.x + o.z * o.z;
		span = vec4(1.0, 0.0, 1.0, 0.0);
		if (a < 1.0e-18) {
			if (!(c < r0 * r0 || c > r1 * r1)) {
				span = vec4(-1.0e30, 1.0e30, 1.0, 0.0);
			}
		} else {
			float disc1 = b * b - 4.0 * a * (c - r1 * r1);
			if (disc1 > 0.0) {
				float s1 = sqrt(disc1);
				float disc0 = b * b - 4.0 * a * (c - r0 * r0);
				if (r0 <= 0.0 || disc0 <= 0.0) {
					span = vec4((-b - s1) / (2.0 * a), (-b + s1) / (2.0 * a), 1.0, 0.0);
				} else {
					float s0 = sqrt(disc0);
					span = vec4((-b - s1) / (2.0 * a), (-b - s0) / (2.0 * a), (-b + s0) / (2.0 * a), (-b + s1) / (2.0 * a));
				}
			}
		}
	}
	// and within its box
	float t_lo = after;
	float t_hi = before;
	for (int axis = 0; axis < 3; axis++) {
		float from = axis == 0 ? o.x : (axis == 1 ? o.y : o.z);
		float way = axis == 0 ? u.x : (axis == 1 ? u.y : u.z);
		float lo = (axis == 0 ? box.x : (axis == 1 ? hr.x : box.z)) - TRACE_SLACK;
		float hi = (axis == 0 ? box.y : (axis == 1 ? hr.y : box.w)) + TRACE_SLACK;
		if (abs(way) > 1.0e-18) {
			float ta = (lo - from) / way;
			float tb = (hi - from) / way;
			t_lo = max(t_lo, min(ta, tb));
			t_hi = min(t_hi, max(ta, tb));
		} else if (from < lo || from > hi) {
			t_hi = t_lo;
		}
	}
	// One loop, its surface read at one place in it (what a pass's every pixel costs is by how much code its tracing
	// holds, whether it comes to it or not: with the surface read at each of the stepping's and the halving's places
	// a stirred vessel's frame, with no stream in it, was 3 ms longer on the GPU): each turn reads it at one place
	// along the ray, the stretch's start, then a step on, or the middle of a step the surface was crossed in.
	bool second = false;
	float t0 = max(span.x, t_lo);
	float t1 = min(span.y, t_hi);
	if (!(t1 > t0)) {
		second = true;
		t0 = max(span.z, t_lo);
		t1 = min(span.w, t_hi);
	}
	if (!(t1 > t0)) {
		return -1.0;
	}
	bool started = false;
	bool halving = false;
	bool rising = false;
	int halves = 0;
	float t = t0; // the last place read on the way, what f was there and the section's lesser radius
	float f = 0.0;
	float least = STREAM_THIN;
	float thin = STREAM_THIN; // (Stage 174) the lesser radius as it is there: how near the surface can be is by this
	float t_on = t0; // the step's end, read before its halving, and the same there
	float f_on = 0.0;
	float least_on = STREAM_THIN;
	float thin_on = STREAM_THIN;
	float lo = t0;
	float hi = t0;
	for (int i = 0; i < 400; i++) {
		float stride = max(STREAM_STEP * abs(sqrt(max(f + 1.0, 0.0)) - 1.0) * thin, (f < 0.0 ? STREAM_WITHIN : STREAM_LEAST) * least);
		float place = halving ? 0.5 * (lo + hi) : (started ? min(t + stride, t1) : t0);
		vec4 here = stream_at(at, ray_point(o, u, place));
		float lesser_is = min(here.y, here.z);
		float lesser = max(lesser_is, STREAM_THIN);
		bool moved = false; // whether the way has come to a new place
		if (halving) {
			if ((here.x >= 0.0) == rising) {
				hi = place;
			} else {
				lo = place;
			}
			halves = halves + 1;
			if (halves >= STREAM_HALVES) {
				float root = 0.5 * (lo + hi);
				if (root > after && root < before && patch_within(at, ray_point(o, u, root))) {
					return root;
				}
				// (a crossing beyond its bounds: on from the step's end)
				halving = false;
				t = t_on;
				f = f_on;
				least = least_on;
				thin = thin_on;
				moved = true;
			}
		} else if (!started) {
			started = true;
			t = place;
			f = here.x;
			least = lesser;
			thin = lesser_is;
		} else if ((f < 0.0) != (here.x < 0.0)) {
			halving = true;
			halves = 0;
			rising = here.x >= 0.0;
			lo = t;
			hi = place;
			t_on = place;
			f_on = here.x;
			least_on = lesser;
			thin_on = lesser_is;
		} else {
			t = place;
			f = here.x;
			least = lesser;
			thin = lesser_is;
			moved = true;
		}
		if (moved && !(t < t1)) {
			// the stretch's end: the ray's other stretch within an arc's ring, or none
			if (second) {
				return -1.0;
			}
			second = true;
			started = false;
			t0 = max(span.z, t_lo);
			t1 = min(span.w, t_hi);
			if (!(t1 > t0)) {
				return -1.0;
			}
		}
	}
	return -1.0;
}

// its f's gradient at a place of its piece's frame: across the section in closed form, along the path by f a little
// way on and a little way back at the same place of the section (the surface read at one place in a loop of three,
// as the meeting's)
vec3 stream_normal(int at, vec3 q) {
	float arc = shape_vec(at + 5).x;
	float rho = sqrt(q.x * q.x + q.z * q.z);
	float ct = arc > 0.0 ? cos(STREAM_NUDGE / arc) : 1.0;
	float st = arc > 0.0 ? sin(STREAM_NUDGE / arc) : 0.0;
	vec4 here = vec4(0.0, 1.0, 1.0, 0.0);
	float f_on = 0.0;
	float f_back = 0.0;
	for (int k = 0; k < 3; k++) {
		float way = k == 0 ? 0.0 : (k == 1 ? 1.0 : -1.0);
		vec3 p = arc > 0.0 ? vec3(q.x * (k == 0 ? 1.0 : ct) - way * st * q.z, q.y, way * st * q.x + q.z * (k == 0 ? 1.0 : ct)) : vec3(q.x, q.y + way * STREAM_NUDGE, q.z);
		vec4 s = stream_at(at, p);
		if (k == 0) {
			here = s;
		} else if (k == 1) {
			f_on = s.x;
		} else {
			f_back = s.x;
		}
	}
	float fd_across = 2.0 * here.w / (here.z * here.z);
	float fs = (f_on - f_back) / (2.0 * STREAM_NUDGE);
	if (arc > 0.0) {
		float fd_deep = 2.0 * q.y / (here.y * here.y);
		if (!(rho > 0.0)) {
			return vec3(0.0, fd_deep, 0.0);
		}
		float c = q.x / rho;
		float sn = q.z / rho;
		fs = fs * arc / rho;
		return vec3(fd_across * c - fs * sn, fd_deep, fd_across * sn + fs * c);
	}
	return vec3(fd_across, fs, 2.0 * q.z / (here.y * here.y));
}

// What becomes of one ray in one shape alone (Stage 33; Stage 83: a group of one, the group's tracer's own way in
// one body's, kept apart for what its loop costs the GPU): where it last was and which way it went on (cm, the shape's
// frame), what its surfaces passed, its path in the core, how far it went before it met the shape, its route
// (Stage 96) The nearest surface of a path's shape that a ray of its frame meets (x: how far, 1e30: none; y: which
// patch): each piece whose ball the ray comes to, the ray in its frame, its two patches as any patch.
vec2 pieces_meet(int s, vec3 o, vec3 u) {
	int table = pieces_table(s);
	int pieces = int(shape_vec(table).x);
	float best = 1.0e30;
	float hit = -1.0;
	for (int k = 0; k < 64; k++) {
		if (k >= pieces) {
			break;
		}
		int pat = table + 2 + k * PIECE_VECS;
		vec4 ball = shape_vec(pat + 3);
		vec3 to = vec3(ball.x - o.x, ball.y - o.y, ball.z - o.z);
		float along = dot3(to, u);
		float reach = ball.w + 8.0 * TRACE_SLACK;
		if (dot3(to, to) - along * along > reach * reach || along < -reach) {
			continue; // it passes the piece by, or the piece is behind it
		}
		vec3 po = piece_in(pat, o);
		vec3 pu = piece_way(pat, u);
		trace_sweep = shape_vec(pat + 4).w;
		for (int j = 0; j < 2; j++) {
			int i = 2 * k + j;
			int at = s + 1 + i * SHAPE_PATCH;
			vec4 qa = shape_vec(at);
			vec4 ql = shape_vec(at + 1);
			if (ql.w > 0.5) {
				// (Stage 172: a stream's surface; a branch, not a choice of two values: a choice had both worked out)
				float t = -1.0;
				if (ql.w > 1.5) {
					t = stream_meet(at, po, pu, TRACE_NEAR, best);
				} else {
					t = torus_meet(at, po, pu, TRACE_NEAR, best);
				}
				if (t > TRACE_NEAR && t < best) {
					best = t;
					hit = float(i);
				}
				continue;
			}
			float a = qa.x * pu.x * pu.x + qa.y * pu.y * pu.y + qa.z * pu.z * pu.z;
			float b = 2.0 * (qa.x * po.x * pu.x + qa.y * po.y * pu.y + qa.z * po.z * pu.z) + (ql.x * pu.x + ql.y * pu.y + ql.z * pu.z);
			float c = qa.x * po.x * po.x + qa.y * po.y * po.y + qa.z * po.z * po.z + (ql.x * po.x + ql.y * po.y + ql.z * po.z) + qa.w;
			float root0 = -1.0;
			float root1 = -1.0;
			if (abs(a) < 1.0e-14) {
				if (abs(b) > 1.0e-14) {
					root0 = -c / b;
				}
			} else {
				float disc = b * b - 4.0 * a * c;
				if (disc >= 0.0) {
					float q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * sqrt(disc));
					root0 = q / a;
					if (q != 0.0) {
						root1 = c / q;
					}
				}
			}
			if (root0 > TRACE_NEAR && root0 < best && patch_within(at, ray_point(po, pu, root0))) {
				best = root0;
				hit = float(i);
			}
			if (root1 > TRACE_NEAR && root1 < best && patch_within(at, ray_point(po, pu, root1))) {
				best = root1;
				hit = float(i);
			}
		}
	}
	trace_sweep = 0.0;
	return vec2(best, hit);
}

// a patch's normal at a place of its shape's frame, in that frame (not a unit): in its piece's frame, turned back
vec3 piece_normal(int s, int hit, vec3 o) {
	int pat = pieces_table(s) + 2 + (hit / 2) * PIECE_VECS;
	int at = s + 1 + hit * SHAPE_PATCH;
	vec4 qa = shape_vec(at);
	vec4 ql = shape_vec(at + 1);
	vec3 q = piece_in(pat, o);
	vec3 n = vec3(2.0 * qa.x * q.x + ql.x, 2.0 * qa.y * q.y + ql.y, 2.0 * qa.z * q.z + ql.z);
	if (ql.w > 1.5) {
		n = stream_normal(at, q); // (Stage 172)
	} else if (ql.w > 0.5) {
		vec4 ring = shape_vec(at + 4);
		float rho = sqrt(q.x * q.x + q.z * q.z);
		float k = rho > 0.0 ? 2.0 * (rho - ring.x) / rho : 0.0;
		n = vec3(k * q.x, 2.0 * (q.y - ring.y), k * q.z);
	}
	return piece_back(pat, n);
}

// (Stage 133) a correction's ray draws its later branch (`ray_draw`: one number, 0 to 1, drawn for the ray; negative: a
// beam's ray, which keeps the strongest)
OPTICS_THREAD float ray_draw = -1.0;
// whether a branch (or a body's branches: `share` the strongest of them, `whole` all of theirs) is kept over the one kept
// before (`best`: its share; `total`: all the shares so far, these with them): a beam's ray keeps the strongest; a
// correction's by chance, whole over total (so each branch is kept in proportion to its share). The one number decides
// each choice and is stretched back over 0 to 1 by the side it fell on: still even, whatever was chosen before, so a
// ray's draws are one draw, and rays whose numbers lie evenly draw their branches evenly too.
bool branch_take(float share, float whole, float total, float best) {
	if (ray_draw < 0.0) {
		return share > best;
	}
	float chance = total > 0.0 ? clamp(whole / total, 0.0, 1.0) : 0.0;
	if (ray_draw < chance) {
		ray_draw = min(ray_draw / max(chance, 1.0e-30), 0.99999994);
		return true;
	}
	ray_draw = min((ray_draw - chance) / max(1.0 - chance, 1.0e-30), 0.99999994);
	return false;
}

// (Stage 702) Under the truth's limits (sixteen meetings, four turnings back: the CPU's own, and the truth's,
// optics_trace.hpp's MEETINGS_MOST and TURNS_MOST) a ray at a limit goes on as it is, the truth's rule (O9). Under fewer
// (the game's, Stage 465) a ray turned back once too often takes that turn and its next chord, and from there goes on as
// it came; one out of meetings in the liquid takes its next chord: so a surface's band is not cut off in a stripe of
// another colour (the meniscus stripe, TDD 649 §5)
#define TRACE_CUTS (TRACE_TURNS < 4 || TRACE_MOST < 16)

Traced trace_one(int s, vec3 from, vec3 heading, float n_glass, float n_core, int block, float alpha_glass, float alpha_core, float k_core, float nm, vec4 from_here) {
	Traced r;
	edge_skip = 0.0; // (Stage 1742) a ray's own: what its last turn at an edge left is no other ray's start (the host traces ray after ray, pixel after pixel, in one thread)
	vec3 o = from;
	vec3 u = heading;
	r.pass = 1.0;
	r.absorbed = 0.0;
	r.turned = 0.0;
	r.m_share = 0.0;
	r.m_at = vec3(0.0, 0.0, 0.0);
	r.m_toward = vec3(0.0, 0.0, 1.0);
	r.m_member = 0;
	r.s_share = 0.0;
	r.s_total = 0.0;
	r.s_at = vec3(0.0, 0.0, 0.0);
	r.s_toward = vec3(0.0, 0.0, 1.0);
	r.s_here = vec4(-1.0);
	r.s_member = 0;
	r.chord = 0.0;
	r.glass = 0.0;
	r.first = 0.0;
	r.route = uint(0);
	r.meetings = 0;
	r.left = true;
	r.solid = false;
	r.span = span_none();
	bool pieced = shape_pieced(s); // (Stage 96) made from a path: its patches by its pieces
	int count = pieced ? 0 : int(shape_vec(s).x);
	int here = from_here.x < -0.5 ? 0 : int(from_here.x + 0.5); // (Stage 133: a branch, in the medium it was turned away in)
	int turned = 0; // how often it has been turned back
	bool cut = false; // (Stage 702) turned back once more than allowed (the meniscus stripe, TDD 649 §5)
	vec3 cut_way = vec3(0.0); // (Stage 702) its way when a turn cut it
	int bends = 0; // (Stage 460) the chords of its way through a graded liquid
	float reach = shape_vec(s).y; // how far from its axis the shape reaches
	for (int m = 0; m < TRACE_MOST + TRACE_BENDS + 1; m++) {
		if (r.meetings >= TRACE_MOST) {
			if (cut || here != 2 || !TRACE_CUTS) {
				break;
			}
			cut = true; // (Stage 702) cut by the meetings allowed while in the liquid: its next chord is its last
		}
		float best = 1.0e30;
#ifdef OPTICS_WORK_HOOK
		OPTICS_WORK_HOOK(1);
		if (m == 8) {
			OPTICS_WORK_HOOK(6);
		}
		if (m == TRACE_MOST - 1) {
			OPTICS_WORK_HOOK(7);
		}
#endif
		int hit = -1;
		// (Stage 460) in a graded liquid: its way bent by the index, a chord at a time, each tried as a straight ray is
		Bend bend;
		bend.reach = 1.0e30;
		if (block >= 0 && here == 2 && bends < TRACE_BENDS && shape_vec(block + 12).w > 0.5) {
			bend = bend_from(block, o, u, nm, k_core);
			if (bend.reach < 1.0e29) {
				u = bend.chord;
				best = bend.reach;
			}
		}
		bool bending = bend.reach < 1.0e29;
		// Where the ray can meet the shape (Stage 33): within its reach from the axis. The heights it has there, and
		// the nearest it comes to the axis: a surface wholly above or below those heights, or wholly nearer the
		// axis, is not tried. (A group of pixels on the GPU pays for every surface any of them tries.)
		float y_lo = -1.0e30;
		float y_hi = 1.0e30;
		float rho_least = 0.0;
		float ua = u.x * u.x + u.z * u.z;
		if (reach < 1.0e29 && ua > 1.0e-12) {
			float ub = o.x * u.x + o.z * u.z;
			float uc = o.x * o.x + o.z * o.z;
			float within = ub * ub - ua * (uc - reach * reach);
			if (!(within > 0.0)) {
				break; // it passes the shape by
			}
			float root = sqrt(within);
			float t_in = max((-ub - root) / ua, 0.0);
			float t_out = (-ub + root) / ua;
			if (!(t_out > 0.0)) {
				break; // the shape is behind it
			}
			y_lo = o.y + min(u.y * t_in, u.y * t_out) - 4.0 * TRACE_SLACK;
			y_hi = o.y + max(u.y * t_in, u.y * t_out) + 4.0 * TRACE_SLACK;
			rho_least = sqrt(max(uc - ub * ub / ua, 0.0)) - 4.0 * TRACE_SLACK;
		}
		for (int i = 0; i < 64; i++) {
			if (i >= count) {
				break;
			}
			int at = s + 1 + i * SHAPE_PATCH;
			vec4 hr = shape_vec(at + 2);
			if (hr.y < y_lo || hr.x > y_hi || hr.w < rho_least) {
				continue;
			}
			vec4 qa = shape_vec(at);
			vec4 ql = shape_vec(at + 1);
			if (ql.w > 0.5) {
				continue; // a torus: after the others, and only before the nearest of them
			}
			// f(o + t u) = a t^2 + b t + c
#ifdef OPTICS_WORK_HOOK
			OPTICS_WORK_HOOK(2);
#endif
			float a = qa.x * u.x * u.x + qa.y * u.y * u.y + qa.z * u.z * u.z;
			float b = 2.0 * (qa.x * o.x * u.x + qa.y * o.y * u.y + qa.z * o.z * u.z) + (ql.x * u.x + ql.y * u.y + ql.z * u.z);
			float c = qa.x * o.x * o.x + qa.y * o.y * o.y + qa.z * o.z * o.z + (ql.x * o.x + ql.y * o.y + ql.z * o.z) + qa.w;
			float root0 = -1.0;
			float root1 = -1.0;
			if (abs(a) < 1.0e-14) {
				if (abs(b) > 1.0e-14) {
					root0 = -c / b;
				}
			} else {
				float disc = b * b - 4.0 * a * c;
				if (disc >= 0.0) {
					// the stable pair: no cancellation in the smaller root
					float q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * sqrt(disc));
					root0 = q / a;
					if (q != 0.0) {
						root1 = c / q;
					}
				}
			}
			if (root0 > TRACE_NEAR && root0 < best && patch_within(at, ray_point(o, u, root0))) {
				best = root0;
				hit = i;
			}
			if (root1 > TRACE_NEAR && root1 < best && patch_within(at, ray_point(o, u, root1))) {
				best = root1;
				hit = i;
			}
		}
		for (int i = 0; i < 64; i++) {
			if (i >= count) {
				break;
			}
			int at = s + 1 + i * SHAPE_PATCH;
			vec4 hr = shape_vec(at + 2);
			if (hr.y < y_lo || hr.x > y_hi || hr.w < rho_least) {
				continue;
			}
			if (shape_vec(at + 1).w > 0.5) {
				float t = torus_meet(at, o, u, TRACE_NEAR, best);
				if (t > TRACE_NEAR && t < best) {
					best = t;
					hit = i;
				}
			}
		}
		if (pieced) {
			vec2 met = pieces_meet(s, o, u);
			best = met.x;
			hit = int(met.y);
		}
		if (block >= 0 && (here == 2 || here == 3)) {
			// within the core (Stage 30): the nearest place before the glass where what the ray is in changes
			vec2 crossing = inside_crossing(block, o, u, best);
			if (crossing.x > 0.0) {
				int which = int(crossing.y);
				if (here == 2) {
					r.chord = r.chord + crossing.x;
				}
				o = ray_point(o, u, crossing.x);
				if (bending) {
					u = bend_way(bend, block, crossing.x / bend.reach); // (Stage 460: its way there, not its chord's)
				}
				r.meetings = r.meetings + 1;
				if (cut) {
					break; // (Stage 702) the chord past the turn it was cut at taken: it ends here, as it is (below)
				}
				r.span = span_row(r.span, trace_level.x * o.x + trace_level.y * o.y, span_body); // (Stage 1818: in which body)
				int beyond = inside_medium(block, ray_point(o, u, TRACE_NUDGE));
				if (beyond == 4) {
					r.solid = true;
					r.route = r.route * uint(31) + uint(200 + which);
					break;
				}
				vec3 cn = inside_normal(block, which, o);
				float cn_length = sqrt(dot3(cn, cn));
				if (!(cn_length > 0.0)) {
					continue;
				}
				cn = vec3(cn.x / cn_length, cn.y / cn_length, cn.z / cn_length);
				if (dot3(cn, u) > 0.0) {
					cn = vec3(-cn.x, -cn.y, -cn.z);
				}
				// (Stage 127: a liquid's index and k are its stratum's, where the ray is and where it goes)
				vec2 lm1 = here == 2 ? liquid_media(block, ray_point(o, u, -TRACE_NUDGE), nm, n_core, k_core) : vec2(trace_index(here, n_glass, n_core), 0.0);
				vec2 lm2 = beyond == 2 ? liquid_media(block, ray_point(o, u, TRACE_NUDGE), nm, n_core, k_core) : vec2(trace_index(beyond, n_glass, n_core), 0.0);
				float c1 = lm1.x;
				float c2 = lm2.x;
				float ccos_i = -dot3(cn, u);
				if (beyond == 2 && lm2.y > 0.0) {
					// onto a metal (Stage 78): turned back by its reflectance, the rest absorbed
					float cr = metal_reflectance(c1, c2, lm2.y, ccos_i);
					r.absorbed = r.absorbed + r.pass * (1.0 - cr);
					r.pass = r.pass * cr;
					u = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					r.route = r.route * uint(31) + uint(2 * (100 + which)) + uint(600);
					edge_skip = which == 7 ? 2.0 * edge_settle : 0.0; // (Stage 1100) the edge not met again within its own error
					continue;
				}
				float ceta = c1 / c2;
				float csin2 = ceta * ceta * (1.0 - ccos_i * ccos_i);
				if (csin2 >= 1.0) {
					turned = turned + 1;
					if (turned > TRACE_TURNS) {
						if (cut || !TRACE_CUTS) {
							break;
						}
						cut = true; // (Stage 702) once too often: the turn is taken and its next chord is its last,
						cut_way = u; // and from there it goes on as it came (its way when cut)
					}
					u = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					r.route = r.route * uint(31) + uint(2 * (100 + which) + 1);
					edge_skip = which == 7 ? 2.0 * edge_settle : 0.0; // (Stage 1100) the edge not met again within its own error
					continue;
				}
				float ccos_t = sqrt(1.0 - csin2);
				float crs = (c1 * ccos_i - c2 * ccos_t) / (c1 * ccos_i + c2 * ccos_t);
				float crp = (c1 * ccos_t - c2 * ccos_i) / (c1 * ccos_t + c2 * ccos_i);
				if (from_here.x < -0.5) {
					float cw = r.pass * 0.5 * (crs * crs + crp * crp);
					vec3 cv = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					if (r.m_share == 0.0) { // (Stage 109) the first clear surface: the beam's mirror
						r.m_share = cw;
						r.m_at = o;
						r.m_toward = cv;
					} else { // (Stage 133) a later one: a branch
						r.s_total = r.s_total + cw;
						if (branch_take(cw, cw, r.s_total, r.s_share)) {
							r.s_share = cw;
							r.s_at = o;
							r.s_toward = cv;
							r.s_here = vec4(float(here), 0.0, 0.0, 0.0);
						}
					}
				}
				r.turned = r.turned + r.pass * 0.5 * (crs * crs + crp * crp);
				r.pass = r.pass * (1.0 - 0.5 * (crs * crs + crp * crp));
				float ck = ceta * ccos_i - ccos_t;
				u = vec3(ceta * u.x + ck * cn.x, ceta * u.y + ck * cn.y, ceta * u.z + ck * cn.z);
				here = beyond;
				r.route = r.route * uint(31) + uint(2 * (100 + which));
				edge_skip = which == 7 ? edge_settle * (1.0 + ccos_i / max(ccos_t, 1.0e-6)) : 0.0; // (Stage 1100) the edge not met again within its own error
				continue;
			}
		}
		if (bending && hit < 0) {
			// (Stage 460) nothing met along the chord: on to its end, and its way there (past a knot, on into the next half)
			r.chord = r.chord + bend.reach;
			float kept_bent = exp(-alpha_core * bend.reach);
			r.absorbed = r.absorbed + r.pass * (1.0 - kept_bent);
			r.pass = r.pass * kept_bent;
			o = ray_point(o, u, bend.reach);
			bends = bends + 1;
			r.span = span_row(r.span, trace_level.x * o.x + trace_level.y * o.y, span_body); // (Stage 1818: in which body)
			BendOn on;
			on.way = bend_way(bend, block, 1.0);
			on.back = false;
			if (bend.knot) {
				on = bend_on(block, bend, o, nm);
			}
			u = on.way;
			if (on.back) {
				r.route = r.route * uint(31) + uint(219); // (turned back whole at a step)
			}
			continue;
		}
		if (hit < 0) {
			break;
		}
		int at = s + 1 + hit * SHAPE_PATCH;
		vec4 qa = shape_vec(at);
		vec4 ql = shape_vec(at + 1);
		vec4 media = shape_vec(at + 5);
		if (here == 0 && r.meetings == 0) {
			r.first = r.first + best; // (Stage 83: how far it went before it met the shape)
		}
		if (here == 2) {
			r.chord = r.chord + best;
		}
		// what the glass takes in along the way (Stage 46: nothing in the visible, where alpha is 0); (Stage 1429) in the
		// visible its path, its absorption read at each wavelength (glass_carried)
		r.glass = r.glass + (here == 1 && glass_carried() ? best : 0.0);
		float alpha = here == 1 ? (glass_carried() ? 0.0 : alpha_glass) : (here == 2 ? alpha_core : 0.0);
		float kept = exp(-alpha * best);
		r.absorbed = r.absorbed + r.pass * (1.0 - kept);
		r.pass = r.pass * kept;
		if (alpha > 0.0 && r.pass < 1.0e-9) {
			// taken in, all but nothing (glass in the long-wave): it goes no further, one way at every wavelength, and
			// brings nothing from beyond (its pass is nothing)
			r.absorbed = r.absorbed + r.pass;
			r.pass = 0.0;
			// (where it would land is no wavelength's: it goes on from where it met the shape, as it came, so the rays of a
			// stretch go one way however the glass's index swings across its band)
			r.route = r.route * uint(31) + uint(11);
			r.at = from;
			r.toward = heading;
			r.left = false;
			return r;
		}
		o = ray_point(o, u, best);
		if (bending) {
			u = bend_way(bend, block, best / bend.reach); // (Stage 460: its way there)
		}
		r.meetings = r.meetings + 1;
		if (cut) {
			break; // (Stage 702) the chord past the turn it was cut at taken: it ends here, as it is (below)
		}
		r.span = span_row(r.span, trace_level.x * o.x + trace_level.y * o.y, span_body); // (Stage 1818: in which body)
		// the surface's normal, and which medium is beyond it
		vec3 n = vec3(2.0 * qa.x * o.x + ql.x, 2.0 * qa.y * o.y + ql.y, 2.0 * qa.z * o.z + ql.z);
		if (ql.w > 0.5) {
			vec4 ring = shape_vec(at + 4);
			float rho = sqrt(o.x * o.x + o.z * o.z);
			float k = rho > 0.0 ? 2.0 * (rho - ring.x) / rho : 0.0;
			n = vec3(k * o.x, 2.0 * (o.y - ring.y), k * o.z);
		}
		if (pieced) {
			n = piece_normal(s, hit, o);
		}
		float n_length = sqrt(dot3(n, n));
		if (!(n_length > 0.0)) {
			continue;
		}
		n = vec3(n.x / n_length, n.y / n_length, n.z / n_length);
		bool rising = dot3(n, u) > 0.0; // from f < 0 to f > 0
		int there = rising ? int(media.z) : int(media.y);
		if (there == (here == 3 ? 2 : here)) {
			continue; // grazing, or a surface between two parts of one medium
		}
		if (block >= 0 && there == 2) {
			// into the core (Stage 30): its liquid, the air over it, or the sediment lying against the glass
			there = inside_medium(block, ray_point(o, u, TRACE_NUDGE));
			if (there == 4) {
				r.solid = true;
				r.route = r.route * uint(31) + uint(2 * (hit + 1)) + uint(300);
				break;
			}
		}
		if (rising) {
			n = vec3(-n.x, -n.y, -n.z); // against the ray
		}
		vec2 m1 = here == 2 ? liquid_media(block, ray_point(o, u, -TRACE_NUDGE), nm, n_core, k_core) : vec2(trace_index(here, n_glass, n_core), 0.0);
		vec2 m2 = there == 2 ? liquid_media(block, ray_point(o, u, TRACE_NUDGE), nm, n_core, k_core) : vec2(trace_index(there, n_glass, n_core), 0.0);
		float n1 = m1.x;
		float n2 = m2.x;
		float cos_i = -dot3(n, u);
		if (there == 2 && m2.y > 0.0) {
			// onto a metal (Stage 78): turned back by its reflectance, the rest absorbed
			float mr = metal_reflectance(n1, n2, m2.y, cos_i);
			r.absorbed = r.absorbed + r.pass * (1.0 - mr);
			r.pass = r.pass * mr;
			u = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			r.route = r.route * uint(31) + uint(2 * (hit + 1)) + uint(600);
			continue;
		}
		float eta = n1 / n2;
		float sin2 = eta * eta * (1.0 - cos_i * cos_i);
		if (sin2 >= 1.0) {
			// turned back, all of it
			turned = turned + 1;
			if (turned > TRACE_TURNS) {
				if (cut || !TRACE_CUTS) {
					break;
				}
				cut = true; // (Stage 702) once too often: the turn is taken and its next chord is its last,
				cut_way = u; // and from there it goes on as it came (its way when cut)
			}
			u = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			r.route = r.route * uint(31) + uint(2 * (hit + 1) + 1);
			continue;
		}
		float cos_t = sqrt(1.0 - sin2);
		float rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t);
		float rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
		if (from_here.x < -0.5) {
			float w = r.pass * 0.5 * (rs * rs + rp * rp);
			vec3 v = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			if (r.m_share == 0.0) { // (Stage 109) the first clear surface: the beam's mirror
				r.m_share = w;
				r.m_at = o;
				r.m_toward = v;
			} else { // (Stage 133) a later one: a branch
				r.s_total = r.s_total + w;
				if (branch_take(w, w, r.s_total, r.s_share)) {
					r.s_share = w;
					r.s_at = o;
					r.s_toward = v;
					r.s_here = vec4(float(here), 0.0, 0.0, 0.0);
				}
			}
		}
		r.turned = r.turned + r.pass * 0.5 * (rs * rs + rp * rp);
		r.pass = r.pass * (1.0 - 0.5 * (rs * rs + rp * rp));
		float k = eta * cos_i - cos_t;
		u = vec3(eta * u.x + k * n.x, eta * u.y + k * n.y, eta * u.z + k * n.z);
		here = there;
		r.route = r.route * uint(31) + uint(2 * (hit + 1));
	}
	r.at = o;
	r.toward = dot3(cut_way, cut_way) > 0.0 ? cut_way : u; // (Stage 702) a turn cut it: as it came
	if (r.solid) {
		// it ended in the sediment: it reaches no wall, and what its surfaces passed is what lights the sediment
		r.left = false;
		return r;
	}
	if (here != 0) {
		// still inside, turned back more often than is allowed or after every meeting allowed: it goes straight
		// on from where it is, as if the rest of the body were not there, with what its surfaces have passed
		r.route = r.route * uint(31) + uint(7);
	}
	if (!(u.z > 0.05)) {
		r.route = r.route * uint(31) + uint(5);
	}
	return r;
}

#ifdef OPTICS_GROUPS
// (Stage 83) one body's passage as a group of one: its shares the first member's
Traced as_group(Traced r) {
	bool met = r.meetings > 0;
	r.g_pass = vec4(r.pass, 1.0, 1.0, 1.0);
	r.g_absorbed = vec4(r.absorbed, 0.0, 0.0, 0.0);
	r.g_turned = vec4(r.turned, 0.0, 0.0, 0.0);
	r.g_chord = vec4(r.chord, 0.0, 0.0, 0.0);
	r.g_gas = vec4(0.0);
	r.g_glass = vec4(r.glass, 0.0, 0.0, 0.0);
	r.g_meetings = vec4(float(r.meetings), 0.0, 0.0, 0.0);
	r.g_order = vec4(met ? 0.0 : -1.0, -1.0, -1.0, -1.0);
	r.g_met = met ? 1 : 0;
	r.g_solid = r.solid ? 0 : -1;
	r.g_r0 = r.route;
	r.g_r1 = uint(0);
	r.g_r2 = uint(0);
	r.g_r3 = uint(0);
	return r;
}

// what becomes of one ray in a group (`root`: its first body, -1: the shape `s` alone, with the media given): the
// first's media are given (n_glass ... k_core, and `block`: its place in the shapes' head if what lies in its core is
// given, else -1); the others' are read at nm, their cores by the row `row` (trace_core). `z_root`: where the first's
// axis stands.
// (`alpha_glass`, `alpha_core`: the glass's absorption per cm, and the core's where the core is glass, a prism's;
// Stage 46)
// (`k_core`, Stage 78: the core's k, a metal's; nought for a clear core. A ray that comes to a core with k is turned
// back by metal_reflectance and the rest absorbed in its skin: it never goes in)
Traced trace_group(int s, vec3 from, vec3 heading, float n_glass, float n_core, int block, float alpha_glass, float alpha_core, float k_core, int root, float nm, float z_root, float row, vec4 from_here) {
	edge_skip = 0.0; // (Stage 1742, as trace_one)
	Traced r;
	vec3 o = from;
	vec3 u = heading;
	r.pass = 1.0;
	r.absorbed = 0.0;
	r.turned = 0.0;
	r.m_share = 0.0;
	r.m_at = vec3(0.0, 0.0, 0.0);
	r.m_toward = vec3(0.0, 0.0, 1.0);
	r.m_member = 0;
	r.s_share = 0.0;
	r.s_total = 0.0;
	r.s_at = vec3(0.0, 0.0, 0.0);
	r.s_toward = vec3(0.0, 0.0, 1.0);
	r.s_here = vec4(-1.0);
	r.s_member = 0;
	r.chord = 0.0;
	r.glass = 0.0;
	r.first = 0.0;
	r.route = uint(0);
	r.meetings = 0;
	r.left = true;
	r.solid = false;
	r.span = span_none();
	r.g_pass = vec4(1.0);
	r.g_absorbed = vec4(0.0);
	r.g_turned = vec4(0.0);
	r.g_chord = vec4(0.0);
	r.g_gas = vec4(0.0);
	r.g_glass = vec4(0.0);
	r.g_meetings = vec4(0.0);
	r.g_order = vec4(-1.0);
	r.g_met = 0;
	r.g_solid = -1;
	r.g_r0 = uint(0);
	r.g_r1 = uint(0);
	r.g_r2 = uint(0);
	r.g_r3 = uint(0);
	// the members: their shapes, what lies in them, how deep they stand, their cores, and their frames from the first's
	int members = root >= 0 ? group_count(root) : 1;
#ifdef OPTICS_MEMBERS_ASKED
	if (OPTICS_MEMBERS_ASKED == 0) {
		members = 1; // (Stage 465, a study's limit: LAB_MEMBERS_BENT=0) what stands in a vessel is met as it lies (ray_met)
	}
#endif
	if (members == 1) {
		return as_group(trace_one(s, from, heading, n_glass, n_core, block, alpha_glass, alpha_core, k_core, nm, from_here));
	}
	// (each member's frame, shape and media are read from the scene where they are needed, not held: what the loop holds,
	// every pixel's pass pays for in its registers)
	vec4 m_level = vec4(0.0);
	for (int m = 1; m < 4; m++) {
		if (m < members) {
			m_level[m] = float(level_in(root + m) - level_in(root));
		}
	}
	vec4 here = from_here.x < -0.5 ? vec4(0.0) : from_here; // each member's medium where the ray is (0: outside it; Stage 133: a branch's, given)
	int turned = 0; // how often it has been turned back
	bool cut = false; // (Stage 702) turned back once more than allowed (the meniscus stripe, TDD 649 §5)
	vec3 cut_way = vec3(0.0); // (Stage 702) its way when a turn cut it
	int most = TRACE_MOST * members;
	int turns = TRACE_TURNS * members;
	int bends = 0; // (Stage 460) the chords of its way through a graded liquid
	bool any = false; // it has met a surface
	bool ended = false;
	for (int step = 0; step < most + TRACE_BENDS * members + 1; step++) {
		if (ended) {
			break;
		}
		if (r.meetings >= most) {
			bool wet = abs(here.x - 2.0) < 0.5 || abs(here.y - 2.0) < 0.5 || abs(here.z - 2.0) < 0.5 || abs(here.w - 2.0) < 0.5;
			if (cut || !wet || !TRACE_CUTS) {
				break;
			}
			cut = true; // (Stage 702) cut by the meetings allowed while in the liquid: its next chord is its last
		}
#ifdef OPTICS_WORK_HOOK
		OPTICS_WORK_HOOK(1);
		if (step == 8) {
			OPTICS_WORK_HOOK(6);
		}
		if (step == TRACE_MOST - 1) {
			OPTICS_WORK_HOOK(7);
		}
#endif
		// (Stage 114) a member whose core it is in, but over whose rim it now is, it has left by its open mouth (no surface
		// says so): it is in that one no more
		for (int m = 0; m < 4; m++) {
			if (m < members && here[m] > 1.5 && group_in(root, z_root, m, o).y > shape_vec((root + m) * SHAPE_BLOCK + 2).w * scene_vec(HEADER_VECS + (root + m) * BODY_VECS + 1).y) {
				here[m] = 0.0;
			}
		}
		// the innermost member the ray is in (-1: none): the deepest standing, the later of two as deep
		int e = -1;
		for (int m = 0; m < 4; m++) {
			if (m < members && here[m] > 0.5 && (e < 0 || m_level[m] >= m_level[e])) {
				e = m;
			}
		}
		// the nearest surface of any member (the first's cm), and which
		float best = 1.0e30;
		int hit_m = -1;
		int hit = -1;
		// (Stage 460) in a graded liquid: its way bent by the index, a chord at a time, each tried as a straight ray is
		// (in the innermost member's frame)
		Bend bend;
		bend.reach = 1.0e30;
		int bent_in = e >= 0 && here[e] > 1.5 && here[e] < 2.5 && bends < TRACE_BENDS * members ? group_block(root, e, block) : -1;
		FramePair bent_frames;
		if (bent_in >= 0 && shape_vec(bent_in + 12).w > 0.5) {
			bent_frames = group_frames(root, z_root, e);
			bend = bend_from(bent_in, frames_in(bent_frames, e, o), frames_way_in(bent_frames, e, u), nm, e == 0 ? k_core : member_k(root + e, trace_core(root + e, row), nm));
			if (bend.reach < 1.0e29) {
				u = frames_way_out(bent_frames, e, bend.chord);
				best = bend.reach / group_scale(root, e);
			}
		}
		bool bending = bend.reach < 1.0e29;
		bool passes = true; // it passes every member by
		// (to the members it has: a bound the compiler cannot know keeps the loop one loop, not four copies of its
		// surfaces' loops)
		for (int m = 0; m < members; m++) {
			int sm = m == 0 ? s : int(shape_vec((root + m) * SHAPE_BLOCK).x);
			if (sm < 0) {
				continue;
			}
			if (trace_spans != 0 && root >= 0 && (span_bit(root + m) & trace_spans) != 0) {
				continue; // (Stage 96) a bridge the ray has met in another layer: the same vessel
			}
			float sc = group_scale(root, m);
			FramePair fm = group_frames(root, z_root, m); // (Stage 287: its frames read once for the two)
			vec3 om = frames_in(fm, m, o);
			vec3 um = frames_way_in(fm, m, u);
			float best_m = best * sc;
			bool pieced = shape_pieced(sm); // (Stage 96) made from a path: its patches by its pieces
			int count = pieced ? 0 : int(shape_vec(sm).x);
			float reach = shape_vec(sm).y; // how far from its axis the shape reaches
			// Where the ray can meet the shape (Stage 33): within its reach from the axis. The heights it has there, and
			// the nearest it comes to the axis: a surface wholly above or below those heights, or wholly nearer the
			// axis, is not tried. (A group of pixels on the GPU pays for every surface any of them tries.)
			float y_lo = -1.0e30;
			float y_hi = 1.0e30;
			float rho_least = 0.0;
			float ua = um.x * um.x + um.z * um.z;
			if (reach < 1.0e29 && ua > 1.0e-12) {
				float ub = om.x * um.x + om.z * um.z;
				float uc = om.x * om.x + om.z * om.z;
				float within = ub * ub - ua * (uc - reach * reach);
				if (!(within > 0.0)) {
					continue; // it passes the shape by
				}
				float root_w = sqrt(within);
				float t_in = max((-ub - root_w) / ua, 0.0);
				float t_out = (-ub + root_w) / ua;
				if (!(t_out > 0.0)) {
					continue; // the shape is behind it
				}
				y_lo = om.y + min(um.y * t_in, um.y * t_out) - 4.0 * TRACE_SLACK;
				y_hi = om.y + max(um.y * t_in, um.y * t_out) + 4.0 * TRACE_SLACK;
				rho_least = sqrt(max(uc - ub * ub / ua, 0.0)) - 4.0 * TRACE_SLACK;
			}
			passes = false;
			for (int i = 0; i < 64; i++) {
				if (i >= count) {
					break;
				}
				int at = sm + 1 + i * SHAPE_PATCH;
				vec4 hr = shape_vec(at + 2);
				if (hr.y < y_lo || hr.x > y_hi || hr.w < rho_least) {
					continue;
				}
				vec4 qa = shape_vec(at);
				vec4 ql = shape_vec(at + 1);
				if (ql.w > 0.5) {
					continue; // a torus: after the others, and only before the nearest of them
				}
				// f(o + t u) = a t^2 + b t + c
#ifdef OPTICS_WORK_HOOK
				OPTICS_WORK_HOOK(2);
#endif
				float a = qa.x * um.x * um.x + qa.y * um.y * um.y + qa.z * um.z * um.z;
				float b = 2.0 * (qa.x * om.x * um.x + qa.y * om.y * um.y + qa.z * om.z * um.z) + (ql.x * um.x + ql.y * um.y + ql.z * um.z);
				float c = qa.x * om.x * om.x + qa.y * om.y * om.y + qa.z * om.z * om.z + (ql.x * om.x + ql.y * om.y + ql.z * om.z) + qa.w;
				float root0 = -1.0;
				float root1 = -1.0;
				if (abs(a) < 1.0e-14) {
					if (abs(b) > 1.0e-14) {
						root0 = -c / b;
					}
				} else {
					float disc = b * b - 4.0 * a * c;
					if (disc >= 0.0) {
						// the stable pair: no cancellation in the smaller root
						float q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * sqrt(disc));
						root0 = q / a;
						if (q != 0.0) {
							root1 = c / q;
						}
					}
				}
				if (root0 > TRACE_NEAR && root0 < best_m && patch_within(at, ray_point(om, um, root0))) {
					best_m = root0;
					best = root0 / sc;
					hit = i;
					hit_m = m;
				}
				if (root1 > TRACE_NEAR && root1 < best_m && patch_within(at, ray_point(om, um, root1))) {
					best_m = root1;
					best = root1 / sc;
					hit = i;
					hit_m = m;
				}
			}
			for (int i = 0; i < 64; i++) {
				if (i >= count) {
					break;
				}
				int at = sm + 1 + i * SHAPE_PATCH;
				vec4 hr = shape_vec(at + 2);
				if (hr.y < y_lo || hr.x > y_hi || hr.w < rho_least) {
					continue;
				}
				if (shape_vec(at + 1).w > 0.5) {
					float t = torus_meet(at, om, um, TRACE_NEAR, best_m);
					if (t > TRACE_NEAR && t < best_m) {
						best_m = t;
						best = t / sc;
						hit = i;
						hit_m = m;
					}
				}
			}
			if (pieced) {
				vec2 met = pieces_meet(sm, om, um);
				if (met.y > -0.5 && met.x < best_m) {
					best_m = met.x;
					best = met.x / sc;
					hit = int(met.y);
					hit_m = m;
				}
			}
		}
		if (passes && e < 0) {
			break; // it passes every member by
		}
		// (Stage 287) the media of the member it is in, read once a step: they were read again at a crossing within it, on
		// the way to the surface and at the surface (three rows of its spectra each time)
		vec4 e_media = e < 0 ? vec4(1.0) : (e == 0 ? vec4(n_glass, n_core, alpha_glass, alpha_core) : member_media(root + e, trace_core(root + e, row), nm));
		if (e >= 0 && group_block(root, e, block) >= 0 && (here[e] > 1.5)) {
			// within the innermost member's core (Stage 30): the nearest place before the glass where what the ray is in
			// changes
			int be = group_block(root, e, block);
			float sc = group_scale(root, e);
			FramePair fe = group_frames(root, z_root, e); // (Stage 287)
			vec3 oe = frames_in(fe, e, o);
			vec3 ue = frames_way_in(fe, e, u);
			vec2 crossing = inside_crossing(be, oe, ue, best * sc);
			if (crossing.x > 0.0) {
				int which = int(crossing.y);
				int medium = int(here[e]);
				vec4 media = e_media;
				float k_e = e == 0 ? k_core : member_k(root + e, trace_core(root + e, row), nm);
				if (medium == 2) {
					r.g_chord[e] = r.g_chord[e] + crossing.x;
				} else if (medium == 3) {
					r.g_gas[e] = r.g_gas[e] + crossing.x;
				}
				float kept_in = exp(-(medium == 2 ? media.w : 0.0) * crossing.x);
				r.g_absorbed[e] = r.g_absorbed[e] + r.g_pass[e] * (1.0 - kept_in);
				r.g_pass[e] = r.g_pass[e] * kept_in;
				o = ray_point(o, u, crossing.x / sc);
				oe = ray_point(oe, ue, crossing.x);
				if (bending) {
					u = frames_way_out(fe, e, bend_way(bend, be, crossing.x / bend.reach)); // (Stage 460: its way there)
				}
				r.meetings = r.meetings + 1;
				if (cut) {
					break; // (Stage 702) the chord past the turn it was cut at taken: it ends here, as it is (below)
				}
				r = member_met(r, e);
				r.span = span_group(r.span, trace_level.x * o.x + trace_level.y * o.y, root, here, e); // (Stage 1818: in which bodies)
				int beyond = inside_medium(be, ray_point(oe, ue, TRACE_NUDGE));
				if (beyond == 4) {
					r.solid = true;
					r.g_solid = e;
					r = route_mark(r, e, uint(200 + which));
					break;
				}
				vec3 cn = inside_normal(be, which, oe);
				float cn_length = sqrt(dot3(cn, cn));
				if (!(cn_length > 0.0)) {
					continue;
				}
				cn = vec3(cn.x / cn_length, cn.y / cn_length, cn.z / cn_length);
				cn = frames_way_out(fe, e, cn); // (in the first's frame)
				if (dot3(cn, u) > 0.0) {
					cn = vec3(-cn.x, -cn.y, -cn.z);
				}
				// (Stage 127: a liquid's index and k are its stratum's, where the ray is and where it goes)
				vec2 lm1 = medium == 2 ? liquid_media(be, ray_point(oe, ue, -TRACE_NUDGE), nm, media.y, k_e) : vec2(trace_index(medium, media.x, media.y), 0.0);
				vec2 lm2 = beyond == 2 ? liquid_media(be, ray_point(oe, ue, TRACE_NUDGE), nm, media.y, k_e) : vec2(trace_index(beyond, media.x, media.y), 0.0);
				float c1 = lm1.x;
				float c2 = lm2.x;
				float ccos_i = -dot3(cn, u);
				if (beyond == 2 && lm2.y > 0.0) {
					// onto a metal (Stage 78): turned back by its reflectance, the rest absorbed
					float cr = metal_reflectance(c1, c2, lm2.y, ccos_i);
					r.g_absorbed[e] = r.g_absorbed[e] + r.g_pass[e] * (1.0 - cr);
					r.g_pass[e] = r.g_pass[e] * cr;
					u = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					r = route_mark(r, e, uint(2 * (100 + which)) + uint(600));
					edge_skip = which == 7 ? 2.0 * edge_settle : 0.0; // (Stage 1100) the edge not met again within its own error
					continue;
				}
				float ceta = c1 / c2;
				float csin2 = ceta * ceta * (1.0 - ccos_i * ccos_i);
				if (csin2 >= 1.0) {
					turned = turned + 1;
					if (turned > turns) {
						if (cut || !TRACE_CUTS) {
							break;
						}
						cut = true; // (Stage 702) once too often: the turn is taken and its next chord is its last,
						cut_way = u; // and from there it goes on as it came (its way when cut)
					}
					u = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					r = route_mark(r, e, uint(2 * (100 + which) + 1));
					edge_skip = which == 7 ? 2.0 * edge_settle : 0.0; // (Stage 1100) the edge not met again within its own error
					continue;
				}
				float ccos_t = sqrt(1.0 - csin2);
				float crs = (c1 * ccos_i - c2 * ccos_t) / (c1 * ccos_i + c2 * ccos_t);
				float crp = (c1 * ccos_t - c2 * ccos_i) / (c1 * ccos_t + c2 * ccos_i);
				if (from_here.x < -0.5) {
					float cw = r.g_pass[e] * 0.5 * (crs * crs + crp * crp);
					vec3 cv = vec3(u.x + 2.0 * ccos_i * cn.x, u.y + 2.0 * ccos_i * cn.y, u.z + 2.0 * ccos_i * cn.z);
					if (r.m_share == 0.0) { // (Stage 109) the first clear surface: the beam's mirror
						r.m_share = cw;
						r.m_at = o;
						r.m_toward = cv;
						r.m_member = e;
					} else { // (Stage 133) a later one: a branch
						r.s_total = r.s_total + cw;
						if (branch_take(cw, cw, r.s_total, r.s_share)) {
							r.s_share = cw;
							r.s_at = o;
							r.s_toward = cv;
							r.s_here = here;
							r.s_member = e;
						}
					}
				}
				r.g_turned[e] = r.g_turned[e] + r.g_pass[e] * 0.5 * (crs * crs + crp * crp);
				r.g_pass[e] = r.g_pass[e] * (1.0 - 0.5 * (crs * crs + crp * crp));
				float ck = ceta * ccos_i - ccos_t;
				u = vec3(ceta * u.x + ck * cn.x, ceta * u.y + ck * cn.y, ceta * u.z + ck * cn.z);
				here[e] = float(beyond);
				r = route_mark(r, e, uint(2 * (100 + which)));
				edge_skip = which == 7 ? edge_settle * (1.0 + ccos_i / max(ccos_t, 1.0e-6)) : 0.0; // (Stage 1100) the edge not met again within its own error
				continue;
			}
		}
		if (bending && hit < 0) {
			// (Stage 460) nothing met along the chord: on to its end, and its way there (past a knot, on into the next half)
			r.g_chord[e] = r.g_chord[e] + bend.reach;
			float kept_bent = exp(-e_media.w * bend.reach);
			r.g_absorbed[e] = r.g_absorbed[e] + r.g_pass[e] * (1.0 - kept_bent);
			r.g_pass[e] = r.g_pass[e] * kept_bent;
			o = ray_point(o, u, bend.reach / group_scale(root, e));
			bends = bends + 1;
			r.span = span_group(r.span, trace_level.x * o.x + trace_level.y * o.y, root, here, e); // (Stage 1818: in which bodies)
			BendOn on;
			on.way = bend_way(bend, bent_in, 1.0);
			on.back = false;
			if (bend.knot) {
				on = bend_on(bent_in, bend, frames_in(bent_frames, e, o), nm);
			}
			u = frames_way_out(bent_frames, e, on.way);
			if (on.back) {
				r = route_mark(r, e, uint(219)); // (turned back whole at a step)
			}
			continue;
		}
		if (hit < 0) {
			break;
		}
		// on to the surface: what the medium it is in takes in on the way (the innermost member's)
		if (e >= 0) {
			int medium = int(here[e]);
			float cm_e = best * group_scale(root, e);
			if (medium == 2) {
				r.g_chord[e] = r.g_chord[e] + cm_e;
			} else if (medium == 3) {
				r.g_gas[e] = r.g_gas[e] + cm_e;
			}
			vec4 media = e_media;
			// what the glass takes in along the way (Stage 46: nothing in the visible, where alpha is 0); (Stage 1429) in the
			// visible its path, its absorption read at each wavelength (glass_carried)
			r.g_glass[e] = r.g_glass[e] + (medium == 1 && glass_carried() ? cm_e : 0.0);
			float alpha = medium == 1 ? (glass_carried() ? 0.0 : media.z) : (medium == 2 ? media.w : 0.0);
			float kept = exp(-alpha * cm_e);
			r.g_absorbed[e] = r.g_absorbed[e] + r.g_pass[e] * (1.0 - kept);
			r.g_pass[e] = r.g_pass[e] * kept;
			if (alpha > 0.0 && r.g_pass[e] < 1.0e-9) {
				// taken in, all but nothing (glass in the long-wave): it goes no further, one way at every wavelength, and
				// brings nothing from beyond (its pass is nothing)
				r.g_absorbed[e] = r.g_absorbed[e] + r.g_pass[e];
				r.g_pass[e] = 0.0;
				// (where it would land is no wavelength's: it goes on from where it met the shape, as it came, so the rays of a
				// stretch go one way however the glass's index swings across its band)
				r = route_mark(r, e, uint(11));
				r.at = from;
				r.toward = heading;
				r.left = false;
				ended = true;
				break;
			}
		} else if (!any) {
			r.first = r.first + best;
		}
		o = ray_point(o, u, best);
		if (bending) {
			u = frames_way_out(bent_frames, e, bend_way(bend, bent_in, best * group_scale(root, e) / bend.reach)); // (Stage 460: its way there)
		}
		any = true;
		r.meetings = r.meetings + 1;
		if (cut) {
			break; // (Stage 702) the chord past the turn it was cut at taken: it ends here, as it is (below)
		}
		r.span = span_group(r.span, trace_level.x * o.x + trace_level.y * o.y, root, here, hit_m); // (Stage 1818: in which bodies)
		// the surface's normal (in its member's frame), and which medium is beyond it
		int at = (hit_m == 0 ? s : int(shape_vec((root + hit_m) * SHAPE_BLOCK).x)) + 1 + hit * SHAPE_PATCH;
		vec4 qa = shape_vec(at);
		vec4 ql = shape_vec(at + 1);
		vec4 media = shape_vec(at + 5);
		FramePair fj = group_frames(root, z_root, hit_m); // (Stage 287)
		vec3 oj = frames_in(fj, hit_m, o);
		vec3 uj = frames_way_in(fj, hit_m, u);
		vec3 n = vec3(2.0 * qa.x * oj.x + ql.x, 2.0 * qa.y * oj.y + ql.y, 2.0 * qa.z * oj.z + ql.z);
		if (ql.w > 0.5) {
			vec4 ring = shape_vec(at + 4);
			float rho = sqrt(oj.x * oj.x + oj.z * oj.z);
			float k = rho > 0.0 ? 2.0 * (rho - ring.x) / rho : 0.0;
			n = vec3(k * oj.x, 2.0 * (oj.y - ring.y), k * oj.z);
		}
		if (shape_pieced(at - 1 - hit * SHAPE_PATCH)) {
			n = piece_normal(at - 1 - hit * SHAPE_PATCH, hit, oj); // (Stage 96) in its piece's frame, turned back
		}
		float n_length = sqrt(dot3(n, n));
		if (!(n_length > 0.0)) {
			continue;
		}
		n = vec3(n.x / n_length, n.y / n_length, n.z / n_length);
		bool rising = dot3(n, uj) > 0.0; // from f < 0 to f > 0
		int there = rising ? int(media.z) : int(media.y);
		int own = int(here[hit_m]);
		if (there == (own == 3 ? 2 : own)) {
			continue; // grazing, or a surface between two parts of one medium
		}
		// a member's surface inside one that stands deeper is not met there: its medium alone changes
		bool hidden = false;
		for (int m = 0; m < 4; m++) {
			hidden = hidden || (m < members && m != hit_m && here[m] > 0.5 && m_level[m] > m_level[hit_m]);
		}
		if (hidden) {
			here[hit_m] = float(there);
			continue;
		}
		r = member_met(r, hit_m);
		int bj = group_block(root, hit_m, block);
		if (bj >= 0 && there == 2) {
			// into the core (Stage 30): its liquid, the air over it, or the sediment lying against the glass
			there = inside_medium(bj, ray_point(oj, uj, TRACE_NUDGE));
			if (there == 4) {
				r.solid = true;
				r.g_solid = hit_m;
				r = route_mark(r, hit_m, uint(2 * (hit + 1)) + uint(300));
				break;
			}
		}
		// what is beyond: its own medium, or (leaving it) what of the next one out is there
		int after = there != 0 ? hit_m : -1;
		int after_medium = there;
		if (there == 0) {
			int next = -1;
			for (int m = 0; m < 4; m++) {
				if (m < members && m != hit_m && here[m] > 0.5 && (next < 0 || m_level[m] >= m_level[next])) {
					next = m;
				}
			}
			if (next >= 0) {
				int medium = int(here[next]);
				int bn = group_block(root, next, block);
				if (bn >= 0 && medium > 1) {
					FramePair fn = group_frames(root, z_root, next); // (Stage 287)
					vec3 on = frames_in(fn, next, o);
					vec3 un = frames_way_in(fn, next, u);
					medium = inside_medium(bn, ray_point(on, un, TRACE_NUDGE));
					if (medium == 4) {
						here[hit_m] = 0.0;
						r.solid = true;
						r.g_solid = next;
						r = member_met(r, next);
						r = route_mark(r, next, uint(2 * (hit + 1)) + uint(300));
						break;
					}
					here[next] = float(medium);
				}
				after = next;
				after_medium = medium;
			}
		}
		vec4 before_media = e_media;
		vec4 after_media = after < 0 ? vec4(1.0) : (after == e ? e_media : (after == 0 ? vec4(n_glass, n_core, alpha_glass, alpha_core) : member_media(root + after, trace_core(root + after, row), nm)));
		float k_after = after < 0 || after_medium != 2 ? 0.0 : (after == 0 ? k_core : member_k(root + after, trace_core(root + after, row), nm));
		n = rising ? vec3(-n.x, -n.y, -n.z) : n; // against the ray
		n = frames_way_out(fj, hit_m, n); // (in the first's frame)
		float n1 = e < 0 ? 1.0 : trace_index(int(here[e]), before_media.x, before_media.y);
		float n2 = after < 0 ? 1.0 : trace_index(after_medium, after_media.x, after_media.y);
		// (Stage 127: a liquid's index and k are its stratum's, where the ray is and where it goes, each in its member's
		// frame)
		if (e >= 0 && int(here[e]) == 2) {
			FramePair fb = group_frames(root, z_root, e); // (Stage 287)
			n1 = liquid_media(group_block(root, e, block), ray_point(frames_in(fb, e, o), frames_way_in(fb, e, u), -TRACE_NUDGE), nm, n1, 0.0).x;
		}
		if (after >= 0 && after_medium == 2) {
			FramePair fa = group_frames(root, z_root, after); // (Stage 287)
			vec2 lm = liquid_media(group_block(root, after, block), ray_point(frames_in(fa, after, o), frames_way_in(fa, after, u), TRACE_NUDGE), nm, n2, k_after);
			n2 = lm.x;
			k_after = lm.y;
		}
		float cos_i = -dot3(n, u);
		if (k_after > 0.0) {
			// onto a metal (Stage 78): turned back by its reflectance, the rest absorbed
			float mr = metal_reflectance(n1, n2, k_after, cos_i);
			r.g_absorbed[hit_m] = r.g_absorbed[hit_m] + r.g_pass[hit_m] * (1.0 - mr);
			r.g_pass[hit_m] = r.g_pass[hit_m] * mr;
			u = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			r = route_mark(r, hit_m, uint(2 * (hit + 1)) + uint(600));
			continue;
		}
		float eta = n1 / n2;
		float sin2 = eta * eta * (1.0 - cos_i * cos_i);
		if (sin2 >= 1.0) {
			// turned back, all of it
			turned = turned + 1;
			if (turned > turns) {
				if (cut || !TRACE_CUTS) {
					break;
				}
				cut = true; // (Stage 702) once too often: the turn is taken and its next chord is its last,
				cut_way = u; // and from there it goes on as it came (its way when cut)
			}
			u = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			r = route_mark(r, hit_m, uint(2 * (hit + 1) + 1));
			continue;
		}
		float cos_t = sqrt(1.0 - sin2);
		float rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t);
		float rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
		if (from_here.x < -0.5) {
			float w = r.g_pass[hit_m] * 0.5 * (rs * rs + rp * rp);
			vec3 v = vec3(u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z);
			if (r.m_share == 0.0) { // (Stage 109) the first clear surface: the beam's mirror
				r.m_share = w;
				r.m_at = o;
				r.m_toward = v;
				r.m_member = hit_m;
			} else { // (Stage 133) a later one: a branch
				r.s_total = r.s_total + w;
				if (branch_take(w, w, r.s_total, r.s_share)) {
					r.s_share = w;
					r.s_at = o;
					r.s_toward = v;
					r.s_here = here;
					r.s_member = hit_m;
				}
			}
		}
		r.g_turned[hit_m] = r.g_turned[hit_m] + r.g_pass[hit_m] * 0.5 * (rs * rs + rp * rp);
		r.g_pass[hit_m] = r.g_pass[hit_m] * (1.0 - 0.5 * (rs * rs + rp * rp));
		float k = eta * cos_i - cos_t;
		u = vec3(eta * u.x + k * n.x, eta * u.y + k * n.y, eta * u.z + k * n.z);
		here[hit_m] = float(there);
		r = route_mark(r, hit_m, uint(2 * (hit + 1)));
	}
	if (!ended) {
		r.at = o;
		r.toward = dot3(cut_way, cut_way) > 0.0 ? cut_way : u; // (Stage 702) a turn cut it: as it came
	}
	if (r.solid) {
		// it ended in the sediment: it reaches no wall, and what its surfaces passed is what lights the sediment
		r.left = false;
	} else if (!ended && r.g_met > 0) {
		int first_met = int(r.g_order.x);
		bool inside = here.x > 0.5 || here.y > 0.5 || here.z > 0.5 || here.w > 0.5;
		if (inside) {
			// still inside, turned back more often than is allowed or after every meeting allowed: it goes straight
			// on from where it is, as if the rest of the body were not there, with what its surfaces have passed
			r = route_mark(r, first_met, uint(7));
		}
		if (!(u.z > 0.05)) {
			r = route_mark(r, first_met, uint(5));
		}
	}
	// the first member's, as one body's
	r.pass = r.g_pass.x;
	r.absorbed = r.g_absorbed.x;
	r.turned = r.g_turned.x;
	r.chord = r.g_chord.x;
	r.glass = r.g_glass.x;
	r.route = r.g_r0;
	return r;
}

#endif

// what becomes of one ray in one shape, alone: where it last was and which way it went on (cm, the shape's frame), what
// its surfaces passed, its path in the core, how far it went before it met the shape, its route
Traced trace_shape(int s, vec3 from, vec3 heading, float n_glass, float n_core, int block, float alpha_glass, float alpha_core, float k_core) {
#ifdef OPTICS_GROUPS
	return trace_group(s, from, heading, n_glass, n_core, block, alpha_glass, alpha_core, k_core, -1, 550.0, 0.0, 0.0, vec4(-1.0));
#else
	return trace_one(s, from, heading, n_glass, n_core, block, alpha_glass, alpha_core, k_core, 550.0, vec4(-1.0));
#endif
}

// What one body does to a ray on its way through the one world of the screen's pixels (x across, y down, z
// away from the eye): the ray it leaves on, how far along the ray it was met, what its surfaces passed, its
// path in its liquid (cm). Its core: its liquid (0), the air over it (1), or glass all through (2).
struct BodyMet {
	vec4 span; // the rows of the screen between which it met a body that something lies in (none: x above y; Stage 1818: x to y in wide bodies, z to w in narrow ones)
	bool met;
	float entry;
	float pass;
	float absorbed; // (Stage 46)
	float turned;
	float chord;
	float glass; // (Stage 1429) its path in its glass, cm (glass_carried)
	bool left;
	bool solid; // it ended in the body's sediment (Stage 30)
	float stratum; // (Stage 476) and in which of its strata (stratum_of; 0: its own colour)
	uint route;
	vec3 at;
	vec3 toward;
	// (Stage 109) its mirror: the first clear surface's share of what its surfaces turned away, the line it turned back
	// along (the screen's frame: a ray of its own, walked as a ray a mercury mirror turns back), and (in a group) which
	// of the bodies met, in their order, it was
	float m_share;
	vec3 m_at;
	vec3 m_toward;
	int m_slot;
	// (Stage 133) its later branch kept (Traced's s_*): its share, its later surfaces' together, where it starts and which
	// way (the body's frame: its tracer starts there again), where on the screen, the media, and which of the bodies met
	float s_share;
	float s_total;
	vec3 s_at;
	vec3 s_toward;
	vec2 s_where;
	vec4 s_here;
	int s_slot;
#ifdef OPTICS_GROUPS
	// (Stage 83) its group's bodies the ray met, in the order it first met them (their indices; -1 after the last), how
	// many, each one's own share (as the group's Traced), its chord in its liquid (cm; nought where it holds none), and
	// whether it ended in its sediment (the body's index; -1 none); each one's route
	vec4 g_body;
	int g_met;
	vec4 g_pass;
	vec4 g_absorbed;
	vec4 g_turned;
	vec4 g_chord;
	vec4 g_gas; // (Stage 382) a member standing in another: the gas its traced way crossed (cm; -1: read where it is met)
	vec4 g_glass; // (Stage 1429) each one's path in its glass (cm)
	int g_solid;
	uint g_r0;
	uint g_r1;
	uint g_r2;
	uint g_r3;
#endif
};

// (Stage 114) what of a group's bodies the ray met the walk reads: how many, which (the k-th, its first `root`), each
// one's share, and whether it ended in one's sediment; without groups compiled, the one body's
#ifdef OPTICS_GROUPS
int met_count(BodyMet e) {
	return e.g_met;
}
int met_body(BodyMet e, int k, int root) {
	return k < e.g_met ? int(e.g_body[k]) : root;
}
bool met_solid(BodyMet e, int body) {
	return e.g_solid == body;
}
float met_pass(BodyMet e, int k) {
	return e.g_pass[k];
}
float met_chord(BodyMet e, int k) {
	return e.g_chord[k];
}
float met_gas(BodyMet e, int k) {
	return e.g_gas[k];
}
float met_absorbed(BodyMet e, int k) {
	return e.g_absorbed[k];
}
float met_glass(BodyMet e, int k) {
	return e.g_glass[k];
}
uint met_route(BodyMet e, int k) {
	return k == 0 ? e.g_r0 : (k == 1 ? e.g_r1 : (k == 2 ? e.g_r2 : e.g_r3));
}
// (Stage 109) the mirror's share of the k-th body met (none but the one whose surface it was); its light is the mirror's
// own ray's, walked after the ray's
vec2 met_mirror(BodyMet e, int k) {
	return k == e.m_slot ? vec2(e.m_share, 0.0) : vec2(0.0, 0.0);
}
// (Stage 133) the k-th body's later branch kept: its share and its later surfaces' together; and all its surfaces turned away
vec2 met_branch(BodyMet e, int k) {
	return k == e.s_slot ? vec2(e.s_share, e.s_total) : vec2(0.0, 0.0);
}
float met_turned(BodyMet e, int k) {
	return e.g_turned[k];
}
#else
int met_count(BodyMet e) {
	return e.met ? 1 : 0;
}
int met_body(BodyMet e, int k, int root) {
	return root;
}
bool met_solid(BodyMet e, int body) {
	return e.solid;
}
float met_pass(BodyMet e, int k) {
	return e.pass;
}
float met_chord(BodyMet e, int k) {
	return e.chord;
}
float met_gas(BodyMet e, int k) {
	return -1.0;
}
float met_absorbed(BodyMet e, int k) {
	return e.absorbed;
}
float met_glass(BodyMet e, int k) {
	return e.glass;
}
uint met_route(BodyMet e, int k) {
	return e.route;
}
vec2 met_mirror(BodyMet e, int k) {
	return vec2(e.m_share, 0.0);
}
vec2 met_branch(BodyMet e, int k) {
	return k == e.s_slot ? vec2(e.s_share, e.s_total) : vec2(0.0, 0.0);
}
float met_turned(BodyMet e, int k) {
	return e.turned;
}
#endif

// (Stage 1616, 1690, 1743) how much a flat thing of a layer is met by its depth against what a ray met in a complex, 0 to 1.
// 0 where all of it is on the layer's plane: there the flat thing is met where the line as it arrives crosses it, as it is
// drawn at rest (what stands under a vessel on the plane, a burner's ring, the bench's front, is behind no vessel's floor
// there). 0 too for what is as deep as a body the ray met: its own print, coat or crack, a syringe's plunger, wherever the
// hand holds it. 1 where a body the ray met (Stage 1690: it alone, not every one of the group's) and the flat thing stand
// apart; between, over the last pixels of the way to the plane, a share, so that what is let go comes to its picture at rest
// and does not turn into it at once
float stands_apart(int k, BodyMet met, int root) {
	float off = 0.0;
	float from_k = APART_PX;
	for (int j = 0; j < met_count(met) && j < 4; j++) {
		float d = depth_of(met_body(met, j, root));
		off = max(off, abs(d));
		from_k = min(from_k, abs(depth_of(k) - d));
	}
	return clamp((min(off, from_k) - 1.0e-3) / APART_PX, 0.0, 1.0);
}

// (Stage 430) what meets nothing: a line on through lp along lu. Its own function, so that a search that starts from it
// (ray_met) holds no copy of the tracer for it
// (Stage 476, GAME_SPEC §11 A sediment's strata coloured) the colour a ray that ended in a body's sediment at p (the
// screen's frame) takes: the key of the part it ended in, by its level in the body's lie (the band under whose top it
// lies, else its pile; SEDIMENT_AT's table). 0: its own set's colour; k: the k-th set from the table's first (sediment_set)
float stratum_of(int body, vec3 p) {
	int table = set_of(body) * ROWS_PER_SET * ROW + TEMPS_ROW * ROW + SEDIMENT_AT;
	float parts = row_value(table);
	int block = body * SHAPE_BLOCK;
	if (!(parts > 0.5 || shape_vec(block + 15).y > shape_vec(block + 15).x)) { // (Stage 485: nor a slab)
		return 0.0;
	}
	vec4 turn = shape_vec(block + 1);
	vec4 rect = shape_vec(block + 2);
	bool turned = shape_vec(block).w != 0.0;
	float c = turned ? turn.z : 1.0;
	float sn = turned ? turn.w : 0.0;
	vec2 pivot = turned ? vec2(turn.x, turn.y) : vec2(0.0, 0.0);
	float cm = scene_vec(HEADER_VECS + body * BODY_VECS + 1).y;
	float x = (pivot.x + (p.x - pivot.x) * c + (p.y - pivot.y) * sn - (rect.x + rect.z * 0.5)) * cm;
	float y = (rect.y + rect.w - (pivot.y - (p.x - pivot.x) * sn + (p.y - pivot.y) * c)) * cm;
	vec4 up = shape_vec(block + 3);
	float level = shape_vec(block + 4).w > 1.5 ? y : up.x * x + up.y * y; // (Stage 554: a block's, of its own frame)
	// (Stage 485) a slab it came to the face of, from over it or from under it
	int slab = max(slab_at(block, level - 2.0e-3), slab_at(block, level + 2.0e-3));
	vec4 r0 = shape_vec(block + 18); // (Stage 645: the heap of what floats, its top slab's)
	slab = slab < 0 && r0.x > 0.0 && level > r0.w - 2.0e-3 && level <= r0.w + r0.x + 2.0e-3 ? int(shape_vec(block + 19).z + 0.5) : slab;
	if (slab >= 0) {
		return row_value(table + SEDIMENT_SLABS + slab);
	}
	if (!(parts > 0.5)) {
		return 0.0;
	}
	int part = int(parts + 0.5) - 1; // (its pile, unless under a band's top)
	for (int j = SEDIMENT_SETS - 2; j >= 0; j--) {
		if (float(j) < parts - 1.5 && level <= row_value(table + 2 + j) + 2.0e-3) {
			part = j;
		}
	}
	return row_value(table + SEDIMENT_KEYS + part);
}
// the set a layer that met a body `how` (met_put's: 3 + its key where it ended in its sediment) is coloured by; (Stage
// 487) one under 2.5, none of it its sediment, by what it holds up's (cloud_set)
int sediment_set(int body, float how) {
	return how > 3.5 ? int(row_value(set_of(body) * ROWS_PER_SET * ROW + TEMPS_ROW * ROW + SEDIMENT_AT + 1)) + int(how - 3.5) : how < 2.5 ? cloud_set(body) : set_of(body);
}

BodyMet body_none(vec3 lp, vec3 lu) {
	BodyMet e;
	e.met = false;
	e.entry = 0.0;
	e.pass = 1.0;
	e.absorbed = 0.0;
	e.turned = 0.0;
	e.chord = 0.0;
	e.glass = 0.0;
	e.left = true;
	e.solid = false;
	e.stratum = 0.0;
	e.route = uint(0);
	e.at = lp;
	e.toward = lu;
	e.m_share = 0.0;
	e.m_at = lp;
	e.m_toward = lu;
	e.m_slot = 0;
	e.s_share = 0.0;
	e.s_total = 0.0;
	e.s_at = lp;
	e.s_toward = lu;
	e.s_where = vec2(lp.x, lp.y);
	e.s_here = vec4(-1.0);
	e.s_slot = -1;
	e.span = span_none();
#ifdef OPTICS_GROUPS
	e.g_body = vec4(-1.0);
	e.g_met = 0;
	e.g_pass = vec4(1.0);
	e.g_absorbed = vec4(0.0);
	e.g_turned = vec4(0.0);
	e.g_chord = vec4(0.0);
	e.g_gas = vec4(-1.0);
	e.g_glass = vec4(0.0);
	e.g_solid = -1;
	e.g_r0 = uint(0);
	e.g_r1 = uint(0);
	e.g_r2 = uint(0);
	e.g_r3 = uint(0);
#endif
	return e;
}

// (`alone`: the body's own surfaces, none standing in it)
// (Stage 133: `from_here`, a branch's media, its x negative for none: then lp and lu are where it starts and which way, in
// the body's frame, and `from_row` the row its cores are read at)
BodyMet trace_body(int body, int core, float nm, float z_axis, vec3 lp, vec3 lu, bool alone, vec4 from_here, float from_row) {
	BodyMet e = body_none(lp, lu);
	int block = body < 0 ? -1 : body * SHAPE_BLOCK;
	int s = body < 0 ? -1 : int(shape_vec(block).x);
	if (s < 0) {
		return e;
	}
	span_body = body; // (Stage 1818: whose crossings its tracer keeps)
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 head = shape_vec(block);
	vec4 turn = shape_vec(block + 1);
	vec4 rect = shape_vec(block + 2); // where it stands upright
	vec4 form = scene_vec(at + 1);
	bool prism = form.x > 1.5;
	bool lies = head.z > 0.5;
	bool turned = head.w != 0.0;
	float cm = form.y;
	float axis = rect.x + rect.z * 0.5 + (prism ? scene_vec(at + 3).z : 0.0);
	int start = set_of(body) * ROWS_PER_SET * ROW;
	float n_glass = row_at(start + 4 * ROW, nm);
	float n_in = core == 0 || lies ? row_at(start + 3 * ROW, nm) : (core == 2 ? n_glass : 1.0);
	float alpha = row_at(start + 2 * ROW, nm); // its glass's absorption per cm (Stage 46)
	float k_in = (core == 0 || lies) && !prism ? row_at(start + LIQUID_K_ROW * ROW, nm) : 0.0; // its liquid's k (Stage 78)
	// The body's frame: cm from its axis, y up from its foot. Turned (Stage 30; upside down is half a turn), the
	// line is turned back about the pivot first, and the line it leaves on turned forward again.
	float c = turned ? turn.z : 1.0;
	float sn = turned ? turn.w : 0.0;
	vec2 pivot = turned ? vec2(turn.x, turn.y) : vec2(0.0, 0.0);
	float base = rect.y + rect.w;
	vec3 back_p = vec3(pivot.x + (lp.x - pivot.x) * c + (lp.y - pivot.y) * sn, pivot.y - (lp.x - pivot.x) * sn + (lp.y - pivot.y) * c, lp.z);
	vec3 u = vec3(lu.x * c + lu.y * sn, -(-lu.x * sn + lu.y * c), lu.z);
	vec3 p = vec3((back_p.x - axis) * cm, (base - back_p.y) * cm, (back_p.z - z_axis) * cm);
	// from just before the body, on the line: where the line is nearest its middle, less its reach (a far
	// start loses the surfaces' precision in single precision)
	float reach = 1.01 * sqrt(rect.z * rect.z * 0.25 + rect.w * rect.w * 0.25) * cm + 0.1 + (prism ? rect.z * cm : 0.0);
	vec3 middle = vec3(0.0, rect.w * 0.5 * cm, 0.0);
	if (shape_pieced(s)) {
		// (Stage 96) made from a path: its box is as deep as its path goes
		vec4 box = shape_vec(pieces_table(s) + 1);
		reach = 1.01 * box.x + 0.1;
		middle = vec3(0.0, box.z, box.w);
	}
	if (!alone && body >= 0) {
		// (Stage 1616) a complex's members where they stand in the room, one in front of another by as much as a layer's gap:
		// from before the nearest of them
		for (int k = 1; k < group_count(body) && k < 4; k++) {
			int m = body + k;
			vec4 mr = scene_vec(HEADER_VECS + m * BODY_VECS);
			float mz = -scene_vec(HEADER_VECS + m * BODY_VECS + 5).y * scene_vec(3).x + depth_of(m);
			if (abs(mz - z_axis) > 1.0e-3) {
				reach = max(reach, 1.01 * (abs(mz - z_axis) + sqrt(mr.z * mr.z * 0.25 + mr.w * mr.w * 0.25)) * cm + 0.1);
			}
		}
	}
	float back = reach - dot3(vec3(middle.x - p.x, middle.y - p.y, middle.z - p.z), u);
	vec3 o = vec3(p.x - back * u.x, p.y - back * u.y, p.z - back * u.z);
	if (from_here.x > -0.5) {
		// (Stage 133) a branch: from where it was turned away, in the body's frame (given so: no way there and back in single
		// precision)
		o = lp;
		u = lu;
		back = 0.0;
	}
	trace_level = vec2(sn / cm, -c / cm);
#ifdef OPTICS_GROUPS
	// (Stage 83) its cores' row: where the line crosses its plane
	float row = from_here.x > -0.5 ? from_row : (abs(lu.z) > 1.0e-6 ? lp.y + (z_axis - lp.z) * lu.y / lu.z : lp.y);
	Traced l = trace_group(s, o, u, n_glass, prism ? n_glass : n_in, lies ? block : -1, alpha, prism || core == 2 ? alpha : 0.0, k_in, alone ? -1 : body, nm, z_axis, row, from_here);
	if (l.g_met == 0) {
		return e;
	}
	for (int k = 0; k < 4; k++) {
		if (k >= l.g_met) {
			break;
		}
		int m = int(l.g_order[k]);
		int b = body + m;
		bool liquid_m = m == 0 ? (core == 0 || lies) && !prism : ((trace_core(b, row) == 0 || lies_in(b)) && scene_vec(HEADER_VECS + b * BODY_VECS + 1).x < 1.5);
		e.g_body[k] = float(b);
		e.g_pass[k] = l.g_pass[m];
		e.g_absorbed[k] = l.g_absorbed[m];
		e.g_glass[k] = l.g_glass[m];
		e.g_turned[k] = l.g_turned[m];
		e.g_chord[k] = liquid_m ? l.g_chord[m] : 0.0;
		// (Stage 382) a member standing in another, met where the ray was bent into it: the gas its traced way crossed (what
		// lies in it, the gas over that; a plain core of air at the ray's row, all of it); the outermost read where it is met
		e.g_gas[k] = m == 0 ? -1.0 : (lies_in(b) ? l.g_gas[m] : (trace_core(b, row) == 1 && scene_vec(HEADER_VECS + b * BODY_VECS + 1).x < 1.5 ? l.g_chord[m] : 0.0));
		uint route = route_of(l, m);
		if (k == 0) {
			e.g_r0 = route;
		} else if (k == 1) {
			e.g_r1 = route;
		} else if (k == 2) {
			e.g_r2 = route;
		} else {
			e.g_r3 = route;
		}
		if (l.g_solid == m) {
			e.g_solid = b;
		}
	}
	e.g_met = l.g_met;
#else
	Traced l = trace_one(s, o, u, n_glass, prism ? n_glass : n_in, lies ? block : -1, alpha, prism || core == 2 ? alpha : 0.0, k_in, nm, from_here);
	if (l.meetings == 0) {
		return e;
	}
#endif
	e.met = true;
#ifdef OPTICS_GROUPS
	if (lies || l.g_met > 1) {
#else
	if (lies) {
#endif
		float origin = pivot.y + (axis - pivot.x) * sn + (base - pivot.y) * c; // the frame's origin, down the screen
		e.span = l.span + vec4(origin);
	}
	e.entry = (l.first - back) / cm;
	e.pass = l.pass;
	e.absorbed = l.absorbed;
	e.glass = l.glass;
	e.turned = l.turned;
	e.chord = (core == 0 || lies) && !prism ? l.chord : 0.0;
	e.left = l.left;
	e.solid = l.solid;
	e.route = l.route;
	vec2 out_p = vec2(axis + l.at.x / cm, base - l.at.y / cm);
	vec2 out_u = vec2(l.toward.x, -l.toward.y);
	e.at = vec3(pivot.x + (out_p.x - pivot.x) * c - (out_p.y - pivot.y) * sn, pivot.y + (out_p.x - pivot.x) * sn + (out_p.y - pivot.y) * c, z_axis + l.at.z / cm);
	e.toward = vec3(out_u.x * c - out_u.y * sn, out_u.x * sn + out_u.y * c, l.toward.z);
#ifdef OPTICS_GROUPS
	e.stratum = e.g_solid >= 0 ? stratum_of(e.g_solid, e.at) : 0.0;
#else
	e.stratum = e.solid ? stratum_of(body, e.at) : 0.0;
#endif
	if (l.m_share > 0.0) {
		// (Stage 109) the beam's mirror, put on the screen as the ray it leaves on is, and the room read along it
		vec2 m_p = vec2(axis + l.m_at.x / cm, base - l.m_at.y / cm);
		vec2 m_u = vec2(l.m_toward.x, -l.m_toward.y);
		e.m_at = vec3(pivot.x + (m_p.x - pivot.x) * c - (m_p.y - pivot.y) * sn, pivot.y + (m_p.x - pivot.x) * sn + (m_p.y - pivot.y) * c, z_axis + l.m_at.z / cm);
		e.m_toward = vec3(m_u.x * c - m_u.y * sn, m_u.x * sn + m_u.y * c, l.m_toward.z);
		e.m_share = l.m_share;
#ifdef OPTICS_GROUPS
		e.m_slot = -1;
		for (int k = 0; k < 4; k++) {
			if (k < l.g_met && int(l.g_order[k]) == l.m_member) {
				e.m_slot = k;
			}
		}
#endif
	}
	if (l.s_share > 0.0) {
		// (Stage 133) its later branch kept: where it starts in the body's frame, and on the screen
		e.s_share = l.s_share;
		e.s_total = l.s_total;
		e.s_at = l.s_at;
		e.s_toward = l.s_toward;
		e.s_here = l.s_here;
		vec2 s_p = vec2(axis + l.s_at.x / cm, base - l.s_at.y / cm);
		e.s_where = vec2(pivot.x + (s_p.x - pivot.x) * c - (s_p.y - pivot.y) * sn, pivot.y + (s_p.x - pivot.x) * sn + (s_p.y - pivot.y) * c);
		e.s_slot = 0;
#ifdef OPTICS_GROUPS
		e.s_slot = -1;
		for (int k = 0; k < 4; k++) {
			if (k < l.g_met && int(l.g_order[k]) == l.s_member) {
				e.s_slot = k;
			}
		}
#endif
	}
	return e;
}

// ---- what a ray meets (GAME_SPEC §12.3, Stage 29)

// A grating (a thin plate ruled with lines up and down, as wide as the gaps between them) sends a ray on in
// several ways at once, its orders: order m is turned across the lines by m times the wavelength over the
// ruling's pitch (the grating equation: the sine of its angle changes by that), and carries the share of the
// light the ruling's Fourier series gives it: a quarter in the order 0, 1 / (pi m)^2 in each odd order, nothing
// in the even ones; half the light falls on the lines themselves. A ray is followed in one way at a time:
// `ray_way` says which (0: order 0; 1, 2: orders +1 and -1; 3, 4: +3 and -3: those that can leave a visible
// ruling), and a pixel is the sum of its ways, each by its share of what the grating lets on (way_share); what
// it does not let on shows the room in front (GRATING_PASS, as a surface's pass: body_does).
#ifndef OPTICS_THREAD
#define OPTICS_THREAD
#endif
OPTICS_THREAD int ray_way = 0;
const int GRATING_WAYS = 5;
// (Stage 584) how a crystal's face was met (met_put's kind): a flat thing (every test of a kind over a half reads it so)
// whose face the ray met
const float FACE_MET = 0.25;
const float GRATING_PASS = 0.4751581; // 1/4 + 2 / pi^2 + 2 / (9 pi^2)

int way_order(int way) {
	return way == 0 ? 0 : (way == 1 ? 1 : (way == 2 ? -1 : (way == 3 ? 3 : -3)));
}

float way_share(int way) {
	return way == 0 ? 0.5261408 : (way < 3 ? 0.2132366 : 0.0236930);
}

// One ray of the room's light, from the eye straight in at p, followed through every layer, the nearest
// first: where it lands on the wall, its route (the same for rays that go the same way), and what it met on
// the way, four bodies at most, the nearest first: which body, whether it bent the ray, what its surfaces
// passed, the ray's path in its liquid (cm); and where the ray crossed each one's layer.
struct RayMet {
	float x;
	float y;
	uint route;
	int count;
	vec4 s0;
	vec4 s1;
	vec4 s2;
	vec4 s3;
	vec4 w01;
	vec4 w23;
	vec4 absorb; // what each one's glass took in (Stage 46)
	vec4 glass; // (Stage 1429) each one's path in its glass, cm (glass_carried)
	vec4 mshare; // (Stage 109) each one's mirror: its share, and its light times its share
	vec4 mlit;
	vec4 gas; // (Stage 382) each one's gas chord as its trace crossed it (cm; -1: its layer's where it was met)
	vec4 span; // the rows of the screen between which it met bodies that something lies in (Stage 33; Stage 1818: x to y in wide bodies, z to w in narrow ones)
	// each one's own route through its surfaces (the first two that bent it): for holding a ray to the truth's
	uint t0;
	uint t1;
	int ways; // in how many ways it could go on from a grating it met (1: it met none)
	// (Stage 169) its later branch (Stage 133) as geometry, not light: so what it brings is coloured where it is read, with
	// what the bodies hold then. bgeo: its share (what it stands for), the pass and chord of the body whose surface turned
	// it, as the branch first met it again, and what it brings from beyond that (the wall where it lands and the bodies
	// after: light); bown: 1 where it met that body first (0: all of it is from beyond); bat: where it crossed that body,
	// what its glass took in, and how it met it (met_put's kinds); bslot: the slot whose body turned it (-1: none)
	vec4 bgeo;
	vec4 bat;
	float bown;
	int bslot;
	// (Stage 281) the bodies whose light its legs bring as light: the mirror's, every body it met; the later branch's,
	// every body past its first meeting of its own (its own met again too). Each its index + 1, 0 none; all -1 past four
	// (guard_add). A beam that keeps that light is traced again where any of their lights changes (guard_tag).
	vec4 gset;
	// (Stage 281) a beam's later branch (bslot): the body it met next past its first meeting of its own, as geometry (a
	// slot: the body, how, its pass and chord; x -1: none), and where (bnwhere x, y), what its glass took in (z) and what
	// comes from beyond that body (w: light, the wall where it lands and the bodies after); bgeo's w is all of it
	vec4 bnext;
	vec4 bnwhere;
};

RayMet met_put(RayMet r, int k, vec4 slot, vec2 where, float absorbed, vec2 mirror) {
	r.absorb = vec4(k == 0 ? absorbed : r.absorb.x, k == 1 ? absorbed : r.absorb.y, k == 2 ? absorbed : r.absorb.z, k == 3 ? absorbed : r.absorb.w);
	r.glass = vec4(k == 0 ? 0.0 : r.glass.x, k == 1 ? 0.0 : r.glass.y, k == 2 ? 0.0 : r.glass.z, k == 3 ? 0.0 : r.glass.w);
	r.mshare = vec4(k == 0 ? mirror.x : r.mshare.x, k == 1 ? mirror.x : r.mshare.y, k == 2 ? mirror.x : r.mshare.z, k == 3 ? mirror.x : r.mshare.w);
	r.mlit = vec4(k == 0 ? mirror.y : r.mlit.x, k == 1 ? mirror.y : r.mlit.y, k == 2 ? mirror.y : r.mlit.z, k == 3 ? mirror.y : r.mlit.w);
	r.gas = vec4(k == 0 ? -1.0 : r.gas.x, k == 1 ? -1.0 : r.gas.y, k == 2 ? -1.0 : r.gas.z, k == 3 ? -1.0 : r.gas.w);
	if (k == 0) {
		r.s0 = slot;
		r.w01 = vec4(where.x, where.y, r.w01.z, r.w01.w);
	} else if (k == 1) {
		r.s1 = slot;
		r.w01 = vec4(r.w01.x, r.w01.y, where.x, where.y);
	} else if (k == 2) {
		r.s2 = slot;
		r.w23 = vec4(where.x, where.y, r.w23.z, r.w23.w);
	} else if (k == 3) {
		r.s3 = slot;
		r.w23 = vec4(r.w23.x, r.w23.y, where.x, where.y);
	}
	return r;
}

// (Stage 683) without its k-th, those after it a place nearer (gives_way)
RayMet met_without(RayMet r, int k) {
	r.s0 = k < 1 ? r.s1 : r.s0;
	r.s1 = k < 2 ? r.s2 : r.s1;
	r.s2 = k < 3 ? r.s3 : r.s2;
	r.s3 = vec4(-1.0, 0.0, 1.0, 0.0);
	r.w01 = vec4(k < 1 ? r.w01.z : r.w01.x, k < 1 ? r.w01.w : r.w01.y, k < 2 ? r.w23.x : r.w01.z, k < 2 ? r.w23.y : r.w01.w);
	r.w23 = vec4(k < 3 ? r.w23.z : r.w23.x, k < 3 ? r.w23.w : r.w23.y, 0.0, 0.0);
	r.absorb = four_without(r.absorb, k, 0.0);
	r.glass = four_without(r.glass, k, 0.0);
	r.mshare = four_without(r.mshare, k, 0.0);
	r.mlit = four_without(r.mlit, k, 0.0);
	r.gas = four_without(r.gas, k, -1.0);
	r.count = r.count - 1;
	return r;
}

// (Stage 382) the k-th one's gas chord as its trace crossed it
RayMet met_gas_put(RayMet r, int k, float gas, float glass) {
	r.gas = vec4(k == 0 ? gas : r.gas.x, k == 1 ? gas : r.gas.y, k == 2 ? gas : r.gas.z, k == 3 ? gas : r.gas.w);
	r.glass = vec4(k == 0 ? glass : r.glass.x, k == 1 ? glass : r.glass.y, k == 2 ? glass : r.glass.z, k == 3 ? glass : r.glass.w); // (Stage 1429)
	return r;
}

// (Stage 281) a set of up to four bodies (each its index + 1, 0 none; all -1: more than four), with one more
vec4 guard_add(vec4 set, float id) {
	if (id < 0.5 || set.x < -0.5 || set.x == id || set.y == id || set.z == id || set.w == id) {
		return set;
	}
	if (set.x < 0.5) {
		return vec4(id, set.y, set.z, set.w);
	}
	if (set.y < 0.5) {
		return vec4(set.x, id, set.z, set.w);
	}
	if (set.z < 0.5) {
		return vec4(set.x, set.y, id, set.w);
	}
	if (set.w < 0.5) {
		return vec4(set.x, set.y, set.z, id);
	}
	return vec4(-1.0);
}

vec4 guard_union(vec4 a, vec4 b) {
	if (b.x < -0.5) {
		return vec4(-1.0);
	}
	return guard_add(guard_add(guard_add(guard_add(a, b.x), b.y), b.z), b.w);
}

// their lights' tags (the scene's, each body's BUBBLES_DRAWN w: an integer under 2^20), each by its place: the sum is
// exact in a float, and moves where any of them does
float guard_tag(vec4 set) {
	float t = 0.0;
	for (int k = 0; k < 4; k++) {
		if (set[k] > 0.5) {
			t = t + float(k + 1) * scene_vec(HEADER_VECS + (int(set[k]) - 1) * BODY_VECS + 9).w;
		}
	}
	return t;
}

// two of a set's bodies in one float (an index + 1 is at most 256: base 257, under 2^24), and back
float guard_pack(float a, float b) {
	return a < -0.5 ? -1.0 : a + 257.0 * b;
}

vec4 guard_unpack(float p01, float p23) {
	if (p01 < -0.5) {
		return vec4(-1.0);
	}
	int a = int(p01);
	int b = int(p23);
	return vec4(float(a - 257 * (a / 257)), float(a / 257), float(b - 257 * (b / 257)), float(b / 257));
}

vec4 met_slot(RayMet r, int k) {
	return k == 0 ? r.s0 : (k == 1 ? r.s1 : (k == 2 ? r.s2 : r.s3));
}

vec2 met_where(RayMet r, int k) {
	return k == 0 ? vec2(r.w01.x, r.w01.y) : (k == 1 ? vec2(r.w01.z, r.w01.w) : (k == 2 ? vec2(r.w23.x, r.w23.y) : vec2(r.w23.z, r.w23.w)));
}

bool trace_bends(int body) {
	int at = HEADER_VECS + body * BODY_VECS;
	float shape = scene_vec(at + 1).x;
	return scene_vec(at + 5).w > 0.5 && (shape < 0.5 || shape > 1.5) && shape < 2.5;
}

// (Stage 1616, 1690) whether a body is glassware standing off its layer's plane: a reflected or branched ray from it meets
// its own layer's flat things by their depth there alone (and one from a vessel at rest, as it did, by the plane: the
// marks printed on it and the foot it stands on do not move when something is carried near it)
bool stands_off(int body) {
	return trace_bends(body) && abs(depth_of(body)) > 1.0e-3;
}


uint route_mix(uint h, uint v) {
	return (h ^ v) * 16777619u;
}

// The room (Stage 33): a cube about the screen's middle, `side` pixels on a side, its back face the wall. Where a
// ray from p along u comes to it: 0, the wall, off the cells along its edges (y and z: where, on the screen's
// own pixels); 1, another cell of another face; 2, a cell along one of the cube's twelve edges, which is black.
vec3 room_exit(vec3 p, vec3 u, float wall, float side, float cell) {
	float half_side = 0.5 * side;
	vec4 middle = scene_vec(4); // where it stands on the screen (Stage 42: the view moves it)
	vec3 lo = vec3(middle.x - half_side, middle.y - half_side, wall - side);
	vec3 hi = vec3(middle.x + half_side, middle.y + half_side, wall);
	float tx = abs(u.x) > 1.0e-9 ? ((u.x > 0.0 ? hi.x : lo.x) - p.x) / u.x : 1.0e30;
	float ty = abs(u.y) > 1.0e-9 ? ((u.y > 0.0 ? hi.y : lo.y) - p.y) / u.y : 1.0e30;
	float tz = abs(u.z) > 1.0e-9 ? ((u.z > 0.0 ? hi.z : lo.z) - p.z) / u.z : 1.0e30;
	float t = max(min(tx, min(ty, tz)), 0.0);
	vec3 h = vec3(p.x + t * u.x, p.y + t * u.y, p.z + t * u.z);
	float ex = min(h.x - lo.x, hi.x - h.x);
	float ey = min(h.y - lo.y, hi.y - h.y);
	float ez = min(h.z - lo.z, hi.z - h.z);
	bool by_z = tz <= tx && tz <= ty;
	float from_edge = by_z ? min(ex, ey) : (tx <= ty ? min(ey, ez) : min(ex, ez));
	if (from_edge < cell) {
		return vec3(2.0, 0.0, 0.0);
	}
	if (by_z && u.z > 0.0) {
		return vec3(0.0, h.x, h.y);
	}
	return vec3(1.0, 0.0, 0.0);
}

// (Stage 78) which face a ray from p along u comes to: 0 the front, 1 and 2 the left and right, 3 and 4 the top and
// bottom, -1 the wall; and where on it (pixels from its corner), as room_exit finds it
vec3 room_face(vec3 p, vec3 u, float wall, float side) {
	float half_side = 0.5 * side;
	vec4 middle = scene_vec(4);
	vec3 lo = vec3(middle.x - half_side, middle.y - half_side, wall - side);
	vec3 hi = vec3(middle.x + half_side, middle.y + half_side, wall);
	float tx = abs(u.x) > 1.0e-9 ? ((u.x > 0.0 ? hi.x : lo.x) - p.x) / u.x : 1.0e30;
	float ty = abs(u.y) > 1.0e-9 ? ((u.y > 0.0 ? hi.y : lo.y) - p.y) / u.y : 1.0e30;
	float tz = abs(u.z) > 1.0e-9 ? ((u.z > 0.0 ? hi.z : lo.z) - p.z) / u.z : 1.0e30;
	float t = max(min(tx, min(ty, tz)), 0.0);
	vec3 h = vec3(p.x + t * u.x, p.y + t * u.y, p.z + t * u.z);
	if (tz <= tx && tz <= ty) {
		// the front; or the wall (-1), whose edge cells are the table's
		return vec3(u.z > 0.0 ? -1.0 : 0.0, clamp(h.x - lo.x, 0.0, side), clamp(h.y - lo.y, 0.0, side));
	}
	if (tx <= ty) {
		return vec3(u.x < 0.0 ? 1.0 : 2.0, clamp(h.z - lo.z, 0.0, side), clamp(h.y - lo.y, 0.0, side));
	}
	return vec3(u.y < 0.0 ? 3.0 : 4.0, clamp(h.x - lo.x, 0.0, side), clamp(h.z - lo.z, 0.0, side));
}

// (Stage 109) where the mirrors' own rays have landed on the wall since it was last cleared: the view's checks leave out a
// mirror it lands past its own screen, as a ray (GAME_SPEC §20)
OPTICS_THREAD vec4 mirror_span = vec4(1.0e30, 1.0e30, -1.0e30, -1.0e30);

// (Stage 78) Where a line from p along u enters body k's box, and the place of its picture met there: a flat thing
// is a box as deep as it is wide about its layer's plane (z_layer), its picture on its front and back as drawn, on its
// sides with its width laid along its depth, on its top and bottom its edge row; a body that bends is boxed loosely
// round its shape (`bends`: a test before its own tracing, no place). x: how far along the line (-1: it misses).
vec3 box_meet(int k, vec3 p, vec3 u, float z_layer, bool bends) {
	vec4 rect = scene_vec(HEADER_VECS + k * BODY_VECS);
	float grow = bends ? 0.5 * max(rect.z, rect.w) + 2.0 : 0.0;
	float d = bends ? 0.5 * max(rect.z, rect.w) + 2.0 : 0.5 * rect.z;
	vec3 lo = vec3(rect.x - grow, rect.y - grow, z_layer - d);
	vec3 hi = vec3(rect.x + rect.z + grow, rect.y + rect.w + grow, z_layer + d);
	float t0 = -1.0e30;
	float t1 = 1.0e30;
	int axis = -1;
	for (int i = 0; i < 3; i++) {
		float o = i == 0 ? p.x : (i == 1 ? p.y : p.z);
		float v = i == 0 ? u.x : (i == 1 ? u.y : u.z);
		float a = i == 0 ? lo.x : (i == 1 ? lo.y : lo.z);
		float b = i == 0 ? hi.x : (i == 1 ? hi.y : hi.z);
		if (abs(v) < 1.0e-12) {
			if (o < a || o > b) {
				return vec3(-1.0, 0.0, 0.0);
			}
			continue;
		}
		float ta = (a - o) / v;
		float tb = (b - o) / v;
		float near = min(ta, tb);
		float far = max(ta, tb);
		if (near > t0) {
			t0 = near;
			axis = i;
		}
		t1 = min(t1, far);
	}
	if (!(t0 <= t1) || !(t1 > 0.0)) {
		return vec3(-1.0, 0.0, 0.0);
	}
	if (bends || t0 < 0.0) {
		return vec3(max(t0, 0.0), 0.0, 0.0);
	}
	vec3 h = ray_point(p, u, t0);
	float x = clamp(h.x, rect.x + 1.0e-3, rect.x + rect.z - 1.0e-3);
	float y = clamp(h.y, rect.y + 1.0e-3, rect.y + rect.w - 1.0e-3);
	if (axis == 0) {
		x = rect.x + clamp((h.z - lo.z) / max(2.0 * d, 1.0e-6), 1.0e-4, 1.0 - 1.0e-4) * rect.z; // a side: its width along its depth
	} else if (axis == 1) {
		y = u.y > 0.0 ? rect.y + 1.0e-3 : rect.y + rect.w - 1.0e-3; // its top or its bottom: the edge row
	}
	return vec3(t0, x, y);
}

// (Stage 83) whether a line from p along u reaches a group ahead: the box of any of its bodies, its rectangle on the
// screen (which holds it at any turn) and as deep as half its largest side either way of its axis
bool group_ahead(int root, vec3 p, vec3 u) {
	float gap = scene_vec(3).x;
	int members = group_count(root);
	for (int m = 0; m < 4; m++) {
		if (m >= members) {
			break;
		}
		int k = root + m;
		vec4 rect = scene_vec(HEADER_VECS + k * BODY_VECS);
		float zk = -scene_vec(HEADER_VECS + k * BODY_VECS + 5).y * gap + depth_of(k);
		float d = 0.5 * max(rect.z, rect.w) + 2.0;
		vec3 lo = vec3(rect.x - 2.0, rect.y - 2.0, zk - d);
		vec3 hi = vec3(rect.x + rect.z + 2.0, rect.y + rect.w + 2.0, zk + d);
		float t0 = -1.0e30;
		float t1 = 1.0e30;
		bool misses = false;
		for (int i = 0; i < 3; i++) {
			float o = i == 0 ? p.x : (i == 1 ? p.y : p.z);
			float v = i == 0 ? u.x : (i == 1 ? u.y : u.z);
			float a = i == 0 ? lo.x : (i == 1 ? lo.y : lo.z);
			float b = i == 0 ? hi.x : (i == 1 ? hi.y : hi.z);
			if (abs(v) < 1.0e-12) {
				misses = misses || o < a || o > b;
				continue;
			}
			float ta = (a - o) / v;
			float tb = (b - o) / v;
			t0 = max(t0, min(ta, tb));
			t1 = min(t1, max(ta, tb));
		}
		if (!misses && t0 <= t1 && t1 > 0.0) {
			return true;
		}
	}
	return false;
}

// where a body's axis stands (Stage 83: its layer's plane and its own depth)
float body_z(int k) {
	return -scene_vec(HEADER_VECS + k * BODY_VECS + 5).y * scene_vec(3).x + depth_of(k);
}

// (Stage 83) whether a group holds a mirror (a metal: a liquid with k, Stage 78; optics_compose says)
bool mirror_group(int root) {
	return shape_vec(root * SHAPE_BLOCK + 9).w < -7.5;
}


// (Stage 83) whether a line from p along u can meet a group: glassware, by its box; a body made to no standard (a
// cylinder with no end, bounded by its rows alone), where the line crosses its plane within its rows and near its axis
bool reaches_group(int k, vec3 p, vec3 u) {
	if (shape_vec(k * SHAPE_BLOCK).y > 0.5) {
		// (Stage 114) first where the line is across the body's depth, from its own rectangle alone (a read and a few
		// sums: most bodies of a layer are far from a ray); a body others stand in, by their boxes too
		if (u.z > 1.0e-3 && group_count(k) == 1) {
			vec4 rect = scene_vec(HEADER_VECS + k * BODY_VECS);
			float d = 0.5 * max(rect.z, rect.w) + 2.0;
			float t = (body_z(k) - p.z) / u.z;
			float spread = d / u.z;
			float x = p.x + t * u.x;
			float y = p.y + t * u.y;
			float ex = abs(u.x) * spread;
			float ey = abs(u.y) * spread;
			return t + spread > 0.0 && x + ex >= rect.x - 2.0 && x - ex <= rect.x + rect.z + 2.0 && y + ey >= rect.y - 2.0 && y - ey <= rect.y + rect.w + 2.0;
		}
		return group_ahead(k, p, u);
	}
	if (!(u.z > 1.0e-6)) {
		return false;
	}
	vec4 rect = scene_vec(HEADER_VECS + k * BODY_VECS);
	float zk = body_z(k);
	float y = p.y + (zk - p.z) * u.y / u.z;
	// (a ray whose line passes the body's axis further off than it reaches does not meet it)
	float off = abs((p.x - (rect.x + rect.z * 0.5)) * u.z - (p.z - zk) * u.x) / sqrt(u.x * u.x + u.z * u.z);
	return y >= rect.y && y <= rect.y + rect.w && off <= rect.z * 1.6 + 2.0;
}

#ifdef OPTICS_GROUPS
// One ray through a body and what stands in it (O15: held in single precision to double), in its own frame, its own
// media given and those standing in it read at 550 nm. Its route: each one's, mixed; what passes: all of theirs; its
// chord: all of theirs.
Traced trace_passage(int body, vec3 from, vec3 heading, float n_glass, float n_core, float k_core) {
	int block = body * SHAPE_BLOCK;
	vec4 head = shape_vec(block);
	int s = int(head.x);
	bool group = !in_complex(body) && group_count(body) > 1;
	Traced t = trace_group(s, from, heading, n_glass, n_core, head.z > 0.5 ? block : -1, 0.0, 0.0, k_core, group ? body : -1, 550.0, body_z(body), 0.0, vec4(-1.0));
	if (group) {
		t.route = t.g_r0 + uint(7919) * t.g_r1 + uint(104729) * t.g_r2 + uint(1299709) * t.g_r3;
		t.pass = t.g_pass.x * t.g_pass.y * t.g_pass.z * t.g_pass.w;
		t.chord = t.g_chord.x + t.g_chord.y + t.g_chord.z + t.g_chord.w;
	}
	return t;
}
#endif

vec2 ray_shade(RayMet m, float nm); // (Stage 109: a mirror's own ray's light)
vec2 ray_shade_from(RayMet m, float nm, int from); // (Stage 169)
vec4 ray_shade_split(RayMet m, float nm, int from); // (Stage 281)
float branch_light(int body, vec4 geo, vec4 at, float own, vec4 next, vec4 next_at, float nm, float room);
float wall_point(vec2 at);

// (Stage 114) whether a ray of the pixel being traced may meet what its pixels' history does not follow (turned back
// toward the eye where there are layers in front, by a complex that holds no mirror): its beams are then not kept, and
// are traced at every read (optics_compose's signature follows the layers behind a body and its complex)
OPTICS_THREAD bool ray_chained = false;

// ---- where a beam's rays flew (GAME_SPEC §12.3, Stage 518)
//
// A ray goes another way only where something comes to stand in it, or leaves it. So the rays' walk (ray_met) says
// everywhere a ray flies free, from the nearest layer's front to the wall: a box on the screen; and which cells of the
// screen (12 by 8) it crosses in the nearest layer's depths, once a body has turned it (until then it is at its pixel):
// a reflection crosses half the screen on its way out, and what is in hand at one place only. A kept beam keeps both (a
// correction's ray's taken in as it is traced), a lattice's corner its box and whether it crossed that layer; and where
// the bodies a beam's rays may reach have moved (its surroundings' signature), it stands while the scene says they moved
// nowhere its rays flew (a vessel carried across the bench passes over a few of the beams' rays and beside all the others').
OPTICS_THREAD vec4 flew = vec4(1.0e30, 1.0e30, -1.0e30, -1.0e30);
OPTICS_THREAD uint flew_c0 = 0u; // the cells, two rows of the screen each
OPTICS_THREAD uint flew_c1 = 0u;
OPTICS_THREAD uint flew_c2 = 0u;
OPTICS_THREAD uint flew_c3 = 0u;
void flew_none() {
	flew = vec4(1.0e30, 1.0e30, -1.0e30, -1.0e30);
	flew_c0 = 0u;
	flew_c1 = 0u;
	flew_c2 = 0u;
	flew_c3 = 0u;
}
// the cells a stretch from a to b may cross
void flew_cells(vec2 a, vec2 b) {
	float x0 = min(a.x, b.x) - 1.0;
	float x1 = max(a.x, b.x) + 1.0;
	float y0 = min(a.y, b.y) - 1.0;
	float y1 = max(a.y, b.y) + 1.0;
	if (x1 < -400.0 || x0 > 2320.0 || y1 < -400.0 || y0 > 1480.0) {
		return; // (nothing the scene reads so stands there: MOVED_OFF)
	}
	uint c0 = uint(clamp(floor(x0 / 160.0), 0.0, 11.0));
	uint c1 = uint(clamp(floor(x1 / 160.0), 0.0, 11.0));
	int r0 = int(clamp(floor(y0 / 135.0), 0.0, 7.0));
	int r1 = int(clamp(floor(y1 / 135.0), 0.0, 7.0));
	uint across = (2u << c1) - (1u << c0);
	for (int r = 0; r < 8; r++) {
		if (r < r0 || r > r1) {
			continue;
		}
		uint bits = r % 2 == 1 ? across << 12 : across;
		int pair = r / 2;
		flew_c0 = pair == 0 ? flew_c0 | bits : flew_c0;
		flew_c1 = pair == 1 ? flew_c1 | bits : flew_c1;
		flew_c2 = pair == 2 ? flew_c2 | bits : flew_c2;
		flew_c3 = pair == 3 ? flew_c3 | bits : flew_c3;
	}
}
// a ray flies free from a to b (`turned`: a body has turned it, or it started at one)
void flew_by(vec3 a, vec3 b, bool turned) {
	flew = vec4(min(flew.x, min(a.x, b.x)), min(flew.y, min(a.y, b.y)), max(flew.z, max(a.x, b.x)), max(flew.w, max(a.y, b.y)));
	vec4 front = scene_vec(STOOD_BASE + 1);
	float lo = min(a.z, b.z);
	float hi = max(a.z, b.z);
	if (!turned || hi < front.y || lo > front.z) {
		return;
	}
	float deep = b.z - a.z;
	float t0 = 0.0;
	float t1 = 1.0;
	if (abs(deep) > 1.0e-3) {
		float ta = (front.y - a.z) / deep;
		float tb = (front.z - a.z) / deep;
		t0 = clamp(min(ta, tb), 0.0, 1.0);
		t1 = clamp(max(ta, tb), 0.0, 1.0);
	}
	flew_cells(vec2(mix(a.x, b.x, t0), mix(a.y, b.y, t0)), vec2(mix(a.x, b.x, t1), mix(a.y, b.y, t1)));
}
vec4 flew_crossed() {
	return vec4(float(flew_c0), float(flew_c1), float(flew_c2), float(flew_c3));
}
// The box in one float, as how far it reaches from the place p to each side: n of 0 to 63 a side for n^2 / 2 pixels
// (63: past 1,900, everywhere), outward; a box read back and kept again is the same.
float flew_side(float d) {
	return d > 0.0 ? clamp(ceil(sqrt(2.0 * d) - 1.0e-3), 0.0, 63.0) : 0.0;
}
float flew_pack(vec2 p) {
	if (flew.x > flew.z) {
		return 0.0;
	}
	return flew_side(p.x - flew.x) + 64.0 * flew_side(flew.z - p.x) + 4096.0 * flew_side(p.y - flew.y) + 262144.0 * flew_side(flew.w - p.y);
}
vec4 flew_box(float packed_box, vec2 p) {
	float n3 = floor(packed_box / 262144.0);
	float rest = packed_box - 262144.0 * n3;
	float n2 = floor(rest / 4096.0);
	rest = rest - 4096.0 * n2;
	float n1 = floor(rest / 64.0);
	float n0 = rest - 64.0 * n1;
	return vec4(n0 > 62.5 ? -1.0e30 : p.x - 0.5 * n0 * n0, n2 > 62.5 ? -1.0e30 : p.y - 0.5 * n2 * n2, n1 > 62.5 ? 1.0e30 : p.x + 0.5 * n1 * n1, n3 > 62.5 ? 1.0e30 : p.y + 0.5 * n3 * n3);
}
// a box and its cells taken in with what is said to have been flown
void flew_take(float packed_box, vec4 crossed, vec2 p) {
	vec4 box = flew_box(packed_box, p);
	flew = vec4(min(flew.x, box.x), min(flew.y, box.y), max(flew.z, box.z), max(flew.w, box.w));
	flew_c0 = flew_c0 | uint(crossed.x);
	flew_c1 = flew_c1 | uint(crossed.y);
	flew_c2 = flew_c2 | uint(crossed.z);
	flew_c3 = flew_c3 | uint(crossed.w);
}
// whether nothing moved where the rays of the place p flew
bool flew_clear(float packed_box, vec4 crossed, vec2 p) {
	vec4 moved = scene_vec(STOOD_BASE);
	if (scene_vec(STOOD_BASE + 1).x > 0.5) {
		// what is in hand: over the place itself, or in the cells its rays cross in its layer
		vec4 cells = scene_vec(STOOD_BASE + 2);
		return !(p.x > moved.x && p.x < moved.z && p.y > moved.y && p.y < moved.w) &&
				((uint(crossed.x) & uint(cells.x)) | (uint(crossed.y) & uint(cells.y)) | (uint(crossed.z) & uint(cells.z)) | (uint(crossed.w) & uint(cells.w))) == 0u;
	}
	vec4 box = flew_box(packed_box, p);
	return box.x > moved.z || box.z < moved.x || box.y > moved.w || box.w < moved.y;
}
// No body's signature: the visible's are 0 and more, the infrared's -1 and less (shape_told). What the scene says where it
// had none is -1, and told of the infrared that is 0, the visible's of a vessel with nothing behind it: its rays stood for
// the infrared's.
const float NONE_STOOD = -0.5;
// the signature of what its rays may reach as the scene before had it (as path_of's q.shape.y)
float stood_before(Path q) {
	if (q.refractor < 0) {
		return 0.0;
	}
	float was = scene_vec(STOOD_BASE + 4 + q.refractor / 4)[q.refractor % 4];
	if (bent_waits(vec2(q.x, q.y)) && scene_vec(BENT_BASE + MAX_BODIES / 4 + q.refractor / 4)[q.refractor % 4] > -0.5) {
		was = scene_vec(BENT_BASE + MAX_BODIES / 2 + q.refractor / 4)[q.refractor % 4]; // (Stage 564)
	}
	if (was < -0.5) {
		return NONE_STOOD; // (the scene before had other bodies, or was another view)
	}
	float lifts = 0.0;
#ifdef OPTICS_LIMITS_TAG
	lifts = lifts_at(vec2(q.x, q.y), OPTICS_LIMITS_TAG, OPTICS_LIFT_SHARE); // (Stage 521: as its tile has taken them up)
#endif
	return shape_told(was, band_range, lifts);
}

// A ray's walk (GAME_SPEC §12.3, "A ray's next body"; Stage 114, the user's rules): from the eye in, a layer at a time and
// each layer once. In a layer, the complex its line meets first (one: a vessel and what stands in it or overlaps it,
// traced at once), and the layer's flat things where the line as it arrives crosses their planes; heading away from
// the eye, on to the layers behind. Turned back toward the eye or sideways, on to the layers in front of the one that
// turned it, the nearest thing of each (a complex by its surfaces, a flat thing as a box as deep as it is wide), each
// once, while it comes on toward the eye. Then the room's faces. Nothing meets another thing of its own layer. A body is
// traced in one place of it (the GPU's compiler writes every call out where it is made).
// (Stage 136: `lit`, whether what it brings is asked, its reflections' light with it; else only where it lands, its
// route and the rows it passes, and its reflections are not walked: a ray of a beam's corner, or one that finds where a
// way changes. A call that says so as a constant is written out by the GPU's compiler without them.)
RayMet ray_met(vec2 p, float nm, bool lit) {
	RayMet r;
	r.count = 0;
	r.s0 = vec4(-1.0, 0.0, 1.0, 0.0);
	r.s1 = r.s0;
	r.s2 = r.s0;
	r.s3 = r.s0;
	r.w01 = vec4(0.0);
	r.w23 = vec4(0.0);
	r.absorb = vec4(0.0);
	r.glass = vec4(0.0);
	r.mshare = vec4(0.0);
	r.mlit = vec4(0.0);
	r.gas = vec4(-1.0);
	r.t0 = 0u;
	r.t1 = 0u;
	r.ways = 1;
	r.span = span_none();
	r.bgeo = vec4(0.0);
	r.bat = vec4(0.0);
	r.bown = 0.0;
	r.bslot = -1;
	r.gset = vec4(0.0);
	r.bnext = vec4(-1.0, 0.0, 1.0, 0.0);
	r.bnwhere = vec4(0.0);
	if (lean_pass) {
		// (Stage 201) the lean pass's stub: the step missed. What it gives is a ray that met nothing, every field set:
		// the caller goes on with it until the step ends (on the GPU a field left unset is anything, an index among them)
		lean_missed = true;
		r.x = p.x;
		r.y = p.y;
		r.route = 0u;
		return r;
	}
#ifdef OPTICS_RAY_HOOK
	OPTICS_RAY_HOOK();
#endif
	int count = int(scene_vec(0).x);
	vec2 depths = depths_at(p); // (Stage 290: a panel's pixel's, as at 1x)
	float wall = depths.x;
	float gap = depths.y;
	// (Stage 109) the first clear surface the ray met turns a share of it away along the mirror: that share is a ray of
	// its own, walked (the second leg) as a ray a mercury mirror turns back is, from that surface on, through the same
	// walk; what it brings is that body's mirror's light. The ray's own walk (the first leg) is as it was.
	RayMet main_r = r;
	int m_slot = -1; // the slot of the body whose surface it was, its line, and its layer's bodies
	vec3 m_p = vec3(0.0);
	vec3 m_u = vec3(0.0, 0.0, 1.0);
	int m_first = 0;
	int m_hi = 0;
	bool m_apart = false; // (Stage 1690) the body whose surface it was stands off its layer's plane
	float m_w = 0.0; // (its share)
	bool m_through = false; // (Stage 61: whether it was seen through what is in hand: a reflection of it is too, panels out of its way)
	// (Stage 133) the ray's later branch (a beam's ray the strongest of every body's it met; a correction's one drawn by
	// its share): its share (a correction's: all the later shares, which it stands for), the slot of the body whose
	// surface it was, where it starts and which way (its body's frame; or the screen's, where it starts outside every
	// body: a later body's first surface), the media there (x negative: outside), the row its cores were read at, its
	// complex's first body, its layer's bodies, where it starts on the screen. Leg 2 walks it: its complex's tracer
	// first, from its state, then on as a reflected ray goes.
	float b_best = 0.0;
	float b_total = 0.0;
	// (each candidate weighed by what the bodies met before its own passed, `a_hat`: a correction's draw is then as near
	// to each branch's share of the pixel as its passes say, exact where nothing else takes light; what it stands for is
	// the weighed total over the chosen one's own weight)
	float a_hat = 1.0;
	float b_weighed = 0.0;
	float b_ahat = 1.0;
	int b_slot = -1;
	vec3 b_at = vec3(0.0);
	vec3 b_u = vec3(0.0, 0.0, 1.0);
	vec4 b_here = vec4(-1.0);
	float b_row = 0.0;
	int b_body = -1;
	int b_first = 0;
	int b_hi = 0;
	bool b_apart = false;
	vec2 b_where = vec2(0.0, 0.0);
	bool from_fork = false;
	bool b_through = false;
	vec4 showing = vec4(SEEN_WHOLE); // (Stage 683) what each it has met shows, how much of the line is open past them,
	float open = 1.0;
	float gave = 0.0; // and the most that any print which gave way did
#ifdef OPTICS_LEGS_ASKED
	for (int leg = 0; leg < OPTICS_LEGS_ASKED; leg++) { // (Stage 465: LAB_LEGS) the legs walked
#else
	for (int leg = 0; leg < 3; leg++) {
#endif
		if (leg >= 1) {
			if (!lit || (leg == 1 ? m_slot < 0 : b_slot < 0)) {
				break; // (no first clear surface: none later either; or its light not asked)
			}
			main_r = r;
			showing = vec4(SEEN_WHOLE);
			open = 1.0;
			gave = 0.0;
			r.count = 0;
			r.s0 = vec4(-1.0, 0.0, 1.0, 0.0);
			r.s1 = r.s0;
			r.s2 = r.s0;
			r.s3 = r.s0;
			r.absorb = vec4(0.0);
			r.glass = vec4(0.0);
			r.mshare = vec4(0.0);
			r.mlit = vec4(0.0);
			r.gas = vec4(-1.0);
			r.ways = 1;
			r.bslot = -1; // (a leg's own branch is none: what the main ray's holds is main_r's)
		}
		int bent_count = 0;
#ifdef OPTICS_BENT_MOST_ASKED
		int bent_bodies = 0; // (Stage 465, a study's limit: LAB_BENT_MOST) the complexes that have bent it on its way in
#endif
#ifdef OPTICS_MEMBERS_ASKED
		// (Stage 465, a study's limit: LAB_MEMBERS_BENT) 1: a vessel and what stands in it each traced alone, as vessels of
		// their own: what stands in it first, where the ray comes to it (seen where it is, by a ray the outer vessel has
		// not bent), then the outer vessel alone from where that left. The layer is walked again for each: those met.
		// 0: what stands in a vessel is not traced at all: met as it lies, as a flat thing is (below)
		bool each_alone = OPTICS_MEMBERS_ASKED == 1;
		vec4 alone_met = vec4(-1.0);
		int alone_count = 0;
#endif
		int spans = 0; // (Stage 96) the bridges it has met: each one vessel, in whichever of its layers (a reflected ray's: afresh)
		vec3 lp = leg == 0 ? vec3(p.x, p.y, -(scene_vec(3).y + 1.0) * gap - 400.0) : (leg == 1 ? m_p : b_at);
		vec3 lu = leg == 0 ? vec3(0.0, 0.0, 1.0) : (leg == 1 ? m_u : b_u);
		bool ended_in = false; // (Stage 518: whether what it met last is where it ends)
		bool turned = leg > 0; // (and whether a body has turned it)
		from_fork = leg == 2 && b_here.x > -0.5; // (Stage 133: a later branch inside its body: its tracer first)
		uint h = 2166136261u;
		bool lands = true;
		bool cut_off = false; // an order that does not leave a grating: it goes nowhere
		r.x = p.x;
		r.y = p.y;
		// (Stage 61) whether the ray is seen through something in hand (its pixel within that thing's outline, or the ray
		// met it): from there on the panels are not in its way (it sees the room's wall, wherever it goes, as over the
		// bench)
		// (a reflected ray's accounting starts afresh, Stage 133, the user; but one seen through what is in hand is a
		// reflection of it, and the panels stay out of its way, Stage 61)
		bool through_hand = leg == 0 ? hand_over(p) : (leg == 1 ? m_through : b_through);
		bool past_view = beyond_view(p); // (Stage 290: the bench's bodies out of its way, at a pixel past the view)
		// turned back toward the eye or sideways: walking the layers in front (the mirror's: from its own layer's, either way)
		bool back = leg >= 1 && !from_fork && lu.z <= 0.05;
		bool done = false;
		// (Stage 1616, inbox q1736: a layer only a depth) a reflected ray heading away meets first its own layer's flat things
		// behind where it starts, by their depth, as one of the layer in front of them would
		bool own_flats = leg >= 1 && !from_fork && !back && (leg == 1 ? m_apart : b_apart);
		int last = leg == 0 ? count - 1 : (own_flats ? (leg == 1 ? m_hi : b_hi) : (leg == 1 ? m_first : b_first) - 1); // heading away: the last body of the layer it comes to next
		int next_up = leg == 0 ? count : (leg == 1 ? m_hi : b_hi) + 1; // turned back: the first body of the layer in front it comes to next
		if (back) {
			lands = false;
			r.x = 100000.0;
			r.y = lp.y;
		}
		for (int walk = 0; walk < 16; walk++) {
			if (done || (!from_fork && ((!back && last < 0) || (back && next_up >= count)))) {
				break;
			}
			// the layer: its bodies first..hi (a branch's first: its own body's layer)
			int first = from_fork ? b_first : (back ? next_up : last);
			float layer = scene_vec(HEADER_VECS + first * BODY_VECS + 5).y;
			int hi = from_fork ? b_hi : first;
			for (int i = 0; i < MAX_BODIES; i++) {
				if (from_fork) {
					break;
				}
				if (!back && first > 0 && scene_vec(HEADER_VECS + (first - 1) * BODY_VECS + 5).y == layer) {
					first = first - 1;
				} else if (back && hi + 1 < count && scene_vec(HEADER_VECS + (hi + 1) * BODY_VECS + 5).y == layer) {
					hi = hi + 1;
				} else {
					break;
				}
			}
			float z = -layer * gap;
			if (leg == 0 && !back && !from_fork) {
				// (Stage 441, GAME_SPEC §11 Drawn as drops) a coat's drops and crystals on the layer's glass turn the line
				// where it crosses them (coat_seen): it goes on from in front of the glass, turned
				for (int i = 0; i < MAX_BODIES; i++) {
					int k = first + i;
					if (k > hi) {
						break;
					}
					int at_k = HEADER_VECS + k * BODY_VECS;
					vec4 form_k = scene_vec(at_k + 1);
					if (form_k.x < 3.5 || form_k.x > 4.5 || form_k.w > -1.5 || !(lu.z > 1.0e-6)) {
						continue;
					}
					vec4 rect_k = scene_vec(at_k);
					float zk = body_z(k);
					float tk = (zk - lp.z) / lu.z;
					float cx = lp.x + tk * lu.x;
					float cy = lp.y + tk * lu.y;
					if (cx < rect_k.x || cx > rect_k.x + rect_k.z || cy < rect_k.y || cy > rect_k.y + rect_k.w) {
						continue;
					}
					CoatSeen coat = coat_seen(int(scene_vec(at_k + 2).x + 0.5), vec2(cx, cy), 0.25);
					if (coat.tx == 0.0 && coat.ty == 0.0) {
						continue;
					}
					float before = (0.5 * rect_k.z + 1.0) / lu.z; // (from in front of its vessel)
					lp = vec3(cx - before * lu.x, cy - before * lu.y, zk - before * lu.z);
					float ux = lu.x + coat.tx * lu.z;
					float uy = lu.y + coat.ty * lu.z;
					float norm = sqrt(ux * ux + uy * uy + lu.z * lu.z);
					lu = vec3(ux / norm, uy / norm, lu.z / norm);
					turned = true; // (Stage 518: so where it flies from here is kept)
				}
			}
			vec3 ap = lp; // (the line as it arrives: what crosses the layer's planes reads where it crosses them)
			vec3 au = lu;
			// The search: the layer's complex the line meets first (turned back: or its flat thing, the nearest of all)
			trace_spans = spans;
			int which = -1;
			float best = 1.0e30;
			BodyMet met = body_none(lp, lu);
			vec2 where_best = vec2(0.0, 0.0);
			for (int i = 0; i < MAX_BODIES; i++) {
				int k = first + i;
				if (k > hi) {
					break;
				}
#ifdef OPTICS_MEMBERS_ASKED
				if (from_fork ? k != b_body : ((in_complex(k) && !each_alone) || hidden(k) || (each_alone && (float(k) == alone_met.x || float(k) == alone_met.y || float(k) == alone_met.z || float(k) == alone_met.w)))) {
					continue; // (each alone: every body its own, once)
				}
#else
				if (from_fork ? k != b_body : (in_complex(k) || hidden(k))) {
					continue; // (a complex is met by its first; a branch, by its own)
				}
#endif
				if (own_flats) {
					continue; // (Stage 1616: its own layer's flat things alone)
				}
				if (spans != 0 && group_count(k) <= 1 && (span_bit(k) & spans) != 0) {
					continue; // (Stage 96) a bridge it has met in another layer, alone in this one: the same vessel
				}
				bool bends = trace_bends(k);
				float zk = body_z(k);
				if (back) {
					if (in_panel(k) || (past_view && of_view(k))) {
						continue;
					}
					if (!bends) {
						vec3 box = box_meet(k, lp, lu, zk, false);
						if (box.x > 1.0e-3 && box.x < best && layer_bare(k, vec2(box.y, box.z), 1.0e-3, 1.0e-3).cover > 0.5) {
							best = box.x;
							which = k;
							where_best = vec2(box.y, box.z);
						}
						continue;
					}
					// (glassware by its box; a body made to no standard boxed loosely round it, Stage 78)
					if (shape_vec(k * SHAPE_BLOCK).y > 0.5 ? !group_ahead(k, lp, lu) : !(box_meet(k, lp, lu, zk, true).x >= 0.0)) {
						continue;
					}
				} else if (!from_fork && (!bends || (through_hand && in_panel(k)) || (past_view && of_view(k)) || !reaches_group(k, lp, lu))) {
					continue;
				}
#ifdef OPTICS_BENT_MOST_ASKED
				if (!back && !from_fork && leg == 0 && bent_bodies >= OPTICS_BENT_MOST_ASKED) {
					continue; // (as many have bent it as may: this one is met as it lies, below)
				}
#endif
				float row = from_fork ? b_row : (abs(lu.z) > 1.0e-6 ? lp.y + (zk - lp.z) * lu.y / lu.z : lp.y);
#ifdef OPTICS_WORK_HOOK
				OPTICS_WORK_HOOK(0);
#endif
#ifdef OPTICS_MEMBERS_ASKED
				BodyMet e = trace_body(k, trace_core(k, row), nm, zk, lp, lu, each_alone, from_fork ? b_here : vec4(-1.0), row);
				// (each alone: what stands in a vessel before the vessel)
				float sooner = each_alone && !back && !from_fork && in_complex(k) ? 1.0e6 : 0.0;
				if (e.met && (from_fork || ((!back || e.entry > 1.0e-3) && e.entry - sooner < best))) {
					best = e.entry - sooner;
#else
				BodyMet e = trace_body(k, trace_core(k, row), nm, zk, lp, lu, false, from_fork ? b_here : vec4(-1.0), row);
				if (e.met && (from_fork || ((!back || e.entry > 1.0e-3) && e.entry < best))) {
					best = e.entry;
#endif
					which = k;
					met = e;
					if (back) {
						vec3 in_at = ray_point(lp, lu, e.entry);
						where_best = vec2(in_at.x, in_at.y);
					}
				}
			}
			if (from_fork) {
				// (Stage 133) the branch out of its complex, from where it was turned away: its bodies met where it starts; then
				// on as a reflected ray goes (it is not reflected again: what its surfaces turn away is the room's)
				from_fork = false;
				if (which < 0) {
					done = true;
					continue;
				}
				for (int j = 0; j < 4; j++) {
					if (j >= met_count(met)) {
						break;
					}
					int b = met_body(met, j, which);
					spans = spans | span_bit(b);
					bool solid = met_solid(met, b);
					h = route_mix(h, uint(b * 8 + 6));
					h = route_mix(h, met_route(met, j) + (solid ? uint(met.stratum) * 7919u : 0u));
					if (r.count < 4) {
						r = met_put(r, r.count, vec4(float(b), solid ? 3.0 + met.stratum : 1.0, met_pass(met, j), solid ? 2.0 * met_chord(met, j) : met_chord(met, j)), b_where, met_absorbed(met, j), vec2(0.0, 0.0));
						r = met_gas_put(r, r.count, met_gas(met, j), met_glass(met, j));
						r.count = r.count + 1;
					}
				}
				r.span = span_union(r.span, met.span); // (the rows it crossed in its body)
				lp = met.at;
				lu = met.toward;
				ended_in = !met.left || met.solid;
				if (!met.left || met.solid || lu.z <= 0.05) {
					// it ended in it; or it leaves toward the eye or sideways: the layers in front of its own
					done = !met.left || met.solid;
					back = !done;
					next_up = b_hi + 1;
					lands = false;
					r.x = 100000.0;
					r.y = lp.y;
				} else {
					// it leaves heading away: its own layer's flat things behind where it left (Stage 1616), then the layers behind
					own_flats = b_apart;
					last = own_flats ? b_hi : b_first - 1;
				}
				continue;
			}
			if (back) {
				// the nearest thing of this layer in front, met; then the next layer in front
				next_up = hi + 1;
				if (which < 0) {
					continue;
				}
				bool bends = trace_bends(which);
				if (bends) {
					for (int j = 0; j < 4; j++) {
						if (j >= met_count(met)) {
							break;
						}
						int b = met_body(met, j, which);
						spans = spans | span_bit(b);
						bool solid = met_solid(met, b);
						h = route_mix(h, uint(b * 8 + 6));
						h = route_mix(h, met_route(met, j) + (solid ? uint(met.stratum) * 7919u : 0u));
						if (r.count > 3) { // (Stage 683)
							int out_k = gives_way(showing, open);
							if (out_k >= 0) {
								gave = max(gave, showing[out_k]);
								r = met_without(r, out_k);
								showing = four_without(showing, out_k, SEEN_WHOLE);
								if (leg == 0) {
									m_w = m_slot == out_k ? 0.0 : m_w;
									m_slot = m_slot == out_k ? -1 : (m_slot > out_k ? m_slot - 1 : m_slot);
									b_slot = b_slot > out_k ? b_slot - 1 : b_slot;
								}
								h = route_mix(h, uint(977 + out_k));
							}
						}
						if (r.count < 4) {
							vec2 mirror = vec2(0.0, 0.0);
							if (leg == 0) {
								// (Stage 109) the ray's first clear surface: its mirror. (Stage 133) A later body's first, and each body's later
								// branch kept: candidates for the ray's later branch (the strongest; or one drawn by its share)
								vec2 own = met_mirror(met, j);
								vec2 later = met_branch(met, j);
								if (own.x > 0.0 && m_slot < 0) {
									m_slot = r.count;
									m_w = own.x;
									m_p = met.m_at;
									m_u = met.m_toward;
									m_first = first; // (its layer's bodies: the walk goes on in front of it, or behind)
									m_hi = hi;
									m_apart = stands_off(b);
									m_through = through_hand;
									mirror.x = own.x;
								} else if (own.x > 0.0) {
									b_total = b_total + own.x * a_hat;
									if (branch_take(own.x * a_hat, own.x * a_hat, b_total, b_weighed)) {
										b_best = own.x;
										b_weighed = own.x * a_hat;
										b_ahat = a_hat;
										b_slot = r.count;
										b_at = met.m_at;
										b_u = met.m_toward;
										b_here = vec4(-1.0); // (it starts outside every body: walked from there)
										b_where = vec2(met.m_at.x, met.m_at.y);
										b_body = which;
										b_row = (abs(lu.z) > 1.0e-6 ? lp.y + (body_z(which) - lp.z) * lu.y / lu.z : lp.y);
										b_first = first;
										b_hi = hi;
										b_apart = stands_off(b);
										b_through = through_hand;
									}
								}
								if (later.x > 0.0) {
									b_total = b_total + later.y * a_hat;
									if (branch_take(later.x * a_hat, later.y * a_hat, b_total, b_weighed)) {
										b_best = later.x;
										b_weighed = later.x * a_hat;
										b_ahat = a_hat;
										b_slot = r.count;
										b_at = met.s_at;
										b_u = met.s_toward;
										b_here = met.s_here;
										b_where = met.s_where;
										b_body = which;
										b_row = (abs(lu.z) > 1.0e-6 ? lp.y + (body_z(which) - lp.z) * lu.y / lu.z : lp.y);
										b_first = first;
										b_hi = hi;
										b_apart = stands_off(b);
										b_through = through_hand;
									}
								}
								if (ray_draw >= 0.0) {
									mirror.x = met_turned(met, j); // (a correction's: every share it turned away is its branches', drawn)
								}
							}
							r = met_put(r, r.count, vec4(float(b), solid ? 3.0 + met.stratum : 1.0, met_pass(met, j), solid ? 2.0 * met_chord(met, j) : met_chord(met, j)), where_best, met_absorbed(met, j), mirror);
							r = met_gas_put(r, r.count, met_gas(met, j), met_glass(met, j));
							r.count = r.count + 1;
							a_hat = a_hat * met_pass(met, j);
						}
					}
					flew_by(lp, ray_point(lp, lu, met.entry), turned);
					turned = true;
					lp = met.at;
					lu = met.toward;
					ended_in = !met.left || met.solid;
					// it ended in it, or it heads away again (the layers behind were all walked): the room
					done = !met.left || met.solid || lu.z > 0.05;
				} else {
					h = route_mix(h, uint(which * 8 + 6));
					h = route_mix(h, 3u);
					if (r.count < 4) {
						r = met_put(r, r.count, vec4(float(which), 0.0, 1.0, 0.0), where_best, 0.0, vec2(0.0, 0.0));
						r.count = r.count + 1;
					}
					flew_by(lp, ray_point(lp, lu, best + 1.0e-3), turned);
					lp = ray_point(lp, lu, best + 1.0e-3); // (on through what the picture lets pass)
				}
				continue;
			}
			// heading away: the layer's things from the eye in, the complex met in its place among them
			int hit = which;
			if (hit >= 0) {
				r.span = span_union(r.span, met.span);
			}
			for (int i = 0; i < MAX_BODIES; i++) {
				int k = last - i;
				if (k < first) {
					break;
				}
				float zk = z + depth_of(k);
				if (own_flats && (trace_bends(k) || !(zk > ap.z + 1.0e-3))) {
					continue;
				}
				vec2 at_k = vec2(ap.x + (zk - ap.z) * au.x / au.z, ap.y + (zk - ap.z) * au.y / au.z);
				// (Stage 1616, inbox q1736: a layer only a depth) a flat thing of the layer met by its depth against the complex
				// the ray met there, as one of another layer is: in front of where the ray went in, on the line as it arrives;
				// within it, on the line the ray has inside it, from where it went in to where it came out (as what stands in a
				// vessel not traced is, Stage 465); behind where it came out, on the line it left by, and not at all where it
				// never comes out that way (it ended in the complex, or left it turned back or sideways)
				float apart_k = hit >= 0 && k != hit && !trace_bends(k) ? stands_apart(k, met, hit) : 0.0;
				if (apart_k > 0.0) {
					vec2 rests_at = at_k;
					vec3 in_at = ray_point(ap, au, met.entry);
					if (zk > in_at.z && zk < met.at.z) {
						float along_it = clamp((zk - in_at.z) / max(met.at.z - in_at.z, 1.0e-6), 0.0, 1.0);
						at_k = vec2(mix(in_at.x, met.at.x, along_it), mix(in_at.y, met.at.y, along_it));
					} else if (zk >= met.at.z && zk > in_at.z) {
						if (!met.left || met.solid || met.toward.z <= 0.05) {
							if (apart_k > 0.5) {
								continue;
							}
						} else {
							at_k = vec2(met.at.x + (zk - met.at.z) * met.toward.x / met.toward.z, met.at.y + (zk - met.at.z) * met.toward.y / met.toward.z);
						}
					}
					at_k = vec2(mix(rests_at.x, at_k.x, apart_k), mix(rests_at.y, at_k.y, apart_k));
				}
				if (k == hit) {
#ifdef OPTICS_BENT_MOST_ASKED
					bent_bodies = bent_bodies + 1;
#endif
					bool gone = !met.left || met.toward.z <= 0.05;
					for (int j = 0; j < 4; j++) {
						if (j >= met_count(met)) {
							break;
						}
						int b = met_body(met, j, hit);
						spans = spans | span_bit(b);
						float zb = body_z(b);
						vec2 wb = vec2(ap.x + (zb - ap.z) * au.x / au.z, ap.y + (zb - ap.z) * au.y / au.z);
						Layer l = layer_bare(b, wb, 1.0e-3, 1.0e-3);
						bool solid = met_solid(met, b);
						if (lies_in(b)) {
							// what lies in it is traced (Stage 30): its sediment is where a ray ends, not a heap drawn over it
							l.solid = solid ? 1.0 : 0.0;
							l.depth_cm = 1.0;
						}
						through_hand = through_hand || layer > 0.5; // (it met what is in hand: Stage 61)
						float rowb = ap.y + (zb - ap.z) * au.y / au.z;
						h = route_mix(h, uint(b * 8 + 1 + (l.solid > 0.5 ? 2 : 0) + (l.depth_cm > 0.0 ? 4 : 0)));
						h = route_mix(h, met_route(met, j) + (gone ? 2147483648u : 0u) + (solid ? uint(met.stratum) * 7919u : 0u));
						h = route_mix(h, uint(trace_core(b, rowb)));
						if (r.count > 3) { // (Stage 683)
							int out_k = gives_way(showing, open);
							if (out_k >= 0) {
								gave = max(gave, showing[out_k]);
								r = met_without(r, out_k);
								showing = four_without(showing, out_k, SEEN_WHOLE);
								if (leg == 0) {
									m_w = m_slot == out_k ? 0.0 : m_w;
									m_slot = m_slot == out_k ? -1 : (m_slot > out_k ? m_slot - 1 : m_slot);
									b_slot = b_slot > out_k ? b_slot - 1 : b_slot;
								}
								h = route_mix(h, uint(977 + out_k));
							}
						}
						if (r.count < 4) {
							vec2 mirror = vec2(0.0, 0.0);
							if (leg == 0) {
								// (Stage 109) the ray's first clear surface: its mirror. (Stage 133) A later body's first, and each body's later
								// branch kept: candidates for the ray's later branch (the strongest; or one drawn by its share)
								vec2 own = met_mirror(met, j);
								vec2 later = met_branch(met, j);
								if (own.x > 0.0 && m_slot < 0) {
									m_slot = r.count;
									m_w = own.x;
									m_p = met.m_at;
									m_u = met.m_toward;
									m_first = first; // (its layer's bodies: the walk goes on in front of it, or behind)
									m_hi = hi;
									m_apart = stands_off(b);
									m_through = through_hand;
									mirror.x = own.x;
								} else if (own.x > 0.0) {
									b_total = b_total + own.x * a_hat;
									if (branch_take(own.x * a_hat, own.x * a_hat, b_total, b_weighed)) {
										b_best = own.x;
										b_weighed = own.x * a_hat;
										b_ahat = a_hat;
										b_slot = r.count;
										b_at = met.m_at;
										b_u = met.m_toward;
										b_here = vec4(-1.0); // (it starts outside every body: walked from there)
										b_where = vec2(met.m_at.x, met.m_at.y);
										b_body = hit;
										b_row = (ap.y + (body_z(hit) - ap.z) * au.y / au.z);
										b_first = first;
										b_hi = hi;
										b_apart = stands_off(b);
										b_through = through_hand;
									}
								}
								if (later.x > 0.0) {
									b_total = b_total + later.y * a_hat;
									if (branch_take(later.x * a_hat, later.y * a_hat, b_total, b_weighed)) {
										b_best = later.x;
										b_weighed = later.x * a_hat;
										b_ahat = a_hat;
										b_slot = r.count;
										b_at = met.s_at;
										b_u = met.s_toward;
										b_here = met.s_here;
										b_where = met.s_where;
										b_body = hit;
										b_row = (ap.y + (body_z(hit) - ap.z) * au.y / au.z);
										b_first = first;
										b_hi = hi;
										b_apart = stands_off(b);
										b_through = through_hand;
									}
								}
								if (ray_draw >= 0.0) {
									mirror.x = met_turned(met, j); // (a correction's: every share it turned away is its branches', drawn)
								}
							}
							// (3: a body that bent it and in whose sediment it ended: lit by the room through the liquid, there and back)
							r = met_put(r, r.count, vec4(float(b), solid ? 3.0 + met.stratum : 1.0, met_pass(met, j), solid ? 2.0 * met_chord(met, j) : met_chord(met, j)), wb, met_absorbed(met, j), mirror);
							r = met_gas_put(r, r.count, met_gas(met, j), met_glass(met, j));
							r.count = r.count + 1;
							a_hat = a_hat * met_pass(met, j);
						}
						if (bent_count == 0) {
							r.t0 = met_route(met, j);
						} else if (bent_count == 1) {
							r.t1 = met_route(met, j);
						}
						bent_count = bent_count + 1;
					}
					// (where the line as it came crosses the layer's plane too: its flat things are met there)
					flew_by(ap, ray_point(ap, au, max(met.entry, (z - ap.z) / au.z)), turned);
					turned = true;
					lp = met.at;
					lu = met.toward;
					ended_in = !met.left || met.solid;
					if (gone) {
						lands = false;
						r.x = 100000.0; // (one place for every ray that never reaches the wall: it shows the room in front)
						r.y = lp.y;
						// turned back toward the eye or sideways (by a mirror, a rim): on to the layers in front
						back = met.left && !met.solid;
						done = !back;
						next_up = hi + 1;
						// (Stage 114) where there are layers in front (something in hand), what it may meet there its pixels do not
						// follow, whether it meets it now or not (a mirror's follow every body)
						// (its pixels follow the layers in front too: optics_compose's signature)
						break;
					}
					continue;
				}
				vec4 rect = scene_vec(HEADER_VECS + k * BODY_VECS);
#if defined(OPTICS_BENT_MOST_ASKED) || defined(OPTICS_MEMBERS_ASKED)
				// (Stage 465, a study's limits) a vessel that bends, not traced: met as it lies, as a flat thing is (its layer
				// where the line crosses it, unbent). One past the vessels that may bend a ray: on the line as it arrives. What
				// stands in a vessel (LAB_MEMBERS_BENT=0): on the line the ray has inside that vessel, from where it went in to
				// where it came out (seen where the vessel's liquid puts it); past the vessel's outline, on the line as it arrives
				bool as_lies = false;
#ifdef OPTICS_MEMBERS_ASKED
				if (alone_count > 0) {
					continue; // (the layer walked again for another of its vessels: its flat things were met the first time)
				}
				if (OPTICS_MEMBERS_ASKED == 0 && in_complex(k) && trace_bends(k)) {
					as_lies = true;
					if (hit >= 0 && k > hit && k < hit + group_count(hit)) {
						vec3 in_at = ray_point(ap, au, met.entry);
						float deep = met.at.z - in_at.z;
						float along_it = deep > 1.0e-6 ? clamp((body_z(k) - in_at.z) / deep, 0.0, 1.0) : 0.5;
						at_k = vec2(mix(in_at.x, met.at.x, along_it), mix(in_at.y, met.at.y, along_it));
					}
				}
#endif
#ifdef OPTICS_BENT_MOST_ASKED
				as_lies = as_lies || (leg == 0 && hit < 0 && bent_bodies >= OPTICS_BENT_MOST_ASKED && trace_bends(k));
#endif
				if ((trace_bends(k) && !as_lies) || hidden(k) || (through_hand && in_panel(k)) || (past_view && of_view(k)) || !(at_k.x >= rect.x - 1.0 && at_k.x <= rect.x + rect.z + 1.0 && at_k.y >= rect.y - 1.0 && at_k.y <= rect.y + rect.w + 1.0)) {
					continue;
				}
#else
				if (trace_bends(k) || hidden(k) || (through_hand && in_panel(k)) || (past_view && of_view(k)) || !(at_k.x >= rect.x - 1.0 && at_k.x <= rect.x + rect.z + 1.0 && at_k.y >= rect.y - 1.0 && at_k.y <= rect.y + rect.w + 1.0)) {
					continue;
				}
#endif
				Layer l = layer_bare(k, at_k, 1.0e-3, 1.0e-3);
				// (Stage 441: a coat's texture by what it stops there, a mist's mean too: a thin one covers under a half of its place)
				vec4 form_l = scene_vec(HEADER_VECS + k * BODY_VECS + 1);
				bool mist = form_l.x > 3.5 && form_l.x < 4.5 && form_l.w < -1.5 && l.solid > 0.0;
				if (!(l.cover > 0.5 || mist)) {
					continue; // a thing the ray passes beside
				}
				through_hand = through_hand || layer > 0.5; // (it met what is in hand: Stage 61)
				// a grating: the ray goes on in its way's order, turned across the ruling; an order whose sine would
				// pass 1 does not leave the grating
				bool grating = scene_vec(HEADER_VECS + k * BODY_VECS + 1).x > 5.5;
				bool ended = false;
				if (grating) {
					r.ways = GRATING_WAYS;
					float across = lu.x + float(way_order(ray_way)) * nm / max(scene_vec(HEADER_VECS + k * BODY_VECS + 2).x, 1.0);
					float sine2 = across * across + lu.y * lu.y;
					flew_by(lp, vec3(at_k.x, at_k.y, zk), turned);
					turned = true;
					lp = vec3(at_k.x, at_k.y, zk);
					ended = sine2 >= 0.9975; // (as a ray that leaves a vessel nearly sideways does not reach the wall)
					if (!ended) {
						lu = vec3(across, lu.y, sqrt(1.0 - sine2));
					}
				}
				h = route_mix(h, uint(k * 8 + (l.solid > 0.5 ? 2 : 0) + (l.depth_cm > 0.0 ? 4 : 0)));
				h = route_mix(h, grating ? uint(ray_way) + (ended ? 64u : 32u) : 0u);
				h = route_mix(h, uint(0));
				// (Stage 683) what it shows of the line: a print's share, by what is open past those before it
				float shown = open * (form_l.x > 3.5 && form_l.x < 4.5 ? l.solid : 1.0);
				if (r.count > 3) { // (Stage 683)
					int out_k = gives_way(showing, shown);
					if (out_k >= 0) {
						gave = max(gave, showing[out_k]);
						r = met_without(r, out_k);
						showing = four_without(showing, out_k, SEEN_WHOLE);
						if (leg == 0) {
							m_w = m_slot == out_k ? 0.0 : m_w;
							m_slot = m_slot == out_k ? -1 : (m_slot > out_k ? m_slot - 1 : m_slot);
							b_slot = b_slot > out_k ? b_slot - 1 : b_slot;
						}
						h = route_mix(h, uint(977 + out_k));
					} else if (form_l.x > 3.5 && form_l.x < 4.5) {
						gave = max(gave, shown);
					}
				}
				// (Stage 584, GAME_SPEC §12.3 "A crystal's face is a mirror") a crystal's face turns its share away (Fresnel's, of its
				// faces' index, from the room's air), a ray of its own walked as the first clear surface's mirror is: the one mirror
				// walked, where its share passes that surface's met before (whose share then shows the wall's light at the pixel,
				// as the limit's of Stage 465)
				vec2 face_mirror = vec2(0.0, 0.0);
				bool face_met = false;
				if (leg == 0 && !grating && r.count < 4 && form_l.x > 3.5 && form_l.x < 4.5 && form_l.w > -1.5 && form_l.w < -0.5 && l.solid > 0.0) {
					int faces = set_of(k) * ROWS_PER_SET * ROW; // (its n where a liquid's index is, row 3; its k where a liquid's k is)
					float k_face = row_at(faces + LIQUID_K_ROW * ROW, nm);
					vec4 face = k_face > 0.0 ? print_face(scene_vec(HEADER_VECS + k * BODY_VECS + 2), at_k) : vec4(0.0);
					float cos_face = -(au.x * face.x + au.y * face.y + au.z * face.z);
					if (face.w > 0.5 && cos_face > 0.0) {
						face_met = true;
						float share = l.solid * metal_reflectance(1.0, row_at(faces + 3 * ROW, nm), k_face, cos_face);
						if (share > m_w) {
							if (m_slot >= 0 && lit) {
								float stood = m_w * wall_point(p);
								r.mlit = vec4(m_slot == 0 ? r.mlit.x + stood : r.mlit.x, m_slot == 1 ? r.mlit.y + stood : r.mlit.y, m_slot == 2 ? r.mlit.z + stood : r.mlit.z, m_slot == 3 ? r.mlit.w + stood : r.mlit.w);
							}
							m_slot = r.count;
							m_w = share;
							m_p = vec3(at_k.x, at_k.y, zk);
							m_u = vec3(au.x + 2.0 * cos_face * face.x, au.y + 2.0 * cos_face * face.y, au.z + 2.0 * cos_face * face.z);
							m_first = first;
							m_hi = hi;
							m_apart = abs(depth_of(k)) > 1.0e-3; // (a face is a print: judged by its own depth, as its vessel was let go)
							m_through = through_hand;
							face_mirror = vec2(share, 0.0);
						}
					}
				}
				if (r.count < 4) {
					// (2: a grating, which passes a share as a body that bends does, and holds no liquid)
					r = met_put(r, r.count, vec4(float(k), grating ? 2.0 : (face_met ? FACE_MET : 0.0), grating ? (ended ? 0.0 : GRATING_PASS) : 1.0, 0.0), at_k, 0.0, face_mirror);
					if (form_l.x > 3.5 && form_l.x < 4.5) {
						showing = vec4(r.count == 0 ? shown : showing.x, r.count == 1 ? shown : showing.y, r.count == 2 ? shown : showing.z, r.count == 3 ? shown : showing.w);
					}
					r.count = r.count + 1;
				}
				open = open * (1.0 - clamp(l.solid, 0.0, 1.0));
				if (ended) {
					lands = false;
					cut_off = true;
					done = true;
					r.x = 100000.0;
					r.y = lp.y;
					break;
				}
			}
#ifdef OPTICS_MEMBERS_ASKED
			if (each_alone && hit >= 0 && alone_count < 4 && !done && !back) {
				alone_met = vec4(float(hit), alone_met.x, alone_met.y, alone_met.z);
				alone_count = alone_count + 1;
				continue; // (the layer again, from where that vessel left the ray: its others)
			}
			alone_met = vec4(-1.0);
			alone_count = 0;
#endif
			last = first - 1;
			own_flats = false;
		}
		if (!ended_in && !cut_off) {
			// (Stage 518) on to the wall, or back past the nearest layer's front (where a ray from the eye sets out)
			float far = lu.z > 0.0 ? wall - lp.z : lp.z + (scene_vec(3).y + 1.0) * gap + 400.0;
			flew_by(lp, ray_point(lp, lu, clamp(far / max(abs(lu.z), 1.0e-4), 0.0, 1.0e5)), turned);
		}
		float side = scene_vec(3).z;
		if (side > 0.0 && !cut_off) {
			// in a room: to whichever face it comes to; the wall where it reaches it, else far off to one side
			vec3 comes = room_exit(lp, lu, wall, side, scene_vec(3).w);
			vec3 face = faces_ruled() ? room_face(lp, lu, wall, side) : vec3(-1.0, 0.0, 0.0);
			if (comes.x < 0.5) {
				r.x = comes.y;
				r.y = comes.z;
			} else if (face.x >= 0.0) {
				// (Stage 78) a face, ruled, its edge cells with it: where on it
				r.x = FACE_X + face.x * FACE_STRIDE + face.y;
				r.y = FACE_Y + face.z;
				h = route_mix(h, uint(face.x) + 50u);
			} else {
				r.x = comes.x > 1.5 ? -100000.0 : 100000.0;
				r.y = lp.y;
				h = route_mix(h, uint(comes.x) + 40u);
			}
		} else if (lands) {
			r.x = lp.x + (wall - lp.z) * lu.x / lu.z;
			r.y = lp.y + (wall - lp.z) * lu.y / lu.z;
		}
		if (leg == 0 && gave > 0.0) { // (Stage 683) a kept print's kind under nought: how much of it is not drawn
			r.s0.y = r.s0.y == 0.0 ? print_kept(showing.x, gave) - 1.0 : r.s0.y;
			r.s1.y = r.s1.y == 0.0 ? print_kept(showing.y, gave) - 1.0 : r.s1.y;
			r.s2.y = r.s2.y == 0.0 ? print_kept(showing.z, gave) - 1.0 : r.s2.y;
			r.s3.y = r.s3.y == 0.0 ? print_kept(showing.w, gave) - 1.0 : r.s3.y;
		}
		r.route = h;
		trace_spans = 0; // (no ray's bridges are another's)
#ifdef OPTICS_LEGS_ASKED
		if (OPTICS_LEGS_ASKED < 2 && leg == 0 && lit && m_slot >= 0) {
			// (Stage 465, a study's limit) the first clear surface's mirror not walked: what it brings is the wall's light at
			// the pixel, by its share (the room it would have met is nearly that)
			float stood = m_w * wall_point(p);
			r.mlit = vec4(m_slot == 0 ? r.mlit.x + stood : r.mlit.x, m_slot == 1 ? r.mlit.y + stood : r.mlit.y, m_slot == 2 ? r.mlit.z + stood : r.mlit.z, m_slot == 3 ? r.mlit.w + stood : r.mlit.w);
		}
#endif
		if (leg >= 1) {
			// the mirror's ray: its light (as a ray's: what it met times the wall where it lands, and what they put in), to
			// the body whose surface turned it (not the ray's route: a beam reads it at its middle ray, the corrections bring
			// the rest, as a thin line across a pixel's footprint)
			// (Stage 169: the first's alone; a later branch's is its geometry, below, coloured where it is read)
			float light = 0.0;
			if (leg == 1) {
				vec2 shade = ray_shade(r, nm);
				light = shade.x * wall_point(vec2(r.x, r.y)) + shade.y;
			}
			if (r.x > -1.0e4 && r.x < 1.0e4 && r.y < 0.5 * FACE_Y) {
				mirror_span = vec4(min(mirror_span.x, r.x), min(mirror_span.y, r.y), max(mirror_span.z, r.x), max(mirror_span.w, r.y));
			}
			// (Stage 133) its light, by its share, to the body whose surface it was: the first's mirror (leg 1); the later
			// branch (leg 2: a beam's the strongest, by its share; a correction's drawn, by all the later shares it stands for)
			int slot = leg == 1 ? m_slot : b_slot;
			float stands = leg == 1 ? m_w : (ray_draw < 0.0 ? b_best : b_total / max(b_ahat, 1.0e-12));
			float brought = stands * light;
#ifdef OPTICS_BRANCH_HOOK
			{
				int own_body = slot >= 0 ? int(met_slot(main_r, slot).x) : -2;
				int first_body = r.count > 0 ? int(met_slot(r, 0).x) : -1;
				bool own_later = false; // (its own body met again past the first meeting kept as geometry)
				for (int k = 0; k < 4; k++) {
					if (k < r.count && int(met_slot(r, k).x) == own_body && (k > 0 || first_body != own_body)) {
						own_later = true;
					}
				}
				vec2 seen_shade = ray_shade(r, nm);
				float seen = seen_shade.x * wall_point(vec2(r.x, r.y)) + seen_shade.y;
				OPTICS_BRANCH_HOOK(leg, r.count, seen, stands * seen, first_body, own_later ? -3 : own_body);
			}
#endif
			if (leg == 1) {
				// the first surface's mirror: the room (it meets nothing a colour of the lab's changes, measured: Stage 169), light
				main_r.mlit = vec4(slot == 0 ? main_r.mlit.x + brought : main_r.mlit.x, slot == 1 ? main_r.mlit.y + brought : main_r.mlit.y, slot == 2 ? main_r.mlit.z + brought : main_r.mlit.z, slot == 3 ? main_r.mlit.w + brought : main_r.mlit.w);
				// (Stage 281) and each body it met, whose light that is (none, measured: Stage 169)
				for (int k = 0; k < 4; k++) {
					if (k < r.count) {
						main_r.gset = guard_add(main_r.gset, met_slot(r, k).x + 1.0);
					}
				}
			} else {
				// (Stage 169) the later branch: the body whose surface turned it, as it met it first, kept as geometry; the rest
				// (the wall where it lands, what it met after) as what it brings from beyond: its light is that body's doing
				// on it (branch_light), as ray_shade composes it
				int own = int(met_slot(main_r, slot).x);
				bool first_own = r.count > 0 && int(met_slot(r, 0).x) == own;
				int next_k = first_own ? 1 : 0; // (Stage 281: the body it met next past its own, if any)
				vec4 split = ray_shade_split(r, nm, next_k);
				vec2 beyond = vec2(split.x, split.y);
				float landing = wall_point(vec2(r.x, r.y));
				main_r.bgeo = vec4(stands, first_own ? met_slot(r, 0).z : 1.0, first_own ? met_slot(r, 0).w : 0.0, beyond.x * landing + beyond.y);
				// (Stage 281) a beam's (the strongest's): that next body as geometry, coloured where the beam is read, and what
				// comes from beyond it as light (a correction's ray is read at once: its light is all it needs)
				main_r.bnext = vec4(-1.0, 0.0, 1.0, 0.0);
				main_r.bnwhere = vec4(0.0, 0.0, 0.0, main_r.bgeo.w);
				if (ray_draw < 0.0 && r.count > next_k) {
					vec2 after = vec2(split.z, split.w);
					main_r.bnext = met_slot(r, next_k);
					main_r.bnwhere = vec4(met_where(r, next_k).x, met_where(r, next_k).y, r.absorb[next_k], after.x * landing + after.y);
				}
				main_r.bat = first_own ? vec4(met_where(r, 0).x, met_where(r, 0).y, r.absorb.x, met_slot(r, 0).y) : vec4(0.0);
				main_r.bown = first_own ? 1.0 : 0.0;
				main_r.bslot = slot;
				// (Stage 281) and every body it met past the next, whose light is in what it brings as light (its own met
				// again too: Stage 169's guard); the next one's, where it is not kept as geometry (beam_took)
				for (int k = 0; k < 4; k++) {
					if (k < r.count && k > (main_r.bnext.x > -0.5 ? next_k : next_k - 1)) {
						main_r.gset = guard_add(main_r.gset, met_slot(r, k).x + 1.0);
					}
				}
			}
			if (leg == 2 && ray_draw < 0.0) {
				float w = b_best;
				main_r.mshare = vec4(slot == 0 ? main_r.mshare.x + w : main_r.mshare.x, slot == 1 ? main_r.mshare.y + w : main_r.mshare.y, slot == 2 ? main_r.mshare.z + w : main_r.mshare.z, slot == 3 ? main_r.mshare.w + w : main_r.mshare.w);
			}
			// (Stage 133) the rows its reflection crossed in bodies something lies in are the ray's too: what lies there
			// changing, its light may (a pixel's kept beams are traced again: O12)
			main_r.span = span_union(main_r.span, r.span);
			r = main_r;
		}
#ifdef OPTICS_LEGS_ASKED
		// (Stage 465: LAB_LEGS under 3) the later branch not walked: its share crosses the body whose surface turned it as
		// the ray itself did (the same chord of what lies in it, coloured where the beam is read) and brings the wall's
		// light at the pixel: clear glass over the wall keeps its light, and what the ray is dark in (mercury behind
		// glass) is dark in its branch too. No body's colour is in what it brings
		if (OPTICS_LEGS_ASKED < 3 && leg == OPTICS_LEGS_ASKED - 1 && lit && b_slot >= 0) {
			float stood = wall_point(p);
			vec4 own_met = met_slot(r, b_slot);
			r.bgeo = vec4(ray_draw < 0.0 ? b_best : b_total / max(b_ahat, 1.0e-12), own_met.z, own_met.w, stood);
			r.bnext = vec4(-1.0, 0.0, 1.0, 0.0);
			r.bnwhere = vec4(0.0, 0.0, 0.0, stood);
			r.bat = vec4(met_where(r, b_slot).x, met_where(r, b_slot).y, r.absorb[b_slot], own_met.y);
			r.bown = 1.0;
			r.bslot = b_slot;
			if (ray_draw < 0.0) {
				r.mshare = vec4(b_slot == 0 ? r.mshare.x + b_best : r.mshare.x, b_slot == 1 ? r.mshare.y + b_best : r.mshare.y, b_slot == 2 ? r.mshare.z + b_best : r.mshare.z, b_slot == 3 ? r.mshare.w + b_best : r.mshare.w);
			}
		}
#endif
	}
	return r;
}

// ---- a pixel's rays (GAME_SPEC §12.3, Stage 29)
//
// What a band needs of a ray (where it lands, what passes, its chords) is smooth in wavelength along one
// route. So a pixel's rays are traced at four wavelengths, the nodes of a stretch of the spectrum (even in
// 1 / wavelength squared, as glass disperses), once; every band reads them, a cubic through the four. The
// rays are a part's four corners, where the wall is swept, and its middle, where what gets through is read:
// a beam. Where a part's rays do not go one way, or its middle ray does not land half way between its
// corners', the part is cut in four, twice at most; then cut where its rays part, each side its own beam;
// and a side whose rays still part along the spectrum is read at each node's own ray. Where the middle
// ray's way changes along the spectrum, the spectrum is cut there first.

// How far a part's middle ray may land from the mean of its corners' (its footprint is read through the
// middle ray too, so this bounds what is left over, not the whole of the bend): a share of a pixel of the wall,
// or of the footprint's own size where that is more than a pixel (near a rim one pixel of the screen sees
// hundreds of the wall's: what matters there is the share of the footprint that is misplaced)
#define BEAM_STRAIGHT 0.05
// How small a part whose rays part is made before it is cut where they do: 0, the pixel itself is cut; 1, its
// quarters; 2, their quarters.
#define BEAM_DEEPEST 2
// and how small a part whose rays part is made at least: the pixel itself is cut (measured over a bench of four
// vessels, a pixel then follows 51 rays on average, 420 at most; cut only as quarters of quarters, 195 and 5,700;
// O7, O8 and O11 hold either way, and O8 fails if a bent part is quartered only once)
#define BEAM_CUT_AT 0
// How many rays a pixel may follow before what is left of it is read as it lies: a part whose rays still part
// by its middle ray alone, at each node (a pixel on a rim holds many thin bands of rays that go different
// ways, and following each to its edges costs thousands of rays for a pixel that shows their blur)
#define BEAM_RAYS_MOST 100000
// How far from where its nodes' cubic puts it a pixel's middle ray may land, traced half way between them: the
// sweep's tolerance, of a pixel of the wall or of the footprint's size; and a hundredth of how far its
// landing sweeps along the stretch. Beyond it the stretch of the spectrum is halved. (0 or less: never, the
// whole spectrum by four nodes whatever they miss: what O10 rules out.)
#ifndef BEAM_BETWEEN
#define BEAM_BETWEEN 0.02
#endif

// Where a beam's rays all go one way (four pixels in five), one band in so many has a traced ray's correction in
// a frame (Stage 33), weighed as so many: the rays are the pass's cost, the corrections there are next to
// nothing, and the mean over the frames is the same.
#define CORRECTION_STRIDE 4
// (how many corrections the batch last read took: what it adds to a pixel's history is that many points, not its
// bands: a pixel is done when its corrections are enough, however thinly they were taken. Measured on the GPU:
// counted by its bands, a pixel whose rays part over a sliver of it was called done before a ray had found the
// sliver, six pixels more of 41,000 visibly off the truth.)
OPTICS_THREAD int corrections_taken = 0;
// (Stage 221) The kept beam a batch is reading (where its record is in the pool; -1: a beam traced now), and the share
// of the pixel its reading is weighed by. Where the host reads parts apart (OPTICS_CORRECTIONS_APART: the GPU's parts
// pass, a thread a part, docs/TDD_221_CLOSE_UP_COST.md), each part of a kept beam's bands (its light, and its correction's
// ray if it has one) is put in the host's list, its light added to the pixel's estimate there, and the step's history
// takes the estimate in the host's finishing pass: a pixel's parts were its lane's, one after another, and the pass
// waited for its slowest pixel. The reference reads each where it is.
OPTICS_THREAD int correction_beam = -1;
// (Stage 352) whether a part that cannot be put apart has its correction traced where it is (the pass's own copy of the
// corrections' tracing, two thirds of the full pass's cold compile, TDD 259 §4). The GPU's full passes are compiled with
// it false (the host never runs them before the parts' passes are ready); the CPU's frames read parts apart with it
// false too, so O37 holds the frames read so to those read in place
#ifndef CORRECTIONS_IN_PLACE
#define CORRECTIONS_IN_PLACE true
#endif
#ifdef OPTICS_COUNT_ASKED
OPTICS_THREAD int count_parts = 0; // (Stage 221, LAB_COUNT: a step's band parts read, and their wall and colour steps)
OPTICS_THREAD int count_steps = 0;
#endif
OPTICS_THREAD float correction_share = 1.0;
// (Stage 248) the rows the corrections' rays passed in bodies something lies in, since it was emptied: a kept beam's
// record takes them into the rows its rays passed (docs/TDD_248_PARTED_SPANS.md)
OPTICS_THREAD vec4 correction_span = vec4(1.0e30, -1.0e30, 1.0e30, -1.0e30);
// (Stage 517) Where a kept beam's record is in the pool, as a job carries it: in two whole numbers. The pool is over 25
// million vec4s long and a float holds every whole number to 2^24 alone: carried as one, each odd place past it was the
// place beside it, and a pixel in two past record 254,200 was read from a record one vec4 out (and its rows written so):
// black and coloured pixels in a close view, on the GPU alone.
const int BEAM_PLACE = 4096;
vec2 beam_place_put(int beam) {
	return vec2(float(beam / BEAM_PLACE), float(beam - (beam / BEAM_PLACE) * BEAM_PLACE));
}
int beam_place(float high, float low) {
	return int(high) * BEAM_PLACE + int(low);
}
#ifdef OPTICS_CORRECTIONS_APART
bool part_put(int beam, Path q, vec2 place, float nm0, float nm1, float nm, float g_lo, float g_hi, float t, float nm_share, float stride, vec3 weight);
bool corrections_pending(vec3 est, float took);
#endif

float place_nm(float g) {
	if (band_range == 1) {
		return 8000.0 / sqrt(1.0 - 0.6734693878 * clamp(g, 0.0, 1.0)); // (Stage 46)
	}
	return 380.0 / sqrt(1.0 - 0.7626561473 * clamp(g, 0.0, 1.0));
}

int beam_profile(float y) {
	return wall_profile(y);
}

Layer layer_none() {
	Layer l;
	l.body = 0;
	l.depth_cm = 0.0;
	l.haze = 0.0;
	l.solid = 0.0;
	l.wall = 0.0;
	l.glowing = 0.0;
	l.cover = 0.0;
	l.gas_cm = 0.0;
	return l;
}

// A beam: its corners' landings at the four nodes (0 and 1 its top's, 2 and 3 its bottom's); its middle
// ray's, what that met (each body as it lies where the ray crossed it) and, for the first two that bent it,
// what their surfaces passed and its chord in their liquid, squared, at the nodes; each corner's route at
// the first node; how fast the middle's landing bends in the wavelength.
struct Beam {
	vec4 x0;
	vec4 y0;
	vec4 x1;
	vec4 y1;
	vec4 x2;
	vec4 y2;
	vec4 x3;
	vec4 y3;
	vec4 cx;
	vec4 cy;
	Layer l0;
	Layer l1;
	Layer l2;
	Layer l3;
	// (each body it met, as it was met: the body, how (met_put's kinds), and where the ray crossed its layer: what
	// the layers above are made from, so a beam that is kept is read with what the bodies hold now)
	vec4 m0;
	vec4 m1;
	vec4 m2;
	vec4 m3;
	int layers;
	vec4 bent;
	vec4 pass0;
	vec4 chord0;
	vec4 pass1;
	vec4 chord1;
	// (Stage 382) the gas over each one's contents its middle ray crossed, in cm (RayMet's gas: -1 where it is the layer's,
	// read where the ray met it), at the nodes: a vessel's gas seen through the liquid of the one it stands in
	vec4 gas0;
	vec4 gas1;
	vec4 absorb0; // (Stage 46) what their glass took in
	vec4 absorb1;
	vec4 glass0; // (Stage 1429) their paths in their glass, cm (glass_carried)
	vec4 glass1;
	vec4 mshare0; // (Stage 109) their mirror: the first clear surface's share, and its light times its share
	vec4 mshare1;
	vec4 mlit0;
	vec4 mlit1;
	// (Stage 584) a crystal's face it met (its slot's kind FACE_MET): its mirror's share and its light times its share
	vec4 fshare;
	vec4 flit;
	// (Stage 169) each record's later branch as geometry, at each node (RayMet's bgeo and bown: its share, whether it met
	// the body first, the pass and the chord squared there, what it brings from beyond; Stage 176: each but the share
	// times the share, so a node without a branch adds nothing to it between the nodes); where it crossed the body, what
	// its glass took in and how it met it (bat, the first node's that has one); (Stage 281) and the bodies whose light its
	// legs brought as light (gset, its rays' RayMet's together): the beam is traced again where any of their lights changes
	vec4 bshare0;
	vec4 bown0;
	vec4 bpass0;
	vec4 bchord0;
	vec4 bbeyond0;
	vec4 bat0;
	vec4 bshare1;
	vec4 bown1;
	vec4 bpass1;
	vec4 bchord1;
	vec4 bbeyond1;
	vec4 bat1;
	vec4 gset;
	// (Stage 281) the body its later branch met next past its own, as geometry: at each node whether it did (nhas), its
	// pass, its chord squared and what its glass took in (each times the branch's share, as the branch's own are); and
	// once (nat) where it met it, which body and how ((body + 1) + 257 kind), and in which record the branch is. A node
	// whose next body is not nat's keeps it in its light from beyond (bbeyond), and the body in its guard
	vec4 nhas;
	vec4 npass;
	vec4 nchord;
	vec4 nabs;
	vec4 nat;
	uint r0;
	uint r1;
	uint r2;
	uint r3;
	uint c0;
	uint c1;
	uint c2;
	uint c3;
	bool one; // every ray of it goes one way
	bool straight; // and its middle ray lands at the mean of its corners'
	float bend;
	float off; // how far its middle ray lands from the mean of its corners', at most (pixels)
	float reach; // how far apart its corners land, at most (pixels)
	// its middle ray traced between its nodes, a sixth of the way along its stretch of the spectrum (a whole
	// pixel's beam alone): where it lands and its route. If the cubic through the nodes does not put it there, four
	// nodes do not speak for the stretch, and the stretch is halved.
	float px;
	float py;
	uint pr;
	int form; // 0: a part or a side of one, four corners and a middle; 2: one ray
	int ways; // in how many ways its middle ray could go on from a grating (1: it met none)
	vec4 share; // how much of its part it is, at each node (a side of a cut: the cut moves with the wavelength)
	vec4 span; // the rows of the screen between which its rays met bodies that something lies in (Stage 33; Stage 1818: x to y in wide bodies, z to w in narrow ones)
};

#ifdef OPTICS_NODES_ASKED
// (Stage 465, a study's limit: LAB_NODES) The wavelengths a beam's rays are traced at: 4, the nodes; 2, the stretch's
// ends, the two between them a straight line from one to the other (the check between the nodes still traced); 1, one
// ray near 550 nm, every wavelength's ray landing where it does. A prism's and a grating's pixels keep the four.
OPTICS_THREAD int beam_nodes = 4;
int nodes_for(Path q) {
	bool prism = q.refractor >= 0 && scene_vec(HEADER_VECS + q.refractor * BODY_VECS + 1).x > 1.5;
	return q.ways || prism ? 4 : OPTICS_NODES_ASKED;
}
vec4 nodes_between(vec4 v, bool straight) {
	return straight && v.x >= 0.0 && v.w >= 0.0 ? vec4(v.x, mix(v.x, v.w, 1.0 / 3.0), mix(v.x, v.w, 2.0 / 3.0), v.w) : vec4(v.x, v.x, v.w, v.w);
}
vec4 nodes_landing(vec4 v, bool straight) {
	return straight ? vec4(v.x, mix(v.x, v.w, 1.0 / 3.0), mix(v.x, v.w, 2.0 / 3.0), v.w) : vec4(v.x, v.x, v.w, v.w);
}
#endif

// ---- corners shared (GAME_SPEC §12.3, Stage 33)
//
// A pixel's beam is its middle ray and its four corners', and a corner is four pixels'. So the corners' rays are
// traced once, in a pass of their own over the lattice of pixel corners before the pixels' (corner_step), each
// kept until the shape key at its place moves; a pixel's beam is then nine rays, not twenty-one. The includer's
// corner_vec and corner_put hold four vec4s a corner, corner (X, Y) at
// 4 (1921 Y + X): where its ray lands at the four nodes (x, then y); its route at the first node in two halves,
// the second with 65536 added where the ray goes that way at every node, and the shape key it was traced
// for. Its rays are those of the whole spectrum's nodes and of a grating's first way: a beam of another
// stretch or way traces its own corners, as any beam does where there is no lattice.
OPTICS_THREAD bool lattice_on = false;

int corner_at(vec2 corner) {
	return 4 * (1921 * int(floor(corner.y + 0.5)) + int(floor(corner.x + 0.5)));
}

// one corner of the lattice: traced, if what stands at its place is not what it was traced for
void corner_step(vec2 corner) {
	int at = corner_at(corner);
	vec2 key = vec2(-1.0, 0.0); // nothing near: its ray goes straight
	float stood = NONE_STOOD; // (Stage 518: its surroundings' signature as the scene before had it)
	vec2 content = vec2(0.0, 0.0);
	vec2 zone = vec2(1.0e30, -1.0e30);
	vec2 zone_b = vec2(1.0e30, -1.0e30);
	bool near = near_any(corner);
#ifdef OPTICS_NODES_ASKED
	int corner_nodes = OPTICS_NODES_ASKED;
#endif
	if (near) {
		Path q = path_of(corner, 1.0);
		key = vec2(q.shape.x + 0.5, q.shape.y);
		stood = stood_before(q);
		content = q.content;
		zone = q.zone;
		zone_b = q.zone_b;
#ifdef OPTICS_NODES_ASKED
		corner_nodes = nodes_for(q);
#endif
	}
	vec4 was = corner_vec(at + 2);
	vec4 passed = corner_vec(at + 3);
	// (Stage 518: or where what its ray may reach has moved, but nowhere it flew: it goes on under the signature of now)
	if (was.z == key.x && (was.w == key.y || (was.w == stood && flew_clear(passed.w, vec4(was.x >= 65536.0 ? 16777215.0 : 0.0), corner)))) {
		if (was.w != key.y) {
			corner_put(at + 2, vec4(was.x, was.y, key.x, key.y));
		}
		// where the bodies are as they were: what lies in them too, or changed only on rows its ray does not pass, a row and a
		// quarter of its ray's own spread left between, as a pixel's kept beams leave (Stage 1213: what lies on a row is read a
		// row beside it; by 0.05 px, a corner kept where the pixels it serves are traced again)
		if (passed.z == content.x) {
			return;
		}
		// (Stage 1233) but not while its tile waits for a liquid's slight move (Stage 564): its key is held as it was, the
		// rays it keeps were traced through the index before, and a pixel it serves traced again would read them, not the
		// rays of now
		if (passed.z == content.y && !bent_waits(corner) && span_apart(span_of(passed), zone, zone_b)) {
			corner_put(at + 3, vec4(passed.x, passed.y, content.x, passed.w));
			return;
		}
	}
	vec4 span = span_none();
	vec4 xs = vec4(corner.x);
	vec4 ys = vec4(corner.y);
	uint route = 2166136261u; // (the route of a ray that meets nothing: ray_met's own beginning)
	bool same = true;
	flew_none();
	if (near) {
		int way = ray_way;
		ray_way = 0;
		for (int w = 0; w < 4; w++) {
#ifdef OPTICS_NODES_ASKED
			if (!(corner_nodes >= 4 || w == 0 || (corner_nodes >= 2 && w == 3))) {
				continue;
			}
			RayMet m = ray_met(corner, place_nm(corner_nodes == 1 ? 0.685 : float(w) / 3.0), false);
#else
			RayMet m = ray_met(corner, place_nm(float(w) / 3.0), false);
#endif
			xs[w] = m.x;
			ys[w] = m.y;
			span = span_union(span, m.span);
			if (w == 0) {
				route = m.route;
			} else if (m.route != route) {
				same = false;
			}
		}
#ifdef OPTICS_NODES_ASKED
		if (corner_nodes == 1) {
			xs = vec4(xs.x);
			ys = vec4(ys.x);
		} else if (corner_nodes == 2) {
			xs = nodes_landing(xs, same);
			ys = nodes_landing(ys, same);
		}
#endif
		ray_way = way;
	}
	corner_put(at, xs);
	corner_put(at + 1, ys);
	// (Stage 518: 65536 added to the first half where its ray crossed the nearest layer's depths, turned)
	corner_put(at + 2, vec4(float(route & 65535u) + ((flew_c0 | flew_c1 | flew_c2 | flew_c3) != 0u ? 65536.0 : 0.0), float(route >> 16) + (same ? 65536.0 : 0.0), key.x, key.y));
	corner_put(at + 3, vec4(span_pack(vec2(span.x, span.y)), span_pack(vec2(span.z, span.w)), content.x, flew_pack(corner))); // (Stage 1818: packed)
}

// a body the beam's middle ray met, as it lies where the ray crossed its layer (met: the body, how it was met,
// where)
Layer beam_layer(vec4 met) {
	Layer l = layer_at(int(met.x), vec2(met.z, met.w), 1.0e-3, 1.0e-3);
	l.solid = l.solid * (1.0 + min(met.y, 0.0)); // (Stage 683: a print that fades before it gives way)
	if (met.y > 0.5 && lies_in(int(met.x))) {
		l.solid = met.y > 2.5 ? 1.0 : 0.0; // (what lies in it is traced, Stage 30)
		l.body = int(met.x) + 256 * sediment_set(int(met.x), met.y); // (Stage 476: its stratum's colour)
	}
	return l;
}

// (Stage 281) what a beam takes at the node w of the body its later branch (in its record `record`) met next past its
// own: as geometry where it is the body (and how) the beam keeps (nat: the first node's that has one); else nothing, and
// the body in its guard (its light then in the light from beyond)
Beam beam_next(Beam b, RayMet m, int w, int record) {
	if (!(m.bnext.x > -0.5)) {
		return b;
	}
	float id = m.bnext.x + 1.0 + 257.0 * m.bnext.y;
	if (b.nat.z < 0.5) {
		b.nat = vec4(m.bnwhere.x, m.bnwhere.y, id, float(record));
	}
	if (b.nat.z != id || b.nat.w != float(record) || m.bgeo.x == 0.0) {
		b.gset = guard_add(b.gset, m.bnext.x + 1.0);
		return b;
	}
	b.nhas[w] = m.bgeo.x;
	b.npass[w] = m.bgeo.x * m.bnext.z;
	b.nchord[w] = m.bgeo.x * m.bnext.w * m.bnext.w;
	b.nabs[w] = m.bgeo.x * m.bnwhere.z;
	return b;
}

// what a beam takes from its middle ray at the node w (`head`: its first, which says what the ray met)
Beam beam_took(Beam b, RayMet m, int w, bool head) {
	b.gset = guard_union(b.gset, m.gset); // (Stage 281)
	b.cx[w] = m.x;
	b.cy[w] = m.y;
	if (w == 0) {
		b.c0 = m.route;
	} else if (w == 1) {
		b.c1 = m.route;
	} else if (w == 2) {
		b.c2 = m.route;
	} else {
		b.c3 = m.route;
	}
	int records = 0;
	int brec = -1; // the record the later branch was kept in (Stage 281)
	bool faced = false;
	for (int k = 0; k < 4; k++) {
		if (k >= m.count) {
			break;
		}
		vec4 slot = met_slot(m, k);
		if (!faced && abs(slot.y - FACE_MET) < 0.01) {
			faced = true; // (Stage 584) the first crystal's face it met
			b.fshare[w] = m.mshare[k];
			b.flit[w] = m.mlit[k];
		}
		if (slot.y > 0.5 && records < 2) {
			if (records == 0) {
				b.pass0[w] = slot.z;
				b.chord0[w] = slot.w * slot.w;
				b.gas0[w] = m.gas[k]; // (Stage 382)
				b.absorb0[w] = m.absorb[k];
				b.glass0[w] = m.glass[k];
				b.mshare0[w] = m.mshare[k];
				b.mlit0[w] = m.mlit[k];
				if (k == m.bslot) {
					b.bshare0[w] = m.bgeo.x;
					b.bown0[w] = m.bgeo.x * m.bown;
					b.bpass0[w] = m.bgeo.x * m.bgeo.y;
					b.bchord0[w] = m.bgeo.x * m.bgeo.z * m.bgeo.z;
					brec = 0;
					if (b.bat0.w < 0.5 && m.bown > 0.5) {
						b.bat0 = m.bat;
					}
				}
			} else {
				b.pass1[w] = slot.z;
				b.chord1[w] = slot.w * slot.w;
				b.gas1[w] = m.gas[k];
				b.absorb1[w] = m.absorb[k];
				b.glass1[w] = m.glass[k];
				b.mshare1[w] = m.mshare[k];
				b.mlit1[w] = m.mlit[k];
				if (k == m.bslot) {
					b.bshare1[w] = m.bgeo.x;
					b.bown1[w] = m.bgeo.x * m.bown;
					b.bpass1[w] = m.bgeo.x * m.bgeo.y;
					b.bchord1[w] = m.bgeo.x * m.bgeo.z * m.bgeo.z;
					brec = 1;
					if (b.bat1.w < 0.5 && m.bown > 0.5) {
						b.bat1 = m.bat;
					}
				}
			}
			if (head) {
				b.bent[k] = float(records);
			}
			records = records + 1;
		}
		if (head) {
			vec2 where = met_where(m, k);
			vec4 met = vec4(slot.x, slot.y, where.x, where.y);
			Layer l = beam_layer(met);
			if (k == 0) {
				b.l0 = l;
				b.m0 = met;
			} else if (k == 1) {
				b.l1 = l;
				b.m1 = met;
			} else if (k == 2) {
				b.l2 = l;
				b.m2 = met;
			} else {
				b.l3 = l;
				b.m3 = met;
			}
		}
	}
	if (brec >= 0) {
		// the body past its own, once a beam (Stage 281)
		b = beam_next(b, m, w, brec);
		float beyond = m.bgeo.x * (b.nhas[w] != 0.0 ? m.bnwhere.w : m.bgeo.w);
		if (brec == 0) {
			b.bbeyond0[w] = beyond;
		} else {
			b.bbeyond1[w] = beyond;
		}
	}
	if (head) {
		b.layers = m.count;
		b.ways = m.ways;
	}
	return b;
}

// kind 0: a part, corners p0 to p3 and its middle pc. 1: a side of a part that is cut (p0 to p3 the part's
// corners): `side` 0, across, from its left edge to where its top's and its bottom's rays part (at each node,
// the shares fa and fb of the way along them); 1, from there to its right edge; 2 and 3, up and down, above
// and below where its left's and its right's part. 2: one ray, such a side's middle, at the node `only`.
// Over the stretch of the spectrum from g_lo to g_hi (places: 0 at 380 nm, 1 at 780 nm).
Beam beam_trace(int kind, int side, vec2 p0, vec2 p1, vec2 p2, vec2 p3, vec2 pc, vec4 fa, vec4 fb, float g_lo, float g_hi, int only, bool between) {
	Beam b;
	b.x0 = vec4(0.0);
	b.y0 = vec4(0.0);
	b.x1 = vec4(0.0);
	b.y1 = vec4(0.0);
	b.x2 = vec4(0.0);
	b.y2 = vec4(0.0);
	b.x3 = vec4(0.0);
	b.y3 = vec4(0.0);
	b.cx = vec4(0.0);
	b.cy = vec4(0.0);
	b.l0 = layer_none();
	b.l1 = b.l0;
	b.l2 = b.l0;
	b.l3 = b.l0;
	b.m0 = vec4(0.0);
	b.m1 = vec4(0.0);
	b.m2 = vec4(0.0);
	b.m3 = vec4(0.0);
	b.layers = 0;
	b.bent = vec4(-1.0);
	b.pass0 = vec4(1.0);
	b.chord0 = vec4(0.0);
	b.pass1 = vec4(1.0);
	b.chord1 = vec4(0.0);
	b.gas0 = vec4(-1.0); // (Stage 382: the layer's)
	b.gas1 = vec4(-1.0);
	b.absorb0 = vec4(0.0);
	b.absorb1 = vec4(0.0);
	b.glass0 = vec4(0.0);
	b.glass1 = vec4(0.0);
	b.mshare0 = vec4(0.0);
	b.mshare1 = vec4(0.0);
	b.mlit0 = vec4(0.0);
	b.mlit1 = vec4(0.0);
	b.fshare = vec4(0.0); // (Stage 584)
	b.flit = vec4(0.0);
	b.bshare0 = vec4(0.0);
	b.bown0 = vec4(0.0);
	b.bpass0 = vec4(0.0);
	b.bchord0 = vec4(0.0);
	b.bbeyond0 = vec4(0.0);
	b.bat0 = vec4(0.0);
	b.bshare1 = vec4(0.0);
	b.bown1 = vec4(0.0);
	b.bpass1 = vec4(0.0);
	b.bchord1 = vec4(0.0);
	b.bbeyond1 = vec4(0.0);
	b.bat1 = vec4(0.0);
	b.gset = vec4(0.0);
	b.nhas = vec4(0.0);
	b.npass = vec4(0.0);
	b.nchord = vec4(0.0);
	b.nabs = vec4(0.0);
	b.nat = vec4(0.0);
	b.r0 = 0u;
	b.r1 = 0u;
	b.r2 = 0u;
	b.r3 = 0u;
	b.c0 = 0u;
	b.c1 = 0u;
	b.c2 = 0u;
	b.c3 = 0u;
	b.one = true;
	b.straight = true;
	b.bend = 0.0;
	b.off = 0.0;
	b.reach = 0.0;
	b.px = 0.0;
	b.py = 0.0;
	b.pr = 0u;
	b.form = kind == 2 ? 2 : 0;
	b.ways = 1;
	b.share = vec4(1.0);
	b.span = span_none();
	if (lean_pass) {
		lean_missed = true; // (Stage 201) the lean pass's stub: the step missed; what it gives is a beam with every field set
		return b;
	}
	uint route = 0u;
	int points = kind == 2 ? 1 : 5;
	// (a whole pixel's beam over the whole spectrum, in a grating's first way: its corners are the lattice's)
	bool latticed = lattice_on && kind == 0 && g_lo <= 0.0 && g_hi >= 1.0 && ray_way == 0 && p1.x - p0.x == 1.0 && p2.y - p0.y == 1.0;
#ifdef OPTICS_NODES_ASKED
	RayMet node_kept; // (Stage 465, a study's limit) the node last traced: a node not traced takes it, and is set right below
#endif
	for (int j = 0; j < 5; j++) {
		if (j >= points) {
			break;
		}
		for (int w = 0; w < 5; w++) {
			if ((kind == 2 && w != only) || (w == 4 && !(between && j == 0))) {
				continue;
			}
			// (w 4: the middle ray between its nodes, a sixth of the way along, where a cubic through the four is furthest
			// from what it is drawn through; traced by the same call as the nodes' rays, Stage 136: the GPU's compiler
			// writes every call out where it is made)
			vec2 p = j == 0 ? pc : (j == 1 ? p0 : (j == 2 ? p1 : (j == 3 ? p2 : p3)));
			if (kind != 0 && w != 4) {
				// the side's own corners at this node, and its middle the mean of them
				vec2 c0 = p0;
				vec2 c1 = p1;
				vec2 c2 = p2;
				vec2 c3 = p3;
				if (side == 0) {
					c1 = vec2(mix(p0.x, p1.x, fa[w]), mix(p0.y, p1.y, fa[w]));
					c3 = vec2(mix(p2.x, p3.x, fb[w]), mix(p2.y, p3.y, fb[w]));
				} else if (side == 1) {
					c0 = vec2(mix(p0.x, p1.x, fa[w]), mix(p0.y, p1.y, fa[w]));
					c2 = vec2(mix(p2.x, p3.x, fb[w]), mix(p2.y, p3.y, fb[w]));
				} else if (side == 2) {
					c2 = vec2(mix(p0.x, p2.x, fa[w]), mix(p0.y, p2.y, fa[w]));
					c3 = vec2(mix(p1.x, p3.x, fb[w]), mix(p1.y, p3.y, fb[w]));
				} else if (side == 3) {
					c0 = vec2(mix(p0.x, p2.x, fa[w]), mix(p0.y, p2.y, fa[w]));
					c1 = vec2(mix(p1.x, p3.x, fb[w]), mix(p1.y, p3.y, fb[w]));
				}
				p = j == 0 ? vec2(0.25 * (c0.x + c1.x + c2.x + c3.x), 0.25 * (c0.y + c1.y + c2.y + c3.y)) : (j == 1 ? c0 : (j == 2 ? c1 : (j == 3 ? c2 : c3)));
			}
			RayMet m;
			if (latticed && j > 0 && w != 4) {
				int at = corner_at(p);
				vec4 kept_route = corner_vec(at + 2);
				bool same = kept_route.y >= 65536.0;
				bool crossed = kept_route.x >= 65536.0; // (Stage 518)
				uint first = uint(kept_route.x - (crossed ? 65536.0 : 0.0)) + (uint(kept_route.y - (same ? 65536.0 : 0.0)) << 16);
				vec4 passed = corner_vec(at + 3);
				flew_take(passed.w, vec4(crossed ? 16777215.0 : 0.0), p);
				m.span = span_of(passed); // (Stage 1818)
				m.x = corner_vec(at)[w];
				m.y = corner_vec(at + 1)[w];
				m.route = same || w == 0 ? first : first ^ 1u; // (at a later node it goes another way: which, no one asks)
			} else {
#ifdef OPTICS_NODES_ASKED
				if (beam_nodes >= 4 || kind == 2 || w == 0 || (beam_nodes >= 2 && w >= 3)) {
					float place = beam_nodes == 1 && kind != 2 ? 0.685 : (w == 4 ? 1.0 / 6.0 : float(w) / 3.0);
					node_kept = ray_met(p, place_nm(mix(g_lo, g_hi, place)), j == 0 && w != 4);
				}
				m = node_kept;
#else
				m = ray_met(p, place_nm(mix(g_lo, g_hi, w == 4 ? 1.0 / 6.0 : float(w) / 3.0)), j == 0 && w != 4); // (the middle ray's light is the beam's)
#endif
			}
			if (w == 4) {
				b.px = m.x;
				b.py = m.y;
				b.pr = m.route;
				b.span = span_union(b.span, m.span);
				continue;
			}
			b.span = span_union(b.span, m.span);
			bool head = j == 0 && (kind == 2 || w == 0);
			if (head) {
				route = m.route;
			} else if (m.route != route) {
				b.one = false;
			}
			if (j == 0) {
				b = beam_took(b, m, w, head);
			} else if (j == 1) {
				b.x0[w] = m.x;
				b.y0[w] = m.y;
				if (w == 0) {
					b.r0 = m.route;
				}
			} else if (j == 2) {
				b.x1[w] = m.x;
				b.y1[w] = m.y;
				if (w == 0) {
					b.r1 = m.route;
				}
			} else if (j == 3) {
				b.x2[w] = m.x;
				b.y2[w] = m.y;
				if (w == 0) {
					b.r2 = m.route;
				}
			} else {
				b.x3[w] = m.x;
				b.y3[w] = m.y;
				if (w == 0) {
					b.r3 = m.route;
				}
			}
		}
	}
#ifdef OPTICS_NODES_ASKED
	if (kind != 2 && beam_nodes == 2) {
		// the two nodes between the ends: a straight line from one end's to the other's where the middle ray goes one way
		// at both (else each the nearer end's own)
		bool one_way = b.c0 == b.c3;
		b.c1 = b.c0;
		b.c2 = b.c3;
		b.x0 = nodes_landing(b.x0, true);
		b.y0 = nodes_landing(b.y0, true);
		b.x1 = nodes_landing(b.x1, true);
		b.y1 = nodes_landing(b.y1, true);
		b.x2 = nodes_landing(b.x2, true);
		b.y2 = nodes_landing(b.y2, true);
		b.x3 = nodes_landing(b.x3, true);
		b.y3 = nodes_landing(b.y3, true);
		b.cx = nodes_landing(b.cx, one_way);
		b.cy = nodes_landing(b.cy, one_way);
		b.pass0 = nodes_between(b.pass0, one_way);
		b.chord0 = nodes_between(b.chord0, one_way);
		b.pass1 = nodes_between(b.pass1, one_way);
		b.chord1 = nodes_between(b.chord1, one_way);
		b.gas0 = nodes_between(b.gas0, one_way);
		b.gas1 = nodes_between(b.gas1, one_way);
		b.absorb0 = nodes_between(b.absorb0, one_way);
		b.absorb1 = nodes_between(b.absorb1, one_way);
		b.glass0 = nodes_between(b.glass0, one_way);
		b.glass1 = nodes_between(b.glass1, one_way);
		b.mshare0 = nodes_between(b.mshare0, one_way);
		b.mshare1 = nodes_between(b.mshare1, one_way);
		b.mlit0 = nodes_between(b.mlit0, one_way);
		b.mlit1 = nodes_between(b.mlit1, one_way);
		b.fshare = nodes_between(b.fshare, one_way); // (Stage 584)
		b.flit = nodes_between(b.flit, one_way);
		b.bshare0 = nodes_between(b.bshare0, one_way);
		b.bown0 = nodes_between(b.bown0, one_way);
		b.bpass0 = nodes_between(b.bpass0, one_way);
		b.bchord0 = nodes_between(b.bchord0, one_way);
		b.bbeyond0 = nodes_between(b.bbeyond0, one_way);
		b.bshare1 = nodes_between(b.bshare1, one_way);
		b.bown1 = nodes_between(b.bown1, one_way);
		b.bpass1 = nodes_between(b.bpass1, one_way);
		b.bchord1 = nodes_between(b.bchord1, one_way);
		b.bbeyond1 = nodes_between(b.bbeyond1, one_way);
		b.nhas = nodes_between(b.nhas, one_way);
		b.npass = nodes_between(b.npass, one_way);
		b.nchord = nodes_between(b.nchord, one_way);
		b.nabs = nodes_between(b.nabs, one_way);
	}
#endif
	if (kind == 2) {
		// one ray: the same at every node, and its corners its own
		b.cx = vec4(b.cx[only]);
		b.cy = vec4(b.cy[only]);
		b.pass0 = vec4(b.pass0[only]);
		b.chord0 = vec4(b.chord0[only]);
		b.pass1 = vec4(b.pass1[only]);
		b.chord1 = vec4(b.chord1[only]);
		b.gas0 = vec4(b.gas0[only]);
		b.gas1 = vec4(b.gas1[only]);
		b.absorb0 = vec4(b.absorb0[only]);
		b.absorb1 = vec4(b.absorb1[only]);
		b.glass0 = vec4(b.glass0[only]);
		b.glass1 = vec4(b.glass1[only]);
		b.mshare0 = vec4(b.mshare0[only]);
		b.mshare1 = vec4(b.mshare1[only]);
		b.mlit0 = vec4(b.mlit0[only]);
		b.mlit1 = vec4(b.mlit1[only]);
		b.fshare = vec4(b.fshare[only]); // (Stage 584)
		b.flit = vec4(b.flit[only]);
		b.bshare0 = vec4(b.bshare0[only]);
		b.bown0 = vec4(b.bown0[only]);
		b.bpass0 = vec4(b.bpass0[only]);
		b.bchord0 = vec4(b.bchord0[only]);
		b.bbeyond0 = vec4(b.bbeyond0[only]);
		b.bshare1 = vec4(b.bshare1[only]);
		b.bown1 = vec4(b.bown1[only]);
		b.bpass1 = vec4(b.bpass1[only]);
		b.bchord1 = vec4(b.bchord1[only]);
		b.bbeyond1 = vec4(b.bbeyond1[only]);
		b.x0 = b.cx;
		b.y0 = b.cy;
		b.x1 = b.cx;
		b.y1 = b.cy;
		b.x2 = b.cx;
		b.y2 = b.cy;
		b.x3 = b.cx;
		b.y3 = b.cy;
		b.one = true;
	}
	for (int w = 0; w < 4; w++) {
		float mx = 0.25 * (b.x0[w] + b.x1[w] + b.x2[w] + b.x3[w]);
		float my = 0.25 * (b.y0[w] + b.y1[w] + b.y2[w] + b.y3[w]);
		float reach = max(max(max(abs(b.x1[w] - b.x0[w]), abs(b.x3[w] - b.x2[w])), max(abs(b.x2[w] - b.x0[w]), abs(b.x3[w] - b.x1[w]))),
				max(max(abs(b.y1[w] - b.y0[w]), abs(b.y3[w] - b.y2[w])), max(abs(b.y2[w] - b.y0[w]), abs(b.y3[w] - b.y1[w]))));
		float off = max(abs(b.cx[w] - mx), abs(b.cy[w] - my)) / max(reach, 1.0);
		b.off = max(b.off, off);
		b.reach = max(b.reach, reach);
		if (off > BEAM_STRAIGHT) {
			b.straight = false;
		}
	}
	if (b.one && kind != 2) {
		// how fast its landing bends in the wavelength, at most (pixels a nanometre squared), from its nodes
		float n0 = place_nm(g_lo);
		float n1 = place_nm(mix(g_lo, g_hi, 1.0 / 3.0));
		float n2 = place_nm(mix(g_lo, g_hi, 2.0 / 3.0));
		float n3 = place_nm(g_hi);
		if (n3 - n0 > 1.0e-6) {
			float ax = ((b.cx.z - b.cx.y) / (n2 - n1) - (b.cx.y - b.cx.x) / (n1 - n0)) / (n2 - n0);
			float bx = ((b.cx.w - b.cx.z) / (n3 - n2) - (b.cx.z - b.cx.y) / (n2 - n1)) / (n3 - n1);
			float ay = ((b.cy.z - b.cy.y) / (n2 - n1) - (b.cy.y - b.cy.x) / (n1 - n0)) / (n2 - n0);
			float by = ((b.cy.w - b.cy.z) / (n3 - n2) - (b.cy.z - b.cy.y) / (n2 - n1)) / (n3 - n1);
			b.bend = 2.0 * max(max(abs(ax), abs(bx)), max(abs(ay), abs(by)));
		}
	}
	return b;
}

// what the bodies the beam's middle ray met do to the wall's light at nm: a times it plus b (x, y); wp: the
// nodes' weights there
// The nodes' weights at g of the way through a beam's stretch of the spectrum. A cubic through the four, where
// its middle ray goes one way at all of them. Where it does not (it reaches the wall at some wavelengths and is
// turned back at others) nothing lies between two nodes: each wavelength is read at the node nearest it, that
// node's own ray (Stage 33). A cubic through a landing on the wall and the place a ray that never reaches it is
// put sweeps the whole wall between, and such a pixel settled on a colour that was not its rays' mean.
bool beam_nodes_one_way(Beam b) {
	return b.c0 == b.c1 && b.c1 == b.c2 && b.c2 == b.c3;
}

// whether the two nodes at the ends of a piece of the stretch (0, 1 or 2) go one way
bool beam_piece_one_way(Beam b, float piece) {
	return piece < 0.5 ? b.c0 == b.c1 : (piece < 1.5 ? b.c1 == b.c2 : b.c2 == b.c3);
}

vec4 beam_weights(Beam b, float g) {
	if (beam_nodes_one_way(b)) {
		return thirds_weights(g);
	}
	// between two nodes that go one way, straight from the one to the other (the landing sweeps there, and a
	// slit's image between them is in the sweep); between two that part, the nearer node
	float at = clamp(3.0 * g, 0.0, 3.0);
	float piece = min(floor(at), 2.0);
	float t = at - piece;
	if (!beam_piece_one_way(b, piece)) {
		t = t < 0.5 ? 0.0 : 1.0;
	}
	return vec4(piece < 0.5 ? 1.0 - t : 0.0, piece < 0.5 ? t : (piece < 1.5 ? 1.0 - t : 0.0), piece < 0.5 ? 0.0 : (piece < 1.5 ? t : 1.0 - t), piece > 1.5 ? t : 0.0);
}

// whether the places ga and gb of a beam's stretch lie between the same two nodes, which go one way: the
// landing sweeps straight from the one place to the other
bool beam_sweeps(Beam b, float ga, float gb) {
	float pa = min(floor(clamp(3.0 * ga, 0.0, 3.0)), 2.0);
	float pb = min(floor(clamp(3.0 * gb, 0.0, 3.0)), 2.0);
	return pa == pb && beam_piece_one_way(b, pa);
}

// (Stage 287) What a beam's layers' places decide of their shading, each found once for every band the beam is read
// for (beam_read: its bands, and its correction's own reading of it)
Spots beam_spots(Beam b, bool long_wave) {
	Spots sp = spots_none();
	for (int k = 0; k < 4; k++) {
		if (k >= b.layers) {
			break;
		}
		Layer l = k == 0 ? b.l0 : (k == 1 ? b.l1 : (k == 2 ? b.l2 : b.l3));
		vec4 met = k == 0 ? b.m0 : (k == 1 ? b.m1 : (k == 2 ? b.m2 : b.m3));
		sp = spots_put(sp, k, spot_at(body_of(l.body), set_in(l.body), vec2(met.z, met.w), long_wave));
	}
	return sp;
}

// `found`: sp holds its layers' spots (beam_spots); else each is found here, as it is read (one band read alone)
vec2 beam_shade(Beam b, Spots sp, bool found, vec4 wp, float nm) {
	float room = room_front();
	float a = 1.0;
	float sum = 0.0;
	for (int k = 0; k < 4; k++) {
		if (k >= b.layers) {
			break;
		}
		Layer l = k == 0 ? b.l0 : (k == 1 ? b.l1 : (k == 2 ? b.l2 : b.l3));
		int body = body_of(l.body);
		int start = set_in(l.body);
		vec4 met = k == 0 ? b.m0 : (k == 1 ? b.m1 : (k == 2 ? b.m2 : b.m3));
		Spot spot;
		if (found) {
			spot = k == 0 ? sp.s0 : (k == 1 ? sp.s1 : (k == 2 ? sp.s2 : sp.s3));
		} else {
			spot = spot_at(body, start, vec2(met.z, met.w), band_range == 1 || !(nm < 7000.0));
		}
		float record = b.bent[k];
		float pass = 1.0;
		float absorbed = 0.0;
		vec2 mirror = vec2(0.0, 0.0);
		float depth_cm = l.depth_cm + l.glowing;
		if (record > -0.5) {
			pass = clamp(record < 0.5 ? dot(b.pass0, wp) : dot(b.pass1, wp), 0.0, 1.0);
			absorbed = clamp(record < 0.5 ? dot(b.absorb0, wp) : dot(b.absorb1, wp), 0.0, 1.0 - pass);
			// (Stage 109) its mirror: what its first clear surface turned back shows the room read along the mirror; (Stage
			// 133) with a later branch, whose share may jump between nodes where another surface's is the strongest: the cubic
			// through them may overshoot, and a share cut back to what the surfaces turned away keeps its light in proportion
			float m_raw = record < 0.5 ? dot(b.mshare0, wp) : dot(b.mshare1, wp);
			float m_lit = max(record < 0.5 ? dot(b.mlit0, wp) : dot(b.mlit1, wp), 0.0);
			// (Stage 169) its later branch, coloured now from its geometry at the nodes. (Stage 176) Its share is read between
			// the nodes as the mirror's share is (the cubic: a little under nought beside a node that has one, where the
			// mirror's share counts it so), and its light is linear in it; its geometry is the mean of the nodes' (each node
			// keeps it times its share) by the cubic's weights that are not under nought: a node without a branch adds
			// nothing to it. (Read apart, share and light were each thinned by such a node, and a share under nought was
			// left out where the mirror's counted it: a uniform wall through six layers read 0.562 of itself, O7.)
			float b_share = record < 0.5 ? dot(b.bshare0, wp) : dot(b.bshare1, wp);
			vec4 pw = vec4(max(wp.x, 0.0), max(wp.y, 0.0), max(wp.z, 0.0), max(wp.w, 0.0));
			float s_pos = record < 0.5 ? dot(b.bshare0, pw) : dot(b.bshare1, pw);
			if (!(s_pos > 1.0e-12)) {
				pw = vec4(abs(wp.x), abs(wp.y), abs(wp.z), abs(wp.w));
				s_pos = record < 0.5 ? dot(b.bshare0, pw) : dot(b.bshare1, pw);
			}
			if (b_share != 0.0 && s_pos > 1.0e-12) {
				float per = 1.0 / s_pos;
				vec4 geo = record < 0.5 ? vec4(b_share, clamp(dot(b.bpass0, pw) * per, 0.0, 1.0), sqrt(max(dot(b.bchord0, pw) * per, 0.0)), max(dot(b.bbeyond0, pw) * per, 0.0))
										: vec4(b_share, clamp(dot(b.bpass1, pw) * per, 0.0, 1.0), sqrt(max(dot(b.bchord1, pw) * per, 0.0)), max(dot(b.bbeyond1, pw) * per, 0.0));
				float own = clamp((record < 0.5 ? dot(b.bown0, pw) : dot(b.bown1, pw)) * per, 0.0, 1.0);
				// (Stage 281) the body it met next past its own, as geometry where its nodes have it: its slot, and where it met
				// it, what its glass took in and the nodes' share of it (their share of the branch's: `per`)
				vec4 next = vec4(-1.0, 0.0, 1.0, 0.0);
				vec4 next_at = vec4(0.0);
				float has = b.nat.z > 0.5 && abs(b.nat.w - record) < 0.5 ? dot(b.nhas, pw) : 0.0;
				if (has > 1.0e-12) {
					int id = int(b.nat.z);
					int kind = id / 257;
					next = vec4(float(id - 257 * kind - 1), float(kind), clamp(dot(b.npass, pw) / has, 0.0, 1.0), sqrt(max(dot(b.nchord, pw) / has, 0.0)));
					next_at = vec4(b.nat.x, b.nat.y, clamp(dot(b.nabs, pw) / has, 0.0, 1.0), clamp(has * per, 0.0, 1.0));
				}
				m_lit = m_lit + branch_light(body, geo, record < 0.5 ? b.bat0 : b.bat1, own, next, next_at, nm, room);
			}
			float m_kept = clamp(m_raw, 0.0, 1.0 - pass - absorbed);
			mirror = vec2(m_kept, m_raw > 1.0e-12 ? m_lit * m_kept / m_raw : 0.0);
			depth_cm = sqrt(max(record < 0.5 ? dot(b.chord0, wp) : dot(b.chord1, wp), 0.0));
			// (Stage 382) its gas along its middle ray's way at the nodes (ray_shade's), a node's that has none the layer's
			vec4 gas = record < 0.5 ? b.gas0 : b.gas1;
			if (gas.x >= 0.0 || gas.y >= 0.0 || gas.z >= 0.0 || gas.w >= 0.0) {
				vec4 own = vec4(l.gas_cm);
				l.gas_cm = max(dot(vec4(gas.x >= 0.0 ? gas.x : own.x, gas.y >= 0.0 ? gas.y : own.y, gas.z >= 0.0 ? gas.z : own.z, gas.w >= 0.0 ? gas.w : own.w), wp), 0.0);
			}
		}
		if (abs(met.y - FACE_MET) < 0.01) {
			// (Stage 584) a crystal's face: its mirror's share (up to what the crystal covers) and its light, at the nodes
			float f_raw = dot(b.fshare, wp);
			float f_kept = clamp(f_raw, 0.0, l.solid);
			mirror = vec2(f_kept, f_raw > 1.0e-12 ? max(dot(b.flit, wp), 0.0) * f_kept / f_raw : 0.0);
		}
		vec2 seen_at = bubble_place(body, vec2(met.z, met.w)); // (Stage 233)
		// (Stage 287: its bubbles asked only of a body that has them; its place's part of all this found once, beam_spots)
		if (record > -0.5) {
			l.haze = spot_haze(spot, body, depth_cm, seen_at.x, seen_at.y);
		} else if (spot.haze >= 2) {
			l.haze = haze_seen(l, seen_at.x, seen_at.y); // (Stage 233: as drawn)
		}
		float glow = glow_of(body, start, vec2(met.z, met.w), 1.0e-3, 1.0e-3, nm, l.solid);
		float colour = row_at(start + ROW, nm);
		float scatter = spot.haze >= 2 ? mix(colour, row_at(start + BUBBLE_ROW * ROW, nm), white_at(body, seen_at.x, seen_at.y, depth_cm)) : colour;
		// (Stage 941) read in the order body_does's arguments were before Stage 648 (what its glass takes, then its liquid):
		// read first, a body's depth was held through more of the pass
		float glass_row = row_at(start + 2 * ROW, nm);
		if (record > -0.5) {
			vec2 kept_glass = glass_kept(pass, absorbed, glass_row, max(record < 0.5 ? dot(b.glass0, wp) : dot(b.glass1, wp), 0.0)); // (Stage 1429)
			pass = kept_glass.x;
			absorbed = kept_glass.y;
		}
		float per_cm = liquid_read(spot.wet, body, nm);
		float depth = per_cm * depth_cm + gas_depth(l, start, nm);
		if (record < -0.5 && flame_parted(l)) {
			vec2 f = flame_parts(l, glow, per_cm, nm); // (Stage 648)
			glow = f.x;
			depth = f.y;
		}
		vec2 does = body_does(l, colour, scatter, glow, glass_row, depth, pass, absorbed, room, mirror, heat_read(spot.warm, nm));
		sum = sum + a * does.y;
		a = a * does.x;
	}
	return vec2(a, sum);
}

// The wall's radiance over a box of it (pixels), where the wall is one there (Stage 33): one cell of its table
// across, on rows that are alike in that cell. -1 where it is not, or the box is eight rows tall or more.
float wall_one(float x_lo, float x_hi, float y_lo, float y_hi) {
	if (band_range == 1) {
		return 1.0;
	}
	if (!(y_hi - y_lo < 7.0) || x_lo >= 0.5 * FACE_X) {
		return -1.0; // (or landing nowhere; or on a face of the room, Stage 78: read as it is ruled)
	}
	int first = int(floor(y_lo));
	int last = int(floor(y_hi));
	int profile = beam_profile(y_lo);
	WallAt w = wall_at(profile, x_lo);
	if (!(x_hi < w.right)) {
		return -1.0;
	}
	int m = int(wall_of(0).x);
	for (int r = 1; r < 8; r++) {
		if (first + r > last) {
			break;
		}
		int other = beam_profile(float(first + r) + 0.5);
		if (other != profile && wall_of(WALL_BREAK_BASE + m + other * (m + 1) + w.cell).x != w.radiance) {
			return -1.0;
		}
	}
	return w.radiance;
}

// The wall over a beam's footprint as a step of a band is crossed: its corners land at xa (the step's
// beginning) and xb (its end), its top at `top` and its bottom at `bottom` (rows of the wall); `taper`: 1 where
// the piece narrows to a point at its bottom, -1 at its top, 0 where it does not (a quad). Row by row of
// the wall it crosses, each by its share of the footprint's height, the sweep across read exactly.
float beam_wall(float top, float bottom, vec4 xa, vec4 xb, float taper) {
	float lo = min(top, bottom);
	float hi = max(top, bottom);
	// (Stage 435) a footprint with no height is read at its one row by the same call as each row of one with height:
	// swept_wall written out once where this is inlined, not twice
	bool line = hi - lo < 1.0e-6;
	int first = int(floor(lo));
	int rows = int(floor(hi)) - first + 1;
	bool whole = rows <= 8;
	int n = line ? 1 : (whole ? rows : 8);
	float sum = 0.0;
	for (int i = 0; i < 8; i++) {
		if (i >= n) {
			break;
		}
		float ya = whole ? max(lo, float(first + i)) : mix(lo, hi, float(i) / 8.0);
		float yb = whole ? min(hi, float(first + i + 1)) : mix(lo, hi, float(i + 1) / 8.0);
		if (!line && !(yb > ya)) {
			continue;
		}
		float ym = 0.5 * (ya + yb);
		float f = line ? 0.5 : (ym - top) / (bottom - top);
		// (a piece that narrows to a point is a triangle of the pixel: its rows weigh by their width there,
		// which falls straight to nothing at the point. Stage 35: each row weighed alike, a thin line under the
		// point's end of a piece was counted for more than its share of the pixel, and a pixel's mean was not its
		// rays' mean by a part in fifteen of such a line.)
		float weight = taper > 0.5 ? 2.0 * (1.0 - f) : (taper < -0.5 ? 2.0 * f : 1.0);
		int piece = line ? beam_profile(top) : (lo >= 0.5 * FACE_Y ? face_profile(ya, yb) : beam_profile(ym)); // (a face's: the piece's own lines across, Stage 78)
		float wall = swept_wall(piece, line ? 0.5 * (xa.x + xa.z) : mix(xa.x, xa.z, f), line ? 0.5 * (xa.y + xa.w) : mix(xa.y, xa.w, f),
				line ? 0.5 * (xb.x + xb.z) : mix(xb.x, xb.z, f), line ? 0.5 * (xb.y + xb.w) : mix(xb.y, xb.w, f));
		if (line) {
			return wall;
		}
		sum = sum + (yb - ya) * weight * wall;
	}
	return sum / (hi - lo);
}

// the four nodes' weights at g of the way through their stretch, straight from each node to the next
vec4 between_weights(float g) {
	float s = clamp(3.0 * g, 0.0, 3.0);
	return vec4(max(1.0 - s, 0.0), max(1.0 - abs(s - 1.0), 0.0), max(1.0 - abs(s - 2.0), 0.0), max(s - 2.0, 0.0));
}

// The wall over a beam's whole footprint as a step of a band is crossed (wa, wb: the nodes' weights at the
// step's two ends; wp: at its point). A part's footprint is not its four corners' alone: its middle ray lands
// where it lands, off the mean of theirs where the glass magnifies unevenly. So the footprint is the four
// triangles from its edges to its middle ray, each a quarter of the part (the two beside it cut at the
// middle's own height, into pieces by their share of the edge): straight from each ray to the next, through
// all five.
// (Stage 33) A pixel shows its fixed estimate and the mean of what its batches found beyond it, so it comes to
// the batches' own mean whatever the fixed estimate is: the estimate need only be near, and cheap. It reads the
// footprint as its corners' quad, one piece; the batches read it through all five rays, six pieces. (Measured:
// with every ray traced, the footprint's pieces were all that kept a pour from the display's rate.)
OPTICS_THREAD bool fan_quad = false;

float beam_fan(Beam b, vec4 wa, vec4 wb, vec4 wp) {
	if (lean_pass) {
		lean_missed = lean_missed || !lean_blind;
		return 0.0;
	}
	float ac = dot(b.cx, wa);
	float bc = dot(b.cx, wb);
	float yc = dot(b.cy, wp);
	// (Stage 435) every piece read by one call of beam_wall, in a loop (eight calls before: beam_wall, and the two of
	// swept_wall in it, written out eight times where this is inlined); each piece's reading kept, summed as before
	int pieces = 1;
	float a0 = 0.0, a1 = 0.0, a2 = 0.0, a3 = 0.0, b0 = 0.0, b1 = 0.0, b2 = 0.0, b3 = 0.0;
	float y0 = 0.0, y1 = 0.0, y2 = 0.0, y3 = 0.0;
	if (b.form != 2) {
		a0 = dot(b.x0, wa);
		a1 = dot(b.x1, wa);
		b0 = dot(b.x0, wb);
		b1 = dot(b.x1, wb);
		y0 = dot(b.y0, wp);
		y1 = dot(b.y1, wp);
		a2 = dot(b.x2, wa);
		a3 = dot(b.x3, wa);
		b2 = dot(b.x2, wb);
		b3 = dot(b.x3, wb);
		y2 = dot(b.y2, wp);
		y3 = dot(b.y3, wp);
		// where the wall is one under the whole of the step's footprint, it is that (Stage 33: most steps of most
		// beams, even of those that cross an edge of the wall's drawing somewhere in the spectrum)
		float one = wall_one(min(min(min(a0, a1), min(a2, a3)), min(min(b0, b1), min(min(b2, b3), min(ac, bc)))) - 1.0e-3, max(max(max(a0, a1), max(a2, a3)), max(max(b0, b1), max(max(b2, b3), max(ac, bc)))) + 1.0e-3,
				min(min(y0, y1), min(min(y2, y3), yc)) - 1.0e-3, max(max(y0, y1), max(max(y2, y3), yc)) + 1.0e-3);
		if (one >= 0.0) {
			return one;
		}
		// the fixed estimate's footprint (Stage 33): its four corners' alone, from its top edge to its bottom
		// one. (Stage 35: a beam whose middle ray lands near the mean of its corners' was read so in its batches
		// too; near is not at, and a thin line's light through two vessels was 1 to 6% out, where O8 asks 1.)
		// Else above the middle and below it; to its left, from the left edge to the middle, above the middle's
		// height and below; and to its right.
		pieces = fan_quad ? 1 : 6;
	}
	float fl = abs(y2 - y0) > 1.0e-9 ? clamp((yc - y0) / (y2 - y0), 0.0, 1.0) : 0.5;
	float yl = mix(y0, y2, fl);
	float al = mix(a0, a2, fl);
	float bl = mix(b0, b2, fl);
	float fr = abs(y3 - y1) > 1.0e-9 ? clamp((yc - y1) / (y3 - y1), 0.0, 1.0) : 0.5;
	float yr = mix(y1, y3, fr);
	float ar = mix(a1, a3, fr);
	float br = mix(b1, b3, fr);
	float read[6];
	for (int k = 0; k < 6; k++) {
		if (k >= pieces) {
			break;
		}
		float top = yc, bottom = yc, taper = 0.0;
		vec4 xa = vec4(ac), xb = vec4(bc);
		if (b.form == 2) {
		} else if (pieces == 1) {
			top = 0.5 * (y0 + y1); bottom = 0.5 * (y2 + y3); xa = vec4(a0, a1, a2, a3); xb = vec4(b0, b1, b2, b3);
		} else if (k == 0) {
			top = 0.5 * (y0 + y1); xa = vec4(a0, a1, ac, ac); xb = vec4(b0, b1, bc, bc); taper = 1.0;
		} else if (k == 1) {
			bottom = 0.5 * (y2 + y3); xa = vec4(ac, ac, a2, a3); xb = vec4(bc, bc, b2, b3); taper = -1.0;
		} else if (k == 2) {
			top = y0; bottom = yl; xa = vec4(a0, a0, al, ac); xb = vec4(b0, b0, bl, bc); taper = -1.0;
		} else if (k == 3) {
			top = yl; bottom = y2; xa = vec4(al, ac, a2, a2); xb = vec4(bl, bc, b2, b2); taper = 1.0;
		} else if (k == 4) {
			top = y1; bottom = yr; xa = vec4(a1, a1, ac, ar); xb = vec4(b1, b1, bc, br); taper = -1.0;
		} else {
			top = yr; bottom = y3; xa = vec4(ac, ar, a3, a3); xb = vec4(bc, br, b3, b3); taper = 1.0;
		}
		read[k] = beam_wall(top, bottom, xa, xb, taper);
	}
	if (pieces == 1) {
		return read[0];
	}
	float wall = 0.25 * (read[0] + read[1]);
	wall = wall + 0.25 * (fl * read[2] + (1.0 - fl) * read[3]);
	return wall + 0.25 * (fr * read[4] + (1.0 - fr) * read[5]);
}

// (lo, hi) widened to hold the four of v
vec2 reach_of(vec2 a, vec4 v) {
	return vec2(min(a.x, min(min(v.x, v.y), min(v.z, v.w))), max(a.y, max(max(v.x, v.y), max(v.z, v.w))));
}

// The wall's radiance under a beam's whole footprint, where the wall is one there at every wavelength of the
// beam's stretch (Stage 33); -1 where it is not. Most of a wall is plain, and there the footprint's integral
// (beam_fan: six pieces, each row by row, at every step of every band) is that radiance, whatever the sweep:
// the beam's rays all land in one cell of the wall's table, on rows that are alike there. The footprint between
// the nodes is a cubic through them, which passes up to a third of their range beyond them.
float beam_flat(Beam b) {
	vec2 xs = reach_of(vec2(1.0e30, -1.0e30), b.cx);
	vec2 ys = reach_of(vec2(1.0e30, -1.0e30), b.cy);
	if (b.form != 2) {
		xs = reach_of(reach_of(reach_of(reach_of(xs, b.x0), b.x1), b.x2), b.x3);
		ys = reach_of(reach_of(reach_of(reach_of(ys, b.y0), b.y1), b.y2), b.y3);
	}
	float beyond_x = 0.32 * (xs.y - xs.x) + 1.0e-3;
	float beyond_y = 0.32 * (ys.y - ys.x) + 1.0e-3;
	return wall_one(xs.x - beyond_x, xs.y + beyond_x, ys.x - beyond_y, ys.y + beyond_y);
}

// ---- the wall under a kept beam (GAME_SPEC §12.3, Stage 201)
//
// A beam's fixed estimate reads the wall under its footprint at every step of every band (beam_fan), and where the
// wall is not one there that is most of what a re-colouring costs (measured on the GPU, Le Chatelier's bath seen
// close: 25 ms of 52). It is the beam's geometry, the band's place and the wall's table, never a colour. So a kept
// beam keeps it: its first fixed estimate writes each step's wall into the beam's record, in the order they are
// read, KEPT_WALLS vec4s of them (the rest found as ever), and a later one reads them back. Which steps there are
// follows the bands' edges (the light's energy table and the pixel's cuts) and the wall's table: their signature
// (wall_signature) heads the walls, and walls kept for another are written again, not read. What a re-colouring
// reads is what it would have found: the same arithmetic, stored (O35).
const int KEPT_WALLS = 16; // vec4s of a beam's walls, four a vec4 (measured: 64 hold 99.7% of the bath's reads)
OPTICS_THREAD int walls_head = -1; // where the walls' head is in the pixel's record (-1: the beam has none)
OPTICS_THREAD bool wall_writing = false; // written as they are found (else read)
OPTICS_THREAD int wall_count = 0; // how many the record holds
OPTICS_THREAD int wall_index = 0; // the next step's
OPTICS_THREAD vec4 wall_four = vec4(0.0); // (the four of a vec4 being written)
OPTICS_THREAD bool walls_kept = true; // (false: every wall found, none read; for holding the two to each other)
OPTICS_THREAD int walls_read = 0; // (how many were read back: O35's)

// the wall under a step's footprint, read from the beam's record where it is kept there
float wall_step(Beam b, vec4 wa, vec4 wb, vec4 wp) {
	int i = wall_index;
	wall_index = i + 1;
	if (walls_head >= 0 && !wall_writing && i < wall_count) {
		walls_read = walls_read + 1;
		return kept_vec(walls_head + 1 + i / 4)[i % 4];
	}
#ifdef OPTICS_WALL_HOOK
	if (fan_quad && !lean_pass) {
		OPTICS_WALL_HOOK(); // (a fixed estimate's)
	}
#endif
	float wall = beam_fan(b, wa, wb, wp);
	if (walls_head >= 0 && wall_writing && i < 4 * KEPT_WALLS) {
		wall_four[i % 4] = wall;
		if (i % 4 == 3) {
			kept_put(walls_head + 1 + i / 4, wall_four);
		}
		wall_count = i + 1;
	}
	return wall;
}

// what the steps a fixed estimate reads follow beyond the beam: where its bands' edges are (the light's energy table,
// the pixel's cuts, the range) and the wall's table (its tag)
vec2 wall_signature(Cuts cuts) {
	float a = float(cuts.count) + 0.37 * float(band_range);
	float c = wall_vec(0).z;
	for (int j = 0; j < MAX_CUTS; j++) {
		if (j >= cuts.count) {
			break;
		}
		float w = 1.0 + 0.6180339887 * float(j);
		a = a + w * cuts.u[j];
		c = c + w * share(cuts.u[j]).x;
	}
	for (int k = 1; k < PROXY_POINTS; k++) {
		c = c + (1.0 + 0.41 * float(k)) * share(float(k) / float(PROXY_POINTS)).x;
	}
	return vec2(a, c);
}

// a beam's fixed estimate begins: its walls (its record's at `head`, or -1) read where they were kept for these steps,
// else written
void walls_begin(int head, vec2 signature) {
	walls_head = walls_kept ? head : -1;
	wall_index = 0;
	wall_count = 0;
	wall_writing = true;
	if (walls_head >= 0) {
		vec4 kept = kept_vec(walls_head);
		if (kept.x == signature.x && kept.y == signature.y && kept.z >= 0.0) {
			wall_writing = false;
			wall_count = int(kept.z);
		}
	}
}

// and ends: what was written is headed by its signature
void walls_end(vec2 signature) {
	if (walls_head >= 0 && wall_writing) {
		if (wall_count % 4 != 0) {
			kept_put(walls_head + 1 + (wall_count - 1) / 4, wall_four);
		}
		kept_put(walls_head, vec4(signature.x, signature.y, float(wall_count), 0.0));
	}
	walls_head = -1;
}

// A band of the light through a beam, from nm0 to nm1, its point t of the way through (`nm_point`, if it is
// read in one step): swept in straight steps, as many as keep the sweep within its tolerance of the
// cubic's landing, each weighed by its share of the band's energy.
// (Stage 287) What a beam's band read of its layers at its point, where it was read in one step (the point's wavelength,
// a, b; w: whether): its correction, which follows it, asks the beam the same at the same point (beam_correction_by).
// Not kept while a pixel's bubbly body is being noted (tap_on): there each asking is counted.
OPTICS_THREAD vec4 band_said = vec4(0.0);

float beam_band_by(Beam b, Spots sp, bool found, float even, float g_lo, float g_hi, float nm0, float nm1, float t, float nm_point, float nm_share) {
	float span = max(g_hi - g_lo, 1.0e-9);
	bool one_way = beam_nodes_one_way(b);
	int steps = nm1 != nm0 && one_way ? map_steps(b.bend, abs(nm1 - nm0)) : 1; // (a band of nodes that part is read at its point's node)
	float total = 0.0;
	float weights = 0.0;
	float begin = nm0;
	float u_begin = steps > 1 ? share_of(nm0) : 0.0;
	for (int s = 1; s <= 16; s++) {
		if (s > steps) {
			break;
		}
		float end = mix(nm0, nm1, float(s) / float(steps));
		float nm = steps > 1 ? mix(begin, end, t) : nm_point;
#ifdef OPTICS_COUNT_ASKED
		count_steps = count_steps + 1;
#endif
		float u_end = steps > 1 ? share_of(end) : 1.0;
		float weight = max(u_end - u_begin, 0.0);
		vec4 wp = beam_weights(b, (map_place(nm) - g_lo) / span);
		vec4 wa = wp;
		vec4 wb = wp;
		if (one_way) {
			wa = thirds_weights((map_place(begin) - g_lo) / span);
			wb = thirds_weights((map_place(end) - g_lo) / span);
		} else if (beam_sweeps(b, (map_place(begin) - g_lo) / span, (map_place(end) - g_lo) / span)) {
			wa = beam_weights(b, (map_place(begin) - g_lo) / span);
			wb = beam_weights(b, (map_place(end) - g_lo) / span);
		}
		float wall = even;
		if (even < 0.0) {
			wall = wall_step(b, wa, wb, wp); // (Stage 201: kept with the beam, where it is)
		}
		vec2 ab = beam_shade(b, sp, found, wp, nm);
		band_said = steps == 1 && !tap_on ? vec4(nm, ab.x, ab.y, 1.0) : vec4(0.0);
		total = total + weight * (ab.x * wall + ab.y);
		weights = weights + weight;
		begin = end;
		u_begin = u_end;
	}
	// Its share of its part, over the band: at the band's own place (`nm_share`: the same for every beam that
	// reads a part of the band, whatever its steps and however little of the band is its), straight from node
	// to node. So the two sides of a cut make the whole in every band, and neither is ever less than nothing.
	float part = dot(b.share, between_weights((map_place(nm_share) - g_lo) / span));
	return weights > 0.0 ? part * total / weights : 0.0;
}

// what the bodies a traced ray met do to the wall's light at nm: a times it plus b (x, y)
// What one body a ray met does to the light from behind it (body_does), as the ray met it: `slot` (met_put's: the body,
// how, its pass and chord), where, what its glass took in, and its mirror (share, light times share). (Stage 169: one
// place for ray_shade and a later branch's own body)
vec2 slot_does(vec4 slot, vec2 where, float absorbed, vec2 mirror, float nm, float room, float gas, float glass) {
	int body = int(slot.x);
	bool bent = slot.y > 0.5;
	Layer l = layer_at(body, where, 1.0e-3, 1.0e-3);
	vec2 seen_at = bubble_place(body, where); // (Stage 233)
	if (bent) {
		l.haze = haze_along(body, slot.w, seen_at.x, seen_at.y, held_at(HEADER_VECS + body * BODY_VECS, seen_at.y));
		if (gas >= 0.0) {
			l.gas_cm = gas; // (Stage 382: a member's gas along its traced way, not its layer's where the complex was met)
		}
		if (lies_in(body)) {
			l.solid = slot.y > 2.5 ? 1.0 : 0.0;
		}
	} else {
		l.haze = haze_seen(l, seen_at.x, seen_at.y); // (Stage 233: as drawn)
		l.solid = l.solid * (1.0 + min(slot.y, 0.0)); // (Stage 683)
	}
	int start = sediment_set(body, bent ? slot.y : (l.solid > 0.0 ? 3.0 : 1.0)) * ROWS_PER_SET * ROW; // (Stage 476: where it ended in its sediment, its stratum's; Stage 487: none of it, what it holds up's)
	float glow = glow_of(body, start, where, 1.0e-3, 1.0e-3, nm, l.solid);
	// (Stage 941) read in the order body_does's arguments were before Stage 648 (its colour, its haze's, what its glass takes,
	// then its liquid): its liquid read first, a body's depth was held through haze_colour
	float colour = row_at(start + ROW, nm);
	float scatter = haze_colour(body, start, seen_at.x, seen_at.y, bent ? slot.w : l.depth_cm, nm);
	float glass_row = row_at(start + 2 * ROW, nm);
	float per_cm = liquid_at(body, start, nm, where);
	float depth = per_cm * (bent ? slot.w : l.depth_cm + l.glowing) + gas_depth(l, start, nm);
	if (!bent && flame_parted(l)) {
		vec2 f = flame_parts(l, glow, per_cm, nm); // (Stage 648)
		glow = f.x;
		depth = f.y;
	}
	vec2 kept_glass = bent ? glass_kept(slot.z, absorbed, glass_row, glass) : vec2(1.0, 0.0); // (Stage 1429)
	return body_does(l, colour, scatter, glow, glass_row, depth, kept_glass.x, kept_glass.y, room, mirror, heat_of(body, start, where, nm)); // (Stage 584: a flat thing's mirror, a crystal's face's, too)
}

// (Stage 169) What a later branch brings to the body whose surface turned it, coloured now: by its share, that body's doing
// on what comes from beyond it (where the branch met it first: `own`), else what comes from beyond alone. `body` is that
// body; geo, at and own as RayMet's bgeo, bat and bown. (Stage 281) A beam's: what comes from beyond is the body it met
// next past its own (`next`, a slot; `next_at`: where, what its glass took in, and how much of the branch has it) doing
// its part on the light from beyond that (geo's w); none (a correction's, read at once): geo's w is all of it. The two
// bodies through one call (the GPU's compiler writes a call out where it is made).
float branch_light(int body, vec4 geo, vec4 at, float own, vec4 next, vec4 next_at, float nm, float room) {
	if (geo.x == 0.0) {
		return 0.0; // (a beam's share read between its nodes may be a little under nought: its light is linear in it)
	}
	float light = geo.w;
	for (int i = 0; i < 2; i++) {
		float weight = i == 0 ? (next.x > -0.5 ? next_at.w : 0.0) : own;
		if (weight > 0.0) {
			vec4 slot = i == 0 ? next : vec4(float(body), at.w, geo.y, geo.z);
			vec2 does = slot_does(slot, i == 0 ? vec2(next_at.x, next_at.y) : vec2(at.x, at.y), i == 0 ? next_at.z : at.z, vec2(0.0, 0.0), nm, room, -1.0, 0.0);
			light = mix(light, does.y + does.x * light, weight);
		}
	}
	return geo.x * light;
}

// What a ray brings at one wavelength, from its slot `from` on: what passes all it met (x), and what they put in (y).
// (Stage 169) Its later branch is coloured here, at the slot whose body turned it.
// (Stage 281) what the bodies from `from` on do to the light behind them (.xy: what passes, what they put in), and the
// same from the one after it on (.zw): one walk gives both (the GPU's compiler writes it out where it is called)
vec4 ray_shade_split(RayMet m, float nm, int from) {
	float room = room_front();
	vec4 acc = vec4(1.0, 0.0, 1.0, 0.0);
	for (int k = 0; k < 4; k++) {
		if (k >= m.count) {
			break;
		}
		if (k < from) {
			continue;
		}
		vec4 slot = met_slot(m, k);
		float branch = k == m.bslot ? branch_light(int(slot.x), m.bgeo, m.bat, m.bown, vec4(-1.0, 0.0, 1.0, 0.0), vec4(0.0), nm, room) : 0.0;
		vec2 does = slot_does(slot, met_where(m, k), m.absorb[k], vec2(m.mshare[k], m.mlit[k] + branch), nm, room, m.gas[k], m.glass[k]);
		acc.y = acc.y + acc.x * does.y;
		acc.x = acc.x * does.x;
		if (k > from) {
			acc.w = acc.w + acc.z * does.y;
			acc.z = acc.z * does.x;
		}
	}
	return acc;
}
vec2 ray_shade_from(RayMet m, float nm, int from) {
	vec4 split = ray_shade_split(m, nm, from);
	return vec2(split.x, split.y);
}

vec2 ray_shade(RayMet m, float nm) {
	return ray_shade_from(m, nm, 0);
}

// where the beam itself puts the ray from the place s of its part (0 to 1 across and down), by the nodes'
// weights w: straight from its middle ray to its edges, as its footprint is read (beam_fan)
vec2 beam_at(Beam b, vec2 s, vec4 w) {
	vec2 c = vec2(dot(b.cx, w), dot(b.cy, w));
	if (b.form == 2) {
		return c;
	}
	float u = s.x - 0.5;
	float v = s.y - 0.5;
	bool upright = abs(v) >= abs(u); // in the triangle above the middle, or below it; else beside it
	float outward = 2.0 * max(abs(u), abs(v)); // 0 at the middle, 1 on the edge
	if (outward < 1.0e-9) {
		return c;
	}
	float along_edge = upright ? (u + abs(v)) / (2.0 * abs(v)) : (v + abs(u)) / (2.0 * abs(u));
	vec2 e0 = upright ? (v < 0.0 ? vec2(dot(b.x0, w), dot(b.y0, w)) : vec2(dot(b.x2, w), dot(b.y2, w))) : (u < 0.0 ? vec2(dot(b.x0, w), dot(b.y0, w)) : vec2(dot(b.x1, w), dot(b.y1, w)));
	vec2 e1 = upright ? (v < 0.0 ? vec2(dot(b.x1, w), dot(b.y1, w)) : vec2(dot(b.x3, w), dot(b.y3, w))) : (u < 0.0 ? vec2(dot(b.x2, w), dot(b.y2, w)) : vec2(dot(b.x3, w), dot(b.y3, w)));
	return vec2(mix(c.x, mix(e0.x, e1.x, along_edge), outward), mix(c.y, mix(e0.y, e1.y, along_edge), outward));
}

// the wall at a place
float wall_point(vec2 at) {
	return wall_span(beam_profile(at.y), at.x, at.x);
}

// One place's correction to the beam, over a band from nm0 to nm1 (its point nm): what a ray traced from the
// place s of the pixel brings, less what the beam itself says of that place. One ray, at the band's point
// (Stage 33; two were traced, at the band's ends). Where it goes the beam's way, the wall is read along a
// line, as the beam's own is: the line the beam's landing sweeps along the band at that place, carried to where
// the ray lands. So a ray that just misses a bright line where the beam's just hits it is a small difference,
// not all of the line's light or none of it (the same mean, and far less to average away). Where it goes
// another way, the wall is read where it lands: the band's point moves through the band with the frames, so
// the mean over them is the band's.
float beam_correction_by(Beam b, Spots sp, bool found, Path q, vec2 s, float nm0, float nm1, float nm, float g_lo, float g_hi) {
	if (lean_pass) {
		lean_missed = true;
		return 0.0;
	}
	float half_size = 0.5 * q.size;
	int way = ray_way;
	if (b.ways == 1) {
		// the beam's middle ray met no grating: this ray may (a pixel on a grating's edge), and then goes one of
		// its ways, drawn by their shares (the mean over the frames is the sum of them)
		float draw = fract(s.x * 37.0 + s.y * 91.0);
		ray_way = draw < 0.5261408 ? 0 : (draw < 0.7393774 ? 1 : (draw < 0.9526140 ? 2 : (draw < 0.9763070 ? 3 : 4)));
	}
	vec2 p = vec2(q.x - half_size + s.x * q.size, q.y - half_size + s.y * q.size);
	// (Stage 133) its later branch drawn by share, from its place and wavelength
	ray_draw = fract(0.7548776662466927 * s.x + 0.5698402909980532 * s.y + 0.0137 * nm);
	RayMet m = ray_met(p, nm, true);
	ray_draw = -1.0;
	ray_way = way;
	correction_span = span_union(correction_span, m.span);
	vec2 traced = ray_shade(m, nm);
	float span = max(g_hi - g_lo, 1.0e-9);
	bool one_way = beam_nodes_one_way(b);
	vec4 wm = beam_weights(b, (map_place(nm) - g_lo) / span);
	// (Stage 287: as its band read it just now, where it did, one step at this point; else read here)
	vec2 said = band_said.w > 0.5 && band_said.x == nm ? vec2(band_said.y, band_said.z) : beam_shade(b, sp, found, wm, nm);
	band_said = vec4(0.0);
	// (what the beam says of this place is what its band read: the band's sweep where its nodes go one way,
	// the point's own node where they part)
	bool sweeps = !one_way && beam_sweeps(b, (map_place(nm0) - g_lo) / span, (map_place(nm1) - g_lo) / span);
	vec2 at0 = beam_at(b, s, one_way ? thirds_weights((map_place(nm0) - g_lo) / span) : (sweeps ? beam_weights(b, (map_place(nm0) - g_lo) / span) : wm));
	vec2 at1 = beam_at(b, s, one_way ? thirds_weights((map_place(nm1) - g_lo) / span) : (sweeps ? beam_weights(b, (map_place(nm1) - g_lo) / span) : wm));
	float wall_said = wall_span(beam_profile(0.5 * (at0.y + at1.y)), at0.x, at1.x);
	float wall_traced = 0.0;
	if (one_way && m.route == b.c0) {
		vec2 at = beam_at(b, s, wm);
		wall_traced = wall_span(beam_profile(m.y + 0.5 * (at0.y + at1.y) - at.y), m.x + at0.x - at.x, m.x + at1.x - at.x);
	} else {
		wall_traced = wall_point(vec2(m.x, m.y));
	}
	return traced.x * wall_traced + traced.y - (said.x * wall_said + said.y);
}

// (Stage 287) One band of a beam, and one place's correction to it, read alone (a part read apart, by the pass that
// takes it; one wavelength): each layer's place found as it is read.
float beam_band(Beam b, float even, float g_lo, float g_hi, float nm0, float nm1, float t, float nm_point, float nm_share) {
	return beam_band_by(b, spots_none(), false, even, g_lo, g_hi, nm0, nm1, t, nm_point, nm_share);
}

float beam_correction(Beam b, Path q, vec2 s, float nm0, float nm1, float nm, float g_lo, float g_hi) {
	return beam_correction_by(b, spots_none(), false, q, s, nm0, nm1, nm, g_lo, g_hi);
}

// The bands a beam is read for, as batch() lays them out: n equal shares of the light's energy from u_first
// to u_last, each cut at the pixel's cuts, its point `offset` of the way through; of each, the part within
// the beam's own stretch of the spectrum (places v_lo to v_hi). Each band's exact colour times what gets
// through (X, Y, Z); or, `single`, each part by its share of the whole (x); or one wavelength alone.
vec3 beam_read(Beam b, float g_lo, float g_hi, float v_lo, float v_hi, int n, float offset, Cuts cuts, float u_first, float u_last, bool single, float one_nm, Path q, int rays) {
#if defined(OPTICS_SECOND_COLOUR) && OPTICS_SECOND_COLOUR == 2
	if (force_body >= 0) {
		return vec3(0.0); // (Stage 610: LAB_SECOND_COLOUR=2, for timing alone: the second colour's walk without its bands' light)
	}
#endif
	if (one_nm > 0.0) {
		float g = map_place(one_nm);
		bool mine = g >= v_lo && (g < v_hi || v_hi >= 1.0);
		return mine ? vec3(beam_band(b, beam_flat(b), g_lo, g_hi, one_nm, one_nm, 0.0, one_nm, one_nm), 0.0, 0.0) : vec3(0.0);
	}
	// (Stage 287) its layers' places, found once for all its bands: at the first band it reads here (a band put apart
	// is read by the pass that takes it, which finds them for itself)
	Spots sp = spots_none();
	bool spotted = false;
	float s_lo = v_lo <= 0.0 ? 0.0 : share_of(place_nm(v_lo));
	float s_hi = v_hi >= 1.0 ? 1.0 : share_of(place_nm(v_hi));
	vec3 sum = vec3(0.0);
	float lo = u_first;
	int j = 0;
	// (a beam whose rays part, a rim's or a surface's, has a ray for every band: there the corrections are the
	// picture, and fewer of them is grain that takes longer to fade; measured, 0.75% of pixel-frames visibly
	// wrong against 0.07%)
	int stride = b.form == 2 ? 1 : CORRECTION_STRIDE;
	int turned = int(fract(offset * 89.0 + 0.3) * float(stride)); // which bands have a ray, this frame
	float even = beam_flat(b); // the wall under its footprint, where it is one (`flat` is a word of GLSL's)
	for (int k = 0; k < 4096; k++) {
		if (k >= n) {
			break;
		}
		float band_hi = mix(u_first, u_last, float(k + 1) / float(n));
		for (int r = 0; r <= MAX_CUTS; r++) {
			for (int c = 0; c < MAX_CUTS; c++) {
				if (j >= cuts.count || cuts.u[j] > lo) {
					break;
				}
				j = j + 1;
			}
			float hi = j < cuts.count && cuts.u[j] < band_hi ? cuts.u[j] : band_hi;
			float from = max(lo, s_lo);
			float to = min(hi, s_hi);
			if (to > from) {
#ifdef OPTICS_COUNT_ASKED
				count_parts = count_parts + 1;
#endif
				vec4 a = share(from);
				vec4 c = share(to);
				float nm_point = share(mix(from, to, straight_point(a.x, c.x, offset))).x + 380.0;
#ifdef OPTICS_CORRECTIONS_APART
				// (Stage 221) a part of a kept beam's band read apart: its light (and its correction's, if it has one: the
				// same place and turn as below) added to the pixel's estimate there, by the weight it has here (its
				// band's colour, its reading's share). A pixel's parts were its lane's, one after another.
				bool correcting = rays > 0 && (k + turned) % stride == 0;
				float turn = float(k + 1) + 7.0 * float(r);
				vec2 place = vec2(fract(0.7548776662466927 * turn + fract(807.0 * offset)), fract(0.5698402909980532 * turn + fract(941.0 * offset)));
				if (correcting) {
					corrections_taken = corrections_taken + 1;
				}
				vec3 weight = single ? vec3((to - from) / max(u_last - u_first, 1.0e-12), 0.0, 0.0) : vec3(c.y - a.y, c.z - a.z, c.w - a.w);
				if (!(correction_beam >= 0 && part_put(correction_beam, q, place, a.x + 380.0, c.x + 380.0, nm_point, g_lo, g_hi, offset, share(0.5 * (lo + hi)).x + 380.0, correcting ? float(stride) : 0.0, weight * correction_share))) {
					if (!spotted) {
						sp = beam_spots(b, band_range == 1);
						spotted = true;
					}
					float light = beam_band_by(b, sp, true, even, g_lo, g_hi, a.x + 380.0, c.x + 380.0, offset, nm_point, share(0.5 * (lo + hi)).x + 380.0);
					if (correcting) {
						if (CORRECTIONS_IN_PLACE) {
							light = light + float(stride) * beam_correction_by(b, sp, true, q, place, a.x + 380.0, c.x + 380.0, nm_point, g_lo, g_hi);
						} else {
							// (Stage 352) the full pass compiled without its corrections' tracing (two thirds of its cold
							// compile): a part that cannot be put apart (a sensor's display, a beam not kept, no room) has
							// none, and is not counted as one (its pixel asks again); the band's light is read
							corrections_taken = corrections_taken - 1;
						}
					}
					sum = sum + weight * light;
				}
#else
				if (!spotted) {
					sp = beam_spots(b, band_range == 1);
					spotted = true;
				}
				float light = beam_band_by(b, sp, true, even, g_lo, g_hi, a.x + 380.0, c.x + 380.0, offset, nm_point, share(0.5 * (lo + hi)).x + 380.0);
				if (rays > 0 && (k + turned) % stride == 0) {
					// and a traced ray's correction (a pixel as an average over time, below), for one band in
					// CORRECTION_STRIDE, standing for them all (Stage 33: the bands it has turn with the frames, so
					// the mean over them is every band's); from a place of its own for each band, moving with the
					// frame's point, so a batch's places lie evenly over the pixel. (The place moves across by 807
					// times the point and down by 941 times it, and the wavelength within the band by the point itself: three
					// that fill their cube together, the point stepping by 0.618 a frame and the two by 0.753 and 0.570. By 7
					// and 19 a band's rays lay on seven lines of place against wavelength, and a slit's image between two of
					// them was never found: Stage 35. over the frames each band's places cover the pixel. Down
					// by 0.618 of it they lay on one line over 62% of the pixel's height, another for each band: a
					// pixel whose rays go three ways settled on a tint where the truth is grey. Stage 33.)
					float turn = float(k + 1) + 7.0 * float(r);
					corrections_taken = corrections_taken + 1;
					float correction = beam_correction_by(b, sp, true, q, vec2(fract(0.7548776662466927 * turn + fract(807.0 * offset)), fract(0.5698402909980532 * turn + fract(941.0 * offset))), a.x + 380.0, c.x + 380.0, nm_point, g_lo, g_hi);
					light = light + float(stride) * correction;
				}
				if (single) {
					sum = sum + vec3((to - from) / max(u_last - u_first, 1.0e-12) * light, 0.0, 0.0);
				} else {
					sum = sum + vec3(c.y - a.y, c.z - a.z, c.w - a.w) * light;
				}
#endif
			}
			lo = hi;
			if (hi >= band_hi) {
				break;
			}
		}
	}
	return sum;
}

// Where, between two rays, the way changes: halving from the ray at pa and the place ga of the spectrum
// toward the one at pb and gb. The last share of the way found to go the first one's way (x), and the first
// found not to (y); both 1 where the two go one way.
#ifdef OPTICS_TWICE_ASKED
vec2 beam_cut_once(vec2 pa, float ga, vec2 pb, float gb);
// (Stage 253) LAB_TWICE's bit 2: each cut searched twice, the second's answer kept only where it cannot be (so it is
// the first's): what the cuts cost, for timing alone (the picture is held)
vec2 beam_cut(vec2 pa, float ga, vec2 pb, float gb) {
	vec2 c = beam_cut_once(pa, ga, pb, gb);
	if ((OPTICS_TWICE_ASKED & 2) != 0) {
		float none = float(shape_vec(0).x > 3.0e38); // (0, but not to the compiler: the call is not merged into the first)
		vec2 t = beam_cut_once(pa + vec2(none), ga, pb, gb);
		c = t.x == -7.0e30 ? t : c;
	}
	return c;
}
vec2 beam_cut_once(vec2 pa, float ga, vec2 pb, float gb) {
#else
vec2 beam_cut(vec2 pa, float ga, vec2 pb, float gb) {
#endif
	if (lean_pass) {
		lean_missed = true;
		return vec2(1.0, 1.0);
	}
	float lo = 0.0;
	float hi = 1.0;
	uint route = 0u;
	for (int it = 0; it < 12; it++) {
		// the two ends first, then the halvings
		float mid = it == 0 ? 0.0 : (it == 1 ? 1.0 : 0.5 * (lo + hi));
		uint here = ray_met(vec2(mix(pa.x, pb.x, mid), mix(pa.y, pb.y, mid)), place_nm(mix(ga, gb, mid)), false).route;
		if (it == 0) {
			route = here;
		} else if (it == 1) {
			if (here == route) {
				return vec2(1.0, 1.0);
			}
		} else if (here == route) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	return vec2(lo, hi);
}

// A pixel's light through what bends its view, by its beams: over the bands batch() reads (n of them, their
// points at `offset`, cut at `cuts`: X, Y, Z), or over one band from u_first to u_last (`single`: its light
// in x), or at one wavelength (x). In w: how much of the pixel the beams read made up (1: all of it).
vec4 beam_sum(Path q, int n, float offset, Cuts cuts, float u_first, float u_last, bool single, float one_nm) {
	vec3 sum = vec3(0.0);
	float made = 0.0;
	float half_size = 0.5 * q.size;
	float x_left = q.x - half_size;
	float y_top = q.y - half_size;
	// The stretch of the spectrum in hand, from the place g_lo to g_hi (its nodes'): all of it, if four nodes
	// speak for it. Where the middle ray's way changes along it, it is cut there; where the ray traced half way
	// between its nodes is not where their cubic puts it (a prism spreads the light too far for four), it is
	// halved; and the next stretch, from g_next on, is tried twice as long as the last. The places a stretch is
	// read over (piece_lo to piece_hi) are its nodes' own, but up to the middle of a cut, so stretches meet.
	float g_lo = 0.0;
	float g_hi = 1.0;
	float g_next = 1.0;
	float piece_lo = 0.0;
	float piece_hi = 1.0;
	float cut_to = 0.0;
	if (one_nm > 0.0) {
		// one wavelength alone: its rays are traced at that wavelength itself, and nothing is read between nodes
		g_lo = map_place(one_nm);
		g_hi = g_lo;
		g_next = g_lo;
	}
	// where the reading is: 0 the pixel, 1 a quarter (iq), 2 a quarter of that (is), 3 a side of a cut
	// sixteenth (ie: its edge, then its side), 4 one ray of a side (in: the node)
	int level = 0;
	int iq = 0;
	int is = 0;
	int ie = 0;
	int in_ = 0;
	bool across = true; // the sixteenth's rays part across (its top and bottom edges are cut), or up and down (its sides)
	// where each of its two cut edges' rays part, at each node: the last share of the way along the edge that
	// goes its start's way, and the first that does not
	vec4 cut0_lo = vec4(1.0);
	vec4 cut0_hi = vec4(1.0);
	vec4 cut1_lo = vec4(1.0);
	vec4 cut1_hi = vec4(1.0);
	// cuts still to find before reading on (found at one place, as the beams are traced at one): 9, where the
	// middle ray's way changes along the spectrum, from the place cut_from on; 8 to 1, where the rays of a
	// sixteenth's two edges part, at each node
	int pending = 0;
	float cut_from = 0.0;
	int leaf = BEAM_DEEPEST;
	bool second_none = false;
	// what had been read when the part in hand was cut: if a side of it turns out bent (its middle ray off the
	// mean of its corners'), the part is not read by its sides after all, but by its quarters
	vec3 sum_at_cut = vec3(0.0);
	float made_at_cut = 0.0;
	int spent = 0; // rays followed so far
	bool lies = false; // the part in hand is read as it lies: by its middle ray alone
	// (one loop, read straight down: nothing in it jumps back but the loop itself; the compiler that builds the
	// pass for the GPU did not finish with the same reading written with jumps)
	bool finished = false;
	for (int guard = 0; guard < 16384; guard++) {
		if (finished) {
			break;
		}
		// the part in hand
		// (a side, and a ray of it, are of the part that was cut: `leaf`, the level it is at)
		int cell = level >= 3 ? leaf : level;
		float size = cell == 0 ? q.size : (cell == 1 ? half_size : 0.5 * half_size);
		float x0 = x_left + (cell >= 1 ? float(iq % 2) * half_size : 0.0) + (cell >= 2 ? float(is % 2) * 0.5 * half_size : 0.0);
		float y0 = y_top + (cell >= 1 ? float(iq / 2) * half_size : 0.0) + (cell >= 2 ? float(is / 2) * 0.5 * half_size : 0.0);
		float weight = cell == 0 ? 1.0 : (cell == 1 ? 0.25 : 0.0625);
		vec2 p0 = vec2(x0, y0);
		vec2 p1 = vec2(x0 + size, y0);
		vec2 p2 = vec2(x0, y0 + size);
		vec2 p3 = vec2(x0 + size, y0 + size);
		vec2 pc = vec2(x0 + 0.5 * size, y0 + 0.5 * size);
		int kind = 0;
		float v_lo = piece_lo;
		float v_hi = piece_hi;
		vec4 fa = vec4(0.0);
		vec4 fb = vec4(1.0);
		vec4 part = vec4(1.0); // a side's share of its edge at each node: the two sides of a cut make the whole edge
		int side = 0;
		if (level >= 3) {
			// a side of the cut part: up to where its two cut edges' rays part, or from there on; its share of
			// the part, at each node, the mean of its shares of the two edges
			bool second = ie == 1;
			side = lies ? 4 : (across ? 0 : 2) + (second ? 1 : 0);
			if (!lies) {
				fa = second ? cut0_hi : cut0_lo;
				fb = second ? cut1_hi : cut1_lo;
				part = vec4(0.25 * (cut0_lo.x + cut0_hi.x + cut1_lo.x + cut1_hi.x), 0.25 * (cut0_lo.y + cut0_hi.y + cut1_lo.y + cut1_hi.y), 0.25 * (cut0_lo.z + cut0_hi.z + cut1_lo.z + cut1_hi.z),
						0.25 * (cut0_lo.w + cut0_hi.w + cut1_lo.w + cut1_hi.w));
				if (second) {
					part = vec4(1.0 - part.x, 1.0 - part.y, 1.0 - part.z, 1.0 - part.w);
				}
				weight = weight * (max(max(part.x, part.y), max(part.z, part.w)) > 0.0 ? 1.0 : 0.0);
			}
			kind = 1;
			if (level == 4) {
				// one ray, at one node: its own stretch of the spectrum, half way to the nodes beside it
				kind = 2;
				v_lo = in_ == 0 ? piece_lo : mix(g_lo, g_hi, float(in_) / 3.0 - 1.0 / 6.0);
				v_hi = in_ == 3 ? piece_hi : mix(g_lo, g_hi, float(in_) / 3.0 + 1.0 / 6.0);
				if (!(g_hi > g_lo)) {
					// one wavelength alone: the four nodes are one, and the first speaks for all
					v_lo = piece_lo;
					v_hi = in_ == 0 ? piece_hi : piece_lo;
				}
			}
		}
		// what comes of this turn: 0, the part is read (or is nothing): on to the next; 1, into its parts; 2, the
		// same again (a cut was found, or is to be)
		int turn = 0;
		if (pending > 0) {
			turn = 2;
			if (pending == 9) {
				vec2 change = beam_cut(pc, cut_from, pc, cut_to);
				g_next = mix(cut_from, cut_to, change.y);
				g_hi = mix(cut_from, cut_to, change.x);
				piece_hi = 0.5 * (g_hi + g_next);
				pending = 0;
			} else {
				// (an edge's cut at the spectrum's two ends first, then between them: found there too only where the
				// ends' differ, which is where the cut moves with the wavelength; an outline's does not)
				int e = (8 - pending) / 4;
				int turn_w = (8 - pending) % 4;
				int w = turn_w == 0 ? 0 : (turn_w == 1 ? 3 : turn_w - 1);
				vec2 ea = e == 0 ? p0 : (across ? p2 : p1);
				vec2 eb = e == 0 ? (across ? p1 : p2) : p3;
				float g = mix(g_lo, g_hi, float(w) / 3.0);
				vec4 found_lo = e == 0 ? cut0_lo : cut1_lo;
				vec4 found_hi = e == 0 ? cut0_hi : cut1_hi;
				bool still = turn_w >= 2 && abs(found_lo.x - found_lo.w) < 0.003 && abs(found_hi.x - found_hi.w) < 0.003;
				vec2 cut = vec2(mix(found_lo.x, found_lo.w, float(w) / 3.0), mix(found_hi.x, found_hi.w, float(w) / 3.0));
				if (e == 1 && second_none) {
					cut = vec2(0.0, 0.0);
				} else if (!still) {
					cut = beam_cut(ea, g, eb, g);
					spent = spent + 12;
				}
				if (e == 0) {
					cut0_lo[w] = cut.x;
					cut0_hi[w] = cut.y;
				} else {
					cut1_lo[w] = cut.x;
					cut1_hi[w] = cut.y;
				}
				pending = pending - 1;
				if (pending == 0) {
					level = 3;
					ie = 0;
				}
			}
		} else if (weight > 0.0) {
			Beam b = beam_trace(kind, side, p0, p1, p2, p3, pc, fa, fb, g_lo, g_hi, in_, level == 0);
#ifdef OPTICS_TWICE_ASKED
			if ((OPTICS_TWICE_ASKED & 1) != 0) {
				// (Stage 253) LAB_TWICE's bit 1: each beam traced twice, the second kept only where it cannot be: what
				// the beams cost, for timing alone (the picture is held)
				vec2 none = vec2(float(shape_vec(0).x > 3.0e38)); // (0, but not to the compiler: the call is not merged into the first)
				Beam t = beam_trace(kind, side, p0 + none, p1 + none, p2 + none, p3 + none, pc + none, fa, fb, g_lo, g_hi, in_, level == 0);
				if (t.span.x == -7.0e30) {
					b = t;
				}
			}
#endif
			b.share = part;
			spent = spent + (kind == 2 ? 1 : 20);
			// (a stretch is not made shorter than a 16th of the spectrum: then it is read as it is. A ray that a
			// rim's bead throws about lands pixels away for a nanometre's change: no stretch is short enough)
			bool long_enough = level == 0 && g_hi - g_lo > 1.0 / 16.0;
			bool ways = !(b.c0 == b.c1 && b.c1 == b.c2 && b.c2 == b.c3);
			vec4 half_weights = thirds_weights(1.0 / 6.0);
			float sweep = max(abs(b.cx.w - b.cx.x), abs(b.cy.w - b.cy.x));
			bool missed = BEAM_BETWEEN > 0.0 && (b.pr != b.c0 || max(abs(dot(b.cx, half_weights) - b.px), abs(dot(b.cy, half_weights) - b.py)) > BEAM_BETWEEN * max(b.reach, 1.0) + 0.01 * sweep);
#ifdef OPTICS_STRETCH_HOOK
			if (level == 0 && !(long_enough && (ways || missed))) {
				OPTICS_STRETCH_HOOK(g_lo, g_hi);
			}
#endif
			if (long_enough && ways) {
				// the middle ray's way changes along the stretch: cut there, and read each side of it
				float third = b.c0 != b.c1 ? 0.0 : (b.c1 != b.c2 ? 1.0 / 3.0 : 2.0 / 3.0);
				cut_from = mix(g_lo, g_hi, third);
				cut_to = mix(g_lo, g_hi, third + 1.0 / 3.0);
				pending = 9;
				turn = 2;
			} else if (long_enough && missed) {
				// four nodes do not speak for the stretch: its first half
				g_hi = mix(g_lo, g_hi, 0.5);
				g_next = g_hi;
				piece_hi = g_hi;
				turn = 2;
			} else if (level < 3 && !b.one && spent > BEAM_RAYS_MOST) {
				// enough rays followed: the part as it lies, by its middle ray at each node
				leaf = level;
				lies = true;
				ie = 1;
				level = 4;
				in_ = 0;
				turn = 2;
			} else if (level == 3 && leaf < BEAM_DEEPEST && !(b.one && b.straight) && spent <= BEAM_RAYS_MOST) {
				// a side of a part that could be made smaller, and is bent or not all one way: the part's quarters
				sum = sum_at_cut;
				made = made_at_cut;
				level = leaf + 1;
				if (level == 1) {
					iq = 0;
				} else {
					is = 0;
				}
				turn = 2;
			} else if (level == 4 || (level >= BEAM_DEEPEST && b.one) || (b.one && b.straight)) {
				// a part is read whole where its rays go one way and its middle ray lands at the mean of its
				// corners'; a sixteenth and a side, where their rays go one way; one ray, always
				sum = sum + beam_read(b, g_lo, g_hi, v_lo, v_hi, n, offset, cuts, u_first, u_last, single, one_nm, q, 0) * weight;
				made = made + weight * (v_hi - v_lo) * 0.25 * (b.share.x + b.share.y + b.share.z + b.share.w);
			} else if (level < 3 && (level == BEAM_DEEPEST || (level >= BEAM_CUT_AT && ((b.r0 == b.r2 && b.r1 == b.r3 && b.r0 != b.r1) || (b.r0 == b.r1 && b.r2 == b.r3 && b.r0 != b.r2))))) {
				// A part whose rays part is cut where they do, into two sides: across (its left corners go one
				// way and its right ones another: its top and its bottom edges are cut), or up and down (its
				// left and its right edges). As small as parts are made, it is cut whichever way its corners
				// lie: a side that cannot be all one way is then read ray by ray.
				leaf = level;
				across = b.r0 != b.r1 || b.r2 != b.r3 || !(b.r0 != b.r2 || b.r1 != b.r3);
				// (where its second edge does not begin the first one's way, the first's way has none of it)
				second_none = across ? b.r2 != b.r0 : b.r1 != b.r0;
				sum_at_cut = sum;
				made_at_cut = made;
				lies = false;
				pending = 8;
				turn = 2;
			} else {
				turn = 1;
			}
		}
		if (turn == 1) {
			level = level + 1;
			if (level == 1) {
				iq = 0;
			} else if (level == 2) {
				is = 0;
			} else if (level == 3) {
				ie = 0;
			} else {
				in_ = 0;
			}
		} else if (turn == 0) {
			// the next part: the next of its kind, or, after the last of them, the next of the kind above
			bool carry = true;
			if (level == 4) {
				in_ = in_ + 1;
				carry = in_ >= 4;
				if (carry) {
					in_ = 0;
					level = 3;
				}
			}
			if (carry && level == 3) {
				ie = ie + 1;
				carry = ie >= 2;
				if (carry) {
					level = leaf;
				}
			}
			if (carry && level == 2) {
				is = is + 1;
				carry = is >= 4;
				if (carry) {
					level = 1;
				}
			}
			if (carry && level == 1) {
				iq = iq + 1;
				carry = iq >= 4;
				if (carry) {
					level = 0;
				}
			}
			if (carry && level == 0) {
				if (piece_hi < 1.0) {
					// the next stretch of the spectrum: tried twice as long as the last, to the spectrum's end if
					// that is near
					float stretch = piece_hi - piece_lo;
					piece_lo = piece_hi;
					g_lo = g_next;
					g_hi = g_lo + 2.0 * stretch;
					if (g_hi > 1.0 - 0.25 * stretch) {
						g_hi = 1.0;
					}
					g_next = g_hi;
					piece_hi = g_hi;
				} else {
					finished = true;
				}
			}
		}
	}
	return vec4(sum.x, sum.y, sum.z, made);
}

// ---- a pixel as an average over time (GAME_SPEC §12.3, Stage 29)
//
// A pixel's light is one integral: over its area and the spectrum, of what a ray's way lets through times the
// wall where the ray lands. Any average of rays traced at places and wavelengths drawn evenly from them comes
// to it (it is the truth's own sum, taken a few rays a frame). Alone that average is noisy wherever the wall
// has an edge. But the pixel's beam is a smooth stand-in for the same integrand whose integral is read exactly
// (beam_band: the wall over the footprint, every edge counted). So the pixel is
//     the beam's exact reading  +  the average of (a traced ray's light - the beam's own light at that ray's place)
// whose mean is the integral whatever the beam is like: where the glass is smooth the difference is nothing
// and the pixel is right at once; where rays part (a rim, an outline, a liquid's surface, a prism's spread) the
// difference is the correction, and its average converges as the frames go by. Every pixel costs the same: a
// beam (twenty rays) when what it looks through changes, and a ray for one band in four.

// A pixel's light as its beam's exact reading and, with each band, one traced ray's correction (`rays` 1; 0: the
// beam's reading alone, the fixed estimate): over the bands batch() reads (X, Y, Z), or one band from u_first
// to u_last (`single`: x). The beam is traced over a stretch of the spectrum that its four nodes speak for:
// where the ray traced between them is not where their cubic puts it, or its way changes along the stretch,
// the stretch is halved (to a sixteenth of the spectrum at least), and the next is tried twice as long. A
// vessel's pixel is one stretch; a prism's, which spreads the light far, several. The stand-in need not be
// good for the mean to be right; it is made good so that the corrections are small.
// (Both at once where a pixel's content has just changed: the fixed estimate, eight bands at their middles with
// no ray more, and the frame's batch, from one tracing of the beam.)
struct BeamPair {
	vec3 fixed_estimate;
	vec3 moving;
};

// ---- beams kept (GAME_SPEC §12.3, Stage 33)
//
// A pixel's beams are what its rays do, and its rays go the same way until what it looks through moves: its
// shape key (path_of: the shape tags of the bodies over it and of those its rays can reach behind them). So a
// beam is traced when that key moves, not whenever the pixel reads: it is written to the pixel's record (the
// includer's kept_vec and kept_put; `kept_slot`, where the pixel's record
// begins, or -1 for a pixel with none), and read from there while the key is the same. A change of colour
// alone (a reaction, a haze) traces nothing; a pixel not yet settled traces only its corrections. The record:
// [0] the shape key it was traced for (x, y), the pixel (z), how many beams it holds (w; 0: none yet; -1:
// more than fit, and then they are traced at every read as before). Then each beam, KEPT_BEAM vec4s: its stretch of the
// spectrum and its share (a grating's way); its corners' and its middle's landings at the nodes; what its
// middle ray met; what their surfaces passed and its chords; and the rest.
//
// And a pixel whose beam has just been traced, with what it looks through changed, is its beam's reading alone
// for that frame: its corrections' rays wait until its rays have been the same for a frame. While a thing
// moves its pixels cost a beam each; once it is still they take their corrections as ever, and settle to the
// same picture. A pixel whose colour alone changes has its beam kept and takes its corrections at once: what
// changes colour for minutes (a reaction) must not go without them.
OPTICS_THREAD int kept_slot = -1;
OPTICS_THREAD bool beam_deferred = false; // the pixel's beam was traced now, and its first corrections wait
OPTICS_THREAD bool record_moved = false; // (Stage 464) its kept record was its own, and holds no more (what its rays found moved)
OPTICS_THREAD bool beam_held = false; // the pixel's beam was kept, and its fixed estimate alone was read
OPTICS_THREAD bool beam_one_way = false; // and every beam of it is of rays that go one way
// (Stage 377) it was traced again, and every beam of it came out as its record had it, rays that go one way: what its
// corrections found was found along these rays, and its history follows its colour (the drift rule) as a held one's
OPTICS_THREAD bool beam_same = false;
OPTICS_THREAD bool kept_read = true; // (false: a record is written and never read, for holding the two to each other)
const int KEPT_GEOMETRY = 53; // (Stage 109: 25 and the beam's mirror; Stage 169: its later branches as geometry; Stage 281: the body each met next; Stage 382: its gas; Stage 518: the cells its rays cross; Stage 584: a crystal's face's mirror)
const int KEPT_BEAM = KEPT_GEOMETRY + 1 + KEPT_WALLS; // (Stage 201: and the wall under it, a head and KEPT_WALLS vec4s)
#ifndef KEPT_MOST
#define KEPT_MOST 1
#endif

float route_same(Beam b) {
	return (b.c0 == b.c1 ? 1.0 : 0.0) + (b.c1 == b.c2 ? 2.0 : 0.0) + (b.c2 == b.c3 ? 4.0 : 0.0);
}
void keep_beam(int at, Beam b, float g_lo, float g_hi, float share, float content, vec2 p) {
	kept_put(at, vec4(g_lo, g_hi, share, float(b.form) + (b.one ? 4.0 : 0.0) + (b.straight ? 8.0 : 0.0)));
	kept_put(at + 1, b.x0);
	kept_put(at + 2, b.y0);
	kept_put(at + 3, b.x1);
	kept_put(at + 4, b.y1);
	kept_put(at + 5, b.x2);
	kept_put(at + 6, b.y2);
	kept_put(at + 7, b.x3);
	kept_put(at + 8, b.y3);
	kept_put(at + 9, b.cx);
	kept_put(at + 10, b.cy);
	kept_put(at + 11, b.m0);
	kept_put(at + 12, b.m1);
	kept_put(at + 13, b.m2);
	kept_put(at + 14, b.m3);
	kept_put(at + 15, b.bent);
	kept_put(at + 16, b.pass0);
	kept_put(at + 17, b.chord0);
	kept_put(at + 18, b.pass1);
	kept_put(at + 19, b.chord1);
	// (Stage 281: its layers and ways in one, its guard's third and fourth bodies)
	kept_put(at + 20, vec4(float(b.layers) + 8.0 * float(b.ways), guard_pack(b.gset.z, b.gset.w), b.bend, b.reach));
	// (a route is 32 bits: in two halves, each a whole number a float holds)
	// (Stage 518: which of its nodes' neighbours go one way over the first half; then where its rays flew, from its pixel)
	kept_put(at + 21, vec4(float(b.c0 & 65535u) + 65536.0 * route_same(b), float(b.c0 >> 16), flew_pack(p), guard_tag(b.gset)));
	// the rows its rays passed in bodies that something lies in, and what lay in them. (Stage 248) Where its rays
	// part, what its corrections found came by other ways: their rays' rows are taken in as they are traced (all
	// rows were said here, and a level that moved by a hair anywhere in what it looks through traced it again)
	kept_put(at + 22, vec4(span_pack(vec2(b.span.x, b.span.y)), span_pack(vec2(b.span.z, b.span.w)), content, guard_pack(b.gset.x, b.gset.y))); // (Stage 281: its guard's first two; Stage 1818: its span packed)
	kept_put(at + 23, b.absorb0);
	kept_put(at + 24, b.absorb1);
	kept_put(at + 25, b.mshare0); // (Stage 109)
	kept_put(at + 26, b.mshare1);
	kept_put(at + 27, b.mlit0);
	kept_put(at + 28, b.mlit1);
	kept_put(at + 29, b.bshare0); // (Stage 169)
	kept_put(at + 30, b.bown0);
	kept_put(at + 31, b.bpass0);
	kept_put(at + 32, b.bchord0);
	kept_put(at + 33, b.bbeyond0);
	kept_put(at + 34, b.bat0);
	kept_put(at + 35, b.bshare1);
	kept_put(at + 36, b.bown1);
	kept_put(at + 37, b.bpass1);
	kept_put(at + 38, b.bchord1);
	kept_put(at + 39, b.bbeyond1);
	kept_put(at + 40, b.bat1);
	kept_put(at + 41, b.nhas); // (Stage 281)
	kept_put(at + 42, b.npass);
	kept_put(at + 43, b.nchord);
	kept_put(at + 44, b.nabs);
	kept_put(at + 45, b.nat);
	kept_put(at + 46, b.gas0); // (Stage 382)
	kept_put(at + 47, b.gas1);
	kept_put(at + 48, flew_crossed()); // (Stage 518)
	kept_put(at + 49, b.fshare); // (Stage 584)
	kept_put(at + 50, b.flit);
	kept_put(at + 51, b.glass0); // (Stage 1429)
	kept_put(at + 52, b.glass1);
	kept_put(at + KEPT_GEOMETRY, vec4(-1.0, -1.0, -1.0, 0.0)); // (Stage 201: no walls yet)
}

// (Stage 377) whether a beam traced now is the one its record holds, as keep_beam would write it: every vec4 of its
// geometry (its stretch and form, its landings, its middle ray and mirror, what its surfaces passed and their chords,
// what its glass took in, its layers, route and guard's bodies, its later branches and the bodies they met next), not
// what it brought as light (its guard's tag, its mirror's light, its branches' light from beyond) nor its rows
bool kept_as(int at, Beam b, float g_lo, float g_hi, float share) {
	bool same = kept_vec(at) == vec4(g_lo, g_hi, share, float(b.form) + (b.one ? 4.0 : 0.0) + (b.straight ? 8.0 : 0.0));
	same = same && kept_vec(at + 1) == b.x0 && kept_vec(at + 2) == b.y0 && kept_vec(at + 3) == b.x1 && kept_vec(at + 4) == b.y1;
	same = same && kept_vec(at + 5) == b.x2 && kept_vec(at + 6) == b.y2 && kept_vec(at + 7) == b.x3 && kept_vec(at + 8) == b.y3;
	same = same && kept_vec(at + 9) == b.cx && kept_vec(at + 10) == b.cy && kept_vec(at + 11) == b.m0 && kept_vec(at + 12) == b.m1;
	same = same && kept_vec(at + 13) == b.m2 && kept_vec(at + 14) == b.m3 && kept_vec(at + 15) == b.bent;
	same = same && kept_vec(at + 16) == b.pass0 && kept_vec(at + 17) == b.chord0 && kept_vec(at + 18) == b.pass1 && kept_vec(at + 19) == b.chord1;
	vec4 route = kept_vec(at + 21);
	same = same && kept_vec(at + 20) == vec4(float(b.layers) + 8.0 * float(b.ways), guard_pack(b.gset.z, b.gset.w), b.bend, b.reach);
	same = same && route.x == float(b.c0 & 65535u) + 65536.0 * route_same(b) && route.y == float(b.c0 >> 16);
	same = same && kept_vec(at + 22).w == guard_pack(b.gset.x, b.gset.y) && kept_vec(at + 23) == b.absorb0 && kept_vec(at + 24) == b.absorb1 && kept_vec(at + 51) == b.glass0 && kept_vec(at + 52) == b.glass1;
	same = same && kept_vec(at + 29) == b.bshare0 && kept_vec(at + 30) == b.bown0 && kept_vec(at + 31) == b.bpass0 && kept_vec(at + 32) == b.bchord0;
	same = same && kept_vec(at + 34) == b.bat0 && kept_vec(at + 35) == b.bshare1 && kept_vec(at + 36) == b.bown1 && kept_vec(at + 37) == b.bpass1;
	same = same && kept_vec(at + 38) == b.bchord1 && kept_vec(at + 40) == b.bat1 && kept_vec(at + 41) == b.nhas && kept_vec(at + 42) == b.npass;
	return same && kept_vec(at + 43) == b.nchord && kept_vec(at + 44) == b.nabs && kept_vec(at + 45) == b.nat && kept_vec(at + 46) == b.gas0 && kept_vec(at + 47) == b.gas1;
}

// (Stage 518) Whether pixel q's record (its head, `own`: this pixel's, its beams fitting) is for the shape the pixel
// looks through now: its own bodies as they were, and what its rays may reach as it was, or as the scene before had it
// and moved nowhere its beams' rays flew. Then it is for now's, and says so.
bool record_stands(Path q, vec4 head, float pixel) {
	if (!(head.x == q.shape.x && head.z == pixel && head.w > 0.5)) {
		return false;
	}
	if (head.y == q.shape.y) {
		return true;
	}
	if (head.y != stood_before(q)) {
		return false;
	}
	for (int i = 0; i < KEPT_MOST; i++) {
		if (i >= int(head.w)) {
			break;
		}
		if (!flew_clear(kept_vec(kept_slot + 1 + i * KEPT_BEAM + 21).z, kept_vec(kept_slot + 1 + i * KEPT_BEAM + 48), vec2(q.x, q.y))) {
			return false;
		}
	}
	kept_put(kept_slot, vec4(head.x, q.shape.y, head.z, head.w));
	return true;
}

// Whether a record (its head, `head`: one that stands) holds through a change of what lies in the bodies its pixel looks
// through: 1, its rays pass none of the rows that changed, and its beams are said to be for what lies there now; 2, they do,
// or a change was missed, nothing written. (Stage 568) Where its rays part too: the rows its corrections' rays passed are with its own.
int record_lies(Path q, vec4 head) {
	if (kept_vec(kept_slot + 1 + 22).z == q.content.x) {
		return 1;
	}
	vec4 span = span_none();
	for (int i = 0; i < KEPT_MOST; i++) {
		if (i >= int(head.w)) {
			break;
		}
		span = span_union(span, span_of(kept_vec(kept_slot + 1 + i * KEPT_BEAM + 22)));
	}
	if (kept_vec(kept_slot + 1 + 22).z != q.content.y || !span_apart(span, q.zone, q.zone_b)) { // (Stage 1818: each range by its zone)
		return 2;
	}
	for (int i = 0; i < KEPT_MOST; i++) {
		if (i >= int(head.w)) {
			break;
		}
		vec4 passed = kept_vec(kept_slot + 1 + i * KEPT_BEAM + 22);
		kept_put(kept_slot + 1 + i * KEPT_BEAM + 22, vec4(passed.x, passed.y, q.content.x, passed.w));
	}
	return 1;
}

// whether the light a record's beams keep as light (its legs', Stage 281) is of bodies that look as they did
bool record_lit(vec4 head) {
	for (int i = 0; i < KEPT_MOST; i++) {
		if (i >= int(head.w)) {
			break;
		}
		int at = kept_slot + 1 + i * KEPT_BEAM;
		vec4 guard = guard_unpack(kept_vec(at + 22).w, kept_vec(at + 20).y);
		if (guard.x < -0.5 || (guard.x > 0.5 && guard_tag(guard) != kept_vec(at + 21).w)) {
			return false;
		}
	}
	return true;
}

// (Stage 568, GAME_SPEC §12.3 "What is held up, drawn where it was") Whether what a body holds up was drawn anew about a row of the screen
// with the last change of what lies in it: a bit a cell of rows (the lab's TINTS_LIE, TINT_CELL, TINT_FROM), the first and
// the last of them all beyond
bool tinted_at(Path q, int body, float met) {
	float row = body == q.refractor ? q.y : met; // (bubble_place: the body that bends its view is read at its own place)
	int cell = int(floor(clamp((row + 24.0) / 12.0, 0.0, 95.0)));
	return ((uint(shape_vec(body * SHAPE_BLOCK + 17)[cell / 24]) >> uint(cell % 24)) & 1u) != 0u;
}
// and whether a record's beams read it there: a body's haze is read where its middle ray met it, and where its later branch
// met that body again and the next (beam_shade; at a pixel's own row it is in its key)
bool record_tinted(Path q, vec4 head) {
	for (int i = 0; i < KEPT_MOST; i++) {
		if (i >= int(head.w)) {
			break;
		}
		int at = kept_slot + 1 + i * KEPT_BEAM;
		int layers_ways = int(kept_vec(at + 20).x);
		vec4 next = kept_vec(at + 45);
		if (next.z > 0.5 && tinted_at(q, int(next.z - 1.0 + 0.5) % 257, next.y)) {
			return true;
		}
		for (int k = 0; k < layers_ways - 8 * (layers_ways / 8); k++) {
			if (k >= 4) {
				break;
			}
			vec4 met = kept_vec(at + 11 + k);
			// (its later branches' body is one of these, by which record: both are asked of each)
			if (tinted_at(q, int(met.x), met.w) || (kept_vec(at + 29) != vec4(0.0) && tinted_at(q, int(met.x), kept_vec(at + 34).y)) || (kept_vec(at + 35) != vec4(0.0) && tinted_at(q, int(met.x), kept_vec(at + 40).y))) {
				return true;
			}
		}
	}
	return false;
}

// (Stage 553, GAME_SPEC §12.3 "A level that moves") Whether all that has changed for a pixel whose key was `key` is where
// what lies in the bodies it looks through lies (a level creeping up its vessel), and its record's rays pass none of the rows
// that changed: what it shows is what it would show, and it goes on under the key of now.
#ifndef OPTICS_LAY
#define OPTICS_LAY 1 // (0: none goes on so, for timing; 2: its self-test on the CPU, the rows not asked)
#endif
bool lay_stood(Path q, vec4 key) {
	if (OPTICS_LAY == 0) {
		return false;
	}
	float looks = scene_vec(LAY_BASE + MAX_BODIES / 4 + q.refractor / 4)[q.refractor % 4];
	if (q.key_lay < -0.5 || looks < -0.5 || q.content.x == q.content.y) {
		return false;
	}
	if (key.w != key_summed(q.key_lay, looks, q.shape.x, q.shape.y, q.content.y) && key.w != key_summed(q.key_lay, looks, q.shape.x, stood_before(q), q.content.y)) {
		return false;
	}
	vec4 head = kept_vec(kept_slot);
	if (!record_stands(q, head, floor(q.x) + 1920.0 * floor(q.y)) || !record_lit(head)) {
		return false;
	}
	bool stands = (record_lies(q, head) == 1 && !record_tinted(q, head)) || OPTICS_LAY == 2; // (Stage 568: and it reads no colour where one changed)
#ifdef OPTICS_LAY_HOOK
	if (stands) {
		OPTICS_LAY_HOOK();
	}
#endif
	return stands;
}

// (Stage 518) The key a pixel's state goes on under: its own; or, where that is the key the scene before gave it (what its
// rays may reach moved, and looks as it did: a vessel carried across the bench) and its record stands, the key of now: what
// it shows is what it would show, and it is as settled as it was.
vec4 key_stood(Path q, vec4 key) {
	if (q.refractor < 0 || kept_slot < 0 || key.x != q.key.x || key.y != q.key.y || key.z != q.key.z || key.w == q.key.w) {
		return key;
	}
	if (lay_stood(q, key)) {
		return q.key;
	}
	float looks = scene_vec(STOOD_BASE + 4 + MAX_BODIES / 4 + q.refractor / 4)[q.refractor % 4];
	if (looks < -0.5 || key.w != key_around(q, looks, stood_before(q)) || !record_stands(q, kept_vec(kept_slot), floor(q.x) + 1920.0 * floor(q.y))) {
		return key;
	}
	return q.key;
}

// where a correction's rays flew taken into its beam's record (at + 21 and 48)
void flew_kept(int at, vec2 p) {
	vec4 route = kept_vec(at + 21);
	flew_take(route.z, kept_vec(at + 48), p);
	kept_put(at + 21, vec4(route.x, route.y, flew_pack(p), route.w));
	kept_put(at + 48, flew_crossed());
}

Beam kept_beam(int at) {
	Beam b;
	vec4 head = kept_vec(at);
	vec4 rest = kept_vec(at + 20);
	vec4 route = kept_vec(at + 21);
	b.x0 = kept_vec(at + 1);
	b.y0 = kept_vec(at + 2);
	b.x1 = kept_vec(at + 3);
	b.y1 = kept_vec(at + 4);
	b.x2 = kept_vec(at + 5);
	b.y2 = kept_vec(at + 6);
	b.x3 = kept_vec(at + 7);
	b.y3 = kept_vec(at + 8);
	b.cx = kept_vec(at + 9);
	b.cy = kept_vec(at + 10);
	b.m0 = kept_vec(at + 11);
	b.m1 = kept_vec(at + 12);
	b.m2 = kept_vec(at + 13);
	b.m3 = kept_vec(at + 14);
	int layers_ways = int(rest.x);
	b.layers = layers_ways - 8 * (layers_ways / 8);
	b.l0 = b.layers > 0 ? beam_layer(b.m0) : layer_none();
	b.l1 = b.layers > 1 ? beam_layer(b.m1) : layer_none();
	b.l2 = b.layers > 2 ? beam_layer(b.m2) : layer_none();
	b.l3 = b.layers > 3 ? beam_layer(b.m3) : layer_none();
	b.bent = kept_vec(at + 15);
	b.pass0 = kept_vec(at + 16);
	b.chord0 = kept_vec(at + 17);
	b.pass1 = kept_vec(at + 18);
	b.chord1 = kept_vec(at + 19);
	b.absorb0 = kept_vec(at + 23);
	b.absorb1 = kept_vec(at + 24);
	b.glass0 = kept_vec(at + 51); // (Stage 1429)
	b.glass1 = kept_vec(at + 52);
	b.mshare0 = kept_vec(at + 25); // (Stage 109)
	b.mshare1 = kept_vec(at + 26);
	b.mlit0 = kept_vec(at + 27);
	b.mlit1 = kept_vec(at + 28);
	b.bshare0 = kept_vec(at + 29); // (Stage 169)
	b.bown0 = kept_vec(at + 30);
	b.bpass0 = kept_vec(at + 31);
	b.bchord0 = kept_vec(at + 32);
	b.bbeyond0 = kept_vec(at + 33);
	b.bat0 = kept_vec(at + 34);
	b.bshare1 = kept_vec(at + 35);
	b.bown1 = kept_vec(at + 36);
	b.bpass1 = kept_vec(at + 37);
	b.bchord1 = kept_vec(at + 38);
	b.bbeyond1 = kept_vec(at + 39);
	b.bat1 = kept_vec(at + 40);
	b.nhas = kept_vec(at + 41); // (Stage 281)
	b.npass = kept_vec(at + 42);
	b.nchord = kept_vec(at + 43);
	b.nabs = kept_vec(at + 44);
	b.nat = kept_vec(at + 45);
	b.gas0 = kept_vec(at + 46); // (Stage 382)
	b.gas1 = kept_vec(at + 47);
	b.fshare = kept_vec(at + 49); // (Stage 584)
	b.flit = kept_vec(at + 50);
	b.gset = guard_unpack(kept_vec(at + 22).w, rest.y); // (Stage 281)
	// (its other nodes' routes are kept as which neighbours go one way: over route.x's 16 bits, a bit a piece)
	float same = floor(route.x / 65536.0);
	b.c0 = uint(route.x - 65536.0 * same) + (uint(route.y) << 16);
	bool last = same > 3.5;
	same = same - (last ? 4.0 : 0.0);
	bool middle = same > 1.5;
	same = same - (middle ? 2.0 : 0.0);
	b.c1 = same > 0.5 ? b.c0 : b.c0 ^ 1u;
	b.c2 = middle ? b.c1 : b.c1 ^ 2u;
	b.c3 = last ? b.c2 : b.c2 ^ 4u;
	b.r0 = b.c0;
	b.r1 = b.c0;
	b.r2 = b.c0;
	b.r3 = b.c0;
	b.straight = head.w > 7.5;
	b.one = head.w - (b.straight ? 8.0 : 0.0) > 3.5;
	b.form = int(head.w - (b.straight ? 8.0 : 0.0) - (b.one ? 4.0 : 0.0));
	b.bend = rest.z;
	b.off = 0.0;
	b.reach = rest.w;
	b.px = 0.0;
	b.py = 0.0;
	b.pr = b.c0;
	b.ways = layers_ways / 8;
	b.share = vec4(1.0);
	vec4 passed = kept_vec(at + 22);
	b.span = span_of(passed); // (Stage 1818)
	return b;
}

BeamPair beam_means(Path q, int n, float offset, Cuts cuts, float u_first, float u_last, bool single, int rays, bool fixed_too) {
	bubbles_for(q); // (Stage 233)
#ifdef OPTICS_NODES_ASKED
	beam_nodes = nodes_for(q); // (Stage 465, a study's limit)
#endif
	BeamPair pair;
	flew_none();
	pair.fixed_estimate = vec3(0.0);
	float half_size = 0.5 * q.size;
	vec2 p0 = vec2(q.x - half_size, q.y - half_size);
	vec2 p1 = vec2(q.x + half_size, q.y - half_size);
	vec2 p2 = vec2(q.x - half_size, q.y + half_size);
	vec2 p3 = vec2(q.x + half_size, q.y + half_size);
	vec3 sum = vec3(0.0);
	float g_lo = 0.0;
	float g_hi = 1.0;
	// the way its rays go on from a grating, if they meet one: each way in turn, by its share (the first beam
	// says how many there are)
	int way = 0;
	int ways = 1;
	bool finished = false;
	// its beams as they were kept, while what it looks through is where it was; else traced, and kept
	bool keeping = kept_slot >= 0 && !single && u_first <= 0.0 && u_last >= 1.0;
	float pixel = floor(q.x) + 1920.0 * floor(q.y);
	int kept = 0;
	bool fits = true;
	int reading = -1; // (Stage 136: how many kept beams are read, where they are; -1: traced)
	bool record_held = false; // (Stage 248: its record holds for what it looks through, read or not)
	float were = 0.0; // (Stage 377: the beams its record held, of this pixel's)
	beam_same = false;
	if (keeping) {
		vec4 head = kept_vec(kept_slot);
		were = head.z == pixel ? head.w : 0.0;
		beam_same = were > 0.5;
		bool held = record_stands(q, head, pixel);
		bool own = head.z == pixel && head.w > 0.5; // (Stage 464: whatever shape its rays found)
#ifdef OPTICS_KEEP_HOOK
		OPTICS_KEEP_HOOK(held ? 0 : head.z != pixel ? 5 : head.w <= 0.5 ? 6 : 1, 0.0, 0.0, q.zone.x, q.zone.y); // (Stage 248: a study's, why a record was not held)
#endif
		if (held && kept_vec(kept_slot + 1 + 22).z != q.content.x) {
			// What lies in the bodies it looks through has changed (Stage 33). Its rays go as they went if it
			// changed only on rows they do not pass (a level that rises under them, or over them): then the
			// record stands, for what lies there now. A row and a quarter of its rays' own spread are left
			// between: what its corrections found came by rays beside these.
			// (Stage 1818) a wide body's change by the rows they crossed in wide bodies, a narrow one's by theirs in narrow ones
			vec4 span = span_none();
			for (int i = 0; i < KEPT_MOST; i++) {
				if (i >= int(head.w)) {
					break;
				}
				span = span_union(span, span_of(kept_vec(kept_slot + 1 + i * KEPT_BEAM + 22)));
			}
			bool wide_apart = rows_apart(vec2(span.x, span.y), q.zone);
			held = kept_vec(kept_slot + 1 + 22).z == q.content.y && wide_apart && rows_apart(vec2(span.z, span.w), q.zone_b);
#ifdef OPTICS_KEEP_HOOK
			// (the range that met its zone: the wide bodies', or the narrow ones')
			OPTICS_KEEP_HOOK(held ? 7 : kept_vec(kept_slot + 1 + 22).z != q.content.y ? 2 : 3, wide_apart ? span.z : span.x, wide_apart ? span.w : span.y, wide_apart ? q.zone_b.x : q.zone.x, wide_apart ? q.zone_b.y : q.zone.y);
#endif
			if (held) {
				for (int i = 0; i < KEPT_MOST; i++) {
					if (i >= int(head.w)) {
						break;
					}
					vec4 passed = kept_vec(kept_slot + 1 + i * KEPT_BEAM + 22);
					kept_put(kept_slot + 1 + i * KEPT_BEAM + 22, vec4(passed.x, passed.y, q.content.x, passed.w));
					// (Stage 568: a beam whose rays part too. Until then it was taken as traced, its history starting again, for the
					// same picture as when it was traced; but what its corrections found passed none of those rows either)
				}
			}
		}
		// (Stage 281; Stage 169 its own body met again) a kept beam whose legs brought bodies' light as light keeps it as it
		// was traced: where any of their lights has changed (their tags), or they were more than four, it is traced again
		for (int i = 0; i < KEPT_MOST; i++) {
			if (!held || i >= int(head.w)) {
				break;
			}
			int beam_at = kept_slot + 1 + i * KEPT_BEAM;
			vec4 guard = guard_unpack(kept_vec(beam_at + 22).w, kept_vec(beam_at + 20).y);
			if (guard.x < -0.5 || (guard.x > 0.5 && guard_tag(guard) != kept_vec(beam_at + 21).w)) {
				held = false;
#ifdef OPTICS_KEEP_HOOK
				OPTICS_KEEP_HOOK(4, guard.x, 0.0, q.zone.x, q.zone.y);
#endif
			}
		}
		record_held = held;
		record_moved = own && !held;
		if (held && fixed_too) {
			// its rays go as they went, and only its colour can have changed: its fixed estimate is read again,
			// and its points are by need, as any pixel's (the history says whether it still holds)
			beam_held = true;
			beam_one_way = true;
			for (int i = 0; i < KEPT_MOST; i++) {
				if (i >= int(head.w)) {
					break;
				}
				float kind = kept_vec(kept_slot + 1 + i * KEPT_BEAM).w;
				if (kind - (kind > 7.5 ? 8.0 : 0.0) < 3.5) {
					beam_one_way = false; // (its rays part)
				}
			}
			n = 0;
		}
		if (held && kept_read) {
			// its beams as they were kept, read by the loop below (Stage 136: one reading of a beam, kept or traced,
			// where there were two: the GPU's compiler writes every call out where it is made, a correction's walk in it)
			reading = int(head.w);
		}
		// traced now, its rays having moved: its first corrections wait a frame (unless its beams were found
		// not to fit a record: such a pixel is traced at every read, and cannot tell its rays' moving from its
		// colour's changing)
		if (reading < 0 && fixed_too && !held && !(head.z == pixel && head.w < -0.5)) {
			beam_deferred = true;
			n = 0;
		}
	}
	// (Stage 201) what the steps of its fixed estimates follow, for the walls kept with its beams
	vec2 signature = keeping && fixed_too ? wall_signature(cuts) : vec2(0.0, 0.0);
	for (int trial = 0; trial < 256; trial++) {
		if (reading >= 0 ? trial >= reading : finished) {
			break;
		}
		Beam b;
		float read_lo = g_lo;
		float read_hi = g_hi;
		float read_share = 1.0;
		bool read_it = true;
		int walls = -1; // (Stage 201: where its walls' head is in the record, if it is kept)
		int beam_kept = -1; // (Stage 221: where the beam read is in the pool, if it was kept)
		int beam_record = -1; // (Stage 248: where its record is, read or kept now: its corrections' rows go there)
		if (reading >= 0) {
			int at = kept_slot + 1 + trial * KEPT_BEAM;
			beam_kept = at;
			beam_record = at;
			walls = at + KEPT_GEOMETRY;
			vec4 stretch = kept_vec(at);
			b = kept_beam(at);
#ifdef OPTICS_TWICE_ASKED
			if ((OPTICS_TWICE_ASKED & 64) != 0) {
				// (Stage 253) LAB_TWICE's bit 64: the kept beam read twice from the pool, for timing
				Beam t = kept_beam(at + int(shape_vec(0).x > 3.0e38));
				if (t.span.x == -7.0e30) {
					b = t;
				}
			}
#endif
			read_lo = stretch.x;
			read_hi = stretch.y;
			read_share = stretch.z;
		} else {
			ray_way = way;
			// (Stage 233) traced in the mean, whatever a read forces: the light a beam keeps (a mirror's, a branch's from
			// beyond) is then the beam's as kept, and a read with none of a body's bubbles is the same traced or kept; and
			// nothing noted of where its light meets bubbles but by the reading, as a kept beam's is
			int forced = force_body;
			bool tapping = tap_on;
			force_body = -1;
			tap_on = false;
			b = beam_trace(0, 0, p0, p1, p2, p3, vec2(q.x, q.y), vec4(0.0), vec4(1.0), g_lo, g_hi, 0, true);
#ifdef OPTICS_TWICE_ASKED
			if ((OPTICS_TWICE_ASKED & 1) != 0) {
				// (Stage 253) LAB_TWICE's bit 1: each beam traced twice (the second kept only where it cannot be)
				vec2 none = vec2(float(shape_vec(0).x > 3.0e38)); // (0, but not to the compiler: the call is not merged into the first)
				Beam t = beam_trace(0, 0, p0 + none, p1 + none, p2 + none, p3 + none, vec2(q.x, q.y) + none, vec4(0.0), vec4(1.0), g_lo, g_hi, 0, true);
				if (t.span.x == -7.0e30) {
					b = t;
				}
			}
#endif
			force_body = forced;
			tap_on = tapping;
			if (way == 0 && g_lo <= 0.0) {
				ways = b.ways;
			}
			// (a stretch is halved only for a beam whose rays go one way: there a better stand-in makes the
			// corrections small. Where they part, no stretch is short enough, and halving would cost a pixel on a
			// rim hundreds of rays for nothing: the corrections bring what the beam lacks.)
			vec4 between_weights = thirds_weights(1.0 / 6.0);
			float sweep = max(abs(b.cx.w - b.cx.x), abs(b.cy.w - b.cy.x));
			// (the stand-in is held to the sweep's tolerance on the wall, and to a 500th of how far its landing sweeps
			// along the stretch: a slit's image misplaced by a pixel is a correction as bright as the slit, and a
			// picture that takes seconds to lose its grain)
			bool missed = BEAM_BETWEEN > 0.0 && (b.pr != b.c0 || max(abs(dot(b.cx, between_weights) - b.px), abs(dot(b.cy, between_weights) - b.py)) > BEAM_BETWEEN * max(b.reach, 1.0) + 0.002 * sweep);
			if (g_hi - g_lo > 1.0 / 64.0 && b.one && missed) {
				g_hi = mix(g_lo, g_hi, 0.5);
				read_it = false;
			} else {
	#ifdef OPTICS_STRETCH_HOOK
				if (b.one) {
					OPTICS_STRETCH_HOOK(g_lo, g_hi);
				}
	#endif
				if (!b.one) {
					// its rays part: the beam is its middle ray alone (the corrections bring the rest)
					b.x0 = b.cx;
					b.y0 = b.cy;
					b.x1 = b.cx;
					b.y1 = b.cy;
					b.x2 = b.cx;
					b.y2 = b.cy;
					b.x3 = b.cx;
					b.y3 = b.cy;
					b.form = 2;
					b.bend = 0.0;
				}
				float share_of_way = ways > 1 ? way_share(way) : 1.0;
				if (keeping) {
					if (kept < KEPT_MOST) {
						beam_record = kept_slot + 1 + kept * KEPT_BEAM;
						vec4 rows_were = kept_vec(beam_record + 22); // (packed: Stage 1818)
						beam_same = beam_same && b.one && float(kept) < were && kept_as(beam_record, b, g_lo, g_hi, share_of_way);
						keep_beam(beam_record, b, g_lo, g_hi, share_of_way, q.content.x, vec2(q.x, q.y));
#ifdef OPTICS_TWICE_ASKED
						if ((OPTICS_TWICE_ASKED & 32) != 0) {
							keep_beam(beam_record, b, g_lo, g_hi, share_of_way, q.content.x + float(shape_vec(0).x > 3.0e38), vec2(q.x, q.y)); // (Stage 253) bit 32: written twice, for timing
						}
#endif
						if (record_held) {
							// (Stage 248) traced again over a record that held (it is not read: the same beam), the rows its
							// corrections' rays passed are kept with it
							kept_put(beam_record + 22, span_into(kept_vec(beam_record + 22), span_of(rows_were)));
						}
						walls = kept_slot + 1 + kept * KEPT_BEAM + KEPT_GEOMETRY;
						kept = kept + 1;
					} else {
						fits = false;
					}
				}
				read_share = share_of_way;
			}
		}
		if (read_it) {
			// (Stage 436) the batch's bands, then the fixed estimate's, by one call of beam_read in a loop of two (two calls
			// before: beam_read, and all it reads, written out twice where this is inlined)
			for (int reads = 0; reads < 2; reads++) {
				bool proxy = reads == 1;
				if (proxy ? !fixed_too : !(n > 0)) {
					continue;
				}
				if (proxy) {
					fan_quad = true;
					walls_begin(walls, signature);
				} else {
					// (Stage 352: a beam kept now is read apart from its record too, written above, as a beam kept before is)
					correction_beam = beam_kept >= 0 ? beam_kept : beam_record;
					correction_share = read_share;
					correction_span = span_none();
				}
				vec3 got = beam_read(b, read_lo, read_hi, read_lo, read_hi, proxy ? PROXY_POINTS : n, proxy ? 0.5 : offset, cuts, proxy ? 0.0 : u_first,
						proxy ? 1.0 : u_last, proxy ? false : single, 0.0, q, proxy ? 0 : rays) * read_share;
				if (proxy) {
					pair.fixed_estimate = pair.fixed_estimate + got;
					walls_end(signature);
#ifdef OPTICS_TWICE_ASKED
					if ((OPTICS_TWICE_ASKED & (16 | 128)) != 0 && !lean_pass) {
						// (Stage 253) LAB_TWICE's bit 16: the fixed estimate read again, its walls found afresh (none kept),
						// the second kept only where it cannot be, for timing; bit 128: its walls read from the record the
						// first wrote or read (where the beam has one)
						walls_begin((OPTICS_TWICE_ASKED & 128) != 0 ? walls : -1, signature);
						Path qt = q;
						qt.x = qt.x + float(shape_vec(0).x > 3.0e38);
						vec3 t = beam_read(b, read_lo, read_hi, read_lo, read_hi, PROXY_POINTS, 0.5, cuts, 0.0, 1.0, false, 0.0, qt, 0);
						walls_end(signature);
						if (t.x == -7.0e30) {
							pair.fixed_estimate = t;
						}
					}
#endif
					fan_quad = false;
				} else {
					sum = sum + got;
					correction_beam = -1;
					if (beam_record >= 0 && (correction_span.y >= correction_span.x || correction_span.w >= correction_span.z)) {
						// (Stage 248) the rows its corrections' rays passed, taken into its record's (those put apart: the host's
						// finishing pass takes theirs)
						kept_put(beam_record + 22, span_into(kept_vec(beam_record + 22), correction_span));
					}
					if (beam_record >= 0) {
						flew_kept(beam_record, vec2(q.x, q.y)); // (Stage 518: and where they flew)
					}
				}
			}
		}
		if (read_it && reading < 0) {
			if (g_hi >= 1.0) {
				// the spectrum is read in this way: the next way, or all is read
				way = way + 1;
				g_lo = 0.0;
				g_hi = 1.0;
				finished = way >= ways;
			} else {
				float stretch = g_hi - g_lo;
				g_lo = g_hi;
				g_hi = g_lo + 2.0 * stretch;
				if (g_hi > 1.0 - 0.25 * stretch) {
					g_hi = 1.0;
				}
			}
		}
	}
	if (reading >= 0) {
		pair.moving = sum; // (its kept beams read: nothing traced, nothing kept anew)
		// (Stage 401) its kept beams read: their geometry is its record's, as it was. One held through a change of what lies
		// where it looks (Stage 248), its rays parting, keeps its history where step_pixel finds its estimate as it was and
		// what its corrections found under what an eye sees (Stage 377's rule); else it starts again, as before
		beam_same = beam_same && record_held;
		return pair;
	}
	ray_way = 0;
	if (keeping) {
		beam_same = beam_same && fits && float(kept) == were;
		kept_put(kept_slot, vec4(q.shape.x, q.shape.y, pixel, fits ? float(kept) : -1.0));
	}
	pair.moving = sum;
	return pair;
}

vec4 beam_mean(Path q, int n, float offset, Cuts cuts, float u_first, float u_last, bool single, int rays) {
	vec3 light = beam_means(q, n, offset, cuts, u_first, u_last, single, rays, false).moving;
	return vec4(light.x, light.y, light.z, 1.0);
}

// whether the pixel is read by its own rays (Stage 29): through anything that bends its view
bool beamed(Path q) {
	return q.refractor >= 0 || q.ways;
}

Cuts cuts_none();

// What a pass costs on the GPU follows how much there is in its shader a pixel could do, done or not. So the
// host compiles this file once for each of its passes: with OPTICS_SCREEN_PASS for the pass over the whole
// screen, which leaves the pixels read by their own rays alone and has nothing of their reading; with
// OPTICS_BEAM_PASS for the pass over the rectangles of what bends (lab/optics_scene.hpp), which reads those
// pixels and no others. The reference defines neither, and reads every pixel.

// The share of the room's light that reaches the eye over a band of its energy (its point t of the way through),
// or at one wavelength, as a picture reads it.
float band_light(Path q, float u0, float u1, float t, float one_nm) {
#ifndef OPTICS_SCREEN_PASS
	if (beamed(q)) {
		if (!(one_nm > 0.0)) {
			return beam_mean(q, 1, t, cuts_none(), u0, u1, true, 1).x;
		}
		// one wavelength: read exactly, each part followed to where its rays part (the limit the average over
		// time comes to; the reference's checks are of it)
		if (q.ways) {
			// through a grating: each of its ways in turn, by its share
			float light = 0.0;
			for (int way = 0; way < GRATING_WAYS; way++) {
				ray_way = way;
				light = light + way_share(way) * beam_sum(q, 1, t, cuts_none(), u0, u1, true, one_nm).x;
			}
			ray_way = 0;
			return light;
		}
		return beam_sum(q, 1, t, cuts_none(), u0, u1, true, one_nm).x;
	}
#endif
	return flat_band(q, u0, u1, t, one_nm);
}

// ---- the light in bands of equal energy

vec4 share(float u) {
	float x = clamp(u, 0.0, 1.0) * 4096.0;
	int j = min(int(floor(x)), 4095) + band_range * LIGHT_SIZE; // (the range's light: Stage 46)
	vec4 v = mix(light_vec(j), light_vec(j + 1), x - float(min(int(floor(x)), 4095)));
	if (j == 4095) {
		// (Stage 498) the visible's last entry is 65 nm wide and its light falls a hundredfold across it: its colour up to
		// here by the nanometre, after the table the other way (no Z there), or a line at 766 nm weighs ten times its own
		int i = min(int(floor(v.x)), ROW - 2);
		vec4 up = mix(light_vec(LIGHT_ENTRIES + i), light_vec(LIGHT_ENTRIES + i + 1), v.x - float(i));
		v.y = up.z;
		v.z = up.w;
	}
	return v;
}

vec3 to_linear_srgb(vec3 c) {
	return vec3(3.2404542 * c.x - 1.5371385 * c.y - 0.4985314 * c.z, -0.9692660 * c.x + 1.8760108 * c.y + 0.0415560 * c.z, 0.0556434 * c.x - 0.2040259 * c.y + 1.0572252 * c.z);
}

// Where a pixel's light spikes in wavelength within a band (GAME_SPEC §12.2): the shares of the light's
// energy at which it does, ascending. A band cut there is read on each side of the spike, by the moving
// points and by the fixed estimate alike. Only a narrow absorption line in what the pixel looks through
// needs it (its core, a width and a half to each side): a bent view sweeping across the wall's edges is
// integrated exactly (core_light), and a light's own narrow lines have their shares in its energy table.

// the share of the light's energy at a wavelength (the table is ascending in both)
float share_at(float nm) {
	float a = 0.0;
	float b = 1.0;
	// (Stage 498: 22 halvings, not 14: a 16384th of the share is 16 nm in the light's last entry, and a cut about a line there
	// missed it)
	for (int it = 0; it < 22; it++) {
		float m = 0.5 * (a + b);
		if (share(m).x + 380.0 < nm) {
			a = m;
		} else {
			b = m;
		}
	}
	return 0.5 * (a + b);
}

Cuts add_cut(Cuts c, float u) {
	if (c.count < MAX_CUTS && u > 0.0 && u < 1.0) {
		c.u[c.count] = u;
		c.count = c.count + 1;
	}
	return c;
}

// the lines of one layer's liquid
Cuts line_cuts(Cuts c, Layer l, int layers, int k) {
	if (k >= layers || (l.depth_cm <= 0.0 && !(l.glowing > 0.0))) {
		return c; // (Stage 82: a flame's narrow lines, of no depth, cut where it glows)
	}
	vec4 ids = scene_vec(HEADER_VECS + body_of(l.body) * BODY_VECS + 4);
	int first = int(ids.z);
	int count = int(ids.w);
	for (int j = 0; j < 256; j++) {
		if (j >= count || c.count + 2 > MAX_CUTS) {
			break;
		}
		vec4 ln = line_vec(first + j);
		c = add_cut(c, share_at(ln.x - 1.5 * ln.y));
		c = add_cut(c, share_at(ln.x + 1.5 * ln.y));
	}
	return c;
}

Cuts cuts_none() {
	Cuts c;
	c.count = 0;
	for (int i = 0; i < MAX_CUTS; i++) {
		c.u[i] = 1.0;
	}
	return c;
}

Cuts cuts_of(Path q) {
	Cuts c;
	c.count = 0;
	for (int i = 0; i < MAX_CUTS; i++) {
		c.u[i] = 1.0;
	}
	if (scene_vec(2).w < 0.5 || band_range == 1) {
		return c; // (narrow lines are the visible's)
	}
	c = line_cuts(c, q.l0, q.layers, 0);
	c = line_cuts(c, q.l1, q.layers, 1);
	c = line_cuts(c, q.l2, q.layers, 2);
	c = line_cuts(c, q.l3, q.layers, 3);
	// ascending (insertion sort)
	for (int i = 1; i < MAX_CUTS; i++) {
		if (i >= c.count) {
			break;
		}
		float v = c.u[i];
		int j = i - 1;
		for (int t = 0; t < MAX_CUTS; t++) {
			if (j < 0 || c.u[j] <= v) {
				break;
			}
			c.u[j + 1] = c.u[j];
			j = j - 1;
		}
		c.u[j + 1] = v;
	}
	return c;
}

// n bands, each its exact colour times what gets through at one point in it; offset in [0, 1) places the points.
// A band a cut falls in is split there, each part with its own colour and its own point.
vec3 batch(Path q, int n, float offset, Cuts cuts) {
#ifdef OPTICS_BEAM_PASS
	// (the pass over the pixels read by their own rays reads each by its beam, in step_pixel: never here)
	return vec3(0.0);
#else
	vec3 sum = vec3(0.0);
	vec4 before = share(0.0);
	float lo = 0.0;
	int j = 0;
	Spots sp = path_spots(q, band_range == 1); // (Stage 287: once for the batch's bands)
	float wall = flat_wall(q);
	for (int b = 0; b < 64; b++) {
		if (b >= n) {
			break;
		}
		float band_hi = float(b + 1) / float(n);
		for (int r = 0; r <= MAX_CUTS; r++) {
			for (int t = 0; t < MAX_CUTS; t++) {
				if (j >= cuts.count || cuts.u[j] > lo) {
					break;
				}
				j = j + 1;
			}
			float hi = j < cuts.count && cuts.u[j] < band_hi ? cuts.u[j] : band_hi;
			vec4 upto = share(hi);
			sum = sum + vec3(upto.y - before.y, upto.z - before.z, upto.w - before.w) * flat_band_by(q, sp, wall, lo, hi, straight_point(before.x, upto.x, offset), 0.0);
			before = upto;
			lo = hi;
			if (hi >= band_hi) {
				break;
			}
		}
	}
	return to_linear_srgb(sum);
#endif
}

// the colour itself: the light's shares, each its own band, read at its middle
vec3 truth(Path q, int shares) {
	bubbles_for(q); // (Stage 233)
#ifndef OPTICS_SCREEN_PASS
	if (beamed(q)) {
		vec4 light = beam_mean(q, shares, 0.5, cuts_none(), 0.0, 1.0, false, 1);
		return to_linear_srgb(vec3(light.x, light.y, light.z));
	}
#endif
	vec3 sum = vec3(0.0);
	Spots sp = path_spots(q, band_range == 1); // (Stage 287)
	float wall = flat_wall(q);
	for (int j = 0; j < 4096; j++) {
		if (j >= shares) {
			break;
		}
		vec4 a = share(float(j) / float(shares));
		vec4 b = share(float(j + 1) / float(shares));
		float lo = float(j) / float(shares);
		float hi = float(j + 1) / float(shares);
		if (j == 4095) {
			// (Stage 498: the last entry a nanometre at a time, where a line may stand)
			for (int k = 0; k < 64; k++) {
				hi = (4095.0 + float(k + 1) / 64.0) / 4096.0;
				b = share(hi);
				sum = sum + vec3(b.y - a.y, b.z - a.z, b.w - a.w) * flat_band_by(q, sp, wall, lo, hi, 0.5, 0.0);
				a = b;
				lo = hi;
			}
			break;
		}
		sum = sum + vec3(b.y - a.y, b.z - a.z, b.w - a.w) * flat_band_by(q, sp, wall, lo, hi, 0.5, 0.0);
	}
	return to_linear_srgb(sum);
}

// ---- what the screen shows

float cube_root(float v) {
	return v < 0.0 ? -pow(-v, 1.0 / 3.0) : pow(v, 1.0 / 3.0);
}

vec3 to_oklab(vec3 c) {
	float l = cube_root(0.4122214708 * c.x + 0.5363325363 * c.y + 0.0514459929 * c.z);
	float m = cube_root(0.2119034982 * c.x + 0.6806995451 * c.y + 0.1073969566 * c.z);
	float s = cube_root(0.0883024619 * c.x + 0.2817188376 * c.y + 0.6299787005 * c.z);
	return vec3(0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s);
}

vec3 from_oklab(vec3 c) {
	float l = c.x + 0.3963377774 * c.y + 0.2158037573 * c.z;
	float m = c.x - 0.1055613458 * c.y - 0.0638541728 * c.z;
	float s = c.x - 0.0894841775 * c.y - 1.2914855480 * c.z;
	l = l * l * l;
	m = m * m * m;
	s = s * s * s;
	return vec3(4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s, -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s, -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s);
}

vec3 clip01(vec3 c) {
	return vec3(clamp(c.x, 0.0, 1.0), clamp(c.y, 0.0, 1.0), clamp(c.z, 0.0, 1.0));
}

// a colour no display has: brighter than its brightest, scaled down by its brightest channel to it (its hue and
// chroma kept, as a camera shows a flame: Stage 82, the user's choice); then, outside its colours, its lightness and
// hue kept: OKLCh's chroma lowered until clipping what is left is within a just-noticeable difference (CSS Color
// 4), sixteen halvings; linear sRGB in and out
vec3 gamut(vec3 c) {
	float brightest = max(c.x, max(c.y, c.z));
	if (brightest > 1.0) {
		c = c / brightest;
	}
	float e = 0.000001;
	if (c.x >= -e && c.x <= 1.0 + e && c.y >= -e && c.y <= 1.0 + e && c.z >= -e && c.z <= 1.0 + e) {
		return clip01(c);
	}
	vec3 lab = to_oklab(c);
	if (lab.x >= 1.0) {
		return vec3(1.0);
	}
	if (lab.x <= 0.0) {
		return vec3(0.0);
	}
	float chroma = sqrt(lab.y * lab.y + lab.z * lab.z);
	float lo = 0.0;
	float hi = chroma;
	for (int i = 0; i < 16; i++) {
		float mid = (lo + hi) * 0.5;
		float scale = chroma > 0.0 ? mid / chroma : 0.0;
		vec3 at = vec3(lab.x, lab.y * scale, lab.z * scale);
		vec3 back = to_oklab(clip01(from_oklab(at)));
		float d = sqrt((back.x - at.x) * (back.x - at.x) + (back.y - at.y) * (back.y - at.y) + (back.z - at.z) * (back.z - at.z));
		if (d < 0.02) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	float scale = chroma > 0.0 ? lo / chroma : 0.0;
	return clip01(from_oklab(vec3(lab.x, lab.y * scale, lab.z * scale)));
}

float encode1(float v) {
	return v <= 0.0031308 ? 12.92 * v : 1.055 * pow(v, 1.0 / 2.4) - 0.055;
}

// CIE L*a*b* of what the screen shows of a colour (gamut-mapped; D65's white)
float lab_f(float t) {
	return t > 0.008856451679 ? cube_root(t) : (903.2962963 * t + 16.0) / 116.0;
}
vec3 lab_of(vec3 rgb) {
	vec3 c = gamut(rgb);
	float x = (0.4124564 * c.x + 0.3575761 * c.y + 0.1804375 * c.z) / 0.95047;
	float y = 0.2126729 * c.x + 0.7151522 * c.y + 0.0721750 * c.z;
	float z = (0.0193339 * c.x + 0.1191920 * c.y + 0.9503041 * c.z) / 1.08883;
	float fx = lab_f(x);
	float fy = lab_f(y);
	float fz = lab_f(z);
	return vec3(116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz));
}

float hue_degrees(float b, float a) {
	if (a == 0.0 && b == 0.0) {
		return 0.0;
	}
	float h = atan(b, a) * 57.29577951308232;
	return h < 0.0 ? h + 360.0 : h;
}

// ---- (Stage 1275, GAME_SPEC §12.5 "A light past the display's white") after the spectrum and its colorimetry, what the
// eye and the display do with a light brighter than the room's white (eye-whites: the light at its exposure, the room's
// white 1); data/display.json, held to it by native/tests/game/test_display.cpp.
// Bezold-Bruecke: a light is seen of a hue nearer yellow or blue as its retinal illuminance rises. Purdy measured the
// shift of the wavelength a spectral light matches from 100 to 1000 trolands (Iwai et al. 1961's replot); the display
// adds what it cannot give: the shift across that range between the light's own retinal illuminance (its luminance,
// the room's white 100 cd/m2 at the lights' level, through a pupil open to the room's white: Watson and Yellott 2012)
// and the pixel's as shown (at most the display's white, 100 cd/m2, a player's pupil open to it), where the light's is
// the more (what the display shows brighter than it is, the eye's adaptation, Stage 1222, is not taken back). Under
// 100 trolands none; past 1000 held at the decade's (not carried past Purdy's range); between, its share of his shift
// (straight in the logarithm). A colour's OKLab hue is a spectral light's, moved as that light's would be, its
// lightness and chroma kept. A hue past the
// spectrum's ends (the purples) moves as its ends do, by its place between them.
// the spectrum's OKLab hue (degrees) at 460 + 5 i nm (the CIE 1931 observer's)
float bb_hue(int i) {
	switch (i) {
	case 0:
		return 263.268;
	case 1:
		return 251.199;
	case 2:
		return 236.595;
	case 3:
		return 222.752;
	case 4:
		return 211.130;
	case 5:
		return 201.076;
	case 6:
		return 192.159;
	case 7:
		return 183.886;
	case 8:
		return 176.865;
	case 9:
		return 171.159;
	case 10:
		return 166.366;
	case 11:
		return 162.325;
	case 12:
		return 159.072;
	case 13:
		return 156.332;
	case 14:
		return 153.658;
	case 15:
		return 150.946;
	case 16:
		return 148.033;
	case 17:
		return 144.723;
	case 18:
		return 140.795;
	case 19:
		return 135.939;
	case 20:
		return 129.763;
	case 21:
		return 121.784;
	case 22:
		return 111.530;
	case 23:
		return 98.871;
	case 24:
		return 84.568;
	case 25:
		return 70.355;
	case 26:
		return 57.952;
	case 27:
		return 48.111;
	case 28:
		return 40.921;
	case 29:
		return 35.549;
	case 30:
		return 31.710;
	case 31:
		return 28.901;
	case 32:
		return 26.849;
	case 33:
		return 25.337;
	case 34:
		return 24.186;
	case 35:
		return 23.262;
	case 36:
		return 22.532;
	case 37:
		return 21.967;
	case 38:
		return 21.560;
	case 39:
		return 21.248;
	case 40:
		return 21.019;
	default:
		return 21.019;
	}
}
// Purdy's shift (nm a decade of light) at 460 + 5 i nm (data/display.json)
float bb_shift(int i) {
	switch (i) {
	case 0:
		return 5.000;
	case 1:
		return 2.500;
	case 2:
		return 0.000;
	case 3:
		return -1.000;
	case 4:
		return -2.000;
	case 5:
		return -2.500;
	case 6:
		return -3.000;
	case 7:
		return -4.000;
	case 8:
		return -5.000;
	case 9:
		return 0.500;
	case 10:
		return 6.000;
	case 11:
		return 12.000;
	case 12:
		return 18.000;
	case 13:
		return 20.000;
	case 14:
		return 15.000;
	case 15:
		return 13.500;
	case 16:
		return 12.000;
	case 17:
		return 10.000;
	case 18:
		return 8.000;
	case 19:
		return 6.000;
	case 20:
		return 4.000;
	case 21:
		return 2.000;
	case 22:
		return 0.000;
	case 23:
		return -1.500;
	case 24:
		return -3.000;
	case 25:
		return -4.750;
	case 26:
		return -6.500;
	case 27:
		return -6.500;
	case 28:
		return -6.500;
	case 29:
		return -7.500;
	case 30:
		return -8.500;
	case 31:
		return -10.500;
	case 32:
		return -12.500;
	case 33:
		return -13.875;
	case 34:
		return -15.250;
	case 35:
		return -16.625;
	case 36:
		return -18.000;
	case 37:
		return -23.500;
	case 38:
		return -29.000;
	case 39:
		return -31.000;
	case 40:
		return -33.000;
	default:
		return -33.000;
	}
}
// the spectrum's OKLab hue at a wavelength (460 to 660 nm), and Purdy's shift there
float bb_hue_at(float nm) {
	float f = clamp((nm - 460.0) / 5.0, 0.0, 40.0);
	int i = min(int(f), 39);
	return mix(bb_hue(i), bb_hue(i + 1), f - float(i));
}
float bb_shift_at(float nm) {
	float f = clamp((nm - 460.0) / 5.0, 0.0, 40.0);
	int i = min(int(f), 39);
	return mix(bb_shift(i), bb_shift(i + 1), f - float(i));
}
// the wavelength whose hue it is (the hue within the spectrum's, 21 to 263 degrees: it falls as the wavelength rises)
float bb_nm_of(float h) {
	int lo = 0;
	int hi = 40;
	for (int k = 0; k < 6; k++) {
		int mid = (lo + hi) / 2;
		if (bb_hue(mid) > h) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	float a = bb_hue(lo);
	float b = bb_hue(hi);
	return 460.0 + 5.0 * (float(lo) + (a > b ? clamp((a - h) / (a - b), 0.0, 1.0) * float(hi - lo) : 0.0));
}
// the pupil's area (mm2) open to a room of `adapting` cd/m2: Watson and Yellott's unified formula (2012), both eyes, a
// field 60 degrees across (3600 deg2), an eye of 25 (its reference age 28.58)
float pupil_mm2(float adapting) {
	float f = pow(max(adapting, 1.0e-6) * 3600.0 / 846.0, 0.41);
	float d = 7.75 - 5.75 * (f / (f + 2.0));
	d = d + (25.0 - 28.58) * (0.02132 - 0.009562 * d);
	return 0.7853981633974483 * d * d;
}
// of trolands, Purdy's range's share: 0 at 100 or under, 1 at 1000 or over
float purdy_decades(float trolands) {
	return clamp(log(max(trolands, 1.0e-30)) / log(10.0), 2.0, 3.0) - 2.0;
}
// `c` the light as the eye takes it (the room's white 1), `cd` the cd/m2 of its 1, `adapting` the room's white's cd/m2
vec3 bezold_bruecke(vec3 c, float cd, float adapting) {
	float y = 0.2126729 * c.x + 0.7151522 * c.y + 0.0721750 * c.z;
	if (!(y > 0.0)) {
		return c;
	}
	float decades = max(purdy_decades(y * cd * pupil_mm2(adapting)) - purdy_decades(min(y, 1.0) * 100.0 * pupil_mm2(100.0)), 0.0);
	if (!(decades > 1.0e-6)) { // (a light at the display's white, the last bits of its sum apart)
		return c;
	}
	vec3 lab = to_oklab(c);
	float chroma = sqrt(lab.y * lab.y + lab.z * lab.z);
	if (!(chroma > 0.0)) {
		return c;
	}
	float h = hue_degrees(lab.z, lab.y);
	float h_red = bb_hue(40);
	float h_violet = bb_hue(0);
	float moved;
	if (h <= h_violet && h >= h_red) {
		float nm = bb_nm_of(h);
		moved = bb_hue_at(clamp(nm + decades * bb_shift_at(nm), 460.0, 660.0));
	} else {
		// the purples: their place from the red end (0) round to the violet (1), each end's rate of hue a decade
		float from_red = h < h_red ? h_red - h : h_red + 360.0 - h;
		float u = from_red / (h_red + 360.0 - h_violet);
		float rate_red = (bb_hue_at(660.0 + 0.1 * bb_shift(40)) - h_red) / 0.1;
		float rate_violet = (bb_hue_at(460.0 + 0.1 * bb_shift(0)) - h_violet) / 0.1;
		moved = h + decades * mix(rate_red, rate_violet, u);
	}
	float r = moved / 57.29577951308232;
	return from_oklab(vec3(lab.x, chroma * cos(r), chroma * sin(r)));
}
// The shoulder: BT.2446-1 Method C's form (linear to a knee, logarithmic past it, continuous in slope: a ln(x / knee -
// c) + b) on a pixel's brightest channel, its hue and chroma kept (Stage 82's way): the room's white at 95 % of the
// display's signal (BT.2408-9 7.7), 1000 eye-whites the display's white, past them flat. Its knee and c solved from them.
const float SHOULDER_KNEE = 0.8585720502515688;
const float SHOULDER_C = 0.9854051373618902;
const float SHOULDER_PEAK = 1000.0;
float shoulder1(float x) {
	if (!(x > SHOULDER_KNEE)) {
		return x;
	}
	if (x >= SHOULDER_PEAK) {
		return 1.0;
	}
	float a = SHOULDER_KNEE * (1.0 - SHOULDER_C);
	return a * log(x / SHOULDER_KNEE - SHOULDER_C) + SHOULDER_KNEE - a * log(1.0 - SHOULDER_C);
}
vec3 shoulder(vec3 c) {
	float brightest = max(c.x, max(c.y, c.z));
	if (!(brightest > SHOULDER_KNEE)) {
		return c;
	}
	return c * (shoulder1(brightest) / brightest);
}
// The whitening (BT.2446-1 6.1.8; request 1267, the user's C): past the room's white (CIELAB L* 100), a light's CIELAB
// chroma lowered by (L* - 100) / (L* at the shoulder's peak - 100), its L* and hue kept, so the brightest light the
// display shows is a grey, as a bright light looks; at or under the room's white nothing changes (D65, sRGB's primaries)
// (Stage 1275, after reading) CIELAB's f is defined for t >= 0; a light the Bezold-Bruecke turn has taken past the
// spectral locus has a negative X or Z, where f's straight part, carried on, grew as t and not as its cube root (589 nm at
// 984 room whites: Z/Zn -14.5 read as f -113, a chroma of 24 500 for some 2 500). Past 0, f is f's own turned about its
// value at 0 (f(-t) = 2 f(0) - f(t)): a signed cube root, continuous and smooth through 0, and so its inverse
float cielab_f1(float t) {
	return t > 0.008856451679035631 ? pow(t, 1.0 / 3.0) : t * 7.787037037037037 + 0.13793103448275862;
}
float cielab_f(float t) {
	return t >= 0.0 ? cielab_f1(t) : 0.27586206896551724 - cielab_f1(-t);
}
float cielab_back1(float f) {
	return f > 0.20689655172413793 ? f * f * f : (f - 0.13793103448275862) / 7.787037037037037;
}
float cielab_back(float f) {
	return f >= 0.13793103448275862 ? cielab_back1(f) : -cielab_back1(0.27586206896551724 - f);
}
vec3 whiten(vec3 c) {
	float y = 0.2126729 * c.x + 0.7151522 * c.y + 0.0721750 * c.z;
	if (!(y > 1.0)) {
		return c;
	}
	float x = 0.4124564 * c.x + 0.3575761 * c.y + 0.1804375 * c.z;
	float z = 0.0193339 * c.x + 0.1191920 * c.y + 0.9503041 * c.z;
	float fx = cielab_f(x / 0.95047);
	float fy = cielab_f(y);
	float fz = cielab_f(z / 1.08883);
	float lightness = 116.0 * fy - 16.0;
	float most = 116.0 * pow(SHOULDER_PEAK, 1.0 / 3.0) - 16.0;
	float share = max(1.0 - (lightness - 100.0) / (most - 100.0), 0.0);
	float wx = 0.95047 * cielab_back(fy + (fx - fy) * share);
	float wz = 1.08883 * cielab_back(fy + (fz - fy) * share);
	return vec3(3.2404542 * wx - 1.5371385 * y - 0.4985314 * wz, -0.9692660 * wx + 1.8760108 * y + 0.0415560 * wz, 0.0556434 * wx - 0.2040259 * y + 1.0572252 * wz);
}
// what the display shows of a light as the eye takes it (linear, at its exposure): Bezold-Bruecke (its cd/m2 the room's
// white's at the lights' level, over the exposure), the whitening, the shoulder, the gamut
vec3 display_light(vec3 c) {
	float adapting = 100.0 * clamp(display_level(), 1.0e-4, 1.0); // (as exposure_target takes it)
	return gamut(shoulder(whiten(bezold_bruecke(c, adapting / max(display_exposure(), 1.0e-6), adapting))));
}

// ---- (Stage 1332, GAME_SPEC §12.5 "A light past the display's white") The eye's glare drawn: CIE 135/1999's veil of
// the light past the display's white, on a pyramid. Its store, the includer's (glare_get, glare_set: a colour at an
// index; glare_head: its head's numbers, GLARE_HEAD of them: each level's weight, the finest's narrower Gaussian's, how
// many levels, the picture's width and height, the two Gaussians' taps):
//   D  each level's light past the white (level 0 the picture's own), its pixels taken from the four by four under them
//      by 1, 3, 3 and 1 eighths each way: the bilinear taking up's own reverse, which keeps where in a pixel a light
//      lies (a mean of the two by two under it moved a light by up to half a coarse pixel: half its veil at 2 degrees);
//   T  a level's light blurred across, by a Gaussian of 1.2 of its pixels (the finest's by one of 0.5 in F too);
//   U  each level's veil (from level 1): its light blurred down too, weighted, and the coarser level's taken up again
//      (bilinear between its pixels' middles; none outside the picture), the last level's alone.
// The veil of a pixel is level 0's so made; its weights optics_glare_fit's (least squares to the reference's
// Gaussians: lab::optics_glare_veil). A host runs each step over each pixel of its level in turn: glare_down from level
// 1 up, glare_across and glare_upward from the last level down to 1, then glare_across and glare_veil at level 0.
const int GLARE_MOST = 12;
const int GLARE_TAPS = GLARE_MOST + 4; // (the head: the weights, the levels, w, h, then the taps)
const int GLARE_REACH = 4;
const int GLARE_FINE_REACH = 2;
const int GLARE_HEAD = GLARE_TAPS + GLARE_REACH + GLARE_FINE_REACH + 2;
int glare_levels() {
	return int(glare_head(GLARE_MOST + 1));
}
int glare_w(int l) {
	return (int(glare_head(GLARE_MOST + 2)) + (1 << l) - 1) >> l;
}
int glare_h(int l) {
	return (int(glare_head(GLARE_MOST + 3)) + (1 << l) - 1) >> l;
}
// where level l begins in D; D's end (T's beginning: one level 0's size, then F's, then U's levels from 1)
int glare_at(int l) {
	int at = 0;
	for (int k = 0; k < GLARE_MOST; k++) {
		if (k >= l) {
			break;
		}
		at += glare_w(k) * glare_h(k);
	}
	return at;
}
int glare_t() {
	return glare_at(glare_levels());
}
int glare_f() {
	return glare_t() + glare_w(0) * glare_h(0);
}
int glare_u(int l) {
	return glare_f() + glare_w(0) * glare_h(0) + glare_at(l) - glare_at(1);
}
// the light past the display's white of a light as the eye takes it: past its brightest channel's 1, the colour scaled
// to it is shown, the rest is its excess
vec3 glare_excess(vec3 c) {
	float b = max(c.x, max(c.y, c.z));
	if (!(b > 1.0)) {
		return vec3(0.0);
	}
	return c * (1.0 - 1.0 / b);
}
// level l's pixel (x, y) of D: the four by four under it, 1, 3, 3 and 1 eighths each way (none outside the picture)
void glare_down(int l, int x, int y) {
	int w = glare_w(l - 1);
	int h = glare_h(l - 1);
	int at = glare_at(l - 1);
	vec3 sum = vec3(0.0);
	for (int j = 0; j < 4; j++) {
		for (int i = 0; i < 4; i++) {
			int u = 2 * x - 1 + i;
			int v = 2 * y - 1 + j;
			if (u >= 0 && u < w && v >= 0 && v < h) {
				float a = i == 0 || i == 3 ? 1.0 : 3.0;
				float b = j == 0 || j == 3 ? 1.0 : 3.0;
				sum = sum + glare_get(at + v * w + u) * (a * b);
			}
		}
	}
	glare_set(glare_at(l) + y * glare_w(l) + x, sum * (1.0 / 64.0));
}
// a Gaussian's tap at d: the head's (of 1.2 pixels to GLARE_REACH, or the fine one's of 0.5 to GLARE_FINE_REACH; each
// over its taps' sum)
float glare_tap(int d, bool fine) {
	int a = d < 0 ? -d : d;
	return glare_head(fine ? GLARE_TAPS + GLARE_REACH + 1 + a : GLARE_TAPS + a);
}
// a row's blur at (x, y) of a w-wide picture at `from`
vec3 glare_row(int from, int w, int x, int y, bool fine) {
	int reach = fine ? GLARE_FINE_REACH : GLARE_REACH;
	vec3 sum = vec3(0.0);
	for (int d = -GLARE_REACH; d <= GLARE_REACH; d++) {
		int u = x + d;
		if (d >= -reach && d <= reach && u >= 0 && u < w) {
			sum = sum + glare_get(from + y * w + u) * glare_tap(d, fine);
		}
	}
	return sum;
}
// and a column's
vec3 glare_column(int from, int w, int h, int x, int y, bool fine) {
	int reach = fine ? GLARE_FINE_REACH : GLARE_REACH;
	vec3 sum = vec3(0.0);
	for (int d = -GLARE_REACH; d <= GLARE_REACH; d++) {
		int v = y + d;
		if (d >= -reach && d <= reach && v >= 0 && v < h) {
			sum = sum + glare_get(from + v * w + x) * glare_tap(d, fine);
		}
	}
	return sum;
}
// level l's pixel across: into T (and at level 0, by the narrower Gaussian, into F)
void glare_across(int l, int x, int y) {
	int w = glare_w(l);
	glare_set(glare_t() + y * w + x, glare_row(glare_at(l), w, x, y, false));
	if (l == 0) {
		glare_set(glare_f() + y * w + x, glare_row(glare_at(0), w, x, y, true));
	}
}
// level l + 1's veil taken up to level l's pixel (x, y): bilinear between its pixels' middles, none outside
vec3 glare_up(int l, int x, int y) {
	if (l + 1 >= glare_levels()) {
		return vec3(0.0);
	}
	int w = glare_w(l + 1);
	int h = glare_h(l + 1);
	int at = glare_u(l + 1);
	float fx = (float(x) + 0.5) * 0.5 - 0.5;
	float fy = (float(y) + 0.5) * 0.5 - 0.5;
	int x0 = int(floor(fx));
	int y0 = int(floor(fy));
	float tx = fx - float(x0);
	float ty = fy - float(y0);
	vec3 sum = vec3(0.0);
	for (int j = 0; j < 2; j++) {
		for (int i = 0; i < 2; i++) {
			int u = x0 + i;
			int v = y0 + j;
			if (u >= 0 && v >= 0 && u < w && v < h) {
				float share = (i == 0 ? 1.0 - tx : tx) * (j == 0 ? 1.0 - ty : ty);
				sum = sum + glare_get(at + v * w + u) * share;
			}
		}
	}
	return sum;
}
// level l's (from 1) pixel down: its veil into U
void glare_upward(int l, int x, int y) {
	int w = glare_w(l);
	vec3 own = glare_column(glare_t(), w, glare_h(l), x, y, false) * glare_head(l);
	glare_set(glare_u(l) + y * w + x, own + glare_up(l, x, y));
}
// level 0's pixel down: its veil
vec3 glare_veil(int x, int y) {
	int w = glare_w(0);
	int h = glare_h(0);
	return glare_column(glare_t(), w, h, x, y, false) * glare_head(0) + glare_column(glare_f(), w, h, x, y, true) * glare_head(GLARE_MOST) + glare_up(0, x, y);
}
// what a pixel shows with its veil: `seen` as it was shown (sRGB), `excess` its own light past the white (its light
// again from it: the excess e of a light c is c (1 - 1 / b), b its brightest channel's, so b = 1 + e's brightest), at
// the display's exposure; where the veil is none, as it was
float glare_linear(float v) {
	return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}
vec4 glare_shown(vec4 seen, vec3 excess, vec3 veil) {
	if (!(veil.x > 0.0 || veil.y > 0.0 || veil.z > 0.0) || !(seen.w > 0.0)) {
		return seen;
	}
	float e = max(excess.x, max(excess.y, excess.z));
	vec3 c = e > 0.0 ? excess * ((1.0 + e) / e) : vec3(glare_linear(seen.x), glare_linear(seen.y), glare_linear(seen.z));
	vec3 t = c + veil;
	// (under the shoulder's knee, and too dim for Bezold-Bruecke's 100 trolands, the display's rules leave a light as it
	// is: shown at once, as display_light would)
	float adapting = 100.0 * clamp(display_level(), 1.0e-4, 1.0);
	float y = 0.2126729 * t.x + 0.7151522 * t.y + 0.0721750 * t.z;
	if (max(t.x, max(t.y, t.z)) <= SHOULDER_KNEE && y * adapting / max(display_exposure(), 1.0e-6) * pupil_mm2(adapting) <= 100.0) {
		return vec4(encode1(t.x), encode1(t.y), encode1(t.z), seen.w);
	}
	vec3 d = display_light(t);
	return vec4(encode1(d.x), encode1(d.y), encode1(d.z), seen.w);
}

// the eye metric (GAME_SPEC §12.2), fitted to the user's marks: CIEDE2000 with lightness weighed double
// (kL 0.5), chroma a third (kC 3), hue a half (kH 2), and a grey shown as a colour counted by chroma's ratio
float eye(vec3 p, vec3 q) {
	float rad = 0.017453292519943295;
	float c1 = sqrt(p.y * p.y + p.z * p.z);
	float c2 = sqrt(q.y * q.y + q.z * q.z);
	float cb7 = pow((c1 + c2) * 0.5, 7.0);
	float g = 0.5 * (1.0 - sqrt(cb7 / (cb7 + 6103515625.0)));
	float a1 = (1.0 + g) * p.y;
	float a2 = (1.0 + g) * q.y;
	float c1p = sqrt(a1 * a1 + p.z * p.z);
	float c2p = sqrt(a2 * a2 + q.z * q.z);
	float h1 = hue_degrees(p.z, a1);
	float h2 = hue_degrees(q.z, a2);
	float dl = q.x - p.x;
	float dc = c2p - c1p;
	float dh = 0.0;
	if (c1p * c2p != 0.0) {
		dh = h2 - h1;
		dh = dh > 180.0 ? dh - 360.0 : (dh < -180.0 ? dh + 360.0 : dh);
	}
	float big_dh = 2.0 * sqrt(c1p * c2p) * sin(dh * 0.5 * rad);
	float lb = (p.x + q.x) * 0.5;
	float cb = (c1p + c2p) * 0.5;
	float hb = h1 + h2;
	if (c1p * c2p != 0.0) {
		hb = abs(h1 - h2) <= 180.0 ? (h1 + h2) * 0.5 : (h1 + h2 < 360.0 ? (h1 + h2 + 360.0) * 0.5 : (h1 + h2 - 360.0) * 0.5);
	}
	float t = 1.0 - 0.17 * cos((hb - 30.0) * rad) + 0.24 * cos(2.0 * hb * rad) + 0.32 * cos((3.0 * hb + 6.0) * rad) - 0.20 * cos((4.0 * hb - 63.0) * rad);
	float u = (hb - 275.0) / 25.0;
	float dth = 30.0 * exp(-u * u);
	float cb7b = pow(cb, 7.0);
	float rc = 2.0 * sqrt(cb7b / (cb7b + 6103515625.0));
	float sl = 1.0 + 0.015 * (lb - 50.0) * (lb - 50.0) / sqrt(20.0 + (lb - 50.0) * (lb - 50.0));
	float sc = 1.0 + 0.045 * cb;
	float sh = 1.0 + 0.015 * cb * t;
	float rt = -sin(2.0 * dth * rad) * rc;
	float vl = dl / (0.5 * sl);
	float vc = dc / (3.0 * sc);
	float vh = big_dh / (2.0 * sh);
	float base = sqrt(max(vl * vl + vc * vc + vh * vh + rt * vc * vh, 0.0));
	float neutral = 8.0 * abs(log((c2 + 8.0) / (c1 + 8.0)));
	return sqrt(base * base + neutral * neutral);
}

// How far apart two of a pixel's colours (linear sRGB, multiples of the room's white) are to the eye (Stage 90): as
// they are shown, at the display's exposure; and where either is brighter than the display, both scaled by the
// brighter one's brightest channel, so that light beyond the display is still told apart by its amount. (The display
// shows such a light at its brightest whatever its amount: a flame fading from 30 to 20 times the room's white was
// no change at all to `gamut` alone, and its pixels kept the corrections their history found at 30 while their
// estimate fell, until the corrections outweighed the light and showed it black: the user's black pixels in a
// fading flame.)
float apart(vec3 a, vec3 b) {
	float e = display_exposure();
	float m = max(1.0, e * max(max(max(a.x, a.y), max(a.z, b.x)), max(b.y, b.z)));
	return eye(lab_of(a * (e / m)), lab_of(b * (e / m)));
}

// ---- one frame of the method

// what a beam traced in a frame is counted as, of the rays' budget (points): a carried vessel's pixels take all
// of it, and what is settling beside it waits until it rests (Stage 33)
const float RAY_POINTS_A_BEAM = 8.0;

// a number in [0, 1) for a pixel and a frame, the same on any machine
float hash01(int x, int y, int frame) {
	uint h = uint(x) * 1973u + uint(y) * 9277u + uint(frame) * 26699u + 911u;
	h = (h ^ (h >> 15u)) * 739982445u;
	h = (h ^ (h >> 12u)) * 695872825u;
	h = h ^ (h >> 15u);
	return float(h >> 8u) / 16777216.0;
}

// the budget: asks above `budget` points a pixel over `pixels` are scaled down, by last frame's total ask
float budget_scale(float asked, float budget, float pixels) {
	return asked > budget * pixels ? budget * pixels / asked : 1.0;
}

// (Stage 495, GAME_SPEC §12.3 "A frame's work under one budget") The rays' budget holds three kinds of work: a
// correction's point, a beam traced (RAY_POINTS_A_BEAM) and a pixel coloured again from its kept beam (its content
// changed, its rays as they were: a liquid's colour, a bath's temperature at each step of the lab). Measured on the M3
// Pro, the tubes in their bath seen six times closer: 60 ns a pixel coloured again, 38 ns a point.
const float RAY_POINTS_A_COLOUR = 2.0;
// the share of the budget the colouring may take (the corrections keep the rest), and the most frames a pixel waits
const float COLOUR_SHARE = 0.75;
const float COLOUR_STRIDE_MOST = 8.0;

// How many frames apart a changed pixel is coloured again: `changed` of them the frame before, the rays' budget `points`
// (both the whole screen's, or both a sample's). A power of two, so a turn at the longest stride is a turn at every
// shorter one (colour_turn): whatever the stride does from frame to frame, no pixel waits COLOUR_STRIDE_MOST frames.
float colour_stride(float changed, float points) {
	float room = max(points * COLOUR_SHARE / RAY_POINTS_A_COLOUR, 1.0);
	return changed <= room ? 1.0 : changed <= 2.0 * room ? 2.0 : changed <= 4.0 * room ? 4.0 : COLOUR_STRIDE_MOST;
}

// (Stage 534) and where the count kept said fewer (a liquid's level drawn anew after a quiet second: none, and 190,000 were
// coloured in one frame): `before`, how many the frame has had come before this one. Past what the stride gives the
// budget's share, the rest wait by the longest, of which every shorter one's turns are a part.
float colour_stride_past(float changed, float points, float before) {
	float stride = colour_stride(changed, points);
	return before >= stride * max(points * COLOUR_SHARE / RAY_POINTS_A_COLOUR, 1.0) ? COLOUR_STRIDE_MOST : stride;
}

// what the colouring takes of the budget at that stride (points): the corrections' budget is less by it
float colour_points(float changed, float points) {
	return min(changed * RAY_POINTS_A_COLOUR / colour_stride(changed, points), points * COLOUR_SHARE);
}

// (Stage 464; Stage 537 here, by tiles and to eight frames, as the colouring's) How many frames apart a pixel whose own
// record's rays moved is traced again: `moved` of them the frame before, `before` of this frame's come before it. At most
// MOVED_A_FRAME a frame (some 2 ms of the full pass on the M3 Pro, 0.45 us each) while each has its turn in eight.
#ifdef OPTICS_MOVED_A_FRAME_ASKED
const float MOVED_A_FRAME = float(OPTICS_MOVED_A_FRAME_ASKED); // (Stage 583) a study's, for a timing or a look alone (the host's LAB_MOVED_A_FRAME)
#else
const float MOVED_A_FRAME = 4096.0;
#endif
float moved_stride(float moved, float before) {
	return before >= MOVED_A_FRAME || moved > 4.0 * MOVED_A_FRAME ? COLOUR_STRIDE_MOST : moved > 2.0 * MOVED_A_FRAME ? 4.0 : moved > MOVED_A_FRAME ? 2.0 : 1.0;
}

// (Stage 583, GAME_SPEC §12.3 "What moves is shown where it is": over another) Whether a pixel looks through a vessel that
// was carried (the scene's carries) and through another that bends the view and stood. What it shows of the two cannot
// be carried: the one went and the other did not, and what is seen of a vessel through another is its rays' to find. Such
// pixels, where the picture carried there is visibly not the one that stood there (CARRIED_APART: something's edge, of
// the one or of the other, crossed the pixel), take their turns apart from the others whose rays moved, by their own
// count (urgent_stride): a carried vessel's own picture goes with it and waits well, what shows through it of another
// does not; and where the two pictures are one, neither's edge is near and the pixel is as right as it was.
bool carried_over_another(Path q) {
	int n = min(int(scene_vec(CARRY_BASE).x), CARRY_MOST);
	if (n <= 0 || q.layers < 2 || q.refractor < 0) {
		return false;
	}
	bool went = false;
	bool stood = false;
	for (int k = 0; k < MAX_LAYERS; k++) {
		if (k >= q.layers) {
			break;
		}
		int packed = k == 0 ? q.l0.body : k == 1 ? q.l1.body : k == 2 ? q.l2.body : q.l3.body;
		int b = body_of(packed);
		if (!(scene_vec(HEADER_VECS + b * BODY_VECS + 5).w > 0.5)) {
			continue; // (it bends no view: what stands in a vessel, a stand, a print)
		}
		bool carried = false;
		for (int j = 0; j < CARRY_MOST; j++) {
			if (j >= n) {
				break;
			}
			vec4 c = scene_vec(CARRY_BASE + 1 + j);
			carried = carried || (int(c.x) == b && !(c.w > CARRY_FRESH - 0.5 && c.w < CARRY_FRESH + 0.5)); // (Stage 1737: one traced afresh stood)
		}
		went = went || carried;
		stood = stood || !carried;
	}
	return went && stood;
}

// (Stage 1429, "What moves is shown where it is": reshaped) Whether the body that bends a pixel's view is one whose size
// changed and whose outline has moved by more than a pixel within the scenes kept (the scene's carries of no distance, their
// w 1: a balloon filling). A pixel of it last stepped as far back as that or further (carry_behind) is marked by the carry
// (CARRIED_APART): what it shows is no picture of the body now, and it takes the over-another class's turns and its fill
// until traced
bool carried_reshaped(Path q) {
	int n = min(int(scene_vec(CARRY_BASE).x), CARRY_MOST);
	for (int j = 0; j < CARRY_MOST; j++) {
		if (j >= n) {
			break;
		}
		vec4 c = scene_vec(CARRY_BASE + 1 + j);
		if (c.w > 0.5 && c.w < 1.5 && int(c.x) == q.refractor) {
			return true;
		}
	}
	return false;
}

// (Stage 1759) one slipped from its turned body (carry_slipped), by the frame's own count of them alone (before): at once
// within MOVED_A_FRAME, past it one in COLOUR_STRIDE_MOST (no other's stride moves by them, nor theirs by the frames before)
float slipped_stride(float before) {
	return before >= MOVED_A_FRAME ? COLOUR_STRIDE_MOST : 1.0;
}

// Their stride: as moved_stride's by their count, each frame's share of them MOVED_A_FRAME at the most; a frame that finds
// more than the count foresaw (past the stride's share of them) takes the rest by the longest.
float urgent_stride(float moved, float before) {
	float by = moved > 4.0 * MOVED_A_FRAME ? COLOUR_STRIDE_MOST : moved > 2.0 * MOVED_A_FRAME ? 4.0 : moved > MOVED_A_FRAME ? 2.0 : 1.0;
	return before >= by * MOVED_A_FRAME ? COLOUR_STRIDE_MOST : by;
}

// (Stage 583, "What moves is shown where it is": over another) Whether it is the turn of a pixel of the over-another class:
// pixel by pixel, not by tile, one in `stride` at each frame on a lattice that spreads them evenly (the cells' x plus
// 1, 2 or 3 times their y: a checkerboard; rows two apart; rows three apart, the turns' nearest ones at most two cells
// away), so a pixel that waits has a pixel traced this frame beside it, whose picture it takes (the fill, the GPU's
// resample pass's mode 4), where in tiles it waited among a column of its kind. The GPU traces the pixels a turn leaves
// in a packed list (lean_leave): scattered turns cost no more than tiles' there.
bool interleaved_turn(int cx, int cy, int frame, float stride) {
	int by = stride > 6.0 ? 8 : stride > 3.0 ? 4 : stride > 1.5 ? 2 : 1;
	if (by <= 1) {
		return true;
	}
	int shear = by == 2 ? 1 : by == 4 ? 2 : 3;
	return ((cx + shear * cy + frame) % by + by) % by == 0;
}

// Whether it is the turn of the pixel's tile (BATCH_TILE, as the corrections' batches: on the GPU a group of pixels
// runs as long as its slowest, so turns scattered pixel by pixel save nothing), one frame in `stride`.
bool colour_turn(vec2 p, int frame, float stride) {
	uint turn = uint(int(p.x) / BATCH_TILE_X) * 1664525u + uint(int(p.y) / BATCH_TILE_Y) * 1013904223u;
	turn = (turn ^ (turn >> 16u)) * 2146121005u;
	turn = turn ^ (turn >> 15u);
	return stride <= 1.0 || (turn + uint(frame)) % uint(stride) == 0u;
}

// (Stage 549) Whether a pixel with no record of its own shows what is there but for its content: as deep a liquid and as
// much glass, within a fiftieth. One given its place in the pool since it settled (the pool grown, a panel shut) is traced
// when its content next changes, and 118,000 of them were in one frame, 62 ms: they take turns as those whose rays moved.
// One newly covered showed the wall, or another body: not alike, stepped at once.
bool looks_alike(Path q, vec4 key) {
	return abs(key.x - q.key.x) <= 0.01 + 0.02 * abs(q.key.x) && abs(key.y - q.key.y) <= 0.01 + 0.02 * abs(q.key.y);
}

// Whether a pixel is one coloured again in turns: its content changed (its key moved, its history going on) while its
// kept record is its own for the shape it looks through, and holds. One whose rays may have moved (another shape, or
// what lies there changed on rows they pass), one newly covered (the record another's), a history starting again: not;
// those are stepped at once. (It writes: a record that holds through a change takes the change's tag here.)
// (Stage 537) So (1); or whether it is one to be traced again in turns (2): its record its own, and what its rays found
// has moved (moved_stride). Neither: 0, stepped now. (Stage 665) One an opaque thing covers now, or covered (ENDED_KEY):
// stepped now, for nothing of the one is the other's.
int record_waits(Path q, vec4 key) {
	if (kept_slot < 0 || key.x == -1.0 || key.x <= ENDED_KEY || q.key.x <= ENDED_KEY || (key.x == q.key.x && key.y == q.key.y && key.z == q.key.z && key.w == q.key.w)) {
		return 0;
	}
	vec4 head = kept_vec(kept_slot);
	float pixel = floor(q.x) + 1920.0 * floor(q.y);
	if (!record_stands(q, head, pixel)) {
		return (head.z == pixel && head.w > 0.5) || looks_alike(q, key) ? 2 : 0;
	}
	// Its record is carried through a change of what lies in the bodies it looks through, as its step carries it
	// (beam_means, Stage 33 and 248): a record stands through a change only as the change is met, for it is held by the
	// scene's tag before this one and the rows this change touched. A pixel that waited through two would lose it, and
	// be traced again. Where the rows its rays pass are not touched the record takes the new tag, and the pixel waits; where
	// they are (its rays moved), or where a change was missed, nothing is written and it is stepped now.
	return record_lies(q, head);
}
bool colour_waits(Path q, vec4 key) {
	return record_waits(q, key) == 1;
}

// whether what a pixel asks (`asks` points) waits this frame: under a whole batch after the budget's scale, and the frame
// not its tile's turn for one. What waits while its tile's most asking pixel does: a smaller ask's turns are among a
// greater's
bool asks_wait(float asks, vec2 p, int frame, float scale) {
	float scaled = asks * scale;
	if (scaled >= float(LEAST_BATCH)) {
		return false;
	}
	float turn = hash01(int(p.x) / BATCH_TILE_X + 7919, int(p.y) / BATCH_TILE_Y + 104729, frame);
	return !(turn < scaled / float(LEAST_BATCH));
}

// (Stage 550, GAME_SPEC §12.3 "A tile at rest") What the squares over a part of the screen (from lo to hi) say of
// themselves, as one number, with how often the limits on the rays were lifted and how far a lift has been taken up: while
// it is the same, a pixel there looks through what it did (path_of), and one found with nothing to do has nothing to do.
// 0: not said (a scene laid out by no compose, squares too small to be asked one by one); such a part never rests.
uint squares_told(vec2 lo, vec2 hi) {
	vec4 grid = scene_vec(5);
	int c0 = clamp(int(floor((lo.x - grid.x) / grid.z)), 0, GRID_COLS - 1);
	int c1 = clamp(int(floor((hi.x - grid.x) / grid.z)), 0, GRID_COLS - 1);
	int r0 = clamp(int(floor((lo.y - grid.y) / grid.z)), 0, GRID_ROWS - 1);
	int r1 = clamp(int(floor((hi.y - grid.y) / grid.z)), 0, GRID_ROWS - 1);
	if (c1 - c0 > 1 || r1 - r0 > 3) {
		return 0u;
	}
	uint told = 2166136261u;
	for (int k = 0; k < 8; k++) {
		int c = c0 + k - 2 * (k / 2);
		int r = r0 + k / 2;
		if (c > c1 || r > r1) {
			continue;
		}
		int square = r * GRID_COLS + c;
		vec4 v = scene_vec(SQUARES_BASE + square / 2);
		bool second = square - 2 * (square / 2) == 1;
		uint a = uint(int(second ? v.z : v.x));
		uint b = uint(int(second ? v.w : v.y));
		if (a == 0u && b == 0u) {
			return 0u;
		}
		told = (told ^ a) * 16777619u;
		told = told ^ (told >> 13u);
		told = (told ^ b) * 3266489917u;
		told = told ^ (told >> 16u);
	}
#ifdef OPTICS_LIMITS_TAG
	told = (told ^ uint(int(OPTICS_LIMITS_TAG))) * 16777619u;
	told = (told ^ uint(int(OPTICS_LIFT_SHARE * 1048576.0))) * 16777619u;
	told = told ^ (told >> 15u);
#endif
	// (Stage 564) and whether it has taken up the last slight move of the rays, and the tiles over it and to its left, whose
	// corners it shares
	if (scene_vec(STOOD_BASE + 1).w > 0.0) {
		for (int k = 0; k < 4; k++) {
			vec2 tile = vec2(lo.x + 0.5 - float(BATCH_TILE_X * (k - 2 * (k / 2))), lo.y + 0.5 - float(BATCH_TILE_Y * (k / 2)));
			told = (told ^ (lift_place(tile) < 1.0 - scene_vec(STOOD_BASE + 1).w ? 5u : 3u)) * 16777619u;
		}
	} else {
		for (int k = 0; k < 4; k++) {
			told = (told ^ 5u) * 16777619u;
		}
	}
	told = told ^ (told >> 15u);
	return told == 0u ? 1u : told;
}
// the tile (BATCH_TILE) pixel p is in
uint tile_told(vec2 p) {
	vec2 lo = vec2(float(BATCH_TILE_X * (int(p.x) / BATCH_TILE_X)), float(BATCH_TILE_Y * (int(p.y) / BATCH_TILE_Y)));
	return squares_told(lo, vec2(lo.x + float(BATCH_TILE_X), lo.y + float(BATCH_TILE_Y)));
}

// Whether a pixel's step this frame would leave it as it is: its content as it was, what it asks (`aux.z`, as its last
// step left it: the caller's to know that no batch came since) under a whole batch after the budget's scale, and this
// frame not its tile's turn for one (step_pixel's own rule). Seen close, most pixels of a vessel wait so for many
// frames, and each was stepped at every one to find that out.
bool step_idle(Path q, vec4 key, vec4 aux, vec2 p, int frame, float scale) {
	if (aux.z <= 0.0 || key.x != q.key.x || key.y != q.key.y || key.z != q.key.z || key.w != q.key.w) {
		return false;
	}
	return asks_wait(aux.z, p, frame, scale);
}

// (Stage 233, GAME_SPEC §12.2 "Bubbles cached as two colours") A pixel is stepped in the mean scene, and settles as
// any does; the bubbles it looks through are drawn when it is shown, at the frame's phase (display_phase), from the two
// colours its state keeps. The light is affine in a layer's haze at every step of its way to the eye (what is in front
// passes a share of it and adds its own; colour from spectrum is a sum), so the two hold whatever lies in front: a
// coloured liquid, a lens, a thermal camera's long-wave signal (its palette is the display's, after).
OPTICS_THREAD float display_phase = -1.0;
OPTICS_THREAD bool bubble_moved = false; // (the phase moved this frame: a settled pixel with bubbles is shown again)

// exp(a) - 1, kept exact where a is small
float exp_less_one(float a) {
	return abs(a) < 1.0e-4 ? a * (1.0 + 0.5 * a) : exp(a) - 1.0;
}

// what a pixel's bubbles add to it at the display's phase: X = exp(-(drawn - mean) chord), the extra light its layer
// lets through; 1 in the mean, exp(mean chord) with none; its light a straight line in X between the two it keeps
// (Stage 314, GAME_SPEC §12.5 "A flame moves") what a pixel's flame adds at the display's phase: its light a straight
// line between its two colours (none of the flame, and its mean) in R, its flame's columns at the phase where it sees
// it over their mean, each channel weighed by its light (the visible's luminance; the long-wave its hot gas alone). Its
// light is a sum of what each channel adds, so R is exact where one channel is all it sees; (Stage 498) where they mix, an R
// for each of CIE X, Y and Z, each channel weighed by its own: its brightness and its hue
vec3 flame_shown(PixelState s, int body) {
	int at = HEADER_VECS + body * BODY_VECS;
	vec4 cycle = scene_vec(at + FLAME_CYCLE);
	if (!(cycle.y > 0.0)) {
		return vec3(0.0);
	}
	vec4 rect = scene_vec(at);
	vec4 more = scene_vec(at + 2);
	vec4 weights = scene_vec(4).w > 0.5 ? vec4(0.0, 0.0, 0.0, 1.0) : scene_vec(at + FLAME_WEIGHTS); // (the debug infrared view: the long-wave)
	float half_w = max(rect.z * 0.5, 1.0e-3);
	float from_axis = s.tap.x - (rect.x + rect.z * 0.5);
	float up = (rect.y + rect.w - s.tap.y) / max(rect.w, 1.0e-3);
	if (abs(from_axis) > half_w || up < 0.0 || up > 1.0) {
		return vec3(0.0);
	}
	float row_half = more.y > 3.5 ? field_row_half(half_w, up, scene_vec(at + 1).z) : half_w; // (Stage 382)
	up = field_up(up, more.y);
	float fx = clamp(field_across(from_axis, row_half, more.y) * float(FIELD_X) - 0.5, 0.0, float(FIELD_X - 1));
	float fz = clamp(up * float(FIELD_Z) - 0.5, 0.0, float(FIELD_Z - 1));
	int i = min(int(fx), FIELD_X - 2);
	int j = min(int(fz), FIELD_Z - 2);
	int start = int(more.x + 0.5);
	vec4 mean = field_quad(start, 0, i, j, fx - float(i), fz - float(j));
	float m = dot(weights, none_under(mean));
	if (!(m > 0.0)) {
		return vec3(0.0);
	}
	field_factors(display_phase * cycle.y, bubble_span * cycle.y);
	vec4 now = none_under(mean + field_waves(start, i, j, fx - float(i), fz - float(j)));
	float r = dot(weights, now) / m;
	vec3 d = vec3(s.anim.x, s.anim.y, s.anim.z);
	if (more.y > 3.5) {
		// (Stage 369) a cloud's: its light a straight line in its haze, 1 - exp(-depth), its depth's over its mean's
		r = (1.0 - exp(-dot(weights, now) * more.w)) / max(1.0 - exp(-m * more.w), 1.0e-9);
	} else if (!(scene_vec(4).w > 0.5)) {
		vec4 wx = scene_vec(at + FLAME_X);
		vec4 wz = scene_vec(at + FLAME_Z);
		float x = (0.4124564 * d.x + 0.3575761 * d.y + 0.1804375 * d.z) * (1.0 - dot(wx, now) / max(dot(wx, none_under(mean)), 1.0e-30));
		float y = (0.2126729 * d.x + 0.7151522 * d.y + 0.0721750 * d.z) * (1.0 - r);
		float z = (0.0193339 * d.x + 0.1191920 * d.y + 0.9503041 * d.z) * (1.0 - dot(wz, now) / max(dot(wz, none_under(mean)), 1.0e-30));
		return to_linear_srgb(vec3(x, y, z));
	}
	return d * (1.0 - r);
}

vec3 bubbles_shown(PixelState s) {
	if (display_phase < 0.0 || s.anim.w < 0.5 || !(s.tap.w > 0.0)) {
		return vec3(0.0);
	}
	int body = int(s.anim.w + 0.5) - 1;
	if (scene_vec(HEADER_VECS + body * BODY_VECS + 2).y > 2.5 && scene_vec(HEADER_VECS + body * BODY_VECS + 1).x > 4.5) {
		return flame_shown(s, body); // (Stage 314)
	}
	float chord = s.tap.w;
	float held = held_at(HEADER_VECS + body * BODY_VECS, s.tap.y);
	float mean = animated_at(body, s.tap.x, s.tap.y, chord, held);
	if (!(mean * chord > 0.0)) {
		return vec3(0.0);
	}
	float phase_was = bubble_phase;
	bubble_phase = display_phase;
	bubble_sigma = s.tap.z;
	bubbles_forget();
	float drawn = bubbles_seen(body, s.tap.x, s.tap.y, chord, held);
	bubbles_forget();
	bubble_sigma = -1.0;
	bubble_phase = phase_was;
	// (Stage 316) a thick layer (a held-up precipitate's: its mean chord some hundreds) would overflow single precision
	// past 88 and show black (inf / inf): past 30 the same line as exp(-drawn chord) - exp(-mean chord), its
	// denominator's exp(-mean chord) under 1e-13
	float thick = mean * chord;
	float t = thick > 30.0 ? exp(-drawn * chord) - exp(-thick) : exp_less_one(-(drawn - mean) * chord) / exp_less_one(thick);
	return vec3(s.anim.x, s.anim.y, s.anim.z) * t;
}

// a pixel whose content is the same and which asked for nothing last frame has nothing to do: its state
// and what it shows stay as they are (the GPU then neither reads its history nor writes anything; one with bubbles
// is shown again while the phase moves)
bool done(Path q, vec4 key, vec4 aux) {
	return key.x == q.key.x && key.y == q.key.y && key.z == q.key.z && key.w == q.key.w && aux.z == 0.0;
}

// A pixel's history: its mean difference from the fixed estimate (d, over its points), the noise of its batches
// against it, how many frames it has had
struct History {
	vec3 d;
	float points;
	float noise;
	float frames;
};

// a batch's estimate est (linear sRGB, took points) taken into the history h, the fixed estimate being prox
History history_take(History h, vec3 prox, vec3 est, float took) {
	History next = h;
	if (h.points >= 1.0) {
		float dev = apart(prox + h.d, est);
		float trial = dev * dev / (1.0 / took + 1.0 / h.points);
		next.noise = h.frames >= 1.0 ? h.noise + (trial - h.noise) / min(h.frames + 1.0, 16.0) : trial;
	}
	next.d = (h.d * h.points + (est - prox) * took) / (h.points + took);
	next.points = min(h.points + took, 4096.0);
	next.frames = min(h.frames + 1.0, 256.0);
	return next;
}

// p is the pixel's centre; scale from budget_scale
PixelState step_pixel(Path q, PixelState s, vec2 p, int frame, float scale) {
	vec3 d = vec3(s.hist.x, s.hist.y, s.hist.z);
	float points = s.hist.w;
	vec3 prox = vec3(s.prox.x, s.prox.y, s.prox.z);
	float drift = s.prox.w;
	float noise = s.aux.x;
	float frames = s.aux.y;
	float spent = 0.0;
	// the content changed: the fixed estimate again, and whether the history still holds
	Cuts cuts = cuts_of(q);
	// A pixel read by its own rays (Stage 29) traces its beam once for both: the fixed estimate, and with it the
	// frame's batch, which is then the least batch whatever is asked (its rays are the cost, and a pixel whose
	// content keeps changing has them every frame).
	bool both = false;
	vec3 early = vec3(0.0);
	corrections_taken = 0;
	float seed = fract(0.7548776662 * p.x + 0.56984029 * p.y);
	float moving_point = fract(seed + 0.6180339887 * float(frame % 8192));
	bool kept_whole = false;
	beam_deferred = false;
	record_moved = false;
	beam_held = false;
	beam_one_way = false;
	bubbles_for(q); // (Stage 233: where its bubbles are read)
	bool changed = s.key.x != q.key.x || s.key.y != q.key.y || s.key.z != q.key.z || s.key.w != q.key.w;
	// whether it is read by its beam: in the pass over what bends, every pixel; in the screen's pass, none; in the
	// reference, one read by its own rays (Stage 29)
#if defined(OPTICS_BEAM_PASS)
	bool by_beam = true;
#elif defined(OPTICS_SCREEN_PASS)
	bool by_beam = false;
#else
	bool by_beam = beamed(q);
#endif
	int n = 0;
	vec4 anim = s.anim;
	vec4 tap = s.tap;
	vec3 now = vec3(0.0);
	bool held_now = false;
	bool one_way_now = false;
	bool deferred_now = false;
	int taken_now = 0;
	float want = 0.0;
	// (Stage 221) Its beam is read at one place, in one of two parts: the first, where its content changed, reads
	// the fixed estimate and a batch with it; the second the frame's batch alone, where it has one the first did not
	// bring. A pass's cost on the GPU follows the size of its code, and each place a function is called is a copy of
	// it: the beam's reading at two places was two copies of its tracing and its corrections
	// (docs/TDD_221_CLOSE_UP_COST.md). (Stage 233) Between the two, where its content changed and its light passes a
	// bubbly body, the fixed estimate once more with none of that body's bubbles: the second of its two colours (GAME_SPEC
	// §12.2), its kept beams recoloured, nothing traced again, and what the first read set about its beams left as it set it.
	Path lit = q; // (Stage 314: a flame's path while its second colour is read without it)
	float ratio_since = 0.0; // (Stage 622: the second colour by ratio, its changes since an exact read; 0: read)
	vec3 ratio_none = vec3(0.0);
	for (int part = 0; part < 3; part++) {
		bool read = false;
		int read_n = LEAST_BATCH;
		int read_rays = 1;
		if (part == 0) {
			read = changed && by_beam;
			if (changed) {
				tap_on = true; // (Stage 233: the bubbly body its light passes, noted as its estimate is read)
				tap_reset();
			}
		} else if (part == 1) {
			// (Stage 314) a moving flame its layers glow with: its cache's body, seen where the pixel is
			int flame = changed ? flame_in(q) : -1;
			if (flame == -2 || (flame >= 0 && tap_body >= 0 && tap_body != flame)) {
				tap_many = true;
			} else if (flame >= 0 && tap_body < 0) {
				tap_body = flame;
				tap_sum = vec4(q.x, q.y, q.x * q.x + q.y * q.y, 1.0);
				tap_count = 1.0;
			}
			if (!(changed && tap_body >= 0 && !tap_many && tap_count > 0.0)) {
				continue;
			}
#if defined(OPTICS_SECOND_COLOUR) && OPTICS_SECOND_COLOUR == 0
			continue; // (Stage 610: LAB_SECOND_COLOUR=0, for timing alone: no second colour read)
#endif
			if (flame >= 0) {
				lit = q;
				q = path_without(q, flame);
			}
			held_now = beam_held;
			one_way_now = beam_one_way;
			deferred_now = beam_deferred;
			taken_now = corrections_taken;
			force_body = tap_body;
			force_w = 0.0;
			read = by_beam;
			read_n = 0;
			// (Stage 622) where its beam was kept (its colour alone changed) and its bubbly body is the one its last second
			// colour was of, that colour times the first's change, new over old in each colour: no band's light read again,
			// while its changes since one read exactly count less than SECOND_RATIO_MOST (their count in anim.w's fraction, sixty-fourths:
			// what reads it rounds it away). Held to the exact colour by O51 (docs/TDD_622_SECOND_COLOUR_BY_RATIO.md).
			ratio_since = 0.0;
			float since = floor(fract(s.anim.w) * 64.0 + 0.5);
			vec3 was = vec3(s.prox.x, s.prox.y, s.prox.z);
			bool lit_both = was.x > 0.0 && was.y > 0.0 && was.z > 0.0 && now.x > 0.0 && now.y > 0.0 && now.z > 0.0;
			// (each change counts one, and one more for each hundredth its most changed colour moved by, in its log: what a
			// ratio misses grows with how far the colour has gone since its exact read)
			float units = lit_both ? 1.0 + floor(max(max(abs(log(now.x / was.x)), abs(log(now.y / was.y))), abs(log(now.z / was.z))) / SECOND_RATIO_STEP) : 64.0;
			if (flame < 0 && held_now && int(s.anim.w + 0.5) == tap_body + 1 && lit_both && since + units < float(SECOND_RATIO_MOST)) {
				ratio_since = since + units;
				ratio_none = vec3((was.x + s.anim.x) * (now.x / was.x), (was.y + s.anim.y) * (now.y / was.y), (was.z + s.anim.z) * (now.z / was.z));
				read = false;
#ifdef OPTICS_RATIO_STUDY
				read = OPTICS_RATIO_STUDY != 0 && by_beam; // (O51: the exact colour read as well, to be held to it)
				ratio_none = OPTICS_RATIO_SKEW * ratio_none; // (O51's self-test: a quarter too bright)
#endif
			}
		} else if (n > 0 && !both) {
			corrections_taken = 0;
			read = by_beam;
			read_n = n;
			read_rays = n == PROXY_POINTS && moving_point == 0.5 ? 0 : 1;
		}
		BeamPair pair;
		pair.fixed_estimate = vec3(0.0);
		pair.moving = vec3(0.0);
		if (read) {
			pair = beam_means(q, read_n, moving_point, cuts, 0.0, 1.0, false, read_rays, part < 2);
		}
		if (part == 1) {
			vec3 none = ratio_since > 0.0 && !read ? ratio_none : (read ? to_linear_srgb(pair.fixed_estimate) : batch(q, PROXY_POINTS, 0.5, cuts));
#ifdef OPTICS_RATIO_STUDY
			if (OPTICS_RATIO_STUDY != 0) {
				OPTICS_RATIO_HOOK(ratio_since > 0.0 ? apart(ratio_none + d, none + d) : -1.0, ratio_since);
				none = ratio_since > 0.0 ? ratio_none : none;
			}
#endif
			beam_held = held_now;
			beam_one_way = one_way_now;
			beam_deferred = deferred_now;
			corrections_taken = taken_now;
			force_body = -1;
			force_w = 1.0;
			q = lit; // (Stage 314: its flame lit again)
			vec4 m = tap_sum * (1.0 / tap_count);
			float spread = max(m.z - m.x * m.x - m.y * m.y, 0.0); // (where its rays meet the body, px^2)
			float cm_a_px = scene_vec(HEADER_VECS + tap_body * BODY_VECS + 1).y;
			anim = vec4(none.x - now.x, none.y - now.y, none.z - now.z, float(tap_body + 1) + ratio_since / 64.0);
			tap = vec4(m.x, m.y, cm_a_px * sqrt(1.0 + spread), m.w);
			continue;
		}
		if (part == 0) {
			if (changed) {
				if (read) {
					now = to_linear_srgb(pair.fixed_estimate);
					early = to_linear_srgb(pair.moving);
					both = true;
				} else {
					now = batch(q, PROXY_POINTS, 0.5, cuts);
				}
				tap_on = false;
				anim = vec4(0.0);
				tap = vec4(0.0);
				spent = spent + float(PROXY_POINTS + cuts.count);
				bool keep = false;
				bool plain = false;
				// Its rays go as they went, all of them one way, and what its batches found beyond the estimate is less
				// than an eye sees (Stage 33): a pixel that is its estimate. A change of colour leaves it so: what it
				// found is carried on in proportion to the light there is now, and it keeps its points. So a liquid that
				// changes colour at every step (a reaction) starts again only the histories of pixels whose rays part (a
				// rim shows more of the wall as its liquid darkens: that is found again), not every pixel of its vessel.
				// (Stage 1905) So is one carried from a view's anchor (its key's shape parts none: -2) that no beam reads: nothing bends
				// it, its estimate is read where it is now, and what the anchor's batches found beyond theirs about it was nothing seen.
				// The anchor's mean across an edge is not the edge, which took a thin line's whole history at every zoom (O20).
				plain = ((beam_held && beam_one_way) || (s.key.x == -2.0 && !by_beam)) && points >= SETTLED_POINTS && apart(prox, prox + d) < 1.0;
				// (Stage 77) A pixel read by its own rays whose beam was traced again, its rays having moved (what lies in its
				// vessel changed on rows they pass: a pile's surface sweeping slowly across it), starts again: what its
				// corrections found was found along the rays it had, and kept by the drift rule (a small change of its
				// estimate, a frame at a time) they stood over its new estimate, its history settled, and nothing asked
				// for more: a slowly lowered pile left its old shape behind (the user's ghost, docs/TDD_77_GHOST.md).
				// (Stage 377) Not one traced again whose rays came out as they were and brought what they brought (what changed
				// was on rows they pass, and not where they go: a thermometer's column creeping beside them in its beaker, a
				// heap they pass over), and what its corrections found beyond its estimate less than an eye sees: that stands as
				// it was. (Not one whose corrections found what its beam does not, a thin line across it: their own rays, not
				// its beam's, may have crossed what changed, and kept, it stood visibly apart from the truth in Le Chatelier's
				// tubes; nor one whose estimate moved, the colour along its rays changed: TDD 377 §5.)
				bool same_now = beam_same && prox.x == now.x && prox.y == now.y && prox.z == now.z && apart(prox, prox + d) < 1.0;
				bool rays_moved = both && !beam_held && !same_now;
				// (Stage 440) A settled pixel whose rays moved and whose estimate did not (under a quarter of what an eye
				// sees: a dissolving heap drawn anew by a 64th of a pixel under rays that pass it) has its history halved,
				// not started again: what its corrections found along its old rays weighs half, and its fresh points take
				// it over as they come (a rim whose corrections reach far found again in some frames, not at once). (Stage 316)
				// One not settled (young) that has taken a batch since its rays last moved (a bed's heap and its lying shape
				// move on neighbouring frames: its half point is a batch's), its estimate moved by under a hundredth, keeps
				// what its corrections found at the weight of one point (then half of one), which the next frame's fresh
				// points outweigh: a sludge's bed growing by a 64th of a
				// pixel every few frames had its pixels started again before they settled, each showing its fixed estimate
				// alone for a frame (12 % of the light from the truth at the bed's edge, a row off), the edge jumping and coming
				// back. (One whose rays move at every frame, beside a carried tube, takes no batch between: the third frame, it starts again)
				bool young = points < SETTLED_POINTS;
				float moved_by = apart(prox, now);
				// (Stage 1241) One whose rays moved at its tile's turn to a slight move of an index (Stage 564: a liquid's surface
				// drawn anew by a fraction of a pixel) has its history halved too, however far its estimate moved: it waited,
				// idle, while the colour along its rays changed, and that change came with the turn; one stepped every frame
				// took the colour by the drift rule and the turn's move as a halving (kept.1 on 946: started again, its young
				// history a frame's noise redder than the fresh run's)
				float waited = scene_vec(STOOD_BASE + 3).x;
				float waits_now = max(scene_vec(STOOD_BASE + 1).w, 0.0);
				float first = lift_first(vec2(q.x, q.y));
				bool bent_turn = waited > 0.0 && !(first < 1.0 - waited) && first < 1.0 - waits_now;
				bool halved = rays_moved && (bent_turn || (young ? points >= 0.75 && moved_by < 0.01 : moved_by < 0.25));
				rays_moved = rays_moved && !halved;
				if (s.key.z == q.key.z && points > 0.0) {
					float moved = apart(prox, now);
					drift = drift + moved;
					keep = (drift <= DRIFT_MOST && !rays_moved) || plain;
					if (keep && plain) {
						float was = 0.2126 * prox.x + 0.7152 * prox.y + 0.0722 * prox.z;
						float is = 0.2126 * now.x + 0.7152 * now.y + 0.0722 * now.z;
						d = d * (was > 1.0e-6 ? clamp(is / was, 0.0, 4.0) : 1.0);
						drift = min(drift, DRIFT_MOST);
					} else if (keep) {
						points = halved && young ? (points >= 2.0 ? 1.0 : 0.5) : points * pow(0.5, moved) * (halved ? 0.5 : 1.0);
						frames = min(frames, SETTLED_FRAMES);
					}
				}
				if (!keep) {
					d = vec3(0.0);
					points = 0.0;
					drift = 0.0;
					noise = 0.0;
					frames = 0.0;
				}
				prox = now;
			}
			// points by need
			want = 0.0;
			if (points < 1.0 || frames < SETTLED_FRAMES) {
				want = max(FRESH_POINTS - points, 2.0);
			} else {
				want = max(max(noise / (TARGET * TARGET) - points, SETTLED_POINTS - points), 0.0);
			}
			want = min(want, MOST_POINTS);
			// a batch is never under LEAST_BATCH points, so what is asked is what it costs: a whole batch, or (for
			// less than a point) the chance of one; under a budget, a batch is drawn with the chance that keeps the
			// points spent to the points the budget allows
			float ask = want < 1.0 ? want * float(LEAST_BATCH) : max(want, float(LEAST_BATCH));
			// A pixel whose rays all go one way is nearly its estimate already; one whose rays part (a rim, a surface) is
			// not what it should be until its corrections come. Under a budget those have theirs first (Stage 33): the
			// first asks an eighth of what it wants, until its batches show a need. With asks to spare each has what it asks.
			if (kept_slot >= 0) {
				vec4 record = kept_vec(kept_slot);
				float kind = kept_vec(kept_slot + 1).w;
				// (not one whose batches have shown that it is not: a thin bright line across it, which its beam's
				// footprint misplaces a little, is found by its corrections alone, and it asks as a rim does)
				bool in_need = points >= 2.0 * float(LEAST_BATCH) && noise / (TARGET * TARGET) > points;
				if (record.w > 0.5 && record.z == floor(q.x) + 1920.0 * floor(q.y) && kind - (kind > 7.5 ? 8.0 : 0.0) > 3.5 && !in_need) {
#ifdef OPTICS_ONE_WAY_ASKED
					ask = ask * 0.125 * float(OPTICS_ONE_WAY_ASKED); // (Stage 465, a study's knob: LAB_ONE_WAY) the eighths it asks: 0, none
#else
					ask = ask * 0.125;
#endif
				}
			}
			float scaled = ask * scale;
			float chance = hash01(int(p.x), int(p.y), frame);
			// Whether it has a batch this frame, where the budget gives fewer than one to each: by its tile of the screen
			// (BATCH_TILE), not by itself. On the GPU pixels run in groups, each waiting for the one with most to do: batches
			// scattered pixel by pixel leave every group waiting, and a budget that halves the batches halves nothing.
			// Tile by tile, a group has batches or has none, and a frame costs what its budget allows (Stage 33). Each
			// pixel still has its batch as often.
			float turn = hash01(int(p.x) / BATCH_TILE_X + 7919, int(p.y) / BATCH_TILE_Y + 104729, frame);
			n = scaled >= float(LEAST_BATCH) ? int(floor(scaled + chance)) : (turn < scaled / float(LEAST_BATCH) ? LEAST_BATCH : 0);
			want = ask;
			kept_whole = beam_held;
			if (both && kept_whole) {
				both = false; // its beam was kept: the batch, if it needs one, is read from the record
			}
			if (both) {
				// (a pixel whose rays have just moved is its beam's reading alone this frame: beam_means, Stage 33)
				n = LEAST_BATCH;
				if (beam_deferred) {
					n = 0;
				}
			}
#ifdef OPTICS_BATCH_MOST_ASKED
			n = min(n, OPTICS_BATCH_MOST_ASKED); // (Stage 221) LAB_BATCH_MOST: a frame's batch at most so many bands, for timing alone
#endif
			continue;
		}
		if (n <= 0) {
			break;
		}
		vec3 est = early;
		if (!both) {
			est = read ? to_linear_srgb(pair.moving) : batch(q, n, moving_point, cuts);
		}
		spent = spent + float(n + cuts.count);
		// what the batch adds to the history: its bands, or, read by its own rays, the corrections it took
		float took = float(n);
		if (corrections_taken > 0) {
			took = float(corrections_taken);
		}
#ifdef OPTICS_CORRECTIONS_APART
		if (corrections_pending(est, took)) {
			break; // (Stage 221: its history takes the estimate once the rays put apart are traced: the host's finishing pass)
		}
#endif
		History h;
		h.d = d;
		h.points = points;
		h.noise = noise;
		h.frames = frames;
		h = history_take(h, prox, est, took);
		d = h.d;
		points = h.points;
		noise = h.noise;
		frames = h.frames;
	}
	PixelState next;
	next.hist = vec4(d.x, d.y, d.z, points);
	next.key = q.key;
	next.prox = vec4(prox.x, prox.y, prox.z, drift);
	next.aux = vec4(noise, frames, want, spent);
	next.anim = anim;
	next.tap = tap;
	return next;
}

// ---- the debug infrared view (GAME_SPEC §12.4, Stage 46)
//
// The long-wave range at the eye for every pixel: a pixel's mean band signal (on the scale on which the room's is 1)
// is a temperature, the black body's that gives it, and the temperature a colour, one step from spectrum to RGB.

// the temperature of a signal: the long-wave light's table of it, 400 places spaced evenly in the signal's logarithm
// from 0.01 to 1000 of the room's (after its table the other way)
float infrared_kelvin(float signal) {
	float x = clamp(log(max(signal, 1.0e-6) / 0.01) / log(1.0e5) * 399.0, 0.0, 399.0);
	int i = min(int(floor(x)), 398);
	int base = LIGHT_SIZE + LIGHT_ENTRIES + LWIR_ROW;
	float a = light_vec(base + i / 4)[i - 4 * (i / 4)];
	float b = light_vec(base + (i + 1) / 4)[(i + 1) - 4 * ((i + 1) / 4)];
	return mix(a, b, x - float(i));
}

// a thermal camera's palette (an iron bow: black, violet, red, orange, yellow, white), linear sRGB, t from 0 to 1
vec3 infrared_palette(float t) {
	float x = clamp(t, 0.0, 1.0) * 5.0;
	int k = min(int(floor(x)), 4);
	float f = x - float(k);
	vec3 a = k == 0 ? vec3(0.0, 0.0, 0.0) : (k == 1 ? vec3(0.08, 0.0, 0.30) : (k == 2 ? vec3(0.55, 0.0, 0.25) : (k == 3 ? vec3(0.95, 0.20, 0.0) : vec3(1.0, 0.65, 0.0))));
	vec3 b = k == 0 ? vec3(0.08, 0.0, 0.30) : (k == 1 ? vec3(0.55, 0.0, 0.25) : (k == 2 ? vec3(0.95, 0.20, 0.0) : (k == 3 ? vec3(1.0, 0.65, 0.0) : vec3(1.0, 1.0, 1.0))));
	return mix(a, b, f);
}

// what the view shows of a signal: from 5 K under the room to 95 K over it
vec4 infrared_shown(float signal) {
	float t = (infrared_kelvin(signal) - (scene_vec(4).z - 5.0)) / 100.0;
	vec3 c = infrared_palette(t);
	return vec4(encode1(c.x), encode1(c.y), encode1(c.z), 1.0);
}

// ---- a sensor's display (GAME_SPEC §12.4, Stage 46): a thermal camera's screen
//
// Where a pixel looks at a sensor's display, what is in front of it is read as anything is, in the visible (the
// display's own face is a slab, lit by the room: its black glass); and at the display the reading goes on, in the
// long-wave range, at the matching point of the camera's frame, with the camera's own body hidden from it. The
// display shows its sensor pixel's mean band signal as its camera reads it, a temperature, a colour of its palette,
// its primaries driven to it, seen through what is in front. Each pixel of the display keeps a record in the pool
// (the includer's relay_vec and relay_put, at `relay_slot`; -1: none, and the display is dark):
// [0] the sensor pixel's mean signal (on the room's scale), its points, the sum of its squared deviations, the tag
// of what it read (what lies under the sensor pixel, the camera's settings); [1] to [3] its three primaries' light at
// full weight through what is in front, linear sRGB over the pixel, the tag of that front (w).
const int RELAY_HEAD_VECS = 5;
const int RELAY_PALETTE = 256;
const int RELAY_RECORD = 4;
const float RELAY_SETTLED = 128.0; // points before a sensor pixel may stop
const float RELAY_PRECISION = 1.0e-3; // the standard error of its mean signal it is brought to, relative (some 0.06 K)
const float RELAY_MOST = 1024.0; // and the most it reads (a sensor pixel across an edge: its places are spread evenly)
OPTICS_THREAD int relay_slot = -1;

int relay_block(int body) {
	return int(scene_vec(HEADER_VECS + body * BODY_VECS + 2).x);
}

// the record of the display's pixel at p in the pool, laid out by the display's rectangle on the screen (-1: none)
int relay_slot_at(int body, vec2 p) {
	int b = relay_block(body);
	vec4 pool = image_vec(b + 2);
	vec4 more = image_vec(b + 3);
	int x = int(floor(p.x)) - int(pool.y);
	int y = int(floor(p.y)) - int(pool.z);
	if (x < 0 || y < 0 || x >= int(pool.w) || y >= int(more.y)) {
		return -1;
	}
	return (int(pool.x) + y * int(pool.w) + x) * RELAY_RECORD;
}

// the sensor pixel the display's pixel at p shows: the frame's layout pixel matching the display's under p (its
// middle on the screen, and its width)
vec3 relay_sensor(int body, vec2 p) {
	vec4 rect = scene_vec(HEADER_VECS + body * BODY_VECS);
	int b = relay_block(body);
	vec4 h0 = image_vec(b);
	float px = image_vec(b + 1).w;
	float i = floor((p.x - rect.x) / px);
	float j = floor((p.y - rect.y) / px);
	return vec3(rect.x + h0.x + (i + 0.5) * px, rect.y + h0.y + (j + 0.5) * px, px);
}

// one point of the long-wave light at the place f of the room, at nm (the range already the long-wave's, the
// sensor's bodies hidden): what is there, read as any point is; the room's black body where there is nothing
float relay_point(vec2 f, float nm) {
	Path q = path_of(f, 1.0e-3);
	if (q.layers == 0) {
		return 1.0;
	}
	if (q.refractor >= 0 || q.ways) {
		RayMet m = ray_met(f, nm, true);
		vec2 t = ray_shade(m, nm);
		return t.x + t.y; // (the wall is the room's black body: 1)
	}
	return along(q, nm, 1.0, 0.0, 0.0, false, 1.0);
}

Layer layer_k(Path q, int k) {
	return k == 0 ? q.l0 : (k == 1 ? q.l1 : (k == 2 ? q.l2 : q.l3));
}

// what passes through the layers in front of the display at nm, over the pixel, of what its face sends: its share of
// the pixel times what each layer before it lets through
float relay_through(Path q, float nm) {
	Layer face = layer_k(q, q.relay_k);
	float a = face.solid;
	for (int k = 0; k < MAX_LAYERS; k++) {
		if (k <= q.relay_k || k >= q.layers) {
			continue;
		}
		Layer l = layer_k(q, k);
		int start = set_in(l.body);
		float per_cm = liquid_at(body_of(l.body), start, nm, vec2(q.x, q.y));
		float glass = exp(-row_at(start + 2 * ROW, nm) * l.wall);
		float depth = per_cm * (l.depth_cm + l.glowing) + gas_depth(l, start, nm);
		if (flame_parted(l)) {
			depth = flame_parts(l, 0.0, per_cm, nm).y; // (Stage 648)
		}
		a = a * exp(-depth) * (1.0 - l.haze) * (1.0 - l.solid) * glass;
	}
	return a;
}

// the display's primary c's light at nm (a multiple of the room's light), at full weight
float relay_primary(int b, int c, float nm) {
	float x = clamp(nm - 380.0, 0.0, 400.0);
	int i = min(int(floor(x)), 399);
	int at = (b + RELAY_HEAD_VECS + RELAY_PALETTE) * 4 + c * ROW + i;
	float lo = image_vec(at / 4)[at - 4 * (at / 4)];
	float hi = image_vec((at + 1) / 4)[(at + 1) - 4 * ((at + 1) / 4)];
	return mix(lo, hi, x - float(i));
}

// One frame of a display's pixel's record (after its step: the pixel's own colour is its front's): its front's filter
// when that has changed, and points of its sensor pixel's long-wave light while it asks for them. What it asks for
// next (points).
float relay_step(Path q, vec2 p, int frame) {
	if (q.relay < 0 || relay_slot < 0) {
		return 0.0;
	}
	int b = relay_block(q.relay);
	vec4 h1 = image_vec(b + 1);
	vec4 h3 = image_vec(b + 3);
	// its front's filter, each primary's light through it, over the visible light's shares (64 bands, at their middles)
	float front_tag = q.key.x + 1.31 * q.key.y + 0.71 * q.key.z + 0.37 * q.key.w;
	if (relay_vec(relay_slot + 1).w != front_tag) {
		band_range = 0;
		vec3 xyz0 = vec3(0.0);
		vec3 xyz1 = vec3(0.0);
		vec3 xyz2 = vec3(0.0);
		for (int j = 0; j < 64; j++) {
			vec4 lo = share(float(j) / 64.0);
			vec4 hi = share(float(j + 1) / 64.0);
			float nm = share((float(j) + 0.5) / 64.0).x + 380.0;
			vec3 band = vec3(hi.y - lo.y, hi.z - lo.z, hi.w - lo.w) * relay_through(q, nm);
			xyz0 = xyz0 + band * relay_primary(b, 0, nm);
			xyz1 = xyz1 + band * relay_primary(b, 1, nm);
			xyz2 = xyz2 + band * relay_primary(b, 2, nm);
		}
		vec3 c0 = to_linear_srgb(xyz0);
		vec3 c1 = to_linear_srgb(xyz1);
		vec3 c2 = to_linear_srgb(xyz2);
		relay_put(relay_slot + 1, vec4(c0.x, c0.y, c0.z, front_tag));
		relay_put(relay_slot + 2, vec4(c1.x, c1.y, c1.z, front_tag));
		relay_put(relay_slot + 3, vec4(c2.x, c2.y, c2.z, front_tag));
	}
	// the sensor pixel it shows, and what lies under it there (its key in the long-wave range, its own bodies hidden)
	vec3 sensor = relay_sensor(q.relay, p);
	range_fixed = true;
	band_range = 1;
	ray_hide = int(h1.z);
	Path f = path_of(vec2(sensor.x, sensor.y), sensor.z);
	float tag = f.key.x * 1.37 + f.key.y * 0.71 + f.key.z * 0.13 + f.key.w * 0.29 + h3.x * 0.011 + sensor.x * 1.0e-3 + sensor.y * 7.0e-6;
	vec4 rec = relay_vec(relay_slot);
	if (rec.w != tag) {
		rec = vec4(0.0, 0.0, 0.0, tag);
	}
	float mean = rec.x;
	float points = rec.y;
	float m2 = rec.z;
	float want = points < RELAY_SETTLED ? RELAY_SETTLED - points : 0.0;
	if (points >= 2.0) {
		float aim = RELAY_PRECISION * max(mean, 1.0e-3);
		want = max(want, m2 / (points - 1.0) / (aim * aim) - points);
	}
	int n = want > 0.0 ? int(clamp(want, 16.0, 64.0)) : 0;
	if (points >= RELAY_MOST) {
		n = 0;
	}
	float seed = fract(0.7548776662 * p.x + 0.56984029 * p.y + 0.31 * float(frame % 97));
	for (int k = 0; k < 64; k++) {
		if (k >= n) {
			break;
		}
		float index = points + 1.0;
		// a place of the sensor pixel and a share of the long-wave light, each its own low-discrepancy sequence
		vec2 s = vec2(fract(seed + 0.7548776662 * index), fract(seed * 1.618034 + 0.5698402909 * index));
		float u = fract(seed * 2.414214 + 0.6180339887 * index);
		float nm = share(u).x + 380.0;
		float v = relay_point(vec2(sensor.x + (s.x - 0.5) * sensor.z, sensor.y + (s.y - 0.5) * sensor.z), nm);
		// the mean and the squared deviations, a point at a time (Welford)
		points = index;
		float d = v - mean;
		mean = mean + d / points;
		m2 = m2 + d * (v - mean);
	}
	range_fixed = false;
	ray_hide = 0;
	band_range = scene_vec(4).w > 0.5 ? 1 : 0;
	relay_put(relay_slot, vec4(mean, points, m2, tag));
	if (points >= RELAY_MOST) {
		return 0.0;
	}
	float more = points < RELAY_SETTLED ? RELAY_SETTLED - points : 0.0;
	if (points >= 2.0) {
		float aim = RELAY_PRECISION * max(mean, 1.0e-3);
		more = max(more, m2 / (points - 1.0) / (aim * aim) - points);
	}
	return max(more, 0.0);
}

// (Stage 782) how much of [0, u] lies within [from, to] of each unit (an LCD pixel's subpixel, or its lit rows)
float lit_along(float u, float from, float to) {
	float k = floor(u);
	return k * (to - from) + clamp(u - k, from, to) - from;
}

// how much of each subpixel of the display's LCD pixels a sample `size` across about p covers, over the sample (the
// display's LCD pixels are its layout pixels; each subpixel a third across, its fill lit). (Stage 782) Over every LCD
// pixel the sample reaches, not that under p alone; and a sample too narrow for the subpixels it stands over to be shown
// (an LCD pixel under three samples across: its subpixels under one, aliased into stripes of colour) is widened toward
// the LCD pixel, so that it shows their mean: from six samples across, as it is
vec3 relay_stripes(int body, vec2 p, float size) {
	vec4 rect = scene_vec(HEADER_VECS + body * BODY_VECS);
	int b = relay_block(body);
	float px = image_vec(b + 1).w;
	vec4 h3 = image_vec(b + 3);
	// (Stage 782) judged by the screen's pixel (1 here), not the sample: the pass cuts a pixel into halves and quarters at edges, and
	// a quarter resolving the subpixels its pixel cannot show would alias them again in the pixel's mean
	float shown = clamp((px - 8.0) / 8.0, 0.0, 1.0); // (the mean under 8 screen pixels an LCD pixel, the subpixels from 16)
	float w = mix(max(px, size), size, shown);
	float u0 = (p.x - 0.5 * w - rect.x) / px;
	float u1 = (p.x + 0.5 * w - rect.x) / px;
	float v0 = (p.y - 0.5 * w - rect.y) / px;
	float v1 = (p.y + 0.5 * w - rect.y) / px;
	float gap = (1.0 - h3.z) / 6.0;
	float lo = 0.5 * (1.0 - h3.w), hi = 0.5 * (1.0 + h3.w);
	float down = lit_along(v1, lo, hi) - lit_along(v0, lo, hi);
	float area = max((u1 - u0) * (v1 - v0), 1.0e-20);
	return vec3(lit_along(u1, gap, 1.0 / 3.0 - gap) - lit_along(u0, gap, 1.0 / 3.0 - gap), lit_along(u1, 1.0 / 3.0 + gap, 2.0 / 3.0 - gap) - lit_along(u0, 1.0 / 3.0 + gap, 2.0 / 3.0 - gap),
				   lit_along(u1, 2.0 / 3.0 + gap, 1.0 - gap) - lit_along(u0, 2.0 / 3.0 + gap, 1.0 - gap)) * (down / area);
}

// what the display's primaries are driven to at p: its palette's colour at t (0 to RELAY_PALETTE - 1), or its overlay
// where that is (Stage 48: the camera's scale, numbers and marks), by how much of the LCD pixel under p it is
vec4 relay_drive(int body, float t, vec2 p) {
	int b = relay_block(body);
	int k = min(int(floor(t)), RELAY_PALETTE - 2);
	vec4 w = mix(image_vec(b + RELAY_HEAD_VECS + k), image_vec(b + RELAY_HEAD_VECS + k + 1), t - float(k));
	vec4 h4 = image_vec(b + 4);
	if (h4.z > 0.5) {
		vec4 rect = scene_vec(HEADER_VECS + body * BODY_VECS);
		float px = image_vec(b + 1).w;
		int i = clamp(int(floor((p.x - rect.x) / px)), 0, int(h4.x) - 1);
		int j = clamp(int(floor((p.y - rect.y) / px)), 0, int(h4.y) - 1);
		vec4 o = image_vec(int(h4.z) + j * int(h4.x) + i);
		w = mix(w, vec4(o.x, o.y, o.z, 0.0), o.w);
	}
	return w;
}

// what the display adds to the pixel: its primaries, driven to its palette's colour of its sensor pixel's temperature,
// through what is in front (linear sRGB); nothing until it has read
vec3 relay_light(Path q) {
	if (q.relay < 0 || relay_slot < 0) {
		return vec3(0.0);
	}
	vec4 rec = relay_vec(relay_slot);
	if (!(rec.y > 0.0)) {
		return vec3(0.0);
	}
	int b = relay_block(q.relay);
	vec4 h0 = image_vec(b);
	vec4 h1 = image_vec(b + 1);
	// the camera's temperature: the signal less the room it reflects, over its emissivity, as a black body's
	float own = (rec.x - (1.0 - h0.z) * h0.w) / max(h0.z, 1.0e-6);
	float t = clamp((infrared_kelvin(own) - h1.x) / max(h1.y - h1.x, 1.0e-6), 0.0, 1.0) * float(RELAY_PALETTE - 1);
	vec4 w = relay_drive(q.relay, t, vec2(q.x, q.y));
	vec3 st = relay_stripes(q.relay, vec2(q.x, q.y), q.size);
	vec4 r0 = relay_vec(relay_slot + 1);
	vec4 r1 = relay_vec(relay_slot + 2);
	vec4 r2 = relay_vec(relay_slot + 3);
	float red = w.x * st.x;
	float green = w.y * st.y;
	float blue = w.z * st.z;
	return vec3(r0.x * red + r1.x * green + r2.x * blue, r0.y * red + r1.y * green + r2.y * blue, r0.z * red + r1.z * green + r2.z * blue);
}

// A pixel no body covers shows the wall drawn there, its mean over the pixel: the room and the bodies are one
// picture at the screen's pixels (GAME_SPEC §12.3), which a host scales as one, so the wall seen through glass
// and beside it cannot part

// The display's exposure (Stage 90, GAME_SPEC §12.2): the eye adapting as a pupil does, what the screen multiplies the
// pass's light by before it is brought into the display's gamut. The pass's light is in shares of the room's white at
// its lights' level (what emits light of its own the brighter against them as they are dimmed), so its picture of the
// room is the same at any level. (Stage 1222) The eye adapts to the room's light alone, not to a small light in its view
// (a flame, a lamp): the room's white shown at 1 at its full light (100 cd/m2, ROOM_WHITE_CD_M2), and as it is dimmed the
// cones open as Ferwerda et al. (1996, eq. 4; [@ferwerda1996adaptation]) give their threshold: the room shown at level t(100) / t(100 level) of
// its full light (1, 0.78, 0.52, 0.28 and 0.14 at 100, 30, 10, 3 and 1 %); the rods are not modelled. The host keeps it
// (`display_exposure`).
const int METER_X = 16;
const int METER_Y = 9;
float meter_luminance(vec3 c) {
	return 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z;
}
// the cones' threshold (cd/m2) at an adaptation luminance, its logarithm: Ferwerda et al.'s eq. 4, of its logarithm
float cone_threshold_log(float log_l) {
	if (log_l <= -2.6) {
		return -0.72;
	}
	if (log_l >= 1.9) {
		return log_l - 1.255;
	}
	return pow(0.249 * log_l + 0.65, 2.7) - 0.72;
}
// what the room's lights' level asks of it
float exposure_target(float level) {
	float l = clamp(level, 1.0e-4, 1.0);
	float log_full = 2.0; // (the room's white at its full light, 100 cd/m2)
	float log_l = log_full + log(l) / log(10.0);
	return l * exp((cone_threshold_log(log_full) - cone_threshold_log(log_l)) * log(10.0));
}
// a frame's step toward it, in its logarithm: closing in 0.1 s, opening in 0.7 s (most of the way in 0.3 s and 2 s)
float exposure_step(float e, float target, float dt) {
	float tau = target < e ? 0.1 : 0.7;
	return exp(log(e) + (log(target) - log(e)) * (1.0 - exp(-max(dt, 0.0) / tau)));
}

vec4 wall_shown(vec2 p, float size) {
	wall_base = wall_from(p, false); // (bare: the wall as drawn; Stage 294: past the view, the screen's)
	if (in_panels(p)) {
		return vec4(0.0); // (the panel as the screen paints it: its background, its pictures)
	}
	if (scene_vec(4).w > 0.5) {
		return infrared_shown(1.0); // the room's own temperature (Stage 46)
	}
	int profile = wall_profile(p.y);
	float v = encode1(min(shoulder1(display_exposure() * wall_span(profile, p.x - 0.5 * size, p.x + 0.5 * size)), 1.0)); // (Stage 90: at the display's exposure; Stage 1275: its shoulder)
	return vec4(v, v, v, 1.0);
}

// the state of a pixel that shows the wall: the wall table's own tag, so it is shown again when the wall changes
// (and matches no content: a body there starts its history)
vec4 wall_key() {
	wall_base = 0;
	return vec4(-1.0, wall_of(0).z, -1.0 - scene_vec(4).w, -1.0); // (and the range it is shown in: Stage 46)
}

// ---- heat shimmer (GAME_SPEC §12.5 Heat shimmer, Stage 319; lab/shimmer.hpp, lab/plume.hpp)
//
// Air's index goes as its density (Gladstone and Dale's), so a line of sight through warmer gas is bent by its column's
// gradient, -(n - 1) grad C (C its column of delta = 1 - rho / rho_room, m), and the wall it meets moves by that times
// its depth behind (pixels). Over a flame: its field's hot channel at the display's phase to where its plume begins
// (where its light ends; under a vessel, the vessel's floor), then a plume carrying the heat its flame gives the room's
// air (lab/plume.hpp): Gaussian, its centreline's excess solved from that heat at each height, so its contrast falls as
// it spreads; blended in from the field's over its box above its tip. Its turbulence: its column times 1 + a N, N a band
// of waves about the hertz its eddies pass at (their size across, carried up with its gas), a what a line of sight
// across its eddies sees. A closed form of the frame's time, drawn as the pixel is shown; never state, and nothing an
// instrument reads.
// (no pass of the beams', nor the one that finishes their pixels: a pixel that looks through flames alone is no beam's)
#if defined(OPTICS_BEAM_PASS) || defined(OPTICS_FINISH_PASS)
#define OPTICS_NO_SHIMMER 1
#endif
const int SHIMMER_VEC = 11; // the header's: its x, how many sources of heat shimmer (Stage 380)
const int SOURCE_BASE = 12; // each its block of SOURCE_VECS from here (lab/optics_scene.hpp: S_RECT, S_PLUME, S_MORE, S_WHERE, S_SIDE, S_TINT, S_GROUND)
const int SOURCE_VECS = 7;
const int S_TINT = 5; // (Stage 706) the aid's: its colour, its opacity a unit of its column of index
const int S_GROUND = 6; // (Stage 721) where a sinking plume lands (pixels; 0: none), and its layer over the bench there: radius, depth (half widths), deficit
const int SOURCES_MOST = 8;
const int SHIMMER_WAVES = 12;

float vec_part(vec4 v, int k) {
	return k == 0 ? v.x : k == 1 ? v.y : k == 2 ? v.z : v.w;
}

// its waves (design): each a whole number of hertz (so the phase's wrap at 64 s is no step), spread a half octave apart
// over what a plume's eddies pass at; each its share of its eddies' cycles across (either way), where each starts
float shimmer_wave_hz(int k) {
	return k == 0 ? 2.0 : k == 1 ? 3.0 : k == 2 ? 4.0 : k == 3 ? 6.0 : k == 4 ? 8.0 : k == 5 ? 11.0 : k == 6 ? 16.0 : k == 7 ? 22.0 : k == 8 ? 32.0 : k == 9 ? 45.0 : k == 10 ? 64.0 : 90.0;
}
float shimmer_wave_across(int k) {
	return k == 0 ? 0.8 : k == 1 ? -1.0 : k == 2 ? 1.2 : k == 3 ? -0.9 : k == 4 ? 1.1 : k == 5 ? -1.25 : k == 6 ? 0.85 : k == 7 ? -1.15 : k == 8 ? 1.0 : k == 9 ? -0.8 : k == 10 ? 1.2 : -1.05;
}
float shimmer_wave_at(int k) {
	return k == 0 ? 0.0 : k == 1 ? 1.9 : k == 2 ? 4.1 : k == 3 ? 2.7 : k == 4 ? 5.3 : k == 5 ? 0.9 : k == 6 ? 3.6 : k == 7 ? 1.2 : k == 8 ? 4.8 : k == 9 ? 2.2 : k == 10 ? 5.9 : 0.4;
}

// its turbulence at `across` (its radii from its axis), for gas that left where its plume begins `travel` seconds before
// the time t, its eddies passing at `hz` (`cycles` of them a radius): its waves, each its share of von Karman's spectrum
// (its variance in a band of the logarithm of its frequency as x / (1 + x^2)^(5/6), x its hertz over the spectrum's, its
// most where its eddies pass), a slower wave a wider eddy (its cycles across as its hertz, Taylor's), each averaged over
// the frame's span; their sum's rms 1
float shimmer_noise(float across, float travel, float t, float hz, float cycles) {
	float f0 = max(hz, 0.5) / 1.22474487;
	float sum = 0.0;
	float weight = 0.0;
	for (int k = 0; k < SHIMMER_WAVES; k++) {
		float h = shimmer_wave_hz(k);
		float x = h / f0;
		float v = x / pow(1.0 + x * x, 5.0 / 6.0);
		weight = weight + v;
		float c = shimmer_wave_across(k) * cycles * h / max(hz, 0.5);
		sum = sum + sqrt(v) * sinc_pi(h * bubble_span) * cos(6.28318531 * (c * across - h * (t - travel)) + shimmer_wave_at(k));
	}
	return weight > 0.0 ? sum / sqrt(0.5 * weight) : 0.0;
}

// a flame's plume `over` its half widths over where it begins and `u` from its axis (lab/plume.hpp): its column (m), its
// radius there (half widths), its centreline's speed (half widths a second), how long its gas took from where it began
struct PlumeAt {
	float col;
	float b;
	float speed;
	float travel;
};
PlumeAt shimmer_plume(vec4 sh, vec4 sm, float over, float u) {
	PlumeAt o;
	float s = max((sh.z + over) / max(sh.z, 1.0e-4), 0.2); // (under where it begins, within its flame's box: its turbulence's)
	float e = sm.y * pow(s, -5.0 / 3.0);
	o.b = max(sm.z * s * sqrt((1.0 + e) / (1.0 + sm.y)), 1.0e-4);
	o.speed = sh.w * pow(s, -1.0 / 3.0);
	o.travel = 0.75 * sh.z / max(sh.w, 1.0e-6) * (pow(s, 4.0 / 3.0) - 1.0);
	o.col = sh.y * 1.77245385 * e / (1.0 + e) * o.b * exp(-(u * u) / (o.b * o.b));
	return o;
}

// (Stage 319) 0 to 1 as x goes 0 to 1, its first and second derivatives nought at both ends (a bend is a column's
// gradient, and the wall's motion across a pixel that gradient's: neither steps nor creases)
float shimmer_ease(float x) {
	float g = clamp(x, 0.0, 1.0);
	return g * g * g * (g * (g * 6.0 - 15.0) + 10.0);
}

// a field's hot channel (its block b: its mean, or a harmonic's) at (fx, fz), its grid's own coordinates (a cell's centre
// at a whole number), by a quadratic B-spline over its nine nearest cells: its gradient continuous (a bilinear read's
// steps at every cell's edge, and a bend is that gradient); its cells mirrored over its axis and carried on past its
// edges
float shimmer_field(int first, int b, float fx, float fz) {
	int i = int(floor(fx + 0.5));
	int j = int(floor(fz + 0.5));
	float tx = fx - float(i) + 0.5;
	float tz = fz - float(j) + 0.5;
	float sum = 0.0;
	for (int dj = 0; dj < 3; dj++) {
		float wz = dj == 0 ? 0.5 * (1.0 - tz) * (1.0 - tz) : (dj == 1 ? 0.75 - (tz - 0.5) * (tz - 0.5) : 0.5 * tz * tz);
		int jj = min(max(j + dj - 1, 0), FIELD_Z - 1);
		for (int di = 0; di < 3; di++) {
			float wx = di == 0 ? 0.5 * (1.0 - tx) * (1.0 - tx) : (di == 1 ? 0.75 - (tx - 0.5) * (tx - 0.5) : 0.5 * tx * tx);
			int ii = min(max(i + di - 1, 0), FIELD_X - 1);
			sum = sum + wx * wz * image_vec(first + b * FIELD_X * FIELD_Z + jj * FIELD_X + ii).w;
		}
	}
	return sum;
}

// (Stage 380) a source's sides' boundary layer (a vessel's outside: Squire and Eckert's, its deficit (1 - y / delta)^2
// across it) seen across at s half widths from its wall, its outside's radius there r (half widths), x half widths from
// where its layer begins: through its shell's chord, as the layer is thin against its radius, (16/15) sqrt(2 r delta)
// delta_w (1 - s / delta)^(5/2) (m); over its wall itself (covered by its glass) as at its wall, so its column is
// continuous
float shimmer_side(vec4 sh, vec4 side, float s, float r, float x) {
	if (!(x > 0.0) || side.y == 0.0 || side.z <= 0.0 || !(r > 0.0)) {
		return 0.0;
	}
	float d = side.z * pow(x, 0.25);
	float a = clamp(s / d, 0.0, 1.0);
	return sh.y * 1.06666667 * sqrt(2.0 * r * d) * side.y * pow(1.0 - a, 2.5);
}

// (Stage 721, GAME_SPEC §12.5 A mouth's gas) a heavy gas's layer over the bench where its plume lands (S_GROUND): a
// disc of its radius about its plume's axis, as deep as it, seen across: its deficit times its chord (eased to nothing
// over its edge's tenth), its depth's profile eased from all of it at the bench to none at its top (m)
float shimmer_layer(vec4 sh, vec4 ground, float u, float above) {
	if (!(ground.y > 0.0) || !(ground.z > 0.0) || ground.w == 0.0) {
		return 0.0;
	}
	float e = abs(u);
	if (e >= ground.y || above >= ground.z) {
		return 0.0;
	}
	float chord = 2.0 * sqrt(ground.y * ground.y - e * e) * shimmer_ease((ground.y - e) / (0.1 * ground.y));
	return sh.y * ground.w * chord * shimmer_ease(1.0 - max(above, 0.0) / ground.z);
}

// a source's column of delta at the place p of the screen (m, at its true size), at the display's phase (with none: its
// mean): a flame's, or (Stage 380) a vessel's outside's
float shimmer_column(int src, vec2 p) {
	int at = SOURCE_BASE + src * SOURCE_VECS;
	vec4 rect = scene_vec(at);
	vec4 sh = scene_vec(at + 1);
	vec4 sm = scene_vec(at + 2);
	vec4 wh = scene_vec(at + 3);
	float half_w = max(rect.z * 0.5, 1.0e-3);
	float t = display_phase;
	float u = (p.x - (rect.x + half_w)) / half_w;
	int body = int(wh.x + 0.5) - 1;
	if (body < 0) {
		// (Stage 380) a vessel's outside: its sides' layer from where it begins (a warm wall's bottom, a cold one's top) to
		// its other end, then its plume (rising from its top, a cold one's sinking from its floor), the one handed to the
		// other over a half width; its plume's turbulence as a flame's
		vec4 side = scene_vec(at + 4);
		bool cold = sm.y < 0.0 || (sm.y == 0.0 && side.y < 0.0);
		float along = (cold ? p.y - rect.y : rect.y + rect.w - p.y) / half_w; // (half widths from where its layer begins)
		float tall = rect.w / half_w;
		float over = along - tall;
		float r = mix(wh.y, side.w, clamp((rect.y + rect.w - p.y) / max(rect.w, 1.0e-3), 0.0, 1.0)); // (its outside a frustum's)
		// (Stage 706: with no sides' layer to hand it from, a mouth's gas, its plume whole a tenth of a half width over
		// its box)
		float hand = over > 0.0 ? shimmer_ease(side.y != 0.0 ? over : over / 0.1) : 0.0;
		float col = shimmer_side(sh, side, abs(u) - r, r, min(along, tall)) * (1.0 - hand);
		// (Stage 721) a sinking one's to where it lands, faded to nothing over its last half width there, and its layer
		vec4 ground = scene_vec(at + S_GROUND);
		float landed = 1.0;
		if (cold && ground.x > 0.0) {
			float to_ground = (ground.x - p.y) / half_w;
			landed = shimmer_ease(to_ground / 0.5);
			col = col + shimmer_layer(sh, ground, u, to_ground);
		}
		if (hand > 0.0 && sm.y != 0.0 && over < sm.w && landed > 0.0) {
			PlumeAt pl = shimmer_plume(sh, sm, over, u);
			float plume = pl.col * shimmer_ease((sm.w - over) / max(0.2 * sm.w, 1.0e-3));
			if (t >= 0.0 && sm.x > 0.0) {
				plume = plume * (1.0 + shimmer_ease(over / 0.5) * sm.x * shimmer_noise(u / pl.b, pl.travel, t, pl.speed * wh.z / pl.b, wh.z));
			}
			col = col + plume * hand * landed;
		}
		return col;
	}
	int fat = HEADER_VECS + body * BODY_VECS;
	vec4 cycle = scene_vec(fat + FLAME_CYCLE);
	float up = (rect.y + rect.w - p.y) / max(rect.w, 1.0e-3);
	// (under its box's bottom, its burner's mouth, faded to nothing over a tenth of its height, not cut: what is there is
	// its burner, and a cut's step would bend the line of sight over the mouth by more the nearer one looks)
	float under = shimmer_ease(1.0 + up / 0.1);
	if (!(under > 0.0)) {
		return 0.0;
	}
	float start = wh.y;
	float tip = wh.w;
	float over = (rect.y + rect.w * (1.0 - start) - p.y) / half_w;
	// its plume's share: none under its tip (or a quarter of its box under its top, if that is lower: its field's gas is
	// never cut at its box's top, whatever where its plume begins), all over its box, growing between; its plume read
	// under where it begins as its law goes on
	float w = 0.0;
	float lo = min(min(start, tip), 0.75);
	if (up > lo && sm.y > 0.0) {
		if (!(over < sm.w)) {
			return 0.0;
		}
		w = up >= 1.0 ? 1.0 : shimmer_ease((up - lo) / (1.0 - lo));
	}
	float col = 0.0;
	float share = abs(u);
	if (up <= 1.0 && w < 1.0 && share < 1.3) {
		// its field's hot channel (its box ends where its light does, its hot gas wider: its edge's column carried past it,
		// faded from 0.7 of its half width to 1.3)
		float fx = share * float(FIELD_X) - 0.5;
		float fz = up * float(FIELD_Z) - 0.5; // (under its box, its bottom row carried on: the spline's)
		int first = int(scene_vec(fat + 2).x + 0.5);
		float c = shimmer_field(first, 0, fx, fz);
		if (t >= 0.0 && cycle.y > 0.0) {
			field_factors(t * cycle.y, bubble_span * cycle.y);
			for (int n = 0; n < FIELD_HARMONICS; n++) {
				c = c + shimmer_field(first, 1 + 2 * n, fx, fz) * field_cos[n] + shimmer_field(first, 2 + 2 * n, fx, fz) * field_sin[n];
			}
		}
		col = max(c, 0.0) * shimmer_ease((1.3 - share) / 0.6);
	}
	if (w > 0.0) {
		float plume = shimmer_plume(sh, sm, over, u).col;
		// (faded to nothing over the last fifth of its reach, where it bends by less than any zoom shows)
		plume = plume * shimmer_ease((sm.w - over) / max(0.2 * sm.w, 1.0e-3));
		col = col + (plume - col) * w;
	}
	// its turbulence, from where its light ends (grown over a tenth of its box's height), its field's gas and its plume's
	// alike: its eddies pass at its speed over their size (S_WHERE's z of them a radius), their speed and size its plume's
	// at that height
	if (t >= 0.0 && sm.x > 0.0 && sm.y > 0.0 && up > tip && col > 0.0) {
		PlumeAt at_p = shimmer_plume(sh, sm, over, u);
		float g = shimmer_ease((up - tip) / 0.1);
		col = col * (1.0 + g * sm.x * shimmer_noise(u / at_p.b, at_p.travel, t, at_p.speed * wh.z / at_p.b, wh.z));
	}
	return col * under;
}

// a source's pixels a metre of column a pixel the wall moves by: its refractivity, its pixels a metre, its wall's depth
// behind it (the wall's behind the bench's plane and a gap for each layer it is nearer: its layer, S_SIDE's x)
float shimmer_bend_px(int src) {
	int at = SOURCE_BASE + src * SOURCE_VECS;
	float half_w = max(scene_vec(at).z * 0.5, 1.0e-3);
	return scene_vec(at + 1).x * half_w * (scene_vec(2).x + scene_vec(at + 4).x * scene_vec(3).x);
}

// whether p is within where a source's shimmer is drawn: a flame's box, and its plume to its reach, three and a half
// of its radii either side at p's height (a pixel more), wherever its plume is (from where it is blended in:
// shimmer_column); a vessel's sides' layer at its thickest, and its plume past its end as a flame's
bool shimmer_near(int src, vec2 p) {
	int at = SOURCE_BASE + src * SOURCE_VECS;
	vec4 rect = scene_vec(at);
	vec4 sh = scene_vec(at + 1);
	vec4 sm = scene_vec(at + 2);
	vec4 wh = scene_vec(at + 3);
	float half_w = max(rect.z * 0.5, 1.0e-3);
	float reach = sm.y != 0.0 ? sm.w : 0.0;
	float dx = abs(p.x - (rect.x + half_w));
	if (wh.x < 0.5) {
		vec4 side = scene_vec(at + 4);
		bool cold = sm.y < 0.0 || (sm.y == 0.0 && side.y < 0.0);
		float along = (cold ? p.y - rect.y : rect.y + rect.w - p.y) / half_w;
		float tall = rect.w / half_w;
		float lands = cold && scene_vec(at + S_GROUND).x > 0.0 ? (scene_vec(at + S_GROUND).x - rect.y) / half_w : 0.0; // (Stage 721: its layer's)
		if (along < -1.0 / half_w || along > max(tall + max(reach, 1.0), lands) + 1.0 / half_w) {
			return false;
		}
		float wide = 1.0 + (side.z > 0.0 ? side.z * pow(tall, 0.25) : 0.0);
		if (reach > 0.0 && along > tall) {
			float s = max((sh.z + min(along - tall + 1.0 / half_w, reach)) / max(sh.z, 1.0e-4), 0.2);
			float e = sm.y * pow(s, -5.0 / 3.0);
			wide = max(wide, 3.5 * sm.z * s * sqrt(max((1.0 + e) / (1.0 + sm.y), 0.0)));
		}
		// (Stage 721) and its layer over the bench where it lands
		vec4 ground = scene_vec(at + S_GROUND);
		if (cold && ground.x > 0.0 && ground.y > 0.0 && p.y <= ground.x + 1.0 && p.y >= ground.x - ground.z * half_w - 1.0) {
			wide = max(wide, ground.y);
		}
		return dx <= wide * half_w + 1.0;
	}
	float start = wh.y;
	float start_y = rect.y + rect.w * (1.0 - start);
	if (p.y > rect.y + 1.1 * rect.w + 1.0 || p.y < start_y - reach * half_w - 1.0) {
		return false;
	}
	float wide = 1.3 * half_w;
	float lo = min(min(start, wh.w), 0.75);
	if (reach > 0.0 && p.y < rect.y + rect.w * (1.0 - lo) + 1.0) {
		float over = (start_y - p.y) / half_w;
		float s = max((sh.z + min(over + 1.0 / half_w, reach)) / max(sh.z, 1.0e-4), 0.2);
		float e = sm.y * pow(s, -5.0 / 3.0);
		wide = max(wide, 3.5 * half_w * sm.z * s * sqrt((1.0 + e) / (1.0 + sm.y)));
	}
	return dx <= wide + 1.0;
}

// how many sources' shimmer is drawn
int shimmer_sources() {
	return min(int(scene_vec(SHIMMER_VEC).x + 0.5), SOURCES_MOST);
}

// (Stage 550) The most the air bends a line of sight by (radians; GAME_SPEC §12.5 "Heat shimmer"): 3 mm on a wall 37.5 cm
// behind the bench, nearly three times a Bunsen's at its hottest; and so the most the wall moves by in the picture (pixels)
const float SHIMMER_MOST = 0.008;
float shimmer_most() {
	return SHIMMER_MOST * scene_vec(2).x;
}
// (Stage 550) the one light a row of the wall shows from x = lo to hi, or -1 where it shows more than one: where the rows
// about a pixel show one, as far as the air bends, what is there shows the same however the air moves
float wall_even(int row, float lo, float hi) {
	int profile = wall_profile(float(row) + 0.5);
	WallAt w = wall_at(profile, lo);
	float light = w.radiance;
	for (int k = 0; k < 8; k++) {
		if (w.right > hi) {
			return light;
		}
		w = wall_at(profile, w.right);
		if (w.radiance != light) {
			return -1.0;
		}
	}
	return -1.0; // (cut finer than is asked)
}

// whether any source's shimmer is drawn at p: none over a panel, the screen's own, nor (Stage 550) past the view while
// zoomed, where no body of the bench is seen either
bool shimmer_any(vec2 p) {
	int n = shimmer_sources();
	if (n < 1 || in_panels(p) || beyond_view(p)) {
		return false;
	}
	for (int k = 0; k < n; k++) {
		if (shimmer_near(k, p)) {
			return true;
		}
	}
	return false;
}

// where the wall seen at p moves to (pixels): each source's bend, -(n - 1) grad C, times its wall's depth behind it
// (its gradient a pixel either way)
vec2 shimmer_bend(vec2 p) {
	float bx = 0.0;
	float by = 0.0;
	int n = shimmer_sources();
	for (int k = 0; k < n; k++) {
		if (!shimmer_near(k, p)) {
			continue;
		}
		float k_px = shimmer_bend_px(k) * 0.5;
		for (int d = 0; d < 4; d++) {
			// (a pixel to the right, the left, under, over: one read written out)
			float side = d == 0 || d == 2 ? 1.0 : -1.0;
			float c = shimmer_column(k, d < 2 ? vec2(p.x + side, p.y) : vec2(p.x, p.y + side));
			if (d < 2) {
				bx = bx - k_px * side * c;
			} else {
				by = by - k_px * side * c;
			}
		}
	}
	float most = shimmer_most();
	return vec2(clamp(bx, -most, most), clamp(by, -most, most));
}

// (Stage 706, GAME_SPEC §12.5 A mouth's gas) the aid: what is seen at p tinted by each source's gas where its plume and
// its sides' layer are, as opaque as its column of the pure gas (S_TINT's w a unit of its column of index, |n - n_room|
// metres: its refractivity a metre of half width times its half width times its column of delta)
vec4 shimmer_tinted(vec2 p, vec4 c) {
	int n = shimmer_sources();
	for (int k = 0; k < n; k++) {
		int at = SOURCE_BASE + k * SOURCE_VECS;
		vec4 tint = scene_vec(at + S_TINT);
		if (!(tint.w > 0.0) || !shimmer_near(k, p)) {
			continue;
		}
		// (its column of index: the column of delta (m) times its refractivity, S_PLUME's x a metre of its half width
		// times that half width in metres, S_PLUME's y)
		vec4 sh = scene_vec(at + 1);
		float a = 1.0 - exp(-tint.w * abs(sh.x * sh.y * shimmer_column(k, p)));
		c = vec4(c.x + (tint.x - c.x) * a, c.y + (tint.y - c.y) * a, c.z + (tint.z - c.z) * a, c.w);
	}
	return c;
}

// (Stage 319) where a pixel's box (`size` wide, at p) is seen on the wall past the sources' shimmer: each of its edges
// moved by the bend there, from the columns either side of it (x0, x1, y0, y1). A pixel's edge is its neighbour's, read
// from the same two columns, so the pixels' boxes tile the wall: none of its light is seen twice or missed, however fast
// the bend changes (radiance kept along each line of sight, as refraction keeps it)
vec4 shimmer_box(vec2 p, float size) {
	float x0 = p.x - 0.5 * size;
	float x1 = p.x + 0.5 * size;
	float y0 = p.y - 0.5 * size;
	float y1 = p.y + 0.5 * size;
	int n = shimmer_sources();
	for (int k = 0; k < n; k++) {
		if (!shimmer_near(k, p)) {
			continue;
		}
		float k_px = shimmer_bend_px(k) / size;
		float c = shimmer_column(k, p);
		x0 = x0 - k_px * (c - shimmer_column(k, vec2(p.x - size, p.y)));
		x1 = x1 - k_px * (shimmer_column(k, vec2(p.x + size, p.y)) - c);
		y0 = y0 - k_px * (c - shimmer_column(k, vec2(p.x, p.y - size)));
		y1 = y1 - k_px * (shimmer_column(k, vec2(p.x, p.y + size)) - c);
	}
	float most = shimmer_most();
	float half_px = 0.5 * size;
	return vec4(clamp(x0, p.x - half_px - most, p.x - half_px + most), clamp(x1, p.x + half_px - most, p.x + half_px + most), clamp(y0, p.y - half_px - most, p.y - half_px + most), clamp(y1, p.y + half_px - most, p.y + half_px + most));
}

// (Stage 319) the wall's mean over a box (x0, x1, y0, y1) that need not stand on its rows: each row it covers by how
// much of it it covers (a box folded over, its edges crossed, read as its edges span)
float wall_box(vec4 r) {
	float a = min(r.x, r.y);
	float b = max(r.x, r.y);
	float lo = min(r.z, r.w);
	float hi = max(r.z, r.w);
	if (b - a < 1.0e-3) {
		a = 0.5 * (a + b) - 5.0e-4;
		b = a + 1.0e-3;
	}
	if (hi - lo < 1.0e-3) {
		lo = 0.5 * (lo + hi) - 5.0e-4;
		hi = lo + 1.0e-3;
	}
	if (hi - lo > 3.0) {
		return wall_span(wall_profile(0.5 * (lo + hi)), a, b);
	}
	float sum = 0.0;
	float row = floor(lo);
	for (int k = 0; k < 4; k++) {
		float top = max(lo, row);
		float bottom = min(hi, row + 1.0);
		if (bottom > top) {
			sum = sum + (bottom - top) * wall_span(wall_profile(row + 0.5), a, b);
		}
		row = row + 1.0;
	}
	return sum / (hi - lo);
}

// (Stage 319) the wall as shown over a box past the flames' shimmer (shimmer_box)
vec4 wall_box_shown(vec4 r) {
	vec2 c = vec2(0.5 * (r.x + r.y), 0.5 * (r.z + r.w));
	wall_base = wall_from(c, false);
	if (in_panels(c)) {
		return vec4(0.0);
	}
	if (scene_vec(4).w > 0.5) {
		return infrared_shown(1.0);
	}
	float v = encode1(min(shoulder1(display_exposure() * wall_box(r)), 1.0)); // (Stage 1275: its shoulder)
	return vec4(v, v, v, 1.0);
}

// (Stage 319) the wall's mean over a pixel's box at p that need not stand on its rows (a line of sight bent by a
// flame's shimmer): each row it covers by how much of it it covers (the wall's rows are whole pixels: a row read at
// p.y alone moves by none of a bend under half a pixel)
float wall_rows(vec2 p, float size) {
	float lo = p.y - 0.5 * size;
	float hi = p.y + 0.5 * size;
	if (!(size > 0.0) || size > 3.0) {
		return wall_span(wall_profile(p.y), p.x - 0.5 * size, p.x + 0.5 * size);
	}
	float sum = 0.0;
	float r = floor(lo);
	for (int k = 0; k < 4; k++) {
		float a = max(lo, r);
		float b = min(hi, r + 1.0);
		if (b > a) {
			sum = sum + (b - a) * wall_span(wall_profile(r + 0.5), p.x - 0.5 * size, p.x + 0.5 * size);
		}
		r = r + 1.0;
	}
	return sum / size;
}

// the wall as it is seen at p, past what shimmers there (where shimmer_any)
vec4 wall_seen(vec2 p, float size) {
	return wall_box_shown(shimmer_box(p, size));
}

// whether a pixel looks through nothing but flames (a flame's field's Cones), the wall behind them
bool through_flames(Path q) {
	if (q.layers < 1) {
		return false;
	}
	for (int k = 0; k < MAX_LAYERS; k++) {
		if (k >= q.layers) {
			break;
		}
		int at = HEADER_VECS + body_of(layer_k(q, k).body) * BODY_VECS;
		if (!(scene_vec(at + 2).y > 2.5 && scene_vec(at + 1).x > 4.5)) {
			return false;
		}
	}
	return true;
}

// what the wall seen through a flame at p adds, its box seen at r (shimmer_box; linear, before the exposure): the wall
// over that box less the wall over its own (its flame lets nearly all of it through)
vec3 shimmer_through(vec2 p, vec4 r, float size) {
	if (scene_vec(4).w > 0.5 || in_panels(p)) {
		return vec3(0.0);
	}
	wall_base = wall_from(vec2(0.5 * (r.x + r.y), 0.5 * (r.z + r.w)), false);
	float moved = wall_box(r);
	wall_base = wall_from(p, false);
	float was = wall_rows(p, size);
	return vec3(moved - was);
}

// ---- a view's change (GAME_SPEC §12.3, Stage 42)
//
// While the view of the room moves (a zoom, a pan), the screen shows its pixels at the view it was last made at, the
// anchor, carried to the view now: nothing is traced. When it comes to rest, the scene is made at the new view and
// each pixel starts from the anchor's state carried to it, its content key's shape parts no longer its: so its first
// frame reads its fixed estimate again, and its history holds or starts again as for any change of content (its
// estimate moved by DRIFT_MOST or less: it keeps its corrections and some of its points). A view is (scale, x, y,
// 0): a point l of the layout is at l * scale + (x, y) on the screen.

// where the middle of pixel p of the view `now` is on the anchor's screen (x, y), and how many of the anchor's
// pixels across one of now's spans (z)
vec3 anchor_place(vec2 p, vec4 now, vec4 from) {
	float r = from.x / now.x;
	return vec3((p.x - now.y) * r + from.y, (p.y - now.z) * r + from.z, r);
}

// the anchor's pixel the k-th of a place's samples reads, and its weight: closer, the four pixels about it (between
// their middles); farther, sixteen points evenly over the pixels the place spans
vec3 anchor_sample(vec3 a, int k) {
	if (a.z <= 1.0) {
		float fx = a.x - 0.5;
		float fy = a.y - 0.5;
		float bx = floor(fx);
		float by = floor(fy);
		float tx = fx - bx;
		float ty = fy - by;
		int i = k - 2 * (k / 2);
		int j = k / 2;
		return vec3(bx + float(i), by + float(j), (i == 0 ? 1.0 - tx : tx) * (j == 0 ? 1.0 - ty : ty));
	}
	int i = k - 4 * (k / 4);
	int j = k / 4;
	return vec3(floor(a.x + a.z * ((float(i) + 0.5) / 4.0 - 0.5)), floor(a.y + a.z * ((float(j) + 0.5) / 4.0 - 0.5)), 1.0 / 16.0);
}

int anchor_samples(vec3 a) {
	return a.z <= 1.0 ? 4 : 16;
}

// what the anchor showed at a place (linear): the view's own (3), or the room's at 1x (4)
vec3 anchor_shown(vec3 a, int which) {
	vec3 c = vec3(0.0);
	for (int k = 0; k < 16; k++) {
		if (k >= anchor_samples(a)) {
			break;
		}
		vec3 at = anchor_sample(a, k);
		vec4 v = anchor_vec(which, int(at.x), int(at.y));
		c = c + vec3(v.x, v.y, v.z) * at.z;
	}
	return c;
}

// whether a place of the anchor's screen is within the part of it the anchor holds of the room, `room` (left, top,
// right, bottom): what a view further out shows of the room beyond it is not the anchor's
bool anchor_covers(vec3 a, vec4 room) {
	float half_span = 0.5 * max(a.z, 1.0);
	return a.x - half_span >= room.x && a.x + half_span <= room.z && a.y - half_span >= room.y && a.y + half_span <= room.w;
}

// The state a pixel of the view `now` starts from, carried from the anchor's (made at the view `from`): its fixed
// estimate and what its history adds, the mean of the anchor's there; its noise, their mean; its points, the fewest
// of theirs (none, where any of them had none: a pixel that was the wall, or had only just started; the drift rule
// then takes what its estimate moved by from them, as for any change of content); its
// frames, as many as settle; its content key the scene's colour key (key_z) and none of its shape key.
PixelState anchor_state(vec2 p, vec4 now, vec4 from, float key_z) {
	vec3 a = anchor_place(p, now, from);
	vec3 d = vec3(0.0);
	vec3 prox = vec3(0.0);
	float noise = 0.0;
	float points = 1.0e30;
	for (int k = 0; k < 16; k++) {
		if (k >= anchor_samples(a)) {
			break;
		}
		vec3 at = anchor_sample(a, k);
		vec4 h = anchor_vec(0, int(at.x), int(at.y));
		vec4 x = anchor_vec(1, int(at.x), int(at.y));
		vec4 u = anchor_vec(2, int(at.x), int(at.y));
		d = d + vec3(h.x, h.y, h.z) * at.z;
		prox = prox + vec3(x.x, x.y, x.z) * at.z;
		noise = noise + u.x * at.z;
		points = at.z > 0.0 ? min(points, h.w) : points;
	}
	PixelState s;
	points = points < 1.0 ? 0.0 : points;
	s.hist = vec4(d.x, d.y, d.z, points);
	s.prox = vec4(prox.x, prox.y, prox.z, 0.0);
	s.aux = vec4(noise, points > 0.0 ? SETTLED_FRAMES : 0.0, 0.0, 0.0);
	s.key = vec4(-2.0, -2.0, key_z, -2.0);
	s.anim = vec4(0.0); // (its estimate is read again: its shape key is none; so are its bubbles' colours)
	s.tap = vec4(0.0);
	return s;
}

// (Stage 1737, "What moves is shown where it is": turned) A turned carry's map (c: its carry, rect: its body's rectangle now):
// back, where the part of the body at p now was in the scene before (m + R(p - m) + d, m the rectangle's middle, R the turn
// back by its sine, c.w less CARRY_TURNED); else where the part that was at p is now (its inverse)
vec2 carried_turned(vec2 p, vec4 c, vec4 rect, bool back) {
	float sn = c.w - CARRY_TURNED;
	float cs = sqrt(max(1.0 - sn * sn, 0.0));
	float mx = rect.x + rect.z * 0.5;
	float my = rect.y + rect.w * 0.5;
	if (back) {
		float ax = p.x - mx;
		float ay = p.y - my;
		return vec2(mx + cs * ax - sn * ay + c.y, my + sn * ax + cs * ay + c.z);
	}
	float bx = p.x - mx - c.y;
	float by = p.y - my - c.z;
	return vec2(mx + cs * bx + sn * by, my - sn * bx + cs * by);
}

// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") What the pixel at p takes of the scene's carries, the
// bodies that bend the view and moved since the scene before, straight or (Stage 1737) turned. z 1: the body that bends its
// view is one, and (x, y) is where that body showed, in the frame before, what it shows here: the pixel's state is carried
// from there (carried_state). z 2: a body carried away bent its view before, and another does now, or (Stage 1737) the body
// that bends it is a small one that changed size (CARRY_FRESH): its history starts again at once. z 0: neither (the wall, a
// body that stood, one turned past what a carry takes). Its colour key is left in carry_key (its state's, if carried).
// One place where a pixel's path is found, for every place it is asked at and for a view's rest (the GPU's resample pass):
// a pass's cost follows the size of its code.
OPTICS_THREAD float carry_key = 0.0;
OPTICS_THREAD float carry_cover = 0.0; // (and how much of the pixel a body covers)
OPTICS_THREAD bool carry_over = false; // (Stage 583: and whether it looks through the carried body and another that stood)
OPTICS_THREAD float carry_reshaped = 0.0; // (Stage 1429: and, the body one reshaped (carried_reshaped), how many scenes back a pixel stepped is behind it; 0 none)
OPTICS_THREAD float carry_slip = 0.0; // (Stage 1759: and, the body one turned, how far where its part was lies from the middle of the pixel it takes; 0 none)
OPTICS_THREAD float carry_turning = 1.0; // (Stage 1759: and how many scenes in a row it has turned, this one the first)
vec3 carry_at(vec2 p, float size, bool carries) {
	carry_over = false;
	carry_reshaped = 0.0;
	carry_slip = 0.0;
	carry_turning = 1.0;
	int n = carries ? min(int(scene_vec(CARRY_BASE).x), CARRY_MOST) : 0; // (none asked: the pixel's path alone, its key and cover)
	for (int k = -1; k < CARRY_MOST; k++) {
		if (k >= n) {
			break;
		}
		vec2 at = p;
		int body = -1;
		if (k >= 0) {
			vec4 c = scene_vec(CARRY_BASE + 1 + k);
			if (c.w > 0.5 && c.w < CARRY_FRESH + 0.5) {
				continue; // (reshaped: it stands where it stood, and no other's pixel is its)
			}
			body = int(c.x);
			vec4 rect = scene_vec(HEADER_VECS + body * BODY_VECS);
			at = vec2(p.x + c.y, p.y + c.z); // (where the body's part that was here is now)
			if (c.w > CARRY_TURNED - 1.0) {
				at = carried_turned(p, c, rect, false);
			}
			if (at.x < rect.x - 1.0 || at.y < rect.y - 1.0 || at.x > rect.x + rect.z + 1.0 || at.y > rect.y + rect.w + 1.0) {
				continue;
			}
		}
		Path q = path_of(at, size);
		if (k >= 0) {
			if (q.refractor == body) {
				return vec3(0.0, 0.0, 2.0);
			}
			continue;
		}
		carry_key = q.key.z;
		carry_cover = q.cover;
		if (q.cover <= 0.0 || q.relay >= 0 || q.refractor < 0) {
			return vec3(0.0); // (the wall; or nothing bends its view: it is drawn at once whatever it showed)
		}
		for (int j = 0; j < CARRY_MOST; j++) {
			if (j >= n) {
				break;
			}
			vec4 c = scene_vec(CARRY_BASE + 1 + j);
			if (int(c.x) == q.refractor) {
				if (c.w > CARRY_FRESH - 0.5 && c.w < CARRY_FRESH + 0.5) {
					return vec3(0.0, 0.0, 2.0); // (Stage 1737: small and reshaped: its history starts again at once)
				}
				carry_over = carried_over_another(q);
				if (c.w > CARRY_TURNED - 1.0) {
					vec2 from = carried_turned(p, c, scene_vec(HEADER_VECS + q.refractor * BODY_VECS), true);
					float sx = from.x - floor(from.x) - 0.5;
					float sy = from.y - floor(from.y) - 0.5;
					// (Stage 1759: from the middle of the pixel it takes, where that is its own: a neighbour's state is a step of a pixel
					// that its turn shows anyway; marking those too cost the GPU some 7 % of a play, the user's limit 1.4 %)
					bool own = floor(from.x) == floor(p.x) && floor(from.y) == floor(p.y);
					carry_slip = own ? sqrt(sx * sx + sy * sy) : 0.0;
					carry_turning = max(1.0, floor((c.x - floor(c.x)) * TURNING_PARTS + 0.5));
					return vec3(from.x, from.y, 1.0); // (Stage 1737: turned, where its part was)
				}
				if (c.w > 0.5) {
					carry_reshaped = c.y;
					return vec3(p.x, p.y, 1.0); // (no distance: its own state, if it is behind)
				}
				return vec3(p.x - c.y, p.y - c.z, 1.0);
			}
		}
	}
	return vec3(0.0);
}

// (Stage 1429) Whether a pixel the carry found reshaped (carry_reshaped) is behind its body: stepped `waited` runs before the
// one before this (0: in that one), it shows the body as it was that many scenes back and one more
bool carry_behind(float waited) {
	return carry_reshaped > 0.0 && waited + 1.0 >= carry_reshaped;
}

// (Stage 1759, "What moves is shown where it is": turned) Whether a pixel a turned carry reached has slipped from its body: it
// takes the state of the pixel nearest where its part was, carry_slip from that pixel's middle, so a turn of under half a pixel a
// frame leaves each pixel its own state while the part it showed moves on (a neighbour's state, carry_slip 0, is not marked).
// Stepped `waited` runs before the one before this, what it shows has slipped about that many and one more times as far, but
// never over more frames than its body has turned in a row (carry_turning: one that stood showed where it stood): from
// a quarter of a pixel (at a half, a quick start's frames still broke O50: up to 20.7 %) it is marked by the carry
// (CARRIED_BEHIND) and traced at once, as one behind its reshaped body is, counted in no other's turn
const float CARRY_SLIP_MOST = 0.25;
bool carry_slipped(float waited) {
	return carry_slip > 0.0 && (min(waited, carry_turning - 1.0) + 1.0) * carry_slip >= CARRY_SLIP_MOST;
}

// The state a carried pixel starts from: the state `from` the pixel it came from had (its estimate, its history, its noise,
// its frames and what it asks, as the anchor's of a view that moved, anchor_state), under a key that is no content's and
// no arrival's (CARRIED: its beam is its own place's of before, which stands no more, so it is traced again on its tile's
// turn as one whose rays moved, record_waits; with no record of its own, at once). Its bubbles' colours are read again.
// carried_from: whether a key is a body's pixel's, one a step or a carry has left (not a history to start again, -1; not
// the wall's, its tag's first -1, or -3 where a view's rest left it): what a host that reads the key before the carry asks
// of the pixel carried from. One that cannot (the GPU's pass writes the keys it would read) asks its own of the state.
const float CARRIED = -4.0;
bool carried_from(vec4 key) {
	return key.x != -1.0 && key.x != -3.0;
}
PixelState carried_state(PixelState from, float key_z) {
	PixelState s;
	float points = from.hist.w < 1.0 ? 0.0 : from.hist.w;
	s.hist = vec4(from.hist.x, from.hist.y, from.hist.z, points);
	s.prox = vec4(from.prox.x, from.prox.y, from.prox.z, 0.0);
	s.aux = vec4(from.aux.x, from.aux.y, from.aux.z, 0.0);
	s.key = vec4(CARRIED, CARRIED, key_z, CARRIED);
	s.anim = vec4(0.0);
	s.tap = vec4(0.0);
	return s;
}

// (Stage 583, "What moves is shown where it is": over another) A carried pixel whose picture is visibly not the one that
// stood at its place the frame before is marked in its key (CARRIED_APART, its last part): where a carry changed what a
// place shows, an edge crossed it, the carried vessel's own (the carry is right) or one of what shows through it, which
// stood (the carry dragged it). seen_apart: two shown colours (encoded) more than SEEN_APART apart in a channel.
// seen_plain: what a state shows of its estimate alone, for a host with no shown picture of the frame before.
const float CARRIED_APART = -5.0;
const float CARRIED_BEHIND = -6.0; // (Stage 1759: one slipped from its turned body, carry_slipped: traced at once)
const float SEEN_APART = 6.0 / 255.0;
bool seen_apart(vec3 a, vec3 b) {
	return max(abs(a.x - b.x), max(abs(a.y - b.y), abs(a.z - b.z))) > SEEN_APART;
}
vec3 seen_plain(PixelState s) {
	vec3 c = display_light(display_exposure() * vec3(s.prox.x + s.hist.x, s.prox.y + s.hist.y, s.prox.z + s.hist.z));
	return vec3(encode1(c.x), encode1(c.y), encode1(c.z));
}

// what the pixel shows: the fixed estimate and what its history adds, sRGB-encoded; where no body is, the wall
vec4 shown_bare(Path q, PixelState s) {
	// (Stage 319) past what shimmers there: the bare wall, or the wall through flames alone (no beamed pixel's)
	vec4 seen = vec4(0.0);
	bool shimmers = false;
#ifndef OPTICS_NO_SHIMMER
	shimmers = shimmer_any(vec2(q.x, q.y)) && (q.cover <= 0.0 || through_flames(q));
	if (shimmers) {
		seen = shimmer_box(vec2(q.x, q.y), q.size);
	}
#endif
	if (q.cover <= 0.0) {
#ifndef OPTICS_NO_SHIMMER
		if (shimmers) {
			return wall_box_shown(seen);
		}
#endif
		return wall_shown(vec2(q.x, q.y), q.size);
	}
	if (scene_vec(4).w > 0.5) {
		// the debug infrared view (Stage 46): the band signal's mean, its temperature, its colour
		vec3 bubbles_ir = bubbles_shown(s); // (Stage 233: the long-wave signal's line; the palette after it)
		return infrared_shown((s.prox.x + s.hist.x + s.prox.y + s.hist.y + s.prox.z + s.hist.z + bubbles_ir.x + bubbles_ir.y + bubbles_ir.z) / 3.0);
	}
	// (and a sensor's display, what it shows through what is in front of it: Stage 46; Stage 233: its bubbles at the
	// display's phase)
	vec3 shimmer = vec3(0.0);
#ifndef OPTICS_NO_SHIMMER
	if (shimmers) {
		shimmer = shimmer_through(vec2(q.x, q.y), seen, q.size);
	}
#endif
	vec3 c = display_light(display_exposure() * (vec3(s.prox.x + s.hist.x, s.prox.y + s.hist.y, s.prox.z + s.hist.z) + bubbles_shown(s) + relay_light(q) + shimmer)); // (Stage 90: its exposure)
	return vec4(encode1(c.x), encode1(c.y), encode1(c.z), 1.0);
}

// (Stage 706) that, tinted by the aid where a source has one (none: as it was)
vec4 shown(Path q, PixelState s) {
	vec4 c = shown_bare(q, s);
#ifndef OPTICS_NO_SHIMMER
	if (shimmer_any(vec2(q.x, q.y))) {
		c = shimmer_tinted(vec2(q.x, q.y), c);
	}
#endif
	return c;
}
