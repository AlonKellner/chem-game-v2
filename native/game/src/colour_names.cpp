// A colour named (GAME_SPEC §13.18, Stage 273): lab/colour_names.hpp.
#include "lab/colour_names.hpp"

#include "lab/colour_names_data.hpp"
#include "lab/light_names_data.hpp"

#include "chem/math.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {

constexpr double PI_DEG = 3.14159265358979323846;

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

struct Point {
	double x, y;
};
struct Lights {
	Point white;
	std::vector<std::pair<std::string, std::vector<Point>>> boundaries; // each from the central region out
	std::vector<Point> neutral, pinks;
};

const Lights &lights() {
	static const Lights made = [] {
		const nlohmann::json file = nlohmann::json::parse(light_names_data::LIGHT_NAMES_JSON);
		const auto point = [](const nlohmann::json &j) { return Point{ j.at(0).get<double>(), j.at(1).get<double>() }; };
		const auto points = [&](const nlohmann::json &j) {
			std::vector<Point> out;
			for (const nlohmann::json &p : j) {
				out.push_back(point(p));
			}
			return out;
		};
		Lights out;
		out.white = point(file.at("illuminant"));
		for (const nlohmann::json &b : file.at("boundaries")) {
			out.boundaries.emplace_back(b.at("name").get<std::string>(), points(b.at("xy")));
		}
		out.neutral = points(file.at("neutral"));
		out.pinks = points(file.at("pinks"));
		return out;
	}();
	return made;
}

bool inside(const std::vector<Point> &polygon, Point p) {
	bool in = false;
	for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
		const Point &a = polygon[i], &b = polygon[j];
		if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y)) {
			in = !in;
		}
	}
	return in;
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

std::string light_name(const chem::optics::Xyz &light) {
	const Lights &l = lights();
	const double sum = light.x + light.y + light.z;
	const Point p{ sum > 0.0 ? light.x / sum : l.white.x, sum > 0.0 ? light.y / sum : l.white.y };
	if (!(sum > 0.0) || inside(l.neutral, p)) {
		return "white";
	}
	const auto angle = [&](Point q) { return chem::portable::atan2(q.y - l.white.y, q.x - l.white.x) * 180.0 / PI_DEG; };
	const auto from_white = [&](Point q) { return chem::portable::hypot(q.x - l.white.x, q.y - l.white.y); };
	const auto wrap = [](double degrees) { return degrees - 360.0 * std::floor(degrees / 360.0); }; // [0, 360)
	const double at = angle(p), r = from_white(p);
	const std::string *name = nullptr;
	double least = 360.0;
	for (const auto &[hue, points] : l.boundaries) {
		// the boundary's angle as far out as the light is (its curve), its ends' beyond them
		size_t k = 0;
		while (k + 1 < points.size() && from_white(points[k + 1]) < r) {
			++k;
		}
		double b = angle(points[k]);
		if (k + 1 < points.size() && r > from_white(points[k])) {
			const double share = (r - from_white(points[k])) / (from_white(points[k + 1]) - from_white(points[k]));
			b += share * (wrap(angle(points[k + 1]) - b + 180.0) - 180.0);
		}
		if (const double past = wrap(at - b); past <= least) {
			least = past;
			name = &hue;
		}
	}
	if (inside(l.pinks, p)) {
		const bool orange = name->find("orange") != std::string::npos || name->find("yellow") != std::string::npos;
		return orange ? "orange pink" : *name == "red" || *name == "purplish red" ? "pink" : "purplish pink";
	}
	return *name;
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
