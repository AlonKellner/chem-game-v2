// A drop's plume solved (GAME_SPEC §13.4; Stage 716): a staggered (MAC) grid in a box with free-slip walls (the
// surface flat, the floor and the sides walls), Boussinesq buoyancy from the drop's share, MacCormack semi-Lagrangian
// advection (limited, Selle et al. 2008), explicit viscosity and diffusion, and an exact projection (cosine transforms
// across, a tridiagonal solve down). Built ahead of time (chem_plumegen); chem::portable's functions alone, so the
// same bits everywhere.
#include "lab/drop_plume.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <thread>

namespace lab::drop_plume {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

// f(from, to) over [a, b), split among threads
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

// a field on a grid of sx x sy x sz points at ((i + ox) h, (j + oy) h, (k + oz) h)
struct Field {
	int sx = 0, sy = 0, sz = 0;
	double ox = 0, oy = 0, oz = 0;
	std::vector<double> v;
	Field() = default;
	Field(int x, int y, int z, double ox_, double oy_, double oz_) : sx(x), sy(y), sz(z), ox(ox_), oy(oy_), oz(oz_), v(static_cast<size_t>(x) * static_cast<size_t>(y) * static_cast<size_t>(z), 0.0) {}
	size_t at(int i, int j, int k) const { return static_cast<size_t>((static_cast<long>(k) * sy + j) * sx + i); }
	double &operator()(int i, int j, int k) { return v[at(i, j, k)]; }
	double operator()(int i, int j, int k) const { return v[at(i, j, k)]; }
	// trilinear at a point given in cells; its eight's least and most
	double sample(double x, double y, double z, double *lo = nullptr, double *hi = nullptr) const {
		x = std::clamp(x - ox, 0.0, sx - 1.000001);
		y = std::clamp(y - oy, 0.0, sy - 1.000001);
		z = std::clamp(z - oz, 0.0, sz - 1.000001);
		const int i = std::min(static_cast<int>(x), sx - 2 < 0 ? 0 : sx - 2), j = std::min(static_cast<int>(y), sy - 2 < 0 ? 0 : sy - 2), k = std::min(static_cast<int>(z), sz - 2 < 0 ? 0 : sz - 2);
		const double a = x - i, b = y - j, c = z - k;
		const int i1 = std::min(i + 1, sx - 1), j1 = std::min(j + 1, sy - 1), k1 = std::min(k + 1, sz - 1);
		const double f000 = (*this)(i, j, k), f100 = (*this)(i1, j, k), f010 = (*this)(i, j1, k), f110 = (*this)(i1, j1, k);
		const double f001 = (*this)(i, j, k1), f101 = (*this)(i1, j, k1), f011 = (*this)(i, j1, k1), f111 = (*this)(i1, j1, k1);
		if (lo != nullptr) {
			*lo = std::min({ f000, f100, f010, f110, f001, f101, f011, f111 });
			*hi = std::max({ f000, f100, f010, f110, f001, f101, f011, f111 });
		}
		return (1 - c) * ((1 - b) * ((1 - a) * f000 + a * f100) + b * ((1 - a) * f010 + a * f110)) +
			c * ((1 - b) * ((1 - a) * f001 + a * f101) + b * ((1 - a) * f011 + a * f111));
	}
};

struct Solver {
	const Drop &d;
	int nx, ny, nz, threads;
	double h;
	Field u, w, v, c; // x, z (down), y faces; the drop's share at the centres
	Field fu, fv, fw; // the flow a step carries by: as it was at the step's start
	std::vector<double> cx, cy; // the cosine transforms' tables, [m][i]
	std::vector<double> lx, ly;  // their modes' eigenvalues (h^2 times)

	Solver(const Drop &dd, const Options &o) : d(dd) {
		h = d.radius_m / o.cells_per_radius;
		nx = ny = 2 * static_cast<int>(std::lround(o.box_radii * o.cells_per_radius));
		nz = std::max(8, static_cast<int>(std::lround(std::min(d.depth_m, o.most_radii * d.radius_m) / h)));
		threads = o.threads > 0 ? o.threads : static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
		u = Field(nx + 1, ny, nz, 0.0, 0.5, 0.5);
		v = Field(nx, ny + 1, nz, 0.5, 0.0, 0.5);
		w = Field(nx, ny, nz + 1, 0.5, 0.5, 0.0);
		c = Field(nx, ny, nz, 0.5, 0.5, 0.5);
		const auto table = [](int n, std::vector<double> &t, std::vector<double> &l) {
			t.assign(static_cast<size_t>(n) * static_cast<size_t>(n), 0.0);
			l.assign(static_cast<size_t>(n), 0.0);
			for (int m = 0; m < n; ++m) {
				for (int i = 0; i < n; ++i) {
					t[static_cast<size_t>(m * n + i)] = pm::cos(PI * m * (i + 0.5) / n);
				}
				l[static_cast<size_t>(m)] = 2.0 * pm::cos(PI * m / n) - 2.0;
			}
		};
		table(nx, cx, lx);
		table(ny, cy, ly);
	}
	// (x, y, z) in cells of the centres' frame: x = 0 at the box's left wall
	void velocity(double x, double y, double z, double &ux, double &uy, double &uz) const {
		ux = fu.sample(x, y, z);
		uy = fv.sample(x, y, z);
		uz = fw.sample(x, y, z);
	}
	// where what is at (x, y, z) now was dt ago (a midpoint step), in cells
	void back(double x, double y, double z, double dt, double &bx, double &by, double &bz) const {
		double ux, uy, uz;
		velocity(x, y, z, ux, uy, uz);
		const double s = dt / h;
		velocity(x - 0.5 * s * ux, y - 0.5 * s * uy, z - 0.5 * s * uz, ux, uy, uz);
		bx = x - s * ux;
		by = y - s * uy;
		bz = z - s * uz;
	}
	// MacCormack: forward, back, corrected, limited to the forward step's eight (else the forward)
	void carry(Field &f, double dt) {
		Field fwd = f, bwd = f;
		std::vector<double> lo(f.v.size()), hi(f.v.size());
		const auto pass = [&](const Field &from, Field &to, double step, bool keep) {
			rows(threads, 0, f.sz, [&](int k0, int k1) {
				for (int k = k0; k < k1; ++k) {
					for (int j = 0; j < f.sy; ++j) {
						for (int i = 0; i < f.sx; ++i) {
							double bx, by, bz;
							back(i + f.ox, j + f.oy, k + f.oz, step, bx, by, bz);
							const size_t p = f.at(i, j, k);
							to.v[p] = keep ? from.sample(bx, by, bz, &lo[p], &hi[p]) : from.sample(bx, by, bz);
						}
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
	// the drop's liquid carried in flux form, so none is made or lost: each face's flux its upwind cell's share,
	// reconstructed with a limited slope (MUSCL, Roe's superbee limiter), stepped by Heun's (SSP) rule
	static double limited_slope(double a, double b, double c) {
		const double l = b - a, r = c - b;
		if (l * r <= 0.0) {
			return 0.0;
		}
		// (superbee: the most compressive of the TVD limiters, so a thin filament of the drop's liquid stays thin)
		const double al = std::fabs(l), ar = std::fabs(r), m = std::max(std::min(2.0 * al, ar), std::min(al, 2.0 * ar));
		return l > 0.0 ? m : -m;
	}
	void fluxes(const Field &q, Field &rate) const {
		rows(threads, 0, nz, [&](int k0, int k1) {
			for (int k = k0; k < k1; ++k) {
				for (int j = 0; j < ny; ++j) {
					for (int i = 0; i < nx; ++i) {
						rate(i, j, k) = 0.0;
					}
				}
			}
		});
		const auto cell = [&](int i, int j, int k) {
			return q(std::clamp(i, 0, nx - 1), std::clamp(j, 0, ny - 1), std::clamp(k, 0, nz - 1));
		};
		// a face's share: from the cell upwind of it, half its limited slope toward the face
		const auto face = [&](double vel, int i, int j, int k, int di, int dj, int dk) {
			// the face between (i - d) and (i)
			if (vel >= 0.0) {
				const int a = i - di, b = j - dj, cc = k - dk;
				return cell(a, b, cc) + 0.5 * limited_slope(cell(a - di, b - dj, cc - dk), cell(a, b, cc), cell(i, j, k));
			}
			return cell(i, j, k) - 0.5 * limited_slope(cell(i - di, j - dj, k - dk), cell(i, j, k), cell(i + di, j + dj, k + dk));
		};
		rows(threads, 0, nz, [&](int k0, int k1) {
			for (int k = k0; k < k1; ++k) {
				for (int j = 0; j < ny; ++j) {
					for (int i = 0; i < nx; ++i) {
						double out = 0.0;
						// x faces i and i + 1
						out += u(i + 1, j, k) * face(u(i + 1, j, k), i + 1, j, k, 1, 0, 0) - u(i, j, k) * face(u(i, j, k), i, j, k, 1, 0, 0);
						out += v(i, j + 1, k) * face(v(i, j + 1, k), i, j + 1, k, 0, 1, 0) - v(i, j, k) * face(v(i, j, k), i, j, k, 0, 1, 0);
						out += w(i, j, k + 1) * face(w(i, j, k + 1), i, j, k + 1, 0, 0, 1) - w(i, j, k) * face(w(i, j, k), i, j, k, 0, 0, 1);
						rate(i, j, k) = -out / h;
					}
				}
			}
		});
	}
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
	// explicit diffusion at `k` (m^2/s) over the field's interior (walls: its own value mirrored)
	void diffuse(Field &f, double k, double dt) {
		const double s = k * dt / (h * h);
		if (s <= 0.0) {
			return;
		}
		const Field old = f;
		rows(threads, 0, f.sz, [&](int k0, int k1) {
			for (int kk = k0; kk < k1; ++kk) {
				for (int j = 0; j < f.sy; ++j) {
					for (int i = 0; i < f.sx; ++i) {
						const double me = old(i, j, kk);
						double sum = 0.0;
						sum += (i > 0 ? old(i - 1, j, kk) : me) + (i + 1 < f.sx ? old(i + 1, j, kk) : me);
						sum += (j > 0 ? old(i, j - 1, kk) : me) + (j + 1 < f.sy ? old(i, j + 1, kk) : me);
						sum += (kk > 0 ? old(i, j, kk - 1) : me) + (kk + 1 < f.sz ? old(i, j, kk + 1) : me);
						f(i, j, kk) = me + s * (sum - 6.0 * me);
					}
				}
			}
		});
	}
	void walls() {
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				u(0, j, k) = u(nx, j, k) = 0.0;
			}
			for (int i = 0; i < nx; ++i) {
				v(i, 0, k) = v(i, ny, k) = 0.0;
			}
		}
		for (int j = 0; j < ny; ++j) {
			for (int i = 0; i < nx; ++i) {
				w(i, j, 0) = w(i, j, nz) = 0.0;
			}
		}
	}
	// the flow made free of divergence: L p = div, cosine modes across, a tridiagonal down (both ends walls)
	void project() {
		walls();
		const size_t n = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nz);
		std::vector<double> p(n), t(n);
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					p[c.at(i, j, k)] = (u(i + 1, j, k) - u(i, j, k) + v(i, j + 1, k) - v(i, j, k) + w(i, j, k + 1) - w(i, j, k)) * h;
				}
			}
		}
		// across x, then y: forward
		rows(threads, 0, nz, [&](int k0, int k1) {
			std::vector<double> line(static_cast<size_t>(std::max(nx, ny)));
			for (int k = k0; k < k1; ++k) {
				for (int j = 0; j < ny; ++j) {
					for (int m = 0; m < nx; ++m) {
						double s = 0.0;
						for (int i = 0; i < nx; ++i) {
							s += cx[static_cast<size_t>(m * nx + i)] * p[c.at(i, j, k)];
						}
						line[static_cast<size_t>(m)] = s;
					}
					for (int m = 0; m < nx; ++m) {
						t[c.at(m, j, k)] = line[static_cast<size_t>(m)];
					}
				}
				for (int i = 0; i < nx; ++i) {
					for (int m = 0; m < ny; ++m) {
						double s = 0.0;
						for (int j = 0; j < ny; ++j) {
							s += cy[static_cast<size_t>(m * ny + j)] * t[c.at(i, j, k)];
						}
						line[static_cast<size_t>(m)] = s;
					}
					for (int m = 0; m < ny; ++m) {
						p[c.at(i, m, k)] = line[static_cast<size_t>(m)];
					}
				}
			}
		});
		// each mode down: p[k+1] - 2 p[k] + p[k-1] + l p[k] = rhs, walls at both ends (Thomas)
		rows(threads, 0, ny, [&](int j0, int j1) {
			std::vector<double> cp(static_cast<size_t>(nz)), dp(static_cast<size_t>(nz));
			for (int j = j0; j < j1; ++j) {
				for (int i = 0; i < nx; ++i) {
					const double l = lx[static_cast<size_t>(i)] + ly[static_cast<size_t>(j)];
					if (i == 0 && j == 0) {
						// the mean: fixed at nought at the surface (the rest by the walls' ends)
						double prev = 0.0, sum = 0.0;
						for (int k = 0; k < nz; ++k) {
							// p[k+1] = p[k] + (sum of rhs to k): Neumann at the top
							sum += p[c.at(0, 0, k)];
							const double next = prev + sum;
							p[c.at(0, 0, k)] = prev;
							prev = next;
						}
						continue;
					}
					for (int k = 0; k < nz; ++k) {
						const double diag = -2.0 + l + (k == 0 ? 1.0 : 0.0) + (k == nz - 1 ? 1.0 : 0.0);
						const double lower = k > 0 ? 1.0 : 0.0, upper = k + 1 < nz ? 1.0 : 0.0;
						const double denom = diag - lower * (k > 0 ? cp[static_cast<size_t>(k - 1)] : 0.0);
						cp[static_cast<size_t>(k)] = upper / denom;
						dp[static_cast<size_t>(k)] = (p[c.at(i, j, k)] - lower * (k > 0 ? dp[static_cast<size_t>(k - 1)] : 0.0)) / denom;
					}
					for (int k = nz - 1; k >= 0; --k) {
						const double next = k + 1 < nz ? p[c.at(i, j, k + 1)] : 0.0;
						p[c.at(i, j, k)] = dp[static_cast<size_t>(k)] - cp[static_cast<size_t>(k)] * next;
					}
				}
			}
		});
		// back: y, then x (the inverse: (f0 + 2 sum f_m cos) / n)
		rows(threads, 0, nz, [&](int k0, int k1) {
			std::vector<double> line(static_cast<size_t>(std::max(nx, ny)));
			for (int k = k0; k < k1; ++k) {
				for (int i = 0; i < nx; ++i) {
					for (int j = 0; j < ny; ++j) {
						double s = p[c.at(i, 0, k)];
						for (int m = 1; m < ny; ++m) {
							s += 2.0 * cy[static_cast<size_t>(m * ny + j)] * p[c.at(i, m, k)];
						}
						line[static_cast<size_t>(j)] = s / ny;
					}
					for (int j = 0; j < ny; ++j) {
						t[c.at(i, j, k)] = line[static_cast<size_t>(j)];
					}
				}
				for (int j = 0; j < ny; ++j) {
					for (int i = 0; i < nx; ++i) {
						double s = t[c.at(0, j, k)];
						for (int m = 1; m < nx; ++m) {
							s += 2.0 * cx[static_cast<size_t>(m * nx + i)] * t[c.at(m, j, k)];
						}
						line[static_cast<size_t>(i)] = s / nx;
					}
					for (int i = 0; i < nx; ++i) {
						p[c.at(i, j, k)] = line[static_cast<size_t>(i)];
					}
				}
			}
		});
		// the flow less the gradient (p here is h^2 times the potential's, over h: the faces' differences by h alone)
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 1; i < nx; ++i) {
					u(i, j, k) -= (p[c.at(i, j, k)] - p[c.at(i - 1, j, k)]) / h;
				}
			}
			for (int j = 1; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					v(i, j, k) -= (p[c.at(i, j, k)] - p[c.at(i, j - 1, k)]) / h;
				}
			}
		}
		for (int k = 1; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					w(i, j, k) -= (p[c.at(i, j, k)] - p[c.at(i, j, k - 1)]) / h;
				}
			}
		}
		walls();
	}
	double fastest() const {
		double m = 0.0;
		for (const Field *f : { &u, &v, &w }) {
			for (double x : f->v) {
				m = std::max(m, std::fabs(x));
			}
		}
		return m;
	}
	double divergence() const {
		double m = 0.0;
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					m = std::max(m, std::fabs(u(i + 1, j, k) - u(i, j, k) + v(i, j + 1, k) - v(i, j, k) + w(i, j, k + 1) - w(i, j, k)) / h);
				}
			}
		}
		return m;
	}
	void step(double dt) {
		// everything carried by the flow as it was at the step's start
		fu = u;
		fv = v;
		fw = w;
		carry_conserved(c, dt);
		carry(u, dt);
		carry(v, dt);
		carry(w, dt);
		diffuse(c, d.diffusivity, dt);
		diffuse(u, d.viscosity, dt);
		diffuse(v, d.viscosity, dt);
		diffuse(w, d.viscosity, dt);
		// the drop's liquid's weight: down its faces, by the mean of the two centres'
		for (int k = 1; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					w(i, j, k) += dt * d.reduced_gravity * 0.5 * (c(i, j, k - 1) + c(i, j, k));
				}
			}
		}
		project();
	}
	double held() const {
		double s = 0.0;
		for (double x : c.v) {
			s += x;
		}
		return s * h * h * h;
	}
	std::vector<float> frame(int gx, int gz) const {
		std::vector<float> out(static_cast<size_t>(gx) * static_cast<size_t>(gz) * BANDS, 0.0f);
		// each band's column along y at each (i, k), then averaged into the frame's cells
		std::vector<std::array<double, BANDS>> col(static_cast<size_t>(nx) * static_cast<size_t>(nz));
		for (int k = 0; k < nz; ++k) {
			for (int i = 0; i < nx; ++i) {
				std::array<double, BANDS> s{};
				for (int j = 0; j < ny; ++j) {
					const std::array<double, BANDS> wt = weights(c(i, j, k));
					for (int b = 0; b < BANDS; ++b) {
						s[static_cast<size_t>(b)] += wt[static_cast<size_t>(b)] * h;
					}
				}
				col[static_cast<size_t>(k * nx + i)] = s;
			}
		}
		for (int z = 0; z < gz; ++z) {
			for (int x = 0; x < gx; ++x) {
				// the frame's cell's share of the solve's cells (box filter, area weighted)
				const double x0 = static_cast<double>(x) * nx / gx, x1 = static_cast<double>(x + 1) * nx / gx;
				const double z0 = static_cast<double>(z) * nz / gz, z1 = static_cast<double>(z + 1) * nz / gz;
				std::array<double, BANDS> s{};
				double area = 0.0;
				for (int k = static_cast<int>(z0); k < nz && k < z1; ++k) {
					const double fz = std::min<double>(k + 1, z1) - std::max<double>(k, z0);
					for (int i = static_cast<int>(x0); i < nx && i < x1; ++i) {
						const double a = fz * (std::min<double>(i + 1, x1) - std::max<double>(i, x0));
						for (int b = 0; b < BANDS; ++b) {
							s[static_cast<size_t>(b)] += a * col[static_cast<size_t>(k * nx + i)][static_cast<size_t>(b)];
						}
						area += a;
					}
				}
				for (int b = 0; b < BANDS; ++b) {
					out[static_cast<size_t>((z * gx + x) * BANDS + b)] = static_cast<float>(area > 0.0 ? s[static_cast<size_t>(b)] / area : 0.0);
				}
			}
		}
		return out;
	}
	// the drop just under the surface, a little uneven by its seed, moving down at its ring's speed
	void start() {
		const double a = d.radius_m / h, zc = 1.05 * a, xc = 0.5 * nx, yc = 0.5 * ny;
		std::array<double, 12> amp{}, phase{};
		uint64_t s = d.seed;
		const auto next = [&s]() { // (splitmix64: the same everywhere)
			s += 0x9E3779B97F4A7C15ull;
			uint64_t z = s;
			z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
			z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
			z ^= z >> 31;
			return static_cast<double>(z >> 11) / 9007199254740992.0;
		};
		for (size_t m = 0; m < amp.size() && d.seed != 0; ++m) {
			amp[m] = 0.03 * (2.0 * next() - 1.0);
			phase[m] = 2.0 * PI * next();
		}
		const double edge = 0.15 * a;
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					const double x = i + 0.5 - xc, y = j + 0.5 - yc, z = k + 0.5 - zc, r = std::sqrt(x * x + y * y + z * z);
					double rr = a;
					if (d.seed != 0 && r > 0.0) {
						const double phi = std::atan2(y, x), cth = z / r;
						for (size_t m = 0; m < 6; ++m) { // azimuthal waves 2..7, and the same again by the polar angle
							rr += a * amp[m] * pm::cos(static_cast<double>(m + 2) * phi + phase[m]);
							rr += a * amp[m + 6] * pm::cos(static_cast<double>(m + 1) * PI * cth + phase[m + 6]);
						}
					}
					c(i, j, k) = 0.5 * (1.0 - pm::tanh((r - rr) / edge));
					if (c(i, j, k) < 1e-6) {
						c(i, j, k) = 0.0;
					}
				}
			}
		}
		ring(zc);
		project();
	}
	// the flow of the ring a drop's landing makes: its vorticity a Gaussian core about a circle of 0.8 of its radius
	// (its core 0.35 of it) where it stands, its circulation what moves a thin ring at `ring_m_s` (Lamb's
	// U = Gamma / (4 pi R) (ln(8 R / sigma) - 1/4)); its Stokes stream function solved about its axis (E^2 psi = -r
	// omega, nought at the axis, the walls and far out), its flow u_r = -psi_z / r, u_z = psi_r / r set on every face
	void ring(double zc) {
		if (d.ring_m_s == 0.0) {
			return;
		}
		const double a = d.radius_m, R0 = 0.8 * a, sg = 0.35 * a;
		const double gamma = 4.0 * PI * R0 * d.ring_m_s / (pm::log(8.0 * R0 / sg) - 0.25);
		const int nr = static_cast<int>(0.75 * std::max(nx, ny)) + 2, nzz = nz + 1;
		const auto at2 = [nr](int i, int k) { return static_cast<size_t>(k * (nr + 1) + i); };
		std::vector<double> psi(static_cast<size_t>((nr + 1) * nzz), 0.0), rhs(psi.size(), 0.0);
		for (int k = 0; k < nzz; ++k) {
			for (int i = 0; i <= nr; ++i) {
				const double r = i * h, z = k * h, dr = r - R0, dz = z - zc * h;
				rhs[at2(i, k)] = -r * gamma / (PI * sg * sg) * pm::exp(-(dr * dr + dz * dz) / (sg * sg)) * h * h;
			}
		}
		for (int it = 0; it < 3000; ++it) { // (successive over-relaxation, red and black: the same order everywhere)
			for (int colour = 0; colour < 2; ++colour) {
				for (int k = 1; k + 1 < nzz; ++k) {
					for (int i = 1 + (k + colour) % 2; i < nr; i += 2) {
						const double r = i * h, up = 1.0 - h / (2.0 * r), dn = 1.0 + h / (2.0 * r);
						const double e = (up * psi[at2(i + 1, k)] + dn * psi[at2(i - 1, k)] + psi[at2(i, k + 1)] + psi[at2(i, k - 1)] - rhs[at2(i, k)]) / 4.0;
						psi[at2(i, k)] += 1.9 * (e - psi[at2(i, k)]);
					}
				}
			}
		}
		// (r, z) in metres: the flow there, bilinear in the stream function's differences
		const auto flow = [&](double r, double z, double &ur, double &uz) {
			const double x = std::clamp(r / h, 0.0, nr - 1.000001), y = std::clamp(z / h, 1.0, nzz - 2.000001);
			const int i = static_cast<int>(x), k = static_cast<int>(y);
			const double fx = x - i, fy = y - k;
			const auto d_r = [&](int ii, int kk) { return ii == 0 ? 2.0 * psi[at2(1, kk)] / (h * h) : (psi[at2(ii + 1, kk)] - psi[at2(ii - 1, kk)]) / (2.0 * h * ii * h); };
			const auto d_z = [&](int ii, int kk) { return ii == 0 ? 0.0 : -(psi[at2(ii, kk + 1)] - psi[at2(ii, kk - 1)]) / (2.0 * h * ii * h); };
			const auto mix = [&](const auto &f) { return (1 - fy) * ((1 - fx) * f(i, k) + fx * f(i + 1, k)) + fy * ((1 - fx) * f(i, k + 1) + fx * f(i + 1, k + 1)); };
			uz = mix(d_r);
			ur = mix(d_z);
		};
		const double xc = 0.5 * nx * h, yc = 0.5 * ny * h;
		for (int k = 0; k < nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i <= nx; ++i) {
					const double x = i * h - xc, y = (j + 0.5) * h - yc, r = std::sqrt(x * x + y * y);
					double ur, uz;
					flow(r, (k + 0.5) * h, ur, uz);
					u(i, j, k) = r > 0.0 ? ur * x / r : 0.0;
				}
			}
			for (int j = 0; j <= ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					const double x = (i + 0.5) * h - xc, y = j * h - yc, r = std::sqrt(x * x + y * y);
					double ur, uz;
					flow(r, (k + 0.5) * h, ur, uz);
					v(i, j, k) = r > 0.0 ? ur * y / r : 0.0;
				}
			}
		}
		for (int k = 0; k <= nz; ++k) {
			for (int j = 0; j < ny; ++j) {
				for (int i = 0; i < nx; ++i) {
					const double x = (i + 0.5) * h - xc, y = (j + 0.5) * h - yc;
					double ur, uz;
					flow(std::sqrt(x * x + y * y), k * h, ur, uz);
					w(i, j, k) = uz;
				}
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
	out.half_width_m = 0.5 * s.nx * s.h;
	out.height_m = s.nz * s.h;
	out.frame_s = o.frame_s;
	out.grid_x = o.grid_x;
	out.grid_z = o.grid_z;
	s.start();
	double t = 0.0;
	const double most_dt = std::min(0.15 * s.h * s.h / std::max(d.viscosity, d.diffusivity), 0.02);
	for (int kept = 0; kept * o.frame_s <= o.end_s + 1e-9; ++kept) {
		const double until = kept * o.frame_s;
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
