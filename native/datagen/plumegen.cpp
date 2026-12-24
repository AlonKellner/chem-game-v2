// chem_plumegen: drops' plumes solved ahead of time (GAME_SPEC §13.4; Stage 716, lab/drop_plume.hpp), as chem_flamegen
// solves the flames (Stages 313, 481, 505).
//
//   chem_plumegen OUT.inc --data FILE --cache DIR --root DIR [--mode on|off|check]
//     every run of data/drop_plume.json, from the cache where it is there (its key what it is made of: the solver's and
//     the packing's source text, the data's solve and the run's own numbers), the rest solved and kept; written out
//     packed for the lab (lab/drop_plume_built.inc). --mode (or CHEM_GEN_CACHE): on (the default), off (each solved,
//     nothing kept), check (each solved and held to the cache's, the weekly uncached run's)
//   chem_plumegen --missing [...]   the runs the cache lacks, a line each
//   chem_plumegen --held [...]      the cache's files of this tree's runs, a line each
//   chem_plumegen --run ID [...]    that run alone solved into the cache (a runner's shard); no OUT
//   chem_plumegen --one [--cells N] [--ring M_S] [--gravity M_S2] [--radius M] [--depth M] [--box RADII]
//                 [--end S] [--frame S] [--grid X Z] [--threads N] --out FILE
//     one drop solved: its frames (float32, little-endian, [age][z][x][band]) in FILE, what they are in FILE.txt
#include "lab/drop_plume.hpp"
#include "lab/sha256.hpp"
#include "chem/math.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace dp = lab::drop_plume;
namespace fs = std::filesystem;

namespace {

// what a run is made of, from the repository's root (their text in each run's key)
const char *const SOURCES[] = { "native/game/src/drop_plume_solve.cpp", "native/game/src/drop_plume_pack.cpp", "native/game/include/lab/drop_plume.hpp",
	                              "native/core/src/math.cpp", "native/core/include/chem/math.hpp" };

std::string text_of(const fs::path &p, bool &ok) {
	std::ifstream in(p, std::ios::binary);
	if (!in) {
		ok = false;
		return {};
	}
	std::ostringstream s;
	s << in.rdbuf();
	return s.str();
}

struct Job {
	std::string id, key;
	double reynolds = 0.0, ring = 0.0, floor = 0.0;
	std::vector<uint8_t> bytes;
};

struct Table {
	nlohmann::json solve;
	double ring_of_landing = 0.0;
	std::vector<Job> jobs;
};

std::string id_of(double reynolds, double ring, double floor) {
	char b[96];
	std::snprintf(b, sizeof b, "re%g-ring%g-floor%g", reynolds, ring, floor);
	return b;
}

bool table_of(const std::string &data, const fs::path &root, Table &t) {
	bool ok = true;
	const nlohmann::json j = nlohmann::json::parse(text_of(data, ok), nullptr, false);
	if (!ok || j.is_discarded()) {
		std::fprintf(stderr, "chem_plumegen: cannot read %s\n", data.c_str());
		return false;
	}
	t.solve = j.at("solve");
	t.ring_of_landing = j.at("ring_of_landing").get<double>();
	std::string sources;
	for (const char *s : SOURCES) {
		const std::string x = text_of(root / s, ok);
		if (!ok) {
			std::fprintf(stderr, "chem_plumegen: cannot read %s under %s\n", s, root.string().c_str());
			return false;
		}
		sources += std::string(s) + " " + std::to_string(x.size()) + "\n" + x;
	}
	for (double re : j.at("reynolds")) {
		for (double ring : j.at("ring")) {
			for (double floor : j.at("floor_radii")) {
				Job job;
				job.reynolds = re;
				job.ring = ring;
				job.floor = floor;
				job.id = id_of(re, ring, floor);
				lab::Sha256 h;
				h.update(sources.data(), sources.size());
				const std::string what = t.solve.dump() + " " + job.id;
				h.update(what.data(), what.size());
				h.update_double(re);
				h.update_double(ring);
				h.update_double(floor);
				job.key = h.hex();
				t.jobs.push_back(std::move(job));
			}
		}
	}
	return true;
}

// a run solved: its drop (radius a, water's nu) at its buoyant Reynolds number, its ring's start and its floor
std::vector<uint8_t> solved(const nlohmann::json &s, const Job &job, int threads) {
	const double a = s.at("radius_m").get<double>(), nu = s.at("viscosity_m2_s").get<double>();
	dp::Drop d;
	d.radius_m = a;
	d.viscosity = nu;
	d.diffusivity = s.at("diffusivity_m2_s").get<double>();
	// (Stage 1146) under nought: g' under nought, the drop lighter; its speed and time by |g'|
	d.reduced_gravity = std::copysign((job.reynolds * nu / a) * (job.reynolds * nu / a) / a, job.reynolds);
	const double speed = std::sqrt(std::fabs(d.reduced_gravity) * a), unit = a / speed;
	d.ring_m_s = job.ring * speed;
	d.depth_m = job.floor * a;
	dp::Options o;
	o.cells_per_radius = s.at("cells_per_radius").get<int>();
	o.box_radii = s.at("box_radii").get<double>();
	o.most_radii = job.floor;
	o.threads = threads;
	o.grid_x = s.at("across").get<int>();
	o.grid_z = static_cast<int>(std::lround(o.grid_x * job.floor / o.box_radii));
	const int ages = s.at("ages").get<int>();
	const double first = s.at("first_age").get<double>(), last = s.at("last_age").get<double>();
	o.ages_s.push_back(0.0);
	for (int k = 0; k + 1 < ages; ++k) {
		o.ages_s.push_back(unit * first * chem::portable::pow(last / first, ages > 2 ? k / (ages - 2.0) : 0.0));
	}
	const auto began = std::chrono::steady_clock::now();
	const dp::Frames f = dp::solve(d, o);
	const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
	const std::vector<uint8_t> bytes = dp::pack(dp::run_of(f, a, unit, job.reynolds, job.ring, job.floor));
	std::fprintf(stderr, "chem_plumegen: %s solved in %.0f s (%d x %d, %zu ages to %.1f s); its liquid %.6g -> %.6g m^3; %zu bytes packed\n", job.id.c_str(), took, o.grid_x, o.grid_z,
	             o.ages_s.size(), o.ages_s.back(), f.held.front(), f.held.back(), bytes.size());
	return bytes;
}

bool read_bytes(const fs::path &p, std::vector<uint8_t> &out) {
	std::ifstream in(p, std::ios::binary);
	if (!in) {
		return false;
	}
	out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	dp::Run r;
	return dp::unpack(out.data(), out.size(), r);
}

bool keep(const fs::path &cache, const Job &job) {
	std::error_code e;
	fs::create_directories(cache, e);
	const fs::path to = cache / (job.key + ".rung"), part = cache / (job.key + ".rung." + std::to_string(std::rand()) + ".part");
	{
		std::ofstream o(part, std::ios::binary);
		o.write(reinterpret_cast<const char *>(job.bytes.data()), static_cast<std::streamsize>(job.bytes.size()));
		if (!o) {
			return false;
		}
	}
	fs::rename(part, to, e);
	return !e;
}

const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64(const std::vector<uint8_t> &b) {
	std::string s;
	s.reserve((b.size() + 2) / 3 * 4);
	for (size_t i = 0; i < b.size(); i += 3) {
		const uint32_t v = (static_cast<uint32_t>(b[i]) << 16) | (i + 1 < b.size() ? static_cast<uint32_t>(b[i + 1]) << 8 : 0u) | (i + 2 < b.size() ? b[i + 2] : 0u);
		s += B64[(v >> 18) & 63];
		s += B64[(v >> 12) & 63];
		s += i + 1 < b.size() ? B64[(v >> 6) & 63] : '=';
		s += i + 2 < b.size() ? B64[v & 63] : '=';
	}
	return s;
}

bool write_inc(const std::string &out, const Table &t) {
	std::ostringstream o;
	o << "// Made by chem_plumegen from data/drop_plume.json (Stage 716): every run of a drop's plume, packed\n"
	     "// (lab/drop_plume.hpp's pack), base64 in pieces; lab/drop_plume_table.cpp reads it. Do not edit.\n";
	size_t total = 0;
	for (size_t i = 0; i < t.jobs.size(); ++i) {
		const std::string s = base64(t.jobs[i].bytes);
		total += t.jobs[i].bytes.size();
		o << "static const char *const RUN_" << i << "[] = {\n";
		for (size_t p = 0; p < s.size(); p += 16000) {
			o << "\t\"" << s.substr(p, 16000) << "\",\n";
		}
		o << "\tnullptr };\n";
	}
	char ring[64];
	std::snprintf(ring, sizeof ring, "%a", t.ring_of_landing);
	o << "static const double RING_OF_LANDING = " << ring << ";\n";
	o << "static const char *const *const RUNS[] = { ";
	for (size_t i = 0; i < t.jobs.size(); ++i) {
		o << "RUN_" << i << ", ";
	}
	o << "nullptr };\n";
	const std::string text = o.str();
	std::ifstream was(out, std::ios::binary);
	std::ostringstream old;
	old << was.rdbuf();
	if (was && old.str() == text) {
		return true; // (as it was: nothing built again)
	}
	std::ofstream f(out, std::ios::binary);
	f << text;
	std::fprintf(stderr, "chem_plumegen: %zu runs, %zu bytes packed, into %s\n", t.jobs.size(), total, out.c_str());
	return static_cast<bool>(f);
}

int one_drop(int argc, char **argv) {
	dp::Drop d;
	dp::Options o;
	std::string out;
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
		} else if (a == "--threads") {
			o.threads = static_cast<int>(next());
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
	if (out.empty()) {
		std::fprintf(stderr, "usage: chem_plumegen --one [--cells N] [--ring M_S] ... --out FILE\n");
		return 2;
	}
	o.most_radii = 1e9;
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
	std::fprintf(stderr, "chem_plumegen: %zu frames of %d x %d in %.0f s; its liquid %.6g -> %.6g m^3\n", f.frames.size(), f.grid_x, f.grid_z, took, f.held.front(), f.held.back());
	return 0;
}

} // namespace

int main(int argc, char **argv) {
	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == "--one") {
			return one_drop(argc, argv);
		}
	}
	std::string out, data, mode = "on", only, what;
	fs::path cache, root = ".";
	int threads = 0;
	if (const char *m = std::getenv("CHEM_GEN_CACHE")) {
		mode = std::string(m) == "0" ? "off" : std::string(m) == "1" ? "on" : m;
	}
	for (int i = 1; i < argc; ++i) {
		const std::string a = argv[i];
		const bool more = i + 1 < argc;
		if (a == "--data" && more) {
			data = argv[++i];
		} else if (a == "--cache" && more) {
			cache = argv[++i];
		} else if (a == "--root" && more) {
			root = argv[++i];
		} else if (a == "--mode" && more) {
			mode = argv[++i];
		} else if (a == "--run" && more) {
			only = argv[++i];
		} else if (a == "--threads" && more) {
			threads = std::atoi(argv[++i]);
		} else if (a == "--missing" || a == "--held") {
			what = a;
		} else if (a.rfind("--", 0) != 0 && out.empty()) {
			out = a;
		} else {
			std::fprintf(stderr, "chem_plumegen: what is %s?\n", a.c_str());
			return 2;
		}
	}
	if (data.empty() || (out.empty() && what.empty() && only.empty()) || (mode != "on" && mode != "off" && mode != "check")) {
		std::fprintf(stderr, "usage: chem_plumegen OUT.inc --data FILE --cache DIR --root DIR [--mode on|off|check] (or --missing, --held, --run ID)\n");
		return 2;
	}
	Table t;
	if (!table_of(data, root, t)) {
		return 1;
	}
	if (!what.empty()) {
		for (const Job &j : t.jobs) {
			const fs::path p = cache / (j.key + ".rung");
			std::vector<uint8_t> b;
			const bool held = !cache.empty() && read_bytes(p, b);
			if (what == "--missing" && !held) {
				std::printf("%s\n", j.id.c_str());
			} else if (what == "--held" && held) {
				std::printf("%s\n", p.string().c_str());
			}
		}
		return 0;
	}
	int bad = 0;
	bool found = only.empty();
	for (Job &j : t.jobs) {
		if (!only.empty() && j.id != only) {
			continue;
		}
		found = true;
		const fs::path p = cache / (j.key + ".rung");
		std::vector<uint8_t> kept;
		const bool held = !cache.empty() && read_bytes(p, kept);
		if (held && mode == "on") {
			j.bytes = std::move(kept);
			continue;
		}
		j.bytes = solved(t.solve, j, threads);
		if (mode == "check" && held && kept != j.bytes) {
			std::fprintf(stderr, "chem_plumegen: %s is not the cache's (%s): its key misses an input, or a platform solves otherwise\n", j.id.c_str(), j.key.c_str());
			++bad;
		}
		if (mode != "off" && !cache.empty() && !held && !keep(cache, j)) {
			std::fprintf(stderr, "chem_plumegen: cannot keep %s in %s\n", j.id.c_str(), cache.string().c_str());
		}
	}
	if (!found) {
		std::fprintf(stderr, "chem_plumegen: no run %s\n", only.c_str());
		return 2;
	}
	if (bad > 0) {
		return 1;
	}
	return out.empty() ? 0 : (write_inc(out, t) ? 0 : 1);
}
