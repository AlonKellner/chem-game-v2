// A vapour deposits on a cold wall (GAME_SPEC §11 "Deposits", Stage 425): a wall's face to a gas (Edge::deposit, h_m A)
// takes the gas's vapour down its fraction's difference from its saturation at the wall's temperature, as its solid,
// and gives a deposit back where the gas is under it (Simulation::deposit_on_walls).
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <utility>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

double temperature(const World &world, CellId cell) {
	double kelvin = 0.0;
	REQUIRE(world.temperature(cell, kelvin));
	return kelvin;
}

std::vector<Reaction> shipped() {
	return std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end());
}

const Reaction &sublimation() {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == "iodine_sublimation") {
			return r;
		}
	}
	FAIL("no iodine_sublimation");
	return builtin_reactions().front();
}

// the vapour pressure over the crystals the table implies, Pa (test_iodine.cpp's)
double table_sublimation(double t) {
	const SpeciesDef &crystal = builtin_species().species(builtin::iodine), &vapour = builtin_species().species(builtin::iodine_vapour);
	const double dh = (vapour.hf - crystal.hf) + (vapour.cp - crystal.cp) * (t - T0);
	const double ds = (vapour.s0 - crystal.s0) + (vapour.cp - crystal.cp) * std::log(t / T0);
	return P_STANDARD * std::exp(-(dh - t * ds) / (GAS_CONSTANT * t));
}

double gas_mol(const World &world, CellId cell) {
	double gas = 0.0;
	for (int s = 0; s < world.species().species_count(); ++s) {
		if (world.species().species(SpeciesId{ s }).phase == Phase::Gas) {
			gas += world.amount(cell, SpeciesId{ s }).mol();
		}
	}
	return gas;
}

double iodine_fraction(const World &world, CellId cell) {
	const double gas = gas_mol(world, cell);
	return gas > 0.0 ? world.amount(cell, builtin::iodine_vapour).mol() / gas : 0.0;
}

struct Wall {
	double kelvin = 298.15;
	double deposit = 0.0; // mol of crystals on it
	double glass = 1.0; // mol
};

// a cell of air (with iodine's vapour at a fraction) at a temperature, and walls of glass each with a face to it of
// h_m A = `face` m^3/s
struct Bench {
	Simulation sim;
	CellId gas;
	std::vector<CellId> walls;
	std::vector<EdgeId> faces;
};

Bench bench(double air_mol, double fraction, double kelvin, const std::vector<Wall> &walls, double face, double step = 0.25, double heat = 0.0) {
	World::Builder b(builtin_species());
	const CellId gas = b.add_cell("gas");
	b.set_amount(gas, builtin::nitrogen, mol(0.79 * air_mol)).set_amount(gas, builtin::oxygen, mol(0.21 * air_mol));
	if (fraction > 0.0) {
		b.set_amount(gas, builtin::iodine_vapour, mol(fraction / (1.0 - fraction) * air_mol));
	}
	b.set_temperature(gas, kelvin);
	std::vector<CellId> cells;
	std::vector<EdgeId> faces;
	for (size_t i = 0; i < walls.size(); ++i) {
		const CellId w = b.add_cell("wall" + std::to_string(i));
		b.set_amount(w, builtin::glass, mol(walls[i].glass));
		if (walls[i].deposit > 0.0) {
			b.set_amount(w, builtin::iodine, mol(walls[i].deposit)).set_particles(w, builtin::iodine, 1);
		}
		b.set_temperature(w, walls[i].kelvin);
		cells.push_back(w);
		faces.push_back(b.add_edge(w, gas, PHASES_NONE, heat));
	}
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	for (size_t at = 0; at < faces.size(); ++at) {
		// (`face` iodine's own at its film's: the edge's is a vapour of DEPOSIT_DIFFUSION's, Stage 441)
		REQUIRE(world->set_deposit(faces[at], face / deposit_share(builtin_species(), builtin::iodine_vapour, 0.5 * (kelvin + walls[at].kelvin))) == Refusal::None);
	}
	Bench out{ Simulation(std::move(*world), shipped()), gas, cells, faces };
	out.sim.set_checking(true);
	out.sim.set_step_seconds(step);
	return out;
}

// what a face passes over a step, mol: h_m A c (x - x_w), c at the face's mean temperature
double law(double face, double gas_k, double wall_k, double x) {
	const double c = P_ATMOSPHERE / (GAS_CONSTANT * 0.5 * (gas_k + wall_k));
	return face * c * (x - table_sublimation(wall_k) / P_ATMOSPHERE);
}

} // namespace

TEST_CASE("deposits: a sublimation's saturation fraction is the table's vapour pressure over the pressure, and every condensed species' own vapour deposits on walls (Stage 425; Stage 441)") {
	const Reaction &r = sublimation();
	CHECK(r.kinetics().walls);
	for (const double t : { 263.15, 298.15, 333.15, 373.15 }) {
		CAPTURE(t);
		CHECK(saturation_fraction(builtin_species(), r.terms(), t, P_ATMOSPHERE) == doctest::Approx(table_sublimation(t) / P_ATMOSPHERE).scale(0.0).epsilon(1e-9));
		CHECK(saturation_fraction(builtin_species(), r.terms(), t, 2.0 * P_ATMOSPHERE) == doctest::Approx(table_sublimation(t) / (2.0 * P_ATMOSPHERE)).scale(0.0).epsilon(1e-9));
	}
	// (Stage 441: every vapour, by its phase) iodine's, and water's to steam as a liquid and as ice: every condensed
	// species to its own gas, and nothing else
	int walls = 0;
	bool ice = false;
	for (const Reaction &each : builtin_reactions()) {
		walls += each.kinetics().walls ? 1 : 0;
		ice = ice || (each.id() == "ice_sublimation" && each.kinetics().walls);
	}
	MESSAGE(walls << " walls pairs");
	CHECK(walls >= 3);
	CHECK(ice);
}

TEST_CASE("deposits: a wall's face is set between steps, on an edge of no phase alone (Stage 425)") {
	Bench b = bench(0.04, 0.0, 298.15, { Wall{} }, 0.0);
	World &w = b.sim.world();
	CHECK(w.set_deposit(b.faces[0], -1.0) == Refusal::BadValue);
	CHECK(w.set_deposit(b.faces[0], std::nan("")) == Refusal::BadValue);
	CHECK(w.set_deposit(EdgeId{ 99 }, 1e-5) == Refusal::UnknownEdge);
	CHECK(w.set_deposit(b.faces[0], 1e-5) == Refusal::None);
	CHECK(w.links(LinkKind::Wall).size() == 1);
	CHECK(w.set_deposit(b.faces[0], 0.0) == Refusal::None);
	CHECK(w.links(LinkKind::Wall).empty());
	EdgeId gassy;
	REQUIRE(w.connect(b.walls[0], b.gas, PHASES_GAS, &gassy) == Refusal::None);
	CHECK(w.set_deposit(gassy, 1e-5) == Refusal::BadValue);
}

TEST_CASE("deposits: iodine's vapour over its saturation at a cold wall deposits on it at h_m A c (x - x_w), the wall warmed by what the vapour carried, until the gas holds the wall's saturation (Stage 425)") {
	// a litre of air at 60 C saturated with iodine (570 Pa), a wall of glass at 5 C (8 Pa), its face 1e-5 m^3/s (h_m 5
	// mm/s over 20 cm^2)
	const double face = 1e-5, x0 = table_sublimation(333.15) / P_ATMOSPHERE;
	Bench b = bench(0.0366, x0, 333.15, { Wall{ 278.15, 0.0, 1.0 } }, face);
	World &w = b.sim.world();
	const double before = w.amount(b.gas, builtin::iodine_vapour).mol();
	const int64_t wall_energy = w.snapshot_cell(b.walls[0]).energy;
	b.sim.step();
	const double taken = before - w.amount(b.gas, builtin::iodine_vapour).mol();
	const double expected = law(face, 333.15, 278.15, x0) * b.sim.step_seconds();
	MESSAGE("the first step: " << taken / b.sim.step_seconds() * 1e9 << " nmol/s (the law's " << expected / b.sim.step_seconds() * 1e9 << ")");
	CHECK(taken == doctest::Approx(expected).scale(0.0).epsilon(0.01));
	CHECK(w.amount(b.walls[0], builtin::iodine).mol() == doctest::Approx(taken).scale(0.0).epsilon(1e-6));
	CHECK(w.amount(b.walls[0], builtin::iodine_vapour).quanta == 0); // (made the wall's solid, at once)
	const SpeciesAmount moved[] = { SpeciesAmount{ builtin::iodine_vapour, w.amount(b.walls[0], builtin::iodine) } };
	CHECK(w.snapshot_cell(b.walls[0]).energy - wall_energy == enthalpy_carried(builtin_species(), moved, 333.15).quanta);
	// some thirty of its time constants (V / h_m A c... about 90 s): the gas at the wall's saturation
	for (int i = 0; i < 12000; ++i) {
		b.sim.step();
	}
	const double wall_k = temperature(w, b.walls[0]);
	MESSAGE("after 50 min: the gas at " << iodine_fraction(w, b.gas) * P_ATMOSPHERE << " Pa, the wall at " << wall_k << " K (its saturation " << table_sublimation(wall_k) << " Pa), "
			<< w.amount(b.walls[0], builtin::iodine).mol() * 253.809e3 << " mg on it");
	CHECK(wall_k > 278.15); // (the latent heat the wall's)
	CHECK(iodine_fraction(w, b.gas) * P_ATMOSPHERE == doctest::Approx(table_sublimation(wall_k)).scale(0.0).epsilon(0.01));
}

TEST_CASE("deposits: bare glass under the gas's saturation takes nothing and gives nothing; a warm wall's deposit sublimes back at the law's rate, the wall cooled, never in the wall's own cell (Stage 425)") {
	{
		Bench b = bench(0.04, 1e-5, 298.15, { Wall{ 333.15, 0.0, 1.0 } }, 1e-5);
		const double before = b.sim.world().amount(b.gas, builtin::iodine_vapour).mol();
		for (int i = 0; i < 400; ++i) {
			b.sim.step();
		}
		CHECK(b.sim.world().amount(b.gas, builtin::iodine_vapour).mol() == before);
		CHECK(b.sim.world().amount(b.walls[0], builtin::iodine).quanta == 0);
	}
	{
		const double face = 1e-5;
		Bench b = bench(0.04, 0.0, 298.15, { Wall{ 333.15, 1e-4, 1.0 } }, face);
		World &w = b.sim.world();
		const double held = w.amount(b.walls[0], builtin::iodine).mol();
		b.sim.step();
		const double given = held - w.amount(b.walls[0], builtin::iodine).mol();
		const double expected = -law(face, 298.15, 333.15, 0.0) * b.sim.step_seconds();
		MESSAGE("a deposit at 60 C into air at 25 C: " << given / b.sim.step_seconds() * 1e9 << " nmol/s (the law's " << expected / b.sim.step_seconds() * 1e9 << ")");
		CHECK(given == doctest::Approx(expected).scale(0.0).epsilon(0.01));
		CHECK(w.amount(b.gas, builtin::iodine_vapour).mol() == doctest::Approx(given).scale(0.0).epsilon(1e-6));
		CHECK(w.amount(b.walls[0], builtin::iodine_vapour).quanta == 0);
		CHECK(temperature(w, b.walls[0]) < 333.15);
	}
}

TEST_CASE("deposits: a gas at a wall's own temperature and saturation moves nothing; two walls of one gas take from the warmer and give to the colder (a sublimation's still) (Stage 425)") {
	{
		const double x = table_sublimation(298.15) / P_ATMOSPHERE;
		Bench b = bench(0.04, x, 298.15, { Wall{ 298.15, 1e-4, 1.0 } }, 1e-5);
		const double before = b.sim.world().amount(b.walls[0], builtin::iodine).mol();
		for (int i = 0; i < 400; ++i) {
			b.sim.step();
		}
		CHECK(std::fabs(b.sim.world().amount(b.walls[0], builtin::iodine).mol() - before) < 1e-3 * before);
	}
	{
		// a warm wall with 0.1 mmol on it, a cold one bare, the air between at 25 C: in an hour the deposit has gone over
		Bench b = bench(0.04, table_sublimation(298.15) / P_ATMOSPHERE, 298.15, { Wall{ 318.15, 1e-4, 50.0 }, Wall{ 268.15, 0.0, 50.0 } }, 1e-4);
		for (int i = 0; i < 14400; ++i) {
			b.sim.step();
		}
		const World &w = b.sim.world();
		MESSAGE("after an hour: " << w.amount(b.walls[0], builtin::iodine).mol() * 1e6 << " umol on the warm wall (" << temperature(w, b.walls[0]) << " K), "
				<< w.amount(b.walls[1], builtin::iodine).mol() * 1e6 << " on the cold (" << temperature(w, b.walls[1]) << " K)");
		CHECK(w.amount(b.walls[0], builtin::iodine).mol() < 0.05e-4);
		CHECK(w.amount(b.walls[1], builtin::iodine).mol() > 0.9e-4);
	}
}

TEST_CASE("WD1: a wall's face moves its gas down the gas's fraction from its saturation at the wall, as reported, carrying its enthalpy at the giver's temperature; it fires on a corrupted trace (Stage 425)") {
	const double x0 = table_sublimation(333.15) / P_ATMOSPHERE;
	Bench b = bench(0.0366, x0, 333.15, { Wall{ 278.15, 0.0, 1.0 } }, 1e-5, 0.25, 0.05); // (its face conducting heat too, as a vessel's)
	b.sim.set_checking(false);
	const StepTrace trace = b.sim.step();
	const SpeciesTable &table = b.sim.world().species();
	REQUIRE(trace.deposited.size() == 1);
	CHECK(check_WD1(table, trace).empty());
	CHECK(check_all(table, trace).empty());
	{
		StepTrace bad = trace; // the wall read at the gas's temperature: the gas at its saturation there, under it
		bad.deposited[0].wall_kelvin = 345.0;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // reported as given back
		bad.deposited[0].taken = false;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // more than its ledger moved
		bad.deposited[0].quanta += 5;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // the enthalpy at the wall's temperature, not the giver's
		bad.deposited[0].kelvin = 278.15;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // moved and not reported
		bad.deposited.clear();
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		// (Stage 584) one gas moved as two rows, each its own transfer (a gas given back from two of its phases): the
		// ledger's sum is the rows'; either row changed fires
		StepTrace two = trace;
		const auto along = std::find_if(two.ledger.begin(), two.ledger.end(), [&](const LedgerEntry &entry) { return entry.kind == LedgerEntry::Kind::Transfer && entry.edge == two.deposited[0].edge && !entry.delta.empty(); });
		REQUIRE(along != two.ledger.end());
		two.ledger.push_back(*along);
		two.deposited.push_back(two.deposited[0]);
		CHECK(check_WD1(table, two).empty());
		two.deposited[1].quanta += 5;
		CHECK_FALSE(check_WD1(table, two).empty());
	}
	{
		StepTrace bad = trace; // given back more than the wall held (Stage 584)
		bad.deposited[0].taken = false;
		bad.deposited[0].wall_kelvin = 345.0; // (under its saturation there, so only what it held is wrong)
		bad.deposited[0].had = bad.deposited[0].quanta - 1;
		CHECK_FALSE(check_WD1(table, bad).empty());
		bad.deposited[0].had = bad.deposited[0].quanta;
		CHECK(check_WD1(table, bad).size() < check_WD1(table, [&] { StepTrace w = bad; w.deposited[0].had = 0; return w; }()).size());
	}
	{
		StepTrace bad = trace; // the gas left in the wall's cell
		bad.after.cells[static_cast<size_t>(b.walls[0].index)].amount[static_cast<size_t>(builtin::iodine_vapour.index)] += 1;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // (Stage 838) a pressure's share kept off a wall's face, no shut vessel's layer
		bad.deposited[0].pressed = 3;
		CHECK_FALSE(check_WD1(table, bad).empty());
	}
}

TEST_CASE("deposits: each vapour meets a wall at its own coefficient, by how it diffuses: steam in the gas does not hurry iodine, and takes its own (Stage 441)") {
	// iodine's vapour over a wall at 5 C in dry air, then with steam among it; (until then both went at the quicker's: iodine
	// 2.1 times too fast in the room's air)
	const double face = 1e-5, x0 = table_sublimation(333.15) / P_ATMOSPHERE;
	const auto first = [&](double steam_mol) {
		Bench b = bench(0.0366, x0, 333.15, { Wall{ 278.15, 0.0, 1.0 } }, face);
		if (steam_mol > 0.0) {
			World::Builder w(builtin_species());
			const CellId gas = w.add_cell("gas"), wall = w.add_cell("wall");
			w.set_amount(gas, builtin::nitrogen, mol(0.79 * (0.0366 - steam_mol))).set_amount(gas, builtin::oxygen, mol(0.21 * (0.0366 - steam_mol)));
			w.set_amount(gas, builtin::iodine_vapour, mol(x0 / (1.0 - x0) * 0.0366)).set_amount(gas, builtin::steam, mol(steam_mol));
			w.set_temperature(gas, 333.15);
			w.set_amount(wall, builtin::glass, mol(1.0)).set_temperature(wall, 278.15);
			const EdgeId edge = w.add_edge(wall, gas, PHASES_NONE, 0.0);
			std::string why;
			std::optional<World> world = w.build(&why);
			REQUIRE_MESSAGE(world.has_value(), why);
			REQUIRE(world->set_deposit(edge, face / deposit_share(builtin_species(), builtin::iodine_vapour, 305.65)) == Refusal::None);
			b = Bench{ Simulation(std::move(*world), shipped()), gas, { wall }, { edge } };
			b.sim.set_checking(true);
			b.sim.set_step_seconds(0.25);
		}
		b.sim.step();
		const World &w = b.sim.world();
		return std::pair{ w.amount(b.walls[0], builtin::iodine).mol(), w.amount(b.walls[0], builtin::water).mol() };
	};
	const double steam = 0.05 * 0.0366;
	const auto [dry, none] = first(0.0);
	const auto [damp, water] = first(steam);
	MESSAGE("a quarter of a second: iodine " << dry * 1e9 << " nmol in dry air, " << damp * 1e9 << " in damp; water " << water * 1e9 << " nmol");
	CHECK(none == 0.0);
	CHECK(damp == doctest::Approx(dry).scale(0.0).epsilon(0.005));
	// water's own: its coefficient over iodine's as the two thirds' power of their diffusion's
	const double ratio = deposit_share(builtin_species(), builtin::steam, 305.65) / deposit_share(builtin_species(), builtin::iodine_vapour, 305.65);
	const double own = face * ratio * P_ATMOSPHERE / (GAS_CONSTANT * 305.65) * (steam / (0.0366 * (1.0 + x0)) - 872.6 / P_ATMOSPHERE) * 0.25; // (872.6 Pa: water's at 5 C)
	CHECK(ratio > 1.8);
	CHECK(water == doctest::Approx(own).scale(0.0).epsilon(0.02));
}

TEST_CASE("deposits: a liquid holds its gas for the walls only where there is as much of it as they take or give in the step: the quanta left in a gas gone dry hold nothing (Stage 441)") {
	// a wall's dew boiling off into a hot gas, over a trace of water or over a pool of it
	struct Run {
		int told = 0, held = 0;
		double given = 0.0;
	};
	const auto run = [](double water_mol, double gas_kelvin, double wall_kelvin, int steps) {
		World::Builder b(builtin_species());
		const CellId gas = b.add_cell("gas"), wall = b.add_cell("wall");
		b.set_amount(gas, builtin::nitrogen, mol(0.01));
		b.set_amount(gas, builtin::water, mol(water_mol));
		b.set_temperature(gas, gas_kelvin);
		b.set_amount(wall, builtin::glass, mol(2.0)).set_amount(wall, builtin::water, mol(2e-3));
		b.set_temperature(wall, wall_kelvin);
		const EdgeId face = b.add_edge(wall, gas, PHASES_NONE, 0.0);
		std::string why;
		std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		REQUIRE(world->set_deposit(face, 2e-5 / deposit_share(builtin_species(), builtin::steam, 0.5 * (gas_kelvin + wall_kelvin))) == Refusal::None);
		Simulation sim(std::move(*world), shipped());
		sim.set_checking(true);
		sim.set_step_seconds(1.0 / 60.0);
		const double before = sim.world().amount(wall, builtin::water).mol();
		Run out;
		for (int i = 0; i < steps; ++i) {
			const StepTrace trace = sim.step();
			for (const Deposited &d : trace.deposited) {
				++out.told;
				out.held += d.held ? 1 : 0;
			}
		}
		out.given = before - sim.world().amount(wall, builtin::water).mol();
		return out;
	};
	// (a step alone over the trace: it is gone after it here, with no vessel's closure to leave it)
	const Run dry = run(9e-12, 650.0, 360.0, 1), pool = run(0.5, 300.0, 360.0, 60);
	MESSAGE("over a trace: " << dry.told << " faces told, " << dry.held << " held, " << dry.given * 1e6 << " umol given; over a pool: " << pool.told << ", " << pool.held);
	CHECK(dry.told == 1);
	CHECK(dry.held == 0);
	CHECK(dry.given > 1e-6);
	CHECK(pool.told > 50);
	CHECK(pool.held == pool.told);
}

TEST_CASE("deposits: a liquid's steam condenses on a wall, or boils off it, no further than where the two stand at their balance, however long the step: the entropy never falls (Stage 441)") {
	// a little water under its gas and a wall a little off its temperature, no heat but the steam's between them
	for (const double off : { 0.02, 0.5, -0.02, -0.5 }) {
		for (const double seconds : { 1.0, 600.0, 70000.0 }) {
			CAPTURE(off);
			CAPTURE(seconds);
			World::Builder b(builtin_species());
			const CellId gas = b.add_cell("gas"), wall = b.add_cell("wall");
			b.set_amount(gas, builtin::nitrogen, mol(0.01));
			b.set_amount(gas, builtin::water, mol(0.005));
			b.set_temperature(gas, 293.15 + off);
			b.set_amount(wall, builtin::glass, mol(0.01)).set_amount(wall, builtin::water, mol(1e-3));
			b.set_temperature(wall, 293.15);
			const EdgeId face = b.add_edge(wall, gas, PHASES_NONE, 0.0);
			std::string why;
			std::optional<World> world = b.build(&why);
			REQUIRE_MESSAGE(world.has_value(), why);
			REQUIRE(world->set_deposit(face, 2e-5) == Refusal::None);
			Simulation sim(std::move(*world), shipped());
			sim.step(); // (its steam over its water first)
			sim.set_step_seconds(seconds);
			const double apart = temperature(sim.world(), gas) - temperature(sim.world(), wall);
			for (int i = 0; i < 6; ++i) {
				const StepTrace trace = sim.step();
				for (const std::string &v : check_T2(builtin_species(), trace)) {
					FAIL_CHECK(v);
				}
				const double now = temperature(sim.world(), gas) - temperature(sim.world(), wall);
				CHECK(now / apart > -0.05); // (1: as it began; under nought: past each other)
			}
			if (seconds > 1000.0) {
				CHECK(std::fabs(temperature(sim.world(), gas) - temperature(sim.world(), wall)) < 0.1 * std::fabs(apart));
			}
		}
	}
}

TEST_CASE("deposits: a wet wall in open air dries at its wet bulb whatever the step: an hour at a time as a second at a time, its temperature never swinging, the entropy never falling (Stage 692)") {
	// a wetted plate in a room's air at half its saturation, warmed by it through its film: it stands where the heat it
	// takes is what its water takes to leave, a few kelvins under the room
	struct Run {
		double dried = 0.0, least = 1e300, most = -1e300, last = 0.0; // mol; K over the run's second half; K
		std::vector<std::string> broke;
	};
	const auto run = [](double seconds, double hours, double water, double starts) {
		World::Builder b(builtin_species());
		const CellId air = b.add_cell("air"), wall = b.add_cell("wall");
		b.set_amount(air, builtin::nitrogen, mol(1000.0)).set_amount(air, builtin::steam, mol(11.6));
		b.set_temperature(air, 293.15);
		b.set_amount(wall, builtin::glass, mol(0.5)).set_amount(wall, builtin::water, mol(water));
		b.set_temperature(wall, starts);
		const EdgeId face = b.add_edge(wall, air, PHASES_NONE, 0.1); // (W/K: 100 cm2 at 10 W/(m2 K))
		std::string why;
		std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		REQUIRE(world->set_deposit(face, 9e-5) == Refusal::None); // (m3/s: its h_m A by Chilton and Colburn's analogy)
		Simulation sim(std::move(*world), shipped());
		sim.set_checking(true);
		sim.set_step_seconds(seconds);
		Run out;
		const int steps = static_cast<int>(std::lround(hours * 3600.0 / seconds));
		for (int i = 0; i < steps; ++i) {
			const StepTrace trace = sim.step();
			for (const std::string &v : check_T2(builtin_species(), trace)) {
				out.broke.push_back(v);
			}
			for (const std::string &v : check_T1(builtin_species(), trace)) {
				out.broke.push_back(v);
			}
			const double now = temperature(sim.world(), wall);
			if (2 * i >= steps) {
				out.least = std::min(out.least, now);
				out.most = std::max(out.most, now);
			}
			out.last = now;
		}
		out.dried = water - sim.world().amount(wall, builtin::water).mol();
		return out;
	};
	for (const double starts : { 293.15, 283.15, 303.15 }) {
		CAPTURE(starts);
		const Run fine = run(2.0, 8.0, 5.0, starts);
		MESSAGE("from " << starts << " K, 2 s at a time: " << fine.dried * 1e3 << " mmol dried in 8 h, at " << fine.last << " K");
		CHECK(fine.broke.empty());
		CHECK(fine.last < 292.0); // (a wet bulb)
		for (const double seconds : { 60.0, 600.0, 3600.0 }) {
			CAPTURE(seconds);
			const Run coarse = run(seconds, 8.0, 5.0, starts);
			MESSAGE("  " << seconds << " s at a time: " << coarse.dried * 1e3 << " mmol, " << coarse.least << " to " << coarse.most << " K, " << coarse.broke.size() << " broken");
			for (size_t i = 0; i < coarse.broke.size() && i < 2; ++i) {
				FAIL_CHECK(coarse.broke[i]);
			}
			CHECK(coarse.dried == doctest::Approx(fine.dried).epsilon(0.02));
			// (within a tenth of a kelvin of a 7.7 K depression: an hour's step stands 0.05 K under, as it dries 0.5 % less)
			CHECK(coarse.last == doctest::Approx(fine.last).epsilon(0.1 / 293.0));
			CHECK(coarse.most - coarse.least < 0.5);
		}
	}
	// and dries out: the last of its water gone within a step, the wall comes to the room and no warmer
	const Run out = run(3600.0, 8.0, 0.02, 293.15);
	for (size_t i = 0; i < out.broke.size() && i < 2; ++i) {
		FAIL_CHECK(out.broke[i]);
	}
	CHECK(out.dried == doctest::Approx(0.02).epsilon(1e-6));
	CHECK(out.most < 293.15 + 1e-3);
}

TEST_CASE("X2: a wall's dew boiled off whole keeps the last quantum of its water while something is dissolved in it: the iodine in it is never left dry (Stage 584)") {
	// a ring's dew holding iodine dissolved, over its crystals, boiling off into a hot dry gas within a step; every invariant
	// (WD1: its last quantum lets go of what was dissolved in it a quantum a step, given back as it is made)
	World::Builder b(builtin_species());
	const CellId gas = b.add_cell("gas"), wall = b.add_cell("wall");
	b.set_amount(gas, builtin::nitrogen, mol(0.01));
	b.set_temperature(gas, 650.0);
	b.set_amount(wall, builtin::glass, mol(2.0)).set_amount(wall, builtin::water, mol(2e-3)).set_amount(wall, builtin::iodine_aq, mol(1e-9));
	b.set_amount(wall, builtin::iodine, mol(1e-5)).set_particles(wall, builtin::iodine, 1);
	b.set_temperature(wall, 360.0);
	const EdgeId face = b.add_edge(wall, gas, PHASES_NONE, 0.0);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	REQUIRE(world->set_deposit(face, 2e-5 / deposit_share(builtin_species(), builtin::steam, 505.0)) == Refusal::None);
	Simulation sim(std::move(*world), shipped());
	sim.set_checking(true);
	sim.set_step_seconds(1.0);
	int steps = 0;
	for (; steps < 4000 && sim.world().amount(wall, builtin::water).quanta > 1; ++steps) {
		const StepTrace trace = sim.step();
		for (const std::string &v : check_all(builtin_species(), trace)) {
			FAIL_CHECK(v);
		}
	}
	for (int i = 0; i < 20; ++i) { // (and on, dry)
		const StepTrace trace = sim.step();
		for (const std::string &v : check_all(builtin_species(), trace)) {
			FAIL_CHECK(v);
		}
	}
	MESSAGE("boiled off in " << steps << " s");
	const World &w = sim.world();
	MESSAGE("left on the wall: water " << w.amount(wall, builtin::water).quanta << " quanta, iodine dissolved " << w.amount(wall, builtin::iodine_aq).quanta);
	CHECK(w.amount(wall, builtin::water).mol() < 1e-6); // (it boiled off)
	CHECK((w.amount(wall, builtin::iodine_aq).quanta == 0 || w.amount(wall, builtin::water).quanta > 0));
}
