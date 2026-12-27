// chem_balloongen (Stage 1429, GAME_SPEC §13 "A balloon's shape"): a balloon's rubber simulated on each mouth of
// data/balloon.json at each of its volumes (lab/balloon_solve.hpp: the Gent-Gent membrane, its neck held at the mouth), and
// each shape kept as its few numbers (its meridian's length, its angle's and its thinning's series), written out to the last
// bit for the lab to read back (balloon.cpp). Through the core's math: the same bits on every machine that builds.
//
//   chem_balloongen OUT.inc --data data/balloon.json --walls data/instruments.json
#include "lab/balloon_solve.hpp"

#include "chem/math.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace solve = lab::balloon::solve;

namespace {

std::string hex(double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, "%a", v);
	return buffer;
}

struct Node {
	solve::Shape shape{};
	double worst = 0.0, pressure = 0.0;
	int kind = 0; // 0 taut (solved), 1 limp (slack under its least taut volume), 2 past its most (its taut shape drawn out)
};

// the membrane's family on one mouth: from the rest sphere inflated on its own neck, its rim walked to the mouth at that
// volume, then down while it stays taut and up while it solves, each a step of the ladder's ratio; ascending by volume
std::vector<solve::Solved> family(const solve::Rubber &rubber, const solve::Rest &rest, double mouth, double from_ml, double ratio, double least_pa, double most_ml) {
	solve::Solved s = solve::rest_state(rest);
	for (double w = s.ml * ratio; w < from_ml * ratio; w *= ratio) {
		const solve::Solved t = solve::settle(rubber, rest, rest.neck, std::min(w, from_ml), s);
		if (!t.ok) {
			return {};
		}
		s = t;
	}
	constexpr int WALK = 20;
	for (int k = 1; k <= WALK && mouth != rest.neck; ++k) {
		const solve::Solved t = solve::settle(rubber, rest, rest.neck + (mouth - rest.neck) * k / WALK, s.ml, s);
		if (!t.ok) {
			return {};
		}
		s = t;
	}
	std::vector<solve::Solved> down{ s }, up;
	for (solve::Solved at = s;;) {
		const solve::Solved t = solve::settle(rubber, rest, mouth, at.ml / ratio, at);
		if (!t.ok || t.pressure < least_pa) {
			break;
		}
		down.push_back(at = t);
	}
	for (solve::Solved at = s; at.ml < most_ml;) {
		const solve::Solved t = solve::settle(rubber, rest, mouth, at.ml * ratio, at);
		if (!t.ok) {
			break;
		}
		up.push_back(at = t);
	}
	std::reverse(down.begin(), down.end());
	down.insert(down.end(), up.begin(), up.end());
	return down;
}

// (Stage 1430, GAME_SPEC §13 "A balloon bursts") the most any point of a solved membrane is stretched, as the law's first
// invariant I1 = l1^2 + l2^2 + 1 / (l1 l2)^2 (the law's own limit: 3 + Jm)
double most_i1(const solve::Solved &s) {
	double most = 3.0;
	for (size_t k = 0; k < s.l1.size(); ++k) {
		const double a = s.l1[k], b = s.l2[k];
		most = std::max(most, a * a + b * b + 1.0 / (a * a * b * b));
	}
	return most;
}

} // namespace

int main(int argc, char **argv) {
	std::string out_path, data_path, walls_path;
	for (int i = 1; i < argc; ++i) {
		const std::string a = argv[i];
		if (a == "--data" && i + 1 < argc) {
			data_path = argv[++i];
		} else if (a == "--walls" && i + 1 < argc) {
			walls_path = argv[++i];
		} else {
			out_path = a;
		}
	}
	std::ifstream in(data_path), walls(walls_path);
	if (out_path.empty() || !in || !walls) {
		std::fprintf(stderr, "chem_balloongen OUT.inc --data data/balloon.json --walls data/instruments.json\n");
		return 2;
	}
	const nlohmann::json j = nlohmann::json::parse(in);
	const nlohmann::json &law = j.at("rubber"), &rest_j = j.at("rest"), &walk = j.at("walk");
	const solve::Rubber rubber{ law.at("c1_pa").get<double>(), law.at("c2_pa").get<double>(), law.at("jm").get<double>() };
	const double latex = nlohmann::json::parse(walls).at("walls_g_cm3").at("latex").get<double>(), wall_g = rest_j.at("wall_g").get<double>();
	solve::Rest rest{ rest_j.at("radius_cm").get<double>(), rest_j.at("neck_cm").get<double>(), 0.0 };
	// its rest thickness: its rubber's mass over its rest area (the sphere less its opening's cap); the shape does not
	// depend on it (only on Jm and c2 / c1), its pressure does
	const double area = 2.0 * std::numbers::pi * rest.radius * rest.radius * (1.0 + std::sqrt(1.0 - rest.neck * rest.neck / (rest.radius * rest.radius)));
	rest.thickness = wall_g / latex / area;
	const std::vector<double> mouths = j.at("mouths_cm").get<std::vector<double>>();
	const nlohmann::json &ladder = j.at("volumes_ml");
	const double least = ladder.at("least").get<double>(), most = ladder.at("most").get<double>();
	const int count = ladder.at("count").get<int>();
	std::vector<double> volumes;
	for (int k = 0; k < count; ++k) {
		volumes.push_back(least * chem::portable::exp(chem::portable::log(most / least) * k / (count - 1)));
	}
	const double ratio = walk.at("ratio").get<double>(), from_ml = walk.at("from_ml").get<double>(), least_pa = walk.at("least_pa").get<double>();
	std::vector<std::vector<Node>> nodes(mouths.size());
	std::vector<double> rest_ml(mouths.size()), most_ml(mouths.size()), burst_ml(mouths.size()), reached_i1(mouths.size());
	for (size_t m = 0; m < mouths.size(); ++m) {
		const double mouth = mouths[m];
		const std::vector<solve::Solved> walked = family(rubber, rest, mouth, from_ml, ratio, least_pa, most * ratio);
		if (walked.empty()) {
			std::fprintf(stderr, "chem_balloongen: no membrane on the mouth of %g cm\n", mouth);
			return 1;
		}
		rest_ml[m] = walked.front().ml;
		most_ml[m] = walked.back().ml;
		// (Stage 1430) its burst: where its most stretched point reaches the law's own limit, I1 = 3 + Jm. Newton's stops short
		// of it (some 48 of 56.33: the law stiffens without end there), so the volume is the family's last BURST_FIT shapes'
		// straight line in I1 carried to the limit (their least squares)
		constexpr size_t BURST_FIT = 4;
		double n = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
		for (size_t k = walked.size() - std::min(BURST_FIT, walked.size()); k < walked.size(); ++k) {
			const double x = most_i1(walked[k]), y = walked[k].ml;
			n += 1.0;
			sx += x;
			sy += y;
			sxx += x * x;
			sxy += x * y;
		}
		const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
		reached_i1[m] = most_i1(walked.back());
		burst_ml[m] = (sy - slope * sx) / n + slope * (3.0 + rubber.jm);
		if (!(burst_ml[m] >= most_ml[m])) {
			std::fprintf(stderr, "chem_balloongen: no burst past the most on the mouth of %g cm\n", mouth);
			return 1;
		}
		for (const double v : volumes) {
			Node node;
			solve::Solved at;
			if (v < walked.front().ml) {
				// slack: the least taut shape drawn in to hold it (solve::limp's k found by halving)
				const solve::Solved &taut = walked.front();
				double lo = 0.0, hi = 1.0;
				for (int k = 0; k < 60; ++k) {
					const double mid = 0.5 * (lo + hi);
					(solve::limp(taut, mouth, mid).ml < v ? lo : hi) = mid;
				}
				at = solve::limp(taut, mouth, 0.5 * (lo + hi));
				node.kind = 1;
			} else if (v > walked.back().ml) {
				// past the law's reach (it bursts by then): its most taut shape drawn out to hold it
				at = walked.back();
				for (double &y : at.y) {
					y *= v / walked.back().ml;
				}
				at.height *= v / walked.back().ml;
				at.ml = v;
				node.kind = 2;
			} else {
				// solved at the volume itself, from the walked shape nearest under it
				size_t below = 0;
				for (size_t k = 0; k < walked.size(); ++k) {
					below = walked[k].ml <= v ? k : below;
				}
				at = solve::settle(rubber, rest, mouth, v, walked[below]);
				if (!at.ok) {
					std::fprintf(stderr, "chem_balloongen: no membrane of %g mL on the mouth of %g cm\n", v, mouth);
					return 1;
				}
				node.pressure = at.pressure;
			}
			node.shape = solve::fit(at, mouth, node.worst);
			nodes[m].push_back(node);
		}
	}
	std::ostringstream o;
	o << "// Made by chem_balloongen (Stage 1429, 1430) from data/balloon.json: do not edit.\n";
	o << "namespace lab::balloon::built {\n";
	o << "inline constexpr int MOUTHS = " << mouths.size() << ", VOLUMES = " << volumes.size() << ";\n";
	o << "inline constexpr double REST_CM = " << hex(rest.radius) << ", NECK_CM = " << hex(rest.neck) << ", LATEX_G_CM3 = " << hex(latex) << ", REST_AREA_CM2 = " << hex(area)
	  << ", CURVE_CM = " << hex(j.at("curve_mm").get<double>() / 10.0) << ";\n";
	o << "inline constexpr double FAIL_K = " << hex(j.at("film").at("fail_c").get<double>() + 273.15) << ";\n"; // (Stage 1430)
	const auto list = [&](const char *name, const std::vector<double> &v) {
		o << "inline constexpr double " << name << "[] = { ";
		for (const double x : v) {
			o << hex(x) << ", ";
		}
		o << "};\n";
	};
	list("MOUTH_CM", mouths);
	list("VOLUME_ML", volumes);
	list("REST_ML", rest_ml);
	list("MOST_ML", most_ml);
	list("BURST_ML", burst_ml); // (Stage 1430)
	list("REACHED_I1", reached_i1);
	o << "inline constexpr double SHAPES[" << mouths.size() << "][" << volumes.size() << "][" << solve::SHAPE_NUMBERS << "] = {\n";
	for (const std::vector<Node> &row : nodes) {
		o << "\t{\n";
		for (const Node &n : row) {
			o << "\t\t{ ";
			for (const double x : n.shape) {
				o << hex(x) << ", ";
			}
			o << "},\n";
		}
		o << "\t},\n";
	}
	o << "};\n";
	const auto grid = [&](const char *name, auto of) {
		o << "inline constexpr double " << name << "[" << mouths.size() << "][" << volumes.size() << "] = {\n";
		for (const std::vector<Node> &row : nodes) {
			o << "\t{ ";
			for (const Node &n : row) {
				o << hex(of(n)) << ", ";
			}
			o << "},\n";
		}
		o << "};\n";
	};
	grid("WORST_CM", [](const Node &n) { return n.worst; });
	grid("PRESSURE_PA", [](const Node &n) { return n.pressure; });
	grid("KIND", [](const Node &n) { return static_cast<double>(n.kind); });
	o << "} // namespace lab::balloon::built\n";
	std::ofstream file(out_path, std::ios::binary);
	file << o.str();
	return file ? 0 : 1;
}
