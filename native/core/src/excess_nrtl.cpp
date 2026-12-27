#include "excess.hpp"

#include <cmath>
#include <cstring>
#include <vector>

// NRTL among a mixture's liquids, and the liquids one that will not mix parts into (GAME_SPEC §10). Moved out of
// thermo.cpp as it was (Stage 552).
namespace chem::excess {

namespace {

// (Stage 108, GAME_SPEC §10) NRTL among a mixture's liquids: for each i, with G_ji = exp(-alpha_ji tau_ji) (G_ii = 1,
// tau_ii = 0) over the liquids' mole fractions x (solutes not counted),
//   ln gamma_i = sum_j x_j tau_ji G_ji / sum_k x_k G_ki + sum_j (x_j G_ij / sum_k x_k G_kj) (tau_ij - sum_m x_m tau_mj G_mj / sum_k x_k G_kj)
// a pair the table does not list with tau 0: ideal.
using Matrix = std::array<std::array<double, LIQUID_KINDS>, LIQUID_KINDS>;
using Row = std::array<double, LIQUID_KINDS>;

// each liquid's ln gamma at the mole fractions x (the sums as Stage 108 wrote them)
void nrtl_at(int n, const Matrix &tau, const Matrix &g, const Row &x, Row &ln_gamma) {
	Row num{}, den{}; // num_j = sum_k x_k tau_kj G_kj, den_j = sum_k x_k G_kj
	for (int j = 0; j < n; ++j) {
		for (int k = 0; k < n; ++k) {
			const double w = x[static_cast<size_t>(k)] * g[static_cast<size_t>(k)][static_cast<size_t>(j)];
			num[static_cast<size_t>(j)] += w * tau[static_cast<size_t>(k)][static_cast<size_t>(j)];
			den[static_cast<size_t>(j)] += w;
		}
	}
	for (int i = 0; i < n; ++i) {
		double ln = den[static_cast<size_t>(i)] > 0.0 ? num[static_cast<size_t>(i)] / den[static_cast<size_t>(i)] : 0.0;
		for (int j = 0; j < n; ++j) {
			if (den[static_cast<size_t>(j)] > 0.0) {
				ln += x[static_cast<size_t>(j)] * g[static_cast<size_t>(i)][static_cast<size_t>(j)] / den[static_cast<size_t>(j)] *
						(tau[static_cast<size_t>(i)][static_cast<size_t>(j)] - num[static_cast<size_t>(j)] / den[static_cast<size_t>(j)]);
			}
		}
		ln_gamma[static_cast<size_t>(i)] = ln;
	}
}

// (Stage 99, GAME_SPEC §10, Liquids that do not mix) The liquids a mixture of composition z stands as: where one liquid
// would be unstable, two (or more) in equilibrium, every species at one activity in all of them (the lower convex
// hull of the Gibbs energy of mixing). One candidate for each of the liquids that split from one another (`splits`),
// begun nearly pure; then, until nothing changes: each candidate's gammas at its composition; the candidates' shares
// beta >= 0 minimising Michelsen's Q = sum_j beta_j - sum_i z_i ln E_i, E_i = sum_j beta_j / gamma_i^j (convex: Newton's
// steps, a candidate at no share held there while Q rises with it); their compositions x_i^j = z_i / (E_i gamma_i^j).
// Returns how many liquids there are (candidates left with a share, two of one composition counted once); with more
// than one, ln_a is each species' ln activity (ln(x gamma) in the liquid of the largest share) and share[j][i] what
// part of species i is in liquid j.
struct Flash {
	int count = 1;
	Row ln_a{};
	Matrix share{}; // [liquid][species]
};
Flash flash(int n, const Matrix &tau, const Matrix &g, const std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> &splits, const Row &z) {
	Flash out;
	// the candidates: the liquids that split from one another, the most plentiful first
	std::array<int, LIQUID_KINDS> seed{}, order{};
	int phases = 0;
	for (int i = 0; i < n; ++i) {
		order[static_cast<size_t>(i)] = i;
	}
	std::sort(order.begin(), order.begin() + n, [&](int a, int b) { return z[static_cast<size_t>(a)] != z[static_cast<size_t>(b)] ? z[static_cast<size_t>(a)] > z[static_cast<size_t>(b)] : a < b; });
	for (int k = 0; k < n; ++k) {
		const int i = order[static_cast<size_t>(k)];
		if (!(z[static_cast<size_t>(i)] > 0.0)) {
			continue;
		}
		bool from_all = true, from_one = phases > 0;
		for (int p = 0; p < phases; ++p) {
			from_all = from_all && splits[static_cast<size_t>(i)][static_cast<size_t>(seed[static_cast<size_t>(p)])];
		}
		if (phases == 0) { // the first: one that splits from another that is there
			for (int j = 0; j < n; ++j) {
				from_one = from_one || (j != i && z[static_cast<size_t>(j)] > 0.0 && splits[static_cast<size_t>(i)][static_cast<size_t>(j)]);
			}
		}
		if (from_all && from_one) {
			seed[static_cast<size_t>(phases++)] = i;
		}
	}
	if (phases < 2) {
		return out;
	}
	// each candidate begun at its seed with a trace of the others: what each would hold of them at its dilute limit,
	// ln gamma_i (in pure s) = tau_si + tau_is G_is
	Matrix x{}, ln_gamma{}; // [liquid][species]
	Row beta{};
	double seeds = 0.0;
	for (int p = 0; p < phases; ++p) {
		seeds += z[static_cast<size_t>(seed[static_cast<size_t>(p)])];
	}
	for (int p = 0; p < phases; ++p) {
		const auto s = static_cast<size_t>(seed[static_cast<size_t>(p)]);
		double sum = 0.0;
		for (int i = 0; i < n; ++i) {
			const auto at = static_cast<size_t>(i);
			const double dilute = at == s ? 0.0 : tau[s][at] + tau[at][s] * g[at][s];
			x[static_cast<size_t>(p)][at] = at == s ? 1.0 : z[at] * exp(-std::max(dilute, 0.0));
			sum += x[static_cast<size_t>(p)][at];
		}
		for (int i = 0; i < n; ++i) {
			x[static_cast<size_t>(p)][static_cast<size_t>(i)] /= sum;
		}
		beta[static_cast<size_t>(p)] = z[s] / seeds;
	}
	Row e{};
	// (Stage 1137) a round's 1 / gamma_i^j and 1 / (gamma_i^j gamma_i^r), each made once as the round's gammas are
	// (the Newton steps and their halvings asked them of exp again and again: the same calls, so the same bits)
	Matrix inv{};
	std::array<Matrix, LIQUID_KINDS> inv2{};
	const auto q_at = [&](const Row &b) { // Michelsen's Q, and each species' E
		double q = 0.0;
		for (int p = 0; p < phases; ++p) {
			q += b[static_cast<size_t>(p)];
		}
		for (int i = 0; i < n; ++i) {
			double ei = 0.0;
			for (int p = 0; p < phases; ++p) {
				ei += b[static_cast<size_t>(p)] * inv[static_cast<size_t>(p)][static_cast<size_t>(i)];
			}
			e[static_cast<size_t>(i)] = ei;
			if (z[static_cast<size_t>(i)] > 0.0) {
				q -= ei > 0.0 ? z[static_cast<size_t>(i)] * log(ei) : -INFINITE;
			}
		}
		return q;
	};
	for (int round = 0; round < 400; ++round) {
		for (int p = 0; p < phases; ++p) {
			nrtl_at(n, tau, g, x[static_cast<size_t>(p)], ln_gamma[static_cast<size_t>(p)]);
		}
		for (int p = 0; p < phases; ++p) {
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				inv[static_cast<size_t>(p)][at] = exp(-ln_gamma[static_cast<size_t>(p)][at]);
				for (int r = 0; r < phases && z[at] > 0.0; ++r) {
					inv2[static_cast<size_t>(p)][static_cast<size_t>(r)][at] = exp(-ln_gamma[static_cast<size_t>(p)][at] - ln_gamma[static_cast<size_t>(r)][at]);
				}
			}
		}
		// the shares: Newton's steps on Q, a candidate at no share kept there while Q's slope by it is not negative
		double q = q_at(beta);
		for (int step = 0; step < 60; ++step) {
			Row slope{};
			Matrix h{};
			for (int p = 0; p < phases; ++p) {
				double s = 1.0;
				for (int i = 0; i < n; ++i) {
					const auto at = static_cast<size_t>(i);
					if (z[at] > 0.0) {
						s -= z[at] / e[at] * inv[static_cast<size_t>(p)][at];
					}
				}
				slope[static_cast<size_t>(p)] = s;
				for (int r = 0; r < phases; ++r) {
					double sum = 0.0;
					for (int i = 0; i < n; ++i) {
						const auto at = static_cast<size_t>(i);
						if (z[at] > 0.0) {
							sum += z[at] / (e[at] * e[at]) * inv2[static_cast<size_t>(p)][static_cast<size_t>(r)][at];
						}
					}
					h[static_cast<size_t>(p)][static_cast<size_t>(r)] = sum;
				}
			}
			std::array<bool, LIQUID_KINDS> held{};
			int moving = 0;
			for (int p = 0; p < phases; ++p) {
				held[static_cast<size_t>(p)] = !(beta[static_cast<size_t>(p)] > 0.0) && slope[static_cast<size_t>(p)] >= 0.0;
				moving += held[static_cast<size_t>(p)] ? 0 : 1;
			}
			if (moving == 0) {
				break;
			}
			// H d = -slope over the candidates that move (Gauss and Jordan's elimination, a pivot at each). (Stage 1401) One at no
			// share that its own slope would let grow, and the step of all of them together takes under nought, is held as well
			// and the rest solved again: a step cut to nothing by it left the others short of their least
			Row d{};
			for (bool again = true; again && moving > 0;) {
				Matrix m = h;
				Row rhs{};
				for (int p = 0; p < phases; ++p) {
					rhs[static_cast<size_t>(p)] = -slope[static_cast<size_t>(p)];
				}
				bool solved = true;
				for (int c = 0; c < phases && solved; ++c) {
					if (held[static_cast<size_t>(c)]) {
						continue;
					}
					int pivot = -1;
					double most = 0.0;
					for (int r = c; r < phases; ++r) {
						if (!held[static_cast<size_t>(r)] && std::fabs(m[static_cast<size_t>(r)][static_cast<size_t>(c)]) > most) {
							most = std::fabs(m[static_cast<size_t>(r)][static_cast<size_t>(c)]);
							pivot = r;
						}
					}
					if (pivot < 0 || !(most > 1e-300)) {
						solved = false;
						break;
					}
					std::swap(m[static_cast<size_t>(c)], m[static_cast<size_t>(pivot)]);
					std::swap(rhs[static_cast<size_t>(c)], rhs[static_cast<size_t>(pivot)]);
					for (int r = 0; r < phases; ++r) {
						if (r == c || held[static_cast<size_t>(r)]) {
							continue;
						}
						const double f = m[static_cast<size_t>(r)][static_cast<size_t>(c)] / m[static_cast<size_t>(c)][static_cast<size_t>(c)];
						for (int k = 0; k < phases; ++k) {
							m[static_cast<size_t>(r)][static_cast<size_t>(k)] -= f * m[static_cast<size_t>(c)][static_cast<size_t>(k)];
						}
						rhs[static_cast<size_t>(r)] -= f * rhs[static_cast<size_t>(c)];
					}
				}
				for (int p = 0; p < phases; ++p) {
					// (two candidates of one composition make H singular: then down the slope alone)
					d[static_cast<size_t>(p)] = held[static_cast<size_t>(p)] ? 0.0 : solved ? rhs[static_cast<size_t>(p)] / m[static_cast<size_t>(p)][static_cast<size_t>(p)] : -slope[static_cast<size_t>(p)];
				}
				again = false;
				for (int p = 0; p < phases; ++p) {
					if (!held[static_cast<size_t>(p)] && !(beta[static_cast<size_t>(p)] > 0.0) && d[static_cast<size_t>(p)] < 0.0) {
						held[static_cast<size_t>(p)] = again = true;
						--moving;
					}
				}
			}
			if (moving == 0) {
				break;
			}
			// no share under nought; then shorter while Q does not fall
			double length = 1.0;
			for (int p = 0; p < phases; ++p) {
				if (d[static_cast<size_t>(p)] < 0.0 && beta[static_cast<size_t>(p)] + length * d[static_cast<size_t>(p)] < 0.0) {
					length = -beta[static_cast<size_t>(p)] / d[static_cast<size_t>(p)];
				}
			}
			Row next{};
			double q_next = q, moved = 0.0;
			bool fell = false;
			for (int halving = 0; halving < 40 && !fell; ++halving, length *= 0.5) {
				moved = 0.0;
				for (int p = 0; p < phases; ++p) {
					next[static_cast<size_t>(p)] = std::max(beta[static_cast<size_t>(p)] + length * d[static_cast<size_t>(p)], 0.0);
					moved = std::max(moved, std::fabs(next[static_cast<size_t>(p)] - beta[static_cast<size_t>(p)]));
				}
				q_next = q_at(next);
				fell = q_next <= q;
			}
			if (!fell) {
				q_at(beta); // (e as at beta)
				break;
			}
			beta = next;
			q = q_next;
			if (moved <= 1e-15) {
				break;
			}
		}
		// each candidate's composition there (normalised: one at no share sums to less than 1), and how far it moved
		double change = 0.0;
		for (int p = 0; p < phases; ++p) {
			Row next{};
			double sum = 0.0;
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				next[at] = z[at] > 0.0 && e[at] > 0.0 ? z[at] / e[at] * inv[static_cast<size_t>(p)][at] : 0.0;
				sum += next[at];
			}
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				next[at] = sum > 0.0 ? next[at] / sum : x[static_cast<size_t>(p)][at];
				if (next[at] > 0.0 && x[static_cast<size_t>(p)][at] > 0.0) {
					change = std::max(change, std::fabs(log(next[at] / x[static_cast<size_t>(p)][at])));
				}
			}
			x[static_cast<size_t>(p)] = next;
		}
		if (change <= 1e-14) {
			break;
		}
	}
	for (int p = 0; p < phases; ++p) {
		nrtl_at(n, tau, g, x[static_cast<size_t>(p)], ln_gamma[static_cast<size_t>(p)]);
	}
	// the liquids that are there: two candidates of one composition are one
	for (int p = 0; p < phases; ++p) {
		for (int r = 0; r < p; ++r) {
			double apart = 0.0;
			for (int i = 0; i < n; ++i) {
				apart = std::max(apart, std::fabs(x[static_cast<size_t>(p)][static_cast<size_t>(i)] - x[static_cast<size_t>(r)][static_cast<size_t>(i)]));
			}
			if (apart < 1e-7 && beta[static_cast<size_t>(r)] > 0.0) {
				beta[static_cast<size_t>(r)] += beta[static_cast<size_t>(p)];
				beta[static_cast<size_t>(p)] = 0.0;
			}
		}
	}
	int there = 0, most = -1;
	double whole = 0.0;
	for (int p = 0; p < phases; ++p) {
		if (beta[static_cast<size_t>(p)] > 0.0) {
			++there;
			whole += beta[static_cast<size_t>(p)];
			if (most < 0 || beta[static_cast<size_t>(p)] > beta[static_cast<size_t>(most)]) {
				most = p;
			}
		}
	}
	if (there < 2) {
		return out;
	}
	out.count = there;
	int at_out = 0;
	for (int p = 0; p < phases; ++p) {
		if (!(beta[static_cast<size_t>(p)] > 0.0)) {
			continue;
		}
		for (int i = 0; i < n; ++i) {
			const auto at = static_cast<size_t>(i);
			out.share[static_cast<size_t>(at_out)][at] = z[at] > 0.0 ? beta[static_cast<size_t>(p)] / whole * x[static_cast<size_t>(p)][at] / z[at] : 0.0;
		}
		++at_out;
	}
	for (int i = 0; i < n; ++i) {
		const auto at = static_cast<size_t>(i);
		out.ln_a[at] = x[static_cast<size_t>(most)][at] > 0.0 ? log(x[static_cast<size_t>(most)][at]) + ln_gamma[static_cast<size_t>(most)][at] : -INFINITE;
	}
	// each species' shares sum to one (what rounding left)
	for (int i = 0; i < n; ++i) {
		double sum = 0.0;
		for (int p = 0; p < there; ++p) {
			sum += out.share[static_cast<size_t>(p)][static_cast<size_t>(i)];
		}
		for (int p = 0; p < there && sum > 0.0; ++p) {
			out.share[static_cast<size_t>(p)][static_cast<size_t>(i)] /= sum;
		}
	}
	return out;
}

// (Stage 1589) one liquid's d ln gamma_i / d n_l at the amounts n (its energy sum_i n_i N_i / D_i, N_j = sum_k n_k tau_kj G_kj, D_j
// = sum_k n_k G_kj, differentiated twice)
void nrtl_slopes(int kinds, const Matrix &tau, const Matrix &g, const Row &n, Matrix &out) {
	const auto count = static_cast<size_t>(kinds);
	Row num{}, den{};
	for (size_t j = 0; j < count; ++j) {
		for (size_t k = 0; k < count; ++k) {
			num[j] += n[k] * tau[k][j] * g[k][j];
			den[j] += n[k] * g[k][j];
		}
	}
	for (size_t i = 0; i < count; ++i) {
		for (size_t l = 0; l < count; ++l) {
			double sum = 0.0;
			if (den[i] > 0.0) {
				sum += g[l][i] * (tau[l][i] - num[i] / den[i]) / den[i];
			}
			if (den[l] > 0.0) {
				sum += g[i][l] * (tau[i][l] - num[l] / den[l]) / den[l];
			}
			for (size_t j = 0; j < count; ++j) {
				if (den[j] > 0.0) {
					sum += n[j] * g[i][j] * g[l][j] / (den[j] * den[j]) * (2.0 * num[j] / den[j] - tau[i][j] - tau[l][j]);
				}
			}
			out[i][l] = sum;
		}
	}
}

// (Stage 1589) and of liquids that stand apart: a species' potential is one in all of them, so a change d of the whole parts
// among them as H_p d_p = lambda, sum_p d_p = d (H_p stratum p's own second derivatives, its ideal part's with them), and lambda
// is the potentials' change. Solved with each amount's change over its amount's root, where every number is about 1; less the
// one liquid's ideal part, which the rest of the kernel gives them. false: no answer (two strata all but one)
bool strata_slopes(int kinds, const Matrix &tau, const Matrix &g, const Flash &f, const Row &n, Matrix &out) {
	std::array<size_t, LIQUID_KINDS> there{};
	size_t count = 0;
	double total = 0.0;
	for (size_t i = 0; i < static_cast<size_t>(kinds); ++i) {
		if (n[i] > 0.0) {
			there[count++] = i;
			total += n[i];
		}
	}
	const auto strata = static_cast<size_t>(f.count);
	const size_t size = (strata + 1) * count, width = size + count;
	std::vector<double> a(size * width, 0.0);
	const auto put = [&](size_t row, size_t column) -> double & { return a[row * width + column]; };
	for (size_t p = 0; p < strata; ++p) {
		Row in{};
		double held = 0.0;
		for (size_t i = 0; i < count; ++i) {
			in[there[i]] = f.share[p][there[i]] * n[there[i]];
			held += in[there[i]];
		}
		Matrix h{};
		nrtl_slopes(kinds, tau, g, in, h);
		for (size_t i = 0; i < count; ++i) {
			const double root = std::sqrt(in[there[i]]);
			for (size_t l = 0; l < count; ++l) {
				put(p * count + i, p * count + l) = root * (h[there[i]][there[l]] - 1.0 / held) * std::sqrt(in[there[l]]) + (i == l ? 1.0 : 0.0);
			}
			const double part = std::sqrt(f.share[p][there[i]]); // (lambda by the whole amount's root)
			put(p * count + i, strata * count + i) = -part;
			put(strata * count + i, p * count + i) = part;
		}
	}
	for (size_t i = 0; i < count; ++i) {
		put(strata * count + i, size + i) = 1.0;
	}
	for (size_t c = 0; c < size; ++c) { // Gauss and Jordan's, the largest of the column its pivot
		size_t pivot = c;
		for (size_t r = c + 1; r < size; ++r) {
			pivot = std::fabs(put(r, c)) > std::fabs(put(pivot, c)) ? r : pivot;
		}
		if (!(std::fabs(put(pivot, c)) > 1e-14)) {
			return false;
		}
		for (size_t k = c; k < width && pivot != c; ++k) {
			std::swap(put(c, k), put(pivot, k));
		}
		for (size_t r = 0; r < size; ++r) {
			const double by = r == c ? 0.0 : put(r, c) / put(c, c);
			for (size_t k = c; k < width && by != 0.0; ++k) {
				put(r, k) -= by * put(c, k);
			}
		}
	}
	out = {};
	for (size_t i = 0; i < count; ++i) {
		const size_t row = strata * count + i;
		for (size_t l = 0; l < count; ++l) {
			out[there[i]][there[l]] = put(row, size + l) / put(row, row) / (std::sqrt(n[there[i]]) * std::sqrt(n[there[l]])) - (i == l ? 1.0 / n[there[i]] : 0.0) + 1.0 / total;
		}
	}
	return true;
}

// (Stage 132) a pair's G, exp(-alpha tau), kept by its two numbers: every activity of a mixture of liquids asked it again
double pair_weight(double alpha, double tau) {
	struct Kept {
		double alpha = 0.0, tau = 0.0, g = 0.0;
		bool set = false;
	};
	thread_local std::array<Kept, 8> kept{};
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.set && k.alpha == alpha && k.tau == tau) {
			return k.g;
		}
	}
	const double g = exp(-alpha * tau);
	kept[next] = Kept{ alpha, tau, g, true };
	next = (next + 1) % kept.size();
	return g;
}

// the table's pairs among a mixture's liquids: tau, G, and which split; false where none is listed among them
bool pairs_of(const SpeciesTable &table, const Mix &mix, Matrix &tau, Matrix &g, std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> &splits, bool &any_splits) {
	const int n = mix.liquid_kinds;
	const std::vector<LiquidPairDef> &pairs = table.solution().liquid_pairs;
	bool any = false;
	any_splits = false;
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < n; ++j) {
			g[static_cast<size_t>(i)][static_cast<size_t>(j)] = 1.0;
			if (i == j) {
				continue;
			}
			const int32_t a = mix.liquid_species[static_cast<size_t>(i)], b = mix.liquid_species[static_cast<size_t>(j)];
			for (const LiquidPairDef &p : pairs) {
				if (!((p.a == a && p.b == b) || (p.a == b && p.b == a))) {
					continue;
				}
				const double t = p.a == a ? p.tau_ab : p.tau_ba; // tau_ij: i's own, of i among j
				tau[static_cast<size_t>(i)][static_cast<size_t>(j)] = t;
				g[static_cast<size_t>(i)][static_cast<size_t>(j)] = pair_weight(p.alpha, t);
				any = true;
				if (p.splits && mix.liquid_amount[static_cast<size_t>(i)] > 0.0 && mix.liquid_amount[static_cast<size_t>(j)] > 0.0) {
					splits[static_cast<size_t>(i)][static_cast<size_t>(j)] = true;
					any_splits = true;
				}
			}
		}
	}
	return any;
}

// (Stage 571) flash, kept for the last mixtures asked: a function of the table's pairs (tau, G and which split: the
// liquids' species alone) and the composition. A probe of a cell's equilibria asks the same liquids again and again
// (mercury under water, 30,305 flashes of 11,846 compositions in Torricelli's play); the bits are compared
Flash flash_kept(const SpeciesTable &table, const Mix &mix, int n, const Matrix &tau, const Matrix &g, const std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> &splits, const Row &x) {
	struct Kept {
		const SpeciesTable *table = nullptr;
		int n = 0;
		std::array<int32_t, LIQUID_KINDS> species{};
		Row x{};
		Flash flash;
	};
	thread_local std::array<Kept, 32> kept{}; // (Stage 1137: 32, was 8)
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.table == &table && k.n == n && std::memcmp(k.species.data(), mix.liquid_species.data(), sizeof(int32_t) * static_cast<size_t>(n)) == 0 &&
				std::memcmp(k.x.data(), x.data(), sizeof(double) * static_cast<size_t>(n)) == 0) {
			return k.flash;
		}
	}
	Kept &slot = kept[next];
	next = (next + 1) % kept.size();
	slot.table = &table;
	slot.n = n;
	slot.species = mix.liquid_species;
	slot.x = x;
	slot.flash = flash(n, tau, g, splits, x);
	return slot.flash;
}

void mix_liquids(const SpeciesTable &table, Mix &mix) {
	const int n = mix.liquid_kinds;
	if (n < 2 || table.solution().liquid_pairs.empty()) {
		return;
	}
	Matrix tau{}, g{};
	std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> splits{};
	bool any_splits = false;
	if (!pairs_of(table, mix, tau, g, splits, any_splits)) {
		return;
	}
	double total = 0.0;
	for (int i = 0; i < n; ++i) {
		total += mix.liquid_amount[static_cast<size_t>(i)];
	}
	if (!(total > 0.0)) {
		return;
	}
	Row x{};
	for (int i = 0; i < n; ++i) {
		x[static_cast<size_t>(i)] = mix.liquid_amount[static_cast<size_t>(i)] / total;
	}
	if (any_splits) { // (Stage 99) two liquids, or more: each species at the hull's activity
		const Flash f = flash_kept(table, mix, n, tau, g, splits, x);
		if (f.count > 1) {
			for (int i = 0; i < n; ++i) {
				const auto at = static_cast<size_t>(i);
				mix.liquid_ln_gamma[at] = x[at] > 0.0 ? f.ln_a[at] - log(x[at]) : 0.0;
			}
			mix.mixes = true;
			if (mix.strata != nullptr) {
				mix.strata->count = f.count;
				mix.strata->kinds = n;
				mix.strata->species = mix.liquid_species;
				mix.strata->share = f.share;
			}
			return;
		}
	}
	nrtl_at(n, tau, g, x, mix.liquid_ln_gamma);
	mix.mixes = true;
}

class Nrtl final : public Model {
public:
	std::string_view id() const override { return "nrtl"; }
	bool in(const SpeciesTable &table) const override { return !table.solution().liquid_pairs.empty(); }
	void at_kelvin(const SpeciesTable &table, Mix &mix, const Subset *) const override {
		mix_liquids(table, mix); // (Stage 108) liquids that mix otherwise than ideally
	}
	void slopes(const SpeciesTable &table, const Mix &mix, Slopes &out) const override {
		const int n = mix.liquid_kinds;
		Matrix tau{}, g{}, by{};
		std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> splits{};
		bool any_splits = false;
		if (n < 2 || !pairs_of(table, mix, tau, g, splits, any_splits)) {
			return;
		}
		double total = 0.0;
		for (int i = 0; i < n; ++i) {
			total += mix.liquid_amount[static_cast<size_t>(i)];
		}
		if (!(total > 0.0)) {
			return;
		}
		bool apart = false;
		if (any_splits) {
			Row x{};
			for (int i = 0; i < n; ++i) {
				x[static_cast<size_t>(i)] = mix.liquid_amount[static_cast<size_t>(i)] / total;
			}
			const Flash f = flash_kept(table, mix, n, tau, g, splits, x);
			apart = f.count > 1 && strata_slopes(n, tau, g, f, mix.liquid_amount, by);
		}
		if (!apart) {
			nrtl_slopes(n, tau, g, mix.liquid_amount, by);
		}
		for (size_t i = 0; i < out.liquids; ++i) {
			for (size_t l = 0; l < out.liquids; ++l) {
				out.at(out.of.size() + i, out.of.size() + l) += by[i][l];
			}
		}
	}
	bool apart(const SpeciesTable &table, const Mix &mix, Liquids &out) const override {
		const int n = mix.liquid_kinds;
		Matrix tau{}, g{};
		std::array<std::array<bool, LIQUID_KINDS>, LIQUID_KINDS> splits{};
		bool any_splits = false;
		if (n < 2 || !pairs_of(table, mix, tau, g, splits, any_splits) || !any_splits) {
			return false;
		}
		double total = 0.0;
		for (int i = 0; i < n; ++i) {
			total += mix.liquid_amount[static_cast<size_t>(i)];
		}
		Row x{};
		for (int i = 0; i < n; ++i) {
			x[static_cast<size_t>(i)] = mix.liquid_amount[static_cast<size_t>(i)] / total;
		}
		const Flash f = flash(n, tau, g, splits, x);
		if (f.count < 2) {
			return false;
		}
		out.count = f.count;
		out.share = f.share;
		return true;
	}
};

} // namespace

const Model &nrtl() {
	static const Nrtl model;
	return model;
}

} // namespace chem::excess
