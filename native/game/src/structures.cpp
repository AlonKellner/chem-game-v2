// A substance's structure picture from its SMILES (Stage 1423, GAME_SPEC §13.26; lab/structures.hpp): the layout, the
// file it is kept in, and ST1.
#include "lab/structures.hpp"

#include "lab/structure_pictures_data.hpp"

#include "chem/math.hpp"
#include "chem/smiles.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

namespace lab::structures {

namespace {

constexpr double PI = 3.14159265358979323846;

struct P {
	double x = 0.0, y = 0.0;
};

P operator+(P a, P b) { return P{ a.x + b.x, a.y + b.y }; }
P operator-(P a, P b) { return P{ a.x - b.x, a.y - b.y }; }
P operator*(P a, double k) { return P{ a.x * k, a.y * k }; }
double length(P a) { return std::sqrt(a.x * a.x + a.y * a.y); }
double angle_of(P from, P to) { return chem::portable::atan2(to.y - from.y, to.x - from.x); }
P unit(double a) { return P{ chem::portable::cos(a), chem::portable::sin(a) }; }
P turned(P v, double a) {
	const double c = chem::portable::cos(a), s = chem::portable::sin(a);
	return P{ v.x * c - v.y * s, v.x * s + v.y * c };
}
// an angle in (-pi, pi]
double wrapped(double a) {
	while (a > PI) {
		a -= 2.0 * PI;
	}
	while (a <= -PI) {
		a += 2.0 * PI;
	}
	return a;
}

// one connected part of a SMILES (a '.' apart): its atoms (the molecule's indices) and its bonds
struct Part {
	std::vector<int> atoms;
	std::vector<int> bonds;
};

// the element-first labels' hydrogens: written before the symbol where the formula is so written (H2O, HCl, H2S)
bool hydrogen_first(const std::string &symbol) {
	return symbol == "O" || symbol == "S" || symbol == "Se" || symbol == "F" || symbol == "Cl" || symbol == "Br" || symbol == "I";
}

// a part laid out: positions by the molecule's atom index (y up), and its bonds' double-line sides
class Layout {
public:
	Layout(const chemdata::Molecule &m, const Part &part) : m_(m), part_(part) {
		const size_t n = m.atoms.size();
		adj_.assign(n, {});
		for (int b : part.bonds) {
			const chemdata::SmilesBond &bond = m.bonds[static_cast<size_t>(b)];
			adj_[static_cast<size_t>(bond.a)].push_back(bond.b);
			adj_[static_cast<size_t>(bond.b)].push_back(bond.a);
		}
		for (std::vector<int> &a : adj_) {
			std::sort(a.begin(), a.end());
		}
		pos_.assign(n, P{});
		placed_.assign(n, false);
		sigma_.assign(n, 1);
		system_of_.assign(n, -1);
	}

	void run() {
		rings();
		systems();
		place();
		untangle();
		orient();
	}

	P at(int a) const { return pos_[static_cast<size_t>(a)]; }
	// a double bond's side: toward its ring's centre where it is in a ring (+1 left of a->b, -1 right), else 0
	int side(int a, int b) const {
		for (const std::vector<int> &r : rings_) {
			for (size_t i = 0; i < r.size(); ++i) {
				const int u = r[i], v = r[(i + 1) % r.size()];
				if ((u == a && v == b) || (u == b && v == a)) {
					P c{};
					for (int w : r) {
						c = c + at(w);
					}
					c = c * (1.0 / static_cast<double>(r.size()));
					const P d = at(b) - at(a), e = c - at(a);
					return d.x * e.y - d.y * e.x > 0.0 ? 1 : -1;
				}
			}
		}
		return 0;
	}
	const std::vector<int> &neighbours(int a) const { return adj_[static_cast<size_t>(a)]; }

private:
	const chemdata::Molecule &m_;
	const Part &part_;
	std::vector<std::vector<int>> adj_;
	std::vector<std::vector<int>> rings_; // each in its cycle's order
	std::vector<std::vector<int>> system_rings_; // by ring system: its rings
	std::vector<int> system_of_; // by atom: its ring system, or -1
	std::vector<std::map<int, P>> local_; // by ring system: its atoms laid in its own frame
	std::vector<P> pos_;
	std::vector<bool> placed_;
	std::vector<int> sigma_; // by atom: the side a chain turns to after it (+1, -1), alternating: the zigzag

	int order(int a, int b) const {
		for (int k : part_.bonds) {
			const chemdata::SmilesBond &bond = m_.bonds[static_cast<size_t>(k)];
			if ((bond.a == a && bond.b == b) || (bond.a == b && bond.b == a)) {
				return bond.order;
			}
		}
		return 0;
	}

	// the shortest path from a to b not along the bond a-b, or none
	std::vector<int> path_around(int a, int b) const {
		std::map<int, int> from;
		std::vector<int> queue{ a };
		from[a] = a;
		for (size_t q = 0; q < queue.size(); ++q) {
			const int u = queue[q];
			for (int v : neighbours(u)) {
				if ((u == a && v == b) || from.count(v) != 0) {
					continue;
				}
				from[v] = u;
				if (v == b) {
					std::vector<int> out{ b };
					while (out.back() != a) {
						out.push_back(from[out.back()]);
					}
					std::reverse(out.begin(), out.end());
					return out;
				}
				queue.push_back(v);
			}
		}
		return {};
	}

	// the smallest ring through each bond that has one, each once
	void rings() {
		std::set<std::vector<int>> seen;
		for (int k : part_.bonds) {
			const chemdata::SmilesBond &bond = m_.bonds[static_cast<size_t>(k)];
			std::vector<int> ring = path_around(bond.a, bond.b);
			if (ring.empty()) {
				continue;
			}
			std::vector<int> key = ring;
			std::sort(key.begin(), key.end());
			if (seen.insert(key).second) {
				rings_.push_back(ring);
			}
		}
		std::stable_sort(rings_.begin(), rings_.end(), [](const auto &x, const auto &y) { return x.size() < y.size(); });
	}

	// rings that share an atom are one system, laid out in its own frame: its largest ring first, a regular polygon
	// pointed up; then, each time, the ring with the most atoms placed: on its shared edge outward, on its shared atom
	// (spiro) away from what is placed there
	void systems() {
		std::vector<int> ring_system(rings_.size(), -1);
		for (size_t r = 0; r < rings_.size(); ++r) {
			if (ring_system[r] >= 0) {
				continue;
			}
			const int s = static_cast<int>(system_rings_.size());
			system_rings_.push_back({});
			std::vector<size_t> queue{ r };
			ring_system[r] = s;
			for (size_t q = 0; q < queue.size(); ++q) {
				system_rings_.back().push_back(static_cast<int>(queue[q]));
				for (size_t o = 0; o < rings_.size(); ++o) {
					if (ring_system[o] < 0 && shares(rings_[queue[q]], rings_[o])) {
						ring_system[o] = s;
						queue.push_back(o);
					}
				}
			}
		}
		for (size_t s = 0; s < system_rings_.size(); ++s) {
			std::map<int, P> at;
			std::vector<int> &rs = system_rings_[s];
			std::stable_sort(rs.begin(), rs.end(), [&](int x, int y) { return rings_[static_cast<size_t>(x)].size() > rings_[static_cast<size_t>(y)].size(); });
			std::vector<bool> done(rs.size(), false);
			const auto polygon = [&](const std::vector<int> &ring, P centre, double first, double step) {
				const double radius = 0.5 / chem::portable::sin(PI / static_cast<double>(ring.size()));
				for (size_t k = 0; k < ring.size(); ++k) {
					if (at.count(ring[k]) == 0) {
						at[ring[k]] = centre + unit(first + step * static_cast<double>(k)) * radius;
					}
				}
			};
			{
				const std::vector<int> &ring = rings_[static_cast<size_t>(rs[0])];
				polygon(ring, P{}, PI / 2.0, 2.0 * PI / static_cast<double>(ring.size()));
				done[0] = true;
			}
			for (size_t round = 1; round < rs.size(); ++round) {
				size_t best = rs.size();
				int most = 0;
				for (size_t i = 0; i < rs.size(); ++i) {
					int n = 0;
					for (int a : rings_[static_cast<size_t>(rs[i])]) {
						n += at.count(a) != 0 ? 1 : 0;
					}
					if (!done[i] && n > most) {
						most = n;
						best = i;
					}
				}
				if (best == rs.size()) {
					break;
				}
				done[best] = true;
				std::vector<int> ring = rings_[static_cast<size_t>(rs[best])];
				const size_t n = ring.size();
				const double step = 2.0 * PI / static_cast<double>(n);
				size_t edge = n;
				for (size_t i = 0; i < n && edge == n; ++i) {
					if (at.count(ring[i]) != 0 && at.count(ring[(i + 1) % n]) != 0) {
						edge = i;
					}
				}
				P placed_centre{};
				for (const auto &[a, p] : at) {
					placed_centre = placed_centre + p;
				}
				placed_centre = placed_centre * (1.0 / static_cast<double>(at.size()));
				if (edge < n) { // fused: on the shared edge, outward from the placed ring that has it
					std::rotate(ring.begin(), ring.begin() + static_cast<long>(edge), ring.end());
					const P a = at[ring[0]], b = at[ring[1]];
					const P mid = (a + b) * 0.5;
					P from = placed_centre;
					for (size_t i = 0; i < rs.size(); ++i) {
						const std::vector<int> &other = rings_[static_cast<size_t>(rs[i])];
						if (done[i] && i != best && std::find(other.begin(), other.end(), ring[0]) != other.end() && std::find(other.begin(), other.end(), ring[1]) != other.end()) {
							P c{};
							for (int w : other) {
								c = c + at[w];
							}
							from = c * (1.0 / static_cast<double>(other.size()));
							break;
						}
					}
					P out = mid - from;
					if (length(out) < 1e-9) {
						out = turned(b - a, PI / 2.0);
					}
					out = out * (1.0 / length(out));
					const double apothem = 0.5 / chem::portable::tan(PI / static_cast<double>(n));
					const P centre = mid + out * apothem;
					const double first = angle_of(centre, a), turn = wrapped(angle_of(centre, b) - first) > 0.0 ? step : -step;
					polygon(ring, centre, first, turn);
				} else { // spiro (or bridged where no edge is shared): on its placed atom, away from the rest
					size_t i = 0;
					while (at.count(ring[i]) == 0) {
						++i;
					}
					std::rotate(ring.begin(), ring.begin() + static_cast<long>(i), ring.end());
					const P a = at[ring[0]];
					P away = a - placed_centre;
					if (length(away) < 1e-9) {
						away = P{ 1.0, 0.0 };
					}
					const double radius = 0.5 / chem::portable::sin(PI / static_cast<double>(n));
					const P centre = a + away * (radius / length(away));
					polygon(ring, centre, angle_of(centre, a), step);
				}
			}
			for (const auto &[a, p] : at) {
				system_of_[static_cast<size_t>(a)] = static_cast<int>(s);
			}
			local_.push_back(std::move(at));
		}
	}

	static bool shares(const std::vector<int> &x, const std::vector<int> &y) {
		for (int a : x) {
			if (std::find(y.begin(), y.end(), a) != y.end()) {
				return true;
			}
		}
		return false;
	}

	// a linear atom: its two bonds straight on (a triple bond, or two doubles)
	bool linear(int a) const {
		const std::vector<int> &n = neighbours(a);
		if (n.size() != 2) {
			return false;
		}
		const int x = order(a, n[0]), y = order(a, n[1]);
		return x == 3 || y == 3 || (x == 2 && y == 2);
	}

	// the most atoms on a path from v away from u (u's side cut off)
	int depth(int v, int u) const {
		std::set<int> seen{ u, v };
		std::vector<int> layer{ v };
		int d = 0;
		while (!layer.empty()) {
			std::vector<int> next;
			for (int a : layer) {
				for (int w : neighbours(a)) {
					if (seen.insert(w).second) {
						next.push_back(w);
					}
				}
			}
			++d;
			layer = std::move(next);
		}
		return d;
	}

	// the end of the longest path from a (the lowest index among the farthest)
	int farthest(int a) const {
		std::map<int, int> d{ { a, 0 } };
		std::vector<int> queue{ a };
		int best = a;
		for (size_t q = 0; q < queue.size(); ++q) {
			const int u = queue[q];
			if (d[u] > d[best] || (d[u] == d[best] && u < best)) {
				best = u;
			}
			for (int v : neighbours(u)) {
				if (d.count(v) == 0) {
					d[v] = d[u] + 1;
					queue.push_back(v);
				}
			}
		}
		return best;
	}

	void put_system(int s, int v, P where, double toward) {
		const std::map<int, P> &local = local_[static_cast<size_t>(s)];
		P inside{};
		int n = 0;
		for (int w : neighbours(v)) {
			if (system_of_[static_cast<size_t>(w)] == s) {
				inside = inside + local.at(w);
				++n;
			}
		}
		const P lv = local.at(v);
		P out = n > 0 ? lv - inside * (1.0 / n) : P{ 1.0, 0.0 };
		if (length(out) < 1e-9) {
			out = P{ 1.0, 0.0 };
		}
		const double r = toward - chem::portable::atan2(out.y, out.x);
		for (const auto &[w, p] : local) {
			pos_[static_cast<size_t>(w)] = where + turned(p - lv, r);
			placed_[static_cast<size_t>(w)] = true;
		}
	}

	void place() {
		if (part_.atoms.empty()) {
			return;
		}
		std::vector<int> queue;
		if (!local_.empty()) { // the largest ring system first, as laid
			size_t big = 0;
			for (size_t s = 1; s < local_.size(); ++s) {
				if (local_[s].size() > local_[big].size()) {
					big = s;
				}
			}
			for (const auto &[w, p] : local_[big]) {
				pos_[static_cast<size_t>(w)] = p;
				placed_[static_cast<size_t>(w)] = true;
				queue.push_back(w);
			}
		} else { // a chain: from an end of its longest path, or from its first atom of four bonds or more (a cross, SO4)
			int start = farthest(farthest(part_.atoms[0]));
			for (int a : part_.atoms) {
				if (neighbours(a).size() >= 4 && neighbours(a).size() > neighbours(start).size()) {
					start = a;
				}
			}
			placed_[static_cast<size_t>(start)] = true;
			queue.push_back(start);
		}
		for (size_t q = 0; q < queue.size(); ++q) {
			const int u = queue[q];
			std::vector<int> fresh, held;
			for (int v : neighbours(u)) {
				(placed_[static_cast<size_t>(v)] ? held : fresh).push_back(v);
			}
			if (fresh.empty()) {
				continue;
			}
			std::vector<std::pair<int, int>> by_depth;
			for (int v : fresh) {
				by_depth.emplace_back(-depth(v, u), v);
			}
			std::sort(by_depth.begin(), by_depth.end());
			const size_t k = fresh.size();
			std::vector<double> angles;
			const int sg = sigma_[static_cast<size_t>(u)];
			if (held.empty()) { // the first atom
				const double base = k >= 4 ? 0.0 : -PI / 6.0;
				for (size_t i = 0; i < k; ++i) {
					angles.push_back(base + 2.0 * PI * static_cast<double>(i) / static_cast<double>(k));
				}
			} else if (held.size() == 1) {
				const double in = angle_of(at(held[0]), at(u));
				if (linear(u) && k == 1) {
					angles.push_back(in);
				} else if (k == 1) {
					angles.push_back(in + sg * PI / 3.0);
				} else if (k == 2) {
					angles = { in + sg * PI / 3.0, in - sg * PI / 3.0 };
				} else if (k == 3) {
					angles = { in + sg * PI / 2.0, in, in - sg * PI / 2.0 };
				} else {
					for (size_t i = 0; i < k; ++i) {
						angles.push_back(in - PI + 2.0 * PI * static_cast<double>(i + 1) / static_cast<double>(k + 1));
					}
				}
			} else { // spread in the widest gap the placed bonds leave
				std::vector<double> around;
				for (int v : held) {
					around.push_back(wrapped(angle_of(at(u), at(v))));
				}
				std::sort(around.begin(), around.end());
				double gap = -1.0, from = 0.0;
				for (size_t i = 0; i < around.size(); ++i) {
					const double next = i + 1 < around.size() ? around[i + 1] : around[0] + 2.0 * PI;
					if (next - around[i] > gap + 1e-9) {
						gap = next - around[i];
						from = around[i];
					}
				}
				for (size_t i = 0; i < k; ++i) {
					angles.push_back(from + gap * static_cast<double>(i + 1) / static_cast<double>(k + 1));
				}
			}
			for (size_t i = 0; i < k; ++i) {
				const int v = by_depth[i].second;
				const P where = at(u) + unit(angles[i]);
				sigma_[static_cast<size_t>(v)] = -sg;
				const int s = system_of_[static_cast<size_t>(v)];
				if (s >= 0) {
					put_system(s, v, where, angles[i] + PI);
					for (const auto &[w, p] : local_[static_cast<size_t>(s)]) {
						if (w == v) {
							queue.push_back(w);
						}
					}
					for (const auto &[w, p] : local_[static_cast<size_t>(s)]) {
						if (w != v) {
							queue.push_back(w);
						}
					}
				} else {
					pos_[static_cast<size_t>(v)] = where;
					placed_[static_cast<size_t>(v)] = true;
					queue.push_back(v);
				}
			}
		}
	}

	double crowding() const {
		double out = 0.0;
		for (size_t i = 0; i < part_.atoms.size(); ++i) {
			for (size_t j = i + 1; j < part_.atoms.size(); ++j) {
				const double d = length(at(part_.atoms[i]) - at(part_.atoms[j]));
				if (d < 0.95) {
					out += (0.95 - d) * (0.95 - d);
				}
			}
		}
		return out;
	}

	// the atoms on v's side of the bond u-v (a bond in no ring: cut, the part falls in two)
	std::vector<int> side_of(int u, int v) const {
		std::set<int> seen{ u, v };
		std::vector<int> out{ v };
		for (size_t q = 0; q < out.size(); ++q) {
			for (int w : neighbours(out[q])) {
				if (seen.insert(w).second) {
					out.push_back(w);
				}
			}
		}
		return out;
	}

	// a crowded pair: the smaller side of a chain bond mirrored over its line, the flip that eases it most, while any does
	void untangle() {
		double now = crowding();
		for (int round = 0; round < 24 && now > 1e-9; ++round) {
			double best = now;
			std::vector<std::pair<int, P>> keep;
			for (int k : part_.bonds) {
				const chemdata::SmilesBond &bond = m_.bonds[static_cast<size_t>(k)];
				if (!path_around(bond.a, bond.b).empty()) {
					continue; // (in a ring)
				}
				for (const auto &[u, v] : { std::pair{ bond.a, bond.b }, std::pair{ bond.b, bond.a } }) {
					const std::vector<int> side = side_of(u, v);
					if (side.size() * 2 > part_.atoms.size() || side.size() < 2) {
						continue;
					}
					std::vector<std::pair<int, P>> was;
					const P a = at(u), d = at(v) - a;
					const double dd = d.x * d.x + d.y * d.y;
					for (int w : side) {
						was.emplace_back(w, at(w));
						const P r = at(w) - a;
						const double t = (r.x * d.x + r.y * d.y) / dd;
						const P foot = a + d * t;
						pos_[static_cast<size_t>(w)] = foot * 2.0 - at(w);
					}
					const double c = crowding();
					if (c < best - 1e-9) {
						best = c;
						keep.clear();
						for (int w : side) {
							keep.emplace_back(w, at(w));
						}
					}
					for (const auto &[w, p] : was) {
						pos_[static_cast<size_t>(w)] = p;
					}
				}
			}
			if (keep.empty()) {
				break;
			}
			for (const auto &[w, p] : keep) {
				pos_[static_cast<size_t>(w)] = p;
			}
			now = best;
		}
	}

	// turned so its widest axis lies across, to the nearest 30 degrees (a hexagon stays upright)
	void orient() {
		if (part_.atoms.size() < 2) {
			return;
		}
		P c{};
		for (int a : part_.atoms) {
			c = c + at(a);
		}
		c = c * (1.0 / static_cast<double>(part_.atoms.size()));
		double sxx = 0.0, syy = 0.0, sxy = 0.0;
		for (int a : part_.atoms) {
			const P d = at(a) - c;
			sxx += d.x * d.x;
			syy += d.y * d.y;
			sxy += d.x * d.y;
		}
		if (std::fabs(sxx - syy) + 2.0 * std::fabs(sxy) < 0.1 * (sxx + syy)) {
			return; // (round, a cross or a ring: no axis to turn to)
		}
		const double axis = 0.5 * chem::portable::atan2(2.0 * sxy, sxx - syy);
		const double snapped = std::floor(axis / (PI / 6.0) + 0.5) * (PI / 6.0);
		if (std::fabs(snapped) < 1e-9) {
			return;
		}
		for (int a : part_.atoms) {
			pos_[static_cast<size_t>(a)] = c + turned(at(a) - c, -snapped);
		}
	}
};

// a label's extent about its atom, in bond lengths: left, right, up, down (y up)
struct Extent {
	double l = 0.0, r = 0.0, u = 0.0, d = 0.0;
};
constexpr double CHAR_W = 0.36, HALF_H = 0.3; // a label's letter's width and half its height at the card's size, in bond lengths

std::string digits(int n) {
	return n > 1 ? std::to_string(n) : std::string();
}

Extent extent_of(const Atom &a) {
	if (!a.shown) {
		return Extent{ 0.05, 0.05, 0.05, 0.05 };
	}
	const double half = 0.5 * CHAR_W * static_cast<double>(a.symbol.size());
	Extent e{ half, half, HALF_H, HALF_H };
	const double h = a.hydrogens > 0 ? CHAR_W * (1.0 + 0.7 * static_cast<double>(digits(a.hydrogens).size())) : 0.0;
	(a.h_side == Side::Left ? e.l : e.r) += h;
	if (a.charge != 0) {
		const int n = a.charge < 0 ? -a.charge : a.charge;
		e.r += 0.7 * CHAR_W * static_cast<double>(1 + digits(n).size());
		e.u = std::max(e.u, HALF_H + 0.2);
	}
	return e;
}

double thousandth(double v) {
	const double r = std::floor(v * 1000.0 + 0.5) / 1000.0;
	return r == 0.0 ? 0.0 : r;
}

// one part's picture (y up, unshifted): its atoms and bonds, by its own indices
struct Drawn {
	std::vector<Atom> atoms;
	std::vector<Bond> bonds;
	Extent box; // about the origin: its extent
	int charge = 0;
};

Drawn draw_part(const chemdata::Molecule &m, const Part &part) {
	Layout l(m, part);
	l.run();
	Drawn out;
	std::map<int, int> index;
	for (int a : part.atoms) {
		index[a] = static_cast<int>(out.atoms.size());
		const chemdata::SmilesAtom &s = m.atoms[static_cast<size_t>(a)];
		Atom atom;
		atom.symbol = s.symbol;
		atom.charge = s.charge;
		atom.hydrogens = s.hydrogens;
		const std::vector<int> &n = l.neighbours(a);
		bool linear = false;
		if (n.size() == 2) {
			int orders = 0, triple = 0;
			for (int b : part.bonds) {
				const chemdata::SmilesBond &bond = m.bonds[static_cast<size_t>(b)];
				if (bond.a == a || bond.b == a) {
					orders += bond.order;
					triple += bond.order == 3 ? 1 : 0;
				}
			}
			linear = triple > 0 || orders == 4;
		}
		// (a skeleton is a carbon chain's: a carbon alone in its part is written, CH3OH, CO3 2-)
		int carbons = 0;
		for (int b : part.atoms) {
			carbons += m.atoms[static_cast<size_t>(b)].symbol == "C" ? 1 : 0;
		}
		atom.shown = s.symbol != "C" || n.empty() || s.charge != 0 || s.isotope != 0 || linear || carbons == 1;
		const P p = l.at(a);
		atom.x = p.x;
		atom.y = p.y;
		if (n.empty()) { // (H2O, HCl, H2S as written; OH-, NH4+, NH3 the element first)
			atom.h_side = hydrogen_first(s.symbol) && s.charge == 0 ? Side::Left : Side::Right;
		} else { // on the side away from its bonds, across (OH and HO, never stacked)
			P sum{};
			for (int b : n) {
				const P d = l.at(b) - p;
				sum = sum + d * (1.0 / length(d));
			}
			atom.h_side = sum.x > 0.1 ? Side::Left : Side::Right;
		}
		out.charge += s.charge;
		out.atoms.push_back(atom);
	}
	for (int b : part.bonds) {
		const chemdata::SmilesBond &bond = m.bonds[static_cast<size_t>(b)];
		Bond d;
		d.a = index[bond.a];
		d.b = index[bond.b];
		d.order = bond.order == 0 ? 1 : bond.order; // (an aromatic bond as written: PubChem's are Kekulé)
		d.side = d.order == 2 ? l.side(bond.a, bond.b) : 0;
		out.bonds.push_back(d);
	}
	bool first = true;
	for (const Atom &a : out.atoms) {
		const Extent e = extent_of(a);
		const double l0 = a.x - e.l, r0 = a.x + e.r, d0 = a.y - e.d, u0 = a.y + e.u;
		if (first) {
			out.box = Extent{ l0, r0, u0, d0 };
			first = false;
		} else {
			out.box.l = std::min(out.box.l, l0);
			out.box.r = std::max(out.box.r, r0);
			out.box.u = std::max(out.box.u, u0);
			out.box.d = std::min(out.box.d, d0);
		}
	}
	return out;
}

chemdata::Molecule sub_molecule(const chemdata::Molecule &m, const Part &part) {
	chemdata::Molecule out;
	std::map<int, int> index;
	for (int a : part.atoms) {
		index[a] = static_cast<int>(out.atoms.size());
		out.atoms.push_back(m.atoms[static_cast<size_t>(a)]);
	}
	for (int b : part.bonds) {
		chemdata::SmilesBond bond = m.bonds[static_cast<size_t>(b)];
		bond.a = index[bond.a];
		bond.b = index[bond.b];
		out.bonds.push_back(bond);
	}
	return out;
}

constexpr double GAP = 0.7; // between parts, in bond lengths
constexpr double BRACKET_W = 0.25, BRACKET_PAD = 0.12, CHARGE_W = 0.24; // a bracket's room; over and under its ion; a charge's character
constexpr double MARGIN = 0.1;

} // namespace

bool layout(std::string_view smiles, Picture &out, std::string &why) {
	out = Picture{};
	out.smiles = std::string(smiles);
	chemdata::Molecule m;
	if (!chemdata::parse_smiles(smiles, m, why)) {
		return false;
	}
	// its parts: what its bonds join
	std::vector<int> part_of(m.atoms.size(), -1);
	std::vector<Part> parts;
	for (size_t a = 0; a < m.atoms.size(); ++a) {
		if (part_of[a] >= 0) {
			continue;
		}
		const int p = static_cast<int>(parts.size());
		parts.push_back(Part{});
		std::vector<int> queue{ static_cast<int>(a) };
		part_of[a] = p;
		for (size_t q = 0; q < queue.size(); ++q) {
			for (const chemdata::SmilesBond &b : m.bonds) {
				for (const auto &[x, y] : { std::pair{ b.a, b.b }, std::pair{ b.b, b.a } }) {
					if (x == queue[q] && part_of[static_cast<size_t>(y)] < 0) {
						part_of[static_cast<size_t>(y)] = p;
						queue.push_back(y);
					}
				}
			}
		}
		std::sort(queue.begin(), queue.end());
		parts.back().atoms = queue;
	}
	for (size_t b = 0; b < m.bonds.size(); ++b) {
		parts[static_cast<size_t>(part_of[static_cast<size_t>(m.bonds[b].a)])].bonds.push_back(static_cast<int>(b));
	}
	// like parts once, with their count; cations, then anions, then the rest, each as first written
	struct Group {
		size_t part = 0;
		int n = 0;
		chemdata::Molecule molecule;
		int charge = 0;
	};
	std::vector<Group> groups;
	for (size_t p = 0; p < parts.size(); ++p) {
		chemdata::Molecule sub = sub_molecule(m, parts[p]);
		bool joined = false;
		for (Group &g : groups) {
			if (!joined && chemdata::same_constitution(g.molecule, sub)) {
				++g.n;
				joined = true;
			}
		}
		if (!joined) {
			int charge = 0;
			for (const chemdata::SmilesAtom &a : sub.atoms) {
				charge += a.charge;
			}
			groups.push_back(Group{ p, 1, std::move(sub), charge });
		}
	}
	const auto rank = [](int charge) { return charge > 0 ? 0 : charge < 0 ? 1 : 2; };
	std::stable_sort(groups.begin(), groups.end(), [&](const Group &x, const Group &y) { return rank(x.charge) < rank(y.charge); });
	// laid side by side, centred on one line (y up while laid)
	double x = 0.0, top = 0.0, bottom = 0.0;
	std::vector<std::pair<Drawn, double>> laid; // each part and its shift across
	std::vector<std::pair<size_t, Bracket>> brackets; // (laid while y is up) each by the part it holds
	for (const Group &g : groups) {
		Drawn d = draw_part(m, parts[g.part]);
		const double mid = 0.5 * (d.box.u + d.box.d);
		// (Screen's review) a counted polyatomic ion in brackets, its charge outside them: "3 [SO4]2-"
		const bool bracketed = g.n > 1 && g.charge != 0 && parts[g.part].atoms.size() > 1;
		if (g.n > 1) {
			const double w = CHAR_W * static_cast<double>(std::to_string(g.n).size());
			out.counts.push_back(Count{ g.n, x + 0.5 * w, -0.0 });
			x += w + (bracketed ? 0.15 : parts[g.part].atoms.size() > 1 ? 0.35 : 0.15); // (a count before a molecule stands clear of its first label)
		}
		Bracket b;
		if (bracketed) {
			b.x0 = x;
			x += BRACKET_W;
			b.y1 = d.box.d - mid - BRACKET_PAD;
			b.y0 = d.box.u - mid + BRACKET_PAD;
			b.charge = g.charge;
		}
		const double shift = x - d.box.l;
		for (Atom &a : d.atoms) {
			a.y -= mid;
			a.times = g.n;
		}
		top = std::max(top, d.box.u - mid + (bracketed ? BRACKET_PAD : 0.0));
		bottom = std::min(bottom, d.box.d - mid - (bracketed ? BRACKET_PAD : 0.0));
		x += d.box.r - d.box.l;
		if (bracketed) {
			x += BRACKET_W;
			b.x1 = x;
			const std::string said = (std::abs(g.charge) > 1 ? std::to_string(std::abs(g.charge)) : std::string()) + "+";
			x += CHARGE_W * static_cast<double>(said.size()); // (its charge, small, after the closing bracket)
			brackets.emplace_back(laid.size(), b);
		}
		x += GAP;
		laid.emplace_back(std::move(d), shift);
	}
	x -= GAP;
	std::vector<int> bases;
	for (auto &[d, shift] : laid) {
		const int base = static_cast<int>(out.atoms.size());
		bases.push_back(base);
		for (Atom a : d.atoms) {
			a.x = thousandth(a.x + shift + MARGIN);
			a.y = thousandth(top - a.y + MARGIN); // (y down from the top)
			out.atoms.push_back(a);
		}
		for (Bond b : d.bonds) {
			b.a += base;
			b.b += base;
			// (y flipped: a side left of a->b is now right of it)
			b.side = -b.side;
			out.bonds.push_back(b);
		}
	}
	for (Count &c : out.counts) {
		c.x = thousandth(c.x + MARGIN);
		c.y = thousandth(top + MARGIN);
	}
	for (auto &[at, b] : brackets) {
		b.first = bases[at];
		b.last = bases[at] + static_cast<int>(laid[at].first.atoms.size()) - 1;
		b.x0 = thousandth(b.x0 + MARGIN);
		b.x1 = thousandth(b.x1 + MARGIN);
		const double up = b.y0, down = b.y1;
		b.y0 = thousandth(top - up + MARGIN);
		b.y1 = thousandth(top - down + MARGIN);
		out.brackets.push_back(b);
	}
	out.w = thousandth(x + 2.0 * MARGIN);
	out.h = thousandth(top - bottom + 2.0 * MARGIN);
	return true;
}

std::string check_ST1(const Picture &picture, const chem::SpeciesTable &table) {
	char buf[256];
	for (const std::string &id : picture.species) {
		const chem::SpeciesId s = table.find(id);
		if (s.index < 0) {
			return "ST1: " + id + " is no species of the table";
		}
		const chem::SpeciesDef &def = table.species(s);
		std::vector<int64_t> atoms(static_cast<size_t>(table.element_count()), 0);
		int64_t charge = 0;
		const auto add = [&](std::string_view symbol, int64_t n) {
			for (int e = 0; e < table.element_count(); ++e) {
				if (table.element(e).symbol == symbol) {
					atoms[static_cast<size_t>(e)] += n;
					return true;
				}
			}
			return false;
		};
		for (const Atom &a : picture.atoms) {
			if (!add(a.symbol, a.times) || (a.hydrogens > 0 && !add("H", static_cast<int64_t>(a.hydrogens) * a.times))) {
				return "ST1: " + id + "'s picture has an element the table does not (" + a.symbol + ")";
			}
			charge += static_cast<int64_t>(a.charge) * a.times;
		}
		for (int e = 0; e < table.element_count(); ++e) {
			if (atoms[static_cast<size_t>(e)] != def.atoms[static_cast<size_t>(e)]) {
				std::snprintf(buf, sizeof buf, "ST1: %s's picture has %lld %s, its formula %lld", id.c_str(), static_cast<long long>(atoms[static_cast<size_t>(e)]),
						std::string(table.element(e).symbol).c_str(), static_cast<long long>(def.atoms[static_cast<size_t>(e)]));
				return buf;
			}
		}
		if (charge != def.charge) {
			std::snprintf(buf, sizeof buf, "ST1: %s's picture's charges sum to %lld, its charge is %d", id.c_str(), static_cast<long long>(charge), def.charge);
			return buf;
		}
	}
	const int n = static_cast<int>(picture.atoms.size());
	for (const Bond &b : picture.bonds) {
		if (b.a < 0 || b.b < 0 || b.a >= n || b.b >= n || b.a == b.b) {
			return "ST1: a bond of " + picture.smiles + " joins no two of its atoms";
		}
	}
	for (const Bracket &b : picture.brackets) { // (a bracket round its ion: its atoms inside, its charge theirs)
		if (b.first < 0 || b.last < b.first || b.last >= n) {
			return "ST1: a bracket of " + picture.smiles + " holds none of its atoms";
		}
		int held = 0;
		for (int i = b.first; i <= b.last; ++i) {
			const Atom &a = picture.atoms[static_cast<size_t>(i)];
			held += a.charge;
			if (a.x < b.x0 || a.x > b.x1 || a.y < b.y0 || a.y > b.y1) {
				return "ST1: an atom of " + picture.smiles + " lies outside its bracket";
			}
		}
		if (held != b.charge) {
			std::snprintf(buf, sizeof buf, "ST1: %s's bracket says %d, its atoms' charges %d", picture.smiles.c_str(), b.charge, held);
			return buf;
		}
	}
	for (int i = 0; i < n; ++i) {
		for (int j = i + 1; j < n; ++j) {
			const double dx = picture.atoms[static_cast<size_t>(i)].x - picture.atoms[static_cast<size_t>(j)].x, dy = picture.atoms[static_cast<size_t>(i)].y - picture.atoms[static_cast<size_t>(j)].y;
			if (dx * dx + dy * dy < MIN_APART * MIN_APART) {
				std::snprintf(buf, sizeof buf, "ST1: %s's atoms %d and %d lie %.3f bond lengths apart", picture.smiles.c_str(), i, j, std::sqrt(dx * dx + dy * dy));
				return buf;
			}
		}
	}
	return "";
}

bool make_pictures(std::string_view species_json, std::string_view structures_json, const chem::SpeciesTable &table,
		std::vector<Picture> &out, std::string &why) {
	out.clear();
	const nlohmann::json species = nlohmann::json::parse(species_json, nullptr, false);
	const nlohmann::json structures = nlohmann::json::parse(structures_json, nullptr, false);
	if (species.is_discarded() || structures.is_discarded() || !species.contains("species") || !structures.contains("structures")) {
		why = "species.json or structures.json does not parse";
		return false;
	}
	std::vector<std::pair<std::string, std::vector<std::string>>> rows; // (smiles, species), species.json's first
	std::vector<std::string> sources;
	for (const nlohmann::json &s : species.at("species")) {
		if (!s.contains("smiles")) {
			continue;
		}
		const std::string smiles = s.at("smiles").get<std::string>(), id = s.at("id").get<std::string>();
		auto row = std::find_if(rows.begin(), rows.end(), [&](const auto &r) { return r.first == smiles; });
		if (row == rows.end()) {
			rows.emplace_back(smiles, std::vector<std::string>{ id });
			sources.push_back("species");
		} else {
			row->second.push_back(id);
		}
	}
	for (const nlohmann::json &r : structures.at("structures")) {
		rows.emplace_back(r.at("smiles").get<std::string>(), r.at("species").get<std::vector<std::string>>());
		sources.push_back("pubchem");
	}
	std::set<std::string> drawn;
	for (size_t i = 0; i < rows.size(); ++i) {
		Picture p;
		if (!layout(rows[i].first, p, why)) {
			why = rows[i].first + ": " + why;
			return false;
		}
		p.species = rows[i].second;
		p.source = sources[i];
		for (const std::string &id : p.species) {
			if (!drawn.insert(id).second) {
				why = id + " is drawn twice (species.json's smiles and structures.json's)";
				return false;
			}
		}
		if (const std::string st1 = check_ST1(p, table); !st1.empty()) {
			why = st1;
			return false;
		}
		out.push_back(std::move(p));
	}
	return true;
}

namespace {

std::string number(double v) {
	char buf[32];
	std::snprintf(buf, sizeof buf, "%.3f", thousandth(v));
	std::string s = buf;
	while (s.size() > 1 && s.back() == '0') {
		s.pop_back();
	}
	if (s.back() == '.') {
		s.pop_back();
	}
	return s == "-0" ? "0" : s;
}

const char *side_name(Side s) {
	return s == Side::Left ? "l" : "r";
}

} // namespace

std::string pictures_json(const std::vector<Picture> &pictures) {
	std::string out = "{\n\t\"format\": \"chem-structure-pictures/1\",\n\t\"note\": \"(Stage 1423, GAME_SPEC section 13.26; lab/structures.hpp) each substance's "
					  "structure picture, laid out at build from its SMILES (data/species.json's smiles, else data/structures.json's PubChem one) by "
					  "chem_tool structures --write, never by hand; the ctest structures_drift holds it to a fresh making, ST1 to its species. "
					  "In bond lengths from the top left, y down. atoms: [symbol, x, y, charge, hydrogens, shown, the side its hydrogens are "
					  "written (r right, l left), its part's count]; bonds: [atom, atom, order, a double's second line (0 centred, 1 left of the "
					  "first to the second, -1 right)]; counts: [n, x, y] before a part drawn once for several; brackets: [first atom, last atom, "
					  "left, top, right, bottom, charge] round a counted polyatomic ion, its charge written outside them, not on its atoms.\",\n\t\"pictures\": [\n";
	for (size_t i = 0; i < pictures.size(); ++i) {
		const Picture &p = pictures[i];
		nlohmann::json ids = p.species;
		out += "\t\t{\"species\": " + ids.dump() + ", \"source\": \"" + p.source + "\", \"smiles\": " + nlohmann::json(p.smiles).dump() + ", \"w\": " + number(p.w) +
				", \"h\": " + number(p.h) + ",\n\t\t\t\"atoms\": [";
		for (size_t a = 0; a < p.atoms.size(); ++a) {
			const Atom &t = p.atoms[a];
			out += (a > 0 ? ", " : "") + std::string("[\"") + t.symbol + "\", " + number(t.x) + ", " + number(t.y) + ", " + std::to_string(t.charge) + ", " +
					std::to_string(t.hydrogens) + ", " + (t.shown ? "1" : "0") + ", \"" + side_name(t.h_side) + "\", " + std::to_string(t.times) + "]";
		}
		out += "],\n\t\t\t\"bonds\": [";
		for (size_t b = 0; b < p.bonds.size(); ++b) {
			const Bond &d = p.bonds[b];
			out += (b > 0 ? ", " : "") + std::string("[") + std::to_string(d.a) + ", " + std::to_string(d.b) + ", " + std::to_string(d.order) + ", " +
					std::to_string(d.side) + "]";
		}
		out += "],\n\t\t\t\"counts\": [";
		for (size_t c = 0; c < p.counts.size(); ++c) {
			const Count &k = p.counts[c];
			out += (c > 0 ? ", " : "") + std::string("[") + std::to_string(k.n) + ", " + number(k.x) + ", " + number(k.y) + "]";
		}
		out += "],\n\t\t\t\"brackets\": [";
		for (size_t c = 0; c < p.brackets.size(); ++c) {
			const Bracket &k = p.brackets[c];
			out += (c > 0 ? ", " : "") + std::string("[") + std::to_string(k.first) + ", " + std::to_string(k.last) + ", " + number(k.x0) + ", " + number(k.y0) + ", " +
					number(k.x1) + ", " + number(k.y1) + ", " + std::to_string(k.charge) + "]";
		}
		out += std::string("]}") + (i + 1 < pictures.size() ? "," : "") + "\n";
	}
	out += "\t]\n}\n";
	return out;
}

bool parse_pictures(std::string_view text, std::vector<Picture> &out, std::string &why) {
	out.clear();
	const nlohmann::json file = nlohmann::json::parse(text, nullptr, false);
	if (file.is_discarded() || !file.contains("pictures")) {
		why = "the pictures do not parse";
		return false;
	}
	try {
		for (const nlohmann::json &j : file.at("pictures")) {
			Picture p;
			p.species = j.at("species").get<std::vector<std::string>>();
			p.source = j.at("source").get<std::string>();
			p.smiles = j.at("smiles").get<std::string>();
			p.w = j.at("w").get<double>();
			p.h = j.at("h").get<double>();
			for (const nlohmann::json &a : j.at("atoms")) {
				Atom t;
				t.symbol = a.at(0).get<std::string>();
				t.x = a.at(1).get<double>();
				t.y = a.at(2).get<double>();
				t.charge = a.at(3).get<int>();
				t.hydrogens = a.at(4).get<int>();
				t.shown = a.at(5).get<int>() != 0;
				const std::string side = a.at(6).get<std::string>();
				t.h_side = side == "l" ? Side::Left : Side::Right;
				t.times = a.at(7).get<int>();
				p.atoms.push_back(t);
			}
			for (const nlohmann::json &b : j.at("bonds")) {
				p.bonds.push_back(Bond{ b.at(0).get<int>(), b.at(1).get<int>(), b.at(2).get<int>(), b.at(3).get<int>() });
			}
			for (const nlohmann::json &c : j.at("counts")) {
				p.counts.push_back(Count{ c.at(0).get<int>(), c.at(1).get<double>(), c.at(2).get<double>() });
			}
			for (const nlohmann::json &c : j.value("brackets", nlohmann::json::array())) {
				p.brackets.push_back(Bracket{ c.at(0).get<int>(), c.at(1).get<int>(), c.at(2).get<double>(), c.at(3).get<double>(), c.at(4).get<double>(), c.at(5).get<double>(),
						c.at(6).get<int>() });
			}
			out.push_back(std::move(p));
		}
	} catch (const nlohmann::json::exception &e) {
		why = e.what();
		return false;
	}
	return true;
}

float bond_px(const Picture &picture, float w, float h) {
	if (!(picture.w > 0.0) || !(picture.h > 0.0)) {
		return MAX_BOND_PX;
	}
	return std::min({ MAX_BOND_PX, (w - 2.0f * BOX_MARGIN_PX) / static_cast<float>(picture.w), (h - 2.0f * BOX_MARGIN_PX) / static_cast<float>(picture.h) });
}

const std::vector<Picture> &builtin_pictures() {
	static const std::vector<Picture> pictures = [] {
		std::vector<Picture> out;
		std::string why;
		std::string text;
		for (const char *piece : structure_pictures_data::STRUCTURE_PICTURES_PIECES) {
			text += piece;
		}
		parse_pictures(text, out, why);
		return out;
	}();
	return pictures;
}

const Picture *picture_of(std::string_view species) {
	for (const Picture &p : builtin_pictures()) {
		if (std::find(p.species.begin(), p.species.end(), species) != p.species.end()) {
			return &p;
		}
	}
	return nullptr;
}

} // namespace lab::structures
