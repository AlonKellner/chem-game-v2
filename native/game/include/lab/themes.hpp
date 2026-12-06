#pragma once
// The cabinet's tabs (GAME_SPEC §13.1 Supplies, Stage 241), pure: each a theme, and what of the supplies and the parts
// each holds. An entry holds every theme it is of (a jar of hydrochloric acid is a material and an acid); every one is in
// "all". A tab with nothing in it on a bench is not shown.
#include "lab/lab.hpp"

#include <string_view>

namespace lab::themes {

enum Theme : int { All, Glass, Materials, Acids, Bases, Heat, Instruments, Parts };
inline constexpr int COUNT = 8;
// each theme's word: its tab's label, its name on the screen ("tab:<key>") and in a save
inline constexpr const char *KEYS[COUNT] = { "all", "glass", "materials", "acids", "bases", "heat", "instruments", "parts" };

// a solution at or under this pH is an acid's, at or over that a base's (Stage 241: its liquid's pH, as the item shows
// it; water's 7 is neither, nor is water with the room's carbon dioxide in it, 5.6; Stage 246: a dry supply's in water,
// so ammonium chloride's 5.1 and sodium acetate's 8.8, a weak acid's and a weak base's salts, are neither)
inline constexpr double ACID_PH = 5.0, BASE_PH = 9.0;

// the themes an item is of, a bit each (1 << Theme), All's always:
// - glass: a vessel or a balloon holding nothing but air; a stopper;
// - materials: one holding something (a solid, a liquid, a solution, a gas not the room's air);
// - acids, bases: a material whose liquid's pH is at most ACID_PH, at least BASE_PH (a metal's salt whose ion takes
//   water's hydroxide is an acid as its solution is: copper sulfate's, iron(III) chloride's); one past the pH's range, by
//   its free hydrogen and hydroxide ions; a dry one (Stage 246) by 1 g of it in 100 g of water (ItemView::ph_in_water:
//   potassium hydrogen phthalate an acid, sodium carbonate, chalk and slaked lime bases). `ph`: false where the open
//   file withholds pH (GAME_SPEC §13.10, its limits): no acid and no base then, which would tell it;
// - heat: a burner (a flame's, an oven, a spirit burner: not a discharge lamp, which heats nothing);
// - instruments: a balance, a thermal camera, a spectral viewer, a spectrophotometer, an electrode, a multimeter, a
//   power supply, an LED, a resistor, a discharge lamp;
// - parts: a signal part (timer, monitor, alarm, notice, writer, controller, circuit).
unsigned of(const ItemView &item, bool ph = true);

// a kind's themes alone, for what is not an item (the cabinet's parts and its glass tubing: "tubing", glass and parts)
unsigned of_kind(std::string_view kind);

inline bool in(unsigned themes, int theme) {
	return theme == All || (themes & (1u << theme)) != 0;
}

// the theme of a key, -1 for none
int find(std::string_view key);

} // namespace lab::themes
