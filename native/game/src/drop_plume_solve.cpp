// A drop's plume solved (GAME_SPEC §13.4; Stage 716; the user's look, q241; the inbox's q273): about its axis, as the
// flames are (Stage 313), on a staggered grid in (r, z): a cylinder with free-slip walls (the surface flat, the floor and
// the side walls), Boussinesq buoyancy from the drop's share, the drop's liquid carried in flux form (none made or lost),
// the flow by semi-Lagrangian MacCormack steps (limited), and an exact projection (a cosine transform down, a tridiagonal
// solve out from the axis). What a view through the vessel sees is its Abel projection. Built ahead of time
// (chem_plumegen); chem::portable's functions alone, so the same bits everywhere.
#include "lab/drop_plume.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <thread>

namespace lab::drop_plume {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

// f(from, to) over [a, b), split among threads (each its own rows: the same bits on any number)
template <class F> void rows(int threads, int a, int b, F &&f) {
	const int n = std::max(1, std::min(threads, b - a));
	if (n == 1) {
		f(a, b);
		return;
	}
	std::vector<std::thread> ts;
	for (int t = 1; t < n; ++t) {
		ts.emplace_back([&, t] { f(a + (b - a) * t / n, a + (b - a) * (t + 1) / n); });
	}
	f(a, a + (b - a) / n);
	for (std::thread &t : ts) {
		t.join();
	}
}

// a field on sr x sz points at ((i + o_r) h, (k + o_z) h) from the axis and the surface
struct Field {
	int sr = 0, sz = 0;
	double o_r = 0, o_z = 0;
	bool odd = false; // a radial velocity: across the axis its mirror's, turned
	std::vector<double> v;
	Field() = default;
	Field(int r, int z, double or_, double oz_, bool odd_) : sr(r), sz(z), o_r(or_), o_z(oz_), odd(odd_), v(static_cast<size_t>(r) * static_cast<size_t>(z), 0.0) {}
	size_t at(int i, int k) const { return static_cast<size_t>(k * sr + i); }
	double &operator()(int i, int k) { return v[at(i, k)]; }
	double operator()(int i, int k) const { return v[at(i, k)]; }
	// bilinear at (r, z) in cells (r under nought: the mirror across the axis), its four's least and most
	double sample(double r, double z, double *lo = nullptr, double *hi = nullptr) const {
		double sign = 1.0;
		if (r < 0.0) {
			r = -r;
			sign = odd ? -1.0 : 1.0;
		}
		double x = r - o_r;
		if (x < 0.0) { // between the axis and the first point: its mirror's
			x = -x;
			sign = odd ? -sign : sign;
		}
		x = std::clamp(x, 0.0, sr - 1.000001);
		const double y = std::clamp(z - o_z, 0.0, sz - 1.000001);
		const int i = std::min(static_cast<int>(x), std::max(sr - 2, 0)), k = std::min(static_cast<int>(y), std::max(sz - 2, 0));
		const int i1 = std::min(i + 1, sr - 1), k1 = std::min(k + 1, sz - 1);
		const double a = x - i, b = y - k;
		const double f00 = (*this)(i, k), f10 = (*this)(i1, k), f01 = (*this)(i, k1), f11 = (*this)(i1, k1);
		if (lo != nullptr) {
			*lo = sign * std::min({ f00, f10, f01, f11 });
			*hi = sign * std::max({ f00, f10, f01, f11 });
			if (sign < 0.0) {
				std::swap(*lo, *hi);
			}
		}
		return sign * ((1 - b) * ((1 - a) * f00 + a * f10) + b * ((1 - a) * f01 + a * f11));
	}
};

// (the cosine transforms down a column through a mixed-radix FFT, Makhoul's 1980: every radix's sums in a fixed order,
// the twiddles chem::portable's, so the same bits everywhere; its prime factors past five summed directly)
struct Cx {
	double re = 0.0, im = 0.0;
};
Cx mul(Cx a, Cx b) { return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; }
Cx add(Cx a, Cx b) { return { a.re + b.re, a.im + b.im }; }
struct Cosines {
	int n = 0, most_radix = 1;
	std::vector<int> radix;
	std::vector<Cx> w, shift; // exp(-2 pi i j / n), exp(-i pi j / (2 n))
	struct Work {
		std::vector<Cx> v, big, tmp;
	};
	explicit Cosines(int nn) : n(nn) {
		for (int m = n, p = 2; m > 1;) {
			if (m % p == 0) {
				radix.push_back(p);
				most_radix = std::max(most_radix, p);
				m /= p;
			} else {
				++p;
			}
		}
		w.resize(static_cast<size_t>(n));
		shift.resize(static_cast<size_t>(n));
		for (int j = 0; j < n; ++j) {
			w[static_cast<size_t>(j)] = { pm::cos(2.0 * PI * j / n), -pm::sin(2.0 * PI * j / n) };
			shift[static_cast<size_t>(j)] = { pm::cos(PI * j / (2.0 * n)), -pm::sin(PI * j / (2.0 * n)) };
		}
	}
	Work work() const { return { std::vector<Cx>(static_cast<size_t>(n)), std::vector<Cx>(static_cast<size_t>(n)), std::vector<Cx>(radix.size() * static_cast<size_t>(most_radix) + 1) }; }
	// y = the DFT of x (every xs-th), m long, its twiddles every fs-th of w
	void dft(const Cx *x, int xs, Cx *y, int m, int fs, size_t depth, Work &k) const {
		if (m == 1) {
			y[0] = x[0];
			return;
		}
		const int p = radix[depth], q = m / p;
		for (int r = 0; r < p; ++r) {
			dft(x + r * xs, xs * p, y + r * q, q, fs * p, depth + 1, k);
		}
		Cx *t = &k.tmp[depth * static_cast<size_t>(most_radix)];
		for (int j = 0; j < q; ++j) {
			for (int r = 0; r < p; ++r) {
				t[r] = mul(y[r * q + j], w[static_cast<size_t>((r * j % m) * fs)]);
			}
			for (int s = 0; s < p; ++s) {
				Cx acc = t[0];
				for (int r = 1; r < p; ++r) {
					acc = add(acc, mul(t[r], w[static_cast<size_t>(((r * s) % p) * q * fs)]));
				}
				y[j + s * q] = acc;
			}
		}
	}
	int order(int i) const { return i % 2 == 0 ? i / 2 : n - 1 - (i - 1) / 2; }
	// X[m] = sum_i x[i] cos(pi m (i + 1/2) / n)
	void forward(const double *x, double *X, Work &k) const {
		for (int i = 0; i < n; ++i) {
			k.v[static_cast<size_t>(order(i))] = { x[i], 0.0 };
		}
		dft(k.v.data(), 1, k.big.data(), n, 1, 0, k);
		for (int m = 0; m < n; ++m) {
			X[m] = mul(k.big[static_cast<size_t>(m)], shift[static_cast<size_t>(m)]).re;
		}
	}
	// its inverse: x[i] = (X[0] + 2 sum_m X[m] cos(pi m (i + 1/2) / n)) / n
	void backward(const double *X, double *x, Work &k) const {
		for (int m = 0; m < n; ++m) {
			const Cx sh = shift[static_cast<size_t>(m)];
			const Cx e = mul({ X[m], m == 0 ? 0.0 : -X[n - m] }, { sh.re, -sh.im });
			k.big[static_cast<size_t>(m)] = { e.re, -e.im };
		}
		dft(k.big.data(), 1, k.v.data(), n, 1, 0, k);
		for (int i = 0; i < n; ++i) {
			x[i] = k.v[static_cast<size_t>(order(i))].re / n;
		}
	}
};

struct Solver {
	const Drop &d;
	int nr, nz, threads;
	double h;
	Field u, w, c; // radial faces (i at r = i h), axial faces (k at z = k h, down), the drop's share at the centres
	Field fu, fw;  // the flow a step carries by: as it was at the step's start
	Cosines cz{ 1 };
	std::vector<double> lz; // the cosine transform down; its modes' eigenvalues (h^2 times)

	Solver(const Drop &dd, const Options &o) : d(dd) {
		h = d.radius_m / o.cells_per_radius;
		nr = static_cast<int>(std::lround(o.box_radii * o.cells_per_radius));
		nz = std::max(8, static_cast<int>(std::lround(std::min(d.depth_m, o.most_radii * d.radius_m) / h)));
		threads = o.threads > 0 ? o.threads : static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
		u = Field(nr + 1, nz, 0.0, 0.5, true);
		w = Field(nr, nz + 1, 0.5, 0.0, false);
		c = Field(nr, nz, 0.5, 0.5, false);
		cz = Cosines(nz);
		lz.assign(static_cast<size_t>(nz), 0.0);
		for (int m = 0; m < nz; ++m) {
			lz[static_cast<size_t>(m)] = 2.0 * pm::cos(PI * m / nz) - 2.0;
		}
	}
	// each column down (a cell's centres, [k][i]) through the cosine transform (`back`: its inverse)
	void transform(bool back_, const std::vector<double> &from, std::vector<double> &to) const {
		rows(threads, 0, nr, [&](int i0, int i1) {
			Cosines::Work k = cz.work();
			std::vector<double> col(static_cast<size_t>(nz)), out(static_cast<size_t>(nz));
			for (int i = i0; i < i1; ++i) {
				for (int z = 0; z < nz; ++z) {
					col[static_cast<size_t>(z)] = from[c.at(i, z)];
				}
				if (back_) {
					cz.backward(col.data(), out.data(), k);
				} else {
					cz.forward(col.data(), out.data(), k);
				}
				for (int z = 0; z < nz; ++z) {
					to[c.at(i, z)] = out[static_cast<size_t>(z)];
				}
			}
		});
	}
	// where what is at (r, z) now was dt ago (a midpoint step), in cells
	void back(double r, double z, double dt, double &br, double &bz) const {
		const double s = dt / h;
		const double ur0 = fu.sample(r, z), uz0 = fw.sample(r, z);
		const double ur = fu.sample(r - 0.5 * s * ur0, z - 0.5 * s * uz0), uz = fw.sample(r - 0.5 * s * ur0, z - 0.5 * s * uz0);
		br = r - s * ur;
		bz = z - s * uz;
	}
	// MacCormack: forward, back, corrected, limited to the forward step's four (else the forward)
	void carry(Field &f, double dt) {
		Field fwd = f, bwd = f;
		std::vector<double> lo(f.v.size()), hi(f.v.size());
		const auto pass = [&](const Field &from, Field &to, double step, bool keep) {
			rows(threads, 0, f.sz, [&](int k0, int k1) {
				for (int k = k0; k < k1; ++k) {
					for (int i = 0; i < f.sr; ++i) {
						double br, bz;
						back(i + f.o_r, k + f.o_z, step, br, bz);
						const size_t p = f.at(i, k);
						to.v[p] = keep ? from.sample(br, bz, &lo[p], &hi[p]) : from.sample(br, bz);
					}
				}
			});
		};
		pass(f, fwd, dt, true);
		pass(fwd, bwd, -dt, false);
		for (size_t p = 0; p < f.v.size(); ++p) {
			const double corrected = fwd.v[p] + 0.5 * (f.v[p] - bwd.v[p]);
			f.v[p] = corrected < lo[p] || corrected > hi[p] ? fwd.v[p] : corrected;
		}
	}
	// (superbee: the most compressive of the TVD limiters, so a thin filament of the drop's liquid stays thin)
	static double limited_slope(double a, double b, double cc) {
		const double l = b - a, r = cc - b;
		if (l * r <= 0.0) {
			return 0.0;
		}
		const double al = std::fabs(l), ar = std::fabs(r), m = std::max(std::min(2.0 * al, ar), std::min(al, 2.0 * ar));
		return l > 0.0 ? m : -m;
	}
	// the drop's liquid's rate of change in each cell: what its faces carry (each its upwind cell's share, reconstructed
	// with a limited slope: MUSCL), over the cell's volume (a ring's: its faces' areas by their radii)
	void fluxes(const Field &q, Field &rate) const {
		const auto cell = [&](int i, int k) { return q(std::clamp(i, 0, nr - 1), std::clamp(k, 0, nz - 1)); };
		const auto face = [&](double vel, int i, int k, int di, int dk) { // between (i - d) and (i)
			if (vel >= 0.0) {
				const int a = i - di, b = k - dk;
				return cell(a, b) + 0.5 * limited_slope(cell(a - di, b - dk), cell(a, b), cell(i, k));
			}
			return cell(i, k) - 0.5 * limited_slope(cell(i - di, k - dk), cell(i, k), cell(i + di, k + dk));
		};
		rows(threads, 0, nz, [&](int k0, int k1) {
			for (int k = k0; k < k1; ++k) {
				for (int i = 0; i < nr; ++i) {
					const double r_in = i, r_out = i + 1.0, r_mid = i + 0.5;
					const double out = r_out * u(i + 1, k) * face(u(i + 1, k), i + 1, k, 1, 0) - r_in * u(i, k) * face(u(i, k), i, k, 1, 0);
					const double down = r_mid * (w(i, k + 1) * face(w(i, k + 1), i, k + 1, 0, 1) - w(i, k) * face(w(i, k), i, k, 0, 1));
					rate(i, k) = -(out + down) / (r_mid * h);
				}
			}
		});
	}
	// stepped by Heun's (SSP) rule
	void carry_conserved(Field &q, double dt) {
		Field rate = q, mid = q;
		fluxes(q, rate);
		for (size_t p = 0; p < q.v.size(); ++p) {
			mid.v[p] = q.v[p] + dt * rate.v[p];
		}
		fluxes(mid, rate);
		for (size_t p = 0; p < q.v.size(); ++p) {
			q.v[p] = 0.5 * (q.v[p] + mid.v[p] + dt * rate.v[p]);
		}
	}
	// explicit diffusion at `kk` about the axis (walls: its own value mirrored); `radial`: a radial velocity's (less u / r^2)
	void diffuse(Field &f, double kk, double dt, bool radial) {
		const double s = kk * dt / (h * h);
		if (s <= 0.0) {
			return;
		}
		const Field old = f;
		rows(threads, 0, f.sz, [&](int k0, int k1) {
			for (int k = k0; k < k1; ++k) {
				for (int i = 0; i < f.sr; ++i) {
					if (radial && (i == 0 || i == f.sr - 1)) {
						continue; // (the axis and the wall: nought)
					}
					const double me = old(i, k), r = i + f.o_r;
					const double in = i > 0 ? old(i - 1, k) : (f.odd ? -me : me), outer = i + 1 < f.sr ? old(i + 1, k) : me;
					const double up = k > 0 ? old(i, k - 1) : me, dn = k + 1 < f.sz ? old(i, k + 1) : me;
					double lap = in + outer + up + dn - 4.0 * me;
					if (r > 0.0) {
						lap += (outer - in) / (2.0 * r);
						if (radial) {
							lap -= me / (r * r);
						}
					}
					f(i, k) = me + s * lap;
				}
			}
		});
	}
	void walls() {
		for (int k = 0; k < nz; ++k) {
			u(0, k) = 0.0;
			u(nr, k) = 0.0;
		}
		for (int i = 0; i < nr; ++i) {
			w(i, 0) = 0.0;
			w(i, nz) = 0.0;
		}
	}
	// the flow made free of divergence: (1/r)(r p_r)_r + p_zz = div, a cosine transform down (both ends walls), then each
	// mode's tridiagonal out from the axis (the axis and the side wall closed)
	void project() {
		walls();
		const size_t n = static_cast<size_t>(nr) * static_cast<size_t>(nz);
		std::vector<double> p(n), t(n);
		for (int k = 0; k < nz; ++k) {
			for (int i = 0; i < nr; ++i) {
				p[c.at(i, k)] = ((i + 1.0) * u(i + 1, k) - i * u(i, k)) / (i + 0.5) * h + (w(i, k + 1) - w(i, k)) * h;
			}
		}
		transform(false, p, t);
		rows(threads, 0, nz, [&](int m0, int m1) {
			std::vector<double> cp(static_cast<size_t>(nr)), dp(static_cast<size_t>(nr));
			for (int m = m0; m < m1; ++m) {
				const double l = lz[static_cast<size_t>(m)];
				for (int i = 0; i < nr; ++i) {
					const double rm = i + 0.5;
					double low = i / rm, up = i + 1 < nr ? (i + 1.0) / rm : 0.0;
					double diag = -(low + up) + l, rhs = t[c.at(i, m)];
					if (m == 0 && i == 0) { // (the mean: fixed at nought at the axis)
						diag = 1.0;
						up = 0.0;
						rhs = 0.0;
					}
					if (m == 0 && i == 1) {
						low = 0.0; // (its neighbour at the axis nought)
					}
					const double denom = diag - (i > 0 ? low * cp[static_cast<size_t>(i - 1)] : 0.0);
					cp[static_cast<size_t>(i)] = up / denom;
					dp[static_cast<size_t>(i)] = (rhs - (i > 0 ? low * dp[static_cast<size_t>(i - 1)] : 0.0)) / denom;
				}
				for (int i = nr - 1; i >= 0; --i) {
					t[c.at(i, m)] = dp[static_cast<size_t>(i)] - cp[static_cast<size_t>(i)] * (i + 1 < nr ? t[c.at(i + 1, m)] : 0.0);
				}
			}
		});
		transform(true, t, p);
		for (int k = 0; k < nz; ++k) {
			for (int i = 1; i < nr; ++i) {
				u(i, k) -= (p[c.at(i, k)] - p[c.at(i - 1, k)]) / h;
			}
		}
		for (int k = 1; k < nz; ++k) {
			for (int i = 0; i < nr; ++i) {
				w(i, k) -= (p[c.at(i, k)] - p[c.at(i, k - 1)]) / h;
			}
		}
		walls();
	}
	double fastest() const {
		double m = 0.0;
		for (const Field *f : { &u, &w }) {
			for (double x : f->v) {
				m = std::max(m, std::fabs(x));
			}
		}
		return m;
	}
	void step(double dt) {
		fu = u;
		fw = w;
		carry_conserved(c, dt);
		carry(u, dt);
		carry(w, dt);
		diffuse(c, d.diffusivity, dt, false);
		diffuse(u, d.viscosity, dt, true);
		diffuse(w, d.viscosity, dt, false);
		for (int k = 1; k < nz; ++k) { // the drop's liquid's weight, down its faces by the mean of the two centres'
			for (int i = 0; i < nr; ++i) {
				w(i, k) += dt * d.reduced_gravity * 0.5 * (c(i, k - 1) + c(i, k));
			}
		}
		project();
	}
	double held() const {
		double s = 0.0;
		for (int k = 0; k < nz; ++k) {
			for (int i = 0; i < nr; ++i) {
				s += c(i, k) * 2.0 * PI * (i + 0.5);
			}
		}
		return s * h * h * h;
	}
	// what a view through the vessel sees (Abel's projection): each band's length of line of sight at each distance
	// across from the axis and depth (the frame's cell's middle across, four depths down it), each line of sight
	// sampled at a quarter of a cell, its share read between the centres
	std::vector<float> frame(int gx, int gz) const {
		std::vector<float> out(static_cast<size_t>(gx) * static_cast<size_t>(gz) * BANDS, 0.0f);
		const double R = nr * h, H = nz * h, dy = 0.25 * h;
		for (int z = 0; z < gz; ++z) {
			for (int x = 0; x < gx; ++x) {
				std::array<double, BANDS> s{};
				const double across = (x + 0.5) * R / gx;
				for (int sub = 0; sub < 4; ++sub) {
					const double depth = (z + (sub + 0.5) / 4.0) * H / gz;
					for (double y = 0.5 * dy; across * across + y * y < R * R; y += dy) {
						const std::array<double, BANDS> wt = weights(c.sample(std::sqrt(across * across + y * y) / h, depth / h));
						for (int b = 0; b < BANDS; ++b) {
							s[static_cast<size_t>(b)] += 0.5 * dy * wt[static_cast<size_t>(b)]; // (both sides, a quarter each)
						}
					}
				}
				for (int b = 0; b < BANDS; ++b) {
					out[static_cast<size_t>((z * gx + x) * BANDS + b)] = static_cast<float>(s[static_cast<size_t>(b)]);
				}
			}
		}
		return out;
	}
	// the drop just under the surface, its ring's flow about it
	void start() {
		const double a = d.radius_m / h, zc = 1.05 * a, edge = 0.15 * a;
		for (int k = 0; k < nz; ++k) {
			for (int i = 0; i < nr; ++i) {
				const double r = i + 0.5, z = k + 0.5 - zc, dist = std::sqrt(r * r + z * z);
				const double v = 0.5 * (1.0 - pm::tanh((dist - a) / edge));
				c(i, k) = v < 1e-6 ? 0.0 : v;
			}
		}
		ring(zc);
		project();
	}
	// the flow of the ring a drop's landing makes: its vorticity a Gaussian core about a circle of 0.8 of its radius (its
	// core 0.35 of it), its circulation what moves a thin ring at `ring_m_s` (Lamb's U = Gamma / (4 pi R) (ln(8 R /
	// sigma) - 1/4)); its Stokes stream function (E^2 psi = -r omega, nought at the axis, the walls and the side), its
	// flow u_r = -psi_z / r, u_z = psi_r / r on each face
	void ring(double zc) {
		if (d.ring_m_s == 0.0) {
			return;
		}
		const double a = d.radius_m, R0 = 0.8 * a, sg = 0.35 * a;
		const double gamma = 4.0 * PI * R0 * d.ring_m_s / (pm::log(8.0 * R0 / sg) - 0.25);
		const int sr = nr + 1, sz = nz + 1; // psi at the corners: (i h, k h)
		const auto at2 = [sr](int i, int k) { return static_cast<size_t>(k * sr + i); };
		std::vector<double> psi(static_cast<size_t>(sr) * static_cast<size_t>(sz), 0.0), rhs(psi.size(), 0.0);
		for (int k = 0; k < sz; ++k) {
			for (int i = 0; i < sr; ++i) {
				const double r = i * h, dr = r - R0, dz = k * h - zc * h;
				rhs[at2(i, k)] = -r * gamma / (PI * sg * sg) * pm::exp(-(dr * dr + dz * dz) / (sg * sg)) * h * h;
			}
		}
		for (int it = 0; it < 4000; ++it) { // (successive over-relaxation, red and black: the same order everywhere)
			for (int colour = 0; colour < 2; ++colour) {
				for (int k = 1; k + 1 < sz; ++k) {
					for (int i = 1 + (k + colour) % 2; i + 1 < sr; i += 2) {
						const double up = 1.0 - 0.5 / i, dn = 1.0 + 0.5 / i;
						const double e = (up * psi[at2(i + 1, k)] + dn * psi[at2(i - 1, k)] + psi[at2(i, k + 1)] + psi[at2(i, k - 1)] - rhs[at2(i, k)]) / 4.0;
						psi[at2(i, k)] += 1.9 * (e - psi[at2(i, k)]);
					}
				}
			}
		}
		// a radial face (i h, (k + 1/2) h): -psi_z / r; an axial face ((i + 1/2) h, k h): psi_r / r
		for (int k = 0; k < nz; ++k) {
			for (int i = 1; i < nr; ++i) {
				u(i, k) = -(psi[at2(i, k + 1)] - psi[at2(i, k)]) / (h * i * h);
			}
		}
		for (int k = 1; k < nz; ++k) {
			for (int i = 0; i < nr; ++i) {
				w(i, k) = (psi[at2(i + 1, k)] - psi[at2(i, k)]) / (h * (i + 0.5) * h);
			}
		}
	}
};

} // namespace

std::array<double, BANDS> weights(double share) {
	std::array<double, BANDS> w{};
	if (share <= 0.0) {
		return w;
	}
	if (share >= KNOTS[0]) {
		w[0] = 1.0;
		return w;
	}
	if (share <= KNOTS[BANDS - 1]) {
		w[BANDS - 1] = share / KNOTS[BANDS - 1];
		return w;
	}
	const double t = pm::log(KNOTS[0] / share) / pm::log(4.0);
	const int b = std::min(static_cast<int>(t), BANDS - 2);
	const double f = t - b;
	w[static_cast<size_t>(b)] = 1.0 - f;
	w[static_cast<size_t>(b + 1)] = f;
	return w;
}

Frames solve(const Drop &d, const Options &o) {
	Solver s(d, o);
	Frames out;
	out.half_width_m = s.nr * s.h;
	out.height_m = s.nz * s.h;
	out.frame_s = o.frame_s;
	out.grid_x = o.grid_x;
	out.grid_z = o.grid_z;
	s.start();
	double t = 0.0;
	const double most_dt = std::min(0.15 * s.h * s.h / std::max(d.viscosity, d.diffusivity), 0.02);
	std::vector<double> ages = o.ages_s;
	for (int kept = 0; ages.empty() && kept * o.frame_s <= o.end_s + 1e-9; ++kept) {
		out.ages_s.push_back(kept * o.frame_s);
	}
	if (ages.empty()) {
		ages = out.ages_s;
	} else {
		out.ages_s = ages;
	}
	for (const double until : ages) {
		while (t < until - 1e-12) {
			const double dt = std::min({ most_dt, 0.4 * s.h / std::max(s.fastest(), 1e-9), until - t });
			s.step(dt);
			t += dt;
		}
		out.frames.push_back(s.frame(o.grid_x, o.grid_z));
		out.held.push_back(s.held());
	}
	return out;
}

} // namespace lab::drop_plume
