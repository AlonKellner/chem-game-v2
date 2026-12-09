// chem_flamegen (Stage 313): every rung of every burner's ladder of flame fields (data/flame.json "field"), solved at
// build time (lab/flame_field.hpp, GAME_SPEC §12.5) and written out to the last bit for the lab to take as it is
// (flame_field.cpp's table()). The same source and flags as the lab's own (native/CMakeLists.txt) and the core's
// portable math, so the same numbers on every machine; the rungs solved side by side, each alone.
//
//   chem_flamegen OUT.inc
#include "lab/flame_field.hpp"
#include "lab/flame_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

std::string hex(double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, "%a", v);
	return buffer;
}

std::string hexf(float v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, "%af", static_cast<double>(v));
	return buffer;
}

} // namespace

int main(int argc, char **argv) {
	if (argc != 2) {
		std::fprintf(stderr, "usage: chem_flamegen OUT.inc\n");
		return 2;
	}
	namespace ff = lab::flame_field;
	const nlohmann::json field = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field");
	struct Job {
		std::string kind;
		double param;
		double share = 0.0; // (Stage 320) its floor's share of its free rung's box's height (0: free)
		ff::Rung rung;
	};
	const auto run = [](std::vector<Job> &jobs, const std::vector<Job> *free) {
		std::vector<std::thread> threads;
		for (Job &j : jobs) {
			// (Stage 320) a floor rung's floor its share of its free rung's height
			double floor_m = 0.0;
			for (size_t n = 0; free != nullptr && n < free->size(); ++n) {
				if ((*free)[n].kind == j.kind && (*free)[n].param == j.param) {
					floor_m = j.share * (*free)[n].rung.height_m;
				}
			}
			threads.emplace_back([&j, floor_m] {
				j.rung = ff::solve(j.kind == "bunsen" ? ff::bunsen(j.param) : ff::spirit(j.param), j.param, floor_m);
				j.rung.floor = j.share;
			});
		}
		for (std::thread &t : threads) {
			t.join();
		}
	};
	std::vector<Job> jobs, floors;
	for (const char *name : { "bunsen", "spirit" }) {
		for (const auto &p : field.at(name).at("ladder")) {
			jobs.push_back(Job{ name, p.get<double>(), 0.0, {} });
		}
	}
	run(jobs, nullptr);
	for (const char *name : { "bunsen", "spirit" }) {
		if (!field.at(name).contains("floors")) {
			continue;
		}
		for (const auto &share : field.at(name).at("floors")) {
			for (const auto &p : field.at(name).at("ladder")) {
				floors.push_back(Job{ name, p.get<double>(), share.get<double>(), {} });
			}
		}
	}
	run(floors, &jobs);
	std::ostringstream o;
	o << "// Made by chem_flamegen (native/datagen/flamegen.cpp) from data/flame.json: do not edit.\n";
	o << "static void built_kinds(std::vector<Kind> &kinds) {\n";
	const auto write = [&o](const Job &j, const char *list) {
		const ff::Rung &r = j.rung;
		o << "\t{\n\t\tRung r;\n";
		o << "\t\tr.param = " << hex(r.param) << ";\n";
		o << "\t\tr.half_width_m = " << hex(r.half_width_m) << ";\n";
		o << "\t\tr.height_m = " << hex(r.height_m) << ";\n";
		o << "\t\tr.flicker_hz = " << hex(r.flicker_hz) << ";\n";
		o << "\t\tr.stoichiometric_m = " << hex(r.stoichiometric_m) << ";\n";
		o << "\t\tr.steps = " << hex(r.steps) << ";\n";
		if (r.floor > 0.0) {
			o << "\t\tr.floor = " << hex(r.floor) << ";\n";
		}
		o << "\t\tr.mean = {";
		for (size_t i = 0; i < r.mean.size(); ++i) {
			o << (i % 8 == 0 ? "\n\t\t\t" : " ") << hexf(r.mean[i]) << ",";
		}
		o << "\n\t\t};\n";
		bool still = true;
		for (const auto &g : r.wave) {
			still = still && std::all_of(g.begin(), g.end(), [](float v) { return v == 0.0f; });
		}
		for (int w = 0; w < ff::WAVES && !still; ++w) {
			// (Stage 314) its cycle's harmonics (none where it stands still)
			o << "\t\tr.wave[" << w << "] = {";
			for (size_t i = 0; i < r.wave[static_cast<size_t>(w)].size(); ++i) {
				o << (i % 8 == 0 ? "\n\t\t\t" : " ") << hexf(r.wave[static_cast<size_t>(w)][i]) << ",";
			}
			o << "\n\t\t};\n";
		}
		if (!r.captured.empty()) {
			o << "\t\tr.captured = {"; // (Stage 314: what its first harmonics hold, for the tests)
			for (const double c : r.captured) {
				o << " " << hex(c) << ",";
			}
			o << " };\n";
		}
		o << "\t\tkinds.back()." << list << ".push_back(r);\n\t}\n";
		std::string held;
		for (size_t n = 0; n < r.captured.size(); ++n) {
			char b[16];
			std::snprintf(b, sizeof b, "%s%.3f", n == 0 ? "" : " ", r.captured[n]);
			held += b;
		}
		std::fprintf(stderr, "chem_flamegen: %s %.2f%s: %.1f x %.1f mm, %.1f Hz, stoichiometric %.1f mm, %.0f steps; its first harmonics hold %s\n", j.kind.c_str(), j.param,
				r.floor > 0.0 ? (" floor " + std::to_string(r.floor).substr(0, 4)).c_str() : "", 2e3 * r.half_width_m, 1e3 * r.height_m, r.flicker_hz, 1e3 * r.stoichiometric_m, r.steps,
				held.empty() ? "(steady)" : held.c_str());
	};
	for (const char *name : { "bunsen", "spirit" }) {
		o << "\tkinds.push_back(Kind{ \"" << name << "\", {}, {}, {} });\n";
		for (const Job &j : jobs) {
			if (j.kind == name) {
				write(j, "rungs");
			}
		}
		double share = -1.0;
		for (const Job &j : floors) {
			if (j.kind != name) {
				continue;
			}
			if (j.share != share) {
				// (Stage 320) its next floor's list
				share = j.share;
				o << "\tkinds.back().floor_shares.push_back(" << hex(share) << ");\n\tkinds.back().floors.emplace_back();\n";
			}
			write(j, "floors.back()");
		}
	}
	o << "}\n";
	if (const char *preview = std::getenv("FLAMEGEN_PREVIEW")) {
		// a picture of every rung at its size (3 px a mm), a row a list (each kind's free rungs, then each floor's), each
		// channel against its kind's brightest: for a look
		const int k = 3, W = 2600;
		std::vector<std::vector<const Job *>> rows;
		for (const char *name : { "bunsen", "spirit" }) {
			rows.emplace_back();
			for (const Job &j : jobs) {
				if (j.kind == name) {
					rows.back().push_back(&j);
				}
			}
			double share = -1.0;
			for (const Job &j : floors) {
				if (j.kind == name) {
					if (j.share != share) {
						share = j.share;
						rows.emplace_back();
					}
					rows.back().push_back(&j);
				}
			}
		}
		std::vector<int> bases;
		int H = 0;
		for (const auto &row : rows) {
			double high = 0.0;
			for (const Job *j : row) {
				high = std::max(high, j->rung.height_m);
			}
			H += static_cast<int>(high * 1e3 * k) + 12;
			bases.push_back(H - 6);
		}
		std::vector<unsigned char> img(static_cast<size_t>(W * H * 3), 0);
		for (size_t n = 0; n < rows.size(); ++n) {
			const std::string name = rows[n].front()->kind;
			double most[ff::CHANNELS] = { 0, 0, 0, 0 };
			for (const auto &list : { &jobs, &floors }) {
				for (const Job &j : *list) {
					for (int c = 0; c < ff::CHANNELS && j.kind == name; ++c) {
						for (int z = 0; z < ff::GRID_Z; ++z) {
							for (int x = 0; x < ff::GRID_X; ++x) {
								most[c] = std::max(most[c], static_cast<double>(j.rung.at(x, z, c)));
							}
						}
					}
				}
			}
			int left = 0;
			const int base = bases[n];
			for (const Job *j : rows[n]) {
				ff::Field f;
				f.half_width_m = j->rung.half_width_m;
				f.height_m = j->rung.height_m;
				f.grid = j->rung.mean;
				const int hw = static_cast<int>(f.half_width_m * 1e3 * k), hh = static_cast<int>(f.height_m * 1e3 * k);
				for (int py = 0; py < hh; ++py) {
					for (int px = -hw; px < hw; ++px) {
						const double across = (px + 0.5) / hw, up = (py + 0.5) / hh;
						const double in = f.read(ff::INNER, across, up) / std::max(most[0], 1e-30) * 1.5, m = f.read(ff::MANTLE, across, up) / std::max(most[1], 1e-30) * 1.5,
									 so = f.read(ff::SOOT, across, up) / std::max(most[2], 1e-30) * 2.0;
						const double rgb[3] = { 0.3 * in + 0.3 * m + 1.0 * so, 0.9 * in + 0.35 * m + 0.6 * so, 1.0 * in + 1.0 * m + 0.15 * so };
						const int X = left + hw + px, Y = base - py;
						if (X < 0 || X >= W || Y < 0) {
							continue;
						}
						for (int c = 0; c < 3; ++c) {
							img[static_cast<size_t>((Y * W + X) * 3 + c)] = static_cast<unsigned char>(255.0 * (1.0 - std::exp(-rgb[c])));
						}
					}
				}
				if (j->share > 0.0) {
					for (int px = -hw; px < hw && left + hw + px < W; ++px) {
						// (its floor: a grey line)
						for (int c = 0; c < 3; ++c) {
							img[static_cast<size_t>(((base - hh) * W + left + hw + px) * 3 + c)] = 120;
						}
					}
				}
				left += 2 * hw + 12;
			}
		}
		std::FILE *picture = std::fopen(preview, "wb");
		std::fprintf(picture, "P6 %d %d 255\n", W, H);
		std::fwrite(img.data(), 1, img.size(), picture);
		std::fclose(picture);
	}
	std::ofstream f(argv[1], std::ios::binary);
	f << o.str();
	return f ? 0 : 1;
}
