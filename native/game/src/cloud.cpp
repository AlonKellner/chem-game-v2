// GAME_SPEC §11 Steam over a mouth (Stage 369): the fog on a plume's mixing line, and its field
#include "lab/cloud.hpp"
#include "chem/math.hpp"
#include "chem/optics.hpp"
#include "lab/tables.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>

namespace lab::cloud {

namespace pm = chem::portable;

namespace {
constexpr double PI = 3.14159265358979323846;
constexpr double R = 8.314462618;
constexpr double T0 = 298.15;
constexpr double AIR_MOLAR_CP = 29.1; // J/mol K: the mixture's, the room's air's (its vapour's few per cent left out)
constexpr double WATER_KG_MOL = 0.01801528;
constexpr int LINE = 512; // the extinction along the mixing line, s at its points 0 to 1
constexpr int COLUMN = 256; // a line of sight's column, by the share on its nearest point, 0 to 1
constexpr int PHASES = 16; // a cell's column at each, its harmonics their transform
constexpr double HIGHEST_M = 1.5; // no cloud is followed past this over its mouth
constexpr double SEEN = 1e-3; // a line of sight's optical depth the eye cannot tell from none: where the box ends
// the screen's key (rounded): a flow to 4 % of itself, a fraction to 2 %, a temperature to half a kelvin. Each step
// moves what is drawn by some 0.005 of haze at most (test_steam_cloud: the screen's case), far under the eye's; finer,
// a beaker heating was made again some 24 times a second, its pixels' histories begun again each time
constexpr double FLOW_STEP = 0.04, FRACTION_STEP = 0.02;
constexpr double ROW_CYCLES = 0.12; // a harmonic's turn between rows (cycles) at which it is held to 1/e (R-LIQ-8)
// each harmonic's amplitude in the puffs (their sum scaled so that its root mean square over a cycle is one)
constexpr std::array<double, flame_field::HARMONICS> PUFFS = { 1.2, 0.6, 0.35 };

// a hash's unit share (splitmix64)
double unit(uint64_t &state) {
	state += 0x9E3779B97F4A7C15ULL;
	uint64_t z = state;
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
	z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
	z = z ^ (z >> 31);
	return static_cast<double>(z >> 11) * (1.0 / 9007199254740992.0);
}

// the mixture at s of what rises: its temperature before anything condenses
double line_kelvin(const Source &src, const Rise &rise, double s) {
	return src.room_k + s * (rise.kelvin - src.room_k);
}

// what condenses at s (mol a mol, each vapour's), its latent heat warming the mixture: the temperature where the
// mixture's own heat and what condensed balance (one root: what condenses falls as the mixture warms). `hint`: near where
// the root is looked for from, and where it was (a neighbouring s's)
double condense(const Source &src, const Rise &rise, double s, std::vector<double> *each, double *kelvin, double *hint = nullptr) {
	const double t_line = line_kelvin(src, rise, s);
	const auto excess = [&](double t, std::vector<double> *out) {
		double heat = 0.0, total = 0.0;
		for (size_t i = 0; i < src.vapours.size(); ++i) {
			const Vapour &v = src.vapours[i];
			const double x = v.x_room + s * (rise.x[i] - v.x_room);
			const double c = std::max(x - v.saturation_pa(t) / src.pressure_pa, 0.0);
			heat += c * v.latent_j_mol(t);
			total += c;
			if (out != nullptr) {
				(*out)[i] = c;
			}
		}
		return std::pair<double, double>{ t - t_line - heat / AIR_MOLAR_CP, total };
	};
	if (each != nullptr) {
		each->assign(src.vapours.size(), 0.0);
	}
	if (excess(t_line, nullptr).second <= 0.0) {
		if (kelvin != nullptr) {
			*kelvin = t_line;
		}
		return 0.0;
	}
	// (Stage 559) the root found first by its slope (a vapour's saturation grows by its latent heat over R T^2), and the
	// halving below then asked only within a tenth of a billionth of a kelvin of it: the balance rises with the
	// temperature (a kelvin or more a kelvin, its rounding a thousandth of that tenth), so past those its sign is known, and
	// the halving ends at the same number to the bit. Its 45 evaluations a point, two vapours' logarithms and exponentials
	// each, were half of making a cloud
	constexpr double NEAR = 1e-10;
	double under = t_line, over = std::numeric_limits<double>::infinity(); // (the balance under nought at the one, not at the other)
	double root = hint != nullptr && *hint > t_line ? *hint : t_line;
	for (int k = 0; k < 24; ++k) {
		double slope = 1.0;
		for (size_t i = 0; i < src.vapours.size(); ++i) {
			const Vapour &v = src.vapours[i];
			const double x = v.x_room + s * (rise.x[i] - v.x_room), held = v.saturation_pa(root) / src.pressure_pa, latent = v.latent_j_mol(root);
			slope += x > held ? (held * latent * latent / (R * root * root) - (x - held) * v.dcp) / AIR_MOLAR_CP : 0.0;
		}
		const double step = excess(root, nullptr).first / std::max(slope, 1.0);
		root = std::max(root - step, t_line);
		if (std::abs(step) < 0.1 * NEAR) {
			break;
		}
	}
	if (root - NEAR > t_line && excess(root - NEAR, nullptr).first < 0.0) {
		under = root - NEAR;
	}
	if (excess(root + NEAR, nullptr).first >= 0.0) {
		over = root + NEAR;
	}
	if (hint != nullptr) {
		*hint = root;
	}
	const auto short_of = [&](double t) { return t <= under || (t < over && excess(t, nullptr).first < 0.0); };
	double lo = t_line, hi = t_line;
	for (int k = 0; k < 60 && short_of(hi); ++k) {
		hi += 1.0 + (hi - t_line);
	}
	for (int k = 0; k < 44 && hi - lo > 1e-9; ++k) {
		const double mid = 0.5 * (lo + hi);
		(short_of(mid) ? lo : hi) = mid;
	}
	if (kelvin != nullptr) {
		*kelvin = hi;
	}
	return excess(hi, each).second;
}

// its extinction a metre at s: its droplets, one on each nucleus the room's air brought in (NUCLEI_M3 a cubic metre of
// it, a share 1 - s of the mixture), all the liquid condensed shared among them: n = Psi (1 - s), r = (3 V / (4 pi
// n))^(1/3) for V the liquid's volume a cubic metre, beta = Q pi r^2 n
double extinction_at(const Source &src, const Rise &rise, double s, std::vector<double> &each, double *hint = nullptr) {
	double kelvin = 0.0;
	if (condense(src, rise, s, &each, &kelvin, hint) <= 0.0) {
		return 0.0;
	}
	const double mol_m3 = src.pressure_pa / (R * kelvin);
	double volume = 0.0; // the liquid's, m^3 a m^3
	for (size_t i = 0; i < each.size(); ++i) {
		const Vapour &v = src.vapours[i];
		volume += each[i] * mol_m3 * v.molar_kg / v.liquid_kg_m3;
	}
	const double n = NUCLEI_M3 * (1.0 - s);
	if (!(n > 0.0) || !(volume > 0.0)) {
		return 0.0;
	}
	const double r = pm::cbrt(3.0 * volume / (4.0 * PI * n));
	return EFFICIENCY * PI * r * r * n;
}

// linear between a table's points over 0 to 1
double read(const std::vector<double> &table, double s) {
	const double at = std::clamp(s, 0.0, 1.0) * static_cast<double>(table.size() - 1);
	const size_t i = std::min(static_cast<size_t>(at), table.size() - 2);
	const double f = at - static_cast<double>(i);
	return table[i] + f * (table[i + 1] - table[i]);
}

// (Stage 382) a gas that absorbs light: a tint of the cloud's
bool tints(const Source &source, int32_t species) {
	return species >= 0 && table_of(source.table).media().kind(chem::SpeciesId{ species }) == chem::optics::Kind::Absorb;
}
} // namespace

double Vapour::saturation_pa(double kelvin) const {
	const double h = dh + dcp * (kelvin - T0), s = ds + dcp * pm::log(kelvin / T0);
	return 100000.0 * pm::exp(-(h - kelvin * s) / (R * kelvin));
}

double Vapour::latent_j_mol(double kelvin) const {
	return dh + dcp * (kelvin - T0);
}

bool Source::any() const {
	for (const Vapour &v : vapours) {
		if (v.mol_s > 0.0 && v.x_mouth > v.x_room) {
			return mouth_m > 0.0 && mouth_k > 0.0 && room_k > 0.0;
		}
	}
	for (const Gas &g : gases) {
		if (g.mol_s > 0.0 && g.x_mouth > g.x_room && tints(*this, g.species)) {
			return mouth_m > 0.0 && mouth_k > 0.0 && room_k > 0.0;
		}
	}
	return false;
}

double condensed(const Source &source, double s) {
	const Rise rise = rise_of(source);
	return rise.x.empty() ? 0.0 : condense(source, rise, s, nullptr, nullptr);
}

double extinction(const Source &source, double s) {
	const Rise rise = rise_of(source);
	std::vector<double> each;
	return rise.x.empty() ? 0.0 : extinction_at(source, rise, s, each);
}

Cloud make(const Source &source, uint64_t seed) {
	Cloud out;
	if (!source.any()) {
		return out;
	}
	const Rise p = rise_of(source);
	if (!(p.heat_w > 0.0) || !(p.moles_s > 0.0)) {
		return out; // (a plume that sinks: none drawn yet)
	}
	// the share of what rises on the axis at a height over the mouth
	const auto axis = [&](double z) { return p.share_at(z); };
	out.share_mouth = axis(0.0);
	// the extinction along the mixing line, then a line of sight's column over the plume's Gaussian width by the share
	// on its nearest point: G(s0) = the integral over u of beta(s0 exp(-u^2)), each side
	std::vector<double> beta(LINE + 1), each;
	double hint = 0.0;
	for (int k = 0; k <= LINE; ++k) {
		beta[static_cast<size_t>(k)] = extinction_at(source, p, static_cast<double>(k) / LINE, each, &hint);
	}
	double on = 1.0; // the least share with a fog: between the table's points, by halving (R-LIQ-8: read off the table, a
	// room near its saturation moved it a point at a time, and the cloud's width with it)
	for (int k = 0; k <= LINE; ++k) {
		if (beta[static_cast<size_t>(k)] > 0.0) {
			double lo = std::max(static_cast<double>(k - 1), 0.0) / LINE, hi = static_cast<double>(k) / LINE;
			for (int b = 0; b < 40 && k > 0; ++b) {
				const double mid = 0.5 * (lo + hi);
				(condense(source, p, mid, nullptr, nullptr) > 0.0 ? hi : lo) = mid;
			}
			on = std::max(lo, 1e-9);
			break;
		}
	}
	// (Stage 382) its tint: what each mol/L cm of the mixture takes from the light at 1 nm, its tinted gases' excess over
	// the room's each at its molar absorptivity (decadic, so ln 10); and the mixture's moles a litre along the line, its
	// column through the plume's Gaussian width as the fog's is (no fog's edge: the whole width)
	double absorb_most = 0.0;
	std::vector<double> absorb;
	if (!p.tinted.empty()) {
		absorb.assign(chem::optics::COUNT, 0.0);
		for (const auto &[species, excess] : p.tinted) {
			const chem::optics::Spectrum &e = table_of(source.table).media().spectrum(chem::SpeciesId{ species });
			for (size_t i = 0; i < absorb.size(); ++i) {
				absorb[i] += e[i] * 2.302585092994046 * excess;
			}
		}
		for (const double a : absorb) {
			absorb_most = std::max(absorb_most, a);
		}
	}
	const bool fog = on < 1.0; // (else the mixture never passes saturation on the line)
	if (!fog && !(absorb_most > 0.0)) {
		return out;
	}
	std::vector<double> gas_column(COLUMN + 1, 0.0); // mol/L of the mixture times its width's share, by s0
	if (absorb_most > 0.0) {
		std::vector<double> litre(LINE + 1);
		for (int k = 0; k <= LINE; ++k) {
			const double s = static_cast<double>(k) / LINE;
			litre[static_cast<size_t>(k)] = s * source.pressure_pa / (R * line_kelvin(source, p, s)) * 1e-3;
		}
		for (int k = 1; k <= COLUMN; ++k) {
			const double s0 = static_cast<double>(k) / COLUMN;
			constexpr int N = 96;
			constexpr double REACH = 3.5; // (exp(-u^2) under 5e-6 past it)
			double sum = 0.0;
			for (int j = 0; j < N; ++j) {
				const double u = (static_cast<double>(j) + 0.5) / N * REACH;
				sum += read(litre, s0 * pm::exp(-u * u));
			}
			gas_column[static_cast<size_t>(k)] = 2.0 * sum * REACH / N;
		}
	}
	std::vector<double> column(COLUMN + 1, 0.0);
	for (int k = 1; k <= COLUMN && fog; ++k) {
		const double s0 = static_cast<double>(k) / COLUMN;
		if (s0 <= on) {
			continue;
		}
		const double reach = std::sqrt(pm::log(s0 / on)); // where the share falls to the fog's least
		constexpr int N = 96;
		double sum = 0.0;
		for (int j = 0; j < N; ++j) {
			const double u = (static_cast<double>(j) + 0.5) / N * reach;
			sum += read(beta, s0 * pm::exp(-u * u));
		}
		column[static_cast<size_t>(k)] = 2.0 * sum * reach / N;
	}
	// its puffs' shapes: each harmonic's phase, and its slant across (radians a width); their sum's root mean square one
	uint64_t state = seed;
	std::array<double, flame_field::HARMONICS> phase{}, slant{};
	for (int n = 0; n < flame_field::HARMONICS; ++n) {
		phase[static_cast<size_t>(n)] = 2.0 * PI * unit(state);
		slant[static_cast<size_t>(n)] = 3.0 * (unit(state) - 0.5);
	}
	double norm = 0.0, peak = 0.0;
	for (const double a : PUFFS) {
		norm += 0.5 * a * a;
		peak += a;
	}
	norm = 1.0 / std::sqrt(norm);
	// its box: as high and as wide as a line of sight through it, at its puffs' most, is deeper than SEEN
	const double most = 1.0 + INTENSITY * norm * peak;
	// (a line of sight's optical depth: its fog's, or its tint's at its most, the larger)
	// (Stage 559: the plume at a height asked for once, not at every place across it)
	struct Height {
		double share = 0.0, radius = 0.0;
	};
	const auto at_height = [&](double z) { return Height{ axis(z) * most, p.radius_at(z) }; };
	const auto deepest = [&](const Height &h, double xi) {
		const double s0 = std::min(h.share, 1.0) * pm::exp(-xi * xi);
		return h.radius * std::max(read(column, s0), absorb_most * 100.0 * read(gas_column, s0));
	};
	constexpr int HEIGHTS = 256, ACROSS = 64;
	// (each edge found on a scan, then to where it crosses by halving: an edge at a scan's step moved the box, and every
	// row of its grid with it, in jumps as what is sent changed smoothly; R-LIQ-8)
	const auto seen_at = [&](double z) {
		const Height h = at_height(z);
		return std::max(deepest(h, 0.0), deepest(h, 1.0)) > SEEN;
	};
	double height = 0.0;
	for (int k = HEIGHTS; k >= 0 && height <= 0.0; --k) {
		const double z = HIGHEST_M * k / HEIGHTS;
		if (seen_at(z)) {
			double lo = z, hi = std::min(z + HIGHEST_M / HEIGHTS, HIGHEST_M);
			for (int b = 0; b < 24 && k < HEIGHTS; ++b) { // (a step to 1e-7 of its own)
				const double mid = 0.5 * (lo + hi);
				(seen_at(mid) ? lo : hi) = mid;
			}
			height = std::min(lo + HIGHEST_M / HEIGHTS, HIGHEST_M);
		}
	}
	if (height <= 0.0) {
		return out;
	}
	double half = 0.0;
	std::array<double, ACROSS + 1> need{}; // each height's half width
	for (int k = 0; k <= ACROSS; ++k) {
		const Height h = at_height(height * k / ACROSS);
		for (int j = ACROSS; j >= 0; --j) {
			const double xi = 4.0 * j / ACROSS;
			if (deepest(h, xi) > SEEN) {
				double lo = xi, hi = 4.0 * (j + 1) / ACROSS;
				for (int b = 0; b < 24 && j < ACROSS; ++b) {
					const double mid = 0.5 * (lo + hi);
					(deepest(h, mid) > SEEN ? lo : hi) = mid;
				}
				need[static_cast<size_t>(k)] = h.radius * (lo + 2.0 * SWAY) * 1.05;
				half = std::max(half, need[static_cast<size_t>(k)]);
				break;
			}
		}
	}
	half = std::max(half, source.mouth_m);
	// (Stage 382) a tint's rows the wider the higher: the narrowest foot whose straight widening holds every height's
	double foot = 1.0;
	if (!fog) {
		foot = std::max(source.mouth_m / half, 0.02);
		for (int k = 0; k < ACROSS; ++k) {
			const double h = static_cast<double>(k) / ACROSS;
			foot = std::max(foot, (need[static_cast<size_t>(k)] / half - h) / (1.0 - h));
		}
		foot = std::min(foot, 1.0);
	}
	out.foot = foot;
	out.field.half_width_m = half;
	out.field.height_m = height;
	out.hz = flame_field::puff_hz(2.0 * source.mouth_m);
	const double sway_phase = 2.0 * PI * unit(state);
	const double diameter = 2.0 * source.mouth_m;
	// (the cosines a cell's puffs and its transform take, tabled: cos(a + b) from a's and b's, a the phase's, b the
	// slant's; some 10 ms a cloud before, made at the screen's frame)
	std::array<std::array<double, PHASES>, flame_field::HARMONICS> dft_c{}, dft_s{};
	for (int n = 0; n < flame_field::HARMONICS; ++n) {
		for (int k = 0; k < PHASES; ++k) {
			const double angle = 2.0 * PI * (n + 1) * k / PHASES;
			dft_c[static_cast<size_t>(n)][static_cast<size_t>(k)] = pm::cos(angle);
			dft_s[static_cast<size_t>(n)][static_cast<size_t>(k)] = pm::sin(angle);
		}
	}
	double deepest_drawn = 0.0; // the deepest line of sight its grid draws, at any phase
	for (int j = 0; j < flame_field::GRID_Z; ++j) {
		const double u = (static_cast<double>(j) + 0.5) / flame_field::GRID_Z, z = u * u * height; // (its rows the closer the nearer its mouth)
		const double b = p.radius_at(z), s_axis = axis(z), lag = out.hz * p.rise_s(z);
		const double intensity = INTENSITY * (1.0 - pm::exp(-z / diameter));
		// each harmonic as far as its rows hold it: its puffs' phase turns by n hz dz / w over a row's height dz, and a
		// wave read between two rows a share g of a cycle apart is cut to cos(pi g / 2) halfway; so a harmonic fades
		// to nothing as g passes a tenth of a cycle or so (its puffs merged into the plume's turbulence, a few mouths
		// up). Unfaded, a box that grew slid its rows through each puff, which swelled and shrank as they passed (R-LIQ-8)
		const double row_cycles = out.hz * (2.0 * u * height / flame_field::GRID_Z) / std::max(p.speed_at(z), 1e-6);
		std::array<double, flame_field::HARMONICS> held{};
		for (int n = 0; n < flame_field::HARMONICS; ++n) {
			const double g = (n + 1) * row_cycles / ROW_CYCLES;
			held[static_cast<size_t>(n)] = pm::exp(-g * g);
		}
		std::array<std::array<double, PHASES>, flame_field::HARMONICS> at_c{}, at_s{};
		std::array<double, PHASES> sway{};
		for (int k = 0; k < PHASES; ++k) {
			const double theta = 2.0 * PI * (static_cast<double>(k) / PHASES - lag);
			for (int n = 0; n < flame_field::HARMONICS; ++n) {
				const double a = (n + 1) * theta + phase[static_cast<size_t>(n)];
				at_c[static_cast<size_t>(n)][static_cast<size_t>(k)] = pm::cos(a);
				at_s[static_cast<size_t>(n)][static_cast<size_t>(k)] = pm::sin(a);
			}
			sway[static_cast<size_t>(k)] = SWAY * b * intensity / INTENSITY * pm::sin(theta + sway_phase);
		}
		const double row_half = half * (foot + (1.0 - foot) * z / height);
		for (int i = 0; i < flame_field::GRID_X; ++i) {
			const double x = ((static_cast<double>(i) + 0.5) / flame_field::GRID_X * 2.0 - 1.0) * row_half;
			const double xi = x / b;
			std::array<double, flame_field::HARMONICS> slant_c{}, slant_s{};
			for (int n = 0; n < flame_field::HARMONICS; ++n) {
				slant_c[static_cast<size_t>(n)] = pm::cos(slant[static_cast<size_t>(n)] * xi);
				slant_s[static_cast<size_t>(n)] = pm::sin(slant[static_cast<size_t>(n)] * xi);
			}
			// the fog's optical depth (INNER) and the tint's mixture's column, mol/L cm (MANTLE), at each phase
			std::array<double, PHASES> tau{}, tau_gas{};
			for (int k = 0; k < PHASES; ++k) {
				double puff = 0.0;
				for (size_t n = 0; n < static_cast<size_t>(flame_field::HARMONICS); ++n) {
					puff += PUFFS[n] * (at_c[n][static_cast<size_t>(k)] * slant_c[n] - at_s[n][static_cast<size_t>(k)] * slant_s[n]);
				}
				const double off = (x - sway[static_cast<size_t>(k)]) / b;
				const double s0 = std::clamp(s_axis * std::max(1.0 + intensity * norm * puff, 0.0) * pm::exp(-off * off), 0.0, 1.0);
				tau[static_cast<size_t>(k)] = b * read(column, s0);
				tau_gas[static_cast<size_t>(k)] = b * 100.0 * read(gas_column, s0);
			}
			// (each channel's mean and harmonics; the mean and each harmonic as drawn at their most, as an optical depth)
			const auto put = [&](const std::array<double, PHASES> &each, int channel, double depth) {
				const size_t at = static_cast<size_t>((j * flame_field::GRID_X + i) * flame_field::CHANNELS + channel);
				double mean = 0.0;
				for (const double t : each) {
					mean += t;
				}
				out.field.grid[at] = static_cast<float>(mean / PHASES);
				double drawn_most = mean / PHASES;
				for (int n = 0; n < flame_field::HARMONICS; ++n) {
					double c = 0.0, s = 0.0;
					for (size_t k = 0; k < static_cast<size_t>(PHASES); ++k) {
						c += each[k] * dft_c[static_cast<size_t>(n)][k];
						s += each[k] * dft_s[static_cast<size_t>(n)][k];
					}
					out.field.wave[static_cast<size_t>(2 * n)][at] = static_cast<float>(held[static_cast<size_t>(n)] * 2.0 * c / PHASES);
					out.field.wave[static_cast<size_t>(2 * n + 1)][at] = static_cast<float>(held[static_cast<size_t>(n)] * 2.0 * s / PHASES);
					drawn_most += held[static_cast<size_t>(n)] * 2.0 * std::sqrt(c * c + s * s) / PHASES;
				}
				deepest_drawn = std::max(deepest_drawn, drawn_most * depth);
			};
			if (fog) {
				put(tau, flame_field::INNER, 1.0);
			}
			if (absorb_most > 0.0) {
				put(tau_gas, flame_field::MANTLE, absorb_most);
			}
		}
	}
	// (a box its puffs' most reach, its grid at no phase deeper than SEEN: its puffs faded near the mouth, or a row's
	// sampling past a thin band; the pass and the flat outline would draw nothing in it) none
	if (!(deepest_drawn > SEEN)) {
		return Cloud{};
	}
	out.fog = fog;
	if (absorb_most > 0.0) {
		out.absorb_most = absorb_most;
		out.absorb.resize(absorb.size());
		for (size_t i = 0; i < absorb.size(); ++i) {
			out.absorb[i] = static_cast<float>(absorb[i] / absorb_most);
		}
	}
	return out;
}

// ---- what rises, and its plume (lab::plume's)

Rise rise_of(const Source &source) {
	Rise r;
	// the mouth's gas: as many moles a second as carry the vapours' excess sent (each sent at its excess over the room's)
	double sent = 0.0, excess = 0.0, water_sent = 0.0;
	for (const Vapour &v : source.vapours) {
		if (v.x_mouth > v.x_room) {
			sent += std::max(v.mol_s, 0.0);
			excess += v.x_mouth - v.x_room;
			water_sent += v.water ? std::max(v.mol_s, 0.0) : 0.0;
		}
	}
	// (Stage 382) and the gases that tint it, sent the same way
	for (const Source::Gas &g : source.gases) {
		if (g.x_mouth > g.x_room && tints(source, g.species)) {
			sent += std::max(g.mol_s, 0.0);
			excess += g.x_mouth - g.x_room;
		}
	}
	const double mouth = excess > 0.0 ? sent / excess : 0.0;
	const double heater = std::max(source.heater_mol_s, 0.0);
	r.moles_s = mouth + heater;
	if (!(mouth > 0.0)) {
		return r;
	}
	// its temperature: the mouth's gas's heat and the heater's gas's, over the room's (the air's heat a mol)
	r.kelvin = source.room_k + (mouth * AIR_MOLAR_CP * (source.mouth_k - source.room_k) + std::max(source.heater_w, 0.0)) / (r.moles_s * AIR_MOLAR_CP);
	r.x.resize(source.vapours.size());
	for (size_t i = 0; i < source.vapours.size(); ++i) {
		const Vapour &v = source.vapours[i];
		// (the heater's gas: its burning's water, and no other vapour)
		r.x[i] = (mouth * v.x_mouth + (v.water ? std::max(source.heater_water_mol_s, 0.0) : 0.0)) / r.moles_s;
	}
	// all it rises by: the heater's gas's heat, and the mouth's gases' heat and lightness (lightness as heat: B = g
	// light, H = B c_p T / g), or water's measured buoyancy where it is more (its latent heat released as it condenses)
	const double own = source.sensible_w + source.light_kg_s * source.air_cp * source.room_k;
	const double measured = STEAM_BETA * water_sent * WATER_KG_MOL * source.air_cp * source.room_k;
	r.heat_w = std::max(source.heater_w, 0.0) + std::max(own, measured);
	// (Stage 382) each gas that tints it, its fraction over the room's; a gas heavier than the room's air (iodine's) by
	// the square of its plume's net buoyancy over its gross, so that near the balance, where a plume would rise as much
	// as it sank (a sinking one is not drawn yet), its tint fades to nothing, flat there, rather than vanish at once (a
	// plume barely rising is its mouth's gas a long way up: by the share alone its tint came in some 0.06 a step of a
	// four-hundredth of its temperatures; design, TDD_382 §4)
	const double heavy = std::max(-source.light_kg_s, 0.0) * source.air_cp * source.room_k;
	const double net = r.heat_w > 0.0 ? r.heat_w / (r.heat_w + heavy) : 0.0, rising = net * net;
	for (const Source::Gas &g : source.gases) {
		const double over = mouth * g.x_mouth / r.moles_s - g.x_room; // (the heater's gas brings none)
		if (g.x_mouth > g.x_room && over > 0.0 && rising > 0.0 && tints(source, g.species)) {
			r.tinted.emplace_back(g.species, over * rising);
		}
	}
	r.plume = plume::Plume{ r.heat_w, source.room_k, source.pressure_pa };
	r.origin_m = r.heat_w > 0.0 ? plume::zeta_for_radius(r.plume, source.mouth_m) : 0.0;
	return r;
}

double Rise::radius_at(double z) const {
	return plume::at(plume, origin_m + std::max(z, 0.0)).radius_m;
}

double Rise::speed_at(double z) const {
	return plume::at(plume, origin_m + std::max(z, 0.0)).speed_m_s;
}

double Rise::rise_s(double z) const {
	return plume::travel_s(plume, origin_m, origin_m + std::max(z, 0.0));
}

double Rise::share_at(double z) const {
	// the tracer's flux through a height by the plume's profiles: c s0 u0 pi b^2 / (1 + lambda^2), b its 1/e radius,
	// lambda its temperature's width over its speed's; c the room's moles a cubic metre
	const plume::Slice at = plume::at(plume, origin_m + std::max(z, 0.0));
	if (!(at.speed_m_s > 0.0) || !(at.radius_m > 0.0)) {
		return 1.0;
	}
	const double lambda = 1.0 / plume::constants().ratio;
	const double c = plume.room_pa / (R * plume.room_k);
	return std::min(moles_s * (1.0 + lambda * lambda) / (c * at.speed_m_s * PI * at.radius_m * at.radius_m), 1.0);
}


// ---- the screen's key (Stage 369)

Source rounded(const Source &source) {
	// (to a share of itself: a step of `by` in its logarithm)
	const auto share = [](double x, double by) { return x > 0.0 ? pm::exp(std::round(pm::log(x) / by) * by) : x < 0.0 ? -pm::exp(std::round(pm::log(-x) / by) * by) : 0.0; };
	const auto kelvin = [](double k) { return std::round(k * 2.0) / 2.0; };
	Source out = source;
	out.mouth_k = kelvin(out.mouth_k);
	out.room_k = kelvin(out.room_k);
	out.sensible_w = share(out.sensible_w, FLOW_STEP);
	out.light_kg_s = share(out.light_kg_s, FLOW_STEP);
	out.pressure_pa = share(out.pressure_pa, FRACTION_STEP); // (the room's, which moves a little at every step)
	out.air_kg_m3 = share(out.air_kg_m3, FRACTION_STEP);
	out.air_cp = share(out.air_cp, FRACTION_STEP);
	out.heater_w = share(out.heater_w, FLOW_STEP);
	out.heater_mol_s = share(out.heater_mol_s, FLOW_STEP);
	out.heater_water_mol_s = share(out.heater_water_mol_s, FLOW_STEP);
	for (Vapour &v : out.vapours) {
		v.mol_s = share(v.mol_s, FLOW_STEP);
		v.x_mouth = share(v.x_mouth, FRACTION_STEP);
		v.x_room = share(v.x_room, FRACTION_STEP);
	}
	for (Source::Gas &g : out.gases) {
		g.mol_s = share(g.mol_s, FLOW_STEP);
		g.x_mouth = share(g.x_mouth, FRACTION_STEP);
		g.x_room = share(g.x_room, FRACTION_STEP);
		g.x_top = share(g.x_top, FRACTION_STEP); // (Stage 813)
	}
	return out;
}

Source between(const Source &from, const Source &to, double share) {
	if (share >= 1.0) {
		return to;
	}
	const auto mix = [share](double a, double b) { return a + (b - a) * share; };
	Source out = to.mouth_m > 0.0 && to.mouth_k > 0.0 ? to : from; // (its mouth, its room and its table: the lab's)
	if (from.mouth_k > 0.0 && to.mouth_k > 0.0) {
		out.mouth_k = mix(from.mouth_k, to.mouth_k);
	}
	out.sensible_w = mix(from.sensible_w, to.sensible_w);
	out.light_kg_s = mix(from.light_kg_s, to.light_kg_s);
	out.heater_w = mix(from.heater_w, to.heater_w);
	out.heater_mol_s = mix(from.heater_mol_s, to.heater_mol_s);
	out.heater_water_mol_s = mix(from.heater_water_mol_s, to.heater_water_mol_s);
	// each kind in either: where one lacks it, none of it flows there (its fractions the other's)
	const auto merge = [&](const auto &a, const auto &b, const auto &same) {
		auto all = b;
		for (auto &g : all) {
			const auto was = std::find_if(a.begin(), a.end(), [&](const auto &o) { return same(o, g); });
			g.mol_s = mix(was != a.end() ? was->mol_s : 0.0, g.mol_s);
			if (was != a.end()) {
				g.x_mouth = mix(was->x_mouth, g.x_mouth);
				g.x_room = mix(was->x_room, g.x_room);
				if constexpr (requires { g.x_top; }) {
					g.x_top = mix(was->x_top, g.x_top); // (Stage 813)
				}
			}
		}
		for (const auto &g : a) {
			if (std::none_of(b.begin(), b.end(), [&](const auto &o) { return same(o, g); })) {
				all.push_back(g);
				all.back().mol_s = mix(g.mol_s, 0.0);
			}
		}
		return all;
	};
	out.vapours = merge(from.vapours, to.vapours, [](const Vapour &a, const Vapour &b) { return a.dh == b.dh && a.ds == b.ds && a.molar_kg == b.molar_kg; });
	out.gases = merge(from.gases, to.gases, [](const Source::Gas &a, const Source::Gas &b) { return a.species == b.species; });
	return out;
}

Source Settle::shown(const Source &now, double seconds) {
	if (!seen) {
		seen = true;
		last = now;
		return now;
	}
	const double step = std::max(seconds, 0.0) / SETTLE_S;
	// the most any flow moved since, a share of itself
	double moved = 0.0;
	const auto note = [&moved](double a, double b) {
		if (const double most = std::max(std::abs(a), std::abs(b)); most > 0.0) {
			moved = std::max(moved, std::abs(a - b) / most);
		}
	};
	note(last.heater_w, now.heater_w);
	note(last.sensible_w, now.sensible_w);
	const auto flow = [](const Source &s) {
		double all = 0.0;
		for (const Vapour &v : s.vapours) {
			all += v.mol_s;
		}
		return all;
	};
	note(flow(last), flow(now));
	if (moved > step) {
		from = between(from, last, share);
		share = 0.0;
	}
	last = now;
	share = std::min(1.0, share + step);
	return between(from, now, share);
}

uint64_t key(const Source &src) {
	uint64_t h = 1469598103934665603ULL;
	const auto mix = [&](double x) {
		unsigned char bits[sizeof x];
		std::memcpy(bits, &x, sizeof x);
		for (const unsigned char c : bits) {
			h = (h ^ c) * 1099511628211ULL;
		}
	};
	for (const double x : { src.mouth_m, src.mouth_k, src.room_k, src.pressure_pa, src.sensible_w, src.light_kg_s, src.air_kg_m3, src.air_cp, src.heater_w, src.heater_mol_s, src.heater_water_mol_s }) {
		mix(x);
	}
	for (const Vapour &v : src.vapours) {
		for (const double x : { v.mol_s, v.x_mouth, v.x_room, v.dh, v.ds, v.dcp, v.molar_kg, v.liquid_kg_m3, v.water ? 1.0 : 0.0 }) {
			mix(x);
		}
	}
	for (const Source::Gas &g : src.gases) { // (Stage 382: those that tint it)
		if (tints(src, g.species)) {
			for (const double x : { static_cast<double>(g.species), g.mol_s, g.x_mouth, g.x_room }) {
				mix(x);
			}
		}
	}
	return h | 1u; // (never nought: nought is none)
}


} // namespace lab::cloud
