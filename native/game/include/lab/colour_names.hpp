#pragma once

#include "lab/colour.hpp"

#include <string>
#include <vector>

// A colour named (GAME_SPEC §13.18, Stage 273; D29): ISCC-NBS's Level 2 name (NBS SP 440: 29 names, pink to black) of
// the nearest of its 267 Level 3 blocks' centroids (Kelly 1958) by CIEDE2000, and its lightness. The centroids are
// data/colour_names.json, made ahead by tools/colour_names.py through the 1943 Munsell renotation.
namespace lab {

struct ColourBlock {
	int n = 0; // its ISCC-NBS number, 1 to 267
	std::string name, level2; // "vivid red", "red"
	CieLab lab; // its centroid, under D65 (as lab::to_lab gives a colour)
};
// the 267 blocks, in their order
const std::vector<ColourBlock> &colour_blocks();
// the 29 Level 2 names, in SP 440's order
const std::vector<std::string> &colour_names();

struct ColourName {
	std::string name; // its Level 2 name, as the game spells it ("grey")
	int lightness = 0; // its CIE L*, whole, 0 to 100
	int block = 0; // the nearest block's number
};
ColourName colour_name(const CieLab &colour);
// (Stage 1152) a light's colour named, by its chromaticity alone (its brightness no part of its name): Kelly's hue names
// for lights (J. Res. NBS 31, 271, 1943; data/light_names.json), "white" where he names none. A surface's names
// (`colour_name`) go by lightness, and a light has none: brought to one, sodium's and lithium's were misnamed
std::string light_name(const chem::optics::Xyz &light);
// what the readout says of it: "bluish green, lightness 62"
std::string colour_words(const ColourName &named);
// (Stage 288, GAME_SPEC §13.18) what the readout says of a liquid's absorbance: "absorbs most at 510 nm, absorbance
// 0.42"; "absorbs little" where it reaches 0.01 nowhere from 380 to 780 nm
std::string peak_words(int peak_nm, double peak_a);

} // namespace lab
