// A colour named (GAME_SPEC §13.18, Stage 273): lab/colour_names.hpp.
#include "lab/colour_names.hpp"

#include "lab/colour_names_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>

namespace lab {

namespace {

struct Table {
	std::vector<ColourBlock> blocks;
	std::vector<std::string> names;
};

const Table &table() {
	static const Table made = [] {
		Table out;
		const nlohmann::json file = nlohmann::json::parse(colour_names_data::COLOUR_NAMES_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &b : file.at("blocks")) {
			const nlohmann::json &xyz = b.at("xyz");
			out.blocks.push_back(ColourBlock{ b.at("n").get<int>(), b.at("name").get<std::string>(), b.at("level2").get<std::string>(),
				to_lab(chem::optics::Xyz{ xyz.at(0).get<double>(), xyz.at(1).get<double>(), xyz.at(2).get<double>() }) });
		}
		out.names = file.at("level2").get<std::vector<std::string>>();
		return out;
	}();
	return made;
}

} // namespace

const std::vector<ColourBlock> &colour_blocks() {
	return table().blocks;
}

const std::vector<std::string> &colour_names() {
	return table().names;
}

ColourName colour_name(const CieLab &colour) {
	const ColourBlock *best = nullptr;
	double best_d = 0.0;
	for (const ColourBlock &b : table().blocks) {
		const double d = difference(colour, b.lab);
		if (best == nullptr || d < best_d) {
			best = &b;
			best_d = d;
		}
	}
	ColourName out;
	out.name = best->level2 == "gray" ? std::string("grey") : best->level2; // (the game's spelling; the system's word)
	out.block = best->n;
	out.lightness = static_cast<int>(std::clamp(colour.l, 0.0, 100.0) + 0.5);
	return out;
}

std::string colour_words(const ColourName &named) {
	return named.name + ", lightness " + std::to_string(named.lightness);
}

std::string peak_words(int peak_nm, double peak_a) {
	if (!(peak_a >= 0.01)) {
		return "absorbs little";
	}
	char a[32];
	std::snprintf(a, sizeof a, "%.2f", peak_a);
	return "absorbs most at " + std::to_string(peak_nm) + " nm, absorbance " + a;
}

} // namespace lab
