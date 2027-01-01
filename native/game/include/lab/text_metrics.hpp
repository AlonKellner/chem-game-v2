#pragma once
// The screen's font measured (Stage 1240, GAME_SPEC §13.25 Text in runs): the one bundled font (data/fonts/, Open Sans
// under the SIL OFL 1.1), its advances read at build (tools/font_metrics.py: data/font_metrics.json, embedded). The host
// draws with the same files, kerning off, so a string is as wide as the sum of its characters' advances (TX1).
#include <cstdint>
#include <string>
#include <string_view>

namespace lab::typeset {

// a face of the font: the regular (Open Sans SemiBold, the face Godot itself falls back to) and the bold of names
enum class Face : int32_t { Regular = 0, Bold = 1 };

// (§13.25) a subscript: SUB_SCALE of the size it follows, its baseline lowered SUB_DROP of that size; a superscript
// (an ion's charge) at the same scale, lifted SUPER_RISE. 0.70 and 0.20: a digit (Open Sans' lining figures, 0.71 em
// tall) is then 0.50 em, half of it under the baseline as printed chemistry sets CaCO₃, and its foot (0.20 em) within
// the face's descender (0.29 em), so a line's subscripts never reach the next line; the face's own OS/2 subscript
// (0.60, lowered 0.075 em) is a typesetter's inferior figure, too small and too high to read as a count at 12 px.
// SUPER_RISE is the face's own OS/2 superscript offset (717 of 2048 units)
inline constexpr float SUB_SCALE = 0.70f;
inline constexpr float SUB_DROP = 0.20f;
inline constexpr float SUPER_RISE = 0.35f;
// advances are placed on a 64th of a pixel, the 26.6 fixed point a font engine gives them in (FreeType's, Godot's)
inline constexpr double ADVANCE_STEP = 1.0 / 64.0;

int units_per_em(Face face);
// the face's ascender and descender (hhea), em: what a run's box spans above and below its baseline
double ascender_em(Face face);
double descender_em(Face face);
// whether the face draws a character itself (the host's font falls back to another for one it does not: Open Sans has no
// arrows; such a character is measured by the face's .notdef glyph, about right)
bool holds(char32_t c, Face face);
// a character's advance, font units (the .notdef's where the face has none)
int advance_units(char32_t c, Face face);
// a character's advance at `size` pixels, on ADVANCE_STEP
double advance(char32_t c, float size, Face face);
// TX1: a string's width at `size` pixels, the sum of its characters' advances (UTF-8; an invalid byte as U+FFFD)
double width(std::string_view utf8, float size, Face face = Face::Regular);
// UTF-8 decoded: each character's code point and its first byte
std::u32string decode(std::string_view utf8);
// (Stage 1827, GAME_SPEC §18 TX2) a text cut at a character, never inside one: its longest start, or end, of at most `bytes`
// bytes that is whole characters; drop_last: its last character taken off
std::string start_of(std::string_view utf8, size_t bytes);
std::string end_of(std::string_view utf8, size_t bytes);
void drop_last(std::string &utf8);
// TX2: a text drawn is whole characters: "" when it holds, else which byte fails, and the text
std::string check_TX2(std::string_view utf8);

} // namespace lab::typeset
