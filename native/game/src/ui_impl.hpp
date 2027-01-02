// The ui's own declarations, shared by its translation units (Stage 121: ui.cpp split by area; GAME_SPEC §13):
// the helpers and Ui::Impl. Internal to native/game/src: no header of the game includes it.
#pragma once

#include "lab/atom_tints.hpp"
#include "lab/bar_monotone.hpp"
#include "lab/pour_plan.hpp"
#include "lab/pour_range.hpp"
#include "lab/right_panel.hpp"

#include "lab/sound.hpp"
#include "lab/flame_field.hpp"
#include "lab/shimmer.hpp"
#include "lab/gas_share.hpp"
#include "lab/smell.hpp"
#include "lab/knobs.hpp"
#include "lab/drops.hpp"
#include "lab/drop_plume.hpp"
#include "lab/drop_plume_table.hpp"
#include "chem/math.hpp"
#include "lab/stream.hpp"
#include "lab/ui.hpp"

#include "lab/flame.hpp"
#include "lab/lamps.hpp"
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_print.hpp"
#include "lab/instruments.hpp"
#include "lab/journal.hpp"
#include "lab/library.hpp"
#include "lab/compare.hpp"
#include "lab/side_by_side.hpp"
#include "lab/recorder.hpp"
#include "lab/a11y.hpp"
#include "lab/colour_names.hpp"
#include "lab/pack.hpp"
#include "lab/verify.hpp"
#include "lab/notebook.hpp"
#include "lab/metal_chart.hpp"
#include "lab/acid_chart.hpp"
#include "lab/reaction_log.hpp"
#include "lab/spectro.hpp"
#include "lab/tables.hpp"
#include "chemdata/model.hpp"

#include "lab/calculator.hpp"
#include "lab/reference_tables.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/structures.hpp"
#include "lab/periodic_table.hpp"
#include "lab/predict.hpp"
#include "lab/sign_cards.hpp"
#include "lab/planner.hpp"
#include "lab/search.hpp"
#include "lab/about.hpp"
#include "lab/provenance.hpp"
#include "lab/themes.hpp"
#include "lab/conditions.hpp"
#include "lab/bent_demo.hpp"
#include "lab/prism_demo.hpp"
#include "lab/spectrometer.hpp"
#include "lab/thermal.hpp"
#include "lab/tubing.hpp"
#include "lab/view.hpp"
#include "lab/name_cards.hpp"
#include "lab/trust.hpp"
#include "lab/times.hpp"
#include "lab/palette.hpp"

#include "chem/optics.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <array>
#include <cmath>
#include <cstdio>
#include <deque>
#include <cstring>
#include <future>
#include <map>
#include <set>
#include <tuple>
#include <utility>

#include "ui_tags.hpp"

namespace lab {

// (Stage 779) a reagent's own colour as the optics give it (ui_paint.cpp): its liquid through 2 cm, or its solids
std::optional<uint32_t> contents_rgb(const chem::SpeciesTable &table, const ItemView &v);
// (Stage 1517, GAME_SPEC §13.10; ui_paint.cpp) which of a secret's classes a goal term reads ("": what is told freely)
std::string secret_class(const Quantity &q);

using json = nlohmann::json;

inline namespace ui_impl {

// (Stage 758) the clock's most while a split vessel's liquids run across (Ui::Impl::clock_speed)
inline constexpr double EXCHANGE_SPEED = 0.5;
inline constexpr double EXCHANGE_MOST_S = 2.0; // lab seconds: so long at most from when its sides began to run across

// (Stage 190) the renderer's key (RENDERER_KEY, generated from the files a supply's picture is rendered by), from one
// translation unit, renderer_key.cpp: the generated header moves with every optics edit, and included here it rebuilt
// every screen unit
const char *renderer_key();

struct Rect {
	float x = 0, y = 0, w = 0, h = 0;
	bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	float cx() const { return x + w / 2; }
	float cy() const { return y + h / 2; }
};

// (Stage 1382, GAME_SPEC §13.1) a folding panel's one rule, the booknotes' and the puzzle help's: open, it is kept while the
// pointer is in its reach, or on its tab, or between the two (the few pixels a hand crosses from one to the other)
inline bool fold_keeps(const Rect &tab, const Rect &open, const Rect &reach, float x, float y) {
	const float hx = std::min(open.x, tab.x), hy = std::min(open.y, tab.y);
	const Rect between{ hx, hy, std::max(open.x + open.w, tab.x + tab.w) - hx, std::max(open.y + open.h, tab.y + tab.h) - hy };
	return reach.has(x, y) || between.has(x, y);
}

// (Stage 1382) a panel folded to its tab: resting on the tab (or the keys' focus on it) opens it, a press on the tab pins
// it or lets it go, the pointer gone from its reach folds it unless pinned. It comes and goes over FADE_S (SM1): `since` is
// set so that how far it had got is kept when it turns back midway
struct Fold {
	static constexpr double FADE_S = 0.2;
	bool hover = false, pinned = false;
	double since = -1.0e9;
	bool shown() const { return hover || pinned; }
	// how far it has come (shown) or gone (shut), 0 to 1
	double fade(double now) const { return std::clamp((now - since) / FADE_S, 0.0, 1.0); }
	void turned(bool was, double now) {
		if (shown() != was) {
			since = now - (1.0 - fade(now)) * FADE_S;
		}
	}
	void set_hover(bool on, double now) {
		const bool was = shown();
		hover = on;
		turned(was, now);
	}
	// (Stage 1326's rest, on the booknotes' clock) the tab opens the card once the pointer has rested on it
	// BOOKNOTE_REST_S: a hand that brushes it opens nothing
	bool resting = false;
	double rest_since = 0.0;
	void follow(const Rect &tab, const Rect &open, float x, float y, double now, double notes_now) {
		if (tab.has(x, y)) {
			if (!hover && !resting) {
				resting = true;
				rest_since = notes_now;
			}
			return;
		}
		resting = false;
		if (hover && !fold_keeps(tab, open, open, x, y)) {
			set_hover(false, now);
		}
	}
	void rest(const Rect &tab, float x, float y, double now, double notes_now) {
		if (!resting) {
			return;
		}
		if (!tab.has(x, y)) {
			resting = false;
		} else if (notes_now - rest_since >= BOOKNOTE_REST_S - 1e-9) {
			resting = false;
			set_hover(true, now);
		}
	}
	bool press(const Rect &tab, float x, float y, double now) {
		if (!tab.has(x, y)) {
			return false;
		}
		const bool was = shown();
		pinned = !pinned;
		hover = true;
		resting = false; // (a press opens it at once, as a booknote's does)
		turned(was, now);
		return true;
	}
	// what the element tree says of its tab (as Stage 1349 says of a booknote's)
	const char *told() const { return pinned ? "pinned open: a press unpins it" : hover ? "open, not pinned" : "shut, not pinned"; }
};

// (Stage 151) an instrument's jacks, as drawn on it: its name (a lead's terminal is the item's id and it: "meter.com"),
// where, and whether it is red. (Stage 183) A kind's are its screen entry's (ui_kinds.cpp), named as its lab entry's ports
struct Jack {
	const char *name;
	Rect r;
	bool red;
};
std::vector<Jack> jacks_of(std::string_view kind, const Rect &r);

// the screen's fixed parts
// (Stage 679, GAME_SPEC §13.1; the user, 2026-12-21: "I want it to cover almost all of the screen") the room is all of the
// screen under the top bar, and the bench stands in its middle, on its floor. Every panel is behind a booknote on the
// screen's edge and opens beside its booknotes, over the room. Each is laid out, pressed and named in a space of its own
// past the screen's right edge (as the cabinet and the outbox lay beyond the view, Stage 290: never the view's), PANEL_SPACE
// apart: an open one is shown on the screen that far to the left of it (Ui::Impl::to_panel, from_panel; the draw list's
// commands moved on their way out), a shut one not at all
constexpr Rect ROOM{ 0, 64, 1920, 1016 }; // the lit wall
constexpr Rect BENCH{ 400, 440, static_cast<float>(glass::BENCH_W_PX), static_cast<float>(glass::BENCH_H_PX) }; // (glassware.hpp: the scale's)
// (Stage 779, the mockup) a narrow tab on the screen's edge, its name upright
constexpr float BOOKNOTE_W = 40, BOOKNOTE_H = 112, BOOKNOTE_TOP = 300, BOOKNOTE_GAP = 20; // a booknote, its column's top, the gap to its panel
constexpr float CARD_RADIUS = 12, CARD_SHADOW = 14; // (Stage 779) a panel's card: its corners, its shadow's reach
// (Stage 1652, GAME_SPEC §13.26, the user's play of 2026-12-27: "many style mismatches") the look of a card that floats over the
// room (a vessel's hover card, a name card, a page's preview, a layer's card): its surface and its edge; and of a box inset in
// one (a goal's chip, a page's boxes): its fill and its edge. Every such card is drawn by `floating_card`, every box by `inset_box`
constexpr uint32_t CARD_SURFACE = 0x2b2f36ff, CARD_BORDER = 0x5a6270ff, INSET_FILL = 0x30353cff, INSET_EDGE = 0x4a5260ff;
// (Stage 1873) the box a structure's picture stands in, a step of blue from the other insets' to the eye the same: look B's white panel turns
// those light (look_b_from), and this stays dark under its light bonds
constexpr uint32_t PICTURE_FILL = 0x30353dff, PICTURE_EDGE = 0x4a5261ff;
constexpr float INSET_RADIUS = 6;
// (Stage 779, the mockup; inbox q335 a) the clock's pill at the screen's top right, a booknote: under it the menu, a card
// of what the top bar held (the experiments, pause, the speed, check every step, reset, the notebook, lights, debug,
// notices), laid out in a space of its own as every panel is (5 of PANEL_SPACE)
constexpr Rect CLOCK_PILL{ 1920 - 24 - 220, 16, 220, 40 };
// (Stage 1670, GAME_SPEC §13.7 "In sequence"; the user's play note 13) the button a solved puzzle shows, "next puzzle" (the last
// puzzle's: "back to the puzzles"): in the strip of the room's top between the pills (above y 62) and the panels' tops (92).
// Its home is NEXT_SOLVED, right of the strip's chips in their corner (x 12 to 332); where the
// goal strip stands further right (Supplies open: from x 584, two columns to 1248) it stands 16 px right of the strip's real
// extent (`Ui::Impl::next_rect`): the shipped puzzles have at most five slot goals (two columns: it ends at 1472, left of a right-edge tab at 1500); a third column would pass 1500, where a panel's rect over it fades it. The open help card stands
// under it (Stage 1941: it moves down as the button fades in, `help_layout_as`)
constexpr Rect NEXT_SOLVED{ 860, 66, 220, 34 };
constexpr float NEXT_LABEL_CLEAR = 24.0f; // (Stage 1669: what a vessel's label rises over its top, kept under the opening view's room)
constexpr float MENU_X = 5 * 4000 + 1920 - 24 - 344; // (PANEL_SPACE's 5: the menu's space)
constexpr Rect MENU_CARD{ MENU_X, 62, 320, 400 }; // (Stage 1918: 24 px narrower, 8 px clear of the side tabs, which lay over its right edge)
constexpr float LEFT_OPEN = BOOKNOTE_W + BOOKNOTE_GAP, RIGHT_OPEN = 1920 - BOOKNOTE_W - BOOKNOTE_GAP; // where the panels of each side open from
constexpr float PANEL_SPACE = 4000; // Supplies' space from 1 of it, Storage's from 2, the details' from 3, an opened circuit's from 4
constexpr float DETAILS_X = RIGHT_OPEN - 520; // the details' left edge on the screen, open
// (Stage 779, the mockup) a floating card: its title and search, a row of chips, four columns of tiles, the trash at its foot
constexpr Rect CABINET{ PANEL_SPACE + LEFT_OPEN, 92, 512, 920 };
constexpr Rect TRASH{ CABINET.x + 16, CABINET.y + CABINET.h - 108, CABINET.w - 32, 92 }; // at the cabinet's foot (Stage 34): what was put away last, to be taken up again
constexpr Rect OUTBOX{ 2 * PANEL_SPACE + LEFT_OPEN, 760, 1120, 300 }; // (Stage 241: the bench's width, the drawer's parts now the cabinet's)
constexpr Rect EDITOR{ 440, 76, 720, 340 }; // a part's settings, or a rig's, being written
constexpr float BENCH_SHOWN = 44; // (Stage 779) the bench's front at the screen's foot in an experiment's first view
constexpr float PLACED_CLEAR = 24; // (Stage 779) and what is placed no nearer the screen's foot than this
constexpr Rect TABLES{ DETAILS_X, 92, 520, 920 }; // (Stage 1712) the tables' panel, open: the details' place, in the screen's own coordinates (no space of its own)
constexpr Rect READOUT{ 3 * PANEL_SPACE + DETAILS_X, 92, 520, 920 }; // (Stage 779: a floating card, a margin from the edges)
constexpr Rect TUTOR{ READOUT.x, 92, 520, 474 }; // a tutorial's card, above the readout (§13.2)
// The clock's speed (Stage 115, GAME_SPEC §13.1; the user's request: a millionth to a million times, an exponential
// slider): a place u on its track from 0 to 1 is 10^(12 u - 6) times real time, to two figures, or one of the stops
// within a few pixels of it (each power of ten, 60x and 600x)
constexpr double SPEED_LEAST = 1e-6, SPEED_MOST = 1e6;
constexpr double SPEED_STOPS[] = { 1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1, 1, 10, 60, 100, 600, 1e3, 1e4, 1e5, 1e6 };
constexpr Rect SPEED_TRACK{ MENU_X + 4, 172, 312, 36 }; // (Stage 779: in the clock's menu; as long as it was: its stops are aimed at)
constexpr float SPEED_INSET = 8; // the track's ends, within its rectangle by the thumb's half-width
// (Stage 1421, the user's yes to q1415) The keys step the clock 1, 2, 5 a decade (1x, 2x, 5x, 10x, 20x ...; 0.5x,
// 0.2x, 0.1x ...), so the sound's tape is heard between 1x and 10x without the slider: the next of them above
// `speed` (`way` 1) or below it (-1), within the slider's ends
inline double speed_key_stop(double speed, int way) {
	constexpr double STEPS[] = { 1.0, 2.0, 5.0 };
	const double decade = std::floor(chem::portable::log10(std::clamp(speed, SPEED_LEAST, SPEED_MOST)));
	double next = way > 0 ? SPEED_MOST : SPEED_LEAST;
	for (double d = decade - 1.0; d <= decade + 1.0; d += 1.0) {
		for (const double m : STEPS) {
			const double stop = m * chem::portable::pow(10.0, d);
			if (way > 0 && stop > speed * (1.0 + 1.0e-9)) {
				next = std::min(next, stop);
			} else if (way < 0 && stop < speed * (1.0 - 1.0e-9)) {
				next = std::max(next, stop);
			}
		}
	}
	return std::clamp(next, SPEED_LEAST, SPEED_MOST);
}
// (Stage 174) the slider's own next stop above `speed` (`way` 1) or below it (-1): its arrow's, the slider's stops as
// a pointer has them (Stage 1421: the keys' are speed_key_stop's)
inline double speed_slider_stop(double speed, int way) {
	double next = speed;
	if (way > 0) {
		for (const double stop : SPEED_STOPS) {
			if (stop > speed * (1.0 + 1.0e-9)) {
				next = stop;
				break;
			}
		}
	} else {
		for (const double stop : SPEED_STOPS) { // (in order: the last under it is the nearest)
			next = stop < speed * (1.0 - 1.0e-9) ? stop : next;
		}
	}
	return next;
}
inline double speed_place(double speed) {
	return (chem::portable::log10(std::clamp(speed, SPEED_LEAST, SPEED_MOST)) + 6.0) / 12.0;
}
inline float speed_x(double speed) {
	return SPEED_TRACK.x + SPEED_INSET + (SPEED_TRACK.w - 2 * SPEED_INSET) * static_cast<float>(speed_place(speed));
}
inline double speed_at(float x) {
	const double w = SPEED_TRACK.w - 2 * SPEED_INSET;
	const double u = std::clamp((static_cast<double>(x) - SPEED_TRACK.x - SPEED_INSET) / w, 0.0, 1.0);
	for (const double stop : SPEED_STOPS) {
		if (std::fabs(speed_place(stop) - u) * w <= 4.0) {
			return stop;
		}
	}
	const double s = chem::portable::pow(10.0, 12.0 * u - 6.0);
	const double unit = chem::portable::pow(10.0, std::floor(chem::portable::log10(s)) - 1.0); // two figures
	return std::clamp(std::round(s / unit) * unit, SPEED_LEAST, SPEED_MOST);
}
// (Stage 234: the inspector's and the recorder's) a codepoint as UTF-8
inline std::string utf8_text(uint32_t codepoint) {
	std::string ch;
	if (codepoint < 0x80) {
		ch = std::string(1, static_cast<char>(codepoint));
	} else if (codepoint < 0x800) {
		ch = { static_cast<char>(0xC0 | (codepoint >> 6)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else if (codepoint < 0x10000) {
		ch = { static_cast<char>(0xE0 | (codepoint >> 12)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else {
		ch = { static_cast<char>(0xF0 | (codepoint >> 18)), static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)),
			static_cast<char>(0x80 | (codepoint & 0x3F)) };
	}
	return ch;
}
inline std::string speed_text(double speed) {
	char buffer[32];
	if (!(speed > 0.0)) {
		return "0x"; // (Stage 251) a clock that keeps nothing: not 1/inf
	}
	const double over = speed >= 1.0 ? speed : 1.0 / speed; // a slowing: 1/1000x
	std::snprintf(buffer, sizeof buffer, over >= 1e4 ? "%s%.0fkx" : "%s%.0fx", speed >= 1.0 ? "" : "1/", over >= 1e4 ? over / 1e3 : over);
	return buffer;
}

constexpr uint32_t BACKGROUND = 0x2a2a2aff, GRID = 0x444444ff, GLASS = 0xffffffcc, INK = 0xe6e6e6ff, DIM = 0x9a9a9aff, PANEL_FILL = 0x383838ff, BUTTON = 0x505050ff,
				   BUTTON_ON = 0x3c7a4eff, WARN = 0xe0a040ff, GUIDE = 0xffc83cff, GOOD = 0x78c88cff, BAD = 0xf05a5aff,
				   SENSE = 0x8fd6a4ff; // a sensing line in hand, and its highlight while the part reads (§13.3, Stage 26)
constexpr float SENSE_DASH = 10.0f; // a sensing line's dash and gap, together: it is dashed, unlike a wire or a rig
// on the lit wall: what is in the glass is seen by the light that comes through it (§12)
constexpr uint32_t WALL = 0xdededeff, WALL_GRID = 0xc4c4c4ff, WALL_INK = 0x505050ff;
constexpr double WALL_RADIANCE = 0.7305, DARK_RADIANCE = 0.0232; // the linear values of WALL and BACKGROUND

// (Stage 1486) a list's scroll shown now, the one scroller of the compendium's list and the reference's tables (and the
// calculators' later): eased (SM1) from `from` toward `to` since `since`, FADE_S a row's pitch ROW at least, three at most
inline float eased_scroll(float from, float to, double since, double clock, float most, float row, float fade_s) {
	const float dur = fade_s * std::clamp(std::fabs(to - from) / row, 1.0f, 3.0f);
	const float t = static_cast<float>(std::clamp((clock - since) / dur, 0.0, 1.0));
	return std::clamp(from + (to - from) * t, 0.0f, most);
}
// where it is going after a push of BY px from where it was going
inline float scrolled_to(float to, float by, float most) {
	return std::clamp(std::clamp(to, 0.0f, most) + by, 0.0f, most);
}
// a value written with a power ("1.1 × 10^−10", what follows '^' raised) as runs
std::vector<typeset::Run> value_runs(const std::string &value, uint32_t color);

inline uint32_t rgba(int r, int g, int b, int a = 255) {
	return static_cast<uint32_t>(r) << 24 | static_cast<uint32_t>(g) << 16 | static_cast<uint32_t>(b) << 8 | static_cast<uint32_t>(a);
}


inline std::string text_of(const char *format, double a = 0, double b = 0) {
	char buffer[160];
	std::snprintf(buffer, sizeof buffer, format, a, b);
	return buffer;
}

// (Stage 87) a solution law's orders as the reference lists them: ", order 1 in CV+, 1 in OH-; catalysed by I-"
inline std::string orders_of(const chem::SpeciesTable &table, const chem::Reaction &r) {
	const chem::Kinetics &k = r.kinetics();
	std::string says, catalysts;
	for (int32_t o = 0; o < k.order_count; ++o) {
		const chem::RateOrder &order = k.orders[static_cast<size_t>(o)];
		const std::string name = chem::written(table.species(order.species).formula);
		says += text_of(o == 0 ? ", order %.2g in " : ", %.2g in ", order.order) + name;
		bool in_it = false;
		for (const chem::Term &t : r.terms()) {
			in_it = in_it || t.species == order.species;
		}
		catalysts += in_it ? std::string() : (catalysts.empty() ? "" : ", ") + name;
	}
	return catalysts.empty() ? says : says + "; catalysed by " + catalysts;
}

// words wrapped at about `width` characters
inline std::vector<std::string> wrapped(const std::string &s, size_t width) {
	std::vector<std::string> lines;
	std::string line;
	size_t at = 0;
	while (at < s.size()) {
		size_t end = s.find(' ', at);
		end = end == std::string::npos ? s.size() : end;
		const std::string word = s.substr(at, end - at);
		if (!line.empty() && line.size() + 1 + word.size() > width) {
			lines.push_back(line);
			line.clear();
		}
		line += (line.empty() ? "" : " ") + word;
		at = end + 1;
	}
	if (!line.empty()) {
		lines.push_back(line);
	}
	return lines;
}

// "00:05:00.000" (§13.3): hours, minutes, seconds and milliseconds
inline std::string clock_text(double seconds) {
	const auto ms = static_cast<int64_t>(std::floor(std::max(0.0, seconds) * 1000.0 + 0.5));
	char buffer[48];
	std::snprintf(buffer, sizeof buffer, "%02lld:%02lld:%02lld.%03lld", static_cast<long long>(ms / 3600000), static_cast<long long>(ms / 60000 % 60), static_cast<long long>(ms / 1000 % 60),
			static_cast<long long>(ms % 1000));
	return buffer;
}

// (Stage 115) the top bar's clock: "MM:SS.s" (as before) for the first hour, then hours, then days, then years; slowed, a
// digit more for each tenfold slowing below a tenth, to a tick's
inline std::string clock_shown(double seconds, double speed) {
	seconds = std::max(0.0, seconds);
	if (seconds < 3600.0) {
		const int digits = speed < 0.1 ? std::clamp(static_cast<int>(std::ceil(-chem::portable::log10(speed))), 1, 8) : 1;
		const double minutes = std::floor(seconds / 60.0);
		char buffer[48];
		std::snprintf(buffer, sizeof buffer, "%02.0f:%0*.*f", minutes, digits + 3, digits, seconds - 60.0 * minutes);
		return buffer;
	}
	if (seconds < 86400.0) {
		return text_of("%.0fh ", std::floor(seconds / 3600.0)) + text_of("%02.0f:", std::floor(std::fmod(seconds, 3600.0) / 60.0)) + text_of("%02.0f", std::floor(std::fmod(seconds, 60.0)));
	}
	if (seconds < 365.25 * 86400.0) {
		return text_of("%.0fd ", std::floor(seconds / 86400.0)) + text_of("%02.0fh", std::floor(std::fmod(seconds, 86400.0) / 3600.0));
	}
	return text_of("%.4g years", seconds / (365.25 * 86400.0));
}

// "1:30", "00:01:30.000", "90", "90.5": seconds; false for anything else
inline bool seconds_of(const std::string &text, double &seconds) {
	if (text.empty()) {
		return false;
	}
	double total = 0.0;
	size_t at = 0;
	int parts = 0;
	while (true) {
		const size_t colon = text.find(':', at);
		const std::string piece = text.substr(at, colon == std::string::npos ? std::string::npos : colon - at);
		char *end = nullptr;
		const double v = std::strtod(piece.c_str(), &end);
		if (piece.empty() || end == nullptr || *end != '\0' || !(v >= 0.0) || !std::isfinite(v) || ++parts > 3 || (parts > 1 && v >= 60.0)) {
			return false;
		}
		total = total * 60.0 + v;
		if (colon == std::string::npos) {
			break;
		}
		at = colon + 1;
	}
	seconds = total;
	return true;
}

// the part editor (§13.3): what is being written, until it is set
struct Draft {
	enum Edit { None, Monitor, Timer, Rig, Choose, Notice, Writer, Goal, Controller } edit = None;
	int level = 2; // a notice part's, or a writer's
	std::string says; // a writer's words, as typed; a notice part's text it hears for (Stage 28)
	int writes = 0; // a writer's: on turning on, off, or on either change (Stage 28)
	std::string part; // the part being set, or a rig's source
	Quantity quantity; // a monitor's: the item it senses, and what it reads (what and measure "" until chosen)
	int kind = -1; // a monitor's: the kind of quantity chosen (lab::QuantityKind), -1 none yet (§13.3, Stage 26)
	int speed = 1; // a controller's: gentle, normal, fast; its target is text[0]
	Comparison::Op op = Comparison::Below;
	std::array<std::string, 2> text; // a monitor's values, as typed
	std::string preset; // a timer's, as typed
	std::string item, control; // a rig's: what it acts on; Choose: the timer a wire was dropped on
	bool change = false;
	std::array<std::optional<double>, 3> setting; // on, off, change; none: leave as it is
	std::array<std::string, 3> percent; // a valve's settings, as typed
	// a goal's (§13.5): its slot, its name (in `says`), its terms and their values as typed
	int slot = 0;
	bool existing = false; // the player's goal there, being changed
	std::vector<GoalTerm> terms;
	std::array<std::string, 3> values;
};
constexpr Comparison::Op GOAL_OPS[] = { Comparison::AtLeast, Comparison::AtMost, Comparison::Above, Comparison::Below };
constexpr const char *SPECIES_MEASURES[] = { "g", "purity", "count", "size" };

constexpr const char *DRAWN[] = { "timer", "monitor", "alarm", "notice", "writer", "controller" };
// what each says it does, under its name in its box (and after them the glass tubing's)
constexpr const char *DRAWN_SAYS[][2] = { { "counts", "down" }, { "watches", "a value" }, { "stops", "the clock" }, { "hears", "notices" }, { "writes", "a notice" },
	{ "holds", "a value" }, { "laid by", "clicks" } };

// what a part's face is made of, by its kind (data/optics/media.json: surfaces; Stage 22): each kind its own
// colour, so a part is known by how it looks, not by text written over the pass
inline const char *face_of(const std::string &kind) {
	if (kind == "timer" || kind == "monitor" || kind == "alarm" || kind == "notice" || kind == "writer" || kind == "controller") {
		static const std::string names[] = { "timer_face", "monitor_face", "alarm_face", "notice_face", "writer_face", "controller_face" };
		const int k = kind == "timer" ? 0 : kind == "monitor" ? 1 : kind == "alarm" ? 2 : kind == "notice" ? 3 : kind == "writer" ? 4 : 5;
		return names[k].c_str();
	}
	return kind == "circuit" ? "circuit_face" : "part_face";
}

// a surface's colour in the room's light, for the parts' swatches (the screen's own drawing of what the pass shows)
inline uint32_t surface_colour(const char *name) {
	const chem::optics::Spectrum *r = chem::optics::surface(name);
	if (r == nullptr) {
		return 0x808080ff;
	}
	double x = 0.0, y = 0.0, z = 0.0, white = 0.0;
	for (size_t i = 0; i < r->size(); ++i) {
		const double light = chem::optics::d65()[i];
		x += chem::optics::xbar()[i] * light * (*r)[i];
		y += chem::optics::ybar()[i] * light * (*r)[i];
		z += chem::optics::zbar()[i] * light * (*r)[i];
		white += chem::optics::ybar()[i] * light;
	}
	x /= white;
	y /= white;
	z /= white;
	const double lin[3] = { 3.2404542 * x - 1.5371385 * y - 0.4985314 * z, -0.9692660 * x + 1.8760108 * y + 0.0415560 * z, 0.0556434 * x - 0.2040259 * y + 1.0572252 * z };
	uint32_t out = 0xff;
	for (int c = 0; c < 3; ++c) {
		const double v = std::min(std::max(lin[c], 0.0), 1.0), e = v <= 0.0031308 ? 12.92 * v : 1.055 * chem::portable::pow(v, 1.0 / 2.4) - 0.055;
		out |= static_cast<uint32_t>(std::lround(e * 255.0)) << (24 - 8 * c);
	}
	return out;
}
constexpr int DRAWN_KINDS = 6; // the signal parts the cabinet holds (Stage 241: the drawer's until then); after them its glass tubing
constexpr const char *SPEEDS_NAMED[] = { "gentle", "normal", "fast" }; // a controller's (§13.3, Stage 26)
constexpr Rect NOTICES{ DETAILS_X, 64, 520, 700 }; // the notices, over the readout (§13.4; Stage 679: where the details open)
constexpr Rect DEBUG{ LEFT_OPEN, 64, 520, 1016 }; // the debug panel (§13.6; Stage 679: the debug view, on the left, the lab's middle clear between it and the details it keeps open; under Supplies or Storage open, it is not shown: Ui::Impl::debug_shown)
constexpr Rect SCAN{ DETAILS_X - 540, 64, 530, 330 }; // (Stage 546) an analytical ultracentrifuge's scan, while it is chosen: where the notebook opens over it
constexpr Rect NOTEBOOK{ DETAILS_X - 540, 64, 530, 1010 }; // the notebook (Stage 54), over the bench's right: beside the readout and a report

// (Stage 1649, GAME_SPEC §13.27, §13.28, §13.33) the compendium's body (the list, a page, the periodic table) is laid out ONCE, in
// the notebook's own coordinates (its DESIGN body: 530 px across, from NOTEBOOK.y + 100 down by `dh` - 100), and shown in any
// rectangle by a uniform scale: x' = host.x + ox + (x - DESIGN.x) * s, y' = host.y + (y - DESIGN.y) * s. The notebook's
// own is the identity (s 1, no offset, dh = NOTEBOOK.h): nothing of it moves. A host wider than the design keeps s 1 and
// is centred; one narrower scales (s = width / 530) down to REF_MIN_S, past which it is `usable` no more (a note is drawn in
// its place, nothing answers a press); a taller host lengthens the design (dh = 100 + height / s: the list's window and
// the page's view grow, nothing else), a shorter one is usable down to REF_MIN_H design px of body (computed below).
//
// The least a body needs is COMPUTED, from the layout's own constants (reflayout::), so that a later layout change moves the floor: each
// body's design height is the offset of its foot line from the body's top, and the floor is the largest of them. The periodic table is
// the tallest: its last row ends at PT_Y + 8 rows + the f-block's gap + a tile, and its foot line stands under it. The list needs its
// header and chips (LIST_TOP) and three rows in its window; a page needs its view to hold its title and a row of fields. A part of a page
// taller than its view (a calculator's answer) is held to the view by its own rule (page_part_shown, painted clamped to the view).
namespace reflayout {
constexpr float BODY_TOP = 100.0f; // the design body's top, from the notebook's (the reference page's strip above it)
constexpr float PT_PITCH_X = 27.0f, PT_PITCH_Y = 43.0f, PT_W = 25.0f, PT_H = 40.0f, PT_F_GAP = 12.0f, PT_FOOT_ROOM = 24.0f; // the table's tiles; the foot line's room under the last row
constexpr float PT_Y_OFF = 196.0f; // the first row's top, from the notebook's
constexpr int PT_LAST_ROW = ptable::BLOCKS[std::size(ptable::BLOCKS) - 1].row + 2; // (the f-block's second row)
constexpr float COMP_ROW = 44.0f;
constexpr float LIST_TOP = 280.0f, LIST_FOOT = 38.0f; // the list's window: its top from the notebook's, and the foot under it (dh - LIST_TOP - LIST_FOOT)
constexpr float LIST_MIN_ROWS = 3.0f;
constexpr float PAGE_TOP = 142.0f, PAGE_FOOT = 36.0f, PAGE_MIN_VIEW = 160.0f; // the page's view
constexpr float table_body() { return PT_Y_OFF + static_cast<float>(PT_LAST_ROW) * PT_PITCH_Y + PT_F_GAP + PT_H + PT_FOOT_ROOM - BODY_TOP; }
constexpr float list_body() { return LIST_TOP + LIST_MIN_ROWS * COMP_ROW + LIST_FOOT - BODY_TOP; }
constexpr float page_body() { return PAGE_TOP + PAGE_MIN_VIEW + PAGE_FOOT - BODY_TOP; }
constexpr float most(float a, float b) { return a > b ? a : b; }
constexpr float least_body() { return most(table_body(), most(list_body(), page_body())); } // the design body's least height
} // namespace reflayout
constexpr float REF_DESIGN_W = NOTEBOOK.w, REF_MIN_S = 0.6f, REF_MIN_H = reflayout::least_body();
constexpr Rect REF_DESIGN{ NOTEBOOK.x, NOTEBOOK.y + 100, NOTEBOOK.w, NOTEBOOK.h - 100 };
struct RefMap {
	Rect host; // where the body is shown on the screen
	float s = 1.0f, ox = 0.0f, dh = NOTEBOOK.h; // its scale, its centring's offset, its design's height (the notebook's)
	bool notebook = false; // (Stage 1649) the notebook's own host, set by the notebook's own paint and press path alone: not a tab that stands where the notebook's body would
	bool usable = true; // large enough to show: s at least REF_MIN_S, its design body at least REF_MIN_H tall
	bool identity() const { return s == 1.0f && ox == 0.0f && host.x == REF_DESIGN.x && host.y == REF_DESIGN.y; }
	float fx(float x) const { return identity() ? x : host.x + ox + (x - REF_DESIGN.x) * s; }
	float fy(float y) const { return identity() ? y : host.y + (y - REF_DESIGN.y) * s; }
	float ux(float x) const { return identity() ? x : REF_DESIGN.x + (x - host.x - ox) / s; }
	float uy(float y) const { return identity() ? y : REF_DESIGN.y + (y - host.y) / s; }
	Rect to_host(const Rect &r) const { return identity() ? r : Rect{ fx(r.x), fy(r.y), r.w * s, r.h * s }; }
};
inline RefMap ref_map_of(const Rect &host, bool notebook = false) {
	RefMap m;
	m.host = host;
	m.notebook = notebook;
	m.s = host.w >= REF_DESIGN_W ? 1.0f : host.w / REF_DESIGN_W;
	m.ox = host.w > REF_DESIGN_W ? (host.w - REF_DESIGN_W) / 2.0f : 0.0f;
	m.dh = 100.0f + host.h / m.s;
	constexpr float SLACK = 1.0f - 1.0e-5f; // (a rectangle the API returns as the least is not refused by a rounding in the last bit of a float)
	m.usable = m.s >= REF_MIN_S * SLACK && host.h > 0.0f && host.h / m.s >= REF_MIN_H * SLACK;
	return m;
}
constexpr Comparison::Op OPS[] = { Comparison::Above, Comparison::Below, Comparison::AtLeast, Comparison::AtMost, Comparison::Reaches, Comparison::Between, Comparison::Outside };
constexpr const char *OP_KEYS[] = { "above", "below", "at_least", "at_most", "reaches", "between", "outside" };
constexpr const char *SIDES[] = { "on", "off", "change" };

inline bool is_part_kind(const std::string &kind) {
	PartKind k = PartKind::Timer;
	return part_kind_of(kind, k);
}

} // namespace

// (Stage 1698, GAME_SPEC §13) THE WORDS OF A REFUSAL, each setting stamped: the notice line tells what is set AFTER the
// last it read, so the same words set again are told again, and a face swapped in does not make an old reason new
// (a stamp only ever rises, and the line takes only a higher one). Every `message = ...` of the screen stamps; clearing does not.
struct ReasonWords : std::string {
	using std::string::string;
	ReasonWords() = default;
	uint64_t stamp = 0;
	ReasonWords &operator=(const std::string &words) {
		std::string::operator=(words);
		stamp = words.empty() ? stamp : ++latest();
		return *this;
	}
	ReasonWords &operator=(std::string &&words) {
		const bool any = !words.empty();
		std::string::operator=(std::move(words));
		stamp = any ? ++latest() : stamp;
		return *this;
	}
	ReasonWords &operator=(const char *words) { return *this = std::string(words); }
	static std::atomic<uint64_t> &latest() { // (atomic: the author's test and the recorder run a screen of their own on another thread)
		static std::atomic<uint64_t> n{0};
		return n;
	}
};

struct BarOpts { // (Stage 1832, onebars) what a caller asks of the one bar, a value of the call, not a member flag the callers set and reset
	bool hides_mL = false; // (Stage 1776) no mL of what is in the vessel: a secret bench keeps its volume; a caller may add its own reason (the pour's target)
	bool tagged = false; // (Stage 1798) the hover bar: every note, the volume held too, is a tag over the liquid
	bool faint = false; // all of it through FAINT_ALPHA x faint_level
};

struct Ui::Impl {
	// (Stage 1207, GAME_SPEC §13.7 "A model") every table set a model was read into, kept while the screen lives: a
	// lab's species table is its set's, and this is made before the lab and gone after it
	std::vector<std::shared_ptr<const chemdata::TableSet>> tables_kept;
	// (Stage 164, GAME_SPEC §13.1: the lab's steps on a thread of their own) The lab, reached from the screen's own
	// thread only once the thread that steps it is done with it: every use of it collects the frame's steps first
	// (Impl::collect). The stepping thread itself uses `held`, and so does what reads only the lab's tables, which
	// stand as they were opened whatever steps run.
	struct Held {
		std::unique_ptr<Lab> held;
		Impl *of = nullptr;
		Lab *operator->() const {
			of->collect();
			return held.get();
		}
		Lab &operator*() const {
			of->collect();
			return *held;
		}
		explicit operator bool() const { return held != nullptr; }
		Held &operator=(std::unique_ptr<Lab> next) {
			return place(std::move(next), "load");
		}
		// (Stage 186) the lab placed, and why ("load", "reset", "choose", "rollback"): a screen that records tells its
		// journal, and sets it on the lab placed
		Held &place(std::unique_ptr<Lab> next, const char *why) {
			if (of != nullptr) {
				of->collect();
			}
			held = std::move(next);
			if (of != nullptr && std::string_view(why) != "rollback") {
				of->procedure_kept.clear(); // (Stage 205: another lab's procedure begins; a resume's is its screen's work's)
				of->supports.clear(); // (Stage 547: what stands on another bench stands whole)
				of->lids.clear();
				of->bench_seen = false;
				of->landings.clear();
				of->instruments_at.clear();
				of->nearness.clear();
			}
			if (of != nullptr && of->journal && held) {
				const bool another = std::string_view(why) != "rollback";
				if (another && !of->left_screen.empty()) {
					// (Stage 243) the level left, as it ended: the replay library reads how it went (written where the
					// journal is flushed already: no run split)
					of->journal->screen(of->left_screen, std::string_view());
				}
				held->set_journal(of->journal.get());
				of->journal->opened(*held, why);
				if (another) {
					of->left_screen.clear();
					of->screen_due = true; // (the next frame: the level placed, once the screen has it)
				}
			}
			return *this;
		}
	} lab;
	// (Stage 186, GAME_SPEC §13.9) the journal a screen that records keeps (Ui::record; none: it does not), and the
	// screen's clock at its last checkpoint
	std::unique_ptr<Journal> journal;
	double checkpointed = 0.0;
	// (Stage 243, the replay library) the screen's work where its tutorial last moved (written as a level is left), and
	// a level placed whose screen's work the next frame writes
	std::string left_screen;
	int left_step = -1, left_state = -1;
	bool screen_due = false;
	// (Stage 205) the procedure before this journal began (a resume's, from its screen's work): the whole is it and the
	// journal's own
	std::vector<ProcedureEntry> procedure_kept;
	std::vector<ProcedureEntry> procedure() const {
		std::vector<ProcedureEntry> out = procedure_kept;
		if (journal) {
			const std::vector<ProcedureEntry> own = journal->procedure();
			out.insert(out.end(), own.begin(), own.end());
		}
		return out;
	}
	static constexpr double CHECKPOINT_SECONDS = 300.0;
	double checkpoint_seconds = CHECKPOINT_SECONDS; // (Stage 200: a test's, shorter)
	// (Stage 200, the journal's screen layer: ui_replay.cpp) an input and a frame told to the journal; whether no
	// gesture is in progress (a checkpoint waits for one); the frame's clock and debt, as JSON; and a replay's frame cut
	// short: the ticks it runs (-1: what it owes)
	void recorded(const char *kind, const std::vector<double> &values);
	void framed(double seconds, int64_t cut);
	bool quiet() const;
	json frame_debt() const;
	void set_frame_debt(const json &f);
	int64_t replay_cut = -1;
	bool replaying = false;
	std::unique_ptr<Lab> checkpoint_copy; // (a replaying screen's, at its last checkpoint)
	// (Stage 200) the closing question and its answer; the journals kept, the list's replays shown, the one asked; a
	// replay's bar (ui_replay.cpp)
	std::string keep_question, keep_answer;
	int32_t preparing_ready = 0, preparing_total = 0; // (Stage 197) the host's optical pass, compiling
	// (Stage 244, GPU_QUALITY.md §3.1) no optical pass on the host: each draw composes (the probes read) and paints the
	// bodies flat (ui_flat.cpp), as they were composed (at the view)
	bool flat = false;
	std::vector<OpticsBody> flat_bodies;
	uint64_t frames_made = 0, flat_composed = ~0ull; // (a host paints twice a frame, under and over: composed once)
	// (Stage 1759) the pictures the screen asked of the optics: one a frame that asks one, however many frames run between two
	// (a replay at 2x runs two to a picture); the scene's frame, over which a body's turns are counted in a row
	uint64_t optics_pictures = 0, optics_pictures_at = ~0ull;
	// (Stage 349, GAME_SPEC §12.3 "Seen while compiling") the host's passes over the bodies read by their own rays (a
	// rectangle's corners, beams and lean beams; and with groups), whether ready; where a rectangle's are not, the host's
	// pass leaves every rectangle to its screen's pass, where clear glass shows nothing: each body with a rectangle is
	// then painted flat over the pass's picture (rays_flat_count: those commands, over `above`)
	bool rays_ready = true, groups_ready = true;
	int32_t rays_flat_count = 0;
	std::vector<int32_t> flat_painted; // the last paint_flat's commands, a body (flat_bodies') each
	bool rays_unready() const;
	bool keep_release = false;
	std::vector<std::pair<std::string, std::string>> journals_listed;
	bool menu_replays = false;
	// (Stage 1180, GAME_SPEC §13.7 Puzzles) the list shows the puzzles, in the journey's order, not the experiments; its
	// button where the list's title was, with any puzzles
	bool menu_puzzles = false;
	// (Stage 1865) the list's tabs, one row along the panel's top, each MENU_TAB_H tall
	static constexpr float MENU_TAB_H = 44;
	static Rect menu_tab(float x, float w) { return Rect{ menu_rect().x + x, menu_rect().y, w, MENU_TAB_H }; }
	static Rect puzzles_button() { return menu_tab(0, 126); }
	static Rect list_button() { return menu_tab(127, 132); } // the experiments' own
	bool menu_list_on() const { return !menu_replays && !menu_settings && !menu_packs && !menu_models; } // one of the two lists, not a panel
	void menu_to_list(bool puzzles_too);
	void paint_menu_tabs();
	void look_b_from(size_t at, const Rect *only = nullptr); // what is painted from the command `at` on, its dark look's colours turned to look B's
	int next_puzzle() const; // the first in the journey's order not solved; -1 for none
	// (Stage 1435, §13.7 "In sequence") the puzzles in order: one opens once the one before it is solved (or the player was
	// let in so far: `reached`, chem_tool play's start); next and previous on the puzzle's card. Kept in chem-progress/1
	bool puzzles_in_order = false;
	std::string sequence_reached;
	int puzzle_beside(int k, int step) const; // the puzzle before (-1) or after (+1) k in the journey's order; -1 for none
	std::string puzzle_lock(int k) const; // "" where k is open, else "locked: solve <the one before> first"
	bool open_in_order(int k, std::string &why); // k opened, where it is open; else why not
	static Rect order_button() { return Rect{ menu_rect().x + menu_rect().w - 126, menu_rect().y + 66, 110, 38 }; }
	const SectionView *section_of(const std::string &id) const;
	// ---- (Stage 243, GAME_SPEC §13.14; ui_library.cpp) the replay library: each journal's summary and folder, the
	// rows (a level played in a journal a row) as sorted and filtered, the chapters of one, the page; the folders of
	// others' replays (kept in the settings)
	std::map<std::string, ReplaySummary> summaries;
	std::map<std::string, std::string> sources; // a journal's folder ("" the player's own)
	std::string library_sort = "when", library_filter;
	bool library_down = true, library_typing = false, replay_folder_asked = false;
	int library_page = 0;
	std::string library_chapters_of; // a row's chapters shown: its journal's name ("" none)
	int library_chapters_level = -1;
	int64_t replay_asked_frame = -1;
	std::vector<std::string> replay_folders;
	struct LibraryRow {
		std::string name; // its journal
		int level = -1; // its level in the summary (-1: none, the free lab)
		std::string when, player, title, standing, length, outcome, rules, source;
		double seconds = 0.0;
		int rank = 0; // its outcome's, to sort by
		int64_t frame = -1, end_frame = -1;
	};
	std::vector<LibraryRow> library_rows() const;
	std::vector<ReplayChapter> library_chapters() const;
	static constexpr int LIBRARY_ROWS = 14;
	static constexpr float LIBRARY_ROW = 52;
	static Rect library_row(int j) { return Rect{ menu_rect().x + 16, menu_rect().y + MENU_TOP + LIBRARY_ROW * static_cast<float>(j), menu_rect().w - 32, LIBRARY_ROW - 6 }; }
	Rect library_rect(const std::string &name) const;
	bool library_press(float x, float y);
	bool type_library(Ui::Key key, uint32_t codepoint);
	void paint_library();
	// ---- (Stage 249, GAME_SPEC §13.16; ui_compare.cpp) comparisons: two of the library's rows chosen, each read by its
	// replay (a budget a frame), shown side by side: the steps aligned, the notebooks' plots overlaid, the readings at
	// one moment (of the clock, or as a row of the steps begins)
	struct ComparePick {
		std::string name, title; // its journal; who played it, the level
		int level = -1;
	};
	std::optional<ComparePick> compare_first; // the row chosen first
	ComparePick compare_picks[2];
	std::string compare_asked; // for the host: the two journals to read ([[name, level], [name, level]])
	bool comparing = false; // the comparison shown in the library's place
	std::unique_ptr<RunReading> compare_runs[2];
	std::string compare_failed;
	std::vector<StepRow> compare_rows;
	std::vector<std::pair<std::string, Quantity>> compare_labels;
	size_t compare_x = 0, compare_y = 0; // the plot's axes: x 0 the clock, else a label (from 1); y a label
	int compare_step_row = -1; // the moment: as this row of the steps begins (-1: the clock's)
	double compare_clock = 1.0; // the clock's moment, a share of the longer run's
	bool compare_sliding = false;
	int compare_page = 0;
	struct CompareReading {
		std::string label, a, b;
	};
	std::vector<CompareReading> compare_readings; // at the moment, worked out where it moves
	std::string compare_when[2]; // each run's clock at the moment
	static constexpr int COMPARE_ROWS = 24;
	static constexpr float COMPARE_ROW = 28;
	static constexpr uint32_t RUN_A = 0xe0a040ff, RUN_B = 0x64a8f0ff;
	bool compare_ready() const;
	void compare_work(double seconds);
	void compare_moment();
	const RunReading::Moment *compare_at(int run) const;
	Rect compare_rect(const std::string &name) const;
	bool compare_press(float x, float y);
	void compare_slide(float x);
	void paint_compare();
	std::string compare_texts[2]; // (Stage 250) the journals compared, and what prepares a replay of them
	std::function<void(Ui &)> compare_prepare;
	// ---- (Stage 250, GAME_SPEC §13.17; ui_side.cpp) two replays side by side, over the comparison: their transport,
	// the frame around their screens
	std::unique_ptr<SideBySide> side_by;
	std::string side_failed;
	bool side_sliding = false;
	static constexpr float SIDE_TOP = 150, SIDE_SCALE = 0.5f;
	Rect side_rect(const std::string &name) const;
	bool side_pointer(float x, float y, bool down);
	void open_side();
	void paint_side();
	// ---- (Stage 238, GAME_SPEC §13.13; ui_settings.cpp) the settings: the player's preferences (chem-settings/1) and
	// this lab's rules, a panel of the experiments' list
	bool menu_settings = false, settings_naming = false, settings_changed = false;
	std::string settings_typed, player;
	bool pref_threaded = true, pref_governor = true;
	std::string pref_journals = "ask"; // ask, always, never
	bool pref_speak = false; // (Stage 262, §13.18) the game reads aloud where the keyboard's focus comes
	// (Stage 715, §13.22) the sound's volume and mute, and the mixer the frames' scenes go to
	double pref_volume = 0.5;
	bool pref_mute = false;
	sound::Mixer mixer;
	// (Stage 1079, §13.23) asleep: the minutes to it with no input (0: never), watched or not, the screen's time since
	// the last input, awake, dozing or asleep, the veil drawn over the screen (0 to 1), and a press that woke it held
	// until its button is let go
	double pref_sleep_min = 5.0;
	bool idle_watched = false;
	double idle_s = 0.0;
	enum class Sleep { Awake, Dozing, Asleep } sleep_state = Sleep::Awake;
	double sleep_veil = 0.0;
	bool woke_down = false;
	// (Stage 1124) when the window is minimised: "ask" (asleep, asked when it is shown again), "pause" (asleep), "run";
	// the question's card, its "don't ask again" box, the press that answered it; whether minimising put it to sleep
	std::string pref_minimised = "ask";
	bool window_out = false; // (Stage 1193) the host's window out of sight, as Ui::window last said
	bool mini_asking = false, mini_never = false, mini_release = false, mini_slept = false;
	static Rect mini_card() { return Rect{ 560, 380, 800, 270 }; }
	static Rect mini_button(bool yes) { return Rect{ mini_card().x + (yes ? 140.0f : 420.0f), mini_card().y + 120, 240, 50 }; }
	static Rect mini_box() { return Rect{ mini_card().x + 140, mini_card().y + 196, 30, 30 }; }
	bool mini_press(float x, float y, bool pressed);
	void paint_minimised();
	// (Stage 1653) the frame-time overlay: the ring of the host's frames, its corner, its file's place
	FrameLog frame_log;
	bool frame_log_on = false, frame_log_used = false;
	std::string frame_log_dir, frame_log_stamp, frame_log_said; // said: where the file went, or why not, for frame_log_said_s seconds more
	double frame_log_said_s = 0.0;
	int frame_log_saves = 0;
	uint64_t frame_log_saved_total = 0; // the frames recorded when the last file was written
	static Rect frame_log_card() { return Rect{ 1490, 910, 426, 164 }; }
	void paint_frame_log();
	std::string said_line() const;
	// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench") a declared mistake met: its card, the mistake named and its hint, and
	// "start again" (the bench fresh, as the clock's reset opens it) or "go on" (the card away, the bench as it is); the
	// spoils told (gone on from), the press that answered it
	std::set<std::string> spoils_told;
	bool spoil_release = false;
	static Rect spoil_card() { return Rect{ 560, 340, 800, 330 }; }
	static Rect spoil_button(bool again) { return Rect{ spoil_card().x + (again ? 140.0f : 420.0f), spoil_card().y + 250, 240, 50 }; }
	const Goal *spoil_shown() const;
	bool spoil_press(float x, float y, bool pressed);
	void paint_spoilt();
	void reset_bench(); // (the clock's reset, Stage 148; Stage 1209: a spoilt bench's fresh start)
	// (Stage 1240, §13.25) the text in runs Ui::show_text shows, as laid out; painted over everything but the focus
	struct ShownText {
		std::vector<typeset::Run> runs;
		float x = 0.0f, y = 0.0f, size = 18.0f, width = 0.0f;
		std::vector<typeset::Laid> laid;
	};
	ShownText shown_text;
	void paint_shown_text();
	// (Stage 1173, §13.29) laid runs painted: a Text command a run with text, a mark (the reaction arrow) a Line and a
	// Polygon; each colour's alpha times `fade` (0 to 1)
	void paint_laid(const std::vector<typeset::Laid> &laid, float fade = 1.0f, const atoms::Glow &glow = {});
	// (Stage 1846, §13.24) an equation's letters in the colours of the molecules their atoms came from: a sign's open panel's always,
	// a list's row's while the pointer is on it
	struct AtomGlow {
		float from = 0.0f; // its share when it last turned, at `since`
		double since = 0.0, began = 0.0;
		bool on = false, painted = false;
		float share(double now) const { return cards::share(from, on, since, now); }
	};
	std::map<std::string, AtomGlow> glows;
	void paint_run(const typeset::Run &run, const typeset::Placed &at, const atoms::Glow &glow);
	atoms::Glow glow_of(const std::string &name, bool on);
	void forget_glows();
	bool glows_moving() const;
	// a run's text drawn in its face (the Text command's w 1 + its face: 1 the regular, 2 the bold; the screen's own text 0)
	void text_in(float x, float y, const std::string &s, uint32_t color, float size, typeset::Face face);
	bool sleep_frame(double seconds);
	bool woken(bool pressed = false);
	void fall_asleep();
	void paint_sleep(DrawList &out) const;
	// (Stage 745) what the sound last saw of blows on glass: each vessel's landing under way (its start), each vessel shut
	// or open, how many of the lab's events it has heard
	mutable std::map<std::string, double> sound_landings;
	mutable std::map<std::string, bool> sound_shut;
	mutable std::map<std::string, std::pair<double, double>> sound_gas;
	mutable std::map<std::string, bool> sound_screwed; // (Stage 1011) a vessel shut by a cap the frame before (no pull heard)
	float sound_opening = 1.0f; // (Stage 978) the experiment's opening view's zoom: where the ears stand at ears_m // (Stage 959) each vessel's pressure (kPa) and gas (mL), the frame before
	mutable size_t sound_events = static_cast<size_t>(-1);
	mutable int64_t sound_ticks = -1, sound_mark = -1; // (Stage 1796) the lab's clock the frame before; its drops heard up to
	// (Stage 769) each burner as the sound last saw it: its flame showing, struck back, blown out, a match striking
	mutable std::map<std::string, std::array<bool, 4>> sound_burners;
	// (Stage 894) each cracked vessel as its crack is heard: the screen's clock it cracked at (below 0: this frame), its
	// ticks heard as it grows
	mutable std::map<std::string, std::pair<double, int>> sound_cracks;
	auto sound_scene() const -> sound::Scene;
	// (Stage 1820, AU2) what each body has lost since the last frame, for the sound's accounts: by the lab's own view of what
	// moved and what was given off (ui_sound_spent.cpp); each vessel's liquid and solid (g) the frame before
	void sound_spent(sound::Scene &out, const std::map<std::string, bool> &shut_before, const std::map<std::string, std::pair<double, double>> &gas_before) const;
	double crack_j(const ItemView &v) const; // what its glass lets go as it cracks (J)
	mutable std::map<std::string, double> sound_held_g;
	mutable int64_t sound_spent_ticks = -1;
	mutable std::map<std::string, bool> sound_striking, sound_broke;
	// (Stage 1893) where each thing was the frame before, by the lab (its place, its square, what it stands in; in the hand),
	// and those moved since whose way down the picture has not ended: the energy of it is theirs as they stop
	struct Whereabouts {
		std::string place, in;
		int col = 0, row = 0;
		bool in_hand = false;
		bool operator==(const Whereabouts &) const = default;
	};
	mutable std::map<std::string, Whereabouts> sound_where;
	mutable std::set<std::string> sound_moved;
	std::array<double, 3> sound_place(const ItemView &v) const; // (Stage 948)
	sound::Ears sound_ears() const;
	bool pref_gas_aid = false; // (Stage 706, §12.5 A mouth's gas) an aid: each gas a mouth sends tinted, a colour named as an aid
	static Rect settings_button() { return menu_tab(menu_rect().w - 110, 110); }
	nlohmann::json settings_json() const;
	bool rules_open() const; bool open_bench() const;
	void set_rule(const std::string &key);
	// (Stage 269, §13.19) a knob of the bench's set from the panel, as a rule is; what both leave the screen's bench and level
	void set_knob(const std::string &id);
	void set_preset(const std::string &id); // (Stage 271)
	// (Stage 270) the knobs' group the settings and the inspector show (knobs::GROUP_IDS), one at a time
	std::string knob_group = "heat";
	bool knob_shown(const knobs::Def &d) const { return knobs::group_of(d) == knob_group; }
	// (Stage 538) how far apart the inspector's rows of the group's knobs stand, its first at `y`: 38 px, or closer, so
	// that a long group ends on the screen
	float knob_pitch(float y) const {
		const std::vector<knobs::Def> &all = knobs::catalogue();
		const auto rows = std::count_if(all.begin(), all.end(), [&](const knobs::Def &d) { return knob_shown(d); });
		return rows > 1 ? std::clamp((1080.0f - 34.0f - y) / static_cast<float>(rows - 1), 33.0f, 38.0f) : 38.0f;
	}
	// (Stage 386, GAME_SPEC §7 "Instant and inert reactions", §13.13) each reaction's law, the bench's: from the kinetics'
	// tab ("settings:laws"), the list shown in place of its knobs (`knob_group` LAWS_TAB): a search typed, a page, a row
	// each, pressed in turn rated, instant, inert and its table's again (a fast equilibrium: instant, inert)
	static constexpr const char *LAWS_TAB = "laws";
	bool laws_typing = false;
	std::string laws_typed;
	int laws_page = 0;
	std::vector<LabView::LawView> laws_listed() const; // (those set first, then the rated, then the fast; the search's)
	size_t laws_per_page() const;
	float knobs_top() const; // (where the knobs' rows begin in the settings)
	void set_law(const std::string &id);
	// (Stage 360, GAME_SPEC §13.19) the knob rows' scope, the settings' and the inspector's: -1 the bench's, N the bench's
	// area N's (src/ui_areas.cpp); its areas on the bench, a faint outline each, hovered by their outline (its label, a
	// tint), tinted while their knobs are shown; the brush that makes one: a rectangle of squares pressed and let go (or
	// a corner pressed and let go in place, in hand, and the next press ends it: the keys' twin, D30)
	int knob_scope = -1;
	bool brushing = false, brush_down = false, brush_in_hand = false, brush_from_settings = false;
	int brush_col = -1, brush_row = -1;
	int hover_area = -1;
	const std::vector<LabView::AreaView> &areas_now() const;
	int scope_shown() const; // knob_scope where there is that area, else -1
	void start_brush();
	bool brush_pointer(float x, float y, bool pressed, bool released);
	bool brush_square(float x, float y, int &col, int &row) const;
	void make_area(int col0, int row0, int col1, int row1);
	void remove_area();
	Rect area_rect(int col, int row, int w, int h) const;
	std::string area_label(const LabView::AreaView &a) const;
	int area_edge_at(float x, float y) const;
	bool area_edited(int a) const;
	void paint_areas();
	// (Stage 360) a knob's or a preset's press where the scope is an area: the area's own, as the bench's is set
	void set_area_knob(const std::string &id);
	void set_area_preset(const std::string &id);
	void rules_taken(const LevelView &level);
	bool settings_press(float x, float y);
	bool type_settings(Ui::Key key, uint32_t codepoint);
	Rect settings_rect(const std::string &name) const;
	void paint_settings();
	std::string replay_asked;
	Ui::ReplayBar replay_bar;
	static Rect keep_card() { return Rect{ 560, 400, 800, 230 }; }
	static Rect keep_button(bool keep) { return Rect{ keep_card().x + (keep ? 140.0f : 420.0f), keep_card().y + 150, 240, 50 }; }
	static Rect replays_button() { return menu_tab(371, 136); }
	static Rect replay_strip() { return Rect{ 0, 1080 - 60, 1920, 60 }; }
	static Rect replay_control(const char *what);
	bool keep_press(float x, float y, bool down);
	bool replays_press(float x, float y);
	void paint_replays();
	void paint_keep();
	void paint_preparing(); // (Stage 197)
	void paint_flat(bool only_rays = false); // (Stage 244; Stage 349: only the bodies read by their own rays, over the pass)
	void paint_replay();
	static constexpr int64_t DIGEST_EVERY_TICKS = 15 * STEP_TICKS; // (a command's digest: a quarter of the lab's second at most)
	// What a frame asks of the stepping thread, and what came of it. A frame's steps are the lab's alone: what the
	// screen makes of them (an alarm's ring, its view, the tutorial's following) is done as they are collected, on
	// the screen's thread, at the next thing asked of the screen.
	struct Batch {
		int64_t owed = 0, longest = 1;
		bool still = false; // (Stage 527: a replay's frame of no steps, which owes none)
		bool check_all = false, guided = false;
		double budget_ms = 0.0, most_ms = 0.0, asked = 0.0, seconds = 0.0; // (most_ms: on the thread, while nobody waits)
		TutorialScreen screen; // (as the frame began: what a tutorial's checks read of the screen)
		std::string query, only; // (the view's cabinet: Impl::composed)
		int tab = 0;
		bool ok = true, stopped = false, first = true; // (first: the frame's first step, checked)
		std::string why, mid_why;
		int64_t done = 0, steps = 0;
		std::vector<std::pair<int64_t, std::string>> mids; // (Stage 1673) a turn's command, at the tick of its round
		size_t next_mid = 0;
		std::vector<std::vector<std::optional<double>>> samples; // what the tutorial tracks, a view each (Tutorial::sampled)
		// (Stage 512) the labs' views as the batch left them (the lab's, then its ideal lab's), taken on the stepping
		// thread: the screen takes each as its own where the lab is still as it was then (its stamp), and makes none
		struct Taken {
			uint64_t stamp = 0; // (0: none; no lab's)
			LabView view;
		} taken[2];
	} batch;
	bool threaded = false;
	double view_ms = 0.0; // (Stage 512; the stepping thread's) how long the last batch's views took after its steps
	double thread_most_ms = 0.0; // the steps' most on the thread while nobody waits for the lab (0: the budget alone)
	bool in_flight = false; // (the screen's thread's: a batch is with the stepping thread)
	int64_t views_made = 0; // the lab's views the screen's thread made itself (Ui::views_made)
	int64_t waits = 0; // collections that found a batch with the stepping thread (Ui::waits)
	// (Stage 586, GAME_SPEC §13.1 "A frame that finds the steps still running") A frame that finds the last batch still
	// with the thread, where nothing on the screen moves by itself, gives that batch its time and waits for none: the
	// batch's frame is one of both, as a host's slower frame would be (the same steps: D1). Asked by a host (Ui::set_unwaited).
	bool unwaited = false;
	double kept_s = 0.0; // the frames' time kept so, since the batch in flight was launched (seconds)
	// what the frames that kept their time gave the batch in flight: their ticks, and a frame's share of the thread each
	// (the thread goes straight on: waiting for the next frame to launch another, isopycnic's lab ran 27 % slower)
	std::atomic<int64_t> more_ticks{ 0 };
	std::atomic<int> more_frames{ 0 };
	void keep_frame(double seconds); // a frame's time given to the batch in flight
	int64_t kept_frames = 0; // how many frames kept theirs (Ui::frames_kept)
	static constexpr double KEPT_MOST_S = 0.25; // past it a frame waits: the lab's clock behind the screen's by no more
	bool batch_done(); // (the screen's thread's) whether the batch in flight has ended: asked, not waited for
	bool steps_held = false; // (Ui::hold_steps)
	bool at_rest() const; // nothing on the screen moves by itself this frame: no hand at work, no shake, the view still
	// While the screen is painted or its optical scene made (draw(), optics()) a batch collected is not finished: the
	// view those read stands until they are done, and what the screen makes of the steps is made at the next thing
	// asked of it. (Painting asks nothing of the lab but for the debug panel's lines, which wait for the steps.)
	int painting = 0;
	bool unfinished = false;
	struct Painting {
		Impl &of;
		explicit Painting(Impl &impl) : of(impl) { ++of.painting; }
		~Painting() { --of.painting; }
		Painting(const Painting &) = delete;
		Painting &operator=(const Painting &) = delete;
	};
	struct Stepper; // the thread, with a first thread's stack (ui.cpp)
	std::unique_ptr<Stepper> stepper;
	std::mutex gate;
	std::condition_variable woke;
	bool batch_pending = false, batch_finished = false, stepper_quit = false; // (under `gate`)
	std::atomic<bool> yield{ false }; // the screen wants its lab: the batch ends at its step
	// (Stage 527, GAME_SPEC §13.1) A command that runs the lab's time itself (the pour panel's: every step of the pour)
	// given to the stepping thread, frames drawn while it runs. What else is asked of the screen meanwhile that could
	// touch the lab is kept in its order and done once the command has ended: the same screen as if it had waited.
	struct Beside {
		bool on = false; // (a command is with the stepping thread, or ended there and not yet taken)
		nlohmann::json command;
		std::function<void(bool)> then; // what its press does once it is known whether the command was taken
		bool ok = false;
		std::string why;
		struct Later {
			std::function<void()> what; // (none: frames, as one of `seconds`)
			double seconds = 0.0;
		};
		std::deque<Later> later;
		Ui *ui = nullptr; // (whose frames those are)
		// the screen as the press found it, put back before what follows: the time it draws at (and `flows_found`, below),
		// and what is hidden while the command runs (the panel; the vessel in hand, drawn pouring)
		double clock = 0.0;
		int drag = -1;
		bool panel = false, carrying = false;
		// (Stage 557) the vessel goes to its pouring place before the command is given to the thread: until when (below
		// none: it is given), and that place
		double approach = -1.0;
		Rect over;
		bool seen = false; // (a view taken on the way)
		// on the way (under `gate`): the labs' views, the real one's and the ideal one's, made where a frame wants one
		std::optional<LabView> on_the_way[2];
		std::atomic<bool> wanted{ false };
	} alongside;
	// as act(), on the stepping thread where a host draws on meanwhile; `then` is called with what act() returns
	void act_beside(const nlohmann::json &command, std::function<void(bool)> then);
	void run_beside();
	void finish_beside();
	bool beside_running(); // (a command that has ended is finished by asking)
	bool kept_for_later(std::function<void()> what); // whether a command runs, `what` then kept until it has ended
	void frame_beside(Ui &ui, double seconds);
	bool acted(bool ok, const std::string &why); // what act() makes of a command's answer
	mutable std::pair<std::string, ItemDebug> debug_said; // (the debug panel's item as the lab last said it)
	void launch();
	void collect();
	void work();
	void step_batch();
	void finish_batch();
	// a frame's steps asked of the stepping thread (Ui::frame, threaded)
	void frame_threaded(int64_t owed_ticks, int64_t longest, double asked, double seconds);
	// the lab's view as the screen shows it: with the supplies the search leaves, in the cabinet (refresh())
	// (Stage 241) and the cabinet's tab: the supplies of its theme alone (lab/themes.hpp)
	static LabView composed(LabView lab_view, const std::string &query, const std::string &only, int tab = 0);
	Impl();
	~Impl();
	// (Stage 148, GAME_SPEC §13, A lab's tables) the lab's own species table and reactions (lab/tables.hpp): what the
	// screen and its study aids look up of a species or a reaction; read while the lab stands, never kept over a
	// change of lab
	// (Stage 362: the model's the lab runs on, what the study aids answer by)
	const chem::SpeciesTable &lab_table() const { return *lab.held->model_tables().species; } // (the tables stand while steps run: Stage 164)
	std::span<const chem::Reaction> lab_reactions() const { return lab.held->model_tables().reactions; }
	// (Stage 1546) the bench's text, with an identity of its own: each set takes the next number, so a bench set again
	// into the same buffer at the same length is another bench (the pages and tables kept by it are made again)
	struct BenchText : std::string {
		uint64_t rev = next();
		BenchText &operator=(std::string s) {
			std::string::operator=(std::move(s));
			rev = next();
			return *this;
		}
		BenchText &operator=(const char *s) { return *this = std::string(s); }
		static uint64_t next() {
			static std::atomic<uint64_t> n{ 0 }; // (Stage 1676: a screen on another thread counts on it too)
			return ++n;
		}
	};
	BenchText bench; // to open it again
	LabView view;
	DrawList list;
	OpticsScene scene;
	float phase_was = -1.0f; // (Stage 233) the phase the last frame drew at
	ReasonWords message;
	// (Stage 1663) the held-back line last put in `message`, so the same cap does not say it at every frame. Let go
	// as soon as the lab holds nothing back, which is what makes the telling once a SHAKE and not once a bench.
	std::string held_back_said;
	uint64_t person_said_seen = 0; // (Stage 1713) the lab's count of words about the person's gear that the notice line has told
	bool person_said_seen_set = false;
	uint64_t message_stamp_seen = 0; // (Stage 1698) the highest stamp of `message` the notice line has read: a higher one is a telling
	// and the line as the ROOM shows it (`message` alone is painted in the Details panel, which is shut: Watch's
	// finding, and every refusal's reason on main has it too). Its own words, kept while the alpha eases out.
	std::string held_back_shown, held_back_next; // (Stage 1698: a telling that came while another stood, waiting for it to ease out)
	float held_back_alpha = 0.0f;
	double held_back_for_s = 0.0; // (Stage 1663) how long it still stands at full strength, a time of its own
	// (The line is let go with its bench: begin() and author_open() clear the four above, as Stage 1663 found it must.)
	static constexpr double HELD_BACK_S = 3.0; // long enough for eight words, from the last telling
	void ease_held_back(double seconds);
	void paint_held_back();
	// (Stage 300, GAME_SPEC §13.20) a pair's toggle: the ideal lab drawn (where the lab has one); (Stage 301) what the lab
	// not shown last refused is its face's message (other_face), said when it is shown
	bool ideal_shown = false;
	// the lab drawn: the ideal lab where it is shown, else the lab
	const Lab &seen() const {
		const Lab &l = *lab;
		return ideal_shown && l.ideal() != nullptr ? *l.ideal() : l;
	}
	bool showing_ideal() const { return ideal_shown && lab && lab->ideal() != nullptr; }
	void show_ideal(bool on); // the toggle: the lab drawn, its refusal said
	static Rect shadow_rect(int k) { return Rect{ VIEWED.x + 6 + 90 * static_cast<float>(k), VIEWED.y + 6, 84, 28 }; } // "real", "ideal", (Stage 301) "both"
	void set_ideal(const std::string &preset); // (the settings' presets: the pair made, or ended where it is this one's)
	void paint_shadow();
	// (Stage 301, GAME_SPEC §13.20 Side by side) the pair's two labs at once: each half a face of this screen (its draw and
	// its optics this screen's, its face swapped in), at §13.17's places; this screen's own draw the frame around them
	bool pair_sides = false;
	static constexpr int MOD_KEYS = 32; // (Stage 1745) the press came from the keys (a journal gives replay_keys back, not kb_pressing, which goes with kb_focus; an older one has no such bit)
	static constexpr int MOD_SCREEN = 16; // (with Ui::Mod's) a point given is the screen's own, not the window's
	int pointer_half = -1; // the half the pointer was last over (-1: neither, or not side by side)
	float pointer_sx = -1.0f, pointer_sy = -1.0f; // where it is on the screen (before the view's): each half's ghost of it
	Impl *face_parent = nullptr; // a half's screen: the screen it is a face of, and which (0 the real lab, 1 the ideal lab)
	int face_k = 0;
	std::array<std::unique_ptr<Ui>, 2> face_ui;
	Ui *face_screen(int k);
	void show_sides(bool on);
	void show_as_made(); // (Stage 302) a pair as its bench's "shadow" says it opens
	const DrawList &draw_face(int k, bool flat_asked);
	const OpticsScene &optics_face(int k, bool flat_asked);
	void draw_lab(); // what draw() paints of the lab (Ui::draw: a screen not side by side, or a half's face)
	const DrawList &drawn_now(Ui &ui); // what the screen shows of its lab: side by side, the half last pointed at
	void paint_sides(); // the frame: the halves' names, where the two differ
	DrawList sides_list; // (the frame's: `list` is the faces')
	DrawList under_list; // (Stage 502) the room as compose() reads it: what is under the pass alone, at the view it was painted at
	void paint_ghost(); // the other half's pointer
	// a point of the window to a half's screen (true where it is a half's, or a drag goes on in one), and back
	bool window_to_half(float &x, float &y, int &k) const;
	static void half_to_window(int k, float &x, float &y);
	// (where they differ) the two labs' readings a resolution or more apart, the farthest first: its name, the real
	// lab's and the ideal lab's, as read; made again as either lab's view moves
	struct Apart {
		std::string name, real, ideal;
		double resolutions = 0.0;
	};
	std::vector<Apart> apart_rows;
	uint64_t apart_real = 0, apart_ideal = 0;
	const std::vector<Apart> &readings_apart();
	double speed = 1.0;
	bool paused = false;
	bool check_every_step = false;
	double owed = 0.0; // (Stage 117) the clock's ticks not yet run (below 0: a whole step's overrun), at `owed_speed`
	double owed_speed = 1.0;
	bool speed_drag = false; // (Stage 115) the speed's slider, held
	// the frame's budget for the lab's steps (Stage 36): 0, none
	double budget_ms = 0.0;
	std::function<double()> clock_ms = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
	double achieved = 0.0; // the clock's speed kept to, over the last frames
	double achieved_for = 1.0; // (Stage 1673) the pour's pace `achieved` was last kept to, to rescale it by when the speed changes
	double budget_used_ms = 0.0; // (Stage 1673) what the steps of a frame took of the budget (its test)
	// The spectral viewers (GAME_SPEC §13.1, Stage 42): whose probe is in hand (-1: none), and whether a click took
	// it (the next press lets it go) or a press holds it (its release does); each viewer's probe and the picture on
	// its screen; the scene the probes read (the pass's own, without their heads and cables), and when it was made
	int probing = -1;
	bool probe_in_hand = false;
	// the view of the room (Stage 42), and how what is painted now is placed: 0 the screen's own (the top bar, the
	// readout, the panels), 1 the room's paint (the wall, the grid: placed and sized by the view, as the room is),
	// 2 over the room (labels and highlights: placed by the view, drawn at their own size)
	View vw = view_whole(VIEW_ROOM);
	View composed_at = view_whole(VIEW_ROOM); // the view the scene was last made at
	// (Stage 1087) the drops in the air as compose() last placed them, in the room's pixels; the lab's seconds a frame
	// stands for (their smear), by the screen's frame, so that a frame composed twice keeps it
	std::vector<FallingDrop> falls;
	double fall_clock = -1.0, fall_exposure = 0.0;
	uint64_t fall_frame = ~0ull;
	// (Stage 1190, SM1) each drop in the air, by its vessel and the lab's second it left at: its age when the screen first
	// drew it falling, and the frame that last drew it
	std::map<std::string, std::pair<double, uint64_t>> fall_first;
	// (Stage 621) a study's truth while the view moves: the scene made at the view now (Ui::optics_now), the scene the
	// host carries left as it was
	bool compose_now = false;
	OpticsScene scene_now;
	double view_changed_ms = -1.0e30;
	// (Stage 280) the screen's own time: its frames' seconds summed (`clock`), not the machine's. What the view's rest
	// and the probes' scene are told by, so a play's frames are the same at every run, on any machine and under any
	// load; clock_ms stays the machine's, for what a frame's work costs (the steps' budget, the probes' rays)
	double screen_ms() const { return clock * 1000.0; }
	bool view_moving() const { return screen_ms() - view_changed_ms < Ui::VIEW_QUIET_MS; }
	void set_view(const View &v, bool keep_owed = false); // (Stage 1669: a view set by a hand drops what is owed)
	ViewOwed view_owed; // (Stage 1669) what the view still owes: a zoom out's pull onto the grid, the way to "fit"
	void view_owed_pay(); // paid by the screen's clock, a frame at a time
	// (Stage 290, the user's word) what is placed in the room (every item on the bench, on, under or in another, a
	// circuit's part; every tubing's path), the layout's rectangle round their bodies as drawn; none where nothing is
	std::optional<Rect> placed_bounds() const;
	// an experiment's first view: what is placed, fitted (FIT_MARGIN, no closer than FIT_MOST), or the bench's middle at
	// EMPTY_SCALE; Home's and Ctrl/Cmd+0's (Stage 1669: no wider than the level's grid shows; the top bar's "fit" is fit_view's)
	View default_view() const;
	// (Stage 1669, the user, play note 4, 2026-12-27: "fit should be closer") the top bar's "fit": what is placed, a twentieth of
	// its size more on every side (FIT_CLOSE), no closer than FIT_MOST, never wider than the level's bounds; the opening view when nothing is placed
	View fit_view() const;
	std::optional<Rect> fit_box() const; // (what a fit takes in: what is placed, and the squares a lesson's step asks the hand to reach)
	View opening_view() const; // (Stage 1669, the user, 2026-12-29) a puzzle's opening: the fit, in the room the screen's panels leave; Home's too
	// (Stage 1669, the user, play note 4, 2026-12-27) the level's bounds: the bench's grid with its front's BENCH_SHOWN px,
	// and what is placed past it; the farthest zoom out shows no more than this, whole
	ViewRoom view_limit() const;
	bool whole_room = false; // (Stage 1769) a play's "whole_room": no level bounds to the farthest view
	void reveal(const std::string &name); // (Stage 290: ui_a11y.cpp) the keys' focus brought into the view
	int item_shown_at(float x, float y) const { // (Stage 290) the item a press at the screen's point takes (item_at's: the layout's)
		to_layout(x, y);
		return item_at(x, y, -1, true);
	}
	int room_paint = 0;
	// (Stage 290, GAME_SPEC §13 The view of the room) the view's own part of the screen: (Stage 679) all of the room, the
	// panels opened over it the screen's, as they are at any view: a point of the room's layout within VIEWED is where the
	// view shows it, one beyond it (in a panel, or a shut panel's past the screen's edge) where it is laid out (the same
	// rectangle on the screen and in the layout: at 1x the view is the layout)
	static constexpr Rect VIEWED = ROOM;
	// (Stage 679, GAME_SPEC §13.1) the booknotes, small tabs on the screen's edges, each a panel's: the panel opens while the
	// pointer is over its booknote or over it, and shuts once the pointer has left both (a carried thing opens it alike); a
	// press on a booknote pins its panel open, or lets it go; the debug view keeps the details open
	enum class Drawer { None, Supplies, Storage, Details, Circuit, Menu, Tables }; // (a circuit opened: no booknote's, shown while it is open; Stage 779: the clock's menu; Stage 1712: the tables' tab, below the details')
	struct Side {
		Drawer hover = Drawer::None; // the panel the pointer opened
		Drawer pinned = Drawer::None; // the panel a press keeps open, while the pointer opens none on its side
		Drawer resting = Drawer::None; // (Stage 1326) the booknote the pointer rests on, its panel not yet open
		double rest_since = 0.0; // (notes_clock when it came there)
	};
	float note_px = -1.0f, note_py = -1.0f; // (Stage 1326) the pointer where booknotes_hover last saw it
	float kb_still_px = -2.0f, kb_still_py = -2.0f; // (Stage 1712) the pointer where the keys last moved the focus: resting there it opens no panel (a pointer parked on a handle took the ring)
	double notes_clock = 0.0; // (Stage 1326) the screen's seconds, every frame's (a frame kept for the lab's batch too)
	void booknotes_rest(double seconds); // (Stage 1326) with each frame: a booknote rested on BOOKNOTE_REST_S opens its panel
	Side left_notes, right_notes;
	bool held_in_menu = false; // (Stage 779) the pointer pressed in the clock's menu and still held: it stays open
	Rect menu_opened{}; // (Stage 779) the panel a choice in the clock's menu opened: the hand moved onto it shuts the menu
	static bool on_left(Drawer d) { return d == Drawer::Supplies || d == Drawer::Storage; }
	const Side &side_of(Drawer d) const { return on_left(d) ? left_notes : right_notes; }
	Side &side_of(Drawer d) { return on_left(d) ? left_notes : right_notes; }
	static std::vector<Drawer> booknotes(bool left); // a side's booknotes, top down
	bool drawer_shown(Drawer d) const;
	static float space_of(Drawer d); // how far past the screen its space is (PANEL_SPACE times 1, 2, 3, 4, 5)
	static Drawer drawer_in(float x); // the panel whose space a point of x is in; None: the screen's
	Rect panel_open(Drawer d) const; // where it is on the screen, open
	// (Stage 1326) as drawn: a booknote's panel slides in from its edge and back over PANEL_SLIDE_S (the hand's at once:
	// drawer_shown, panel_open, to_panel); drawn_share its share in, 0 shut to 1 open, stepped by booknotes_rest
	std::array<double, 7> drawn_share{};
	static bool slides(Drawer d) { return d == Drawer::Supplies || d == Drawer::Storage || d == Drawer::Tables; } // (the details open for a thing chosen, its readout: as before)
	bool drawn_shown(Drawer d) const; // any of it on the screen
	float drawn_shift(Drawer d) const; // from its own space onto the screen, as space_of, where it is drawn now
	Rect drawn_open(Drawer d) const; // panel_open where it is drawn now; none while shut
	// (Stage 1326, Screen's review) where a press goes: where it is drawn while it slides, where the hand has it once settled
	Rect hit_open(Drawer d) const;
	float hit_shift(Drawer d) const;
	bool sliding(Drawer d) const { return slides(d) && drawn_share[static_cast<size_t>(d)] > 0.0 && drawn_share[static_cast<size_t>(d)] < 1.0; }
	void panels_slide(double seconds); // (Stage 1326) each toward where the hand has it, by seconds (1e300: there)
	// a point of the screen within an open panel: moved into its space (true); a point of a panel's space: moved onto the
	// screen where the panel is open (true), left as it is where it is shut (false)
	bool to_panel(float &x, float &y, bool through_right = false) const;
	bool from_panel(float &x, float &y) const;
	static Rect booknote_rect(Drawer d);
	static const char *booknote_name(Drawer d); // "supplies", "storage", "details": its name is "booknote:" and it
	std::string booknote_label(Drawer d) const;
	void booknotes_hover(float x, float y); // with every point the pointer is at, on the screen
	bool booknote_press(float x, float y);
	static bool booknote_at(float x, float y);
	static bool on_booknote(float x, float y); // (Stage 1326) within a booknote's own rect: a panel sliding over it does not take it
	bool under_panel(float x, float y, bool held = true) const; // a point of the screen within an open panel, or on a booknote
	Drawer panel_over(float x, float y, bool held) const; // (Stage 1230) the open panel a point of the screen is within
	bool under_details_by_right(Drawer d) const; // (Stage 1191) the details the right button opened, not yet gone to
	bool at_right_press(float x, float y) const; // (Stage 1191) where the right button opened them, within a press's wobble
	bool right_holds(float x, float y) const; // (Stage 1191) the details the right button opened hold something at this point of the screen
	void paint_booknotes();
	void paint_clock_pill(); // (Stage 779) the clock's pill, the menu's booknote
	void paint_reagent(const Rect &box, uint32_t rgb, bool solid); // (Stage 779) a reagent's tile in Supplies
	// (Stage 779, the mockup; inbox q335 c) what is chosen, told on a card beside it, a leader line to it (its level, its
	// readings: told_of's), and a burner's gas and air as two knobs on a card of their own; the details' panel in full
	// stays behind its booknote and in the debug view
	void paint_focus_card();
	static constexpr size_t CARD_LINES = 8; // (Stage 779) the focus card's lines under its reading
	void paint_knob(float cx, float cy, double share, const std::string &name, bool lit);
	struct BurnerCard { // (Stage 779) where the burner card stands, and its knobs
		int burner = -1;
		bool left = false;
		Rect card;
		float gas_x = 0.0f, air_x = 0.0f, knob_y = 0.0f;
	};
	bool burner_card(int item, BurnerCard &out) const; // (the card of the burner `item` is, or stands under it)
	std::vector<int> hud_items() const;
	void hud_hover_follow(float sx, float sy, float x, float y); // (the pointer on the screen, and in the room's layout)
	float screen_px = 0.0f, screen_py = 0.0f; // (Stage 779) the pointer on the screen, unzoomed: where the cards are
	void paint_item_card(int i);
	int hud_hover = -1; // (Stage 779) the item the pointer is over, or over whose card it is: its card shown, in focus or not
	std::vector<std::pair<int, Rect>> hud_cards; // (the cards drawn last, by their item)
	// (Stage 1714) a card whose place beside its thing changes at once (the side it stands on, as a panel opens) slides to the new one (SM1); as the thing moves it keeps with it
	struct CardSlide {
		float rx = 0.0f, ry = 0.0f; // its place from its thing's corner, as last asked
		float dx = 0.0f, dy = 0.0f; // what it had still to go as its slide began
		double since = -1.0e9, last = -1.0e9;
	};
	mutable std::map<int, CardSlide> card_slides; // by item; a burner's card by -1 - its item
	Rect card_slid(int key, const Rect &of, Rect to) const;
	bool cards_sliding() const; // one drawn a moment ago is still on its way (at_rest)
	// (Stage 779, inbox request 587, the user: "details by level") the layer the pointer is over, in a vessel or on its card's
	// bar: its index in the vessel's layers (from the top, as the view's), -1 none; the card tells that layer's own
	int hud_layer_of = -1, hud_layer = -1;
	// (Stage 779, inbox request 673) what the pointer is with now, when that is not what the card shows: since when, and
	// the layer it points at there; it is shown once the pointer has stayed with it HOVER_SWITCH_S
	static constexpr int HUD_NONE = -2;
	static constexpr double HOVER_SWITCH_S = 0.2; // (Stage 1764: now only the grace on leaving a thing for nothing, so a card is reached across a gap)
	// (Stage 1764, the user 12-30: "outlines come and go quickly, but hover cards require some stability") a card shows once the pointer
	// has RESTED CARD_REST_S on one thing: the wait restarts when the thing changes or the pointer strays more than CARD_STRAY_PX
	// (screen pixels, at any zoom) from where it came to rest; the outline is not held to this (outline_over)
	static constexpr double CARD_REST_S = 0.5;
	static constexpr float CARD_STRAY_PX = 6.0f;
	float hud_rest_x = 0.0f, hud_rest_y = 0.0f; // where the pointer came to rest (the pending thing's wait)
	int outline_over = -1; // (Stage 1764) the thing the pointer is over NOW (or whose card it is on): the hover outline's, no wait
	int hud_pending = HUD_NONE, hud_pending_layer = -1;
	double hud_pending_since = 0.0;
	void hud_hover_settle();
	// (Stage 1773, S3) the second card: a bar's layers' column, rested on SLOT_REST_S, opens beside that slot a card of the layer's title and its
	// compounds, each a link to its page; it stays while the pointer is on it or on its way from the slot; a neighbour does not take the pointer from it
	static constexpr double SLOT_REST_S = 0.2;
	struct SlotCard {
		int item = -1, layer = -1;
		float slot_y = 0.0f; // the slot's centre on the screen
		Rect at; // where it was drawn last
		Rect way; // the hull of the slot's column and the card, a slot high: the pointer's way to it
		std::vector<std::pair<std::string, Rect>> rows; // the species each row links to, where drawn
		std::string words; // (the review) the title and which layer, as the tree tells the card
		std::vector<std::string> row_words; // each row's words, as drawn
		bool open = false;
	} slot_card;
	int slot_pend_item = -1, slot_pend_layer = -1;
	float slot_pend_y = 0.0f, slot_rest_x = 0.0f, slot_rest_y = 0.0f;
	double slot_pend_since = 0.0;
	void slot_card_follow(float x, float y);
	void slot_card_settle();
	bool slot_card_press(float x, float y);
	void paint_slot_card(int i, const Rect &first);
	std::vector<std::pair<std::string, std::string>> share_rows(const ItemView &v, const std::vector<SubstanceView> &in, bool mass_hidden, size_t most, size_t *counted = nullptr) const; // counted: how many parts there are in all
	// (Stage 1812) the parts card: a rest of CARD_REST_S on a vessel's title opens a list of every part of the whole, each with its share, largest first
	struct PartsCard {
		int item = -1; // the vessel whose title it is
		bool open = false;
		Rect at, way; // the card, and the hull of the title and the card (the pointer's way)
		std::vector<std::pair<std::string, Rect>> rows;
		std::vector<std::string> row_words;
		std::string words;
	} parts_card;
	std::vector<std::pair<int, Rect>> title_rects; // the titles painted this frame, by item
	int parts_pend = -1;
	double parts_pend_since = 0.0;
	float parts_rest_x = 0.0f, parts_rest_y = 0.0f;
	void parts_card_follow();
	bool parts_card_press(float x, float y);
	void paint_parts_card();
	int layer_at_ml(const ItemView &v, double ml) const; // (the layer at `ml` up its column, -1 over it or none)
	static double knob_share(float cx, float cy, float x, float y);
	static constexpr float KNOB_REACH = 46.0f, KNOB_RING = 36.0f; // (a knob's ring's radius, and how far out a press takes it)
	bool knob_press(float x, float y);
	void turn_knob(float x, float y);
	bool knob_turning = false; // (Stage 779) valve_drag's by its knob on the burner card: it follows the pointer about the knob
	// the draw list as the host is given it: the commands painted in an open panel's space moved onto the screen, a shut
	// one's left out (a line from the screen to one ends at its booknote); `list` stays as painted (the tree reads it)
	const DrawList &onto_screen(const DrawList &painted);
	DrawList shown_list;
	bool drawable_told = false; // (Stage 1778, §18 DL1) this screen has told of a polygon its host cannot draw
	// (Stage 1254, §13.26) names and their cards: each name painted (its hover run's box; `level` 0 a panel's text, in its
	// space, 1 a card's, on the screen), and the cards open or fading, a word's (level 0) and a nested one over it (1)
	struct NameSpot {
		std::string name;
		Rect box;
		int level = 0;
		Rect clear{}; // (Stage 1814) what its card leaves readable and opens under, where it has a width: a goal's row and its line
	};
	std::vector<NameSpot> name_spots; // painted this frame (level 0; the cards' own are laid from them)
	struct NameCard {
		std::string name; // "name:<species>", "element:<symbol>"
		Rect anchor; // its word on the screen
		Rect at; // the card on the screen
		int level = 0;
		bool open = true, pinned = false;
		float from = 0.0f; // its share when it last turned, at `since`
		double since = 0.0;
		Drawer drawer = Drawer::None; // the panel its word is in (level 0)
		bool entered = false; // (Stage 1367) a sign's: the pointer has been in its badge, its panel or the gap since it opened
		float share(double now) const { return cards::share(from, open, since, now); }
	};
	std::vector<NameCard> name_cards;
	std::string name_resting; // the name the pointer rests on, since
	double name_rest_since = 0.0;
	float name_px = -1.0e9f, name_py = -1.0e9f; // the pointer on the screen
	std::vector<std::string> tutor_plain; // the card's lines painted as runs, in words as `wrapped` gives them (the tree's rows)
	static constexpr float NAME_CARD_W = 300.0f, ELEMENT_CARD_W = 250.0f, CARD_GAP = 12.0f, CARD_PAD = 14.0f;
	void paint_lesson(const std::string &marked, const std::string &plain, size_t chars, float x, float &y, float width, uint32_t color, float size, float gap);
	struct PageKept; // (laid below)
	struct CardLaid { // a card's content where it is drawn: each run, its picture's box, its height
		std::vector<typeset::Laid> runs;
		Rect picture;
		float h = 0.0f;
		const structures::Picture *structure = nullptr; // (Stage 1423) its structure, drawn in `picture`; none: its formula there
		const PageKept *head = nullptr; // (Stage 1699) a compound's card: the head laid at (head_at), drawn by paint_page_part; else null
		Rect head_at;
	};
	// (Stage 1423, §13.26) a structure picture drawn in `box`, centred, its bonds structures::bond_px long, faded by `a`
	void paint_structure(const structures::Picture &p, const Rect &box, float a);
	// (Stage 1423) the structure a card shows: its species' picture where its bonds are MIN_CARD_BOND_PX or more in the
	// card's box (a big dye's is its page's)
	static const structures::Picture *card_structure(const cards::Content &c);
	// (Stage 1423) the open card of a substance's name that shows its structure ("card:structure:<species>"), or none
	const NameCard *card_of_structure(std::string_view species) const;
	CardLaid card_laid(const cards::Content &c, float x, float y, float w) const;
	std::vector<NameSpot> names_shown() const; // every name on the screen now: a panel's (where it is open), an open card's
	void names_pointer(float x, float y); // the pointer on the screen
	bool word_behind(const NameSpot &s, float x, float y) const; // a word of the tables' panel under something painted in front of it
	void names_follow(); // with each frame: a rest opens, leaving shuts, a word gone shuts
	bool names_press(float x, float y, bool may_take); // a press on the screen: on a name or a card, pinned (taken); else unpinned
	bool names_unpin(); // (Esc) false where none was pinned
	bool names_moving() const; // a rest on a name counting to its card, or a card fading: the screen's clock is wanted each frame
	bool card_covers(float x, float y) const; // a point of the screen under an open card (one fading out covers nothing)
	bool badge_covers(float x, float y) const; // (Stage 1525) a point of the screen a reaction sign's badge takes a press at
	// the nearest part of a name's area (`area`, the layout's; x, y its point on the screen, moved there) that `covered`
	// leaves seen and name_at names; false for none
	bool part_seen(std::string_view what, const Rect &area, float &x, float &y, const std::function<bool(float, float)> &covered) const;
	static Rect hover_box(const typeset::Run &r, const typeset::Placed &p);
	bool name_holds(Drawer d, float x, float y) const; // a card of a word in `d` holds the pointer there (its panel stays open)
	bool name_card_at(float x, float y, std::string &name) const; // a point of the screen on a card: its name, or a name in it
	void open_card(const NameSpot &word);
	void paint_name_cards();
	// what a card says: a name's or an element's (cards::content_of), or (Stage 1367) a reaction sign's panel
	bool card_content(std::string_view name, cards::Content &out) const;
	// ---- (Stage 1367, GAME_SPEC §13.24) reaction signs (ui_signs.cpp): each running net process of a vessel on the bench a
	// badge beside its top-right corner, in the screen's pixels at every zoom, a row of SHOWN_MOST and a "+n"; faded in and
	// out over signs::FADE_S as it starts or stops running, over HAND_FADE_S as its vessel is carried or leaves the view.
	// Its slot is kept while it is lit or fading: a badge never moves along its row. Its panel is a card (level 0)
	struct SignBadge {
		std::string name, vessel, key; // name "sign:<vessel>:<slot>"; key signs::key_of
		int slot = 0;
		ReactionSign sign; // as last made (a sign stopped keeps its last words while it fades)
		signs::Named named; // (Stage 1867) what it is called now
		bool lit = false; // running now
		bool up = false; // its vessel on the bench, not carried, in the view, its badge under no panel
		float lit_share = 0.0f, hand_share = 0.0f;
		Rect box, vessel_at; // its badge and its vessel, on the screen
		float share() const { return lit_share * hand_share; }
		bool takes() const { return lit && up && slot < signs::SHOWN_MOST && share() > 0.0f; } // the pointer's and the tree's
	};
	struct SignMore { // a vessel's "+n": its signs lit past the row's
		std::string vessel;
		int n = 0;
		Rect box;
		float share = 0.0f;
	};
	std::vector<SignBadge> sign_badges;
	std::vector<SignMore> sign_more;
	double signs_at = -1.0; // the screen's clock as they were last followed (under nought: never)
	const Lab *signs_of = nullptr; // the lab they were followed for
	void follow_signs(); // with each frame: each vessel's signs to its badges, their places and their fades
	void paint_signs();
	const SignBadge *sign_badge(std::string_view name) const; // a badge by its name; none
	bool signs_moving() const; // a badge fading: the screen's clock wanted each frame
	Rect sign_card_place(const SignBadge &b, float w, float h) const; // its panel: over its badge, else beside its row, else under; never over its vessel
	// ---- (Stage 1277, §13.27) the compendium: what the player has met, kept with progress, and the reference's list of it
	compendium::Memory memory;
	uint64_t memory_stamp = 0; // moved whenever the memory, the search or a filter changes (the list's rows are kept by it)
	void meet(std::string_view species); // a species met, its elements not (a look is a card's)
	void meet_frame(); // each frame: what a vessel the player handles holds on the bench, met; the elements' table seen
	void meet_card(const std::string &name); // a card opened (read): its substance met, its elements looked at
	// ---- (Stage 1649, GAME_SPEC §13.27-§13.33, docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md) the body in a rectangle: the notebook's reference page
	// (notebook_open, the reference tab, its "compounds" or "elements" entry) is one host, a rectangle the screen gives (Screen's right-edge tab:
	// set_reference_tab) another; both show the ONE state (reference's page_open and trail, comp_table, comp_query, the scrolls). The body is
	// painted by paint_reference_body(host), pressed by press_reference_body(host, x, y); each works in the notebook's coordinates under a RefScope
	bool nb_body() const { return notebook_open && notebook_tab == 2 && reference_page == 1; } // (the notebook shows the compendium's body)
	Rect ref_tab_rect; // the tab's body rectangle on the screen, where the screen last put it
	bool ref_tab_open = false;
	bool tab_live() const { return ref_tab_open && ref_map_of(ref_tab_rect).usable; } // (the tab shows the body now)
	bool tab_covers(float x, float y) const { return tab_live() && tab_rect().has(x, y) && !(tables_hosting && !drawer_shown(Drawer::Tables)); } // (the tab is drawn over the room there: one cover for the room, its knobs and the tree)
	mutable const RefMap *ref_cur = nullptr; // the host a RefScope is working in (null: the default's: the notebook's, or the tab's where it alone shows)
	bool body_hosted() const { return nb_body() || paint_page_one || (tab_live() && (!tables_hosting || reference_page == 1)); } // (the notebook's own reference page, or the tab the screen gave and opened: set_reference_tab)
	std::vector<RefMap> ref_hosts() const; // the hosts showing the body now, the notebook's first
	const RefMap *ref_host_at(float x, float y, RefMap &out) const; // the host showing the body at a point of the screen, in `out`
	struct RefScope { // (works in a host's coordinates while it lives; nests)
		const Impl &m;
		const RefMap *was;
		RefScope(const Impl &impl, const RefMap *host) : m(impl), was(impl.ref_cur) { impl.ref_cur = host; }
		~RefScope() { m.ref_cur = was; }
		RefScope(const RefScope &) = delete;
		RefScope &operator=(const RefScope &) = delete;
	};
	void paint_ref_body(); // the compendium's body in the notebook's coordinates: a page, else the list or the table
	void paint_reference_body(const Rect &host, int page = 1); // ... in `host` (to the draw list), its names laid there
	bool press_reference_body(const Rect &host, float x, float y); // a press at a point of the screen: the body's own presses; true where it fell on `host`
	bool body_locate(std::string_view what, Rect &r) const; // "compendium:...", "ptable:...", "page:..." in the notebook's coordinates, while the body is shown
	bool ref_tab_press(float x, float y); // the tab's, in the order of the screen's presses
	void paint_reference_tab(); // where the screen paints it
	// ---- (Stage 1712, GAME_SPEC §13.1) the tables' tab: a booknote on the right edge below the details', its panel (screen coordinates:
	// space 0) the compendium, the periodic table and the reference tables, each a button with its words on it; the body below is the
	// Stage 1649 reference body in a rectangle (ref_tab_rect is the panel's, followed each frame by tables_sync)
	bool tables_hosting = false;
	bool paint_page_one = false; // (Stage 1712: the compendium's body painted going out, the panel on another page: it is still the one hosted, as it was drawn, so its page fades and no list is drawn in its place)
	// (Stage 1712) the panel's own row has the "elements" and "compounds" buttons: its host has neither the list's "periodic table" door button nor the table's "compounds" way back
	bool doors_dropped() const { return tables_hosting && (ref_cur != nullptr ? !ref_cur->notebook : !nb_body()); } // ref_tab_rect and ref_tab_open are the tables' panel's now
	void tables_sync(); // the body's rectangle follows the panel as it is drawn; shut with it
	Rect tables_body() const; // the body's rectangle in the panel as drawn
	bool tables_rect(std::string_view name, Rect &r) const; // "tables:<word>": a button of the panel as drawn, the pages this bench gives
	std::vector<std::pair<std::string, bool>> escape_takers(); // what takes Escape before the panel, innermost first, and whether it is open
	bool tables_escape();
	void right_event(right_panel::Event e); // (Stage 1712) the one writer of the tables' pin and the notices' flag
	bool on_tables(float x, float y) const; // (Stage 1714) a point of the screen on the open tables' panel: what lies under it is not under the pointer
	float card_room(float edge) const; // (Stage 1714) how far right a thing's card may reach: `edge`, or the tables' open panel
	bool over_tables(float x, float y) const; // something pressable painted in front of the panel lies there: its press, not the panel's
	void leave_fields(); // the fields typed into, let go by a press on the panel
	Rect tab_rect() const { return tables_hosting ? drawn_open(Drawer::Tables) : ref_tab_rect; } // what the tab covers: all of the tables' panel, its head too
	bool tables_press(float x, float y); // a button, or anything else of the open panel (taken: nothing of it falls through)
	void paint_tables_panel();
	void paint_tables_pages(); // the panel's reactions and reference tables, each faded in as the notebook's are (SM1)
	void paint_reactions(); // the reactions page, in the notebook's design (the notebook's and the panel's)
	void open_tables(int page); // (Stage 1712) the tables' panel opened and pinned, at a page: where every press that opens a page lands
	bool in_notebook_host() const { return ref_cur != nullptr ? ref_cur->notebook : nb_body(); } // (the host in hand is the notebook's: where the base's places are kept as they were)
	bool ref_has_strip() const { return ref_cur != nullptr ? ref_cur->notebook : (nb_body() || !tab_live()); } // (the notebook's reference strip chooses the list or the table; a host without it has its own switch)
	static Rect pt_back_rect(); // the table's "compounds" button, where the list has its "periodic table"
	Rect ref_panel_at(float x, float y) const; // the panel (the notebook's, the tab's) the body is shown in at a point; empty where none
	std::string comp_query;
	bool comp_focus = false; // the search field typed into
	int comp_filter = 0; // compendium::STATE_FILTERS' (Stage 1581)
	std::string comp_label; // a label chip chosen; "" none
	float comp_from = 0.0f, comp_to = 0.0f; // the list's scroll, px: shown from `from` toward `to` since `comp_since` (SM1)
	double comp_since = 0.0;
	static constexpr float COMP_ROW = reflayout::COMP_ROW, COMP_HEAD = 26.0f, COMP_FADE_PX = 14.0f;
	// (Stage 1649) the body's design height of the host in hand (ref_cur), the notebook's where none is: the list's window, the page's
	// view and the foot stand on it (the notebook's 1010: COMP_LIST 692 tall, PAGE_VIEW NOTEBOOK.h - 178)
	float ref_dh() const;
	float ref_ux(float x) const { return ref_cur != nullptr ? ref_cur->ux(x) : x; } // a point of the screen in the host's design (the notebook's: itself)
	float ref_uy(float y) const { return ref_cur != nullptr ? ref_cur->uy(y) : y; }
	Rect ref_to_screen(const Rect &r) const { return ref_cur != nullptr ? ref_cur->to_host(r) : r; } // a box of the host's design on the screen (Stage 1649: a name's spot, a card's word)
	Rect comp_list() const {
		const float top = doors_dropped() ? panel_list_top() : reflayout::LIST_TOP; // (Stage 1712: the panel's list starts under the chips it has)
		return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + top, NOTEBOOK.w - 40, ref_dh() - top - reflayout::LIST_FOOT };
	}
	// (Stage 1712) the list's top in the panel host: the notebook leaves room for two rows of label chips (LIST_TOP 280); the panel's list starts
	// 12 px under the rows there are, eased (SM1) when a row comes or goes
	float panel_list_top() const;
	mutable float ptop_from = -1.0f, ptop_to = -1.0f;
	mutable double ptop_since = 0.0;
	static Rect comp_search(); // (Stage 1411; Stage 1487: the views' switch retired, the field the full width)
	bool compendium_shown() const { return comp_views_shown() && !comp_table; } // (the list: no page over it, Stage 1295; the tab's choice, Stage 1411)
	struct CompEntry { // a line of the list: a letter's head or a row, at `y` from the list's top
		bool head = false;
		size_t row = 0; // (a row's) its index in comp_rows()
		char letter = '#';
		float y = 0.0f, h = 0.0f;
	};
	struct CompKept {
		uint64_t stamp = ~0ull, serial = 0;
		bool door = true; // (mend) the periodic table's door when it was made: the hint names it
		std::vector<compendium::Row> rows;
		std::vector<CompEntry> entries;
		std::vector<std::string> labels; // the labels any met substance has, in the rules' order: their chips
		size_t met = 0; // the compounds met (ions not counted, whatever the chip: the title's number)
		std::string empty_hint; // (and under it, where what matches is an element or an ion: where it is)
		std::string empty_line; // what an empty list says (Stage 1581, review): of compounds, and where the met elements and ions are
		float height = 0.0f;
	};
	mutable CompKept comp_kept;
	const CompKept &comp() const; // the list as it stands (kept by memory_stamp and the table)
	std::vector<std::pair<std::string, Rect>> comp_chips() const; // "compendium:filter:<chip>", "compendium:label:<label>" (a label chip where it is shown now: eased from where it stood, Stage 1613)
	// (Stage 1613, SM1) the label chips ease by key as the rows do: each keeps its place and strength when the rows last changed (comp_chip_prev, the ones
	// still leaving included), a new one fades in, a leaving one out, the others glide
	struct CompChip {
		Rect r;
		float a = 1.0f;
	};
	std::map<std::string, CompChip> comp_chip_prev;
	static std::vector<std::pair<std::string, Rect>> comp_label_layout(const std::vector<std::string> &labels); // where each label chip lies (the target)
	std::vector<std::string> comp_label_keys(const std::set<std::string> &met) const; // the label chips the substances MET give, ions counted, the held label always
	float comp_chip_alpha(const std::string &name) const; // a label chip's strength now
	float comp_scroll() const; // the scroll shown now
	float comp_most() const { return std::max(0.0f, comp().height - comp_list().h); }
	void comp_scroll_by(float by);
	void comp_changed(bool to_top = true); // the rows changed (a search, a chip: back to the top; a species met: TO_TOP false, the scroll kept)
	Rect comp_entry_rect(const CompEntry &e) const; // where it is drawn now
	float comp_shown(const Rect &r) const; // how much of it shows: 1 within the list, fading to 0 COMP_FADE_PX past its edge
	bool comp_row_rect(std::string_view species, Rect &r) const; // a row all within the list: where; false otherwise
	static Rect comp_open_rect(const Rect &row) { return Rect{ row.x + row.w - 28.0f, row.y, 28.0f, row.h }; } // (Stage 1295) its "›"
	bool comp_press(float x, float y);
	bool type_compendium(Ui::Key key, uint32_t codepoint);
	void paint_compendium();
	// ---- (Stage 1581, §13.27, docs/TDD_1581_COMPENDIUM_COMPOUNDS.md) the compounds view: the list over substances; the state at 25 C a facet
	// (comp_filter indexes compendium::STATE_FILTERS), ions a chip ("compendium:filter:ions", off), the periodic table a button
	// atop the list ("compendium:ptable": the table, eased as the reference's "elements" entry eases it); a change of rows
	// (a search, a chip) is a crossfade of the list that was into the list that is (SM1: nothing changes at once)
	bool comp_ions = false;
	CompKept comp_prev; // the list as it stood when its rows last changed, painted fading out while the new one fades in
	std::map<std::string, float> comp_prev_y; // each entry of the list that was (a row's species, a letter's "#L"): its top on the screen then
	std::map<std::string, float> comp_prev_a; // (SM1, review) and the alpha it was shown at then (a half-faded row eases on from there)
	// (SM1, mend) the empty list's lines, each by its own words: what the list that was showed (its message, slot 0, and hint, slot 1), at the alpha
	// each had when the rows last changed. A line the list now says too eases on from that alpha, one it no longer says eases out from it, a new one in from 0
	struct CompLine {
		std::string text;
		int slot = 0;
		float a0 = 0.0f;
	};
	std::vector<CompLine> comp_lines;
	double comp_swap_since = -1.0e9;
	float comp_swap_t() const; // the new list's share shown now (1 when no change is easing)
	static Rect comp_ptable_rect(); // the "periodic table" button, atop the list, right of its title
	void paint_comp_entry(const CompKept &k, const CompEntry &e, const Rect &r, float a, bool spots); // one entry of a list, at R, its alpha A
	static std::string comp_key(const CompKept &k, const CompEntry &e); // a row's species, a letter's head "#L": what an easing list matches
	static const char *page_word(int page) { return page == 1 ? "compounds" : PAGES[page]; } // the strip's word (the id of the compendium's tab stays "compendium")
	// ---- (Stage 1411, §13.33) the periodic table: the compendium's other view, chosen by the reference's entries (Stage 1487: no switch)
	bool comp_table = false; // the entry's choice: "elements" the table, "compendium" the list
	float comp_view_from = 0.0f; // the table's share shown (0 the list, 1 the table) at comp_view_since, eased toward comp_table (SM1)
	double comp_view_since = -1.0e9;
	bool comp_views_shown() const { return body_hosted() && page_open.empty(); } // (the list or the table: no page over them)
	bool ptable_door() const { return ref_given(0); } // (review) the doors to the periodic table (its button, an element's slot link, an element's label chip) are the strip's "elements" entry's: not given in a puzzle
	bool ptable_shown() const { return comp_views_shown() && comp_table; }
	float comp_view_share() const; // the table's share shown now
	// (Stage 1487) the list or the table chosen, by the reference's "compendium" and "elements" entries: eased
	// from where it is (SM1) where GENTLY, else at once (from another page, as the reference's pages swap)
	void comp_choose(bool table, bool gently);
	// (Stage 1487) the reference's entry K chosen: "elements" while the compendium shows the table, "compendium" the list
	// (Stage 1873) a reaction's page is under "reactions"; in a puzzle, which has no such button, none is lit: back is to the reactions met
	// A page open is "reaction:<id>@<row>", the log's row it is of (its equation, the way it ran, its heat); its name to a reader "page:reaction:<id>"
	static std::string reaction_of(std::string_view page) { return std::string(page.substr(9, page.find('@') == std::string_view::npos ? std::string_view::npos : page.find('@') - 9)); }
	const LoggedReaction *row_of(std::string_view page) const; // none: no such row, or one a secret bench keeps
	std::string reaction_title(std::string_view page) const; // its name as it may be said, the way its row ran
	void open_row(size_t n); // the page of the log's row N
	std::string page_name() const { return "page:" + page_open.substr(0, page_open.find('@')); }
	// the reactions met, atop the "reactions" page: where a reaction's page goes back to. In a puzzle, which gives no such page, that list alone
	mutable bool reactions_back = false; // (come back to in a puzzle, until the bench changes)
	bool ref_had(int k) const { return ref_given(k) || (k == 2 && reactions_back); }
	std::vector<size_t> reactions_met() const; // the log's rows that have a page, newest first
	float reactions_top() const; // the height of the list and its two headings (nought: none met)
	float reactions_scroll() const;
	bool met_rect(size_t n, Rect &r) const; // the log's row N there, all of it in the window
	bool reactions_shown() const;
	bool reactions_press(float x, float y);
	bool reaction_page_open() const { return reference_page == 1 && page_open.starts_with("reaction:"); }
	bool ref_chosen(int k) const { return k == MIXTURES_PAGE ? reference_page == k || mixture_page_open() : k <= 1 ? reference_page == 1 && !mixture_page_open() && !reaction_page_open() && comp_table == (k == 0) : reference_page == k || (k == 2 && reaction_page_open()); }
	void paint_comp_views(); // the list and the table, the one going faded out as the other fades in
	void fade_commands(size_t first, float share); // the draw list's commands from `first` on, their alpha times `share`
	std::map<int, double> pt_open_since; // a slot first drawn open while new: when (its fade from its "?")
	std::map<int, double> pt_dot_since; // a slot's "new" dot seen: when (its fade out)
	int pt_rest_z = 0; // the slot the pointer (or the keys' focus) rests on, since pt_rest_since; 0 none
	double pt_rest_since = 0.0;
	static constexpr float PT_PITCH_X = reflayout::PT_PITCH_X, PT_PITCH_Y = reflayout::PT_PITCH_Y, PT_W = reflayout::PT_W, PT_H = reflayout::PT_H, PT_F_GAP = reflayout::PT_F_GAP;
	static constexpr float PT_X = NOTEBOOK.x + 23, PT_Y = NOTEBOOK.y + reflayout::PT_Y_OFF;
	static Rect pt_cell(int column, int row); // a place of the table on the screen (column 1 to 18, row 0 to 8)
	std::vector<ptable::Slot> pt_slots() const; // the 118, as the memory and the sources have them
	int pt_at(float x, float y) const; // the slot at a point of the design while the table is shown; 0 none
	int pt_at_screen(float x, float y) const; // (Stage 1649) the slot at a point of the screen, in whichever host shows the table there; 0 none
	float pt_share(const ptable::Slot &s) const; // its element's share shown (0 its "?"; to 1 as it fades open)
	float pt_dot(const ptable::Slot &s) const; // its "new" dot's share
	void pt_frame(); // each frame: a slot rested on (REST_S) is seen, its dot fading out
	void pt_open(int z); // its element's page (an open slot's): seen
	bool pt_press(float x, float y);
	bool pt_locate(std::string_view what, Rect &r) const; // "ptable:<z>", "ptable:lanthanides", "ptable:actinides"
	void pt_said(std::string_view name, std::string &label, std::string &value) const; // the tree's words for one
	void paint_ptable();
	// ---- (Stage 1295, §13.28) a page of the compendium, in the list's place: a substance's or an element's
	std::string page_open; // "" the list; else "<species>", "element:<symbol>" or (Stage 1730) "mixture:<id>"
	// ---- (Stage 1730, §13.27, §18 CV3) the named mixtures met: a page of the tables' panel, a row each (src/ui_mixtures.cpp)
	// a page of the mixtures' view: a mixture's, or one a person came to from one (a component's), however far: the view's button stays the chosen one, as back leads there
	bool from_mixture() const { return !page_open.empty() && (page_trail.empty() ? page_open : page_trail.front().page).starts_with("mixture:"); } // (the page open, shown or kept behind another of the panel's)
	bool mixture_page_open() const { return reference_page == 1 && from_mixture(); }
	bool page_leaving = false; // the page open goes as the mixtures' list comes: painted until its fade ends, then shut (ref_settle; SM1)
	bool mixtures_shown() const; // the list, wholly the page shown
	const std::vector<std::string> &mixture_rows() const; // the ids listed, in the order drawn: the file's as the list opens, one met while it is open after them (SM1: no row moves)
	mutable std::vector<std::string> mix_rows;
	mutable std::map<std::string, double> mix_since; // when each came into the list while it was open (its fade in); before all, where it stood there as it opened
	mutable double mix_last = -1.0e9; // when the list was last drawn
	static Rect mixture_row(size_t k);
	bool mixtures_locate(std::string_view what, Rect &r) const; // "mixtures:<id>"
	bool mixtures_press(float x, float y); // in the host's design
	void mixtures_said(std::string_view name, std::string &label, std::string &value) const;
	void paint_mixtures();
	// (Stage 1699) a page stood on while another was opened from it keeps its calculator as it was (what is typed, the second substance, the answer, a job
	// running): going back costs no work
	struct PredKept {
		std::map<std::string, std::string> fields;
		std::string with, query, add, asked_for;
		bool picking = false;
		float pick_from = 0.0f, h_from = 0.0f, h_to = 0.0f;
		double h_since = 0.0, started = -1.0e9, done = -1.0e9;
		std::unique_ptr<predict::Job> job;
		std::optional<predict::Result> result;
		predict::Ask asked;
	};
	struct TrailStop {
		std::string page;
		PredKept pred;
	};
	std::vector<TrailStop> page_trail; // the pages it was opened from, back's way (empty: back is to the list)
	void trail_clear(); // the trail let go: a job kept on it goes where a dropped one goes, never waited for (a ~Job joins)
	PredKept pred_keep(); // the calculator's state taken (the page's fields too), the calculator left as a new page's
	void pred_restore(PredKept &&kept);
	float page_from = 0.0f, page_to = 0.0f; // its scroll, px, shown from `from` toward `to` since `page_since` (SM1)
	double page_since = 0.0;
	std::string page_cite; // the fact whose source is open ("" none), its share as a card's (it fades)
	bool page_cite_open = false;
	float page_cite_from = 0.0f;
	double page_cite_since = 0.0;
	std::string page_focus; // the calculator's field typed into ("grams", "moles", "molarity", "volume", "stock", "wanted", "made"); "" none
	bool page_fresh = false; // a field just pressed: what is typed replaces it
	std::map<std::string, std::string> page_fields;
	std::string references_text; // data/references.json, read beside the catalogue as the sources are
	mutable std::shared_ptr<const page::Works> works_read;
	const page::Works &works() const;
	const chemdata::Sources *sources_now() const; // trust_data.sources, read once
	Rect page_view() const { return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + reflayout::PAGE_TOP, NOTEBOOK.w - 40, ref_dh() - reflayout::PAGE_TOP - reflayout::PAGE_FOOT }; }
	static Rect page_back() { return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 110, 84, 28 }; } // (Stage 1486: under the strip's second row)
	bool page_shown() const { return body_hosted() && !page_open.empty(); }
	struct PagePart { // a part of the page, its rectangle on the page (x the screen's, y from the page's top)
		// (Stage 1404) Runs: words in runs (a name's hover among them); a prediction's: Pred (its box, the result's
		// state: working, the verdict), a toggle chip, a button, a line of its result
		// (Stage 1488) Seen: a reaction seen with the substance, its box (its words the part's text; its runs over it)
		enum Kind { Title, Formula, Chip, MadeOf, Picture, Heading, FactRow, Marker, Box, Field, Note, Words, Met, Goto, Runs, Toggle, Button, Working, Seen };
		Kind kind = Words;
		std::string name; // what locate finds it by ("" none)
		Rect r;
		std::string text;
		size_t index = 0;
		uint32_t color = 0;
		float size = 13.0f;
		std::vector<typeset::Run> runs; // (Stage 1404) a Runs part's
		int8_t layer = 0; // (Stage 1404) 0 the page's; 1 the prediction's result (faded in), 2 below it (moved as its height eases); (Stage 1488) 3, 4, 5 the reactions seen's (seen_dy)
		Rect seen{}; // (Stage 1846) an equation's: its reaction's whole row, from this part's corner
	};
	struct PageKept {
		std::string key;
		bool element = false;
		bool unmet = false; // (Stage 1691) a substance's page laid for a species not yet met: its names in the unmet look
		page::SubstancePage sub;
		page::ElementPage el;
		page::ReactionPage rx; // (Stage 1873) a reaction's: `reaction` null on any other page
		page::MixturePage mix; // (Stage 1730) a named mixture's: `mixture` null on any other page
		std::vector<page::Fact> facts; // the page's, either kind
		std::vector<std::string> sources;
		std::vector<PagePart> parts;
		float height = 0.0f;
		// (Stage 1404, §13.32) the prediction's: its result area's height as laid (what the parts under it stand on), its
		// facts (each number's sources), the text the tree reads of it
		float pred_h = 0.0f;
		std::vector<page::Fact> pred_facts;
		std::string pred_said;
		bool pred_offered = false;
		std::vector<size_t> seen; // (Stage 1488, §13.28) the reactions it lists, by their index in the log, newest first
	};
	mutable PageKept page_kept;
	// (Stage 1691, §13.28 A page's preview) the page's head alone, drawn by the page's own code (paint_page_part), in a card. Each
	// card is an entry of its own, as a name's card is: one shown, one fading out (a species changed, or shut), each by its own share
	struct Preview {
		std::string species;
		Rect at; // where it was asked (its top-left corner)
		float from = 0.0f; // the share it turned from at `since`
		double since = 0.0;
		bool on = true; // shown (false: fading out)
		mutable PageKept kept; // its parts, laid from x 0, y 0 (kept by `key`)
		mutable std::string key;
	};
	mutable std::vector<Preview> previews; // oldest first
	// (Stage 1699) the head a hover shows, for a species: its names, formula and picture, laid from (0, 0) at PREVIEW_W - 2 PREVIEW_PAD wide, kept by
	// its species, the memory and the table. A page's preview (`previews`) and a compound name's card (`name_cards`) both draw it, by one function
	struct HeadKept {
		PageKept kept;
		std::string key;
	};
	static constexpr float PREVIEW_W = 320.0f, PREVIEW_PAD = 12.0f, PREVIEW_PICTURE_H = 120.0f;
	mutable std::map<std::string, HeadKept> head_cache;
	const PageKept &head_of(const std::string &species, bool card = false) const; // (`card`: the name card's sizes, Stage 1699)
	const PageKept &preview_now(const Preview &p) const; // its parts, kept by its species, the memory and the table
	Rect preview_card(const Preview &p) const; // its card on the screen, whole within it
	float preview_share(const Preview &p) const; // the share it is shown at now (a name's card fades as it does)
	bool preview_moving() const; // some card not yet at the end of its fade (at_rest's: the clock does not advance on a frame kept short)
	void paint_preview(); // over the name cards
	void paint_page_part(const PageKept &k, const PagePart &p, const Rect &r, float a); // one part, as the page draws it (a preview's alike)
	std::string seen_key() const; // (Stage 1488) what the page's reactions stand on: the log's rows, what each hides, what was solved
	const PageKept &page_now() const; // the page as it stands (kept by its name, the memory and the sources)
	float page_scroll() const;
	float page_most() const { return std::max(0.0f, page_now().height + pred_shift() - page_view().h); }
	void page_scroll_by(float by);
	Rect page_rect(const PagePart &p) const { return Rect{ p.r.x, page_view().y + p.r.y - page_scroll() + (p.layer >= 2 ? pred_shift() : 0.0f) + seen_dy(p), p.r.w, p.r.h }; }
	// (Stage 1488, §13.28) the reactions seen, as the log grows with the page open (SM1): a part's layer 3 a seen row's (its
	// index the row's), 4 a row new since the page was last laid (faded in), 5 what is under the rows. Each row's top and the
	// rows' foot as last laid; what each row and what is under them still has to move, eased to nought from `seen_since`
	mutable std::string seen_page;
	mutable std::map<size_t, float> seen_row_y, seen_from_dy;
	mutable float seen_end = 0.0f, seen_below_dy = 0.0f, seen_dur = 0.0f;
	mutable double seen_since = -1.0e9;
	float seen_t() const; // 0 as the rows began to move, 1 once they are where they were laid
	float seen_dy(const PagePart &p) const;
	float page_part_shown(const Rect &r) const; // 1 within the view, fading to 0 COMP_FADE_PX past its edge
	bool page_locate(std::string_view what, Rect &r) const; // a part all within the view; the page itself
	std::vector<std::string> page_names() const;
	std::string reaction_now(const std::string &id) const; // (Stage 1873) how fast it runs on the bench now, in words
	void open_page(const std::string &which); // "<species>", "element:<symbol>", "mixture:<id>" or (Stage 1873) "reaction:<id>": the notebook on it (from a page shown: back comes to it)
	void page_shut(); // no page open, its trail let go: the list behind it, at once
	void mixtures_forgotten(); // another progress loaded: a page of a mixture it has not met, open or on the trail, is shut
	void to_mixtures(); // (Stage 1730) the mixtures' list; a page of theirs open goes as it fades
	void page_back_to(); // back: the page before, or the list where it was
	bool page_press(float x, float y);
	bool type_page(Ui::Key key, uint32_t codepoint);
	void page_compute(); // the calculator's other fields, from what is typed
	std::string page_cite_text(const std::string &fact) const; // a fact's sources, in words
	Rect page_cite_rect() const; // where the open source's box is drawn
	bool page_cite_marker(Rect &m) const; // the open source's marker, where the page puts it
	float page_cite_share() const; // how much of its box shows: in the notebook always (as it was); in a tab as much as its marker is in the view
	void paint_page();
	// ---- (Stage 1404, §13.32; ui_predict.cpp) the calculator on a substance's page: what it does with another met,
	// in conditions, run as a Job off the frame, its result eased in
	std::string pred_with; // the second substance chosen ("" none)
	bool pred_picking = false; // its search open, typed into
	std::string pred_query;
	float pred_pick_from = 0.0f; // the search's share when it last turned (it fades as a card)
	double pred_pick_since = 0.0;
	std::string pred_add; // "", "acid", "base"
	std::atomic<bool> pred_held{ false }; // (Stage 1456, Ui::hold_predictions) a test's hold: a job asked for does not begin
	std::unique_ptr<predict::Job> pred_job; // the one running
	std::vector<std::unique_ptr<predict::Job>> pred_dropped; // asked again before done: let finish, never waited for
	struct PredRelease { // (after the jobs, so ended before them: a job is never waited for while held)
		std::atomic<bool> &held;
		~PredRelease() { held.store(false, std::memory_order_release); }
	} pred_release{ pred_held };
	double pred_started = -1.0e9, pred_done = -1.0e9; // the screen's clock as it was asked, and as its answer came
	std::optional<predict::Result> pred_result;
	predict::Ask pred_asked; // what the job or the result was asked
	std::string pred_for; // the page it was asked on
	// the result area's height shown: eased from `pred_h_from` toward `pred_h_to` since `pred_h_since` (SM1)
	float pred_h_from = 0.0f, pred_h_to = 0.0f;
	double pred_h_since = 0.0;
	static constexpr double PRED_WORKING_S = 0.3; // past this with no answer: "working" shown
	static constexpr float PRED_PX_S = 420.0f; // the result area's height eases at most so fast (7 px a frame at 60 Hz)
	static constexpr float PRED_LIST_W = 300.0f, PRED_ROW = 30.0f;
	static constexpr int PRED_LIST_MOST = 8;
	int pred_phase() const; // 0 none, 1 asked (under PRED_WORKING_S), 2 working shown, 3 the result
	float pred_shown_h() const; // the result area's height now
	float pred_shift() const; // what the parts under the result are moved by now: its height shown less as laid
	float pred_share() const; // the result's fade in
	bool pred_offered() const; // the calculator offered here: not in a puzzle unless the bench's "tools" say (§13.32)
	predict::Ask pred_ask() const; // the conditions as typed (the 1391 defaults where none)
	std::string pred_name(std::string_view species) const; // a substance's first name, as the list has it
	std::vector<std::string> pred_choices() const; // the met substances the search offers, at most PRED_LIST_MOST
	Rect pred_list_rect() const; // the search, over the page under its "with"
	Rect pred_choice_rect(size_t k) const;
	Rect pred_search_rect() const;
	void pred_reset(); // a new page: the defaults, nothing chosen, nothing asked
	void pred_run(); // the conditions asked of a Job
	void pred_follow(); // with each frame: an answer taken, the height eased toward what is laid
	bool pred_press(float x, float y); // the search's (over the page) first
	bool pred_part_press(const PagePart &p); // a prediction's part pressed
	bool pred_type(Ui::Key key, uint32_t codepoint); // the search typed into
	void pred_lay(PageKept &k, float x0, float W, float &y) const; // its box and result, on the page
	void pred_paint(const PageKept &k);
	void pred_unmet_press(const std::string &species); // a grey name: its page, opened; met
	void pred_write(); // the result to the notebook
	bool pred_moving() const; // a job running, or the height or the search easing
	std::string pred_key() const; // what its layout stands on (page_now's key)
	float pred_area_bottom() const; // the foot of its answer as shown, on the screen
	bool pred_whole(const Rect &r) const; // a part of the answer (on the screen) shown whole: faded in, above the foot
	mutable std::string pred_offer_key; // (pred_offered's, kept by the bench and whether a puzzle is shown)
	mutable bool pred_offer = true;
	// (Stage 1486, §13.35; RT-B) the reference tab's pages as the bench gives them (lab::reftab::given, the one rule for
	// every aid): every page in the free lab and the tutorials; in a puzzle the compendium and the tables given. Kept by
	// what decides it, as pred_offered is
	std::vector<std::string> ref_pages() const;
	mutable std::string ref_pages_key;
	mutable std::vector<std::string> ref_pages_kept;
	bool ref_given(int page) const; // the strip lists PAGES[page] (the compendium always, the elements and reactions where the bench gives every aid)
	bool ref_button(int page, Rect &r) const; // its button in the strip (two rows: what has been met, the tables); false where it is not given
	// the tables as pages: the table of a page, as the bench gives it (made once from the model; its rows the bench names)
	const reftab::RefTable *ref_table(int page) const;
	mutable std::array<std::shared_ptr<const reftab::RefTable>, 4> ref_made;
	mutable std::array<std::shared_ptr<const reftab::RefTable>, 4> ref_kept; // (as the bench gives it)
	mutable std::string ref_kept_key;
	static constexpr float REF_ROW = 30.0f, REF_ROW_DEEP = 64.0f; // (Stage 1546: two swatches 24 px high, stacked)
	Rect ref_list() const { return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 212, NOTEBOOK.w - 40, ref_dh() - 266.0f }; } // (Stage 1712: the notebook's 744 at its 1010; a host's design is as tall as the host)
	//  // (the rows' room; the dyes' note under it)
	// a page change fades (SM1): each page's share eased from where it was to 0 or 1
	std::array<float, 8> ref_from{ 0, 1 }; // (a share a page of PAGES: held to its count below it)
	int ref_target = 1;
	std::string ref_bench_seen;
	double ref_since = -1.0e9, ref_last = -1.0e9;
	float ref_share(int page) const;
	void ref_settle(); // each frame the reference is painted: a page change noticed, the fade begun from where it was
	// a table's list scrolled as the compendium's is (one scroller: lab's `eased_scroll`)
	float ref_scroll_from = 0.0f, ref_scroll_to = 0.0f;
	double ref_scroll_since = 0.0;
	float ref_scroll() const;
	float ref_most() const;
	void ref_scroll_by(float by);
	bool ref_table_shown() const { return ((notebook_open && notebook_tab == 2) || (tables_hosting && tab_live())) && reference_page >= FIRST_TABLE_PAGE && reference_page != MIXTURES_PAGE && ref_given(reference_page); }
	float ref_gone_scroll = 0.0f; // the scroll of the page going while it fades
	static float ref_row_h(const reftab::RefTable &t);
	Rect ref_row_rect(const reftab::RefTable &t, size_t k, float scroll) const;
	bool ref_row_whole(const reftab::RefTable &t, size_t k, Rect &r) const; // all of it within the list: where
	void ref_keep_in_sight(const std::string &name); // the keys' focus on a row: the list eased so that the next row comes too
	bool ref_marked(const reftab::RefTable &t, size_t k) const; // the row has a number or colour shown, so a source marker
	// the metals' "why": a press opens the columns past `Why::from`, eased
	bool ref_why = false;
	float ref_why_from = 0.0f;
	double ref_why_since = -1.0e9;
	float ref_why_share() const;
	static Rect ref_why_button() { return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 150, 220, 26 }; }
	// one row's source box open: "<k>" ("" none), eased as a card is
	std::string ref_cite;
	bool ref_cite_open = false;
	float ref_cite_from = 0.0f;
	double ref_cite_since = 0.0;
	std::vector<std::string> ref_cite_lines(const reftab::RefTable &t, size_t k) const; // the source box's lines: each cell's column, value and works
	Rect ref_cite_rect(const reftab::RefTable &t, size_t k) const;
	static Rect ref_marker(const Rect &row) { return Rect{ row.x + row.w - 24.0f, row.y, 24.0f, row.h }; }
	bool ref_locate(std::string_view what, Rect &r) const; // "reference:<table>:<k>", ":cite:<k>", "reference:cite", "reference:<table>:why"
	std::vector<std::string> ref_names() const;
	bool ref_press(float x, float y);
	void ref_said(std::string_view name, std::string &label, std::string &value, uint32_t &state) const;
	bool type_reference(Ui::Key key); // Esc shuts the source box
	void paint_ref_page(int page);
	std::string ref_given_words() const; // "given: a table of densities and ..." where a puzzle's bench gives tables; else ""
	void ref_open_given(); // the help card's link: the first table the puzzle gives
	static constexpr ViewRoom VIEW_ROOM{ VIEWED.x, VIEWED.y, VIEWED.w, VIEWED.h };
	bool zoomed() const { return vw != view_whole(VIEW_ROOM); }
	// the view's alone: a point of the bench where the view shows it
	float sx(float x) const { return screen_x(vw, VIEW_ROOM, x); }
	float sy(float y) const { return screen_y(vw, VIEW_ROOM, y); }
	// whether a point of the layout (or of the screen: the same rectangle) is the view's
	static bool in_view(float x, float y) { return VIEWED.has(x, y); }
	// a point of the room's layout on the screen, and back: by the view within VIEWED, as it is beyond
	void to_screen(float &x, float &y) const {
		if (in_view(x, y)) {
			const float lx = x;
			x = sx(lx);
			y = sy(y);
		}
	}
	void to_layout(float &x, float &y) const {
		if (in_view(x, y)) {
			const float sx0 = x;
			x = layout_x(vw, VIEW_ROOM, sx0);
			y = layout_y(vw, VIEW_ROOM, y);
		}
	}
	// how much larger the view shows what is at a point of the layout: its scale within VIEWED, 1 beyond
	float scale_at(float x, float y) const { return in_view(x, y) ? vw.scale : 1.0f; }
	// a rectangle of the layout on the screen: by the view where its middle is the view's
	Rect on_view(const Rect &r) const { return Rect{ sx(r.x), sy(r.y), r.w * vw.scale, r.h * vw.scale }; }
	Rect on_screen(const Rect &r) const { return in_view(r.cx(), r.cy()) ? on_view(r) : r; }
	// (Stage 255, GAME_SPEC §13.17) the pass's pixels a pixel of the screen: 1, or a side screen's 0.5. The scene is
	// made at it (the screen as it is, smaller: the view a similarity, O18); what is drawn, the pointer and the probes
	// are the screen's own
	float pass_scale = 1.0f;
	bool scene_scaled() const { return zoomed() || pass_scale != 1.0f; }
	// whether a point of the screen is the view's (laid out by it) or a panel's over it (Stage 290: the cabinet and the
	// outbox are the screen's, never the view's)
	bool room_at(float x, float y) const;
	// whether a name of the screen (Ui::locate) is of the room: what stands in it and its places, not a panel's
	bool room_name(std::string_view what) const;
	struct ViewerState {
		Spectrometer probe;
		Picture picture;
		bool plotted = false;
	};
	std::map<std::string, ViewerState> viewers;
	// (Stage 273, GAME_SPEC §13.18) the colour reader: what the readout's vessel looks like as drawn, read by a probe of
	// its own at the middle of what it holds (colour_point) on the probes' scene; named once its name and lightness
	// have held over three reads with every nanometre read COLOUR_RAYS_LEAST times
	struct ColourReader {
		Spectrometer probe;
		int item = -1, restarts = 0, same = 0;
		bool settled = false;
		CieLab lab;
		ColourName named;
		// (Stage 922) what it last read settled, kept while it reads again (what it looks through changed): the colour
		// told meanwhile, so the value keeps its colour and changes only as a new reading settles
		bool ever = false;
		ColourName told;
	};
	ColourReader colour_reader;
	static constexpr int COLOUR_RAYS_LEAST = 16;
	static constexpr int COLOUR_SAME_LONG = 8; // (Stage 922) frames named alike that settle it however few its rays
	static constexpr int64_t COLOUR_RAYS_MOST = 4096; // a frame's
	static constexpr double COLOUR_BUDGET_MS = 1.0;
	// (Stage 312) the rays a frame reads whatever the time (a slow machine's frames still name it), where every
	// nanometre was read at every frame: 401 rays through dumas' flask were some 4.5 ms
	static constexpr int64_t COLOUR_RAYS_FRAME = 64;
	int colour_item() const; // the vessel the readout shows (-1 none)
	bool colour_point(int index, float &x, float &y) const;
	void read_colour(int index);
	std::string colour_said(int index) const; // "bluish green, lightness 62"; "reading"; "" (not this one's)
	// (Stage 288) a liquid's absorbance curve in the readout, its top left at (x, y)
	static constexpr float SPECTRUM_W = 160.0f, SPECTRUM_H = 40.0f;
	void paint_spectrum(const ItemView &v, float x, float y);
	std::map<std::string, Picture> balances; // each balance's display as it last showed (Stage 50)
	// (Stage 265, GAME_SPEC §12.3 Drawn at the frame's time; the user: the rivulet and the stream flickered as a hand
	// poured) What a vessel holds, drawn at the frame's time, not at its last step's: the lab takes its steps whole, the
	// hand turns it at every frame, and what lies in it went up toward its lip and back at every step. Each vessel's
	// liquid as its last two steps left it changing (mL a lab second): the frame's is the step's on by the lesser of the
	// two where they go the same way, and none where they do not (a liquid poured in at once by a command is not drawn
	// running on: a flow is what has run so for two steps). What the screen reads to the person (a balance, a readout)
	// is the step's.
	// (Stage 666, SM1) what a vessel gains at once, beyond what was running into it, is drawn coming in over ARRIVE_S of the
	// screen's clock, as a cap or a landing is: a command lays its liquid whole between two frames (a gentle pour's layer,
	// a cup's first, more on what a cup has), and it was there in a frame. Of its top layers, their places counted from the
	// floor up (a layer is laid over those it finds); what a layer holds comes with it, so its colour is its own all the way.
	// What a vessel loses at once (the bottle a command pours from) goes the same way, of its top layer, while it keeps its
	// layers: one emptied, or a layer taken whole, has nothing left to draw it with, and is as it is at once. Liquid that
	// freezes or melts where it is neither came nor went: it is what the vessel holds in all that comes or goes.
	struct Flowing {
		int64_t ticks = -1;
		double ml = 0.0, rate = 0.0, was = 0.0;
		double all = 0.0; // all it held at its last step, its solids too, mL
		double seen = 0.0; // the screen's clock as its last step was noted
		int count = 0; // its layers at its last step (one: a liquid all one; none: no liquid)
		struct Arriving { int from_floor = 0; double since = 0.0, ml = 0.0, bed_ml = 0.0, to_bed_ml = 0.0; }; // (ml: what its layer gained; under nought: lost; bed_ml: Stage 1753, the solids it held before it came; to_bed_ml: as it came, the bed it eases toward)
		std::vector<Arriving> arriving; // what has yet to be drawn come, or gone, each in its layer from the floor
		// (Stage 716, GAME_SPEC §13.4 What it brings, where it lands) its drops' plumes: each drop that landed (the lab's
		// count of what has landed grown while it dripped), the lab's second it landed at, its run (lab/drop_plume.hpp's
		// nearest), its radius (cm) and time unit (s), and its own small variation (stretched up to a twentieth, leaning a
		// little); the lab's count of all that has landed (under nought: none seen yet); the blend time it fades at (s; 0:
		// none drawn); its source, and the mixes at PLUME_SHARES (the lab's, taken again each PLUME_MIX_S of the screen's
		// clock while one is drawn; those taken before them, which they take over from over PLUME_MIX_S: SM1)
		struct Plume {
			double at = 0.0, a_cm = 0.0, unit_s = 0.0, stretch = 1.0, lean = 0.0;
			// (SM1) its blending as far as the last step: the integral of dt / theta to `blended_at` (a blend time that
			// changes, as drops stop landing, changes how fast it fades from then, never at once how much)
			double blended = 0.0, blended_at = 0.0;
			const lab::drop_plume::Run *run = nullptr;
		};
		std::vector<Plume> plumes;
		// (Stage 1162, SM1) the solids a drop makes where it lands (the iron(III) chloride's hydroxide in water), which the
		// lab's one cell has at once: drawn coming as the vessel blends the drop, as its plume goes (0.05^(t / theta) of it
		// yet to come after t s of the lab's time). `cloud`: each solid as shown at `cloud_at` (its ml, mass, moles, grains
		// and their size), going to the lab's; `cloud_theta` the blend time (0: none held back)
		std::vector<SubstanceView> cloud;
		double cloud_at = 0.0, cloud_theta = 0.0;
		double landed = -1.0, theta = 0.0, mixed_at = -1.0e9;
		std::string from;
		std::vector<LayerView> mixes, mixes_was;
		bool streaks() const { return !plumes.empty(); }
		// (Stage 764, SM1; the user, 2026-12-22: "never by mistake") its solids at its last step, and what it was then: what
		// comes or goes of its solids at once is drawn coming or going as its liquid's layers are, and an emptied vessel
		// (its liquid, or its solids, all gone at once) is drawn with what it last held going
		double solid = 0.0, solid_rate = 0.0, solid_was = 0.0;
		// (Stage 720, SM1) its solids as its liquid: what a command gives or takes at once (a tip) is drawn arriving, or
		// leaving, over TIP_S; each species' share, so a heap tipped out whole is drawn going, its colour its own
		std::vector<SubstanceView> solids; // and each of them (its contents' solids, not its wall's)
		bool block = false; // (Stage 720) what rested in it was one piece at its last step (a tray of ice frozen together)
		std::vector<ItemView::Stratum> strata; // (Stage 720) and how it lay there: its strata, their packing
		double bed_share = 0.5;
		double capillary_cm = 0.0, wall_cos = 1.0, dry_cos = 1.0; // (Stage 720: and how its liquid wet its glass)
		ItemView last;
		// (its time: Eased, the lab's steps since it was seen at the clock's speed then, and the screen's time since spent
		// paused: what is drawn of a view is the view's alone however the frames were composed (a frame's picture made on a
		// thread while its steps run, Stage 502), and it only goes on, so its way never goes back; solid_ml: gained, under
		// nought lost; liquid_ml: all of it gone)
		struct Eased {
			double paused = -1.0e9; // the screen's time spent paused, as it was seen
			int64_t ticks = 0; // the lab's, then
			double speed = 1.0; // the clock's speed, then
		};
		// (Stage 1743, SM1) what drips from its tip, since nothing hung from it nor fell: where it began at once (an amount
		// poured in one step has its drops in the air), drawn swelling to its size over ARRIVE_S; first seen so: whole
		bool drips = false;
		Eased drip;
		// (Stage 1892, SM1) a syringe's plunger: the lab moves it by its whole step at once (flung out by its gas, a thirtieth of
		// the screen's height in 25 ms); drawn going from where it was seen to there, over PLUNGER_S of the screen's clock
		struct Plunger { double from_ml = 0.0, to_ml = 0.0, since = -1.0e9; };
		std::optional<Plunger> plunger;
		struct Change { Eased at; double solid_ml = 0.0, liquid_ml = 0.0; ItemView from; double melt_ml = 0.0; }; // (Stage 1752: melt_ml: the liquid that froze to it)
		std::vector<Change> changes;
		// (Stage 1752, SM1) what floats in it as the lab packs it anew within a step (its last grains come to rest, a stirring
		// takes it up): its span, and how much is held up, drawn going from as they were drawn to as they are, over ARRIVE_S
		// (Stage 1911, SM1) a glass tube's liquid, by the tube's id: each column of it where the lab has it, and what of each
		// change of its ends is still to be drawn, each going over ARRIVE_S of the screen's clock (a 2 mm tube left without its
		// water drains 0.7 cm in one step of a sixtieth). `gone`: no longer the lab's, drawn closing
		struct Column {
			struct Way { double since = 0.0, from = 0.0, to = 0.0; };
			TubingView::Slug holds;
			double from = 0.0, to = 0.0; // cm along the tube
			bool gone = false;
			std::vector<Way> ways;
		};
		std::vector<Column> columns;
		double tube_cm = -1.0; // (the tube's length, as last seen; under nought: not seen)
		struct Span { Eased at; ItemView::Slab was; double over_ml = 0.0, suspended = 0.0, rise_held = 0.0; };
		Span span;
		// (Stage 764, part 3) what its liquid is changing at once beyond any flow (a starch stirred in, a magnesium's colour):
		// drawn going from what was drawn then to what it is, over ARRIVE_S, its species (so its colour) a share of the way
		// (Stage 1738: `mixing`, `layers_mixing`: what each took beyond its own volumes, its solutes' part and its liquids')
		struct Tint { Eased at; std::vector<SubstanceView> from; std::vector<std::vector<SubstanceView>> layers; std::array<double, 2> mixing{}; std::vector<std::array<double, 2>> layers_mixing; bool follows = false; };
		Tint tint; // (Stage 1906: `follows`: the lab's steps turning it, each too little for that and seen all the same)
		// (Stage 1710, SM1) poured off at once, what its liquid held up of its solids (a stirred mixture's: in
		// the lab its grains lie on its floor by the pour's end): drawn going from as it was drawn then
		// to as it is, over ARRIVE_S, as its level is (hold_up)
		// (Stage 1906, SM1) its vortex as drawn: it follows the lab's, over ARRIVE_S at most (gap_left; the lab turns a
		// liquid up or down step by step, and at 60 times the clock a step is a jump seen; a fill at once is another vortex)
		struct Spin { double since = 0.0, from = 0.0, to = 0.0; };
		Spin spin;
		// (Stage 1906, SM1) the last of a heap that goes (ItemView::going_ml): the lab lets it down by a reach a step, and at 60
		// times the clock the whole of it is gone in a few. Drawn on its way from as it was drawn, by gap_left; what it was of
		struct Sink { double since = 0.0, from = 0.0, to = 0.0; std::vector<SubstanceView> of; std::vector<ItemView::Stratum> strata; };
		Sink sink;
		// (Stage 1906, SM1) what it holds up by height (ItemView::held_by_height) where a step of the lab moves a sample of it by a
		// PROFILE_STEP of its mean or more (a pile's edge passing the lowest): from as it was drawn, following as a tint's steps do
		struct Profile { double since = -1.0e9; std::vector<float> from; };
		Profile profile;
		struct Held { double since = -1.0e9; ItemView from; double drawn_ml = 0.0; }; // (drawn_ml: its liquid as it was last drawn)
		Held held;
		struct Heaped {
			double since = 0.0; // (the screen's clock when it was seen: which heaps were seen together)
			Eased at; // (its ease's time)
			std::vector<SubstanceView> of;
			bool bare = false, gained = false, block = false;
			std::vector<ItemView::Stratum> strata; // (emptied: how what goes lay, its grains and packing, drawn as it lay)
			double bed_share = 0.5;
			double wet_ml = 0.0, liquid_ml = 0.0; // (emptied: what it held beyond its solids that went with them, of it liquid)
			double capillary_cm = 0.0, wall_cos = 1.0, dry_cos = 1.0; // (and its surface's shape on the glass, as it was)
			bool seen = true; // (Stage 1147) its own move seen; else kept only with a tip of the same solids at the same moment seen
			bool held_over = false; // (Stage 1147) its vessel held over another by a command as the tip began: its grains' stream on that layer
			bool with_liquid = false; // (Stage 1753) it brought or took liquid enough to change the wet share of the bed it found by a 128th, or its step eased an amount of liquid in or out
		}; // (block: it went as one piece: drawn one as it goes) // (bare: from or to no solid at all: a pile from nothing, its height as its volume's cube root) // (of: each species' gain; under nought: loss)
		std::vector<Heaped> heaped;
		// (Stage 758, SM1; the user, 2026-12-22: "as the liquid collects at the bottom of the other side, the layer gets
		// thicker") a split vessel's side of one liquid till its step before, that now holds a layer at its floor or under
		// its surface of a liquid unlike the one there before (what runs across from the other side: the denser under, the
		// lighter over): its layers but its own liquid's come in over ARRIVE_S from that liquid's colour, each the
		// thickness the lab gives it, so the layer at that end grows step by step. Kept by its side and its end, not by its
		// cell (a side's cells are made again as its layers change); each side's count of layers and the densities at its
		// ends, as the step before had them
		struct Grown {
			int side = 0; // 0: the left (one column's), 1: the right
			bool top = false; // its end: the floor's layer, or the one under the surface
			double since = 0.0;
		};
		std::vector<Grown> grown;
		// (Stage 1857, GAME_SPEC §12.3 The air between, SM1) what is seen in its outlet's stem, from its cone or its tap down to
		// the tip its drops leave (ui_compose, note_stem): from the stem's top down to `front`, and from its tip up to `stands`
		// (shares of the stem, from its tip up): run full while it lets liquid go, its front coming down as that begins; what
		// stands in it falling out as that ends, but the plug its bore holds. Each way is run to its end before another begins.
		// Of what left last, kept while it is seen
		struct Stem {
			bool fills = false;
			double from = 0.0, to = 0.0; // where what stood in it stood as it began, and where that goes as it empties
			Eased at;
			LayerView of;
		};
		Stem stem;
		double across_since = -1.0; // (Stage 758) lab seconds: since when its sides run across (-1: they do not)
		std::array<int, 2> side_count{ -1, -1 };
		std::array<double, 2> side_floor_kg_l{}, side_top_kg_l{};
		bool framed = false; // (Stage 933) noted last with a frame drawn before it: else nothing of it was seen, and nothing eases
	};
	static constexpr double TINT_PATH_CM = 3.0, TINT_SEEN = 0.04, TINT_STEP = 0.01, PROFILE_STEP = 1.0 / 16.0; // (Stage 764) a colour changed at once: through 3 cm, by 4 % of the light // (Stage 764) a liquid species changed by this share of itself in one step: at once
	static constexpr double ARRIVE_S = 0.3;
	static constexpr double PLUNGER_S = 0.05; // (Stage 1892) a design number: two of the lab's steps, so a hand's pull is seen at once
	double plunger_shown(const ItemView &v) const; // where its plunger is drawn, mL
	static constexpr double SPAN_PX = 2.0; // (Stage 1752) a raft's edge moved by this much within a step went at once (a design number)
	static constexpr double DRIP_JUMP_S = 0.05; // (Stage 1743) more of the lab's time than this between two looks: three frames of 60 Hz
	// (Stage 716) how often a plume's mixes (PLUME_SHARES) are taken again while one is drawn (s: a design number); a
	// plume is gone once its blend keeps under PLUME_GONE of it; drawn on a grid PLUME_NX across and PLUME_NZ down
	static constexpr double PLUME_MIX_S = 0.5, PLUME_GONE = 0.01;
	static constexpr int PLUME_NX = 48, PLUME_NZ = 96;
	void note_plumes(const ItemView &v, Flowing &f);
	auto plume_met(const ItemView &at, const glass::Vessel &g, const std::string &source_id, double &x_cm, double &top) const -> double;
	void note_cloud(const ItemView &v, Flowing &f); // (Stage 1162)
	// (Stage 1857) a stem's liquid: a step's change of it; where it stands now (Stem's `stands` and `front`); how long its way
	// down the stem takes it, and its way out as it empties (s: design numbers)
	static constexpr double STEM_FILLS_S = 0.25, STEM_EMPTIES_S = 0.8, STEM_INTO_CM = 0.3; // (the last: how far its column reaches into the liquid over it)
	void note_stem(const ItemView &v, Flowing &f, bool seen_before);
	auto stem_at(const Flowing::Stem &s) const -> std::array<double, 2>;
	static double stem_cm(const glass::Vessel *g) { return g != nullptr && g->outlet && g->stem > 0.0 && g->tip_bore > 0.0 ? g->floor : 0.0; } // (from its tip to where its liquid stands; 0: it stands at its tip)
	// what of a plume is drawn at the lab's second `at`: all of it from its landing (Stage 1190), fading as its vessel blends it
	// and as its run ends
	double plume_kept(const Flowing &f, const Flowing::Plume &p, double at) const;
	static constexpr double TIP_S = 0.4; // (Stage 720; inbox question 213) a tip's heap leaving and arriving (a design number)
	static constexpr double TIP_TURN = 1.2, TIP_HEAD_CM = 0.3; // the turn its grains are seen to leave at (rad), how deep they run over the lip (cm)
	static constexpr double RUNS_ON_S = 0.1; // steps noted further apart than this, on the screen's clock, are no flow (a design number)
	bool arriving() const; // a layer is still coming in some vessel (the screen is composed at every frame until it is in)
	std::map<std::string, Flowing> flowing; // (the lab drawn's; the other face's its own)
	std::map<std::string, Flowing> flows_found; // (Stage 527: as a command run beside the frames found them)
	void note_flows(); // a step's changes, once a step (as the shown lab's view is taken: refresh)
	void note_grown(const ItemView &v, Flowing &f, bool seen_before); // (Stage 758)
	double flows_ml(const ItemView &v) const; // what the frame adds to its liquid, mL (ahead_s's share of its flow)
	std::deque<ItemView> drawn_items; // (each frame's: a vessel as drawn at the frame's time, where that is not its step's)
	static constexpr double SEEN_FLOW_PX = 0.05; // (Stage 265) a frame's change of a surface drawn, px at the least (a design number)
	uint64_t drawn_frame = ~0ull;
	const ItemView &drawn_item(const ItemView &v); // v, or its copy at the frame's time
	// (Stage 720, as Stage 764's) the seconds an ease has run: the lab's steps drawn since it was seen, at the clock's speed
	// then (the same whether the steps ran on a thread or not), the screen's clock while no step has; never back
	double eased_s(const Flowing::Eased &e) const;
	double heap_yet(const Flowing::Heaped &h) const; // (Stage 720) the share of a tip's heap yet to come (or go), as its grains fall
	double held_left(const Flowing &f) const; // (Stage 1710)
	double tint_share(const Flowing::Tint &t) const; // (Stage 1906) how much of its way a tint has gone (1: there)
	void by_height(const Flowing &f, std::vector<float> &is) const; // (Stage 1906) IS, what a vessel holds up by height, as it is drawn now
	double sink_left(const Flowing &f) const; // (Stage 1906) how much more of a heap that goes is drawn than the lab's picture has (mL)
	double spin_left(const Flowing &f) const; // (Stage 1906) how far its vortex as drawn is from the lab's (0: there)
	// (Stage 764) the share of ARRIVE_S an ease has run: the lab's steps drawn since it was seen, at the clock's speed then
	// (the same whether the steps ran on a thread or not, D1; a command's long wait ends it), the screen's clock while no
	// step has; never back
	double eased_u(const Flowing::Eased &e) const;
	void spans(ItemView &at, const Flowing::Span &from) const; // (Stage 1752)
	void note_tubes(); // (Stage 1911)
	std::vector<TubingView::Slug> tube_drawn(const TubingView &t) const;
	Flowing::Eased eased_now() const { return Flowing::Eased{ paused_s, view.ticks, clock_speed() }; }
	double risen_out_ml(const ItemView &v) const; // (Stage 646) what of v's displaced liquid is seen lifted out of it, mL
	std::map<std::string, Picture> meters; // (Stage 110) each multimeter's display
	std::string lead_from; // (Stage 110) a lead begun at this jack ("meter.com"), to end on an electrode
	std::map<std::string, Picture> spectro_shows; // each spectrophotometer's two displays, "<id>:a" and "<id>:nm" (Stage 55)
	std::map<std::string, std::array<double, 401>> flame_glows; // (Stage 82) each lit burner's metals' light, by its id
	struct FlameField { // (Stage 313) each lit burner's flame's field, at its parameter, and its hash
		flame_field::Point param{ -1.0 };
		double gap = -1.0; // (Stage 320) its floor's gap (0: none)
		int over = flame_field::FREE; // (Stage 648) what stands over it
		uint64_t hash = 0;
		flame_field::Field field;
		bool moving = false; // (Stage 314) whether it has a cycle (any harmonic not none)
	};
	std::map<std::string, FlameField> flame_fields;
	// (Stage 588, GAME_SPEC §12.5 "A flame comes and goes", SM1) a flame as it is drawn: its level (a Bunsen's valve, a
	// spirit burner's burning) and its light come to the lab's over FLAME_S of the lab's clock, as the gas left in the
	// barrel burns out or a lit flame spreads over the mouth; the lab's heat is the lab's
	static constexpr double FLAME_S = 0.25;
	// (Stage 1014, SM1) and its drawn temperature, which its soot glows by, follows the lab's at no more than this a
	// second of the screen's time (the view's clock jumps a whole step of the lab's at once; a kindling flame's gas heats
	// by tens of kelvin from one step to the next)
	static constexpr double FLAME_EASE_K = 1000.0;
	struct FlameShown {
		double level = 0.0, on = 0.0;
		double air = 0.0; // (Stage 1931) its air's opening as drawn: its collar's, or its valve's
		double celsius = 0.0, screen_s = 0.0; // (Stage 1014) as drawn, and the screen's time it was last brought to
		int64_t at = -1; // the lab's tick it was last brought to (none: as the lab has it)
		bool shows = false; // whether the lab had it burning then
		ItemView lit; // as it last burned: going out, it is drawn as that, not as what is capped or shut
	};
	std::map<std::string, FlameShown> flames_shown;
	struct CloudField { // (Stage 369) each vessel's steam: its cloud at what its mouth sends out (rounded), and its key
		uint64_t key = 0;
		cloud::Cloud cloud;
		bool moving = false;
		cloud::Settle settle; // (Stage 664) the source as it is drawn, and the view's ticks it was last asked at
		int64_t at = -1;
		cloud::Source shown; // (Stage 706) that source, as this frame draws it (its vessel's shimmer reads its gases)
		shimmer::Pool pool; // (Stage 721) its heavy gas's layer over the bench, and the view's ticks it was last stepped at
		int64_t pool_at = -1;
		std::vector<std::pair<int32_t, double>> pool_excess; // (Stage 813) what its pool holds over the room's, as it landed
	};
	std::map<std::string, CloudField> cloud_fields;
	// (Stage 813, T-SMELL-6) each open mouth as the plumes' reader takes it (lab/gas_share.hpp), as the last frame placed
	// it, and the screen's pixels a metre there
	std::vector<gas_share::Emitter> gas_emitters;
	float gas_px_m = 0.0f;
	std::map<std::string, OpticsPrint> prints; // (Stage 345) each vessel's print as the pass is given it (its body's own)
	// (Stage 902) when the screen first showed each vessel's crack (its clock, s; one made before its first look, long
	// before), and whether it has looked yet
	std::map<std::string, double> crack_seen;
	bool cracks_looked = false;
	// (Stage 401) each piece's print in its own frame, by the piece (glass::find's: the table's, for the program's life)
	// and its print's scale: made once, not at every frame (a burette's fifty marks and their numbers)
	std::map<std::pair<const glass::Vessel *, double>, std::vector<print::Stroke>> print_cm;
	std::map<std::string, std::vector<std::pair<double, double>>> flame_spikes; // (Stage 82) and where it spikes
	// a thermal camera's (Stage 48): its search, what it last read, the span it shows, what its screen is given
	struct CameraState {
		ThermalSearch search;
		ThermalFrame searched;
		bool searching = false;
		ThermalReading last;
		double hottest_c = 0.0, coldest_c = 0.0, centre_c = 0.0;
		ThermalSpan span;
		ThermalOverlay overlay;
		OpticsRelay relay;
	};
	std::map<std::string, CameraState> cameras;
	mutable std::deque<OpticsRelay> relays_at_view; // (its relay at the view: the scene points at these)
	mutable std::deque<OpticsPrint> prints_at_view; // (Stage 345) each print where the view puts it (a deque: its bodies point into it)
	static constexpr int CAMERA_READS = 600; // a frame's reads of the scene for a camera's search
	// a camera's frame in hand (Stage 48): which camera's, and where on it the pointer took it
	int framing = -1;
	bool frame_in_hand = false;
	float frame_dx = 0.0f, frame_dy = 0.0f;
	OpticsScene reading;
	double reading_ms = -1.0e30;
	static constexpr double PROBE_BUDGET_MS = 2.0; // a frame's time for the probes' rays, all of them
	static constexpr int64_t PROBE_RAYS_MOST = 16384; // and at most these (a frame's on a clock that does not move)
	static constexpr double READING_EVERY_MS = 100.0; // the scene they read, made again at most this often while they rest
	// the pointer
	float px = 0, py = 0;
	bool down = false;
	int drag = -1; // the item in hand
	// (Stage 647) where the hand holds what is in it: at the pointer; while the pour panel asks what to do with it, where (the pointer is then the panel's, in the screen's pixels, not the room's)
	// it was let go over the other (the pointer is then the panel's, in the screen's pixels, not the room's), until it is
	// put down from there or the pointer is the room's again
	// The pointer is the room's where the room takes it; where something else over the view does (a view's button, a
	// panel, the notebook), px and py are the screen's pixels there, and what is in hand, drawn in the room, was laid out
	// from them as if they were the room's: the hand's point is the room's wherever the view is (hand_px, hand_py)
	bool hand_held = false;
	std::string home_in; // (Stage 1803) the vessel what is in hand was taken out of: no square of its own to wait on while the chips ask; let go with no place given, it goes down into it again
	bool home_after = false; // (Stage 1803) held for chips its let-go opened: shut with nothing chosen, it goes back where it was
	float held_x = 0, held_y = 0, hand_px = 0, hand_py = 0;
	double held_since = -1.0e9; // (and over HAND_S from then, its foot to over the other's mouth)
	float hand_x() const { return hand_held && drag >= 0 ? held_x : hand_px; }
	float hand_y() const { return hand_held && drag >= 0 ? held_y : hand_py; }
	std::vector<ItemView> streams; // the pours' streams, this frame's (Stage 27): bodies of the pass, each a column of its liquid
	std::vector<OpticsTube> stream_tubes; // (Stage 172) and each one's shoulder at its lip: a bent column, a path's
	// (Stage 97) the glass tubing's, this frame's: each one's glass with what lies in it, and its path for the optics
	std::vector<ItemView> tubing_glass;
	std::vector<OpticsTube> tubing_tubes;
	float grab_x = 0, grab_y = 0; // where in it it was taken
	int anchor_c = 0, anchor_r = 0; // the square of its footprint under the pointer
	float anchor_shift = 0.0f; // (Stage 557) where it was drawn from its footprint when it was taken: an instrument's middle
	float press_x = 0, press_y = 0; // where the button went down
	int mods = 0; // Ui::Mod: the keys held with the pointer
	// the selection (§13.1): what was chosen, in order; `selected` is the last of it
	std::vector<int> group;
	bool marquee = false; // a rectangle being drawn from (press_x, press_y)
	bool moved = false;
	// carried (§13.1, Stage 27; asked for by the user, 2026-11-22): a click picks an item up, and it follows the
	// pointer, no button held; the next click puts it down, or, over a vessel it can pour into, pours while held
	bool carrying = false;
	void snap_to_mark(float x, float y, const ItemView &v, int &col, int &row) const; // (Stage 1559) a drop on a tape
	bool hand_carry_on = false; // (Stage 1559) whether the last frame carried: a new carry clears hand_refused
	std::set<std::string> hand_refused; // (Stage 1559) what the lab refused to lift or set down in this carry: asked once
	std::unique_ptr<TutorialRecorder> tutor_rec; // (Stage 234) a tutorial being recorded: every press and key, named
	// (Stage 560, GAME_SPEC §13 Shaken by hand) a shut vessel in hand, moved quickly up and down: where the hand was of late (s,
	// cm), what power its motion was last given the lab as, W/kg (0: not shaken), and a key's steady shake, how long it has
	// gone and has yet to (s)
	struct Shaking {
		std::string who, next; // what is shaken; what a key was last pressed for
		std::vector<std::array<double, 3>> seen;
	double m_s2 = 0.0; // (Stage 1637) the carry's acceleration as the lab was last told it, m/s^2
		double at_s = 0.0, w_kg = 0.0;
		double key_since = 0.0, key_left = 0.0;
		// (Stage 1637) which motion the key's clock is running for: an OPEN vessel is carried hard and spills, a shut one
		// is stirred. A stopper put in, or taken out, under a running shake ends it -- the clock belongs to the motion
		bool key_open = false;
		bool standing = false; // a key's shake of what stands, not of what is in hand (that ends as it is put down)
		bool asked = false; // a tutorial's step asked for it since it was picked up: it may be put down where the hand likes
	} shaking;
	static constexpr double KEY_M_S = 1.6, KEY_PER_S = 4.0; // (the command's own)
	// (Stage 1637) the most acceleration the lab is told of, m/s^2: the `shake` command's own bound, about 2 g. A hand's
	// hardest shake is nearer 4 g (2 pi KEY_PER_S KEY_M_S), and is cut to this, which makes the spill smaller and not the
	// same: a 50 mL beaker holds 21.4 mL at 2 g and 7.0 at 4 g. A named simplification; the bound stands as written
	// (Stage 1637) the most a hand is taken to accelerate a vessel it carries; the key uses it, the pointer no longer does
	static constexpr double MOST_M_S2 = 20.0;
	bool shakes_by_hand() const; // whether what is in hand could be shaken (shut or not)
	int key_shakes() const; // what S shakes: what is in hand, or with nothing in hand the one vessel chosen (-1: nothing)
	bool shake_asked() const; // whether a tutorial's step, if one leads, asks for a shake
	bool shake_key(); // S pressed: a second more of it; false: nothing to shake
	void shake_frame(double seconds);
	void shake_give(double m_s, double per_s);
	void carry_give(double m_s2, double for_s);
	void carry_ends(); // (Stage 1637) the carry over: the lab told, not a gesture made // (Stage 1637) an OPEN vessel in hand: how hard it is being accelerated
	float shake_offset(int index) const; // how far a key's shake has it from the hand, or from where it stands (over it), px down
	bool putting_down = false; // a press while carrying: its release puts it down
	// A press over a vessel: a pour by hand (Stage 27; Stage 31). What is in hand goes from the hand to where its
	// lip is over the other's mouth, and turns about its lip while the button is held; let go, it turns back
	// upright and comes back to the hand. `tilt`: its share of the full tilt; `eased`: how far from the hand
	// (0) to the pouring place (1); `pour_side`: the lip it pours from, the one nearer the other's axis.
	bool pouring = false;
	int pour_over = -1, pour_side = 1;
	// (Stage 1338, Playtest) pressed over another vessel as the last pour comes back: what it goes to once it is back in
	// the hand, the button still held there (a press while it comes back is the last pour's again only over its own)
	int pour_next = -1;
	bool begin_pour(int target); // a held pour over the target begun from the hand (false: the lab refused it)
	double tilt = 0.0, eased = 0.0;
	// (Stage 174, GAME_SPEC §13, A hand's pace; the user, 2026-12-05: "I want pours to take 5 lab seconds from the
	// moment I press the mouse button ... the approach to make the surface meet the lip ... as quick as possible
	// without being jarring to look at, not in lab time - but animation time ... Same when releasing the pour"; "The
	// different animation phases make the vessel jerk around horizontally and angularly") A hand's pour in four
	// moves, each begun where the last left the vessel and at the speed it was turning and moving then:
	// - Approach, by the screen's clock: from the hand to the pouring place and turned on to where what it holds first
	//   leaves its lip (Lab::pour_starts), fast at first and slowing as it arrives (`approach_share`), MOVE_SECONDS
	//   for the whole way (a part of the way in less: its root)
	// - Pours, by the lab's clock: the plan below, its tilt followed as a hand follows what it means, critically
	//   damped at FOLLOW_RATE (no jump in how fast it turns: into its full tilt too), never back while the button is
	//   held
	// - Return, by the screen's clock: upright and back to the hand, slow from where it poured and faster after
	//   (`return_share`, the approach's mirror)
	// - (Stage 345) Waits, by the lab's clock: at the pouring place, nothing meant to run (what ran dies away as Back's
	//   does, the vessel staying), until the pour bar's target has held for its second; then Pours to it
	enum class Hand { Approach, Pours, Return, Waits };
	Hand hand = Hand::Approach;
	// (Stage 1673; the user, 2026-12-27, play note 8: "pouring should be twice as fast in all aspects, the waiting period
	// before pouring, and the pouring duration itself") the one pace of a hand's pour, its wait and the tap's: each time
	// below is its old one over it: the lab's clock runs POUR_PACE times as fast while a hand pours (`clock_speed`), as at
	// the speed key, so the plan's five seconds and the way back are the lab's own and keep their shape; the screen's waits
	// (the bar's second still; the chips' rest keeps its 0.3 s) are over it
	static constexpr double POUR_PACE = 1.0; // (Stage 1754: the pace is gone, one turn of the hand a frame; kept as the factor 1 of the screen's waits)
	// (Stage 1673) a frame of a hand's pour is one turn of the hand, then the lab's steps, in ONE batch: the turns after
	// the first are worked out at once from the state carried forward (`carry_ml` poured, `carry_flow` meant, the plan's own time),
	// and each one's command waits in `mids` for its round's place among the steps (a round r of `mid_rounds` at r/rounds of the frame's ticks)
	struct Mid {
		int round;
		std::string text;
	};
	std::vector<Mid> mids;
	int mid_rounds = 1;
	double carry_ml = 0.0, carry_flow = -1.0, turn_flow = 0.0, turn_lab_s = 0.0;
	double steps_share = 1.0;
	int64_t mid_ticks = 0; // the ticks the frame owed when its turns were placed (a cut frame's replay places them as it did)
	bool prev_down = false; // (Stage 1673) the last frame's button and aim over another vessel: the let-go's own frame is the first they change in
	int prev_next = -1; // (a pour's frame near its mark runs one round: the share of its ticks)
	static constexpr double MOVE_SECONDS = 0.5, FOLLOW_RATE = 12.0;
	// (Stage 1739; Judge: one law with one number) the let-go's way back turns at a held acceleration, in tilt (1 = about 119 deg) a screen second squared: 13 is
	// about 1550 deg/s^2, the 100 deg upright in about 0.5 s, and the way to the hand 24 (the user, 2026-12-29T20:38:42Z: "half a second even"; the limits on the
	// frames' changes are the game's before the stage; the whole way 0.55 s); a press inside it takes the same (it slows, stops, goes forward again)
	static constexpr double LETGO_TURN_ACCEL = 13.0;
	static constexpr double LETGO_HAND_ACCEL = 24.0;
	static constexpr double HOLD_BELOW = 5.0e-4; // (Stage 1754: the share of full tilt, under where the lip first lets anything go, at which a stopped pour is held: 0.07 of a degree)
	static constexpr double POUR_AGAIN_SECONDS = 0.66; // (Stage 1739, Judge: a press again pours within 45 frames) the longest a press again takes the let-go's own ease back to the pouring place
	double go_tilt = 1.0; // where what it holds first leaves its lip, the approach's end
	double tilt_v = 0.0; // how fast it turns in the lab's moves, a share of the full tilt a second of the lab's clock
	// a move: its screen seconds gone and its length, where it began and how fast it turned and moved then (a share a
	// screen second), the tilt it goes to; and how fast it turns and moves now
	double move_s = 0.0, move_long = 0.0, move_tilt = 0.0, move_eased = 0.0, move_tilt_v = 0.0, move_eased_v = 0.0, move_to = 0.0;
	double move_v = 0.0, move_ev = 0.0;
	// how far past its lip its stream comes down, as the hand has it (cm): it follows the stream's reach as it follows
	// its tilt, critically damped on the lab's clock, so that a step in what runs (a lip's film taking hold of its last
	// drops, a stream's last length leaving it) moves neither the vessel nor what is falling from it by a jump
	double reach_cm = 0.0, reach_v = 0.0, reach_goal = 0.0; // (Stage 1754: the goal the reach follows, itself lagged: its first drop's jump is no step in the hand's acceleration)
	// (Stage 1673; Judge, on the user's behalf, 2026-12-28: "the hand's hand-over from the approach to the pour is what a player sees as a
	// jerk, so it is mended") the plan's first tilt is not where the approach left the vessel (the plan is already a fifth of the way in): the
	// follower's target is eased from where the vessel stands to the plan's over RAMP_S of the lab's clock (linearly), so the vessel's
	// turning has no step in how fast it speeds up where the pour begins; `ramp_s` the lab seconds of this pour's, `ramp_tilt` where it began
	static constexpr double RAMP_S = 0.25; // (measured: 0.2 leaves the 240 mL bottle's turn at 11.6 deg/s a frame at 45 a second, over 10; 0.3 its flow's steepest at 5.0 of the 96 mL/s, over 4.8)
	double ramp_s = 0.0, ramp_tilt = 0.0;
	bool ramp_due = false; // a pour is eased in once where it begins: at the approach's end, and where the bar's wait ends and it goes on (Waits to Pours)
	double aim_tilt = -1.0; // (Stage 207) the tilt its law gave the rate it meant a moment ago: where to look first
	double lead_cm(int index) const; // the reach of its stream as the lab's model has it now (lab/stream.hpp), cm
	void hand_frame(double seconds); // the frame's turn and move of a vessel poured by hand
	void begin_move(Hand goal, double rate, bool soft = false);
	bool soft_move = false, soft_skip = false, go_hand = false; // (Stage 1739: the move in hand is the let-go's ease)
	// (Stage 174, GAME_SPEC §13, A hand's pace; the user, 2026-12-04: "a full pour from any vessel with any liquid
	// quantity should take 5 seconds of lab time until no liquid comes out ... starts slow, increases for 2.5 seconds,
	// then decreases for 2.5 seconds until empty"; 2026-12-05: "from the moment I press the mouse button") The hand
	// pours all that is in it in POUR_SECONDS of the lab's clock from the press: the rate it means at each moment a
	// smooth step up over the first half and down over the second (`pour_means`, mL/s, of what was in it as it was
	// pressed), the vessel turned to the tilt its law gives that rate at (Lab::pour_tilt). `pour_since`: the lab's
	// seconds since the press (under nought: not held); `pour_ml`: what was in it then.
	// (Stage 1754; the user, 2026-12-30, "Yes to way 2 for pouring, at 1.5 seconds"; the half second to aim comes before it) the plan: 1.5 screen
	// seconds from the end of the aim to the last drop, a pour's own plan, in the lab's clock (PLAN_S); the aim is the first half second
	static constexpr double PLAN_S = 1.5 * POUR_PACE;
	// (Stage 1754, a test's only: Ui::set_pour_plan_for_test) the plan's length and the clock's pace a hand's pour runs at; as opened the user's 1.5 s at 1x, held by a test; no command, setting or save reaches them
	double plan_len = PLAN_S, test_pace = 1.0;
	static constexpr double POUR_SECONDS = 4.0 * POUR_PACE; // (the press to the end: the aim, MOVE_SECONDS, and the plan)
	double pour_since = -1.0, pour_ml = 0.0;
	// (and what is behind or ahead of that plan is made up over POUR_CATCHES seconds: by the pour's end all of it is
	// out but what its lip keeps)
	static constexpr double POUR_CATCHES = 0.25;
	// (Stage 345, GAME_SPEC §13, To a mark) a segment of a pour leaves `pour_to` mL in it (0: all of it out, as a pour
	// was before): what it pours is what was in it at the segment's start over that, in the same five seconds
	double pour_to = 0.0;
	// the flow the plan means this turn, mL per lab second (Stage 1754): one smooth bell over the plan's seconds (pour_plan.hpp), at the end what is left but never
	// beyond the line; `plan_prev` the last turn's, `plan_t0` where in `pour_since` the plan began
	double hold_tilt = -1.0; // (Stage 1754, Judge 2026-12-31: once a plan has run its length, the tilt below which nothing leaves, liquid or solid: the hand holds there, eased to it from the stop's tilt)
	double wait_flow = -1.0, wait_v0 = 0.0, plan_prev = 0.0, plan_t0 = -1.0, pour_flow_now = 0.0, plan_left0 = 0.0, plan_told = -1.0;
	// (Stage 1849 A) Stage 1673's old pour, whole: 4 s of the screen at twice the lab's clock, no plan. Kept, until part B, for a heap with no liquid over it, a line under the bed's top, or all of it. Decided at the press
	bool legacy_pour = false;
	double lab_kept = 1.0; // (Stage 1754) the share of the last frame's asked ticks the lab ran: the plan counts the lab's own time, 1.5 s of it, the line always reached (the user, 2026-12-30: time and line strict, 1x at most; Judge 2026-12-31)
	double plan_flow(double left_ml, double dt) {
		if (test_pace != 1.0 || legacy_pour) {
			return pour_means(left_ml); // (a test's only, Ui::set_pour_plan_for_test: Stage 1673's flow, main's, for the cases that judge the drawing at it)
		}
		if (pour_since < MOVE_SECONDS) {
			plan_prev = 0.0; // (the aim: the hand's half second to where its liquid first leaves its lip; the plan's 1.5 s begin where it ends)
			return 0.0;
		}
		if (plan_t0 < 0.0) {
			plan_t0 = std::max(pour_since, MOVE_SECONDS);
			plan_prev = 0.0;
		}
		const double measured = std::max(left_ml - pour_to, 0.0);
		if (plan_told < 0.0) {
			plan_left0 = measured; // (what the plan began with; what it has told since is counted below)
			plan_told = 0.0;
		}
		// (Stage 1754, the judge, 12-31: what is told and drawn is the plan's own bell; the lumps of the lab's whole steps stay in the
		// bookkeeping: the plan's left is what it began with less what it has told, kept to what the lab has, the measured left, only where the two part by
		// more than a fiftieth of the start's or at the last 0.1 s, so the sum closes at the line)
		const double told_left = std::max(plan_left0 - plan_told, 0.0);
		// (Judge, 2026-12-31) corrected all along, not switched at the end: from the plan's middle the told left is scaled by what the lab has of it (measured over told, held to 0.8 to 1.25), so the flow follows
		// the bell and no switch is left to jump at; only the last two frames take the measured left, to close at the line
		const double tau = plan_len - (pour_since - plan_t0);
		const bool last = tau <= 2.0 * dt * (1.0 + 1e-6);
		const double factor = pour_since - plan_t0 >= 0.5 * plan_len && told_left > 1e-9 ? std::min(std::max(measured / told_left, 0.8), pour_bell((pour_since - plan_t0) / plan_len) > 0.9 ? 1.07 : 1.25) : 1.0;
		// (Stage 1754, the judge 2027-01-01) what the lab has not yet taken out when the plan has told all it meant (2 % of the start at 120 frames a second, 4.8 of
		// 240.9 mL: the lab's lag by a frame's tilt) is paid over the plan's second half, each step, its share rising smoothly to the whole at the end, and not in the last two
		// steps: one plan at every frame rate, its last step no more than what stands over the lip
		const double ahead = std::min(std::max(((pour_since - plan_t0) / plan_len - 0.5) / 0.5, 0.0), 1.0), share = ahead * ahead * (3.0 - 2.0 * ahead);
		const double told_scaled = told_left * factor;
		const double left = last || std::fabs(told_left - measured) > 0.02 * plan_left0 ? measured : told_scaled + share * (measured - told_scaled);
		const double flow = pour_plan_flow(left, pour_since - plan_t0, plan_len, dt); // (one bell, whatever the vessel: pour_plan.hpp)
		plan_told += flow * dt;
		plan_prev = flow;
		return flow;
	}
	double pour_means(double left_ml) const {
		const double len = test_pace != 1.0 || legacy_pour ? 8.0 : POUR_SECONDS, half = 0.5 * len, on = std::min(std::max(pour_since / half, 0.0), 1.0), off = std::min(std::max((len - pour_since) / half, 0.0), 1.0);
		const double at = std::min(on, off), poured = std::max(pour_ml - pour_to, 0.0);
		// what the plan has out by now: the step's own integral, up and then down
		const double out = pour_since < half ? on * on * on - 0.5 * on * on * on * on : 1.0 - (off * off * off - 0.5 * off * off * off * off);
		return std::max(poured / half * at * at * (3.0 - 2.0 * at) + (left_ml - pour_to - poured * (1.0 - out)) / POUR_CATCHES, 0.0);
	}
	// (Stage 345, GAME_SPEC §13, To a mark; the user, 2026-12-08) The pour bar: pressed over a vessel, a column in mL
	// stands with its foot at the press (`bar_x`, `bar_y`, the layout's pixels), BAR_PX tall for what the vessel holds to
	// its brim, linear in mL; the pointer's height on it is what is to be left in the vessel (`bar_ml`, true mL), drawn
	// to the vessel's own marks within SNAP_PX. Held there STILL_S of the screen's clock (`bar_still_s`: since `bar_ml`
	// last changed), the pour runs to it; moved, it waits again. (Stage 475) Every pour has a bar: its volumes are what
	// the vessel holds as its marks read it (ItemView::held_ml: its liquids over its bed, the bed's gaps and all).
	bool bar_on = false;
	float bar_x = 0, bar_y = 0; // the press on the screen
	float pointer_screen_x = 0; // (Stage 738: the chips are pressed at the screen's point)
	float pointer_screen_y = 0; // the pointer's height on the screen, as last given (the bar follows a move of it)
	double bar_ml = 0.0, bar_still_s = 0.0;
	static constexpr float BAR_PX = 300, BAR_W = 28, BAR_WIDE = 24, BAR_SIDE_GAP = 8, BAR_FULL = 2 * BAR_W + BAR_SIDE_GAP, BAR_GAP = 18, SNAP_PX = 6, BAR_LABELS = 40, BAR_WRITE = 120;
	static constexpr uint32_t BAR_FRAME_HOVER = 0x464c54ebu, BAR_FRAME_POUR = 0xe6e8ebffu; // (Stage 1832: the bar's outline in one place; stage B makes it one colour, the dark, by the user's words of 2027-01-01)
	static constexpr uint32_t BAR_WRITING = 0xffffffff, BAR_EDGE = 0x000000ff; // (the user, 2026-12-09: white edged in black)
	static constexpr double STILL_S = 0.5; // (a person's stillness, the screen's clock: as at twice the pace it was 1 / 2)
	// within this of its target what is in it is at it (mL): a segment begins only for more
	static constexpr double BAR_NEAR_ML = 0.05;
	// the bar's colours, from the bottom up: its liquid's layers as the pass has them (captured where the scene is made)
	std::vector<uint32_t> bar_colours;
	// (Stage 381, GAME_SPEC §13, To a mark; the user, 2026-12-09) The target bar, the pour bar's companion: the vessel
	// poured into, as the pour bar is the vessel in hand, its target line what it will hold after the pour
	// (`into_expected`: what it held at the press and what the pour moves, added). (Stage 1685) The two bars stand as pairs stacked about
	// the press, the pouring vessel's above it and the target vessel's below it. The pointer's height says which it drives
	// (`bar_target`), once it has left the press's height by more than SNAP_PX (`bar_armed`: a hand's shake is no choice).
	// (Stage 1736) a bar's rails: the pour's regions, each volume where the bar's liquid stands for the amount poured p: `pours` the vessel in hand's
	// (its level falls from `base` as p), the target's (rises from `base`)
	struct RailSpec {
		lab::PourRange range;
		double base = 0.0;
		bool pours = true;
	};
	static constexpr double RAIL_DROP_ML = 0.05; // (the least poured where the lab gives no drop: Stage 1709's BAR_NEAR_ML, the bar's own resolution)
	static constexpr uint32_t RAIL_GREEN = 0x3cc060ffu, RAIL_YELLOW = 0xf0d428ffu, RAIL_RED = 0xf05a5aff;
	static constexpr float RAIL_W = 6.0f, RAIL_PAD = 40.0f, RAIL_STUB = 10.0f;
	struct Bar {
		float left = 0, foot = 0; // the screen's pixels: its left side, its foot (nothing in it)
		int out = 1; // the side it is written on, away from its vessel: 1 its right, -1 its left
		int item = -1; // the vessel it is a view of
		double capacity = 0.0, scale = 1.0; // to its brim, true mL; its print's scale
		const glass::Vessel *g = nullptr;
		bool titles_left = false; // (Stage 1798: the hover bar opened on its vessel's left: its titles stand on its outer side)
		float titles_w = 0; // (Stage 1798) the width its titles and tags really take beside it (0 where it has none)
		Rect zone() const { const float r = titles_w > 0.0f ? 8.0f + titles_w : 0.0f; return Rect{ titles_left ? left - r : left, foot - px, full() + r, px }; } // (what it and its titles really cover)
		float wide = 0; // (Stage 1798) the hover bar's columns are wider by this, for a tag each
		float w() const { return BAR_W + wide; }
		float full() const { return 2.0f * w() + BAR_SIDE_GAP; }
		float px = BAR_PX; // (Stage 779) its height: a pour's BAR_PX, a card's what the card holds
		float y_of(double ml) const { return capacity > 0.0 ? foot - static_cast<float>(ml / capacity) * px : foot; }
		double ml_at(float y) const { return static_cast<double>(foot - y) / px * capacity; }
		float top() const { return foot - px; }
		Rect box() const { return Rect{ left, foot - px, w(), px }; } // (the mL column)
		// (Stage 1665) the writing's room left of the mL column: BAR_WRITE (a note's 40 px in, its 75 px of words)
		Rect pair() const { return Rect{ left, foot - px, full(), px }; } // (Stage 1665) both columns
		bool marked() const { return g != nullptr && g->zero <= 0.0 && !g->syringe; } // (its marks are its volumes)
	};
	std::map<int, bool> slot_bed; // (Stage 1798) by item: its bar's lowest slot holds the bed (its solids), not the liquid over it
	std::map<int, std::vector<int>> slot_layers; // (Stage 1665) by item: the layer each slot of its bar's layers' column held as last painted
	std::vector<std::pair<int, Bar>> hud_bars; // (the cards' bars drawn last, by their item)
	std::map<int, std::string> bar_told; // (Stage 1798: the words a card's bar writes beside its layers, by item, of the last frame drawn: the tree tells them)
	std::vector<std::pair<int, Bar>> hud_bars_last; // (Stage 1798: the last frame's, for the tags painted before the cards: they ease away under a bar)
	size_t focus_cards_from = 0, focus_cards_to = 0; // (Stage 1773) the draw commands of the hover cards, drawn once, the guide's commands rotated after them (a frame round a panel stays on top)
	bool bar_armed = false;
	// (Stage 1693, Judge 2026-12-28) the height the aim held stands for: while a hand's pour to a mark runs, a pointer within BAR_BAND_PX of it
	// is the hand's shake, not a new aim (the liquid already poured cannot come back); further, the aim comes up to BAR_LAG_PX behind the pointer, without a step; one that stands inside it BAR_DWELL_S is meant
	float bar_dwell_y = 0.0f;
	double bar_dwell_s = 0.0; // (Stage 1693: how long the pointer has stood inside the band, off the aim)
	static constexpr double BAR_DWELL_S = 0.25;
	float bar_aim_y = 0.0f;
	bool bar_aim_held = false;
	static constexpr float BAR_BAND_PX = 1.1f, BAR_LAG_PX = 0.5f; // (out of the band the aim comes to half a pixel behind the pointer: the line under it to 1.5 px, as Stage 1678's tests hold it)
	double from0 = 0.0, into0 = 0.0; // what the vessel in hand and what it pours into held at the press, true mL
	std::vector<uint32_t> into_colours; // the target bar's, as `bar_colours`
	std::map<std::string, std::pair<std::vector<uint32_t>, uint32_t>> card_colours; // (Stage 779) each card's bar's, and its bed's, by its vessel
	// (Stage 475) each bar's bed, its settled solids' colour as the flat picture's sediment (none known: a sand's)
	static constexpr uint32_t BED_COLOUR = 0xb8b0a0ffu;
	uint32_t bar_bed = BED_COLOUR, into_bed = BED_COLOUR;
	static constexpr float POUR_VEIL = 0.25f, VEIL_EASE_S = 0.25f; // (Stage 1685) a running pour's bars' share of their alpha, and the ease to it
	bool pour_layers = false; // (Stage 1685) the pointer on the layers' side of a pour's centre line: kept until it is SIDE_PLAY_PX past the line the other way (`side_follow`)
	static constexpr float SIDE_PLAY_PX = 5.0f; // (more than a hand's 3 px of shake)
	// (Stage 1757, the user, 2026-12-29: "the bar nearest the cursor at full opacity, the other three at 50 %") each of a pour's four bars' veil:
	// [0 the pouring vessel's pair, 1 the target's][0 its mL column, 1 its layers' column], eased to `veil_goals()` on the screen's clock
	float bar_veil[2][2] = { { 1.0f, 1.0f }, { 1.0f, 1.0f } };
	double bar_veil_at = 0.0;
	// (Stage 1757) a bar's going at the let-go: the last frame's pair of pour bars (their commands, polygon points and words) stands over `bars_gone_level`
	// 1 to 0 on the screen's clock, no frame changing it by more than 5 % (SM1): where the bars once vanished in a frame
	struct GhostCmd {
		DrawCommand c;
		std::string text;
		std::vector<float> points;
	};
	std::vector<GhostCmd> bars_gone;
	float bars_gone_level = 0.0f;
	double bars_gone_at = 0.0;
	View bars_gone_view; // (the kept pair's view and vessels: another view or other vessels, and it is dropped at once)
	std::string bars_gone_from, bars_gone_into;
	Rect bars_gone_rect{ 0, 0, 0, 0 }; // (Stage 1830, Fl-3) the kept pair's rectangle as the faint pair's is, and the height of its foot: a press in it in the hand's way back is at that height
	float bars_gone_foot = 0.0f;
	bool bars_gone_takes(float x, float y) const; // the kept pair stands (drawn as it goes) and the point is in its rectangle above its foot
	int64_t bars_gone_step = 0; // (the lab's step it was kept at: the lab put back before it, an undo or a load, and it is dropped)
	bool bars_gone_same() const; // the pair that stands is of the kept one's vessels, in its view
	void bars_gone_follow(size_t from);
	bool pour_target = false; // (Stage 1757) the pointer nearer the target's pair: the press line's side, kept until it is SIDE_PLAY_PX past it the other way (`side_follow`)
	float solid_lift = 1.0f; // (Stage 1757) the target's line and words, pressed again while the last pair goes: from the ghost's level to whole, on the veil's step
	static constexpr float NEAR_VEIL = 0.5f; // (Stage 1757) the bars not nearest the pointer, while nothing runs
	static constexpr float BAR_STACK_GAP = 14.0f; // (Stage 1685) the margin each pair keeps from the press
	void bar_stack(float &left, float &y) const;
	std::optional<Bar> pour_bar() const;
	// (Stage 1745) the pouring vessel's pair before the press: held over a vessel it can pour into, its chips (not pinned) shown, the pair stands faintly
	// where the pointer rested (bar_x, bar_y), in place of the grey card; the target's pair comes at the press
	bool faint_bars() const;
	bool pair_takes(float x, float y) const; // (Stage 1745) a pointer's press at this screen point is the faint pair's: never a key's
	std::optional<Bar> faint_bar() const;
	float faint_level = 0.0f; // its ease in and out (SM1), on the screen's clock
	double faint_at = 0.0;
	bool faint_kept = false; // (the press that follows keeps the pair where it stands)
	std::string faint_last_id; // (the item faint_last stood for: dropped if the index now names another)
	std::pair<size_t, size_t> bar_wedge_cmds{ 0, 0 }; // (the last bar's snap wedges: eased in at the press like its rails)
	std::pair<size_t, size_t> bar_rail_cmds{ 0, 0 }; // (the last bar's rails, and its solid ranges: the press's ease leaves the one out, the other whole)
	std::vector<std::pair<size_t, size_t>> bar_solid_cmds;
	void begin_bar_press(); // (Stage 1745: the one start of a bar's press: bar_press_y, bar_armed, bar_still_s, bar_aim_held)
	float bar_press_y = 0.0f; // (Stage 1745: the press's own height, which the shake guard measures from)
	std::optional<Bar> faint_last; // (the last pair it stood as: drawn while it eases out)
	float press_ease = 1.0f; // (from the press that kept the pair: the pouring pair 62 % to whole, the target's pair in, over VEIL_EASE_S)
	double press_ease_at = 0.0;
	float rest_x = 0, rest_y = 0, ptr_x = 0, ptr_y = 0, hold_ox = 0, hold_oy = 0; // (the pointer's room point; the cup's offset from it while the pointer is on the bars: it stays over its target)
	double hold_at = 0.0;
	float faint_aim_y = -1.0f; // (Stage 1745: the height pressed on the faint pair, till the pour's bars stand)
	Rect pair_zone() const;
	bool zone_has(float x, float y) const;
	Rect faint_rect() const; // (the pair with its words and rail, padded 8 px: joined to the chips' zone while it stands)
	static constexpr float FAINT_ALPHA = 0.62f;
	std::optional<Bar> into_bar() const; // (none: what it pours into has no glass of a known shape)
	double into_expected() const { return into0 + from0 - bar_ml; }
	bool into_spills(double &over_ml) const; // the pour's expected volume past its target's brim (a powder in it taking its room)
	double bar_capacity() const; // what the vessel in hand holds to its brim, mL (0: no bar)
	double bar_scale() const; // its print's scale: a value printed stands at its true volume over it
	float bar_y_of(double ml) const; // the pour bar's height for a true volume, the screen's pixels
	float bar_target_y() const; // the target's line's height on the bar: on what the vessel holds
	float into_target_y() const; // the target bar's line's height: what it is expected to hold, to its brim
	double bar_target(float y) const; // the target at the pointer's height: true mL, drawn to a mark within SNAP_PX
	void bar_follow(float y, bool crossed = false); // the pointer at a height: the target, and the second's count again if it moved
	void bar_step(int way); // (the keys) the target to its next mark up (1) or down (-1), said
	std::vector<double> bar_stops() const; // (the keys' and the lock's) every target a mark of either bar gives, and its ends
	// (Stage 1232; the user, 2026-12-24: "pouring exactly to the line should be trivial, not a precision job") what would be
	// left in the vessel in hand with each of its layers over a boundary poured out, from the top down
	std::vector<double> bar_layers() const;
	// how near a layer's boundary the pointer locks onto it: a band of its own, wider than a mark's, so a hand pointed at
	// the line between two layers stops there (Stage 1232)
	static constexpr float LAYER_SNAP_PX = 15; // (Stage 1709: was 24; Stage 1232 aims 14 px off the line, one to spare)
	static float lock_px(const std::vector<float> &ys, size_t k); // how near to stop k (of those at heights ys) the pointer locks onto it
	void paint_pour_bar();
	// (Stage 1398, GAME_SPEC §13 water tap, held under it; ui_tap.cpp) a vessel in hand held under a water tap's spout and
	// filled to its bar's line, the pour bar's gesture with the tap the target: pressed over the tap, the vessel goes
	// under its nozzle (over HAND_S) and stands still there (hand_held); its bar beside it, the line what it is to hold;
	// held still STILL_S, the tap fills it to the line; moved, the tap shut until it holds again; let go, the tap shut and
	// the vessel back to the hand over HAND_S. Its own state, not the pour's hand (a fill has no tilt)
	int tap_fill = -1; // the tap, while a hand holds a vessel under it
	bool tap_running = false, tap_seen_open = false;
	double tap_run_to = 0.0, tap_held_at = -1.0e9, tap_left_at = -1.0e9;
	Rect tap_from{}, tap_left_rect{}; // where it was drawn as it went to the nozzle, and as it was let go
	int tap_left_item = -1;
	static constexpr float NOZZLE_GAP = 6.0f; // the vessel's mouth under the nozzle, pixels
	bool begin_tap_fill(int tap);
	void tap_fill_frame(double seconds);
	void end_tap_fill(bool tell = true); // (tell: its tap shut, if it was filling)
	std::optional<Bar> tap_bar() const;
	double tap_bar_target(float y) const;
	std::vector<double> tap_bar_stops() const;
	Rect under_nozzle(const Rect &r) const; // where a vessel drawn at r stands held under the nozzle
	// (Stage 1400, the tap track's T5, hands-free) a vessel standing under a tap, nothing in hand: its bar shown once the
	// pointer has rested on it CHIPS_REST_S (at once for the keys' focus on its square), the line where the pointer is over
	// the bar; a press there fills it to that line (`fill {tap, to_ml}`); by the keys its stop `fill:<id>` (a slider of
	// its square, after the vessel by Tab), Up and Down its line a mark (bar_step), Enter fills
	int stand_tap = -1, stand_vessel = -1, stand_hover = -1;
	double stand_hover_since = -1.0e9, stand_to = -1.0;
	bool stand_running = false, stand_seen_open = false;
	float stand_preview_y = -1.0f; // the pointer's height over its bar, the screen's (none: under nought)
	int bar_vessel() const { return tap_fill >= 0 ? drag : stand_vessel; }
	int bar_tap() const { return tap_fill >= 0 ? tap_fill : stand_tap; }
	bool stand_keyed() const { return tap_fill < 0 && stand_vessel >= 0 && kb_focus == "fill:" + id(stand_vessel); }
	int tap_over(int vessel) const; // the tap that runs into it now (-1: none)
	std::optional<Bar> bar_beside(int vessel, int tap) const;
	double bar_line(const Bar &bar, double has, float y) const; // a height on the bar, as a line locked onto its stops
	void tap_stand_frame(double seconds);
	bool stand_bar_at(float x, float y) const; // the screen's point: on its bar, where a press fills it
	bool press_stand_bar(); // a press on its bar: filled to it
	void stand_fill(double ml); // filled to ml (at or under what it holds: the tap shut)
	void tap_drawn(int index, Rect &r) const; // (in drawn) on its way to the nozzle, held there, or back to the hand
	// (Stage 1231, GAME_SPEC §13.18, D28) the bars told: each as it was last painted, a region where it stands; and once a
	// pour by hand stops, what went over and what is left, said
	struct BarSaid {
		double held = 0.0; // as its marks read, mL
		std::vector<double> bounds; // its liquids' boundaries from the bottom, its surface left out
		std::string target; // "to be left: 51 mL", "after the pour: 28 mL"
	};
	BarSaid pour_said, into_said;
	void bars_told(std::vector<a11y::Element> &out) const;
	std::string plain_name(int index) const; // an item's id as it is said: "cup c"
	double segment_ml = -1.0; // what was in it as it began to run; under nought: nothing has run since the last was said
	void say_poured(double held, double runs_ml_s);
	int layer_at_slot(int item, const Bar &bar, float y) const; // (Stage 1665) the layers' column's
	// (Stage 1678, S2c) the layers' column read by its own scale: its slots' edges, the pointer's side, the volume at a height on it
	void bar_volumes(const Bar &bar, std::vector<double> &layers, double &bed_ml) const;
	std::vector<double> bar_edges(const Bar &bar, bool *bed = nullptr, bool *air = nullptr) const;
	// (Stage 1678) the scale a pointer reads by: bar_edges as they were when a pour or a tap's fill began, held while it runs, so the
	// volume a pointer chose does not move as the contents change under it
	mutable std::map<int, std::pair<std::vector<double>, std::pair<bool, bool>>> frozen_scale;
	std::vector<double> scale_edges(const Bar&, bool* bed = nullptr, bool* air = nullptr) const;
	float layers_y_of(const Bar&, double ml) const; // (the height on the layers' column of a volume, by the pointer's scale)
	bool pointer_on_layers(const Bar &bar) const;
	void faint_follow(); // (Stage 1757) before the press: the faint pair's nearest column
	bool side_follow(); // (Stage 1685) the pour's side from the pointer's x: kept with SIDE_PLAY_PX of play either way; true if it changed
	double layers_ml_at(const Bar &bar, float y, bool lock = true) const;
	double layers_share(const Bar &bar, double ml, size_t &slot, int &kind) const;
	// (SM1) the layers' slot edges eased where the count of slots changes; the target's line eased when the pointer crosses sides
	static constexpr double SLOT_EASE_S = 0.4, CROSS_EASE_S = lab::CROSSING_S;
	struct SlotEase {
		std::vector<float> from, to;
		std::vector<uint32_t> cols, ghost; // (the colours last drawn, and those of slots poured away, collapsing while it eases)
		size_t n = 0; // (the slots it eases to; the vectors are longer while a slot collapses)
		double since = 0.0, seen = -1.0e9;
	};
	std::map<int, SlotEase> slot_ease;
	struct BarCross {
		bool side = false, wright = false; // (wright, wsince: the words' own side, a pour's pairs)
		double wsince = -1.0e9;
		double from = 0.0, shown = 0.0, since = 0.0, seen = -1.0e9;
	};
	std::map<int, BarCross> bar_cross;
	// (Stage 1757) each bar's veil goal: POUR_VEIL for all four while the poured vessel's stream runs (as say_poured counts it); else the bar nearest
	// the pointer (its pair by the press line, its column by the centre line, both kept with play) whole and the other three NEAR_VEIL; a tap's fill, whole
	void veil_goals(float (&g)[2][2]) const {
		const ItemView *poured = drag >= 0 && static_cast<size_t>(drag) < view.items.size() ? &view.items[static_cast<size_t>(drag)] : nullptr;
		const bool runs = poured != nullptr && poured->pours_ml_s + poured->drips_ml_s + poured->pours_solid_ml_s / contents::PACKING > 0.05;
		const bool pair = tap_fill < 0 && pour_bar(), faint = !pair && faint_bars();
		for (int p = 0; p < 2; ++p) {
			for (int c = 0; c < 2; ++c) {
				if (!pair && !faint) {
					g[p][c] = bar_veil[p][c]; // (no pair of the pour's stands: a bar going, a tap's fill: kept as it was, never brightened to go)
				} else if (pair && hand == Hand::Pours && runs) {
					g[p][c] = POUR_VEIL;
				} else {
					g[p][c] = p == (pour_target && into_bar() ? 1 : 0) && c == (pour_layers ? 1 : 0) ? 1.0f : NEAR_VEIL; // (no pair of the target's drawn: the pouring vessel's stands nearest)
				}
			}
		}
	}
	// (Stage 1685, the review of 1678) a bar's ease still running on the screen's clock (one painted within the last half second): at_rest
	// says so, or a frame kept short on a slow bench would crawl the ease over seconds
	bool bars_easing() const {
		float goals[2][2];
		veil_goals(goals);
		bool veiling = false;
		for (int p = 0; p < 2; ++p) {
			for (int c = 0; c < 2; ++c) {
				veiling = veiling || bar_veil[p][c] != goals[p][c];
			}
		}
		if (veiling && a11y_clock - bar_veil_at <= 0.5) {
			return true; // (Stage 1685: the veil still easing)
		}
		if (bars_gone_level > 0.0f && !bars_gone.empty() && a11y_clock - bars_gone_at <= 0.5) {
			return true; // (Stage 1757: the bars going at the let-go)
		}
		if (faint_level != (faint_bars() ? 1.0f : 0.0f) && a11y_clock - faint_at <= 0.5) {
			return true; // (Stage 1745: the faint pair easing in)
		}
		for (const auto &[item, e] : slot_ease) {
			(void)item;
			if (a11y_clock - e.seen <= 0.5 && a11y_clock >= e.seen && a11y_clock - e.since < SLOT_EASE_S) {
				return true;
			}
		}
		for (const auto &[item, c] : bar_cross) {
			(void)item;
			if (a11y_clock - c.seen <= 0.5 && a11y_clock >= c.seen && a11y_clock - c.since < CROSS_EASE_S) {
				return true;
			}
		}
		return false;
	}
	// (Stage 1787, the user's 12-31 rule) a contents title: its share of the mass, the everyday name of what weighs most, its formula small
	// and low beside it: "90 % water" with H2O; "hidden" where the bench withholds the contents; "? %" where only the strength is withheld
	struct Title {
		std::string share, name, formula;
		std::string more; // (Stage 1792) "+1": how many other substances the title leaves out (none at 100 %)
		std::string words() const { return (share.empty() ? std::string() : share + " ") + name + (formula.empty() ? std::string() : " " + formula) + (more.empty() ? std::string() : " " + more); }
		bool empty() const { return share.empty() && name.empty(); }
	};
	struct TitlePart { // (Stage 1880, F42) one entry of the title's count: a salt's ions are one, as the title says; `species` the page it opens
		std::string species, name, formula;
		double g = 0.0;
	};
	Title vessel_title(const ItemView &v, bool hint = false) const; // (hint: the "+N" of what the title leaves out, Stage 1792) // the title above a vessel's hover card
	Title contents_title(const ItemView &v, const std::vector<SubstanceView> &in, bool strength_hidden = false, int *others = nullptr, std::vector<TitlePart> *parts = nullptr) const; // by the share of the mass (GAME_SPEC 13.1); parts: every entry the title weighs, as it counts them (Stage 1880)
	static std::string share_words(double share); // "100 %" only where exactly pure (the caller); else whole per cent, 99 to under 100 one decimal, rounded down at the top
	Tags tags; // (Stage 1792) the standing tags' whole state
	bool covered_by_panels(float x, float y) const; // (Stage 1880) a panel drawn over the cards holds the point (ui_tags.cpp)
	void paint_vessel_tags(); // (Stage 1792) over every vessel at rest: its readings, its title (ui_tags.cpp)
	Title layer_title_of(const ItemView &v, int layer, int phases = 0) const; // phases: 0 all, 1 the liquid's own, 2 the solids'
	// // (Stage 1798) a layer's contents title as its card tells it (by the one rule; "hidden" where withheld)
	float title_width(const Title &t, float size) const;
	void paint_title(float x, float baseline, const Title &t, uint32_t colour, float size);
	void paint_title_in(float x, float baseline, float w, const Title &t, uint32_t colour); // (Stage 1880) in `w` px: whole, smaller, or on two lines
	void paint_bar(const Bar &bar, double target_ml, const std::string &says, uint32_t line, uint32_t frame, const std::vector<uint32_t> &colours, uint32_t bed, int outlined = -1, bool driven = false, const RailSpec *rails = nullptr, const BarOpts &opts = {}); // (Stage 1832: what a call asks of the one bar is a value of the call, `opts`; `outlined`: the view's layer, from the top, to outline: the hover card's bar alone gives it, Stage 1658)
	void bar_capture(const std::vector<OpticsBody> &bodies); // (in compose) the bars' colours
	static uint32_t ink_colour(const std::string &ink);
	const float *scene_row(int set, int which) const; // a set's row of the scene made (null: none)
	int body_set(size_t b) const; // the set of the scene's body b (-1: none)
	// (and Waits: what ran dies away over BACK_SECONDS from `back_ml_s`, as let go, at the pouring place)
	double wait_since = -1.0;
	// and back, let go (the user, 2026-12-04: "I expect the liquid to simulate as if it's tilted back, slowing down
	// with the appropriate flow at each angle"): the hand turns it back so that what runs dies away as a smooth step
	// down over BACK_SECONDS of the lab's clock, from what ran as it was let go (`back_ml_s`; `back_since` the lab's
	// seconds since; `back_tilt` where it was), the vessel following the tilt its law gives that rate at
	static constexpr double BACK_SECONDS = 0.3; // (Stage 1754: the lab's clock is the screen's now; the die-away, as Stage 1739's 0.6 s of the lab at twice its speed, 0.3 s of the screen's, within the turn's 0.55 s)
	double back_since = -1.0, back_ml_s = 0.0, back_tilt = 0.0;
	// (Stage 174) the clock's speed a key at a time, up (`way` 1) or down (-1); (Stage 1421) by 1, 2, 5 a decade
	void step_speed(int way) {
		speed = speed_now(); // (Stage 214: from where the clock runs)
		const double next = speed_key_stop(speed, way);
		speed = std::min(next, lab_view.limits.speed_most);
	}
	static constexpr float LIP_GAP = 10; // a pouring lip above the mouth it pours into
	static constexpr int STREAM_LENGTHS = 8; // a stream is drawn in at most so many lengths, each its own width
	static constexpr int DROPS_MOST = 6; // (Stage 174) so many of a tip's drops in the air are drawn, the first that left first
	static constexpr int TAILS_MOST = 6; // (Stage 174) and so many stretches of its streams in the air at once
	static constexpr int COATS_MOST = 4; // (Stage 264) and so many stretches of the stream falling from a raised foot (Stage 265: its rivulet one body)
	static constexpr double LEAVES_STILL_S = 0.05; // (Stage 264) a rivulet comes over its brim still while its last bit came over within this (a step's gaps)
	static constexpr int BROKEN_MOST = 16; // and so many of the drops a stream has broken into, from where it breaks
	// (Stage 208) two bits of a stream are one liquid on the screen where no concentration differs by more than this
	// share of the greater (a fiftieth: under what the eye tells in a thin stream)
	static constexpr double ALIKE = 0.02;
	// (Stage 172, GAME_SPEC §12.3, A stream; Stage 174: the stream's form and its path are the lab's model's,
	// lab/stream.hpp) `stream_reach`: how far from its lip's tip, the pivot it turns about, a held vessel's stream
	// comes down, across the screen (pixels): its lip as it is turned, and its stream's own reach from there (a vessel
	// turned and not yet running has the reach it will begin with).
	// how far a thread of the item's liquid, `across_cm` wide at `cm_s`, runs before it breaks (lab/drops.hpp, breaks_cm)
	static double breaks_of(const ItemView &v, double across_cm, double cm_s);
	static double stream_speed(double head_cm) { return std::sqrt(2.0 * contents::GRAVITY * std::max(head_cm, 0.05)); }
	float stream_reach(int index) const; // (the vessel in hand: by `reach_cm`)
	static constexpr double STREAM_PI = 3.14159265358979323846;
	int valve_drag = -1; // the burner whose valve is being turned
	bool collar_drag = false; // (Stage 523) its air collar, not its valve
	// (Stage 79) the syringe whose plunger's handle is held (a physical control on the bench: dragged along its barrel,
	// the hand pulls the plunger toward the pointer), and how far the handle's middle stood from the pointer when held
	int plunging = -1;
	int pressing_button = -1; // (Stage 608) a safety burner whose button the pointer holds down
	float plunge_dy = 0.0f;
	bool slider_drag = false;
	// the cabinet (Stage 48): its first row on the screen, and whether its scroll bar is held
	int cabinet_from = 0;
	// (Stage 241, GAME_SPEC §13.1) its tab (lab/themes.hpp: a theme, 0 all), the tabs it shows (a bit each: those with
	// something in them on this bench), and after the supplies its boxes hold, the parts the tab and the search leave
	// (each a DRAWN kind's index; DRAWN_KINDS the glass tubing), from its box cabinet_count on
	int cabinet_tab = 0;
	unsigned cabinet_tabs = 1;
	std::vector<int> cabinet_parts;
	int cabinet_count = 0;
	// (Stage 246, GAME_SPEC §13.1 Supplies) the cabinet's entry chosen with the right button, whose description the
	// readout shows (lab/about.hpp) under what it shows of it: item:<supply>, drawer:<part>, tubing:new; none, empty.
	// Any other press lets it go
	std::string about_of;
	// (Stage 61) Supplies (the cabinet's place on the screen) and Storage (the outbox): where the supplies begin among
	// the screen's items (after the lab's own: each one the cabinet shows, as a copy of it is when taken out); Storage's
	// first slot on the screen and whether its bar is held; the two searches, and which of them is typed into (0 none,
	// 1 Supplies, 2 Storage)
	int supply_base = 0;
	// (Stage 61) a copy just taken out of Supplies by a press, in hand: the lab before it was taken, and whether it was
	// put somewhere it stays (a square, equipment, Storage) (Stage 188: the lab before, a copy of it)
	std::string fresh_copy;
	std::unique_ptr<Lab> fresh_undo;
	// (Stage 547, GAME_SPEC §12.8, §13.1 Supports) what comes with the hand unfolds over UNFOLD_S of the screen's clock,
	// never at once (SM1): a stand or a tripod from what it holds to the bench and back, as it was when it was last
	// needed; and what is taken up from off the bench, from its box to its full size. `bench_seen`: the bench was seen once
	// (what stands on a bench as it is opened stands whole)
	static constexpr double UNFOLD_S = 0.25;
	struct Support {
		bool crucible = false, stand = false, wanted = false; // a triangle for a gauze; a retort stand, or a tripod
		std::string holds; // what it holds, by its id
		Rect held, under; // that, as drawn; and what it stands by (a burner, the vessel under)
		Rect foot; // where what it holds stands on the bench: one put elsewhere is not on it
		float hangs = 0.0f; // (Stage 1752) how far its clamp reaches down to the rim of what it holds in a bath
		float ground = 0.0f, grip = 0.0f, stands = 0.0f; // the bench; a clamp's height; a tripod's gauze, unfolded
		double since = -1.0e9; // the clock as it was last wanted, or no longer
		double from = 0.0; // how much of it stood then (0 to 1)
		double share(double now) const;
	};
	std::map<std::string, Support> supports; // by the burner (or what is held) and what it holds (or what is under it)
	// how high a vessel on the bench stands over its floor (stand_px's `lift`), a burner under it or not
	static constexpr float OVER_BURNER = 94;
	float lift_of(int index) const;
	// how far under where it stands an item is drawn, as the tripod under it (or under what holds it) unfolds; over it,
	// nought or less, as one folds whose burner is gone. Drawn alone: it is pressed where it stands
	float rising(int index) const;
	bool bench_seen = false;
	// What is in hand is drawn at the view's scale over the bench and as it is over the panels, about the pointer: from the
	// one to the other over HAND_S as the pointer crosses between them
	static constexpr double HAND_S = 0.15;
	bool hand_viewed = false; // the pointer is over the bench's view (as last composed)
	double hand_since = -1.0e9, hand_from = 1.0; // the clock as it crossed last, and the scale then
	float hand_scale() const;
	// What a hand lets go of is drawn on its way from the hand to where it comes to stand, over HAND_S (drawn alone: where
	// it is pressed is where it stands)
	// (Stage 557) over HAND_S to a little above where it stands, on the hand's layer, and down from there over DOWN_S on the
	// bench's: a glass vessel by as much as it is deep, for its foot has in it what is near it on the layers behind its own
	static constexpr double DOWN_S = 0.1;
	struct Landing {
		Rect from;
		double since = -1.0e9;
		double turn = 0.0; // (Stage 557) how it was turned, about its lip on the side it was turned to
		bool by_hand = true; // (Stage 557) let go by a hand; not: an instrument on its way under what is on it
		// (Stage 646) what it stood in as it was let go: from there it goes on its way, as from the bench; (Stage 647) or
		// what it was held over, the panel asking, as it was put in it: into it from there
		std::string out_of;
		// (Stage 768) how long it takes to come down: HAND_S, or put into a vessel, as long as a hand lowering glass into its
		// liquid takes (a tall bath's level rose a third of its way in one frame as a flask went into it)
		double hand_s = HAND_S;
		// (Stage 1946, SM1) and how long it waits over its place for what it let go of to land; `down`: on its way down from there
		double waits_s = 0.0;
		bool down = false;
		// (Stage 1904, SM1) let go straight into a vessel, nothing asked: first over its mouth (HAND_S), then down into it
		bool over = false;
	};
	// (Stage 768) how fast a hand lowers glass into a vessel, cm/s: slowly, its liquid rising as it goes in (a choice)
	static constexpr double INTO_CM_S = 25.0;
	std::map<std::string, Landing> landings; // by the item
	// (Stage 557) how far toward the eye an item is, of the way from the bench's layer to the hand's: it comes there over
	// HAND_S as a hand takes it up, and goes back as it lands. What is seen through its glass, and bent by it, is by how far
	// behind it that stands: at once, a flask's foot had the bench's edge in it as it left the bench, and lost it as it stood
	struct Nearness {
		double since = -1.0e9, from = 0.0; // the clock as it last turned, and where it was then (0 to 1)
		bool up = false;
		double share(double now) const;
	};
	std::map<std::string, Nearness> nearness; // by the item: one in hand, or on its way from it
	float behind_hand(int index) const; // how far behind the hand's layer's plane it is, pixels
	bool in_front(int index) const; // (Stage 557) on the hand's layer: in hand, or on its way from it
	Rect seen_now(int index) const; // (Stage 1812) where a vessel is SEEN, whatever holds it: in the hand by its lift, else `seen`; tags, titles, labels and signs ask this one
	Rect seen(int index) const; // (Stage 557) where it is drawn now: `drawn`, risen with its tripod, and on its way from the hand
	void lands(); // what is in hand is about to be let go
	// what of an item is drawn off the layout's whole pixel (a glass vessel's axis stands on one) while it is in hand or
	// lands: from there as it is taken up, and there again as it comes to stand
	float axis_off(int index) const;
	// (Stage 1139) the one rule of what goes from one place to another (a hand's landing, Stage 547; a rotor's way, Stage
	// 644): its axis off the whole pixel at each end, `whole_off`, and on its way between them by the way's own ease `e`
	static float whole_off(const Rect &r) { return std::round(r.cx()) - r.cx(); }
	static float axis_between(float from, float to, double e) { return from * static_cast<float>(1.0 - e) + to * static_cast<float>(e); }
	// (Stage 1354) a vessel on the hand's layer, nearer the eye, drawn at r: in hand, held by the pour panel, held over
	// another by a command to pour, or let go and not yet in its place; its glass and its stream alike
	bool nearer_eye(int index, const Rect &r) const;
	bool lands_in_hand(int index, const Rect &r) const; // on its way from a hand to the bench: the hand's layer's still
	Rect landed(int index, const Rect &r) const; // `r`, where it stands, or the place on its way there
	bool let_into(int index, const Landing &l) const; // (Stage 646) in a vessel it was not lifted out of: there from the first
	bool over_its_mouth(int index) const; // (Stage 652) on its way down into what it stands in, its foot over that one's mouth
	// (Stage 557) where each instrument that something may stand on stood as last seen: it stands with its middle under
	// what is on it, and goes there from where it was as what it holds changes
	std::map<std::string, Rect> instruments_at;
	void hand_follow(); // the pointer's crossings with something in hand: at the start of every frame, and before the bodies are made
	double taken_at = -1.0e9; // the clock as what is in hand was taken up from off the bench
	Rect taken_from; // its box
	// (Stage 557, the user) what is taken up from the bench rises first on the bench's layer, by as much as the hand has
	// moved, until it is clear of where it stood (half its width; out of the vessel it stands in); then it is the hand's,
	// and goes to the pointer over HAND_S. A press that hardly moves lifts it a little, and sets it down on the bench's layer
	bool lifted = false;
	double lifted_at = -1.0e9;
	Rect lift_place; // where it was seen as it was taken
	// (Stage 646) how far it has risen, at the most: the press that puts it down does not set it back where it stood, and
	// it rises no lower for the pointer coming back
	float risen = 0.0f;
	float lift_need() const; // how far it rises before it is the hand's: 0, at once
	float rose = 0.0f; // (Stage 1803) what it needed to get clear, as it was the moment it did: not asked again in this hold
	Rect taken(const Rect &r) const; // where what is in hand is seen, `r` where the pointer has it
	// (Stage 558, GAME_SPEC §12.8, §13 centrifuge) a centrifuge's lid as drawn, raised or let down over LID_S of the screen's
	// clock about its foot on the housing (the lab's is open or shut at once); by the item
	static constexpr double LID_S = 0.5;
	struct Lid {
		bool open = false;
		double since = -1.0e9, from = 0.0; // the clock as it was last opened or shut, and how far up it stood (0 to 1)
		double share(double now) const;
	};
	std::map<std::string, Lid> lids;
	void lids_follow();
	// (Stage 644, GAME_SPEC §12.8 SM1) a screw cap as drawn: put on or taken off over CAP_S of the screen's clock, coming
	// down onto the mouth from above as it grows from nothing about it (the lab's is on or off at once); by the item
	static constexpr double CAP_S = 0.3;
	struct Cap {
		bool on = false;
		double since = -1.0e9, from = 0.0; // the clock as it was last put on or taken off, and how much of it was there (0 to 1)
		double share(double now) const;
	};
	std::map<std::string, Cap> caps;
	// (Stage 1623, GAME_SPEC §13 A balloon's shape, SM1) a balloon's neck as drawn: put on a mouth or taken off it over
	// NECK_S of the screen's clock, rolled from the radius it was drawn at to the one it is held at (the lab's is on or
	// off at once), as a screw cap is put on; by the item
	static constexpr double NECK_S = 0.3;
	struct Neck {
		double to_cm = 0.0, since = -1.0e9, from_cm = 0.0; // the radius it is held at, the clock as that changed, and the one drawn then
		double at(double now) const;
	};
	std::map<std::string, Neck> necks;
	void necks_follow();
	// (Stage 644, GAME_SPEC §12.8 SM1, §13 centrifuge) a tube going into a centrifuge's rotor or out of it (the lab's is
	// in or out at once): in, from where it was seen to over the rotor's mouth over HAND_S, in front as a hand has it,
	// then down into its bucket over INTO_S, behind the housing's front; out, the other way. It changes layer only clear
	// over the housing, so nothing of it is cut off or shown at once
	static constexpr double INTO_S = 0.3;
	struct Rotoring {
		bool in = true;
		double since = -1.0e9;
		Rect from, bucket; // where it was seen as it went (in), and its bucket
		float from_off = 0.0f; // (Stage 1139) its axis off the layout's whole pixel as it went: none from a hand
		std::string holder; // the centrifuge
	};
	std::map<std::string, Rotoring> rotoring; // by the item
	struct Bucket {
		Rect at;
		std::string holder;
	};
	std::map<std::string, Bucket> buckets; // where each held tube is in its rotor (a tube taken out goes from there)
	// a centrifuge whose lid was given before the tubes going through its mouth (a thing of the lab bends nothing and joins
	// no complex: on a layer, what is given later is in front; so its lid, then those tubes, then its housing); lid_only:
	// the lid alone is given now
	std::set<std::string> lids_given;
	bool lid_only = false;
	void rotoring_follow();
	static Rect housing_of(const Rect &r) { return Rect{ r.x, r.y + 0.22f * r.h, r.w, 0.78f * r.h }; } // (Stage 468) a centrifuge's housing
	Rect in_bucket(int index) const; // a held tube in its rotor, behind its housing's front; nowhere for any other
	// a tube on its way in or out: where it is seen and on which layer; (Stage 1139) `off`: its axis off the layout's whole
	// pixel, eased from where it went to where it comes by its way's own clock
	bool rotored(int index, Rect &at, bool &in_hand, float *off = nullptr) const;
	void caps_follow();
	float cap_share(const ItemView &v) const; // how much of its cap is drawn now (0 to 1)
	// (Stage 1473) whether its cap is on as the lab has it: a screw cap, or a spirit burner's
	static bool cap_on(const ItemView &v) { return v.screwed || (v.spirit && v.capped); }
	void supports_follow(); // which are needed now: as hand_follow
	bool unfolding() const; // whether any of them is on its way
	// (Stage 61) the supplies' pictures, by what is drawn of each (picture_key); the one being captured apart (its
	// key, and its picture as it comes); whether one was captured since the host last took them; one to capture,
	// alone in the cabinet's first box (capture_one)
	std::map<std::string, Picture> pictures;
	std::string capturing_key;
	std::future<Picture> capturing;
	bool pictures_new = false;
	std::string capture_only;
	int storage_from = 0;
	bool storage_scrolling = false;
	std::string supplies_query, storage_query;
	int search_focus = 0;
	bool cabinet_scrolling = false;
	int hover = -1;
	// the pour panel
	bool panel = false;
	int from = -1, to = -1;
	// (Stage 738, GAME_SPEC §13.3 "What the pair can do") something carried over a vessel it can do something with: the
	// pair's chips shown beside it (`hover_to`), kept while the pointer is on them; a press on one pins them, as the right
	// button does. A press on a chip that goes on at a rate (a pour) is a click where it is let go within CHIP_HOLD_S, all
	// of it at once; held longer, a hand's pour into it, counted as it goes from `chip_from_ml`
	int hover_to = -1;
	int hover_at = -1; // (Stage 738) the element the hand is over, and since when (the screen's clock)
	double hover_since = 0.0;
	static constexpr double CHIPS_REST_S = 0.3;
	int chips_shut = -1; // (Stage 738) the element whose chips were closed (a pour, cancel, Escape): none again until the pointer leaves it
	std::string chip_held;
	bool press_on_chip = false; // (Stage 1712) the press now held began on a chip (chips are in front of the tables' panel: its release is not the guard's, whatever the press did to them)
	double chip_since = 0.0, chip_from_ml = -1.0;
	static constexpr double CHIP_HOLD_S = 0.35;
	bool hovering_chips() const { return !panel && hover_to >= 0 && hover_to != chips_shut && carrying && drag >= 0 && !pouring; } // (only while it is carried)
	int pair_from() const { return panel ? from : hovering_chips() ? drag : -1; }
	int pair_to() const { return panel ? to : hovering_chips() ? hover_to : -1; }
	bool chips_shown() const { return panel || hovering_chips(); }
	void chips_hover(float sx, float sy, float x, float y); // the screen's point, and the room's
	void chips_rest_frame(); // shown once the hand has rested on the element
	void pin_chips();
	bool chips_press(float x, float y); // a press on the hovered chips: true where it was one
	void chip_let_go();
	void press_at_chip(const Rect &chip); // (Stage 1712) a chip's synthetic press: the pointer's place is the chip's centre for it, then put back
	void chip_hold_frame();
	// (Stage 1844, the user: "holding over the sink should trigger a pour interaction where the held object is pouring") the
	// tap whose sink the place is over, under what hangs and with no vessel there, for what the hand carries; pressed
	// there it is put down as ever, held SINK_HOLD_S it pours, by the one pour's hand and bar
	int sink_under(float x, float y) const;
	void sink_hold_frame();
	Rect poured_at(int carried, int target) const; // the mouth a hand's pour comes down into: the target's, or over its sink
	static constexpr double SINK_HOLD_S = 0.25; // (a click is shorter: it stands the vessel under the tap)
	int sink_press = -1;
	double sink_since = 0.0;
	double pour_fraction = 1.0;
	std::string amount; // the pour menu's amount as typed (Stage 50): mL of its liquid, or g of its solid when it has none
	// a tutorial (§13.2), and real time for its pointer's pulse
	std::unique_ptr<Tutorial> tutorial;
	std::string tutorial_json; // to open it again with another experiment's bench, and to know the experiment shown
	// (Stage 236, GAME_SPEC §13.12) the level a screen's work named (a replay's, a resume's), and the identity of the
	// files it was set with: it names the level shown while those files are; the files' identity, made once a text
	nlohmann::json level_record;
	std::string level_record_files;
	mutable std::string level_bench_seen, level_tutorial_seen, level_files_seen;
	std::string level_files() const; // the identity of the bench and tutorial shown
	LevelView level_view() const;
	LevelView judge_level(LevelView v) const; // (Stage 243) by this catalogue: v's id, title, sha256 and from given
	bool strict = true; // the card's switch (Stage 41): strict refuses what the step does not ask for; free only points
	// (Stage 1171, §13.7 Puzzles) a puzzle's steps are always free: its held pours are the lesson, and strict takes none
	bool strictly() const { return strict && !puzzle_shown(); }
	// the experiments (§13.7, Stage 41): the catalogue, the one shown (-1: none of it), the list open
	struct Experiment {
		std::string id, title, summary, bench, tutorial;
		std::string bench_path, tutorial_path; // (Stage 223) as the catalogue names them ("" inlined or none) // bench and tutorial as JSON ("" for no tutorial)
		std::string scene; // or a scene of the optics alone (Stage 47: "prism", the prism and the grating), no bench
		std::vector<std::string> words; // (Stage 78) what the list's search matches (lab/search.hpp)
		std::vector<std::string> holds; // (Stage 1860) a puzzle's: what stands on its bench (search::bench_words), matched too
		bool yours = false; // (Stage 220) one the player authored (user://authored/experiments.json)
		std::string sha256; // (Stage 236, §13.12) its identity: its bench as played and its tutorial (lab/level.hpp)
		std::string from_id, from_sha256; // (Stage 236) a copy's: the level it was made from
		// (Stage 245, §13.15) the pack it came from ("": none; its id is "<pack>/<id>"), and its entry and files as
		// kept (its bench before its entry's rules are joined): what a pack is made of
		std::string pack;
		nlohmann::json entry;
		std::string bench_file;
		// (Stage 1174, GAME_SPEC §13.7 Puzzles) a puzzle's kind ("I", "R", "T", "S"), section, hints and walk-through
		std::string kind, section;
		std::vector<std::string> hints;
		std::string explain;
		bool puzzle = false; // (Stage 1180) of the puzzles' catalogue: listed in their own list, not the experiments'
	};
	std::vector<Experiment> puzzles; // (Stage 1174) the puzzles' catalogue, as the host gave it: their own list
	std::vector<SectionView> sections; // (Stage 1174) its sections, in the journey's order
	// ---- (Stage 1171, §13.7 Puzzles; ui_help.cpp) the puzzles' help: what was asked of each this session, and a
	// section's summary while its card is up
	enum class Walk { Shut, Asked, Shown };
	std::map<std::string, int> hints_seen;
	std::map<std::string, Walk> walk_seen;
	std::string summary_of; // the section's id; "" for no card
	bool summary_more = false;
	struct HelpPart { // the card (first, unnamed), its words and its buttons
		std::string name, label, value;
		Rect at{};
		bool button = false;
		std::vector<std::pair<std::string, uint32_t>> lines;
	};
	bool puzzle_shown() const;
	bool section_solved(const std::string &section) const;
	std::vector<HelpPart> help_layout() const;
	std::vector<HelpPart> help_layout_as(bool open) const; // (Stage 1382) as it is folded (its tab alone) or open
	Fold help_fold; // (Stage 1382) the puzzle's help card, folded to its tab
	void help_follow(float x, float y);
	void help_rest(); // (Stage 1382) with booknotes_rest: the tab rested on opens the card
	bool help_at(float x, float y) const;
	bool help_press(float x, float y);
	std::optional<Rect> summary_row_button(int j) const;
	bool help_rect(std::string_view what, Rect &out) const;
	std::vector<std::string> help_names() const;
	void paint_help();
	// (Stage 220) the catalogue as the host gave it, and the author's own (listed after it, under "Yours"); `catalogue` is
	// the two together
	std::vector<Experiment> builtin, yours;
	std::map<std::string, std::vector<Experiment>> packed; // (Stage 245) each pack's levels, by its name (listed after "yours")
	std::map<std::string, Pack> packs_read; // (Stage 245) each pack as read: its replays
	// ---- (Stage 245, GAME_SPEC §13.15; ui_packs.cpp) the list's "packs" panel
	bool menu_packs = false, pack_replays = false, pack_naming = false, import_asked = false;
	std::set<std::string> pack_ticked; // the player's levels ticked to go in, by id
	std::string pack_typed;
	std::vector<exports::File> packs_made;
	static Rect packs_button() { return menu_tab(260, 110); }
	bool pack_list(std::string_view name, std::string_view bytes, std::string &why);
	bool packs_rect(std::string_view what, Rect &r) const;
	bool packs_press(float x, float y);
	bool type_packs(Ui::Key key, uint32_t codepoint);
	void pack_make();
	std::vector<std::string> replays_of(const Experiment &e, std::set<std::string> &taken) const;
	void paint_packs();
	// (245.4) what the library reads of a pack's replays, each named "pack:<pack>/<path>" (its text the pack's file);
	// and the player's own journals of levels not the game's, their texts kept as read (what "with my replays" puts in a
	// pack)
	std::map<std::string, std::string> journal_texts;
	std::map<std::string, ReplaySummary> pack_summaries;
	static std::string pack_journal_name(std::string_view pack, std::string_view path) { return "pack:" + std::string(pack) + "/" + std::string(path); }
	bool kept_for_packs(std::string_view name, const ReplaySummary &s) const;
	nlohmann::json authored = nlohmann::json{ { "format", "chem-experiments/1" }, { "experiments", nlohmann::json::array() } };
	bool parse_catalogue(const nlohmann::json &doc, bool own, const std::function<std::optional<std::string>(const std::string &)> &read, std::vector<Experiment> &out, std::string &why);
	void join_catalogue();
	// (Stage 236) where a level the author mode opens came from: a published one itself, a copy its own source (none: null)
	nlohmann::json author_from(const Experiment &e) const;
	std::string author_source_title() const; // the title of the level the author's copy came from

	// ---- the author mode (Stage 220, GAME_SPEC §13.11; ui_author.cpp): the bench being authored is its file, the lab
	// on the screen that file opened with the palette's entries as its supplies; after each gesture (nothing in hand)
	// the lab is written back as items and opened again from it
	struct Author {
		bool on = false;
		nlohmann::json file; // the bench as authored (its limits kept, not applied)
		nlohmann::json from; // (Stage 236) a published level's copy: {id, sha256} of the level it was made from
		std::vector<std::string> added; // the palette's entries, as the bench on the screen names them
		std::string name; // as kept ("": never)
		bool changed = false; // since it was kept (or opened)
		bool naming = false; // its name being typed, before it is kept
		std::string typed;
		bool leaving = false; // "leave" pressed with what was not kept: pressed again, left
		uint64_t folded = 0; // the lab's stamp when it was last opened from the file
		// (Stage 227, GAME_SPEC §13.11) the inspector's field being typed: the item's (its id; "": the bench's own), its
		// locate name, what is typed so far (the add's: its search); (Stage 230) the alternative its rows edit
		struct Inspect {
			std::string item;
			std::string field;
			std::string typed;
			bool fresh = true; // the value shown, replaced by the first key typed (as the part editor's fields)
			int alt = 0;
			bool knobs = false; // (Stage 269) the item's knobs shown in its contents' place
		} inspect;
		bool as_student = false; // (Stage 230) the file opened with its limits applied, the inspector set aside
		nlohmann::json tutorial; // (Stage 234) its tutorial, recorded and played back (null: none), kept with it
		bool tutoring = false; // (Stage 237) its tutorial shown in the readout, in the inspector's place
		int step = 0, first = 0; // (Stage 237) the step chosen, and the first of the list's window
		// (Stage 240, GAME_SPEC §13.11) the panel's tab ("steps", "report", "results"), the question and the results line
		// chosen, and the quantity picker: what it puts its name into ("truth", "choice:J", "line", "line:new"; "":
		// closed) and the steps made so far
		std::string tab = "steps";
		int question = 0, line = 0;
		struct Picking {
			std::string target, item, kind, what, search;
		} picking;
	};
	Author author;
	std::vector<exports::File> authored_files; // (Stage 220) what "keep" made, for the host to write under user://authored/
	static Rect author_new_button() { return menu_tab(601, 122); }
	static Rect author_row_button(Rect row) { return puzzle_row(row) ? Rect{ row.x + row.w - 202, row.y + 6, 86, 24 } : Rect{ row.x + row.w - 170, row.y + 8, 92, 30 }; }
	static Rect author_name_rect() { return Rect{ 270, 14, 424, 36 }; }
	static Rect author_keep_rect() { return Rect{ 704, 14, 200, 36 }; }
	static Rect author_leave_rect() { return Rect{ 916, 14, 80, 36 }; }
	static Rect author_student_rect() { return Rect{ 1120, 14, 170, 36 }; } // (Stage 230) after the notebook's
	bool author_open(const nlohmann::json &file, const std::string &name, std::string &why, const std::string &tutorial_text = {});
	// ---- (Stage 234, GAME_SPEC §13.11; ui_recorder.cpp) the tutorial recorder: the file played, every gesture recorded
	// by its name; a step ended with its checks proposed and ticked; stopped, played back strictly on a thread of its
	// own, the tutorial the file's where it plays to its end
	struct Recording {
		bool on = false;
		bool ending = false; // the step's checks shown, the clock held
		nlohmann::json steps = nlohmann::json::array();
		std::vector<nlohmann::json> proposed;
		std::vector<bool> ticked;
		std::vector<TutorialGesture> gestures; // the step's, as it is ended
		Drafted drafted;
		LabView before; // as the step began
		double before_speed = 1.0;
		nlohmann::json tutorial; // what is played back
		std::future<std::pair<bool, std::string>> playback;
	} rec;
	// (Stage 237) the author's "test": the bench and its tutorial verified on a thread of its own (lab::verify)
	struct Testing {
		struct Shared {
			std::atomic<bool> stop{ false };
			std::mutex m;
			std::string progress; // what the run says it is at
		};
		std::shared_ptr<Shared> shared;
		std::future<std::pair<std::vector<Verified>, std::string>> run; // its verdict, and why where verify refused
		nlohmann::json file, tutorial; // what it plays: an edit of either stops it
		bool shown = false; // its verdict in the readout
		bool done = false;
		std::vector<Verified> verdict;
		std::string why;
		// (Stage 240) the last test's strict run, as it ended (kept until another ends): the report's truths read there
		std::shared_ptr<const Lab> end;
		std::shared_ptr<const LabView> end_view;
		~Testing() {
			if (shared) {
				shared->stop = true; // (a run going ends at its next frame, before the future waits on it)
			}
		}
	} testing;
	void test_start();
	void test_stop(const std::string &why);
	void test_follow(); // (each frame) a run's progress and verdict; stopped where what it plays changed
	bool test_rect(std::string_view what, Rect &r) const;
	void paint_test();
	static Rect test_close_rect() { return Rect{ READOUT.x + READOUT.w - 116, READOUT.y + 12, 100, 30 }; }
	static Rect record_button() { return Rect{ 1296, 14, 140, 36 }; } // the author's bar's "record a tutorial"
	static Rect tutor_button_rect() { return Rect{ 1446, 14, 120, 36 }; } // (Stage 237) "tutorial": its texts in the readout
	static Rect test_button_rect() { return Rect{ 1576, 14, 90, 36 }; } // (Stage 237) "test": verified as chem_tool verify does
	static Rect recorder_button(int k) { // its bar while recording: end step, stop, discard
		// (Stage 1570) left of the room's pill, so a step may record a piece of gear worn (the pills stay the player's)
		const float x = HELP_BUTTON.x - 12 - (120 + 6 + 84 + 6 + 96); // (Stage 1941: and of the help's button)
		return k == 0 ? Rect{ x, 14, 120, 36 } : k == 1 ? Rect{ x + 126, 14, 84, 36 } : Rect{ x + 216, 14, 96, 36 };
	}
	bool recorder_locate(std::string_view what, Rect &r) const;
	std::unique_ptr<TutorialRecorder> make_recorder(); // (its names and its drops the screen's)
	void record_start();
	void record_end_step();
	void record_next();
	void record_stop();
	void record_leave(); // back to the author mode, the file opened again
	void record_follow(); // (each frame) the playback's verdict, once it is in
	bool recorder_press(float x, float y);
	void paint_recorder_bar();
	void paint_recorder_panel();
	bool author_reopen(const nlohmann::json &file, std::string &why);
	void author_settle();
	bool author_drop(int index, float x, float y);
	bool author_press(float x, float y);
	bool type_author(Ui::Key key, uint32_t codepoint);
	bool author_keep(const std::string &name, std::string &why);
	void author_leave();
	void paint_author();
	const std::vector<nlohmann::json> &palette_entries() const;
	// (Stage 227, GAME_SPEC §13.11; ui_inspector.cpp) the inspector: the chosen bench item of the file, if one that holds
	// matter is chosen while authoring (-1: none), its spec in the file; (Stage 230) the bench's own values, with nothing
	// chosen. Each is laid out as widgets, by locate's names: painted, pressed, typed and located from the one list.
	struct InspectWidget {
		enum Kind { Text, Field, Button };
		std::string name; // its locate name ("": a text)
		Rect r;
		Kind kind = Text;
		std::string label; // as shown
		std::string value; // a field's own text, to type over
		bool on = false;
		uint32_t color = 0;
		float size = 16.0f;
	};
	std::vector<InspectWidget> packs_layout() const; // (Stage 245, ui_packs.cpp)
	// ---- (Stage 1207, GAME_SPEC §13.7 "A model"; ui_models.cpp) the list's "models" panel: the models installed, the
	// official first (the build's tables, read from nothing), then each the catalogue names ("models": its manifest's
	// path beside it); the one the bench runs on marked. One chosen opens the bench again, fresh, on it, and says so;
	// while it is not the official, the top bar names it.
	struct InstalledModel {
		chemdata::Model model;
		std::string path; // its manifest's, beside the catalogue ("": the official)
		std::string refused; // why it cannot be chosen ("": it can)
		std::shared_ptr<const chemdata::TableSet> set; // read when first chosen; kept (tables_kept)
		std::string modified; // (Stage 1225, MODELS.md §3.2) its files' hash is not the one its manifest records: said ("": as made)
	};
	std::vector<InstalledModel> models{ InstalledModel{ chemdata::official_model(), {}, {}, nullptr, {} } };
	int model_k = 0; // the one the bench runs on
	bool menu_models = false;
	// what a choice said ("The bench opened again, fresh, on ..."), on the top bar for MODEL_SAID_S of the screen's clock
	// from its choice (a11y_clock): a word, not the message line a refusal keeps until the next gesture
	static constexpr double MODEL_SAID_S = 12.0;
	std::string model_said;
	double model_said_at = -1.0e9;
	// the catalogue's reader, kept to read a model's files when it is chosen (Ui::experiments)
	std::function<std::optional<std::string>(const std::string &path)> models_read;
	static Rect models_button() { return menu_tab(508, 92); }
	void read_models(const nlohmann::json &doc, const std::function<std::optional<std::string>(const std::string &path)> &read);
	std::vector<InspectWidget> models_layout() const;
	bool models_rect(std::string_view what, Rect &r) const;
	bool models_press(float x, float y);
	bool choose_model(int k, std::string &why);
	void paint_models();
	void paint_model_named(); // (on the top bar, under the experiments' button)
	// ---- (Stage 262, GAME_SPEC §13.18; ui_a11y.cpp) the element tree and the keyboard
	int a11y_layer() const;
	std::vector<std::string> screen_names() const; // names_now, and the list's, its panels' and the library's
	std::vector<std::string> settings_names() const; // (ui_settings.cpp)
	std::vector<std::string> library_names() const; // (ui_library.cpp)
	std::vector<std::pair<std::string, Rect>> a11y_regions() const; // the open panels', each covering what is under it
	std::string a11y_group(std::string_view name, const Rect &r) const;
	static bool a11y_grid(std::string_view group);
	std::vector<a11y::Element> elements_now(const DrawList &drawn) const;
	std::string covered_by(std::string_view name, float x, float y) const; // (Stage 1151)
	std::string kb_focus; // (an element's name; the bench's: "square:c,r")
	bool kb_plunging = false; // (Stage 278) a plunger's handle held by the keys, at kb_plunge_ml
	double kb_plunge_ml = 0.0;
	float kb_plunge_x = 0.0f, kb_plunge_y = 0.0f; // (the screen's point the keys hold it at)
	void plunger_step(Ui &ui, const std::string &name, int dir);
	double plunger_graduation(int index) const;
	std::string kb_square; // (Stage 278) the square whose item's controls Tab entered: Escape and Shift+Tab come back to it
	bool kb_shown = false, kb_pressing = false;
	bool replay_keys = false; // (Stage 1745) a replay of a key's press (MOD_KEYS): kb_pressing stays false there, as on main, for it goes with kb_focus, which a journal does not keep
	bool press_by_keys() const { return kb_pressing || replay_keys; } // (Stage 1745) the press is the keys', played or replayed: read by the faint pair's rule alone
	int64_t pointer_presses = 0; // (Stage 288) presses by the pointer, not by keys
	std::map<std::string, std::string> kb_in_group; // a grid group's element last focused
	std::string spoken;
	// (Stage 273, §13.18) a reading said as it settles: the screen's own seconds (every frame's, paused or not); the
	// focused element's value watched, since when it has shown it, and what was said of it last, and when
	double a11y_clock = 0.0, said_at = -1.0e9;
	// (Stage 922, §13.18 D29) the focused element's value watched part by part (its parts between "; ", each by its name
	// before a colon, or by its place among those with none): what it reads, what was said of it, since when it reads so.
	// A part that changes and holds is told alone, whatever the others do (a colour settled while the temperature runs);
	// one gone a while (its colour read again) is no change; one that never holds (a flask warming) is told as it reads every
	// MOVING_EVERY_S, as a sighted player reads it throughout
	struct Watched {
		std::string text, said;
		double since = 0.0, told_at = 0.0;
	};
	std::map<std::string, Watched> parts_watched;
	static std::vector<std::pair<std::string, std::string>> value_parts(const std::string &value);
	// (Stage 1274) the foot of the lowest control or drawing painted since the details' lines began: the next line stands
	// ROW_GAP under it, whatever its kind left for it
	float details_foot = 0.0f;
	static constexpr float ROW_GAP = 6.0f;
	float readings_y = 0.0f; // (Stage 686) where the readout's readings of the item it shows begin, under its controls: as last painted
	// (Stage 679, GAME_SPEC §13.1) what may be told of a vessel, the one door (ui_readout.cpp): a line of the readout, or
	// its spectrum's place
	struct Told {
		std::string text;
		uint32_t color = 0;
		float size = 17.0f;
		bool spectrum = false;
	};
	bool told_of(int i, std::vector<Told> &out) const;
	int told_shown = -1; // (Stage 679) the item whose readout was last painted (-1: none)
	// (Stage 679, GAME_SPEC §13.1 "In focus") the focus outline: what is chosen and what stands in or on it and moves with it
	// (`complex_of`), outlined by their own shapes together, a thick white line with a thin dark edge outside it; what is
	// joined to it only by tubing, a lead, a rig or a monitor's watch (`joined_to`), a thin line while the pointer is over
	// it. Each ring as spans of the screen's pixels (x, y, w, h), white and dark, made again only when its parts move
	std::vector<int> complex_of(int index) const;
	std::vector<int> joined_to(const std::vector<int> &complex) const;
	struct FocusRing {
		std::vector<std::array<float, 4>> white, dark;
	};
	static constexpr float FOCUS_GAP = 2.0f, FOCUS_WIDTH = 4.0f, JOINED_WIDTH = 1.5f, FOCUS_EDGE = 1.0f, FOCUS_FADE_S = 0.15f; // (Stage 1764: two thirds of the way at 0.1 s, plainly visible)
		std::size_t focus_rings_made = 0; // (rings built so far: held by a test)
		static constexpr double FOCUS_BUILD_CELLS = 120000.0; // (a hovered or held vessel's ring is built on at most this many cells: 2 ms on the Mac that measured it, a whole first frame of 1.7 ms at 98 thousand and 2.3 ms at 132 thousand; a dearer one eases away; the chosen one is main's)
		std::size_t focus_cells(int item, float width) const; // the cells a build of this vessel's ring would hold (FOCUS_BUILD_CELLS)
		mutable std::size_t focus_mask_cells = 0; // (the largest mask a ring was made on, in cells: held by a test)
		static constexpr float FOCUS_RELATIVE_CELLS = 2.5e6f; // (a ring made once, past the view, only up to this many cells; else made where drawn, cut to the view)
		std::map<std::string, FocusRing> focus_rings; // by its parts and where each is drawn (focus_ring_key)
	struct FocusPart {
		Rect at; // (screen pixels, upright)
		float angle = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f; // (turned about its lip, screen pixels)
		bool flipped = false;
	};
		std::vector<int> focus_parts_in_sight(const std::vector<int> &all, std::vector<FocusPart> &placed, float width) const;
	FocusPart focus_part(int j) const;
	// (the parts' places taken once, `placed` beside `parts`; relative: not cut to the view, to be drawn moved and turned)
	FocusRing focus_ring(const std::vector<int> &parts, const std::vector<FocusPart> &placed, float width, bool relative) const;
	std::string focus_ring_key(const std::vector<int> &parts, const std::vector<FocusPart> &placed, float width) const;
	// (Stage 1749) each vessel's outline level, eased 0..1 toward its target: 1 chosen, held, a pour's target, stirred; HOVER_LEVEL the one
	// the pointer (or the keys) is on, a little weaker (the hovered vessel is one state, hovered_item(), that the card reads too; the action arc, a later stage, will)
	std::map<int, float> focus_level;
	std::map<int, float> joined_level; // (review of e8519e662) a chosen vessel's joined line, eased on its own
	double focus_at = -1.0e9;
	static constexpr float HOVER_LEVEL = 0.55f;
	int outlined_item() const; // (Stage 1764) hovered_item() with the pointer's thing at once: the hover outline's
	int keys_item() const; // (Stage 1764) the vessel the keys are on and shown
	int hovered_item() const; // the vessel under the pointer, once it has stayed (hud_hover), else the one the keys are on; -1 none
	void focus_targets(std::map<int, float> &out) const; // every vessel in a direct interaction, by its outline level
	// (Stage 1245, GAME_SPEC §13.10) a vessel's HUD labels (ui_labels.cpp), in the screen's pixels at every zoom: each
	// held from its vessel's mouth (ax, ay) by (dx, dy), its middle and its foot, which ease as the labels are placed anew
	struct ChipRing {
		Rect target, head, zone;
		std::vector<std::pair<std::string, Rect>> chips;
	};
	ChipRing ring_about(const Rect &target, const std::vector<std::pair<std::string, float>> &chips, float head_w, float head_h) const;
	struct HudLabel {
		std::string name, item, text; // name: "label:<item>:<type>", with ":2" for a second of its type
		int type = 0; // lab::labels::TYPES'
		bool met = false, gone = false; // gone: no longer worn, fading where it was
		float w = 0.0f, h = 0.0f, dx = 0.0f, dy = 0.0f, ax = 0.0f, ay = 0.0f, alpha = 0.0f, tick = 0.0f;
		bool ringed = false; // the pair's ring of chips lies over it
		float full_w = 0.0f; // (Stage 1781) a goal's label whole; `shortened`: only its tab stands (the number and the sign), where the whole has no place over its own mouth
		bool shortened = false;
		bool plate = false, lit = false; // (Stage 1790) a plain name plate (cut at a whole word to its room, `shown`); the pointer on it or its vessel
		bool signless = false; // (Stage 1799) a rectangle's name: a place, no flask sign
		std::string strong; // (Stage 1799) a word of the text drawn bold and red
		std::string shown; // a plate's words as cut to its room ("pale brown water..."); the pointer on it shows the whole
		// (Stage 1246) a goal's id; a mystery's once the bench is solved: answered, right or not, and what was held
		std::string goal, held;
		bool answered = false, right = false;
		bool judged = false; // (Stage 1825) on a vessel a rectangle has judged: what it held alone, no tick or cross of its own beside the rectangle's
		// (Stage 1644, inbox q1793 with Screen) its goal lost for good: a cross in the same box a ticked goal ticks, the
		// word on its second line, and the lab's own sentence heard with it in the tree
		bool lost = false;
		// (Stage 1644, SM1) how much of the lost mark is shown, 0 to 1, eased as `tick` is: the gate on the empty hand
		// turns `lost` off at a pick-up and on again at a set-down, and neither the cross nor the word may appear or
		// vanish in a single frame (the stage's own review, second round)
		float lost_share = 0.0f;
		std::string lost_says;
		Rect rect() const { return Rect{ ax + dx - w / 2, ay + dy - h, w, h }; }
	};
	std::vector<HudLabel> hud_labels;
	double hud_labels_at = -1.0; // the screen's clock as they were last placed (under nought: never)
	const Lab *hud_labels_of = nullptr; // the lab they were placed for: another's come at once, as its bench does
	void follow_labels();
	void paint_labels();
	bool label_covered(const Rect &r) const; // under an open panel: not drawn, not told
	std::vector<Rect> label_keep_clear() const; // (Stage 1781) what placing keeps a label clear of: the checklist, the help card, the drawers
	const HudLabel *hud_label(std::string_view name) const; // one that is shown; none
	// (Stage 1246) a focused label's ring of actions: the label's name, the chip pressed to be read ("counts",
	// "progress"), how far it has faded in; a closed one fades out where it was
	struct LabelRing {
		std::string label, read;
		float alpha = 0.0f;
		bool open = true;
		ChipRing last; // as last laid out, what a closed one fades as
	};
	std::vector<LabelRing> label_rings;
	std::string relabel_at; // the own label edited from its ring: the field stands there
	const LabelRing *open_ring() const;
	void close_ring();
	ChipRing label_chip_ring(const HudLabel &l) const;
	std::vector<std::string> ring_names(const HudLabel &l) const; // "label:...:<action>"
	std::string ring_words(const HudLabel &l, const std::string &action) const, ring_value(const HudLabel &l, const std::string &action) const;
	std::vector<std::string> ring_lines(const HudLabel &l, const std::string &read) const; // the box over the ring
	std::optional<Rect> ring_chip(std::string_view name) const; // one of the open ring's
	bool label_at(float x, float y) const; // on the open ring
	bool labels_take() const; // whether a press on a label or its ring is theirs now (nothing in hand, no editor)
	bool label_press(float x, float y); // the screen's point: a press on a label or its ring, true where it was one
	void label_leave(float x, float y); // the pointer out of both: closed
	void paint_label_ring();
	std::string held_words(const std::vector<SubstanceView> &contents, bool grams) const; // as the readout tells contents
	static std::vector<std::string> held_lines(const std::vector<SubstanceView> &contents);
	std::vector<int> focus_chosen() const; // the chosen that are outlined: not what is in hand, nor what the panel pours
	void joined_targets(std::map<int, float> &want) const; // the chosen vessels whose joined line is asked for
	void focus_follow(double seconds); // each outline a step toward its level, a frame's seconds
	bool focus_moving() const; // one still on its way (at_rest)
	bool catching_up = false; // (Stage 1749) the frames of meanwhile made again as one: their seconds were given to the outlines when they came
	void paint_focus_outline();
	static constexpr double SETTLED_S = 1.0, SAID_EVERY_S = 2.0, MOVING_EVERY_S = 10.0; // (Stage 922: a part that never holds, told as it reads this often)
	const a11y::Element *focused_element(const std::vector<a11y::Element> &tree) const; // (a square's: what stands on it)
	void say_settled(double seconds);
	// (Stage 685, §13.18) the tutorial's words, for its card, the tree and the speech; the step last said (say_step: once)
	std::vector<std::string> tutor_names() const;
	std::string tutor_heading() const, tutor_text() const, tutor_clock() const;
	std::string step_said;
	void say_step();
	bool a11y_key(Ui &ui, Ui::Key key, uint32_t codepoint);
	void kb_move_to(Ui &ui, const std::vector<a11y::Element> &tree, const std::string &name);
	void kb_press(Ui &ui, bool menu);
	bool kb_rect(const std::string &name, Rect &r) const; // where the focus is, on the screen
	// (Stage 288) the point a square stands for: its middle, or, where nothing is drawn there and the hand is empty, the
	// body of the item whose footprint holds it (a burette 3 px wide at its square's edge); -1 its item, if any
	bool kb_square_point(const std::string &square, float &x, float &y, int &item) const;
	void nearest_own(int item, const Rect &square, const Rect &body, float &x, float &y) const; // (Stage 779) a body's own point
	std::string kb_took; // (Stage 288) the square a key took up what is in hand from, and where: Enter there puts it back
	// (Stage 288) glass tubing laid by keys: on the bench, the arrows move a point a quarter of a square at a time (the
	// room's layout, px), the focus the square it is in, and Enter lays the tubing's next point there
	bool kb_point_on = false;
	float kb_point_x = 0.0f, kb_point_y = 0.0f;
	// (Stage 508) an empty pipette in hand over a vessel's liquid: the keys . and , move its tip a millimetre up and down
	// from the surface (the same point, kb_point), and Enter draws there
	bool kb_tip(Ui &ui, int step);
	double kb_tip_mm = 0.0;
	float kb_took_x = 0.0f, kb_took_y = 0.0f;
	// (Stage 273, §13.18) a slider's track on the screen, its setting as a share of it, and a stop of its own (a share's
	// twentieth, a wavelength's 5 nm); false for a name that is no slider shown now. Its setting in its own unit:
	bool slider_at(const std::string &name, Rect &track, double &share, double &stop) const;
	std::string slider_said(const std::string &name, double share) const;
	void paint_focus();
	int inspected() const;
	bool bench_inspected() const;
	const nlohmann::json *inspected_spec() const;
	std::vector<std::string> inspect_matches() const;
	std::vector<InspectWidget> inspector_layout() const;
	bool inspect_rect(std::string_view what, Rect &r) const;
	bool file_edit(const std::function<bool(nlohmann::json &file, std::string &why)> &change);
	bool inspect_edit(const std::function<bool(nlohmann::json &item, std::string &why)> &change);
	bool inspect_button(const std::string &name);
	void inspect_commit(const Author::Inspect &was);
	bool inspect_press(float x, float y);
	bool type_inspector(Ui::Key key, uint32_t codepoint);
	void paint_inspector();
	// (Stage 237) the tutorial's texts in the readout (ui_tutor_panel.cpp)
	int tutor_steps() const;
	std::vector<InspectWidget> tutor_layout() const;
	bool tutor_rect(std::string_view what, Rect &r) const;
	bool tutorial_edit(const std::function<bool(nlohmann::json &tutorial, std::string &why)> &change);
	bool tutor_button(const std::string &name);
	void tutor_commit(const Author::Inspect &was);
	bool tutor_press(float x, float y);
	bool type_tutor(Ui::Key key, uint32_t codepoint);
	void paint_tutor();
	// (Stage 240) the report's and the results' tabs and the quantity picker (ui_tutor_panel.cpp)
	void tutor_pick(const std::string &item, const std::string &what, const std::string &measure);
	std::string tutor_value(const std::string &expression, const std::string &unit) const;
	// (Stage 240) the outbox's goal editor in the author mode: the file's goals (ui_editor.cpp)
	bool author_goals() const;
	bool author_goal(const nlohmann::json &goal_or_ungoal);
	std::unique_ptr<OpticsDemo> shown_scene; // the scene shown in place of the lab, if one is
	std::vector<Experiment> catalogue;
	trust::Data trust_data;
	mutable std::shared_ptr<const chemdata::Sources> sources_read; // (Stage 510) trust_data.sources read, the first time a supply's readout wants it
	std::map<std::string, int> experiment_minutes; // (Stage 229) each experiment's time at a person's pace (data/times.json) // (Stage 223) what an experiment's trust page reads beside it, by the catalogue's reader
	static Rect trust_button(const Rect &row) { return puzzle_row(row) ? Rect{ row.x + row.w - 346, row.y + 6, 138, 24 } : Rect{ row.x + row.w - 470, row.y + 8, 180, 30 }; } // (left of "yours" and "author")
	bool trust_asked(int k); // its page queued for the host to save, in the export panel's document formats
	int shown_k = -1; // (the experiment shown)
	bool menu = false;
	// (Stage 78) the list's search: its query, the catalogue's entries it leaves (in order), the first of them on the
	// screen, whether the list's bar is held, and a trackpad's pan not yet a whole row
	std::string menu_query;
	std::vector<int> menu_shown;
	int menu_from = 0;
	bool menu_scrolling = false;
	float menu_pan = 0.0f;
	double clock = 0.0;
	double paused_s = 0.0; // (Stage 764) the screen's seconds with the lab standing (paused, held by a guided step, failed), all told
	int selected = -1; // the last item chosen
	// signals (§13.3): the part editor, a part being made or wired, what rang
	Draft draft;
	int focus = -1; // the field typed into: 0, 1 a monitor's values; 2 a timer's preset; 3, 4, 5 a valve's setting on, off, on a change; 6 a writer's words, a goal's name; 10 + r a goal's term's value
	int pick_row = -1; // the goal's term whose quantity is being picked
	bool fresh = false; // the next key replaces the focused field
	bool resume = false; // the clock was playing when the editor opened
	int making = -1; // a part's kind, taken out of the cabinet (Stage 241; the drawer until then)
	bool making_carried = false; // and in hand, no button held (Stage 34): the next press puts it down
	int wiring = -1; // the part whose port a wire is drawn from
	bool line_in_hand = false; // (Stage 278) a handle's line begun by a click: the next press ends it
	// (Stage 288) something in hand that the next press puts down: no press but the player's own (a field Tab comes to
	// is not clicked)
	bool hand_full() const { return (making >= 0 && making_carried) || carrying || line_in_hand || (probing >= 0 && probe_in_hand) || (framing >= 0 && frame_in_hand) || laying; }
	void end_line(float x, float y);
	int sensing = -1; // the part whose sensing port a sensing line is drawn from (§13.3, Stage 26)
	int draining = -1; // the condenser whose outlet a line is drawn from, to the vessel it runs into (Stage 34)
	std::vector<std::string> rung, chain; // the alarms that rang, and the parts that set them off, until the clock plays
	std::string opened; // the circuit whose inside is shown (§13.3), "" for none
	// notices (§13.4): the levels shown (the others silenced, still kept), and the panel
	std::array<bool, 4> hear{ false, true, true, true };
	bool notices_open = false;
	// the notebook's panel (Stage 54): open; what its plot shows (x: a label, or "" for the time; y: a label), each axis's
	// transform, the fitted line
	bool notebook_open = false;
	// the report (Stage 54): what the student typed for each item, the field typed into, and each item as checked
	struct ReportCheck {
		bool done = false, within = false;
		double truth = 0.0, yours = 0.0;
		std::string why;
		std::vector<bool> held; // (Stage 85) a choice item's: which of its choices hold
	};
	std::vector<std::string> answers;
	// (Stage 55) the report's predictions: what is typed for each before the run, and what was made (kept as typed)
	std::vector<std::string> guesses;
	std::set<std::string> done; // (Stage 55) the experiments completed: progress, the host's to keep
	std::vector<std::optional<double>> predictions;
	int guess_focus = -1;
	int report_focus = -1;
	std::vector<ReportCheck> report_checks;
	std::string plot_x, plot_y;
	AxisTransform plot_tx = AxisTransform::Plain, plot_ty = AxisTransform::Plain;
	bool plot_fit = true;
	// (Stage 55) the notebook's write row: a label and a number the student writes, and which field is typed in
	std::string note_label, note_value;
	int note_focus = 0; // 0 none, 1 the label, 2 the value
	bool note_fresh = false; // a field just clicked: what is typed next replaces it (Stage 56)
	// (Stage 58) the panel's tabs: the notebook, the calculator, the reference
	int notebook_tab = 0;
	// the calculator: what it works out, the reaction chosen, what is typed in each field, which field is typed in
	int calc_kind = 0, calc_reaction = 0, calc_focus = -1;
	bool calc_fresh = false;
	std::array<std::string, 8> calc_fields{};
	// the reference: its page; the model's solubility, worked out once it is shown
	int reference_page = 1; // (Stage 1487) 1 the compendium (its list, or its table: the "elements" entry's), 2 reactions; (Stage 1486) 3 to 6 the tables (PAGES' order)
	// (Stage 60) the planner: its target's fields, its route (each step's reaction and its yield's field), what is typed in
	std::string plan_target, plan_grams, plan_purity = "99";
	const plan::Target &plan_found() const; // (Stage 1898) what plan_target asks for
	mutable plan::Target plan_kept;
	mutable std::string plan_kept_for;
	mutable uint64_t plan_kept_of = 0;
	std::vector<int> plan_reactions;
	std::vector<std::string> plan_yields;
	std::string plan_focus;
	bool plan_fresh = false;
	// the debug panel (§13.6): open, its first line shown, and a save for the host to write
	bool debug_open = false;
	bool debug_shown() const; // (Stage 679) open, and no panel of the left open over it
	bool card_facts = false; // (Stage 1773) the debug "facts" switch: a vessel's card tells its name, reading and rows again (off: its layers bar alone)
	bool infrared = false; // the debug infrared view (Stage 46): the whole pass in the long-wave range
	int debug_from = 0;
	std::string exported;
	bool report_asked = false; // (Stage 1870) the situation is to be written (Ui::take_report)
	std::vector<exports::File> asked_exports; // (Stage 145) the set the notebook's "export" asked for, for the host to write
	// (Stage 205) the export panel: open by "export"; a box a format (EXPORT_FORMATS), its "save to..." the chosen set
	static constexpr const char *EXPORT_FORMATS[] = { "docx", "html", "md", "tex", "csv", "json", "svg" }; // (Stage 206: Word first)
	static constexpr int EXPORT_FORMAT_COUNT = 7;
	bool export_open = false;
	std::array<bool, EXPORT_FORMAT_COUNT> export_on{ true, true, true, true, true, true, true };
	std::vector<exports::File> chosen_exports() const; // the lab report in its chosen formats, and the exports in theirs
	bool export_press(float x, float y);
	void paint_export_panel();
	doc::Document lab_report() const; // (ui_lab_report.cpp)

	uint64_t viewed = 0; // the lab's stamp its view was taken at (Stage 68)
	LabView lab_view; // the lab's own view at that stamp
	void refresh();
	// the open circuit's buttons, and "create circuit" (Stage 241: on Storage's top)
	bool circuit_press(float x, float y);

	// ---- notices (§13.4): the newest heard in the top bar; the panel, with a switch for each level
	static Rect situation_button() { return Rect{ MENU_X + 16, 392, 288, 36 }; } // (Stage 1870: the clock's menu, above the newest notice)
	static Rect notices_button() { return Rect{ MENU_X + 16, 348, 288, 36 }; } // (Stage 779: the clock's menu)
	static Rect notices_close() { return Rect{ NOTICES.x + NOTICES.w - 106, NOTICES.y + 12, 90, 30 }; }
	static Rect hear_rect(int k) { return Rect{ NOTICES.x + 20 + static_cast<float>(k) * 122, NOTICES.y + 56, 114, 30 }; }
	static uint32_t level_colour(lab::Notice::Level level) {
		return level == lab::Notice::Danger ? BAD : level == lab::Notice::Warning ? WARN : level == lab::Notice::Event ? INK : DIM;
	}
	// a press on the notices: the button, the panel's switches; true when it took the press
	bool notices_press(float x, float y);
	std::string when(int64_t ticks) const { // (Stage 115: by the clock)
		return clock_shown(seconds_of_ticks(ticks), speed);
	}
	void paint_notices();

	// ---- the notebook (GAME_SPEC §13.1, Stage 54): its button, its panel's table, plot and logger
	static Rect notebook_button() { return Rect{ MENU_X + 192, 122, 112, 36 }; } // (Stage 779: the clock's menu) // after reset, before the clock (Stage 55: not over it)
	static constexpr const char *TABS[] = { "tab:notebook", "tab:calculator", "tab:reference", "tab:planner", "tab:reactions", "tab:metals", "tab:acids" }; // (Stage 1173: the log, the chart; Stage 1368: the acids)
	static constexpr int TAB_COUNT = static_cast<int>(std::size(TABS));
	static constexpr const char *PAGES[] = { "elements", "compendium", "reactions", "densities", "solubility", "dyes", "metals", "mixtures" }; // (Stage 1277: the species' table became the compendium; Stage 1486: the four tables, Stage 58's solubility page the table)
	static constexpr int PAGE_COUNT = static_cast<int>(std::size(PAGES)), FIRST_TABLE_PAGE = 3;
	static_assert(std::tuple_size_v<decltype(ref_from)> == static_cast<size_t>(std::size(PAGES)));
	static constexpr int MIXTURES_PAGE = 7; // (Stage 1730) the named mixtures met: in the tables' panel alone (the notebook's strip has no entry for it)
	static constexpr const char *KINDS[] = { "mass", "moles", "solution", "dilution", "reaction" };
	// close, erase; x, its transform, y, its transform, fit; log every 1, 5, 30 s, stop (Stage 234: Ui::name_at's too)
	static constexpr const char *CALC_TO_PAGE = "what one substance does with another: on its page (the "; // (Stage 1404)
	static constexpr const char *NOTE_BUTTONS[] = { "close", "erase", "x", "tx", "y", "ty", "fit", "log:1", "log:5", "log:30", "unlog" };
	static Rect notebook_rect(const std::string &what); // (the reference's strip: `ref_button`, which pages the bench gives)
	static Rect plot_area() { return Rect{ NOTEBOOK.x + 60, NOTEBOOK.y + 370, NOTEBOOK.w - 90, 330 }; }
	// the notebook's columns: its labels, in the order first written
	std::vector<std::string> note_labels() const;
	bool note_celsius(const std::string &label) const;
	// the plot's points: y's entries against the time, or against x's entry of the same moment, each transformed
	std::vector<std::pair<double, double>> plot_points() const;
	// (Stage 145, GAME_SPEC §13.9) every export the bench has now, as named files; the plot and the report as the
	// panels have them
	std::vector<exports::File> make_exports() const;
	exports::Plot plot_export() const;
	std::vector<exports::ReportRow> report_rows() const;
	bool notebook_press(float x, float y);
	// (Stage 55) the write row's number into the notebook under its label; the label stays for the next
	void write_note();
	// ---- the supplies' pictures (Stage 61): what is drawn of a supply, as a key (FNV-1a: the same on every build of
	// the same source, so a picture built ahead is found again), and what it is rendered by (Stage 86: the renderer's
	// files, RENDERER_KEY; what bodies a view composes here is "pictures", the key's version); a box's pixels read from
	// a scene; one captured alone
	OpticsRoom room_was, room_drawn; // (the wall behind glass, and as it is painted)
	// (Stage 301, GAME_SPEC §13.20) what the screen draws of one lab of a pair: a face. The screen's own members hold the
	// face of the lab shown (the toggle's; side by side, the half last pointed at); `other_face` the other lab's, kept
	// in step (refresh): swapped in to draw that lab, and back (swap_face). One selection, hand, view and panels: the
	// screen's, both faces'
	struct Face {
		bool ideal_shown = false;
		ReasonWords message;
		uint64_t viewed = 0;
		LabView lab_view, view;
		int supply_base = 0, cabinet_count = 0;
		unsigned cabinet_tabs = 1;
		std::vector<int> cabinet_parts;
		DrawList list;
		OpticsScene scene;
		float phase_was = -1.0f;
		View composed_at = view_whole(VIEW_ROOM);
		std::vector<FallingDrop> falls;
		uint64_t flat_composed = ~0ull;
		std::vector<OpticsBody> flat_bodies;
		std::map<std::string, ViewerState> viewers;
		ColourReader colour_reader;
		std::map<std::string, Picture> balances, meters, spectro_shows;
		std::map<std::string, std::array<double, 401>> flame_glows;
		std::map<std::string, std::vector<std::pair<double, double>>> flame_spikes;
		// (Stage 664) each lab's flames and clouds as last drawn: what they come from, and go to, is their own lab's
		std::map<std::string, FlameField> flame_fields;
		std::map<std::string, FlameShown> flames_shown;
		std::map<std::string, CloudField> cloud_fields;
		std::map<std::string, CameraState> cameras;
		std::deque<OpticsRelay> relays_at_view;
		std::map<std::string, OpticsPrint> prints; // (Stage 345)
		std::deque<OpticsPrint> prints_at_view;
		OpticsScene reading;
		double reading_ms = -1.0e30;
		OpticsRoom room_was, room_drawn;
		std::vector<ItemView> streams, tubing_glass;
		std::vector<OpticsTube> stream_tubes, tubing_tubes;
		std::map<std::string, Flowing> flowing, flows_found; // (Stage 666: each lab's own)
	};
	Face other_face;
	bool faced = false; // a pair stands, and other_face is its other lab's
	void swap_face();
	void refresh_face(); // what refresh() makes of the lab drawn: its view, the cabinet's
	bool same_items() const; // whether the other face's items are this one's, index for index
	bool capture_ahead = false; // (a host's: supplies with no picture captured apart, one at a time)
	// (Stage 528) a supply's key, kept with what it was spelled from (each field the spelling reads, a number by its
	// bits): composing, painting and follow_pictures ask every supply's at every frame, and a supply hardly ever changes
	struct KeptKey {
		std::tuple<std::string, std::string, std::string, uint64_t, uint64_t, int, int, uint64_t, uint64_t, bool> of;
		std::vector<std::tuple<std::string, char, uint64_t, int64_t, uint64_t>> holds;
		std::string key;
	};
	mutable std::map<std::string, KeptKey> kept_keys; // by the supply's id
	mutable std::array<std::string, DRAWN_KINDS + 1> kept_part_keys; // a part's box's: nothing it reads changes
	const std::string &picture_key(const ItemView &s) const;
	static std::string spell_picture_key(const ItemView &s);
	// the wall's grey where no body is (as the room's shapes draw it)
	static double wall_at(const OpticsRoom &room, double x, double y);
	static Picture capture_box(const OpticsScene &scene, const OpticsRoom &room, Rect box);
	// a supply alone in the cabinet's first box, composed; its picture captured now (wait), or apart. (Stage 246) Or
	// a part's box: `supply` part:<kind> (a DRAWN kind's, part:tubing the glass tubing's)
	void capture_one(const std::string &supply, bool wait);
	// (Stage 246, GAME_SPEC §13.1 Supplies) the cabinet's parts' pictures: each part's box (a DRAWN kind's index;
	// DRAWN_KINDS the glass tubing) by its entry's name (part:<kind>), its key, and its part's side in its box, pixels:
	// the bench's (a part fills its square), as small as fits the box
	static std::string part_entry(int k) { return std::string("part:") + (k < DRAWN_KINDS ? DRAWN[k] : "tubing"); }
	static int part_of_entry(std::string_view entry) {
		for (int k = 0; k <= DRAWN_KINDS; ++k) {
			if (entry == part_entry(k)) {
				return k;
			}
		}
		return -1;
	}
	const std::string &part_picture_key(int k) const;
	// (Stage 246) a cabinet's part drawn as the bench draws one, at the box's size: a bench's own square (20 px on a 56 by 30
	// bench) would leave its face too small to read
	static constexpr float part_side() { return CAB_BOX - 36.0f; }
	// at a frame: a picture captured apart taken in; the next supply with none, begun
	void follow_pictures();
	// ---- the searches (Stage 61): a field over Supplies and one over Storage
	static Rect search_rect(int which) { return which == 1 ? Rect{ CABINET.x + CABINET.w - 16 - 200, CABINET.y + 14, 200, 30 } : Rect{ OUTBOX.x + OUTBOX.w - 230, OUTBOX.y + 5, 222, 26 }; }
	bool search_press(float x, float y);
	bool type_search(Ui::Key key, uint32_t codepoint);
	void paint_search(int which);
	bool type_note(Ui::Key key, uint32_t codepoint);
	// ---- the calculator (GAME_SPEC §13.1, Stage 58): what it works out, its fields, what follows
	struct CalcField {
		std::string label;
		bool formula = false;
	};
	std::vector<CalcField> calc_fields_of() const;
	const chem::Reaction &calc_reaction_def() const {
		const auto all = lab_reactions();
		return all[static_cast<size_t>(std::clamp(calc_reaction, 0, static_cast<int>(all.size()) - 1))];
	}
	std::optional<double> calc_number(int k) const;
	struct CalcResult {
		bool ok = false;
		std::vector<std::string> lines;
		double main = 0.0;
		std::string label, unit;
	};
	CalcResult calc_result() const;
	void calc_press(float x, float y);
	bool type_calc(Ui::Key key, uint32_t codepoint);
	void paint_calculator();
	// ---- the reference (GAME_SPEC §13.1, Stage 58): the simulation's own tables
	void paint_reference();
	// ---- the planner (GAME_SPEC §13.1, Stage 60): a target, the route back to it, what each step needs, the goal
	chem::SpeciesId plan_species() const;
	// what step k is asked to make: the target, or the first reactant of the step before that some reaction makes
	chem::SpeciesId plan_asked(size_t k) const;
	std::vector<plan::Step> plan_route() const;
	plan::Plan plan_now() const;
	void plan_press(float x, float y);
	bool type_plan(Ui::Key key, uint32_t codepoint);
	void paint_planner();
	void paint_notebook();
	// ---- (Stage 1173, GAME_SPEC §13.29) the notebook's reaction log and metal chart, its tabs 4 and 5: each process seen
	// running, once (kept with progress); a row a metal met, from the chart the engine made at build
	static constexpr int LOG_TAB = 4, CHART_TAB = 5;
	static constexpr int ACID_TAB = 6; // (Stage 1368, §13.30) the acid chart: a row an acid or a base met
	static bool list_tab(int tab) { return tab == LOG_TAB || tab == CHART_TAB || tab == ACID_TAB; }
	ReactionLog reaction_log;
	// a list's scroll: where it goes (px down from its top) and where it is drawn, eased there by the screen's clock (no
	// frame's jump: SM1's rule on the screen's own panels); a row logged above what is shown moves both, so nothing moves
	struct Scrolled {
		double to = 0.0, at = 0.0;
	};
	Scrolled log_scroll, chart_scroll, acid_scroll;
	static constexpr double SCROLL_EASE_S = 0.12; // the easing's time constant
	static constexpr double SCROLL_NOTCH_PX = 60.0; // a wheel's notch
	static constexpr float LOG_SIZE = 15.0f, LOG_NOTE_SIZE = 13.0f, LIST_GAP = 12.0f;
	static constexpr float CHART_ROW_H = 92.0f;
	// (Stage 1368) an acid row: its name, the pKa's numbers, the plot of its forms' shares, the axis, a line a colour change
	static constexpr float ACID_HEAD_H = 36.0f, ACID_PLOT_H = 60.0f, ACID_AXIS_H = 16.0f, ACID_CHANGE_H = 15.0f;
	float acid_row_height(size_t changes) const {
		return ACID_HEAD_H + ACID_PLOT_H + ACID_AXIS_H + static_cast<float>(changes) * ACID_CHANGE_H + LIST_GAP;
	}
	static Rect list_area() { return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 56, NOTEBOOK.w - 40, NOTEBOOK.h - 76 }; }
	// a row as laid: the log's (its index in the log, newest first on the screen) or the chart's (its row), its box at the
	// scroll drawn, its runs, its words for who reads the screen
	struct ListRow {
		std::string name; // "reaction:K" (K from 0, the newest), "metal:<ion>"
		Rect box;
		std::vector<typeset::Laid> laid;
		std::string said;
		const MetalRow *metal = nullptr;
		const AcidRow *acid = nullptr; // (Stage 1368) "acid:<its most acid form>"
		int logged = -1; // (Stage 1846) a reaction's: its row in the log, the oldest 0
		float fade = 1.0f; // 1 wholly in the list; fading as it leaves it, 0 with half of it out
	};
	std::vector<ListRow> list_rows() const; // the tab shown's (none on another)
	std::string log_row_name(const LoggedReaction &r) const; // (Stage 1873) what a row is called, as it may be shown; "" for none
	bool log_press(float x, float y); // (Stage 1873) a row of the log pressed: its reaction's page
	float log_row_height(const LoggedReaction &r) const;
	std::vector<typeset::Run> log_note_runs(const LoggedReaction &r) const; // (Stage 1873) its second line, which may wrap
	// (Stage 1488, SM1) each row's height as shown, oldest first: a row's height changes with what its words say (its bench
	// solved), and eases from where it stood to there, the rows under it moving with it, the scroll limit with the total;
	// none while the log's tab is shut (every row then shown at its height)
	std::vector<double> log_h;
	float log_shown_h(size_t row) const;
	std::vector<typeset::Run> log_row_runs(const LoggedReaction &r) const;
	std::string log_row_words(const LoggedReaction &r) const; // (Stage 1514) its equation in words, as it may be told (shown_as)
	double list_height(int tab) const; // all its rows, px
	bool list_rect(const std::string &name, Rect &r) const;
	std::string bench_id() const;
	void see_reactions(); // as each view of the real lab is taken
	void ease_lists(double seconds);
	bool lists_moving() const { return log_scroll.at != log_scroll.to || chart_scroll.at != chart_scroll.to || acid_scroll.at != acid_scroll.to; }
	bool lists_wheel(float x, float y, double notches); // the wheel over the log or the chart: true where it took it
	void paint_lists();
	void paint_acid_row(const ListRow &row); // (Stage 1368) its plot, its pKa, the colour changes met
	// ---- the report (GAME_SPEC §13.2, Stage 54): once a tutorial is complete, under its card in place of the readout
	bool report_active() const { return tutorial && tutorial->view().state == TutorialView::Complete && !tutorial->report().empty(); }
	void clear_report();
	// ---- predictions (GAME_SPEC §13.2, Stage 55): the report's items marked `predict`, typed and made before the run's
	// end, in place of the readout while any is still to make; kept as made, shown beside the result
	std::vector<int> predicted_items() const;
	int predictions_made() const;
	bool predicting() const { return running() && predictions_made() < static_cast<int>(predicted_items().size()); }
	// shown in place of the readout while nothing is selected: an item chosen shows its own readout and controls
	bool predict_shown() const { return predicting() && selected < 0; }
	static Rect guess_field(int n) { return Rect{ READOUT.x + 300, TUTOR.y + TUTOR.h + 100 + static_cast<float>(n) * 70, 150, 30 }; }
	Rect guess_make() const { return Rect{ READOUT.x + 16, TUTOR.y + TUTOR.h + 100 + static_cast<float>(predicted_items().size()) * 70, 120, 34 }; }
	void make_predictions();
	bool predict_press(float x, float y);
	bool type_predict(Ui::Key key, uint32_t codepoint);
	void paint_predict();
	// (Stage 679) a row 96 px apart under the card, where that would take "check" past the screen's foot closer (80 px at
	// the least) and then begun higher, over the finished card's foot: a press there is a hand's, on the screen
	float report_lines() const { return tutorial ? std::max(1.0f, static_cast<float>(tutorial->report().size())) : 1.0f; }
	// (the train's gate, 2026-12-22: an item whose chips wrap to rows past its pitch takes the room they need, so the next
	// item and "check" are under them, not under its chips; the entropy report's last item put three rows over "check")
	float report_extra(int k) const;
	float report_extra_before(int k) const {
		float e = 0.0f;
		for (int j = 0; j < k; ++j) {
			e += report_extra(j);
		}
		return e;
	}
	float report_pitch() const { return std::clamp((READOUT.y + READOUT.h - 44 - (TUTOR.y + TUTOR.h + 70) - report_extra_before(static_cast<int>(report_lines()))) / report_lines(), 80.0f, 96.0f); }
	float report_top() const { return std::min(TUTOR.y + TUTOR.h + 70, READOUT.y + READOUT.h - 44 - report_lines() * report_pitch() - report_extra_before(static_cast<int>(report_lines()))); }
	Rect report_field(int k) const { return Rect{ READOUT.x + 300, report_top() + static_cast<float>(k) * report_pitch() + report_extra_before(k), 150, 30 }; }
	Rect report_check() const {
		const int n = static_cast<int>(tutorial->report().size());
		return Rect{ READOUT.x + 16, report_top() + static_cast<float>(n) * report_pitch() + report_extra_before(n), 120, 34 };
	}
	// (Stage 85) a choice's chip, under its item's label: in rows across the readout, each as wide as its label
	Rect report_chip(int k, int i) const;
	// the chips picked of a choice item, as '1' and '0' in its answer
	bool picked(size_t k, size_t i) const { return k < answers.size() && i < answers[k].size() && answers[k][i] == '1'; }
	void check_report();
	std::vector<ReportCheck> judged() const; // (Stage 211)
	int64_t checks_made = 0; // (Stage 211) the report's "check" pressed, since the screen opened
	bool report_press(float x, float y);
	bool type_report(Ui::Key key, uint32_t codepoint);
	void paint_report();
	std::string report_says(size_t k) const; // (Stage 1120) what a field's check says, as drawn under it ("" unchecked)

	// the readout's "+": a reading of the chosen item into the notebook (Stage 54)
	std::vector<std::pair<std::string, Rect>> record_buttons() const;
	static std::string record_name(const std::string &what) {
		// (Stage 546: each by its own name: a multimeter's volts, a rotor's speed and an index all said mL)
		static constexpr std::pair<const char *, const char *> NAMES[] = { { "celsius", "+ T" }, { "reading_c", "+ T" }, { "ph", "+ pH" }, { "us_cm", "+ uS/cm" }, { "reads_g", "+ mass" },
			{ "kpa", "+ kPa" }, { "absorbance", "+ A" }, { "volts", "+ V" }, { "amps", "+ A" }, { "nm", "+ nm" }, { "rpm", "+ rpm" }, { "nd", "+ index" }, { "g_cm3", "+ density" },
			{ "front_mm", "+ front" }, { "spread_mm", "+ spread" }, { "scan_mm", "+ radius" }, { "cloud_ml", "+ cloud" }, { "boundary_ml", "+ boundary" }, { "tap", "+ tap" } };
		for (const auto &[its, name] : NAMES) {
			if (what == its) {
				return name;
			}
		}
		return "+ mL";
	}

	// ---- the debug panel (§13.6): the selected item from the inside
	static Rect debug_button() { return Rect{ MENU_X + 162, 304, 142, 36 }; } // (Stage 779: the clock's menu)
	// (Stage 90) the room's lights: a click dims them a step, from the last back to full
	static Rect lights_button() { return Rect{ MENU_X + 16, 304, 142, 36 }; } // (Stage 779: the clock's menu)
	static constexpr double LIGHT_LEVELS[] = { 1.0, 0.3, 0.1, 0.03, 0.01 };
	double room_level = 1.0;
	// (Stage 1222) the lights a dimmer: where they are set (`room_set`, 1 % to 100 %), the room drawn at `room_level`, which
	// follows it in its logarithm over some 0.25 s (SM1); a click steps it as Stage 90's did, a drag along the button moves
	// it a decade a button's width (right brighter), from where it was set at the press
	double room_set = 1.0;
	bool lights_drag = false, lights_moved = false;
	float lights_from_x = 0.0f;
	double lights_from = 1.0;
	static constexpr double LIGHTS_LEAST = 0.01, LIGHTS_EASE_S = 0.08, LIGHTS_PX_PER_DECADE = 110.0;
	void lights_slide(float x);
	void lights_let_go();
	void lights_ease(double seconds);
	// step, export, up, down, close; and (Stage 46) the infrared view's switch, beside the panel's title
	static Rect debug_rect(int k) { return k == 5 ? Rect{ DEBUG.x + 390, DEBUG.y + 12, 110, 30 } : k == 6 ? Rect{ DEBUG.x + 270, DEBUG.y + 12, 110, 30 } : Rect{ DEBUG.x + 20 + static_cast<float>(k) * 98, DEBUG.y + 56, 90, 30 }; }
	static constexpr const char *DEBUG_BUTTONS[] = { "step", "export", "up", "down", "close", "infrared", "facts" };
	static constexpr int DEBUG_BUTTON_COUNT = 7;
	bool debug_press(float x, float y);
	// exactly one step, the clock paused; under a tutorial only while it lets the clock run
	void step_once();
	// the panel's lines: text, colour, size
	struct Line {
		std::string text;
		uint32_t colour;
		float size;
		float indent;
	};
	std::vector<Line> debug_lines() const;
	void paint_debug();

	// what a tutorial's checks read of the screen
	TutorialScreen screen_now() const;
	void follow();
	// (Stage 55) the next lesson: the first in the catalogue's order with a tutorial, not yet done
	int next_lesson() const;
	void play();

	// a lab opened in place of the one open (reset, another experiment): the screen as it opens
	void begin(std::unique_ptr<Lab> again, const char *why);
	// (Stage 196, GAME_SPEC §13.9: ui_resume.cpp) the screen's work as chem-screen/1, and set from it (on the lab
	// placed, where one is given): refused, nothing set
	json screen_work() const;
	// (Stage 196) a resume point: the lab's save and the screen's work; (Stage 822) with what stopped the lab, where it
	// stopped on an invariant (Lab::failure), so its save names it
	json resume_json() const;
	static constexpr size_t FAILURE_RECORDS = 200; // (Stage 822) a stopped lab's export: at least its journal's last 200 records
	bool set_screen_work(const json &work, std::unique_ptr<Lab> placed, std::string &why);
	// ---- the experiments (§13.7, Stage 41): a button over the cabinet, the list over the bench
	static Rect menu_button() { return Rect{ MENU_X + 16, 78, 288, 36 }; } // (Stage 779: the clock's menu)
	// (Stage 78) one column of rows under a search field, as many on the screen as fit, scrolled a whole row at a
	// time (the wheel or a trackpad's two fingers anywhere while it is open, or its bar held), as Supplies' cabinet is;
	// a row the search leaves, or out of sight, is not drawn and takes no press
	static constexpr float MENU_ROW = 84, MENU_TOP = 120; // (the rows' first, under the panel's top)
	static constexpr int MENU_ROWS = 10; // on the screen at once
	// (Stage 1865) the puzzles' rows are of one line of summary, under their sections' headings: as many as fit
	static constexpr float PUZZLE_ROW = 56, SECTION_H = 28;
	static bool puzzle_row(const Rect &row) { return row.h <= PUZZLE_ROW; }
	float menu_row_h() const { return menu_puzzles ? PUZZLE_ROW : MENU_ROW; }
	bool menu_headed() const { return menu_puzzles && menu_query.empty(); } // (a search's rows are by nearness, not by section)
	bool menu_heads(int j) const; // whether a heading stands over the j-th row when it is not the first in sight
	static Rect menu_rect() { return Rect{ 460, 64, 1000, MENU_TOP + MENU_ROW * MENU_ROWS + 8 }; }
	static Rect menu_field() { return Rect{ menu_rect().x + 16, menu_rect().y + 66, 420, 38 }; }
	// the entries the query leaves, in the catalogue's order; the first shown again
	void menu_filter();
	int menu_most_from() const; // (Stage 1865) the first row shown when the last stands at the panel's foot
	void menu_scroll(int rows) { menu_from = std::clamp(menu_from + rows, 0, menu_most_from()); }
	// opened, the list is the whole catalogue with what is shown in sight; closed, its query is let go
	void set_menu(bool open);
	// the j-th row the search leaves (none where it is scrolled out of sight)
	std::optional<Rect> menu_row(int j) const;
	// its scroll bar (none while every row left is on the screen): the track, and the thumb on it
	static Rect menu_track() { return Rect{ menu_rect().x + menu_rect().w - 20, menu_rect().y + MENU_TOP, 8, MENU_ROW * MENU_ROWS - 8 }; }
	Rect menu_thumb() const;
	// the bar held at y: the row whose share of the track y is at
	void menu_scroll_to(float y) {
		const Rect t = menu_track();
		menu_from = static_cast<int>(std::lround(std::clamp((y - t.y) / std::fmax(t.h, 1.0f), 0.0f, 1.0f) * static_cast<float>(menu_most_from())));
	}
	// a trackpad's two fingers (a pan of dy pixels): the rows move with them, a whole row at a time
	void menu_panned(float dy);
	// a key while the list is open: its field's (text, backspace), enter opens the first row left, escape clears the
	// query or, with none, closes the list
	bool type_menu(Ui::Key key, uint32_t codepoint);
	// opens the k-th experiment: its bench, its tutorial (or none); the screen's mode stays
	bool open_experiment(int k, std::string &why);
	bool open_again(const Tables &tables, const char *why_placed, std::string &why); // (Stage 1207: the reset's, ui_press.cpp)
	// the entry that is the bench and the tutorial open now, -1 for none
	int shown_now() const;
	// a press on the experiments: the button, the list (which takes every press while it is open)
	bool menu_press(float x, float y);
	void paint_menu();
	// ---- the tutorial's switch (Stage 41): on its card, while there is one
	bool strict_shown() const { return tutorial != nullptr && !puzzle_shown() && !notices_open && !debug_open; }
	static Rect strict_rect() { return Rect{ TUTOR.x + TUTOR.w - 168, TUTOR.y + 10, 150, 28 }; }

	// ---- a running tutorial allows only its step's gestures (§13.2), while it is strict (Stage 41)
	bool running() const { return tutorial && tutorial->view().state == TutorialView::Running; }
	bool guided() const { return running() && strictly(); }
	// its clock stands while the step asks for a gesture; free, the clock is the player's
	// (Stage 79: not while a hand works a physical control, a plunger's handle: what it does takes the lab's time; Stage 1412:
	// nor while a tap fills to the height its bar was pressed at)
	// (Stage 1575) as a tap's fill runs it (Stage 1412), a dipped loop held in a flame runs the clock: its drop dries and its
	// salt goes into the flame
	bool loop_in_flame() const {
		return std::any_of(view.items.begin(), view.items.end(), [](const ItemView &v) { return !v.flame_bead.empty(); });
	}
	bool held() const { return guided() && !tutorial->waiting() && plunging < 0 && !stand_running && tap_fill < 0 && !loop_in_flame(); }
	bool asks_click(const std::string &what) const;
	bool asks_drag(int index) const;
	// refused, with what the step asks for instead
	bool details_by_right = false; // (Stage 1028) the details opened by the right button on an item, held until visited
	float right_x = -1.0f, right_y = -1.0f; // (Stage 1191) where the right button opened them: the pointer there has not yet gone to them
	// (Stage 1363, Playtest: "Not now" said the whole step with its crucible already weighed, and a player weighed it again
	// until they gave up) what the step asks still, said by every refusal: its text without the parts done (§13.2)
	std::string asks_still() const {
		const TutorialView &t = tutorial->view();
		return t.left == t.text ? "The tutorial asks: " + t.text : "Still to do: " + t.left;
	}
	bool not_now() {
		const TutorialView &t = tutorial->view();
		message = tutorial->waiting() ? "Not now: wait for the lab (" + t.title + ")" : "Not now. " + asks_still();
		if (carrying && drag >= 0 && drag < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(drag)].kind == "burner") {
			message += " " + HEAT_HOW; // (Stage 1028, Playtest: a burner set on the square under a crucible)
		}
		return false;
	}
	// (Stage 1028, Playtest: "putting a burner under a vessel works only by clicking the burner onto the vessel, and no
	// refusal says so") said by every refusal about a burner and a vessel
	inline static const std::string HEAT_HOW = "To heat a vessel, pick up the burner and click it onto the vessel: it goes under it, on a stand.";
	// (Stage 1047, Playtest: a part set on a taken square in a step that asks a free one answered "Not now" ~8 times) what
	// a step asked to be set on a free square, set on one something stands on: what stands there, and the step's ask
	bool not_free(int target) {
		const std::string there = target < static_cast<int>(view.items.size()) ? "\"" + id(target) + "\" stands there" : "something stands there";
		message = there + ": set it on a free square. " + asks_still();
		return false;
	}
	bool allowed_click(const std::string &what) { return !guided() || asks_click(what) || (frees(what) && may_clear()) || not_now(); }
	// (Stage 689, GAME_SPEC §13.2 "What is in the way") A command of the step's own the lab refused, and why: until the
	// step passes, a gesture the step does not ask for is taken where, tried on a copy of the lab, that command is no
	// longer refused so. After it, what refused the clearing itself (a thing it named had something in its own way).
	struct InTheWay {
		std::vector<std::string> commands; // the refused one last (before it, a supply's taking out)
		Reason reason;
		int step = 0;
	};
	std::vector<InTheWay> in_the_way;
	std::string last_take; // the last supply taken out, as its command
	std::optional<std::set<std::string>> commands_seen; // (Stage 1438) Ui::take_commands: none until it is asked
	bool clearing = false; // a gesture not asked for, its next command taken only where it clears
	bool cleared = false; // it did: the rest of the gesture is its own
	static constexpr size_t MOST_IN_THE_WAY = 4;
	// a click a hand takes a thing off, opens, shuts or lets go with
	static bool frees(const std::string &what);
	// whether the lab refused something of this step's; the gesture now made is then tried (act)
	bool may_clear();
	bool clears(const std::string &command);
	void keep_refusal(const json &command);
	// The editor's command, as the step's last gesture: tried on a copy of the
	// lab first, and refused if the step's checks would not then hold (§13.2):
	// a tutorial cannot be left with a part or a rig set wrong.
	bool guided_commit(const json &command);
	// what a step's typed gesture allows: text that is still the start of what it asks to type
	bool allowed_text(const std::string &text);
	// a drop where the step's drag goes: onto its item, into a free square, the outbox or the cabinet
	bool guided_drop(int index, int target, float x, float y);

	// the bench's squares (§13): 40 px on a bench of 28 x 15
	float square() const { return std::fmin(BENCH.w / static_cast<float>(view.cols), BENCH.h / static_cast<float>(view.rows)); }
	// (Stage 102, GAME_SPEC §13: the scale follows the bench) a bench's drawing scale, its square's share of 40 px: 1 on
	// the lab's bench of 15 rows; everything on the bench drawn at it (its glass at GLASS_PX_PER_CM times it)
	float px_scale() const { return square() / static_cast<float>(glass::SQUARE_PX); }
	float glass_px_per_cm() const { return GLASS_PX_PER_CM * px_scale(); }
	Rect square_rect(int col, int row) const { return Rect{ BENCH.x + static_cast<float>(col) * square(), BENCH.y + static_cast<float>(row) * square(), square(), square() }; }
	// an item's footprint on the bench
	// (Stage 557) whether an instrument under a vessel stands on its own squares, the vessel's foot over them (set on it); one
	// set under a vessel stands where the vessel does
	static bool on_own_squares(const ItemView &instrument, const ItemView &vessel) {
		return instrument.col >= 0 && vessel.col >= instrument.col && vessel.col + vessel.w <= instrument.col + instrument.w && vessel.row + vessel.h == instrument.row + instrument.h;
	}
	Rect foot(const ItemView &v) const { return Rect{ BENCH.x + static_cast<float>(v.col) * square(), BENCH.y + static_cast<float>(v.row) * square(), static_cast<float>(v.w) * square(), static_cast<float>(v.h) * square() }; }
	// a vessel's foot above its footprint's floor: the floor's plate, a square at half scale (Stage 265: the user's,
	// "one grid square above" the bench's bottom; 34 before); with a burner under it, 40 + 94
	static constexpr float STAND = 40;
	// (Stage 265, the user: "the background white directly on the floor's edge") the bench's grid line, a pixel's strip
	// over each square's edge (ui_paint.cpp `ruled`): the floor's top, and so every foot, stands on the line's top, the
	// line under the plate, not over it
	static constexpr float LINE_PX = 1;
	// a foot's height over its footprint's bottom edge, in the screen's pixels
	float stand_px(float lift = STAND) const { return lift * px_scale() + LINE_PX; }
	static constexpr float TALL_MOST = 400; // the tallest glassware is drawn (Stage 52: a burette over a flask, under the top bar)
	// (Stage 71) glassware's one scale, pixels a centimetre: the 250 mL beaker as wide as it was drawn before (90 px)
	static constexpr float GLASS_PX_PER_CM = static_cast<float>(glass::PX_PER_CM); // (glassware.hpp, Stage 650)
	// (Stage 319, GAME_SPEC §12.3) the bench's depth: a laboratory bench's (EN 13150's 750 mm; docs/DATA_SOURCES.md,
	// "The bench's depth"), its placed layer in the middle of it and the wall flush at its back; so the wall stands half
	// of it behind the bench's plane, at the bench's scale (pixels at 1x)
	static constexpr double BENCH_DEPTH_CM = 75.0;
	double wall_px() const { return 0.5 * BENCH_DEPTH_CM * glass_px_per_cm(); }
	// (Stage 183) the drawn sizes, the displays and the jacks of the kinds written as components: their entries
	// (ui_kinds.cpp; Stage 185 the instruments': a balance, a spectrophotometer, a viewer, a thermal camera)
	static bool jack_at(const std::string &kind, const Rect &r, std::string_view name, Jack &out) {
		for (const Jack &j : jacks_of(kind, r)) {
			if (name == j.name) {
				out = j;
				return true;
			}
		}
		return false;
	}
	std::string supply_text; // (Stage 151) what is typed for a supply's voltage or current; (Stage 278) a syringe's volume
	bool hold_rects(int index, Rect &hold, Rect &free) const;
	bool supply_rects(int index, Rect &volts, Rect &amps) const; // its two set buttons, while it is selected on the bench
	bool type_supply(Ui::Key key, uint32_t codepoint);
	// (Stage 1170, R-LESSON-2) the player's own label on the chosen vessel: its button by the readout's title, or while
	// it is typed its field over that row; the vessel typed for ("": none) and what is typed
	std::string relabel_of, relabel_text;
	bool relabel_rect(int index, Rect &r) const;
	bool type_relabel(Ui::Key key, uint32_t codepoint);
	static constexpr float INVERTED_GAP = 24; // an upside-down vessel's mouth above the mouth it pours into
	// the square of an item's footprint its body's centre is on, as it would stand on the bench
	void body_square(int index, int &c, int &r) const;

	// how large an item is drawn
	void size_of(const ItemView &v, float &w, float &h) const;
	// (Stage 1429, GAME_SPEC §13 A balloon's shape) a balloon's neck: held at the outside of the mouth it is on (its own
	// radius on none), cm; its rubber, g (its cell's wall); its rubber as a vessel's glass, upside down (none: burst)
	double balloon_mouth_cm(const ItemView &v) const;
	static double rubber_g(const ItemView &v);
	std::shared_ptr<const glass::Vessel> balloon_shape(const ItemView &v) const;
	// (Stage 1429) each balloon's shape as last drawn: held while no point of its drawn outline has moved by more than a
	// quarter of the screen's pixel at the view since (what its rays were traced through is kept the while)
	// (Stage 1647) what each balloon was last asked at and the answer
	struct BalloonDrawn {
		double gas = -1.0, mouth = -1.0, rubber = -1.0, quarter = -1.0;
		std::shared_ptr<const glass::Vessel> held, shape;
	};
	mutable std::map<std::string, BalloonDrawn> balloon_drawn;
	mutable int64_t balloon_asks = 0, item_asks = 0; // (Stage 1647) balloon_shape's calls; item_at's (Ui::balloon_asks, item_asks)
	bool balloon_hold_legacy = false; // (Stage 1647) a test's switch: the hold as Stage 1429 made it (one entry for an id, no memory)
	mutable int64_t balloon_solves = 0; // (Stage 1647) the shapes solved anew (Ui::balloon_solves)
	bool balloon_log = false;
	mutable std::set<std::string> balloon_states; // (Stage 1647) each state a balloon was asked at, when balloon_log
	mutable int64_t balloon_compares = 0; // (Stage 1647) balloon_moved_cm's calls (Ui::balloon_compares)
	static double balloon_moved_cm(const glass::Vessel &a, const glass::Vessel &b);

	// ---- the spectral viewer (GAME_SPEC §13.1, Stage 42; Stage 185 its parts' rectangles: ui_kinds.hpp)
	// A place of an item in its own frame (0 to 1 across and down its rectangle, upright) on the screen, as it is
	// drawn now: upside down with it, turned with it; and the way back
	void place_on(int index, double u, double v, float &x, float &y) const;
	void frame_of(int index, float x, float y, double &u, double &v) const;
	// Where a viewer's probe reads (the middle of its disc): in hand, where the pointer is; fixed on an item or a
	// part that is on the screen, at its place of it; on the room, there; else resting in its holder (false)
	bool probe_point(int index, float &x, float &y) const;
	// what takes the probe up: its disc and its handle
	bool probe_grab(int index, float x, float y) const;
	// the readout's button that puts the probe back in its holder, while its viewer is selected on the bench
	bool probe_home_rect(int index, Rect &r) const;
	// a lit burner's flame over its body `r`: from a short one, barely open, to a tall one, wide open
	// (Stage 313, GAME_SPEC §12.5 A flame's fields) a lit burner's flame: its field's box over its bore (a Bunsen's
	// top, a spirit burner's wick, Stage 124), at the bench's scale (its drawn width 56 px at 1x, a spirit burner's 40:
	// Stage 134) times its look's `drawn`; and pixels a metre there
	static float flame_px_m(const Rect &r, const ItemView &v);
	// its ladder (data/flame.json "field") and where on it: a Bunsen's valve and collar (Stage 523), a spirit burner's burning (to 0.5 % of its
	// wick's rate: a step's burning moves by less, and a pixel keeps its history while its flame is the same)
	static const char *flame_kind(const ItemView &v) { return v.spirit ? (v.make.empty() ? "spirit" : v.spirit_kind.c_str()) : v.make.empty() ? "bunsen" : v.make.c_str(); } // (Stage 565: a cartridge's own; Stage 587: a spirit burner's fuel's)
	static flame_field::Point flame_param(const ItemView &v) { return v.spirit ? flame_field::Point(std::round(v.burning * 200.0) / 200.0) : flame_field::Point(v.make.empty() ? v.valve : v.flame_valve, v.air); }
	// (Stage 320) under what stands `gap_m` over its bore (0: nothing; Stage 648: `over` which, flame_field::Over): its
	// field's box there
	static Rect flame_rect(const Rect &r, const ItemView &v, double gap_m = 0.0, int over = flame_field::GAUZE);
	// (Stage 124) a spirit burner's cap over its collar
	static Rect spirit_cap_rect(const Rect &r) {
		const float k = r.w / 40.0f;
		return Rect{ r.cx() - 9 * k, r.y - 12 * k, 18 * k, 13 * k };
	}
	// (Stage 90) the burner whose lit flame is at (x, y), or -1
	int flame_at(float x, float y) const;
	// (Stage 313) where burner i's flame is pointed at: its box up to the lowest bottom of what stands over it (a
	// crucible, a gauze: what is there is the thing, not the flame behind it); the tripod and the burner stand on
	// the bench and do not cut it
	Rect flame_open(int i) const;
	// (Stage 320, GAME_SPEC §12.5 "Under a floor") the gap from burner i's bore to that lowest bottom over its free flame
	// (m, to a 20th of a millimetre: a pixel keeps its history while its flame is the same), or 0: nothing over it
	// (Stage 588: of its flame as drawn, where that is given: going down, its floor was lost while it was still tall)
	double flame_gap_m(int i, const ItemView *as = nullptr) const;
	// (Stage 1803) the one reading the four are of: what stands over its flame, its gap and its half width, each by the share
	// of it that is a floor (floor_share: its nearness to the bench's plane, and what of the flame it covers)
	struct FlameFloor {
		double gap_m = 0.0, over_m = 0.0;
		int item = -1;
	};
	FlameFloor flame_floor(int i, const ItemView *as = nullptr) const;
	float floor_share(int j, const Rect &a, const Rect &f) const;
	// (Stage 319) the half width of what stands over a burner's flame (m, at the flame's scale; 0: nothing)
	double flame_over_m(int i, const ItemView *as = nullptr) const;
	// (Stage 616) what stands over burner i's flame, its floor: an item's index, or -1: nothing (Stage 588: of its flame as drawn)
	int flame_floor_item(int i, const ItemView *as = nullptr) const;
	// (Stage 648) what that is on the bench (flame_field::Over): a crucible in its triangle, or a vessel on a gauze (of its
	// flame as drawn, where that is given)
	int flame_over(int i, const ItemView *as = nullptr) const;
	// letting go of a probe: on its own screen it reads that (a frame late); on the rest of its viewer it goes home;
	// on an item or a part it is fixed there, at that place of it (Stage 90: on a lit burner's flame, on the burner, at
	// that place over it); on the room, there; anywhere else, home
	void drop_probing(int index, float x, float y);

	// ---- a thermal camera (GAME_SPEC §13.1, Stage 48; Stage 185 its screen's rectangle: ui_kinds.hpp)
	// the bit its bodies are hidden from its own rays by: one a camera
	uint32_t camera_bit(int index) const;
	// its frame: in hand, where the pointer has it; fixed on the room, there; else over its own screen
	Rect camera_frame(int index) const;
	// what takes the frame up: its handle, a tab over its top right corner
	Rect frame_handle(int index) const {
		const Rect f = camera_frame(index);
		return Rect{ f.x + f.w - 18, f.y - 12, 18, 12 };
	}
	// (Stage 79) a syringe's plunger on the screen: its face's height with `ml` on its scale, and its handle there (a
	// thin bar over the plunger's rod, across the barrel); none for one not upright in the room, or in hand
	float plunger_face(const Rect &r, const glass::Vessel &g, double ml) const {
		const float px_cm = r.h / static_cast<float>(g.height);
		return r.y + r.h - static_cast<float>(g.plunger_least + ml / g.plunger_area()) * px_cm;
	}
	Rect handle_of(const Rect &r, const glass::Vessel &g, double ml) const {
		const float px_cm = r.h / static_cast<float>(g.height), w = static_cast<float>(g.handle) * px_cm;
		const float top = plunger_face(r, g, ml) - static_cast<float>(g.plunger_length) * px_cm, h = HANDLE_H * px_cm / GLASS_PX_PER_CM; // (Stage 134: at the bench's scale)
		return Rect{ r.cx() - w / 2, top - h, w, h };
	}
	static constexpr float HANDLE_H = 7.0f;
	bool plunger_handle(int index, double ml, Rect &h) const;
	// what its scale reads with its handle's middle at height y of the screen
	double plunger_ml_at(int index, float y) const;
	bool plunger_grab(int index, float x, float y) const {
		Rect h;
		return plunger_handle(index, plunger_shown(view.items[static_cast<size_t>(index)]), h) && at_least(Rect{ h.x - 4, h.y - 6, h.w + 8, h.h + 12 }).has(x, y);
	}
	void plunge(float y);
	bool frame_grab(int index, float x, float y) const;
	// letting go of a frame: more than half over its own screen, home (see-through); else fixed on the room there
	void drop_frame(int index, float x, float y);
	// Its controls in the readout, while it is selected on the bench (Stage 48): each a button, its name (locate's
	// "readout:camera:<name>"), what it says, the command it sends, whether it is on
	struct CameraButton {
		Rect r;
		std::string name, label;
		json command;
		bool on = false;
	};
	std::vector<CameraButton> camera_buttons(int index) const;

	// what its screen is given: its frame, how it reads, the span it shows, the palette, what it shows over its picture
	void camera_relay(int index);
	// a frame's step of its search over the reading scene (the room laid out), and what it found: its temperatures and the
	// span it shows them over
	void camera_read(int index);

	// ---- the cabinet (Stage 48): every item in a square box of one size, two to a row, its name under it; as many rows
	// as fit over the trash on the screen, scrolled a whole row at a time (by the wheel over it, or its bar)
	static constexpr float CAB_BOX = 104, CAB_ROW = 114, CAB_TOP = CABINET.y + 100, CAB_BOTTOM = TRASH.y - 8, CAB_BAR_X = CABINET.x + CABINET.w - 14;
	static constexpr int CAB_COLS = 4; // (Stage 779, the mockup: four columns)
	static constexpr float CAB_GAP = 10;
	static int cabinet_shown_rows() { return static_cast<int>((CAB_BOTTOM - CAB_TOP) / CAB_ROW); }
	int cabinet_rows() const;
	int cabinet_most_from() const { return std::max(cabinet_rows() - cabinet_shown_rows(), 0); }
	void cabinet_scroll(int rows) { cabinet_from = std::clamp(cabinet_from + rows, 0, cabinet_most_from()); }
	// the box of the k-th item in the cabinet (none where its row is scrolled out of sight)
	std::optional<Rect> cabinet_box(int k) const;
	// (Stage 241) the k-th of the parts it shows, after its supplies; where a DRAWN kind's (or the tubing's) is
	std::optional<Rect> part_box(int k) const { return cabinet_box(cabinet_count + k); }
	std::optional<Rect> drawn_box(int kind) const {
		for (size_t k = 0; k < cabinet_parts.size(); ++k) {
			if (cabinet_parts[k] == kind) {
				return part_box(static_cast<int>(k));
			}
		}
		return std::nullopt;
	}
	// the DRAWN kind (DRAWN_KINDS: the tubing) of the part box under a point, -1 none
	int drawn_at(float x, float y) const {
		for (size_t k = 0; k < cabinet_parts.size(); ++k) {
			const std::optional<Rect> box = part_box(static_cast<int>(k));
			if (box && box->has(x, y)) {
				return cabinet_parts[k];
			}
		}
		return -1;
	}
	// (Stage 241) its tabs: two rows of four under its title, each as wide as the longer label of its column
	static Rect tab_rect(int theme) {
		// (Stage 779, the mockup) one row of rounded chips under the title, each as wide as its word
		float x = CABINET.x + 16;
		for (int k = 0; k < theme; ++k) {
			x += 14 + 6.6f * static_cast<float>(std::char_traits<char>::length(themes::KEYS[k])) + 5;
		}
		return Rect{ x, CABINET.y + 56, 14 + 6.6f * static_cast<float>(std::char_traits<char>::length(themes::KEYS[theme])), 28 };
	}
	bool tab_shown(int theme) const { return theme == 0 || (cabinet_tabs & (1u << theme)) != 0; }
	bool tab_press(float x, float y);
	// the tab chosen: the cabinet from its first row
	void choose_tab(int theme) {
		cabinet_tab = theme;
		cabinet_from = 0;
		refresh();
	}
	// its scroll bar (none while every row is on the screen): the track, and the thumb on it
	Rect cabinet_track() const { return Rect{ CAB_BAR_X, CAB_TOP, 8, static_cast<float>(cabinet_shown_rows()) * CAB_ROW - 24 }; }
	Rect cabinet_thumb() const;
	// the bar held at y: the row whose share of the track y is at
	void cabinet_scroll_to(float y) {
		const Rect t = cabinet_track();
		cabinet_from = static_cast<int>(std::lround(std::clamp((y - t.y) / std::fmax(t.h, 1.0f), 0.0f, 1.0f) * static_cast<float>(cabinet_most_from())));
	}
	static float outbox_scale(float w, float h) { return std::fmin(1.0f, std::fmin((100.0f - 12.0f) / w, 106.0f / h)); }

	// its slot among the items of a place, in order
	int slot(int index, const char *place) const;

	// where an item is drawn (not counting a drag)
	Rect rect(int index) const;
	// (Stage 779, the mockup) a Supplies tile's picture: inside its light tile, over its name; a supply drawn live by the pass
	// stands in it, and its picture is captured of it and painted there, so the two are one
	static Rect tile_picture(const Rect &b) { return Rect{ b.x + 12, b.y + 6, b.w - 24, b.h - 30 }; }
	// (Stage 1917) the supplies' names by id, as their tiles say them (lab/names.hpp, tile_names), made again where what they
	// are made of (`of`) has changed; and a tile's name in it: whole, its lines in the middle, as large as two lines of it fit
	struct TileNames {
		std::string of;
		std::map<std::string, std::string> names;
	};
	TileNames tile_said;
	void name_tiles();
	void paint_tile_name(const Rect &box, const std::string &name);

	// a vessel's mouth across, in pixels as it is drawn (its glassware's inside at the mouth, or a third of it)
	float mouth_px(int index) const;

	// the item under a point, the topmost; not the tray, not `except`; with
	// `on_bench`, only what stands on the bench (what can be joined or poured into)
	int item_at(float x, float y, int except = -1, bool on_bench = false) const;
	// `grown`: (Stage 278) of the items whose area is held only once it is at least 24 px, the nearest centre's
	int item_at(float x, float y, int except, bool on_bench, bool in_front, bool grown = false) const;
	// (Stage 278, GAME_SPEC §13.18, WCAG 2.5.8) a press area at least 24 of the screen's pixels each way, grown about its
	// centre where it is smaller (in the room's layout, at the view's zoom); what is drawn is unchanged
	static constexpr float LEAST_PX = 24.0f;
	mutable float least_px = LEAST_PX; // (D30's self-test asks at another)
	Rect at_least(const Rect &r) const {
		const float least = least_px / (vw.scale > 0.0f ? vw.scale : 1.0f);
		Rect out = r;
		if (out.w < least) {
			out.x = r.cx() - least / 2;
			out.w = least;
		}
		if (out.h < least) {
			out.y = r.cy() - least / 2;
			out.h = least;
		}
		return out;
	}
	// (Stage 278) what a press at (x, y) on the bench takes of the handles (a sensing port, an outlet, a signal port):
	// the one whose area holds it with the nearest centre, unless an item's body under it is nearer; -1 none.
	// `kind`: 0 sense, 1 outlet, 2 port
	int handle_at(float x, float y, int &kind) const;

	// An item's controls are not on the bench (GAME_SPEC §13.1, Stage 22): they are in the readout's column, under
	// the selected item's name, for the item that is selected. Where the readout's rows begin:
	float readout_top() const { return tutorial ? TUTOR.y + TUTOR.h + 30 : READOUT.y + 30; }
	// a burner's valve: a slider, shut at its left and open at its right, while it is on the bench or under a vessel
	// a vessel with an outlet at its foot (Stage 52: a burette, a pipette), and one with a mark it is filled to
	static const glass::Vessel *glass_of(const ItemView &v) { return v.kind == "vessel" && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr; }
	static bool has_outlet(const ItemView &v) { return glass_of(v) != nullptr && glass_of(v)->outlet; }
	// (Stage 474, GAME_SPEC §13 `fill` at a height) an empty pipette carried with its tip in a vessel's liquid: its tip's
	// height over the vessel's inside floor, mm (none: not a pipette to fill, or its tip not in the liquid); where it is
	// let go, it draws there (`tip_y`: its tip on the screen)
	std::optional<double> tip_mm(int pipette, int target, float tip_y) const;
	// (Stage 508) the screen's height that stands `mm` over a vessel's floor, at its drawing's scale: tip_mm's inverse
	bool height_y(int vessel, double mm, float &y) const;
	// (Stage 474) the vessel an empty pipette's tip is in, its tip at (x, tip_y): what it draws from when let go there,
	// wherever it is held (a pipette is taller than a beaker: held by its middle, the hand is over the beaker's mouth);
	// -1 for none
	int tip_in(int pipette, float x, float tip_y) const;
	void paint_tip_mark();
	// (Stage 437) whether a piece of glassware could rest on another's mouth; whether one rests on a mouth now
	bool could_rest(const ItemView &a, const ItemView &b) const;
	static bool rests(const ItemView &v);
	static bool has_mark(const ItemView &v) { return glass_of(v) != nullptr && glass_of(v)->mark; }
	// a filter funnel drained, its residue on its paper (Stage 59): carried onto a vessel, it is scraped into it, not
	// stood on it
	static bool residue_only(const ItemView &v) { return glass_of(v) != nullptr && glass_of(v)->paper_herzberg_s > 0.0 && v.solid_ml > 0.0 && !(v.liquid_ml > std::max(glass_of(v)->drained_ml(v.solid_ml), glass_of(v)->holds_ml + v.pores_ml) + 0.1); } // (a drained paper holds its pores' water and its residue's, Stage 773, and a drop or two)
	// a burner's valve, or a vessel's cap set upside down over another (Stage 27): one slider, shut to open; and a
	// burette's stopcock (Stage 52)
	bool valve_rect(int index, Rect &r) const;
	// (Stage 523) a Bunsen's air collar, a slider under its valve's; and the button that gives its air back to its gas
	bool collar_rect(int index, Rect &r) const;
	bool collar_follow_rect(int index, Rect &r) const;
	// a spectrophotometer's wavelength on its slider (Stage 55): 0 its range's first nanometre, 1 its last
	static double nm_share(double nm) { return (nm - spectro::model().first_nm) / (spectro::model().last_nm - spectro::model().first_nm); }
	static double nm_at(double share) { return std::round(spectro::model().first_nm + share * (spectro::model().last_nm - spectro::model().first_nm)); }
	// its buttons under the slider: blank, and a nanometre down or up
	std::vector<std::pair<std::string, Rect>> spectro_buttons(int index) const;

	// a vessel's stirring button, while it stands on the bench with liquid in it
	bool stir_rect(int index, Rect &r) const;
	// (Stage 1808 A) what the right button does on a thing with an empty hand: "stir", "light", "snuff", "flame on", "flame off" ("": it chooses it and opens its controls, as before)
	std::string right_action(int index) const;
	bool right_act(int index);
	void paint_hand_words(int index);
	Rect hand_settings{}; // (Stage 1808 A) the outline's "settings" words, where they stand (w 0: none), and whose
	int hand_settings_of = -1;
	Rect hand_plate{}; // (Stage 1808 A) the whole outline plate (the mouse, its two words, settings), where it stands (w 0: none)
	Rect hand_keep{}; // (Stage 1808) the outline's place, kept while it stands for one thing (hand_keep_of) and is still clear
	int hand_keep_of = -1;

	// (Stage 112) a porous divider set down a vessel's middle or lifted, while it is selected on the bench holding liquid
	bool divider_rect(int index, Rect &r) const;

	// a balance's tare (Stage 50), while it is selected on the bench or under a vessel
	bool tare_rect(int index, Rect &r) const;
	// (Stage 468, GAME_SPEC §13 centrifuge) a centrifuge's controls in its readout: its lid, start or stop, a tube out;
	// its speed and its timer a step down and up. What each is set to before it starts: the screen's own (its speed
	// 4000 rpm, its timer none: continuous), a `spin` command's when it starts
	struct SpinControls {
		Rect lid, start, unload, slower, faster, shorter, longer;
	};
	bool spin_rects(int index, SpinControls &r) const;
	std::map<std::string, std::pair<double, double>> spin_set; // each centrifuge's speed (rpm) and timer (s; 0: continuous) chosen
	std::pair<double, double> spin_chosen(const std::string &id) const;
	bool press_spin(int index, float x, float y);
	// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge) its scan, in a panel beside the readout while it is chosen: its
	// wavelength a nanometre down and up, its cursor a tenth of a millimetre; and the scan itself, a press on it putting the
	// cursor there. The item whose scan is shown, -1 for none.
	int scanning() const;
	struct ScanControls {
		Rect shorter, longer, inner, outer, plot;
	};
	bool scan_rects(int index, ScanControls &r) const;
	bool press_scan(int index, float x, float y);
	void paint_scan();
	// (Stage 474, GAME_SPEC §13 refractometer, density meter) its sample wiped off, or pushed out, while it is selected on
	// the bench and holds one
	bool wipe_rect(int index, Rect &r) const;
	// (Stage 124) a spirit burner's buttons while it is selected: a match struck at its wick, its cap put on
	bool spirit_rects(int index, Rect &light, Rect &snuff) const;
	bool safety_button_rect(int index, Rect &r) const; // (Stage 608) a safety burner's button, under its light and blow out

	// an upright bottle's screw cap, on or off, while it is selected on the bench (Stage 28)
	bool screw_rect(int index, Rect &r) const;
	// (Stage 79) a syringe's plunger lock, while it is in the room
	bool lock_rect(int index, Rect &r) const;
	bool pump_rect(int index, Rect &r) const; // (Stage 101) a bell jar's pump

	static Rect speed_rect() { return SPEED_TRACK; }
	// (Stage 115; the user's choice) a hand at work on the bench (a pour by hand, a plunger's handle) at real time at
	// most: what it does happens as fast as a hand does it
	bool hand_working() const { return (pouring && drag >= 0) || plunging >= 0 || shaking.w_kg > 0.0 || shaking.key_left > 0.0; } // (Stage 560: or shakes it)
	// (Stage 214, GAME_SPEC §13.10) the speed the clock runs at: the player's, no faster than the open file allows
	double speed_now() const { return std::min(speed, lab_view.limits.speed_most); }
	// (Stage 758, GAME_SPEC §6 Side by side) and no faster than half time while a split vessel's liquids run across
	// (runs_across: a lock exchange is over in a lab second or less): its layers come as the lab makes them
	bool exchanging = false;
	// (Stage 1673) the hand's pace over the player's own: what the lab's sound is not played at (a pitch gliding up with every pour)
	// the speed the lab's sound is heard at: the player's own (a hand at work at real time at most), not the hand's pace, and the exchange's cap over it
	double sound_speed() const { return std::min(hand_working() ? std::min(speed_now(), 1.0) : speed_now(), exchanging ? EXCHANGE_SPEED : 1e300); }
	// (Stage 1754, the exception Judge named, until the solids stage: 2026-12-31) a hand's pour of a vessel with solid in it, once no liquid is leaving it (and the plan is over), keeps the pace
	// Stage 1673 gave it (2x the lab's clock): the plan is of liquid, and 1.5 s is the liquid's; a dry pour poured at that pace on main, and is not to take longer
	double dry_pace() const {
		if (legacy_pour) {
			return 1.0; // (its pace is the whole pour's, hand_pace)
		}
		if (!pouring || drag < 0 || drag >= static_cast<int>(view.items.size())) {
			return 1.0;
		}
		const ItemView &it = view.items[static_cast<size_t>(drag)];
		if (it.solid_ml <= 0.0) {
			return 1.0;
		}
		// (no liquid at all in it, or the plan over and none of it leaving any more: while liquid flows the clock is 1x, the user's rule of 2026-12-30)
		const bool plan_over = hand == Hand::Pours && plan_t0 >= 0.0 && pour_since - plan_t0 >= plan_len;
		const bool leaving = it.pours_ml_s > 0.0; // (the liquid's pour: a bed's own drips and the drops aloft are its tail)
		return it.liquid_ml <= 0.0 || (plan_over && !leaving) ? 2.0 : 1.0;
	}
	double hand_pace() const { return test_pace != 1.0 ? test_pace : legacy_pour ? 2.0 : 1.0; }
	double clock_speed() const { return std::min(hand_working() ? std::min(speed_now(), 1.0) * dry_pace() * (pouring && drag >= 0 ? hand_pace() : 1.0) : speed_now(), exchanging ? EXCHANGE_SPEED : 1e300); }
	void set_speed(float x) {
		speed = std::min(speed_at(x), lab_view.limits.speed_most);
	}
	static Rect pause_rect() { return Rect{ MENU_X + 16, 122, 88, 36 }; } // (Stage 779: the clock's menu)
	static Rect check_rect() { return Rect{ MENU_X + 16, 260, 288, 36 }; } // (Stage 779: the clock's menu)
	static Rect reset_rect() { return Rect{ MENU_X + 108, 122, 80, 36 }; } // (Stage 779: the clock's menu) // (Stage 55: narrower, for the notebook's button)
	// (Stage 1220, GAME_SPEC §13.24 "Safety") the person's two bars, in the top bar past the reset button: their lungs'
	// health and what the room's air is worth, each full at 1 and empty at 0
	// (Stage 1220) the person's two bars: where they stand is this one rect, and the bars, what the screen says is
	// where (Ui::locate) and the names it tells all follow it, so a stage that lays the screen out again moves them by
	// changing it alone. Today the top bar's one free place: the recorder's buttons end at 1432 and the lights' begin at
	// 1550 (the clock's text and "keeping" stand at 1120 and 1220, the notebook's button to 1110). Interim, by the
	// inbox's q1260 and Screen's word: their labelled pair goes in a pill left of the clock once Stage 779 takes the top
	// bar away, by giving this rect the pill's place (220 px wide and the words fit beside the bars).
	// (Stage 779, q1260) the pill left of the clock's: the bars 200 px wide, their words beside them
	// (Stage 1570, the user's q1664 A) one pill of the person: each of their four bars beside the gear that guards it,
	// two by two (goggles and eyes, the lab coat and body; gloves and hands, the gas mask and lungs), a click on a piece
	// wears or takes it off; the room's air apart, in a pill of its own left of it (a mask spares the person, not the room)
	struct GearPair {
		const char *piece, *part, *word, *said; // the gear's name (the lab's), its bar's name, the bar's word, the tree's
	};
	static constexpr GearPair GEAR[4] = { { "goggles", "eyes", "eyes", "your eyes' health" }, { "lab_coat", "body", "body", "your body's health" },
		{ "gloves", "hands", "hands", "your hands' health" }, { "gas_mask", "lungs", "lungs", "your lungs' health" } };
	static constexpr float GEAR_ICON = 20, PERSON_CELL = 186, PERSON_BAR = 108; // (Stage 1773: 108, not 128: the word "hands" (39 px at 13) ended past the pill and "eyes" ran into the next gear)
	static constexpr Rect SAFETY_PILL{ CLOCK_PILL.x - 12 - (16 + 2 * PERSON_CELL + 8), 10, 16 + 2 * PERSON_CELL + 8, 52 };
	static constexpr Rect ROOM_PILL{ SAFETY_PILL.x - 12 - 186, 10, 186, 52 };
	static constexpr Rect HELP_BUTTON{ ROOM_PILL.x - 12 - 52, 10, 52, 52 }; // (Stage 1941; the user, 2027-01-02T09:47:24Z) a puzzle's help: a question mark in the top row, its card under it
	static Rect safety_rect() { return Rect{ SAFETY_PILL.x + 12, SAFETY_PILL.y, SAFETY_PILL.w - 20, 52 }; }
	static Rect gear_rect(int k) { // the piece's icon: its column, its row
		return Rect{ SAFETY_PILL.x + 12 + static_cast<float>(k / 2) * PERSON_CELL, SAFETY_PILL.y + 4 + static_cast<float>(k % 2) * 24, GEAR_ICON, GEAR_ICON };
	}
	static Rect person_bar(int k) { // the part's bar, beside its piece
		const Rect g = gear_rect(k);
		return Rect{ g.x + GEAR_ICON + 6, g.y + 3, PERSON_BAR, 14 };
	}
	static Rect safety_bar(bool room) { // the lungs' (beside the mask), or the room's air
		return room ? Rect{ ROOM_PILL.x + 12, ROOM_PILL.y + 7, PERSON_BAR, 14 } : person_bar(3);
	}
	static Rect caution_rect() { return Rect{ ROOM_PILL.x + 12, ROOM_PILL.y + 31, PERSON_BAR, 14 }; } // (Stage 1874) under the air, in the person's rows
	static bool safety_wide() { return true; } // room for the words beside the bars, not in them
	static int gear_of(std::string_view piece) {
		for (int k = 0; k < 4; ++k) {
			if (piece == GEAR[k].piece) {
				return k;
			}
		}
		return -1;
	}
	bool gear_offered(int k) const;
	bool gear_worn(int k) const;
	double part_left(int k) const;
	void paint_safety();
	void paint_gear(int k);
	bool gear_press(float x, float y);
	// (Stage 290) the view's own buttons, in its top right corner (the screen's, over the bench): "whole" back to 1x while
	// zoomed (Stage 42: the top bar's), "fit" (Stage 1669: the view fit closer, fit_view) where the view is not it
	// (Stage 779) in the room's bottom right corner, over the bench's front: the clock's pill and its menu above
	static Rect view_rect() { return Rect{ VIEWED.x + VIEWED.w - 70 - 24, VIEWED.y + VIEWED.h - 40, 64, 28 }; }
	static Rect fit_rect() { return Rect{ VIEWED.x + VIEWED.w - 128 - 24, VIEWED.y + VIEWED.h - 40, 52, 28 }; }
	bool view_button_shown() const { return zoomed(); }
	bool fit_button_shown() const { const View f = fit_view(); return std::fabs(vw.scale - f.scale) > 0.001f || std::fabs(vw.x - f.x) > 0.01f || std::fabs(vw.y - f.y) > 0.01f; } // (Stage 1669: whenever the view is not the fit already)
	bool view_buttons_at(float x, float y) const {
		return (view_button_shown() && view_rect().has(x, y)) || (fit_button_shown() && fit_rect().has(x, y)) ||
				(lab && lab.held->ideal() != nullptr && (shadow_rect(0).has(x, y) || shadow_rect(1).has(x, y) || shadow_rect(2).has(x, y))); // (Stage 300: a pair's toggle; 301 "both")
	}
	static Rect empty_rect() { return Rect{ TRASH.x + TRASH.w - 70, TRASH.y + 4, 64, 24 }; } // the trash's "empty" (Stage 38)
	// (Stage 738, GAME_SPEC §13.3 "What the pair can do") the pour menu as chips beside the placed element (`to`): the
	// amount typed and the slider on top, then a chip for each of lab::actions' own, in its order, and "cancel"; the
	// rects below are the chips' (w 0: none of that name)
	// (the user's look, inbox request 354) held in space in a ring about it, the header over it; `zone` what keeps them
	// (the element, its ring, its header, the ways between, a margin): panel_rect is the zone
	ChipRing chip_ring() const;
	std::vector<std::string> chip_names() const;
	std::string chip_words(const std::string &name) const;
	bool chip_at(float x, float y) const; // on the header or a chip
	Rect panel_rect() const;
	std::vector<std::pair<std::string, Rect>> chips() const;
	Rect chip_rect(std::string_view name) const;
	bool has_chip(std::string_view name) const { return chip_rect(name).w > 0.0f; }
	Rect pour_slider() const;
	Rect pour_button() const { return chip_rect("pour"); }
	// the same amount as a trickle (Stage 47): laid on the liquid there as a layer of its own, not stirred in
	Rect gentle_button() const { return chip_rect("gentle"); }
	Rect cancel_button() const { return chip_rect("cancel"); }
	// upside down over it, with a cap: a placed pour (Stage 27)
	Rect invert_button() const { return chip_rect("invert"); }
	// into a volumetric flask: up to its mark (Stage 52)
	Rect mark_button() const { return chip_rect("mark"); }
	// (Stage 71) stood in it, upright on its floor: a tube in a bath
	Rect stand_button() const { return chip_rect("stand"); }
	// (Stage 79) a syringe over a vessel: its nozzle on the vessel's mouth, or tubed to another syringe's nozzle
	Rect join_button() const { return has_chip("tube") ? chip_rect("tube") : chip_rect("attach"); }
	// (Stage 110) a salt bridge laid from the one into the other: two vessels of liquid
	Rect bridge_button() const { return chip_rect("bridge"); }
	bool could_bridge() const;
	// (Stage 110) a press on a multimeter's jack, or on an electrode while a lead is begun: true where it was one
	bool press_lead(float x, float y);
	bool could_join() const;
	// a vessel that could stand in the other: glassware both, the other the larger
	bool could_stand() const;
	// (Stage 738) whether the pair has a chip at all (lab::actions)
	bool offers_chips(int carried, int target) const;
	bool taken_off(int index); // (Stage 783)
	// the solids of the vessel being emptied, each with its button; by instruments (Stage 50) one button for them all,
	// "solid", which names none of them
	std::vector<std::pair<std::string, Rect>> tip_buttons() const;
	// the amount typed (Stage 50): its field, top right of the menu; what it is of (mL of the liquid, else g of the solid)
	Rect amount_field() const { const Rect p = chip_ring().head; return Rect{ p.x + p.w - 140, p.y + 8, 128, 30 }; }
	// a typed amount is mL where what is in hand holds a liquid; grams where it holds solids that its liquid does not
	// outweigh in volume: a damp powder or a drained filter cake is tipped by its mass, not poured (Stage 138)
	bool amount_in_ml() const {
		if (from < 0) {
			return false;
		}
		const ItemView &v = view.items[static_cast<size_t>(from)];
		return v.liquid_ml > 0.0 && !(v.solid_ml > 0.0 && v.liquid_ml < v.solid_ml);
	}
	std::optional<double> typed() const {
		char *end = nullptr;
		const double v = std::strtod(amount.c_str(), &end);
		return !amount.empty() && end != nullptr && *end == '\0' && v > 0.0 && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
	}
	// a key while the pour menu is open: digits and a point type its amount, Backspace takes one back, Enter pours what
	// is typed (or tips it, from a vessel with no liquid), Escape closes it
	void type_amount(Ui::Key key, uint32_t codepoint);

	bool act(const json &command);
	void tell_hand(); // (Stage 1559)
	void paint_rectangles(); // (Stage 1799) the dashed outlines of the marks that are rectangles, painted under all
	void paint_marks(); // (Stage 1559) a mark's letter
	void paint_sorted(); // (Stage 1825) a sorting goal's ticks and crosses, and its "start again"
	Rect sort_again_rect(const Goal &g) const;
	const Goal *sort_again_shown() const; // the failed sorting goal whose "start again" stands on the screen
	static constexpr const char *SORT_LOW = "too little left"; // said of a vessel that stands in the rectangle and does not belong for it (Stage 1837)
	std::map<std::string, float> sort_low_eased; // such vessels, each's words' share (SM1)
	Rect mark_chip(int i) const; // (Stage 1559) where a mark's letter stands on the screen
	static constexpr float MARK_CHIP_H = 24.0f;

	const std::string &id(int index) const { return view.items[static_cast<size_t>(index)].id; }
	// (Stage 61) a fresh copy's carry over: put where it stays (on the bench, on or under equipment, handed in to
	// Storage's slot it was dropped on), it is kept; still in Storage otherwise (put nowhere, back over Supplies, a
	// drop refused), the lab is loaded back as it was before it was taken
	bool fresh_dropped_in_storage = false;
	void settle_fresh();
	// (Stage 61) the name a supply's box is known by in the pass, apart from its first copy's
	std::map<std::string, std::string> supply_names;
	const char *supply_name(const std::string &id);
	// the lab's items and parts by id, and the one made since (Stage 61: what the screen lists after them, Supplies,
	// is not the lab's: the newest is found by its id, not as the last)
	std::vector<std::string> ids_now() const;
	int newest(const std::vector<std::string> &before) const;

	// ------------------------------------------------------------- the selection (§13.1)

	bool chosen(int index) const { return std::find(group.begin(), group.end(), index) != group.end(); }
	void choose_only(int index);
	void toggle(int index);
	// a selection of several, the item in hand among them, being carried
	bool carrying_group() const { return drag >= 0 && (moved || carrying) && group.size() > 1 && chosen(drag); }
	bool carrying_group_of(int index) const { return group.size() > 1 && chosen(index); }
	// whether a carried item is put down on its own place: there it is left as it was, chosen (Stage 27)
	bool own_place(int index, float x, float y) const;
	Rect marquee_rect() const { return Rect{ std::fmin(press_x, px), std::fmin(press_y, py), std::fabs(px - press_x), std::fabs(py - press_y) }; }
	// what a rectangle drawn on the bench takes: everything on the bench it touches
	void take_marquee();
	// ---- circuits (§13.3): the open one's panel, and where a part in a closed one is shown
	int opened_index() const { return opened.empty() ? -1 : item_index(opened); }
	Rect circuit_panel() const;
	Rect circuit_grid() const;
	Rect circuit_close() const { const Rect p = circuit_panel(); return Rect{ p.x + p.w - 106, p.y + 12, 90, 30 }; }
	Rect circuit_up() const { const Rect p = circuit_panel(); return Rect{ p.x + p.w - 206, p.y + 12, 90, 30 }; }
	// what was last put in the trash (Stage 34): the one thing of the trash that is on the screen; -1: none
	int trash_top() const { return view.trash.empty() ? -1 : view.trash.back(); }
	bool hidden(int index) const {
		const ItemView &v = view.items[static_cast<size_t>(index)];
		return v.place == "held" || (v.place == "trash" && index != trash_top()) || (v.place == "cabinet" && !cabinet_box(slot(index, "cabinet"))); // (scrolled out of sight: Stage 48)
	}
	bool visible(int index) const;
	// what shows a part: itself, or the circuit around it that is on the screen; -1 for none
	int shown_as(int index) const;
	// whether a circuit holds a part, at any depth
	bool holds(const std::string &circuit, const std::string &part_id) const;
	// a circuit's lamp: something in it signals out of it
	bool circuit_out(const std::string &circuit) const;
	// the signal parts of the selection that stand on the bench: what "create circuit" takes
	std::vector<std::string> circuit_parts() const;
	static Rect create_circuit_rect() { return Rect{ OUTBOX.x + 440, OUTBOX.y + 3, 300, 28 }; } // (Stage 241) on Storage's top, beside its title
	// the square of the open circuit's grid under a point; false outside it
	bool inner_square(float x, float y, int &col, int &row) const;

	// where an item is drawn now: in hand, or carried with the selection
	// a vessel's pouring lip and tip in its own rectangle, upright: from its left edge and from its top, pixels
	bool lip_in(int index, int side, float &lip_x, float &lip_y, float &tip_x, float &tip_y) const;
	// the lip a vessel in a pouring position pours from: the one nearer the axis of what it pours into
	int side_of(int index) const;
	// How a vessel pouring by hand is turned (Stage 31): about its pouring tip, a place of the screen, by an angle
	// clockwise as seen. False for what is not turned.
	bool turned(int index, const Rect &r, float &angle, float &pivot_x, float &pivot_y) const;
	// (Stage 557) as it is drawn: on its way from how it was turned to how it is
	bool turn_drawn(int index, const Rect &r, float &angle, float &pivot_x, float &pivot_y, int &side) const;
	Rect drawn(int index) const;
	// (Stage 557) what an item stands on, in or over, and goes with: -1 for none; whether a hand has it, by itself, with the
	// selection or by what it stands on
	int holder_of(int index) const;
	// (Stage 1782, GAME_SPEC §13) whether it stands on or in HELD, or has a place of it (a rack), at any depth: picked up with it, and so never what HELD is held over,
	// asked about, poured into or put down on
	bool carried_by(int index, int held) const;
	bool hand_has(int index) const;
	static Rect goes_with(const Rect &r, const Rect &from, const Rect &to); // `r`, as what it stands on goes from one place to another
	// letting go of a selection of several, carried by one of them
	void drop_group(int index, float x, float y);

	// what letting go of an item at a point does
	// a vessel a carried one pours into: a vessel made as glassware, not a condenser, not itself
	bool pours_into(int carried, int target) const;
	// what is in hand is set back on its place, as it was
	void put_back();
	void stop_pouring(bool tell = true); // (Stage 1338: tell=false, another lab opened: nothing to tell this one)
	void drop(int index, float x, float y);
	// (Stage 1409, Playtest: the cuvette refused on m1's square went back into its well unsaid) the drop itself; drop() says,
	// after a refusal that left the thing where it was, that it is back there and where
	void drop_to(int index, float x, float y);
	std::string back_where(int index) const;
	void said_back(); // (acted, on a refusal: the put-down's thing where it was, said)
	std::optional<ItemView> put_down; // the thing let go as it was, until the lab answers its put-down (beside the frame too)
	int dropping = 0;

	// ---- glass tubing (GAME_SPEC §13, Glass tubing; Stage 97): laid by clicks, taken off by a click on it and one on
	// its button. The bench's plane in centimetres (x from its left edge, z up from its lowest row's foot, where a
	// vessel in that row stands) and the layout's pixels.
	bool laying = false;
	double laying_bore = 0.0; // (Stage 98) the bore of the one being laid, cm (0: the stock's)
	std::vector<tubing::Point> laying_points;
	std::string tubing_chosen;
	Rect tubing_menu{};
	// (Stage 241) its box in the cabinet, as a part's (none while the tab or the search leaves it out, or scrolled away)
	std::optional<Rect> tubing_button() const { return drawn_box(DRAWN_KINDS); }
	// (Stage 134: at the bench's scale, as everything drawn on it)
	float bench_px_x(double cm) const { return BENCH.x + static_cast<float>(cm) * glass_px_per_cm(); }
	float bench_px_y(double cm) const { return BENCH.y + static_cast<float>(view.rows) * square() - stand_px() - static_cast<float>(cm) * glass_px_per_cm(); }
	double bench_cm_x(float at) const { return static_cast<double>(at - BENCH.x) / glass_px_per_cm(); }
	// (Stage 208) the lab's seconds the frame's clock is past its last step's (below 0: before it)
	double ahead_s() const { return paused || owed_speed != clock_speed() ? 0.0 : owed / TICKS_PER_SECOND; }
	// (Stage 265) a vessel poured by hand at the frame's time: its head over its lip and what runs, the step's less what
	// has run since
	double head_now(const ItemView &v) const { return v.head_cm + v.head_cm_ml * v.pours_ml_s * ahead_s(); }
	// (Stage 475) and a bed's as it runs alone, its gaps and all, as it stands (never while its liquid runs)
	double pours_now(const ItemView &v) const { return std::max(v.pours_ml_s + v.pours_ml_s_ml * v.pours_ml_s * ahead_s(), 0.0) + v.pours_solid_ml_s / contents::PACKING; }
	double bench_cm_z(float at) const { return static_cast<double>(BENCH.y + static_cast<float>(view.rows) * square() - stand_px() - at) / glass_px_per_cm(); }
	// the vessel on the bench whose hollow holds a place (-1: none), and that vessel's brim's height
	int vessel_holding(double x, double z, double *brim = nullptr) const;
	// a point of the screen as a point of a tubing: on the lattice of half squares; in a vessel, at the height it is
	tubing::Point laying_point(float x, float y) const;
	std::string free_tubing_name() const;
	void lay_end(bool lay);
	void lay_press(float x, float y);
	// the laid tubing under a point of the screen ("": none): within a few pixels of its centre-line
	std::string tubing_at(float x, float y) const;
	// a press that is the tubing's: while one is laid, every press; its box in the cabinet (Stage 241); a chosen one's "take off"
	bool tubing_press(float x, float y);
	bool type_tubing(Ui::Key key);
	// over the room: the tubing being laid (its points so far and the run to the pointer), a chosen one's button
	void paint_tubing();

	void press(float x, float y);
	// an item taken in hand where it was pressed: its hold, its anchor square (a supply's box held_by, Stage 61)
	void grab(int hit, float x, float y, std::optional<Rect> held_by = std::nullopt);

	// ------------------------------------------------------------- signals (§13.3)

	bool is_part(int index) const { return index >= 0 && index < static_cast<int>(view.items.size()) && is_part_kind(view.items[static_cast<size_t>(index)].kind); }
	int item_index(const std::string &name) const;
	// "M1" for monitor1: what a part's square has room for
	static std::string short_name(const ItemView &v);

	// a part's output, on its right side; an alarm has none
	bool port_rect(int index, Rect &r) const;
	// a monitor's sensing port, at its foot (§13.3, Stage 26)
	// A condenser's outlet (Stage 34): its end, where the line to the vessel it runs into is drawn from and where
	// it is taken hold of, as a part's port is.
	bool outlet_rect(int index, Rect &r) const;
	bool sense_rect(int index, Rect &r) const;
	// where a sensing line meets what it senses: the side of its body nearer the part, low, where a vessel is
	// widest
	void sensed_point(int part, int item, float &x, float &y) const;
	// where a wire comes into a part, and where a rig acts on a control
	void in_point(int index, float &x, float &y) const {
		const Rect body = seen_now(index); // (Stage 1899)
		x = body.x;
		y = body.cy();
	}
	void control_point(const std::string &item_id, const std::string &control, float &x, float &y) const;

	// ---- the outbox's slots and their goals (§13.5)
	// ---- Storage (Stage 61: the outbox, as many slots as it needs): at least six, always one free after the last that
	// holds anything or has a goal; those its search leaves, six on the screen at a time, scrolled a slot at a time
	static constexpr int SHOWN_SLOTS = 10; // (Stage 241: across the bench's width; 6 until then)
	static constexpr uint32_t PANEL_BIT = 1u << 23; // (Stage 61: the pixel source's PANEL_BIT)
	int storage_count() const;
	std::vector<int> shown_slots() const;
	int storage_most_from() const { return std::max(static_cast<int>(shown_slots().size()) - SHOWN_SLOTS, 0); }
	void storage_scroll(int slots) { storage_from = std::clamp(storage_from + slots, 0, storage_most_from()); }
	// a slot's box, where it is shown (off the screen while scrolled out of sight, or left by the search)
	Rect slot_rect(int k) const;
	// its scroll bar (none while every slot shown is on the screen), under the slots
	Rect storage_track() const { return Rect{ OUTBOX.x + 8, OUTBOX.y + OUTBOX.h - 10, SHOWN_SLOTS * 104.0f - 4, 6 }; }
	Rect storage_thumb() const;
	void storage_scroll_to(float x) {
		const Rect t = storage_track();
		storage_from = static_cast<int>(std::lround(std::clamp((x - t.x) / std::fmax(t.w, 1.0f), 0.0f, 1.0f) * static_cast<float>(storage_most_from())));
	}
	int slot_at(float x, float y) const;
	Rect goal_button(int k) const { return Rect{ slot_rect(k).x + 20, slot_rect(k).y + 4, 58, 22 }; }
	const Goal *goal_of(int k) const;
	// ---- (Stage 1513, GAME_SPEC §13.5 "The goal strip"; the user's q1559) the bench's handed-in goals, a chip each in
	// the room's top-left corner (ui_goal_strip.cpp)
	// (Stage 1722, GAME_SPEC §13.5 "The goal list") a row each: 22 px high, 5 px between (Stage 1772), one column (the design: ten goals, about 270 px)
	static constexpr float GOAL_CHIP_W = 352.0f, GOAL_CHIP_H = 22.0f, GOAL_ROW_GAP = 5.0f, GOAL_PART_H = 17.0f;
	static constexpr std::size_t GOAL_CHIPS_A_COLUMN = 24;
	struct GoalChip {
		std::string id;
		float fill = 0.0f; // its way as drawn, eased toward the goal's
		float met = 0.0f; // 0 to 1: met, crossfaded
		float share = 0.0f; // (Stage 1758) the row's "NN %", crossfaded 0 to 1
		int part = -1; // (Stage 1814) the term its under line tells, and the line's strength and its room, each 0 to 1 (eased: SM1)
		float part_a = 0.0f, part_room = 0.0f;
	};
	// (Stage 1644, found in review) EVERY game goal's lost mark, 0 to 1, crossfaded over 0.25 s: ONE share per goal id,
	// since the strip's chip, the Storage slot and the goals' pill all draw the same change and must not disagree. It
	// lived in GoalChip, which only the strip's own goals have, so the pill's ring turned to a red cross in one frame
	// (SM1). Keyed by goal id; a goal not in it reads 0.
	std::map<std::string, float> goal_lost_eased;
	float lost_eased(const Goal &g) const {
		const auto it = goal_lost_eased.find(g.id);
		return it == goal_lost_eased.end() ? 0.0f : it->second;
	}
	std::vector<GoalChip> goal_chips;
	const Lab *goal_chips_of = nullptr; // the lab they are of (a bench just opened shows them at once)
	float goal_strip_alpha = 0.0f, goal_strip_shown_x = 12.0f, goal_strip_shown_y = 76.0f; // (Stage 1574: y)
	std::vector<const Goal *> strip_goals() const;
	// (Stage 1722) the row the pointer stands on, and its hover card's share (0 to 1, eased over 0.15 s: SM1); the id is kept while it fades out
	std::string goal_hover_id, goal_hover_prev; // the card coming in, and the one leaving (a move from row to row crossfades: SM1)
	float goal_hover_a = 0.0f, goal_hover_prev_a = 0.0f;
	bool goal_plain(const Goal &g) const; // a row that tells met or not met alone: a box; a goal of the person (no vessel to read); a vessel's on a bench that keeps what it holds secret
	bool goal_view_on = false; // a double click's easing of the view, its goal
	View goal_view_to, goal_view_last; // its target, and the view it set last: a view that is not that one was moved by the player's own zoom, pan or grab, which ends it
	double goal_press_ms = -1.0e9; // (Stage 1722) the last press on a row, for a double click: 0.4 s, the same row
	std::string goal_press_id;
	bool goal_target(const Goal &g, Rect &body) const; // the vessel a goal is judged on, in the room's layout
	std::string goal_hover_now() const; // the id of the row under the pointer now, "" for none
	float goal_lost_alpha = 0.0f; // (Stage 1644) the line under the strip saying why a goal is lost, eased
	std::string goal_lost_line() const;
	std::string goal_waits_for(const Goal &g) const; // (Stage 1829)
	std::string goal_lost_words() const; // (Stage 1644) its words with no gate on them: what the fade keeps showing
	mutable std::string goal_lost_said; // the last words shown, kept while goal_lost_alpha eases back to nought
	// (Stage 1644) whether a LOST verdict may be shown at all: never while the hand still carries something, so a player
	// is not read a verdict they are still acting on. The one reckoning for all three places that show it -- the label's
	// cross and word, the strip chip's state, and both of their values in the accessibility tree. It was in only one of
	// them at first, and the labels went on saying "lost" mid-carry with no reason anywhere (the stage's own review)
	bool lost_shown() const { return !hand_carry_on; }
	void goal_lost_draw(); // (Stage 1644) drawn with the strip, under it
	float goal_strip_x() const;
	float goal_chip_w() const; // (Stage 1722) as wide as the widest label, at least GOAL_CHIP_W
	float goal_strip_y() const; // (Stage 1574)
	// (Stage 1859; the user, 2026-12-31) the pointer on the open puzzle's name: the name grows and its section's stands over it, smaller;
	// 0 to 1, eased over 0.2 s (SM1)
	float title_hover_a = 0.0f;
	bool title_hovered() const; // the pointer is on it now: on the name as it rests, or on its card once that stands
	float title_grown() const { return title_hover_a * title_hover_a * (3.0f - 2.0f * title_hover_a); }
	float title_size() const; // the name's letters now, px
	Rect title_rect(float grown) const; // the name's own box (0) to the card's (1)
	std::string strip_section() const; // its section's title
	void paint_strip_title();
	std::string strip_title() const; // (Stage 1790) the open puzzle's number and title, above the checklist; "" for an experiment
	Rect goal_chip_rect(std::size_t k) const;
	bool goal_counted(const Goal &g, const std::string &held) const;
	bool goal_of_level(const Goal &g) const; // (Stage 1783) of what every vessel holds together
	bool goal_asks_name(const Goal &g) const; // (Stage 1760) on a secret bench, a goal by the player's own label: its terms are the answer
	std::string held_in_slot(int slot) const;
	std::string goal_words(const Goal &g) const;
	std::string goal_row_words(const Goal &g, bool widest = false) const; // (Stage 1854) with what a tap has used so far
	int goal_number(const Goal &g) const; // (Stage 1722) its #n: its place in the list, from 1; 0 where it has no row
	std::string goal_held(const Goal &g) const; // (Stage 1722) what the goal reads: its vessel where it stands, or what its slot is handed; "" for a goal of the person
	bool goal_judged(const Goal &g) const { return !g.item.empty() || g.slot <= 0 || !held_in_slot(g.slot).empty(); } // whether there is anything to judge yet
	float goal_way(const Goal &g, int &met_terms) const;
	std::string goal_state(const Goal &g, bool with_loss = true) const;
	// (Stage 1758, GAME_SPEC §13.5 "A goal's share") goal_share decides whether the row tells a percent (the card and the tree read
	// goal_state): the whole percent a goal stands at, or none (met, lost, a box or gear, a counted bench's goal)
	std::optional<int> goal_share(const Goal &g) const;
	std::map<std::string, double> goal_first_g; // (Stage 1814) what each goal's vessel held as the bench opened, g
	double goal_grams(const Goal &g) const;
	std::string part_name(const GoalTerm &t) const;
	int goal_part(const Goal &g) const; // (Stage 1814) the term its row's under line tells: the one furthest from met; -1 none
	std::string part_words(const Goal &g, const GoalTerm &t) const; // ": what is there now, what is asked"
	float goal_rows_h(std::size_t first, std::size_t end) const; // the height of these rows, their under lines with them
	float chip_share_to(const Goal &g) const; // (Stage 1758) 0 or 1: what the row's percent eases toward
	std::string term_plain(const GoalTerm &t) const; // a term's name with no unit and no phase mark
	void ease_goal_strip(double seconds);
	// (Stage 1713, GAME_SPEC §13.5) a piece of gear a goal's unmet term points at (`worn`), its ring eased in and out (SM1)
	std::array<float, 4> gear_hint{};
	bool gear_pointed(int k) const;
	void ease_gear_hint(double seconds);
	bool gear_hint_moving() const;
	bool goal_strip_moving() const;
	// (Stage 1663, found in review) the held-back line eases too, so a frame is kept while it does: without this
	// `at_rest()` let `keep_frame` return before `ease_held_back`, and on a bench whose step outlasts a frame the
	// line came up in jumps and stood past its three seconds.
	bool held_back_moving() const { return held_back_alpha > 0.0f || !lab_view.held_back.empty() || !held_back_shown.empty() || !held_back_next.empty() || (!message.empty() && message.stamp > message_stamp_seen); }
	bool goal_strip_on() const;
	bool goal_strip_told() const;
	// (Stage 1772) the goal's one drawing: the checklist's row and the bench's label
	struct GoalLook {
		Rect r;
		int number = 0;
		std::string words;
		float tab = 40.0f, text_size = 13.0f, alpha = 1.0f, fill = 0.0f, met = 0.0f, share = 0.0f, lost = 0.0f, lit = 0.0f;
		std::size_t terms = 0; // counted by this many terms: segments
		float words_alpha = 1.0f; // (Stage 1781) the share of the words shown while a label widens from its tab or narrows to it
		bool keeping = false; // (Stage 1799) met but only kept so far: its tail says "so far" until the other goals are met
		bool arrow = false; // a bench label's arrow under it, in the look's own eased colour
	};
	void paint_goal_look(const GoalLook &k);
	// (Stage 1850) a goal that hangs on no vessel has its plate: by the gear and bars, by the Storage tab, or on the rectangle round the grid
	struct GoalPlate {
		enum Kind { Person, Storage, Grid };
		const Goal *g;
		std::size_t k; // its row
		Rect r; // the plate, in screen pixels
		Rect at; // what it points at
		Kind kind;
	};
	std::vector<GoalPlate> goal_plates() const;
	float supplies_over() const; // (Stage 1941)
	const Goal *goal_plate_of(const std::string &name, Rect &r) const;
	GoalLook look_of_plate(const GoalPlate &p) const;
	Rect goal_grid_rect() const;
	float goal_lit(const std::string &id) const;
	GoalLook goal_look_of(const Goal &g, const Rect &r, float alpha, float text_size, float tab) const;
	uint32_t goal_colour(const Goal &g) const; // (Stage 1799) the one table of goals' colours: blue open, green met, red lost
	std::string goal_open_words() const;
	bool goal_keeping(const Goal &g) const; // (Stage 1799) a goal on the safety bars alone, met, while another goal is still open: kept so far, not done
	bool goal_has_row(const Goal &g) const; // (Stage 1772) a chip of the checklist stands for it: its shares are the one look's; with none (author mode) the label's own
	void paint_goal_strip();
	bool goal_strip_press(float x, float y);
	void open_goal_slot(int slot);
	// ---- (Stage 1670, GAME_SPEC §13.7 "In sequence") the button a solved puzzle shows (ui_help.cpp)
	float next_alpha = 0.0f; // its share, eased: it fades in as the goals first hold, out as a panel really over its rect covers it (the open help card does not)
	int next_of = -1; // the puzzle it stands for (another opened: it starts again from nothing)
	Rect next_rect() const; // its place: home, or right of the goal strip's real extent
	bool next_modal() const; // a menu, the notebook, a scene, a question: the screen is another's
	bool next_under() const; // a panel really over its rect (rects intersect)
	bool next_at(float x, float y) const; // (x, y) on the button, while it is told: what lies under it is covered
	bool hand_busy() const { return hand_full() || drag >= 0 || making >= 0 || down; } // something in hand or being dragged, or the pointer already down (a press-and-hold drag of a plunger, a line, a probe, a frame, a marquee began elsewhere): the button's one guard, so the pointer's point stays the room's and a press goes where the thing goes (the help card keeps its own, older guard)
	bool next_wanted() const; // the puzzle shown solved, and nothing over its place
	bool next_told() const; // wanted and drawn: located, in the tree, pressed
	bool next_is_last() const;
	std::string next_label() const;
	void ease_next(double seconds);
	bool next_moving() const;
	void paint_next();
	bool next_press(float x, float y);
	void speak_puzzle(int k); // its number and title, and its goals, said
	const Goal *goal_chip_of(const std::string &name, Rect &r) const;
	// the first free slot, without a goal first: where a drop on "outbox" goes, as a submit with none
	int free_slot() const;
	bool goal_press(float x, float y);
	static GoalTerm default_term() { return GoalTerm{ Quantity{ "", "water", "g" }, Comparison{ Comparison::AtLeast, 1.0, 0.0 } }; }
	// a quantity's name alone, without its unit: "CuSO4(aq)", "temperature"
	std::string what_name(const std::string &what) const;
	std::string term_name(const GoalTerm &t) const {
		const std::string full = label(view, t.quantity);
		return full.substr(full.find(": ") + 2);
	}
	void edit_goal(int k);
	Rect goal_name_field() const { return Rect{ EDITOR.x + 20, EDITOR.y + 60, 680, 30 }; }
	float term_y(int r) const { return EDITOR.y + 104 + static_cast<float>(r) * 38; }
	Rect term_what(int r) const { return Rect{ EDITOR.x + 20, term_y(r), 250, 30 }; }
	Rect term_measure(int r) const { return Rect{ EDITOR.x + 280, term_y(r), 90, 30 }; }
	Rect term_compare(int r) const { return Rect{ EDITOR.x + 380, term_y(r), 110, 30 }; }
	Rect term_value(int r) const { return Rect{ EDITOR.x + 500, term_y(r), 130, 30 }; }
	Rect term_remove(int r) const { return Rect{ EDITOR.x + 640, term_y(r), 60, 30 }; }
	Rect term_add() const { return Rect{ EDITOR.x + 20, term_y(static_cast<int>(draft.terms.size())), 140, 30 }; }
	Rect goal_remove() const { return Rect{ EDITOR.x + EDITOR.w - 250, EDITOR.y + 12, 124, 32 }; }
	Rect goal_pick(int i) const { return Rect{ EDITOR.x + 20, term_y(pick_row) + 32 + static_cast<float>(i) * 26, 250, 24 }; }
	bool goal_species(int r) const {
		const std::string &w = draft.terms[static_cast<size_t>(r)].quantity.what;
		return !(w == "celsius" || w == "liquid_ml" || w == "gas_ml" || w == "ph" || w == "us_cm");
	}
	void goal_edit_press(float x, float y);
	// the goal's command, from the draft; false with the reason when a value is not a number
	bool goal_command(json &c);

	// a controller's state, in a word: unset, untuned, or its level
	static std::string controller_state(const Part &p) { return !p.watching ? "unset" : !p.tuned ? (p.trying ? "trying" : "untuned") : text_of("%.0f%%", 100.0 * p.level); }

	// ---- the part editor: geometry
	Rect edit_cancel() const { return Rect{ EDITOR.x + EDITOR.w - 116, EDITOR.y + 12, 96, 32 }; }
	Rect edit_done() const { return Rect{ EDITOR.x + 20, EDITOR.y + EDITOR.h - 52, 140, 36 }; }
	// a monitor's: what it watches, its quantity, the comparison, the values
	std::vector<int> watchable() const;
	Rect edit_item(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k % 8) * 86, EDITOR.y + 60 + static_cast<float>(k / 8) * 34, 82, 30 }; } // eight a row
	// what a notice part can hear about, or a writer write about: the equipment, then the writers (§13.4)
	// what a notice part can hear about, or a writer write about: the equipment, the writers, the goals (§13.4, §13.5)
	std::vector<std::string> about_list() const;
	Rect says_field() const { return Rect{ EDITOR.x + 20, EDITOR.y + 174, 680, 30 }; }
	// a notice part's seconds; a writer's choice of what of its input writes (Stage 28)
	Rect hold_field() const { return Rect{ EDITOR.x + 140, EDITOR.y + 214, 110, 30 }; }
	Rect writes_rect(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 150, EDITOR.y + 214, 144, 30 }; }
	// a monitor's, guided (§13.3, Stage 26): the kind, then a choice of that kind (a material, or the vessel's
	// quantity), a material's measure, then the comparison and its values
	const ItemView &sensed() const {
		static const ItemView none;
		const int i = item_index(draft.quantity.item);
		return i >= 0 ? view.items[static_cast<size_t>(i)] : none;
	}
	std::vector<QuantityKind> kinds_now() const {
		std::vector<QuantityKind> out;
		for (const QuantityKind k : kinds_of(sensed())) {
			if (!quantities_sensed(k).empty()) {
				out.push_back(k);
			}
		}
		return out;
	}
	// (Stage 214, GAME_SPEC §13.10) a kind's quantities a sensing part may read: by a file's sensing, those an instrument
	// reads of the item
	std::vector<std::string> quantities_sensed(QuantityKind kind) const {
		if (lab_view.secret && kind == QuantityKind::Material) {
			return {}; // (Stage 1170) a secret vessel's substances are not offered
		}
		std::vector<std::string> all = quantities_of_kind(sensed(), kind);
		if (!lab_view.limits.sensing) {
			return all;
		}
		LabView one;
		one.instruments = true;
		one.seed = lab_view.seed;
		one.limits = lab_view.limits;
		one.items.push_back(sensed());
		std::vector<std::string> read;
		for (const std::string &what : all) {
			bool instrument = false;
			if (lab::reading(one, Quantity{ sensed().id, what, "g" }, instrument)) {
				read.push_back(what);
			}
		}
		return read;
	}
	Rect kind_rect(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 156, EDITOR.y + 56, 150, 30 }; }
	std::vector<std::string> choices_now() const {
		return draft.kind < 0 ? std::vector<std::string>{} : quantities_sensed(static_cast<QuantityKind>(draft.kind));
	}
	int choice_rows() const {
		const int n = static_cast<int>(choices_now().size());
		return draft.kind < 0 ? 0 : std::max(1, (n + 5) / 6);
	}
	Rect choice_at(int i) const { return Rect{ EDITOR.x + 20 + static_cast<float>(i % 6) * 116, EDITOR.y + 94 + static_cast<float>(i / 6) * 34, 112, 30 }; }
	bool material() const { return draft.kind == static_cast<int>(QuantityKind::Material); }
	std::vector<std::string> measures_now() const {
		if (draft.quantity.what == "absorbance_at") { // (Stage 288) its wavelength: the liquid's peak, then the visible's
			std::vector<std::string> out;
			if (!sensed().spectrum.empty()) {
				out.push_back(std::to_string(sensed().peak_nm));
			}
			for (const char *nm : { "450", "500", "550", "600", "650" }) {
				if (std::find(out.begin(), out.end(), nm) == out.end() && out.size() < 6) {
					out.emplace_back(nm);
				}
			}
			return out;
		}
		return material() && !draft.quantity.what.empty() ? measures_of(sensed(), draft.quantity.what) : std::vector<std::string>{};
	}
	Rect measure_at(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 116, EDITOR.y + 94 + static_cast<float>(choice_rows()) * 34, 112, 30 }; }
	bool quantity_chosen() const { return !draft.quantity.what.empty() && !draft.quantity.measure.empty(); }
	float lower_y() const { return EDITOR.y + 100 + static_cast<float>(choice_rows()) * 34 + (measures_now().empty() ? 0.0f : 34.0f); }
	Rect edit_compare(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 96, lower_y(), 92, 28 }; }
	Rect pace_rect(int k) const { return Rect{ EDITOR.x + 90 + static_cast<float>(k) * 120, lower_y(), 114, 28 }; } // a controller's speed
	bool sensing_edit() const { return draft.edit == Draft::Monitor || draft.edit == Draft::Controller; }
	int value_fields() const { return draft.edit == Draft::Monitor && two_values(draft.op) ? 2 : 1; }
	Rect edit_field(int f) const { return Rect{ EDITOR.x + 20 + static_cast<float>(f) * 180, lower_y() + 36, 140, 30 }; }
	Rect edit_nudge(int k) const { // k in -3..-1, 1..3
		const int at = k < 0 ? k + 3 : k + 2;
		return Rect{ EDITOR.x + 356 + static_cast<float>(at) * 58, lower_y() + 36, 54, 30 };
	}
	static std::string measure_name(const std::string &m) {
		if (!m.empty() && m.find_first_not_of("0123456789") == std::string::npos) {
			return m + " nm"; // (Stage 288) an absorbance's wavelength
		}
		// (Stage 1047, Playtest: a volume's button named "purity", beside purity's own) each its own name
		return m == "g" ? "mass" : m == "mol" ? "amount" : m == "ml" ? "volume" : m == "count" ? "particles" : m == "size" ? "size" : m == "rests_ml" ? "settled to" : m == "purity" ? "purity" : m == "solid_share" ? "share of the solids" : m == "sink_g" ? "in its sink" : m == "drain_g" ? "down its drain" : m == "spent_g" ? "used" : m; // (Stages 1682, 1854)
	}
	void choose_kind(QuantityKind k);
	void choose_quantity(const std::string &what);
	// a timer's preset
	Rect preset_field() const { return Rect{ EDITOR.x + 20, EDITOR.y + 108, 200, 30 }; }
	Rect preset_nudge(int k) const { // k in -3..-1, 1..3: a minute, ten seconds, a second
		const int at = k < 0 ? k + 3 : k + 2;
		return Rect{ EDITOR.x + 240 + static_cast<float>(at) * 64, EDITOR.y + 108, 60, 30 };
	}
	// a notice part's: the level it hears from, and what about ("any" first)
	Rect level_rect(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 110, EDITOR.y + 134, 104, 30 }; }
	// a rig's: its form, then a row for each setting
	Rect form_button(int f) const { return Rect{ EDITOR.x + 20 + static_cast<float>(f) * 170, EDITOR.y + 60, 160, 30 }; }
	std::vector<int> sides() const { return draft.change ? std::vector<int>{ 2 } : std::vector<int>{ 0, 1 }; }
	float side_y(int side) const { return EDITOR.y + 108 + static_cast<float>(draft.change ? 0 : side) * 62; }
	std::vector<std::pair<std::string, std::optional<double>>> choices() const;
	Rect choice_rect(int side, int k) const { return Rect{ EDITOR.x + 150 + static_cast<float>(k) * 100, side_y(side), 92, 30 }; }
	Rect percent_field(int side) const { return Rect{ EDITOR.x + 250, side_y(side), 100, 30 }; }
	Rect percent_nudge(int side, int k) const { // k in -2, -1, 1, 2: ten and one per cent
		const int at = k < 0 ? k + 2 : k + 1;
		return Rect{ EDITOR.x + 380 + static_cast<float>(at) * 60, side_y(side), 56, 30 };
	}
	// a wire dropped on a timer: into its input, or onto its reset
	Rect choose_rect(int k) const { return Rect{ EDITOR.x + 20 + static_cast<float>(k) * 240, EDITOR.y + 80, 230, 36 }; }

	// a value as the editor writes it: plain, to the quantity's last shown digit
	static std::string plain(const Quantity &q, double v);
	double now(const Quantity &q) const {
		const std::optional<double> v = measure(view, q);
		return v ? *v : 0.0;
	}
	void set_quantity(const Quantity &q) {
		draft.quantity = q;
		draft.text = { plain(q, now(q)), plain(q, now(q)) };
	}

	// ---- opening and closing it
	void open_edit(const Draft &d);
	void close_edit();
	void edit_part(int index);
	void edit_rig(const std::string &source, const std::string &item_id, const std::string &control);

	// ---- setting it: the editor's lab command
	void commit();

	// a valve's typed per cent, read into its setting
	void read_percent(int side);

	void edit_press(float x, float y);

	// ---- the parts' boxes (the cabinet's, Stage 241), the ports, the readout's buttons
	// the buttons the readout shows for the part selected: (name, where)
	std::vector<std::pair<std::string, Rect>> part_buttons() const;
	bool part_press(float x, float y);
	// a drag from a part's box in the cabinet, or from a part's port, begins
	bool begin_signal_drag(float x, float y);
	bool asks_drag_from(const std::string &what) const;
	// where the step's drag from `what` goes, if this drop is it
	bool guided_signal_drop(const std::string &what, int target, float x, float y);
	// a part let go on the bench, out of the cabinet: made there, and its settings opened
	void drop_making(int kind, float x, float y);
	// a sensing line let go: onto a vessel, a balloon or a burner, which the part then senses, and its settings open
	void drop_sensing(int source, float x, float y);
	// An outlet's line let go (Stage 34): on a vessel, the outlet runs into it (taken first from what it ran into);
	// on nothing, the line comes off.
	void drop_draining(int source, float x, float y);
	// a wire let go: into a part's input, or a rig onto a control
	void drop_wiring(int source, float x, float y);

	void type(Ui::Key key, uint32_t codepoint);
	// (Stage 1861, GAME_SPEC §13.3 Pasting; ui_paste.cpp) the field the next character typed goes to, and what it takes: letters of a
	// keyboard, any the font draws, or a number (with a sign, a power of ten, of so many signs)
	struct TypedField {
		enum Kind { None, Plain, Words, Number } kind = None;
		bool sign = false, exponent = false;
		size_t most = 0;
	};
	TypedField field_typed() const;
	static bool inspects_number(std::string_view field);
	void paste(std::string_view utf8);

	// a writer's words: any character, in UTF-8, up to MAX_SAYS bytes
	void type_words(Ui::Key key, uint32_t codepoint);

	// ---- an alarm rang: the clock stops, and what set it off is shown
	void ring();

	void slide(float x);

	void turn(float x);

	// ------------------------------------------------------------- painting

	// (each placed by the view where it is the room's: room_paint; Stage 42)
	// (Stage 290) a width at a point of the layout: the view's scale there where the room's paint is sized by it
	float pw(float width, float x, float y) const { return room_paint == 1 ? width * scale_at(x, y) : width; }
	// (Stage 290) whether what is painted at a point of the layout is placed by the view and kept to its own part of the
	// screen (while zoomed: what of the bench lies past VIEWED is not shown, over the panels or the top bar)
	bool clipped_at(float x, float y) const { return room_paint != 0 && zoomed() && in_view(x, y); }
	// a rectangle kept to VIEWED; false where nothing of it is left
	static bool clip_to_view(Rect &r) {
		const float l = std::max(r.x, VIEWED.x), t = std::max(r.y, VIEWED.y), rr = std::min(r.x + r.w, VIEWED.x + VIEWED.w), b = std::min(r.y + r.h, VIEWED.y + VIEWED.h);
		if (!(rr > l && b > t)) {
			return false;
		}
		r = Rect{ l, t, rr - l, b - t };
		return true;
	}
	void rect_fill(const Rect &r, uint32_t color) {
		Rect s = room_paint != 0 ? on_screen(r) : r;
		if (clipped_at(r.cx(), r.cy()) && !clip_to_view(s)) {
			return;
		}
		list.commands.push_back(DrawCommand{ DrawCommand::Rect, color, 1, 0, 0, s.x, s.y, s.w, s.h });
	}
	// (Stage 779, the mockup) a card: a rectangle with rounded corners and a soft shadow (`shadow` px), painted as it is
	void card(const Rect &r, uint32_t color, float radius, int shadow = 0) {
		const size_t at = list.commands.size();
		rect_fill(r, color);
		if (list.commands.size() > at) {
			list.commands.back().width = std::max(2.0f, radius);
			list.commands.back().count = shadow;
		}
	}
	// (Stage 1652) a card floating over the room, in the one look: its surface, rounded corners and edge, all at `share` of
	// their strength (a card fading in or out). No shadow: the host paints a shadow at a fixed strength, so one under a card
	// fading in would stand at once (SM1); the edge sets the card off the room
	void floating_card(const Rect &r, float share = 1.0f) {
		const auto weak = [share](uint32_t colour) {
			return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f)));
		};
		card(r, weak(CARD_SURFACE), CARD_RADIUS);
		rounded_outline(r, weak(CARD_BORDER), CARD_RADIUS, 1.0f);
	}
	// (Stage 1652) a box inset in a card, in the one look: its fill and its edge, rounded alike, at `share`
	void inset_box(const Rect &r, float share = 1.0f, uint32_t fill = INSET_FILL, uint32_t edge = INSET_EDGE) {
		const auto weak = [share](uint32_t colour) {
			return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f)));
		};
		card(r, weak(fill), INSET_RADIUS);
		rounded_outline(r, weak(edge), INSET_RADIUS, 1.0f);
	}
	// (Stage 61) a picture over a rectangle, as the screen paints it: no part of the room (the pass never sees it)
	void image(const Rect &r, const Picture &p);
	// (Stage 779, inbox request 587) an outline with its corners rounded by `radius`: an Outline whose `count` is its radius
	// (a host rounds its corners; where the view clips it, its four sides square)
	void rounded_outline(const Rect &r, uint32_t color, float radius, float width) {
		const size_t before = list.commands.size();
		outline(r, color, width);
		if (list.commands.size() == before + 1 && list.commands.back().type == DrawCommand::Outline) {
			list.commands.back().count = static_cast<int32_t>(std::lround(std::min(radius, 0.5f * std::min(r.w, r.h))));
		}
	}
	void outline(const Rect &r, uint32_t color, float width = 2) {
		if (clipped_at(r.cx(), r.cy())) { // (Stage 290: its four sides, each kept to the view's part of the screen)
			line(r.x, r.y, r.x + r.w, r.y, color, width);
			line(r.x + r.w, r.y, r.x + r.w, r.y + r.h, color, width);
			line(r.x + r.w, r.y + r.h, r.x, r.y + r.h, color, width);
			line(r.x, r.y + r.h, r.x, r.y, color, width);
			return;
		}
		const Rect s = room_paint != 0 ? on_screen(r) : r;
		list.commands.push_back(DrawCommand{ DrawCommand::Outline, color, pw(width, r.cx(), r.cy()), 0, 0, s.x, s.y, s.w, s.h });
	}
	void line(float x1, float y1, float x2, float y2, uint32_t color, float width = 2);
	void circle(float x, float y, float r, uint32_t color);
	void polygon(std::initializer_list<float> xy, uint32_t color) { polygon(xy.begin(), xy.size(), color); }
	void polygon(const float *xy, size_t count, uint32_t color); // (`count` numbers: x, y pairs)
	void text(float x, float y, const std::string &s, uint32_t color = INK, float size = 18);
	// (Stage 779) the same, bold (`turned`: a quarter turn, reading upward from (x, y))
	void bold(float x, float y, const std::string &s, uint32_t color = INK, float size = 18, bool turned = false) {
		const size_t at = list.commands.size();
		text(x, y, s, color, size);
		if (list.commands.size() > at) {
			list.commands.back().width = turned ? 4.0f : 2.0f;
		}
	}
	void button(const Rect &r, const std::string &label, bool on = false, float size = 18) {
		card(r, on ? BUTTON_ON : BUTTON, std::min(8.0f, r.h / 3.0f)); // (Stage 779, the mockup: rounded)
		text(r.x + (size < 18 ? 6 : 10), r.y + r.h / 2 + size / 3, label, INK, size);
		details_foot = std::max(details_foot, r.y + r.h);
	}

	// a signal part (§13.3): its name, its state, a lamp lit while it signals, its port
	void paint_part(int index, const Rect &r);

	// the open circuit: its grid, and what is in it
	void paint_circuit();

	// where a link leaves a part: its port; a part in a closed circuit, the circuit's right side
	bool out_point(int index, float &x, float &y) const;

	// a sensing line's two ends: from the part's sensing port to what it senses, both on the bench
	bool sensing_ends(int part, float &x0, float &y0, float &x1, float &y1) const;
	// whether an item is on the bench (not in the cabinet, a circuit or the outbox)
	bool on_bench(int index) const { return index >= 0 && view.items[static_cast<size_t>(index)].place == "bench"; }
	// a rig's two ends on the screen: from its part's port to the control it works
	bool rig_ends(const Rig &r, float &x0, float &y0, float &x1, float &y1) const;

	// The wires between parts, and the rigs onto controls. On the bench they are bodies of the pass, and what is
	// drawn here is a highlight along one while its source signals (Stage 22); in an open circuit's panel, the
	// panel's drawing.
	void paint_signals();

	// the outbox's slots: each one's goal, its terms now, a lamp lit while it is met (§13.5)
	void paint_slots();

	void paint_parts(); // (Stage 241) the parts' boxes in the cabinet, and its tabs

	void paint_item(int index, Rect r);

	void paint();
	void paint_under(); // (Stage 502) the room's wall and the panels' pictures: what lies under the pass

	// what is painted over the room (its names, highlights, the signals' lines), placed by the view
	void paint_room_overlays();

	// (Stage 115) the speed's slider: its track, a mark at each power of ten (1x brighter), the thumb, and the speed;
	// while a hand works, the speed it keeps to (1x at most)
	void paint_speed();

	// the screen's own: the clock, an open circuit, the tutorial, the readout, the panels
	void paint_screen_own();

	bool locate(std::string_view what, float &x, float &y) const;
	// (Stage 234, GAME_SPEC §13.11) where a name is and the area it covers; the names on the screen now (each family's,
	// from what the screen holds: name_at's candidates); the name at a place (Ui::name_at)
	bool locate_area(std::string_view what, float &x, float &y, Rect *area) const;
	std::vector<std::string> names_now() const;
	std::string name_at(float x, float y, std::string_view from) const;
	std::string name_through(float x, float y, std::string_view from, bool through_right) const; // (Stage 1191)

	// the signals' names on the screen (Ui::locate): the parts' boxes, ports, the editor, the readout's buttons
	bool signal_rect(std::string_view what, Rect &out) const;

	// ------------------------------------------------------------- the tutorial (§13.2)

	// the card: the step, what to do and why, its checks; or the result
	void paint_tutorial();

	// where a named thing is drawn: an item's body, a cell, a button; a small box around a point otherwise
	bool box(std::string_view what, Rect &r) const;

	// the pointer at what the step asks for: the last of its gestures that is on the screen now
	// Whether the part editor already shows what a step's gesture does (§13.2): a
	// choice chosen, a field holding the text the next gesture types. "set" is
	// never done: it is what the step ends with.
	bool done_in_editor(const std::vector<TutorialGesture> &gestures, size_t i) const;

	void paint_guide();

	// the bodies the optical pass shows, as the screen places them: in painting order
	void compose();
	// (Stage 294) while zoomed, the walls the pass's rays read: a ray from within the view the room at the view, continued
	// past the view's part of the screen as the view lays out the whole room (`whole`, at 1x) wherever it lands; one from
	// past the view the screen's own wall (`screen`: the room at 1x, at the pass's scale)
	void room_continued(OpticsRoom &room, const OpticsRoom &whole, OpticsRoom screen) const;
	// (Stage 621) while zoomed, the room a view in motion draws past what any view has shown (OpticsScene::wall_tiles): the
	// screen's own wall at 1x (`screen_1x`) and the bench's plate over it, flat at the radiance the scene shows it at
	OpticsRoom fixed_room(const OpticsRoom &screen_1x, const std::vector<OpticsBody> &bodies);
	void plate_read(const std::vector<OpticsBody> &bodies); // (Stage 621) fixed_radiance, read from the scene's truth
	double fixed_radiance = -1.0; // (Stage 621) the plate's, as last read; its key: the room's light it was read in, the plate's size
	std::array<double, 6> fixed_key{};

	// The bodies at the view (Stage 42): placed and sized by it, their depths with them; every one of them, those past
	// the room's part of the screen too (Stage 46: the scene is the whole room at any view)
	// (Stage 255: and at the pass's scale, `s`: the screen's pixel at s of the pass's)
	std::vector<OpticsBody> at_view(const std::vector<OpticsBody> &bodies, float s = 1.0f) const;
	// the passes that trace rays run over the room's part of the screen alone (at the pass's scale)
	void clip_rectangles();
	// (Stage 549) the opaque panels open over the room now, on the pass's screen, each drawn in to whole tiles of 8 by 32
	// pixels within it (a kept beam's tile, the passes' groups): what they hide is left out of the pass. By what is open and not by
	// what was painted: the screen is painted after its scene is made, and a panel just shut would hide its place a frame on
	std::vector<std::array<float, 4>> covers() const;


	// The viewers' probes read (GAME_SPEC §12: the spectrum probe; Stage 42): the scene as the pass has it, but for
	// the probes' own heads and cables, made again whenever a probe has moved and at most every READING_EVERY_MS
	// while they rest; each probe's disc where it is now, read for a frame's share of PROBE_BUDGET_MS; and each
	// screen's picture plotted from what its probe has read (shown at the next frame: on its own screen, a probe
	// reads the frame before)
	void read_probes(const std::vector<OpticsBody> &bodies, size_t probes_from, size_t probes_to, const OpticsRoom &room);

	void paint_readout();

	void paint_editor();

	void paint_panel();
};

} // namespace lab
