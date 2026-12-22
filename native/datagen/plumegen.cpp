// chem_plumegen: drops' plumes solved ahead of time (GAME_SPEC §13.4; Stage 716, lab/drop_plume.hpp), as chem_flamegen
// solves the flames.
//
//   chem_plumegen --one SEED [--cells N] [--ring M_S] [--gravity M_S2] [--radius M] [--depth M] [--box RADII]
//                 [--end S] [--frame S] [--grid X Z] --out FILE
//     one drop solved: its frames (float32, little-endian, [age][z][x][band]) in FILE, what they are in FILE.txt
#include "lab/drop_plume.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace dp = lab::drop_plume;

int main(int argc, char **argv) {
	dp::Drop d;
	dp::Options o;
	std::string out;
	bool one = false;
	for (int i = 1; i < argc; ++i) {
		const std::string a = argv[i];
		const auto next = [&]() -> double {
			if (i + 1 >= argc) {
				std::fprintf(stderr, "chem_plumegen: %s wants a value\n", a.c_str());
				std::exit(2);
			}
			return std::atof(argv[++i]);
		};
		if (a == "--one") {
			one = true;
			d.seed = static_cast<uint32_t>(next());
		} else if (a == "--cells") {
			o.cells_per_radius = static_cast<int>(next());
		} else if (a == "--ring") {
			d.ring_m_s = next();
		} else if (a == "--gravity") {
			d.reduced_gravity = next();
		} else if (a == "--radius") {
			d.radius_m = next();
		} else if (a == "--depth") {
			d.depth_m = next();
		} else if (a == "--box") {
			o.box_radii = next();
		} else if (a == "--end") {
			o.end_s = next();
		} else if (a == "--frame") {
			o.frame_s = next();
		} else if (a == "--grid") {
			o.grid_x = static_cast<int>(next());
			o.grid_z = static_cast<int>(next());
		} else if (a == "--out" && i + 1 < argc) {
			out = argv[++i];
		} else {
			std::fprintf(stderr, "chem_plumegen: what is %s?\n", a.c_str());
			return 2;
		}
	}
	if (!one || out.empty()) {
		std::fprintf(stderr, "usage: chem_plumegen --one SEED [--cells N] [--ring M_S] ... --out FILE\n");
		return 2;
	}
	const auto began = std::chrono::steady_clock::now();
	const dp::Frames f = dp::solve(d, o);
	const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
	std::FILE *bin = std::fopen(out.c_str(), "wb");
	if (bin == nullptr) {
		std::fprintf(stderr, "chem_plumegen: cannot write %s\n", out.c_str());
		return 1;
	}
	for (const auto &frame : f.frames) {
		std::fwrite(frame.data(), sizeof(float), frame.size(), bin);
	}
	std::fclose(bin);
	std::FILE *txt = std::fopen((out + ".txt").c_str(), "w");
	if (txt != nullptr) {
		std::fprintf(txt, "grid %d %d frames %zu half_width_m %.9g height_m %.9g frame_s %.9g held %.9g %.9g seconds %.1f\n", f.grid_x, f.grid_z, f.frames.size(), f.half_width_m,
								 f.height_m, f.frame_s, f.held.front(), f.held.back(), took);
		std::fclose(txt);
	}
	std::fprintf(stderr, "chem_plumegen: seed %u, %zu frames of %d x %d in %.0f s; its liquid %.6g -> %.6g m^3\n", d.seed, f.frames.size(), f.grid_x, f.grid_z, took, f.held.front(), f.held.back());
	return 0;
}
