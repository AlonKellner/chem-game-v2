#include "chem/world.hpp"
#include "rates.hpp"
#include "chem/circuit.hpp"
#include "chem/grades.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>

#include "chem/invariants.hpp"
#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include <utility>

namespace chem {

// (Stage 266) the world's own cells (gravity's, the surface's): what falls is weighed, whatever moves it; none is held off
static bool own_cell(const CellMeta &m) { return m.reservoir && (m.gravity || m.surface || m.stirs); }

const char *refusal_text(Refusal r) {
	switch (r) {
		case Refusal::None:
			return "done";
		case Refusal::UnknownCell:
			return "no such cell";
		case Refusal::UnknownEdge:
			return "no such open edge";
		case Refusal::NotOnEdge:
			return "the giving cell is not an end of the edge";
		case Refusal::UnknownSpecies:
			return "no such species";
		case Refusal::PhaseNotAllowed:
			return "the edge does not let this phase through";
		case Refusal::NegativeAmount:
			return "a negative amount";
		case Refusal::Insufficient:
			return "the cell does not hold that much";
		case Refusal::Overflow:
			return "the result does not fit the integer range";
		case Refusal::ForeignReaction:
			return "a reaction of another species table";
		case Refusal::MidStep:
			return "the topology changes at a step boundary only";
		case Refusal::SameCell:
			return "an edge joins two different cells";
		case Refusal::Reservoir:
			return "a reservoir holds energy, never matter";
		case Refusal::Unbalanced:
			return "a half-reaction not balanced with its electrons, or electrons that do not cancel";
		case Refusal::Charged:
			return "a circuit's legs would leave a cell charged";
		case Refusal::BadValue:
			return "the value must be finite and not negative";
		case Refusal::Wall:
			return "a vessel's own material does not move";
		case Refusal::WouldSeal:
			return "a rigid cell would be sealed while it is not full at the room's pressure";
	}
	return "unknown refusal";
}

// ---------------------------------------------------------------- the builder

World::Builder::Builder(const SpeciesTable &table) :
		table_(&table) {}

namespace {

bool good_conductance(double c) {
	return c >= 0.0 && c - c == 0.0;
}

} // namespace

std::vector<CellId> sealed_cells(std::span<const CellMeta> meta, std::span<const Edge> edges) {
	// flood from the elastic cells along the gas edges, each cell's gas edges listed once (Stage 68: a flood that
	// scanned every edge at every cell it reached grew as cells times edges; what it reaches is the same)
	const size_t n = meta.size();
	std::vector<size_t> first(n + 1, 0), to;
	const auto gas_path = [&](const Edge &e) {
		// (a column's edge is no gas path: Stage 47)
		// (nor one with a conduit: it holds back what crosses, each end at its own pressure: Stage 89)
		return e.open && (e.phases & PHASES_GAS) != 0 && !e.column && !e.pumps && !e.feeds && e.conduit.count == 0 && static_cast<size_t>(e.a.index) < n && static_cast<size_t>(e.b.index) < n &&
				e.a.index >= 0 && e.b.index >= 0;
	};
	for (const Edge &e : edges) {
		if (gas_path(e)) {
			++first[static_cast<size_t>(e.a.index) + 1];
			++first[static_cast<size_t>(e.b.index) + 1];
		}
	}
	for (size_t c = 0; c < n; ++c) {
		first[c + 1] += first[c];
	}
	to.resize(first[n]);
	std::vector<size_t> fill(first.begin(), first.end() - 1);
	for (const Edge &e : edges) {
		if (gas_path(e)) {
			const auto a = static_cast<size_t>(e.a.index), b = static_cast<size_t>(e.b.index);
			to[fill[a]++] = b;
			to[fill[b]++] = a;
		}
	}
	std::vector<uint8_t> reached(n, 0);
	std::vector<size_t> frontier;
	for (size_t c = 0; c < n; ++c) {
		if (!meta[c].reservoir && !meta[c].rigid && !meta[c].layer) { // (a layer is no root of the air: Stage 47)
			reached[c] = 1;
			frontier.push_back(c);
		}
	}
	while (!frontier.empty()) {
		const size_t at = frontier.back();
		frontier.pop_back();
		for (size_t k = first[at]; k < first[at + 1]; ++k) {
			const size_t other = to[k];
			if (!reached[other] && !meta[other].reservoir) {
				reached[other] = 1;
				frontier.push_back(other);
			}
		}
	}
	std::vector<CellId> sealed;
	for (size_t c = 0; c < meta.size(); ++c) {
		if (meta[c].rigid && !reached[c]) {
			sealed.push_back(CellId{ static_cast<int32_t>(c) });
		}
	}
	return sealed;
}

std::vector<CellId> pressed_cells(std::span<const CellMeta> meta, std::span<const Edge> edges) {
	const size_t n = meta.size();
	std::vector<int32_t> above(n, -1);
	for (const Edge &e : edges) {
		if (e.open && e.column && e.a.index >= 0 && e.b.index >= 0 && static_cast<size_t>(e.a.index) < n && static_cast<size_t>(e.b.index) < n) {
			above[static_cast<size_t>(e.a.index)] = e.b.index; // (a column's edge: a layer `a` under `b`)
		}
	}
	std::vector<uint8_t> sealed(n, 0);
	for (const CellId c : sealed_cells(meta, edges)) {
		sealed[static_cast<size_t>(c.index)] = 1;
	}
	std::vector<CellId> out;
	for (size_t c = 0; c < n; ++c) {
		if (!meta[c].layer || meta[c].frozen) {
			continue;
		}
		size_t at = c, hops = 0;
		while (meta[at].layer && above[at] >= 0 && hops++ < n) {
			at = static_cast<size_t>(above[at]);
		}
		if (!meta[at].layer && sealed[at] && !meta[at].frozen) {
			out.push_back(CellId{ static_cast<int32_t>(c) });
		}
	}
	return out;
}

CellId World::Builder::add_cell(std::string name) {
	names_.push_back(std::move(name));
	meta_.push_back(CellMeta{});
	return CellId{ static_cast<int32_t>(names_.size() - 1) };
}

CellId World::Builder::add_rigid_cell(std::string name, double volume) {
	names_.push_back(std::move(name));
	CellMeta m;
	m.rigid = true;
	m.volume = volume;
	meta_.push_back(std::move(m));
	return CellId{ static_cast<int32_t>(names_.size() - 1) };
}

CellId World::Builder::add_reservoir(std::string name, double temperature) {
	names_.push_back(std::move(name));
	CellMeta m;
	m.reservoir = true;
	m.reservoir_temperature = temperature;
	meta_.push_back(std::move(m));
	return CellId{ static_cast<int32_t>(names_.size() - 1) };
}

EdgeId World::Builder::add_edge(CellId a, CellId b, PhaseMask phases, double conductance) {
	edges_.push_back(Edge{ a, b, phases, true, conductance });
	return EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
}

CellId World::Builder::add_layer_cell(std::string name) {
	names_.push_back(std::move(name));
	CellMeta m;
	m.layer = true;
	meta_.push_back(m);
	return CellId{ static_cast<int32_t>(names_.size() - 1) };
}

EdgeId World::Builder::add_column_edge(CellId lower, CellId upper) {
	Edge e{ lower, upper, PHASES_ALL, true, 0.0 };
	e.column = true;
	edges_.push_back(e);
	return EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
}

World::Builder &World::Builder::set_side(CellId layer, double share, uint8_t side, bool held) {
	if (layer.index >= 0 && static_cast<size_t>(layer.index) < meta_.size() && share >= 0.0 && share < 1.0 && side <= 1) {
		CellMeta &m = meta_[static_cast<size_t>(layer.index)];
		m.share = share;
		m.side = side;
		m.held = held && share > 0.0;
	}
	return *this;
}

// (Stage 785) a membrane's terms: a permeability not below nought, a slab under it, a reflection a share
static bool divider_valid(const CellMeta::Divider &d, int32_t species) {
	for (size_t i = 0; i < d.solutes.size(); ++i) { // (Stage 882) each solute once, a species, its terms in range
		const CellMeta::Divider::Solute &x = d.solutes[i];
		if (x.species < 0 || x.species >= species || !(x.reflection >= 0.0 && x.reflection <= 1.0) || !(x.permeability >= 0.0) || !std::isfinite(x.permeability)) {
			return false;
		}
		for (size_t j = 0; j < i; ++j) {
			if (d.solutes[j].species == x.species) {
				return false;
			}
		}
	}
	return d.water_permeability >= 0.0 && d.holds_above_g >= 0.0 && d.reflection >= 0.0 && d.reflection <= 1.0 && (d.water_permeability == 0.0 || d.thickness > 0.0) &&
			(d.solutes.empty() || d.water_permeability > 0.0);
}

World::Builder &World::Builder::set_divider(CellId layer, const CellMeta::Divider &divider) {
	if (layer.index >= 0 && static_cast<size_t>(layer.index) < meta_.size() && divider.thickness >= 0.0 && divider.formation >= 1.0 && divider.conductivity >= 0.0 && divider_valid(divider, table_->species_count())) {
		meta_[static_cast<size_t>(layer.index)].divider = divider;
	}
	return *this;
}

World::Builder &World::Builder::set_mouth(CellId top, const CellMeta::Mouth &mouth) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size() && mouth.membrane.formation >= 1.0 && divider_valid(mouth.membrane, table_->species_count())) {
		meta_[static_cast<size_t>(top.index)].mouth = mouth;
	}
	return *this;
}

EdgeId World::Builder::add_side_edge(CellId a, CellId b) {
	Edge e{ a, b, static_cast<PhaseMask>(PHASES_LIQUID | phase_bit(Phase::Solid)), true, 0.0 };
	e.side = true;
	edges_.push_back(e);
	return EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
}

World::Builder &World::Builder::set_column(CellId top, double area, double whole) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size()) {
		CellMeta &m = meta_[static_cast<size_t>(top.index)];
		m.column_volume = whole > 0.0 ? whole : m.volume;
		m.column_area = area;
	}
	return *this;
}

World::Builder &World::Builder::set_layer_pressure(CellId layer, double over, double volume, double cushion) {
	if (layer.index >= 0 && static_cast<size_t>(layer.index) < meta_.size() && meta_[static_cast<size_t>(layer.index)].layer && volume >= 0.0 && cushion >= 0.0 && room_ + over > 0.0) {
		meta_[static_cast<size_t>(layer.index)].over = over;
		meta_[static_cast<size_t>(layer.index)].volume = volume;
		meta_[static_cast<size_t>(layer.index)].cushion = cushion;
	}
	return *this;
}

World::Builder &World::Builder::set_column_shape(CellId top, double rise, std::vector<double> volumes) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size() && rise > 0.0 && volumes.size() >= 2) {
		CellMeta &m = meta_[static_cast<size_t>(top.index)];
		m.column_rise = rise;
		m.column_shape = std::move(volumes);
	}
	return *this;
}

EdgeId World::Builder::add_drain(CellId from, CellId to) {
	edges_.push_back(Edge{ from, to, PHASES_LIQUID, true, 0.0, true });
	return EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
}

EdgeId World::Builder::add_edge_as(const Edge &edge) {
	edges_.push_back(edge);
	return EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
}

World::Builder &World::Builder::set_spill(CellId cell) {
	spill_ = cell;
	return *this;
}

World::Builder &World::Builder::set_mixing(CellId cell, double mixing) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].mixing = mixing;
	}
	return *this;
}

World::Builder &World::Builder::set_off(CellId cell, uint16_t off) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].off = off;
	}
	return *this;
}

World::Builder &World::Builder::set_head(CellId layer, double pa) {
	if (layer.index >= 0 && static_cast<size_t>(layer.index) < meta_.size() && meta_[static_cast<size_t>(layer.index)].layer && good_conductance(pa)) {
		meta_[static_cast<size_t>(layer.index)].head = pa;
	}
	return *this;
}

// (Stage 560) a size past a metre or a share past the whole is no drops'
static bool good_drops(double drop, double share, double grown) {
	return drop == 0.0 ? share == 0.0 && grown == 0.0 : drop > 0.0 && drop <= 1.0 && share > 0.0 && share < 1.0 && grown >= 0.0 && grown <= 1.0;
}

World::Builder &World::Builder::set_drops(CellId top, double drop, double share, double grown, bool sink) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size() && good_drops(drop, share, grown)) {
		CellMeta &m = meta_[static_cast<size_t>(top.index)];
		m.drop = drop;
		m.drops = share;
		m.grown = grown;
		m.drops_sink = sink;
	}
	return *this;
}

World::Builder &World::Builder::set_mixed(CellId top, int64_t ticks) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size()) {
		meta_[static_cast<size_t>(top.index)].mixed_ticks = ticks;
	}
	return *this;
}

World::Builder &World::Builder::set_held(CellId top, double now, double now_gradient, int64_t field_since, double field, double gradient, double age, int64_t ticks) {
	if (top.index >= 0 && static_cast<size_t>(top.index) < meta_.size()) {
		CellMeta &m = meta_[static_cast<size_t>(top.index)];
		m.field = now;
		m.field_gradient = now_gradient;
		m.field_since = field_since;
		m.held_field = field;
		m.held_gradient = gradient;
		m.held_age = age;
		m.held_ticks = ticks;
	}
	return *this;
}

World::Builder &World::Builder::set_gas_layer(CellId cell, const std::array<int32_t, 4> &species, double height, double mouth, double mixing, double layered, double age,
	double seen) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		CellMeta &m = meta_[static_cast<size_t>(cell.index)];
		m.layer_species = species;
		m.gas_height = height;
		m.gas_mouth = mouth;
		m.gas_mixing = mixing;
		m.layered = layered;
		m.layer_age = age;
		m.layer_seen = seen;
	}
	return *this;
}

World::Builder &World::Builder::set_ideal(CellId cell, uint16_t ideal) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].ideal = ideal;
	}
	return *this;
}

World::Builder &World::Builder::set_boundary(CellId cell, bool frozen, bool retired) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].frozen = frozen || retired;
		meta_[static_cast<size_t>(cell.index)].retired = retired;
	}
	return *this;
}

World::Builder &World::Builder::set_slug(CellId cell) {
	slugs_.push_back(cell.index);
	return *this;
}

World::Builder &World::Builder::set_gravity(CellId cell) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size() && meta_[static_cast<size_t>(cell.index)].reservoir) {
		meta_[static_cast<size_t>(cell.index)].gravity = true;
	}
	return *this;
}

World::Builder &World::Builder::set_passing(CellId cell) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].passing = true;
	}
	return *this;
}

World::Builder &World::Builder::set_spill_to(CellId cell, CellId to) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size()) {
		meta_[static_cast<size_t>(cell.index)].spill_to = to.index;
	}
	return *this;
}

World::Builder &World::Builder::set_room_pressure(double pascal) {
	room_ = pascal;
	return *this;
}

World::Builder &World::Builder::set_stirs(CellId cell) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size() && meta_[static_cast<size_t>(cell.index)].reservoir) {
		meta_[static_cast<size_t>(cell.index)].stirs = true;
	}
	return *this;
}

World::Builder &World::Builder::set_surface(CellId cell) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size() && meta_[static_cast<size_t>(cell.index)].reservoir) {
		meta_[static_cast<size_t>(cell.index)].surface = true;
	}
	return *this;
}

World::Builder &World::Builder::set_height(CellId cell, double metres) {
	if (cell.index >= 0 && static_cast<size_t>(cell.index) < meta_.size() && metres - metres == 0.0) {
		meta_[static_cast<size_t>(cell.index)].height = metres;
	}
	return *this;
}

World::Builder &World::Builder::set_step(uint64_t step) {
	step_ = step;
	return *this;
}

World::Builder &World::Builder::set_ticks(int64_t ticks) {
	ticks_ = ticks;
	return *this;
}

World::Builder &World::Builder::set_temperature(CellId cell, double temperature) {
	temperatures_.push_back(SetTemperature{ cell, temperature });
	return *this;
}

World::Builder &World::Builder::set_amount(CellId cell, SpeciesId species, Amount amount) {
	// a retired formula unit is its ions (Stage 63): its amount adds to theirs
	if (table_->has(species) && table_->species(species).retired) {
		for (const auto &[ion, count] : table_->as_species(species)) {
			amounts_.push_back(Set{ cell, ion, Amount{ amount.quanta * count }, true });
		}
		return *this;
	}
	amounts_.push_back(Set{ cell, species, amount });
	return *this;
}

World::Builder &World::Builder::set_particles(CellId cell, SpeciesId species, int64_t count) {
	particles_.push_back(Set{ cell, species, Amount{ count } });
	return *this;
}

World::Builder &World::Builder::set_grades(CellId cell, std::vector<Grade> grades) {
	grades_.emplace_back(cell, std::move(grades));
	return *this;
}

World::Builder &World::Builder::set_energy(CellId cell, Energy energy) {
	energies_.push_back(SetEnergy{ cell, energy });
	return *this;
}

std::optional<World> World::Builder::build(std::string *why) const {
	const auto refuse = [why](const std::string &text) {
		if (why != nullptr) {
			*why = text;
		}
		return std::nullopt;
	};
	const auto cells = static_cast<int32_t>(names_.size());
	const auto known_cell = [cells](CellId c) { return c.index >= 0 && c.index < cells; };

	if (!(room_ >= 1.0e3 && room_ <= 1.0e6)) {
		return refuse("a room's pressure is from 1 kPa to 1 MPa");
	}
	World world;
	world.table_ = table_;
	world.names_ = names_;
	world.meta_ = meta_;
	world.open_.room = room_; // (Stage 101) every cell's room
	for (CellMeta &m : world.meta_) {
		m.room = room_;
	}
	const auto species_count = static_cast<size_t>(table_->species_count());
	world.cells_.assign(names_.size(), CellState{ std::vector<int64_t>(species_count, 0), 0, std::vector<int64_t>(species_count, 0) });
	world.revision_.assign(names_.size(), 0);
	world.matter_revision_.assign(names_.size(), 0);
	world.touch_all();
	for (const Edge &e : edges_) {
		if (!known_cell(e.a) || !known_cell(e.b)) {
			return refuse("an edge names a cell the world does not have");
		}
		if (e.a == e.b) {
			return refuse("an edge joins two different cells");
		}
		if (!good_conductance(e.conductance)) {
			return refuse("a conductance is negative or not finite");
		}
		if ((e.off & ~ALL_PROCESSES) != 0 || (e.off != 0 && (own_cell(meta_[static_cast<size_t>(e.a.index)]) || own_cell(meta_[static_cast<size_t>(e.b.index)])))) {
			return refuse("an edge holds off a part that is none, or one of the world's own cells' edges does"); // (Stage 266)
		}
	}
	for (const CellMeta &m : meta_) {
		if ((m.off & ~ALL_PROCESSES) != 0 || (m.off != 0 && own_cell(m))) {
			return refuse("a cell holds off a part that is none, or one of the world's own cells does"); // (Stage 266)
		}
		if ((m.ideal & ~ALL_IDEALS) != 0) {
			return refuse("a cell holds an ideal limit that is none"); // (Stage 270)
		}
	}
	world.edges_ = edges_;
	world.link_all(); // (Stage 267)
	world.cast_all(); // (Stage 268)
	world.refresh_sealed();
	for (const Set &s : amounts_) {
		if (!known_cell(s.cell)) {
			return refuse("an amount is set in a cell the world does not have");
		}
		if (!table_->has(s.species)) {
			return refuse("an amount is set for a species the table does not have");
		}
		if (s.amount.quanta < 0) {
			return refuse("a negative amount");
		}
		if (meta_[static_cast<size_t>(s.cell.index)].reservoir && s.amount.quanta != 0) {
			return refuse("a reservoir holds energy, never matter");
		}
		SparseCounts::Ref held = world.cells_[static_cast<size_t>(s.cell.index)].amount[static_cast<size_t>(s.species.index)];
		if (s.add && add_overflows(held, s.amount.quanta)) {
			return refuse("totals that do not fit the integer range");
		}
		held = s.add ? held + s.amount.quanta : s.amount.quanta;
	}
	// (Stage 63) every cell neutral: matter moves only as neutral matter, so what is built charged would stay so
	for (const CellState &cell : world.cells_) {
		int64_t charge = 0;
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			charge += static_cast<int64_t>(table_->species(SpeciesId{ static_cast<int32_t>(s) }).charge) * cell.amount[s];
		}
		if (charge != 0) {
			return refuse("a cell's charge is not nought");
		}
	}
	for (const SetEnergy &s : energies_) {
		if (!known_cell(s.cell)) {
			return refuse("an energy is set in a cell the world does not have");
		}
		world.cells_[static_cast<size_t>(s.cell.index)].energy = s.energy.quanta;
	}
	// particles: as set, else one lump of each solid that is there
	for (CellState &cell : world.cells_) {
		for (size_t s = 0; s < species_count; ++s) {
			const SpeciesDef &def = table_->species(SpeciesId{ static_cast<int32_t>(s) });
			cell.particles[s] = cell.amount[s] > 0 && def.phase == Phase::Solid && !def.wall ? 1 : 0;
		}
	}
	for (const Set &s : particles_) {
		if (!known_cell(s.cell) || !table_->has(s.species)) {
			return refuse("a particle count is set for a cell or a species the world does not have");
		}
		const SpeciesDef &def = table_->species(s.species);
		CellState &cell = world.cells_[static_cast<size_t>(s.cell.index)];
		const bool there = cell.amount[static_cast<size_t>(s.species.index)] > 0;
		if (def.phase != Phase::Solid || def.wall || (there ? s.amount.quanta < 1 : s.amount.quanta != 0)) {
			return refuse("a particle count is for a solid, at least one where the solid is, none where it is not");
		}
		cell.particles[static_cast<size_t>(s.species.index)] = s.amount.quanta;
	}
	for (const auto &[at, classes] : grades_) { // (Stage 509: as they were kept, to the bit)
		if (!known_cell(at)) {
			return refuse("a solid's sizes are set for a cell the world does not have");
		}
		CellState &cell = world.cells_[static_cast<size_t>(at.index)];
		std::vector<int64_t> counted(species_count, 0);
		std::vector<double> held(species_count, 0.0);
		for (const Grade &g : classes) {
			if (g.species < 0 || static_cast<size_t>(g.species) >= species_count || g.count < 1 || !(g.quanta > 0.0) || !(g.quanta < HUGE_VAL)) {
				return refuse("a solid's size is so many grains of so much of it, each more than none");
			}
			counted[static_cast<size_t>(g.species)] += g.count;
			held[static_cast<size_t>(g.species)] += g.quanta;
		}
		for (size_t s = 0; s < species_count; ++s) {
			const double amount = static_cast<double>(cell.amount[s]);
			if (counted[s] != 0 && (counted[s] != cell.particles[s] || !(std::fabs(held[s] - amount) <= 1e-9 * amount))) {
				return refuse("a solid's sizes come to its particles and its amount");
			}
		}
		cell.grades = classes;
	}
	for (const CellMeta &m : meta_) {
		if (m.reservoir) {
			world.thermal_ = true;
			if (!(m.reservoir_temperature > 0.0) || !(m.reservoir_temperature - m.reservoir_temperature == 0.0)) {
				return refuse("a reservoir's temperature is positive and finite");
			}
		}
	}
	for (const SetTemperature &s : temperatures_) {
		if (!known_cell(s.cell)) {
			return refuse("a temperature is set in a cell the world does not have");
		}
		if (meta_[static_cast<size_t>(s.cell.index)].reservoir) {
			return refuse("a reservoir's temperature is fixed when it is added");
		}
		if (!(s.temperature > 0.0) || !(s.temperature - s.temperature == 0.0)) {
			return refuse("a temperature is positive and finite");
		}
		CellState &cell = world.cells_[static_cast<size_t>(s.cell.index)];
		const CellMeta &m = world.meta_[static_cast<size_t>(s.cell.index)];
		// (Stage 565) its energy at the temperature asked, then its state there: a sealed cell is judged where it will
		// stand, not at no energy (a sealed can of liquid butane at no energy is some 1,300 K, its liquid leaving no room)
		double joule = 0.0; // sealed, E = H(T) - n_gas R T + P_atm V_free ... (chem/thermo.hpp)
		bool ok = energy_at(*table_, cell, &m, s.temperature, joule);
		if (!ok) {
			return refuse("a temperature is set in a cell that cannot have one (a species without thermodynamic data, or no heat capacity, or sealed with no room for its gas)");
		}
		const Energy energy = energy_from_joule(joule, ok);
		if (!ok) {
			return refuse("a cell's enthalpy does not fit the integer range");
		}
		const int64_t was = cell.energy;
		cell.energy = energy.quanta;
		if (!thermal_state(*table_, cell, &m).defined) {
			cell.energy = was;
			return refuse("a temperature is set in a cell that cannot have one (a species without thermodynamic data, or no heat capacity, or sealed with no room for its gas)");
		}
		world.thermal_ = true;
	}
	if (world.thermal_) {
		for (size_t c = 0; c < world.cells_.size(); ++c) {
			const CellState &cell = world.cells_[c];
			const bool none = std::all_of(cell.amount.begin(), cell.amount.end(), [](int64_t a) { return a == 0; });
			if (none && cell.energy == 0) {
				continue; // an empty cell (Stage 47: a column's layer while it is mixed) has no temperature, and holds no energy
			}
			// (Stage 100) nor has a tube's void, a span with nothing in it, which holds what the room's pressure gives its
			// span (T3 holds it to that): a thermometer saved with nothing over its thread is a world to build again
			if (none && std::find(slugs_.begin(), slugs_.end(), static_cast<int32_t>(c)) != slugs_.end() && meta_[c].rigid && meta_[c].volume > 0.0) {
				continue;
			}
			if (!meta_[c].reservoir && !thermal_state(*table_, cell, &world.meta_[c]).defined) {
				return refuse("in a world with temperatures every cell has one (a species without thermodynamic data, or no heat capacity)");
			}
		}
	}
	if (world.thermal_) {
		for (const CellState &cell : world.cells_) {
			if (dry_solute(*table_, cell)) {
				return refuse("a cell holds a dissolved species and no liquid to hold it");
			}
		}
	}
	for (size_t c = 0; c < world.cells_.size(); ++c) {
		if (!meta_[c].rigid) {
			continue;
		}
		if (std::find(slugs_.begin(), slugs_.end(), static_cast<int32_t>(c)) != slugs_.end()) {
			if (!(meta_[c].volume >= 0.0)) {
				return refuse("a tube's cell's span is not below nought");
			}
			continue; // (Stage 98: a saved tube's cell, its span as it was: adopt_tube's to hold to its tube)
		}
		if (!(meta_[c].volume > 0.0) || !(meta_[c].volume - meta_[c].volume == 0.0)) {
			return refuse("a rigid cell's volume is positive and finite");
		}
		// at its temperature (Stage 67: its liquids grown with it), or at 25 C in a world without temperatures
		const Thermal thermal = world.thermal_ ? thermal_state(*table_, world.cells_[c], &world.meta_[c]) : Thermal{};
		const Fill fill = fill_of(*table_, world.cells_[c], thermal.defined ? thermal.temperature : T0, &world.open_);
		if (!fill.defined) {
			return refuse("a rigid cell holds a condensed species whose molar volume is unknown");
		}
		// (Stage 132) a saved world's open one may hold more than fits where the world has somewhere to spill it: its next
		// step's overflow spills the excess (a vessel stood in a full bath, saved before that step: it goes on as it
		// would). A new world's hold what fits.
		const bool spills = saved_ && (spill_.index >= 0 || meta_[c].spill_to >= 0) && !meta_[c].sealed && !meta_[c].frozen;
		if (fill.condensed > meta_[c].volume && !spills) {
			// (Stage 227) named, with both volumes in whole mL: the author's inspector says it as it is
			const auto ml = [](double m3) { return std::to_string(static_cast<long long>(m3 * 1e6 + 0.5)); };
			return refuse("the rigid cell \"" + names_[c] + "\" holds " + ml(fill.condensed) + " mL of solids and liquids: more than its " + ml(meta_[c].volume) + " mL");
		}
	}
	if (spill_.index >= 0) {
		if (!known_cell(spill_) || meta_[static_cast<size_t>(spill_.index)].rigid || meta_[static_cast<size_t>(spill_.index)].reservoir) {
			return refuse("what overflows goes into an elastic cell");
		}
		world.spill_ = spill_;
	}
	for (const CellMeta &m : meta_) {
		// (Stage 264) a cell's own spill is an elastic cell, no reservoir, and not itself; (Stage 441) an elastic cell's (a
		// wall's) may be a rigid one, its drops' own vessel
		if (m.spill_to >= 0 && (!known_cell(CellId{ m.spill_to }) || (meta_[static_cast<size_t>(m.spill_to)].rigid && m.rigid) || meta_[static_cast<size_t>(m.spill_to)].reservoir || &meta_[static_cast<size_t>(m.spill_to)] == &m)) {
			return refuse("what overflows goes into an elastic cell");
		}
	}
	for (const CellMeta &m : meta_) {
		if (!good_conductance(m.mixing)) {
			return refuse("a cell's mixing is negative or not finite");
		}
	}
	world.step_ = step_;
	world.ticks_ = ticks_ >= 0 ? ticks_ : static_cast<int64_t>(step_) * STEP_TICKS;
	// The totals fit the integer range now, so they fit it forever: the
	// primitives never change them.
	if (!totals_fit(*table_, Snapshot{ world.cells_ })) {
		return refuse("the world's totals do not fit the integer range");
	}
	world.before_ = Snapshot{ world.cells_ };
	return world;
}

// ------------------------------------------------------------------ the world

Amount World::amount(CellId cell, SpeciesId species) const {
	if (!known(cell) || !table_->has(species)) {
		return Amount{};
	}
	return Amount{ cells_[static_cast<size_t>(cell.index)].amount[static_cast<size_t>(species.index)] };
}

int64_t World::particles(CellId cell, SpeciesId species) const {
	if (!known(cell) || !table_->has(species)) {
		return 0;
	}
	return cells_[static_cast<size_t>(cell.index)].particles[static_cast<size_t>(species.index)];
}

Refusal World::set_particles(CellId cell, SpeciesId species, int64_t count) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!table_->has(species)) {
		return Refusal::UnknownSpecies;
	}
	const SpeciesDef &def = table_->species(species);
	const bool there = cells_[static_cast<size_t>(cell.index)].amount[static_cast<size_t>(species.index)] > 0;
	if (def.phase != Phase::Solid || def.wall || (there ? count < 1 : count != 0)) {
		return Refusal::BadValue;
	}
	CellState &state = cells_[static_cast<size_t>(cell.index)];
	SparseCounts::Ref held = state.particles[static_cast<size_t>(species.index)];
	const bool sized = !state.grades.empty() && graded(state, species);
	if (held != count || sized) {
		if (sized) { // (Stage 509: one count, one size)
			std::erase_if(state.grades, [&](const Grade &g) { return g.species == species.index; });
		}
		held = count;
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_grades(CellId cell, SpeciesId species, std::vector<Grade> classes) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!table_->has(species)) {
		return Refusal::UnknownSpecies;
	}
	const SpeciesDef &def = table_->species(species);
	CellState &state = cells_[static_cast<size_t>(cell.index)];
	int64_t count = 0;
	for (const Grade &g : classes) {
		count += g.count > 0 && g.quanta > 0.0 ? g.count : 0;
	}
	if (def.phase != Phase::Solid || def.wall || state.amount[static_cast<size_t>(species.index)] <= 0 || count < 1) {
		return Refusal::BadValue;
	}
	if (ideal(Ideal::Sizes, cell)) {
		return set_particles(cell, species, count);
	}
	put_grades(state, species, std::move(classes));
	touch(static_cast<size_t>(cell.index));
	return Refusal::None;
}

Refusal World::resize_column_top(CellId top, double volume, bool told) {
	if (!known(top)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(top.index)];
	if (!m.rigid || !(m.column_volume > 0.0) || !(volume > 0.0) || volume > m.column_volume) {
		return Refusal::BadValue;
	}
	if (m.volume != volume) {
		if (m.sealed || told) {
			note_before(top); // (Stage 88: a sealed vessel's top: its state before is read in its volume then)
			LedgerEntry entry{ LedgerEntry::Kind::Resize, EdgeId{}, top, CellId{}, {}, Energy{}, 0 };
			entry.volume = volume;
			book(std::move(entry));
		}
		m.volume = volume;
		touch(static_cast<size_t>(top.index));
	}
	return Refusal::None;
}

Refusal World::reshape_column(CellId top, double whole, std::vector<double> volumes) {
	if (!known(top)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(top.index)];
	if (!m.rigid || !(m.column_volume > 0.0) || !(whole > 0.0) || !(whole - whole == 0.0) || volumes.size() != m.column_shape.size()) {
		return Refusal::BadValue;
	}
	for (size_t k = 0; k < volumes.size(); ++k) {
		if (!(volumes[k] - volumes[k] == 0.0) || (k == 0 ? volumes[k] != 0.0 : volumes[k] < volumes[k - 1])) {
			return Refusal::BadValue;
		}
	}
	// its top shrinks or grows by what the whole does, never to nothing (a sliver: what does not fit spills)
	const double top_volume = m.volume + (whole - m.column_volume);
	m.volume = top_volume > whole * 1e-9 ? top_volume : whole * 1e-9;
	m.column_volume = whole;
	m.column_shape = std::move(volumes);
	touch(static_cast<size_t>(top.index)); // (Stage 75: its meta changed)
	return Refusal::None;
}

Refusal World::set_piston(CellId cell, const Piston &piston) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (m.reservoir || m.layer || !m.rigid) {
		return Refusal::BadValue;
	}
	if (piston.area == 0.0) {
		if (!(m.piston == Piston{})) {
			m.piston = Piston{};
			touch(static_cast<size_t>(cell.index)); // (Stage 75: its meta changed)
			recast(static_cast<size_t>(cell.index)); // (Stage 268)
		}
		return Refusal::None;
	}
	const auto good = [](double v) { return v >= 0.0 && v - v == 0.0; };
	const double now = piston_volume(cell);
	if (!(piston.area > 0.0) || !good(piston.area) || !good(piston.friction) || !(piston.drag > 0.0) || !good(piston.drag) || !(piston.least > 0.0) ||
			!good(piston.most) || piston.most < piston.least || now < piston.least * (1.0 - 1e-12) || now > piston.most * (1.0 + 1e-12) || !good(piston.hand_most) || !good(piston.hand_speed) ||
			!good(piston.target) || piston.work.index < 0 || static_cast<size_t>(piston.work.index) >= edges_.size()) {
		return Refusal::BadValue;
	}
	const Edge &e = edges_[static_cast<size_t>(piston.work.index)];
	const CellMeta &source = meta_[static_cast<size_t>((e.a == cell ? e.b : e.a).index)];
	if (!(e.a == cell || e.b == cell) || !source.reservoir || source.reservoir_temperature < WORK_KELVIN) {
		return Refusal::BadValue;
	}
	if (!(m.piston == piston)) {
		m.piston = piston;
		touch(static_cast<size_t>(cell.index)); // (Stage 75: its meta changed)
		recast(static_cast<size_t>(cell.index)); // (Stage 268)
	}
	return Refusal::None;
}

double World::piston_volume(CellId cell) const {
	const CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	return m.column_volume > 0.0 ? m.column_volume : m.volume;
}

// (its reckoning of a step, and move_piston's of a move, are no part of what is derived from a cell: they draw no
// revision, Stage 75; a move's volume does)
void World::rest_pistons() {
	for (CellMeta &m : meta_) {
		m.piston.moved = 0.0;
		m.piston.travel = 0.0;
		m.piston.worked = 0.0;
		m.piston.force = 0.0; // (a step that moves none: no hand did work)
	}
}

Refusal World::move_piston(CellId cell, double volume, double force, double pressure, double work) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (!(m.piston.area > 0.0) || !(volume > 0.0) || !(volume - volume == 0.0)) {
		return Refusal::BadValue;
	}
	note_before(cell);
	m.piston.force = force;
	m.piston.pressure = pressure;
	m.piston.moved += volume - piston_volume(cell);
	m.piston.travel += std::abs(volume - piston_volume(cell));
	m.piston.worked += work;
	const double was = m.volume;
	Refusal refused = Refusal::None;
	if (m.column_volume > 0.0) {
		std::vector<double> shape = m.column_shape;
		refused = reshape_column(cell, volume, std::move(shape));
	} else if (m.volume != volume) {
		m.volume = volume;
		touch(static_cast<size_t>(cell.index)); // (Stage 75: its volume moved)
	}
	CellMeta &now = meta_[static_cast<size_t>(cell.index)];
	if (refused == Refusal::None && now.sealed && now.volume != was) {
		// (Stage 89) a sealed vessel's plunger moves as the step settles: its volume from here on is in the ledger, so a
		// replay reads what ran before the move in the volume it then had (T1), as a vessel's sizing is (Stage 88)
		LedgerEntry entry{ LedgerEntry::Kind::Resize, EdgeId{}, cell, CellId{}, {}, Energy{}, 0 };
		entry.volume = now.volume;
		book(std::move(entry));
	}
	return refused;
}

Refusal World::set_stirring(CellId cell, double watts) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(watts)) { // (at least 0 and finite)
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].stirring != watts) {
		meta_[static_cast<size_t>(cell.index)].stirring = watts;
		touch(static_cast<size_t>(cell.index)); // (Stage 75: set again as it was, it draws none)
	}
	return Refusal::None;
}

Refusal World::set_stirrer(CellId cell, double metres) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(metres)) { // (at least 0 and finite)
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].stirrer != metres) {
		meta_[static_cast<size_t>(cell.index)].stirrer = metres;
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_field(CellId top, double surface, double gradient) {
	if (!known(top)) {
		return Refusal::UnknownCell;
	}
	if (!(surface > 0.0) || !good_conductance(surface) || !good_conductance(gradient)) { // (finite; the surface's above nought)
		return Refusal::BadValue;
	}
	CellMeta &m = meta_[static_cast<size_t>(top.index)];
	// (Stage 474) a field that moves begins its profiles' new epoch: the one it leaves held, fading, where it outweighs the
	// one held already
	const double scale = std::fabs(m.field);
	if (std::fabs(surface - m.field) > FIELD_EPOCH * scale || std::fabs(gradient - m.field_gradient) * FIELD_EPOCH_DEPTH > FIELD_EPOCH * scale) {
		const int64_t began = std::max(m.mixed_ticks, m.field_since);
		const double age = ticks_seconds(ticks_ - began);
		const double mine = (m.field + 0.5 * FIELD_EPOCH_DEPTH * m.field_gradient) * std::min(age, FIELD_EPOCH_SECONDS);
		double held = 0.0;
		if (m.held_field > 0.0 && m.held_ticks >= m.mixed_ticks) {
			held = (m.held_field + 0.5 * FIELD_EPOCH_DEPTH * m.held_gradient) * std::min(m.held_age, FIELD_EPOCH_SECONDS) *
					exp(-ticks_seconds(ticks_ - m.held_ticks) / FIELD_EPOCH_SECONDS);
		}
		if (age > 0.0 && mine > held) {
			m.held_field = m.field;
			m.held_gradient = m.field_gradient;
			m.held_age = age;
			m.held_ticks = ticks_;
		}
		m.field_since = ticks_;
	}
	if (m.field != surface || m.field_gradient != gradient) {
		m.field = surface;
		m.field_gradient = gradient;
		touch(static_cast<size_t>(top.index));
	}
	return Refusal::None;
}

Refusal World::set_brim(CellId cell, double m3) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(m3)) { // (at least 0 and finite)
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].brim != m3) {
		meta_[static_cast<size_t>(cell.index)].brim = m3;
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_swell(CellId cell, double m3) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(m3)) { // (at least 0 and finite)
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].swell != m3) {
		meta_[static_cast<size_t>(cell.index)].swell = m3;
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_spill_to(CellId cell, CellId to) {
	if (!known(cell) || (to.index >= 0 && !known(to))) {
		return Refusal::UnknownCell;
	}
	// (Stage 441: an elastic cell's, a wall's, a rigid one too, its drops' own vessel: what is past its own brim the same
	// overflow spills on)
	if (to.index >= 0 && (to.index == cell.index || (meta_[static_cast<size_t>(to.index)].rigid && meta_[static_cast<size_t>(cell.index)].rigid) || meta_[static_cast<size_t>(to.index)].reservoir)) {
		return Refusal::BadValue;
	}
	const int32_t index = to.index >= 0 ? to.index : -1;
	if (meta_[static_cast<size_t>(cell.index)].spill_to != index) {
		meta_[static_cast<size_t>(cell.index)].spill_to = index;
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_landing(CellId cell, double speed) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(speed)) { // (at least 0 and finite)
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].landing != speed) {
		meta_[static_cast<size_t>(cell.index)].landing = speed;
		touch(static_cast<size_t>(cell.index)); // (Stage 75: set again as it was, it draws none)
	}
	return Refusal::None;
}

Refusal World::set_gas_layer(CellId cell, const std::array<int32_t, 4> &species, double height, double mouth, double mixing, bool laid) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(height) || !good_conductance(mouth) || !good_conductance(mixing) || mouth > height) {
		return Refusal::BadValue;
	}
	for (const int32_t s : species) {
		if (s < -1 || (s >= 0 && (s >= table_->species_count() || table_->species(SpeciesId{ s }).phase != Phase::Gas))) {
			return Refusal::BadValue;
		}
	}
	CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (m.layer_species != species || m.gas_height != height || m.gas_mouth != mouth || m.gas_mixing != mixing) {
		if (!(height > 0.0) || species[0] < 0) { // (none: its layer mixed in, at once)
			m.layered = 0.0;
			m.layer_age = 0.0;
		}
		// (its gases named anew, or a gas it had none of: what the cell holds of them now is as it held them, its mean,
		// mixed, unless `laid` (a bench as set out: its gases put in as they lie); what comes of them from now on lies. Not
		// as come over the next step: a flask its burner kept convecting, its balloon taken off, pooled its carbon dioxide
		// over one step's length, its whole history read as come in it, a second's step's layer three times a sixtieth's)
		const auto named = [](const std::array<int32_t, 4> &of, int32_t s) { return std::find(of.begin(), of.end(), s) != of.end(); };
		const bool anew = !(m.gas_height > 0.0) ||
			std::any_of(species.begin(), species.end(), [&](int32_t s) { return s >= 0 && !named(m.layer_species, s); }) ||
			std::any_of(m.layer_species.begin(), m.layer_species.end(), [&](int32_t s) { return s >= 0 && !named(species, s); });
		if (anew && height > 0.0 && species[0] >= 0) {
			double now = 0.0;
			for (const int32_t s : species) {
				now += s >= 0 ? static_cast<double>(cells_[static_cast<size_t>(cell.index)].amount[static_cast<size_t>(s)]) * MOL_PER_QUANTUM : 0.0;
			}
			m.layer_seen = now;
			if (laid) {
				m.layered = now;
				m.layer_age = 0.0;
			}
		}
		m.layer_species = species;
		m.gas_height = height;
		m.gas_mouth = mouth;
		m.gas_mixing = mixing; // (no touch: nothing kept of a cell's matter reads its layer, and a touch is a solve again)
	}
	return Refusal::None;
}

namespace {

// (Stage 753) half the complementary error function, Abramowitz and Stegun 7.1.26 (within 1.5e-7), by the core's exp
double half_erfc(double u) {
	const double a = u < 0.0 ? -u : u, t = 1.0 / (1.0 + 0.3275911 * a);
	const double e = t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429)))) * chem::exp(-a * a);
	return u < 0.0 ? 1.0 - 0.5 * e : 0.5 * e;
}

} // namespace

// (Stage 753, GAME_SPEC §6 Gas layers) a gas cell's profile by height: its layer's gases (y, the cell's own mix of them)
// lie `layered` mol deep at the end their weight takes them to, the rest (its other gases, and its layer's gases beyond
// the layer, mixed) over them; between, an error function's edge of width sqrt(pi D age), D the layer's first gas's in
// air (at least a tenth of its gas's height: the plume it came in by mixed that much), its integral the layer's depth.
// Its fractions at z into `out`
// (sized to the table, nought where none) and the layer's share there; false: no gas
namespace {

// (`layered`: what lies as its layer, mol: its own, or as a step reads it)
bool profile_at(const SpeciesTable &table, const CellMeta &m, double layered, const CellState &state, double z, std::vector<double> &out, double &share) {
	out.assign(static_cast<size_t>(table.species_count()), 0.0);
	share = 0.0;
	double n = 0.0, f = 0.0;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (table.species(id).phase == Phase::Gas) {
			n += static_cast<double>(state.amount[s]);
			f += std::find(m.layer_species.begin(), m.layer_species.end(), id.index) != m.layer_species.end() ? static_cast<double>(state.amount[s]) : 0.0;
		}
	}
	if (!(n > 0.0)) {
		return false;
	}
	const double l = m.gas_height > 0.0 && m.layer_species[0] >= 0 ? std::min(layered / MOL_PER_QUANTUM, f) : 0.0;
	double layer_mass = 0.0, all_mass = 0.0; // (ug a mole, the layer's; ug, all)
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (table.species(id).phase != Phase::Gas) {
			continue;
		}
		const double amount = static_cast<double>(state.amount[s]), mass = static_cast<double>(table.molar_mass_ug(id));
		out[s] = amount / n;
		layer_mass += f > 0.0 && std::find(m.layer_species.begin(), m.layer_species.end(), id.index) != m.layer_species.end() ? amount / f * mass : 0.0;
		all_mass += amount * mass;
	}
	if (!(l > 0.0) || !(n - l > 0.0)) {
		return true;
	}
	const bool heavy = layer_mass > (all_mass - l * layer_mass) / (n - l);
	const double deep = m.gas_height * l / n, d = gas_diffusion(table, SpeciesId{ m.layer_species[0] }, 293.15);
	const double edge = std::max(std::sqrt(3.14159265358979323846 * d * m.layer_age), 0.1 * m.gas_height);
	// (its edge's integral over its height, deep's at most: a layer thinner than its edge spreads, its end no more than its
	// thickness over its edge's of the pure gas; read as one, half the pure gas at its end however little it held, a
	// trace of hydrogen made at the top of a fizzing beaker left as half of what crossed, and steps a twentieth as long)
	const auto antiderivative = [](double u) { return u * 2.0 * half_erfc(u) - chem::exp(-u * u) / 1.7724538509055160273; };
	const double held = 0.5 * edge * (antiderivative((m.gas_height - deep) / edge) - antiderivative(-deep / edge));
	const double scale = held > deep ? deep / held : 1.0;
	share = scale * half_erfc(((heavy ? z : m.gas_height - z) - deep) / edge);
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (table.species(id).phase != Phase::Gas) {
			continue;
		}
		const double amount = static_cast<double>(state.amount[s]);
		const double y = std::find(m.layer_species.begin(), m.layer_species.end(), id.index) != m.layer_species.end() ? amount / f : 0.0;
		out[s] = share * y + (1.0 - share) * std::max((amount - l * y) / (n - l), 0.0);
	}
	return true;
}

} // namespace

bool World::gas_at(CellId cell, const CellState &state, double z, std::vector<double> &out) const {
	static const CellMeta none{};
	double share = 0.0;
	const CellMeta &m = known(cell) ? meta_[static_cast<size_t>(cell.index)] : none;
	return profile_at(*table_, m, m.layered, state, z, out, share);
}

// (Stage 753) its gas at z as a step of `seconds` reads it: its layer's mean over the step, solved at its rates as
// settle_layer solves its end (GAME_SPEC §3 The step's length): what lay as the last step ended, e^-kt of it left at
// t, (1 - e^-kt)/kt over the step; what of its gases came since (this step's reactions, before its exchange), as come
// evenly over the step, (1 - (1 - e^-kT)/kT)/kT of it (half, unmixed). Read as it stood, a second's step read a layer
// a second old; with what came read laid, a second's gas made as fast as it leaves read all of it at the mouth
bool World::gas_at_over(CellId cell, const CellState &state, double z, double seconds, std::vector<double> &out) const {
	if (!known(cell)) {
		return gas_at(cell, state, z, out);
	}
	const CellMeta &m = meta_[static_cast<size_t>(cell.index)]; // (not copied: a column's shape is a vector)
	double f = 0.0;
	for (const int32_t s : m.layer_species) {
		f += s >= 0 ? static_cast<double>(state.amount[static_cast<size_t>(s)]) * MOL_PER_QUANTUM : 0.0;
	}
	const double since = std::max(f - m.layer_seen, 0.0), kt = m.gas_mixing > 0.0 ? m.gas_mixing * seconds : 0.0;
	const double unmixed = kt > 1e-9 ? (1.0 - chem::exp(-kt)) / kt : 1.0 - 0.5 * kt;
	const double came = kt > 1e-9 ? since * (1.0 - unmixed) / kt : since * (0.5 - kt / 6.0);
	double share = 0.0;
	return profile_at(*table_, m, m.layered * unmixed + came, state, z, out, share);
}

// (Stage 753) its layer as a step ends, over that step, solved exactly at the step's rates (its length none of the law's,
// GAME_SPEC §3 The step's length): what it held mixes at its rate, e^-kt of it left; what of its gases came over the step
// (a pour landing, a gas made under it), come evenly, lies but for what mixed since it came, (1 - e^-kt)/kt of it, half
// the step old; of what went, the layer's share at its mouth went from it, as evenly
void World::settle_layer(CellId cell, const CellState &state, double seconds) {
	if (!known(cell)) {
		return;
	}
	CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (!(m.gas_height > 0.0) || m.layer_species[0] < 0) {
		return;
	}
	double f = 0.0;
	for (const int32_t s : m.layer_species) {
		f += s >= 0 ? static_cast<double>(state.amount[static_cast<size_t>(s)]) * MOL_PER_QUANTUM : 0.0;
	}
	const double came = f - m.layer_seen, kt = m.gas_mixing > 0.0 ? m.gas_mixing * seconds : 0.0;
	const double kept = kt > 0.0 ? chem::exp(-kt) : 1.0, unmixed = kt > 1e-9 ? (1.0 - kept) / kt : 1.0 - 0.5 * kt;
	double layered = m.layered * kept, age = m.layer_age + seconds;
	if (came > 0.0) {
		const double lies = came * unmixed;
		age = (age * layered + 0.5 * seconds * lies) / (layered + lies); // (what came is young)
		layered += lies;
	} else if (came < 0.0 && layered > 0.0) {
		std::vector<double> at;
		double share = 0.0, there = 0.0;
		profile_at(*table_, m, m.layered, state, m.gas_mouth, at, share);
		for (const int32_t s : m.layer_species) {
			there += s >= 0 ? at[static_cast<size_t>(s)] : 0.0;
		}
		layered += came * unmixed * (there > 0.0 ? std::min(share / there, 1.0) : 0.0);
	}
	const double now = std::clamp(layered, 0.0, f), aged = now > 0.0 ? age : 0.0;
	m.layered = now; // (no touch, as set_gas_layer's: a solve again each step for a layer's age, alum's 54 times the work)
	m.layer_age = aged;
	m.layer_seen = f;
}

Refusal World::set_mixing(CellId cell, double mixing) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!good_conductance(mixing)) {
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].mixing != mixing) {
		meta_[static_cast<size_t>(cell.index)].mixing = mixing;
		touch(static_cast<size_t>(cell.index)); // (Stage 75: set again as it was, it draws none)
	}
	return Refusal::None;
}

// (GAME_SPEC §4.7, Stage 266) the step's parts held off: between steps, as the mixing; the world's own cells hold none
Refusal World::set_off(CellId cell, uint16_t off) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if ((off & ~ALL_PROCESSES) != 0 || (off != 0 && own_cell(meta_[static_cast<size_t>(cell.index)]))) {
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].off != off) {
		meta_[static_cast<size_t>(cell.index)].off = off;
		++topology_version_; // (what the step's parts read their cells and edges by: the gas tree, the columns)
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

// (GAME_SPEC §4.7, Stage 270) the ideal limits a cell's rates are read at: between steps, as its stirring; a rate, no
// part of what the step's parts walk
// (Stage 428) a layer's head: the simulation's own, as a step begins and ends (no MidStep refusal, as press_layer)
Refusal World::set_head(CellId layer, double pa) {
	if (!known(layer)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(layer.index)];
	if (!m.layer || !good_conductance(pa)) {
		return Refusal::BadValue;
	}
	if (m.head != pa) {
		m.head = pa;
		touch(static_cast<size_t>(layer.index));
	}
	return Refusal::None;
}

Refusal World::set_drops(CellId top, double drop, double share, double grown, bool sink) {
	if (!known(top)) {
		return Refusal::UnknownCell;
	}
	if (!good_drops(drop, share, grown)) {
		return Refusal::BadValue;
	}
	CellMeta &m = meta_[static_cast<size_t>(top.index)];
	m.drop = drop;
	m.drops = share;
	m.grown = grown;
	m.drops_sink = sink;
	return Refusal::None;
}

Refusal World::set_mixed(CellId top, int64_t ticks) {
	if (!known(top)) {
		return Refusal::UnknownCell;
	}
	meta_[static_cast<size_t>(top.index)].mixed_ticks = ticks;
	return Refusal::None;
}

Refusal World::set_ideal(CellId cell, uint16_t ideal) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if ((ideal & ~ALL_IDEALS) != 0) {
		return Refusal::BadValue;
	}
	if (meta_[static_cast<size_t>(cell.index)].ideal != ideal) {
		meta_[static_cast<size_t>(cell.index)].ideal = ideal;
		if ((ideal & ideal_bit(Ideal::Sizes)) != 0) { // (Stage 509: one size a solid from here on)
			cells_[static_cast<size_t>(cell.index)].grades.clear();
		}
		touch(static_cast<size_t>(cell.index));
	}
	return Refusal::None;
}

Refusal World::set_edge_off(EdgeId edge, uint16_t off) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size()) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if ((off & ~ALL_PROCESSES) != 0 || (off != 0 && (own_cell(meta_[static_cast<size_t>(e.a.index)]) || own_cell(meta_[static_cast<size_t>(e.b.index)])))) {
		return Refusal::BadValue;
	}
	if (e.off != off) {
		e.off = off;
		++topology_version_;
	}
	return Refusal::None;
}

// (GAME_SPEC §4.8, Stage 267) the edges by kind and by cell: kept by every call that makes an edge or changes what it is
void World::adjoin(size_t edge) {
	const Edge &e = edges_[edge];
	const size_t most = static_cast<size_t>(std::max(e.a.index, e.b.index)) + 1;
	if (adjacent_.size() < most) {
		adjacent_.resize(most);
	}
	adjacent_[static_cast<size_t>(e.a.index)].push_back(static_cast<int32_t>(edge));
	adjacent_[static_cast<size_t>(e.b.index)].push_back(static_cast<int32_t>(edge));
	if (kinds_.size() <= edge) {
		kinds_.resize(edge + 1, 0);
	}
	relink(edge);
}

void World::relink(size_t edge) {
	const uint16_t now = link_kinds(edges_[edge]), was = kinds_[edge];
	if (now == was) {
		return;
	}
	const auto at = static_cast<int32_t>(edge);
	for (size_t k = 0; k < LINK_KINDS; ++k) {
		const auto bit = static_cast<uint16_t>(1u << k);
		std::vector<int32_t> &list = links_[k];
		if ((now & bit) != 0 && (was & bit) == 0) {
			list.insert(std::lower_bound(list.begin(), list.end(), at), at);
		} else if ((now & bit) == 0 && (was & bit) != 0) {
			list.erase(std::lower_bound(list.begin(), list.end(), at));
		}
	}
	kinds_[edge] = now;
}

void World::link_all() {
	kinds_.assign(edges_.size(), 0);
	for (std::vector<int32_t> &list : links_) {
		list.clear();
	}
	adjacent_.assign(meta_.size(), {});
	for (size_t e = 0; e < edges_.size(); ++e) {
		adjoin(e);
	}
}

// (GAME_SPEC §4.9, Stage 268) the cells by role: kept by every call that makes a cell or changes what it is
void World::recast(size_t cell) {
	if (roles_.size() <= cell) {
		roles_.resize(cell + 1, 0);
	}
	const uint16_t now = cell_roles(meta_[cell]), was = roles_[cell];
	if (now == was) {
		return;
	}
	const auto at = static_cast<int32_t>(cell);
	for (size_t r = 0; r < CELL_ROLES; ++r) {
		const auto bit = static_cast<uint16_t>(1u << r);
		std::vector<int32_t> &list = cast_[r];
		if ((now & bit) != 0 && (was & bit) == 0) {
			list.insert(std::lower_bound(list.begin(), list.end(), at), at);
		} else if ((now & bit) == 0 && (was & bit) != 0) {
			list.erase(std::lower_bound(list.begin(), list.end(), at));
		}
	}
	roles_[cell] = now;
}

void World::cast_all() {
	roles_.assign(meta_.size(), 0);
	for (std::vector<int32_t> &list : cast_) {
		list.clear();
	}
	for (size_t c = 0; c < meta_.size(); ++c) {
		recast(c);
	}
}

bool World::roles_kept() const {
	World fresh;
	fresh.meta_ = meta_;
	fresh.cast_all();
	return fresh.roles_ == roles_ && fresh.cast_ == cast_;
}

bool World::links_kept() const {
	World fresh;
	fresh.edges_ = edges_;
	fresh.meta_ = meta_;
	fresh.link_all();
	std::vector<std::vector<int32_t>> mine = adjacent_, theirs = fresh.adjacent_;
	mine.resize(std::max(mine.size(), theirs.size()));
	theirs.resize(mine.size());
	return fresh.kinds_ == kinds_ && fresh.links_ == links_ && mine == theirs;
}

std::vector<World::CircuitLink> World::circuit_links() const {
	std::vector<CircuitLink> out;
	const auto rods = static_cast<int32_t>(circuit_.electrodes.size());
	const auto node = [&](int32_t terminal) {
		return terminal < 0 ? -1 : terminal < rods ? circuit_.electrodes[static_cast<size_t>(terminal)].cell.index : cell_count() + terminal;
	};
	for (size_t k = 0; k < circuit_.elements.size(); ++k) {
		const Circuit::Element &e = circuit_.elements[k];
		const int32_t a = node(e.a), b = node(e.b);
		if (a >= 0 && b >= 0) {
			out.push_back(CircuitLink{ static_cast<int32_t>(k), a, b });
		}
	}
	return out;
}

std::vector<CellId> World::joined(CellId cell) const {
	if (!known(cell)) {
		return {};
	}
	const auto cells = static_cast<size_t>(cell_count());
	const std::vector<CircuitLink> wires = circuit_links();
	const size_t nodes = cells + static_cast<size_t>(std::max<int32_t>(circuit_.terminals, 0));
	std::vector<std::vector<int32_t>> wired(nodes);
	for (const CircuitLink &w : wires) {
		if (static_cast<size_t>(w.a) < nodes && static_cast<size_t>(w.b) < nodes) {
			wired[static_cast<size_t>(w.a)].push_back(w.b);
			wired[static_cast<size_t>(w.b)].push_back(w.a);
		}
	}
	std::vector<uint8_t> seen(nodes, 0);
	std::vector<int32_t> order{ cell.index };
	seen[static_cast<size_t>(cell.index)] = 1;
	for (size_t k = 0; k < order.size(); ++k) {
		const auto at = static_cast<size_t>(order[k]);
		const auto visit = [&](int32_t other) {
			if (other >= 0 && static_cast<size_t>(other) < nodes && !seen[static_cast<size_t>(other)]) {
				seen[static_cast<size_t>(other)] = 1;
				order.push_back(other);
			}
		};
		if (at < cells && k > 0 && meta_[at].reservoir) {
			continue; // (a reservoir bounds a part: the room's air joins every vessel to it, not each vessel to the others)
		}
		if (at < cells) {
			for (const int32_t x : edges_of(CellId{ static_cast<int32_t>(at) })) {
				const Edge &e = edges_[static_cast<size_t>(x)];
				if (e.open) {
					visit(e.a.index == static_cast<int32_t>(at) ? e.b.index : e.a.index);
				}
			}
		}
		for (const int32_t other : wired[at]) {
			visit(other);
		}
	}
	std::vector<CellId> out;
	for (size_t c = 0; c < cells; ++c) {
		if (seen[c]) {
			out.push_back(CellId{ static_cast<int32_t>(c) });
		}
	}
	return out;
}

Energy World::energy(CellId cell) const {
	if (!known(cell)) {
		return Energy{};
	}
	return Energy{ cells_[static_cast<size_t>(cell.index)].energy };
}

bool World::temperature(CellId cell, double &kelvin) const {
	if (!known(cell)) {
		return false;
	}
	const CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (m.reservoir) {
		kelvin = m.reservoir_temperature;
		return true;
	}
	const Thermal t = thermal_state(*table_, cells_[static_cast<size_t>(cell.index)], &m);
	kelvin = t.temperature;
	return t.defined;
}

// Particle counts follow the solids (GAME_SPEC §9: X1): a solid that is gone
// has no particles; one that appears is one lump until told otherwise.
void World::tend_particles(CellState &cell, SpeciesId species, bool even) {
	const SpeciesDef &def = table_->species(species);
	if (def.phase != Phase::Solid || def.wall) {
		return;
	}
	const auto s = static_cast<size_t>(species.index);
	if (!cell.grades.empty() && graded(cell, species)) { // (Stage 509) its sizes follow its amount
		Grades classes = grades_of(cell, species);
		if (cell.amount[s] > 0 && !even) {
			grow_alike(classes, static_cast<double>(cell.amount[s]));
		}
		put_grades(cell, species, std::move(classes));
		return;
	}
	if (cell.amount[s] == 0) {
		cell.particles[s] = 0;
	} else if (cell.particles[s] == 0) {
		cell.particles[s] = 1;
	}
}

void neutral_part(const SpeciesTable &table, std::vector<SpeciesAmount> &amounts) {
	const auto charge_of = [&](const SpeciesAmount &m) { return static_cast<int64_t>(table.species(m.species).charge); };
	int64_t net = 0;
	for (const SpeciesAmount &m : amounts) {
		net += charge_of(m) * m.amount.quanta;
	}
	// each round takes ions off the side in excess; a round that cannot fit the excess takes one ion of the smallest
	// charge, which leaves a smaller excess on the other side; bounded, then nothing charged
	for (int round = 0; round < 16 && net != 0; ++round) {
		const int64_t side = net > 0 ? 1 : -1, excess = net * side;
		SpeciesAmount *fits = nullptr, *least = nullptr;
		for (SpeciesAmount &m : amounts) {
			const int64_t z = charge_of(m) * side;
			if (z <= 0 || m.amount.quanta == 0) {
				continue;
			}
			if (z <= excess && (fits == nullptr || z > charge_of(*fits) * side || (z == charge_of(*fits) * side && m.amount.quanta > fits->amount.quanta))) {
				fits = &m;
			}
			if (least == nullptr || z < charge_of(*least) * side || (z == charge_of(*least) * side && m.amount.quanta > least->amount.quanta)) {
				least = &m;
			}
		}
		if (least == nullptr) {
			break;
		}
		SpeciesAmount &take = fits != nullptr ? *fits : *least;
		const int64_t z = charge_of(take) * side;
		const int64_t n = fits != nullptr ? std::min(excess / z, take.amount.quanta) : 1;
		take.amount.quanta -= n;
		net -= side * z * n;
	}
	if (net != 0) {
		for (SpeciesAmount &m : amounts) {
			if (charge_of(m) != 0) {
				m.amount.quanta = 0;
			}
		}
	}
}

// (Stage 513) of each of a solid's classes, the share that goes where `total` quanta of it do, by what `sizes` says of the
// nearest size (none of it named: none, every class alike). A class goes whole at most; what those named cannot give is
// the rest's, alike
static std::vector<double> shares_by_size(const Grades &classes, std::span<const SizeShare> sizes, double total, double molar_volume) {
	std::vector<double> weight(classes.size(), 0.0);
	bool any = false;
	for (size_t k = 0; k < classes.size(); ++k) {
		const double d = cbrt(classes[k].quanta / static_cast<double>(std::max<int64_t>(classes[k].count, 1)) * MOL_PER_QUANTUM * molar_volume * 6.0 / 3.14159265358979323846);
		double nearest = 0.0;
		for (const SizeShare &of : sizes) {
			if (of.species != classes[k].species || !(of.size_m > 0.0) || !(d > 0.0)) {
				continue;
			}
			const double apart = of.size_m > d ? of.size_m / d : d / of.size_m;
			if (!(nearest > 0.0) || apart < nearest) {
				nearest = apart;
				weight[k] = std::max(of.share, 0.0);
			}
		}
		any = any || weight[k] > 0.0;
	}
	if (!any) {
		return {};
	}
	std::vector<double> out(classes.size(), 0.0);
	for (int pass = 0; pass < 2; ++pass) {
		for (size_t round = 0; round <= classes.size() && total > 0.0; ++round) {
			double of = 0.0;
			for (size_t k = 0; k < classes.size(); ++k) {
				of += out[k] < 1.0 ? classes[k].quanta * weight[k] : 0.0;
			}
			if (!(of > 0.0)) {
				break;
			}
			const double by = total / of;
			double left = 0.0;
			for (size_t k = 0; k < classes.size(); ++k) {
				if (out[k] < 1.0) {
					const double more = std::min(by * weight[k], 1.0 - out[k]);
					left += (by * weight[k] - more) * classes[k].quanta;
					out[k] = more < by * weight[k] ? 1.0 : out[k] + more;
				}
			}
			total = left > 1e-12 * total ? left : 0.0;
		}
		std::fill(weight.begin(), weight.end(), 1.0);
	}
	return out;
}

// (Stage 509, GAME_SPEC §9 Sizes) a solid's grains as they move with `m` of it, by their sizes: what is left and what
// `dst` then holds. Whole grains go, each size's share of them to the nearest (of few large ones among many small, none
// until half a one's due). False where one size moves, onto none of it or onto its like: its count goes as it did before
// (Stage 513) `sizes`: which of its sizes go
static bool sizes_move(const CellState &src, const CellState &dst, const SpeciesAmount &m, bool keeps, std::span<const SizeShare> sizes, double molar_volume, Grades &left, Grades &there) {
	const auto s = static_cast<size_t>(m.species.index);
	const bool sized = (!src.grades.empty() && graded(src, m.species)) || (!dst.grades.empty() && graded(dst, m.species));
	if (!sized) {
		if (!keeps || dst.amount[s] <= 0 || dst.particles[s] <= 0) {
			return false;
		}
		const double a = static_cast<double>(src.amount[s]) / static_cast<double>(src.particles[s]), b = static_cast<double>(dst.amount[s]) / static_cast<double>(dst.particles[s]);
		constexpr double alike = GRADES_ALIKE * GRADES_ALIKE * GRADES_ALIKE;
		if (a <= alike * b && b <= alike * a) {
			return false;
		}
	}
	left = grades_of(src, m.species);
	there = grades_of(dst, m.species);
	const double share = static_cast<double>(m.amount.quanta) / static_cast<double>(src.amount[s]);
	Grades goes = left;
	if (share < 1.0) {
		const std::vector<double> of = shares_by_size(left, sizes, static_cast<double>(m.amount.quanta), molar_volume);
		double moved = 0.0;
		for (size_t k = 0; k < goes.size(); ++k) {
			Grade &g = goes[k];
			const int64_t had = g.count;
			g.count = std::min(static_cast<int64_t>(static_cast<double>(had) * (of.empty() ? share : of[k]) + 0.5), had);
			g.quanta *= static_cast<double>(g.count) / static_cast<double>(had);
			moved += g.quanta;
		}
		if (!(moved > 0.0)) { // (under half a grain of any: a piece of the most numerous, as one was split before)
			size_t most = 0; // (Stage 513: of the sizes that go)
			for (size_t k = 1; k < left.size(); ++k) {
				const double a = static_cast<double>(left[most].count) * (of.empty() ? 1.0 : of[most]), b = static_cast<double>(left[k].count) * (of.empty() ? 1.0 : of[k]);
				most = b > a ? k : most;
			}
			goes[most] = Grade{ m.species.index, 1, static_cast<double>(m.amount.quanta) };
			moved = goes[most].quanta;
			left[most].count += 1; // (the rest of it stays a grain)
		}
		const double to = static_cast<double>(m.amount.quanta) / moved;
		for (size_t k = 0; k < goes.size(); ++k) {
			goes[k].quanta *= to;
			left[k].count -= goes[k].count;
			left[k].quanta = left[k].count > 0 ? std::max(left[k].quanta - goes[k].quanta, 0.0) : 0.0;
		}
	} else {
		left.clear();
	}
	there.insert(there.end(), goes.begin(), goes.end());
	if (!keeps) { // (one size there: its count theirs)
		Grade all{ m.species.index, 0, 0.0 };
		for (const Grade &g : there) {
			all.count += g.count;
			all.quanta += g.quanta;
		}
		there.assign(1, all);
	}
	return true;
}

Refusal World::transfer(EdgeId edge, CellId from, std::span<const SpeciesAmount> amounts, Energy energy, std::span<const SizeShare> sizes) {
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	const Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!(from == e.a) && !(from == e.b)) {
		return Refusal::NotOnEdge;
	}
	const CellId to = from == e.a ? e.b : e.a;
	CellState &src = cells_[static_cast<size_t>(from.index)];
	CellState &dst = cells_[static_cast<size_t>(to.index)];
	const bool reservoir = meta_[static_cast<size_t>(from.index)].reservoir || meta_[static_cast<size_t>(to.index)].reservoir;

	// Validate everything before changing anything. A species may be listed
	// more than once: its amounts add up.
	std::vector<SpeciesAmount> moved;
	moved.reserve(amounts.size());
	for (const SpeciesAmount &item : amounts) {
		if (!table_->has(item.species)) {
			return Refusal::UnknownSpecies;
		}
		if (item.amount.quanta < 0) {
			return Refusal::NegativeAmount;
		}
		if (item.amount.quanta == 0) {
			continue;
		}
		if (reservoir) {
			return Refusal::Reservoir;
		}
		if (table_->species(item.species).wall && !e.glass) {
			return Refusal::Wall;
		}
		if (!e.glass && (e.phases & phase_bit(table_->species(item.species).phase)) == 0 && !(e.pumps && table_->species(item.species).phase == Phase::Gas) &&
				!((e.deposit > 0.0 || e.feeds || e.burnt > 0.0) && table_->species(item.species).phase == Phase::Gas) && !(e.soot > 0.0 && table_->species(item.species).phase == Phase::Solid)) {
			return Refusal::PhaseNotAllowed; // (Stage 591: along a wall's glass, its glass and what lies on it) (Stage 538: a wall in a flame, its soot) (Stage 101: a pump's edge passes the gas it pumps; Stage 425: a wall's face, the gas it takes or gives)
		}
		bool merged = false;
		for (SpeciesAmount &m : moved) {
			if (m.species == item.species) {
				if (add_overflows(m.amount.quanta, item.amount.quanta)) {
					return Refusal::Overflow;
				}
				m.amount.quanta += item.amount.quanta;
				merged = true;
				break;
			}
		}
		if (!merged) {
			moved.push_back(item);
		}
	}
	neutral_part(*table_, moved);
	std::erase_if(moved, [](const SpeciesAmount &m) { return m.amount.quanta == 0; });
	for (const SpeciesAmount &m : moved) {
		const auto s = static_cast<size_t>(m.species.index);
		if (src.amount[s] < m.amount.quanta) {
			return Refusal::Insufficient;
		}
		if (add_overflows(dst.amount[s], m.amount.quanta)) {
			return Refusal::Overflow;
		}
	}
	if (energy.quanta == std::numeric_limits<int64_t>::min() || add_overflows(src.energy, -energy.quanta) || add_overflows(dst.energy, energy.quanta)) {
		return Refusal::Overflow;
	}
	if (moved.empty() && energy.quanta == 0) {
		return Refusal::None; // nothing to move, nothing to record
	}
	// (Stage 75: what moves, and only that, draws a revision; an energy alone leaves what they hold as it was)
	if (moved.empty()) {
		touch_energy(static_cast<size_t>(from.index));
		touch_energy(static_cast<size_t>(to.index));
	} else {
		touch(static_cast<size_t>(from.index));
		touch(static_cast<size_t>(to.index));
	}

	Grades left, there; // (Stage 509)
	for (const SpeciesAmount &m : moved) {
		const auto s = static_cast<size_t>(m.species.index);
		// a solid's particles go with it, in proportion: at least one with what
		// moves, at least one left with what stays
		const SpeciesDef &def = table_->species(m.species);
		if (def.phase == Phase::Solid && !def.wall && src.particles[s] > 0 && sizes_move(src, dst, m, !ideal(Ideal::Sizes, to), sizes, def.molar_volume, left, there)) { // (Stage 509)
			src.amount[s] -= m.amount.quanta;
			dst.amount[s] += m.amount.quanta;
			put_grades(src, m.species, std::move(left));
			put_grades(dst, m.species, std::move(there));
			continue;
		}
		if (def.phase == Phase::Solid && !def.wall && src.particles[s] > 0) {
			int64_t go = src.particles[s];
			if (m.amount.quanta < src.amount[s]) {
				go = static_cast<int64_t>(static_cast<double>(src.particles[s]) * (static_cast<double>(m.amount.quanta) / static_cast<double>(src.amount[s])));
				go = go < 1 ? 1 : go;
				src.particles[s] = src.particles[s] - go < 1 ? 1 : src.particles[s] - go;
			} else {
				src.particles[s] = 0;
			}
			dst.particles[s] += go;
		}
		src.amount[s] -= m.amount.quanta;
		dst.amount[s] += m.amount.quanta;
		tend_particles(src, m.species);
		tend_particles(dst, m.species);
	}
	src.energy -= energy.quanta;
	dst.energy += energy.quanta;
	book(LedgerEntry{ LedgerEntry::Kind::Transfer, edge, from, to, std::move(moved), energy, 0 });
	return Refusal::None;
}

Refusal World::transform(CellId cell, const Reaction &reaction, int64_t extent) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (reaction.table() != table_) {
		return Refusal::ForeignReaction;
	}
	if (meta_[static_cast<size_t>(cell.index)].reservoir) {
		return Refusal::Reservoir;
	}
	if (extent == 0) {
		return Refusal::None;
	}
	CellState &state = cells_[static_cast<size_t>(cell.index)];
	std::vector<SpeciesAmount> delta;
	delta.reserve(reaction.terms().size());
	for (const Term &t : reaction.terms()) {
		if (mul_overflows(t.nu, extent)) {
			return Refusal::Overflow;
		}
		const int64_t d = static_cast<int64_t>(t.nu) * extent;
		const int64_t have = state.amount[static_cast<size_t>(t.species.index)];
		if (add_overflows(have, d)) {
			return Refusal::Overflow;
		}
		if (have + d < 0) {
			return Refusal::Insufficient;
		}
		delta.push_back(SpeciesAmount{ t.species, Amount{ d } });
	}
	touch(static_cast<size_t>(cell.index));
	// (Stage 509: a reaction of a solid's whole, its water's going, takes each grain alike; one at its surface, a length)
	const rates::Law *law = rates::law_of(reaction.kinetics().law);
	const bool whole = law != nullptr && law->whole;
	for (const SpeciesAmount &d : delta) {
		state.amount[static_cast<size_t>(d.species.index)] += d.amount.quanta;
		tend_particles(state, d.species, whole);
	}
	book(LedgerEntry{ LedgerEntry::Kind::Transform, EdgeId{}, cell, CellId{}, std::move(delta), Energy{}, extent });
	return Refusal::None;
}

Refusal World::settle(CellId cell, std::span<const SpeciesAmount> delta) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (meta_[static_cast<size_t>(cell.index)].reservoir) {
		return Refusal::Reservoir;
	}
	CellState &state = cells_[static_cast<size_t>(cell.index)];
	// it keeps every element and the charge, or it is no combination of reactions
	std::array<int64_t, MAX_ELEMENTS> atoms{};
	int64_t charge = 0;
	bool any = false;
	for (const SpeciesAmount &d : delta) {
		if (!table_->has(d.species)) {
			return Refusal::UnknownSpecies;
		}
		const int64_t q = d.amount.quanta;
		const int64_t have = state.amount[static_cast<size_t>(d.species.index)];
		if (add_overflows(have, q)) {
			return Refusal::Overflow;
		}
		if (have + q < 0) {
			return Refusal::Insufficient;
		}
		const SpeciesDef &def = table_->species(d.species);
		for (size_t e = 0; e < atoms.size(); ++e) {
			if (mul_overflows(q, def.atoms[e]) || add_overflows(atoms[e], q * def.atoms[e])) {
				return Refusal::Overflow;
			}
			atoms[e] += q * def.atoms[e];
		}
		if (mul_overflows(q, def.charge) || add_overflows(charge, q * def.charge)) {
			return Refusal::Overflow;
		}
		charge += q * def.charge;
		any = any || q != 0;
	}
	if (charge != 0 || std::any_of(atoms.begin(), atoms.end(), [](int64_t a) { return a != 0; })) {
		return Refusal::Unbalanced;
	}
	if (!any) {
		return Refusal::None;
	}
	touch(static_cast<size_t>(cell.index));
	std::vector<SpeciesAmount> moved;
	moved.reserve(delta.size());
	for (const SpeciesAmount &d : delta) {
		if (d.amount.quanta != 0) {
			state.amount[static_cast<size_t>(d.species.index)] += d.amount.quanta;
			tend_particles(state, d.species);
			moved.push_back(d);
		}
	}
	book(LedgerEntry{ LedgerEntry::Kind::Transform, EdgeId{}, cell, CellId{}, std::move(moved), Energy{}, 0 });
	return Refusal::None;
}

Refusal World::conduct(std::span<const Leg> legs) {
	if (legs.empty()) {
		return Refusal::None;
	}
	// every cell's change over all the legs, validated before anything changes
	struct Change {
		size_t cell;
		SparseCounts amount; // by species, signed
		int64_t energy = 0;
		int64_t charge = 0;
	};
	std::vector<Change> changes;
	const auto species = static_cast<size_t>(table_->species_count());
	const auto change_of = [&](CellId c) -> Change & {
		const auto i = static_cast<size_t>(c.index);
		for (Change &ch : changes) {
			if (ch.cell == i) {
				return ch;
			}
		}
		changes.push_back(Change{ i, SparseCounts(species), 0, 0 });
		return changes.back();
	};
	int64_t electrons = 0;
	bool overflow = false;
	const auto add = [&](auto &&to, int64_t by) { // (a number, or a species' place)
		overflow = overflow || add_overflows(to, by);
		if (!overflow) {
			to += by;
		}
	};
	for (const Leg &leg : legs) {
		if (leg.edge.index < 0 || static_cast<size_t>(leg.edge.index) >= edges_.size() || !edges_[static_cast<size_t>(leg.edge.index)].open) {
			return Refusal::UnknownEdge;
		}
		const Edge &e = edges_[static_cast<size_t>(leg.edge.index)];
		if (!known(leg.a) || !known(leg.b)) {
			return Refusal::UnknownCell;
		}
		if (!((leg.a == e.a && leg.b == e.b) || (leg.a == e.b && leg.b == e.a))) {
			return Refusal::NotOnEdge;
		}
		const bool reservoir = meta_[static_cast<size_t>(leg.a.index)].reservoir || meta_[static_cast<size_t>(leg.b.index)].reservoir;
		if (leg.energy.quanta == std::numeric_limits<int64_t>::min()) {
			return Refusal::Overflow;
		}
		if (leg.kind == Leg::Kind::Energy) {
			if (!leg.metal.empty() || !leg.liquid.empty() || leg.electrons != 0) {
				return Refusal::BadValue;
			}
		} else if (reservoir && (!leg.metal.empty() || !leg.liquid.empty())) {
			return Refusal::Reservoir;
		}
		std::array<int64_t, MAX_ELEMENTS> atoms{};
		int64_t charge = 0;
		const auto count = [&](const SpeciesAmount &m, int64_t sign) -> Refusal {
			if (!table_->has(m.species)) {
				return Refusal::UnknownSpecies;
			}
			const SpeciesDef &def = table_->species(m.species);
			if (def.wall) {
				return Refusal::Wall;
			}
			if (mul_overflows(def.charge, m.amount.quanta)) {
				return Refusal::Overflow;
			}
			for (size_t k = 0; k < atoms.size(); ++k) {
				if (mul_overflows(def.atoms[k], m.amount.quanta)) {
					return Refusal::Overflow;
				}
				add(atoms[k], sign * def.atoms[k] * m.amount.quanta);
			}
			add(charge, sign * def.charge * m.amount.quanta);
			return Refusal::None;
		};
		if (leg.kind == Leg::Kind::Electrode) {
			for (const SpeciesAmount &m : leg.metal) {
				if (const Refusal r = count(m, 1); r != Refusal::None) {
					return r;
				}
				add(change_of(leg.a).amount[static_cast<size_t>(m.species.index)], m.amount.quanta);
			}
			for (const SpeciesAmount &m : leg.liquid) {
				if (const Refusal r = count(m, 1); r != Refusal::None) {
					return r;
				}
				add(change_of(leg.b).amount[static_cast<size_t>(m.species.index)], m.amount.quanta);
			}
			// balanced in every element, its species' charge the electrons it took in (a reduction: Ox + n e- -> Red)
			bool balanced = charge == -leg.electrons && leg.electrons != 0;
			for (const int64_t v : atoms) {
				balanced = balanced && v == 0;
			}
			if (!balanced) {
				return Refusal::Unbalanced;
			}
			add(electrons, leg.electrons);
			add(change_of(leg.b).charge, charge); // the liquid takes the ions' charge; the metal's solids none
		} else if (leg.kind == Leg::Kind::Migration) {
			if (!leg.metal.empty() || leg.electrons != 0) {
				return Refusal::BadValue;
			}
			for (const SpeciesAmount &m : leg.liquid) {
				if (m.amount.quanta < 0) {
					return Refusal::NegativeAmount;
				}
				if (table_->has(m.species) && table_->species(m.species).phase != Phase::Aqueous) {
					return Refusal::PhaseNotAllowed;
				}
				if (const Refusal r = count(m, 1); r != Refusal::None) {
					return r;
				}
				add(change_of(leg.a).amount[static_cast<size_t>(m.species.index)], -m.amount.quanta);
				add(change_of(leg.b).amount[static_cast<size_t>(m.species.index)], m.amount.quanta);
			}
			add(change_of(leg.a).charge, -charge);
			add(change_of(leg.b).charge, charge);
		}
		add(change_of(leg.a).energy, -leg.energy.quanta);
		add(change_of(leg.b).energy, leg.energy.quanta);
		if (overflow) {
			return Refusal::Overflow;
		}
	}
	// the electrons one electrode gives the other takes; no cell is left charged
	if (electrons != 0) {
		return Refusal::Unbalanced;
	}
	for (const Change &ch : changes) {
		if (ch.charge != 0) {
			return Refusal::Charged;
		}
	}
	for (const Change &ch : changes) {
		const CellState &state = cells_[ch.cell];
		for (size_t s = ch.amount.first(); s < species; s = ch.amount.after(s)) {
			if (ch.amount[s] == 0) {
				continue;
			}
			if (add_overflows(state.amount[s], ch.amount[s])) {
				return Refusal::Overflow;
			}
			if (state.amount[s] + ch.amount[s] < 0) {
				return Refusal::Insufficient;
			}
		}
		if (add_overflows(state.energy, ch.energy)) {
			return Refusal::Overflow;
		}
	}
	// apply
	for (const Change &ch : changes) {
		CellState &state = cells_[ch.cell];
		const bool matter = ch.amount.any();
		if (matter) {
			touch(ch.cell);
		} else if (ch.energy != 0) {
			touch_energy(ch.cell);
		}
		for (size_t s = ch.amount.first(); s < species; s = ch.amount.after(s)) {
			if (ch.amount[s] != 0) {
				state.amount[s] += ch.amount[s];
				tend_particles(state, SpeciesId{ static_cast<int32_t>(s) });
			}
		}
		state.energy += ch.energy;
	}
	LedgerEntry entry{ LedgerEntry::Kind::Conduct, EdgeId{}, CellId{}, CellId{}, {}, Energy{}, 0 };
	entry.legs.assign(legs.begin(), legs.end());
	book(std::move(entry));
	return Refusal::None;
}

Refusal World::connect(CellId a, CellId b, PhaseMask phases, EdgeId *made, double conductance) {
	if (!good_conductance(conductance)) {
		return Refusal::BadValue;
	}
	if (!known(a) || !known(b)) {
		return Refusal::UnknownCell;
	}
	if (a == b) {
		return Refusal::SameCell;
	}
	edges_.push_back(Edge{ a, b, phases, true, conductance });
	adjoin(edges_.size() - 1);
	++topology_version_;
	refresh_sealed();
	if (made != nullptr) {
		*made = EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
	}
	return Refusal::None;
}

Refusal World::connect(CellId a, CellId b, PhaseMask phases, const Conduit &conduit, uint8_t foot, EdgeId *made, double conductance) {
	if (conduit.count == 0) {
		return connect(a, b, phases, made, conductance);
	}
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!good_conductance(conductance) || !good(conduit)) {
		return Refusal::BadValue;
	}
	if (!known(a) || !known(b)) {
		return Refusal::UnknownCell;
	}
	if (a == b) {
		return Refusal::SameCell;
	}
	Edge e{ a, b, phases, true, conductance };
	e.conduit = conduit;
	e.port_a = (foot & 1u) != 0 ? 0.0 : PORT_TOP;
	e.port_b = (foot & 2u) != 0 ? 0.0 : PORT_TOP;
	edges_.push_back(e);
	const size_t at = edges_.size() - 1;
	adjoin(at);
	++topology_version_;
	const std::vector<CellMeta> was = meta_;
	refresh_sealed();
	if (!full_where_sealed(was)) { // (as set_conduit: a vessel it would seal not full at the room's pressure)
		edges_[at].open = false;
		meta_ = was;
		touch_all();
		return Refusal::WouldSeal;
	}
	weigh(a); // (Stage 94, as set_conduit: what crosses it may fall or be lifted)
	weigh(b);
	if (made != nullptr) {
		*made = EdgeId{ static_cast<int32_t>(at) };
	}
	return Refusal::None;
}

CellId World::add_layer_under(CellId lower, Refusal *why) {
	const auto refuse = [&](Refusal r) {
		if (why != nullptr) {
			*why = r;
		}
		return CellId{};
	};
	// (between steps, a command's transfers already in the step's ledger: an empty cell changes no total, and the
	// step's trace starts with it empty; never inside a step's processes)
	if (!known(lower)) {
		return refuse(Refusal::UnknownCell);
	}
	const CellMeta &over = meta_[static_cast<size_t>(lower.index)];
	if (!over.layer && !(over.column_volume > 0.0)) {
		return refuse(Refusal::BadValue); // a column grows under its top or its last layer
	}
	const auto species = static_cast<size_t>(table_->species_count());
	names_.push_back(names_[static_cast<size_t>(lower.index)] + "+");
	CellMeta m;
	m.layer = true;
	m.room = open_.room;
	m.ideal = over.ideal; // (Stage 270: its column's limits)
	meta_.push_back(m);
	const CellState none{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	cells_.push_back(none);
	revision_.push_back(0);
	matter_revision_.push_back(0);
	touch(revision_.size() - 1);
	before_.cells.push_back(none); // (the step's trace starts with it, empty)
	const CellId made{ static_cast<int32_t>(cells_.size() - 1) };
	Edge e{ made, lower, PHASES_ALL, true, 0.0 };
	e.column = true;
	edges_.push_back(e);
	adjoin(edges_.size() - 1);
	++topology_version_;
	// (Stage 88) under a sealed vessel's top it stands at the vessel's pressure, as the cell over it does
	refresh_sealed();
	CellMeta &mine = meta_[static_cast<size_t>(made.index)];
	if (mine.pressed) {
		const CellMeta &up = meta_[static_cast<size_t>(lower.index)];
		if (up.layer) {
			mine.over = up.over;
		} else {
			const Thermal t = thermal_state(*table_, cells_[static_cast<size_t>(lower.index)], &up);
			mine.over = t.defined && t.pressure > 0.0 ? t.pressure - open_.room : 0.0;
		}
		touch(static_cast<size_t>(made.index));
	}
	recast(static_cast<size_t>(made.index)); // (Stage 268)
	if (why != nullptr) {
		*why = Refusal::None;
	}
	return made;
}

Refusal World::connect_side(CellId a, CellId b, EdgeId *made) {
	if (!known(a) || !known(b)) {
		return Refusal::UnknownCell;
	}
	if (a == b) {
		return Refusal::SameCell;
	}
	if (!meta_[static_cast<size_t>(a.index)].layer || !meta_[static_cast<size_t>(b.index)].layer) {
		return Refusal::BadValue; // (two layers side by side)
	}
	Edge e{ a, b, static_cast<PhaseMask>(PHASES_LIQUID | phase_bit(Phase::Solid)), true, 0.0 };
	e.side = true;
	edges_.push_back(e);
	adjoin(edges_.size() - 1);
	++topology_version_;
	if (made != nullptr) {
		*made = EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
	}
	return Refusal::None;
}

Refusal World::set_side(CellId layer, double share, uint8_t side, bool held) {
	if (!known(layer)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(layer.index)];
	if (!m.layer || !(share >= 0.0 && share < 1.0) || side > 1) {
		return Refusal::BadValue;
	}
	const bool moved = m.share != share || m.side != side;
	m.share = share;
	m.side = side;
	m.held = held && share > 0.0;
	touch(static_cast<size_t>(layer.index));
	recast(static_cast<size_t>(layer.index)); // (Stage 268)
	if (moved) {
		++topology_version_; // (a column's share and side are what its columns are read by: Simulation::find_columns)
	}
	return Refusal::None;
}

Refusal World::set_divider(CellId layer, const CellMeta::Divider &divider) {
	if (!known(layer)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(layer.index)];
	if (!m.layer || !(divider.thickness >= 0.0) || !(divider.formation >= 1.0) || !(divider.conductivity >= 0.0) || (divider.thickness > 0.0 && !(m.share > 0.0)) || !divider_valid(divider, table_->species_count())) {
		return Refusal::BadValue;
	}
	m.divider = divider;
	touch(static_cast<size_t>(layer.index));
	return Refusal::None;
}

Refusal World::set_age(EdgeId edge, double age, std::vector<FrontUse> front) {
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size()) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!(e.side || e.column || e.membrane || e.tube >= 0 || e.phases == phase_bit(Phase::Aqueous)) || !(age >= 0.0) || !(age - age == 0.0)) { // (Stage 909: a column's)
		return Refusal::BadValue;
	}
	e.age = age;
	e.front = std::move(front);
	return Refusal::None;
}

Refusal World::use_front(EdgeId edge, const FrontUse &use) {
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size()) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!e.column || !(use.upper >= 0.0) || !(use.lower >= 0.0) || use.upper - use.upper != 0.0 || use.lower - use.lower != 0.0) {
		return Refusal::BadValue;
	}
	for (FrontUse &had : e.front) {
		if (had.a == use.a && had.b == use.b) {
			had.upper += use.upper;
			had.lower += use.lower;
			return Refusal::None;
		}
	}
	e.front.push_back(use);
	return Refusal::None;
}

// (Stage 900) a column's cells from its top down along the open column edges (each a layer `a` under `b`), the top first
static std::vector<uint8_t> column_cells(const std::vector<Edge> &edges, size_t n, size_t top) {
	std::vector<uint8_t> in(n, 0);
	in[top] = 1;
	for (bool grew = true; grew;) {
		grew = false;
		for (const Edge &e : edges) {
			if (e.open && e.column && in[static_cast<size_t>(e.b.index)] && !in[static_cast<size_t>(e.a.index)]) {
				in[static_cast<size_t>(e.a.index)] = 1;
				grew = true;
			}
		}
	}
	return in;
}

Refusal World::set_mouth(CellId inner_top, CellId outer_top, double height, double area, const CellMeta::Divider &membrane) {
	if (!known(inner_top) || !known(outer_top)) {
		return Refusal::UnknownCell;
	}
	if (inner_top == outer_top) {
		return Refusal::SameCell;
	}
	const auto vessel_top = [&](CellId top) {
		const CellMeta &m = meta_[static_cast<size_t>(top.index)];
		if (!(m.column_volume > 0.0) || m.layer || m.frozen || m.reservoir) {
			return false;
		}
		for (const Edge &e : edges_) { // (a split vessel's layers stand at a share: not one column)
			if (e.open && e.column && e.b == top && meta_[static_cast<size_t>(e.a.index)].share > 0.0) {
				return false;
			}
		}
		return true;
	};
	CellMeta &m = meta_[static_cast<size_t>(inner_top.index)];
	const CellMeta &outer = meta_[static_cast<size_t>(outer_top.index)];
	if (!vessel_top(inner_top) || !vessel_top(outer_top) || outer.mouth.into == inner_top.index || (m.mouth.into >= 0 && m.mouth.into != outer_top.index)) {
		return Refusal::BadValue;
	}
	if (!(height >= 0.0) || !(height <= column_height(outer, outer.column_volume)) || !(area > 0.0) || !std::isfinite(area) || !membrane.membrane() || !(membrane.formation >= 1.0) ||
			!(membrane.conductivity >= 0.0) || !divider_valid(membrane, table_->species_count())) {
		return Refusal::BadValue;
	}
	const bool moved = m.mouth.into != outer_top.index;
	m.mouth.into = outer_top.index;
	m.mouth.height = height;
	m.mouth.area = area;
	m.mouth.membrane = membrane;
	touch(static_cast<size_t>(inner_top.index));
	if (moved) {
		++topology_version_; // (the columns' mouths are read by Simulation::find_columns)
	}
	return Refusal::None;
}

Refusal World::connect_mouth(CellId a, CellId b, EdgeId *made) {
	if (!known(a) || !known(b)) {
		return Refusal::UnknownCell;
	}
	if (a == b) {
		return Refusal::SameCell;
	}
	if (meta_[static_cast<size_t>(a.index)].reservoir || meta_[static_cast<size_t>(b.index)].reservoir) {
		return Refusal::BadValue;
	}
	Edge e{ a, b, PHASES_LIQUID, true, 0.0 };
	e.membrane = true;
	edges_.push_back(e);
	adjoin(edges_.size() - 1);
	++topology_version_;
	if (made != nullptr) {
		*made = EdgeId{ static_cast<int32_t>(edges_.size() - 1) };
	}
	return Refusal::None;
}

Refusal World::untie_mouth(CellId inner_top) {
	if (!known(inner_top)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(inner_top.index)];
	if (m.mouth.into < 0) {
		return Refusal::BadValue;
	}
	const std::vector<uint8_t> in = column_cells(edges_, cells_.size(), static_cast<size_t>(inner_top.index));
	for (Edge &e : edges_) {
		if (e.open && e.membrane && in[static_cast<size_t>(e.a.index)]) {
			e.open = false;
			e.conductance = 0.0;
		}
	}
	m.mouth = CellMeta::Mouth{};
	touch(static_cast<size_t>(inner_top.index));
	++topology_version_;
	return Refusal::None;
}

Refusal World::unsplit(CellId head) {
	if (!known(head) || !meta_[static_cast<size_t>(head.index)].layer) {
		return Refusal::UnknownCell;
	}
	// the column from the head down, along the open column edges (each a layer `a` under `b`)
	const size_t n = cells_.size();
	std::vector<uint8_t> in(n, 0);
	in[static_cast<size_t>(head.index)] = 1;
	for (bool grew = true; grew;) {
		grew = false;
		for (const Edge &e : edges_) {
			if (e.open && e.column && in[static_cast<size_t>(e.b.index)] && !in[static_cast<size_t>(e.a.index)]) {
				in[static_cast<size_t>(e.a.index)] = 1;
				grew = true;
			}
		}
	}
	for (size_t c = 0; c < n; ++c) {
		if (in[c] && std::any_of(cells_[c].amount.begin(), cells_[c].amount.end(), [](int64_t a) { return a != 0; })) {
			return Refusal::BadValue; // (nothing is stranded)
		}
	}
	for (Edge &e : edges_) {
		const bool a = in[static_cast<size_t>(e.a.index)] != 0, b = in[static_cast<size_t>(e.b.index)] != 0;
		if (e.open && ((e.side && (a || b)) || (e.column && a && !b))) {
			e.open = false;
			e.conductance = 0.0;
		}
	}
	for (size_t c = 0; c < n; ++c) {
		if (in[c]) {
			meta_[c].share = 0.0;
			meta_[c].side = 0;
			meta_[c].held = false;
			meta_[c].divider = CellMeta::Divider{};
			touch(c);
			recast(c); // (Stage 268)
		}
	}
	++topology_version_;
	return Refusal::None;
}

CellId World::add_cell(const std::string &name, const CellMeta &meta, Refusal *why) {
	const auto refuse = [&](Refusal r) {
		if (why != nullptr) {
			*why = r;
		}
		return CellId{};
	};
	if (stepping() && !(between_ && meta.reservoir)) {
		return refuse(Refusal::MidStep); // ((Stage 426) but an empty reservoir between steps: it changes no total)
	}
	if (meta.layer || meta.retired || meta.frozen || (meta.rigid && !(meta.volume > 0.0))) {
		return refuse(Refusal::BadValue); // (a layer grows under its column; a rigid cell has a volume)
	}
	const auto species = static_cast<size_t>(table_->species_count());
	names_.push_back(name);
	meta_.push_back(meta);
	meta_.back().room = open_.room; // (Stage 101: this world's room)
	recast(meta_.size() - 1); // (Stage 268)
	const CellState none{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	cells_.push_back(none);
	revision_.push_back(0);
	matter_revision_.push_back(0);
	touch(revision_.size() - 1);
	before_.cells.push_back(none); // (the step's trace starts with it, empty: no total changes)
	++topology_version_;
	if (why != nullptr) {
		*why = Refusal::None;
	}
	return CellId{ static_cast<int32_t>(cells_.size() - 1) };
}

Refusal World::supply(CellId cell, const CellState &state) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	const auto c = static_cast<size_t>(cell.index);
	const auto species = static_cast<size_t>(table_->species_count());
	if (meta_[c].reservoir || meta_[c].frozen || meta_[c].retired || state.amount.size() != species || (!state.particles.empty() && state.particles.size() != species)) {
		return Refusal::BadValue;
	}
	for (const int64_t a : cells_[c].amount) {
		if (a != 0) {
			return Refusal::BadValue; // (into an empty cell only: what is supplied is the whole of it)
		}
	}
	if (cells_[c].energy != 0) {
		return Refusal::BadValue;
	}
	int64_t charge = 0;
	for (size_t k = state.amount.first(); k < state.amount.size(); k = state.amount.after(k)) {
		if (state.amount[k] < 0) {
			return Refusal::NegativeAmount;
		}
		charge += static_cast<int64_t>(table_->species(SpeciesId{ static_cast<int32_t>(k) }).charge) * state.amount[k];
	}
	if (charge != 0) {
		return Refusal::BadValue; // (Stage 63) what comes in is neutral matter, as every cell is
	}
	CellState whole = state;
	if (whole.particles.empty()) {
		whole.particles.assign(species, 0);
	}
	if ((meta_[c].ideal & ideal_bit(Ideal::Sizes)) != 0) {
		whole.grades.clear(); // (Stage 509)
	}
	cells_[c] = whole;
	touch(c);
	before_.cells[c] = whole; // (between steps: the next step's trace starts with it)
	++topology_version_;
	return Refusal::None;
}

Refusal World::retire(CellId cell, CellState *left) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	const auto c = static_cast<size_t>(cell.index);
	if (meta_[c].reservoir || meta_[c].retired) {
		return Refusal::BadValue;
	}
	if (left != nullptr) {
		*left = cells_[c];
	}
	for (Edge &e : edges_) {
		if (e.open && (e.a == cell || e.b == cell)) {
			e.open = false;
		}
		if (e.a == cell || e.b == cell) {
			e.frozen = false; // (closed for good)
		}
	}
	const auto species = static_cast<size_t>(table_->species_count());
	const CellState none{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	cells_[c] = none;
	touch(c);
	before_.cells[c] = none;
	meta_[c].retired = true;
	meta_[c].frozen = true;
	refresh_sealed();
	++topology_version_;
	return Refusal::None;
}

Refusal World::freeze(CellId cell, bool on) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	const auto c = static_cast<size_t>(cell.index);
	if (meta_[c].reservoir || meta_[c].retired) {
		return Refusal::BadValue;
	}
	if (meta_[c].frozen == on) {
		return Refusal::None;
	}
	meta_[c].frozen = on;
	touch(c);
	for (Edge &e : edges_) {
		if (!(e.a == cell || e.b == cell)) {
			continue;
		}
		if (on && e.open) {
			e.open = false;
			e.frozen = true;
		} else if (!on && e.frozen) {
			const CellId other = e.a == cell ? e.b : e.a;
			if (!meta_[static_cast<size_t>(other.index)].frozen) {
				e.open = true;
				e.frozen = false;
			}
		}
	}
	refresh_sealed();
	++topology_version_;
	return Refusal::None;
}

Refusal World::connect_drain(CellId from, CellId to, EdgeId *made) {
	EdgeId edge;
	const Refusal refused = connect(from, to, PHASES_LIQUID, &edge);
	if (refused != Refusal::None) {
		return refused;
	}
	edges_[static_cast<size_t>(edge.index)].drain = true;
	if (stepping()) {
		edges_[static_cast<size_t>(edge.index)].rate = 0.0; // (Stage 1939) joined in a step under way it can be given no rate yet: shut, never "all there is"
	}
	relink(static_cast<size_t>(edge.index));
	if (made != nullptr) {
		*made = edge;
	}
	return Refusal::None;
}

Refusal World::set_drain(EdgeId edge, double rate, double carried, double solids_rate) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open || !edges_[static_cast<size_t>(edge.index)].drain) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	e.rate = rate;
	e.carried = carried > 0.0 ? (carried < 1.0 ? carried : 1.0) : 0.0;
	e.solids_rate = solids_rate > 0.0 ? solids_rate : 0.0;
	e.phases = e.carried > 0.0 || e.solids_rate > 0.0 ? static_cast<PhaseMask>(PHASES_LIQUID | phase_bit(Phase::Solid)) : PHASES_LIQUID;
	return Refusal::None;
}

Refusal World::set_drain_from(EdgeId edge, std::span<const int64_t> solids_from) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open || !edges_[static_cast<size_t>(edge.index)].drain) {
		return Refusal::UnknownEdge;
	}
	std::vector<int64_t> &from = edges_[static_cast<size_t>(edge.index)].solids_from;
	from.assign(solids_from.begin(), solids_from.end());
	while (!from.empty() && from.back() <= 0) {
		from.pop_back(); // (none of the last: as none given)
	}
	return Refusal::None;
}

Refusal World::set_drain_carried(EdgeId edge, std::span<const double> carried_of, std::span<const SizeShare> sizes) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open || !edges_[static_cast<size_t>(edge.index)].drain) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	e.carried_of.assign(carried_of.begin(), carried_of.end());
	e.carried_sizes.assign(sizes.begin(), sizes.end());
	if (!e.carried_of.empty()) {
		e.phases = static_cast<PhaseMask>(PHASES_LIQUID | phase_bit(Phase::Solid));
	}
	return Refusal::None;
}

Refusal World::disconnect(EdgeId edge) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (const int32_t tube = edges_[static_cast<size_t>(edge.index)].tube; tube >= 0) {
		// (Stage 95) a tube's end is parted from its vessel; its runs are its own
		Tube &t = tubes_[static_cast<size_t>(tube)];
		if (t.end_a != edge && t.end_b != edge) {
			return Refusal::BadValue;
		}
		(t.end_a == edge ? t.end_a : t.end_b) = EdgeId{};
	}
	edges_[static_cast<size_t>(edge.index)].open = false;
	const std::vector<CellMeta> was = meta_;
	refresh_sealed();
	if (!full_where_sealed(was)) {
		edges_[static_cast<size_t>(edge.index)].open = true;
		meta_ = was;
		touch_all();
		return Refusal::WouldSeal;
	}
	++topology_version_;
	return Refusal::None;
}

// (Stage 95, GAME_SPEC §6, Tubes)
namespace {

// what a tube's edge carries so that it is no gas path (its law is the tube's own)
Conduit tube_conduit(double bore) {
	Conduit c{};
	c.pieces[0] = Piece{ bore, bore };
	c.count = 1;
	return c;
}

} // namespace

int World::add_tube(const std::string &name, const Path &path, double bore, int cells, Refusal *why) {
	const auto refuse = [&](Refusal r) {
		if (why != nullptr) {
			*why = r;
		}
		return -1;
	};
	if (stepping()) {
		return refuse(Refusal::MidStep);
	}
	if (!path.good() || !(bore > 0.0) || bore - bore != 0.0 || cells < 2 || cells > 64) {
		return refuse(Refusal::BadValue);
	}
	for (const PathPiece &p : path.pieces()) {
		if (p.angle > 0.0 && !(p.radius >= bore)) {
			return refuse(Refusal::BadValue); // (a tube's turns have a radius its bore fits in)
		}
	}
	const auto index = static_cast<int32_t>(tubes_.size());
	const auto species = static_cast<size_t>(table_->species_count());
	const CellState none{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	Tube t;
	t.path = path;
	t.bore = bore;
	for (int i = 0; i < cells; ++i) {
		names_.push_back(name + "." + std::to_string(i));
		CellMeta m;
		m.rigid = true;
		m.tube = index;
		m.room = open_.room;
		meta_.push_back(m);
		recast(meta_.size() - 1); // (Stage 268)
		cells_.push_back(none);
		revision_.push_back(0);
		matter_revision_.push_back(0);
		touch(revision_.size() - 1);
		before_.cells.push_back(none); // (the step's trace starts with it, empty)
		t.cells.push_back(CellId{ static_cast<int32_t>(cells_.size() - 1) });
	}
	for (int i = 0; i + 1 < cells; ++i) {
		Edge e{ t.cells[static_cast<size_t>(i)], t.cells[static_cast<size_t>(i) + 1], PHASES_ALL, true, 0.0 };
		e.tube = index;
		e.conduit = tube_conduit(bore);
		edges_.push_back(e);
		adjoin(edges_.size() - 1);
		t.runs.push_back(EdgeId{ static_cast<int32_t>(edges_.size() - 1) });
	}
	const std::vector<CellId> row = t.cells;
	tubes_.push_back(std::move(t));
	++topology_version_;
	for (const CellId c : row) {
		weigh(c);
		wet(c);
	}
	refresh_sealed();
	if (why != nullptr) {
		*why = Refusal::None;
	}
	return index;
}

Refusal World::span_tube(int tube, std::span<const double> volumes) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size() || volumes.size() != tubes_[static_cast<size_t>(tube)].cells.size()) {
		return Refusal::BadValue;
	}
	const Tube &t = tubes_[static_cast<size_t>(tube)];
	double sum = 0.0;
	for (const double v : volumes) {
		if (!(v >= 0.0) || v - v != 0.0) {
			return Refusal::BadValue;
		}
		sum += v;
	}
	if (!(std::abs(sum - t.volume()) <= 1e-9 * t.volume())) {
		return Refusal::BadValue; // (its slugs fill it: V4)
	}
	for (size_t i = 0; i < volumes.size(); ++i) {
		const auto c = static_cast<size_t>(t.cells[i].index);
		if (meta_[c].volume != volumes[i]) {
			meta_[c].volume = volumes[i];
			touch(c);
		}
	}
	++topology_version_;
	return Refusal::None;
}

Refusal World::join_tube(int tube, bool end_b, CellId vessel, double port, EdgeId *made) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size()) {
		return Refusal::BadValue;
	}
	if (!known(vessel)) {
		return Refusal::UnknownCell;
	}
	Tube &t = tubes_[static_cast<size_t>(tube)];
	const CellMeta &v = meta_[static_cast<size_t>(vessel.index)];
	if ((end_b ? t.end_b : t.end_a).index >= 0 || v.reservoir || v.frozen || v.retired || v.layer || v.tube == tube || !(port >= 0.0)) {
		return Refusal::BadValue; // (an end joined once, to a vessel's own cell, at a height over its floor or its top)
	}
	Edge e{ end_b ? t.cells.back() : t.cells.front(), vessel, static_cast<PhaseMask>(PHASES_GAS | PHASES_LIQUID), true, 0.0 };
	e.tube = tube;
	e.conduit = tube_conduit(t.bore);
	e.port_a = 0.0;
	e.port_b = port;
	edges_.push_back(e);
	adjoin(edges_.size() - 1);
	const EdgeId id{ static_cast<int32_t>(edges_.size() - 1) };
	(end_b ? t.end_b : t.end_a) = id;
	++topology_version_;
	weigh(vessel);
	refresh_sealed(); // (no gas path: nothing is opened or sealed by it)
	if (made != nullptr) {
		*made = id;
	}
	return Refusal::None;
}

Refusal World::resize_slug(CellId cell, double volume) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(cell.index)];
	if (m.tube < 0 || !(volume >= 0.0) || volume - volume != 0.0) {
		return Refusal::BadValue;
	}
	if (m.volume != volume) {
		note_before(cell);
		m.volume = volume;
		touch(static_cast<size_t>(cell.index));
		// (its volume from here on is in the ledger, as a plunger's move is: Stage 89)
		LedgerEntry entry{ LedgerEntry::Kind::Resize, EdgeId{}, cell, CellId{}, {}, Energy{}, 0 };
		entry.volume = volume;
		book(std::move(entry));
	}
	return Refusal::None;
}

// (Stage 98, GAME_SPEC §13, Flexible tubing)
Refusal World::set_circuit(Circuit circuit) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	const auto good = [](double v) { return v > 0.0 && v - v == 0.0; };
	if (circuit.terminals < static_cast<int32_t>(circuit.electrodes.size())) {
		return Refusal::BadValue;
	}
	for (const Circuit::Electrode &e : circuit.electrodes) {
		if (!known(e.cell)) {
			return Refusal::UnknownCell;
		}
		if (meta_[static_cast<size_t>(e.cell.index)].reservoir) {
			return Refusal::Reservoir;
		}
		if (e.top.index >= 0 && !known(e.top)) {
			return Refusal::UnknownCell;
		}
		if (e.material < 0 || static_cast<size_t>(e.material) >= table_->electrodes().materials().size() || !good(e.radius) || !good(e.length) || !(e.foot >= 0.0) || e.side > 1) {
			return Refusal::BadValue;
		}
	}
	for (const Circuit::Element &x : circuit.elements) {
		if (x.a < 0 || x.b < 0 || x.a >= circuit.terminals || x.b >= circuit.terminals || x.a == x.b || !(x.ohms >= 0.0) || !(x.ohms - x.ohms == 0.0)) {
			return Refusal::BadValue;
		}
		if (x.kind == Circuit::Element::Kind::Diode && (!good(x.saturation) || !good(x.ideality))) {
			return Refusal::BadValue; // (Stage 140) its saturation current and its ideality above nought
		}
		if (x.kind == Circuit::Element::Kind::Supply) {
			// (Stage 139) its output's resistance and its current's limit above nought, its voltage at least nought; its
			// work from a reservoir
			if (!good(x.ohms) || !good(x.amps) || !(x.volts >= 0.0) || !(x.volts - x.volts == 0.0)) {
				return Refusal::BadValue;
			}
			if (!known(circuit.mains) || !meta_[static_cast<size_t>(circuit.mains.index)].reservoir) {
				return Refusal::Reservoir;
			}
		}
	}
	if (!circuit.electrodes.empty() && (!known(circuit.room) || !meta_[static_cast<size_t>(circuit.room.index)].reservoir)) {
		return Refusal::Reservoir;
	}
	circuit_ = std::move(circuit);
	return Refusal::None;
}

Refusal World::bend_tube(int tube, const Path &path) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size() || tubes_[static_cast<size_t>(tube)].off || !path.good()) {
		return Refusal::BadValue;
	}
	Tube &t = tubes_[static_cast<size_t>(tube)];
	if (!(std::abs(path.length() - t.path.length()) <= 1e-9 * t.path.length())) {
		return Refusal::BadValue; // (it does not stretch: its slugs fill it as they did)
	}
	for (const PathPiece &p : path.pieces()) {
		if (p.angle > 0.0 && !(p.radius >= t.bore)) {
			return Refusal::BadValue; // (a tube's turns have a radius its bore fits in)
		}
	}
	// (its spans are volumes: the same bore over the same length to a billionth; they fill it exactly as they did)
	const double scale = path.length() / t.path.length();
	t.path = path;
	for (const CellId cell : t.cells) {
		const auto c = static_cast<size_t>(cell.index);
		if (scale != 1.0 && meta_[c].volume > 0.0) {
			meta_[c].volume *= scale;
			touch(c);
		}
	}
	++topology_version_;
	return Refusal::None;
}

// (Stage 97, GAME_SPEC §13, Glass tubing)
Refusal World::part_tube(int tube, bool end_b) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size()) {
		return Refusal::BadValue;
	}
	const EdgeId end = end_b ? tubes_[static_cast<size_t>(tube)].end_b : tubes_[static_cast<size_t>(tube)].end_a;
	if (end.index < 0) {
		return Refusal::None;
	}
	Edge &e = edges_[static_cast<size_t>(end.index)];
	if (e.open) {
		return disconnect(end);
	}
	e.frozen = false; // (closed by its vessel's freezing: closed for good)
	(end_b ? tubes_[static_cast<size_t>(tube)].end_b : tubes_[static_cast<size_t>(tube)].end_a) = EdgeId{};
	++topology_version_;
	return Refusal::None;
}

Refusal World::retire_tube(int tube, std::vector<CellState> *left) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size() || tubes_[static_cast<size_t>(tube)].off) {
		return Refusal::BadValue;
	}
	for (const bool end_b : { false, true }) {
		if (const Refusal refused = part_tube(tube, end_b); refused != Refusal::None) {
			return refused;
		}
	}
	const std::vector<CellId> row = tubes_[static_cast<size_t>(tube)].cells;
	for (const CellId cell : row) {
		CellState held;
		if (const Refusal refused = retire(cell, &held); refused != Refusal::None) {
			return refused;
		}
		if (left != nullptr) {
			left->push_back(std::move(held));
		}
	}
	tubes_[static_cast<size_t>(tube)].off = true;
	++topology_version_;
	return Refusal::None;
}

Refusal World::set_tube_gel(int tube, bool gel) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	// (Stage 689: one taken off too: it keeps its gel, and a save of it is loaded as it was)
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size()) {
		return Refusal::BadValue;
	}
	tubes_[static_cast<size_t>(tube)].gel = gel;
	++topology_version_;
	return Refusal::None;
}

Refusal World::set_tube_sides(int tube, uint8_t side_a, uint8_t side_b) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (tube < 0 || static_cast<size_t>(tube) >= tubes_.size() || tubes_[static_cast<size_t>(tube)].off || side_a > 1 || side_b > 1) {
		return Refusal::BadValue;
	}
	Tube &t = tubes_[static_cast<size_t>(tube)];
	if (t.side_a != side_a || t.side_b != side_b) {
		t.side_a = side_a;
		t.side_b = side_b;
		++topology_version_;
	}
	return Refusal::None;
}

int World::adopt_tube(const Path &path, double bore, std::span<const CellId> cells, std::span<const EdgeId> runs, std::span<const double> spans, EdgeId end_a, EdgeId end_b, bool off, Refusal *why) {
	const auto refuse = [&](Refusal r) {
		if (why != nullptr) {
			*why = r;
		}
		return -1;
	};
	if (stepping()) {
		return refuse(Refusal::MidStep);
	}
	if (!path.good() || !(bore > 0.0) || bore - bore != 0.0 || cells.size() < 2 || cells.size() > 64 || runs.size() + 1 != cells.size() || spans.size() != cells.size()) {
		return refuse(Refusal::BadValue);
	}
	double sum = 0.0;
	for (const double v : spans) {
		if (!(v >= 0.0) || v - v != 0.0) {
			return refuse(Refusal::BadValue);
		}
		sum += v;
	}
	const double whole = 0.25 * 3.14159265358979323846 * bore * bore * path.length();
	if (!off && !(std::abs(sum - whole) <= 1e-9 * whole)) {
		return refuse(Refusal::BadValue); // (its slugs fill it: V4)
	}
	const auto edge_of = [&](EdgeId id) { return id.index >= 0 && static_cast<size_t>(id.index) < edges_.size() ? &edges_[static_cast<size_t>(id.index)] : nullptr; };
	for (size_t i = 0; i < cells.size(); ++i) {
		if (!known(cells[i])) {
			return refuse(Refusal::UnknownCell);
		}
		const CellMeta &m = meta_[static_cast<size_t>(cells[i].index)];
		if (!m.rigid || m.reservoir || m.layer || m.tube >= 0 || std::count(cells.begin(), cells.end(), cells[i]) != 1) {
			return refuse(Refusal::BadValue);
		}
		if (i + 1 < cells.size()) {
			const Edge *run = edge_of(runs[i]);
			if (run == nullptr || run->tube >= 0 || !(run->a == cells[i]) || !(run->b == cells[i + 1])) {
				return refuse(Refusal::UnknownEdge);
			}
		}
	}
	for (const bool b : { false, true }) {
		const EdgeId end = b ? end_b : end_a;
		const Edge *e = edge_of(end);
		if (end.index >= 0 && (e == nullptr || e->tube >= 0 || !(e->a == (b ? cells.back() : cells.front())) || (end_a == end_b))) {
			return refuse(Refusal::UnknownEdge);
		}
	}
	const auto index = static_cast<int32_t>(tubes_.size());
	Tube t;
	t.path = path;
	t.bore = bore;
	t.cells.assign(cells.begin(), cells.end());
	t.runs.assign(runs.begin(), runs.end());
	t.end_a = end_a;
	t.end_b = end_b;
	t.off = off;
	for (size_t i = 0; i < cells.size(); ++i) {
		meta_[static_cast<size_t>(cells[i].index)].tube = index;
		meta_[static_cast<size_t>(cells[i].index)].volume = spans[i];
		touch(static_cast<size_t>(cells[i].index));
		recast(static_cast<size_t>(cells[i].index)); // (Stage 268)
	}
	for (const EdgeId run : runs) {
		edges_[static_cast<size_t>(run.index)].tube = index;
		relink(static_cast<size_t>(run.index));
	}
	for (const EdgeId end : { end_a, end_b }) {
		if (end.index >= 0) {
			edges_[static_cast<size_t>(end.index)].tube = index;
			relink(static_cast<size_t>(end.index));
		}
	}
	tubes_.push_back(std::move(t));
	++topology_version_;
	if (!off) {
		for (const CellId cell : cells) {
			weigh(cell); // (gravity's edge to each, where the save has none)
			wet(cell); // (Stage 100: and the surface's)
		}
	}
	refresh_sealed();
	if (why != nullptr) {
		*why = Refusal::None;
	}
	return index;
}

Refusal World::set_conductance(EdgeId edge, double conductance) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!good_conductance(conductance)) {
		return Refusal::BadValue;
	}
	edges_[static_cast<size_t>(edge.index)].conductance = conductance;
	return Refusal::None;
}

Refusal World::set_pump(EdgeId edge, double sweep, double least, double efficiency, EdgeId work) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	const auto known = [&](EdgeId e) { return e.index >= 0 && static_cast<size_t>(e.index) < edges_.size() && edges_[static_cast<size_t>(e.index)].open; };
	if (!known(edge) || !known(work)) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	const Edge &w = edges_[static_cast<size_t>(work.index)];
	if (!(sweep >= 0.0 && sweep < 1.0) || !(least >= 0.0 && least < 1.0e5) || !(efficiency > 0.0 && efficiency <= 1.0) || e.column || e.tube >= 0 || e.conduit.count != 0 || e.exchange > 0.0 ||
			e.drain || e.side || !(meta_[static_cast<size_t>(w.a.index)].reservoir && meta_[static_cast<size_t>(w.a.index)].reservoir_temperature >= WORK_KELVIN) || w.b != e.b) {
		return Refusal::BadValue;
	}
	if (e.phases != PHASES_NONE) {
		return Refusal::BadValue; // (what crosses it is the pump's alone: an edge of no phase, which nothing else moves along)
	}
	const bool was = e.pumps;
	e.pumps = true;
	e.pump = sweep;
	e.pump_least = least;
	e.pump_efficiency = efficiency;
	e.pump_work = work.index;
	relink(static_cast<size_t>(edge.index));
	if (!was) {
		refresh_sealed(); // (no gas path now)
	}
	return Refusal::None;
}

Refusal World::set_power(EdgeId edge, double power) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!(power == power) || power > 1.0e12 || power < -1.0e12) {
		return Refusal::BadValue;
	}
	edges_[static_cast<size_t>(edge.index)].power = power;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_exchange(EdgeId edge, double exchange) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!(exchange >= 0.0) || exchange > 1.0e6) {
		return Refusal::BadValue;
	}
	edges_[static_cast<size_t>(edge.index)].exchange = exchange;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_exhaust(EdgeId edge, EdgeId along) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (along.index < 0) {
		e.exhaust = -1;
		return Refusal::None;
	}
	if (static_cast<size_t>(along.index) >= edges_.size() || !edges_[static_cast<size_t>(along.index)].open ||
			(edges_[static_cast<size_t>(along.index)].a != e.a && edges_[static_cast<size_t>(along.index)].b != e.a)) {
		return Refusal::UnknownEdge;
	}
	if (along.index == edge.index) {
		return Refusal::BadValue;
	}
	e.exhaust = along.index;
	return Refusal::None;
}

Refusal World::set_convection(EdgeId edge, double convection) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!(convection >= 0.0) || convection > 1.0e3) {
		return Refusal::BadValue;
	}
	edges_[static_cast<size_t>(edge.index)].convection = convection;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_damped(EdgeId edge, const std::array<int32_t, 4> &buoyant, double share) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!(share >= 0.0) || share > 1.0) {
		return Refusal::BadValue;
	}
	for (const int32_t d : buoyant) {
		if (d < -1 || (d >= 0 && (table_ == nullptr || d >= table_->species_count()))) {
			return Refusal::BadValue;
		}
	}
	edges_[static_cast<size_t>(edge.index)].buoyant = buoyant;
	edges_[static_cast<size_t>(edge.index)].damped_share = share;
	return Refusal::None;
}

Refusal World::set_face_knots(EdgeId edge, FaceKnots knots) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	const auto at = static_cast<size_t>(edge.index);
	if (face_knots_.size() <= at) {
		if (knots.knots.empty()) {
			return Refusal::None;
		}
		face_knots_.resize(edges_.size());
	}
	for (const FaceKnot &k : knots.knots) {
		if (!(k.share >= 0.0) || !(k.kelvin > 0.0)) {
			return Refusal::BadValue;
		}
	}
	face_knots_[at] = std::move(knots);
	return Refusal::None;
}

Refusal World::set_deposit(EdgeId edge, double deposit) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!(deposit >= 0.0) || deposit > 1.0e3 || (deposit > 0.0 && (e.phases != PHASES_NONE || e.column || e.side || e.tube >= 0 || e.conduit.count != 0 || e.pumps || e.feeds || e.soot > 0.0))) {
		return Refusal::BadValue;
	}
	e.deposit = deposit;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_soot(EdgeId edge, double mol_s) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!(mol_s >= 0.0 && mol_s <= 1.0) || (mol_s > 0.0 && (e.phases != PHASES_NONE || e.column || e.side || e.tube >= 0 || e.conduit.count != 0 || e.pumps || e.feeds || e.deposit > 0.0 ||
			meta_[static_cast<size_t>(e.a.index)].reservoir || meta_[static_cast<size_t>(e.b.index)].reservoir))) {
		return Refusal::BadValue;
	}
	e.soot = mol_s;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_glass(EdgeId edge, bool glass) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (glass && (e.phases != PHASES_NONE || e.column || e.side || e.tube >= 0 || e.conduit.count != 0 || e.pumps || e.feeds || e.drain || e.deposit > 0.0 ||
			e.soot > 0.0 || e.burnt > 0.0 || meta_[static_cast<size_t>(e.a.index)].reservoir || meta_[static_cast<size_t>(e.b.index)].reservoir)) {
		return Refusal::BadValue;
	}
	e.glass = glass;
	return Refusal::None;
}

Refusal World::set_burnt(EdgeId edge, double per_s) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!(per_s >= 0.0 && per_s <= 1.0e6) || (per_s > 0.0 && (e.phases != PHASES_NONE || e.column || e.side || e.tube >= 0 || e.conduit.count != 0 || e.pumps || e.feeds || e.soot > 0.0 ||
			meta_[static_cast<size_t>(e.a.index)].reservoir))) {
		return Refusal::BadValue;
	}
	e.burnt = per_s;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_feed(EdgeId edge, double mol_s, EdgeId air) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	const auto known = [&](EdgeId e) { return e.index >= 0 && static_cast<size_t>(e.index) < edges_.size() && edges_[static_cast<size_t>(e.index)].open; };
	if (!known(edge) || !known(air)) {
		return Refusal::UnknownEdge;
	}
	Edge &e = edges_[static_cast<size_t>(edge.index)];
	const Edge &to = edges_[static_cast<size_t>(air.index)];
	const CellId other = to.a == e.b ? to.b : to.a;
	if (!(mol_s >= 0.0 && mol_s <= 1.0) || e.phases != PHASES_NONE || e.column || e.side || e.tube >= 0 || e.conduit.count != 0 || e.pumps || e.deposit > 0.0 || e.soot > 0.0 || air == edge || !(to.a == e.b || to.b == e.b) ||
			other == e.a || (to.phases & PHASES_GAS) == 0 || meta_[static_cast<size_t>(e.a.index)].reservoir || meta_[static_cast<size_t>(e.b.index)].reservoir ||
			meta_[static_cast<size_t>(other.index)].reservoir) {
		return Refusal::BadValue;
	}
	e.feeds = true;
	e.feed = mol_s;
	e.feed_air = air.index;
	relink(static_cast<size_t>(edge.index));
	return Refusal::None;
}

Refusal World::set_conduit(EdgeId edge, const Conduit &conduit, uint8_t foot) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	if (!good(conduit)) {
		return Refusal::BadValue;
	}
	const auto at = static_cast<size_t>(edge.index);
	const Conduit conduit_was = edges_[at].conduit;
	const double a_was = edges_[at].port_a, b_was = edges_[at].port_b;
	edges_[at].conduit = conduit;
	edges_[at].port_a = (foot & 1u) != 0 ? 0.0 : PORT_TOP;
	edges_[at].port_b = (foot & 2u) != 0 ? 0.0 : PORT_TOP;
	relink(at);
	if ((conduit_was.count == 0) != (conduit.count == 0)) { // what is a gas path changed: the seals anew
		const std::vector<CellMeta> was = meta_;
		refresh_sealed();
		if (!full_where_sealed(was)) {
			edges_[at].conduit = conduit_was;
			edges_[at].port_a = a_was;
			edges_[at].port_b = b_was;
			relink(at);
			meta_ = was;
			touch_all();
			return Refusal::WouldSeal;
		}
		++topology_version_;
	}
	if (conduit.count > 0) { // (Stage 94) what crosses it may fall or be lifted: gravity's edges to its two ends
		const CellId a = edges_[at].a, b = edges_[at].b;
		weigh(a);
		weigh(b);
	}
	return Refusal::None;
}

Refusal World::set_ports(EdgeId edge, double a, double b) {
	if (stepping()) {
		return Refusal::MidStep;
	}
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size() || !edges_[static_cast<size_t>(edge.index)].open) {
		return Refusal::UnknownEdge;
	}
	const auto good_port = [](double h) { return h >= 0.0; }; // (a height, or PORT_TOP; not NaN)
	if (!good_port(a) || !good_port(b)) {
		return Refusal::BadValue;
	}
	edges_[static_cast<size_t>(edge.index)].port_a = a;
	edges_[static_cast<size_t>(edge.index)].port_b = b;
	return Refusal::None;
}

Refusal World::set_height(CellId cell, double metres) {
	if (!known(cell)) {
		return Refusal::UnknownCell;
	}
	if (!(metres - metres == 0.0)) {
		return Refusal::BadValue;
	}
	meta_[static_cast<size_t>(cell.index)].height = metres; // (nothing is derived from it: no revision)
	return Refusal::None;
}

CellId World::gravity_cell() const {
	for (const int32_t own : cells_of(CellRole::Own)) { // (GAME_SPEC §4.9, Stage 268)
		const auto c = static_cast<size_t>(own);
		if (meta_[c].reservoir && meta_[c].gravity) {
			return CellId{ static_cast<int32_t>(c) };
		}
	}
	return CellId{};
}

EdgeId World::gravity_edge(CellId cell) const {
	const CellId gravity = gravity_cell();
	if (gravity.index < 0) {
		return EdgeId{};
	}
	for (const int32_t i : edges_of(cell)) { // (Stage 267: the cell's own, in order)
		const Edge &e = edges_[static_cast<size_t>(i)];
		if (e.open && ((e.a == gravity && e.b == cell) || (e.b == gravity && e.a == cell))) {
			return EdgeId{ i };
		}
	}
	return EdgeId{};
}

void World::weigh(CellId cell) {
	if (!known(cell) || meta_[static_cast<size_t>(cell.index)].reservoir) {
		return;
	}
	CellId gravity = gravity_cell();
	if (gravity.index < 0) {
		CellMeta meta;
		meta.reservoir = true;
		meta.reservoir_temperature = WORK_KELVIN;
		meta.gravity = true;
		gravity = add_cell("gravity", meta);
		if (gravity.index < 0) {
			return;
		}
	}
	if (gravity_edge(cell).index < 0) {
		connect(gravity, cell, PHASES_NONE);
	}
}

CellId World::stirs_cell() const {
	for (const int32_t own : cells_of(CellRole::Own)) {
		const auto c = static_cast<size_t>(own);
		if (meta_[c].reservoir && meta_[c].stirs) {
			return CellId{ static_cast<int32_t>(c) };
		}
	}
	return CellId{};
}

EdgeId World::stirs_edge() const {
	const CellId stirs = stirs_cell(), gravity = gravity_cell();
	if (stirs.index < 0 || gravity.index < 0) {
		return EdgeId{};
	}
	for (const int32_t i : edges_of(stirs)) {
		const Edge &e = edges_[static_cast<size_t>(i)];
		if (e.open && ((e.a == gravity && e.b == stirs) || (e.b == gravity && e.a == stirs))) {
			return EdgeId{ i };
		}
	}
	return EdgeId{};
}

void World::weigh_columns() {
	if (weighed_version_ == topology_version_) {
		return;
	}
	// (between steps, a command's transfers perhaps already in the step's ledger, as `add_layer_under`: an empty
	// reservoir and an edge change no total, and the step's trace starts with them)
	between_ = true;
	bool columns = false;
	for (size_t c = 0; c < meta_.size(); ++c) {
		const CellMeta &m = meta_[c];
		if (!m.reservoir && !m.frozen && !m.retired && (m.layer || m.column_volume > 0.0)) {
			weigh(CellId{ static_cast<int32_t>(c) });
			columns = true;
		}
	}
	// (Stage 316) and the stirrers' work's reservoir, its edge to gravity's: what a stirrer raises a column by
	const CellId gravity = gravity_cell();
	if (columns && gravity.index >= 0) {
		CellId stirs = stirs_cell();
		if (stirs.index < 0) {
			CellMeta meta;
			meta.reservoir = true;
			meta.reservoir_temperature = WORK_KELVIN;
			meta.stirs = true;
			stirs = add_cell("stirring", meta);
		}
		if (stirs.index >= 0 && stirs_edge().index < 0) {
			connect(stirs, gravity, PHASES_NONE);
		}
	}
	between_ = false;
	weighed_version_ = topology_version_;
}

CellId World::surface_cell() const {
	for (const int32_t own : cells_of(CellRole::Own)) { // (Stage 268)
		const auto c = static_cast<size_t>(own);
		if (meta_[c].reservoir && meta_[c].surface) {
			return CellId{ static_cast<int32_t>(c) };
		}
	}
	return CellId{};
}

EdgeId World::surface_edge(CellId cell) const {
	const CellId surface = surface_cell();
	if (surface.index < 0) {
		return EdgeId{};
	}
	for (const int32_t i : edges_of(cell)) { // (Stage 267: the cell's own, in order)
		const Edge &e = edges_[static_cast<size_t>(i)];
		if (e.open && ((e.a == surface && e.b == cell) || (e.b == surface && e.a == cell))) {
			return EdgeId{ i };
		}
	}
	return EdgeId{};
}

void World::wet(CellId cell) {
	if (!known(cell) || meta_[static_cast<size_t>(cell.index)].reservoir) {
		return;
	}
	CellId surface = surface_cell();
	if (surface.index < 0) {
		CellMeta meta;
		meta.reservoir = true;
		meta.reservoir_temperature = WORK_KELVIN;
		meta.surface = true;
		surface = add_cell("surface", meta);
		if (surface.index < 0) {
			return;
		}
	}
	if (surface_edge(cell).index < 0) {
		connect(surface, cell, PHASES_NONE);
	}
}

// (Stage 94: a column's heights, from strata.cpp, for the closure's heads too)
double column_height(const CellMeta &m, double volume) {
	const std::vector<double> &v = m.column_shape;
	if (v.size() < 2 || !(m.column_rise > 0.0)) {
		return m.column_area > 0.0 ? volume / m.column_area : 0.0;
	}
	if (!(volume > v.front())) {
		return 0.0;
	}
	const size_t k = std::min<size_t>(static_cast<size_t>(std::upper_bound(v.begin(), v.end(), volume) - v.begin()), v.size() - 1) - 1;
	const double span = v[k + 1] - v[k];
	return (static_cast<double>(k) + (span > 0.0 ? (volume - v[k]) / span : 0.0)) * m.column_rise;
}

double field_at(const CellMeta &top, double depth) {
	return top.field_gradient != 0.0 ? top.field + top.field_gradient * depth : top.field;
}

double column_area(const CellMeta &m, double height) {
	const std::vector<double> &v = m.column_shape;
	if (v.size() < 2 || !(m.column_rise > 0.0)) {
		return m.column_area;
	}
	const auto k = static_cast<size_t>(std::clamp(height / m.column_rise, 0.0, static_cast<double>(v.size() - 2)));
	const double a = (v[k + 1] - v[k]) / m.column_rise;
	return a > 0.0 ? a : m.column_area;
}

void World::mark_conducted() {
	if (!ledger_.empty()) {
		ledger_.back().conducted = true;
	}
}

void World::mark_crossing() {
	if (!ledger_.empty() && ledger_.back().kind == LedgerEntry::Kind::Transfer) {
		ledger_.back().crossing = true;
	}
}

// a cell newly sealed is sealed at the room's pressure: full, as every open cell is at a step's end (a starved one is
// not). false where one is not.
bool World::full_where_sealed(const std::vector<CellMeta> &was) const {
	for (size_t c = 0; c < meta_.size() && thermal_; ++c) {
		if (!meta_[c].sealed || was[c].sealed) {
			continue;
		}
		bool defined = false;
		const double excess = gas_excess(*table_, was[c], cells_[c], defined);
		double kelvin = 0.0;
		temperature(CellId{ static_cast<int32_t>(c) }, kelvin);
		const double tolerance = static_cast<double>(table_->species_count() + 1) * MOL_PER_QUANTUM * GAS_CONSTANT * kelvin / open_.room + 1e-9 * meta_[c].volume;
		if (defined && (excess > tolerance || excess < -tolerance)) {
			return false;
		}
	}
	return true;
}

void World::refresh_sealed() {
	const std::vector<CellMeta> was = meta_;
	for (CellMeta &m : meta_) {
		m.sealed = false;
	}
	for (const CellId c : sealed_cells(meta_, edges_)) {
		meta_[static_cast<size_t>(c.index)].sealed = true;
	}
	// (Stage 88) a sealed vessel's layers stand at its pressure: marked with its seal; one no longer so is at the room's
	// again, its energy read as an open cell's (as a sealed cell's is when it is opened)
	std::vector<uint8_t> pressed(meta_.size(), 0);
	for (const CellId c : pressed_cells(meta_, edges_)) {
		pressed[static_cast<size_t>(c.index)] = 1;
	}
	for (size_t c = 0; c < meta_.size(); ++c) {
		if (meta_[c].layer) {
			meta_[c].pressed = pressed[c] != 0;
			if (!meta_[c].pressed) {
				meta_[c].over = 0.0;
				meta_[c].volume = 0.0;
				meta_[c].cushion = 0.0;
			}
		}
	}
	for (size_t c = 0; c < meta_.size() && c < revision_.size(); ++c) {
		if (meta_[c].sealed != was[c].sealed || meta_[c].pressed != was[c].pressed || meta_[c].over != was[c].over || meta_[c].volume != was[c].volume || meta_[c].cushion != was[c].cushion) {
			touch(c);
		}
	}
}

void World::note_before(CellId cell) {
	if (std::none_of(moved_volumes_.begin(), moved_volumes_.end(), [&](const auto &x) { return x.first == cell.index; })) {
		moved_volumes_.emplace_back(cell.index, meta_[static_cast<size_t>(cell.index)].volume);
		moved_overs_.emplace_back(cell.index, std::make_pair(meta_[static_cast<size_t>(cell.index)].over, meta_[static_cast<size_t>(cell.index)].cushion));
	}
}

Refusal World::press_layer(CellId layer, double over, double volume, double cushion) {
	if (!known(layer)) {
		return Refusal::UnknownCell;
	}
	CellMeta &m = meta_[static_cast<size_t>(layer.index)];
	if (!m.layer || !m.pressed || !(volume >= 0.0) || !(volume - volume == 0.0) || !(open_.room + over > 0.0) || !(over - over == 0.0) || !(cushion >= 0.0) || !(cushion - cushion == 0.0)) {
		return Refusal::BadValue;
	}
	if (m.over != over || m.volume != volume || m.cushion != cushion) {
		note_before(layer); // (cleared as a step begins: what is noted between steps is not a step's)
		m.over = over;
		m.volume = volume;
		m.cushion = cushion;
		touch(static_cast<size_t>(layer.index));
		LedgerEntry entry{ LedgerEntry::Kind::Resize, EdgeId{}, layer, CellId{}, {}, Energy{}, 0 };
		entry.volume = volume;
		entry.over = over;
		entry.cushion = cushion;
		book(std::move(entry));
	}
	return Refusal::None;
}

Refusal World::work(EdgeId edge, CellId from, Energy energy) {
	if (edge.index < 0 || static_cast<size_t>(edge.index) >= edges_.size()) {
		return Refusal::UnknownEdge;
	}
	const Edge &e = edges_[static_cast<size_t>(edge.index)];
	if (!known(e.a) || !known(e.b)) {
		return Refusal::BadValue;
	}
	const CellMeta &a = meta_[static_cast<size_t>(e.a.index)], &b = meta_[static_cast<size_t>(e.b.index)];
	// (a layer `a` under `b`, a layer or the top, of a sealed vessel; or, Stage 95, a run between two cells of a tube)
	const bool run = e.tube >= 0 && a.tube == e.tube && b.tube == e.tube;
	if (!run && (!e.column || !a.pressed || !(b.pressed || b.sealed))) {
		return Refusal::BadValue;
	}
	const size_t before = ledger_.size();
	const Refusal refused = transfer(edge, from, {}, energy);
	if (refused == Refusal::None && ledger_.size() == before + 1) {
		ledger_.back().work = true;
	}
	return refused;
}

// (Stage 75) one counter for every world of the process: a revision names one write, wherever it was made
namespace {
std::atomic<uint64_t> next_revision{ 1 };
}

void World::touch(size_t cell) {
	if (cell < revision_.size()) {
		revision_[cell] = next_revision.fetch_add(1, std::memory_order_relaxed);
		matter_revision_[cell] = revision_[cell];
	}
}

void World::touch_energy(size_t cell) {
	if (cell < revision_.size()) {
		revision_[cell] = next_revision.fetch_add(1, std::memory_order_relaxed);
	}
}

bool World::set_species(const SpeciesTable &table) {
	if (table_ != nullptr && table.species_count() != table_->species_count()) {
		return false;
	}
	table_ = &table;
	touch_all();
	return true;
}

void World::touch_all() {
	for (size_t c = 0; c < revision_.size(); ++c) {
		touch(c);
	}
}

void World::resume_step() {
	resumed_ = true;
}

void World::skip_step() {
	resumed_ = false;
	moved_volumes_.clear();
	moved_overs_.clear();
	ledger_.clear();
	++step_;
}

void World::rebase() {
	moved_volumes_.clear();
	moved_overs_.clear();
	before_.cells = cells_;
}

StepTrace World::close_step() {
	StepTrace trace;
	close_step(trace);
	return trace;
}

void World::close_step(StepTrace &trace) {
	resumed_ = false;
	trace.step = step_;
	// the step's start into the trace, and the trace's old start back as the buffer the next start is copied into
	std::swap(trace.before, before_);
	trace.after.cells = cells_; // copy-assigned: the old buffers kept
	std::swap(trace.ledger, ledger_);
	trace.edges = edges_;
	trace.meta = meta_;
	trace.volume_before.clear();
	if (!moved_volumes_.empty()) {
		trace.volume_before.resize(meta_.size());
		for (size_t c = 0; c < meta_.size(); ++c) {
			trace.volume_before[c] = meta_[c].volume;
		}
		for (const auto &[c, v] : moved_volumes_) {
			trace.volume_before[static_cast<size_t>(c)] = v;
		}
		moved_volumes_.clear();
	}
	trace.over_before.clear();
	trace.cushion_before.clear();
	if (!moved_overs_.empty()) {
		trace.over_before.resize(meta_.size());
		trace.cushion_before.resize(meta_.size());
		for (size_t c = 0; c < meta_.size(); ++c) {
			trace.over_before[c] = meta_[c].over;
			trace.cushion_before[c] = meta_[c].cushion;
		}
		for (const auto &[c, v] : moved_overs_) {
			trace.over_before[static_cast<size_t>(c)] = v.first;
			trace.cushion_before[static_cast<size_t>(c)] = v.second;
		}
		moved_overs_.clear();
	}
	trace.thermal = thermal_;
	trace.tubes = tubes_;
	trace.starved.clear();
	trace.exchanged.clear();
	ledger_.clear();
	before_.cells = cells_;
	++step_;
}

} // namespace chem
