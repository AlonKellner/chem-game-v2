// chem_tool study pass (Stage 242; GAME_SPEC §12.3, The pass's digest): the optical pass's own frames stepped through
// the plays a host times (data/plays), in double and in single precision as the GPU steps them (the lean pass's step
// first), and at every mark of a play each build's digest (lab::optics_frames_digest: every sampled pixel's state and
// colour, bit for bit) with the work the frames since the last mark took (pixels read, rays, corrections, walls
// found, pixels the lean pass stepped) and, where the machine counts them, the instructions those frames retired
// (lab/work.hpp: the same on a fast core and a slow one, under any load; what a change costs or saves a pixel on the
// CPU, to a part in some thousands).
//
// Two builds of the per-pixel source that print the same lines came to the same bits through every frame: what a
// change of the source that says it moves no picture is held to (tools/pass_ab.py runs this at two commits and
// compares). Where the bits moved, `--dump DIR` keeps each mark's colours and `--against DIR` holds them to another
// run's on the eye metric: how many pixels are apart at all, how many by more than `--within` (1 by default: an
// eighth of what is visible), the worst. `--truth` (Stage 377): of the pixels over `--within`, which of the two runs is
// nearer the truth's colour (optics_truth) at the mark's scene, and how far each is from it: a change of when a pixel's
// history is kept is judged by the truth, not by a run that keeps it as the old rule did.
//
// `--fresh`: each corner and pixel begun with the source's per-thread globals as they are declared, as a GPU's
// invocation begins (these builds keep what the last pixel left): the same lines, or the source reads leftovers.
// `--unkept` (Stage 347): every beam traced at every read, none kept (OpticsFrames::keep(false)): the picture kept beams
// are held to (O12, test_kept.cpp), against which a change of when a kept beam is held is judged.
// `--build single` (or `double`): that arithmetic's frames alone (tools/pass_profile.py samples one).
// `--play data/plays/FILE.json`: that play, whether or not it is one of the study's.
// `--region X,Y,W,H` (Stage 517): that part of the screen alone, in pixels (with `--step 1` a close view's seams pixel by
// pixel; `--rays` is then the part's own budget). Every run's pixels are held to O45 (none shows less than no light). With
// `--against` it prints as well how far the pixels lie from the other run's by how many points each has, and how far their
// fixed estimates alone do.
// `--limits` (Stage 465): the limits study's build alone (pass_limits.cpp: single precision, each of the source's study
// limits as the environment asks, LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST, LAB_MEMBERS_BENT, LAB_LEGS,
// LAB_NODES), its lines called `limits`; with none asked they are `--build single`'s, digest for digest.
#include "lab/colour.hpp"
#include "lab/governor.hpp"
#include "lab/optics_scene.hpp"
#include "lab/pass_digest.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/work.hpp"

#include <chem/optics.hpp>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#ifndef CHEM_REPO_ROOT
#define CHEM_REPO_ROOT "."
#endif

namespace lab {
OpticsFramesCore *optics_frames_limits(int x, int y, int w, int h, int step); // (pass_limits.cpp)
void optics_limits_set(int legs, int nodes, int turns, int meetings, int one_way, int tag, double share); // (Stage 484; 521: the share of the screen that has taken the last lift up)
void optics_ratio_report(const char *mark); // (Stage 622: the second colour by ratio, a study's)
} // namespace lab

namespace {

std::string read_file(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the plays: between them every kind of thing the pass draws (a bench settled, carried, poured and stirred; tubes
// standing in a bath, zoomed; a body in another; mercury's mirror; the long-wave camera; the spectral viewer;
// layers; a prism's grating; and what Stage 252's coverage found those left out)
struct Sample {
	const char *name, *play;
};
const Sample SAMPLES[] = {
	{ "bench", "data/plays/cost.json" },	 { "tubes", "data/plays/tubes.json" },	 { "nested", "data/plays/nested.json" }, { "mercury", "data/plays/mercury.json" },
	{ "thermal", "data/plays/thermal.json" }, { "viewer", "data/plays/viewer.json" }, { "layers", "data/plays/layers.json" }, { "prism", "data/plays/prism.json" },
	// (Stage 252) what those eight left unrun of the source's functions, by the coverage of each (tools/pass_coverage.py):
	// glass tubing (a tube's path, its ends, a liquid's face in it), the lamps (a beam cut by a slit), tubes carried
	// free of their bath, two liquids side by side in one vessel (the profile across it), and Torricelli's tube (mercury
	// in a tube standing in mercury: a metal among bodies in each other)
	{ "tubing", "data/plays/tubing.json" },   { "lamps", "data/plays/lamps.json" },	 { "free", "data/plays/tubes_free.json" }, { "iodide", "data/plays/iodide.json" },
	{ "barometer", "data/plays/barometer.json" },
};

// how far apart two colours (linear sRGB) are to the eye (8 is visible)
double eye(const double *a, const double *b) {
	const auto seen = [](const double *c) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

struct Build {
	const char *name;
	std::unique_ptr<lab::OpticsFrames> frames;
	Build(const char *called, std::unique_ptr<lab::OpticsFrames> made) : name(called), frames(std::move(made)) {}
	int64_t read = 0, rays = 0, corrections = 0, walls = 0, lean = 0; // since the last mark
	int64_t idled = 0, changed = 0, waiting = 0; // (Stage 495: --idle, --turns) since the last mark
	int most_waited = 0;
	double work = 0.0; // the instructions its frames retired since the last mark
	bool on = true; // (--build: one of the two alone)
	std::vector<std::vector<double>> colours; // a mark's, each
	std::vector<std::vector<double>> points; // (Stage 517) each pixel's history's, at each mark
	std::vector<std::vector<double>> alone; // (Stage 517) and its fixed estimate, what it would show with no history
};

struct Asked {
	std::string only, dump, against, build; // build: "double" or "single" alone (both where empty)
	std::string play; // (--play) a play's file under the repository, in place of the study's own plays
	int step = 8, every = 6;
	double within = 1.0;
	bool fresh = false; // each pixel begun with the source's per-thread globals as declared (OpticsFrames::fresh)
	bool unkept = false; // (Stage 347) no beam kept: each traced at every read
	bool truth = false; // (Stage 377) where a pixel is over `within` from `against`'s, which of the two is nearer the truth's
	bool scenes = false; // (Stage 1953) each mark's scenes told as a number, nothing drawn
	bool limits = false; // (Stage 465) the limits study's build in the single-precision one's place
	// (Stage 484) with --limits: as this mark begins the limits are lifted to none, as lab::Detail's last level, the lifts'
	// tag moved (`tagged`; --lift-untagged: not, the test's own: what was kept of the rays then holds)
	std::string lift;
	bool tagged = true;
	int lift_turns = 1; // (Stage 521) the frames made over which the lift is taken up, a tile of the screen at a time
	// and as this mark begins they are lowered to the level's again, the tag as it is (a lowering moves none: what was
	// kept at the higher level stays; --lower-tagged: moved, a study's, every pixel traced again at the level)
	std::string lower;
	bool retagged = false;
	// (Stage 495) steps that would leave their pixel as it is not taken (OpticsFrames::idle); changed pixels coloured
	// again in turns (OpticsFrames::turns); the rays' budget, the whole screen's points (none: the frames' own)
	bool idle = false, turns = false;
	double rays = 0.0;
	int x = 0, y = 0, wide = 1920, high = 1080; // (Stage 517) the part of the screen stepped
	int level = -1; // (Stage 484) with --limits: the limits of this level of lab::Detail from the start (none: as the environment asks)
};

// one play through both builds; false where a mark's picture is further from `against`'s than `within`
bool played(const Sample &sample, const Asked &asked) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_file("data/benches/lab.json"), why);
	if (ui == nullptr) {
		std::fprintf(stderr, "pass: the bench: %s\n", why.c_str());
		return false;
	}
	const std::string text = read_file(sample.play);
	// (the experiments' catalogue, as a host opens it: a play that chooses its bench from it stays on an empty one without)
	if (!ui->experiments(read_file("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read_file("data/" + path); })) {
		std::fprintf(stderr, "pass: the experiments: %s\n", why.c_str());
		return false;
	}
	// a run is the run before it, line for line: the view's rest after a zoom goes by the screen's clock, the play's
	// frames (Stage 280); this clock, the machine's in a host, is what a frame's work costs: it stands within a frame,
	// so each probe reads its rays' most, not what this machine's time allows
	double clock_ms = 0.0;
	ui->set_clock([&clock_ms] { return clock_ms; });
	lab::Play play;
	if (!lab::Play::read(text, play, why)) {
		std::fprintf(stderr, "pass: %s: %s\n", sample.play, why.c_str());
		return false;
	}
	const int step = asked.step, x0 = asked.x + step / 2, y0 = asked.y + step / 2, w = asked.wide / step, h = asked.high / step;
	lab::OpticsFrames::single_from(asked.limits ? lab::optics_frames_limits : nullptr);
	if (asked.limits && asked.level >= 0) {
		const lab::RayLimits l = lab::Detail::limits(std::min(asked.level, lab::Detail::LEVELS - 1));
		lab::optics_limits_set(l.legs, l.wavelengths, l.turns, l.meetings, l.one_way, 0, 1.0);
	}
	Build builds[2] = { Build("double", std::make_unique<lab::OpticsFrames>(x0, y0, w, h, 16.0, step, false)),
		Build(asked.limits ? "limits" : "single", std::make_unique<lab::OpticsFrames>(x0, y0, w, h, 16.0, step, true)) };
	for (Build &b : builds) {
		b.frames->split(true); // as the GPU steps a pixel read by its own rays: the lean pass first (O36)
		b.frames->fresh(asked.fresh);
		b.frames->keep(!asked.unkept);
		b.frames->idle(asked.idle);
		b.frames->turns(asked.turns);
		b.frames->ratio(std::getenv("LAB_RATIO_STUDY") != nullptr ? 1 : 0); // (Stage 622: each second colour by ratio held to the exact one, O51)
		if (asked.rays > 0.0) {
			b.frames->ray_points(asked.rays);
		}
		b.on = asked.limits ? &b == &builds[1] : asked.build.empty() || asked.build == b.name;
	}
	const bool counted = lab::work_is_instructions(); // (a thread's time is a core's speed too: no work is printed from it)
	bool held = true;
	int fed = 0, marks = 0;
	std::string mark;
	lab::OpticsScene last;
	std::vector<lab::OpticsScene> scenes; // (--truth) each mark's last scene
	uint64_t scene_told = 1469598103934665603ull; // (Stage 1953: --scenes) every frame's scene since the play began
	const auto close = [&](std::string name) {
		if (fed == 0) {
			return;
		}
		if (asked.scenes) {
			std::printf("scene %s %d %s %d %016llx\n", sample.name, marks++, name.empty() ? "-" : name.c_str(), fed, static_cast<unsigned long long>(scene_told));
			fed = 0;
			return;
		}
		if (asked.truth) {
			scenes.push_back(last);
		}
		std::replace(name.begin(), name.end(), ' ', '_'); // (a line's fields are parted by spaces: tools/pass_ab.py)
		for (Build &b : builds) {
			if (!b.on) {
				continue;
			}
			std::vector<double> colours;
			const std::string digest = lab::optics_frames_digest(*b.frames, last, x0, y0, asked.x + asked.wide, asked.y + asked.high, step, &colours);
			std::printf("pass %-8s %-6s %2d %-12s frames %4d digest %s read %9lld rays %10lld corrections %10lld walls %9lld lean %9lld", sample.name, b.name, marks, name.empty() ? "-" : name.c_str(), fed, digest.c_str(),
					static_cast<long long>(b.read), static_cast<long long>(b.rays), static_cast<long long>(b.corrections), static_cast<long long>(b.walls), static_cast<long long>(b.lean));
			if (counted) {
				std::printf(" work %13.0f", b.work);
			}
			if (asked.idle || asked.turns) {
				std::printf(" idled %9lld changed %9lld waiting %9lld waited %d", static_cast<long long>(b.idled), static_cast<long long>(b.changed), static_cast<long long>(b.waiting), b.most_waited);
			}
			std::printf("\n");
			if (asked.limits && &b == &builds[1]) {
				lab::optics_ratio_report(name.empty() ? "-" : name.c_str()); // (Stage 622: LAB_RATIO_STUDY's, where asked)
				if (b.frames->ratio_held().taken > 0) {
					std::printf("ratio %-14s so far: %s (the worst %.3f)\n", name.empty() ? "-" : name.c_str(), lab::check_O51(b.frames->ratio_held()).empty() ? "O51 holds" : lab::check_O51(b.frames->ratio_held()).c_str(), b.frames->ratio_held().worst);
				}
			}
			b.read = b.rays = b.corrections = b.walls = b.lean = 0;
			b.idled = b.changed = b.waiting = 0;
			b.most_waited = 0;
			b.work = 0.0;
			std::vector<double> points, alone;
			for (int y = y0; y < asked.y + asked.high; y += step) {
				for (int x = x0; x < asked.x + asked.wide; x += step) {
					double hist[4], prox[4], aux[4];
					b.frames->state(x, y, hist, prox, aux);
					points.push_back(hist[3]);
					alone.insert(alone.end(), prox, prox + 3);
				}
			}
			// (Stage 517) no settled pixel less than no light
			const std::string dark = lab::check_O45(colours.data(), points.data(), points.size());
			if (!dark.empty()) {
				std::printf("pass %-8s %-6s %2d %s\n", sample.name, b.name, marks, dark.c_str());
				held = false;
			}
			b.colours.push_back(std::move(colours));
			b.points.push_back(std::move(points));
			b.alone.push_back(std::move(alone));
		}
		std::fflush(stdout);
		fed = 0;
		++marks;
	};
	int lifting = 0; // (Stage 521: the frames made since the lift, and one; 0: none)
	for (int i = 0; i < 20000 && play.next(*ui); ++i) {
		clock_ms += 1000.0 / 120.0;
		ui->frame(1.0 / 120.0);
		if (play.mark() != mark) {
			close(mark);
			mark = play.mark();
			if (asked.limits && !asked.lift.empty() && mark == asked.lift) {
				const lab::RayLimits none = lab::Detail::limits(lab::Detail::LEVELS - 1);
				lifting = 1;
				lab::optics_limits_set(none.legs, none.wavelengths, none.turns, none.meetings, none.one_way, asked.tagged ? 1 : 0, 1.0 / asked.lift_turns);
			}
			if (asked.limits && !asked.lower.empty() && mark == asked.lower) {
				const lab::RayLimits l = lab::Detail::limits(std::max(0, std::min(asked.level, lab::Detail::LEVELS - 1)));
				lab::optics_limits_set(l.legs, l.wavelengths, l.turns, l.meetings, l.one_way, (asked.tagged && !asked.lift.empty() ? 1 : 0) + (asked.retagged ? 1 : 0), 1.0);
				lifting = 0;
			}
		}
		if (i % asked.every != 0) {
			continue;
		}
		if (lifting > 0 && lifting <= asked.lift_turns) {
			const lab::RayLimits none = lab::Detail::limits(lab::Detail::LEVELS - 1);
			lab::optics_limits_set(none.legs, none.wavelengths, none.turns, none.meetings, none.one_way, asked.tagged ? 1 : 0, double(lifting++) / asked.lift_turns);
		}
		last = ui->optics();
		if (asked.scenes) { // (the scene as the pass is given it, nothing drawn of it)
			const auto told = [&scene_told](const std::vector<float> &part) {
				scene_told = (scene_told ^ part.size()) * 1099511628211ull;
				for (const float x : part) {
					scene_told = (scene_told ^ std::bit_cast<uint32_t>(x)) * 1099511628211ull;
				}
			};
			told(last.table);
			told(last.rows);
			told(last.lines);
			++fed;
			continue;
		}
		for (Build &b : builds) {
			if (!b.on) {
				continue;
			}
			const double before = counted ? lab::work_done() : 0.0;
			b.frames->frame(last);
			b.work += counted ? lab::work_done() - before : 0.0;
			b.read += b.frames->read();
			b.rays += b.frames->rays();
			b.corrections += b.frames->corrections();
			b.walls += b.frames->walls();
			b.lean += b.frames->lean();
			b.idled += b.frames->idled();
			b.changed += b.frames->changed();
			b.waiting += b.frames->waiting();
			b.most_waited = std::max(b.most_waited, b.frames->most_waited());
		}
		++fed;
	}
	close(mark);
	for (Build &b : builds) {
		if (!b.on) {
			continue;
		}
		const std::string file = std::string(sample.name) + "." + b.name + ".rgb";
		if (!asked.dump.empty()) {
			std::ofstream out(asked.dump + "/" + file, std::ios::binary);
			for (const std::vector<double> &c : b.colours) {
				const uint64_t n = c.size();
				out.write(reinterpret_cast<const char *>(&n), sizeof n);
				out.write(reinterpret_cast<const char *>(c.data()), static_cast<std::streamsize>(n * sizeof(double)));
			}
			if (!out) {
				std::fprintf(stderr, "pass: %s/%s is not written\n", asked.dump.c_str(), file.c_str());
				held = false;
			}
		}
		if (asked.against.empty()) {
			continue;
		}
		std::ifstream in(asked.against + "/" + file, std::ios::binary);
		for (size_t k = 0; k < b.colours.size(); ++k) {
			uint64_t n = 0;
			in.read(reinterpret_cast<char *>(&n), sizeof n);
			std::vector<double> other(in && n == b.colours[k].size() ? static_cast<size_t>(n) : 0);
			in.read(reinterpret_cast<char *>(other.data()), static_cast<std::streamsize>(other.size() * sizeof(double)));
			if (!in || other.size() != b.colours[k].size()) {
				std::fprintf(stderr, "pass: %s/%s has no mark %zu of this play's pixels (another play, or another --step)\n", asked.against.c_str(), file.c_str(), k);
				held = false;
				break;
			}
			int64_t apart = 0, over = 0, visible = 0;
			double worst = 0.0, sum = 0.0;
			size_t at = 0;
			// (--truth) of the pixels over `within`: those nearer the truth here and there, how far each is from it in all,
			// and those visibly apart from it
			int64_t nearer_here = 0, nearer_there = 0, seen_here = 0, seen_there = 0;
			double from_here = 0.0, from_there = 0.0;
			for (size_t p = 0; p + 2 < other.size(); p += 3) {
				if (std::memcmp(&other[p], &b.colours[k][p], 3 * sizeof(double)) == 0) {
					continue;
				}
				const double e = eye(&other[p], &b.colours[k][p]);
				++apart;
				over += e > asked.within ? 1 : 0;
				visible += e > lab::EYE_VISIBLE ? 1 : 0;
				sum += e;
				if (e > worst) {
					worst = e;
					at = p / 3;
				}
				if (asked.truth && e > asked.within && k < scenes.size()) {
					double t[3];
					lab::optics_truth(scenes[k], x0 + static_cast<int>((p / 3) % static_cast<size_t>(w)) * step, y0 + static_cast<int>((p / 3) / static_cast<size_t>(w)) * step, t);
					const double here = eye(&b.colours[k][p], t), there = eye(&other[p], t);
					nearer_here += here < there ? 1 : 0;
					nearer_there += there < here ? 1 : 0;
					from_here += here;
					from_there += there;
					seen_here += here > lab::EYE_VISIBLE ? 1 : 0;
					seen_there += there > lab::EYE_VISIBLE ? 1 : 0;				}
			}
			if (asked.truth) {
				std::printf("pass %-8s %-6s %2zu truth: of those over %.2f, %lld nearer this run's, %lld the other's; from the truth, this %.1f (%lld visible), the other %.1f (%lld visible)\n", sample.name, b.name, k, asked.within,
						static_cast<long long>(nearer_here), static_cast<long long>(nearer_there), from_here, static_cast<long long>(seen_here), from_there, static_cast<long long>(seen_there));
			}
			std::printf("pass %-8s %-6s %2zu against: %zu pixels, %lld not the same bits, %lld over %.2f, %lld visible, the worst %.3f at (%d, %d), their mean %.4f\n", sample.name, b.name, k, other.size() / 3, static_cast<long long>(apart),
					static_cast<long long>(over), asked.within, static_cast<long long>(visible), worst, x0 + static_cast<int>(at % static_cast<size_t>(w)) * step, y0 + static_cast<int>(at / static_cast<size_t>(w)) * step,
					apart > 0 ? sum / static_cast<double>(apart) : 0.0);
			held = held && over == 0;
			if (asked.wide < 1920 || asked.high < 1080) {
				// (Stage 517) by the points a pixel has: how many, how far in all, how many visibly
				const double most[] = { 0.0, 16.0, 32.0, 64.0, 128.0, 1.0e30 };
				double lie[6] = {}, lie_alone[6] = {};
				int64_t many[6] = {}, seen[6] = {}, seen_alone[6] = {};
				for (size_t p = 0; p + 2 < other.size(); p += 3) {
					const double e = eye(&other[p], &b.colours[k][p]);
					int c = 0;
					while (b.points[k][p / 3] > most[c]) {
						++c;
					}
					++many[c];
					lie[c] += e;
					seen[c] += e > lab::EYE_VISIBLE ? 1 : 0;
					const double plain = eye(&other[p], &b.alone[k][p]);
					lie_alone[c] += plain;
					seen_alone[c] += plain > lab::EYE_VISIBLE ? 1 : 0;
				}
				const char *const called[] = { "none", "to 16", "to 32", "to 64", "to 128", "more" };
				std::printf("pass %-8s %-6s %2zu by points:", sample.name, b.name, k);
				for (int c = 0; c < 6; ++c) {
					std::printf(" %s: %lld, %.0f (%lld visible), the estimate alone %.0f (%lld);", called[c], static_cast<long long>(many[c]), lie[c], static_cast<long long>(seen[c]), lie_alone[c], static_cast<long long>(seen_alone[c]));
				}
				std::printf("\n");
			}
		}
	}
	return held;
}

} // namespace

int pass_study(int argc, char **argv) {
	Asked asked;
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i];
		const auto value = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
		if (a == "--only") {
			asked.only = value();
		} else if (a == "--play") {
			asked.play = value();
		} else if (a == "--dump") {
			asked.dump = value();
		} else if (a == "--against") {
			asked.against = value();
		} else if (a == "--step") {
			asked.step = std::max(1, std::atoi(value().c_str()));
		} else if (a == "--every") {
			asked.every = std::max(1, std::atoi(value().c_str()));
		} else if (a == "--within") {
			asked.within = std::atof(value().c_str());
		} else if (a == "--fresh") {
			asked.fresh = true;
		} else if (a == "--unkept") {
			asked.unkept = true;
		} else if (a == "--truth") {
			asked.truth = true;
		} else if (a == "--limits") {
			asked.limits = true;
		} else if (a == "--scenes") {
			asked.scenes = true;
		} else if (a == "--idle") {
			asked.idle = true;
		} else if (a == "--turns") {
			asked.turns = true;
		} else if (a == "--rays") {
			asked.rays = std::atof(value().c_str());
		} else if (a == "--region") {
			if (std::sscanf(value().c_str(), "%d,%d,%d,%d", &asked.x, &asked.y, &asked.wide, &asked.high) != 4 || asked.x < 0 || asked.y < 0 || asked.wide < 1 || asked.high < 1 || asked.x + asked.wide > 1920 || asked.y + asked.high > 1080) {
				std::fprintf(stderr, "pass: --region X,Y,W,H: a part of the 1920 by 1080 screen\n");
				return 2;
			}
		} else if (a == "--level") {
			asked.level = std::atoi(value().c_str());
		} else if (a == "--lift" || a == "--lift-untagged") {
			asked.tagged = a == "--lift";
			asked.lift = value();
		} else if (a == "--lift-turns") {
			asked.lift_turns = std::max(1, std::atoi(value().c_str()));
		} else if (a == "--lower" || a == "--lower-tagged") {
			asked.retagged = a == "--lower-tagged";
			asked.lower = value();
		} else if (a == "--build" && i + 1 < argc && (std::string(argv[i + 1]) == "double" || std::string(argv[i + 1]) == "single")) {
			asked.build = value();
		} else {
			std::fprintf(stderr, "chem_tool study pass [--only NAME] [--step N] [--every N] [--dump DIR] [--against DIR] [--within X] [--truth] [--scenes] [--fresh] [--unkept] [--build double|single] [--idle] [--turns] [--rays POINTS] [--region X,Y,W,H] [--limits [--level N] [--lift MARK [--lift-turns N]] [--lower MARK]] [--play data/plays/FILE.json]\n  the plays:");
			for (const Sample &s : SAMPLES) {
				std::fprintf(stderr, " %s", s.name);
			}
			std::fprintf(stderr, "\n");
			return 2;
		}
	}
	if (!asked.play.empty()) {
		// any play of the repository, by its file: called by the file's name (what the study's own plays leave out is
		// tried so: tools/pass_coverage.py)
		std::string name = asked.play.substr(asked.play.find_last_of('/') + 1);
		name = name.substr(0, name.find('.'));
		return played(Sample{ name.c_str(), asked.play.c_str() }, asked) ? 0 : 1;
	}
	bool held = true, any = false;
	for (const Sample &s : SAMPLES) {
		if (!asked.only.empty() && asked.only != s.name) {
			continue;
		}
		any = true;
		held = played(s, asked) && held;
	}
	if (!any) {
		std::fprintf(stderr, "pass: no play is called %s\n", asked.only.c_str());
		return 2;
	}
	return held ? 0 : 1;
}
