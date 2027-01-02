#pragma once

// (Stage 183, GAME_SPEC §13; docs/TDD_183_SCREEN_KINDS.md; the redesign's T-LAB-5, R-LAB-1) The screen's side of an item
// kind written as components (kinds.hpp has the lab's): its drawn size, its jacks, its body in the picture, its
// readout, what a drag of it onto another item does. The screen asks a kind's entry, never which kind it is (ctest
// `lab_kinds`); where the lab's entry already says it (a rod, its ports, its settings, its readings), the screen asks
// that one.
#include "kinds.hpp"
#include "lab/coat.hpp"
#include "ui_impl.hpp"

#include <array>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

namespace lab {

// whether a drop on a stand goes to the lab: it stands on the bench, (Stage 689) or with something on it already, which
// the lab names
inline bool takes_on(const ItemView &stand) {
	return stand.place == "bench" || stand.under >= 0;
}

// what a kind's body in the picture is made with (compose's own: its body makers, the bodies, the item and where)
struct KindBody {
	using Thing = std::function<size_t(const std::string &, const char *, OpticsBody::Shape, Rect, float, const char *, const char *, bool)>;
	using Bar = std::function<void(const std::string &, const char *, float, float, float, float, float, const char *, bool)>;
	const Thing &thing;
	const Bar &bar;
	std::vector<OpticsBody> &bodies;
	const std::string &who;
	const ItemView &v;
	const Rect &r;
	float ks; // its scale on the screen
	bool in_hand;
	int index; // (Stage 185) its item's (a camera's own bodies, its frame)
};

// what a kind's readout is written with (paint_readout's own: its row, where the next row goes, the item shown)
struct KindReadout {
	using Row = std::function<void(const std::string &, uint32_t, float)>;
	const Row &row;
	float &y;
	const ItemView &v;
	int showing;
};

// (Stage 185) what stands on a kind its lab entry says a vessel stands on (`under`: a balance's pan, a
// spectrophotometer's well): the commands that set one on it and take it off, the commands' word for what stands
struct KindStand {
	const char *on = ""; // set on it ("weigh", "insert")
	const char *off = ""; // taken off it ("unweigh", "remove")
	const char *held = ""; // what stands, as its commands name it ("vessel", "cuvette")
	bool any = false; // what is not a vessel stands on it too (a spirit burner, a rod: a balance's pan); false: a vessel alone
};

// (Stage 185) a kind's slider in its readout, where a burner's valve is (a spectrophotometer's wavelength): its clicks'
// prefix ("nm:", as `nm:<id>@`), and what turning it to `open` (0 to 1 along it) does
struct KindSlider {
	const char *click = "";
	void (*turn)(Ui::Impl &ui, int index, double open) = nullptr;
};

struct UiKind {
	const char *name = ""; // its lab entry's (kinds.cpp)
	float w = 0, h = 0; // its drawn size at the bench's scale (size_of)
	// its jacks on its drawn rectangle, named as its lab entry's ports; none: no jacks
	std::vector<Jack> (*jacks)(const Rect &r) = nullptr;
	// its body in the picture (compose)
	void (*body)(Ui::Impl &ui, const KindBody &b) = nullptr;
	// (Stage 1901) what of it stands behind everything on the bench (a tap's pillar), given before the vessels; none: nothing
	void (*behind)(Ui::Impl &ui, const KindBody &b) = nullptr;
	// its readout's lines (paint_readout)
	void (*readout)(Ui::Impl &ui, const KindReadout &o) = nullptr;
	// it dragged onto another item, `onto` (press's drop); none: as any other
	void (*drop)(Ui::Impl &ui, const ItemView &v, const ItemView &onto) = nullptr;
	// (Stage 185) what stands on it, where its lab entry says a vessel does (`under`); none: nothing
	const KindStand *stand = nullptr;
	// (Stage 185) its slider in its readout; none: no slider of its own
	const KindSlider *slider = nullptr;
	// (Stage 185) its screen on its drawn rectangle (a viewer's spectrum, a camera's picture: locate's `screen:`); none
	Rect (*screen)(const Rect &r) = nullptr;
	// (Stage 185) its label its id alone, no temperature (a viewer, a camera)
	bool bare = false;
	// (Stage 185) the one reading its record button offers (a spectrophotometer's absorbance, not what it is set to);
	// none: its lab entry's `reads`
	const char *record = nullptr;
};

// (Stage 1164, GAME_SPEC §13 water tap) its nozzle's mouth on the screen, its drawn rectangle given
void tap_mouth(const Rect &r, float &x, float &y);
// (Stage 1386) a water tap's pillar, drawn behind what stands in its sink, down to the bench: where a press takes the tap
// that nothing drawn in front of it takes
Rect tap_pillar(const Rect &r);
Rect tap_basin(const Rect &r); // (Stage 1940) its sink's inside, its floor to its rim
std::array<Rect, 3> tap_bottom(const Rect &r); // (Stage 1940) its bottom at the left and the right of its outlet, and its outlet
constexpr float SINK_ROUND_MM = 18, SINK_LEAN_MM = 6.4f; // (Stage 1940) a design: how round it is at its foot, how far in each wall leans from rim to foot (2.5 degrees)
Rect tap_sink(const Rect &r); // (Stage 1844) its sink's rim, in the bench about its spout

// a kind's screen entry, by its name; none for a kind not written as components
const UiKind *ui_kind(std::string_view kind);
std::span<const UiKind> ui_kinds();

// a rod: a kind whose lab entry says it stands in a vessel as a terminal of its own (an electrode)
inline bool rod_kind(std::string_view kind) {
	const KindDef *k = kind_def(kind);
	return k != nullptr && k->rod;
}

// a kind set to quantities of its own on the bench (a supply's volts and amps): its lab entry's settings
inline bool settable_kind(std::string_view kind) {
	const KindDef *k = kind_def(kind);
	return k != nullptr && !k->settings.empty();
}

// (Stage 185) a kind its lab entry's `command` acts on (its `commands`: a viewer's probe, a camera's frame and its
// settings, a balance's tare, a spectrophotometer's blank)
inline bool kind_takes(std::string_view kind, std::string_view command) {
	const KindDef *k = kind_def(kind);
	return k != nullptr && std::any_of(k->commands.begin(), k->commands.end(), [&](const char *c) { return command == c; }); // (Stage 468: a command several kinds take)
}

// (Stage 185) a kind a vessel stands on, as its lab entry says (`under`): its screen entry, its stand's commands
inline const UiKind *stand_kind(std::string_view kind) {
	const KindDef *k = kind_def(kind);
	const UiKind *u = k != nullptr && k->under ? ui_kind(kind) : nullptr;
	return u != nullptr && u->stand != nullptr ? u : nullptr;
}

// (Stage 185) a kind's slider in its readout (a spectrophotometer's wavelength): its entry's; none: no slider
inline const KindSlider *slider_kind(std::string_view kind) {
	const UiKind *k = ui_kind(kind);
	return k != nullptr ? k->slider : nullptr;
}

// (Stage 185) its label its id alone (its entry's `bare`)
inline bool bare_kind(std::string_view kind) {
	const UiKind *k = ui_kind(kind);
	return k != nullptr && k->bare;
}

// ---- (Stage 185) the instruments' parts the screen's own mechanisms find (a probe's holder and cable, a camera's frame)

// the spectral viewer (GAME_SPEC §13.1, Stage 42): its parts within its drawn rectangle (smaller in the cabinet, as all
// of it is): the screen in its case; where the cable leaves the case, and where the probe's disc rests in the holder
inline constexpr float VIEWER_W = 272, VIEWER_H = 150;
inline Rect viewer_screen(const Rect &r) {
	const float s = r.w / VIEWER_W;
	return Rect{ r.x + 12 * s, r.y + 12 * s, 208 * s, 116 * s };
}
inline void viewer_port(const Rect &r, float &x, float &y) {
	const float s = r.w / VIEWER_W;
	x = r.x + 232 * s;
	y = r.y + 136 * s;
}
inline void viewer_rest(const Rect &r, float &x, float &y) {
	const float s = r.w / VIEWER_W;
	x = r.x + 253 * s;
	y = r.y + 44 * s;
}

// a thermal camera (GAME_SPEC §13.1, Stage 48): its case, and its screen in it (smaller in the cabinet, as all of it
// is); its sensor's frame is the screen's size
inline constexpr float CAMERA_W = 190, CAMERA_H = 150;
inline Rect camera_screen(const Rect &r) {
	const float s = r.w / CAMERA_W;
	return Rect{ r.x + 19 * s, r.y + 10 * s, 152 * s, 114 * s };
}

} // namespace lab
