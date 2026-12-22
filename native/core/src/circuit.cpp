// Cells and circuits (GAME_SPEC §9, Stage 110): each circuit's current over a step. The electrodes touch the layers
// their rods stand in; the circuit's potentials are solved at the state as it is (Newton on the node potentials, every
// branch passing more current at more voltage); then its half-reactions, its ions' migration by their transport
// numbers and its energy are applied at once through the third primitive (World::conduct), in whole quanta.
#include "chem/circuit.hpp"
#include "chem/math.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <numeric>
#include <vector>

namespace chem {

namespace {

// a circuit's carries: past the eight processes of a step's flows (Simulation::carry_key)
constexpr auto CIRCUIT = static_cast<Process>(8);
// (design) a rod's heat across the liquid's film to it, W/(m^2 K): natural convection at a small vertical cylinder in water
constexpr double ROD_FILM = 300.0;
// the solve's tolerance on each node's currents, A, and its most rounds
constexpr double CURRENT_TOLERANCE = 1e-12;
constexpr double CURRENT_SHARE = 1e-10; // (Stage 155) and its share of the largest branch's current
constexpr double CURRENT_STALLED = 1e-8; // (Stage 155) a stalled solve's taken within this share of it
constexpr int NEWTON_ROUNDS = 100;
// (Stage 151) the Newton step's floor of conductance on each node, S: its direction only (the residual is the law's)
constexpr double NEWTON_FLOOR = 1e-9;

struct Branch {
	enum class Kind : uint8_t { Resistor, Interface, Supply, Diode };
	Kind kind = Kind::Resistor;
	size_t p = 0, q = 0; // current from p to q
	double ohms = 0.0, emf = 0.0; // a resistor: (V_p - V_q - emf) / ohms
	double volts = 0.0, amps = 0.0; // a supply, p its positive: -amps tanh((volts - (V_p - V_q)) / (ohms amps))
	double saturation = 0.0, thermal_v = 0.0; // (Stage 140) a diode's junction, p its anode: saturation (e^((V_p - V_q) / thermal_v) - 1)
	// an interface, p its metal's node, q its surface's: its anodic current at eta = V_p - V_q - e_eq
	double e_eq = 0.0, i0 = 0.0, area = 0.0, alpha_c = 0.5, alpha_a = 0.5, limit_c = NO_LIMIT, limit_a = NO_LIMIT, kelvin = 298.15;
	size_t interface = 0; // Conducted::interfaces' index
	size_t segment = 0; // a liquid segment's: Conducted::segments' index + 1 (0: a lead or a meter, or an access)
	bool load = false; // a lead's or a meter's: its heat goes to the room
	size_t liquid_a = 0, liquid_b = 0; // a segment's or an access's cells (nodes' cells), for its heat
};

void interface_law(const Branch &b, double eta, double &i, double &slope) {
	i = interface_current(b.i0, b.alpha_c, b.alpha_a, b.limit_c, b.limit_a, b.kelvin, eta, &slope);
}

double branch_current(const Branch &b, const std::vector<double> &v, double &slope) {
	const double dv = v[b.p] - v[b.q];
	if (b.kind == Branch::Kind::Resistor) {
		slope = 1.0 / b.ohms;
		return (dv - b.emf) / b.ohms;
	}
	if (b.kind == Branch::Kind::Diode) {
		// (Stage 140) Shockley's junction; past 60 thermal voltages its last slope on (a current no cell gives)
		const double x = dv / b.thermal_v, top = 60.0;
		const double e = exp(std::min(x, top));
		slope = b.saturation * e / b.thermal_v;
		return b.saturation * (e - 1.0) + (x > top ? slope * (dv - top * b.thermal_v) : 0.0);
	}
	if (b.kind == Branch::Kind::Supply) {
		// (Stage 139) its constant voltage through its output's resistance, its current held under its limit: the two
		// joined smoothly (tanh: the slope 1/R at its voltage, the current its limit far from it), rising in dv
		const double x = std::clamp((b.volts - dv) / (b.ohms * b.amps), -40.0, 40.0);
		const double e = exp(-2.0 * x), t = (1.0 - e) / (1.0 + e);
		slope = (1.0 - t * t) / b.ohms;
		return -b.amps * t;
	}
	double i = 0.0, s = 0.0;
	interface_law(b, dv - b.e_eq, i, s);
	slope = s * b.area;
	return i * b.area;
}

// a dense linear solve by Gaussian elimination with partial pivoting; false where it is singular
bool solve_dense(std::vector<double> &a, std::vector<double> &rhs, size_t n) {
	for (size_t k = 0; k < n; ++k) {
		size_t pivot = k;
		for (size_t r = k + 1; r < n; ++r) {
			if (std::abs(a[r * n + k]) > std::abs(a[pivot * n + k])) {
				pivot = r;
			}
		}
		if (!(std::abs(a[pivot * n + k]) > 0.0)) {
			return false;
		}
		if (pivot != k) {
			for (size_t c = 0; c < n; ++c) {
				std::swap(a[k * n + c], a[pivot * n + c]);
			}
			std::swap(rhs[k], rhs[pivot]);
		}
		for (size_t r = k + 1; r < n; ++r) {
			const double m = a[r * n + k] / a[k * n + k];
			if (m == 0.0) {
				continue;
			}
			for (size_t c = k; c < n; ++c) {
				a[r * n + c] -= m * a[k * n + c];
			}
			rhs[r] -= m * rhs[k];
		}
	}
	for (size_t k = n; k-- > 0;) {
		double s = rhs[k];
		for (size_t c = k + 1; c < n; ++c) {
			s -= a[k * n + c] * rhs[c];
		}
		rhs[k] = s / a[k * n + k];
	}
	return true;
}

bool holds_liquid(const SpeciesTable &table, const CellState &cell) {
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] > 0 && !d.wall && d.phase == Phase::Liquid) {
			return true;
		}
	}
	return false;
}

struct UnionFind {
	std::vector<size_t> up;
	explicit UnionFind(size_t n) : up(n) { std::iota(up.begin(), up.end(), size_t{ 0 }); }
	size_t root(size_t k) {
		while (up[k] != k) {
			up[k] = up[up[k]];
			k = up[k];
		}
		return k;
	}
	void join(size_t a, size_t b) {
		const size_t x = root(a), y = root(b);
		up[std::max(x, y)] = std::min(x, y);
	}
};

} // namespace

// an electron on the hydrogen scale (GAME_SPEC §9): half a hydrogen molecule less a hydrogen ion, each at its
// standard state and `kelvin`, its Gibbs energy (J/mol; `enthalpy` its enthalpy); nought in a table without them
double electron_gibbs(const SpeciesTable &table, double kelvin, double *enthalpy) {
	const SpeciesId h2 = table.find("hydrogen"), proton = table.find("hydrogen_ion");
	if (enthalpy != nullptr) {
		*enthalpy = 0.0;
	}
	if (!table.has(h2) || !table.has(proton) || !table.species(h2).has_thermo || !table.species(proton).has_thermo) {
		return 0.0;
	}
	const double ln_t = log(kelvin / T0);
	const auto h_of = [&](const SpeciesDef &d) { return d.hf + d.cp * (kelvin - T0); };
	const auto g_of = [&](const SpeciesDef &d) { return h_of(d) - kelvin * (d.s0 + d.cp * ln_t); };
	const SpeciesDef &a = table.species(h2), &b = table.species(proton);
	if (enthalpy != nullptr) {
		*enthalpy = 0.5 * h_of(a) - h_of(b);
	}
	return 0.5 * g_of(a) - g_of(b);
}

double interface_current(double i0, double alpha_c, double alpha_a, double limit_c, double limit_a, double kelvin, double eta, double *slope) {
	const double f = FARADAY / (GAS_CONSTANT * kelvin);
	const double xa = std::clamp(alpha_a * f * eta, -300.0, 300.0), xc = std::clamp(-alpha_c * f * eta, -300.0, 300.0);
	// each way capped by i0 over its limit. A way blocked (its limit nought) runs nothing, and leaves the other nothing
	// past the equilibrium on its side: the other's exponential less one, nought beyond (J2: never against eta)
	const bool open_a = limit_a > 0.0, open_c = limit_c > 0.0;
	const double ea = open_a ? exp(xa) : 0.0, ec = open_c ? exp(xc) : 0.0;
	const double ca = open_a ? i0 / limit_a : 0.0, cc = open_c ? i0 / limit_c : 0.0;
	double n = ea - ec, dn = alpha_a * f * ea + alpha_c * f * ec;
	if (!open_a || !open_c) {
		const double a_part = open_a && eta > 0.0 ? ea - 1.0 : 0.0, c_part = open_c && eta < 0.0 ? ec - 1.0 : 0.0;
		n = a_part - c_part;
		dn = (open_a && eta > 0.0 ? alpha_a * f * ea : 0.0) + (open_c && eta < 0.0 ? alpha_c * f * ec : 0.0);
	}
	const double d = 1.0 + ca * ea + cc * ec;
	if (slope != nullptr) {
		const double dd = ca * alpha_a * f * ea - cc * alpha_c * f * ec;
		*slope = i0 * (dn * d - n * dd) / (d * d);
	}
	return i0 * n / d;
}

// (Stage 744; Stage 110's and 139's, from Simulation::conduct) a couple's equilibrium potential: the half-reaction's
// affinity as a reduction over n F (an ion it needs that is not there taken at a quantum: a trace; Stage 139: a gas it
// makes or takes as a bubble of it alone, at the cell's pressure: where an electrode makes a gas it forms as bubbles on
// it); its exchange current the sum of its paths', each in its own solution
bool couple_at(const SpeciesTable &table, const CellState &cell, const CoupleKinetics &couple, double kelvin, const CellMeta *meta, double &e_eq, double &i0, CellState *probe_out, double floor) {
	const HalfReaction &half = table.electrodes().halves()[static_cast<size_t>(couple.half)];
	CellState probe = cell;
	SpeciesId ion;
	bool gas = false;
	for (const Term &t : half.terms()) {
		const SpeciesDef &d = table.species(t.species);
		if (d.phase == Phase::Aqueous) {
			probe.amount[static_cast<size_t>(t.species.index)] = std::max<int64_t>(probe.amount[static_cast<size_t>(t.species.index)], 1);
			ion = t.nu < 0 && ion.index < 0 ? t.species : ion;
		}
		gas = gas || d.phase == Phase::Gas;
	}
	if (gas) {
		for (size_t s = probe.amount.first(); s < probe.amount.size(); s = probe.amount.after(s)) {
			if (table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
				probe.amount[s] = 0;
			}
		}
		for (const Term &t : half.terms()) {
			if (table.species(t.species).phase == Phase::Gas) {
				probe.amount[static_cast<size_t>(t.species.index)] = std::max<int64_t>(cell.amount[static_cast<size_t>(t.species.index)], 1);
			}
		}
	}
	bool defined = false;
	const double a = affinity(table, probe, half.terms(), kelvin, defined, meta);
	if (!defined || !(a - a == 0.0)) {
		return false;
	}
	// (the electrons, reactants of the reduction, on the hydrogen scale)
	const double n = static_cast<double>(half.electrons());
	e_eq = (a + n * electron_gibbs(table, kelvin)) / (n * FARADAY);
	const double m = ion.index >= 0 ? std::max(molality(table, probe, ion), floor) : 1.0;
	i0 = 0.0;
	for (const CouplePath &path : couple.paths) { // (Stage 139) the sum of its paths, each in its own solution
		double one = path.i0 * pow(m / path.molal, path.order);
		if (path.with.index >= 0) {
			one *= pow(std::max(molality(table, probe, path.with), 0.0) / path.with_molal, path.with_order);
		}
		if (path.activation != 0.0) { // (Stage 744) its activation enthalpy, from 25 C
			one *= exp(-path.activation / GAS_CONSTANT * (1.0 / kelvin - 1.0 / T0));
		}
		i0 += one;
	}
	if (probe_out != nullptr) {
		*probe_out = std::move(probe);
	}
	return true;
}

// (Stage 744, GAME_SPEC §7 Surface law, §9) a metal alone in its liquid: every couple on its material at its own
// equilibrium potential and exchange current, the metal at the one potential where their currents sum to nought (each
// Butler and Volmer's, unlimited: their sum rises with E, so it lies between the lowest and the highest equilibrium
// potential: bisection to a nanovolt). The metal's own couple (the half its metal is in) there: its anodic current
bool mixed_potential(const SpeciesTable &table, const CellState &cell, int32_t material, double kelvin, const CellMeta *meta, double &potential, double &metal_current, int32_t *electrons) {
	const std::span<const ElectrodeMaterial> materials = table.electrodes().materials();
	if (material < 0 || static_cast<size_t>(material) >= materials.size() || !(kelvin > 0.0)) {
		return false;
	}
	const ElectrodeMaterial &m = materials[static_cast<size_t>(material)];
	struct At {
		double e_eq, i0, alpha_c, alpha_a;
		bool metal;
	};
	std::vector<At> at;
	at.reserve(m.couples.size());
	int32_t n = 0;
	for (const CoupleKinetics &couple : m.couples) {
		double e_eq = 0.0, i0 = 0.0;
		if (!couple_at(table, cell, couple, kelvin, meta, e_eq, i0, nullptr, 0.0)) {
			continue;
		}
		const HalfReaction &half = table.electrodes().halves()[static_cast<size_t>(couple.half)];
		bool metal = false;
		for (const Term &t : half.terms()) {
			metal = metal || t.species == m.metal;
		}
		n = metal ? half.electrons() : n;
		at.push_back({ e_eq, i0, couple.alpha_c, couple.alpha_a, metal });
	}
	if (n == 0) {
		return false; // its own couple not defined here
	}
	const auto sum = [&](double e) {
		double i = 0.0;
		for (const At &c : at) {
			i += interface_current(c.i0, c.alpha_c, c.alpha_a, NO_LIMIT, NO_LIMIT, kelvin, e - c.e_eq);
		}
		return i;
	};
	double lo = at.front().e_eq, hi = lo;
	for (const At &c : at) {
		lo = std::min(lo, c.e_eq);
		hi = std::max(hi, c.e_eq);
	}
	for (int k = 0; k < 80 && hi - lo > 1e-9; ++k) {
		const double mid = 0.5 * (lo + hi);
		(sum(mid) > 0.0 ? hi : lo) = mid;
	}
	potential = 0.5 * (lo + hi);
	metal_current = 0.0;
	for (const At &c : at) {
		metal_current += c.metal ? interface_current(c.i0, c.alpha_c, c.alpha_a, NO_LIMIT, NO_LIMIT, kelvin, potential - c.e_eq) : 0.0;
	}
	if (electrons != nullptr) {
		*electrons = n;
	}
	return true;
}


void Simulation::touch_layers() {
	contacts_.clear();
	const Circuit &circuit = world_.circuit();
	find_columns();
	for (size_t e = 0; e < circuit.electrodes.size(); ++e) {
		const Circuit::Electrode &rod = circuit.electrodes[e];
		if (rod.top.index < 0) {
			continue;
		}
		for (const Column &col : columns_) {
			if (!(col.top == rod.top) || (col.share < 1.0 && col.side != rod.side)) {
				continue;
			}
			const std::vector<Wet> wets = wet_spans(col);
			double surface = 0.0; // (Stage 420) the liquid's surface, the field's depths from it
			for (const Wet &wet : wets) {
				surface = std::max(surface, wet.top);
			}
			for (const Wet &wet : wets) {
				const double h = std::min(wet.top, rod.foot + rod.length) - std::max(wet.bottom, rod.foot);
				if (!(h > 0.0)) {
					continue;
				}
				const CellId layer = wet.cell;
				// its edge: one that joins the rod's cell to the layer and lets nothing through, made once
				EdgeId edge;
				const auto &edges = world_.edges();
				for (const int32_t k : world_.edges_of(rod.cell)) { // (Stage 267: the rod's own, in order)
					const Edge &x = edges[static_cast<size_t>(k)];
					if (x.open && x.phases == PHASES_NONE && !x.side && ((x.a == rod.cell && x.b == layer) || (x.b == rod.cell && x.a == layer))) {
						edge = EdgeId{ k };
						break;
					}
				}
				const double conductance = ROD_FILM * 2.0 * 3.14159265358979323846 * rod.radius * h;
				if (edge.index < 0) {
					if (world_.connect(rod.cell, layer, PHASES_NONE, &edge, conductance) != Refusal::None) {
						continue;
					}
				} else if (world_.edges()[static_cast<size_t>(edge.index)].conductance != conductance) {
					world_.set_conductance(edge, conductance);
				}
				const double middle = 0.5 * (std::min(wet.top, rod.foot + rod.length) + std::max(wet.bottom, rod.foot));
				contacts_.push_back(Contact{ e, layer, edge, h, field_at(world_.meta(col.top), surface - middle) });
			}
		}
	}
}

void Simulation::conduct() {
	const Circuit &circuit = world_.circuit();
	if (circuit.empty()) {
		contacts_.clear();
		return;
	}
	touch_layers();
	// (GAME_SPEC §4.7, Stage 266) an electrode's contact with a layer the circuit is held off in, or along a rod held
	// off, carries nothing: as a switch open there
	std::vector<Contact> contacts;
	for (const Contact &c : contacts_) {
		if (!world_.held_off(Process::Circuit, c.layer) && !(c.edge.index >= 0 && world_.held_off(Process::Circuit, world_.edges()[static_cast<size_t>(c.edge.index)]))) {
			contacts.push_back(c);
		}
	}
	if (contacts.empty()) {
		return;
	}
	touch_ports(); // (a tube's ends under liquid: a salt bridge's)
	const auto port_of = [&](EdgeId edge) -> const Port * {
		for (const Port &p : ports_) {
			if (p.edge == edge) {
				return &p;
			}
		}
		return nullptr;
	};
	// a tube's run between two of its slugs
	const auto run_of = [&](const Edge &e) { return e.tube >= 0 && world_.meta(e.a).tube == e.tube && world_.meta(e.b).tube == e.tube && world_.meta(e.a).volume > 0.0 && world_.meta(e.b).volume > 0.0; };
	const SpeciesTable &table = world_.species();
	const double dt = step_seconds();
	// ---- the nodes: the terminals, the liquid cells the current can pass through, a surface for each interface
	const size_t terminals = static_cast<size_t>(circuit.terminals);
	std::vector<CellId> liquid; // node terminals + k: liquid[k]
	std::map<int32_t, size_t> liquid_node;
	const auto node_of = [&](CellId c) -> size_t {
		const auto it = liquid_node.find(c.index);
		if (it != liquid_node.end()) {
			return it->second;
		}
		liquid.push_back(c);
		return liquid_node[c.index] = terminals + liquid.size() - 1;
	};
	for (const Contact &c : contacts) {
		node_of(c.layer);
	}
	// the liquid's paths: each layer to the one beside or over it while both hold liquid, breadth first
	std::vector<std::pair<EdgeId, std::pair<CellId, CellId>>> paths;
	{
		const auto &edges = world_.edges();
		std::set<int32_t> walked;
		for (size_t k = 0; k < liquid.size(); ++k) { // (liquid grows as it is walked)
			const CellId at = liquid[k];
			for (const int32_t xi : world_.edges_of(at)) { // (Stage 267: its own, in order)
				const auto x = static_cast<size_t>(xi);
				const Edge &e = edges[x];
				if (!e.open || !(e.a == at || e.b == at) || (e.phases & PHASES_LIQUID) == 0 || world_.held_off(Process::Circuit, e)) {
					continue;
				}
				const CellId other = e.a == at ? e.b : e.a;
				if (world_.meta(other).reservoir || !holds_liquid(table, world_.snapshot_cell(other))) {
					continue;
				}
				const bool column = world_.meta(other).layer && world_.meta(at).layer;
				if (!e.side && !column && port_of(EdgeId{ static_cast<int32_t>(x) }) == nullptr && !run_of(e)) {
					continue;
				}
				// each edge once (Stage 139: one found first from its higher cell was walked again from its lower)
				if (walked.insert(static_cast<int32_t>(x)).second) {
					node_of(other);
					paths.push_back({ EdgeId{ static_cast<int32_t>(x) }, { at, other } });
				}
			}
		}
	}
	// ---- the branches
	Conducted record;
	std::vector<Branch> branches;
	std::vector<size_t> surface_of_interface;
	size_t nodes = terminals + liquid.size();
	std::vector<double> kelvin_of(nodes, T0);
	for (size_t k = 0; k < liquid.size(); ++k) {
		const Thermal &t = thermal(liquid[k]);
		kelvin_of[terminals + k] = t.defined ? t.temperature : T0;
	}
	std::vector<double> kappa_of(liquid.size(), 0.0);
	// each cell's conductivity (its ions' terms), and each ion's transport number: its share of the limiting terms, c
	// lambda0 (§10: the conductivity's corrections for the ions' atmosphere, beyond their range in a strong 2:2 salt,
	// would leave its cations none)
	std::vector<PerParticle<double>> share_of(liquid.size(), PerParticle<double>(particle_count(table))), limiting_of(liquid.size()); // (Stage 575)
	for (size_t k = 0; k < liquid.size(); ++k) {
		double kappa = 0.0, limiting = 0.0;
		PerParticle<double> terms;
		limiting_of[k].grow(particle_count(table));
		limiting_of[k].fill(0.0);
		if (ion_terms(table, world_.snapshot_cell(liquid[k]), kelvin_of[terminals + k], terms, &limiting, &limiting_of[k])) {
			for (size_t j = 0; j < table.solution().ions.size(); ++j) {
				kappa += terms[j];
			}
			if ((world_.meta(liquid[k]).ideal & ideal_bit(Ideal::Kohlrausch)) != 0) {
				kappa = limiting; // (Stage 402, S5: at Kohlrausch's limit, no ionic atmosphere)
			}
		}
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			share_of[k][j] = limiting > 0.0 ? limiting_of[k][j] / limiting : 0.0;
		}
		kappa_of[k] = kappa;
	}
	// each interface: an electrode's surface in a layer, for each couple on its material
	for (const Contact &c : contacts) {
		const Circuit::Electrode &rod = circuit.electrodes[c.electrode];
		const ElectrodeMaterial &material = table.electrodes().materials()[static_cast<size_t>(rod.material)]; // (Stage 478: the world's table's)
		const size_t lq = liquid_node.at(c.layer.index), k = lq - terminals;
		const CellState &cell = world_.snapshot_cell(c.layer);
		const double kelvin = kelvin_of[lq];
		const double area = 2.0 * 3.14159265358979323846 * rod.radius * c.height;
		// the surface's node, and its access through the liquid to the layer's: a rod's ln(r_far / r) / (2 pi kappa h)
		const size_t surface = nodes++;
		kelvin_of.push_back(kelvin);
		{
			const double r_far = std::max(5.0 * rod.radius, 0.02);
			Branch access;
			access.kind = Branch::Kind::Resistor;
			access.p = surface;
			access.q = lq;
			access.ohms = kappa_of[k] > 0.0 ? log(r_far / rod.radius) / (2.0 * 3.14159265358979323846 * kappa_of[k] * c.height) : 1e18;
			access.liquid_a = lq;
			access.liquid_b = lq;
			branches.push_back(access);
		}
		for (const CoupleKinetics &couple : material.couples) {
			const HalfReaction &half = table.electrodes().halves()[static_cast<size_t>(couple.half)];
			// its equilibrium potential and its exchange current, in the cell as the couple takes it (Stage 744: couple_at)
			CellState probe;
			double e_eq = 0.0, i0 = 0.0;
			if (!couple_at(table, cell, couple, kelvin, &world_.meta(c.layer), e_eq, i0, &probe)) {
				continue;
			}
			Branch b;
			b.kind = Branch::Kind::Interface;
			b.p = static_cast<size_t>(c.electrode);
			b.q = surface;
			b.e_eq = e_eq;
			b.area = area;
			b.alpha_c = couple.alpha_c;
			b.alpha_a = couple.alpha_a;
			b.kelvin = kelvin;
			b.i0 = i0;
			// each way's limit, by what it uses (§9): an ion by its reaching a vertical surface by natural convection over
			// its height; a gas, none (Stage 139: no gas is dissolved, so a couple runs only the way that makes its gas);
			// a solid or the solvent, no limit
			const auto convected = [&](SpeciesId species) {
				const SolventPoint water = cell_liquid_at(table, cell, kelvin);
				const double rho = column_density(c.layer, kelvin);
				const double d_ion = ion_diffusion(table, static_cast<size_t>(table.species(species).ions[0].ion), kelvin);
				const double nu = water.nu > 0.0 ? water.nu : 1e-6;
				const double contrast = rho > water.rho && water.rho > 0.0 ? (rho - water.rho) / rho : 1e-4;
				const double h = std::max(c.height, 1e-4);
				const double sc = nu / d_ion, gr = c.field * contrast * h * h * h / (nu * nu); // (Stage 420: the column's field)
				const ConvectionLaw &law = table.electrodes().convection();
				const double sh = law.a * pow(sc * gr, law.power);
				const double c_ion = std::max(molality(table, probe, species), 1e-6) * 1000.0; // mol/m^3 (a kilogram of water a litre)
				return static_cast<double>(half.electrons()) * FARADAY * d_ion * c_ion * sh / h;
			};
			for (const bool reduction : { true, false }) {
				double limit = NO_LIMIT;
				for (const Term &t : half.terms()) {
					if ((t.nu < 0) != reduction) {
						continue; // (made that way, not used)
					}
					const SpeciesDef &d = table.species(t.species);
					if (d.phase == Phase::Gas) {
						limit = 0.0;
					} else if (d.phase == Phase::Aqueous && limit == NO_LIMIT) {
						limit = convected(t.species);
					}
				}
				(reduction ? b.limit_c : b.limit_a) = limit;
			}
			b.interface = record.interfaces.size();
			Conducted::Interface rec;
			rec.electrode = c.electrode;
			rec.edge = c.edge;
			rec.metal = rod.cell;
			rec.liquid = c.layer;
			rec.half = couple.half;
			rec.e_eq = b.e_eq;
			rec.i0 = b.i0;
			rec.limit = b.limit_c;
			rec.limit_a = b.limit_a;
			rec.area = b.area;
			rec.alpha_c = b.alpha_c;
			rec.alpha_a = b.alpha_a;
			rec.kelvin = b.kelvin;
			rec.ohms = branches.back().ohms;
			record.interfaces.push_back(rec);
			branches.push_back(b);
		}
	}
	// each liquid segment: its two halves' dx / (kappa A), and its diffusion potential
	for (const auto &[edge, ends] : paths) {
		const Edge &e = world_.edges()[static_cast<size_t>(edge.index)];
		const size_t pa = liquid_node.at(ends.first.index), pb = liquid_node.at(ends.second.index);
		double area = 0.0, half_a = 0.0, half_b = 0.0;
		if (const Port *port = port_of(edge); port != nullptr) {
			// a tube's end: its slug's half length along its bore; the layer's the mouth's access, 1 / (4 kappa a) (Newman's,
			// a disc's into a half-space: pi a / 4 over the bore's section)
			const Tube &tube = world_.tubes()[static_cast<size_t>(port->tube)];
			area = tube.section();
			const double slug_half = 0.5 * world_.meta(port->slug).volume / area, mouth = 3.14159265358979323846 * 0.25 * 0.5 * tube.bore;
			half_a = ends.first == port->slug ? slug_half : mouth;
			half_b = ends.first == port->slug ? mouth : slug_half;
		} else if (run_of(e)) {
			const Tube &tube = world_.tubes()[static_cast<size_t>(e.tube)];
			area = tube.section();
			half_a = 0.5 * world_.meta(ends.first).volume / area;
			half_b = 0.5 * world_.meta(ends.second).volume / area;
		} else if (e.side) {
			// across a split vessel's two sides: the overlap of their heights by the partition's chord, each half the
			// distance from its side's middle to the partition (half the cross-section over the chord), a divider's slab
			for (const Sides &sd : sides_) {
				const Column &l = columns_[sd.left], &r = columns_[sd.right];
				const auto li = std::find(l.cells.begin(), l.cells.end(), ends.first), ri = std::find(r.cells.begin(), r.cells.end(), ends.second);
				const auto lj = std::find(l.cells.begin(), l.cells.end(), ends.second), rj = std::find(r.cells.begin(), r.cells.end(), ends.first);
				const bool forward = li != l.cells.end() && ri != r.cells.end(), backward = lj != l.cells.end() && rj != r.cells.end();
				if (!forward && !backward) {
					continue;
				}
				std::vector<double> lb, lt, rb, rt;
				column_spans(l, lb, lt);
				column_spans(r, rb, rt);
				const size_t i = static_cast<size_t>((forward ? li : lj) - l.cells.begin()), j = static_cast<size_t>((forward ? ri : rj) - r.cells.begin());
				const double lo = std::max(lb[i], rb[j]), hi = std::min(lt[i], rt[j]);
				const CellMeta &top = world_.meta(sd.top);
				const double whole = column_area(top, 0.5 * (lo + hi)), chord = split_chord(whole, l.share);
				area = hi > lo ? (hi - lo) * chord : 0.0;
				half_a = half_b = chord > 0.0 ? 0.5 * whole / (2.0 * chord) : 0.0;
				const CellMeta::Divider &divider = world_.meta(l.cells[1]).divider;
				if (divider.thickness > 0.0) {
					half_a += 0.5 * divider.thickness * divider.formation;
					half_b += 0.5 * divider.thickness * divider.formation;
				}
				break;
			}
		} else {
			// up a column: the cross-section at the interface, each half its layer's half thickness
			for (const Column &col : columns_) {
				const auto ia = std::find(col.cells.begin(), col.cells.end(), ends.first), ib = std::find(col.cells.begin(), col.cells.end(), ends.second);
				if (ia == col.cells.end() || ib == col.cells.end()) {
					continue;
				}
				std::vector<double> bottom, top;
				column_spans(col, bottom, top);
				const size_t i = static_cast<size_t>(ia - col.cells.begin()), j = static_cast<size_t>(ib - col.cells.begin());
				area = column_area(world_.meta(col.top), bottom[std::min(i, j)]) * col.share;
				half_a = 0.5 * (top[i] - bottom[i]);
				half_b = 0.5 * (top[j] - bottom[j]);
				break;
			}
		}
		const size_t ka = pa - terminals, kb = pb - terminals;
		if (!(area > 0.0) || !(kappa_of[ka] > 0.0) || !(kappa_of[kb] > 0.0)) {
			continue;
		}
		Branch b;
		b.kind = Branch::Kind::Resistor;
		b.p = pa;
		b.q = pb;
		b.ohms = std::max(half_a / (kappa_of[ka] * area) + half_b / (kappa_of[kb] * area), 1e-9);
		// its diffusion potential, Henderson's (§9): phi_b - phi_a at no current = (R T / F) [sum (L_b - L_a) / z] / [sum
		// (L_b - L_a)] ln(sum L_a / sum L_b), L an ion's limiting term (c lambda0); its emf the fall it holds, phi_a - phi_b
		{
			double over_z = 0.0, d = 0.0, la = 0.0, lb = 0.0;
			for (size_t j = 0; j < table.solution().ions.size(); ++j) {
				const double z = static_cast<double>(table.solution().ions[j].charge);
				if (z == 0.0) {
					continue;
				}
				const double a = limiting_of[ka][j], c = limiting_of[kb][j];
				over_z += (c - a) / z;
				d += c - a;
				la += a;
				lb += c;
			}
			const double kelvin = 0.5 * (kelvin_of[pa] + kelvin_of[pb]);
			double junction = 0.0; // phi_b - phi_a
			if (la > 0.0 && lb > 0.0) {
				const double ratio = std::abs(d) > 1e-9 * (la + lb) ? log(la / lb) / d : -2.0 / (la + lb); // (alike: its limit)
				junction = GAS_CONSTANT * kelvin / FARADAY * over_z * ratio;
			}
			b.emf = -junction;
		}
		b.liquid_a = pa;
		b.liquid_b = pb;
		b.segment = record.segments.size() + 1;
		Conducted::Segment rec;
		rec.edge = edge;
		rec.a = ends.first;
		rec.b = ends.second;
		rec.ohms = b.ohms;
		rec.emf = b.emf;
		record.segments.push_back(rec);
		branches.push_back(b);
	}
	const double room_kelvin = circuit.room.index >= 0 && world_.meta(circuit.room).reservoir ? world_.meta(circuit.room).reservoir_temperature : T0;
	// the leads and the meters (Stage 139: the supplies; Stage 140: a diode as its junction and its series resistance, an
	// inner node between them)
	for (const Circuit::Element &x : circuit.elements) {
		if (x.kind == Circuit::Element::Kind::Diode) {
			const size_t junction = nodes++;
			kelvin_of.push_back(T0);
			Branch r;
			r.kind = Branch::Kind::Resistor;
			r.p = static_cast<size_t>(x.a);
			r.q = junction;
			r.ohms = std::max(x.ohms, 1e-6);
			r.load = true;
			branches.push_back(r);
			Branch d;
			d.kind = Branch::Kind::Diode;
			d.p = junction;
			d.q = static_cast<size_t>(x.b);
			d.saturation = x.saturation;
			d.thermal_v = x.ideality * GAS_CONSTANT * room_kelvin / FARADAY; // (at the room's temperature)
			d.load = true;
			branches.push_back(d);
			continue;
		}
		Branch b;
		b.kind = x.kind == Circuit::Element::Kind::Supply ? Branch::Kind::Supply : Branch::Kind::Resistor;
		b.p = static_cast<size_t>(x.a);
		b.q = static_cast<size_t>(x.b);
		b.ohms = std::max(x.ohms, 1e-6);
		b.volts = x.volts;
		b.amps = x.amps;
		b.load = b.kind == Branch::Kind::Resistor;
		branches.push_back(b);
	}
	// ---- the solve: one node of each connected part held at nought
	UnionFind parts(nodes);
	for (const Branch &b : branches) {
		parts.join(b.p, b.q);
	}
	std::vector<double> v(nodes, 0.0);
	std::vector<size_t> index(nodes, SIZE_MAX); // a free node's unknown
	size_t unknowns = 0;
	for (size_t n = 0; n < nodes; ++n) {
		if (parts.root(n) != n) {
			index[n] = unknowns++;
		}
	}
	// a first guess: each surface at its layer's, each metal at its first interface's equilibrium over its layer
	for (const Branch &b : branches) {
		if (b.kind == Branch::Kind::Interface && v[b.p] == 0.0) {
			v[b.p] = b.e_eq;
		}
	}
	const auto residual = [&](const std::vector<double> &at, std::vector<double> &out) {
		out.assign(unknowns, 0.0);
		double norm = 0.0;
		for (const Branch &b : branches) {
			double s = 0.0;
			const double i = branch_current(b, at, s);
			if (index[b.p] != SIZE_MAX) {
				out[index[b.p]] += i;
			}
			if (index[b.q] != SIZE_MAX) {
				out[index[b.q]] -= i;
			}
		}
		for (const double r : out) {
			norm += r * r;
		}
		return norm;
	};
	bool solved = unknowns == 0;
	if (unknowns > 0 && unknowns <= 256) {
		std::vector<double> f, jac, step;
		double norm = residual(v, f);
		for (int round = 0; round < NEWTON_ROUNDS && !solved; ++round) {
			double worst = 0.0, largest = 0.0;
			for (const double r : f) {
				worst = std::max(worst, std::abs(r));
			}
			for (const Branch &b : branches) { // (Stage 155) the tolerance by the currents: rounding's floor at 0.3 A
				double slope = 0.0;
				largest = std::max(largest, std::abs(branch_current(b, v, slope)));
			}
			if (worst < std::max(CURRENT_TOLERANCE, CURRENT_SHARE * largest)) {
				solved = true;
				break;
			}
			jac.assign(unknowns * unknowns, 0.0);
			for (const Branch &b : branches) {
				double s = 0.0;
				branch_current(b, v, s);
				const size_t ip = index[b.p], iq = index[b.q];
				if (ip != SIZE_MAX) {
					jac[ip * unknowns + ip] += s;
					if (iq != SIZE_MAX) {
						jac[ip * unknowns + iq] -= s;
					}
				}
				if (iq != SIZE_MAX) {
					jac[iq * unknowns + iq] += s;
					if (ip != SIZE_MAX) {
						jac[iq * unknowns + ip] -= s;
					}
				}
			}
			// (Stage 151) a node no branch gives a slope at (every couple at it blocked that way, a supply at its current's
			// limit) has a singular row: a little conductance on the diagonal sets its step; the residual is the law's own
			for (size_t u = 0; u < unknowns; ++u) {
				jac[u * unknowns + u] += NEWTON_FLOOR;
			}
			step = f;
			if (!solve_dense(jac, step, unknowns)) {
				break;
			}
			// at most 4 R T / F a node a round, then halved while the residual does not fall
			double most = 0.0;
			for (const double d : step) {
				most = std::max(most, std::abs(d));
			}
			const double limit = 4.0 * GAS_CONSTANT * T0 / FARADAY;
			double scale = most > limit ? limit / most : 1.0;
			std::vector<double> next(v), g;
			for (int half = 0; half < 40; ++half) {
				for (size_t n = 0; n < nodes; ++n) {
					next[n] = index[n] != SIZE_MAX ? v[n] - scale * step[index[n]] : v[n];
				}
				const double tried = residual(next, g);
				if (tried < norm || half == 39) {
					v = next;
					f = g;
					norm = tried;
					break;
				}
				scale *= 0.5;
			}
		}
	}
	if (!solved && unknowns > 0) {
		// (Stage 155) a solve that stalls (a network of a hundred nodes, its line search at rounding's floor) is taken
		// where its every node passes on its currents within a hundred-millionth of the largest
		std::vector<double> g;
		residual(v, g);
		double worst = 0.0, largest = 0.0;
		for (const double r : g) {
			worst = std::max(worst, std::abs(r));
		}
		for (const Branch &b : branches) {
			double slope = 0.0;
			largest = std::max(largest, std::abs(branch_current(b, v, slope)));
		}
		solved = worst < CURRENT_STALLED * largest;
	}
	if (!solved) {
		conducted_.push_back(std::move(record)); // (no current this step: J3 finds what it can of it)
		return;
	}
	record.volts.assign(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(terminals));
	// ---- the currents, in whole quanta
	std::vector<double> amps(branches.size(), 0.0);
	for (size_t k = 0; k < branches.size(); ++k) {
		double s = 0.0;
		amps[k] = branch_current(branches[k], v, s);
	}
	// each interface's extent as a reduction (quanta), its remainder carried; then the electrons of each part of the
	// liquid (the cells joined by its paths) made to cancel: no liquid is charged
	const auto halves = table.electrodes().halves();
	std::vector<int64_t> extent(record.interfaces.size(), 0);
	for (size_t k = 0; k < branches.size(); ++k) {
		const Branch &b = branches[k];
		if (b.kind != Branch::Kind::Interface) {
			continue;
		}
		Conducted::Interface &rec = record.interfaces[b.interface];
		rec.amps = amps[k];
		rec.eta = v[b.p] - v[b.q] - b.e_eq;
		const int32_t n = halves[static_cast<size_t>(rec.half)].electrons();
		const double quanta = -amps[k] * dt / (FARADAY * static_cast<double>(n) * MOL_PER_QUANTUM);
		extent[b.interface] = carry_over(carry_key(CIRCUIT, rec.edge.index, rec.half), quanta);
	}
	// no interface takes more than half of what its liquid holds of what it uses, nor of its metal (Stage 151: that
	// interface alone held to it, before the electrons are balanced: a trace couple, hydrogen's in a neutral solution,
	// stopped every other's)
	for (size_t i = 0; i < record.interfaces.size(); ++i) {
		const HalfReaction &half = halves[static_cast<size_t>(record.interfaces[i].half)];
		for (const Term &t : half.terms()) {
			const bool metal = half.on_metal(t);
			const CellState &cell = world_.snapshot_cell(metal ? record.interfaces[i].metal : record.interfaces[i].liquid);
			const int64_t per = -static_cast<int64_t>(t.nu) * (extent[i] > 0 ? 1 : -1); // what one extent takes of it (>0: taken)
			const int64_t holds = cell.amount[static_cast<size_t>(t.species.index)];
			if (per > 0 && per * std::abs(extent[i]) > holds / 2) {
				const int64_t most = holds / 2 / per;
				extent[i] = extent[i] > 0 ? most : -most;
			}
		}
	}
	UnionFind pools(liquid.size());
	for (const auto &[edge, ends] : paths) {
		pools.join(liquid_node.at(ends.first.index) - terminals, liquid_node.at(ends.second.index) - terminals);
	}
	{
		std::map<size_t, int64_t> charge; // each pool's electrons taken in
		for (size_t i = 0; i < record.interfaces.size(); ++i) {
			const size_t pool = pools.root(liquid_node.at(record.interfaces[i].liquid.index) - terminals);
			charge[pool] += extent[i] * halves[static_cast<size_t>(record.interfaces[i].half)].electrons();
		}
		for (auto &[pool, left] : charge) {
			// take the excess off the interfaces that carry the most, a whole extent at a time
			for (int round = 0; round < 64 && left != 0; ++round) {
				size_t best = SIZE_MAX;
				for (size_t i = 0; i < record.interfaces.size(); ++i) {
					const int64_t n = halves[static_cast<size_t>(record.interfaces[i].half)].electrons();
					if (pools.root(liquid_node.at(record.interfaces[i].liquid.index) - terminals) != pool || std::abs(left) < n || left % n != 0) {
						continue;
					}
					if ((left > 0) == (extent[i] > 0) && (best == SIZE_MAX || std::abs(extent[i]) > std::abs(extent[best]))) {
						best = i;
					}
				}
				if (best == SIZE_MAX) {
					break;
				}
				const int64_t n = halves[static_cast<size_t>(record.interfaces[best].half)].electrons();
				const int64_t take = left / n;
				const int64_t can = extent[best] > 0 ? std::min(take, extent[best]) : std::max(take, extent[best]);
				extent[best] -= can;
				left -= can * n;
			}
			if (left != 0) {
				for (size_t i = 0; i < record.interfaces.size(); ++i) {
					if (pools.root(liquid_node.at(record.interfaces[i].liquid.index) - terminals) == pool) {
						extent[i] = 0; // (no whole extents close it this step: none runs)
					}
				}
			}
		}
	}
	// each segment's charge (a unit charge's quanta, from its a to its b): the liquid's nodes balanced exactly, the
	// segments off a spanning tree by their currents (carried), the tree's by what each node must pass
	std::vector<int64_t> seg_charge(record.segments.size(), 0);
	{
		std::vector<int64_t> into(liquid.size(), 0); // each liquid cell's charge from its interfaces (an ion's charge in)
		for (size_t i = 0; i < record.interfaces.size(); ++i) {
			into[liquid_node.at(record.interfaces[i].liquid.index) - terminals] -= extent[i] * halves[static_cast<size_t>(record.interfaces[i].half)].electrons();
		}
		UnionFind tree(liquid.size());
		std::vector<std::vector<std::pair<size_t, size_t>>> adjacent(liquid.size()); // (segment, other)
		for (size_t k = 0; k < branches.size(); ++k) {
			const Branch &b = branches[k];
			if (b.segment == 0) {
				continue;
			}
			const size_t s = b.segment - 1, a = b.p - terminals, c = b.q - terminals;
			record.segments[s].amps = amps[k];
			record.segments[s].drop = v[b.p] - v[b.q];
			if (tree.root(a) != tree.root(c)) {
				tree.join(a, c);
				adjacent[a].push_back({ s, c });
				adjacent[c].push_back({ s, a });
			} else {
				const double quanta = amps[k] * dt / (FARADAY * MOL_PER_QUANTUM);
				seg_charge[s] = carry_over(carry_key(CIRCUIT, record.segments[s].edge.index, 0xfffff), quanta);
				into[a] -= seg_charge[s];
				into[c] += seg_charge[s];
			}
		}
		// the tree's segments, leaves first: what a subtree must give its parent
		std::vector<uint8_t> done(liquid.size(), 0);
		for (size_t root = 0; root < liquid.size(); ++root) {
			if (done[root] || tree.root(root) != root) {
				continue;
			}
			std::vector<std::pair<size_t, size_t>> order; // (node, the segment to its parent; SIZE_MAX at the root)
			std::vector<size_t> parent(liquid.size(), SIZE_MAX);
			order.push_back({ root, SIZE_MAX });
			done[root] = 1;
			for (size_t at = 0; at < order.size(); ++at) {
				for (const auto &[s, other] : adjacent[order[at].first]) {
					if (!done[other]) {
						done[other] = 1;
						parent[other] = order[at].first;
						order.push_back({ other, s });
					}
				}
			}
			for (size_t at = order.size(); at-- > 1;) {
				const auto [node, s] = order[at];
				// the node's excess leaves along its segment to its parent
				const int64_t give = into[node];
				const bool forward = record.segments[s].a == liquid[node];
				seg_charge[s] = forward ? give : -give;
				into[parent[node]] += give;
				into[node] = 0;
			}
		}
	}
	std::vector<double> heat(liquid.size(), 0.0); // J, each liquid cell's: its interfaces' and its share of its segments'
	// (Stage 151) an ion carries its enthalpy from the cell it leaves: the cell it enters gains its enthalpy there less
	// its enthalpy here, as heat (each cell's enthalpy reckoned at its own temperature)
	const auto carried = [&](size_t from, size_t to, const std::vector<SpeciesAmount> &moved) {
		const double ka = kelvin_of[terminals + from], kb = kelvin_of[terminals + to];
		for (const SpeciesAmount &m : moved) {
			const SpeciesDef &d = table.species(m.species);
			heat[to] += static_cast<double>(m.amount.quanta) * MOL_PER_QUANTUM * d.cp * (ka - kb);
		}
	};
	// each segment's charge by its ions: cations down it, anions up it, each by its transport number in the cell it leaves,
	// in whole quanta of their charges (the largest remainders, a monovalent ion closing an odd one)
	std::vector<Leg> legs;
	std::vector<SparseCounts> change(liquid.size() + circuit.electrodes.size(), SparseCounts(static_cast<size_t>(table.species_count())));
	bool feasible = true;
	for (size_t s = 0; s < record.segments.size() && feasible; ++s) {
		Conducted::Segment &seg = record.segments[s];
		seg.charge = seg_charge[s];
		if (seg_charge[s] == 0) {
			continue;
		}
		const int64_t q = std::abs(seg_charge[s]);
		const CellId down_from = seg_charge[s] > 0 ? seg.a : seg.b, down_to = seg_charge[s] > 0 ? seg.b : seg.a; // the cations' way
		const size_t kd = liquid_node.at(down_from.index) - terminals, ku = liquid_node.at(down_to.index) - terminals;
		struct Share {
			size_t ion;
			SpeciesId species;
			int64_t z;
			bool cation;
			double target;
			int64_t whole;
			int64_t holds;
		};
		std::vector<Share> shares;
		double total = 0.0;
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			const int64_t z = table.solution().ions[j].charge;
			if (z == 0) {
				continue;
			}
			const bool cation = z > 0;
			const size_t from = cation ? kd : ku;
			const double term = share_of[from][j];
			const SpeciesId sp = table.species_of_particle(static_cast<int32_t>(j));
			if (!(term > 0.0) || sp.index < 0) {
				continue;
			}
			const CellId giver = cation ? down_from : down_to;
			shares.push_back(Share{ j, sp, std::abs(z), cation, term, 0, world_.snapshot_cell(giver).amount[static_cast<size_t>(sp.index)] });
			total += term;
		}
		if (!(total > 0.0)) {
			feasible = false;
			break;
		}
		int64_t placed = 0;
		// (Stage 151) by its transport number alone: what a thin layer between two others gives on is made up by what it
		// takes in at once (a whole circuit's legs are one entry; World::conduct refuses any cell left short)
		for (Share &sh : shares) {
			sh.target = sh.target / total * static_cast<double>(q) / static_cast<double>(sh.z);
			sh.whole = sh.holds > 0 ? static_cast<int64_t>(std::floor(sh.target)) : 0;
			placed += sh.whole * sh.z;
		}
		// what is left, by the largest remainders, each ion as far as it holds
		std::vector<size_t> order(shares.size());
		std::iota(order.begin(), order.end(), size_t{ 0 });
		std::sort(order.begin(), order.end(), [&](size_t x, size_t y) {
			const double rx = shares[x].target - static_cast<double>(shares[x].whole), ry = shares[y].target - static_cast<double>(shares[y].whole);
			return rx != ry ? rx > ry : x < y;
		});
		// (Stage 155) a whole at a time, first to the ions still within their share (a divalent ion past what is left
		// leaves its unit to a monovalent one, not to one already given its whole), then to any
		for (int round = 0; round < 8 && placed < q; ++round) {
			for (const size_t k : order) {
				Share &sh = shares[k];
				const bool within = static_cast<double>(sh.whole) + 1.0 <= sh.target + 1.0;
				if (sh.holds > 0 && (q - placed) / sh.z > 0 && (round >= 2 || within)) {
					++sh.whole;
					placed += sh.z;
				}
				if (placed >= q) {
					break;
				}
			}
		}
		if (placed != q) {
			feasible = false;
			break;
		}


		std::vector<SpeciesAmount> down, up;
		for (const Share &sh : shares) {
			if (sh.whole > 0) {
				(sh.cation ? down : up).push_back(SpeciesAmount{ sh.species, Amount{ sh.whole } });
				change[sh.cation ? kd : ku][static_cast<size_t>(sh.species.index)] -= sh.whole;
				change[sh.cation ? ku : kd][static_cast<size_t>(sh.species.index)] += sh.whole;
			}
		}
		if (!down.empty()) {
			carried(kd, ku, down);
			legs.push_back(Leg{ Leg::Kind::Migration, seg.edge, down_from, down_to, {}, std::move(down), 0, Energy{} });
		}
		if (!up.empty()) {
			carried(ku, kd, up);
			legs.push_back(Leg{ Leg::Kind::Migration, seg.edge, down_to, down_from, {}, std::move(up), 0, Energy{} });
		}
	}
	// a step the circuit cannot take whole: its record says nothing moved
	const auto abandon = [&] {
		for (Conducted::Interface &rec : record.interfaces) {
			rec.electrons = 0;
		}
		for (Conducted::Segment &seg : record.segments) {
			seg.charge = 0;
		}
		conducted_.push_back(std::move(record));
	};
	if (!feasible) {
		abandon();
		return;
	}
	// the electrodes' half-reactions
	for (size_t i = 0; i < record.interfaces.size(); ++i) {
		Conducted::Interface &rec = record.interfaces[i];
		const HalfReaction &half = halves[static_cast<size_t>(rec.half)];
		rec.electrons = extent[i] * half.electrons();
		const size_t kl = liquid_node.at(rec.liquid.index) - terminals;
		{
			// its heats: eta Q (Stage 151: a current under a quantum's this step loses it too, its matter carried), and its
			// reversible heat (-A - dH of the half as it ran: G less H)
			const double mol = static_cast<double>(extent[i]) * MOL_PER_QUANTUM;
			const double kelvin = kelvin_of[liquid_node.at(rec.liquid.index)];
			// (its electrons' enthalpy on the hydrogen scale at 25 C, nought: Stage 151, the electrons cancel over the circuit
			// only at one temperature; its entropy is in its affinity)
			double dh = 0.0;
			for (const Term &t : half.terms()) {
				const SpeciesDef &d = table.species(t.species);
				dh += static_cast<double>(t.nu) * (d.hf + d.cp * (kelvin - T0));
			}
			const double a_red = rec.e_eq * static_cast<double>(half.electrons()) * FARADAY; // its affinity as a reduction
			heat[kl] += std::abs(rec.eta * rec.amps) * dt + (-a_red - dh) * mol;
		}
		if (extent[i] == 0) {
			continue;
		}
		std::vector<SpeciesAmount> metal, liq;
		for (const Term &t : half.terms()) {
			const int64_t d = static_cast<int64_t>(t.nu) * extent[i];
			if (half.on_metal(t)) {
				metal.push_back(SpeciesAmount{ t.species, Amount{ d } });
				change[liquid.size() + rec.electrode][static_cast<size_t>(t.species.index)] += d;
			} else {
				liq.push_back(SpeciesAmount{ t.species, Amount{ d } });
				change[kl][static_cast<size_t>(t.species.index)] += d;
			}
		}
		legs.push_back(Leg{ Leg::Kind::Electrode, rec.edge, rec.metal, rec.liquid, std::move(metal), std::move(liq), rec.electrons, Energy{} });
	}
	// the segments' and accesses' heat, what the field gave them (their drop times their current: I^2 R, and a segment's
	// diffusion potential's share, emf I), shared by their halves; the leads' and meters' to the room
	double loads = 0.0, supplied = 0.0;
	for (size_t k = 0; k < branches.size(); ++k) {
		const Branch &b = branches[k];
		if (b.kind == Branch::Kind::Supply) {
			supplied -= amps[k] * (v[b.p] - v[b.q]) * dt; // (Stage 139) what it gave: its current out of its positive
			continue;
		}
		if (b.kind == Branch::Kind::Diode) {
			loads += amps[k] * (v[b.p] - v[b.q]) * dt; // (Stage 140) its junction's V I: its light and its heat, the room's
			continue;
		}
		if (b.kind != Branch::Kind::Resistor) {
			continue;
		}
		const double joules = amps[k] * (amps[k] * b.ohms + b.emf) * dt;
		if (b.load) {
			loads += joules;
		} else if (b.segment == 0) {
			heat[b.liquid_a - terminals] += joules; // an access: its layer's
		} else {
			heat[b.liquid_a - terminals] += 0.5 * joules;
			heat[b.liquid_b - terminals] += 0.5 * joules;
		}
	}
	record.loads = loads;
	record.supplied = supplied;
	record.mains = circuit.mains;
	// each cell's energy: the enthalpy of what it gained and lost at its own temperature, and its heat; the room the
	// balance, every cell's reached along a tree from the room through the electrodes' cells
	std::vector<CellId> cells(liquid);
	for (const Circuit::Electrode &rod : circuit.electrodes) {
		cells.push_back(rod.cell);
	}
	std::vector<int64_t> energy(cells.size(), 0);
	int64_t sum = 0;
	for (size_t k = 0; k < cells.size(); ++k) {
		const Thermal &t = thermal(cells[k]);
		const double kelvin = t.defined ? t.temperature : T0;
		double joules = k < liquid.size() ? heat[k] : 0.0;
		change[k].each([&](size_t s, int64_t n) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			joules += static_cast<double>(n) * MOL_PER_QUANTUM * (d.hf + d.cp * (kelvin - T0));
		});
		energy[k] = static_cast<int64_t>(std::llround(joules / JOULE_PER_QUANTUM));
		sum += energy[k];
	}
	// (Stage 139) the mains gives what the supplies gave: a node of the tree beside the cells, taking minus it
	const bool mains = supplied != 0.0 && circuit.mains.index >= 0;
	if (mains) {
		cells.push_back(circuit.mains);
		energy.push_back(-static_cast<int64_t>(std::llround(supplied / JOULE_PER_QUANTUM)));
		sum += energy.back();
	}
	record.room = -sum;
	// the tree: the room to each electrode's cell along its heat edge, each electrode's cell to its layers along its
	// contacts, the liquid along its paths
	{
		const auto &edges = world_.edges();
		std::vector<std::vector<std::pair<EdgeId, size_t>>> adjacent(cells.size() + 1); // the room is cells.size()
		const size_t room = cells.size();
		const auto at = [&](CellId c) -> size_t {
			for (size_t k = 0; k < cells.size(); ++k) {
				if (cells[k] == c) {
					return k;
				}
			}
			return c == circuit.room ? room : SIZE_MAX;
		};
		// (Stage 267) the edges among them and the room: each of their own edges (an edge to the room is its other end's), once,
		// in index order
		std::vector<int32_t> among;
		for (const CellId c : cells) {
			for (const int32_t x : world_.edges_of(c)) {
				among.push_back(x);
			}
		}
		std::sort(among.begin(), among.end());
		among.erase(std::unique(among.begin(), among.end()), among.end());
		for (const int32_t xi : among) {
			const auto x = static_cast<size_t>(xi);
			const Edge &e = edges[x];
			if (!e.open) {
				continue;
			}
			const size_t a = at(e.a), b = at(e.b);
			if (a == SIZE_MAX || b == SIZE_MAX || a == b) {
				continue;
			}
			adjacent[a].push_back({ EdgeId{ static_cast<int32_t>(x) }, b });
			adjacent[b].push_back({ EdgeId{ static_cast<int32_t>(x) }, a });
		}
		std::vector<size_t> parent(cells.size() + 1, SIZE_MAX), order{ room };
		std::vector<EdgeId> up(cells.size() + 1);
		std::vector<uint8_t> seen(cells.size() + 1, 0);
		seen[room] = 1;
		for (size_t i = 0; i < order.size(); ++i) {
			for (const auto &[edge, other] : adjacent[order[i]]) {
				if (!seen[other]) {
					seen[other] = 1;
					parent[other] = order[i];
					up[other] = edge;
					order.push_back(other);
				}
			}
		}
		for (size_t k = 0; k < cells.size(); ++k) {
			if (!seen[k] && energy[k] != 0) {
				abandon(); // (a cell of the circuit the room's heat cannot reach: none this step)
				return;
			}
		}
		std::vector<int64_t> need(energy);
		need.push_back(record.room);
		for (size_t i = order.size(); i-- > 1;) {
			const size_t k = order[i];
			// what the subtree under k takes comes to it from its parent
			const CellId from = parent[k] == room ? circuit.room : cells[parent[k]], to = cells[k];
			if (need[k] != 0) {
				legs.push_back(Leg{ Leg::Kind::Energy, up[k], from, to, {}, {}, 0, Energy{ need[k] } });
			}
			need[parent[k]] += need[k];
		}
	}
	if (legs.empty()) {
		abandon();
		return;
	}
	if (world_.conduct(legs) != Refusal::None) {
		abandon();
		return;
	}
	for (const Leg &leg : legs) { // (Stage 161: the guide's: a rate read these cells)
		for (const CellId end : { leg.a, leg.b }) {
			if (end.index >= 0 && static_cast<size_t>(end.index) < guide_conducted_.size() && leg.kind != Leg::Kind::Energy) {
				guide_conducted_[static_cast<size_t>(end.index)] = 1;
			}
		}
	}
	conducted_.push_back(std::move(record));
}

} // namespace chem
