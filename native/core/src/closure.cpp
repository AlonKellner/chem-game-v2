// (Stage 89, GAME_SPEC §6, Flow between vessels) The closure: every sealed vessel that has a plunger or a conduit,
// with those it is joined to, brought to the pressures at which each is exactly full as the step ends.
//
// A node is a sealed vessel (a sealed rigid cell and the layers under it, at one pressure: Stage 88); an end is a
// cell that is not sealed, at the room's pressure. The unknown is each node's pressure as the step ends. Given the
// pressures, the nodes are taken from the highest down (what crosses a conduit runs down the pressures, so the
// highest only gives): each conduit's crossing by its law at the two end pressures, what stands at the giver's port
// carrying its enthalpy at the giver's end state; each plunger's move by its forces at its node's end pressure
// (`piston_move`), its hand's work with it; and the volume each node's contents then need at its pressure. A node's
// residual is the room its boundary gives less the room its contents need: rising with its own pressure, falling
// with a neighbour's. One node: a bracket and regula falsi. Several: Newton, each step kept only if it lowers the
// largest residual, and sweeps of one-dimensional solves if that fails.
//
// Each piece is a process the second law allows whatever the step: a vessel's content brought to its end pressure
// against that pressure, constant (an expansion or a compression against a constant outer pressure), and the share
// that leaves pushed out at it; what arrives throttled down to the taker's.
#include "chem/conduit.hpp"
#include "chem/sim.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace chem {
namespace closure {

constexpr double LEAST = 1.0; // Pa: a void's (as a vessel's sizing has it)
constexpr double MOST = 1.0e13;
constexpr int ROUNDS = 4;

struct Part { // a cell of a node: its top, or a layer under it
	CellId id;
	Content content;
	double energy = 0.0, volume = 0.0, kelvin = T0; // J (E = U + P_atm V), m^3, K: as the round begins
	// what stands at a port in it: its liquid with what is dissolved in it, and its gas
	Content liquid, gas;
	std::vector<SpeciesAmount> liquid_amounts, gas_amounts;
	double liquid_kg = 0.0, gas_kg = 0.0, liquid_density = 0.0, liquid_viscosity = 0.0, gas_viscosity = 0.0, gas_molar = 0.0, gas_gamma = 0.0;
	double liquid_wets = 0.0; // (Stage 100) what its liquid's end pulls with along glass, N/m (chem/thermo.hpp: cell_liquid_wetting)
	// (Stage 94) where its solids and liquids lie in its vessel, m over the floor, as the round begins
	double bottom = 0.0, top = 0.0;
	// an evaluation's
	double t = T0, sized = 0.0, liquid_left = 0.0, gas_left = 0.0;
	bool is_sized = false;
	// (Stage 112) its column's share of the cross-section (a split vessel's sides; 1: the whole, or its top's film)
	double share = 1.0;
};

struct Node {
	CellId top;
	bool fixed = false; // an end, at the room's pressure
	bool piston = false;
	Piston p;
	std::vector<Part> parts; // [0] its top, then its layers down (Stage 112: a split vessel's left's, then its right's)
	std::vector<EdgeId> up; // up[i]: from parts[i + 1] to the part over it, over[i + 1]
	std::vector<int> over; // over[i]: the part over parts[i] (its top's: -1)
	bool split = false; // (Stage 112) what stands at a port in it: by height, over both sides
	double whole = 0.0, start = 0.0; // m^3: now, and as the step began
	// (Stage 95) its plunger's move: reckoned from `start` over `reckoned` seconds, less what it has moved and worked
	// already (the whole step's move, as a round closes it again; or, in a part of a step, the part's own move from
	// where it stands, at the part's own force: nothing of an earlier part priced again)
	double reckoned = 0.0, moved_before = 0.0, worked_before = 0.0;
	double pressure = P_ATMOSPHERE, tolerance = 0.0;
	// (Stage 95) a tube's slug: its node's pressure is its middle's; what its interfaces' moves give it in an
	// evaluation, room (m^3) and energy (J)
	// `ghost`: the row's end cell, with nothing in it as the round begins, where what comes in unlike the end slug
	// begins a slug of its own: its pressure is the tube's end's; `slack`, what its residual may be, m^3
	bool slug = false, ghost = false;
	double pushed = 0.0, given = 0.0, slack = 0.0;
	double slope = 0.0; // (Stage 132) its residual's rise a pascal, by its last root's last two tries (0: none yet)
	int inlet = -1, face = -1; // a ghost's: its link to its vessel, and the interface behind it
	// (Stage 94) its heights, m: its floor over the bench's datum; with a shape (a column's), its liquid's surface and
	// its brim over its floor and its cross-section at the surface, m^2. With none it has no heights and no head.
	bool shaped = false, weighed = false; // (weighed: gravity's edge to it)
	double height = 0.0, surface = 0.0, brim = 0.0, area = 0.0;
	// an evaluation's
	Content in;
	double in_enthalpy = 0.0, grown = 0.0, work = 0.0, residual = 0.0;
	bool done = false;
	PistonMove mv;
	bool at_least = false; // at the least pressure with room to spare: a void
	bool tight = false; // closed as far as its pressure can be told (inside a nested solve), not to its tolerance
};

struct Link {
	size_t edge = 0;
	int a = -1, b = -1; // its ends' nodes
	Conduit conduit;
	double port_a = PORT_TOP, port_b = PORT_TOP; // each end's port's height over its vessel's floor (Stage 94)
	bool liquid = false, gas = false, dissolved = false;
	bool heads = false; // both ends weighed: heights and heads count (else as Stage 89: a foot or a top, no weight)
	// (Stage 95) a tube's end: `a` its end slug's node, `b` the vessel's; the law the tube's own, over the end slug's
	// half as what comes in meets it and as what leaves does; `sag`, what a crossing adds to the weight between the
	// port and the slug's middle as the slug's middle moves with it, m^-2 (times rho g dt: a give); `cell`, the
	// slug's place in the tube's row
	int pipe = -1;
	bool end_b = false;
	Stretch in, out;
	double sag = 0.0;
	bool out_only = false; // what comes in at this end goes to a ghost: this link is for what leaves the end slug
	// (Stage 100) the tube's end's own height, m over the datum: where its port is in a vessel with no shape (an end
	// open to the room's air, which has no floor to reckon a port from)
	double mouth_z = 0.0;
	double column = 0.0; // kg/m^3: the end slug's weight's density (what lies between the port and its middle)
};

// (Stage 95, GAME_SPEC §6, Tubes) A slug of a tube in the group: its node, and where it lies along the path.
struct Slug {
	int node = -1;
	size_t cell = 0; // its place in the tube's row
	double from = 0.0, to = 0.0, middle = 0.0, z = 0.0; // m along the path; its middle's height, m
	double weight = 0.0; // kg/m^3: what its weight is reckoned with (its liquid's mass over its span; a gas's weight is left out)
	double density = 0.0, viscosity = 0.0; // its friction's (its liquid's, else its gas's; nothing in it: none)
	bool liquid = false; // liquid fills most of it
	// (Stage 100) a liquid to its ends: liquid fills most of it, or it is a ghost a liquid comes to; and what its ends
	// pull with along the glass, N/m (its surface tension times its angle of contact's cosine)
	bool ends = false;
	double wets = 0.0;
};

struct Pipe {
	int tube = -1; // World::tubes()
	std::vector<Slug> slugs; // along it, from its end a
};

// An interface between two neighbouring slugs: nothing crosses it; it moves, by the two pressures, each half's
// friction and weight.
struct Face {
	size_t pipe = 0;
	size_t slug = 0; // between the pipe's slugs[slug] and slugs[slug + 1]
	int a = -1, b = -1; // their nodes
	std::array<Stretch, 2> toward_b, toward_a; // each side's half ([0] a's, [1] b's) as a flow toward b meets it, and toward a
	std::array<double, 2> density{}, viscosity{};
	double head_a = 0.0, head_b = 0.0; // Pa: at rest the interface stands at P_a - head_a = P_b + head_b
	double give_a = 0.0, give_b = 0.0; // Pa per m^3 moved toward b: what the move adds to each head
	// (Stage 100) what a liquid's end adds to the drive toward b, Pa: at rest P_a - head_a = P_b + head_b - pull (a's
	// side of the interface the lower by it: a liquid that wets the glass, against a gas or a void)
	double pull = 0.0;
	// an evaluation's: the volume moved toward b, m^3, and the interface's pressure, Pa
	double moved = 0.0, star = 0.0;
};

struct Crossing {
	size_t link = 0;
	int from = -1, to = -1, part = 0;
	bool liquid = false;
	double share = 0.0, kelvin = T0, from_pa = 0.0, to_pa = 0.0, rate = 0.0, seconds = 0.0;
	// (Stage 94) the giver's own pressure (its enthalpy's), what the rate takes off its own drive, the fall from the
	// giver's surface to the taker's, m, and the mass, kg; carried: its enthalpy is in the taker already
	double at_pa = 0.0, give = 0.0, fall = 0.0, mass = 0.0, drive = 0.0;
	bool carried = false;
	bool beside = false; // (Stage 95) a droplet riding in a gas: it left beside the gas, taking none of its time
};

static bool none(const Content &c) {
	return !(c.capacity > 0.0);
}

// (Stage 95) a cell that liquid fills most of (a slug of liquid, with a bubble's worth of gas or none; not a gas with
// a droplet in it)
static bool mostly_liquid(const Part &part) {
	return part.liquid_kg > 0.0 && part.liquid_density > 0.0 && part.liquid_kg / part.liquid_density >= 0.5 * part.volume;
}

struct Closing {
	std::vector<Node> nodes;
	std::vector<Link> links;
	std::vector<Crossing> crossings;
	std::vector<int> order;
	std::vector<Pipe> pipes; // (Stage 95)
	std::vector<Face> faces;
	double seconds = 0.0, until = 0.0; // the span closed, and the time since the step began as it ends
	double load = 1.0; // the share of each plunger's move taken on (a solve by degrees: close_pressures)
	double room = P_ATMOSPHERE; // Pa (Stage 101): its world's room pressure
	bool last = false; // the span is not to be halved further: what share of its plungers' moves closes is what they move
};

// What crosses the link from `giver` at the pressures set, for the evaluation: each share out of its part, its
// enthalpy and its amounts into the taker's top. `record`: kept for the apply.
static void cross(Closing &g, size_t l, double seconds);
static void slide(Closing &g, Face &f, double seconds);

} // namespace closure

using namespace closure;

bool Simulation::close_vessels() {
	const auto cells = static_cast<size_t>(world_.cell_count());
	const std::span<const Edge> edges = world_.edges();
	// the vessels: sealed tops with a plunger or a conduit, and the conduits' other ends
	const auto top_of = [&](size_t c) {
		const CellMeta &m = world_.meta(CellId{ static_cast<int32_t>(c) });
		return m.rigid && m.sealed && !m.layer && !m.reservoir && !m.frozen && (m.tube < 0 || m.volume > 0.0); // (a tube's cell with a span: a slug)
	};
	const auto end_of = [&](size_t c) {
		const CellMeta &m = world_.meta(CellId{ static_cast<int32_t>(c) });
		return !m.layer && !m.reservoir && !m.frozen && (m.tube < 0 || m.volume > 0.0);
	};
	std::vector<int> group(cells, -1); // each vessel's group: the least cell of those joined to it
	std::vector<size_t> conduits, between_open;
	const auto find = [&](size_t c) {
		while (group[c] != static_cast<int>(c)) {
			c = static_cast<size_t>(group[c]);
		}
		return c;
	};
	bool any = false;
	for (const int32_t rigid : world_.cells_of(CellRole::Rigid)) { // (GAME_SPEC §4.9, Stage 268: a top is rigid)
		const auto c = static_cast<size_t>(rigid);
		if (top_of(c)) {
			group[c] = static_cast<int>(c);
			any = any || world_.meta(CellId{ static_cast<int32_t>(c) }).piston.area > 0.0;
		}
	}
	for (const int32_t x : world_.links(LinkKind::Conduit)) { // (Stage 267: the conduits' edges, in order)
		const auto i = static_cast<size_t>(x);
		const Edge &e = edges[i];
		if (!e.open || e.frozen || e.column || e.drain || e.conduit.count <= 0 || (e.phases & (PHASES_GAS | phase_bit(Phase::Liquid))) == 0 || e.tube >= 0) {
			continue; // (a tube's edges: below)
		}
		const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
		if (!end_of(a) || !end_of(b)) {
			continue;
		}
		if (!top_of(a) && !top_of(b)) {
			// (Stage 94) between two vessels open to the room: nothing to solve, each at the room's pressure, but their
			// liquids' heads run what stands at its ports (communicating vessels, a siphon)
			between_open.push_back(i);
			any = true;
			continue;
		}
		conduits.push_back(i);
		any = true;
		if (top_of(a) && top_of(b)) {
			const size_t ra = find(a), rb = find(b);
			group[std::max(ra, rb)] = static_cast<int>(std::min(ra, rb));
		}
	}
	// (Stage 95) each tube's slugs are one group, with the sealed vessels at its ends; it acts where it has an
	// interface or an end joined
	const std::span<const Tube> tubes = world_.tubes();
	std::vector<int> tube_root(tubes.size(), -1);
	for (size_t t = 0; t < tubes.size(); ++t) {
		if (tubes[t].off || tubes[t].gel) {
			continue; // (Stage 97: taken off; Stage 110: a gel's, nothing flows)
		}
		int first = -1, slugs = 0;
		for (const CellId cell : tubes[t].cells) {
			const auto c = static_cast<size_t>(cell.index);
			if (!top_of(c)) {
				continue;
			}
			++slugs;
			if (first < 0) {
				first = static_cast<int>(c);
			} else {
				const size_t ra = find(static_cast<size_t>(first)), rb = find(c);
				group[std::max(ra, rb)] = static_cast<int>(std::min(ra, rb));
			}
		}
		if (first < 0) {
			continue;
		}
		bool joined = false;
		for (const EdgeId end : { tubes[t].end_a, tubes[t].end_b }) {
			if (end.index < 0) {
				continue;
			}
			const Edge &e = edges[static_cast<size_t>(end.index)];
			const auto v = static_cast<size_t>(e.b.index);
			if (!e.open || e.frozen || !end_of(v)) {
				continue;
			}
			joined = true;
			if (top_of(v)) {
				const size_t ra = find(static_cast<size_t>(first)), rb = find(v);
				group[std::max(ra, rb)] = static_cast<int>(std::min(ra, rb));
			}
		}
		if (slugs > 1 || joined) {
			tube_root[t] = first;
			any = true;
		}
	}
	if (!any) {
		return false;
	}
	find_columns();
	// The step's crossings and moves, found together, once. Then every cell it touched to its fast equilibria; and
	// where any moved (a vapour condensing as it is squeezed), each vessel with a plunger again, alone: its plunger's
	// whole move at the pressure it now ends at, less what it has moved. What the equilibria leave across a conduit is
	// the next step's to cross.
	bool moved = false;
	std::vector<CellId> touched;
	for (size_t root = 0; root < cells; ++root) {
		if (group[root] != static_cast<int>(root)) {
			continue;
		}
		std::vector<CellId> tops;
		bool acts = false; // a plunger or a conduit in it
		for (size_t c = root; c < cells; ++c) {
			if (group[c] >= 0 && find(c) == root) {
				tops.push_back(CellId{ static_cast<int32_t>(c) });
				acts = acts || world_.meta(tops.back()).piston.area > 0.0;
			}
		}
		std::vector<size_t> own;
		for (const size_t i : conduits) {
			const auto a = static_cast<size_t>(edges[i].a.index), b = static_cast<size_t>(edges[i].b.index);
			if ((top_of(a) && find(a) == root) || (top_of(b) && find(b) == root)) {
				own.push_back(i);
			}
		}
		std::vector<int> pipes;
		for (size_t t = 0; t < tubes.size(); ++t) {
			if (tube_root[t] >= 0 && find(static_cast<size_t>(tube_root[t])) == root) {
				pipes.push_back(static_cast<int>(t));
			}
		}
		if (acts || !own.empty() || !pipes.empty()) {
			moved = close_group(tops, own, touched, pipes) || moved;
		}
	}
	for (const size_t i : between_open) {
		std::vector<CellId> unused; // (open cells are the open tree's to settle, after)
		moved = close_group({}, { i }, unused) || moved;
	}
	for (int round = 1; round < ROUNDS && !touched.empty(); ++round) {
		bool settled = true;
		std::vector<CellId> again;
		for (const CellId c : touched) {
			if (thermal(c).defined && project(c)) {
				settled = false;
				again.push_back(c);
			}
		}
		if (settled) {
			break;
		}
		moved = true;
		touched.clear();
		for (const int32_t plunger : world_.cells_of(CellRole::Piston)) { // (Stage 268)
			const auto c = static_cast<size_t>(plunger);
			const CellId top{ plunger };
			if (top_of(c)) {
				// (only where a cell of its vessel moved)
				bool its = false;
				for (const Column &col : columns_) {
					if (col.top == top) {
						for (const CellId cell : col.cells) {
							its = its || std::find(again.begin(), again.end(), cell) != again.end();
						}
					}
				}
				its = its || std::find(again.begin(), again.end(), top) != again.end();
				if (its) {
					close_group({ top }, {}, touched);
				}
			}
		}
	}
	return moved;
}

namespace closure {

// the part's state at the node's pressure, holding what it holds with what came in
static bool size_part(const SpeciesTable &table, Node &node, size_t i, double room) {
	Part &part = node.parts[i];
	const double over = node.pressure - room;
	Content content = part.content;
	double enthalpy = part.energy + over * part.volume;
	if (i == 0) {
		content.add(node.in);
		enthalpy = part.energy + node.in_enthalpy + node.work + over * (part.volume + node.grown);
	}
	part.sized = 0.0;
	part.t = part.kelvin;
	if (none(content)) {
		return true; // nothing in it: no room taken at any pressure
	}
	const AtPressure at = at_pressure(table, content, enthalpy, node.pressure, part.kelvin, room);
	if (!at.defined) {
		return false;
	}
	part.t = at.temperature;
	part.sized = at.volume;
	return true;
}

constexpr double GRAVITY = STANDARD_GRAVITY; // m/s^2: what joins vessels reads standard gravity (Stage 420)

// (Stage 94) A port's height over its vessel's floor as it counts: the top is the brim; a vessel with no shape has
// no heights.
static double port_height(const Node &node, double port) {
	return node.shaped ? std::min(port, node.brim) : 0.0;
}

// The weight of the liquid over a port, Pa: g times each layer's density over what of it lies above the port.
static double head_at(const Node &node, double port) {
	if (!node.shaped || !(port < node.surface)) {
		return 0.0;
	}
	double head = 0.0;
	for (const Part &part : node.parts) {
		if (part.top > port && part.liquid_kg > 0.0) {
			head += GRAVITY * part.liquid_density * (part.top - std::max(part.bottom, port)) * part.share; // (Stage 112: a side's by its share)
		}
	}
	return head;
}

// What stands at a node's port, in the order it gives it (Stage 89; by heights, Stage 94): `most`, the share of each
// part's that may go.
struct Stands {
	int part = 0;
	bool liquid = false;
	double most = 1.0;
};

static size_t stands_at(const Node &node, double port, const Link &link, bool heads, std::array<Stands, 64> &stands) {
	size_t count = 0;
	const int n = static_cast<int>(node.parts.size());
	const bool has_gas = node.parts[0].gas_kg > 0.0;
	if (node.split) {
		// (Stage 112) a split vessel's parts, both its sides' and its top's film, by height: at a port under its surface
		// (or at a foot) its liquid from the port's height up, what of each lies over the port, then its gas; at its top
		// its gas, or with none its liquid from the top down
		const bool sized = heads && node.shaped;
		const bool under = sized ? port < node.surface : port < PORT_TOP;
		std::vector<int> wet;
		for (int i = 0; i < n; ++i) {
			const Part &part = node.parts[static_cast<size_t>(i)];
			if (part.liquid_kg > 0.0 && (!sized || !under || part.top > port)) {
				wet.push_back(i);
			}
		}
		const auto by = [&](bool upward) {
			std::stable_sort(wet.begin(), wet.end(), [&](int a, int b) {
				const Part &x = node.parts[static_cast<size_t>(a)], &y = node.parts[static_cast<size_t>(b)];
				return upward ? x.bottom < y.bottom : x.top > y.top;
			});
		};
		if (under) {
			if (link.liquid) {
				by(true);
				for (const int i : wet) {
					const Part &part = node.parts[static_cast<size_t>(i)];
					const double thick = part.top - part.bottom;
					if (count < stands.size()) {
						stands[count++] = Stands{ i, true, sized && thick > 0.0 ? std::clamp((part.top - std::max(part.bottom, port)) / thick, 0.0, 1.0) : 1.0 };
					}
				}
			}
			if (link.gas && has_gas && count < stands.size()) {
				stands[count++] = Stands{ 0, false, 1.0 };
			}
		} else if (link.gas && has_gas) {
			stands[count++] = Stands{ 0, false, 1.0 };
		} else if (link.liquid && !has_gas) {
			by(false);
			for (const int i : wet) {
				if (count < stands.size()) {
					stands[count++] = Stands{ i, true, 1.0 };
				}
			}
		}
		return count;
	}
	const auto liquids = [&](bool upward, int from) {
		for (int k = 0; k < n && count < stands.size(); ++k) {
			const int i = upward ? n - 1 - k : k;
			if ((upward ? i <= from : i >= from) && node.parts[static_cast<size_t>(i)].liquid_kg > 0.0) {
				stands[count++] = Stands{ i, true, 1.0 };
			}
		}
	};
	if (heads && node.shaped) {
		if (port < node.surface) {
			// under the surface: the layer the port lies in (what of it is over the port), then those over it as they
			// come down to it, then the gas; what lies under the port stays
			if (link.liquid) {
				int at = -1;
				for (int i = n - 1; i >= 0; --i) {
					if (node.parts[static_cast<size_t>(i)].liquid_kg > 0.0 && node.parts[static_cast<size_t>(i)].top > port) {
						at = i;
						break;
					}
				}
				if (at >= 0) {
					const Part &part = node.parts[static_cast<size_t>(at)];
					const double thick = part.top - part.bottom;
					stands[count++] = Stands{ at, true, thick > 0.0 ? std::clamp((part.top - std::max(part.bottom, port)) / thick, 0.0, 1.0) : 1.0 };
					liquids(true, at - 1);
				}
			}
			if (link.gas && has_gas && count < stands.size()) {
				stands[count++] = Stands{ 0, false, 1.0 };
			}
		} else if (link.gas && has_gas) {
			stands[count++] = Stands{ 0, false, 1.0 };
		} else if (link.liquid && !has_gas) {
			liquids(false, 0);
		}
		return count;
	}
	// no heights (Stage 89): at a foot its liquid from the lowest layer up, then its gas; at a top its gas, or with
	// none its liquid from the top down
	if (port < PORT_TOP) {
		if (link.liquid) {
			liquids(true, n - 1);
		}
		if (link.gas && has_gas && count < stands.size()) {
			stands[count++] = Stands{ 0, false, 1.0 };
		}
	} else if (link.gas && has_gas) {
		stands[count++] = Stands{ 0, false, 1.0 };
	} else if (link.liquid && !has_gas) {
		liquids(false, 0);
	}
	return count;
}

// A link's crossings at the pressures set (the evaluation's first part: they need the pressures and the heads
// alone). From the end whose port stands the higher in pressure, its weight over it counted, less the weight of
// what crosses over the rise between the two ports; each parcel's rate the conduit's law's with what the crossing
// itself takes off the head (it lowers the surface it leaves and raises the one it joins).
static void cross(Closing &g, size_t l, double seconds) {
	const Link &link = g.links[l];
	Node &a = g.nodes[static_cast<size_t>(link.a)], &b = g.nodes[static_cast<size_t>(link.b)];
	const bool heads = link.heads;
	std::array<Stands, 64> stands_a{}, stands_b{};
	const size_t count_a = stands_at(a, link.port_a, link, heads, stands_a), count_b = stands_at(b, link.port_b, link, heads, stands_b);
	const double head_a = heads ? head_at(a, link.port_a) : 0.0, head_b = heads ? head_at(b, link.port_b) : 0.0;
	// (Stage 100) at a tube's end in a vessel with no shape (the room's air) the port is where the tube ends: reckoned
	// from that vessel's own height, nought, water at an open end 10 cm over the bench had 10 cm of itself drawing it
	// out, as if its tube went on down to the bench
	const double b_port = link.pipe >= 0 && !b.shaped ? link.mouth_z : b.height + port_height(b, link.port_b);
	const double rise = heads ? b_port - (a.height + port_height(a, link.port_a)) : 0.0; // b's port over a's
	// what drives a parcel of a density from one end to the other, Pa (a gas's weight left out)
	// (Stage 95: at a tube's end what lies between the port and the end slug's middle is the slug's own half, whichever
	// way the crossing runs and whatever crosses: its weight is that half's, the slug's liquid's mass over its span.
	// With the giver's own density each way, two waters a millionth apart in density were both downhill at once near
	// rest, and the crossing leapt from one way to the other with nothing between)
	const bool piped = link.pipe >= 0;
	// (Stage 100, GAME_SPEC §6: a liquid's end pulls) at a tube's mouth, what leaves the tube against what stands at the
	// port, where one is a liquid and the other is not, has a meniscus to pass: a gas leaving into a liquid that wets
	// the glass must be over it by the liquid's pull (a bubble's point: what comes in instead, pulled, is the ghost's),
	// and a liquid that does not wet it leaves only when it is over the gas by its own (under that the gas comes in
	// behind it). It holds a crossing back and never drives one. A liquid that wets the glass leaves into a gas with
	// nothing held back (a drop forms at the rim), while the gas comes in only over the pull: between the two nothing
	// moves, and a tube lifted from a liquid keeps what its upper end holds.
	// A droplet riding in the tube's gas at such a mouth is the meniscus's own liquid, on the gas's side of it: it
	// leaves as the gas does, over the pull. (Let out by the gas's pressure alone, with nothing held back, it was pushed
	// out as fast as the pull drew it in: two syringes of water on a hose of air, at rest, kept water running in and
	// out of each of the hose's mouths, the surface's work paying for it, and no step began closed.)
	const auto mouth = [&](const Stands &what) {
		if (!piped || !(link.out.bore > 0.0) || count_b == 0) {
			return 0.0;
		}
		const bool outside = stands_b[0].liquid;
		if (outside && !mostly_liquid(a.parts[0])) {
			return std::max(4.0 * b.parts[static_cast<size_t>(stands_b[0].part)].liquid_wets / link.out.bore, 0.0);
		}
		if (outside == what.liquid) {
			return 0.0;
		}
		const double wets = what.liquid ? -a.parts[0].liquid_wets : b.parts[static_cast<size_t>(stands_b[0].part)].liquid_wets;
		return std::max(4.0 * wets / link.out.bore, 0.0);
	};
	// and what comes in to join the end slug itself (the row's end cell taken: no ghost to begin a slug of its own): a
	// gas into a liquid that wets the glass over its pull, a liquid that does not wet it into a gas over its own. (To a
	// ghost nothing is held back here: its interface with the end slug has the step.)
	const auto mouth_in = [&](const Stands &what) {
		const bool liquid = mostly_liquid(a.parts[0]);
		if (!piped || a.ghost || !(link.in.bore > 0.0) || liquid == what.liquid) {
			return 0.0;
		}
		const double wets = what.liquid ? -b.parts[static_cast<size_t>(what.part)].liquid_wets : a.parts[0].liquid_wets;
		return std::max(4.0 * wets / link.in.bore, 0.0);
	};
	const auto drive = [&](bool from_a, const Stands &what) {
		const Node &from = from_a ? a : b, &to = from_a ? b : a;
		const double own = what.liquid ? from.parts[static_cast<size_t>(what.part)].liquid_density : 0.0;
		const double density = piped ? link.column : own;
		return (from.pressure + (what.liquid ? (from_a ? head_a : head_b) : 0.0)) - (to.pressure + (from_a ? head_b : head_a)) - density * GRAVITY * (from_a ? rise : -rise) -
			   (from_a ? mouth(what) : mouth_in(what));
	};
	const double drive_a = count_a > 0 ? drive(true, stands_a[0]) : 0.0, drive_b = count_b > 0 ? drive(false, stands_b[0]) : 0.0;
	if (!(drive_a > 0.0) && !(drive_b > 0.0)) {
		return;
	}
	const bool from_a = drive_a >= drive_b;
	if (link.out_only && !from_a) {
		return; // (Stage 95: what comes in here is the ghost's link's)
	}
	const int giver = from_a ? link.a : link.b, taker = from_a ? link.b : link.a;
	Node &from = from_a ? a : b, &to = from_a ? b : a;
	const std::array<Stands, 64> &stands = from_a ? stands_a : stands_b;
	const size_t count = from_a ? count_a : count_b;
	const bool back = !from_a;
	const double to_port = from_a ? link.port_b : link.port_a, to_head = from_a ? head_b : head_a;
	const bool to_under = heads && to.shaped && to_port < to.surface; // the taker's port under its surface
	double left = seconds;
	// (Stage 95) out of a tube's slug that is not mostly liquid, what stands first is a droplet riding in a gas: it
	// does not bridge the bore, and where it cannot go the gas still can; where it can, the gas goes beside it, each by
	// its own law over the whole span (held behind the droplet, by a liquid's slow law, the gas stood still for the
	// first half pascal of any push: a flat stretch in the slug's residual just where it closes)
	const bool rides = link.pipe >= 0 && from_a && !mostly_liquid(a.parts[0]);
	bool brimful = !from.fixed && !from.slug; // (Stage 100) a vessel with no gas in it: below
	for (const Part &part : from.parts) {
		brimful = brimful && !(part.gas_kg > 0.0);
	}
	for (size_t k = 0; k < count && left > 0.0; ++k) {
		Part &part = from.parts[static_cast<size_t>(stands[k].part)];
		const bool liquid = stands[k].liquid;
		const double push = drive(from_a, stands[k]);
		if (!(push > 0.0)) {
			if (rides) {
				continue; // (a droplet its weight holds back does not stop the gas it rides in)
			}
			break;
		}
		double give = 0.0;
		if (liquid && heads) {
			give = part.liquid_density * GRAVITY * seconds * ((from.shaped && from.area > 0.0 ? 1.0 / from.area : 0.0) + (to_under && to.area > 0.0 ? 1.0 / to.area : 0.0) + link.sag);
		}
		const double to_pa = to.pressure + to_head, from_pa = to_pa + push;
		// (Stage 95: at a tube's end the law is the tube's, over its end slug's half: what leaves the tube, `a` giving,
		// by the way out; what comes in by the way in)
		const Stretch *stretch = link.pipe >= 0 ? (from_a ? &link.out : &link.in) : nullptr;
		const double rate = stretch != nullptr ? (liquid ? stretch_rate(*stretch, part.liquid_density * push, part.liquid_viscosity, give)
														 : stretch_gas_rate(*stretch, from_pa, to_pa, part.kelvin, part.gas_molar, part.gas_gamma, part.gas_viscosity))
							: liquid ? conduit_rate(link.conduit, part.liquid_density * push, part.liquid_viscosity, back, give)
									 : gas_rate(link.conduit, from_pa, to_pa, part.kelvin, part.gas_molar, part.gas_gamma, part.gas_viscosity, back);
		if (!(rate > 0.0)) {
			if (rides) {
				continue;
			}
			break;
		}
		double &there = liquid ? part.liquid_left : part.gas_left;
		const double whole = liquid ? part.liquid_kg : part.gas_kg;
		// (what of it lies over the port. (Stage 100) Out of a vessel brim-full of liquid, with no gas in it, all of it:
		// nothing is there to take its place under the port's height, and what leaves is what its own growth presses
		// out. A thermometer's bulb, its stem sealed on at its top, could give in a step only the sliver over that
		// height: warmed fast, it stood at megapascals with its mouth all but shut, and burst.)
		const double most = brimful ? there : std::max(there - (1.0 - stands[k].most) * whole, 0.0);
		const bool beside = rides && liquid;
		const double mass = std::min(most, rate * (beside ? seconds : left));
		if (!(mass > 0.0)) {
			continue;
		}
		there -= mass;
		if (!beside) {
			left -= mass / rate;
		}
		Crossing x;
		x.link = l;
		x.from = giver;
		x.to = taker;
		x.part = stands[k].part;
		x.liquid = liquid;
		x.share = mass / whole;
		x.from_pa = from_pa;
		x.to_pa = to_pa;
		x.at_pa = from.pressure;
		x.rate = rate;
		x.seconds = mass / rate;
		x.beside = beside;
		x.give = give;
		x.mass = mass;
		x.drive = push;
		if (piped && heads && to.weighed) {
			// (Stage 95) at a tube's end: a liquid's fall between the vessel's surface and its port, and, for whatever
			// crosses, the fall between the port and the slug's middle weighed as the drive weighed it (that half's weight
			// for the volume crossed): so what gravity gives and what the pressures give come to the drive over that
			// volume, and the heat it makes is never under nought
			const double port = b_port, surface = b.shaped ? b.height + b.surface : b_port;
			const double parcel = liquid ? part.liquid_density : part.gas_molar * from.pressure / (GAS_CONSTANT * part.kelvin);
			const double in_vessel = liquid ? (from_a ? port - surface : surface - port) : 0.0;
			const double in_tube = from_a ? a.height - port : port - a.height;
			x.fall = in_vessel + (parcel > 0.0 ? link.column / parcel : 0.0) * in_tube;
		} else if (liquid && heads && to.weighed) {
			// from the giver's surface (with no shape, its floor) to the taker's
			x.fall = (from.height + (from.shaped ? from.surface : 0.0)) - (to.height + (to.shaped ? to.surface : 0.0));
		}
		g.crossings.push_back(x);
	}
}

// A crossing's parcel carried: out of its giver's part at the temperature that part stands at, into its taker's top
// with its enthalpy at the giver's state and what gravity gives it falling.
static void carry(const SpeciesTable &table, Closing &g, Crossing &x) {
	Node &from = g.nodes[static_cast<size_t>(x.from)], &to = g.nodes[static_cast<size_t>(x.to)];
	Part &part = from.parts[static_cast<size_t>(x.part)];
	if (!x.carried) {
		x.kelvin = part.is_sized ? part.t : part.kelvin; // (a giver not yet sized, in a ring of crossings: as it began)
		Content leaves;
		leaves.add(x.liquid ? part.liquid : part.gas, x.share);
		const Held held = held_at(table, leaves, x.kelvin, x.at_pa, g.room);
		to.in.add(leaves);
		to.in_enthalpy += held.enthalpy + x.mass * GRAVITY * x.fall;
		x.carried = true;
	}
}

// its volume out of its giver's part, once that part is sized
static void leave(const SpeciesTable &table, Closing &g, const Crossing &x) {
	Part &part = g.nodes[static_cast<size_t>(x.from)].parts[static_cast<size_t>(x.part)];
	Content leaves;
	leaves.add(x.liquid ? part.liquid : part.gas, x.share);
	part.sized -= held_at(table, leaves, x.kelvin, x.at_pa, g.room).volume;
}

// (Stage 95) An interface's move at the pressures set: toward the slug whose side stands the lower, its weight
// counted; the volume rate the root of the two halves' friction and what the move itself takes off the drive.
// A side with nothing in it (a void) holds nothing back.
static void slide(Closing &g, Face &f, double seconds) {
	const Node &a = g.nodes[static_cast<size_t>(f.a)], &b = g.nodes[static_cast<size_t>(f.b)];
	const double drive = a.pressure - b.pressure - f.head_a - f.head_b + f.pull;
	const bool forward = drive > 0.0;
	const std::array<Stretch, 2> &st = forward ? f.toward_b : f.toward_a;
	const double push = std::fabs(drive), give = (f.give_a + f.give_b) * seconds; // (Pa per m^3/s)
	const bool has_a = f.density[0] > 0.0 && f.viscosity[0] > 0.0, has_b = f.density[1] > 0.0 && f.viscosity[1] > 0.0;
	double q = 0.0; // m^3/s
	if (has_a && has_b) {
		q = interface_rate(st[0], f.density[0], f.viscosity[0], st[1], f.density[1], f.viscosity[1], push, give);
	} else if (has_a || has_b) {
		const size_t k = has_a ? 0 : 1;
		q = stretch_rate(st[k], f.density[k] * push, f.viscosity[k], give) / f.density[k];
	} else if (give > 0.0) {
		q = push / give;
	}
	f.moved = (forward ? q : -q) * seconds;
	const double lost = has_a ? stretch_drive(st[0], f.density[0] * q, f.viscosity[0]) / f.density[0] : 0.0; // a's half's friction, Pa
	f.star = a.pressure - f.head_a - f.give_a * f.moved - (forward ? lost : -lost);
}

// (Stage 95) the same as a length: the root of the sum of the squares of each residual over its tolerance. What
// Newton's line search asks to fall: a step that lowers every residual but the largest, across a kink, is a step on.
static double length(const Closing &g) {
	double sum = 0.0;
	for (const Node &node : g.nodes) {
		if (!node.fixed && !node.at_least && !node.ghost) {
			const double r = node.residual / node.tolerance;
			sum += r * r;
		}
	}
	return std::sqrt(sum);
}

// how far from closed: the largest residual over its tolerance (a void's, at the least pressure, is closed)
static double merit(const Closing &g) {
	double worst = 0.0;
	for (const Node &node : g.nodes) {
		if (!node.fixed && !node.at_least && !node.ghost) { // (a ghost is closed by itself in every evaluation)
			worst = std::max(worst, std::fabs(node.residual) / node.tolerance);
		}
	}
	return worst;
}

} // namespace closure

// Every node's residual at the pressures set. false where a state has no model.
bool Simulation::evaluate(Closing &g, bool) const {
	const SpeciesTable &table = world_.species();
	const size_t n = g.nodes.size();
	for (Node &node : g.nodes) {
		node.in = Content{};
		node.in_enthalpy = 0.0;
		node.done = false;
		for (Part &part : node.parts) {
			part.liquid_left = part.liquid_kg;
			part.gas_left = part.gas_kg;
			part.is_sized = false;
			part.t = part.kelvin;
			part.sized = 0.0;
		}
	}
	// (Stage 95) each ghost's pressure first: not one of the solve's unknowns but the root of its own residual, given
	// its vessel's pressure and its end slug's (what comes in through the tube's mouth, an orifice with no length, and
	// the interface it pushes: the stiffest pair in a tube, and the most broken, closed here by itself)
	for (size_t i = 0; i < n; ++i) {
		if (g.nodes[i].ghost && !settle_ghost(g, i)) {
			return false;
		}
	}
	// what crosses each conduit: by the pressures and the heads alone
	g.crossings.clear();
	for (size_t l = 0; l < g.links.size(); ++l) {
		cross(g, l, g.seconds);
	}
	// (Stage 95) each interface's move, by the two slugs' pressures: room to the one it leaves behind it, taken of the
	// one before it; the work across it at the interface's pressure, and each half's weight's from gravity
	for (Node &node : g.nodes) {
		node.pushed = node.given = 0.0;
	}
	for (Face &f : g.faces) {
		slide(g, f, g.seconds);
		Node &a = g.nodes[static_cast<size_t>(f.a)], &b = g.nodes[static_cast<size_t>(f.b)];
		a.pushed += f.moved;
		b.pushed -= f.moved;
		// (Stage 100: b's side of the interface stands the pull over a's: what b is given over what a gave is the
		// surface's work)
		const double work = (f.star - g.room) * f.moved;
		a.given += -work - (f.head_a + f.give_a * f.moved) * f.moved;
		b.given += work + f.pull * f.moved - (f.head_b + f.give_b * f.moved) * f.moved;
	}
	// then each node sized, a giver before its taker (what it gives is at the temperature it ends at): the nodes no
	// unsized node gives to, in turn; in a ring of crossings, the first left as it stands (what a giver not yet sized
	// gives, at the temperature it began at)
	for (size_t placed = 0; placed < n; ++placed) {
		int next = -1;
		for (size_t i = 0; i < n && next < 0; ++i) {
			if (g.nodes[i].done) {
				continue;
			}
			bool waits = false;
			for (const Crossing &x : g.crossings) {
				waits = waits || (x.to == static_cast<int>(i) && !g.nodes[static_cast<size_t>(x.from)].done);
			}
			if (!waits) {
				next = static_cast<int>(i);
			}
		}
		for (size_t i = 0; i < n && next < 0; ++i) {
			if (!g.nodes[i].done) {
				next = static_cast<int>(i);
			}
		}
		Node &node = g.nodes[static_cast<size_t>(next)];
		for (Crossing &x : g.crossings) { // (what comes to it: all of it in before it is sized)
			if (x.to == next) {
				carry(table, g, x);
			}
		}
		if (!node.fixed) {
			node.mv = PistonMove{};
			node.grown = node.pushed;
			node.work = node.given;
			if (node.piston) {
				node.mv = piston_move(node.p, node.start, node.pressure, node.reckoned, g.room);
				node.grown += g.load * (node.mv.dv - node.moved_before);
				node.work += g.load * (node.mv.force * node.mv.dv / node.p.area - node.worked_before);
			}
			for (size_t k = 0; k < node.parts.size(); ++k) {
				if (!size_part(table, node, k, g.room)) {
					return false;
				}
				node.parts[k].is_sized = true;
			}
		} else {
			for (Part &part : node.parts) {
				part.is_sized = true;
			}
		}
		for (Crossing &x : g.crossings) { // (what leaves it: at the temperature it now stands at)
			if (x.from == next) {
				carry(table, g, x);
				leave(table, g, x);
			}
		}
		node.done = true;
		if (!node.fixed) {
			double takes = 0.0, scale = std::fabs(node.whole + node.grown);
			for (const Part &part : node.parts) {
				takes += part.sized;
				scale += std::fabs(part.sized);
			}
			node.residual = node.whole + node.grown - takes;
			// (to 1e-10 of the volumes it is the difference of: a syringe pulled from next to nothing in a step is
			// closed to what it comes to, not to what it began at)
			node.tolerance = node.tight ? 0.0 : 0.5e-10 * scale + 1e-18 + node.slack;
			node.at_least = node.pressure <= LEAST && node.residual > 0.0;
		}
	}
	return true;
}

namespace closure {

// (Stage 132) A bracket's next reach, from the last (`went`, from a residual `before` to `after`, both short of the
// root on the same side, rising toward it): a quarter past where the secant through them meets the root, and at least
// half again the last (four times it where they tell nothing). A ghost's pressure moved kilopascals between rounds,
// and four-fold reaches from a millionth of it took ten tries to reach it.
static double further(double reach, double went, double before, double after) {
	if (after < 0.0 && after > before && went > 0.0) {
		return std::max(1.25 * -after * went / (after - before), 1.5 * reach);
	}
	return 4.0 * reach;
}

// The root of a node's residual in its own pressure, `at(pressure, residual)` giving the residual there (false: no
// model): rising with the pressure, so a bracket from where it stands, then regula falsi (Illinois'), which no kink
// troubles (a plunger at the edge of its friction, a port run dry). With room to spare at the least pressure it
// stands there: a void. false where a state has no model.
template <typename At>
static bool root_of(Node &node, const At &solved_at) {
	// (Stage 132) each try kept, the last two telling its slope, for the next root's first reach
	double tried = 0.0, tried_f = 0.0, last = 0.0, last_f = 0.0;
	int tries = 0;
	const auto at = [&](double pressure, double &residual) {
		if (!solved_at(pressure, residual)) {
			return false;
		}
		tried = last;
		tried_f = last_f;
		last = pressure;
		last_f = residual;
		if (++tries > 1 && last != tried) {
			const double slope = (last_f - tried_f) / (last - tried);
			if (slope > 0.0 && slope < std::numeric_limits<double>::infinity()) {
				node.slope = slope;
			}
		}
		return true;
	};
	double lo = std::clamp(node.pressure, LEAST, MOST), hi = lo, f_lo = 0.0, f_hi = 0.0;
	const double known = node.slope;
	if (!at(lo, f_lo)) {
		return false;
	}
	f_hi = f_lo;
	if (std::fabs(f_lo) <= node.tolerance) {
		return true;
	}
	// (Stage 132) the first reach: a quarter past where its last slope puts the root (a millionth of its pressure with
	// none, as before: a ghost's pressure, moved by a billionth in a Jacobian's column, was bracketed a thousand times
	// too wide, and the regula falsi took a dozen tries to narrow it; the user's choice, 2026-12-03, over a tube at rest
	// letting a quantum by now and then, inside its closure's tolerance)
	const double first = known > 0.0 ? std::clamp(1.25 * std::fabs(f_lo) / known, 1e-15 * lo, 1e-6 * lo) : 1e-6 * lo;
	if (f_lo < 0.0) { // its contents need more room than it has here: a higher pressure
		double reach = first;
		while (f_hi < 0.0 && hi < MOST) {
			lo = hi;
			f_lo = f_hi;
			hi = std::min(hi + reach, MOST);
			if (!at(hi, f_hi)) {
				return false;
			}
			reach = further(reach, hi - lo, f_lo, f_hi);
		}
		if (f_hi < 0.0 || std::fabs(f_hi) <= node.tolerance) {
			return true; // (no pressure holds it: the most; or (Stage 132) the reach that bracketed it closed it, where it stands)
		}
	} else {
		double reach = first;
		while (f_lo > 0.0 && lo > LEAST) {
			hi = lo;
			f_hi = f_lo;
			lo = std::max(lo - reach, LEAST);
			if (!at(lo, f_lo)) {
				return false;
			}
			reach = further(reach, hi - lo, -f_hi, -f_lo);
		}
		if (f_lo > 0.0 || std::fabs(f_lo) <= node.tolerance) {
			return true; // (room to spare at the least pressure: a void; or closed where the reach stood)
		}
	}
	int side = 0;
	for (int k = 0; k < 200 && hi - lo > 1e-15 * hi; ++k) {
		double middle = (lo * f_hi - hi * f_lo) / (f_hi - f_lo);
		if (!(middle > lo && middle < hi)) {
			middle = 0.5 * (lo + hi);
		}
		double f = 0.0;
		if (!at(middle, f)) {
			return false;
		}
		if (std::fabs(f) <= node.tolerance) {
			return true;
		}
		if (f < 0.0) {
			lo = middle;
			f_lo = f;
			f_hi *= side == 1 ? 0.5 : 1.0;
			side = 1;
		} else {
			hi = middle;
			f_hi = f;
			f_lo *= side == -1 ? 0.5 : 1.0;
			side = -1;
		}
	}
	double f = 0.0;
	return at(std::fabs(f_lo) < std::fabs(f_hi) ? lo : hi, f);
}

} // namespace closure

// (Stage 95) A ghost's pressure with its two neighbours' as they are: what comes in from its vessel at that pressure,
// the room its interface's move gives it, and the room what came in needs there (at the vessel's temperature as the
// round began).
bool Simulation::settle_ghost(Closing &g, size_t i) const {
	Node &node = g.nodes[i];
	if (node.inlet < 0 || node.face < 0) {
		return true;
	}
	const SpeciesTable &table = world_.species();
	const auto inlet = static_cast<size_t>(node.inlet);
	Face &face = g.faces[static_cast<size_t>(node.face)];
	Node &vessel = g.nodes[static_cast<size_t>(g.links[inlet].b)];
	const auto whole = [&]() {
		for (Part &part : vessel.parts) {
			part.liquid_left = part.liquid_kg;
			part.gas_left = part.gas_kg;
		}
		g.crossings.clear();
	};
	node.tolerance = node.slack;
	const bool ok = root_of(node, [&](double pressure, double &residual) {
		node.pressure = pressure;
		whole();
		cross(g, inlet, g.seconds);
		Content in;
		double enthalpy = 0.0;
		for (const Crossing &x : g.crossings) {
			if (x.to != static_cast<int>(i)) {
				continue;
			}
			const Part &part = vessel.parts[static_cast<size_t>(x.part)];
			Content leaves;
			leaves.add(x.liquid ? part.liquid : part.gas, x.share);
			enthalpy += held_at(table, leaves, part.kelvin, x.at_pa, g.room).enthalpy + x.mass * GRAVITY * x.fall;
			in.add(leaves);
		}
		slide(g, face, g.seconds);
		const bool first = face.a == static_cast<int>(i);
		const double pushed = first ? face.moved : -face.moved, work = (face.star - g.room) * face.moved;
		const double given = first ? -work - (face.head_a + face.give_a * face.moved) * face.moved : work + face.pull * face.moved - (face.head_b + face.give_b * face.moved) * face.moved;
		double need = 0.0;
		if (!none(in)) {
			const AtPressure state = at_pressure(table, in, enthalpy + given + (pressure - g.room) * pushed, pressure, vessel.parts[0].kelvin, g.room);
			if (!state.defined) {
				return false;
			}
			need = state.volume;
		}
		residual = pushed - need;
		return true;
	});
	whole();
	return ok;
}

// One node's pressure with the others' as they are.
bool Simulation::close_one(Closing &g, size_t i) const {
	Node &node = g.nodes[i];
	return root_of(node, [&](double pressure, double &residual) {
		node.pressure = pressure;
		if (!evaluate(g, false)) {
			return false;
		}
		residual = node.residual;
		return true;
	});
}

// The nodes `free[k]` on closed, each in turn inside the one before it: free[k]'s pressure the root of its residual
// with every later one closed at each pressure tried. Exact, and as slow as the product of their solves: for what
// Newton leaves. (A node's residual with the later ones closed still rises with its pressure: what it gives them
// comes back as their pressures.)
bool Simulation::close_nested(Closing &g, const std::vector<size_t> &free, size_t k) const {
	if (k + 1 == free.size()) {
		return close_one(g, free[k]);
	}
	// (the later ones closed as far as their pressures can be told: closed to their own tolerances only, what they
	// leave open is more than this one's where it is the stiffer, a little liquid next to much gas)
	Node &node = g.nodes[free[k]];
	for (size_t later = k + 1; later < free.size(); ++later) {
		g.nodes[free[later]].tight = true;
	}
	const bool ok = root_of(node, [&](double pressure, double &residual) {
		node.pressure = pressure;
		if (!close_nested(g, free, k + 1)) {
			return false;
		}
		residual = node.residual;
		return true;
	});
	if (k == 0) {
		for (const size_t i : free) {
			g.nodes[i].tight = false;
		}
	}
	return ok;
}

// The group's pressures. false where a state has no model, or where they were not found (a miss: nothing is then
// applied, and the step's next round or the next step finds them).
// Newton on the free nodes' pressures from where they stand. 1: closed; 0: not; -1: a state with no model.
int Simulation::close_newton(Closing &g, const std::vector<size_t> &free) const {
	const size_t n = free.size();
	std::vector<double> jacobian(n * n), residual(n), step(n), kept(n);
	int rescues = 0;
	for (int iteration = 0; iteration < 60 && merit(g) > 1.0; ++iteration) {
		for (size_t r = 0; r < n; ++r) {
			residual[r] = g.nodes[free[r]].residual;
			kept[r] = g.nodes[free[r]].pressure;
		}
		const double long_before = length(g);
		// the Jacobian by differences, each toward where its residual sends its pressure (a residual above 0: down), over
		// a billionth of it: the slope where it stands, not across a kink (a plunger at rest stands a hair off the edge of
		// its friction, and Newton's step with the slope there lowers every residual; with a slope across the edge it need
		// lower none); a node standing at a void is held there
		std::vector<uint8_t> held(n, 0);
		for (size_t c = 0; c < n; ++c) {
			held[c] = g.nodes[free[c]].at_least ? 1 : 0;
		}
		const std::vector<Crossing> turns = g.crossings; // (as the iteration begins: each column's evaluation makes them again)
		bool ok = true;
		for (size_t c = 0; c < n && ok; ++c) {
			// (and no further than a quarter of the way to a neighbour's pressure: where two meet, what crosses turns
			// about, a gas one way and a liquid the other)
			double h = 1e-9 * kept[c];
			for (const Link &link : g.links) {
				const int me = static_cast<int>(free[c]);
				if (link.a == me || link.b == me) {
					const double gap = std::fabs(g.nodes[static_cast<size_t>(link.a == me ? link.b : link.a)].pressure - kept[c]);
					if (gap > 0.0) {
						h = std::min(h, 0.25 * gap);
					}
				}
			}
			h = std::max(h, 1e-13 * kept[c]);
			// (Stage 100) With the weight of what lies between a port and a slug's middle (a droplet riding in a gas at a
			// tube's mouth), what crosses turns about where its drive is nought, not where the two pressures meet: a
			// crossing driven by less than the step is stepped away from its turn, its taker's pressure down and its
			// giver's up. (A syringe of air, the gas at its tube's mouth with a drop in it and the water beyond, all but at
			// rest: the drive a hundred-thousandth of a pascal, the pressures nine apart; the slope taken across the turn
			// was a third off, and Newton stood fifty tolerances from closed.) Asked both ways at once, the old rule.
			int away = 0;
			bool both = false;
			for (const Crossing &x : turns) {
				const int me = static_cast<int>(free[c]);
				if ((x.from == me || x.to == me) && x.drive > 0.0 && x.drive < 4.0 * h) {
					const int want = x.to == me ? -1 : 1;
					both = both || (away != 0 && away != want);
					away = want;
				}
			}
			if (away != 0 && !both) {
				h = away < 0 && kept[c] - h >= LEAST ? -h : h;
			} else if (residual[c] > 0.0 && kept[c] - h >= LEAST) {
				h = -h;
			}
			g.nodes[free[c]].pressure = kept[c] + h;
			ok = evaluate(g, false);
			for (size_t r = 0; r < n; ++r) {
				jacobian[r * n + c] = (g.nodes[free[r]].residual - residual[r]) / h;
			}
			g.nodes[free[c]].pressure = kept[c];
		}
		if (!ok) {
			return -1;
		}
		for (size_t r = 0; r < n; ++r) {
			if (held[r]) {
				for (size_t c = 0; c < n; ++c) {
					jacobian[r * n + c] = r == c ? 1.0 : 0.0;
					jacobian[c * n + r] = r == c ? 1.0 : 0.0;
				}
			}
		}
		// (Stage 1071) the flat ones: by its own slope, its whole pressure would not close it
		std::vector<size_t> flats;
		for (size_t r = 0; r < n; ++r) {
			if (!held[r] && std::fabs(residual[r]) > g.nodes[free[r]].tolerance && std::fabs(jacobian[r * n + r]) * kept[r] < std::fabs(residual[r])) {
				flats.push_back(free[r]);
			}
		}
		// (Stage 100) The slopes are taken a column at a time, each node stepped alone; where what crosses a link turns
		// right where the pressures stand (a tube's mouth at rest in a liquid that wets it: the liquid creeps in one side
		// of the turn, the gas leaves the other, a fifth apart in slope), one end's column may be taken one side of the
		// turn and the other's the other, and the step by them lowers nothing however it is halved. (Two syringes of
		// water on a hose of air, at rest: the water drawn into the hose's mouths dries into its air, which leaves into a
		// syringe by the billionth of a litre; every span went to the nested solve, and a second at rest took seven.)
		// The step just tried says what the slopes are along it: they are mended by it (Broyden's update: the least
		// change that gives the residuals found where the step landed), and the step is taken again from where it stood,
		// whole. Only where no mended step lowers anything is the first one halved (a step a thousand times too long,
		// halved eleven times, lowers the residuals by a thousandth: sixty such iterations closed nothing).
		// And the same where the whole step lowers the residuals to no less than a quarter: what crosses a mouth goes as
		// the root of its drive, far steeper over a pascal than where it stands, and Newton went to and fro across the
		// answer, each landing a little shorter than the last and so "better" (a thermometer's bulb pressing its mercury
		// into its stem: 212 Pa up, 119 down, and again). The best landing of them is where it goes on from.
		std::vector<double> slopes(jacobian), went(n, 0.0), landed(n, 0.0), first(n, 0.0), best(n, 0.0);
		bool singular = false, better = false, enough = false;
		double shortest = long_before;
		for (int secant = 0; secant < 4 && !enough; ++secant) {
			if (secant > 0) {
				double along = 0.0;
				for (size_t r = 0; r < n; ++r) {
					along += went[r] * went[r];
				}
				if (!(along > 0.0)) {
					break;
				}
				for (size_t r = 0; r < n; ++r) {
					if (held[r]) {
						continue;
					}
					double told = 0.0;
					for (size_t c = 0; c < n; ++c) {
						told += slopes[r * n + c] * went[c];
					}
					const double off = (landed[r] - residual[r] - told) / along;
					for (size_t c = 0; c < n; ++c) {
						slopes[r * n + c] += off * went[c];
					}
				}
				jacobian = slopes;
			}
			for (size_t r = 0; r < n; ++r) {
				step[r] = held[r] ? 0.0 : -residual[r];
			}
			// Gauss's elimination with a pivot by rows
			bool flat = false;
			for (size_t k = 0; k < n && !flat; ++k) {
				size_t pivot = k;
				for (size_t r = k + 1; r < n; ++r) {
					if (std::fabs(jacobian[r * n + k]) > std::fabs(jacobian[pivot * n + k])) {
						pivot = r;
					}
				}
				if (!(std::fabs(jacobian[pivot * n + k]) > 0.0)) {
					flat = true;
					break;
				}
				if (pivot != k) {
					for (size_t c = 0; c < n; ++c) {
						std::swap(jacobian[k * n + c], jacobian[pivot * n + c]);
					}
					std::swap(step[k], step[pivot]);
				}
				for (size_t r = k + 1; r < n; ++r) {
					const double f = jacobian[r * n + k] / jacobian[k * n + k];
					for (size_t c = k; c < n; ++c) {
						jacobian[r * n + c] -= f * jacobian[k * n + c];
					}
					step[r] -= f * step[k];
				}
			}
			if (flat) {
				singular = secant == 0;
				break; // (no step by these slopes: the first one's halves, if it has any)
			}
			for (size_t k = n; k-- > 0;) {
				for (size_t c = k + 1; c < n; ++c) {
					step[k] -= jacobian[k * n + c] * step[c];
				}
				step[k] /= jacobian[k * n + k];
			}
			if (secant == 0) {
				first = step;
			}
			for (size_t r = 0; r < n; ++r) {
				g.nodes[free[r]].pressure = std::clamp(kept[r] + step[r], LEAST, MOST);
			}
			if (!evaluate(g, false)) {
				return -1;
			}
			const double now = length(g);
			for (size_t r = 0; r < n; ++r) {
				went[r] = g.nodes[free[r]].pressure - kept[r];
				landed[r] = g.nodes[free[r]].residual;
			}
			if (now < shortest) {
				shortest = now;
				better = true;
				for (size_t r = 0; r < n; ++r) {
					best[r] = g.nodes[free[r]].pressure;
				}
			}
			enough = now <= 0.25 * long_before;
		}
		if (better) {
			bool there = true; // (the last landing may not be the best)
			for (size_t r = 0; r < n; ++r) {
				there = there && g.nodes[free[r]].pressure == best[r];
				g.nodes[free[r]].pressure = best[r];
			}
			if (!there && !evaluate(g, false)) {
				return -1;
			}
		} else if (!singular) {
			double scale = 0.5;
			for (int halving = 1; halving < 12 && !better; ++halving, scale *= 0.5) {
				for (size_t r = 0; r < n; ++r) {
					g.nodes[free[r]].pressure = std::clamp(kept[r] + scale * first[r], LEAST, MOST);
				}
				if (!evaluate(g, false)) {
					return -1;
				}
				better = length(g) < long_before;
			}
		}
		if (!better) {
			for (size_t r = 0; r < n; ++r) {
				g.nodes[free[r]].pressure = kept[r];
			}
			if (!evaluate(g, false)) {
				return -1;
			}
			// (Stage 95) Where the slope says nothing (a slug that gives all it holds whatever its pressure, until it falls
			// under its neighbour's and takes: a flat residual with its root a long way off), each node's own solve in
			// turn, the worst first; and Newton again from there, while that lowers the worst residual
			bool helped = false;
			// (Stage 1071) The flat ones alone first, and Newton again with slopes to go by: closing the others too, against
			// pressures that are not theirs yet, moves them off, and what was closed is flat again. (A hose's gas over both its
			// syringes' pressures gives all it holds either way: its plungers' solves then followed it up by 800 Pa.)
			if (!flats.empty() && rescues < 12) {
				++rescues;
				for (const size_t i : flats) {
					if (!close_one(g, i)) {
						return -1;
					}
				}
				if (!evaluate(g, false)) {
					return -1;
				}
				helped = length(g) < long_before;
				if (!helped) {
					for (size_t r = 0; r < n; ++r) {
						g.nodes[free[r]].pressure = kept[r];
					}
					if (!evaluate(g, false)) {
						return -1;
					}
				}
			}
			if (!helped && rescues < 12) {
				++rescues;
				std::vector<size_t> order(free);
				std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
					return std::fabs(g.nodes[a].residual) / g.nodes[a].tolerance > std::fabs(g.nodes[b].residual) / g.nodes[b].tolerance;
				});
				for (const size_t i : order) {
					if (!close_one(g, i)) {
						return -1;
					}
				}
				if (!evaluate(g, false)) {
					return -1;
				}
				helped = length(g) < long_before;
			}
			if (!helped) {
				break;
			}
		}
	}
	return merit(g) > 1.0 ? 0 : 1;
}

bool Simulation::close_pressures(Closing &g) const {
	std::vector<size_t> free;
	for (size_t i = 0; i < g.nodes.size(); ++i) {
		if (!g.nodes[i].fixed && !g.nodes[i].ghost) {
			free.push_back(i);
		}
	}
	if (free.empty()) {
		return evaluate(g, false);
	}
	if (free.size() == 1) {
		return close_one(g, free[0]);
	}
	const size_t n = free.size();
	if (!evaluate(g, false)) {
		return false;
	}
	std::vector<double> began(n);
	for (size_t r = 0; r < n; ++r) {
		began[r] = g.nodes[free[r]].pressure;
	}
	const int closed = close_newton(g, free);
	if (closed < 0) {
		return false;
	}
	// (Stage 95) Where a hand has jerked, the pressures as the step ends are far from where they stand (a syringe of
	// water with a bubble in it, pushed, goes to its hand's pressure whatever the span, and the tube with it), and
	// Newton from the old ones does not find its way across what breaks between. So the plungers' moves are taken on
	// by degrees: with none of them the old pressures close it; each stage from the one before, the stride doubled
	// where a stage closes and halved where it does not.
	bool pistons = false;
	for (const size_t i : free) {
		pistons = pistons || g.nodes[i].piston;
	}
	if (closed == 0 && pistons) {
		++closure_loaded_;
		std::vector<double> good(began);
		double done = 0.0, stride = 0.25;
		for (int tries = 0; tries < 64 && done < 1.0 && stride >= 1.0 / 1024.0; ++tries) {
			g.load = std::min(done + stride, 1.0);
			for (size_t r = 0; r < n; ++r) {
				g.nodes[free[r]].pressure = good[r];
			}
			int stage = evaluate(g, false) ? close_newton(g, free) : -1;
			if (stage < 0) {
				g.load = 1.0;
				return false;
			}
			if (stage > 0) {
				done = g.load;
				for (size_t r = 0; r < n; ++r) {
					good[r] = g.nodes[free[r]].pressure;
				}
				stride *= 2.0;
			} else {
				stride *= 0.5;
			}
		}
		// In a span that is not to be halved again, the share of the plungers' moves that closes is what they move in
		// it: the hand is held up there (a slug emptied before it, nothing behind it yet at the port), and goes on from
		// where it stands in the next. Its work is its force over what it moved.
		g.load = g.last && done > 0.0 ? done : 1.0;
		for (size_t r = 0; r < n; ++r) {
			g.nodes[free[r]].pressure = good[r];
		}
		if (!evaluate(g, false)) {
			return false;
		}
		if (g.load < 1.0 && merit(g) > 1.0) { // (it closed there a moment ago: not expected)
			g.load = 1.0;
			if (!evaluate(g, false)) {
				return false;
			}
		}
	}
	// what Newton left: each node closed inside the one before it (two or three), or sweeps of each one's own solve
	if (merit(g) > 1.0) {
		++closure_nested_;
	}
	// (Stage 95) And Newton again from where the sweeps leave it, while that takes it further: begun past where a slug
	// gives all it holds, Newton has no slope to go by, and the sweeps, which need none, come back under it but close
	// two nodes that lean on each other (a small slug of gas and the syringe drawing it) a thousandth a sweep.
	for (int round = 0; round < 4 && merit(g) > 1.0; ++round) {
		const double began_at = merit(g);
		if (n <= 3) {
			if (!close_nested(g, free, 0) || !evaluate(g, false)) {
				return false;
			}
		}
		// (Stage 95: sweeps that no longer close it are left: three in a row that do not take a tenth off the worst
		// residual, and it is a miss now, not after two hundred of them)
		double last = merit(g);
		int stalled = 0;
		for (int sweep = 0; sweep < 200 && merit(g) > 1.0 && stalled < 3; ++sweep) {
			for (const size_t i : free) {
				if (!close_one(g, i)) {
					return false;
				}
			}
			if (!evaluate(g, false)) {
				return false;
			}
			const double now = merit(g);
			stalled = now < 0.9 * last ? 0 : stalled + 1;
			last = std::min(last, now);
		}
		if (!(merit(g) > 1.0) || n < 2) {
			break;
		}
		if (close_newton(g, free) < 0) {
			return false;
		}
		if (!(merit(g) < 0.5 * began_at)) {
			break;
		}
	}
	if (merit(g) > 1.0) {
		++closure_misses_;
		return false;
	}
	return true;
}

// One group closed: its nodes gathered as they stand, its pressures found, and the step's moves and crossings
// applied. true when anything was. `touched`: every cell of it, for the fast equilibria that follow.
bool Simulation::close_group(const std::vector<CellId> &tops, const std::vector<size_t> &conduits, std::vector<CellId> &touched, const std::vector<int> &tubes, double seconds, double until) {
	const SpeciesTable &table = world_.species();
	const std::span<const Edge> edges = world_.edges();
	Closing g;
	g.room = world_.room_pressure(); // (Stage 101)
	g.seconds = seconds > 0.0 ? seconds : step_seconds_;
	g.until = until > 0.0 ? until : step_seconds_;
	// (Stage 116) its halves no shorter than an eighth of the step, nor than an eighth of a sixtieth of a second: a long
	// step is halved as finely as a game's step was, in time
	g.last = !(g.seconds > std::min(step_seconds_, STEP_SECONDS) / 8.0 * (1.0 + 1e-9)) || closure_halved_ - halved_at_step_ >= HALVINGS_MOST; // (Stage 132: its budget)
	const auto column_of = [&](CellId top) -> const Column * {
		for (const Column &col : columns_) {
			if (col.top == top) {
				return &col;
			}
		}
		return nullptr;
	};
	const auto node_of = [&](CellId top) {
		for (size_t i = 0; i < g.nodes.size(); ++i) {
			if (g.nodes[i].top == top) {
				return static_cast<int>(i);
			}
		}
		return -1;
	};
	const auto add = [&](CellId top, bool fixed) {
		Node node;
		node.pressure = world_.room_pressure(); // (Stage 101: an end, at the room's)
		node.top = top;
		node.fixed = fixed;
		const CellMeta &m = world_.meta(top);
		const Column *col = column_of(top);
		if (!fixed && col != nullptr) {
			size_vessel(*col); // (at its one pressure as the round begins: its layers' work since booked)
		}
		std::vector<CellId> ids{ top };
		std::vector<double> shares{ 1.0 }; // (Stage 112) each part's column's share
		std::vector<int> chain{ -1 }; // and its column's (the top's: none)
		node.over = { -1 };
		if (col != nullptr) {
			ids = col->cells;
			node.up = col->up;
			for (size_t i = 1; i < ids.size(); ++i) {
				node.over.push_back(static_cast<int>(i) - 1);
				shares.push_back(col->share);
				chain.push_back(0);
			}
			// (Stage 112) a split vessel (open: an end): its right's layers after its left's, each up its own side
			for (const Column &other : columns_) {
				if (other.top == top && &other != col && col->share < 1.0) {
					node.split = true;
					for (size_t j = 1; j < other.cells.size(); ++j) {
						ids.push_back(other.cells[j]);
						node.up.push_back(other.up[j - 1]);
						node.over.push_back(j == 1 ? 0 : static_cast<int>(ids.size()) - 2);
						shares.push_back(other.share);
						chain.push_back(1);
					}
				}
			}
		}
		for (const CellId id : ids) {
			Part part;
			part.id = id;
			const CellState &x = world_.snapshot_cell(id);
			const CellMeta &pm = world_.meta(id);
			part.content = content_of(table, x);
			part.energy = static_cast<double>(x.energy) * JOULE_PER_QUANTUM;
			part.volume = pm.volume;
			const Thermal &t = thermal(id);
			part.kelvin = t.defined && t.temperature > 0.0 ? t.temperature : T0;
			for (size_t s = x.amount.first(); s < x.amount.size(); s = x.amount.after(s)) {
				const SpeciesId species{ static_cast<int32_t>(s) };
				const SpeciesDef &d = table.species(species);
				if (x.amount[s] <= 0 || d.wall) {
					continue;
				}
				const double kg = static_cast<double>(x.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(species)) * 1e-9;
				if (d.phase == Phase::Liquid || d.phase == Phase::Aqueous) {
					part.liquid_amounts.push_back(SpeciesAmount{ species, Amount{ x.amount[s] } });
					part.liquid_kg += kg;
				} else if (d.phase == Phase::Gas) {
					part.gas_amounts.push_back(SpeciesAmount{ species, Amount{ x.amount[s] } });
					part.gas_kg += kg;
				}
			}
			const bool solvent = std::any_of(part.liquid_amounts.begin(), part.liquid_amounts.end(), [&](const SpeciesAmount &a) { return table.species(a.species).phase == Phase::Liquid; });
			if (!solvent) { // (what is dissolved goes with its liquid: with none, nothing stands there to run)
				part.liquid_amounts.clear();
				part.liquid_kg = 0.0;
			}
			const double pressure = fixed || !t.defined || !(t.pressure > LEAST) ? g.room : t.pressure;
			if (part.liquid_kg > 0.0) {
				part.liquid = content_of(table, part.liquid_amounts);
				const double m3 = held_at(table, part.liquid, part.kelvin, pressure, g.room).volume;
				part.liquid_density = m3 > 0.0 ? part.liquid_kg / m3 : 0.0;
				part.liquid_viscosity = liquid_viscosity_of(table, part.liquid_amounts, part.kelvin); // (Stage 108: its own liquid's)
				part.liquid_wets = cell_liquid_wetting(table, x, part.kelvin);
			}
			if (part.gas_kg > 0.0) {
				part.gas = content_of(table, part.gas_amounts);
				part.gas_molar = part.gas_kg / part.gas.gas;
				const double cp = part.gas.capacity / part.gas.gas;
				part.gas_gamma = cp > GAS_CONSTANT ? cp / (cp - GAS_CONSTANT) : 0.0;
				part.gas_viscosity = gas_viscosity_of(table, part.gas_amounts, part.kelvin); // (Stage 780: its own gases', where air's was)
			}
			part.share = node.split ? shares[node.parts.size()] : 1.0;
			node.parts.push_back(std::move(part));
		}
		// (Stage 94) its heights: its floor's, and with a shape where its solids and liquids lie, from the floor up
		node.height = m.height;
		node.weighed = world_.gravity_edge(top).index >= 0;
		node.shaped = m.column_volume > 0.0 && (m.column_area > 0.0 || m.column_shape.size() >= 2);
		if (node.shaped) {
			const double pressure = fixed || !thermal(top).defined || !(thermal(top).pressure > LEAST) ? g.room : thermal(top).pressure;
			double below = 0.0;
			if (!node.split) {
				for (size_t k = node.parts.size(); k-- > 0;) {
					Part &part = node.parts[k];
					Content condensed = part.content;
					condensed.gas = 0.0;
					const double m3 = none(condensed) ? 0.0 : held_at(table, condensed, part.kelvin, pressure, g.room).volume;
					part.bottom = column_height(m, below);
					part.top = column_height(m, below + m3);
					below += m3;
				}
			} else {
				// (Stage 112) each side's layers stacked at its share of the cross-section, from its own floor up; the
				// top's film over them all
				double side_below[2] = { 0.0, 0.0 };
				for (size_t k = node.parts.size(); k-- > 1;) {
					Part &part = node.parts[k];
					Content condensed = part.content;
					condensed.gas = 0.0;
					const double m3 = none(condensed) ? 0.0 : held_at(table, condensed, part.kelvin, pressure, g.room).volume;
					double &under = side_below[chain[k] == 1 ? 1 : 0];
					part.bottom = column_height(m, under / part.share);
					part.top = column_height(m, (under + m3) / part.share);
					under += m3;
					below += m3;
				}
				Part &film = node.parts[0];
				Content condensed = film.content;
				condensed.gas = 0.0;
				const double m3 = none(condensed) ? 0.0 : held_at(table, condensed, film.kelvin, pressure, g.room).volume;
				film.bottom = column_height(m, below);
				film.top = column_height(m, below + m3);
			}
			node.surface = node.parts[0].top;
			node.brim = column_height(m, m.column_volume);
			node.area = column_area(m, node.surface);
		}
		if (!fixed) {
			node.whole = world_.piston_volume(top);
			node.piston = m.piston.area > 0.0;
			node.p = m.piston;
			const bool part = g.seconds < step_seconds_ * (1.0 - 1e-9);
			node.start = part ? node.whole : node.whole - m.piston.moved;
			node.reckoned = part ? g.seconds : g.until;
			node.moved_before = part ? 0.0 : m.piston.moved;
			node.worked_before = part ? 0.0 : m.piston.worked;
			node.tolerance = 1e-10 * node.whole + 1e-18; // (an evaluation sets it to the volumes it then holds)
			const Thermal &t = thermal(top);
			node.pressure = t.defined && t.pressure > LEAST ? std::min(t.pressure, MOST) : LEAST;
		}
		g.nodes.push_back(std::move(node));
		return static_cast<int>(g.nodes.size() - 1);
	};
	for (const CellId top : tops) {
		add(top, false);
	}
	for (const size_t i : conduits) {
		const Edge &e = edges[i];
		Link link;
		link.edge = i;
		link.conduit = e.conduit;
		link.port_a = e.port_a;
		link.port_b = e.port_b;
		link.liquid = (e.phases & phase_bit(Phase::Liquid)) != 0;
		link.dissolved = (e.phases & phase_bit(Phase::Aqueous)) != 0;
		link.gas = (e.phases & PHASES_GAS) != 0;
		link.a = node_of(e.a);
		link.b = node_of(e.b);
		if (link.a < 0) {
			link.a = add(e.a, true);
		}
		if (link.b < 0) {
			link.b = add(e.b, true);
		}
		link.heads = g.nodes[static_cast<size_t>(link.a)].weighed && g.nodes[static_cast<size_t>(link.b)].weighed;
		g.links.push_back(link);
	}
	// (Stage 95) the tubes: each one's slugs where they lie along its path, an interface between neighbours, and its
	// ends' links to their vessels
	for (const int index : tubes) {
		const Tube &tube = world_.tubes()[static_cast<size_t>(index)];
		const double section = tube.section(), length = tube.path.length();
		// a stretch of it between two lengths along the path, as a flow toward its end b meets it, or toward a
		// (`inner`: not the inlet's own stretch, though it may begin at it: the contraction is the end's link's)
		const auto stretch = [&](double from, double to, bool toward_b, bool out, bool inner = false) {
			Stretch s;
			s.bore = tube.bore;
			s.from = toward_b ? from : length - to;
			s.to = toward_b ? to : length - from;
			if (inner && !(s.from > 0.0)) {
				s.from = 1e-300;
				s.to = std::max(s.to, s.from);
			}
			s.out = out;
			for (const PathPiece &piece : tube.path.pieces()) {
				const double lo = std::max(from, piece.start), hi = std::min(to, piece.start + piece.length);
				if (piece.radius > 0.0 && hi > lo) {
					s.turns.push_back(Turn{ piece.radius, hi - lo });
				}
			}
			return s;
		};
		Pipe pipe;
		pipe.tube = index;
		double at = 0.0;
		for (size_t k = 0; k < tube.cells.size(); ++k) {
			const double volume = world_.meta(tube.cells[k]).volume;
			const int n = volume > 0.0 ? node_of(tube.cells[k]) : -1;
			if (n < 0) {
				continue;
			}
			Slug slug;
			slug.node = n;
			slug.cell = k;
			slug.from = at;
			at += volume / section;
			slug.to = std::min(at, length);
			slug.middle = 0.5 * (slug.from + slug.to);
			slug.z = tube.path.height(slug.middle);
			Node &node = g.nodes[static_cast<size_t>(n)];
			const Part &part = node.parts[0];
			// its weight: its liquid's mass over its span (a droplet in a gas weighs a droplet; a gas's weight is left
			// out); its friction its liquid's where liquid fills most of it, else its gas's
			slug.weight = part.liquid_kg / volume;
			slug.liquid = mostly_liquid(part);
			if (slug.liquid) {
				slug.ends = true;
				slug.wets = part.liquid_wets;
				slug.density = part.liquid_density;
				slug.viscosity = part.liquid_viscosity;
			} else if (part.gas_kg > 0.0) {
				slug.density = part.gas_kg / volume;
				slug.viscosity = part.gas_viscosity;
			}
			node.slug = true;
			node.slack = 0.5e-10 * tube.volume(); // (closed to the tube it lies in: a slug all but emptied in the span has next to nothing of its own to be closed to)
			node.height = slug.z; // (its pressure is its middle's: what falls to it or from it, from there)
			pipe.slugs.push_back(slug);
		}
		if (pipe.slugs.empty()) {
			continue;
		}
		const size_t p = g.pipes.size();
		// its ends' vessels; and where what stands at a vessel's port is unlike the end slug (a liquid where the slug
		// holds none, a gas where it holds a liquid, a liquid the column would keep apart from it) and the row's end cell
		// is free, a ghost: a node with nothing in it yet at the tube's end, where what comes in begins a slug of its own
		std::array<int, 2> vessel{ -1, -1 };
		std::array<bool, 2> ghost{ false, false }, ghost_liquid{ false, false };
		std::array<double, 2> ghost_wets{ 0.0, 0.0 }; // (Stage 100) what a ghost's liquid will pull with
		for (const bool end_b : { false, true }) {
			const EdgeId end = end_b ? tube.end_b : tube.end_a;
			if (end.index < 0) {
				continue;
			}
			const Edge &e = edges[static_cast<size_t>(end.index)];
			const CellMeta &vm = world_.meta(e.b);
			if (!e.open || e.frozen || vm.layer || vm.reservoir || vm.frozen || (vm.tube >= 0 && !(vm.volume > 0.0))) {
				continue;
			}
			int v = node_of(e.b);
			if (v < 0) {
				v = add(e.b, true);
			}
			vessel[end_b ? 1 : 0] = v;
			const Slug &slug = end_b ? pipe.slugs.back() : pipe.slugs.front();
			const CellId last = end_b ? tube.cells.back() : tube.cells.front();
			const CellState &there = world_.snapshot_cell(last);
			if (slug.cell == (end_b ? tube.cells.size() - 1 : 0) || world_.meta(last).volume > 0.0 || there.energy != 0 ||
					std::any_of(there.amount.begin(), there.amount.end(), [](int64_t a) { return a != 0; })) {
				continue; // (the row's end cell is taken: what comes in joins it)
			}
			Link probe;
			probe.liquid = (e.phases & phase_bit(Phase::Liquid)) != 0;
			probe.gas = (e.phases & PHASES_GAS) != 0;
			std::array<Stands, 64> stands{};
			const Node &from = g.nodes[static_cast<size_t>(v)];
			const size_t standing = stands_at(from, e.port_b, probe, from.weighed, stands);
			if (standing == 0) {
				continue;
			}
			// (what stands there first, to speak of: a droplet at a port of gas, less than would bridge the bore, is not
			// what comes in; it rides in with the gas)
			size_t first = 0;
			for (size_t k = 0; k < standing; ++k) {
				const Part &part = from.parts[static_cast<size_t>(stands[k].part)];
				const double m3 = stands[k].liquid ? (part.liquid_density > 0.0 ? part.liquid_kg * stands[k].most / part.liquid_density : 0.0)
												   : part.gas.gas * GAS_CONSTANT * part.kelvin / std::max(from.pressure, LEAST);
				if (m3 >= 0.5 * tube.bore * section) {
					first = k;
					break;
				}
			}
			stands[0] = stands[first];
			const Part &gives = from.parts[static_cast<size_t>(stands[0].part)], &has = g.nodes[static_cast<size_t>(slug.node)].parts[0];
			// (an end slug that holds nothing, a void, takes what comes: there is nothing in it to be unlike, and nothing
			// between it and a ghost to say how fast the interface would move)
			const bool nothing = !(has.liquid_kg > 1e-9 * has.liquid_density * has.volume) && !(has.gas.gas * GAS_CONSTANT * has.kelvin > LEAST * has.volume);
			// (Stage 100) A liquid coming to a liquid it is only unlike (the same bore's worth of liquid, warmer or
			// stronger: no interface to speak of) begins a slug of its own while the tube has cells to spare: with its row
			// all but full it joins the end slug, mixing with it. (A thermometer brought from cold water to hot: its stem's
			// thread at the bath's temperature in a twentieth of a second, its bulb's mercury coming in forty kelvin colder,
			// a new slug a step; the row's eight cells taken, nothing more came in, and the bulb, pressed, burst.)
			const auto spans = static_cast<size_t>(std::count_if(tube.cells.begin(), tube.cells.end(), [&](CellId c) { return world_.meta(c).volume > 0.0; }));
			const bool room = spans + 3 <= tube.cells.size();
			ghost[end_b ? 1 : 0] = !nothing && (stands[0].liquid ? !mostly_liquid(has) || (room && slugs_unlike(table, world_.snapshot_cell(gives.id), gives.kelvin, world_.snapshot_cell(has.id), has.kelvin))
															   : mostly_liquid(has));
			if (ghost[end_b ? 1 : 0] && stands[0].liquid) {
				ghost_liquid[end_b ? 1 : 0] = true;
				ghost_wets[end_b ? 1 : 0] = gives.liquid_wets;
			}
		}
		for (const bool end_b : { false, true }) {
			if (!ghost[end_b ? 1 : 0]) {
				continue;
			}
			const Slug near = end_b ? pipe.slugs.back() : pipe.slugs.front();
			const size_t cell = end_b ? tube.cells.size() - 1 : 0;
			const int n = add(tube.cells[cell], false);
			Slug born;
			born.node = n;
			born.cell = cell;
			born.from = born.to = born.middle = end_b ? length : 0.0;
			born.z = tube.path.height(born.middle);
			born.ends = ghost_liquid[end_b ? 1 : 0];
			born.wets = ghost_wets[end_b ? 1 : 0];
			Node &node = g.nodes[static_cast<size_t>(n)];
			node.slug = node.ghost = true;
			node.height = born.z;
			node.slack = 0.5e-10 * tube.volume();
			node.pressure = std::clamp(g.nodes[static_cast<size_t>(near.node)].pressure + near.weight * GRAVITY * (near.z - born.z), LEAST, MOST);
			if (end_b) {
				pipe.slugs.push_back(born);
			} else {
				pipe.slugs.insert(pipe.slugs.begin(), born);
			}
		}
		for (size_t k = 0; k + 1 < pipe.slugs.size(); ++k) {
			const Slug &a = pipe.slugs[k], &b = pipe.slugs[k + 1];
			Face f;
			f.pipe = p;
			f.slug = k;
			f.a = a.node;
			f.b = b.node;
			const double s = a.to, z = tube.path.height(s), slope = tube.path.tangent(s).z;
			f.toward_b = { stretch(a.middle, s, true, false, true), stretch(s, b.middle, true, false, true) };
			f.toward_a = { stretch(a.middle, s, false, false, true), stretch(s, b.middle, false, false, true) };
			f.density = { a.density, b.density };
			f.viscosity = { a.viscosity, b.viscosity };
			f.head_a = a.weight * GRAVITY * (z - a.z);
			f.head_b = b.weight * GRAVITY * (b.z - z);
			// what a move toward b adds to each head: the interface's rise, less half its slug's middle's
			f.give_a = a.weight * GRAVITY * (slope - 0.5 * tube.path.tangent(a.middle).z) / section;
			f.give_b = b.weight * GRAVITY * (0.5 * tube.path.tangent(b.middle).z - slope) / section;
			if (f.give_a + f.give_b < 0.0) {
				f.give_a = f.give_b = 0.0; // (the heavier over the lighter: nothing of it holds the move back)
			}
			// (Stage 100, GAME_SPEC §6: a liquid's end pulls) Young and Laplace's step where a liquid ends against a gas or
			// a void, for a meniscus that is a cap of a sphere in the bore: 4 sigma cos(theta) / D, toward what is no liquid
			// (none between two liquids, nor between two that are none)
			f.pull = a.ends == b.ends ? 0.0 : (a.ends ? a.wets : -b.wets) * 4.0 / tube.bore;
			g.faces.push_back(std::move(f));
			for (const int n : { g.faces.back().a, g.faces.back().b }) {
				if (g.nodes[static_cast<size_t>(n)].ghost) {
					g.nodes[static_cast<size_t>(n)].face = static_cast<int>(g.faces.size() - 1);
				}
			}
		}
		for (const bool end_b : { false, true }) {
			if (vessel[end_b ? 1 : 0] < 0) {
				continue;
			}
			const bool born = ghost[end_b ? 1 : 0];
			const EdgeId end = end_b ? tube.end_b : tube.end_a;
			const Edge &e = edges[static_cast<size_t>(end.index)];
			// the end slug (behind what is being born, where something is)
			const Slug &slug = end_b ? pipe.slugs[pipe.slugs.size() - (born ? 2 : 1)] : pipe.slugs[born ? 1 : 0];
			Link link;
			link.edge = static_cast<size_t>(end.index);
			link.conduit = e.conduit;
			link.port_a = 0.0;
			link.port_b = e.port_b;
			link.liquid = (e.phases & phase_bit(Phase::Liquid)) != 0;
			link.dissolved = (e.phases & phase_bit(Phase::Aqueous)) != 0;
			link.gas = (e.phases & PHASES_GAS) != 0;
			link.a = slug.node;
			link.b = vessel[end_b ? 1 : 0];
			link.out_only = born;
			link.heads = g.nodes[static_cast<size_t>(link.a)].weighed && g.nodes[static_cast<size_t>(link.b)].weighed;
			link.pipe = static_cast<int>(p);
			link.end_b = end_b;
			link.in = end_b ? stretch(slug.middle, length, false, false) : stretch(0.0, slug.middle, true, false);
			link.out = end_b ? stretch(slug.middle, length, true, true) : stretch(0.0, slug.middle, false, true);
			// what comes in at this end moves the slug's middle half as far along, away from the end
			link.sag = std::max((end_b ? -0.5 : 0.5) * tube.path.tangent(slug.middle).z / section, 0.0);
			link.column = slug.weight;
			link.mouth_z = tube.path.height(end_b ? length : 0.0);
			if (born) {
				// what comes in: through the tube's mouth alone into the ghost (its contraction; no length yet)
				Link in = link;
				in.a = (end_b ? pipe.slugs.back() : pipe.slugs.front()).node;
				in.out_only = false;
				in.in = end_b ? stretch(length, length, false, false) : stretch(0.0, 0.0, true, false);
				in.out = in.in;
				in.sag = 0.0;
				in.column = 0.0;
				in.heads = g.nodes[static_cast<size_t>(in.a)].weighed && g.nodes[static_cast<size_t>(in.b)].weighed;
				g.links.push_back(std::move(in));
				g.nodes[static_cast<size_t>(g.links.back().a)].inlet = static_cast<int>(g.links.size() - 1);
			}
			g.links.push_back(std::move(link));
		}
		g.pipes.push_back(std::move(pipe));
	}
	for (const Node &node : g.nodes) {
		for (const Part &part : node.parts) {
			if (!part.content.known) {
				return false; // (a species with no thermodynamic data: no state to close)
			}
		}
	}
	// (Stage 100) Where a solve begins. A node's pressure begins as its state's. But a vessel or a slug of liquid with
	// no gas in it, warmed a little at the span it had, stands megapascals from where it will (mercury 4.5 MPa a
	// kelvin, water 0.6): far out where the flows are turbulent, a step back by the slopes there overshoots to
	// nothing, and the node is taken for a void and held. Cooled a little, it has room to spare and stands at
	// nothing, where no slope says anything. (A thermometer's bulb and the slugs of its thread, warming in a bath:
	// 2654 solves left short in 4200 steps; cooling in one, every third.) Such a node begins instead where it would
	// rest against a neighbour that gives (one with a gas in it, a span with nothing in it, or an end at the room's
	// pressure): across an interface by its rest, P_a - head_a = P_b + head_b - pull; across a tube's end or a conduit
	// at its neighbour's own pressure; those that give first, then outward from them. With no such neighbour it begins
	// as before.
	{
		std::vector<char> placed(g.nodes.size(), 0);
		for (size_t i = 0; i < g.nodes.size(); ++i) {
			const Node &node = g.nodes[i];
			double gas = 0.0;
			bool nothing = true;
			for (const Part &part : node.parts) {
				gas += part.gas_kg;
				nothing = nothing && none(part.content);
			}
			placed[i] = node.fixed || gas > 0.0 || nothing ? 1 : 0; // (it gives)
		}
		const auto ghost = [&](int n) { return g.nodes[static_cast<size_t>(n)].ghost; };
		for (bool went = true; went;) {
			went = false;
			for (const Face &f : g.faces) {
				if (ghost(f.a) || ghost(f.b)) {
					continue;
				}
				Node &a = g.nodes[static_cast<size_t>(f.a)], &b = g.nodes[static_cast<size_t>(f.b)];
				char &has_a = placed[static_cast<size_t>(f.a)], &has_b = placed[static_cast<size_t>(f.b)];
				if (has_a && !has_b) {
					b.pressure = std::clamp(a.pressure - f.head_a - f.head_b + f.pull, LEAST, MOST);
					has_b = 1;
					went = true;
				} else if (has_b && !has_a) {
					a.pressure = std::clamp(b.pressure + f.head_b + f.head_a - f.pull, LEAST, MOST);
					has_a = 1;
					went = true;
				}
			}
			for (const Link &link : g.links) {
				if (link.a < 0 || link.b < 0 || ghost(link.a) || ghost(link.b)) {
					continue;
				}
				char &has_a = placed[static_cast<size_t>(link.a)], &has_b = placed[static_cast<size_t>(link.b)];
				if (has_a != has_b) {
					(has_a ? g.nodes[static_cast<size_t>(link.b)] : g.nodes[static_cast<size_t>(link.a)]).pressure = (has_a ? g.nodes[static_cast<size_t>(link.a)] : g.nodes[static_cast<size_t>(link.b)]).pressure;
					has_a = has_b = 1;
					went = true;
				}
			}
		}
	}
	// (Stage 100) And how finely a liquid node's volume is told: no finer than a quantum of the liquid it holds, which
	// is what a step applied moves (amounts are whole). A slug of a fine tube was held to a fraction of that (a
	// thermometer's stem, 14 mm^3: 2e-18 m^3, where a quantum of mercury is 1.5e-17): Newton stood a few tolerances
	// off, the residuals no smoother than that, and every span went on to the nested solve and to shorter steps (a
	// minute's cooling: 7816 steps). (A gas's quantum is a thousand times the larger, and a node that holds a gas
	// gives: it is held as it was, so that a tube's slugs fill it as finely as V4 asks and a mouth at rest lets
	// nothing by.)
	for (Node &node : g.nodes) {
		if (node.fixed || node.ghost || node.parts.empty()) {
			continue;
		}
		const CellState &state = world_.snapshot_cell(node.top);
		const double kelvin = node.parts[0].kelvin;
		double grain = 0.0;
		bool gas = false;
		for (size_t s = state.amount.first(); s < state.amount.size() && kelvin > 0.0; s = state.amount.after(s)) {
			if (state.amount[s] <= 0) {
				continue;
			}
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			gas = gas || def.phase == Phase::Gas;
			if (def.phase == Phase::Liquid) {
				grain = std::max(grain, MOL_PER_QUANTUM * molar_volume_at(table, def, kelvin));
			}
		}
		node.slack += gas ? 0.0 : grain;
	}
	// (Stage 95) A span taken in its two halves in turn: each with the slugs there are as it begins (one born at a
	// tube's end in the first is a node of the second) and each tube put in order before it (what was born a trace
	// rides in its neighbour); a plunger moving in each from where it stands. Down to an eighth of the step.
	// (Stage 132) and no more than HALVINGS_MOST halvings in a step: a guided step of seconds whose spans close at no
	// length was halved to an eighth of 1/60 s everywhere, 2,047 halvings and 2,048 misses (a thermometer's mercury:
	// two minutes for one step); a rescue where one part of a span is hard halves as finely as before. A step that missed
	// has the guide take the next shorter (Lab's guide).
	const bool may_halve = !g.last; // (Stage 116: as g.last)
	const auto halves = [&]() {
		++closure_halved_;
		const double half = 0.5 * g.seconds;
		const auto with_slugs = [&]() {
			std::vector<CellId> all = tops;
			for (const int index : tubes) {
				for (const CellId cell : world_.tubes()[static_cast<size_t>(index)].cells) {
					if (world_.meta(cell).volume > 0.0 && std::find(all.begin(), all.end(), cell) == all.end()) {
						all.push_back(cell);
					}
				}
			}
			all.erase(std::remove_if(all.begin(), all.end(), [&](CellId cell) { return world_.meta(cell).tube >= 0 && !(world_.meta(cell).volume > 0.0); }), all.end());
			return all;
		};
		const auto tend = [&]() {
			const Process was = process_;
			process_ = Process::Column;
			for (const int index : tubes) {
				tend_tube(index);
				sweep_tube(index);
			}
			process_ = was;
		};
		tend();
		const bool first = close_group(with_slugs(), conduits, touched, tubes, half, g.until - half);
		tend();
		const bool second = close_group(with_slugs(), conduits, touched, tubes, half, g.until);
		return first || second;
	};
	const uint64_t missed = closure_misses_;
	if (!close_pressures(g)) {
		// The span could not be closed (hands that jerk, a port run dry: a residual flat or broken where the solve
		// stands): over a short enough span little moves and each solve begins next to its answer. At an eighth of the
		// step it is a miss.
		if (closure_misses_ > missed && may_halve) {
			closure_misses_ = missed;
			return halves();
		}
		return false;
	}
	if (!evaluate(g, true)) {
		return false;
	}
	// A slug emptied whole before the span is out: what leaves a tube is its end slug, then what lies behind it. The
	// span in halves gives the rest of it its time (else a tube could pass no more than it holds a step, and a hand
	// that pushes more through it would press its syringe to pressures no syringe sees).
	if (may_halve) {
		for (const Crossing &x : g.crossings) {
			if (g.nodes[static_cast<size_t>(x.from)].slug && !x.beside && x.share >= 1.0 - 1e-12 && x.seconds < g.seconds * (1.0 - 1e-6)) {
				return halves();
			}
		}
	}
	for (const Node &node : g.nodes) {
		for (const Part &part : node.parts) {
			if (!node.fixed) {
				touched.push_back(part.id);
			}
		}
	}
	bool applied = false;
	// each plunger's move, its hand's work with it (W1)
	for (const Node &node : g.nodes) {
		if (!node.piston) {
			continue;
		}
		const Process was = process_;
		process_ = Process::Work;
		const double joule = g.load * (node.mv.force * node.mv.dv / node.p.area - node.worked_before);
		const int64_t whole = std::llround(joule / JOULE_PER_QUANTUM);
		bool ok = true;
		if (whole != 0) {
			const Edge &e = edges[static_cast<size_t>(node.p.work.index)];
			const Refusal refused = transfer(node.p.work, e.a == node.top ? e.b : e.a, {}, Energy{ whole });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			ok = refused == Refusal::None;
		}
		if (ok) {
			const Refusal refused = world_.move_piston(node.top, node.whole + node.grown, node.mv.force, node.pressure, static_cast<double>(whole) * JOULE_PER_QUANTUM);
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			thermal_valid_[static_cast<size_t>(node.top.index)] = 0;
			applied = applied || whole != 0 || node.grown != 0.0;
		}
		process_ = was;
	}
	// each crossing, from the highest pressure down: up its giver's layers with its volume (Stage 88), then across
	for (const Crossing &x : g.crossings) {
		const Link &link = g.links[x.link];
		Node &from = g.nodes[static_cast<size_t>(x.from)], &to = g.nodes[static_cast<size_t>(x.to)];
		const Part &part = from.parts[static_cast<size_t>(x.part)];
		std::vector<SpeciesAmount> amounts;
		const CellState &now = world_.snapshot_cell(part.id);
		// (Stage 256) each species' share to its nearest quantum, so what stays keeps what crosses' composition (a
		// syringe pushed all but empty kept the floor's remainder of every ion: one of water's own of each in two
		// quanta of its water, a solution far past the activity model's range that no solve could settle); then the
		// most plentiful gives back what that rounding took past the share's mass (F1: no more than the law passes)
		double budget = 0.0, mass = 0.0;
		size_t most = 0;
		for (const SpeciesAmount &a : x.liquid ? part.liquid_amounts : part.gas_amounts) {
			if (x.liquid && !link.dissolved && table.species(a.species).phase == Phase::Aqueous) {
				continue;
			}
			const int64_t there = now.amount[static_cast<size_t>(a.species.index)];
			const double quantum_kg = MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(a.species)) * 1e-9;
			const int64_t n = std::min(there, x.share >= 1.0 ? a.amount.quanta : static_cast<int64_t>(std::llround(static_cast<double>(a.amount.quanta) * x.share)));
			budget += static_cast<double>(a.amount.quanta) * std::min(x.share, 1.0) * quantum_kg;
			if (n > 0) {
				mass += static_cast<double>(n) * quantum_kg;
				most = amounts.empty() || n > amounts[most].amount.quanta ? amounts.size() : most;
				amounts.push_back(SpeciesAmount{ a.species, Amount{ n } });
			}
		}
		if (x.share < 1.0 && mass > budget && !amounts.empty()) {
			const double each = MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(amounts[most].species)) * 1e-9;
			const auto back = static_cast<int64_t>(std::ceil((mass - budget) / each));
			amounts[most].amount.quanta -= std::min(back, amounts[most].amount.quanta);
			std::erase_if(amounts, [](const SpeciesAmount &a) { return a.amount.quanta == 0; });
		}
		neutral_part(table, amounts);
		if (amounts.empty()) {
			continue;
		}
		const Content leaves = content_of(table, amounts);
		const Held held = held_at(table, leaves, x.kelvin, x.at_pa, g.room);
		const Energy carried{ std::llround(held.enthalpy / JOULE_PER_QUANTUM) };
		bool ok = true;
		if (x.part > 0) {
			const double over = world_.meta(part.id).pressed ? x.at_pa - g.room : 0.0;
			const Energy lifted{ std::llround((held.enthalpy - over * held.volume) / JOULE_PER_QUANTUM) };
			for (int k = x.part; k > 0 && ok; k = from.over[static_cast<size_t>(k)]) { // (up its own side: Stage 112)
				const Refusal refused = transfer(from.up[static_cast<size_t>(k) - 1], from.parts[static_cast<size_t>(k)].id, amounts, lifted);
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
				ok = refused == Refusal::None;
			}
			if (ok) {
				lift_volume(part.id, from.top, held.volume);
			}
		}
		if (!ok) {
			continue;
		}
		// (Stage 95) at a tube's end the edge is the row's end cell's: what leaves the end slug hops down the row to it,
		// through the cells that hold nothing, before it crosses
		const Tube *tube = link.pipe >= 0 ? &world_.tubes()[static_cast<size_t>(g.pipes[static_cast<size_t>(link.pipe)].tube)] : nullptr;
		const CellId port = tube != nullptr ? (link.end_b ? tube->cells.back() : tube->cells.front()) : CellId{};
		const auto hop = [&](CellId from_cell, CellId to_cell, Energy energy) {
			// along the runs between two cells of the row
			size_t at = 0, to_at = 0;
			for (size_t k = 0; k < tube->cells.size(); ++k) {
				at = tube->cells[k] == from_cell ? k : at;
				to_at = tube->cells[k] == to_cell ? k : to_at;
			}
			bool went = true;
			while (at != to_at && went) {
				const size_t next = at < to_at ? at + 1 : at - 1;
				const Refusal hopped = transfer(tube->runs[std::min(at, next)], tube->cells[at], amounts, energy);
				CHEM_ASSERT(hopped == Refusal::None, refusal_text(hopped));
				went = hopped == Refusal::None;
				at = next;
			}
			return went;
		};
		const bool out_of_tube = tube != nullptr && x.from == link.a;
		if (out_of_tube && !hop(from.top, port, carried)) {
			continue;
		}
		const CellId giver = out_of_tube ? port : from.top, taker = tube != nullptr && !out_of_tube ? port : to.top;
		const Refusal refused = transfer(EdgeId{ static_cast<int32_t>(link.edge) }, giver, amounts, carried);
		CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		if (refused != Refusal::None) {
			continue;
		}
		world_.mark_crossing();
		double kg = 0.0;
		for (const SpeciesAmount &a : amounts) {
			kg += static_cast<double>(a.amount.quanta) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(a.species)) * 1e-9;
		}
		// (Stage 94) what gravity gives it falling from its giver's surface to its taker's, or takes lifting it
		const int64_t weight = x.fall != 0.0 ? std::llround(kg * GRAVITY * x.fall / JOULE_PER_QUANTUM) : 0;
		if (weight != 0) {
			const EdgeId gravity = world_.gravity_edge(taker);
			const Process was = process_;
			process_ = Process::Work;
			const Refusal weighed = gravity.index >= 0 ? transfer(gravity, world_.gravity_cell(), {}, Energy{ weight }) : Refusal::UnknownEdge;
			CHEM_ASSERT(weighed == Refusal::None, refusal_text(weighed));
			process_ = was;
		}
		if (tube != nullptr && !out_of_tube) {
			hop(port, to.top, Energy{ carried.quanta + weight }); // (into the tube: up the row to its end slug, with what gravity gave it)
		}
		Crossed row{ EdgeId{ static_cast<int32_t>(link.edge) }, giver, taker, x.from_pa, x.to_pa, x.kelvin, kg, x.rate, x.seconds, carried.quanta, x.liquid,
			x.liquid ? part.liquid_density : part.gas_molar, x.liquid ? part.liquid_viscosity : part.gas_viscosity, x.liquid ? 0.0 : part.gas_gamma, part.kelvin };
		if (tube != nullptr) {
			row.tube = true;
			row.stretch = out_of_tube ? link.out : link.in;
		}
		row.at_pa = x.at_pa;
		row.give = x.give;
		row.fall = x.fall;
		row.drive = x.drive;
		row.weight = weight;
		crossed_.push_back(row);
		applied = true;
	}
	// (Stage 95) each interface's move: the work across it from the slug it leaves room in to the one it takes it of,
	// along the row between them; each half's weight's work from gravity; then every slug's span
	// (a ghost nothing came to has not moved: what its interface was solved to have moved, within its residual's
	// slack, is taken as none, and its neighbour keeps that span)
	std::vector<double> undone(g.nodes.size(), 0.0);
	for (const Face &f : g.faces) {
		const Node &fa = g.nodes[static_cast<size_t>(f.a)], &fb = g.nodes[static_cast<size_t>(f.b)];
		if ((fa.ghost && none(fa.in)) || (fb.ghost && none(fb.in))) {
			undone[static_cast<size_t>(f.a)] -= f.moved;
			undone[static_cast<size_t>(f.b)] += f.moved;
		}
	}
	// (Stage 100) a void: a slug's span with nothing in it, as it stands in the world now
	const auto is_void = [&](const Node &node) {
		const CellState &state = world_.snapshot_cell(node.top);
		return node.slug && !node.ghost && std::all_of(state.amount.begin(), state.amount.end(), [](int64_t a) { return a == 0; });
	};
	for (const Face &f : g.faces) {
		const Node &fa = g.nodes[static_cast<size_t>(f.a)], &fb = g.nodes[static_cast<size_t>(f.b)];
		if ((fa.ghost && none(fa.in)) || (fb.ghost && none(fb.in))) {
			continue;
		}
		if (f.moved == 0.0) {
			continue;
		}
		const Pipe &pipe = g.pipes[f.pipe];
		const Tube &tube = world_.tubes()[static_cast<size_t>(pipe.tube)];
		const Node &a = g.nodes[static_cast<size_t>(f.a)], &b = g.nodes[static_cast<size_t>(f.b)];
		const Process was = process_;
		process_ = Process::Work;
		Slid row;
		row.tube = pipe.tube;
		row.a = a.top;
		row.b = b.top;
		row.pa = a.pressure;
		row.pb = b.pressure;
		row.head_a = f.head_a;
		row.head_b = f.head_b;
		row.give_a = f.give_a;
		row.give_b = f.give_b;
		row.pull = f.pull;
		row.volume = f.moved;
		row.seconds = g.seconds;
		const bool forward = f.moved > 0.0;
		row.stretch_a = (forward ? f.toward_b : f.toward_a)[0];
		row.stretch_b = (forward ? f.toward_b : f.toward_a)[1];
		row.density_a = f.density[0];
		row.viscosity_a = f.viscosity[0];
		row.density_b = f.density[1];
		row.viscosity_b = f.viscosity[1];
		row.work = std::llround((f.star - g.room) * f.moved / JOULE_PER_QUANTUM);
		// (Stage 100) the surface's work, to the slug `b`: the pull over the volume moved
		row.surface = std::llround(f.pull * f.moved / JOULE_PER_QUANTUM);
		// (Stage 100) Next to a void the work is what leaves the void holding what its span and its pressure give it, E =
		// (P_atm - P) V, to the quantum: the same work, counted from what the void holds and not from the move (with
		// what the surface gives it, where it is the slug the surface gives to). (A thermometer's thread in a bore of 0.3
		// mm creeps a tenth of a micrometre a step, a move worth less than half a quantum: rounded by itself it was no
		// work at all, step after step, while the void's span went on shrinking: T3 at its ninth step; and a void left
		// its quanta as its span grew would have stood at a pressure of its own that nothing had put there.)
		for (const bool second : { false, true }) {
			const Node &empty = second ? b : a;
			if (is_void(empty)) {
				const double span = std::max(empty.whole + empty.grown + undone[static_cast<size_t>(second ? f.b : f.a)], 0.0);
				const int64_t owed = std::llround((g.room - empty.pressure) * span / JOULE_PER_QUANTUM) - world_.snapshot_cell(empty.top).energy;
				row.work = second ? owed - row.surface : -owed;
				break;
			}
		}
		if (row.work != 0) {
			for (size_t k = pipe.slugs[f.slug].cell; k < pipe.slugs[f.slug + 1].cell; ++k) {
				const Refusal refused = work(tube.runs[k], tube.cells[k], Energy{ row.work });
				CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
			}
		}
		row.weight_a = std::llround(-(f.head_a + f.give_a * f.moved) * f.moved / JOULE_PER_QUANTUM);
		row.weight_b = std::llround(-(f.head_b + f.give_b * f.moved) * f.moved / JOULE_PER_QUANTUM);
		for (const auto &[cell, weight] : { std::pair{ a.top, row.weight_a }, std::pair{ b.top, row.weight_b } }) {
			if (weight != 0) {
				const EdgeId gravity = world_.gravity_edge(cell);
				const Refusal weighed = gravity.index >= 0 ? transfer(gravity, world_.gravity_cell(), {}, Energy{ weight }) : Refusal::UnknownEdge;
				CHEM_ASSERT(weighed == Refusal::None, refusal_text(weighed));
			}
		}
		if (row.surface != 0) {
			const EdgeId surface = world_.surface_edge(b.top);
			const Refusal wetted = surface.index >= 0 ? transfer(surface, world_.surface_cell(), {}, Energy{ row.surface }) : Refusal::UnknownEdge;
			CHEM_ASSERT(wetted == Refusal::None, refusal_text(wetted));
		}
		process_ = was;
		slid_.push_back(std::move(row));
		applied = true;
	}
	for (size_t i = 0; i < g.nodes.size(); ++i) {
		const Node &node = g.nodes[i];
		if (node.slug && !node.fixed && !(node.ghost && none(node.in))) { // (a ghost nothing came to stays as it is)
			const Refusal refused = world_.resize_slug(node.top, std::max(node.whole + node.grown + undone[i], 0.0));
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
	}
	// (Stage 100) A slug left shorter than half its bore is no slug of its own (GAME_SPEC §6: put in order along the
	// path): it rides in its neighbour, and at once, not at the next step's ordering. A slug is closed to a share of its
	// TUBE's volume, and what leaves one is counted down to whole quanta: a slug pushed out to its last quantum of water
	// (a plunger's move, taken as far as it closes) was left a span a hundredth too small for that quantum, and no
	// state at the step's end (V2, T3); so was a liquid creeping in at a tube's mouth by the quantum, under its own
	// pull and all but in balance.
	for (const Pipe &pipe : g.pipes) {
		const Tube &tube = world_.tubes()[static_cast<size_t>(pipe.tube)];
		const double trace = 0.5 * tube.bore * tube.section();
		const auto is_slug = [&](size_t k) {
			const CellState &state = world_.snapshot_cell(tube.cells[k]);
			return world_.meta(tube.cells[k]).volume > 0.0 || std::any_of(state.amount.begin(), state.amount.end(), [](int64_t a) { return a != 0; });
		};
		for (size_t k = 0; k < tube.cells.size(); ++k) {
			const double span = world_.meta(tube.cells[k]).volume;
			if (!is_slug(k) || !(span < trace)) {
				continue;
			}
			// its neighbour along the row: the slug before it, else the one after
			size_t to = tube.cells.size();
			for (size_t j = k; j-- > 0 && to == tube.cells.size();) {
				to = is_slug(j) ? j : to;
			}
			for (size_t j = k + 1; j < tube.cells.size() && to == tube.cells.size(); ++j) {
				to = is_slug(j) ? j : to;
			}
			if (to == tube.cells.size()) {
				continue;
			}
			const CellState holds = world_.snapshot_cell(tube.cells[k]);
			std::vector<SpeciesAmount> all;
			for (size_t sp = holds.amount.first(); sp < holds.amount.size(); sp = holds.amount.after(sp)) {
				if (holds.amount[sp] > 0) {
					all.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(sp) }, Amount{ holds.amount[sp] } });
				}
			}
			bool went = true;
			for (size_t at = k; at != to && went;) {
				const size_t next = at < to ? at + 1 : at - 1;
				const EdgeId run = tube.runs[std::min(at, next)];
				const Refusal hopped = all.empty() ? (holds.energy != 0 ? work(run, tube.cells[at], Energy{ holds.energy }) : Refusal::None) : transfer(run, tube.cells[at], all, Energy{ holds.energy });
				CHEM_ASSERT(hopped == Refusal::None, refusal_text(hopped));
				went = hopped == Refusal::None;
				at = next;
			}
			if (went) {
				const Refusal grew = world_.resize_slug(tube.cells[to], world_.meta(tube.cells[to]).volume + span), shrank = world_.resize_slug(tube.cells[k], 0.0);
				CHEM_ASSERT(grew == Refusal::None && shrank == Refusal::None, "a slug's span");
				thermal_valid_[static_cast<size_t>(tube.cells[to].index)] = 0;
				thermal_valid_[static_cast<size_t>(tube.cells[k].index)] = 0;
			}
		}
	}
	// a cell of the row that has no span and holds nothing is no slug: what the moves' rounding left it of energy (a
	// quantum or two) goes to the nearest slug along the row, as work
	for (const Pipe &pipe : g.pipes) {
		sweep_tube(pipe.tube);
	}
	// each vessel sized: the pressure found, its layers at it
	for (const Node &node : g.nodes) {
		if (node.fixed) {
			continue;
		}
		if (const Column *col = column_of(node.top); col != nullptr && size_vessel(*col)) {
			applied = true;
		}
		for (const Part &part : node.parts) {
			thermal_valid_[static_cast<size_t>(part.id.index)] = 0;
		}
	}
	return applied;
}

} // namespace chem
