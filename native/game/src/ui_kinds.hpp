#pragma once

// (Stage 183, GAME_SPEC §13; docs/TDD_183_SCREEN_KINDS.md; the redesign's T-LAB-5, R-LAB-1) The screen's side of an item
// kind written as components (kinds.hpp has the lab's): its drawn size, its jacks, its body in the picture, its
// readout, what a drag of it onto another item does. The screen asks a kind's entry, never which kind it is (ctest
// `lab_kinds`); where the lab's entry already says it (a rod, its ports, its settings, its readings), the screen asks
// that one.
#include "kinds.hpp"
#include "ui_impl.hpp"

#include <functional>
#include <span>
#include <string_view>
#include <vector>

namespace lab {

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
};

// what a kind's readout is written with (paint_readout's own: its row, where the next row goes, the item shown)
struct KindReadout {
	using Row = std::function<void(const std::string &, uint32_t, float)>;
	const Row &row;
	float &y;
	const ItemView &v;
	int showing;
};

struct UiKind {
	const char *name = ""; // its lab entry's (kinds.cpp)
	float w = 0, h = 0; // its drawn size at the bench's scale (size_of)
	// its jacks on its drawn rectangle, named as its lab entry's ports; none: no jacks
	std::vector<Jack> (*jacks)(const Rect &r) = nullptr;
	// its body in the picture (compose)
	void (*body)(Ui::Impl &ui, const KindBody &b) = nullptr;
	// its readout's lines (paint_readout)
	void (*readout)(Ui::Impl &ui, const KindReadout &o) = nullptr;
	// it dragged onto another item, `onto` (press's drop); none: as any other
	void (*drop)(Ui::Impl &ui, const ItemView &v, const ItemView &onto) = nullptr;
};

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

} // namespace lab
