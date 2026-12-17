// Species tables and reactions: an unbalanced reaction cannot exist (GAME_SPEC §4.1, §4.3).
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>

using namespace chem;

namespace {

SpeciesTable small_table() {
	// elements X, Y; species x(s), x2(g), xy(l), x+(aq), y(s)
	std::string why;
	auto table = SpeciesTable::make({ { "X", 1000000 }, { "Y", 3000000 } },
			{
					{ "x", "X", Phase::Solid, 0, Atoms{ { 1, 0 } } },
					{ "x2", "X2", Phase::Gas, 0, Atoms{ { 2, 0 } } },
					{ "xy", "XY", Phase::Liquid, 0, Atoms{ { 1, 1 } } },
					{ "x_plus", "X", Phase::Aqueous, 1, Atoms{ { 1, 0 } } },
					{ "y", "Y", Phase::Solid, 0, Atoms{ { 0, 1 } } },
			},
			&why);
	REQUIRE_MESSAGE(table.has_value(), why);
	return *table;
}

} // namespace

TEST_CASE("species: molar masses are derived from the element counts (Stage 1)") {
	const SpeciesTable table = small_table();
	CHECK(table.molar_mass_ug(table.find("x")) == 1000000);
	CHECK(table.molar_mass_ug(table.find("x2")) == 2000000);
	CHECK(table.molar_mass_ug(table.find("xy")) == 4000000);
	CHECK_FALSE(table.has(table.find("nothing")));
}

TEST_CASE("species: a malformed table is refused with a reason (Stage 1)") {
	std::string why;
	CHECK_FALSE(SpeciesTable::make({}, {}, &why));
	CHECK_FALSE(SpeciesTable::make({ { "X", 0 } }, {}, &why));
	CHECK_FALSE(SpeciesTable::make({ { "X", 1 }, { "X", 2 } }, {}, &why));
	CHECK_FALSE(SpeciesTable::make({ { "X", 1 } }, { { "a", "X", Phase::Solid, 0, Atoms{ { -1 } } } }, &why));
	CHECK_FALSE(SpeciesTable::make({ { "X", 1 } }, { { "a", "?", Phase::Solid, 0, Atoms{} } }, &why)); // no atoms
	CHECK_FALSE(SpeciesTable::make({ { "X", 1 } }, { { "a", "XY", Phase::Solid, 0, Atoms{ { 1, 1 } } } }, &why)); // an element it does not have
	CHECK_FALSE(SpeciesTable::make({ { "X", 1 } }, { { "a", "X", Phase::Solid, 0, Atoms{ { 1 } } }, { "a", "X2", Phase::Solid, 0, Atoms{ { 2 } } } }, &why));
	CHECK_FALSE(SpeciesTable::make({ { "X", int64_t{ 1 } << 40 } }, { { "a", "X", Phase::Solid, 0, Atoms{ { 1 } } } }, &why)); // too heavy (a protein, of 6e10 ug/mol, is not: Stage 546)
	CHECK_FALSE(why.empty());
}

TEST_CASE("species: a balanced reaction is made; an unbalanced one cannot be (Stage 1)") {
	const SpeciesTable table = small_table();
	const SpeciesId x = table.find("x"), x2 = table.find("x2"), xy = table.find("xy"), x_plus = table.find("x_plus"), y = table.find("y");
	std::string why;

	const Term dimerise[] = { { x, -2 }, { x2, 1 } };
	CHECK(Reaction::make(table, "dimerise", dimerise, &why).has_value());
	const Term combine[] = { { x, -1 }, { y, -1 }, { xy, 1 } };
	CHECK(Reaction::make(table, "combine", combine, &why).has_value());

	const Term lost_atom[] = { { x, -1 }, { x2, 1 } }; // X is created
	CHECK_FALSE(Reaction::make(table, "lost_atom", lost_atom, &why));
	CHECK(why.find("balance") != std::string::npos);
	const Term lost_charge[] = { { x, -1 }, { x_plus, 1 } }; // the atoms balance, the charge does not
	CHECK_FALSE(Reaction::make(table, "lost_charge", lost_charge, &why));
	CHECK(why.find("balance") != std::string::npos);
	const Term transmute[] = { { x, -1 }, { y, 1 } };
	CHECK_FALSE(Reaction::make(table, "transmute", transmute, &why));

	const Term zero[] = { { x, -2 }, { x2, 1 }, { y, 0 } };
	CHECK_FALSE(Reaction::make(table, "zero", zero, &why));
	const Term twice[] = { { x, -1 }, { x, -1 }, { x2, 1 } };
	CHECK_FALSE(Reaction::make(table, "twice", twice, &why));
	const Term unknown[] = { { SpeciesId{ 99 }, -2 }, { x2, 1 } };
	CHECK_FALSE(Reaction::make(table, "unknown", unknown, &why));
	CHECK_FALSE(Reaction::make(table, "empty", {}, &why));
}

TEST_CASE("species: balanced() is a compile-time proof (Stage 1)") {
	static constexpr SpeciesDef SPECIES[] = {
		{ "x", "X", Phase::Solid, 0, Atoms{ { 1 } } },
		{ "x2", "X2", Phase::Gas, 0, Atoms{ { 2 } } },
	};
	static constexpr Term GOOD[] = { { SpeciesId{ 0 }, -2 }, { SpeciesId{ 1 }, 1 } };
	static constexpr Term BAD[] = { { SpeciesId{ 0 }, -1 }, { SpeciesId{ 1 }, 1 } };
	static_assert(balanced(SPECIES, GOOD));
	static_assert(!balanced(SPECIES, BAD));
	CHECK(balanced(SPECIES, GOOD));
}

TEST_CASE("species: the built-in tables load, every reaction balanced (Stage 1)") {
	const SpeciesTable &table = builtin_species();
	CHECK(table.species_count() == builtin::SPECIES_COUNT);
	CHECK(builtin_reactions().size() == static_cast<size_t>(builtin::reaction::COUNT));
	// Cu2CO3(OH)2: 2 Cu + C + 5 O + 2 H = 221.114 g/mol
	CHECK(table.molar_mass_ug(builtin::malachite) == 221114000);
	CHECK(table.molar_mass_ug(builtin::copper_sulfate_pentahydrate) == 249677000);
	CHECK(table.molar_mass_ug(builtin::water) == table.molar_mass_ug(builtin::steam));
	CHECK(table.species(builtin::steam).phase == Phase::Gas);
	CHECK(table.find("malachite") == builtin::malachite);
	for (const Reaction &r : builtin_reactions()) {
		CAPTURE(r.id());
		CHECK(balanced(table.all_species(), r.terms()));
	}
	CHECK(builtin_reactions()[static_cast<size_t>(builtin::reaction::malachite_decomposition)].id() == "malachite_decomposition");
}

TEST_CASE("species: a table owns its names: the texts it was made from may go, and its copies keep them (Stage 478)") {
	// (a set read in play is made from a file's text, gone when the read is over)
	std::optional<SpeciesTable> table;
	{
		std::string symbol = "Xx", id = "a_species_named_at_length_in_a_file", formula = "Xx2", ion = "Xx2+1", ion_id = "an_ion_named_at_length_in_a_file";
		SolutionDef model;
		model.ions.push_back(IonDef{ ion, 1 });
		SpeciesDef dissolved{ ion_id, ion, Phase::Aqueous, 1, Atoms{ { 2 } } };
		dissolved.ions[0] = IonCount{ 0, 1 };
		std::string why;
		table = SpeciesTable::make({ { symbol, 1000000 } }, { { id, formula, Phase::Solid, 0, Atoms{ { 2 } } }, dissolved }, &why, model);
		REQUIRE_MESSAGE(table.has_value(), why);
		for (std::string *text : { &symbol, &id, &formula, &ion, &ion_id }) {
			text->assign(text->size(), '?');
		}
	}
	const auto holds = [](const SpeciesTable &t) {
		CHECK(t.element(0).symbol == "Xx");
		CHECK(t.species(SpeciesId{ 0 }).id == "a_species_named_at_length_in_a_file");
		CHECK(t.species(SpeciesId{ 0 }).formula == "Xx2");
		CHECK(t.species(SpeciesId{ 1 }).id == "an_ion_named_at_length_in_a_file");
		CHECK(t.solution().ions[0].name == "Xx2+1");
		CHECK(t.find("a_species_named_at_length_in_a_file").index == 0);
	};
	holds(*table);
	// a copy, and a variant made of it (Stage 362), outlive the table they were made from
	std::optional<SpeciesTable> copy = *table, ideal = table->idealised(IdealParts{ true, true, true });
	table.reset();
	holds(*copy);
	holds(*ideal);
}

TEST_CASE("species: a table's media and electrodes are those it was given, shared by its copies; one given none has no medium and no material (Stage 478)") {
	SpeciesTable table = small_table();
	const SpeciesId x = table.find("x"), x_plus = table.find("x_plus");
	// given none: every species Kind::None with no light taken, an index of ones; no half-reaction, no material
	CHECK(table.media().kind(x) == optics::Kind::None);
	CHECK(table.media().spectrum(x)[100] == 0.0);
	CHECK(table.media().refractive_index(x)[100] == 1.0);
	CHECK(table.media().extinction_index(x)[100] == 0.0);
	CHECK(table.media().lines(x).empty());
	CHECK(table.media().fine(x) == nullptr);
	CHECK(table.media().lwir_n(x) == nullptr);
	CHECK(table.media().surface("steel") == nullptr);
	CHECK(table.media().kind(SpeciesId{}) == optics::Kind::None); // (and no species at all)
	CHECK(table.media().kind(SpeciesId{ 99 }) == optics::Kind::None);
	CHECK(table.electrodes().halves().empty());
	CHECK(table.electrodes().materials().empty());
	CHECK(table.electrodes().material_of("x") == -1);
	// a half-reaction over it tells its metal's side from its liquid's of itself: it keeps no pointer to the table
	std::string why;
	const Term plate[] = { { x_plus, -1 }, { x, 1 } };
	std::optional<HalfReaction> half = HalfReaction::make(table, "x_couple", plate, 1, &why);
	REQUIRE_MESSAGE(half.has_value(), why);
	CHECK(half->on_metal(plate[1]));
	CHECK_FALSE(half->on_metal(plate[0]));
	CHECK_FALSE(half->on_metal(Term{ table.find("y"), 1 })); // (not a term of it)
	// its media: x absorbs; its electrodes: one couple on a plate of x
	optics::MediaDef def;
	def.species.resize(static_cast<size_t>(table.species_count()));
	def.spectra.emplace_back();
	def.spectra.back().fill(0.25);
	def.species[static_cast<size_t>(x.index)].kind = optics::Kind::Absorb;
	def.species[static_cast<size_t>(x.index)].spectrum = 0;
	table.attach(std::make_shared<const optics::Media>(std::move(def)));
	std::vector<HalfReaction> halves;
	halves.push_back(*half);
	std::vector<Electrodes::Material> materials;
	CouplePath path;
	path.i0 = 2.0;
	materials.push_back(Electrodes::Material{ "plate", x, { Electrodes::Couple{ 0, 0.5, 0.5, { path } } } });
	table.attach(std::make_shared<const Electrodes>(std::move(halves), std::move(materials), ConvectionLaw{ 3.0, 0.5 }));
	const auto holds = [&](const SpeciesTable &t) {
		CHECK(t.media().kind(x) == optics::Kind::Absorb);
		CHECK(t.media().spectrum(x)[100] == 0.25);
		CHECK(t.media().kind(x_plus) == optics::Kind::None);
		REQUIRE(t.electrodes().halves().size() == 1);
		CHECK(t.electrodes().halves()[0].id() == "x_couple");
		REQUIRE(t.electrodes().materials().size() == 1);
		const ElectrodeMaterial &m = t.electrodes().materials()[0];
		CHECK(m.id == "plate");
		CHECK(m.metal == x);
		REQUIRE(m.couples.size() == 1);
		REQUIRE(m.couples[0].paths.size() == 1);
		CHECK(m.couples[0].paths[0].i0 == 2.0);
		CHECK(t.electrodes().convection().a == 3.0);
		CHECK(t.electrodes().material_of("plate") == 0);
	};
	holds(table);
	// a copy and a variant share them: the same objects, not copies of them
	const SpeciesTable copy = table, ideal = table.idealised(IdealParts{ true, true, true });
	holds(copy);
	holds(ideal);
	CHECK(&copy.media() == &table.media());
	CHECK(&ideal.electrodes() == &table.electrodes());
	// the build's table has the build's
	CHECK(&builtin_species().media() == &optics::builtin_media());
	CHECK(builtin_species().electrodes().halves().data() == builtin_half_reactions().data());
	CHECK(builtin_species().electrodes().materials().data() == builtin_materials().data());
	CHECK(builtin_species().media().kind(builtin::copper_ion) == optics::kind(builtin::copper_ion));
}

TEST_CASE("species: a reaction's texts go with it and with its copies; one given none has none (Stage 478)") {
	const SpeciesTable table = small_table();
	const SpeciesId x = table.find("x"), x2 = table.find("x2");
	std::string why;
	const Term dimerise[] = { { x, -2 }, { x2, 1 } };
	std::optional<Reaction> r = Reaction::make(table, "dimerise", dimerise, &why);
	REQUIRE_MESSAGE(r.has_value(), why);
	CHECK(r->texts() == nullptr);
	{
		std::string says = "two become one", explain = "They pair, the colder the more.";
		r->attach(std::make_shared<const ReactionTexts>("dimerise", 2, says, explain, std::vector<Term>{ { x, -2 }, { x2, 1 } }));
		says.assign(says.size(), '?');
		explain.assign(explain.size(), '?');
	}
	const Reaction copy = *r;
	r.reset();
	REQUIRE(copy.texts() != nullptr);
	CHECK(copy.texts()->note.id == "dimerise");
	CHECK(copy.texts()->note.level == 2);
	CHECK(copy.texts()->note.says == "two become one");
	CHECK(copy.texts()->note.explain == "They pair, the colder the more.");
	CHECK(copy.texts()->written.size() == 2);
}
