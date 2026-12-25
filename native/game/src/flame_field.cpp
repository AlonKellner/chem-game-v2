// A flame's fields (GAME_SPEC §12.5, A flame's fields; Stage 313): the ladders chem_flamegen made, read at a
// parameter (Stage 481: its solver apart, lab/flame_solve.cpp).
#include "lab/flame_field.hpp"
#include "chem/math.hpp"
#include "chem/optics.hpp"

#include "lab/flame_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

namespace lab::flame_field {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

} // namespace

// ---- the solver at data/flame.json's own data (Stage 481: lab/flame_solve.cpp, its data given)

const Data &data() {
	static const Data d = data_of(lab::flame::FLAME_JSON);
	return d;
}
// (Stage 587) the spirit burner's other fuels' makes, and whether a kind is one
const std::vector<SpiritMake> &spirits() {
	static const std::vector<SpiritMake> all = spirit_makes(lab::flame::FLAME_JSON);
	return all;
}
bool spirit_fuel_of(const std::string &kind) {
	return spirit_make(spirits(), kind) != nullptr;
}

// (Stage 595) a head's grid of holes, read of its "field" object's "grid" and its hole's "bore_mm"
const Grid *grid_of(const std::string &kind) {
	static const std::map<std::string, Grid> grids = [] {
		std::map<std::string, Grid> out;
		const nlohmann::json field = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field");
		for (const auto &[name, k] : field.items()) {
			if (!k.is_object() || !k.contains("grid")) {
				continue;
			}
			Grid g;
			g.head_m = k.at("grid").at("head_mm").get<double>() * 1e-3;
			g.pitch_m = k.at("grid").at("pitch_mm").get<double>() * 1e-3;
			g.hole_m = k.at("bore_mm").get<double>() * 1e-3;
			// a hole is in the head where its farthest corner is: its middle within the head's radius less half its diagonal
			const double within = 0.5 * g.head_m - 0.5 * g.hole_m * std::sqrt(2.0);
			const int most = static_cast<int>(within / g.pitch_m) + 1;
			for (int i = -most; i <= most; ++i) {
				int n = 0;
				for (int j = -most; j <= most; ++j) {
					n += std::sqrt(static_cast<double>(i * i + j * j)) * g.pitch_m <= within ? 1 : 0;
				}
				if (n > 0) {
					g.columns.emplace_back(i * g.pitch_m, n);
					g.holes += n;
					g.reach_m = std::max(g.reach_m, std::abs(i * g.pitch_m));
				}
			}
			out.emplace(name, std::move(g));
		}
		return out;
	}();
	const auto found = grids.find(kind);
	return found != grids.end() ? &found->second : nullptr;
}

Rung tiled(const Grid &g, const Rung &hole) {
	// its hole's box as its light stands: the solver's box reaches where any channel passes 1 % of its own most, so a
	// trace of soot in a premixed hole (a millionth of its light and less) stretches it as far as it drifts; here a
	// channel counts only where it holds 1 % of the brightest's light, its top a tenth over its last such row (a floor's
	// box its floor's)
	double crop = 1.0;
	if (!(hole.floor > 0.0)) {
		std::array<double, CHANNELS> peak{};
		for (const int c : { INNER, MANTLE, SOOT }) {
			for (int k = 0; k < GRID_X * GRID_Z; ++k) {
				peak[static_cast<size_t>(c)] = std::max(peak[static_cast<size_t>(c)], static_cast<double>(hole.mean[static_cast<size_t>(k * CHANNELS + c)]));
			}
		}
		const double brightest = std::max({ peak[INNER], peak[MANTLE], peak[SOOT] });
		int top = 0;
		for (const int c : { INNER, MANTLE, SOOT }) {
			const double most = peak[static_cast<size_t>(c)];
			if (!(most > 0.01 * brightest)) {
				continue;
			}
			for (int j = 0; j < GRID_Z; ++j) {
				for (int i = 0; i < GRID_X; ++i) {
					top = hole.at(i, j, c) > 0.01 * most ? std::max(top, j + 1) : top;
				}
			}
		}
		crop = top > 0 ? std::min(1.0, 1.1 * top / GRID_Z) : 1.0;
	}
	Rung o;
	o.param = hole.param;
	o.height_m = hole.height_m * crop;
	o.floor = hole.floor;
	o.stoichiometric_m = hole.stoichiometric_m;
	o.steps = hole.steps;
	o.soot_ppm = hole.soot_ppm;
	o.soot_ppm_cm2 = hole.soot_ppm_cm2 * g.holes;
	o.soot_from_m = hole.soot_from_m;
	o.soot_k = hole.soot_k;
	o.half_width_m = g.reach_m + hole.half_width_m;
	// (its many small flames, out of step with one another, drawn still: o.wave none, o.flicker_hz none)
	const double hw = hole.half_width_m;
	for (int j = 0; j < GRID_Z; ++j) {
		const double up = (j + 0.5) / GRID_Z * crop; // (of its hole's box)
		// a merged gas's: of one flame's columns at this height, the disc as wide and as bright at its middle that holds
		// as much (a top hat of radius a: its column at its middle 2 a e, its columns across it pi a^2 e)
		std::array<double, CHANNELS> e{}, a{};
		for (const int c : { MANTLE, SOOT, HOT, GLOW }) { // (Stage 1293: and its burner's stream, glowing, one gas)
			double all = 0.0;
			for (int i = 0; i < GRID_X; ++i) {
				all += 2.0 * read_grid(hole.mean, c, (i + 0.5) / GRID_X, up) * hw / GRID_X;
			}
			const double middle = read_grid(hole.mean, c, 0.5 / GRID_X, up);
			if (middle > 0.0 && all > 0.0) {
				a[static_cast<size_t>(c)] = 2.0 * all / (PI * middle);
				e[static_cast<size_t>(c)] = middle / (2.0 * a[static_cast<size_t>(c)]);
			}
		}
		for (int i = 0; i < GRID_X; ++i) {
			const double x = (i + 0.5) / GRID_X * o.half_width_m;
			for (int c = 0; c < CHANNELS; ++c) {
				double sum = 0.0;
				for (const auto &[xk, n] : g.columns) {
					sum += n * read_grid(hole.mean, c, (x - xk) / hw, up);
				}
				if (c != INNER && e[static_cast<size_t>(c)] > 0.0) {
					const double r = g.reach_m + a[static_cast<size_t>(c)];
					sum = std::min(sum, e[static_cast<size_t>(c)] * 2.0 * std::sqrt(std::max(r * r - x * x, 0.0)));
				}
				o.mean[static_cast<size_t>((j * GRID_X + i) * CHANNELS + c)] = static_cast<float>(sum);
			}
		}
	}
	// (Stage 538) the soot under a floor, in rings a hole's radius wide: one gas over the head, each ring of it as much as
	// one flame holds over its own share of the head (a disc of a pitch's square's area), none past the head's flames
	const double ring = 0.5 * g.hole_m, own = g.pitch_m / std::sqrt(PI);
	double held = 0.0, area = 0.0;
	for (int s = 0; s < 64; ++s) {
		const double rr = (s + 0.5) / 64.0 * own, at = rr / ring - 0.5;
		const auto i = static_cast<size_t>(std::clamp(at, 0.0, static_cast<double>(UNDER - 2)));
		const double t = std::clamp(at - static_cast<double>(i), 0.0, 1.0);
		held += ((1.0 - t) * hole.soot_under[i] + t * hole.soot_under[i + 1]) * rr;
		area += rr;
	}
	for (size_t s = 0; s < static_cast<size_t>(UNDER); ++s) {
		o.soot_under[s] = (static_cast<double>(s) + 0.5) * ring <= g.reach_m + ring ? static_cast<float>(held / area) : 0.0f;
	}
	return o;
}

Stream bunsen(Point p) { return bunsen(data(), p.gas, p.air); }
Stream spirit(double share) { return spirit(data(), share); }
Rung solve(const Stream &s, double param, double floor_m) { return solve(data(), s, param, floor_m); }
double quench_share(double from_wall_m) { return quench_share(data(), from_wall_m); }
double flame_speed(double phi) { return flame_speed(data(), phi); }

// ---- the ladders, read

#include "lab/flame_field_built.inc"

// (Stage 488) whether a rung is drawn puffing: its first harmonics hold `cycle_held` of its fluctuation or more (the
// solver keeps a cycle wherever it finds one; less is not a cycle that repeats, and it is drawn still)
bool puffs(const Rung &r) {
	static const double held = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at("cycle_held").get<double>();
	return r.flicker_hz > 0.0 && r.captured.size() >= static_cast<size_t>(HARMONICS) && r.captured[HARMONICS - 1] >= held;
}

std::vector<Kind> built() {
	std::vector<Kind> k;
	built_kinds(k);
	return k;
}

const std::vector<Kind> &table() {
	static const std::vector<Kind> kinds = [] {
		std::vector<Kind> k;
		built_kinds(k);
		for (Kind &kind : k) {
			const auto settle = [](Rung &r) {
				if (!puffs(r)) {
					r.wave = {};
				}
				// (Stage 498) a light is never under nought, so no harmonic of it swings by more than twice its mean; where the
				// solver's column is next to nothing it did, and the pass, which draws a puff as its column over its mean, drew
				// a block of light beside the flame
				for (size_t i = 0; i < r.mean.size(); ++i) {
					const double most = 2.0 * std::max(0.0, static_cast<double>(r.mean[i]));
					for (size_t n = 0; n < static_cast<size_t>(HARMONICS); ++n) {
						float &c = r.wave[2 * n][i], &q = r.wave[2 * n + 1][i];
						const double swing = std::sqrt(static_cast<double>(c) * c + static_cast<double>(q) * q);
						if (swing > most) {
							c = static_cast<float>(c * (most / swing));
							q = static_cast<float>(q * (most / swing));
						}
						// (Stage 535) its soot is a thin shell that a puff carries past, a short flash at a place: cut off after three
						// harmonics, it rang, a puff drawn as a stack of discs. Each harmonic less than the one before (Fejer's
						// means: of a light never under nought, never under nought)
						if (i % static_cast<size_t>(CHANNELS) == static_cast<size_t>(SOOT)) {
							const float keeps = 1.0f - static_cast<float>(n + 1) / static_cast<float>(HARMONICS + 1);
							c *= keeps;
							q *= keeps;
						}
					}
				}
			};
			std::for_each(kind.rungs.begin(), kind.rungs.end(), settle);
			for (std::vector<Rung> &list : kind.floors) {
				std::for_each(list.begin(), list.end(), settle);
			}
		}
		// (Stage 523) the sides into their burner, each with the line's rung where the two meet: its first airs' least gas, or
		// its last's wide open
		std::vector<Kind> burners;
		for (Kind &kind : k) {
			if (kind.toward == 0.0) {
				burners.push_back(std::move(kind));
				continue;
			}
			Kind &of = burners.back();
			const auto meet = [&kind](std::vector<Rung> &mine, const std::vector<Rung> &line) {
				kind.toward < 0.0 ? mine.insert(mine.begin(), line.front()) : mine.insert(mine.end(), line.back());
			};
			meet(kind.rungs, of.rungs);
			for (size_t n = 0; n < kind.floors.size(); ++n) {
				meet(kind.floors[n], of.floors[n]);
			}
			of.sides.push_back(std::move(kind));
		}
		for (Kind &kind : burners) {
			std::sort(kind.sides.begin(), kind.sides.end(), [](const Kind &a, const Kind &b) { return a.toward < b.toward; });
			// (Stage 595) a head's grid: its hole's flame over every hole
			if (const Grid *g = grid_of(kind.name)) {
				// (Stage 640) each tiled rung made on the heap (tiled's result made there, no temporary), then copied in:
				// under ASan each temporary Rung (86 KB) kept a slot of its own, 173 KB of a worker thread's 512 KB
				const auto tile = [g](Kind &of) {
					const auto one = [g](Rung &r) {
						const std::unique_ptr<Rung> t(new Rung(tiled(*g, r)));
						r = *t;
					};
					std::for_each(of.rungs.begin(), of.rungs.end(), one);
					for (std::vector<Rung> &list : of.floors) {
						std::for_each(list.begin(), list.end(), one);
					}
				};
				tile(kind);
				std::for_each(kind.sides.begin(), kind.sides.end(), tile);
			}
		}
		return burners;
	}();
	return kinds;
}

const std::vector<Check> &checks() {
	static const std::vector<Check> all = [] {
		std::vector<Check> c;
		std::vector<SootMeasure> soot;
		built_checks(c, soot);
		return c;
	}();
	return all;
}

const std::vector<SootMeasure> &soot_measures() {
	static const std::vector<SootMeasure> all = [] {
		std::vector<Check> c;
		std::vector<SootMeasure> soot;
		built_checks(c, soot);
		return soot;
	}();
	return all;
}

const Kind *kind(const std::string &name) {
	for (const Kind &k : table()) {
		if (k.name == name) {
			return &k;
		}
	}
	return nullptr;
}

double Field::read(int c, double across, double up) const { return read_grid(grid, c, across, up); }

double Field::total(int c) const {
	double s = 0.0;
	for (int z = 0; z < GRID_Z; ++z) {
		for (int x = 0; x < GRID_X; ++x) {
			s += at(x, z, c);
		}
	}
	return s / (GRID_X * GRID_Z);
}

namespace {

// (Stage 559) a list of rungs' box alone, read at a parameter as at_rungs reads its field
Box box_rungs(const std::vector<Rung> &r, double param) {
	if (r.empty()) {
		return {};
	}
	size_t hi = 0;
	while (hi < r.size() && r[hi].param < param) {
		++hi;
	}
	if (hi == 0 || hi == r.size()) {
		const Rung &e = r[hi == 0 ? 0 : r.size() - 1];
		const double scale = hi == 0 ? std::clamp(param / e.param, 0.0, 1.0) : 1.0;
		return { e.half_width_m * scale, e.height_m * scale };
	}
	const Rung &a = r[hi - 1], &b = r[hi];
	const double t = (param - a.param) / (b.param - a.param);
	return { a.half_width_m + t * (b.half_width_m - a.half_width_m), a.height_m + t * (b.height_m - a.height_m) };
}

// t of the way from a to b, each by its own share: a + t (b - a) loses a b far dimmer than a (a float's difference), and
// a cell whose mean was lost while its harmonics were not was drawn at their ratio, a black or cyan speck beside the
// flame (Stage 523). By shares a mix of lights never under nought is never under nought, each harmonic within twice its mean
float between(float a, float b, double t) {
	return static_cast<float>((1.0 - t) * static_cast<double>(a) + t * static_cast<double>(b));
}

// (Stage 640) a field made nought where it is (a Field{} would be a temporary of its size on the stack)
void cleared(Field &f) {
	f.half_width_m = f.height_m = 0.0;
	f.grid.fill(0.0f);
	for (auto &w : f.wave) {
		w.fill(0.0f);
	}
	f.soot_under.fill(0.0f);
}

// a list of rungs (by their parameter, rising) read at a parameter, into F (Stage 640: written where it is, every member)
void at_rungs(const std::vector<Rung> &r, double param, Field &f) {
	cleared(f);
	if (r.empty()) {
		return;
	}
	size_t hi = 0;
	while (hi < r.size() && r[hi].param < param) {
		++hi;
	}
	if (hi == 0 || hi == r.size()) {
		// beyond its ladder: its end's; below its first, shrunk to nothing toward nought (its columns as its box)
		const Rung &e = r[hi == 0 ? 0 : r.size() - 1];
		const double scale = hi == 0 ? std::clamp(param / e.param, 0.0, 1.0) : 1.0;
		f.half_width_m = e.half_width_m * scale;
		f.height_m = e.height_m * scale;
		for (size_t i = 0; i < f.soot_under.size(); ++i) {
			f.soot_under[i] = static_cast<float>(e.soot_under[i] * scale);
		}
		for (size_t i = 0; i < f.grid.size(); ++i) {
			f.grid[i] = static_cast<float>(e.mean[i] * scale);
			for (int w = 0; w < WAVES; ++w) {
				f.wave[static_cast<size_t>(w)][i] = static_cast<float>(e.wave[static_cast<size_t>(w)][i] * scale);
			}
		}
		return;
	}
	const Rung &a = r[hi - 1], &b = r[hi];
	const double t = (param - a.param) / (b.param - a.param);
	f.half_width_m = a.half_width_m + t * (b.half_width_m - a.half_width_m);
	f.height_m = a.height_m + t * (b.height_m - a.height_m);
	for (size_t i = 0; i < f.soot_under.size(); ++i) {
		f.soot_under[i] = between(a.soot_under[i], b.soot_under[i], t);
	}
	for (size_t i = 0; i < f.grid.size(); ++i) {
		f.grid[i] = between(a.mean[i], b.mean[i], t);
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			f.wave[w][i] = between(a.wave[w][i], b.wave[w][i], t);
		}
	}
}

// two fields of one burner mixed: t of the way from a to b, their boxes and their grids, into F (not A or B; every member)
void mixed(const Field &a, const Field &b, double t, Field &f) {
	f.half_width_m = a.half_width_m + t * (b.half_width_m - a.half_width_m);
	f.height_m = a.height_m + t * (b.height_m - a.height_m);
	for (size_t i = 0; i < f.soot_under.size(); ++i) {
		f.soot_under[i] = between(a.soot_under[i], b.soot_under[i], t);
	}
	for (size_t i = 0; i < f.grid.size(); ++i) {
		f.grid[i] = between(a.grid[i], b.grid[i], t);
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			f.wave[w][i] = between(a.wave[w][i], b.wave[w][i], t);
		}
	}
}

} // namespace

namespace {

// a burner's field free (`floor` under 0) or under its floor of that number
const std::vector<Rung> &list_of(const Kind &k, int floor) { return floor < 0 ? k.rungs : k.floors[static_cast<size_t>(floor)]; }

// (Stage 523) the two ladders a flame lies between, at its air: the line alone (`b` none), or `t` of the way from a to b,
// shrunk by `scale`
struct Place {
	const std::vector<Rung> *a = nullptr, *b = nullptr;
	double air = 0.0, t = 0.0, scale = 1.0;
};

Place place_of(const Kind &k, Point p, int floor) {
	const std::vector<Rung> &line = list_of(k, floor);
	if (p.gas == p.air || k.sides.empty() || line.empty()) {
		return { &line, nullptr, p.air };
	}
	// (Stage 523) within the airs and gases solved: its air at least the line's first, its gas so too (a flame of less gas
	// that one shrunk, as the line's under its first rung)
	const double least = line.front().param, air = std::clamp(p.air, least, 1.0), gas = std::clamp(p.gas, least, 1.0);
	const double room = gas < air ? air - least : 1.0 - air;
	const double toward = room > 0.0 ? (gas - air) / room : 0.0; // -1 its least, 0 the line, 1 wide open
	// the two ladders it lies between, the line at 0 among them
	std::vector<std::pair<double, const std::vector<Rung> *>> stops{ { 0.0, &line } };
	for (const Kind &side : k.sides) {
		stops.emplace_back(side.toward, &list_of(side, floor));
	}
	std::sort(stops.begin(), stops.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
	size_t hi = 1;
	while (hi + 1 < stops.size() && stops[hi].first < toward) {
		++hi;
	}
	const auto &[from, a] = stops[hi - 1];
	const auto &[to, b] = stops[hi];
	return { a, b, air, std::clamp((toward - from) / (to - from), 0.0, 1.0), std::clamp(p.gas / least, 0.0, 1.0) };
}

// (Stage 640) into F: the two ladders' fields in this thread's scratch, not the stack (each 86 KB; 172 KB under ASan)
void at_point(const Kind &k, Point p, int floor, Field &f) {
	const Place l = place_of(k, p, floor);
	if (l.b == nullptr) {
		at_rungs(*l.a, l.air, f);
		return;
	}
	static thread_local std::unique_ptr<Field> a_held, b_held;
	if (!a_held) {
		a_held = std::make_unique<Field>();
		b_held = std::make_unique<Field>();
	}
	at_rungs(*l.a, l.air, *a_held);
	at_rungs(*l.b, l.air, *b_held);
	mixed(*a_held, *b_held, l.t, f);
	if (l.scale < 1.0) {
		f.half_width_m *= l.scale;
		f.height_m *= l.scale;
		for (float &x : f.soot_under) { // (Stage 538)
			x = static_cast<float>(x * l.scale);
		}
		for (float &x : f.grid) {
			x = static_cast<float>(x * l.scale);
		}
		for (auto &g : f.wave) {
			for (float &x : g) {
				x = static_cast<float>(x * l.scale);
			}
		}
	}
}

// (Stage 559) at_point's box alone
Box box_point(const Kind &k, Point p, int floor) {
	const Place l = place_of(k, p, floor);
	const Box a = box_rungs(*l.a, l.air);
	if (l.b == nullptr) {
		return a;
	}
	const Box b = box_rungs(*l.b, l.air);
	Box f{ a.half_width_m + l.t * (b.half_width_m - a.half_width_m), a.height_m + l.t * (b.height_m - a.height_m) };
	if (l.scale < 1.0) {
		f.half_width_m *= l.scale;
		f.height_m *= l.scale;
	}
	return f;
}

} // namespace

Field at(const Kind &k, Point p) {
	Field f; // (the caller's: returned where it was made)
	at_point(k, p, FREE, f);
	return f;
}

namespace {

// (Stage 648) whether a burner has its flames solved under `over`
bool solved_under(const Kind &k, int over) {
	return over >= 0 && static_cast<size_t>(over) < k.floors.size() && k.bench_gap_m > 0.0 && k.floors[static_cast<size_t>(over)].size() == k.rungs.size();
}

// the share of the way from its free field to the one under what stands over it: none at its free box's top and over
// it, all of it at the bench's gap and under it, straight between (a free flame short of the gap: none over it)
// (Stage 648) how much of what is solved under the bench's gap a flame FREE_HEIGHT_M high takes at GAP_M: none over its
// tip, all of it at the bench's gap, linearly between; eased in over the bench's tip_m as its free tip passes the bench's
// gap (a rung short of it is its free rung itself: without the ease, the field would leap there to its neighbour's
// solved one, as a valve's turning or a burning carries its tip past the bottom)
double share_under(const Kind &k, double free_height_m, double gap_m) {
	if (!(gap_m > 0.0) || !(gap_m < free_height_m)) {
		return 0.0;
	}
	static const double tip_m = bench_of(lab::flame::FLAME_JSON).tip_m;
	const double room = free_height_m - k.bench_gap_m;
	if (!(room > 0.0)) {
		return 0.0; // (a flame short of the bench's gap: its rung its free one, a vessel set lower than the bench's met freely)
	}
	const double eased = tip_m > 0.0 ? std::min(room / tip_m, 1.0) : 1.0;
	return std::clamp((free_height_m - gap_m) / room, 0.0, 1.0) * eased;
}

// (Stage 640) at's field under what stands over it, into F: the field under it in this thread's scratch, not the stack
// (each 86 KB: at was 259 KB under ASan, of a macOS worker thread's 512 KB)
void at_gap(const Kind &k, Point p, double gap_m, int over, Field &f) {
	at_point(k, p, FREE, f);
	if (!solved_under(k, over)) {
		return;
	}
	const double t = share_under(k, f.height_m, gap_m);
	if (!(t > 0.0)) {
		return;
	}
	static thread_local std::unique_ptr<Field> held_free, held_under;
	if (!held_free) {
		held_free = std::make_unique<Field>();
		held_under = std::make_unique<Field>();
	}
	at_point(k, p, over, *held_under);
	if (t >= 1.0) {
		f = *held_under;
		return;
	}
	*held_free = f;
	mixed(*held_free, *held_under, t, f);
}

} // namespace

Field at(const Kind &k, Point p, double gap_m, int over) {
	Field f; // (the caller's: returned where it was made)
	at_gap(k, p, gap_m, over, f);
	return f;
}

double under_share(const Kind &k, Point p, double gap_m) {
	return share_under(k, box_point(k, p, FREE).height_m, gap_m);
}

double soot_under(const std::string &name, Point p, double along_m, int over) {
	struct Last {
		std::string name;
		Point p;
		int over = FREE;
		Under held{};
	};
	static thread_local std::array<Last, 4> kept; // (a pure function's: a field's mixing is some ten thousand numbers a call)
	static thread_local size_t next = 0;
	const auto found = std::find_if(kept.begin(), kept.end(), [&](const Last &l) { return l.over == over && l.p == p && l.name == name; });
	const Last *of = found != kept.end() ? &*found : nullptr;
	if (of == nullptr) {
		const Kind *k = kind(name);
		Last &l = kept[next];
		next = (next + 1) % kept.size();
		static thread_local std::unique_ptr<Field> field; // (Stage 640: not a temporary on the stack, 86 KB)
		if (!field) {
			field = std::make_unique<Field>();
		}
		const bool under = k != nullptr && p.gas > 0.0 && solved_under(*k, over);
		if (under) {
			at_point(*k, p, over, *field); // (Stage 648: at the bench's gap, as everything over a burner stands)
		}
		l = Last{ name, p, over, under ? field->soot_under : Under{} };
		of = &l;
	}
	const Data::Burner *own = data().burner(name);
	const double at = along_m / (0.5e-3 * (own != nullptr ? own->bore_mm : data().bore_mm)) - 0.5; // (its rings a bore's radius wide, read at their middles)
	if (!(at < UNDER - 1)) {
		return 0.0;
	}
	const auto i = static_cast<size_t>(std::max(at, 0.0));
	const double t = std::clamp(at - static_cast<double>(i), 0.0, 1.0);
	return (1.0 - t) * of->held[i] + t * of->held[i + 1];
}

Box box_at(const Kind &k, Point p, double gap_m, int over) {
	const Box free = box_point(k, p, FREE);
	if (!solved_under(k, over)) {
		return free;
	}
	const double t = share_under(k, free.height_m, gap_m);
	if (!(t > 0.0)) {
		return free;
	}
	const Box under = box_point(k, p, over);
	if (t >= 1.0) {
		return under; // (as at's: its field under it, to the bit)
	}
	return { free.half_width_m + t * (under.half_width_m - free.half_width_m), free.height_m + t * (under.height_m - free.height_m) };
}

Field Field::at_phase(double cycles, double span) const {
	Field f = *this;
	const double middle = cycles - 0.5 * span;
	std::array<double, WAVES> by{};
	for (int n = 0; n < HARMONICS; ++n) {
		const double damp = sinc_pi((n + 1) * span), angle = 2.0 * PI * (n + 1) * (middle - std::floor(middle));
		by[static_cast<size_t>(2 * n)] = damp * pm::cos(angle);
		by[static_cast<size_t>(2 * n + 1)] = damp * pm::sin(angle);
	}
	for (size_t i = 0; i < f.grid.size(); ++i) {
		double v = grid[i];
		for (size_t w = 0; w < static_cast<size_t>(WAVES); ++w) {
			v += by[w] * wave[w][i];
		}
		f.grid[i] = static_cast<float>(std::max(v, 0.0));
	}
	f.wave = {};
	return f;
}

double flicker_hz(const std::string &kind) {
	// (Stage 488) the mean of its free rungs' that puff, to a 64th of a hertz; none: its bore's (Cetegen and Ahmed's)
	double sum = 0.0;
	int n = 0;
	if (const Kind *k = flame_field::kind(kind)) {
		for (const Rung &r : k->rungs) {
			if (puffs(r)) {
				sum += r.flicker_hz;
				++n;
			}
		}
	}
	if (n > 0) {
		return std::round(sum / n * 64.0) / 64.0;
	}
	const Data &d = data();
	if (const Grid *g = grid_of(kind)) {
		return puff_hz(g->head_m); // (Stage 595) a head's: its flames as one
	}
	const Data::Burner *own = d.burner(kind);
	const bool lamp = kind == "spirit" || spirit_fuel_of(kind);
	if (lamp && d.spirit_steady) {
		return 0.0; // (Stage 1014: a wick's flame stands still: no frequency, not its bore's)
	}
	return puff_hz(lamp ? 2.0 * d.wick_radius : (own != nullptr ? own->bore_mm : d.bore_mm) * 1e-3);
}

double puff_hz(double diameter_m) {
	return diameter_m > 0.0 ? std::round(data().puff_hz_sqrt_m / std::sqrt(diameter_m) * 64.0) / 64.0 : 0.0;
}

// ---- how it is drawn

namespace {

struct Match {
	double radius = 0.0, height = 0.0, height_open = 0.0; // the cone's (m)
	double inner_light = 0.0, soot_light = 1.0, soot_at = 0.0, soot_share = 0.0;
	double drawn = 1.0, reference = 1.0;
};

Match match_of(const std::string &kind) {
	const nlohmann::json j = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at(kind);
	const nlohmann::json &m = j.at("match");
	Match o;
	o.radius = m.at("radius_mm").get<double>() * 1e-3;
	o.height = m.at("height_mm").get<double>() * 1e-3;
	o.height_open = m.value("height_open_mm", 0.0) * 1e-3;
	o.inner_light = m.value("inner_light", 0.0);
	o.soot_light = m.value("soot_light", 1.0);
	o.soot_at = m.value("soot_at", -1.0);
	o.soot_share = m.value("soot_share", 0.0);
	o.drawn = j.at("drawn").get<double>();
	o.reference = j.at("reference").get<double>();
	return o;
}

// an emitter's luminance (its light against the room's, weighed by the eye's)
double luminance(const char *name) {
	const chem::optics::Spectrum *e = chem::optics::emitter(name);
	double y = 0.0;
	for (size_t i = 0; e != nullptr && i < e->size(); ++i) {
		y += (*e)[i] * chem::optics::ybar()[i] * chem::optics::d65()[i];
	}
	return y;
}

} // namespace

double cone_volume_m3(const std::string &kind, double param) {
	const Match m = match_of(kind);
	return PI / 3.0 * m.radius * m.radius * (m.height + m.height_open * param);
}

double cone_soot_share(const std::string &kind, double param) {
	const Match m = match_of(kind);
	return m.soot_at >= 0.0 ? 1.0 - param : m.soot_share; // (a Bunsen's from sooty to blue by its valve; a spirit's fixed)
}

const Look &look(const std::string &name) {
	static std::mutex lock;
	static std::map<std::string, Look> made; // (a map: what it gave out stays where it was)
	if (const bool lamp = spirit_fuel_of(name); data().burner(name) != nullptr || lamp) {
		// (Stage 565) another make's gas burner burns as a Bunsen's flame does: each channel's light a unit of its column the
		// Bunsen's (its columns are what differ), drawn at its own size; (Stage 587) a spirit burner's other fuel's, the
		// spirit burner's
		Look l = look(lamp ? "spirit" : "bunsen");
		l.drawn = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at(name).at("drawn").get<double>();
		const std::lock_guard<std::mutex> hold(lock);
		return made.try_emplace(name, l).first->second;
	}
	const std::lock_guard<std::mutex> hold(lock);
	if (const auto found = made.find(name); found != made.end()) {
		return found->second;
	}
	const nlohmann::json e = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field").at("emitters");
	static std::vector<std::string> names; // (the emitters' names, kept for their pointers; then the cone's)
	if (names.empty()) {
		names = { e.at("inner").get<std::string>(), e.at("mantle").get<std::string>(), e.at("soot").get<std::string>(), e.at("was").at(0).get<std::string>(), e.at("was").at(1).get<std::string>() };
	}
	Look l;
	const Match m = match_of(name);
	l.drawn = m.drawn;
	l.emitter = { names[0].c_str(), names[1].c_str(), names[2].c_str(), nullptr };
	const Kind *k = kind(name);
	if (k != nullptr && !k->rungs.empty()) {
		l.luminance = { luminance(names[0].c_str()), luminance(names[1].c_str()), luminance(names[2].c_str()), 0.0 }; // (Stage 314)
		// what is bright of each channel's columns (m times its unit, a line of sight's), at the size it is drawn
		// (a 95th percentile of the grid's columns: what is bright of it, not one cell)
		const auto bright = [](std::vector<double> v) {
			std::sort(v.begin(), v.end());
			return v.empty() ? 0.0 : v[static_cast<size_t>(0.95 * static_cast<double>(v.size() - 1))];
		};
		const auto most = [&](double param, int c) {
			const std::unique_ptr<Field> held(new Field(at(*k, param))); // (Stage 640: made on the heap, 86 KB)
			const Field &f = *held;
			std::vector<double> v;
			for (int z = 0; z < GRID_Z; ++z) {
				for (int x = 0; x < GRID_X; ++x) {
					v.push_back(f.at(x, z, c));
				}
			}
			return bright(v) * m.drawn;
		};
		// the cone's on the same grid over its own box: its chord, its apex at the top, its base at the bottom
		std::vector<double> chords;
		for (int z = 0; z < GRID_Z; ++z) {
			for (int x = 0; x < GRID_X; ++x) {
				const double reach = m.radius * (1.0 - (z + 0.5) / GRID_Z), from = (x + 0.5) / GRID_X * m.radius;
				chords.push_back(2.0 * std::sqrt(std::max(reach * reach - from * from, 0.0)));
			}
		}
		// (each against the cone's light by luminance: its blue the inner cone's and the mantle's, its soot the soot's)
		const auto ratio = [&](size_t was, size_t now) { return luminance(names[was].c_str()) / std::max(luminance(names[now].c_str()), 1e-30); };
		// (the cone's bright lines of sight)
		const double across = bright(chords);
		const double soot_param = m.soot_at >= 0.0 ? m.soot_at : m.reference;
		const auto put = [&](int c, double want, double have) { l.light[static_cast<size_t>(c)] = have > 0.0 ? want / have : 0.0; };
		put(MANTLE, (1.0 - cone_soot_share(name, m.reference)) * across * ratio(4, 1), most(m.reference, MANTLE));
		put(INNER, m.inner_light * (1.0 - cone_soot_share(name, m.reference)) * across * ratio(4, 0), most(m.reference, INNER));
		put(SOOT, m.soot_light * cone_soot_share(name, soot_param) * across * ratio(3, 2), most(soot_param, SOOT));
		put(HOT, across, most(m.reference, HOT));
		l.light[GLOW] = 1.0; // (Stage 1293) its burner's stream's glow in its own units: a salt's light drawn by its share of its most
	}
	return made.emplace(name, l).first->second;
}

namespace {

struct Blue { // data/flame.json's "emitters" and "c2_ch"
	std::array<std::string, CHANNELS> to{};
	std::vector<double> phi, ratio;
};

const Blue &blue() {
	static const Blue made = [] {
		const nlohmann::json f = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field");
		Blue b;
		b.to[INNER] = f.at("emitters").at("inner_rich").get<std::string>();
		b.to[MANTLE] = f.at("emitters").at("mantle_premixed").get<std::string>();
		b.phi = f.at("c2_ch").at("phi").get<std::vector<double>>();
		b.ratio = f.at("c2_ch").at("ratio").get<std::vector<double>>();
		return b;
	}();
	return made;
}

} // namespace

double c2_ch(double phi) {
	const Blue &b = blue();
	for (size_t i = 0; i + 1 < b.phi.size(); ++i) {
		if (phi < b.phi[i + 1]) {
			const double t = std::max((phi - b.phi[i]) / (b.phi[i + 1] - b.phi[i]), 0.0);
			return b.ratio[i] + (b.ratio[i + 1] - b.ratio[i]) * t;
		}
	}
	return b.ratio.back();
}

Blend blend(const std::string &kind, Point p) {
	const Look &l = look(kind);
	Blend out;
	out.light = l.light;
	if (const Data::Burner *own = data().burner(kind); kind == "bunsen" || own != nullptr) {
		const double air = (own != nullptr ? own->primary_air : data().primary_air) * std::clamp(p.air, 0.0, 1.0);
		out.toward[INNER] = c2_ch(air > 0.0 ? 1.0 / air : 1e9) / blue().ratio.back();
		out.toward[MANTLE] = (own != nullptr ? gas_burner(data(), *own, p.gas, p.air) : bunsen(p)).cone_light;
	}
	for (const Channel c : { INNER, MANTLE }) {
		const auto i = static_cast<size_t>(c);
		out.to[i] = blue().to[i].c_str();
		const double from = luminance(l.emitter[i]), to = luminance(out.to[i]);
		out.light[i] *= from / std::max(from + (to - from) * out.toward[i], 1e-30);
	}
	for (const Channel c : { INNER, MANTLE, SOOT }) {
		const auto i = static_cast<size_t>(c);
		const chem::optics::Spectrum *from = chem::optics::emitter(l.emitter[i]), *to = out.to[i] != nullptr ? chem::optics::emitter(out.to[i]) : nullptr;
		std::array<double, 401> seen{};
		for (size_t nm = 0; from != nullptr && nm < seen.size(); ++nm) {
			seen[nm] = (*from)[nm] + (to != nullptr ? ((*to)[nm] - (*from)[nm]) * out.toward[i] : 0.0);
		}
		add_light(out, c, seen);
	}
	return out;
}

void add_light(Blend &b, Channel c, const std::array<double, 401> &glow) {
	const auto i = static_cast<size_t>(c);
	std::array<double, 3> sum{};
	for (size_t nm = 0; nm < glow.size(); ++nm) {
		const double e = glow[nm] * chem::optics::d65()[nm] * b.light[i];
		sum[0] += e * chem::optics::xbar()[nm];
		sum[1] += e * chem::optics::ybar()[nm];
		sum[2] += e * chem::optics::zbar()[nm];
	}
	for (size_t k = 0; k < 3; ++k) {
		b.xyz[k][i] += static_cast<float>(sum[k]);
	}
}

} // namespace lab::flame_field
