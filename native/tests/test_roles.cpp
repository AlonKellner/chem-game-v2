// Cell roles (GAME_SPEC §4.9, Stage 268): what each cell is to the step's processes, from its own fields; each role's
// cells in index order, kept by every call that makes a cell or changes what it is.
#include "chem/builtin_ids.hpp"
#include "chem/path.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double CM = 1e-2, MM = 1e-3;

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

std::vector<int32_t> listed(const World &w, CellRole r) {
	const std::span<const int32_t> s = w.cells_of(r);
	return { s.begin(), s.end() };
}

// every cell of a role, by a scan: what the lists must be
std::vector<int32_t> scanned(const World &w, CellRole r) {
	std::vector<int32_t> out;
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		if ((cell_roles(w.meta(CellId{ c })) & role_bit(r)) != 0) {
			out.push_back(c);
		}
	}
	return out;
}

void same_as_a_scan(const World &w) {
	CHECK(w.roles_kept());
	for (size_t r = 0; r < CELL_ROLES; ++r) {
		CHECK_MESSAGE(listed(w, static_cast<CellRole>(r)) == scanned(w, static_cast<CellRole>(r)), ROLE_NAMES[r]);
	}
}

} // namespace

TEST_CASE("roles: each role's cells, kept in index order as cells are made and changed (Stage 268)") {
	World::Builder b(builtin_species());
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId room = b.add_reservoir("room", 293.15);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(0.04)).set_temperature(air, 293.15);
	const CellId flask = b.add_rigid_cell("flask", 2e-4);
	b.set_amount(flask, builtin::water, mol(5.0)).set_amount(flask, builtin::nitrogen, mol(0.004)).set_temperature(flask, 293.15);
	b.set_column(flask, 2e-3);
	const EdgeId work = b.add_edge(mains, flask, PHASES_NONE, 0.0);
	b.add_edge(flask, air, PHASES_GAS, 0.0);
	std::string text;
	std::optional<World> built = b.build(&text);
	REQUIRE_MESSAGE(built.has_value(), text);
	World w = std::move(*built);
	CHECK(listed(w, CellRole::Reservoir) == std::vector<int32_t>{ mains.index, room.index });
	CHECK(listed(w, CellRole::Matter) == std::vector<int32_t>{ air.index, flask.index });
	CHECK(listed(w, CellRole::Elastic) == std::vector<int32_t>{ air.index });
	CHECK(listed(w, CellRole::Rigid) == std::vector<int32_t>{ flask.index });
	CHECK(listed(w, CellRole::Column) == std::vector<int32_t>{ flask.index });
	CHECK(listed(w, CellRole::Layer).empty());
	CHECK(w.listed_roles(room) == role_bit(CellRole::Reservoir));
	CHECK(w.listed_roles(CellId{ 99 }) == 0);
	same_as_a_scan(w);

	// a layer, made under the column's top; split into two sides, then one again
	Refusal why = Refusal::None;
	const CellId layer = w.add_layer_under(flask, &why);
	REQUIRE(why == Refusal::None);
	CHECK(listed(w, CellRole::Layer) == std::vector<int32_t>{ layer.index });
	CHECK((w.listed_roles(layer) & role_bit(CellRole::Elastic)) == 0); // (a layer is no root of the air)
	REQUIRE(w.set_side(layer, 0.5, 0) == Refusal::None);
	CHECK(listed(w, CellRole::Split) == std::vector<int32_t>{ layer.index });
	REQUIRE(w.set_side(layer, 0.0, 0) == Refusal::None);
	CHECK(listed(w, CellRole::Split).empty());
	same_as_a_scan(w);

	// a plunger, set and taken off
	Piston p;
	p.area = 1e-3;
	p.drag = 50.0;
	p.least = 1e-4;
	p.most = 4e-4;
	p.target = 2e-4;
	p.work = work;
	REQUIRE(w.set_piston(flask, p) == Refusal::None);
	CHECK(listed(w, CellRole::Piston) == std::vector<int32_t>{ flask.index });
	same_as_a_scan(w);
	REQUIRE(w.set_piston(flask, Piston{}) == Refusal::None);
	CHECK(listed(w, CellRole::Piston).empty());

	// a tube: its cells rigid and a tube's; gravity's and the surface's reservoirs made with it, the world's own
	const Point3 pts[3] = { { 0, 0, 0 }, { 0, 0, 0.2 }, { 0.2, 0, 0.2 } };
	const int tube = w.add_tube("tube", bent_path(pts, 2 * CM), 4 * MM, 4, &why);
	REQUIRE(tube == 0);
	CHECK(listed(w, CellRole::Tube).size() == 4);
	CHECK(listed(w, CellRole::Own).size() == 2);
	CHECK(w.gravity_cell().index >= 0);
	CHECK(w.surface_cell().index >= 0);
	CHECK(w.gravity_cell() != w.surface_cell());
	same_as_a_scan(w);

	// a copy keeps them
	const World copy = w;
	same_as_a_scan(copy);
}

TEST_CASE("roles: a step walks its roles' cells as it walked every cell: the same world steps alike (Stage 268)") {
	// what the lists hold is a scan's (above, and the masked sweep asks roles_kept after every step); here, a world of
	// every role steps and keeps them
	World::Builder b(builtin_species());
	b.add_reservoir("room", 293.15);
	const CellId balloon = b.add_cell("balloon");
	b.set_amount(balloon, builtin::nitrogen, mol(0.04)).set_temperature(balloon, 293.15);
	const CellId flask = b.add_rigid_cell("flask", 2e-4);
	b.set_amount(flask, builtin::water, mol(5.0)).set_amount(flask, builtin::nitrogen, mol(0.004)).set_temperature(flask, 350.0);
	b.add_edge(flask, balloon, PHASES_GAS, 0.0);
	b.add_edge(flask, CellId{ 0 }, PHASES_NONE, 0.2);
	std::string text;
	std::optional<World> built = b.build(&text);
	REQUIRE_MESSAGE(built.has_value(), text);
	Simulation sim(std::move(*built));
	StepTrace trace;
	for (int i = 0; i < 20; ++i) {
		sim.step(trace);
		REQUIRE(sim.world().roles_kept());
	}
	same_as_a_scan(sim.world());
}
