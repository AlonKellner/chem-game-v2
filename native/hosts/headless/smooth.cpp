// chem_tool smooth (Stage 526, GAME_SPEC §12.8, §18 SM1; docs/TDD_526_SMOOTH.md): an experiment played as a person
// plays it and walked for what changes at once (lab/smooth.hpp): each frame that moves the picture by much played again
// from before it in halves, to a tick of the lab's clock.
#include "lab/colour.hpp"
#include "lab/drawable.hpp"
#include "lab/schema.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/verify.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

bool write_png(const std::string &path, int w, int h, const std::vector<uint8_t> &rgb); // (bent.cpp)

namespace {

// What changed at once as a picture: the truth of the screen about the tile, as it was and as it is, side by side
bool shot(const lab::SmoothFound &f, const lab::SmoothMeasure &measure, const std::string &path) {
	if (!f.before || !f.after) {
		return false;
	}
	const int w = std::min(192, measure.screen_w), h = std::min(160, measure.screen_h), gap = 8;
	const int x = std::clamp(f.move.x + measure.tile_px / 2 - w / 2, 0, measure.screen_w - w), y = std::clamp(f.move.y + measure.tile_px / 2 - h / 2, 0, measure.screen_h - h);
	// (the truth's picture is four bytes a pixel; the file's three)
	const std::vector<uint8_t> a = lab::optics_picture(*f.before, x, y, w, h), b = lab::optics_picture(*f.after, x, y, w, h);
	std::vector<uint8_t> both(static_cast<size_t>(2 * w + gap) * static_cast<size_t>(h) * 3, 255);
	for (int row = 0; row < h; ++row) {
		for (int col = 0; col < w; ++col) {
			const size_t from = (static_cast<size_t>(row) * static_cast<size_t>(w) + static_cast<size_t>(col)) * 4;
			const size_t left = (static_cast<size_t>(row) * static_cast<size_t>(2 * w + gap) + static_cast<size_t>(col)) * 3, right = left + static_cast<size_t>(w + gap) * 3;
			for (size_t c = 0; c < 3; ++c) {
				both[left + c] = a[from + c];
				both[right + c] = b[from + c];
			}
		}
	}
	return write_png(path, 2 * w + gap, h, both);
}

// And where on the screen: the screen as it is after, a pixel in four each way (a pixel's first frame), the tile boxed
bool shot_where(const lab::SmoothFound &f, const lab::SmoothMeasure &measure, const std::string &path) {
	if (!f.after) {
		return false;
	}
	const int step = 4, w = measure.screen_w / step, h = measure.screen_h / step;
	std::vector<uint8_t> out(static_cast<size_t>(w) * static_cast<size_t>(h) * 3, 0);
	std::vector<std::thread> threads;
	const int n = 6;
	for (int t = 0; t < n; ++t) {
		threads.emplace_back([&, t] {
			for (int y = t; y < h; y += n) {
				for (int x = 0; x < w; ++x) {
					double rgb[3];
					lab::smooth_first(*f.after, x * step + step / 2, y * step + step / 2, rgb);
					for (int c = 0; c < 3; ++c) {
						const double v = std::clamp(rgb[c] * static_cast<double>(f.after->exposure), 0.0, 1.0);
						out[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3 + static_cast<size_t>(c)] =
								static_cast<uint8_t>(std::lround(255.0 * (v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055)));
					}
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	const int x0 = std::clamp(f.move.x / step - 1, 0, w - 1), y0 = std::clamp(f.move.y / step - 1, 0, h - 1), x1 = std::clamp((f.move.x + measure.tile_px) / step, 0, w - 1),
			  y1 = std::clamp((f.move.y + measure.tile_px) / step, 0, h - 1);
	const auto red = [&](int x, int y) {
		uint8_t *p = &out[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 3];
		p[0] = 255;
		p[1] = p[2] = 0;
	};
	for (int x = x0; x <= x1; ++x) {
		red(x, y0);
		red(x, y1);
	}
	for (int y = y0; y <= y1; ++y) {
		red(x0, y);
		red(x1, y);
	}
	return write_png(path, w, h, out);
}

std::optional<std::string> text_of(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the item a scene's body is, by the lab's view ("" for none: a thing of the screen's own)
std::string named(const lab::OpticsScene &scene, int body, const lab::Lab &lab) {
	if (body < 0) {
		return "the wall";
	}
	for (const lab::ItemView &item : lab.view().items) {
		if (lab::optics_body(scene, item.id) == body) {
			return item.id;
		}
	}
	return "body " + std::to_string(body);
}

// (Stage 664) what drew a body: its item and its role (ui_compose's `who/role`, the scene's signature, IDS's x), or ""
std::string role_of(const lab::OpticsScene &scene, int body, const lab::Lab &lab) {
	if (body < 0 || scene.table.empty() || body >= static_cast<int>(scene.table[0])) {
		return "";
	}
	static const char *const roles[] = { "body", "button", "cap", "clamp", "collar", "face", "flame", "flame_inner", "flame_soot", "fuel", "handle", "head", "lamp", "leg left", "leg right", "outlet",
		"plunger", "port", "print", "probe cable 0", "probe cable 1", "probe cable 2", "probe cable 3", "probe cable 4", "probe cable 5", "probe handle", "probe ring 0", "probe ring 1", "probe ring 2",
		"probe ring 3", "probe ring 4", "probe ring 5", "sense port", "soot", "stand base", "stand rod", "steam", "stopcock", "stopper", "strip", "thermocouple", "time", "tube", "vapour", "wick" };
	for (const lab::ItemView &item : lab.view().items) {
		for (const char *role : roles) {
			if (lab::optics_part(scene, item.id + "/" + role) == body) { // (Stage 1636: and a viewer's probe's, Stage 42)
				return item.id + "/" + role;
			}
		}
	}
	return "";
}

} // namespace

// (Stage 1688) ID@A-B: its steps A to B alone (those before played and not looked at, and TAIL frames after B, so that what
// changes as the next step begins is the earlier part's), a walk too long for one runner cut in parts that are one together.
// chem_tool smooth ID... [--data DIR] [--shots DIR [--shots-from K] [--pictures N]] [--wait S] [--frames N] [--seconds S] [--tile PX] [--cell PX] [--moved E] [--most N] [--reach PX]
// [--scaling R] [--follow N] [--stride N] [--every] [--budget N] [--no-confirm] [--truth] [--json]: each experiment of DIR's catalogue (data/ where none is
// given) named, played as a person (at most N frames of the play; all of it where none) and walked. Exit 0 where
// nothing changed at once but what data/smooth.json declares and no frame's halving spent its budget; 1 where
// something did; 2 where a file or an argument is refused.
int smooth(int argc, char **argv) {
	std::filesystem::path data = "data";
	std::string shots;
	size_t shots_from = 0; // (Stage 652) the first change pictured: the walk's k-th (0: its first)
	std::vector<std::string> ids;
	lab::SmoothMeasure measure;
	double wait_s = 86400.0 * 7.0;
	long most_frames_asked = -1;
	double most_seconds = -1.0;
	int budget = 4096;
	size_t pictures = 6; // (Stage 588) the changes pictured: the first six, each a minute of the truth's
	bool as_json = false, dry = false;
	for (int i = 0; i < argc; ++i) {
		const bool more = i + 1 < argc;
		const auto is = [&](const char *name) { return std::strcmp(argv[i], name) == 0; };
		if (is("--data") && more) {
			data = argv[++i];
		} else if (is("--pictures") && more) {
			pictures = static_cast<size_t>(std::max(0, std::atoi(argv[++i]))); // (Stage 588: as many as asked)
		} else if (is("--shots") && more) {
			shots = argv[++i]; // (each change at once as a picture there: before and after, side by side)
		} else if (is("--shots-from") && more) {
			shots_from = static_cast<size_t>(std::max(0, std::atoi(argv[++i]))); // (Stage 652: a later change's picture)
		} else if (is("--wait") && more) {
			wait_s = std::atof(argv[++i]);
		} else if (is("--frames") && more) {
			most_frames_asked = std::atol(argv[++i]);
		} else if (is("--seconds") && more) {
			most_seconds = std::atof(argv[++i]); // (an experiment's walk for so long by the wall's clock, then what it found so far)
		} else if (is("--tile") && more) {
			measure.tile_px = std::atoi(argv[++i]);
		} else if (is("--cell") && more) {
			measure.cell_px = std::atoi(argv[++i]);
		} else if (is("--moved") && more) {
			measure.moved = std::atof(argv[++i]);
		} else if (is("--most") && more) {
			measure.most = std::atoi(argv[++i]);
		} else if (is("--reach") && more) {
			measure.reach_px = std::atoi(argv[++i]);
		} else if (is("--scaling") && more) {
			measure.scaling = std::atof(argv[++i]);
		} else if (is("--follow") && more) {
			measure.follow = std::atoi(argv[++i]); // (the tiles followed down at a time; 0: all)
		} else if (is("--stride") && more) {
			measure.stride = std::atoi(argv[++i]); // (the play's frames looked at in one, at most; 1: each)
		} else if (is("--every")) {
			measure.alike = false; // (every frame that moved the picture by much walked down, those like one found too)
		} else if (is("--budget") && more) {
			budget = std::atoi(argv[++i]);
		} else if (is("--no-confirm")) {
			measure.confirm = false;
		} else if (is("--truth")) {
			measure.pixel = lab::optics_truth;
			measure.confirm = false;
		} else if (is("--dry")) {
			dry = true; // (the play alone, nothing walked, each frame drawn as a host draws it: held to DL1, Stage 1778)
		} else if (is("--json")) {
			as_json = true;
		} else if (argv[i][0] == '-') {
			std::fprintf(stderr, "usage: chem_tool smooth ID... [--data DIR] [--wait S] [--frames N] [--seconds S] [--tile PX] [--cell PX] [--moved E] [--most N] [--reach PX] [--scaling R] [--follow N] [--stride N] [--every] [--budget N] "
								 "[--no-confirm] [--truth] [--shots DIR [--shots-from K] [--pictures N]] [--dry] [--json]\n");
			return 2;
		} else {
			ids.emplace_back(argv[i]);
		}
	}
	const std::optional<std::string> catalogue = text_of(data / "experiments.json");
	if (!catalogue) {
		std::fprintf(stderr, "chem_tool smooth: %s cannot be read\n", (data / "experiments.json").string().c_str());
		return 2;
	}
	// what is declared to change at once: each by a name the game knows
	std::vector<std::string> excluded;
	if (const std::optional<std::string> text = text_of(data / "smooth.json")) {
		std::string refused;
		std::vector<lab::SmoothExcluded> declared;
		if (!lab::smooth_excluded(*text, declared, refused)) {
			std::fprintf(stderr, "chem_tool smooth: %s: %s\n", (data / "smooth.json").string().c_str(), refused.c_str());
			return 2;
		}
		for (const lab::SmoothExcluded &e : declared) {
			excluded.push_back(e.id);
		}
	}
	const nlohmann::json doc = nlohmann::json::parse(*catalogue, nullptr, false);
	if (!doc.is_object() || !doc.contains("experiments")) {
		std::fprintf(stderr, "chem_tool smooth: the catalogue is not one\n");
		return 2;
	}
	nlohmann::json out = nlohmann::json::array();
	bool clean = true;
	struct Asked {
		std::string id;
		int half = 0;
		int from = 0, to = 0; // (Stage 1688) the steps walked (0: every one)
	};
	std::vector<Asked> asked; // (Stage 545) each experiment once, and once more for a pair's other half
	for (const std::string &id : ids) {
		Asked a{ id };
		if (const size_t at = id.find('@'); at != std::string::npos) {
			int used = 0;
			if (std::sscanf(id.c_str() + at, "@%d-%d%n", &a.from, &a.to, &used) != 2 || at + static_cast<size_t>(used) != id.size() || a.from < 1 || a.to < a.from) {
				std::fprintf(stderr, "chem_tool smooth: %s: steps are asked as ID@A-B\n", id.c_str());
				return 2;
			}
			a.id = id.substr(0, at);
		}
		asked.push_back(a);
	}
	for (size_t turn = 0; turn < asked.size(); ++turn) {
		const std::string id = asked[turn].id;
		const int half = asked[turn].half, from = asked[turn].from, to = asked[turn].to;
		constexpr int TAIL = 60;
		int tail = 0;
		const nlohmann::json *experiment = nullptr;
		for (const nlohmann::json &e : doc["experiments"]) {
			if (e.value("id", "") == id) {
				experiment = &e;
			}
		}
		if (experiment == nullptr || !experiment->contains("bench") || !(*experiment)["bench"].is_string()) {
			std::fprintf(stderr, "chem_tool smooth: no experiment %s with a bench\n", id.c_str());
			return 2;
		}
		// (Stage 695) one with no tutorial walked left to itself: the clock sped up, its own time watched (watch_s, 600 s
		// of the lab's where it names none)
		const bool guided = experiment->contains("tutorial") && (*experiment)["tutorial"].is_string();
		const std::optional<std::string> bench = text_of(data / experiment->value("bench", "")),
										 tutorial = guided ? text_of(data / (*experiment)["tutorial"].get<std::string>())
														   : std::optional<std::string>(lab::Pupil::watching_tutorial(experiment->value("title", id), experiment->value("watch_s", 600.0)));
		if (!bench || !tutorial) {
			std::fprintf(stderr, "chem_tool smooth: %s's files cannot be read\n", id.c_str());
			return 2;
		}
		std::string why;
		std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(*bench, *tutorial, true, why);
		if (!pupil) {
			std::fprintf(stderr, "chem_tool smooth: %s: %s\n", id.c_str(), why.c_str());
			return 2;
		}
		// the machine's clock, which the screens hold their budgets by, made one that goes on a quarter of a millisecond
		// each time it is asked: the same run each time, and a budget that ends (Stage 529: one that stood still through a
		// frame let the readout's colour reader send every ray it may at every frame, a third of the walk's time)
		double clock_ms = 0.0;
		const auto clock = [&clock_ms] { return clock_ms += 0.25; };
		pupil->ui->set_clock(clock);
		lab::SmoothScreen screen(*pupil->ui, [&] {
			std::string refused;
			std::unique_ptr<lab::Pupil> other = lab::Pupil::open(*bench, *tutorial, true, refused);
			std::unique_ptr<lab::Ui> ui = other ? std::move(other->ui) : nullptr;
			if (ui) {
				ui->set_clock(clock);
			}
			return ui;
		});
		screen.set_half(half);
		lab::SmoothWalk walk(screen, measure, excluded);
		walk.set_budget(budget);
		walk.keep_scenes(true);
		struct Named {
			std::string body;
			std::string role; // (Stage 664)
			int step = 0;
			std::string title;
		};
		struct Stepped {
			double screen_s = 0.0; // the walk's
			int step = 0;
			std::string title;
			double at_s = 0.0; // (Stage 1688) by the wall's clock: what each step's walk costs
		};
		std::vector<Stepped> stepped; // the tutorial's step as each frame began, where it changed (a frame is looked at later)
		double walked_s = 0.0;
		std::vector<Named> names;
		long frames = 0;
		long long drawn_polygons = 0; // (of --dry's frames)
		std::string undrawable; // (Stage 1778) the first polygon of the play Godot could not draw
		lab::set_drawable_fault([&undrawable](const std::string &fault) {
			if (undrawable.empty()) {
				undrawable = fault;
			}
			std::fprintf(stderr, "%s\n", fault.c_str());
		});
		struct Cost {
			int64_t samples = 0;
			double at = 0.0;
			int64_t walked = 0;
		};
		std::vector<Cost> costs; // (a study's: what each frame of the play cost)
		std::atomic<bool> stop{ false };
		int steps = 0; // (Stage 1688) the tutorial's: how far a walk cut by --seconds got, of how many
		double next_said_s = 600.0;
		const auto began = std::chrono::steady_clock::now();
		long most_frames = most_frames_asked;
		const auto name_found = [&](size_t from) {
			for (size_t k = from; k < walk.report().found.size(); ++k) {
				const lab::SmoothFound &f = walk.report().found[k];
				Named n;
				n.body = f.after && f.before ? named(f.move.body_after ? *f.after : *f.before, f.move.body, pupil->ui->lab()) : std::string();
				n.role = f.after && f.before ? role_of(f.move.body_after ? *f.after : *f.before, f.move.body, pupil->ui->lab()) : std::string();
				for (const Stepped &st : stepped) {
					if (st.screen_s <= f.screen_s + 1.0e-9) {
						n.step = st.step;
						n.title = st.title;
					}
				}
				names.push_back(std::move(n));
			}
		};
		pupil->on_frame = [&](double seconds) {
			const double at_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
			if (most_seconds >= 0.0 && most_frames < 0 && at_s > most_seconds) {
				most_frames = frames; // (the time is up: as many frames as were walked)
			}
			if (most_frames >= 0 && frames >= most_frames) {
				stop.store(true); // (Stage 1688: a wait under way ends too)
				pupil->ui->frame(seconds);
				return;
			}
			const int step_now = pupil->tutorial().step + 1;
			if (from > 0 && step_now < from) {
				screen.drop(screen.keep()); // (a place to be put at, as the walk's own frames make: nothing before it is played again)
				screen.frame(seconds);
				return;
			}
			if (to > 0 && step_now > to && ++tail > TAIL) {
				stop.store(true);
				pupil->ui->frame(seconds);
				return;
			}
			++frames;
			const size_t found_before = walk.report().found.size();
			if (dry) {
				pupil->ui->frame(seconds);
				drawn_polygons += static_cast<long long>(std::count_if(pupil->ui->draw().commands.begin(), pupil->ui->draw().commands.end(), [](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Polygon; }));
				return;
			}
			const lab::TutorialView &now = pupil->tutorial();
			steps = now.steps;
			if (as_json && at_s > next_said_s) { // (Stage 1688) a long walk says how far it is, every ten minutes
				std::fprintf(stderr, "%s: %.0f s: step %d of %d, %.1f s of the screen's\n", id.c_str(), at_s, now.step + 1, steps, walked_s);
				next_said_s = at_s + 600.0;
			}
			if (stepped.empty() || stepped.back().step != now.step + 1) {
				stepped.push_back({ walked_s, now.step + 1, now.title, at_s });
			}
			const int64_t samples_before = walk.report().samples, walked_before = walk.report().frames;
			walk.frame(seconds);
			walked_s += seconds;
			costs.push_back({ walk.report().samples - samples_before, pupil->screen_s, walk.report().frames - walked_before });
			name_found(found_before);
		};
		pupil->stop = &stop;
		int gestures = 0;
		const bool played = lab::play_as_person(*pupil, wait_s, why, &gestures, [&](int, const std::string &) {
			if (most_frames >= 0 && frames >= most_frames) {
				stop.store(true);
			}
		});
		const size_t found_before = walk.report().found.size();
		walk.finish();
		name_found(found_before);
		const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count();
		const lab::SmoothReport &r = walk.report();
		const std::string verdict = lab::check_SM1(r);
		lab::set_drawable_fault({});
		clean = clean && verdict.empty() && screen.failure().empty() && (!dry || undrawable.empty());
		if (screen.halved() && half == 0) {
			asked.insert(asked.begin() + static_cast<std::ptrdiff_t>(turn) + 1, Asked{ id, 1, from, to });
		}
		const char *const which = !screen.halved() ? "" : half == 0 ? "the real lab" : "the ideal lab";
		nlohmann::json one{ { "id", id }, { "half", which }, { "shown", r.shown }, { "played", played || stop.load() }, { "why", played || stop.load() ? "" : why }, { "screen_s", pupil->screen_s }, { "frames", r.frames }, { "refined", r.refined },
			{ "large", r.large }, { "replayed", screen.replayed() }, { "again", r.again }, { "samples", r.samples }, { "on_displays", r.on_displays }, { "on_lamps", r.on_lamps }, { "confirmed", r.confirmed }, { "estimate_only", r.estimate_only }, { "unresolved", r.unresolved }, { "unplaced", r.unplaced },
			{ "violations", r.violations() }, { "seconds", took }, { "found", nlohmann::json::array() } };
		if (to > 0) {
			one["part"] = { from, to };
		}
		one["steps_at"] = nlohmann::json::array();
		for (const Stepped &st : stepped) {
			one["steps_at"].push_back({ st.step, std::round(st.at_s) });
		}
		if (stop.load() && tail <= TAIL) { // (Stage 1688) what came after this was not looked at: no clean walk
			one["cut"] = { { "step", stepped.empty() ? 0 : stepped.back().step }, { "steps", steps }, { "walked_s", walked_s } };
		}
		if (r.no_numbers > 0) { // (Stage 1738)
			one["no_numbers"] = r.no_numbers;
			one["no_number"] = r.no_number;
		}
		for (size_t k = 0; k < r.found.size(); ++k) {
			const lab::SmoothFound &f = r.found[k];
			one["found"].push_back({ { "screen_s", f.screen_s }, { "lab_s", f.lab_s }, { "frame_ns", f.frame_s * 1.0e9 }, { "samples", f.move.samples }, { "eye", f.move.eye }, { "tiles", f.move.tiles },
					{ "x", f.move.x }, { "y", f.move.y }, { "body", k < names.size() ? names[k].body : "" }, { "role", k < names.size() ? names[k].role : "" }, { "step", k < names.size() ? names[k].step : 0 },
					{ "title", k < names.size() ? names[k].title : "" }, { "alike", f.alike }, { "causes", f.causes }, { "excluded", f.excluded } });
		}
		if (!as_json) {
			std::printf("%s%s%s: %ld frames of the play (%.1f s of the screen's, %d gestures%s), %lld walked, %lld of them the halvings'; %lld moved the picture by much; "
						"%lld samples read, %lld frames played again to stand where a hand was at work; %.1f s\n",
					id.c_str(), *which != 0 ? ", " : "", which, frames, pupil->screen_s, gestures, played ? "" : stop.load() ? ", stopped" : (", failed: " + why).c_str(), static_cast<long long>(r.frames), static_cast<long long>(r.refined),
					static_cast<long long>(r.large), static_cast<long long>(r.samples), static_cast<long long>(screen.replayed()), took);
			std::printf("  its time: %.1f s reading by the estimate, %.1f s by the truth, the rest playing\n", r.read_s, r.truth_s);
			for (const nlohmann::json &f : one["found"]) {
				std::printf("  %s at %.6f s (the lab's %.6f s), step %d (%s): %s, %d samples of the tile at (%d, %d) by up to %.1f, %d tiles in all, in a frame of %.1f ns%s\n",
						f["excluded"].get<std::string>().empty() ? "AT ONCE" : ("excluded (" + f["excluded"].get<std::string>() + ")").c_str(), f["screen_s"].get<double>(), f["lab_s"].get<double>(),
						f["step"].get<int>(), f["title"].get<std::string>().c_str(), (f["body"].get<std::string>() + (f["role"].get<std::string>().empty() ? "" : " (" + f["role"].get<std::string>() + ")")).c_str(), f["samples"].get<int>(), f["x"].get<int>(), f["y"].get<int>(),
						f["eye"].get<double>(), f["tiles"].get<int>(), f["frame_ns"].get<double>(),
						f["alike"].get<int64_t>() > 0 ? ("; and " + std::to_string(f["alike"].get<int64_t>()) + " frames after it alike, not walked down").c_str() : "");
			}
			if (!shots.empty()) {
				std::filesystem::create_directories(shots);
				for (size_t k = shots_from; k < r.found.size() && k - shots_from < pictures; ++k) { // (PICTURES of them from --shots-from: each a minute of the truth's)
					char name[96];
					std::snprintf(name, sizeof name, "%s_%02d_%.3fs.png", id.c_str(), static_cast<int>(k + 1), r.found[k].screen_s);
					const std::string path = (std::filesystem::path(shots) / name).string();
					std::printf("  %s %s\n", shot(r.found[k], measure, path) ? "pictured:" : "no picture:", path.c_str());
					std::snprintf(name, sizeof name, "%s_%02d_where.png", id.c_str(), static_cast<int>(k + 1));
					shot_where(r.found[k], measure, (std::filesystem::path(shots) / name).string());
				}
			}
			if (r.on_displays > 0) {
				std::printf("  %lld samples that differed on displays not judged (declared: displays)\n", static_cast<long long>(r.on_displays));
			}
			if (r.on_lamps > 0) { // (Stage 1466)
				std::printf("  %lld samples that differed on indicator lamps not judged (declared: indicator_lamps)\n", static_cast<long long>(r.on_lamps));
			}
			if (r.estimate_only > 0) {
				std::printf("  %lld shortest frames the estimate found and the truth did not\n", static_cast<long long>(r.estimate_only));
			}
			if (r.afresh > 0) {
				std::printf("  %lld shortest frames that moved the picture only between two screens' drawings of one place\n", static_cast<long long>(r.afresh));
			}
			for (const auto &u : r.unresolved_at) {
				std::printf("  UNRESOLVED at %.6f s: a frame of %.3g s %s\n", u.first, u.second, r.unplaced > 0 ? "whose halving did not come out (its budget spent, or no screen could be placed before it)" : "whose halving spent its budget");
			}
			if (!screen.failure().empty()) {
				std::printf("  a screen could not be placed: %s\n", screen.failure().c_str());
			}
			std::printf("  %s\n", dry ? "nothing walked" : verdict.empty() ? "SM1 holds" : verdict.c_str());
			if (dry) {
				std::printf("  %ld frames drawn, %lld polygons: %s\n", frames, drawn_polygons, undrawable.empty() ? "DL1 holds" : undrawable.c_str());
			}
			if (std::getenv("LAB_SMOOTH_STUDY") != nullptr) {
				for (size_t k = 0; k < r.found.size() && k < 24; ++k) { // (what differed of itself in its shortest frame: SmoothMove::differ)
					std::printf("  found %zu differs in:", k + 1);
					for (const auto &[body, kinds] : r.found[k].move.differ) {
						std::printf(" %g:%llu", static_cast<double>(body), static_cast<unsigned long long>(kinds));
					}
					std::printf("\n");
				}
				// what each found's two scenes differ by, body by body: its rectangle's move and its other numbers
				namespace L = lab::optics_layout;
				for (size_t k = 0; k < r.found.size() && k < 3; ++k) {
					const lab::SmoothFound &f = r.found[k];
					if (!f.before || !f.after || f.before->table.empty() || f.after->table.empty()) {
						continue;
					}
					{
						// which of the scene's other tables differ, and by how much at most
						const auto most = [](const auto &x, const auto &y) {
							double m = x.size() != y.size() ? -1.0 : 0.0;
							for (size_t i = 0; i < x.size() && i < y.size(); ++i) {
								m = std::max(m, std::fabs(static_cast<double>(x[i]) - static_cast<double>(y[i])));
							}
							return m;
						};
						std::printf("  found %zu, its tables' most (-1: another size): lies %.3g, shapes %.3g, rows %.3g, lines %.3g, images %.3g, wall %.3g, drawn %.3g, lights %.3g; sections %zu and %zu; "
									"phase %g and %g, span %g and %g, exposure %g and %g\n",
								k + 1, most(f.before->lies, f.after->lies), most(f.before->shapes_exact, f.after->shapes_exact), most(f.before->rows, f.after->rows), most(f.before->lines, f.after->lines),
								most(f.before->images, f.after->images), most(f.before->wall, f.after->wall), most(f.before->drawn, f.after->drawn), most(f.before->lights, f.after->lights),
								f.before->sections.size(), f.after->sections.size(), static_cast<double>(f.before->phase), static_cast<double>(f.after->phase), static_cast<double>(f.before->phase_span),
								static_cast<double>(f.after->phase_span), static_cast<double>(f.before->exposure), static_cast<double>(f.after->exposure));
					}
					{
						// the tile most moved, read by the truth in the two scenes and in mixtures of them: what the truth's
						// difference comes from
						const auto read = [&](const lab::OpticsScene &scene) {
							std::vector<lab::CieLab> out;
							for (int j = 0; j < 8; ++j) {
								for (int i = 0; i < 8; ++i) {
									double rgb[3];
									lab::optics_truth(scene, f.move.x + i * 4 + ((i - j) % 4 + 4) % 4, f.move.y + j * 4 + (i + j + 1) % 4, rgb);
									out.push_back(lab::shown(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
											0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] }));
								}
							}
							return out;
						};
						const auto apart = [&](const std::vector<lab::CieLab> &x, const std::vector<lab::CieLab> &y) {
							int n = 0;
							for (size_t i = 0; i < x.size(); ++i) {
								n += lab::eye_difference(x[i], y[i]) > 4.0 ? 1 : 0;
							}
							return n;
						};
						lab::OpticsScene again = *f.before, rows = *f.before, lies = *f.before, table = *f.before;
						rows.rows = f.after->rows;
						lies.lies = f.after->lies;
						lies.shapes = f.after->shapes;
						lies.shapes_exact = f.after->shapes_exact;
						table.table = f.after->table;
						const std::vector<lab::CieLab> a = read(*f.before);
						std::printf("  found %zu, samples of its tile the truth moves: the same scene again %d, the scene after %d, with the rows after alone %d, the lies and shapes alone %d, the table alone %d\n", k + 1,
								apart(a, read(again)), apart(a, read(*f.after)), apart(a, read(rows)), apart(a, read(lies)), apart(a, read(table)));
						for (size_t i = 0; i < f.before->lies.size() && i < f.after->lies.size(); ++i) {
							if (f.before->lies[i] != f.after->lies[i] && (i % 60 < 28 || i % 60 > 37)) {
								std::printf("    lie %zu.%zu: %.12g -> %.12g\n", i / 60, i % 60, f.before->lies[i], f.after->lies[i]);
							}
						}
						for (size_t i = 0; i < static_cast<size_t>(L::HEADER_VECS) * 4 && i < f.before->table.size() && i < f.after->table.size(); ++i) {
							if (f.before->table[i] != f.after->table[i]) {
								std::printf("    header %zu.%zu: %.9g -> %.9g\n", i / 4, i % 4, static_cast<double>(f.before->table[i]), static_cast<double>(f.after->table[i]));
							}
						}
						int shown_rows = 0;
						for (size_t i = 0; i < f.before->rows.size() && i < f.after->rows.size() && shown_rows < 8; ++i) {
							if (f.before->rows[i] != f.after->rows[i]) {
								std::printf("    row value %zu (set %zu, row %zu, at %zu): %.9g -> %.9g\n", i, i / (static_cast<size_t>(L::ROWS_PER_SET) * L::ROW), i % (static_cast<size_t>(L::ROWS_PER_SET) * L::ROW) / L::ROW,
										i % L::ROW, static_cast<double>(f.before->rows[i]), static_cast<double>(f.after->rows[i]));
								++shown_rows;
							}
						}
					}
					std::printf("  found %zu, its scenes:", k + 1);
					const int count = static_cast<int>(std::min(f.before->table[0], f.after->table[0]));
					for (int body = 0; body < count && body < L::MAX_BODIES; ++body) {
						const float *p = &f.before->table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4], *q = &f.after->table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
						std::string others;
						for (int i = 4; i < L::BODY_VECS * 4; ++i) {
							if (p[i] != q[i] && i != L::SET * 4 && others.size() < 60) {
								char part[48];
								std::snprintf(part, sizeof part, " %d.%d %+.3g", i / 4, i % 4, static_cast<double>(q[i] - p[i]));
								others += part;
							}
						}
						if (p[0] != q[0] || p[1] != q[1] || p[2] != q[2] || p[3] != q[3] || !others.empty()) {
							std::printf(" [body %d (form %d, %.0fx%.0f) moved %+.4f, %+.4f, grew %+.4f, %+.4f;%s]", body, static_cast<int>(q[L::FORM * 4]), static_cast<double>(q[2]), static_cast<double>(q[3]),
									static_cast<double>(q[0] - p[0]), static_cast<double>(q[1] - p[1]), static_cast<double>(q[2] - p[2]), static_cast<double>(q[3] - p[3]), others.c_str());
						}
					}
					std::printf("\n");
				}
				std::sort(costs.begin(), costs.end(), [](const Cost &a, const Cost &b) { return a.samples > b.samples; });
				int64_t none = 0;
				for (const Cost &c : costs) {
					none += c.samples == 0 ? 1 : 0;
				}
				std::printf("  %lld frames read nothing; the dearest:\n", static_cast<long long>(none));
				for (size_t k = 0; k < costs.size() && k < 12; ++k) {
					std::printf("    %.3f s: %lld samples in %lld frames walked\n", costs[k].at, static_cast<long long>(costs[k].samples), static_cast<long long>(costs[k].walked));
				}
				for (const auto &[reason, n] : lab::smooth_reasons()) {
					std::printf("  read for %s: %lld\n", reason.c_str(), static_cast<long long>(n));
				}
			}
		}
		out.push_back(std::move(one));
	}
	if (as_json) {
		std::printf("%s\n", out.dump(1).c_str());
	}
	return clean ? 0 : 1;
}
