// chem_flamegen (Stage 313): every rung of every burner's ladder of flame fields (data/flame.json "field"), solved at
// build time (lab/flame_solve.hpp, GAME_SPEC §12.5) and written out to the last bit for the lab to take as it is
// (flame_field.cpp's table()). The same source and flags as the lab's own (native/CMakeLists.txt) and the core's
// portable math, so the same numbers on every machine; the rungs solved side by side, each alone.
//
// (Stage 481, docs/TDD_481_FLAME_SOLVE_KEYS.md) Each rung is kept in a cache by what it is made of: the solver (Stage
// 635: its revision, flame_field::SOLVER_REVISION, in place of its source text), every value of data/flame.json the
// solver read (flame_field::data_of's `read`), its burner, its parameter and its floor. No system, compiler or object: the same inputs solve to the same bits on every
// machine (Stage 257), so a rung solved on a runner serves this Mac. Only a rung the cache lacks is solved.
//
//   chem_flamegen OUT.inc [--data FILE] [--cache DIR] [--mode on|off|check] [--keep N] [--root DIR]
//   chem_flamegen --missing [...]          the columns (KIND:PARAM: a free rung and its floors) the cache lacks, a line each
//   chem_flamegen --held [...]             (Stage 505) the rungs the cache holds of this source's and data's, a file a line
//   chem_flamegen --column KIND:PARAM [...] that column alone solved into the cache (a runner's shard); no OUT
//   chem_flamegen --self-test              the cache's rules, on a small ladder of its own
//
// --mode (or the environment's CHEM_GEN_CACHE): on (the default; "1"), off ("0": every rung solved, nothing kept),
// check (every rung solved; one the cache holds must be the same bytes, or it stops: the weekly uncached gate).
#include "lab/flame_solve.hpp"
#include "lab/flame_sides.hpp"
#include "lab/flame_data.hpp"
#include "lab/sha256.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

namespace ff = lab::flame_field;
namespace fs = std::filesystem;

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

std::string read_file(const fs::path &path, bool &ok) {
	std::ifstream in(path, std::ios::binary);
	std::ostringstream text;
	text << in.rdbuf();
	ok = static_cast<bool>(in) || in.eof();
	return text.str();
}

// ---- what a rung is made of

std::string rung_key(const std::string &sources, const ff::Read &read, const std::string &kind, double param, double floor_m, const double *gas, double most_high, const ff::Body *body = nullptr) {
	lab::Sha256 h;
	const std::string tag = "chem_flamegen rung 1\n";
	h.update(tag.data(), tag.size());
	h.update(sources.data(), sources.size());
	h.update_u64(read.size());
	for (const auto &[pointer, text] : read) {
		h.update_u64(pointer.size());
		h.update(pointer.data(), pointer.size());
		h.update_u64(text.size());
		h.update(text.data(), text.size());
	}
	h.update_u64(kind.size());
	h.update(kind.data(), kind.size());
	h.update_double(param);
	h.update_double(floor_m);
	if (gas != nullptr) { // (Stage 523) a side's rung: its gas apart from its air, its parameter
		h.update_double(*gas);
		if (most_high > 0.0) {
			h.update_double(most_high);
		}
	}
	if (body != nullptr) { // (Stage 648) what stands over it on the bench: its width, its gauze, its domain
		h.update_double(body->half_m);
		for (const double g : { body->gauze.mesh_m, body->gauze.wire_m, body->gauze.a, body->gauze.p, body->gauze.b }) {
			h.update_double(g);
		}
		h.update_double(body->top_m);
		h.update_double(body->side);
		h.update_double(body->over);
		// (inbox question 116) its shape as drawn, and its columns seen to it (the near half of a line of sight that meets it;
		// its hot gas seen through it, its box no higher than its light)
		const std::string seen = "seen to it, its hot gas through it, its cone's box to its bottom";
		h.update(seen.data(), seen.size());
		h.update_double(body->rim_m);
		h.update_double(body->tall_m);
	}
	return h.hex();
}

// ---- a rung as the cache keeps it: its numbers to their last bit (little-endian, as every platform built is)

constexpr char RUNG_MAGIC[8] = { 'F', 'L', 'R', 'U', 'N', 'G', '3', '\n' };

std::string rung_bytes(const ff::Rung &r) {
	std::string b(RUNG_MAGIC, sizeof RUNG_MAGIC);
	const auto put = [&b](const void *p, size_t n) { b.append(static_cast<const char *>(p), n); };
	const double head[11] = { r.param, r.half_width_m, r.height_m, r.flicker_hz, r.stoichiometric_m, r.steps, r.floor, r.soot_ppm, r.soot_ppm_cm2, r.soot_from_m, r.soot_k };
	put(head, sizeof head);
	put(r.mean.data(), sizeof(float) * r.mean.size());
	for (const auto &g : r.wave) {
		put(g.data(), sizeof(float) * g.size());
	}
	put(r.soot_under.data(), sizeof(float) * r.soot_under.size()); // (Stage 538)
	const uint64_t n = r.captured.size();
	put(&n, sizeof n);
	put(r.captured.data(), sizeof(double) * r.captured.size());
	return b;
}

bool rung_of(const std::string &b, ff::Rung &r) {
	size_t at = 0;
	const auto take = [&b, &at](void *p, size_t n) {
		if (at + n > b.size()) {
			return false;
		}
		std::memcpy(p, b.data() + at, n);
		at += n;
		return true;
	};
	char magic[sizeof RUNG_MAGIC];
	double head[11];
	if (!take(magic, sizeof magic) || std::memcmp(magic, RUNG_MAGIC, sizeof magic) != 0 || !take(head, sizeof head)) {
		return false;
	}
	r.param = head[0], r.half_width_m = head[1], r.height_m = head[2], r.flicker_hz = head[3], r.stoichiometric_m = head[4], r.steps = head[5], r.floor = head[6];
	r.soot_ppm = head[7], r.soot_ppm_cm2 = head[8], r.soot_from_m = head[9], r.soot_k = head[10];
	if (!take(r.mean.data(), sizeof(float) * r.mean.size())) {
		return false;
	}
	for (auto &g : r.wave) {
		if (!take(g.data(), sizeof(float) * g.size())) {
			return false;
		}
	}
	if (!take(r.soot_under.data(), sizeof(float) * r.soot_under.size())) {
		return false;
	}
	uint64_t n = 0;
	if (!take(&n, sizeof n) || n > 64) {
		return false;
	}
	r.captured.assign(static_cast<size_t>(n), 0.0);
	return take(r.captured.data(), sizeof(double) * r.captured.size()) && at == b.size();
}

// written beside, then renamed: a reader never meets half an entry
bool write_atomic(const fs::path &path, const std::string &bytes) {
	static std::mt19937_64 tags(static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
	const fs::path part = path.string() + "." + std::to_string(tags()) + ".part";
	{
		std::ofstream out(part, std::ios::binary);
		out << bytes;
		if (!out) {
			return false;
		}
	}
	std::error_code e;
	fs::rename(part, path, e);
	if (e) {
		fs::remove(part, e);
		return false;
	}
	return true;
}

// ---- a run

struct Job {
	std::string kind;
	double param = 0.0;
	int over = ff::FREE; // (Stage 648) what stands over it on the bench (ff::Over; FREE: nothing)
	ff::Body body; // (its gap 0: free)
	bool same = false; // (Stage 648) its free flame short of the bench's gap: its free rung itself, not solved
	std::string key;
	bool cached = false;
	ff::Rung rung;
	double seconds = 0.0; // (Stage 488) its solve's wall time
	ff::Stream stream;
	double bore_m = 0.0; // (Stage 488) a check's jet: its bore (its param its flow, mg/s)
	std::string soot; // (Stage 535) a soot check's burner, air and damping, as its key holds them (its param its gas, ml/s)
	bool side = false; // (Stage 523) a Bunsen's side's: its gas's opening apart from its air's (its param)
	double gas = 0.0, most_high = 0.0; // (its box's most height, bore radii; 0: the field's)
	std::string base; // (Stage 565) its burner's line: "bunsen", "spirit", or another make's gas burner ("cartridge")
};

struct Options {
	std::string out; // the .inc (none: --column, --missing)
	std::string data_text; // data/flame.json's text
	fs::path cache; // none: no cache
	std::string mode = "on";
	size_t keep = 600; // entries kept, the newest
	fs::path root = "."; // (the repository's; read by nothing since Stage 635, kept for its callers)
	std::string revision = ff::SOLVER_REVISION; // (Stage 635) the solver, in each key
	std::string column; // KIND:PARAM
	bool missing = false;
	bool held = false; // (Stage 505) with `missing`: the rungs held said in place of the columns missing
	bool quiet = false;
};

struct Report {
	int solved = 0, cached = 0;
	std::string inc;
	std::vector<std::string> missing; // KIND:PARAM
	std::vector<std::string> held; // (Stage 505) the cache's entries of these rungs, by name
	std::string why; // a failure
};

std::string column_of(const std::string &kind, double param) { return kind + ":" + hex(param); }
// (Stage 488) a check's jet its bore's column too: jet<bore, m>:<flow, mg/s>
std::string column_of(const std::string &kind, double param, double bore_m) { return kind == "jet" ? "jet" + hex(bore_m) + ":" + hex(param) : column_of(kind, param); }

void write_preview(const char *preview, const std::vector<Job> &jobs, const std::vector<Job> &floors) {
	{
		// a picture of every rung at its size (3 px a mm), a row a list (each kind's free rungs, then each floor's), each
		// channel against its kind's brightest: for a look
		const int k = 3, W = 2600;
		std::vector<std::vector<const Job *>> rows;
		std::vector<std::string> names;
		for (const Job &j : jobs) {
			if (names.empty() || names.back() != j.kind) {
				names.push_back(j.kind);
			}
		}
		for (const std::string &name : names) {
			rows.emplace_back();
			for (const Job &j : jobs) {
				if (j.kind == name) {
					rows.back().push_back(&j);
				}
			}
			int over = ff::FREE;
			for (const Job &j : floors) {
				if (j.kind == name) {
					if (j.over != over) {
						over = j.over;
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
				const ff::Rung &f = j->rung;
				const auto read = [&f](int c, double across, double up) { return ff::read_grid(f.mean, c, across, up); };
				const int hw = static_cast<int>(f.half_width_m * 1e3 * k), hh = static_cast<int>(f.height_m * 1e3 * k);
				for (int py = 0; py < hh; ++py) {
					for (int px = -hw; px < hw; ++px) {
						const double across = (px + 0.5) / hw, up = (py + 0.5) / hh;
						const double in = read(ff::INNER, across, up) / std::max(most[0], 1e-30) * 1.5, m = read(ff::MANTLE, across, up) / std::max(most[1], 1e-30) * 1.5,
									 so = read(ff::SOOT, across, up) / std::max(most[2], 1e-30) * 2.0;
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
				if (j->over != ff::FREE && !j->same) {
					// (its body's bottom: a grey line, as wide as it)
					const int gy = base - static_cast<int>(j->body.gap_m * 1e3 * k), bw = std::min(hw, static_cast<int>(j->body.half_m * 1e3 * k));
					for (int px = -bw; px < bw && left + hw + px < W && gy >= 0; ++px) {
						for (int c = 0; c < 3; ++c) {
							img[static_cast<size_t>((gy * W + left + hw + px) * 3 + c)] = 120;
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
}

// what was solved, a line a rung: its box, its puffing, its height on its axis against Roper's laminar height (Roper
// 1977: 1330 Q (T_room / T_stream) / ln(1 + 1/S), S the moles of air a mole of the stream needs), its steps and its
// time; (Stage 488) its stream too, for a study
void say(const Job &j, const ff::Data &d, const std::vector<ff::SpiritMake> &spirits) {
	const ff::Rung &r = j.rung;
	const ff::Stream &s = j.stream;
	std::string held;
	for (size_t n = 0; n < r.captured.size(); ++n) {
		char b[16];
		std::snprintf(b, sizeof b, "%s%.3f", n == 0 ? "" : " ", r.captured[n]);
		held += b;
	}
	const ff::Data::Burner *own = d.burner(j.base);
	const ff::SpiritMake *lamp = ff::spirit_make(spirits, j.base); // (Stage 587)
	const ff::Fuel &f = j.kind == "spirit" ? d.ethanol : lamp != nullptr ? lamp->fuel : own != nullptr ? own->fuel : d.methane;
	const double air_per_fuel = s.oxygen_per_fuel * f.molar_mass / 31.998 / 0.2095; // (mol of air a mol of fuel needs)
	const double fuel_mol = s.fuel / f.molar_mass, all_mol = 1.0 / s.molar_mass;
	const double need = fuel_mol / all_mol * air_per_fuel - (all_mol - fuel_mol) / all_mol;
	const double q = s.speed_m_s * 3.14159265358979323846 * s.bore_radius_m * s.bore_radius_m;
	const double roper = need > 0.0 && s.flame_speed_m_s == 0.0 ? 1330.0 * q * (d.air_k / s.kelvin) / std::log(1.0 + 1.0 / need) : 0.0;
	std::fprintf(stderr, "chem_flamegen: %s%s %.2f%s: %.1f x %.1f mm, %.1f Hz, stoichiometric %.1f mm (Roper's %.1f), %.0f steps in %.1f s; its first harmonics hold %s\n", j.kind.c_str(),
			j.kind == "jet" ? (" " + std::to_string(j.bore_m * 1e3).substr(0, 4) + " mm, mg/s").c_str() : "", j.param,
			r.floor > 0.0 ? (std::string(j.over == ff::CRUCIBLE ? " crucible" : " gauze") + " at " + std::to_string(1e3 * r.floor).substr(0, 4) + " mm").c_str() : "", 2e3 * r.half_width_m, 1e3 * r.height_m, r.flicker_hz, 1e3 * r.stoichiometric_m, 1e3 * roper, r.steps, j.seconds,
			held.empty() ? "(steady)" : held.c_str());
}

Report generate(const Options &opt) {
	Report rep;
	ff::Read read;
	const ff::Data data = ff::data_of(opt.data_text, &read);
	const std::vector<ff::SpiritMake> spirits = ff::spirit_makes(opt.data_text, &read); // (Stage 587: after the rest)
	const nlohmann::json field = nlohmann::json::parse(opt.data_text).at("field");
	const bool use = !opt.cache.empty() && opt.mode != "off";
	std::string sources;
	if (!opt.cache.empty()) {
		sources = opt.revision;
		std::error_code e;
		fs::create_directories(opt.cache, e);
	}
	std::set<std::string> used;
	std::vector<std::string> bad;
	// each job from the cache where its key is there (mode on), the rest solved side by side and kept
	const auto run = [&](std::vector<Job> &jobs) {
		std::vector<Job *> solve;
		for (Job &j : jobs) {
			if (j.same) {
				continue; // (Stage 648: its free rung's, which is kept)
			}
			if (!sources.empty()) {
				// (Stage 565) another make's rungs keyed by what all share and its own make and fuel; the rest by what was read
				// before the makes, as they were
				ff::Read shared(read.begin(), read.begin() + static_cast<std::ptrdiff_t>(data.shared_reads));
				if (const ff::Data::Burner *make = data.burner(j.base); make != nullptr) {
					const std::string mine = "/field/" + make->name + "/", fuel = "/field/fuels/" + make->fuel_name + "/";
					for (size_t n = data.shared_reads; n < read.size(); ++n) {
						if (read[n].first.rfind(mine, 0) == 0 || read[n].first.rfind(fuel, 0) == 0) {
							shared.push_back(read[n]);
						}
					}
				}
				// (Stage 587) a spirit burner's other fuel's by its own field, its fuel's row and its film
				if (const ff::SpiritMake *lamp = ff::spirit_make(spirits, j.base); lamp != nullptr) {
					const std::string mine = "/field/" + lamp->name + "/", fuel = "/field/fuels/" + lamp->fuel_name + "/", film = "/spirit/fuels/" + lamp->fuel_name + "/";
					for (size_t n = data.shared_reads; n < read.size(); ++n) {
						if (read[n].first.rfind(mine, 0) == 0 || read[n].first.rfind(fuel, 0) == 0 || read[n].first.rfind(film, 0) == 0) {
							shared.push_back(read[n]);
						}
					}
				}
				// (Stage 1014) a spirit burner's, of any fuel, by its own domain and damping too
				if (j.base == "spirit" || ff::spirit_make(spirits, j.base) != nullptr) {
					shared.insert(shared.end(), data.spirit_reads.begin(), data.spirit_reads.end());
				}
				j.key = rung_key(sources, shared, j.kind == "jet" ? "jet " + hex(j.bore_m) : j.kind == "soot" ? "soot " + j.soot : j.side ? j.base + " side" : j.kind, j.param, j.body.gap_m, j.side ? &j.gas : nullptr, j.most_high, j.over != ff::FREE ? &j.body : nullptr);
			}
			const fs::path entry = opt.cache / (j.key + ".rung");
			if (use && opt.mode == "on" && fs::exists(entry)) {
				bool ok = false;
				const std::string bytes = read_file(entry, ok);
				if (ok && rung_of(bytes, j.rung)) {
					j.cached = true;
					++rep.cached;
					used.insert(entry.string());
					std::error_code e;
					fs::last_write_time(entry, fs::file_time_type::clock::now(), e); // (the newest kept)
					continue;
				}
			}
			solve.push_back(&j);
		}
		if (opt.missing) {
			return;
		}
		if (!opt.quiet && !solve.empty() && use && opt.mode == "on" && opt.column.empty()) {
			std::fprintf(stderr, "chem_flamegen: %zu rungs not in the cache (%s), solved here; `make flame-fields` solves them on GitHub's runners\n", solve.size(), opt.cache.string().c_str());
		}
		std::vector<std::thread> threads;
		// (Stage 635) each rung its share of the machine's threads: a free rung, solved before its floors, all of them
		const int each = std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / std::max(static_cast<int>(solve.size()), 1), 1, 8);
		for (Job *j : solve) {
			threads.emplace_back([j, each, &data, &spirits] {
				const auto start = std::chrono::steady_clock::now();
				j->stream = j->kind == "jet" ? ff::jet(data, j->bore_m, j->param * 1e-6) : j->kind == "soot" ? ff::soot_check(data, j->param) :
						ff::rung_stream(data, spirits, j->kind, j->base, j->side, j->gas, j->param); // (Stage 635: lab/flame_sides.hpp)
				j->rung = j->over != ff::FREE ? ff::solve(ff::rung_data(data, spirits, j->base, j->most_high), j->stream, j->param, j->body, each) :
						ff::solve(ff::rung_data(data, spirits, j->base, j->most_high), j->stream, j->param, 0.0, each);
				j->rung.floor = j->body.gap_m;
				j->seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
			});
		}
		for (std::thread &t : threads) {
			t.join();
		}
		for (const Job *j : solve) {
			if (!opt.quiet) {
				say(*j, data, spirits);
			}
		}
		rep.solved += static_cast<int>(solve.size());
		for (Job *j : solve) {
			if (!use) {
				continue;
			}
			const fs::path entry = opt.cache / (j->key + ".rung");
			const std::string bytes = rung_bytes(j->rung);
			if (opt.mode == "check" && fs::exists(entry)) {
				bool ok = false;
				if (read_file(entry, ok) != bytes) {
					bad.push_back(j->kind + " " + hex(j->param) + " over " + std::to_string(j->over) + " (" + j->key + ")");
				}
				used.insert(entry.string());
				continue;
			}
			if (!write_atomic(entry, bytes)) {
				rep.why = "could not keep " + entry.string();
			}
			used.insert(entry.string());
		}
	};
	std::vector<Job> jobs, floors;
	const auto wanted = [&opt](const std::string &kind, double param) { return opt.column.empty() || opt.column == column_of(kind, param); };
	struct Ladder {
		std::string name;
		std::vector<double> params;
		double bench_gap_m = 0.0; // (Stage 648) the bench's gap over its mouth (0: nothing over it solved)
		bool side = false;
		double toward = 0.0, most_high = 0.0;
		std::string base;
		double least = 0.0; // (its line's first rung: a side's least gas)
	};
	const ff::Bench bench = ff::bench_of(opt.data_text); // (Stage 648) what stands over a burner on the bench
	std::vector<Ladder> ladders;
	// (Stage 565) the Bunsen and the spirit burner first, as they were; then each other make of gas burner
	std::vector<std::string> names{ "bunsen", "spirit" };
	for (const ff::Data::Burner &b : data.burners) {
		names.push_back(b.name);
	}
	for (const ff::SpiritMake &m : spirits) { // (Stage 587)
		names.push_back(m.name);
	}
	for (const std::string &name : names) {
		const nlohmann::json &k = field.at(name);
		Ladder line{ name, k.at("ladder").get<std::vector<double>>(), 1e-3 * k.value("bench_gap_mm", 0.0), false, 0.0, 0.0, name, 0.0 };
		line.least = line.params.front();
		ladders.push_back(line);
		// (Stage 523) a Bunsen's sides: its gas and its air apart, under the same bench
		for (const auto &s : k.value("sides", nlohmann::json::array())) {
			ladders.push_back(Ladder{ name + "_" + s.at("name").get<std::string>(), s.at("ladder").get<std::vector<double>>(), line.bench_gap_m, true, s.at("toward").get<double>(), s.value("most_high", 0.0), name, line.least });
		}
	}
	const double least = ladders.front().params.front();
	const auto job = [least](const Ladder &l, double param) {
		Job j;
		j.kind = l.name;
		j.param = param;
		j.side = l.side;
		j.most_high = l.most_high;
		j.base = l.base;
		// (the Bunsen's sides by its own line's least, as they were: its line is the first)
		j.gas = l.side ? ff::side_gas(param, l.toward, l.base == "bunsen" ? least : l.least) : 0.0;
		return j;
	};
	for (const Ladder &l : ladders) {
		for (const double p : l.params) {
			if (wanted(l.name, p)) {
				jobs.push_back(job(l, p));
			}
		}
	}
	// (Stage 488) the checks: jets at a measurement's conditions, solved and kept as the rungs are, each its own column
	std::vector<Job> checks;
	if (field.contains("checks")) {
		for (const auto &c : field.at("checks")) {
			const double bore = c.at("bore_mm").get<double>() * 1e-3, flow = c.at("mg_s").get<double>();
			if (opt.column.empty() || opt.column == column_of("jet", flow, bore)) {
				Job j;
				j.kind = "jet";
				j.param = flow;
				j.bore_m = bore;
				checks.push_back(j);
			}
		}
	}
	// (Stage 535) NIST's methane flames, held steady: what the soot is held to
	for (const ff::SootCheck &c : data.soot_checks) {
		if (opt.column.empty() || opt.column == column_of("soot", c.ml_s)) {
			Job j;
			j.kind = "soot";
			j.param = c.ml_s;
			j.soot = hex(data.soot_check_bore_mm) + " " + hex(c.coflow_m_s) + " " + hex(data.steady_damp) + " " + hex(data.steady_mean);
			checks.push_back(j);
		}
	}
	if (!opt.column.empty() && jobs.empty() && checks.empty()) {
		rep.why = "no column " + opt.column + " in the ladders or the checks";
		return rep;
	}
	run(jobs);
	run(checks);
	// (Stage 648) each rung again under what stands over it on the bench, where its free flame reaches the bench's gap
	// (short of it: its free rung itself); of a free rung not known (--missing: not kept) none
	const auto under = [&](const std::vector<Job> &known) {
		std::vector<Job> out;
		for (const Ladder &l : ladders) {
			for (int f = 0; f < bench.overs && l.bench_gap_m > 0.0; ++f) {
				for (const double p : l.params) {
					const auto free = std::find_if(known.begin(), known.end(), [&](const Job &k) { return k.kind == l.name && k.param == p; });
					if (!wanted(l.name, p) || free == known.end() || (!free->cached && free->rung.height_m == 0.0)) {
						continue;
					}
					Job j = job(l, p);
					j.over = f;
					j.body = bench.body(f, l.bench_gap_m, free->rung.height_m);
					if (!(j.body.gap_m > 0.0)) {
						j.same = true; // (its free flame short of the gap: its free rung itself)
						j.rung = free->rung;
						j.cached = true;
					}
					out.push_back(j);
				}
			}
		}
		return out;
	};
	// (inbox question 116) a rung whose light reached its domain's cap (`above_m` over its body's bottom) solved again with
	// its domain open over its free box: its flame cut flat there otherwise. Of a rung not known (--missing) none
	const auto reopen = [&](std::vector<Job> &fl) {
		const auto known = [](const Job &j) { return j.cached || j.rung.height_m > 0.0; };
		std::vector<Job> again;
		std::vector<size_t> at;
		for (size_t n = 0; n < fl.size(); ++n) {
			const Job &j = fl[n];
			const auto free = std::find_if(jobs.begin(), jobs.end(), [&](const Job &k) { return k.kind == j.kind && k.param == j.param; });
			if (j.same || !known(j) || free == jobs.end() || !known(*free) || !ff::Bench::capped(j.body, j.rung.height_m)) {
				continue;
			}
			Job o = j;
			o.body = bench.body(o.over, o.body.gap_m, free->rung.height_m, true);
			o.cached = false;
			o.rung = ff::Rung{};
			again.push_back(o);
			at.push_back(n);
		}
		run(again);
		for (size_t n = 0; n < again.size(); ++n) {
			fl[at[n]] = again[n]; // (in its place: its list's order kept)
		}
	};
	if (opt.missing) {
		// a column is missing where its free rung is, or, its free rung kept, any of its floors
		std::set<std::string> cols;
		for (const Job &j : jobs) {
			if (!j.cached) {
				cols.insert(column_of(j.kind, j.param));
			}
		}
		for (const Job &j : checks) {
			if (!j.cached) {
				cols.insert(column_of(j.kind, j.param, j.bore_m));
			}
		}
		std::vector<Job> known;
		for (const Job &j : jobs) {
			if (j.cached) {
				known.push_back(j);
			}
		}
		std::vector<Job> fl = under(known);
		run(fl);
		reopen(fl);
		for (const Job &f : fl) {
			if (!f.cached) {
				cols.insert(column_of(f.kind, f.param));
			}
		}
		rep.missing.assign(cols.begin(), cols.end());
		for (const std::string &entry : used) {
			rep.held.push_back(fs::path(entry).filename().string());
		}
		return rep;
	}
	floors = under(jobs);
	run(floors);
	reopen(floors);
	if (!bad.empty()) {
		rep.why = "the cache's rungs are not what the solver makes now (its key misses an input, or a platform solves otherwise):";
		for (const std::string &b : bad) {
			rep.why += "\n  " + b;
		}
		return rep;
	}
	if (use) {
		// the newest `keep` entries kept, never one this run read or wrote
		std::vector<std::pair<fs::file_time_type, fs::path>> all;
		std::error_code e;
		for (const auto &f : fs::directory_iterator(opt.cache, e)) {
			if (f.path().extension() == ".rung" && !used.count(f.path().string())) {
				all.emplace_back(fs::last_write_time(f.path(), e), f.path());
			}
		}
		std::sort(all.begin(), all.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
		const size_t room = opt.keep > used.size() ? opt.keep - used.size() : 0;
		for (size_t n = room; n < all.size(); ++n) {
			fs::remove(all[n].second, e);
		}
	}
	if (!opt.column.empty()) {
		return rep;
	}
	std::ostringstream o;
	o << "// Made by chem_flamegen (native/datagen/flamegen.cpp) from data/flame.json: do not edit.\n";
	// (Stage 606) a rung's fields as constant arrays outside the function, each rung made in its list and copied
	// into: a block's Rung and its braced lists were the function's stack, which no build shares between blocks under
	// the sanitizers (40 MB of source, a frame of 19 MB: every flame overflowed main's ASan run at bb8bc1baa)
	std::ostringstream d;
	std::ostringstream body;
	int arrays = 0;
	const auto array = [&d, &arrays](const auto &values) {
		const std::string name = "flame_field_" + std::to_string(arrays++);
		d << "static const float " << name << "[] = {";
		for (size_t i = 0; i < values.size(); ++i) {
			d << (i % 8 == 0 ? "\n\t" : " ") << hexf(values[i]) << ",";
		}
		d << "\n};\n";
		return name;
	};
	const auto write = [&b = body, &array](const Job &j, const char *list) {
		const ff::Rung &r = j.rung;
		b << "\t{\n\t\tRung &r = kinds.back()." << list << ".emplace_back();\n";
		b << "\t\tr.param = " << hex(r.param) << ";\n";
		b << "\t\tr.half_width_m = " << hex(r.half_width_m) << ";\n";
		b << "\t\tr.height_m = " << hex(r.height_m) << ";\n";
		b << "\t\tr.flicker_hz = " << hex(r.flicker_hz) << ";\n";
		b << "\t\tr.stoichiometric_m = " << hex(r.stoichiometric_m) << ";\n";
		b << "\t\tr.steps = " << hex(r.steps) << ";\n";
		b << "\t\tr.soot_ppm = " << hex(r.soot_ppm) << ";\n";
		b << "\t\tr.soot_ppm_cm2 = " << hex(r.soot_ppm_cm2) << ";\n";
		b << "\t\tr.soot_from_m = " << hex(r.soot_from_m) << ";\n";
		b << "\t\tr.soot_k = " << hex(r.soot_k) << ";\n";
		if (r.floor > 0.0) {
			b << "\t\tr.floor = " << hex(r.floor) << ";\n";
		}
		const std::string mean = array(r.mean);
		b << "\t\tstd::copy(std::begin(" << mean << "), std::end(" << mean << "), r.mean.begin());\n";
		bool still = true;
		for (const auto &g : r.wave) {
			still = still && std::all_of(g.begin(), g.end(), [](float v) { return v == 0.0f; });
		}
		for (int w = 0; w < ff::WAVES && !still; ++w) {
			// (Stage 314) its cycle's harmonics (none where it stands still)
			const std::string wave = array(r.wave[static_cast<size_t>(w)]);
			b << "\t\tstd::copy(std::begin(" << wave << "), std::end(" << wave << "), r.wave[" << w << "].begin());\n";
		}
		if (std::any_of(r.soot_under.begin(), r.soot_under.end(), [](float v) { return v > 0.0f; })) {
			b << "\t\tr.soot_under = {"; // (Stage 538)
			for (const float v : r.soot_under) {
				b << " " << hexf(v) << ",";
			}
			b << " };\n";
		}
		if (!r.captured.empty()) {
			b << "\t\tr.captured = {"; // (Stage 314: what its first harmonics hold, for the tests)
			for (const double c : r.captured) {
				b << " " << hex(c) << ",";
			}
			b << " };\n";
		}
		b << "\t}\n";
	};
	for (const Ladder &l : ladders) {
		const std::string &name = l.name;
		body << "\tkinds.push_back(Kind{ \"" << name << "\", {}, " << hex(bench.overs == 0 ? 0.0 : l.bench_gap_m) << ", {}, " << hex(l.toward) << ", {} });\n";
		for (const Job &j : jobs) {
			if (j.kind == name) {
				write(j, "rungs");
			}
		}
		int over = ff::FREE;
		for (const Job &j : floors) {
			if (j.kind != name) {
				continue;
			}
			if (j.over != over) {
				// (Stage 648) its next list: what stands over it on the bench
				over = j.over;
				body << "\tkinds.back().floors.emplace_back();\n";
			}
			write(j, "floors.back()");
		}
	}
	o << d.str() << "static void built_kinds(std::vector<Kind> &kinds) {\n" << body.str() << "}\n";
	o << "static void built_checks(std::vector<Check> &checks, std::vector<SootMeasure> &soot) {\n";
	for (const Job &j : checks) {
		if (j.kind == "soot") {
			o << "\tsoot.push_back(SootMeasure{ " << hex(j.param) << ", " << hex(j.rung.soot_ppm) << ", " << hex(j.rung.soot_ppm_cm2) << ", " << hex(j.rung.soot_from_m) << ", " << hex(j.rung.soot_k) << ", " << hex(j.rung.stoichiometric_m) << ", " << hex(j.rung.flicker_hz) << " });\n";
			continue;
		}
		o << "\tchecks.push_back(Check{ " << hex(j.bore_m) << ", " << hex(j.param * 1e-6) << ", " << hex(j.rung.stoichiometric_m) << ", " << hex(j.rung.height_m) << ", " << hex(j.rung.flicker_hz) << " });\n";
	}
	o << "}\n";
	rep.inc = o.str();
	if (const char *preview = std::getenv("FLAMEGEN_PREVIEW")) {
		write_preview(preview, jobs, floors);
	}
	return rep;
}

// ---- the self-test (ctest flamegen_self_test): the cache's rules on a small ladder, a few steps a rung

int self_test(const Options &base) {
	int failed = 0;
	const auto expect = [&failed](bool ok, const std::string &what) {
		std::fprintf(stderr, "%s: %s\n", ok ? "ok" : "FAILED", what.c_str());
		failed += ok ? 0 : 1;
	};
	nlohmann::json small = nlohmann::json::parse(lab::flame::FLAME_JSON);
	small["field"]["cells"] = 2;
	small["field"]["settle_s"] = 0.004;
	small["field"]["average_s"] = 0.004;
	small["field"]["bunsen"]["ladder"] = { 1.0 };
	small["field"]["bunsen"]["bench_gap_mm"] = 5.0; // (Stage 648: under its free flame's top, a step in)
	small["field"]["bench"].erase("crucible"); // (one thing over it: the self-test's counts the Bunsen's gauze alone)
	small["field"]["bunsen"].erase("sides");
	small["field"]["spirit"]["ladder"] = { 1.0 };
	small["field"]["spirit"].erase("bench_gap_mm"); // (Stage 616: its floors too; the self-test's counts the Bunsen's alone)
	small["field"].erase("checks");
	small["field"].erase("soot_checks");
	// (Stage 565) the other makes left out: the cache's laws are the Bunsen's and the spirit burner's (a make's key, the
	// shared reads and its own, is held by the ladders themselves)
	for (const std::string &make : [&small] {
		std::vector<std::string> names;
		for (const auto &[name, k] : small["field"].items()) {
			if (k.is_object() && (k.contains("fuel") || k.contains("spirit_fuel"))) {
				names.push_back(name);
			}
		}
		return names;
	}()) {
		small["field"].erase(make);
	}
	const fs::path dir = fs::temp_directory_path() / ("chem_flamegen_self_test_" + std::to_string(std::random_device{}()));
	Options opt = base;
	opt.cache = dir / "rungs";
	opt.quiet = true;
	opt.mode = "on";
	const auto with = [&opt](const nlohmann::json &j) {
		Options o = opt;
		o.data_text = j.dump();
		return generate(o);
	};
	const auto entries = [&opt]() {
		size_t n = 0;
		std::error_code e;
		for (const auto &f : fs::directory_iterator(opt.cache, e)) {
			n += f.path().extension() == ".rung" ? 1 : 0;
		}
		return n;
	};
	const Report cold = with(small);
	expect(cold.why.empty() && cold.solved == 3 && cold.cached == 0 && entries() == 3, "a cold cache solves every rung (3) and keeps it");
	const Report warm = with(small);
	expect(warm.solved == 0 && warm.cached == 3 && warm.inc == cold.inc && !warm.inc.empty(), "a warm one solves none, and writes the same bytes");
	nlohmann::json look = small;
	look["field"]["bunsen"]["match"]["inner_light"] = 3.0;
	look["field"]["emitters"]["inner"] = "flame_mantle";
	look["field"]["bunsen"]["drawn"] = 0.5;
	look["lines"] = nlohmann::json::object();
	expect(with(look).solved == 0, "a change the solver does not read (the look's, the metals' lines) solves nothing");
	nlohmann::json more = small;
	more["field"]["spirit"]["ladder"] = { 0.5, 1.0 };
	const Report added = with(more);
	expect(added.solved == 1 && added.cached == 3, "a rung added to a ladder is the only one solved");
	nlohmann::json soot = small;
	soot["field"]["soot"]["strain_per_s"] = 44.0;
	expect(with(soot).solved == 3, "a change the solver reads solves the rungs again");
	nlohmann::json bore = small;
	bore["field"]["bunsen"]["bore_mm"] = 12.0;
	expect(with(bore).solved == 3, "so does a burner's own number (its data read whole into each key)");
	{
		Options o = opt;
		o.data_text = small.dump();
		o.cache = dir / "check"; // (its own: every entry in it the small ladder's)
		generate(o);
		o.mode = "off";
		const size_t before = entries();
		const Report off = generate(o);
		expect(off.solved == 3 && entries() == before && off.inc == cold.inc, "off solves every rung, keeps nothing, writes the same bytes");
		o.mode = "check";
		const Report check = generate(o);
		expect(check.why.empty() && check.solved == 3, "check solves every rung and passes where the kept ones are its own");
		// one kept rung changed: check stops
		for (const auto &f : fs::directory_iterator(o.cache)) {
			bool ok = false;
			std::string bytes = read_file(f.path(), ok);
			if (f.path().extension() == ".rung" && bytes.size() > 100) {
				bytes[bytes.size() / 2] = static_cast<char>(bytes[bytes.size() / 2] ^ 1);
				write_atomic(f.path(), bytes);
				break;
			}
		}
		const Report stopped = generate(o);
		expect(!stopped.why.empty(), "check stops where a kept rung is not what the solver makes");
	}
	{
		// (Stage 635) the solver's revision in the key: another, nothing from the cache
		Options o = opt;
		o.data_text = small.dump();
		o.revision = "one";
		generate(o);
		o.revision = "two";
		expect(generate(o).cached == 0, "another revision of the solver solves every rung again");
		expect(generate(o).cached == 3, "and once kept, none");
	}
	{
		// what the runners are given: the missing columns, a column solved alone, then none missing
		Options o = opt;
		o.cache = dir / "fresh";
		o.data_text = small.dump();
		o.missing = true;
		const Report miss = generate(o);
		expect(miss.missing.size() == 2 && miss.solved == 0, "the missing columns are a free rung's with what is over it: 2");
		expect(miss.held.empty(), "none held"); // (Stage 505)
		o.missing = false;
		o.column = column_of("bunsen", 1.0);
		const Report col = generate(o);
		expect(col.why.empty() && col.solved == 2 && col.inc.empty(), "a column solves its free rung and the one under what stands over it alone (2)");
		o.column.clear();
		o.missing = true;
		const Report left = generate(o);
		expect(left.missing.size() == 1 && left.missing[0] == column_of("spirit", 1.0), "then only the other column is missing");
		expect(left.held.size() == 2 && fs::exists(o.cache / left.held[0]), "and the column's two rungs held, by their files' names");
		o.missing = false;
		const Report all = generate(o);
		expect(all.solved == 1 && all.inc == cold.inc, "and the whole ladder from the two is the same bytes");
	}
	{
		// (Stage 523) a side's rungs are solved beside the line's, which keep their keys; its gas is in its own
		nlohmann::json sided = small;
		sided["field"]["bunsen"]["sides"] = { { { "name", "less" }, { "toward", -1.0 }, { "ladder", { 1.0 } } } };
		sided["field"]["bunsen"]["ladder"] = { 0.5, 1.0 };
		// (of the line's two the one at 0.5 is new: its free rung, and (Stage 648) the one under the gauze where its free
		// flame reaches it, as the side's)
		const Report side = with(sided);
		expect(side.why.empty() && side.solved >= 2 && side.solved <= 4 && side.cached == 3, "a side's rung and the one under the gauze are solved, the line's kept (" + std::to_string(side.solved) + " solved, " + std::to_string(side.cached) + " kept)");
		sided["field"]["bunsen"]["sides"][0]["toward"] = -0.5;
		// (Stage 648: its free rung, and the one under the gauze where its free flame reaches it)
		const auto again = [](const Report &r) { return r.why.empty() && r.solved >= 1 && r.solved <= 2 && r.cached >= 4; };
		const Report other = with(sided);
		expect(again(other), "another gas solves the side's again, and them alone (" + std::to_string(other.solved) + " solved, " + std::to_string(other.cached) + " kept" + (other.why.empty() ? "" : ": " + other.why) + ")");
		sided["field"]["bunsen"]["sides"][0]["most_high"] = 20;
		expect(again(with(sided)), "and another height of its box");
		expect(with(small).solved == 0 && with(small).inc == cold.inc, "without its sides the ladder is the bytes it was");
	}
	{
		// (Stage 488) a check's jet is a column of its own, kept as a rung is, and written apart from the ladders
		Options o = opt;
		o.cache = dir / "checks";
		nlohmann::json checked = small;
		checked["field"]["checks"] = { { { "bore_mm", 3.3 }, { "mg_s", 1.0 } } };
		o.data_text = checked.dump();
		o.missing = true;
		const Report miss = generate(o);
		const std::string jet = column_of("jet", 1.0, 3.3e-3);
		expect(std::find(miss.missing.begin(), miss.missing.end(), jet) != miss.missing.end(), "a check's jet is a missing column (" + jet + ")");
		o.missing = false;
		o.column = jet;
		const Report col = generate(o);
		expect(col.why.empty() && col.solved == 1, "its column solves it alone");
		o.column.clear();
		const Report all = generate(o);
		expect(all.solved == 3 && all.cached == 1 && all.inc.find("checks.push_back(Check{") != std::string::npos, "the whole run reads it from the cache and writes it apart");
	}
	{
		Options o = opt;
		o.data_text = small.dump();
		o.keep = 2;
		const Report kept = generate(o);
		expect(kept.why.empty() && entries() <= 3, "past `keep` the oldest go, never one the run used");
	}
	std::error_code e;
	fs::remove_all(dir, e);
	std::fprintf(stderr, "chem_flamegen --self-test: %s\n", failed == 0 ? "passed" : "FAILED");
	return failed == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char **argv) {
	Options opt;
	opt.data_text = lab::flame::FLAME_JSON;
	if (const char *m = std::getenv("CHEM_GEN_CACHE")) {
		opt.mode = m;
	}
	bool test = false;
	for (int i = 1; i < argc; ++i) {
		const std::string a = argv[i];
		const auto value = [&](std::string &into) {
			if (i + 1 >= argc) {
				std::fprintf(stderr, "chem_flamegen: %s wants a value\n", a.c_str());
				std::exit(2);
			}
			into = argv[++i];
		};
		std::string v;
		if (a == "--data") {
			value(v);
			bool ok = false;
			opt.data_text = read_file(v, ok);
			if (!ok || !fs::exists(v)) {
				std::fprintf(stderr, "chem_flamegen: no data %s\n", v.c_str());
				return 2;
			}
		} else if (a == "--cache") {
			value(v);
			opt.cache = v;
		} else if (a == "--mode") {
			value(opt.mode);
		} else if (a == "--keep") {
			value(v);
			opt.keep = static_cast<size_t>(std::stoul(v));
		} else if (a == "--root") {
			value(v);
			opt.root = v;
		} else if (a == "--column") {
			value(opt.column);
		} else if (a == "--missing") {
			opt.missing = true;
		} else if (a == "--held") {
			opt.missing = opt.held = true;
		} else if (a == "--self-test") {
			test = true;
		} else if (!a.empty() && a[0] != '-' && opt.out.empty()) {
			opt.out = a;
		} else {
			std::fprintf(stderr, "usage: chem_flamegen OUT.inc [--data FILE] [--cache DIR] [--mode on|off|check] [--keep N] [--root DIR]\n"
								 "       chem_flamegen --missing|--held|--column KIND:PARAM [...] | --self-test [--root DIR]\n");
			return 2;
		}
	}
	if (opt.mode.empty() || opt.mode == "1") {
		opt.mode = "on";
	} else if (opt.mode == "0") {
		opt.mode = "off";
	}
	if (opt.mode != "on" && opt.mode != "off" && opt.mode != "check") {
		std::fprintf(stderr, "chem_flamegen: CHEM_GEN_CACHE is on, off or check, not '%s'\n", opt.mode.c_str());
		return 2;
	}
	if (test) {
		return self_test(opt);
	}
	if ((opt.missing || !opt.column.empty()) && opt.cache.empty()) {
		std::fprintf(stderr, "chem_flamegen: --missing and --column want --cache\n");
		return 2;
	}
	if (!opt.missing && opt.column.empty() && opt.out.empty()) {
		std::fprintf(stderr, "chem_flamegen: no OUT.inc\n");
		return 2;
	}
	const auto start = std::chrono::steady_clock::now();
	const Report r = generate(opt);
	if (!r.why.empty()) {
		std::fprintf(stderr, "chem_flamegen: %s\n", r.why.c_str());
		return 1;
	}
	if (opt.missing) {
		for (const std::string &c : opt.held ? r.held : r.missing) {
			std::printf("%s\n", c.c_str());
		}
		return 0;
	}
	const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	std::fprintf(stderr, "chem_flamegen: %d rungs solved, %d from the cache (%s), %.1f s\n", r.solved, r.cached, opt.cache.empty() || opt.mode == "off" ? "none" : opt.cache.string().c_str(), s);
	if (!opt.column.empty()) {
		return 0;
	}
	return write_atomic(opt.out, r.inc) ? 0 : 1;
}
