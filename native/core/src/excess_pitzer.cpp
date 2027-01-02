#include "excess.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

// Pitzer's electrolytes (GAME_SPEC §10): Debye and Hueckel's term, the ions' pairs and the mixing of like ions, with
// their change with temperature (Stage 341) and their volumes (Stage 427). Moved out of thermo.cpp as it was (Stage 552).
namespace chem {

namespace excess {

namespace {

// g(x) = 2 (1 - (1 + x) e^-x) / x^2 and h(x) = e^-x - g(x), by their series
// where they cancel (GAME_SPEC §10)
void pitzer_g(double x, double &g, double &h) {
	if (x < 1e-3) {
		g = 1.0 - x * (2.0 / 3.0 - x * (0.25 - x / 15.0));
		h = -x * (1.0 / 3.0 - x * (0.25 - x * 0.1));
		return;
	}
	const double e = exp(-x);
	g = 2.0 * (1.0 - (1.0 + x) * e) / (x * x);
	h = e - g;
}

// (Stage 321, GAME_SPEC §10, Mixed electrolytes) J(x) and x J'(x), the integral of the unsymmetrical mixing of ions of
// one sign: Harvie's Chebyshev fit (Pitzer 1991, Appendix B, Table B-1; PHREEQC's ETHETA_PARAMS), one series below
// x = 1 in z = 4 x^0.2 - 2 and one above in z = (40 x^-0.1 - 22) / 9
constexpr std::array<double, 21> J_BELOW{ 1.925154014814667, -0.060076477753119, -0.029779077456514, -0.007299499690937, 0.000388260636404,
	0.000636874599598, 0.000036583601823, -0.000045036975204, -0.000004537895710, 0.000002937706971, 0.000000396566462, -0.000000202099617,
	-0.000000025267769, 0.000000013522610, 0.000000001229405, -0.000000000821969, -0.000000000050847, 0.000000000046333, 0.000000000001943,
	-0.000000000002563, -0.000000000010991 };
constexpr std::array<double, 21> J_ABOVE{ 0.628023320520852, 0.462762985338493, 0.150044637187895, -0.028796057604906, -0.036552745910311,
	-0.001668087945272, 0.006519840398744, 0.001130378079086, -0.000887171310131, -0.000242107641309, 0.000087294451594, 0.000034682122751,
	-0.000004583768938, -0.000003548684306, -0.000000250453880, 0.000000216991779, 0.000000080779570, 0.000000004558555, -0.000000006944757,
	-0.000000002849257, 0.000000000237816 };

void mixing_j(double x, double &j, double &x_jp) {
	const bool below = x <= 1.0;
	const double power = below ? pow(x, 0.2) : pow(x, -0.1);
	const double z = below ? 4.0 * power - 2.0 : (40.0 * power - 22.0) / 9.0;
	const double x_dz = below ? 0.8 * power : -4.0 * power / 9.0; // x dz/dx
	const std::array<double, 21> &a = below ? J_BELOW : J_ABOVE;
	// Clenshaw's recurrence: b_k = z b_k+1 - b_k+2 + a_k, and its derivative in z, d_k = b_k+1 + z d_k+1 - d_k+2
	double b0 = 0.0, b1 = 0.0, b2 = 0.0, d0 = 0.0, d1 = 0.0, d2 = 0.0;
	for (size_t k = a.size(); k-- > 0;) {
		b2 = b1;
		b1 = b0;
		d2 = d1;
		d1 = d0;
		b0 = z * b1 - b2 + a[k];
		d0 = b1 + z * d1 - d2;
	}
	j = x / 4.0 - 1.0 + 0.5 * (b0 - b2);
	x_jp = x / 4.0 + 0.5 * x_dz * (d0 - d2);
}

// (Stage 387) J's series apart from x / 4 - 1, T(y) = (b_0 - b_2) / 2, and its first five derivatives in y = ln x: the
// series' derivatives in z by Clenshaw's recurrence differentiated (b_k^(m) = m b_k+1^(m-1) + z b_k+1^(m) - b_k+2^(m)),
// and z's in y, w = dz/dy, with dw/dy = k w (k 0.2 below x = 1, -0.1 above), so that d^n T/dy^n = sum_m c_nm k^(n-m)
// T^(m)(z) w^m, c_n+1,m = c_n,m-1 + m c_n,m (Stirling's numbers of the second kind). `below`: which of the two fits
constexpr size_t J_ORDERS = 6;
using JSeries = std::array<double, J_ORDERS>;
JSeries mixing_j_series(double x, bool below) {
	const double power = below ? pow(x, 0.2) : pow(x, -0.1);
	const double z = below ? 4.0 * power - 2.0 : (40.0 * power - 22.0) / 9.0;
	const double w = below ? 0.8 * power : -4.0 * power / 9.0; // x dz/dx
	const double k = below ? 0.2 : -0.1;
	const std::array<double, 21> &a = below ? J_BELOW : J_ABOVE;
	std::array<double, J_ORDERS> b0{}, b1{}, b2{};
	for (size_t i = a.size(); i-- > 0;) {
		b2 = b1;
		b1 = b0;
		b0[0] = z * b1[0] - b2[0] + a[i];
		for (size_t m = 1; m < J_ORDERS; ++m) {
			b0[m] = static_cast<double>(m) * b1[m - 1] + z * b1[m] - b2[m];
		}
	}
	std::array<double, J_ORDERS> f{}; // T's derivatives in z
	for (size_t m = 0; m < J_ORDERS; ++m) {
		f[m] = 0.5 * (b0[m] - b2[m]);
	}
	JSeries out{};
	out[0] = f[0];
	std::array<double, J_ORDERS> c{}; // c_nm k^(n-m), row n
	c[1] = 1.0;
	for (size_t n = 1; n < J_ORDERS; ++n) {
		double sum = 0.0, wm = 1.0;
		for (size_t m = 1; m <= n; ++m) {
			wm *= w;
			sum += c[m] * f[m] * wm;
		}
		out[n] = sum;
		if (n + 1 < J_ORDERS) {
			for (size_t m = n + 1; m >= 1; --m) { // the next row
				c[m] = c[m - 1] + static_cast<double>(m) * k * c[m];
			}
		}
	}
	return out;
}

// (Stage 387) J's series kept in a table in y = ln x, every 1/32 from x = e^-10 to e^6, each node with T and its
// derivatives to the fifth (the fits' own at x = 1 on either side of it: a cell takes the fit it lies in), and read by
// quintic Hermite's interpolation of T, T' and, for the layers, T'' and T''': within 1e-13 of the series, from one log
// a pass for every product instead of a power and a series each (the excess's most of its cost until then)
constexpr double J_Y_LOW = -10.0, J_Y_HIGH = 6.0, J_STEPS_PER_UNIT = 32.0;
constexpr size_t J_NODES = static_cast<size_t>((J_Y_HIGH - J_Y_LOW) * J_STEPS_PER_UNIT) + 1;
constexpr size_t J_NODE_ONE = static_cast<size_t>(-J_Y_LOW * J_STEPS_PER_UNIT); // the node at x = 1
struct JTable {
	std::array<JSeries, J_NODES> node{}; // each node by the fit of the cell on its left (the first's: the cell's right)
	JSeries one_above{}; // the node at x = 1 by the fit above it
	std::array<double, 17> ln{}; // ln n, n to 16: a product's
};
const JTable &j_table() {
	static const JTable table = [] {
		JTable t;
		for (size_t i = 0; i < J_NODES; ++i) {
			const double y = J_Y_LOW + static_cast<double>(i) / J_STEPS_PER_UNIT;
			t.node[i] = mixing_j_series(exp(y), i <= J_NODE_ONE);
		}
		t.one_above = mixing_j_series(1.0, false);
		for (size_t n = 1; n < t.ln.size(); ++n) {
			t.ln[n] = log(static_cast<double>(n));
		}
		return t;
	}();
	return table;
}

// T's derivatives 0..orders-1 at y, by the table (false: y past it)
bool mixing_j_table(double y, size_t orders, JSeries &out) {
	if (!(y >= J_Y_LOW && y < J_Y_HIGH)) {
		return false;
	}
	const JTable &t = j_table();
	const double u = (y - J_Y_LOW) * J_STEPS_PER_UNIT;
	auto i = static_cast<size_t>(u);
	if (i >= J_NODES - 1) {
		i = J_NODES - 2;
	}
	const double s = u - static_cast<double>(i), h = 1.0 / J_STEPS_PER_UNIT;
	const JSeries &lo = i == J_NODE_ONE && s > 0.0 ? t.one_above : t.node[i]; // (x = 1 itself the fit below's, as the series has it)
	const JSeries &hi = t.node[i + 1];
	// quintic Hermite's basis on [0, 1]: values, first and second derivatives at either end
	const double s2 = s * s, s3 = s2 * s, s4 = s3 * s, s5 = s4 * s;
	const double h00 = 1.0 - 10.0 * s3 + 15.0 * s4 - 6.0 * s5, h01 = 10.0 * s3 - 15.0 * s4 + 6.0 * s5;
	const double h10 = s - 6.0 * s3 + 8.0 * s4 - 3.0 * s5, h11 = -4.0 * s3 + 7.0 * s4 - 3.0 * s5;
	const double h20 = 0.5 * (s2 - 3.0 * s3 + 3.0 * s4 - s5), h21 = 0.5 * (s3 - 2.0 * s4 + s5);
	for (size_t n = 0; n < orders; ++n) {
		out[n] = h00 * lo[n] + h01 * hi[n] + h * (h10 * lo[n + 1] + h11 * hi[n + 1]) + h * h * (h20 * lo[n + 2] + h21 * hi[n + 2]);
	}
	return true;
}

// (Stage 387) J, x J', and for the slope and curve layers x^2 J'' and x^3 J''' (excess_pass), at x = e^y: by the table,
// or past it by the series
struct JLayers {
	double j = 0.0, p1 = 0.0, p2 = 0.0, p3 = 0.0; // J, x J', x^2 J'', x^3 J'''
};
JLayers mixing_j_at(double x, double y, bool layered) {
	JSeries d{};
	const size_t orders = layered ? 4 : 2;
	if (!mixing_j_table(y, orders, d)) {
		d = mixing_j_series(x, x <= 1.0);
	}
	JLayers out;
	out.j = x / 4.0 - 1.0 + d[0];
	out.p1 = x / 4.0 + d[1];
	if (layered) { // x^2 J'' = D2 - D1, x^3 J''' = D3 - 3 D2 + 2 D1, D_n J's n-th derivative in y (x / 4's cancel)
		out.p2 = d[2] - d[1];
		out.p3 = d[3] - 3.0 * d[2] + 2.0 * d[1];
	}
	return out;
}

// Pitzer's excess (GAME_SPEC §10): F = G_ex / (w R T) per kg of water, as a
// function of the molalities, and its derivatives ln gamma_j = dF/dm_j. The
// solvent's share follows: w d(wF)/dw = F - sum m_j F_j, per kg.
// (a Subset: excess.hpp)

// (Stage 341, GAME_SPEC §10, The excess with temperature) The excess's three layers, each at 25 °C: its value (0), its
// slope in T (1) and its curve (2). Each term of Pitzer's F is linear in A_phi and the parameters (b and the alphas
// hold), so a layer is F with A_phi and every parameter replaced by its own slope or curve (A_phi's: Archer and Wang's
// table; a parameter's: its A1-A5, PHREEQC's pitzer.dat). E-theta alone is not linear in A_phi: its slope and curve
// by central differences in A_phi.
constexpr size_t LAYERS = 3;
// (Stage 341) the temperature terms' range: their sources' fits (pitzer.dat's to about 6 mol/kg of NaCl, Silvester and
// Pitzer's to each salt's own, mostly under it) hold to an ionic strength of about 6; past it extrapolated, a nitrate's
// m^2 terms took a brine's heat capacity below nought (KNO3 at 20 mol/kg). excess_of makes it a soft edge, put at 10 so
// that it leaves the fits' own range as it is (NaCl at 6 mol/kg: its layers' molality 0.2 % under its own). psi's m^3
// terms at 25 C take the same edge (Stage 343's, folded in: an acid salt's film past it)
constexpr double WARM_MOST_IONIC_STRENGTH = 10.0;

double layer_of(size_t layer, double value, const Warm &w) {
	return layer == 0 ? value : w[layer - 1];
}

// (Stage 341) what of the model a pass takes: every term; in the value layer psi's and the held pairs' (Stage 563) alone, the
// other layers whole; or every other term, added to what the layers hold
enum class PassTerms { All, HeldAtValue, AddRest };

// one pass over the layers [first, last) at molalities `scale` times the mixture's, into mix.ln_gamma (layer 0),
// mix.ln_gamma_slope (1), mix.ln_gamma_curve (2) and the solvent's
void excess_pass(const SolutionDef &model, Mix &mix, const Subset *subset, size_t first, size_t last, double scale, PassTerms terms = PassTerms::All) {
	const size_t n = subset ? subset->ion_count : model.ions.size();
	const auto ion = [&](size_t k) { return subset ? static_cast<size_t>(subset->ions[k]) : k; };
	const std::array<double, LAYERS> a_phi{ model.a_phi, model.a_phi_slope, model.a_phi_curve };
	PerParticle<double> m(model.ions.size(), unset); // (Stage 64: the table's own particles only are set and read; Stage 575: as many as it has)
	const bool mixes = !model.thetas.empty() || !model.psis.empty();
	if (subset != nullptr && mixes) {
		std::fill(m.begin(), m.begin() + static_cast<std::ptrdiff_t>(model.ions.size()), 0.0); // (Stage 321: a mixing term reads any)
	}
	// (Stage 321) the charges present and the molality of each one's ions, in the order they are met
	struct Charge {
		int32_t z;
		double m;
		std::array<double, LAYERS> d;
	};
	std::array<Charge, PARTICLES_IN_PLACE> charges; // (only those met are set and read: a charge each, of the few a table's ions have)
	size_t charge_count = 0;
	const auto charge_of = [&](int32_t z) -> Charge & {
		for (size_t k = 0; k < charge_count; ++k) {
			if (charges[k].z == z) {
				return charges[k];
			}
		}
		charges[charge_count] = Charge{ z, 0.0, {} };
		return charges[charge_count++];
	};
	// (Stage 387) the particles present, in order: only theirs are summed and differentiated (an absent one adds nought
	// to every sum, and no term of a pair, a triple or E-theta reaches it: its ln gamma is its charge's alone, below), the
	// same values bit for bit
	PerParticle<ParticleIndex> present(model.ions.size(), unset);
	size_t present_count = 0;
	double ionic = 0.0, z_sum = 0.0;
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		if (mix.particles[j] == 0.0) {
			m[j] = 0.0;
			continue;
		}
		present[present_count++] = static_cast<ParticleIndex>(j);
		m[j] = mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT;
		if (scale != 1.0) {
			m[j] *= scale;
		}
		const double z = static_cast<double>(model.ions[j].charge);
		ionic += 0.5 * m[j] * z * z;
		z_sum += m[j] * (z < 0.0 ? -z : z);
		if (m[j] > 0.0) {
			charge_of(model.ions[j].charge).m += m[j];
		}
	}
	if (!(ionic > 0.0)) {
		return; // only neutral particles: ideal
	}
	const double s = std::sqrt(ionic);
	const double lnp = log(1.0 + model.b * s);
	std::array<double, LAYERS> f{}, d_ionic{}, d_z{}; // F, dF/dI, dF/dZ
	std::array<PerParticle<double>, LAYERS> d{ PerParticle<double>(model.ions.size(), unset), PerParticle<double>(model.ions.size(), unset),
		PerParticle<double>(model.ions.size(), unset) }; // dF/dm_j
	// (Stage 341) the layers every term but psi's is taken in, and those psi's is
	const size_t from = terms == PassTerms::HeldAtValue && first == 0 ? 1 : first;
	const size_t psi_to = terms == PassTerms::AddRest ? first : last;
	for (size_t L = first; L < last; ++L) {
		if (L >= from) {
			f[L] = -a_phi[L] * 4.0 * ionic / model.b * lnp;
			d_ionic[L] = -a_phi[L] * (4.0 / model.b * lnp + 2.0 * s / (1.0 + model.b * s)); // df/dI
		}
		for (size_t k = 0; k < present_count; ++k) {
			d[L][present[k]] = 0.0;
		}
	}
	// g and h of each exponent once: pairs share them (alpha2 is 12 for most)
	struct Known {
		double alpha = 0.0, g = 0.0, h = 0.0;
	};
	std::array<Known, 4> known{};
	size_t kept = 0;
	const auto of = [&](double alpha, double &g, double &h) {
		for (size_t k = 0; k < kept; ++k) {
			if (known[k].alpha == alpha) {
				g = known[k].g;
				h = known[k].h;
				return;
			}
		}
		pitzer_g(alpha * s, g, h);
		if (kept < known.size()) {
			known[kept++] = Known{ alpha, g, h };
		}
	};
	const size_t pair_count = subset ? subset->pair_count : model.pairs.size();
	for (size_t k = 0; k < pair_count; ++k) {
		const PairDef &p = model.pairs[subset ? static_cast<size_t>(subset->pairs[k]) : k];
		const auto c = static_cast<size_t>(p.cation), a = static_cast<size_t>(p.anion);
		const double mm = m[c] * m[a];
		if (!(mm > 0.0) || p.edge > 0.0) { // (Stage 1932: one with an edge of its own is added after, by edged)
			continue;
		}
		double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0;
		of(p.alpha1, g1, h1);
		of(p.alpha2, g2, h2);
		const double zc = static_cast<double>(model.ions[c].charge), za = static_cast<double>(-model.ions[a].charge);
		// (Stage 563) a held pair's value layer is taken at the edge, where psi's is
		for (size_t L = p.held ? first : from; L < (p.held ? psi_to : last); ++L) {
			const double beta0 = layer_of(L, p.beta0, p.w_beta0), beta1 = layer_of(L, p.beta1, p.w_beta1), beta2 = layer_of(L, p.beta2, p.w_beta2);
			const double b_ca = beta0 + beta1 * g1 + beta2 * g2;
			const double b_ionic = (beta1 * h1 + beta2 * h2) / ionic; // dB/dI
			const double c_ca = layer_of(L, p.c_phi, p.w_c_phi) / (2.0 * std::sqrt(zc * za));
			// m_c m_a (2 B + Z C), Z the sum over every ion of m |z| (Pitzer 1991; until Stage 47 this read 2 m_c m_a (B +
			// Z C), which counts C twice: no pair with a C^phi was gated where it shows, 2:2 salts above 0.5 mol/kg)
			f[L] += mm * (2.0 * b_ca + z_sum * c_ca);
			d[L][c] += m[a] * (2.0 * b_ca + z_sum * c_ca);
			d[L][a] += m[c] * (2.0 * b_ca + z_sum * c_ca);
			d_ionic[L] += 2.0 * mm * b_ionic;
			d_z[L] += mm * c_ca;
		}
	}
	// (Stage 321, GAME_SPEC §10, Mixed electrolytes) two ions of one sign: m_i m_j (2 theta + m_k psi), each pair and
	// each triple once
	for (const ThetaDef &t : model.thetas) {
		const auto a = static_cast<size_t>(t.a), b = static_cast<size_t>(t.b);
		const double mm = m[a] * m[b];
		if (!(mm > 0.0)) {
			continue;
		}
		for (size_t L = from; L < last; ++L) {
			const double theta = layer_of(L, t.theta, t.w);
			f[L] += 2.0 * mm * theta;
			d[L][a] += 2.0 * m[b] * theta;
			d[L][b] += 2.0 * m[a] * theta;
		}
	}
	for (const PsiDef &p : model.psis) {
		const auto a = static_cast<size_t>(p.a), b = static_cast<size_t>(p.b), c = static_cast<size_t>(p.c);
		const double mmm = m[a] * m[b] * m[c];
		if (!(mmm > 0.0)) {
			continue;
		}
		for (size_t L = first; L < psi_to; ++L) {
			const double psi = layer_of(L, p.psi, p.w);
			f[L] += mmm * psi;
			d[L][a] += m[b] * m[c] * psi;
			d[L][b] += m[a] * m[c] * psi;
			d[L][c] += m[a] * m[b] * psi;
		}
	}
	// and, for ions of one sign and unlike charges, E-theta (Pitzer 1991, Appendix B): what Debye and Hückel's
	// screening gives them apart from like charges, 2 m_i m_j E-theta(z_i, z_j, I), summed by charge
	if (model.unsymmetrical) {
		struct Integral {
			int32_t product;
			JLayers j;
		};
		// (Stage 387) at A_phi (x_one): J and x J', and for the slope and curve layers x^2 J'' and x^3 J''' with them, by
		// the table (until then the series a product, and the layers by central differences at A_phi (1 +- 1e-3): two more)
		const bool layered = last > 1;
		std::array<Integral, 16> known_j; // (only those met are set and read; past 16, worked out again)
		size_t known_count = 0;
		const double x_one = 6.0 * a_phi[0] * s;
		const double y_one = x_one > 0.0 ? log(x_one) : -HUGE_VAL; // (one log a pass: a product's y is y_one + ln product)
		const auto at = [&](int32_t product) -> JLayers {
			for (size_t k = 0; k < known_count; ++k) {
				if (known_j[k].product == product) {
					return known_j[k].j;
				}
			}
			const JTable &t = j_table();
			const auto p = static_cast<size_t>(product);
			const double x = x_one * static_cast<double>(product);
			const double y = p < t.ln.size() ? y_one + t.ln[p] : log(x);
			const JLayers j = mixing_j_at(x, y, layered);
			if (known_count < known_j.size()) {
				known_j[known_count++] = Integral{ product, j };
			}
			return j;
		};
		for (size_t a = 0; a < charge_count; ++a) {
			for (size_t b = a + 1; b < charge_count; ++b) {
				const int32_t zi = charges[a].z, zj = charges[b].z;
				if (zi * zj <= 0) {
					continue; // (unlike charges of one sign only)
				}
				const double zz = static_cast<double>(zi * zj), mi = charges[a].m, mj = charges[b].m;
				const JLayers ij = at(zi * zj), ii = at(zi * zi), jj = at(zj * zj);
				const double e0 = zz / (4.0 * ionic) * (ij.j - 0.5 * ii.j - 0.5 * jj.j);
				const double e_ionic0 = zz / (8.0 * ionic * ionic) * (ij.p1 - 0.5 * ii.p1 - 0.5 * jj.p1) - e0 / ionic;
				// (Stage 387) its derivatives in A_phi, x being A_phi's multiple: for E's sum S of J, dS/dA = sum c x J' / A and
				// d2S/dA2 = sum c x^2 J'' / A^2; for E_I's sum of x J', sum c (x J' + x^2 J'') / A and sum c (2 x^2 J'' + x^3 J''') / A^2
				double e_a = 0.0, e_aa = 0.0, ei_a = 0.0, ei_aa = 0.0;
				if (layered && a_phi[0] > 0.0) {
					const double s1 = ij.p1 - 0.5 * ii.p1 - 0.5 * jj.p1, s2 = ij.p2 - 0.5 * ii.p2 - 0.5 * jj.p2, s3 = ij.p3 - 0.5 * ii.p3 - 0.5 * jj.p3;
					const double by = 1.0 / a_phi[0];
					e_a = zz / (4.0 * ionic) * s1 * by;
					e_aa = zz / (4.0 * ionic) * s2 * by * by;
					ei_a = zz / (8.0 * ionic * ionic) * (s1 + s2) * by - e_a / ionic;
					ei_aa = zz / (8.0 * ionic * ionic) * (2.0 * s2 + s3) * by * by - e_aa / ionic;
				}
				for (size_t L = from; L < last; ++L) {
					double e_l = e0, e_ionic_l = e_ionic0;
					if (L > 0) { // dE/dT = E_A A', d2E/dT2 = E_AA A'^2 + E_A A''
						e_l = L == 1 ? e_a * a_phi[1] : e_aa * a_phi[1] * a_phi[1] + e_a * a_phi[2];
						e_ionic_l = L == 1 ? ei_a * a_phi[1] : ei_aa * a_phi[1] * a_phi[1] + ei_a * a_phi[2];
					}
					f[L] += 2.0 * mi * mj * e_l;
					d_ionic[L] += 2.0 * mi * mj * e_ionic_l;
					charges[a].d[L] += 2.0 * mj * e_l;
					charges[b].d[L] += 2.0 * mi * e_l;
				}
			}
		}
	}
	for (size_t L = first; L < last; ++L) {
		PerParticle<double> &out = L == 0 ? mix.ln_gamma : L == 1 ? mix.ln_gamma_slope : mix.ln_gamma_curve;
		const bool adds = terms == PassTerms::AddRest;
		double weighted = 0.0;
		for (size_t k = 0; k < present_count; ++k) {
			const size_t j = present[k];
			const double z = static_cast<double>(model.ions[j].charge);
			if (m[j] > 0.0) {
				d[L][j] += charge_of(model.ions[j].charge).d[L];
			}
			const double own = d[L][j] + d_ionic[L] * 0.5 * z * z + d_z[L] * (z < 0.0 ? -z : z);
			weighted += m[j] * own;
			out[j] = adds ? out[j] + own : own;
		}
		// (Stage 387) an absent particle's: its charge's alone, each charge's once (as present ones' with nought for d)
		constexpr int32_t KEPT_CHARGE = 4;
		std::array<double, 2 * KEPT_CHARGE + 1> by_charge;
		std::array<bool, 2 * KEPT_CHARGE + 1> known_charge{};
		const auto own_absent = [&](int32_t charge) {
			const double z = static_cast<double>(charge);
			return 0.0 + d_ionic[L] * 0.5 * z * z + d_z[L] * (z < 0.0 ? -z : z);
		};
		for (size_t k = 0; k < n; ++k) {
			const size_t j = ion(k);
			if (mix.particles[j] != 0.0) {
				continue;
			}
			const int32_t charge = model.ions[j].charge;
			double own = 0.0;
			if (charge >= -KEPT_CHARGE && charge <= KEPT_CHARGE) {
				const auto c = static_cast<size_t>(charge + KEPT_CHARGE);
				if (!known_charge[c]) {
					by_charge[c] = own_absent(charge);
					known_charge[c] = true;
				}
				own = by_charge[c];
			} else {
				own = own_absent(charge);
			}
			out[j] = adds ? out[j] + own : own;
		}
		double &solvent = L == 0 ? mix.solvent_excess : L == 1 ? mix.solvent_slope : mix.solvent_curve;
		solvent = (terms == PassTerms::AddRest ? solvent : 0.0) + (f[L] - weighted) / SOLVENT_MOL_PER_UNIT;
	}
}

// (Stage 1932, GAME_SPEC §10 "Past a pair's edge") A number with its first and second derivatives by the five amounts a pair's own
// terms read: its cation's and anion's quanta, every ion's z^2 / 2 and |z| summed, and the solvent's
struct Jet {
	static constexpr size_t N = 5;
	double v = 0.0;
	std::array<double, N> d{};
	std::array<double, N * N> h{};
};

Jet amount(double v, size_t of) {
	Jet out;
	out.v = v;
	out.d[of] = 1.0;
	return out;
}

// f(x), by f's value and its two derivatives there
Jet through(const Jet &x, double f, double f1, double f2) {
	Jet out;
	out.v = f;
	for (size_t i = 0; i < Jet::N; ++i) {
		out.d[i] = f1 * x.d[i];
		for (size_t j = 0; j < Jet::N; ++j) {
			out.h[i * Jet::N + j] = f1 * x.h[i * Jet::N + j] + f2 * x.d[i] * x.d[j];
		}
	}
	return out;
}

Jet operator*(const Jet &a, const Jet &b) {
	Jet out;
	out.v = a.v * b.v;
	for (size_t i = 0; i < Jet::N; ++i) {
		out.d[i] = a.d[i] * b.v + a.v * b.d[i];
		for (size_t j = 0; j < Jet::N; ++j) {
			out.h[i * Jet::N + j] = a.h[i * Jet::N + j] * b.v + a.d[i] * b.d[j] + a.d[j] * b.d[i] + a.v * b.h[i * Jet::N + j];
		}
	}
	return out;
}

Jet operator*(double k, const Jet &a) {
	return through(a, k * a.v, k, 0.0);
}

Jet operator+(Jet a, const Jet &b) {
	a.v += b.v;
	for (size_t i = 0; i < Jet::N; ++i) {
		a.d[i] += b.d[i];
	}
	for (size_t i = 0; i < Jet::N * Jet::N; ++i) {
		a.h[i] += b.h[i];
	}
	return a;
}

Jet over(const Jet &a) {
	return through(a, 1.0 / a.v, -1.0 / (a.v * a.v), 2.0 / (a.v * a.v * a.v));
}

// One layer of a pair's terms: its parameters, or their slopes or curves in T, or the three by their weights
struct PairTerms {
	double beta0 = 0.0, beta1 = 0.0, beta2 = 0.0, c_phi = 0.0;
};

PairTerms terms_of(const PairDef &p, double value, double u, double v) {
	const auto of = [&](double at_25, const Warm &w) { return value * at_25 + u * w[0] + v * w[1]; };
	return { of(p.beta0, p.w_beta0), of(p.beta1, p.w_beta1), of(p.beta2, p.w_beta2), of(p.c_phi, p.w_c_phi) };
}

// What a pair with an edge of its own reads of the mixture: its particles, and every ion's z^2 / 2 and |z| summed
struct EdgedOf {
	double cation = 0.0, anion = 0.0, charged = 0.0, sized = 0.0, solvent = 0.0;
};

// A pair with an edge of its own: G / RT, quanta, of each of its layers. H is the pair's terms with the solvent made up toward its
// edge, n_eff = (n^8 + n_edge^8)^(1/8), as a held pair's; past the edge the osmotic coefficient stays what it is there, which is
//   G = H(n_eff) + S p_c p_a k / n_edge ln(n_eff / n),   k = 2 B + 2 I dB/dI + 2 Z C at the edge in its salt alone:
// one function of the amounts, of the first degree in them (Gibbs-Duhem), smooth; linear in the parameters, so a layer's is it with
// the layer's own
template <size_t Count>
std::array<Jet, Count> edged(const SolutionDef &model, const PairDef &p, const EdgedOf &m, const std::array<PairTerms, Count> &layers) {
	constexpr double S = SOLVENT_MOL_PER_UNIT;
	const Jet pc = amount(m.cation, 0), pa = amount(m.anion, 1), halves = amount(m.charged, 2), sizes = amount(m.sized, 3), n = amount(m.solvent, 4);
	const Jet at_edge = (S / p.edge) * halves;
	const Jet ratio = at_edge * over(n);
	const double r = ratio.v, q = r > 1.0 ? 1.0 / r : r, q2 = q * q, q4 = q2 * q2, q8 = q4 * q4, one = 1.0 + q8;
	// ln(n_eff / n) = ln(1 + r^8) / 8
	const Jet grown = r > 1.0 ? through(ratio, log(r) + 0.125 * log(one), q / one, (7.0 * q8 * q2 - q2) / (one * one))
							  : through(ratio, 0.125 * log(one), q4 * q2 * q / one, (7.0 * q4 * q2 - q8 * q4 * q2) / (one * one));
	const double e = exp(grown.v);
	const Jet n_eff = n * through(grown, e, e, e);
	const Jet per = S * over(n_eff), ionic = halves * per;
	const double i = ionic.v, s = std::sqrt(i), x1 = p.alpha1 * s, x2 = p.alpha2 * s, e1 = exp(-x1), e2 = exp(-x2), s_e = std::sqrt(p.edge);
	double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0, g1_e = 0.0, h1_e = 0.0, g2_e = 0.0, h2_e = 0.0;
	pitzer_g(x1, g1, h1);
	pitzer_g(x2, g2, h2);
	pitzer_g(p.alpha1 * s_e, g1_e, h1_e);
	pitzer_g(p.alpha2 * s_e, g2_e, h2_e);
	const double zc = static_cast<double>(model.ions[static_cast<size_t>(p.cation)].charge), za = static_cast<double>(-model.ions[static_cast<size_t>(p.anion)].charge);
	const Jet both = pc * pa, met = both * per, apart = sizes * per, past = both * over(at_edge) * grown;
	std::array<Jet, Count> out;
	for (size_t L = 0; L < Count; ++L) {
		const PairTerms &w = layers[L];
		// (bend's: dB/dI, and h's own derivative in I)
		const Jet b = through(ionic, w.beta0 + w.beta1 * g1 + w.beta2 * g2, (w.beta1 * h1 + w.beta2 * h2) / i, -(w.beta1 * (0.5 * x1 * e1 + 2.0 * h1) + w.beta2 * (0.5 * x2 * e2 + 2.0 * h2)) / (i * i));
		const double c_ca = w.c_phi / (2.0 * std::sqrt(zc * za));
		const double k = 2.0 * (w.beta0 + w.beta1 * (g1_e + h1_e) + w.beta2 * (g2_e + h2_e)) + 8.0 * p.edge / (zc + za) * c_ca; // (Z = 4 I / (z_c + z_a))
		out[L] = met * (2.0 * b + c_ca * apart) + (S * k) * past;
	}
	return out;
}

// each pair with an edge of its own that is there: `take(the pair, what it reads)`
template <typename Take>
void each_edged(const SolutionDef &model, const Mix &mix, const Subset *subset, const Take &take) {
	double charged = 0.0, sized = 0.0;
	bool summed = false;
	const size_t n = subset ? subset->ion_count : model.ions.size();
	for (const uint16_t k : model.edged_pairs) {
		// (a subset's pairs are in the table's order, pairs_among; a particle it does not list has no amount to read)
		if (subset && !std::binary_search(subset->pairs, subset->pairs + subset->pair_count, k)) {
			continue;
		}
		const PairDef &p = model.pairs[k];
		const double cation = mix.particles[static_cast<size_t>(p.cation)], anion = mix.particles[static_cast<size_t>(p.anion)];
		if (!(cation * anion > 0.0)) {
			continue;
		}
		for (size_t l = 0; l < n && !summed; ++l) {
			const size_t j = subset ? static_cast<size_t>(subset->ions[l]) : l;
			const double z = static_cast<double>(model.ions[j].charge);
			charged += 0.5 * z * z * mix.particles[j];
			sized += std::fabs(z) * mix.particles[j];
		}
		summed = true;
		take(p, EdgedOf{ cation, anion, charged, sized, mix.solvent });
	}
}

// The excess at 25 °C and its layers (Stage 341). Past the temperature terms' range (WARM_MOST_IONIC_STRENGTH) the
// layers are the model's of the mixture with its solvent made up toward the range's edge: n_eff = (n^8 + n_edge^8)^(1/8),
// n_edge the solvent that would put it at the edge. One function of the amounts (each particle's slope its share's
// exact derivative, Gibbs-Duhem held, so the second law holds at every strength), smooth, and within 1e-7 of the
// model's own at I 3 (2e-3 at I 6): its heat bounded as a solution thickens and a film dries. Lambda and Kappa, mol/K
// and mol/K^2: sum_i n_i slope_i and sum_i n_i curve_i, the solvent's with them
void excess_of(const SolutionDef &model, Mix &mix, const Subset *subset) {
	const size_t n = subset ? subset->ion_count : model.ions.size();
	const auto ion = [&](size_t k) { return subset ? static_cast<size_t>(subset->ions[k]) : k; };
	double charged = 0.0; // sum of z^2 / 2 over the particles, quanta
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		const double z = static_cast<double>(model.ions[j].charge);
		charged += 0.5 * mix.particles[j] * z * z;
	}
	// the solvent at the edge, quanta, over the solvent's: r; n_eff / n = (1 + r^8)^(1/8)
	const double r = SOLVENT_MOL_PER_UNIT * charged / WARM_MOST_IONIC_STRENGTH / mix.solvent;
	const auto eighth = [](double x) { return std::sqrt(std::sqrt(std::sqrt(x))); };
	double share = 1.0, edge = 0.0; // n / n_eff, and n_edge / n_eff
	if (r > 1.0) {
		const double q = 1.0 / r, q4 = q * q * q * q;
		const double over = eighth(1.0 + q4 * q4); // n_eff / n_edge
		share = q / over;
		edge = 1.0 / over;
	} else if (r > 0.0) {
		const double r4 = r * r * r * r;
		const double grow = eighth(1.0 + r4 * r4); // n_eff / n
		share = 1.0 / grow;
		edge = r / grow;
	}
	// each layer's derivatives through n_eff: d n_eff / d n = share^7, d n_eff / d p_j = edge^7 (S z_j^2 / 2) / I_edge
	const double share7 = share * share * share * share * share * share * share, edge7 = edge * edge * edge * edge * edge * edge * edge;
	const double by_charge = edge7 * SOLVENT_MOL_PER_UNIT / WARM_MOST_IONIC_STRENGTH;
	if (share != 1.0) {
		// (Stage 341, GAME_SPEC §10) psi's m^3 terms are taken at the edge too, in the value layer: past the fits' range
		// they grew without bound (a film of potassium's sulfate and hydrogen sulfate at I 20 read its K2SO4 a tenth
		// saturated); the rest of the value layer as the model has it. (Stage 563) And a held pair's: its fit ends short of
		// its salt's saturation, and its m^2 and m^3 terms past it went the same way (KNO3's, fitted to 3.8 mol/kg, at 24
		// mol/kg and 100 C: its activity a thousand times too high)
		bool held = !model.psis.empty();
		for (size_t k = 0; k < model.pairs.size() && !held; ++k) {
			held = model.pairs[k].held;
		}
		excess_pass(model, mix, subset, held ? 0 : 1, LAYERS, share, held ? PassTerms::HeldAtValue : PassTerms::All);
		if (held) {
			if (edge7 != 0.0) {
				for (size_t k = 0; k < n; ++k) {
					const size_t j = ion(k);
					const double z = static_cast<double>(model.ions[j].charge);
					mix.ln_gamma[j] += mix.solvent_excess * by_charge * 0.5 * z * z;
				}
			}
			mix.solvent_excess *= share7;
			excess_pass(model, mix, subset, 0, 1, 1.0, PassTerms::AddRest);
		} else {
			excess_pass(model, mix, subset, 0, 1, 1.0);
		}
	} else {
		excess_pass(model, mix, subset, 0, LAYERS, 1.0);
	}
	double lambda = 0.0, kappa = 0.0;
	if (edge7 != 0.0) {
		for (size_t k = 0; k < n; ++k) {
			const size_t j = ion(k);
			const double z = static_cast<double>(model.ions[j].charge);
			mix.ln_gamma_slope[j] += mix.solvent_slope * by_charge * 0.5 * z * z;
			mix.ln_gamma_curve[j] += mix.solvent_curve * by_charge * 0.5 * z * z;
		}
	}
	mix.solvent_slope *= share7;
	mix.solvent_curve *= share7;
	each_edged(model, mix, subset, [&](const PairDef &p, const EdgedOf &m) { // (Stage 1932) its three layers, at its own edge
		const std::array<Jet, LAYERS> g = edged<LAYERS>(model, p, m, { terms_of(p, 1.0, 0.0, 0.0), terms_of(p, 0.0, 1.0, 0.0), terms_of(p, 0.0, 0.0, 1.0) });
		for (size_t k = 0; k < n; ++k) {
			const size_t j = ion(k);
			const double z = static_cast<double>(model.ions[j].charge);
			const auto own = [&](const Jet &x) { return (j == static_cast<size_t>(p.cation) ? x.d[0] : j == static_cast<size_t>(p.anion) ? x.d[1] : 0.0) + 0.5 * z * z * x.d[2] + std::fabs(z) * x.d[3]; };
			mix.ln_gamma[j] += own(g[0]);
			mix.ln_gamma_slope[j] += own(g[1]);
			mix.ln_gamma_curve[j] += own(g[2]);
		}
		mix.solvent_excess += g[0].d[4];
		mix.solvent_slope += g[1].d[4];
		mix.solvent_curve += g[2].d[4];
	});
	lambda = mix.solvent * mix.solvent_slope;
	kappa = mix.solvent * mix.solvent_curve;
	for (size_t k = 0; k < n; ++k) {
		const size_t j = ion(k);
		lambda += mix.particles[j] * mix.ln_gamma_slope[j];
		kappa += mix.particles[j] * mix.ln_gamma_curve[j];
	}
	mix.lambda = lambda * MOL_PER_QUANTUM;
	mix.kappa = kappa * MOL_PER_QUANTUM;
	mix.layered = true;
}

// (Stage 341) the excess at the mixture's temperature, from its layers: once, after excess_of
void warm(const SolutionDef &model, Mix &mix, const Subset *subset) {
	if (!mix.layered || mix.kelvin == T0 || !(mix.kelvin > 0.0)) {
		return;
	}
	const double u = warm_u(mix.kelvin), v = warm_v(mix.kelvin);
	const size_t n = subset ? subset->ion_count : model.ions.size();
	for (size_t k = 0; k < n; ++k) {
		const size_t j = subset ? static_cast<size_t>(subset->ions[k]) : k;
		mix.ln_gamma[j] += mix.ln_gamma_slope[j] * u + mix.ln_gamma_curve[j] * v;
	}
	mix.solvent_excess += mix.solvent_slope * u + mix.solvent_curve * v;
}

// (Stage 383) excess_of of a whole mixture, kept: its three layers are each at 25 °C, a function of the table and the
// mixture's particles and solvent alone (its temperature is warm()'s, after), and one cell's are asked again and again
// in a step (its temperature, its pressure and walls, each rated reaction's affinity, the settling's entropy, the
// checks), each two passes of Pitzer's model in its layers. The same inputs, the same bits: no digest moves by it.
void excess_of_kept(const SpeciesTable &table, Mix &mix) {
	const SolutionDef &model = table.solution();
	const size_t n = model.ions.size();
	uint64_t hash = 1469598103934665603ull ^ table.serial();
	const auto mixin = [&hash](double x) {
		uint64_t bits = 0;
		std::memcpy(&bits, &x, sizeof bits);
		hash = (hash ^ bits) * 1099511628211ull;
		hash ^= hash >> 29;
	};
	mixin(mix.solvent);
	for (size_t k = 0; k < n; ++k) {
		if (mix.particles[k] != 0.0) {
			mixin(static_cast<double>(k));
			mixin(mix.particles[k]);
		}
	}
	struct Slot {
		uint64_t table = 0, hash = 0;
		double solvent = 0.0;
		PerParticle<double> particles, ln_gamma, slope, curve;
		double solvent_excess = 0.0, solvent_slope = 0.0, solvent_curve = 0.0, lambda = 0.0, kappa = 0.0;
		bool set = false;
	};
	static constexpr size_t SLOTS = 128; // (Stage 1364; 16 before: a bench of several flasks, each asked in turn, put each other's out)
	thread_local std::array<Slot, SLOTS> slots{};
	Slot &slot = slots[hash % SLOTS];
	const auto to = static_cast<std::ptrdiff_t>(n);
	if (slot.set && slot.table == table.serial() && slot.hash == hash && slot.solvent == mix.solvent && std::equal(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin())) {
		std::copy(slot.ln_gamma.begin(), slot.ln_gamma.begin() + to, mix.ln_gamma.begin());
		std::copy(slot.slope.begin(), slot.slope.begin() + to, mix.ln_gamma_slope.begin());
		std::copy(slot.curve.begin(), slot.curve.begin() + to, mix.ln_gamma_curve.begin());
		mix.solvent_excess = slot.solvent_excess;
		mix.solvent_slope = slot.solvent_slope;
		mix.solvent_curve = slot.solvent_curve;
		mix.lambda = slot.lambda;
		mix.kappa = slot.kappa;
		mix.layered = true;
		return;
	}
	excess_of(model, mix, nullptr);
	slot.table = table.serial();
	slot.hash = hash;
	slot.solvent = mix.solvent;
	for (PerParticle<double> *kept : { &slot.particles, &slot.ln_gamma, &slot.slope, &slot.curve }) {
		kept->grow(n); // (Stage 575)
	}
	std::copy(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin());
	std::copy(mix.ln_gamma.begin(), mix.ln_gamma.begin() + to, slot.ln_gamma.begin());
	std::copy(mix.ln_gamma_slope.begin(), mix.ln_gamma_slope.begin() + to, slot.slope.begin());
	std::copy(mix.ln_gamma_curve.begin(), mix.ln_gamma_curve.begin() + to, slot.curve.begin());
	slot.solvent_excess = mix.solvent_excess;
	slot.solvent_slope = mix.solvent_slope;
	slot.solvent_curve = mix.solvent_curve;
	slot.lambda = mix.lambda;
	slot.kappa = mix.kappa;
	slot.set = true;
}

// (Stage 1589, GAME_SPEC §10, The activities' slopes) F's second derivatives by the molalities, F the sum of its layers by
// their weights (each term linear in its parameters; E-theta's layers by its own derivatives in A_phi). `held`: psi's and the
// held pairs' value layer's weight, `ordinary` every other term's; `m` over `of`, `at` each of the table's ions' place in it
// (-1: none)
struct Bent {
	double f = 0.0;
	std::vector<double> d, h; // F_j, F_jk
};
Bent bend(const SolutionDef &model, std::span<const ParticleIndex> of, std::span<const int32_t> at, std::span<const double> m, double ordinary, double held, double u, double v) {
	const size_t n = of.size();
	Bent out;
	out.d.assign(n, 0.0);
	out.h.assign(n * n, 0.0);
	const auto both = [&](size_t j, size_t k, double value) {
		out.h[j * n + k] += value;
		out.h[k * n + j] += value;
	};
	const auto weighed = [&](double value, const Warm &w, bool is_held) { return (is_held ? held : ordinary) * value + u * w[0] + v * w[1]; };
	std::vector<double> half(n), size(n), ionic_by(n, 0.0), z_by(n, 0.0); // z^2 / 2, |z|, d2F / dI dm_j and d2F / dZ dm_j
	double ionic = 0.0, z_sum = 0.0;
	for (size_t j = 0; j < n; ++j) {
		const double z = static_cast<double>(model.ions[of[j]].charge);
		half[j] = 0.5 * z * z;
		size[j] = std::fabs(z);
		ionic += half[j] * m[j];
		z_sum += size[j] * m[j];
	}
	if (!(ionic > 0.0)) {
		return out;
	}
	const double s = std::sqrt(ionic), grown = 1.0 + model.b * s, lnp = log(grown);
	const double a_phi = ordinary * model.a_phi + u * model.a_phi_slope + v * model.a_phi_curve;
	out.f = -a_phi * 4.0 * ionic / model.b * lnp;
	double by_ionic = -a_phi * (4.0 / model.b * lnp + 2.0 * s / grown), by_z = 0.0, by_ionic2 = -a_phi / (s * grown) * (2.0 + 1.0 / grown);
	for (const PairDef &p : model.pairs) {
		const int32_t c = at[static_cast<size_t>(p.cation)], a = at[static_cast<size_t>(p.anion)];
		if (c < 0 || a < 0 || !(m[static_cast<size_t>(c)] * m[static_cast<size_t>(a)] > 0.0) || p.edge > 0.0) { // (Stage 1932: edged's)
			continue;
		}
		const auto jc = static_cast<size_t>(c), ja = static_cast<size_t>(a);
		const double mm = m[jc] * m[ja];
		const double beta0 = weighed(p.beta0, p.w_beta0, p.held), beta1 = weighed(p.beta1, p.w_beta1, p.held), beta2 = weighed(p.beta2, p.w_beta2, p.held);
		const double c_ca = weighed(p.c_phi, p.w_c_phi, p.held) / (2.0 * std::sqrt(size[jc] * size[ja]));
		double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0;
		const double x1 = p.alpha1 * s, x2 = p.alpha2 * s;
		pitzer_g(x1, g1, h1);
		pitzer_g(x2, g2, h2);
		const double b = beta0 + beta1 * g1 + beta2 * g2, b1 = (beta1 * h1 + beta2 * h2) / ionic;
		// (h's own derivative in I: -(x e^-x / 2 + h) / I)
		const double b2 = -(beta1 * (0.5 * x1 * exp(-x1) + 2.0 * h1) + beta2 * (0.5 * x2 * exp(-x2) + 2.0 * h2)) / (ionic * ionic);
		const double t = 2.0 * b + z_sum * c_ca;
		out.f += mm * t;
		out.d[jc] += m[ja] * t;
		out.d[ja] += m[jc] * t;
		both(jc, ja, t);
		by_ionic += 2.0 * mm * b1;
		by_ionic2 += 2.0 * mm * b2;
		by_z += mm * c_ca;
		ionic_by[jc] += 2.0 * m[ja] * b1;
		ionic_by[ja] += 2.0 * m[jc] * b1;
		z_by[jc] += m[ja] * c_ca;
		z_by[ja] += m[jc] * c_ca;
	}
	for (const ThetaDef &t : model.thetas) {
		const int32_t a = at[static_cast<size_t>(t.a)], b = at[static_cast<size_t>(t.b)];
		if (a < 0 || b < 0 || !(m[static_cast<size_t>(a)] * m[static_cast<size_t>(b)] > 0.0)) {
			continue;
		}
		const auto ja = static_cast<size_t>(a), jb = static_cast<size_t>(b);
		const double theta = weighed(t.theta, t.w, false);
		out.f += 2.0 * m[ja] * m[jb] * theta;
		out.d[ja] += 2.0 * m[jb] * theta;
		out.d[jb] += 2.0 * m[ja] * theta;
		both(ja, jb, 2.0 * theta);
	}
	for (const PsiDef &p : model.psis) {
		const int32_t a = at[static_cast<size_t>(p.a)], b = at[static_cast<size_t>(p.b)], c = at[static_cast<size_t>(p.c)];
		if (a < 0 || b < 0 || c < 0) {
			continue;
		}
		const auto ja = static_cast<size_t>(a), jb = static_cast<size_t>(b), jc = static_cast<size_t>(c);
		if (!(m[ja] * m[jb] * m[jc] > 0.0)) {
			continue;
		}
		const double psi = weighed(p.psi, p.w, true);
		out.f += m[ja] * m[jb] * m[jc] * psi;
		out.d[ja] += m[jb] * m[jc] * psi;
		out.d[jb] += m[ja] * m[jc] * psi;
		out.d[jc] += m[ja] * m[jb] * psi;
		both(ja, jb, m[jc] * psi);
		both(ja, jc, m[jb] * psi);
		both(jb, jc, m[ja] * psi);
	}
	// E-theta = z_i z_j / (4 I) S, S = J(x_ij) - J(x_ii) / 2 - J(x_jj) / 2: with S_n its n-th derivative in ln x, I E' = T (S_1 / 2 -
	// S_0) and I^2 E'' = T (2 S_0 - 3 S_1 / 2 + S_2 / 4); a layer is each S_n's own derivatives in A_phi, A dS_n/dA = S_n+1
	if (model.unsymmetrical && model.a_phi > 0.0) {
		std::vector<std::pair<int32_t, double>> charges; // each charge there, and the molality of its ions
		for (size_t j = 0; j < n; ++j) {
			const int32_t z = model.ions[of[j]].charge;
			auto found = std::find_if(charges.begin(), charges.end(), [&](const auto &c) { return c.first == z; });
			if (m[j] > 0.0) {
				found == charges.end() ? charges.emplace_back(z, m[j]) : *found = { z, found->second + m[j] };
			}
		}
		const double r1 = u * model.a_phi_slope / model.a_phi + v * model.a_phi_curve / model.a_phi, r2 = v * (model.a_phi_slope / model.a_phi) * (model.a_phi_slope / model.a_phi);
		for (size_t a = 0; a < charges.size(); ++a) {
			for (size_t b = a + 1; b < charges.size(); ++b) {
				const int32_t zi = charges[a].first, zj = charges[b].first;
				if (zi * zj <= 0) {
					continue;
				}
				std::array<double, 5> sums{};
				for (const auto &[product, share] : { std::pair{ zi * zj, 1.0 }, std::pair{ zi * zi, -0.5 }, std::pair{ zj * zj, -0.5 } }) {
					const double x = 6.0 * model.a_phi * s * static_cast<double>(product);
					const JSeries d = mixing_j_series(x, x <= 1.0);
					for (size_t k = 0; k < sums.size(); ++k) {
						sums[k] += share * (d[k] + x / 4.0 - (k == 0 ? 1.0 : 0.0));
					}
				}
				std::array<double, 3> layered{};
				for (size_t k = 0; k < layered.size(); ++k) {
					layered[k] = ordinary * sums[k] + r1 * sums[k + 1] + r2 * (sums[k + 2] - sums[k + 1]);
				}
				const double t = static_cast<double>(zi * zj) / (4.0 * ionic), mi = charges[a].second, mj = charges[b].second;
				const double e = t * layered[0], e1 = t * (0.5 * layered[1] - layered[0]) / ionic, e2 = t * (2.0 * layered[0] - 1.5 * layered[1] + 0.25 * layered[2]) / (ionic * ionic);
				out.f += 2.0 * mi * mj * e;
				by_ionic += 2.0 * mi * mj * e1;
				by_ionic2 += 2.0 * mi * mj * e2;
				for (size_t j = 0; j < n; ++j) {
					const int32_t z = model.ions[of[j]].charge;
					if (!(m[j] > 0.0) || (z != zi && z != zj)) {
						continue;
					}
					const double other = z == zi ? mj : mi;
					out.d[j] += 2.0 * other * e;
					ionic_by[j] += 2.0 * other * e1;
					for (size_t k = 0; k < n && z == zi; ++k) {
						if (m[k] > 0.0 && model.ions[of[k]].charge == zj) {
							both(j, k, 2.0 * e);
						}
					}
				}
			}
		}
	}
	for (size_t j = 0; j < n; ++j) {
		for (size_t k = 0; k < n; ++k) {
			out.h[j * n + k] += ionic_by[j] * half[k] + ionic_by[k] * half[j] + z_by[j] * size[k] + z_by[k] * size[j] + by_ionic2 * half[j] * half[k];
		}
	}
	for (size_t j = 0; j < n; ++j) {
		out.d[j] += by_ionic * half[j] + by_z * size[j];
	}
	return out;
}

// (Stage 1589) the excess's second derivatives by the amounts: G = (n / S) F(S p / n), and past the temperature terms' range the
// layers' at n_eff(n, p) (excess_of), a function of the same amounts, by the chain rule
void slopes_of(const SolutionDef &model, const Mix &mix, Slopes &out) {
	const size_t n = out.of.size();
	std::vector<int32_t> at(model.ions.size(), -1);
	double charged = 0.0;
	for (size_t j = 0; j < n; ++j) {
		const double z = static_cast<double>(model.ions[out.of[j]].charge);
		at[out.of[j]] = static_cast<int32_t>(j);
		charged += 0.5 * mix.particles[out.of[j]] * z * z;
	}
	if (!(charged > 0.0)) {
		return;
	}
	const bool warmed = mix.kelvin != T0 && mix.kelvin > 0.0;
	const double u = warmed ? warm_u(mix.kelvin) : 0.0, v = warmed ? warm_v(mix.kelvin) : 0.0;
	const double r = SOLVENT_MOL_PER_UNIT * charged / WARM_MOST_IONIC_STRENGTH / mix.solvent;
	const auto eighth = [](double x) { return std::sqrt(std::sqrt(std::sqrt(x))); };
	const auto power = [](double x, int k) {
		double p = 1.0;
		for (int i = 0; i < k; ++i) {
			p *= x;
		}
		return p;
	};
	const double share = r > 1.0 ? 1.0 / r / eighth(1.0 + power(1.0 / r, 8)) : 1.0 / eighth(1.0 + power(r, 8)), edge = r > 1.0 ? 1.0 / eighth(1.0 + power(1.0 / r, 8)) : r * share;
	std::vector<double> by_solvent(n, 0.0), m(n), hm(n);
	double solvent = 0.0;
	const auto part = [&](double of_n, double ordinary, double held, double by_u, double by_v, bool at_edge) {
		for (size_t j = 0; j < n; ++j) {
			m[j] = mix.particles[out.of[j]] / of_n * SOLVENT_MOL_PER_UNIT;
		}
		const Bent bent = bend(model, out.of, at, m, ordinary, held, by_u, by_v);
		double q = bent.f, mhm = 0.0; // S dG/dn, and m . F'' m
		for (size_t j = 0; j < n; ++j) {
			hm[j] = 0.0;
			for (size_t k = 0; k < n; ++k) {
				hm[j] += bent.h[j * n + k] * m[k];
			}
			q -= m[j] * bent.d[j];
			mhm += m[j] * hm[j];
		}
		q /= SOLVENT_MOL_PER_UNIT;
		mhm /= SOLVENT_MOL_PER_UNIT * of_n;
		const double e7 = at_edge ? power(edge, 7) : 0.0, s7 = at_edge ? power(share, 7) : 1.0; // d n_eff by n_edge, by n
		const double nn = at_edge ? 7.0 * power(share, 6) * power(edge, 8) / of_n : 0.0, ne = at_edge ? -7.0 * e7 * s7 / of_n : 0.0, ee = at_edge ? 7.0 * power(edge, 6) * power(share, 8) / of_n : 0.0;
		const auto by_edge = [&](size_t j) { // d n_edge / d p_j
			const double z = static_cast<double>(model.ions[out.of[j]].charge);
			return 0.5 * z * z * SOLVENT_MOL_PER_UNIT / WARM_MOST_IONIC_STRENGTH;
		};
		for (size_t j = 0; j < n; ++j) {
			if (!(m[j] > 0.0)) {
				continue;
			}
			const double kj = by_edge(j);
			for (size_t k = 0; k < n; ++k) {
				if (m[k] > 0.0) {
					const double kk = by_edge(k);
					out.at(j, k) += SOLVENT_MOL_PER_UNIT * bent.h[j * n + k] / of_n - e7 * (hm[j] * kk + hm[k] * kj) / of_n + (mhm * e7 * e7 + q * ee) * (kj * kk);
				}
			}
			by_solvent[j] += -hm[j] / of_n * s7 + (mhm * e7 * s7 + q * ne) * kj;
		}
		solvent += mhm * s7 * s7 + q * nn;
	};
	if (share == 1.0) {
		part(mix.solvent, 1.0, 1.0, u, v, false);
	} else {
		part(mix.solvent, 1.0, 0.0, 0.0, 0.0, false);
		part(mix.solvent / share, 0.0, 1.0, u, v, true);
	}
	each_edged(model, mix, nullptr, [&](const PairDef &p, const EdgedOf &read) { // (Stage 1932) by the chain rule, each sum linear in the amounts
		const Jet g = edged<1>(model, p, read, { terms_of(p, 1.0, u, v) })[0];
		const auto cation = static_cast<size_t>(p.cation), anion = static_cast<size_t>(p.anion);
		const auto by = [&](size_t j) {
			const double z = static_cast<double>(model.ions[out.of[j]].charge);
			return std::array<double, 4>{ out.of[j] == cation ? 1.0 : 0.0, out.of[j] == anion ? 1.0 : 0.0, 0.5 * z * z, std::fabs(z) };
		};
		for (size_t j = 0; j < n; ++j) {
			if (!(mix.particles[out.of[j]] > 0.0)) {
				continue;
			}
			const std::array<double, 4> bj = by(j);
			for (size_t a = 0; a < 4; ++a) {
				by_solvent[j] += bj[a] * g.h[a * Jet::N + 4];
			}
			for (size_t k = 0; k < n; ++k) {
				if (!(mix.particles[out.of[k]] > 0.0)) {
					continue;
				}
				const std::array<double, 4> bk = by(k);
				double sum = 0.0;
				for (size_t a = 0; a < 4; ++a) {
					for (size_t b = 0; b < 4; ++b) {
						sum += bj[a] * bk[b] * g.h[a * Jet::N + b];
					}
				}
				out.at(j, k) += sum;
			}
		}
		solvent += g.h[4 * Jet::N + 4];
	});
	out.add_solvent(mix, by_solvent, solvent);
}

// (Stage 427, GAME_SPEC §10, Volumes that mix) The electrolyte's volume of mixing, at 25 C, m^3 per kg of solvent:
//   A_V (I / b) ln(1 + b sqrt I) + R T0 sum_c sum_a m_c m_a (2 B^V + Z C^V),
//   B^V = beta0V + beta1V g(alpha1 sqrt I) + beta2V g(alpha2 sqrt I): F's own form (excess_pass) with A_phi and every
//   parameter its pressure derivative (A_V = -4 R T dA_phi/dP), the mixing terms' (theta, psi, E-theta) none.
// Past an ionic strength of VOLUME_MOST_IONIC_STRENGTH it is the mixture's with its solvent made up smoothly toward that
// edge, excess_of's n_eff: the fits run to each salt's saturation (CaCl2's I about 22), a film past it extrapolated no
// further
constexpr double VOLUME_MOST_IONIC_STRENGTH = 30.0;

void volume_of(const SolutionDef &model, const Mix &mix, MixingVolume &out) {
	const size_t n = model.ions.size();
	double charged = 0.0; // sum of z^2 / 2 over the particles, quanta
	for (size_t j = 0; j < n; ++j) {
		const double z = static_cast<double>(model.ions[j].charge);
		charged += 0.5 * mix.particles[j] * z * z;
	}
	if (charged > 0.0) {
		// the solvent made up toward the edge (excess_of's): share n / n_eff, edge n_edge / n_eff
		const double r = SOLVENT_MOL_PER_UNIT * charged / VOLUME_MOST_IONIC_STRENGTH / mix.solvent;
		const auto eighth = [](double x) { return std::sqrt(std::sqrt(std::sqrt(x))); };
		double share = 1.0, edge = 0.0;
		if (r > 1.0) {
			const double q = 1.0 / r, q4 = q * q * q * q;
			const double over = eighth(1.0 + q4 * q4);
			share = q / over;
			edge = 1.0 / over;
		} else {
			const double r4 = r * r * r * r;
			const double grow = eighth(1.0 + r4 * r4);
			share = 1.0 / grow;
			edge = r / grow;
		}
		PerParticle<double> m(n), d(n);
		double ionic = 0.0, z_sum = 0.0;
		for (size_t j = 0; j < n; ++j) {
			if (mix.particles[j] == 0.0) {
				continue;
			}
			m[j] = mix.particles[j] / mix.solvent * SOLVENT_MOL_PER_UNIT * share;
			const double z = static_cast<double>(model.ions[j].charge);
			ionic += 0.5 * m[j] * z * z;
			z_sum += m[j] * (z < 0.0 ? -z : z);
		}
		const double s = std::sqrt(ionic), lnp = log(1.0 + model.b * s), rt = GAS_CONSTANT * T0;
		double f = model.a_v * ionic / model.b * lnp; // m^3 per kg of solvent
		double d_ionic = model.a_v * (lnp / model.b + 0.5 * s / (1.0 + model.b * s)), d_z = 0.0;
		for (const VolumePairDef &p : model.volume_pairs) {
			const auto c = static_cast<size_t>(p.cation), a = static_cast<size_t>(p.anion);
			const double mm = m[c] * m[a];
			if (!(mm > 0.0)) {
				continue;
			}
			double g1 = 0.0, h1 = 0.0, g2 = 0.0, h2 = 0.0;
			pitzer_g(p.alpha1 * s, g1, h1);
			pitzer_g(p.alpha2 * s, g2, h2);
			const double b_ca = p.beta0 + p.beta1 * g1 + p.beta2 * g2, b_ionic = (p.beta1 * h1 + p.beta2 * h2) / ionic;
			const double t = rt * (2.0 * b_ca + z_sum * p.c);
			f += mm * t;
			d[c] += m[a] * t;
			d[a] += m[c] * t;
			d_ionic += rt * 2.0 * mm * b_ionic;
			d_z += rt * mm * p.c;
		}
		double weighted = 0.0;
		for (size_t j = 0; j < n; ++j) {
			const double z = static_cast<double>(model.ions[j].charge);
			out.particle[j] = d[j] + d_ionic * 0.5 * z * z + d_z * (z < 0.0 ? -z : z);
			weighted += m[j] * out.particle[j];
		}
		// through n_eff: d n_eff / d p_j = edge^7 S (z_j^2 / 2) / I_edge, d n_eff / d n = share^7, the solvent's share per
		// kg (f - sum m F_j) at each
		const double share7 = share * share * share * share * share * share * share, edge7 = edge * edge * edge * edge * edge * edge * edge;
		const double per_kg = f - weighted;
		if (edge7 != 0.0) {
			for (size_t j = 0; j < n; ++j) {
				const double z = static_cast<double>(model.ions[j].charge);
				out.particle[j] += per_kg * edge7 / VOLUME_MOST_IONIC_STRENGTH * 0.5 * z * z;
			}
		}
		out.solvent = per_kg * share7 / SOLVENT_MOL_PER_UNIT;
		out.any = out.solutes = true;
	}
}

// (Stage 561) volume_of, kept as excess_of_kept keeps the excess: a function of the table and the mixture's particles and
// solvent alone, asked again at each trial of a sealed vessel's gas, which moves neither. The same inputs, the same bits.
// (`out` is as it was made: the first model of models()' order writes it, adding to nothing)
void volume_of_kept(const SpeciesTable &table, const Mix &mix, MixingVolume &out) {
	const size_t n = table.solution().ions.size();
	const auto to = static_cast<std::ptrdiff_t>(n);
	struct Slot {
		uint64_t table = 0;
		double solvent = -1.0;
		PerParticle<double> particles;
		MixingVolume volume;
		bool set = false;
	};
	static constexpr size_t SLOTS = 8;
	thread_local std::array<Slot, SLOTS> slots{};
	thread_local size_t next = 0;
	for (const Slot &slot : slots) {
		if (slot.set && slot.solvent == mix.solvent && slot.table == table.serial() && std::equal(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin())) {
			out = slot.volume;
			return;
		}
	}
	volume_of(table.solution(), mix, out);
	Slot &slot = slots[next];
	next = (next + 1) % SLOTS;
	slot.table = table.serial();
	slot.solvent = mix.solvent;
	slot.particles.grow(n); // (Stage 575)
	std::copy(mix.particles.begin(), mix.particles.begin() + to, slot.particles.begin());
	slot.volume = out;
	slot.set = true;
}

class Pitzer final : public Model {
public:
	std::string_view id() const override { return "pitzer"; }
	bool in(const SpeciesTable &table) const override {
		const SolutionDef &model = table.solution();
		return model.a_phi != 0.0 || !model.pairs.empty() || !model.thetas.empty() || !model.psis.empty();
	}
	void at_25(const SpeciesTable &table, Mix &mix, const Subset *subset) const override {
		if (subset == nullptr) {
			excess_of_kept(table, mix); // (Stage 383)
		} else {
			excess_of(table.solution(), mix, subset);
		}
	}
	void at_kelvin(const SpeciesTable &table, Mix &mix, const Subset *subset) const override {
		if (mix.layered) {
			warm(table.solution(), mix, subset); // (Stage 341)
		}
	}
	void slopes(const SpeciesTable &table, const Mix &mix, Slopes &out) const override {
		if (mix.solvent > 0.0 && mix.dissolved > 0.0) {
			slopes_of(table.solution(), mix, out);
		}
	}
	bool has_volume(const SpeciesTable &table, bool electrolyte) const override {
		return electrolyte && (table.solution().a_v != 0.0 || !table.solution().volume_pairs.empty());
	}
	void volume(const SpeciesTable &table, const Mix &mix, bool electrolyte, MixingVolume &out) const override {
		if (electrolyte && mix.solvent > 0.0 && mix.dissolved > 0.0) {
			volume_of_kept(table, mix, out);
		}
	}
};

} // namespace

const Model &pitzer() {
	static const Pitzer model;
	return model;
}

bool pairs_among(const SpeciesTable &table, std::span<const bool> listed, std::span<uint16_t> pairs, size_t &count) {
	const std::vector<PairDef> &all = table.solution().pairs;
	for (size_t k = 0; k < all.size(); ++k) {
		const PairDef &p = all[k];
		if (listed[static_cast<size_t>(p.cation)] && listed[static_cast<size_t>(p.anion)]) {
			if (count == pairs.size()) {
				return false;
			}
			pairs[count++] = static_cast<uint16_t>(k);
		}
	}
	return true;
}

double debye_huckel_by_ionic(const SpeciesTable &table, double ionic, double kelvin) {
	const SolutionDef &model = table.solution();
	const double root = std::sqrt(ionic);
	return -debye_huckel_slope(table, kelvin) * (4.0 / model.b * log(1.0 + model.b * root) + 2.0 * root / (1.0 + model.b * root));
}

} // namespace excess

void unsymmetrical_mixing(double x, double &j, double &x_derivative) {
	excess::mixing_j(x, j, x_derivative);
}

std::array<double, 4> unsymmetrical_mixing_layers(double x, bool kept) {
	const excess::JLayers l = kept ? excess::mixing_j_at(x, x > 0.0 ? log(x) : -HUGE_VAL, true) : excess::mixing_j_at(x, -HUGE_VAL, true);
	return { l.j, l.p1, l.p2, l.p3 };
}

double debye_huckel_slope(const SpeciesTable &table, double temperature) {
	const SolutionDef &model = table.solution();
	if (temperature == T0 || !(temperature > 0.0)) {
		return model.a_phi;
	}
	return model.a_phi + model.a_phi_slope * warm_u(temperature) + model.a_phi_curve * warm_v(temperature);
}

} // namespace chem
