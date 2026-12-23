#include "chem/emulsion.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <cmath>

// GAME_SPEC §6 "Drops" (Stage 560); docs/DATA_SOURCES.md "Drops of one liquid in another"

namespace chem::emulsion {

double tension_between(double a, double dispersion_a, double b, double dispersion_b) {
	return std::max(a + b - 2.0 * std::sqrt(std::max(dispersion_a * dispersion_b, 0.0)), 0.0);
}

// (Stage 605, GAME_SPEC §6 "Drops", Soap)
namespace {
constexpr double BOLTZMANN = 1.380649e-23, CHARGE = 1.602176634e-19, AVOGADRO = 6.02214076e23, VACUUM = 8.8541878128e-12; // CODATA 2018
constexpr double PI = 3.14159265358979323846;
constexpr double WATER_ITSELF = 1e-4; // mol/m^3: pure water's own ions at 25 C, the least strength a film's charge is screened by
double asinh_of(double x) {
	return x < 0.0 ? -asinh_of(-x) : log(x + std::sqrt(x * x + 1.0));
}
double tanh_of(double x) {
	const double e = exp(-2.0 * std::abs(x)), t = (1.0 - e) / (1.0 + e);
	return x < 0.0 ? -t : t;
}
// the counter-ions beyond the soap's own, mol/m^3
double others_of(const Film &film) {
	return std::max(film.counter_mol_m3 - film.soap_mol_m3, 0.0);
}
// the free soap's and its counter-ions' mean concentration, mol/m^3
double mean_of(const Film &film) {
	const double free = std::min(film.soap_mol_m3, cmc_mol_m3(film));
	return free > 0.0 ? std::sqrt(free * (free + others_of(film))) : 0.0;
}
} // namespace

Film film_of(const SpeciesTable &table, const CellState &water, double m3, double kelvin) {
	Film film;
	film.kelvin = kelvin;
	film.dielectric = solvent_dielectric(table, kelvin);
	if (!(m3 > 0.0)) {
		return film;
	}
	const std::vector<IonDef> &ions = table.solution().ions;
	std::vector<double> mol(ions.size(), 0.0);
	for (size_t s = water.amount.first(); s < water.amount.size(); s = water.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (water.amount[s] <= 0 || def.phase != Phase::Aqueous) {
			continue;
		}
		for (const IonCount &ion : def.ions) {
			if (ion.count <= 0 || ion.ion < 0) {
				break;
			}
			mol[static_cast<size_t>(ion.ion)] += static_cast<double>(ion.count) * static_cast<double>(water.amount[s]) * 1e-12;
		}
	}
	int soap = -1;
	for (size_t j = 0; j < ions.size(); ++j) {
		film.strength_mol_m3 += 0.5 * mol[j] * static_cast<double>(ions[j].charge * ions[j].charge) / m3;
		soap = soap < 0 && ions[j].soap.cmc > 0.0 && mol[j] > 0.0 ? static_cast<int>(j) : soap;
	}
	if (soap >= 0) {
		const IonDef &it = ions[static_cast<size_t>(soap)];
		film.soap = it.soap;
		film.soap_mol_m3 = mol[static_cast<size_t>(soap)] / m3;
		for (size_t j = 0; j < ions.size(); ++j) {
			if (ions[j].charge * it.charge < 0) {
				film.counter_mol_m3 += mol[j] * static_cast<double>(std::abs(ions[j].charge)) / m3;
			}
		}
	}
	return film;
}

double cmc_mol_m3(const Film &film) {
	if (!(film.soap.cmc > 0.0)) {
		return 0.0;
	}
	const double t = film.kelvin - 298.15, alone = film.soap.cmc * (1.0 + film.soap.cmc_curve * t * t), others = others_of(film);
	// log x = log alone - k log((x + others) / alone): rises with x, nought at x = alone where there are no others
	double lo = log(alone) - 30.0, hi = log(alone);
	for (int i = 0; i < 64; ++i) {
		const double mid = 0.5 * (lo + hi), x = exp(mid);
		(mid + film.soap.salting * log((x + others) / alone) - log(alone) < 0.0 ? lo : hi) = mid;
	}
	return exp(0.5 * (lo + hi));
}

double covered(const Film &film) {
	if (!film.any()) {
		return 0.0;
	}
	const double ka = film.soap.adsorbs * mean_of(film);
	return ka / (1.0 + ka);
}

double lowered(const Film &film) {
	if (!film.any()) {
		return 0.0;
	}
	return 2.0 * GAS_CONSTANT * film.kelvin * film.soap.excess * log(1.0 + film.soap.adsorbs * mean_of(film));
}

Barrier barrier(const Film &film, double radius_m) {
	Barrier out;
	const double sigma = film.soap.charged * FARADAY * film.soap.excess * covered(film); // C/m^2
	if (!(sigma > 0.0) || !(radius_m > 0.0)) {
		return out;
	}
	const double kt = BOLTZMANN * film.kelvin, eps = film.dielectric * VACUUM, n = std::max(film.strength_mol_m3, WATER_ITSELF) * AVOGADRO;
	const double kappa = std::sqrt(2.0 * n * CHARGE * CHARGE / (eps * kt));
	const double psi = 2.0 * kt / CHARGE * asinh_of(sigma / std::sqrt(8.0 * eps * kt * n)); // Grahame's
	const double g = tanh_of(CHARGE * psi / (4.0 * kt));
	const double push = 64.0 * n * kt * g * g; // Pa, at the film's touching
	// over a film's thickness from a tenth of a nanometre to thirty Debye lengths, by even steps of its logarithm
	const double from = 1e-10, to = std::max(30.0 / kappa, 2e-10), ratio = pow(to / from, 1.0 / 400.0);
	out.energy_kt = -1e300;
	out.pressure_pa = -1e300;
	double h = from;
	for (int i = 0; i <= 400; ++i, h *= ratio) {
		const double screened = exp(-kappa * h);
		out.energy_kt = std::max(out.energy_kt, (PI * radius_m * push / (kappa * kappa) * screened - FILM_HAMAKER * radius_m / (12.0 * h)) / kt);
		out.pressure_pa = std::max(out.pressure_pa, push * screened - FILM_HAMAKER / (6.0 * PI * h * h * h));
	}
	return out;
}

double holds_pa(const Film &film, double drop_m) {
	if (!film.any() || !(drop_m > 0.0)) {
		return 0.0;
	}
	const double radius = 0.5 * drop_m;
	const Barrier b = barrier(film, radius);
	return b.energy_kt > 0.0 && b.pressure_pa > 0.0 ? b.pressure_pa * HOLDS_M / radius : 0.0;
}

double capillary_m(const Pair &pair) {
	return pair.known() ? std::sqrt(pair.tension / ((pair.dense_kg_m3 - pair.light_kg_m3) * pair.field)) : 0.0;
}

double broken_m(const Pair &pair, double watts_kg, bool rising) {
	if (!pair.known() || !(watts_kg > 0.0)) {
		return 0.0;
	}
	const double around = rising ? pair.dense_kg_m3 : pair.light_kg_m3;
	return HINZE * pow(pair.tension / around, 0.6) * pow(watts_kg, -0.4);
}

// an eddy as wide as the liquid: its turns a second, (eps / L^2)^(1/3), L = V^(1/3)
static double turns_s(double watts_kg, double volume_m3) {
	return cbrt(watts_kg) / pow(volume_m3, 2.0 / 9.0);
}

double spread_s(double watts_kg, double volume_m3) {
	return watts_kg > 0.0 && volume_m3 > 0.0 ? SPREAD / turns_s(watts_kg, volume_m3) : 0.0;
}

double stirred_m(const Pair &pair, double drop_m, double watts_kg, double volume_m3, double seconds, bool rising) {
	const double to = broken_m(pair, watts_kg, rising), widest = capillary_m(pair);
	const double from = drop_m > 0.0 ? std::min(drop_m, widest) : widest;
	if (!(to > 0.0) || !(volume_m3 > 0.0) || !(from > to)) {
		return from; // (a gentler stir breaks none of them; that they merge in it is left out, §20)
	}
	const double turns = turns_s(watts_kg, volume_m3);
	return to * pow(from / to, exp(-turns * seconds / TURNS));
}

double front_m_s(const Pair &pair, double drop_m, double share, bool rising) {
	if (!pair.known() || !(drop_m > 0.0) || !(share > 0.0) || !(share < 1.0)) {
		return 0.0;
	}
	const double rho = rising ? pair.dense_kg_m3 : pair.light_kg_m3, mu = rising ? pair.dense_pa_s : pair.light_pa_s, inside = rising ? pair.light_pa_s : pair.dense_pa_s;
	const double mobile = 3.0 * (mu + inside) / (2.0 * mu + 3.0 * inside); // Hadamard and Rybczynski's
	const double archimedes = rho * (pair.dense_kg_m3 - pair.light_kg_m3) * pair.field * drop_m * drop_m * drop_m / (mu * mu);
	const double x = 0.01 * archimedes;
	// Ishii and Zuber's single drop, 9.72 ((1 + 0.01 Ar)^(4/7) - 1): near nought by its series (Stokes', Ar / 18)
	const double reynolds = x < 1e-4 ? 9.72 * (4.0 / 7.0) * x * (1.0 - 3.0 / 14.0 * x) : 9.72 * (pow(1.0 + x, 4.0 / 7.0) - 1.0);
	if (!(reynolds > 0.0)) {
		return 0.0;
	}
	const double rest = 1.0 - share;
	const double lambda = rest / (2.0 * share * mobile) * exp(2.5 * share / (1.0 - 0.61 * share));
	// the drag left past Stokes'; none of it, the law's limit: Ar (1 - share)^2 / (36 lambda share) of mu / (rho d)
	const double drag = (archimedes / (6.0 * reynolds * reynolds) - 3.0 / (mobile * reynolds)) * 5.0 * pow(mobile, -1.5) * pow(share / rest, 0.45) * rest;
	const double creeping = archimedes * rest * rest / (36.0 * lambda * share);
	const double y = drag > 0.0 ? archimedes * drag * rest * rest / (54.0 * lambda * lambda * share * share) : 0.0;
	const double speed = y > 1e-8 ? 3.0 * lambda * share / drag * (std::sqrt(1.0 + y) - 1.0) : creeping;
	return SWARM * speed * mu / (rho * drop_m);
}

Merging merging_s(const Pair &pair, double drop_m, double packed_m, bool rising) {
	Merging out;
	if (!pair.known() || !(drop_m > 0.0)) {
		return out;
	}
	const double mu = rising ? pair.dense_pa_s : pair.light_pa_s;
	const double laplace = pow((pair.dense_kg_m3 - pair.light_kg_m3) * pair.field / pair.tension, 0.6) * pow(std::max(packed_m, drop_m), 0.2) * drop_m;
	const double flat = laplace / (laplace + 4.7); // 1 - 4.7 / (La + 4.7)
	const double root = std::sqrt(flat);
	const double touching = 0.3025 * drop_m * root; // the radius two drops touch over
	const double channel = 0.5 * drop_m * (4.7 / (laplace + 4.7)) / (1.0 + root); // 0.5 d (1 - sqrt(flat))
	constexpr double SIX_PI = 18.849555921538759;
	const double film = pow(SIX_PI, 7.0 / 6.0) * mu * pow(channel, 7.0 / 3.0) / (4.0 * pow(pair.tension, 5.0 / 6.0) * pow(HAMAKER, 1.0 / 6.0) * ASYMMETRY);
	out.each_other = film / touching;
	out.boundary = film / (1.7320508075688772 * touching);
	return out;
}

namespace {

// the share of drops in what the stirring left, and the packing's, the mean of its two ends
double held_share(const Batch &batch) {
	return std::clamp(batch.share, 1e-9, 0.85);
}

double packed_of(double held, double drops, double whole) {
	return (drops - held * whole) / (0.5 * (held + PACKED) - held);
}

} // namespace

double packed_m3(const Batch &batch) {
	const double whole = batch.light_m3 + batch.dense_m3;
	return std::clamp(packed_of(held_share(batch), batch.rising ? batch.light_m3 : batch.dense_m3, whole), 0.0, whole);
}

Parted part(const Pair &pair, const Batch &batch, double seconds) {
	Parted out;
	out.grown_m = std::max(batch.grown_m, batch.drop_m);
	const double drops_start = batch.rising ? batch.light_m3 : batch.dense_m3, around_start = batch.rising ? batch.dense_m3 : batch.light_m3;
	const auto finish = [&] {
		out.light_m3 = batch.light_m3;
		out.dense_m3 = batch.dense_m3;
		out.done = true;
		return out;
	};
	if (!pair.known() || !(batch.area_m2 > 0.0) || !(batch.drop_m > 0.0) || !(drops_start > 0.0) || !(around_start > 0.0)) {
		return finish();
	}
	const double held = held_share(batch), widest = capillary_m(pair);
	// (Stage 605) a soap's films: DLVO's most for a drop a metre across (its energy goes as the radius, its pressure not)
	const Barrier unit = pair.film.any() ? barrier(pair.film, 1.0) : Barrier{};
	double drops = drops_start, around = around_start, left = seconds;
	// The packing under the boundary holds what the front has gathered of them; the rest is as the stirring left it
	for (int round = 0; round < 2000 && left > 0.0; ++round) {
		const double whole = drops + around;
		double packed = packed_of(held, drops, whole); // m^3
		const bool gathered = !(packed < whole); // the front has met the packing
		packed = std::clamp(packed, 0.0, whole);
		const double deep = packed / batch.area_m2;
		const double covers = std::min(deep / out.grown_m, 1.0); // the share of the boundary its drops lie along
		// parted: its last drops lie here and there
		if (gathered && covers < SCATTERED) {
			return finish();
		}
		const Merging merging = merging_s(pair, out.grown_m, deep, batch.rising);
		// (Stage 605) where a soap's films keep the drops apart they merge only as hard as the packing presses them: its
		// weight in the field over the boundary's films past what those stand
		const double radius = 0.5 * out.grown_m, pressing = (pair.dense_kg_m3 - pair.light_kg_m3) * pair.field * PACKED * deep;
		const bool kept = unit.energy_kt * radius > 0.0 && unit.pressure_pa > 0.0 && pressing < unit.pressure_pa * HOLDS_M / radius;
		const double joins = kept ? 0.0 : 2.0 * PACKED * out.grown_m / (3.0 * merging.boundary) * batch.area_m2 * (gathered ? covers : 1.0); // m^3/s
		const double front = gathered ? 0.0 : front_m_s(pair, batch.drop_m, held, batch.rising) * batch.area_m2;
		const double grows = kept ? 0.0 : out.grown_m / (6.0 * merging.each_other);
		// a step of a hundredth of what moves, and no further than the front meets the packing
		double dt = joins > 0.0 ? std::min(left, 0.01 * drops / joins) : left;
		dt = grows > 0.0 ? std::min(dt, 0.02 * out.grown_m / grows) : dt;
		if (front > 0.0) {
			dt = std::min(dt, std::max(0.02 * whole, whole - packed) * 0.5 / front);
		}
		dt = std::max(dt, 1e-9 * seconds);
		double joined = joins * dt;
		if (!gathered) {
			// what is merged was brought by the front: the packing is never under nought
			const double freed = std::min(front * dt, around);
			joined = std::min(joined, std::max((drops - held * (drops + around - freed)) / (1.0 - held), 0.0));
			around -= freed;
		} else {
			// the packing gives up the liquid between the drops as they merge
			around -= std::min(around, joined * around / drops);
		}
		drops -= std::min(drops, joined);
		out.grown_m = std::min(out.grown_m + grows * dt, std::max(batch.drop_m, std::min(widest, deep)));
		left -= dt;
		if (!(drops > 0.0) || !(around > 0.0)) {
			return finish();
		}
	}
	const double light = batch.rising ? drops : around, dense = batch.rising ? around : drops;
	out.light_m3 = std::max(batch.light_m3 - light, 0.0);
	out.dense_m3 = std::max(batch.dense_m3 - dense, 0.0);
	return out;
}

} // namespace chem::emulsion
