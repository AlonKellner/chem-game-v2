#pragma once

#include "chem/conduit.hpp"
#include "chem/optics.hpp"
#include "chem/smiles.hpp"
#include "chem/species.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// A table set read from the data's files (GAME_SPEC §4.1 "A table set"; Stage 478, docs/TDD_478_TABLES_IN_PLAY.md):
// the species table with its solution model, its media and its electrodes, and the reactions over it, from the files
// of `data/` (elements.json, species.json, reactions.json, solutions.json, liquids.json, electrodes.json,
// optics/media.json and the tables it names). One reader, at build and in play: chem_datagen prints what it reads as
// the core's built-in tables, and a lab is opened on a set read while the game runs (lab/tables.hpp). The same files
// give the same bits either way and on every platform: what is computed here is computed by chem::portable
// (ctest `tables_no_libm`).
namespace chemdata {

// A file's text by its name under the data's directory ("species.json", "optics/media.json", "optics/d65.csv"): false
// where there is none. A directory's, a pack's zip, a test's texts.
using Reader = std::function<bool(std::string_view name, std::string &text)>;
struct Files {
	Reader read;
	std::string where; // what a refusal names a file by, before its name ("" or "data/")
};
// the files of a directory on disk
Files directory(const std::string &path);

// ---- the rows as the files give them (what chem_datagen prints; a value's place for T-FND-3's provenance)

struct PhaseName {
	const char *text; // "aq"
	chem::Phase phase;
	const char *cpp; // "Phase::Aqueous"
};

struct SpeciesRow {
	std::string id;
	std::string formula;
	const PhaseName *phase = nullptr;
	int charge = 0;
	chem::Atoms atoms{};
	bool has_thermo = false;
	double hf = 0.0, cp = 0.0, s0 = 0.0; // J/mol, J/mol/K, J/mol/K
	bool hf_estimated = false; // (Stage 1165) hf rests on an estimate: one of `estimated` it is made from
	bool wall = false;
	double density = 0.0; // g/cm^3; 0: none given
	double molar_volume = 0.0; // m^3/mol, derived (a dissolved species: from volume_cm3)
	double grain = 0.0; // m: a precipitate's grains (grain_um)
	double air_diffusion = 0.0, air_exponent = 0.0, air_inverse_t = 0.0; // (Stage 129: and its reciprocal temperature's term, K) a gas's in the room's air: m^2/s at 298.15 K, and its exponent (Stage 50)
	double conductivity = 0.0; // a wall's thermal conductivity, W/m K (Stage 53)
	std::vector<chem::ViscosityPoint> viscosity; // (Stage 780) a gas's own viscosity by rising temperature, Pa s
	// (Stage 1356) a solid's total hemispherical emittance by rising temperature (data/species.json's `emittance`);
	// empty: none known, and such a surface radiates nothing
	std::array<chem::EmittancePoint, chem::MAX_EMITTANCE> emittance{};
	std::vector<std::pair<int, int>> ions; // (ion, count): GAME_SPEC §4.6
	bool retired = false; // (Stage 63) a formula unit whose ions are species now: an amount of it is taken as its ions
	std::vector<std::pair<std::string, int>> basis_names; // (Stage 64) masters by formula, as species.json names them
	std::vector<std::pair<int, int>> basis; // (Stage 64) (species, count)
	bool names_ions = false; // it has an "ions" (the rest are particles of their own)
	std::vector<std::pair<std::string, int>> ion_ids; // (Stage 470) ions named by a dissolved species' id
	bool has_structure = false; // (Stage 470) its "smiles", read
	Molecule structure;
	std::string form; // (Stage 470) what tells it from another of its formula, phase and constitution
	// (Stage 532) how it goes over to another phase, as its "melts" and "boils" say (a liquid's); `kelvin` 0: not given
	struct Passes {
		double kelvin = 0.0, joule = 0.0; // at one atmosphere: where, and what a mole takes
		double supercools = 0.0; // K under its melting point at which its first crystal comes in a glass tube; 0: not given
		double density = 0.0, cp = 0.0, cm2_s = 0.0; // the other phase's own, where measured; 0: not given
	};
	Passes melts, boils;
	// (Stage 539) how a solid goes into water, as its "dissolves" says: what its enthalpy and entropy follow from
	struct Dissolves {
		bool given = false, heat = false; // (its heat measured)
		double log_k = 0.0; // its solubility product's, at 25 C, in its own formula's ions
		double joule = 0.0, cp = 0.0; // a mole's heat of solution; its heat capacity where measured, 0: not given
		// (Stage 563) in place of log_k, how much of it a kilogram of water holds at saturation, by temperature: (C, mol/kg)
		std::vector<std::pair<double, double>> molality;
	};
	Dissolves dissolves;
	// (Stage 880) where its dissolving was held to measurements ("tested": celsius [from, to], ion, molality)
	chem::TestedRange tested;
	std::string tested_ion;
	// (Stage 563) what gave up a proton to leave this, as its "from_acid" says: the constant at 25 C and the heat it takes
	struct FromAcid {
		std::string acid; // its id; none: not given
		double log_k = 0.0, joule = 0.0, cp = 0.0;
		bool heat_capacity = false, volume = false; // whether the row gives them
	};
	FromAcid from_acid;
	int made_from = -1; // a phase this set made (chemdata/phases.hpp): of this species; -1: the data's own row
	std::vector<std::pair<std::string, std::string>> estimated; // of those, its values estimated, each with its method
};

// An ion as species.json names it: its formula, then its charge, "SO4-2".
struct IonRow {
	std::string name;
	int charge = 0;
	chem::Atoms atoms{};
};

struct ReactionRow {
	std::string id;
	std::vector<chem::Term> terms;
	chem::Kinetics kinetics{};
	int notice_level = 0; // GAME_SPEC §13.4: detail, event, warning, danger
	std::string notice_says;
	std::string explain; // GAME_SPEC §13.6: why it happens
	std::vector<chem::Term> written; // (Stage 63) as a student writes it, in formula units
	bool family = false; // (Stage 532) made by a family (the changes of phase; Stage 539, the precipitations), not listed
};

// (Stage 110) a couple at an electrode, written as its reduction with its electrons
struct HalfRow {
	std::string id;
	std::vector<chem::Term> terms;
	int32_t electrons = 0;
};
struct PathRow {
	double i0 = 0.0, molal = 0.0, order = 0.0;
	int32_t with = -1;
	double with_molal = 1.0, with_order = 0.0;
};
struct CoupleRow {
	int32_t half = -1;
	double alpha_c = 0.0, alpha_a = 0.0;
	std::vector<PathRow> paths;
};
struct MaterialRow {
	std::string id;
	int32_t metal = -1;
	std::vector<CoupleRow> couples;
};

// (Stage 1225, GAME_SPEC §4.1 "A model"; docs/roadmap/MODELS.md §5, §6) the model a set is of, as a save, a journal and a
// level name it: the engine it is run by ("1.0", chem::ENGINE_VERSION where it was made), its id, its version
// ("2026.12.24.1") and its identity (the SHA-256 of its files: lab::files_sha256, lab::manifest_sha256). Empty: the
// build's own, the official model.
struct ModelName {
	std::string engine, id, version, hash;
};

// A table set: the rows as read, and what is made of them. Made whole by load_tables and never copied or moved (its
// reactions point at its table): held by a shared pointer, alive as long as a lab opened on it.
struct TableSet {
	TableSet() = default;
	TableSet(const TableSet &) = delete;
	TableSet &operator=(const TableSet &) = delete;

	// the rows
	std::vector<std::string> symbols; // the elements'
	std::vector<int64_t> masses; // ug/mol
	std::vector<SpeciesRow> species;
	std::vector<IonRow> ions;
	chem::SolutionDef solution; // as the table's making was given it
	std::vector<ReactionRow> reactions;
	std::vector<HalfRow> halves;
	std::vector<MaterialRow> materials;
	double convection_a = 0.0, convection_power = 0.0;

	// what is made of them
	const chem::SpeciesTable &table() const { return *made; } // its media and its electrodes attached
	// the reactions over it, in the file's order, each with its texts (what the game says of it, how a student writes it)
	std::span<const chem::Reaction> made_reactions() const { return reactions_made; }

	std::optional<chem::SpeciesTable> made;
	std::vector<chem::Reaction> reactions_made;

	ModelName model; // (Stage 1225) the model it is of ("": read from data/ as it is, the official's files)
};

// The set of the files, or null with the reason in `why` ("species.json: species x: ..."): everything chem_datagen
// refused is refused here, in the same words. (Stage 1225) `model`: the model it is named as (chemdata::load_model's).
std::shared_ptr<const TableSet> load_tables(const Files &files, std::string &why, ModelName model = {});

// What the build embeds beside a table set and no set carries: the observer and the illuminant (optics/
// cie_1931_2deg.csv, optics/d65.csv: the eye's, not a material's), and a conduit's flow law (flow.json: correlations
// the core's flow functions read with no table in reach). Each at 1 nm from 380 to 780 nm; `given` false where there is
// no flow.json. False with the reason where a file is not as it should be.
struct Observer {
	chem::optics::Spectrum xbar{}, ybar{}, zbar{}, d65{};
};
bool load_observer(const Files &files, Observer &out, std::string &why);
bool load_flow(const Files &files, chem::FlowLaw &out, bool &given, std::string &why);

} // namespace chemdata
