#pragma once

#include "chem/optics.hpp"
#include "chem/path.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_trace.hpp"
#include "lab/surface.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// What the renderer is given (GAME_SPEC §12, §12.2): the bodies on the screen,
// what each holds as spectra at 1 nm (and narrow lines beside them), and each
// light's energy table, all computed from the live state. The GPU reads them
// as buffers; the same per-pixel source compiled as C++ reads them here, as
// the reference.
namespace lab {

namespace optics_layout {
// The shapes' head (Stage 29, 30): SHAPE_BLOCK vec4s a body: its shape's start (-1: it bends nothing), whether it
// is made as glassware, whether what lies in it is given, its turn (radians, clockwise as seen); the turn's
// pivot (pixels) and its cosine and sine; its rectangle upright; the room's up in its frame (x, y), whether it
// holds liquid, the liquid's level (cm along up); its vortex's depth, half width and half depth, whether it
// holds sediment; the vortex's middle (x, y), the sediment's level, its pile's height; the pile's half width
// and half depth, its middle (x, y).
// (Stage 127) Its eleventh and twelfth vec4s: its liquid's strata (GAME_SPEC §12.3, A vessel's liquids, each its own
// medium): how many (STRATA_LIE; under two: one liquid, its own rows'), then the levels of the boundaries between them
// from the lowest (cm along up, as the liquid's level); and each stratum's set of spectra from the lowest (STRATA_SETS:
// its liquid's index row and k row are the stratum's own).
// (Stage 165) Its thirteenth to fifteenth vec4s: its liquid's surface's shape (GAME_SPEC §11, lab/surface.hpp; from
// SURFACE_LIE): whether (0 level, 1 an edge about the level's cut, 2 a pool that ends at its footprint), the lowest
// and the highest it stands over its level (cm), one spare; the footprint's half width and half depth, its edge's
// arc's height and width at the start of the level's line; and at its end, and the footprint's middle (x, y; cm in
// its frame). Whether it holds liquid (its fifteenth number) is then 2 (a surface nowhere under its level) or 3 (one
// that may be: a pool, mercury's), where a level surface's is 1.
// (Stage 485, GAME_SPEC §11 What floats) Its sixteenth and seventeenth vec4s (SLABS_LIE): the slabs of solids that lie in
// its liquid off its floor (a cream under its surface, beads on a boundary between its liquids), SLABS_MOST at most, each
// from a level to a level (cm along up, as the liquid's level; the two alike: none), from the lowest.
// (Stage 568, GAME_SPEC §12.3 "What is held up, drawn where it was") Its eighteenth (TINTS_LIE): where its colour alone changed with its
// content, which moves no ray (what it holds up by height): a bit a cell of TINT_CELL rows of the screen from TINT_FROM over
// its top, 24 a number, the first and the last cell all beyond.
// (Stage 645, GAME_SPEC §11 What floats) Its nineteenth and twentieth (RAFT_LIE): what floats at its surface, the heap it
// stood as on its floor: its cone over its top slab's top (its height, half width and half depth; its middle (x, y), as
// the sediment's pile's; a height of 0: none, the slab level as before), its top slab's index, and 1 where its slabs'
// levels are their own over its surface (something stands over it: else the top one's is drawn past it, cut by it).
inline constexpr int SHAPE_BLOCK = 20;
inline constexpr int STRATA_LIE = 40, STRATA_SETS = 44, SURFACE_LIE = 48, SLABS_LIE = 60, SLABS_MOST = 4, TINTS_LIE = 68, RAFT_LIE = 72;
inline constexpr double TINT_CELL = 12.0, TINT_FROM = 24.0;
// (Stage 83) the head's 39th and 40th numbers (its tenth vec4's z and w): the body's depth (pixels away from the eye
// from its layer's plane), and the body it stands in, its index and one more; on a body that stands in none, how many
// stand in it, the bodies after it (three at most), and eight more if its group holds a mirror, negated: -(n + 8 m)
inline constexpr int DEPTH_LIE = 38, WITHIN_LIE = 39;
inline constexpr int MAX_BODIES = 256;
// bodies, the backdrop on the bench and off it, lights; the bench's rectangle; the wall's distance behind
// the bench's plane (pixels), the radiance of the room in front, whether anything refracts (1 or 0), whether
// bands are cut at the edges a bent view crosses (1 or 0); the gap between two layers' planes (pixels), the
// nearest layer any body is on, the room's side (0: none) and its cells' width (pixels; Stage 33); the room's middle
// on the screen (Stage 42: where the view puts it), the room's temperature (K) and the range the whole pass is read
// in (Stage 46: 0 the visible, 1 the long-wave: the debug infrared view). The first vec4's w: where the long-wave
// rows begin among the rows (Stage 46). The sixth (Stage 46): where the layout's (0, 0) is on the screen, how wide a
// square of the screen's grid is there (GRID_SQUARE at the view), 0.
// The seventh and eighth (Stage 61): the screen's panels' rectangles (x, y, w, h, on the screen), where a pixel that
// sees only the wall is left to the screen's own drawing (alpha 0), and behind glass the bench's ruling is drawn.
// The ninth (Stage 78): the room's faces' ruling (all but the wall's): their white, their lines' radiance, a line's
// width and their pitch (pixels at the view; a pitch of 0: the faces plain, each its mean). A ray that comes to a
// face off its black edge cells is put at FACE_X + face * FACE_STRIDE + u, FACE_Y + v (the face's own place, from
// its corner: 0 the front, 1 and 2 the left and right, 3 and 4 the top and bottom).
// The tenth (Stage 290): while zoomed, the view's part of the screen (x, y, w, h; w 0: none, all of it the view's), past
// which the bench's bodies are not seen, only the panels' own and what is in hand.
// The eleventh (Stage 290): while zoomed, the wall's depth and the layers' gap for a ray from past the view (the panels'
// pixels: as at 1x, at the pass's scale), and (Stage 294) where the screen's own wall begins in the wall's table, as
// drawn and behind glass: the wall a ray from past the view reads (the room's tables, the first two, are the room at the
// view, continued past it); zero at 1x (every ray the room's).
// The twelfth (Stage 319, GAME_SPEC §12.5 Heat shimmer; Stage 380: every source of heat's): its x, how many sources' shimmer
// is drawn (up to SOURCES_MOST), each a block of SOURCE_VECS vec4s from SOURCE_BASE, the header's last.
// A source's block (lab/shimmer.hpp's Shape::slots): S_RECT its box (pixels: a flame's drawn box, a vessel's outside);
// S_PLUME its air's refractivity a metre of its box's half width, that half width (m), its plume's virtual origin under
// where it begins and its rise a second there (half widths); S_MORE its turbulence (its column's rms, a share of its
// mean's), its plume's excess ((T0 - T_room) / T_room: a cold one's negative, its plume sinking from its box's bottom),
// radius (its deficit's 1/e, half widths) where it begins, how far past that it is drawn (half widths); S_WHERE its
// flame's first body and one more (0: a body with no field: its sides' layer instead), where its plume begins (a share
// of its box's height), its eddies (cycles a radius), where its turbulence begins (a share of its box's height);
// S_SIDE its layer (REFRACT's y, the wall's depth behind it), its sides' boundary layer: the deficit at its wall
// (1 - rho / rho_room: a cold wall's negative), how thick it grows (half widths at one half width from where it
// begins, as the quarter power of the height), and its outside's radius at its top (a share of its half width); a
// vessel's S_WHERE's y its outside's radius at its foot (its plume begins at its top, or a cold one's at its foot).
// (Stage 706) S_TINT the aid's (a mouth's gas, GAME_SPEC §12.5): its colour, and its opacity a unit of its column of
// index (none: 0)
// (Stage 721) S_GROUND where a sinking plume lands (pixels: the bench's row under it, or a vessel's mouth it falls
// into; 0: none), and the layer it spreads into over the bench there: its radius and depth (half widths) and its
// density's deficit (as drawn: negative)
inline constexpr int SHIMMER_VEC = 11, SOURCE_BASE = 12, SOURCE_VECS = 7, SOURCES_MOST = 8;
inline constexpr int S_RECT = 0, S_PLUME = 1, S_MORE = 2, S_WHERE = 3, S_SIDE = 4, S_TINT = 5, S_GROUND = 6;
inline constexpr int HEADER_VECS = SOURCE_BASE + SOURCES_MOST * SOURCE_VECS; // (the sixth's w, Stage 61: where the wall behind glass begins in the wall's table)
inline constexpr double FACE_X = 131072.0, FACE_STRIDE = 65536.0, FACE_Y = 131072.0;
inline constexpr int BODY_VECS = 13; // (Stage 159: its vec4 8, a vessel's bubble plume; Stage 233: 9 and 10, its bubbles drawn; Stage 316: 11, its flocs; Stage 648: 12, a flame's parts)
// (Stage 233, GAME_SPEC §11 Bubbles as a texture) its vec4 9: its steam bubbles' number a cubic centimetre at its floor,
// their radius there (cm) and their rise (cm/s), and (Stage 281, every body's) its light's tag: everything of it the
// pass's shading reads, which a kept beam that brought its light as light is held to; its vec4 10: a reaction's gas's bubbles' number a cubic
// centimetre, their radius and rise, and the plume's number (its bubbles the gas's). 0 for any other body.
inline constexpr int BUBBLES_DRAWN = 9, GAS_DRAWN = 10;
// (Stage 316, GAME_SPEC §11 A precipitate's flocs) its vec4 11: its flocs' number a cubic centimetre where they are, their
// radius (cm) and fall (cm/s), drawn as its haze is (its solids' extinction then not MORE's x but its bubbles'); and 1
// where its held-up solids are drawn by height (its set's BANDS_ROW from HELD_AT: HELD_SAMPLES from its floor to its
// level, each a share of MORE's x there, their mean one), 0 where they are mixed through. 0 for any other body.
inline constexpr int FLOCS_DRAWN = 11; // (Stage 560: or a liquid's drops, z below 0: rising)
// (Stage 314, GAME_SPEC §12.5 "A flame moves") A flame's field's Cone: FLAME_CYCLE (BUBBLES_DRAWN's x, y, z) its flame's
// first body (the one a pixel's cache names for all of them), how fast it puffs (Hz), and 0; FLAME_WEIGHTS (GAS_DRAWN)
// each channel's light a unit of its column (its luminance: inner, mantle, soot, hot), what its cache's ratio weighs by;
// (Stage 498) FLAME_X and FLAME_Z (a vessel's plume's and its flocs') its CIE X and Z: a ratio for each, so its hue too.
// Its field's block in the images: its mean grid, then its harmonics' (FIELD_BLOCKS grids of 16 x 48 vec4s)
inline constexpr int FLAME_CYCLE = BUBBLES_DRAWN, FLAME_WEIGHTS = GAS_DRAWN, FLAME_Z = 8, FLAME_X = FLOCS_DRAWN;
// (Stage 648, GAME_SPEC §12.5 A flame's fields; the inbox, q359 A) A flame is one body whatever its channels, so it takes
// one layer of a pixel's path whatever overlaps it (five bodies met at a crucible's bottom over a Bunsen: the crucible,
// its soot film and a flame's mantle, soot and inner cone, and the pass keeps four): FLAME_CYCLE's z how many parts it
// has besides its own channel (its MORE's), and FLAME_PARTS each one's set of spectra and its code (set FIELD_PART_SETS
// + MORE's z's code) and its scale (MORE's w's), in the order they lie from the eye's far side (each part's light passes
// those after it). Its own set and channel are its mantle's (what its shimmer, its metals' light and its narrow lines are
// of); 0 for any other body.
inline constexpr int FLAME_PARTS = 12, FIELD_PARTS_MOST = 2, FIELD_PART_SETS = 32;
inline constexpr int FIELD_BLOCKS = 7;
// The room in squares (GAME_SPEC §12.3, Stage 22; Stage 46: the layout's, at the view, so the whole room is in them
// at any view, on the screen or off it): each lists the bodies whose rectangles (and a pixel
// round them) reach into it, in painting order, the nearest the eye last: its count and up to GRID_SLOTS
// bodies, in GRID_VECS vec4s. A pixel looks at its square's bodies alone. Where more reach in, the nearest are
// kept (Stage 26: fifteen, not seven: two signal parts side by side, each a face, a lamp and ports, straddle
// one square of the screen, and the first of them were left out, half a part unseen; Stage 740: thirty-one, not fifteen: at
// a near view a square is 135 px, and a pipette's falling stream, 16 pieces in one square, left the flask behind it out, its
// glass gone for three seconds. A pixel reads only as many as its square lists).
inline constexpr int GRID_SQUARE = 40, GRID_COLS = 48, GRID_ROWS = 27, GRID_SLOTS = 31, GRID_VECS = 8;
inline constexpr int GRID_BASE = HEADER_VECS + MAX_BODIES * BODY_VECS;
// (Stage 518, GAME_SPEC §12.3 "Where a beam's rays flew") After the squares: where bodies moved between the scene before and
// this one, a box on the screen (x0, y0, x1, y1; x1 under x0: nowhere); whether only bodies of the nearest layer did (what
// is in hand), within the depths that layer is read to hold (y to z, room's: FRONT_DEEP gaps about its plane); the cells of
// the screen the box reaches into (MOVED_COLS by MOVED_ROWS, two rows a float, a bit a cell; the edges' reach
// MOVED_OFF past the screen); then each body's signature of the shapes its rays may reach (its lies' [29]) as the scene
// before had it, four to a vec4 (-1: none that a kept beam may stand on); and so its SET's z (-1 too where any of what it
// signs looks otherwise than it did: then a pixel is coloured again).
inline constexpr int STOOD_BASE = GRID_BASE + GRID_COLS * GRID_ROWS * GRID_VECS;
inline constexpr int STOOD_VECS = 4, MOVED_COLS = 12, MOVED_ROWS = 8;
inline constexpr double FRONT_DEEP = 0.3, MOVED_OFF = 400.0;
// (Stage 550, GAME_SPEC §12.3 "A tile at rest") Last, what the squares say of themselves: two numbers a square, two
// squares a vec4, that change whenever anything a pixel there reads of the scene to find what it looks through does
// (path_of): its bodies as they stand, what is in them, the wall, the view; not a temperature that shows in no light
// the pass reads, nor the air's shimmer. Both 0: not said (a scene laid out by no compose), and no tile there rests.
// (Stage 553, GAME_SPEC §12.3 "A level that moves") And two numbers a body more: its signature (IDS's y) as the scene before
// had it, where nothing of it has changed since but where what lies in it lies (else -1), and, the same way, what its
// surroundings looked like then (SET's z): a pixel whose rays pass none of the rows that changed goes on as it was.
inline constexpr int LAY_BASE = STOOD_BASE + STOOD_VECS + MAX_BODIES / 4 + MAX_BODIES / 4;
// (Stage 564, GAME_SPEC §12.3 "A slight move of the rays") And three more: its shape's tag, and its surroundings' signature
// of theirs, as they were before its liquid's index, or that of one of them, last moved slightly (-1: none waits), and that
// signature as the scene before had it for a tile still to take it up: what those tiles go on by. How much of the screen
// that is yet: STOOD_BASE's second vec4's w (0: none).
inline constexpr int BENT_BASE = LAY_BASE + MAX_BODIES / 4 + MAX_BODIES / 4;
inline constexpr int SQUARES_BASE = BENT_BASE + 3 * (MAX_BODIES / 4);
// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") Last, the carries: the bodies that bend the view and stand
// elsewhere than in the scene before, as they were but for where they stand, the view the same. First how many (CARRY_MOST at
// most); then each's body and how far it went in whole pixels (its place now, rounded, less its place before, rounded: a
// picture carried many times over is never a pixel from where its body is). Nothing moved since the scene before: the block
// as it was. Which scene they are from, and where on the screen they reach: OpticsScene's carry_from and carry_box.
inline constexpr int CARRY_BASE = SQUARES_BASE + GRID_COLS * GRID_ROWS / 2;
inline constexpr int CARRY_MOST = 16;
// (Stage 1429, "What moves is shown where it is": reshaped) a carry whose w is 1 is of no distance: its body's own size changed
// (a balloon filling; not its motion), and its y the fewest scenes back, of the last RESHAPE_KEPT, it differed and its outline
// stood more than RESHAPED_PX from where it is: a pixel last stepped that many scenes back or more is behind it
inline constexpr int RESHAPE_KEPT = 9;
inline constexpr double RESHAPED_PX = 1.0;
inline constexpr size_t OUTLINE_FLOATS = 6; // (a scene's: its rectangle, its made height and width in cm)
// (Stage 1737, "What moves is shown where it is": turned) a carry whose w is within 1 of CARRY_TURNED is of a body that turned: w
// less CARRY_TURNED the sine of the turn from now back to the scene before, and its y and z where the middle of its rectangle
// now was then, from that middle: a pixel's part was at m + R(p - m) + (y, z). TURN_CARRIED: the most sine a frame carried
// (Stage 1759) its x the body's index and, in TURNING_PARTS, how many scenes in a row it has turned, this one the first: a
// pixel's state has slipped from its part over those at most, whatever it waited (one that stood before has slipped none).
// In a row: the screen's frames one after another, each making its carries (a still scene, a pause in the hand, ends it)
inline constexpr double CARRY_TURNED = 8.0;
inline constexpr double TURN_CARRIED = 0.5;
inline constexpr double TURNING_PARTS = 32.0;
static_assert(TURN_CARRIED < 1.0 && CARRY_TURNED - TURN_CARRIED > 1.5); // (a turn back, its sine less than naught, is still more than CARRY_TURNED - 1 and never read as reshaped)
// (Stage 1737, "What moves is shown where it is": reshaped, small) a carry whose w is CARRY_FRESH is of a body that bends the
// view, not carried, whose rectangle changed its size since the scene before (a stream as it narrows), the frame's such bodies together at most
// FRESH_MOST_PX (one that would pass it waits its tile's turn): each pixel that looks through it is traced afresh in that frame, its history started again
inline constexpr double CARRY_FRESH = 2.0;
inline constexpr double FRESH_MOST_PX = 4096.0;
inline constexpr int SIZE_VECS = CARRY_BASE + 1 + CARRY_MOST;
// within a body; REFRACT: its glass's thickness (cm), its layer (0: the bench's; each one more a gap nearer
// the eye), its floor's thickness (cm: glass all through, which what it holds rests on), whether it refracts.
// Its vec4 6 (Stage 45; until Stage 35 where a body's refraction map lay): a vessel's boiling's bubbles, its steam
// bubbles' extinction a centimetre at its floor (times 1 - g: the share their scattering turns back), the height over its floor where they end (cm), the exponent their
// extinction falls by to there, (1 - z / end)^exponent, and a reaction's gas's extinction a centimetre, the same at
// every height (GAME_SPEC §11); 0 for any other body. (Stage 159) Its vec4 8: a vessel's bubble plume from an
// electrode, its extinction a centimetre (times 1 - g), its axis's x and its radius (pixels), the height over its floor
// it rises from (cm); 0 for none. (Stage 473) A vessel's MORE w: the height over its floor of what lies level under its
// upright heap (pixels; 0: none), the heap from it to FORM w, its foot MORE z from the axis.
// Stage 46 (GAME_SPEC §12.4): its temperature (K: what it emits by) is its SET's y, and the rays it is hidden from
// (bits: a ray of a sensor's that carries one of them passes it by) its GLOW's w.
// A prism (FORM x = 2): MORE and GLOW x, y hold its three corners (cm from its centre, x across and z away from
// the eye), GLOW z its centre's offset from its rectangle's (pixels)
// SET: the set of spectra it is made of (a row set of `rows`), unused, a signature of the bodies of a layer
// behind it that stand in its rows (where they stand, what they are and hold; 0: none), whether it is set
// upside down.
// FORM x is its shape: 0 a cylinder (a vessel), 1 a ball (a balloon), 2 a prism; 3 a slab, 4 a bar, 5 a cone
// (Stage 22: FORM z its size, a slab's corners' radius or a bar's width; MORE a bar's two ends)
inline constexpr int RECT = 0, FORM = 1, MORE = 2, GLOW = 3, IDS = 4, REFRACT = 5, STEAM_VEC = 6, SET = 7;
// (Stage 46) where in the table a body's temperature is (SET y), and its hidden bits (GLOW w), as vec4 and part
inline constexpr int KELVIN_VEC = SET, KELVIN_PART = 1, HIDDEN_VEC = GLOW, HIDDEN_PART = 3;
// each set of spectra (Stage 22: what a body is made of, named by its SET; a vessel's is its own), ROW values
// at 1 nm from 380 nm: its liquid's optical depth per centimetre
// (natural), its solids' reflectance, its wall's optical depth at the reference thickness, its
// liquid's refractive index, its wall's, and what its solids glow with (Planck's law times their
// emissivity, as a multiple of the room's light at that wavelength: a light in the pass like the wall's), and what
// its bubbles turn back (Stage 45: their single-scattering albedo, data/optics/media.json's scatterers; 0 where it
// has none)
// And each row's long-wave segment (GAME_SPEC §12.4, Stage 46): LWIR_ROW values at 20 nm from 8000 nm, the same
// quantities in the band (the liquid's absorption, 1/cm; the solids' reflectance, 1 - emissivity; the wall's depth:
// glass's absorption, 1/cm, a membrane's at its reference thickness; the indices, each the real one with n + ik's
// reflectance; no light of its own: a body's long-wave light is its temperature's; no bubbles: they are in water,
// opaque there), after all the sets' visible rows, set after set: row r of set s at the header's base +
// (s ROWS_PER_SET + r) LWIR_ROW. A thing that glows (a cone: a flame) holds its absorption per pixel of path in its
// liquid's row.
inline constexpr int ROW = 401;
inline constexpr int LWIR_ROW = 301;
// And a layered vessel's bands (Stage 47: its column's layers, GAME_SPEC §6): their count, then for each from the
// bottom its set (whose liquid row is that layer's) and the heights over the floor it lies between, cm; 0 for a
// vessel that is one layer (its own liquid row is all of it). At most MAX_BANDS.
// And (Stage 53) a vessel's temperatures by height (TEMPS_ROW): its wall's rings, their count (0: none) and for each
// from its floor up the height of its middle over its upright base (cm) and its temperature (K); from TEMPS_CONTENTS
// its contents' layers, their count (0: one temperature, the body's) and for each from the bottom its middle's
// level in its frame (cm, as its bands') and its temperature; at TEMPS_HOTTEST the hottest of them all, then a
// signature of them (what a pixel's history follows, in place of the body's one temperature).
// And (Stage 78) its liquid's k, the imaginary part of its index (LIQUID_K_ROW: a metal's; nought for a clear liquid):
// a ray that comes to a liquid with k is turned back by its complex Fresnel reflectance and never goes in.
// And (Stage 382, GAME_SPEC §12 A gas's colour) what the gas over its contents takes from the light, 1/cm (GAS_ROW: its
// cell's gases' Σ ε c ln 10, c the gas's moles over its volume; nought for a clear gas), crossed along a layer's
// `gas_cm`. (The temperatures' row stays the last: a body's colour tag is made of the rows before it.)
inline constexpr int ROWS_PER_SET = 11;
inline constexpr int LIQUID_ROW = 0, SOLID_ROW = 1, WALL_ROW = 2, LIQUID_INDEX_ROW = 3, WALL_INDEX_ROW = 4, GLOW_ROW = 5, BUBBLE_ROW = 6, BANDS_ROW = 7, LIQUID_K_ROW = 8, GAS_ROW = 9, TEMPS_ROW = 10;
inline constexpr int TEMPS_CONTENTS = 49, TEMPS_HOTTEST = 399, MAX_RINGS = 24;
// (Stage 455, GAME_SPEC §12.1 "A column drawn graded") a band's entry: its set, its bottom and its top, its middle, and
// the shares of the differences to the band's under it and over it its colour runs on into, from its middle to theirs
// (0: a step; across liquids that do not mix, a slug's, a column's ends); (Stage 537) then those its index runs on by: a
// ray's way follows these and no other, so a colour that spreads where the index stands traces nothing again
inline constexpr int BAND_STRIDE = 8, BAND_INDEX_RUNS = 6;
inline constexpr int MAX_BANDS = 41; // (1 + 8 a band in a row of 401, under HELD_AT: a column holds 32 layers)
// (Stage 316) a vessel's held-up solids by height, in its own set's BANDS_ROW (vec4 11's w), before its last place, a split's
inline constexpr int HELD_AT = 336, HELD_SAMPLES = 64;
// (Stage 568, GAME_SPEC §12.3 "What is held up, drawn where it was") Just before them, the row its samples stand from (pixels
// down the screen: its floor's; FLOCS_DRAWN's w the samples a row from there up): they stay where they are while its level moves. 0:
// they reach from its floor to its level.
inline constexpr int HELD_FLOOR = HELD_AT - 1;
static_assert(1 + BAND_STRIDE * MAX_BANDS <= HELD_FLOOR && HELD_AT + HELD_SAMPLES < ROW);
// (Stage 476, GAME_SPEC §11 A sediment's strata coloured) a vessel's strata's table, in its own set's TEMPS_ROW after its
// contents' temperatures: how many parts its sediment is drawn in (0: one, its own set's colour; its level's bands and
// then its pile), the first of the sets their colours take, each band's top in its lie's frame (cm, as SHAPE_BLOCK's
// sediment level), and from SEDIMENT_KEYS each part's key: 0 its own set's colour, k the first set's k-th (each a copy of
// its own set but for its solids' rows). A ray that ended in its sediment is coloured by the part it ended in. (Stage
// 487) At SEDIMENT_CLOUD what it holds up's key: its solids but what its strata hold, coloured alike; a layer of it that
// is not its sediment is coloured by that set. (Stage 485) From SEDIMENT_SLABS each slab's key (SLABS_LIE's), its own
// solids'. The table is written where any key is not 0
inline constexpr int SEDIMENT_AT = 160, SEDIMENT_SETS = 9, SEDIMENT_KEYS = 2 + SEDIMENT_SETS - 1, SEDIMENT_CLOUD = SEDIMENT_KEYS + SEDIMENT_SETS, SEDIMENT_SLABS = SEDIMENT_CLOUD + 1, SEDIMENT_TABLE = SEDIMENT_SLABS + SLABS_MOST;
static_assert(TEMPS_CONTENTS + 1 + 2 * MAX_BANDS <= SEDIMENT_AT && SEDIMENT_AT + SEDIMENT_TABLE <= TEMPS_HOTTEST);
// narrow lines of the liquids: centre (nm), full width at half maximum (nm), optical depth per centimetre at the peak, unused
inline constexpr int MAX_LINES = 256;
// the lights: the room's, 4,097 entries of (nm - 380, the colour up to it: X, Y, Z)
inline constexpr int LIGHT_ENTRIES = 4097;
// and after them the table the other way: the share of its energy up to each whole nm from 380 (x), ROW of them,
// with the light's radiance there (y: W / m2 / sr / nm), which a body's emission is a multiple of
inline constexpr int LIGHT_SIZE = LIGHT_ENTRIES + ROW;
// Stage 46: two lights, one a range (GAME_SPEC §12.4): the visible room's; and the long-wave room's, a black body at
// the room's temperature times the sensor's response, its entries' colour the share of its signal (X = Y = Z), its
// table the other way at each 20 nm from 8000 nm (LWIR_ROW of them)
inline constexpr int LIGHTS = 2;
// The wall as a table (GAME_SPEC §12.3), in vec4s. The edges of everything drawn on it are its
// breakpoints across; between two it is one radiance on any row of pixels (the shapes over a row's
// height averaged). Rows alike share a profile.
//   [0]                          breakpoints m, profiles, the wall's tag (pixels that show it alone follow it), 0
//   [WALL_ROW_BASE + y]          the profile of pixel row y (x), for y from -1 to WALL_ROWS: the screen's rows,
//                                the row over them and the row under them (where a ray lands beyond the screen
//                                it reads the wall as it is just past the screen's edge, Stage 30)
//   [WALL_COLUMN_BASE + c]       the cell that x = c is in: how many breakpoints are at or left of it (x)
//   [WALL_BREAK_BASE + j]        breakpoint j (x), ascending
//   then, a profile after another, m + 1 cells each: cell j is from breakpoint j - 1 to breakpoint j
//                                (the first from the far left, the last to the far right):
//                                (its radiance, the profile's integral from breakpoint 0 to the cell's
//                                left end in two parts, coarse and fine: their sum, exactly; 0)
inline constexpr int WALL_ROWS = 1080, WALL_COLUMNS = 1920;
inline constexpr int WALL_ROW_BASE = 2, WALL_COLUMN_BASE = WALL_ROW_BASE + WALL_ROWS + 1, WALL_BREAK_BASE = WALL_COLUMN_BASE + WALL_COLUMNS;
// A shape's outline (Stage 33), after its patches: how far from its axis it reaches in each of this many bands
// of its height (its head says between which heights: z and w).
// (Stage 96) a piece of a path's shape in the shapes' buffer: vec4s (optics_shapes lays them out)
inline constexpr int PIECE_VECS = 5;
inline constexpr int OUTLINE_BANDS = 32;
inline constexpr int PRINT_BUCKETS = 256; // (Stage 345) a print's buckets along its axis: where the pass begins to read its strokes
// The rays' budget (Stage 33): the points a frame gives, over the whole screen, to the pixels read by their own
// rays, whose points are rays (a correction each, or one in four where a beam's rays go one way). Asks above it
// are scaled down as the screen's budget scales the others': a vessel that has just come to rest takes its first
// corrections over a few frames, none of them long.
inline constexpr double RAY_POINTS = 300000.0;
// A pixel's kept beams (Stage 33): the vec4s of one pixel's record (the per-pixel source says what they hold).
inline constexpr int KEPT_VECS = 71; // (Stage 1429: the paths in their glass, 2 more; Stage 584: a crystal's face's mirror, 2 more; Stage 109: 26 and the beam's mirror; Stage 169: its later branches as geometry, 12 more; Stage 201: the wall under it, 17 more; Stage 281: the body its later branch met next, 5 more; Stage 382: the gas its rays crossed, 2 more; Stage 518: where its rays cross the nearest layer, 1 more)
// The images things emit by (GAME_SPEC §12.1: image weights; Stage 42, the spectral viewer's screen), in vec4s
// of their own buffer, one image after another: its head (its pixels across and down, how much of its third of
// a pixel each subpixel fills across, how much of the pixel it fills down) and (where its channels' spectra
// begin, where its rows' sums begin, where its weights begin in `image_weights`, 1 where its pixels are lamps of one colour: Stage 1905); its three channels' light,
// red, green and blue, ROW values each, four to a vec4 (a multiple of the room's light: the screen's primaries,
// scaled so its full white is the room's white); then for each of its rows, w + 1 running sums of its pixels'
// weights (linear, 0 to 1: red, green, blue, 0), the first 0. A thing that emits one is a slab whose set's glow
// is -1 and whose MORE is (where its image begins, 1, 0, 0).
inline constexpr int IMAGE_HEAD_VECS = 2;
// A sensor's display (GAME_SPEC §12.4, Stage 46: a thermal camera's screen) is a slab whose MORE is (where its block
// begins in the images' buffer, 2, 0, 0); its block: (the frame's offset from the screen, pixels across and down; the
// emissivity it reads by; the reflected light's signal over the room's), (the palette's span, its low and high
// temperatures, K; the bit it is hidden from its own rays by; a layout pixel's width, which is an LCD pixel and a
// sensor pixel), (where its pixels' records begin in the pool, its rectangle on the screen: left, top, width), (its
// settings' and what lies under its frame's tag, its rectangle's height, how much of its third of an LCD pixel a
// subpixel fills across and how much down); RELAY_PALETTE entries of what its primaries are driven to for each
// palette colour (red, green, blue, 0), low to high; then its three primaries' light, ROW values each, four to a vec4;
// (Stage 48) its fifth head vec4: its LCD's pixels across and down, where its overlay begins (0: none), 0; and its
// overlay, a vec4 an LCD pixel row by row: what its primaries are driven to there (red, green, blue) and how much of
// the pixel it is (the palette's colour shows through the rest: the camera's scale, numbers and marks).
inline constexpr int RELAY_HEAD_VECS = 5, RELAY_PALETTE = 256;
inline constexpr int RELAY_VECS = RELAY_HEAD_VECS + RELAY_PALETTE + (3 * ROW + 3) / 4;
// a sensor display's pixel's record in the pool (the per-pixel source says what it holds)
inline constexpr int RELAY_RECORD = 4;
inline constexpr double SCREEN_FILL_X = 0.8, SCREEN_FILL_Y = 0.9;
} // namespace optics_layout

// (Stage 96) A tube's section as the scene keeps it, for the truth and the shapes: the body it is, its path, bore and
// wall, the stretch, and the slugs of the whole tube (each to a length along the path, cm, drawn to a sixty-fourth of
// a pixel; a liquid or not).
struct OpticsSection {
	int body = -1;
	chem::Path path;
	double bore = 0.0, wall = 0.0, from = 0.0, to = 0.0; // metres
	std::vector<std::pair<double, bool>> slugs;
	// (Stage 172) a stream's: its form (its section's depth at the lip over nought), and then no bore and no wall
	trace::Stream stream;
};

struct OpticsScene {
	// (Stage 90) the display's exposure it is shown at: what the screen multiplies its light by before the gamut (1: as
	// the room is at its full light; the host meters and adapts it, a test sets it)
	float exposure = 1.0f;
	// (Stage 233, GAME_SPEC §11 Bubbles as a texture) the animation's phase a frame draws at: the lab's simulated seconds
	// at the frame's clock, wrapped at 64 s; negative, nothing is animated (a frame's setting, not the table's: no
	// revision moves with it). Only a frame's step reads it: an instrument reads the mean scene.
	float phase = -1.0f;
	static constexpr double PERIOD_S = 64.0; // (the per-pixel source's BUBBLE_PERIOD_S)
	// and whether it moved since the frame before: a pixel that looks through bubbles is stepped while it does
	bool phase_moved = false;
	// (Stage 314, GAME_SPEC §12.5 "A flame moves") the simulated seconds the frame stands for, up to its phase: a flame
	// is drawn as its mean over them (0: at its phase alone; a frame's setting, as the phase)
	float phase_span = 0.0f;
	std::vector<float> table; // SIZE_VECS * 4
	std::vector<float> rows; // ROWS_PER_SET * ROW a set, as many sets as there are; then their long-wave rows (Stage 46)
	// (Stage 244) each body given, its slot in the table (-1: not placed): the flat painter finds a vessel's set by it.
	// Not the pass's: nothing uploads it
	std::vector<int> body_slot;
	std::vector<float> lines; // MAX_LINES * 4
	std::vector<float> lights; // LIGHTS * LIGHT_SIZE * 4
	double lights_kelvin = 0.0; // the room's temperature the long-wave light was made at
	double lights_level = 1.0; // (Stage 90) the room's lights' level the visible light's table was made at
	uint64_t revision = 0; // changes when any of them does: to a number no scene has had (Stage 47), as every revision here
	// The wall's table (GAME_SPEC §12.3): large, and seldom changed, so it has its own revision.
	std::vector<float> wall; // vec4s: optics_layout's wall table
	uint64_t wall_revision = 0;
	uint64_t wall_key = 0; // what the wall's table was made from
	// what is drawn on the wall, 5 floats a shape (x, y, w, h, radiance), in painting order: the truth
	// reads the wall from these, not from the table
	std::vector<float> drawn;
	// (Stage 61) and what is drawn behind glass only (the same five floats a shape), over it; and where the second
	// table, the wall behind glass, begins among the table's vec4s (the header's vec4 5's w)
	std::vector<float> drawn_glass;
	int wall_glass_base = 0;
	// (Stage 294) while zoomed, the screen's own wall (as at 1x), which a ray from a pixel past the view reads: what is
	// drawn on it and behind glass (as `drawn`, `drawn_glass`), its bench's rectangle (x, y, w, h), and where its two
	// tables begin among the wall's vec4s (the header's eleventh vec4's z and w); 0: none, every ray the room's
	std::vector<float> screen_drawn, screen_drawn_glass;
	float screen_bench[4] = {};
	int screen_wall_base = 0, screen_glass_base = 0;
	// (Stage 333; Stage 621) while zoomed, the room a host's view in motion draws where no view has shown a body: the room at
	// 1x (the screen's own wall, at the pass's scale) with the bench's plate flat over it (Ui's fixed_room). One vec4 a
	// room first, its table's first vec4 among these; then the tables (optics_layout's). Read by no pass of the per-pixel
	// source. Its own key and revision. Not zoomed: none.
	std::vector<float> wall_tiles;
	uint64_t wall_tiles_key = 0, wall_tiles_revision = 0;
	// what the wall's table has far off to the left and to the right (where rays that reach a face's black cells,
	// and its others, are put), and beyond the screen's edges (below 0: as it is at the edge): for the truth's own reading
	double far_left = 0.0, far_right = 0.0, wall_beyond = -1.0;
	// Where pixels are read by their own rays (GAME_SPEC §12.3, Stage 29): the rectangle of each body that bends,
	// and of each grating: 4 floats a rectangle (left, top, right, bottom, whole pixels). A host runs its passes
	// over the corners and the pixels of these, after its pass over the whole screen, and lays its pool of kept
	// beams out by them, one rectangle after another (Stage 33).
	std::vector<float> rectangles;
	std::vector<int> rectangle_bodies; // which body each rectangle is
	// (Stage 114) whether a rectangle's rays may reach a complex of more than one body (the passes there run compiled with
	// OPTICS_GROUPS; such rectangles come first, so that a pixel in two is stepped by the first: Stage 33)
	std::vector<int32_t> rectangle_groups;
	// (Stage 549) what the screen's open panels hide of the pass (left, top, right, bottom each): stepped by none of a
	// host's passes, read by none of its exposure's meter (optics_leave_out); made anew with each scene composed
	std::vector<float> covers;
	uint64_t squares_revision = 0; // (Stage 550) moves when what any square says of itself does (optics_squares)
	// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") the table's carries (CARRY_BASE): how many, the revision
	// of the scene they are from (frames whose last scene that was carry, once), and the part of the screen they reach
	// (left, top, right, bottom: the carried bodies as they are and as they were, two pixels about them)
	int carry_count = 0;
	std::vector<std::vector<float>> outlines; // (Stage 1429) each body's rectangle and made height and width in the last RESHAPE_KEPT scenes, the latest first
	uint64_t carry_from = 0;
	// (Stage 1759) the screen's frame it was composed at (the screen's count, set before each compose; a scene composed by
	// hand stands at 0), and the frame its carries were last made at (not a still scene's, which says what the last said): a
	// body's turns are in a row only over frames one after another, a scene composed again within its frame no new one
	uint64_t frame = 0;
	uint64_t carries_frame = 0;
	float carry_box[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	// each body's glassware, if it is made as one (GAME_SPEC §12.3, Stage 24): its whole shape, which the truth
	// traces (null: a cylinder, a prism, a ball, a thing of the lab)
	std::vector<const glass::Vessel *> vessels;
	std::vector<std::shared_ptr<const glass::Vessel>> shaped; // (Stage 1429) the bodies' own shapes among them, kept while drawn
	// The shapes (GAME_SPEC §12.3, Stage 29): each bending body's surfaces, as the tracer's patches, for the
	// renderer that traces its rays live: vec4s, as native/game/shader/optics_pixel.glsl lays them out (where
	// each body's begins, then each shape once). They change with a body's kind, size or glass, not its place.
	std::vector<float> shapes;
	uint64_t shapes_revision = 0;
	// the same in double precision, for the reference: a ray that grazes a rim is thrown about by its surfaces,
	// and a surface's last digit in single precision moves where it lands by a pixel (what the GPU's picture may
	// differ by there is O4's to bound; the pass's tracer itself is held to the truth's ray by ray, O9)
	std::vector<double> shapes_exact;
	// How each body lies (Stage 30), 40 numbers a body, as the shapes' head lays them out: where it stands
	// upright, how it is turned and about where, and what lies in it (lab/contents.hpp), in its own frame.
	std::vector<double> lies;
	// (Stage 431) which bodies drew a heap (their FORM w and MORE z): a heap that has moved less than a 64th of a pixel since
	// is drawn as the scene before drew it
	std::vector<char> heaped;
	// (Stage 496) each body that holds something: its id and its sets in `rows` (its own, then its bands'), in the order they
	// were composed: its colours are drawn as they are here until they have moved visibly
	struct Held {
		float id = 0.0f;
		int body = 0; // its place among the scene's bodies
		float across_cm = 0.0f; // how wide it is inside: the way light goes through its liquid
		std::vector<int> sets;
	};
	std::vector<Held> held;
	// (Stage 137) each body's colour as it was last tagged, by its id: the tag, and the rows of light (every fourth) it was
	// made from. A body's colour tag is made again only once its rows have moved visibly from those (a liquid cooling by
	// thousandths of a degree moves their last digits at every step: its pixels were read again at every step)
	std::vector<float> colour_ids, colour_tags;
	std::vector<uint64_t> shape_rest; // (Stage 564) each body's shape's signature but for its liquid's index
	double bent_waits = 0.0, bent_pace = 1.0; // how much of the screen has still to take up the last slight move of an index, and how much does in a frame
	std::vector<uint64_t> lays, lay_looks; // (Stage 553) each body's signature but for where what it holds lies, and of its surroundings by those
	std::vector<std::vector<float>> coats; // (Stage 441) each coat's block as drawn (lab/coat.hpp; its edge none where it is its vessel's), by its body
	std::vector<uint64_t> looks; // (Stage 518) each body's signature of how what its rays may reach looks, wherever it stands
	std::vector<double> surfaces; // and how far under its rectangle's top its liquid's surface is said to be
	std::vector<std::vector<float>> colour_rows;
	// The images things emit by (Stage 42; optics_layout's images), made again only when one changes; and each
	// image's weights as they are (w * h * 3 floats, linear, red, green and blue, row by row), for the truth's
	// own reading of them.
	std::vector<float> images;
	uint64_t images_revision = 0;
	uint64_t images_key = 0;
	uint64_t images_told = 0, images_told_at = 0; // (Stage 550) the images' signature by what they hold, and the revision it was made at
	std::vector<float> image_weights;
	// how many records the sensor displays' pixels have in the pool (Stage 46: RELAY_RECORD vec4s each)
	int relay_pool = 0;
	// (Stage 114) whether any body stands in another: a group, traced at once (a host runs its tracing passes compiled
	// with OPTICS_GROUPS only while one is)
	bool groups = false;
	// (Stage 96) the bodies that are sections of tubes
	std::vector<OpticsSection> sections;
};

// A sensor display's settings (GAME_SPEC §12.4, Stage 46): a thermal camera's screen shows, at each of its pixels, the
// long-wave light at the matching point of its frame (the screen's size, `frame_x`, `frame_y` its top-left on the
// screen) as its camera reads it: a temperature from the band's signal, by `emissivity` and the room's light reflected
// at `reflected_kelvin` (0: the room's), and that temperature a colour of `palette` (linear RGB, low to high over
// [low_kelvin, high_kelvin]). Its rays pass by the bodies hidden by `bit` (its own).
struct OpticsRelay {
	float frame_x = 0.0f, frame_y = 0.0f;
	double emissivity = 0.95, reflected_kelvin = 0.0;
	double low_kelvin = 288.15, high_kelvin = 388.15;
	std::array<std::array<float, 3>, 256> palette{};
	uint32_t bit = 1;
	uint64_t hash = 0; // its settings: a new one is a new reading
	// (Stage 48) what it shows over its picture, an LCD pixel a layout pixel: lcd_w by lcd_h, 8-bit sRGB row by row,
	// and how much of each pixel it is (0 to 1); none where empty
	int lcd_w = 0, lcd_h = 0;
	std::vector<uint8_t> overlay;
	std::vector<float> overlay_mask;
	uint64_t overlay_hash = 0;
};

// One vessel or balloon as the screen places it.
// (Stage 96, GAME_SPEC §12.3, Bent cylinders) A tube for the optics: its path (metres: x across, y away from the eye,
// z up), its bore and its wall (metres), and what lies in it along it: its slugs in order, each from the one before
// to `to` (metres along the path), a liquid or not (none given: its section's item's liquid all along, or nothing).
struct OpticsTube {
	chem::Path path;
	double bore = 0.0, wall = 0.0;
	// (Stage 172, GAME_SPEC §12.3, A stream) a stream and no tube: its liquid's shape along the path (its form's depth
	// at the lip over nought: lab/optics_trace.hpp, `trace::stream`), all of it its item's liquid, with no glass
	trace::Stream stream;
	struct Slug {
		double to = 0.0;
		bool liquid = false;
		// which of its item's layers it holds (ItemView::layers: a liquid of its own, its colour a band's along the
		// path, as a layered vessel's layer's up it); -1: the item's liquid as a whole
		int layer = -1;
	};
	std::vector<Slug> slugs;
};

// (Stage 345, GAME_SPEC §12.3 A vessel's print) a vessel's print on the screen: each stroke's ends and half its width
// (pixels; lab/optics_print.hpp lays them out in the vessel's frame), and the way up its axis as seen (a unit vector)
struct OpticsPrint {
	std::vector<std::array<float, 8>> strokes; // ends, half its width, (Stage 584) its face's normal (x, y as the screen's, z away from the eye; none 0)
	float up_x = 0.0f, up_y = -1.0f;
	bool own = false; // (Stage 425) each stroke as wide as its own half (a deposit's crystals), not the widest's
	uint64_t hash = 0;
	uint64_t look = 0; // (Stage 518) the same wherever it stands: of its strokes in its vessel's frame, their size and their turn (0: unsaid)
	// (Stage 441, lab/coat.hpp) a coat drawn as a texture: its block's floats (coat::block; its strokes none), the pass
	// reading it as dew's drops or frost's crystals at each place (its body's dash -2)
	std::vector<float> coat;
	std::vector<float> coat_held; // (Stage 518) its block about its own foot, as last drawn anew (coat::told_apart)
	// (Stage 441, Stage 553's rule) the vessel inside which it lies, by name, where its lower edge is that one's liquid's surface:
	// as that surface is drawn, in neither its hash nor its look. A level creeps at every step, seen close; what a pixel shows
	// of the coat's edge changes only on the rows the level moved over, which its vessel says
	std::string over;
};

struct OpticsBody {
	const ItemView *item = nullptr;
	float x = 0, y = 0, w = 0, h = 0; // its rectangle, in pixels
	float plume_x = 0; // (Stage 159) a vessel's bubble plume: its axis's x (pixels; its item's plume_rod's middle)
	// a prism (an item of kind "prism", the prism demo): an equilateral triangle of flint glass PRISM_SIDE_CM
	// on a side, w pixels on a side, turned by `turn` radians about its upright axis; its rectangle is centred
	// on (x + w / 2) and recomputed as its silhouette
	double turn = 0.0;
	// its layer (GAME_SPEC §12.3): 0 stands on the bench's plane; each one more is a gap nearer the eye (what
	// is held: 1). Up to OPTICS_LAYERS
	int layer = 0;
	// (Stage 83) its depth: pixels away from the eye from its layer's plane, where its axis stands (a flat thing's plane
	// with it). And the body it stands in (a test tube in a beaker): its index among the bodies given to optics_compose,
	// -1 none. A body standing in another is on that one's layer at its depth, and the two are traced as one group.
	float depth = 0.0f;
	int within = -1;
	// Turned about the eye's axis (Stage 30: a held pour's tilt): by `angle`, clockwise as seen, about the pivot (a
	// place of the screen); its rectangle is where it would stand upright. What it pours from: its right lip (1)
	// or its left (-1). And its liquid's vortex: its share (0 to 1) of the largest that fits.
	float angle = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f;
	int side = 1;
	float vortex = 0.0f;
	// (Stage 1190, GAME_SPEC §20 falling_drop) the share of its liquid's refraction it bends by (its index n drawn 1 + (n - 1)
	// times it): a falling drop's, drawn long by what it fell in the frame, the share of the frame its ball is over a place
	// it crosses (the rest of the frame that place is seen straight)
	float bends = 1.0f;
	bool flipped = false; // set upside down (Stage 27: a placed pour): its glass's rows from the other end
	// A thing of the lab that is no vessel (GAME_SPEC §12.3, Stage 22): with no item, a shape made of what it
	// reflects and what it emits, which bends nothing.
	//   Slab: its rectangle, the corners rounded by `size`; opaque, lit by the room's light.
	//   Bar: every place within `size` / 2 of the line from (x0, y0) to (x1, y1); opaque. Its rectangle is
	//        found from the line. With a `dash`, dashed along it: from its start, on for 0.6 of each `dash`
	//        pixels, then off (a sensing line, §13.3, Stage 26).
	//   Cone: a cone of glowing gas, its apex at its rectangle's top centre, its base its rectangle's bottom;
	//         it emits along the path through it (its light is a multiple of the room's for each pixel of
	//         path) and absorbs nothing.
	//   Screen: a slab that emits an image (Stage 42: the spectral viewer's): its `image`, `image_w` by `image_h`
	//           pixels as the screen is to show them (8-bit sRGB, row by row), shown over its rectangle; its face
	//           the screen's black glass. The screen drives its three primaries to show each pixel's colour
	//           (optics_screen_drive). It is made again only when `image_hash` changes.
	//   Sensor: a slab that shows what a sensor reads (Stage 46: a thermal camera's screen), by its `relay`.
	//   Print: (Stage 345) a vessel's print, `print`'s strokes: every place within half a stroke's width of it; opaque,
	//          of its ink's surface, over its rectangle (their box). The pass reads it as a bar is read, of many strokes.
	enum Shape : int { Item = 0, Slab = 3, Bar = 4, Cone = 5, Grating = 6, Screen = 7, Sensor = 8, Print = 9 };
	const OpticsPrint *print = nullptr;
	Shape shape = Item;
	float size = 0.0f;
	float dash = 0.0f; // a bar's dash and gap together (pixels); 0: unbroken
	float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
	const char *surface = nullptr; // what it reflects: data/optics/media.json's surfaces (none: nothing)
	// what it emits: an emitter's light, or toward another's by `toward`, times `strength` (none: nothing)
	const char *light = nullptr;
	const char *light_to = nullptr;
	double toward = 0.0, strength = 1.0;
	uint64_t id = 0; // which thing it is: a pixel's history follows it
	// an item's body known by another name than its item's id (Stage 61: a supply's box, whose first copy has its id)
	const char *named = nullptr;
	const uint8_t *image = nullptr;
	int image_w = 0, image_h = 0;
	uint64_t image_hash = 0;
	// (Stage 1905) a display of lamps of one colour, as a seven-segment one's, not of red, green and blue side by side: that
	// colour (8-bit sRGB); its image says only how brightly each place is lit
	const uint8_t *image_lamp = nullptr;
	// Its temperature (GAME_SPEC §12.4, Stage 46: what it emits by), K; 0: the room's (an item's is its cell's)
	double kelvin = 0.0;
	// the rays it is hidden from (bits; Stage 46: a sensor's own body from its frame)
	uint32_t hidden = 0;
	const OpticsRelay *relay = nullptr; // a sensor display's (Stage 46)
	// (Stage 82) a flame's: the light its metals add at each nanometre from 380, a multiple of the room's light per pixel of
	// path (lab/flame.hpp); none: its own alone
	const std::array<double, 401> *glow_add = nullptr;
	// (Stage 82) where that light spikes, [from, to] nm: the pass cuts its bands there (lab/flame.hpp, spikes)
	const std::vector<std::pair<double, double>> *glow_spikes = nullptr;
	// (Stage 85) a Cone as wide at every height: a discharge lamp's tube of glowing gas
	bool tube = false;
	// (Stage 313, GAME_SPEC §12.5 A flame's fields) A Cone whose gas is a flame's field (lab/flame_field.hpp): its
	// columns over its rectangle (its axis the rectangle's middle, its burner its bottom), its channel `field_channel`
	// read in the visible and `field_lwir` in the long-wave (-1: none), times `field_scale` pixels of path a unit (its
	// long-wave rows, `field_lwir_row`'s in data/optics/media.json "flames", times `field_lwir_factor` more). Bodies of
	// one flame share one field.
	const std::array<float, 3072> *field = nullptr;
	const std::array<std::array<float, 3072>, 6> *field_wave = nullptr; // (Stage 314) its cycle's harmonics
	double field_hz = 0.0; // (Stage 314) how fast it puffs
	std::array<float, 4> field_weights{}; // (Stage 314) each channel's luminance a unit of its column
	std::array<float, 4> field_x{}, field_z{}; // (Stage 498) its CIE X and Z (none: its luminance's, its colour one)
	uint64_t field_hash = 0;
	int field_channel = 0, field_lwir = -1;
	double field_scale = 0.0, field_lwir_factor = 1.0;
	const char *field_lwir_row = nullptr;
	// (Stage 648, GAME_SPEC §12.5 A flame's fields) its flame's other channels, drawn in it (one body, one layer of a
	// pixel's path): each its channel, long-wave channel, scale and long-wave rows as its own field_* are, and what it emits
	// as a body's light, light_to and toward are, or by heat as its `thermal` (at its kelvin); in the order they lie from
	// the eye's far side, after its own (a part's light passes those after it, as a body's passes the bodies in front)
	struct FieldPart {
		int channel = 0, lwir = -1;
		double scale = 0.0, toward = 0.0, lwir_factor = 1.0;
		const char *light = nullptr, *light_to = nullptr, *thermal = nullptr, *lwir_row = nullptr;
	};
	std::array<FieldPart, optics_layout::FIELD_PARTS_MOST> field_parts{};
	int field_part_count = 0;
	// (Stage 369, GAME_SPEC §11 Steam over a mouth) its field a cloud's (lab/cloud.hpp): its grid across its whole width,
	// its column an optical depth (field_scale 1) whose fog turns the room's light back by `scatter`'s albedo (a
	// scatterer's of data/optics/media.json, its set's colour) and glows with nothing
	bool field_cloud = false;
	const char *scatter = nullptr;
	// (Stage 382, GAME_SPEC §11 A coloured gas) a cloud whose gas absorbs: its column times field_scale the optical depth
	// at its most, and what it takes at each nm as a share of that (lab::cloud::Cloud::absorb), its set's GAS_ROW; null:
	// a fog's
	const std::vector<float> *field_absorb = nullptr;
	// (Stage 382) a cloud's rows the wider the higher (lab::cloud::Cloud::foot): its bottom row's share of its width
	double field_foot = 1.0;
	// (Stage 319, GAME_SPEC §12.5 Heat shimmer; Stage 380: any body's) what its shimmer is drawn by, a source's block as
	// lab/shimmer.hpp's Shape::slots gives it (the header's SOURCE_BASE: S_PLUME, S_MORE, S_WHERE's y to w, S_SIDE's y and
	// z; all 0: none): on a flame's first body, or a vessel's
	std::array<double, 15> shimmer{};
	std::array<double, 4> shimmer_tint{}; // (Stage 706) the aid's (S_TINT: lab/shimmer.hpp's Shape::tint; none: 0)
	// (Stage 721) S_GROUND's (its row in pixels, its layer's radius, depth and deficit), and its shimmer's box where not
	// its own (pixels: a tipped vessel's lip, its gas falling from it; w 0: its own)
	std::array<double, 4> shimmer_ground{};
	std::array<float, 4> shimmer_box{};
	// (Stage 313) what it gives off by heat (Kirchhoff, GAME_SPEC §12.4): an emitter's light (a flame's soot: a multiple
	// of the room's light a pixel of path, as `light` is), which it absorbs over Planck's law at its `kelvin` and emits
	// by that law (so it darkens what is behind it as much as it emits)
	const char *thermal = nullptr;
	// (Stage 96) A section of a tube (the user, 2026-11-29: the part of a tube that is in a vessel is drawn with that
	// vessel, the rest by itself): the stretch of `tubing`'s path from `tubing_from` to `tubing_to` (metres along it;
	// under nought: its end), cut flat across. Its item is its glass (its wall) and its liquid (its index and colour).
	// (x, y) is where the path's own origin stands on the screen; its rectangle is found: its box as seen, at the
	// room's scale. Its depth places the path's y = 0.
	const OpticsTube *tubing = nullptr;
	double tubing_from = 0.0, tubing_to = -1.0;
	// (Stage 172) a path's body that is of no complex, whatever it overlaps: a stream's shoulder, traced by itself as
	// the stream's lengths are (a pour's frame is then walked as it was, with no body standing in another)
	bool apart = false;
	// (Stage 96, GAME_SPEC §12.3, Tubing layers; the user, 2026-11-29) A bridge: a tube's section that goes across in
	// depth from one layer's plane to another's is a member of every layer from `layer` to `layer_to` (-1: its one
	// layer). The scene holds it once in each of them, at the same place in the room (its depth is from `layer`'s
	// plane); it is one vessel: a ray that has met it in one layer does not meet it again in another. (`span` and
	// `echo` are optics_compose's own, on the copies it makes: which vessel, and a copy the screen does not list.)
	int layer_to = -1;
	int span = 0;
	bool echo = false;
	bool carried = false; // (Stage 547) of what a hand carries: the view's scale comes to it gradually (the screen's alone)
	// (Stage 547) a glass vessel on its way (in hand, or let go and not yet there): its axis where it is and `axis_off`
	// along, not on the layout's nearest whole pixel (GAME_SPEC §12.3), from which it goes and to which it comes
	bool on_its_way = false;
	float axis_off = 0.0f;
	// (Stage 1429, GAME_SPEC §13 A balloon's shape) a shape of its own, made by the screen for what it holds now: a balloon's
	// rubber as a vessel's glass, upside down (lab/balloon.hpp); traced as glassware is
	std::shared_ptr<const glass::Vessel> shaped = nullptr;
};

inline constexpr int OPTICS_LAYERS = 6;
inline constexpr double PRISM_SIDE_CM = 5.0;

// A shape drawn on the wall behind the bodies: a rectangle of a flat grey.
struct OpticsShape {
	float x = 0, y = 0, w = 0, h = 0;
	double radiance = 0.0; // a share of the room's white
};

// The room: what is behind the bodies. The backdrop reflects evenly, so it is
// one number: its radiance as a share of the room's white; and what is drawn on it.
struct OpticsRoom {
	// (Stage 90) the room's lights, a share of their full light: what is lit by them is the pass's own (a share of the
	// room's white), what emits light of its own brighter against them by its inverse; the display's exposure opens on it
	double level = 1.0;
	float x = 0, y = 0, w = 0, h = 0; // the bench's rectangle
	double bench = 0.73; // its radiance
	double elsewhere = 0.02;
	bool refraction = true; // GAME_SPEC §12.3: glass and liquids bend the light
	// (Stage 496, GAME_SPEC §12.3 "Drawn as it was until it moves visibly") whether what a vessel holds is drawn as this scene
	// last drew it until it has moved visibly (its colours, its liquid's surface): the screen's. Off, as it is, to the bit: the
	// scene the probes read, and one made by hand
	bool held = false;
	std::vector<OpticsShape> shapes; // in painting order
	// The screen is one world in pixels (GAME_SPEC §12.3): the wall stands this far behind the bench's plane, and each
	// layer's plane a gap nearer the eye than the one behind it. (Stage 319: the lab's screen sets it from the bench's
	// depth, its placed layer half of a laboratory bench's 750 mm in front of the wall; 284 px is a scene made by hand's,
	// as before: 20 cm at a 250 mL vessel's scale)
	double wall_px = 284.0;
	double gap_px = 120.0;
	// (Stage 97) the scale a tube's path is drawn at, pixels a centimetre at the view (the bench's glassware's own);
	// 0: the wall's, 20 cm behind (the tubes' scene's)
	double px_per_cm = 0.0;
	// (Stage 319) the scale a flame's long-wave is read at, pixels a centimetre at the view (0: wall_px / 20, as every
	// scene had it before the bench had a depth: the scale Stage 82's cone and Stage 313's field were calibrated at)
	double lwir_px_per_cm = 0.0;
	double front = 0.3; // the radiance of the room in front of the bench, which glass reflects
	// (Stage 78) the room's faces ruled as the wall is: their white, their lines' radiance, a line's width and their
	// pitch (pixels at the view); a pitch of 0: plain, each face its mean (`beyond`)
	double face_white = 0.0, face_ruled = 0.0, face_line = 0.0, face_pitch = 0.0;
	// The wall beyond the screen, on every side: an endless plane of this radiance (Stage 33). A ray bent past the
	// screen's edge lands on it. Below 0 (a scene made by hand): the wall as it is at the screen's edge, as before.
	double beyond = -1.0;
	// The room (Stage 33): a cube `cube` pixels on a side about the screen's middle, its back face the wall. A
	// ray that leaves the last body it meets goes on to a face of it. Each face is ruled in cells `cube_cell`
	// wide, and the cells along the cube's twelve edges are of the radiance `edge` (black): a ray bent far, as at
	// a vessel's rim, comes to them. On the screen the wall is as it is drawn; elsewhere on a face it is
	// `beyond`. 0: no room (the wall's plane without end, and `front` for a ray that never reaches it).
	double cube = 0.0, cube_cell = 0.0, edge = 0.0;
	double cube_x = 960.0, cube_y = 540.0; // its middle, on the screen (Stage 42: the view moves it)
	// (Stage 61) the screen's panels (Supplies, Storage), on the screen: none where w is 0
	float panels[2][4] = {};
	// (Stage 61) what is drawn on the wall behind glass only, over `shapes`: read by every ray of a pixel within a
	// body's outline (the panels' ruling: seen through glass, the panels are the bench), never seen bare
	std::vector<OpticsShape> glass_shapes;
	// the layout's pixels on the screen (Stage 42: a view of the room): how wide one is, and where its x = 0 is. A
	// vessel made as glassware stands with its axis on a whole one of them.
	double pixel = 1.0, pixel_x0 = 0.0, pixel_y0 = 0.0;
	// (Stage 290) while zoomed: the view's part of the screen (x, y, w, h; w 0: none, all of it the view's), past which the
	// bench's bodies are not seen; and the panels' pixels (the screen's own, at the pass's scale; 0: as `pixel`, from 0)
	float view_rect[4] = {};
	double panel_pixel = 0.0;
	double panel_wall_px = 0.0, panel_gap_px = 0.0; // (and the wall's depth and the layers' gap there; 0: as the room's)
	// (Stage 294) and the wall a ray from past the view reads: the screen's own, as at 1x (its bench's rectangle, what is
	// drawn on it and behind glass); this room's `shapes` and `glass_shapes` are then the room at the view, continued past
	// it, which a ray from within the view reads wherever it lands. None: every ray reads this room's
	std::shared_ptr<const OpticsRoom> screen;
	bool cuts = true; // GAME_SPEC §12.2: a pixel's bands cut where its bent view crosses a drawn edge
	// Stage 46 (GAME_SPEC §12.4): the room's temperature, which the long-wave range sees it by; and the range the
	// whole pass is read in (0 the visible; 1 the long-wave, the debug infrared view)
	double kelvin = 293.15;
	int range = 0;
	// (Stage 148, GAME_SPEC §13, A lab's tables) the species table the bodies' substances are named in: the lab's
	// (lab/tables.hpp); none: the built-in one. Named for the lookup alone: no part of the scene, of a key or a revision.
	const chem::SpeciesTable *table = nullptr;
};

// The room's white, for what glows: a white page in a lit room (GAME_SPEC §12).
inline constexpr double ROOM_WHITE_CD_M2 = 100.0;

// The spectral viewer's screen (Stage 42; GAME_SPEC §12.1): its three primaries' light at each nanometre (a
// multiple of the room's light: data/optics/media.json's led_red, led_green and led_blue, scaled so that every
// subpixel full, over a whole pixel with its gaps, is the room's white); and what it drives them to (linear
// weights, 0 to 1) to show a colour (8-bit sRGB): the colour's light, or where its primaries cannot make it, the
// nearest toward the grey of its luminance that they can (its lightness and hue kept, its chroma given up).
const std::array<std::array<double, 401>, 3> &optics_screen_primaries();
void optics_screen_drive(const uint8_t code[3], float weights[3]);

// (Stage 165) A vessel's liquid as the scene draws its surface: its capillary length and its angles' cosines to a part
// in a thousand (a liquid warming keeps its pixels' histories between steps, and what was made of its shape is asked
// again to the bit). Stage 312: what else on the screen asks for its surface (where a stream lands) asks this, so the
// two are the one question and the answer is made once.
surface::Liquid optics_liquid(double capillary_cm, double wall_cos, double dry_cos, bool runs);

// (Stage 473, GAME_SPEC §11 A sediment as strata) how a vessel's sediment of `sediment_cm3` lies as its strata stack
// (`contents::stack_of`), its level apportioned to that: none kept, one heap at its middle at `slope`. (Stage 476, GAME_SPEC
// §11 A sediment's strata coloured) With `bands`, what each part of it is made of: its level's strata from the floor up,
// each the share of the level under its top (to a 1024th) and its solids (cm^3), and its pile's solids (its points' less
// what was buried; Stage 500: what a sludge buried of it, hidden in the sludge's height, but where it reaches the glass, a
// band under the sludge's). All level (a sludge, or nothing over its
// level), every stratum a band in the order it arrived, the pile none.
struct SedimentLie {
	double slope = 0.7, apex = 0.0, level_cm3 = 0.0;
	struct Solid {
		std::string species;
		double cm3 = 0.0, grains = 0.0; // (Stage 500: and how many grains; 0: its solid's mean)
	};
	using Solids = std::vector<Solid>;
	struct Band {
		double top = 0.0;
		Solids solids;
	};
	std::vector<Band> bands;
	Solids pile;
};
SedimentLie sediment_lie(const glass::Vessel &vessel, const ItemView &v, double sediment_cm3, double slope, bool bands = false);

// Fills the scene from the state (bodies in painting order, a nearer layer's over a further one's; those
// past MAX_BODIES are left out). The revision moves only if the scene did.
void optics_compose(OpticsScene &scene, const OpticsRoom &room, const std::vector<OpticsBody> &bodies);
// (Stage 1753, GAME_SPEC §12, SM1) the share of a vessel's bed its liquid wets, were its liquid `liquid_ml`: the bulk under the
// level that liquid fills its pores to (Stage 490), all of it in a block; its row is its dry one and its wet one by it
double optics_wet_share(const ItemView &v, double liquid_ml, bool to_128th = true); // (the seventh review: false, as it is)
// The wall's table and what is drawn on it, from the room (optics_compose calls it; O7 makes a wall of
// its own with it).
void optics_wall(OpticsScene &scene, const OpticsRoom &room);
// (Stage 333; Stage 621) The rooms a view in motion draws (OpticsScene::wall_tiles): a table each, in order; none (not
// zoomed). Made again, with its revision, only when they change.
void optics_wall_tiles(OpticsScene &scene, const std::vector<OpticsRoom> &tiles);
// The shapes, from the scene's own table (optics_compose calls it).
void optics_shapes(OpticsScene &scene);

// ---- the reference: the per-pixel source compiled as C++, in float64

// The pixel (x, y) is the one whose centre is at (x + 0.5, y + 0.5).
// What reaches the eye at one wavelength, of the room's light (a factor: the
// backdrop's radiance times everything in the way); and how much a body covers.
double optics_through(const OpticsScene &scene, int x, int y, double nm);
// (Stage 133) the same as the screen comes to it: the beam's reading and the mean of its corrections, a grid of `n` by
// `n` places over the pixel, each a correction's ray (its later branch drawn) less the beam's own ray there
double optics_through_corrected(const OpticsScene &scene, int x, int y, double nm, int n = 16);
// The same over a band of the light's energy, from the share u0 to u1, its point t of the way through
// (GAME_SPEC §12.2, §12.3): the wall read over the band's sweep, the liquids and the surfaces at its point.
// And the wavelength at a share of the light's energy.
double optics_band(const OpticsScene &scene, int x, int y, double u0, double u1, double t);
double optics_share_nm(const OpticsScene &scene, double u);
double optics_cover(const OpticsScene &scene, int x, int y);
// (Stage 265) the pixels of a part of the screen that are read by their own rays (the pass's beamed: what bends is
// what a pixel meets first) and stand in none of the scene's rectangles: neither of a host's passes steps them (the
// screen's leaves them to the rectangles', which runs over its rectangles alone), so they keep what they showed
int optics_unbeamed(const OpticsScene &scene, int x, int y, int w, int h, int *first_x = nullptr, int *first_y = nullptr);
// (Stage 549) What opaque boxes painted over the pass hide (each left, top, right, bottom on the pass's screen: an open
// notebook) is left out of the scene's rectangles, and the boxes kept as its `covers`: nothing is traced for a pixel nobody
// sees. A rectangle is cut into the parts beside a box, each its body's and its group's, in its place in the order: every
// pixel outside the boxes is stepped by the rectangle that stepped it, and none inside one by any.
void optics_leave_out(OpticsScene &scene, const std::vector<std::array<float, 4>> &boxes);
// (Stage 233, GAME_SPEC §11 Bubbles as a texture) the weight a source's bubbles put on its mean extinction at a point,
// by the pass's own source (bubble_weight: its arguments there); its mean over the lanes and the phase is one.
// `section_cm`: the round section's radius the bubbles fill (each there by the chord at its own place); 0, a chord the
// same across.
double optics_bubble_weight(double x_cm, double z_cm, double t, double n, double chord_cm, double r0, double u, double end_cm, double shrink, double sigma, int seed, double section_cm = 0.0);
// (Stage 1765, GAME_SPEC §12.3 "What moves is shown where it is": turned) whether a carried pixel has slipped from its turned
// body, by the pass's own source (carry_slipped): `slip` pixels from the middle of the pixel whose state it takes, after
// `waited` stepped runs, its body turning `turning` scenes in a row
bool optics_carry_slipped(double slip, double waited, double turning);
// (Stage 441, GAME_SPEC §11 "Drawn as drops") what a coat's texture (lab/coat.hpp's block, placed on the screen) is at a
// point of the screen, by the pass's own source (coat_seen): out = the share it covers, what it stops, and how it turns a
// ray (across, down; radians); each place's edge `fine` pixels wide
void optics_coat(const std::vector<float> &block, double x, double y, double fine, double out[4]);
// Where the pixel's view meets the wall at a wavelength (GAME_SPEC §12.3: bent by the vessel it looks
// through, if any), on the screen; what the vessel's surfaces let through; the chord of liquid crossed (cm).
struct OpticsBend {
	double x = 0.0, pass = 1.0, chord = 0.0;
};
OpticsBend optics_bend(const OpticsScene &scene, int x, int y, double nm);
// (Stage 457) the room's light a haze of `haze` (1 - its transmission) sends along a ray by two fluxes, its grains'
// deep reflectance `r` (the per-pixel source's `diffused`, in double)
double optics_diffused(double haze, double r);
// The colour itself (every share of the light's energy its own band), linear
// sRGB, glow included: what the pixel should show.
void optics_truth(const OpticsScene &scene, int x, int y, double rgb[3]);
// That colour as the screen shows it: gamut-mapped, sRGB-encoded, in [0, 1];
// alpha 0 where no body is.
void optics_pixel(const OpticsScene &scene, int x, int y, double rgba[4]);
// The truth of a pixel's area (GAME_SPEC §12.3, Stage 20): the average of a grid of grid x grid
// sub-pixel rays, each bent by the reference's own exact tracer (vector Snell and Fresnel through
// whatever medium a point is in, turned back where it cannot pass), not the renderer's: what
// reaches the eye at one wavelength, and the colour (every band read; linear sRGB, glow included).
double optics_area_through(const OpticsScene &scene, int x, int y, double nm, int grid);
void optics_area_truth(const OpticsScene &scene, int x, int y, int grid, double rgb[3]);
// A renderer's light at a pixel and a wavelength, for the checks below (optics_through by default).
using OpticsThrough = double (*)(const OpticsScene &scene, int x, int y, double nm);
// O7 (GAME_SPEC §18, Stage 20): brightness is neither made nor lost by bending. The scene is made
// uniform (the wall, the room in front and off the bench all `radiance`, nothing drawn, nothing
// absorbing), and every pixel a body covers in [x0, x1) x [y0, y1) must then show exactly that
// radiance, at three wavelengths. "" when it holds.
std::string check_O7(const OpticsScene &scene, int x0, int y0, int x1, int y1, double radiance, OpticsThrough through = nullptr);
// O8 (GAME_SPEC §18, Stage 20): a thin line keeps its light. Summed over the pixels of [x0, x1) on a
// row, what a scene with the line shows beyond the same scene without it is what the truth's rays
// bring (traced exactly; the ends of the line's image found by halving, the light between them summed by
// Simpson's rule), wherever the line lands. "" when it holds.
// (Stage 133: `beam_branches`, the truth's rays taking the branches the pass's beam takes, the rest the room's mean: the
// beam's own reading held to them; the draws that bring the rest are O27's)
std::string check_O8(const OpticsScene &with_line, const OpticsScene &without, int row, int x0, int x1, double nm, OpticsThrough through = nullptr, bool beam_branches = false);
// One ray's light at one wavelength through the point (x, y) of the screen, a factor of the room's light as
// optics_through (Stage 42: the spectrum probe's sample, GAME_SPEC §12): by the pass's own source, and by the
// truth's own tracer. And the content key of what a sample `size` across about the point looks through, as a
// pixel's history keys it (its bodies, their shapes and contents, the backdrop and the wall's tag).
double optics_point(const OpticsScene &scene, double x, double y, double nm);
double optics_point_truth(const OpticsScene &scene, double x, double y, double nm);
// (Stage 133) one correction's ray through the point, its later branch drawn by `seed` (0 to 1): its light, whose mean
// over seeds is the truth's (O27)
double optics_point_drawn(const OpticsScene &scene, double x, double y, double nm, double seed);
// (Stage 133) the truth's ray as the pass's beam takes it: the first surface's mirror and the strongest later branch
// walked, chosen as the pass chooses; the rest the room's mean (a seed of -1 above: the pass's own)
double optics_point_truth_beam(const OpticsScene &scene, double x, double y, double nm);
void optics_point_key(const OpticsScene &scene, double x, double y, double size, double key[4]);
// (Stage 665) the vessel that bends the view of a pixel at (x, y), the nearest the eye of those it looks through (the pass's
// path_of; -1: none, it is the screen's)
int optics_refractor(const OpticsScene &scene, double x, double y);
// (Stage 648, the inbox q359 A: a debug counter) how many pixels of the screen, every `step`-th each way, have more bodies
// reaching them than the pass keeps (optics_pixel.glsl MAX_LAYERS), so their path dropped one (a crucible's bottom drew
// pale, the wall through it), by the pass's own path_of; the first such pixel at (x, y) where asked (-1: none)
int64_t optics_dropped(const OpticsScene &scene, int step, int *x = nullptr, int *y = nullptr);
// A screen's light (Stage 42; GAME_SPEC §12.1: image weights) over a sample `across` by `up` about (x, y), at a
// wavelength, as a multiple of the room's light over the whole sample (body: which body of the scene): as the pass
// reads it, from its rows' sums, and as the truth does, pixel by pixel, subpixel by subpixel.
double optics_image_glow(const OpticsScene &scene, int body, double x, double y, double across, double up, double nm);
double optics_image_glow_truth(const OpticsScene &scene, int body, double x, double y, double across, double up, double nm);
// O17 (GAME_SPEC §18, Stage 42): a screen emits what its picture says. Over `samples` samples of every screen of
// the scene, from a ray's point to many of its pixels, on it and over its edges, at three wavelengths, what the
// pass reads of it is what its pixels' subpixels give, to a float's precision (1e-4). "" when it holds.
std::string check_O17(const OpticsScene &scene, int samples);
// O18 (GAME_SPEC §18, Stage 42): the view is a similarity. The scene of a room seen at a view (`scale`, the
// layout's point (ox, oy) at the room's corner (rx, ry) of the screen) is the scene of it laid out, larger: at
// a point of every `step`th pixel of the layout's [x0, x1) x [y0, y1) (each 0.47 of the way into it), at three
// wavelengths, a ray through the view's place of a point brings what a ray through the point brings in the
// layout, but for the few that graze a surface; of the rays the view lands on its own screen (past it, its wall is
// the far wall's mean). "" when it holds.
std::string check_O18(const OpticsScene &whole, const OpticsScene &zoomed, double scale, double ox, double oy, double rx, double ry, double x0, double y0, double x1, double y1, double step);
// ---- the long-wave range (GAME_SPEC §12.4, Stage 46)

// O21 (GAME_SPEC §18): the thermal radiance theorem. A scene read in the long-wave range (its room's `range` 1), every
// body at the room's temperature: every `step`th pixel of [x0, x1) x [y0, y1) a body covers reads the room's light, 1,
// at `points` wavelengths over the band, by the pass's own reading (optics_through), to `tolerance`. "" when it holds.
std::string check_O21(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int points, double tolerance);
// O22: a traced ray's shares are whole: what its surfaces passed, what its glass took in and what its surfaces
// turned away sum to 1 (each no less than nothing), to `tolerance`. "" when they do.
std::string check_O22(double pass, double absorbed, double turned, double tolerance);
// What one body does to a ray straight in at (x, y) of the screen at nm, by the pass's own tracer or the truth's: what
// its surfaces passed, its glass took in and its surfaces turned away (false: the ray does not meet it, or it bends
// nothing).
bool optics_ray_shares(const OpticsScene &scene, int body, double x, double y, double nm, bool truth, double out[3]);
// O23: the long-wave light's table is its integral: its whole is the closed form of the band's Planck integral at the
// room's temperature (1e-7), and a temperature comes back from its signal to a millikelvin, 230 to 2500 K, at any
// emissivity from 0.1 to 1. "" when it holds.
std::string check_O23(const chem::optics::EnergyTable &light, double room_kelvin);
// O24: the visible picture is the same with the long-wave range there: every `step`th pixel of the region's colour
// (optics_truth) in the two scenes, bit for bit. "" when it is.
std::string check_O24(const OpticsScene &with, const OpticsScene &without, int x0, int y0, int x1, int y1, int step);

// A sensor display's pixel's truth (Stage 46): what is in front of it (optics_truth), and through it the display's
// primaries driven to its palette's colour of its sensor pixel's temperature, that pixel's mean long-wave light
// integrated by the truth's own tracer over a grid of it at every share of the band (linear sRGB; false: the pixel
// is no display's, and rgb is its optics_truth).
bool optics_relay_truth(const OpticsScene &scene, int x, int y, double rgb[3]);
// What a thermal camera's sensor collects (Stage 48): the mean long-wave signal (the room's scale) over a square of
// the room `size` across about (x, y), at `bands` equal shares of the band each read at its middle, the bodies `hide`
// hidden, by the pass's own source (flat over the square, or one ray at its middle where something bends).
double optics_lwir_signal(const OpticsScene &scene, double x, double y, double size, int bands, uint32_t hide);
class OpticsFrames;
// O25 (GAME_SPEC §18): a sensor's pixel is its truth: every `step`th display pixel of the region, as `frames` show it
// settled, within 8 of its truth on the eye metric. "" when it holds.
std::string check_O25(const OpticsScene &scene, const OpticsFrames &frames, int x0, int y0, int x1, int y1, int step);

// where the exact tracer lands the pixel's central ray, on the screen
double optics_exact_bend(const OpticsScene &scene, int x, int y, double nm);

// ---- a pixel's own rays (GAME_SPEC §12.3, Stage 29)

// One ray from the eye straight in at a place of the screen, at a wavelength: where it lands on the wall, and
// what it met that bent it, the nearest first (three at most): which body, what its surfaces passed, its path
// in its liquid (cm); whether it reaches the wall.
struct OpticsRay {
	double x = 0.0, y = 0.0;
	bool lands = true;
	int bent = 0;
	int body[3] = { -1, -1, -1 };
	double pass[3] = { 1.0, 1.0, 1.0 }, chord[3] = { 0.0, 0.0, 0.0 };
	uint32_t route[2] = { 0, 0 }; // the first two's own routes through their surfaces
	int ways = 1; // in how many ways it could go on from a grating it met
	bool solid = false; // it ended in a vessel's sediment (Stage 30)
};
// which body of the scene an item is (by its id, as its tag was made from it), or -1
int optics_body(const OpticsScene &scene, const std::string &id);
// (Stage 1636) which body of the scene a part drawn of an item is (its `who/role`, as ui_compose names it: a probe's
// "viewer/probe cable 3"), or -1
int optics_part(const OpticsScene &scene, const std::string &who_role);
// by the pass's own tracer (native/game/shader/optics_pixel.glsl, in float64), and by the truth's
OpticsRay optics_ray(const OpticsScene &scene, double x, double y, double nm);
// (Stage 114) the same ray by the walk the GPU runs where no body stands in another (the per-pixel source compiled
// without OPTICS_GROUPS, in float64): on such a scene, value for value the reference's
OpticsRay optics_ray_plain(const OpticsScene &scene, double x, double y, double nm);
// the same in one of the ways a ray goes on from a grating (0: straight on; 1, 2: its orders +1 and -1; 3, 4: +3 and -3)
OpticsRay optics_ray_way(const OpticsScene &scene, double x, double y, double nm, int way);
OpticsRay optics_exact_ray(const OpticsScene &scene, double x, double y, double nm);
using OpticsRayOf = OpticsRay (*)(const OpticsScene &scene, double x, double y, double nm);
// O9 (GAME_SPEC §18, Stage 29): the pass's rays are the truth's. At the middle and the corner of every `step`th
// pixel of [x0, x1) x [y0, y1), at three wavelengths, the pass's tracer and the truth's land their ray at the
// same place and meet the same bodies with the same passing and the same chords; rays the two send different
// ways (a ray that grazes a surface) are few. "" when it holds. (Stage 530; Stage 1100, the user's q1062) A ray
// magnified past any tracer is excused only as far as the truth's own ray moves, started a millionth of a pixel of the
// screen to one side: its landing, and (1100) its passing and its chords; `excused`, if given, counts such rays.
std::string check_O9(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, OpticsRayOf ray = nullptr, int64_t *excused = nullptr);

// (Stage 167, T-REN-3's Phase 0: docs/TDD_167_RECOLOUR.md) What a pixel that bends light would lose if it kept its
// correction rays' geometry (each ray's RayMet) as a few rays of a bin's mean geometry, coloured anew for a spectrum,
// in place of their light. Over every `step`th pixel of the screen that bends light (no grating), `bands` bands of
// equal energy with `per_band` rays each, traced in `geometry`; then, for each scene of `colours` (its rows, lights
// and table read, the rays kept), the eye metric (as shown) between each ray coloured anew and each variant of
// RecolourStudy::names. A study: nothing in the pass reads it.
struct RecolourVariant {
	int pixels = 0;
	double mean = 0.0, p99 = 0.0, worst = 0.0; // the eye metric between the variant and each ray coloured anew
	int over_1 = 0, over_2 = 0, visible = 0; // pixels apart by more than 1, 2 and EYE_VISIBLE
	double floats = 0.0; // what a pixel would keep, floats (kept variants; 0 else)
	double worst_x = 0.0, worst_y = 0.0;
};
struct RecolourStudy {
	std::vector<std::string> names; // the variants
	int pixels = 0, gratings = 0; // bending pixels studied; and those left out (a grating's ways)
	int64_t rays = 0, chained = 0; // rays traced; of them, those that reached a neighbour (ray_chained)
	double routes = 0.0; // routes a pixel's rays take, a mean
	std::array<int, 9> routes_of{}; // pixels by their routes: 1 to 8, then more
	double mirror_share = 0.0; // the share of the bending pixels' light that is their mirrors' (mlit), under the geometry
	double chord_spread = 0.0; // the summed chord's standard deviation within a route, over its mean, a mean over routes
	// (Stage 169) the reflections' legs: [leg - 1][met a body]: their share of the bending pixels' light, and legs a ray
	double leg_share[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } };
	double legs_a_ray[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } };
	std::vector<std::vector<RecolourVariant>> colours; // [colour][variant]
};
RecolourStudy optics_recolour_study(const OpticsScene &geometry, const std::vector<const OpticsScene *> &colours, int step, int bands, int per_band);
// The stretches of the spectrum a pixel is read in (places: 0 at 380 nm, 1 at 780 nm; a pair a stretch), as its
// reading cut and halved it; and as it would be if stretches were never halved (O10's own test).
std::vector<double> optics_stretches(const OpticsScene &scene, int x, int y);
std::vector<double> optics_stretches_unhalved(const OpticsScene &scene, int x, int y);
using OpticsStretches = std::vector<double> (*)(const OpticsScene &scene, int x, int y);
// O10 (Stage 29): a pixel's four nodes speak for each stretch of the spectrum it is read in. Where a pixel's
// middle ray goes one way at a stretch's four nodes, the cubic through them puts the ray at the wavelengths
// between where the ray traced there lands (to the sweep's tolerance), passing as much, through as much
// liquid; and few rays go another way between nodes that agree. "" when it holds.
std::string check_O10(const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, OpticsStretches stretches = nullptr);
// How much of the pixel its beams made up, over the whole spectrum (1: all of it, once); 1 where the pixel is
// not read by beams.
double optics_made(const OpticsScene &scene, int x, int y);
// How many rays the pass's tracer follows to read the pixel once (0 where it is not read by beams).
int64_t optics_rays_for(const OpticsScene &scene, int x, int y);
// One ray through one body's shape by the pass's own tracer of surfaces (Stage 33), in the body's frame (cm from
// its axis, y up from its foot, z away from the eye; what lies in the body traced where it is given): in double,
// as the reference follows it, or (`single`) in single precision with the GPU's tolerances, as the GPU does.
struct OpticsPassage {
	double at[3] = { 0.0, 0.0, 0.0 }, toward[3] = { 0.0, 0.0, 1.0 }; // where it last was and which way it went on
	double pass = 1.0, chord = 0.0, first = 0.0; // what its surfaces passed; its path in the liquid; how far to the shape
	uint32_t route = 0;
	int meetings = 0;
	bool left = true, solid = false;
};
OpticsPassage optics_passage(const OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core, bool single, double k_core = 0.0);
// O15, the pass's rays in single precision are its rays in double (GAME_SPEC §18, Stage 33): over every body of
// the scene that bends, rays across it straight in and aslant; fewer than one in two hundred go another way
// in single precision, and of the rest all but one in a hundred leave within a thousandth of a centimetre and
// of a heading of where they leave in double. (A ray that takes many meetings to leave is thrown wide by the
// last digit of its first: those are the hundredth.) `single`: the tracer held (null: the pass's own in single
// precision). "" when it holds.
using OpticsPassageOf = OpticsPassage (*)(const OpticsScene &scene, int body, const double from[3], const double heading[3], double n_glass, double n_core);
std::string check_O15(const OpticsScene &scene, OpticsPassageOf single = nullptr);
// What the pass's tracer has done on this thread (Stage 33), as counts: [0] rays followed; [1] bodies a ray
// tried; [2] meetings searched for; [3] quadric surfaces tried; [4] tori tried; [5] tori whose quartic was
// solved; [6] roots of those made exact; [7] passages through a shape that went on past eight meetings;
// [8] those that used every meeting allowed. The frame rate's measure where no GPU runs: what a ray costs is
// what it tries.
void optics_work(int64_t work[9], bool reset);
// Where a ray from p along u (the screen's pixels; z away from the eye, the bench's plane 0) comes to the scene's
// room (Stage 33): 0, the wall, off the cells along its edges (`landing`: where); 1, another cell of another face;
// 2, a cell along one of the room's twelve edges, which is black; -1, the scene has no room.
int optics_room_exit(const OpticsScene &scene, const double p[3], const double u[3], double landing[2]);
using OpticsMade = double (*)(const OpticsScene &scene, int x, int y);
// O11 (Stage 29): a pixel's parts make it whole. However a pixel is cut (in four, at where its rays part,
// along the spectrum), what it is read from adds up to all of it, once. "" when it holds.
std::string check_O11(const OpticsScene &scene, int x0, int y0, int x1, int y1, OpticsMade made = nullptr);
// A rectangle of the screen, 8 bits a channel, rows from the top, of the truth.
std::vector<uint8_t> optics_picture(const OpticsScene &scene, int x, int y, int w, int h);

struct OpticsFramesCore; // (src/optics_frames.hpp)
// (Stage 221) What one pixel's step did in full (not the lean pass's), for a study of what a frame's pass costs: where,
// its time on this machine's CPU, the rays it followed, the walls under a beam it found, its corrections, whether its
// beam was traced now, and the tracer's work (optics_work's [1] to [8])
// (Stage 622, GAME_SPEC §18 O51) a changed pixel's second colours taken by ratio, held to the exact ones read as well
// (OpticsFrames::ratio): how many, how many read exactly, how many lay over 1 on the eye metric from theirs, the worst,
// and the most changes after an exact read any went
struct OpticsRatioHeld {
	int64_t taken = 0, read = 0, over = 0;
	double worst = 0.0;
	int most_since = 0;
};
// O51: none over `bound` from its exact colour, and none more than `most` changes after an exact read; and some taken
std::string check_O51(const OpticsRatioHeld &held, double bound = 1.0, int most = 15);

struct OpticsPixelWork {
	int x = 0, y = 0;
	bool lean_tried = false; // the lean pass's step came first, and missed
	double us = 0.0;
	int64_t rays = 0, walls = 0, corrections = 0;
	bool traced = false;
	int64_t work[8] = {};
	// (Stage 248) why its kept record was or was not held (the per-pixel source's OPTICS_KEEP_HOOK: -1 none asked, 0
	// held, 1 its shape key, 2 what lies there not as it was, 3 changed on rows its rays pass, 4 a branch's body's
	// colour, 5 none for the pixel, 6 none fit, 7 held at a change of what lies there); its rays' rows, the rows changed
	int keep = -1;
	double keep_span[4] = {};
};
// The renderer's own frames over a rectangle of the screen, exactly as the GPU
// runs them (GAME_SPEC §12.2): each pixel's history, its content key and fixed
// estimate, its points by need under a budget per pixel.
class OpticsFrames {
public:
	// (`step`: every step-th pixel across and down, from (x, y): a sample of a large rectangle; w and h are
	// then how many across and down. `single` (Stage 35): the whole per-pixel source in single precision with
	// the GPU's own tolerances, as the GPU runs it, where no GPU runs: what a float's arithmetic makes of a
	// pixel, beside what the reference's float64 makes of it.)
	OpticsFrames(int x, int y, int w, int h, double budget = 16.0, int step = 1, bool single = false);
	// (Stage 465) A study's own build of the per-pixel source in place of the single-precision one: frames made
	// `single` from then on step it (the limits study's, hosts/headless/pass_limits.cpp; nullptr: the lab's own again).
	// What it makes is a core of the frames (src/optics_frames.hpp), deleted with them.
	static void single_from(struct OpticsFramesCore *(*make)(int x, int y, int w, int h, int step));
	~OpticsFrames();
	OpticsFrames(const OpticsFrames &) = delete;
	OpticsFrames &operator=(const OpticsFrames &) = delete;
	void frame(const OpticsScene &scene); // one frame, every pixel
	// (Stage 529) the sample begun again with its first pixel at (x, y), as one made there, but that the corners it traced
	// are kept where the scene is as it was: many pixels' first frames of one scene, for one sample's set-up
	void move(int x, int y);
	// what pixel (x, y) shows now (screen coordinates), as optics_pixel
	void shown(const OpticsScene &scene, int x, int y, double rgba[4]) const;
	// its colour before the display (linear sRGB, glow included)
	void colour(const OpticsScene &scene, int x, int y, double rgb[3]) const;
	// (Stage 319, GAME_SPEC §12.5 Heat shimmer) where the wall seen at the place (x, y) of the screen moves to past the
	// flames' shimmer at the scene's phase (pixels: x, y), as optics_pixel's shimmer_bend
	void bend(const OpticsScene &scene, double x, double y, double out[2]) const;
	// and where a pixel's box (`size` wide at (x, y)) is seen on the wall past it (x0, x1, y0, y1), as shimmer_box: its
	// edges its neighbours', so the boxes tile the wall
	void seen_box(const OpticsScene &scene, double x, double y, double size, double out[4]) const;
	double points() const; // the points spent in the last frame, all pixels
	double asked() const; // the points asked for in the last frame
	double beams_traced() const { return beams_traced_; } // the pixels whose beams the last frame traced
	int frames() const;
	// whether pixel (x, y)'s history started again in the last frame
	bool restarted(int x, int y) const;
	// the points pixel (x, y) spent in the last frame
	double spent(int x, int y) const;
	// What the last frame cost (Stage 33; GAME_SPEC §18: O13): the pixels that read anything, the rays they
	// followed in all, and the most one pixel followed.
	int64_t read() const { return read_; }
	int64_t rays() const { return rays_; }
	int64_t most_rays() const { return most_rays_; }
	int64_t corrections() const { return corrections_; } // (Stage 167) of the rays, the corrections' (beam_correction)
	int64_t walls() const { return walls_; } // (Stage 201) the walls under fixed estimates' steps found, not read from kept beams
	int64_t lean() const { return lean_; } // (Stage 201) of the pixels read, those the lean pass's step stepped
	// (Stage 201) a pixel's state as it stands (the nearest of the sample's to x, y): its history, estimate and aux
	void state(int x, int y, double hist[4], double prox[4], double aux[4]) const;
	// A view's change (Stage 42; GAME_SPEC §12.3): every pixel's state carried from `anchor`'s, made at the view
	// `from`, to this one's at the view `now` (each (scale, x, y): a point l of the layout at l * scale + (x, y) on the
	// screen), as the GPU's pass carries it when the view comes to rest; `full_key`: each given the scene's whole
	// content key, its estimate not read again (O20's self-test). (Stage 290) `view`: the view's part of the screen (left,
	// top, right, bottom; Ui::view_room), past which a pixel is carried from where it is (the panels stay as they are),
	// as the GPU's; none: every pixel by the view.
	void resample(const OpticsFrames &anchor, const OpticsScene &scene, const double now[3], const double from[3], bool full_key = false, const double *view = nullptr);
	// Whether a pixel's beams are kept from frame to frame (Stage 33; as the GPU keeps them), or traced at every
	// read: the same picture, for holding one to the other.
	void keep(bool on) { keeping_ = on; }
	// Whether the corners of neighbouring pixels are shared (Stage 33; the lattice, traced before the pixels as the
	// GPU's pass over it), or each pixel traces its own: the same beams.
	void share(bool on) { sharing_ = on; }
	// (Stage 201) Whether each pixel read by its own rays is stepped first as the GPU's lean pass steps it (its tracer
	// stubs: a step that meets one missed, and is made again in full), or in full alone: the same picture (O36).
	// `blind`: O36's self-test, a lean pass whose stub for the wall under a beam does not say it missed.
	void split(bool on, bool blind = false) {
		splitting_ = on;
		lean_blind_ = blind;
	}
	// (Stage 221) Whether the parts of a kept beam's bands are read apart, as the GPU's parts pass reads them (the step
	// puts each part, its light and its correction's ray, in a list; they are read after it, and the pixel's history
	// takes them in a finishing step), or where they are: the same picture, to rounding (O37). `blind`: O37's
	// self-test, parts read apart without their corrections' rays.
	void apart(bool on, bool blind = false) {
		aparting_ = on;
		apart_blind_ = blind;
	}
	// (Stage 221) each frame's pixels stepped in full, recorded into `into` (cleared at each frame; null: none)
	void study(std::vector<OpticsPixelWork> *into) { study_ = into; }
	// (Stage 221) the rays' budget, a frame's points over the whole screen (the GPU's governor's; optics_layout::RAY_POINTS
	// its ceiling, and these frames' own unless given)
	void ray_points(double points) { ray_points_ = points; }
	// (Stage 242) Whether each corner and pixel begins with the per-pixel source's per-thread globals as they are
	// declared, as a GPU's invocation begins (these builds keep what the last pixel left in them): the same picture,
	// bit for bit, or the source reads what another pixel left. `stale`: its self-test, each pixel begun with the
	// range fixed on the long waves as a sensor's display leaves it for a while: another picture unless `on`.
	void fresh(bool on, bool stale = false) {
		fresh_ = on;
		stale_ = stale;
	}
	// (Stage 495) Whether a step that would leave its pixel as it is (its content as it was, no batch its turn under the
	// budget, none come since its last step) is not taken, as the GPU's beams' passes: the same frames, value for value
	// (O41). `blind`: O41's self-test, steps skipped whether a batch came since or not.
	void idle(bool on, bool blind = false) {
		idle_ = on;
		idle_blind_ = blind;
	}
	// (Stage 495) Whether a pixel whose content changed while its kept record is its own for the shape it looks through
	// is coloured again on its tile's turn, the stride the rays' budget's (colour_stride), as the GPU's lean pass: the
	// rest wait as they are, at most optics_colour_stride_most() frames (O42). `blind`: O42's self-test, the turns never
	// moving on. `unforeseen` (Stage 534): O42's self-test, the stride by the count kept alone, as it was before a frame's
	// own pixels counted: a change after a quiet time colours every one at once.
	void turns(bool on, bool blind = false, bool unforeseen = false) {
		turns_ = on;
		turns_blind_ = blind;
		turns_unforeseen_ = unforeseen;
	}
	int64_t idled() const { return idled_; } // the steps the last frame did not take
	// (Stage 550) Whether a pixel found with nothing to do is looked at again only once what its tile's squares say of
	// themselves has changed, or its turn has come, as the GPU's passes (a tile at rest): the same frames, value for value
	// (O46, by check_O41). `blind`: its self-test, the squares not asked.
	void rest(bool on, bool blind = false) {
		rest_ = on;
		rest_blind_ = blind;
	}
	// (Stage 553) Whether a pixel goes on as it was where only what lies in the vessels it looks through moved, and off the rows
	// its rays pass (O48): 1 as the GPU's lean pass; 0 not; 2 its self-test, the rows not asked.
	void lay(int how) { lay_ = how; }
	// (Stage 622, GAME_SPEC §12.2, O51) Whether a changed pixel's second colour taken by ratio is held to the exact one: 0 as
	// the game (not read); 1 read as well, each one by ratio counted by its distance from it (ratio_held, since these frames
	// began); 2 that with the ratio a quarter too bright, O51's self-test.
	void ratio(int how) { ratio_mode_ = how; }
	const OpticsRatioHeld &ratio_held() const { return ratio_held_; }
	// (Stage 578) Whether a pixel no body covers takes the wall's key and asks nothing, as the GPU's screen pass leaves it:
	// a body that comes over it then starts its history at once. Without, it keeps the state it had when something last
	// covered it, and a body come back over it may go on from that (these frames' own way, which every digest holds).
	void bare(bool on) { bare_ = on; }
	// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is", O50) Whether a body that bends the view and moved
	// straight since the scene these frames stepped last carries its pixels' picture with it, as the GPU's carry pass: each
	// pixel it bends now starts from what the pixel it came from showed (its estimate and history, no beam of its own yet,
	// traced again on its tile's turn as before), and one it bent before, which another body bends now, starts again at
	// once. Without, such a pixel shows what was at its place until its turn (these frames' own way, which every digest holds).
	void carry(bool on) { carry_ = on; }
	// (Stage 1759, "What moves is shown where it is": turned) whether a turned body's pixel whose state slipped from its part
	// (carry_slipped) is traced at once, as the GPU's (off: it waits its tile's turn, the corrupted trace a self-test holds)
	void slip(bool on) { slip_ = on; }
	// (Stage 1759) O42's self-test: every carried pixel counted slipped and traced at once (a corrupted trace, its count set by the
	// carried picture's size and not by how far its body turned)
	void slip_every(bool on) { slip_every_ = on; }
	// (Stage 1759) the slipped ones' bound a frame, in pixels (MOVED_A_FRAME; the CPU's alone: a case that goes past it, which
	// the far righting at four times the frame does not reach, sets it lower, and O42 holds the frame to it; the close-up
	// reaches it, 8,630 slipped in a frame, and 14,864 marked at poured's frame 854: docs/TDD_1759_SLIPPED.md)
	void slipped_a_frame(double pixels) { slipped_a_frame_ = pixels; }
	double slipped_a_frame() const;
	// (Stage 583) the over-another class's turns pixel by pixel, and its fill (off: a study's comparison)
	void urgent_turns(bool interleaved, bool fill) {
		urgent_interleaved_ = interleaved;
		urgent_fill_ = fill;
	}
	int64_t carried() const { return carried_; } // the pixels carried so, the last frame
	int64_t left() const { return left_; } // and those a carried body left, started again
	int64_t laid() const { return laid_; } // the pixels that went on so, the last frame
	int64_t rested() const { return rested_; } // the pixels the last frame did not look at
	int64_t changed() const { return static_cast<int64_t>(changed_); } // the pixels that had changed so, the last frame
	int64_t waiting() const { return waiting_; } // of them, those left waiting
	// the count kept of the changed from frame to frame, the next frame's stride by it (the most of a frame's and seven
	// eighths of what was kept: a lab that steps one frame in a few leaves frames with none changed between)
	int64_t changed_kept() const { return changed_kept_; }
	int most_waited() const { return most_waited_; } // the most frames on end any pixel has now waited
	// (Stage 537) so the pixels whose own kept record's rays moved, traced again in turns (moved_stride): how many the last
	// frame found, of them those left waiting, and the count kept of them
	int64_t moved() const { return static_cast<int64_t>(moved_); }
	int64_t moved_waiting() const { return moved_waiting_; }
	int64_t moved_kept() const { return moved_kept_; }
	// (Stage 583) of them, counted apart with `carry`: those that look through a carried vessel and another that stood
	// (what shows there cannot be carried), their turns by their own count
	int64_t urgent() const { return static_cast<int64_t>(urgent_); }
	int64_t urgent_waiting() const { return urgent_waiting_; }
	int64_t urgent_kept() const { return urgent_kept_; }
	// (Stage 1759) the pixels marked slipped from their turned body that reached their step this frame (at once within
	// MOVED_A_FRAME, past it in turns)
	int64_t slipped() const { return static_cast<int64_t>(slipped_); }
	int64_t slipped_waiting() const { return slipped_waiting_; } // (and of them those left waiting, past the bound)
	// (a study's, the CPU's: the pixels the slip marks whether it is on or off, and of them those left waiting; off, they
	// wait as the moved ones they then are)
	int64_t behind() const { return behind_; }
	int64_t behind_waiting() const { return behind_waiting_; }
	double ray_points() const { return ray_points_; }
	int step() const { return step_; }
	// O12's reading: whether pixel (x, y)'s kept beams are those of what it looks through now (its record is for
	// its shape key), and if so whether they are, value for value, the beams traced afresh. A pixel with none
	// kept, or kept for another key, has nothing to hold: fresh is true.
	bool kept_fresh(const OpticsScene &scene, int x, int y, bool &holds) const;
	// O35's reading (Stage 201): whether pixel (x, y)'s fixed estimate, read as a re-colouring reads it (the walls kept
	// with its beams), is value for value the one with every wall found afresh. `holds`: walls kept were read.
	bool walls_fresh(const OpticsScene &scene, int x, int y, bool &holds) const;
	// O48's reading (Stage 553): whether a pixel that went on so in the last frame (`holds`) shows, value for value, the
	// estimate it would were it read again now.
	bool went_on_fresh(const OpticsScene &scene, int x, int y, bool &holds) const;
	// (O35's self-tests) the walls kept with pixel (x, y)'s beam corrupted: 0, a wall changed; 1, stale walls headed as
	// the steps it reads now; (O12's, Stage 248) 2, the rows its first beam's rays passed narrowed to a point beside them;
	// (Stage 1818) 4, where its first beam's rays crossed a wide body and a narrow one, the narrow one's rows said none
	void corrupt_walls(const OpticsScene &scene, int x, int y, int how);

private:
	int x_, y_, w_, h_;
	int step_ = 1;
	bool keeping_ = true;
	bool sharing_ = true;
	bool splitting_ = false, lean_blind_ = false;
	bool aparting_ = false, apart_blind_ = false;
	std::vector<OpticsPixelWork> *study_ = nullptr;
	double ray_points_ = optics_layout::RAY_POINTS;
	bool fresh_ = false, stale_ = false;
	bool idle_ = false, idle_blind_ = false, turns_ = false, turns_blind_ = false; // (Stage 495)
	bool turns_unforeseen_ = false; // (Stage 534)
	bool rest_ = false, rest_blind_ = false; // (Stage 550)
	int64_t rested_ = 0;
	int lay_ = 1; // (Stage 553)
	int ratio_mode_ = 0; // (Stage 622)
	OpticsRatioHeld ratio_held_;
	bool bare_ = false; // (Stage 578)
	bool carry_ = false;
	bool slip_ = true; // (Stage 1759)
	bool slip_every_ = false; // (Stage 1759: O42's self-test)
	double slipped_a_frame_ = -1.0; // (Stage 1759: below 0, MOVED_A_FRAME)
	uint64_t seen_revision_ = 0;
	bool urgent_interleaved_ = true, urgent_fill_ = true;
	int64_t carried_ = 0, left_ = 0;
	int64_t laid_ = 0;
	double changed_ = 0.0;
	int64_t changed_kept_ = 0;
	int64_t idled_ = 0, waiting_ = 0;
	int most_waited_ = 0;
	double moved_ = 0.0; // (Stage 537)
	int64_t moved_kept_ = 0, moved_waiting_ = 0;
	double urgent_ = 0.0; // (Stage 583)
	int64_t urgent_kept_ = 0, urgent_waiting_ = 0;
	double slipped_ = 0.0; // (Stage 1759)
	int64_t slipped_waiting_ = 0;
	int64_t behind_ = 0, behind_waiting_ = 0;
	OpticsFramesCore *core_ = nullptr; // its pixels and their histories, in the arithmetic asked for
	int64_t read_ = 0, rays_ = 0, most_rays_ = 0, corrections_ = 0, walls_ = 0, lean_ = 0;
	double budget_;
	int frame_ = 0;
	double asked_ = 0.0, points_ = 0.0;
	double ray_asked_ = 0.0; // of asked_, by the pixels read by their own rays
	double beams_traced_ = 0.0; // the pixels whose beams the last frame traced (counted against the rays' budget)
	std::vector<uint8_t> restarted_;
};

// O12, a kept beam is the beam (GAME_SPEC §18, Stage 33): every pixel of the sample (every `step`-th from
// (x0, y0), the frames' own sample) whose kept beams are for what it looks through now holds, value for value,
// the beams traced afresh: no pixel is read from beams of something that has since moved. `held`: how many
// pixels had beams to hold (a check that held none checked nothing). "" when it holds.
std::string check_O12(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held = nullptr);
// O35, a kept beam's wall is its geometry's (GAME_SPEC §18, Stage 201): every pixel of the sample whose fixed estimate
// reads walls kept with its beams reads, value for value, the estimate with every wall found afresh: no wall is read
// for steps it was not found for. `held`: how many pixels read kept walls. "" when it holds.
// (Stage 495) The rays' budget's rule for the pixels coloured again in turns (the per-pixel source's colour_stride,
// colour_points, colour_turn): the stride for so many changed pixels under a budget of `points`, what the colouring
// takes of the budget at it, whether frame `frame` is the turn of the tile of pixel (x, y) at a stride, and the
// longest stride.
int optics_colour_stride(double changed, double points);
double optics_colour_points(double changed, double points);
// (Stage 534: and the stride of a changed pixel that `before` others of the frame came before: the longest, past the room)
int optics_colour_stride_past(double changed, double points, double before);
// (Stage 537: and of a pixel to be traced again, its own record's rays moved: `moved` of them, `before` before it; how many
// the whole screen's frame traces at the most while each has its turn in the longest)
int optics_moved_stride(double moved, double before);
double optics_moved_a_frame();
bool optics_colour_turn(int x, int y, int frame, int stride);
int optics_colour_stride_most();
// O41, a step not taken was no step (GAME_SPEC §18, Stage 495): frames whose idle steps are skipped (`idle`), stepped
// through the same scenes as frames with every step taken (`whole`), are those frames, pixel for pixel and value for
// value: history, estimate, what is asked, what is shown. "" when it holds.
std::string check_O41(const OpticsFrames &whole, const OpticsFrames &idle, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step);
// (Stage 550) What each square of the screen's grid says of itself (optics_layout::SQUARES_BASE), written into the scene's
// table from what it holds: the composing's last, and a test's that changed a table by hand.
void optics_squares(OpticsScene &scene);
// O46, what a square says covers what is read there (GAME_SPEC §18, Stage 550): every `step`-th pixel of the screen whose
// tile's squares say in `now` what they said in `before` looks through the same in both: its key, what covers it, what
// bends it, whose display it is. `same`: how many said the same (a check of none checked nothing). "" when it holds.
std::string check_O46(const OpticsScene &before, const OpticsScene &now, int step, int64_t *same = nullptr);
// (Stage 550) The most the air's shimmer bends a line of sight by, on the wall (pixels), and whether the wall about pixel
// (x, y)'s tile shows one light for as far as that, over the rows about the pixel: bare, it shows the same however the air
// moves, and a host's screen pass does not draw it again for that.
double optics_shimmer_most(const OpticsScene &scene);
bool optics_wall_even(const OpticsScene &scene, int x, int y);
// O42, what waits its turn is coloured in time and within the budget (GAME_SPEC §18, Stage 495): after a frame of
// `frames` (its turns on), no pixel has waited optics_colour_stride_most() frames; and the pixels coloured again
// (changed less waiting) are within half as much again of the budget's room and an eighth of the changed that the stride
// for `kept_before` (the count kept before the frame, changed_kept()) had no room for, and four tiles' pixels more; so too
// (Stage 537) those traced again because their own record's rays moved, MOVED_A_FRAME their room, where `moved_before` is given
// (Stage 534: in the first frame of a change too, which the count kept knew nothing of). "" when it holds.
std::string check_O42(const OpticsFrames &frames, int64_t kept_before, int64_t moved_before = -1, int64_t urgent_before = -1);
// How far what is drawn may lie from what is there (Stage 496, GAME_SPEC §12.3 "Drawn as it was until it moves visibly"): a
// colour, in what it does to the cube root of the light (a 200th: 0.2 of L*, some 0.4 on the eye metric, where 8 is visible
// and under 1 the same picture); a liquid's surface, in pixels.
inline constexpr double OPTICS_COLOUR_HELD = 1.0 / 200.0, OPTICS_SURFACE_HELD_PX = 1.0 / 16.0;
// (Stage 568, GAME_SPEC §12.3 "A vortex that creeps") and a stirred liquid's, in pixels
inline constexpr double OPTICS_VORTEX_HELD_PX = 1.0 / 4.0;
// (Stage 537) and a liquid's index, in how far a ray through it would land elsewhere, pixels
inline constexpr double OPTICS_BENT_HELD_PX = 1.0 / 4.0;
// (Stage 564, GAME_SPEC §12.3 "A slight move of the rays") A move of it up to the first of these is taken up by the tiles of
// the screen in turns, as many of the pixels it turns a frame as the second; while one is, the next waits, up to as far
// (the third, for the few rays that go through a front so steep that they are bent out of it within the vessel)
inline constexpr double OPTICS_BENT_TURN_PX = 1.0, OPTICS_BENT_A_FRAME = 8192.0, OPTICS_FRONT_TURN_PX = 4.0;
// O43, what is drawn held is near what is there (GAME_SPEC §18, Stage 496): a scene composed again and again with its
// colours and surfaces held (`drawn`), and one composed afresh from the same room and bodies (`there`): every body's sets
// within OPTICS_COLOUR_HELD, its liquid's index within OPTICS_BENT_HELD_PX (while a slight move of one is being taken up, OPTICS_BENT_TURN_PX, Stage
// 564), its surface within OPTICS_SURFACE_HELD_PX (a stirred one's OPTICS_VORTEX_HELD_PX). "" when it holds.
std::string check_O43(const OpticsScene &drawn, const OpticsScene &there);
// O52, what a body does not hold it lays nothing of (GAME_SPEC §18, Stage 636): every vessel's body (not a path's) that
// holds no liquid lays its liquid's level and vortex (its lie's 15 to 18, 20 and 21) as 0, as no ray reads them, so that
// they tell no change (its content's tag, the rows it changed on). "" when it holds.
std::string check_O52(const OpticsScene &scene);
// O53, what stands before the eye is met (GAME_SPEC §18, Stage 652): of the rays aimed at the middle of a vessel (its upright
// middle, a point at each of nine heights, 550 nm) where no other but its complex's stands in the way, at least half meet it (seen through
// what it stands in, where its light is bent: some ray of that height does), by the pass's tracer and the truth's, whatever order the bodies were given in (`asked`: how many vessels had rays to judge). "" when it holds.
std::string check_O53(const OpticsScene &scene, int *asked = nullptr);
// O49, a slight move of the rays is taken up once by each tile, in its turn (GAME_SPEC §18, Stage 564): between two scenes
// in which only liquids' indices moved, each by less than OPTICS_BENT_TURN_PX, every `step`-th pixel of the screen is told
// of it (path_of's shape) in the frame its tile's turn comes and in no other, none waits again before all have, and no frame
// turns many more than OPTICS_BENT_A_FRAME. `turned`: how many pixels of the sample this frame turned. "" when it holds.
std::string check_O49(const OpticsScene &before, const OpticsScene &now, int step, int64_t *turned = nullptr);
// O45, no pixel shows less than no light (GAME_SPEC §18, Stage 517): of `pixels` colours (linear sRGB, three a pixel, as
// OpticsFrames::colour gives them), each whose history has `settled` points or more (`points`, one a pixel: a few rays'
// mean may overshoot) has no part of its light, X, Y or Z, under -0.05 of the room's white. A colour off the display's
// range is allowed (a negative red); light that is taken away from nothing is arithmetic gone wrong. "" when it holds.
std::string check_O45(const double *colours, const double *points, size_t pixels, double settled = 64.0);
// and over a GPU's own images (rgba32f, a vec4 a pixel: the history's mean and its points, the fixed estimate)
std::string check_O45(const float *history, const float *estimate, size_t pixels, double settled = 64.0);
// O36, the lean pass is the pass (GAME_SPEC §18, Stage 201): frames whose pixels read by their own rays are stepped
// first by the lean pass's step (`split`), stepped through the same scenes as frames stepped in full alone (`whole`),
// hold every pixel of the sample, value for value: its history, estimate and asks, and its colour. "" when it holds.
std::string check_O36(const OpticsFrames &whole, const OpticsFrames &split, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step);
// O37 (Stage 221): frames whose kept beams' band parts were read apart (`apart`, as the GPU's parts pass) are, pixel for
// pixel, the frames read where they are, to rounding: each state's value and each colour within a millionth of a
// millionth of its size (the order of a sum's terms alone differs). "" if so, else which pixel is not.
std::string check_O37(const OpticsFrames &whole, const OpticsFrames &apart, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step);
// O38 (Stage 349), every body is seen while the pass compiles: with the host's passes over the bodies read by their own
// rays ready or not (`rays` without groups, `groups` with), where a rectangle's are not (by its rectangle_groups, as the
// host decides it, and then every rectangle is left to the screen's pass, where clear glass shows nothing) every body
// with a rectangle (its slot; the body given in it by body_slot) has a command of its own painted flat over the pass
// (`painted`: Ui::flat_painted, a body given each;
// `rays_flat`: Ui::rays_flat, the commands over it), and where they all are, none is. "" if so, else what is unseen.
std::string check_O38(const OpticsScene &scene, bool rays, bool groups, int32_t rays_flat, const std::vector<int32_t> &painted);
// O48 (Stage 553), a pixel goes on only where it shows what it would (GAME_SPEC §12.3 "A level that moves"): every pixel of
// the sample that went on in the last frame, only what lies in its vessels having moved and off its rays' rows, shows
// the estimate it would were it read again, value for value. `held`: how many did.
std::string check_O48(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held = nullptr);
std::string check_O35(const OpticsFrames &frames, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, int64_t *held = nullptr);
// O16, the pass in single precision is the pass (GAME_SPEC §18, Stage 35): the whole per-pixel source compiled
// with a float's arithmetic and the GPU's tolerances (`single`: OpticsFrames made so) comes, over the pixels of
// a sample that bodies cover, to the colours it comes to in double (`exact`), both stepped through the same
// frames: their mean under 1 apart on the eye metric, and fewer than one pixel in two hundred visibly apart.
// (A pixel whose rays are chaotic, at a vessel's floor near its axis, is another draw in each arithmetic, and
// about one in ten thousand of either stops visibly off the truth: docs/TDD_35_ONE.md.) `stats`: the pixels
// compared, those visibly apart, the worst and the mean. "" when it holds.
std::string check_O16(const OpticsFrames &exact, const OpticsFrames &single, const OpticsScene &scene, int x0, int y0, int x1, int y1, int step, double stats[4] = nullptr);

// O13, a frame's rays are bounded (GAME_SPEC §18, Stage 33): in the frame last given, no pixel followed more
// than `most` rays: its beam's middle, and a correction a band of the most bands a frame reads, each cut at
// the pixel's lines (a vessel's pixel; a prism's or a grating's reads its spectrum in stretches, each a beam).
// What a frame costs is the rays it follows: with this, and the pixels that read, a frame's cost is bounded
// where no GPU runs. "" when it holds.
inline constexpr int64_t OPTICS_RAYS_MOST = 96;
std::string check_O13(const OpticsFrames &frames, int64_t most = OPTICS_RAYS_MOST);

// A picture of the whole screen from somewhere else (a GPU, settled), held to
// the truth where a body covers at least OPTICS_PARITY_COVER of the pixel (O4),
// on the eye metric: how many such pixels, the largest difference, how many
// are visibly different.
struct OpticsParity {
	int64_t covered = 0;
	double worst = 0.0;
	int64_t over = 0;
	int32_t worst_x = -1, worst_y = -1; // where the largest difference is
};
inline constexpr double OPTICS_PARITY_COVER = 0.02;
OpticsParity optics_compare(const OpticsScene &scene, const uint8_t *rgba, int w, int h);
// (Stage 90) The display's exposure, the per-pixel source's own: what the room's lights' level asks of it (Stage 1222: the
// eye adapts to the room's light alone, not to a flame in its view: level t(100) / t(100 level), t Ferwerda et al.'s cone
// threshold at the room's white's cd/m2), and one frame's step toward it
// (closing in 0.1 s, opening in 0.7 s). `optics_meter`: the blocks' mean light of a picture in linear light (a 1920 x 1080
// rgb array, row by row), the brightest (Stage 90's meter; Stage 1222: no longer what the exposure follows).
double optics_exposure_target(double level);
double optics_exposure_step(double exposure, double target, double dt);
double optics_meter(const std::vector<double> &linear_rgb, int w, int h);
// (Stage 1275, GAME_SPEC §12.5 "A light past the display's white") After the spectrum and its colorimetry, what the
// display does with a light as the eye takes it (linear sRGB at its exposure, the room's white 1), the per-pixel
// source's own: Bezold-Bruecke (a light seen of a hue nearer yellow or blue by Purdy's shifts across 100 to 1000
// trolands, between its own retinal illuminance, `cd_m2` the cd/m2 of its 1 through a pupil open to `adapting_cd_m2`,
// and the display's of it; its OKLab lightness and chroma kept; optics_pupil_mm2 Watson and Yellott's pupil), then the
// shoulder (past a knee, its brightest channel rolled off toward the display's white, BT.2446-1 Method C's form; hue
// and chroma kept), both before the gamut (gamut_map); between them optics_whiten (BT.2446-1 6.1.8, request 1267's C:
// past the room's white, CIELAB chroma lowered toward a grey at the shoulder's peak, L* and hue kept);
// optics_display_light the three in turn at the room's lights' level and the display's exposure.
double optics_pupil_mm2(double adapting_cd_m2);
void optics_bezold_bruecke(double rgb[3], double cd_m2, double adapting_cd_m2);
void optics_shoulder(double rgb[3]);
void optics_whiten(double rgb[3]);
void optics_display_light(double rgb[3], double level, double exposure);
// (Stage 1275, GAME_SPEC §12.5 "A light past the display's white") The eye's glare: the veil each pixel of a picture
// takes from the light past the display's white about it (`rgb`, linear, as the eye takes it: in the display's whites,
// w x h, row by row), CIE 135/1999's total glare equation as a sum of Gaussians blurred on a pyramid; and the angle a
// pixel subtends at the eye, `px_per_cm` pixels a centimetre of the bench (a person at the bench, half a metre from what
// is shown at its own scale; Ui::eye_deg_per_px the view's).
std::vector<double> optics_glare_veil(const std::vector<double> &rgb, int w, int h, double deg_per_px);
double optics_eye_deg_per_px(double px_per_cm);
// (Stage 1332, GAME_SPEC §12.5 "A light past the display's white") The eye's glare drawn, as the GPU's pass draws it
// (the per-pixel source's glare, compiled as C++): the light past the display's white on a pyramid of `levels` (each a
// half of the one under it, its pixels' means), each blurred by a Gaussian of GLARE_SIGMA of its pixels (the finest by
// GLARE_FINE too) and taken up again, weighted (optics_glare_fit: least squares to optics_glare_veil's sum of Gaussians,
// the reference's, at `deg_per_px` over a w x h picture). optics_glare_drawn: the veil of a picture (as optics_glare_veil
// reads it); optics_glare_shown: a pixel as shown (sRGB, `rgba`) with its veil, its own light `rgb` (linear, as the eye
// takes it), at the room's lights' `level` and the display's `exposure`: where the veil is none, as it was.
struct OpticsGlare {
	static constexpr int MOST = 12; // levels, at most
	static constexpr int REACH = 4, FINE_REACH = 2; // the Gaussians' taps, each side
	static constexpr double SIGMA = 1.2, FINE = 0.5; // their widths, in their level's pixels
	static constexpr int HEAD = MOST + 4 + REACH + FINE_REACH + 2; // (the per-pixel source's GLARE_HEAD)
	int levels = 0; // none: no glare
	double deg_per_px = 0.0;
	float weight[MOST + 1] = {}; // each level's; the last, the finest level's narrower Gaussian
};
OpticsGlare optics_glare_fit(double deg_per_px, int w, int h);
// the pass's head (the per-pixel source's glare_head): the weights, the levels, w and h, the Gaussians' taps
void optics_glare_head(const OpticsGlare &glare, int w, int h, float head[OpticsGlare::HEAD]);
std::vector<double> optics_glare_drawn(const std::vector<double> &rgb, int w, int h, const OpticsGlare &glare);
void optics_glare_shown(uint8_t rgba[4], const double rgb[3], const double veil[3], double level, double exposure);

// ---- invariants (GAME_SPEC §18): "" or the failure, starting with its id

// O1: nothing in the scene can make light: every depth at least 0, every reflectance within [0, 1], every line's width above 0.
std::string check_O1(const OpticsScene &scene);
// O2: at this pixel no wavelength comes out brighter than the brighter of the backdrop and the room's white.
std::string check_O2(const OpticsScene &scene, int x, int y);

} // namespace lab
