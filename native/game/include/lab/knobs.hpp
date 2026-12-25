#pragma once
// The physics knobs (GAME_SPEC §13.19, Stage 269; docs/TDD_269_KNOBS.md, docs/roadmap/FEATURE_KNOBS.md): each
// phenomenon on, or off as an ideal limit. data/knobs.json is the catalogue (embedded at build); this the lab's reading
// of it. A knob never writes state: off changes a rate, a conductance or a limit the lab sets the world to.
#include <nlohmann/json.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace lab::knobs {

// the knobs the lab acts on, in data/knobs.json's order (ctest lab_tests.knobs.*: the two the same)
enum class Knob : uint8_t {
	LossRoom = 0, // H1: an adiabatic outside
	StirHeat = 1, // H7: a stirrer mixes, no heat
	ExchangeDiffusion = 2, // M4: no diffusion at a mouth
	ExchangeBuoyancy = 3, // M5: no buoyant exchange at a mouth
	PumpEfficiency = 4, // W2: an ideal pump
	SafetyBurst = 5, // W3: unbreakable glass
	// (Stage 270) kinetics and mixing
	Transport = 6, // K2: the surface law alone
	Nucleation = 7, // K3: no barrier to a first crystal
	Secondary = 8, // K4: stirring breeds no crystals
	Bubbling = 9, // K5: a cell's own gas stirs nothing
	Column = 10, // M1: well mixed
	Diffusion = 11, // M2: nothing dissolved crosses between layers by diffusion
	Jet = 12, // M3: a pour lands as a layer
	Settling = 13, // M7: grains settle at once
	Sides = 14, // M8: a split vessel's sides held apart
	// (Stage 271) walls, a bath, a probe and a burner
	WallCapacity = 15, // H2: a massless wall
	WallConduction = 16, // H3: glass of no resistance
	WallFilm = 17, // H4: the wall at its contents' temperature
	BoilFloor = 18, // H5: a floor's heat by convection alone
	ReactionHeat = 19, // H6: isothermal (a bath at the room's temperature)
	ProbeCapacity = 20, // H8: a massless thermometer
	BurnerLosses = 21, // H9: a burner's whole heat to the vessel over it
	// (Stage 302)
	BurnerExhaust = 22, // H10: a burner's gases leave at the temperature of the vessel's floor over it
	// (Stage 362) the model's: what a state means, the whole bench's (an ideal solution)
	ActivityElectrolyte = 23, // S1: gamma 1, the solvent Raoult's
	ActivityLiquids = 24, // S2: liquids mix ideally, every pair miscible
	ActivityBorn = 25, // S3: salts in other solvents as in water
	// (Stage 370) the model's volumes: ideal volumes (V2, no liquid giving, left: a tube's liquid-full slug has no
	// pressure without it, docs/TDD_370_IDEAL_VOLUMES.md)
	VolumeExpansion = 26, // V1: every liquid at its 25 C volume
	SurfaceCapillarity = 27, // V3: no pull at a liquid's end along glass
	// (Stage 386) the instant reactions: every crystallization and dissolution a fast equilibrium (the bench's alone: the
	// simulation's lists; each reaction's own law over it, Lab's `law`), and a vessel's rates at its concentrations
	Instant = 28, // K1: crystals made and dissolved at once
	SaltEffect = 29, // K6: no salt effect on a rate in solution
	// (Stage 402)
	PistonLosses = 30, // W1: a frictionless plunger, its drag a thousandth (a reversible compression)
	ConductivityOnsager = 31, // S5: a liquid conducting at Kohlrausch's limit
	// (Stage 405) the readings' own (I1, kind "observation"): each an instrument's, a vessel's or a spectrophotometer's
	ReadingError = 32, // I1a: each instrument without its offset
	ReadingResolution = 33, // I1b: every digit
	ReadingLag = 34, // I1c: a vessel's thermometer at once
	ReadingTolerance = 35, // I1d: every mark and scale true
	ReadingWavelength = 36, // I1e: a spectrophotometer at its wavelength set
	ReadingHand = 37, // I1f: a hand's aim exact
	// (Stage 413) the model's: liquids incompressible (a thousandth of their compressibility)
	VolumeCompressibility = 38, // V2
	// (Stage 427) the model's: volumes add, no volume of mixing (each species its own molar volume at every strength)
	VolumeMixing = 39, // V4
	// (Stage 428) the model's: one pressure down a column, no head over a layer (a vessel's)
	PressureHead = 40, // V5
	// (Stage 444) a process's: no field pulls on what is dissolved (a vessel's)
	MixingSedimentation = 41, // M9
	// (Stage 468) a process's: a centrifuge's turning air warms nothing (a vessel's: a tube it holds)
	RotorWindage = 42, // W4
	// (Stage 509) a process's: a solid keeps one size, the mean of all its grains (a vessel's)
	KineticsSizes = 43, // K7
	// (Stage 514) a Bunsen's gas burned as it comes; off, its flame a body at one temperature
	BurnerGas = 44, // H11
	// (Stage 531) a Bunsen's flame's limits; off, it burns at its mouth whatever its stream
	BurnerLimits = 45, // H12
	// (Stage 560) a process's: two liquids that do not mix part at once, however they are stirred (a vessel's)
	MixingParting = 46, // M10
	// (Stage 538) a yellow flame's soot on what it heats; off, its glass stays clean
	BurnerSoot = 47, // H13
	// (Stage 605) a process's: a soap in the water lowers no tension and keeps no drops apart (a vessel's)
	MixingSoap = 48, // M11
	// (Stage 697) a process's: stirred, a vessel's layers blend as far as the work pays at once, in no time (a vessel's)
	MixingBlend = 49, // M12
	// (Stage 785) a process's: a membrane passes no water by its potential, as a porous divider (a vessel's)
	MixingOsmosis = 50, // M13
	// (Stage 1220) a process's: what the air of the room does to the person at the bench (the lab's own)
	SafetyAir = 51, // W5
};
inline constexpr size_t KNOBS = 52;
inline constexpr const char *KNOB_IDS[KNOBS] = { "loss.room", "stir.heat", "exchange.diffusion", "exchange.buoyancy", "pump.efficiency", "safety.burst",
	"kinetics.transport", "kinetics.nucleation", "kinetics.secondary", "kinetics.bubbling", "mixing.column", "mixing.diffusion", "mixing.jet",
	"mixing.settling", "mixing.sides", "wall.capacity", "wall.conduction", "wall.film", "boil.floor", "reaction.heat", "probe.capacity",
	"burner.losses", "burner.exhaust", "activity.electrolyte", "activity.liquids", "activity.born", "volume.expansion", "surface.capillarity", "kinetics.instant",
	"kinetics.salt_effect", "piston.losses", "conductivity.onsager", "reading.error", "reading.resolution", "reading.lag", "reading.tolerance", "reading.wavelength",
	"reading.hand", "volume.compressibility", "volume.mixing", "pressure.head", "mixing.sedimentation", "rotor.windage", "kinetics.sizes", "burner.gas", "burner.limits", "mixing.parting", "burner.soot", "mixing.soap", "mixing.blend", "mixing.osmosis", "safety.air" };
inline constexpr const char *id_of(Knob k) { return KNOB_IDS[static_cast<size_t>(k)]; }

// one entry of the catalogue
struct Def {
	std::string id, code, kind, when, acts_on, label, off;
};
const std::vector<Def> &catalogue();
// a knob's entry, or null
const Def *find(std::string_view id);
// (Stage 270) the panels' groups, by a knob's code's letter: heat (H), kinetics (K), mixing (M), mechanics (W), (Stage
// 362) the model (S; Stage 370: V), (Stage 405) the readings (I); a panel shows one at a time (ctest lab_tests.knobs.*:
// every knob in one)
inline constexpr size_t KNOB_GROUPS = 6;
inline constexpr const char *GROUP_IDS[KNOB_GROUPS] = { "heat", "kinetics", "mixing", "mechanics", "model", "readings" };
// (Stage 362, GAME_SPEC §13.19 "Model knobs") whether a knob is the model's: what a state means, the whole bench's
// (never an item's or an area's: FEATURE_KNOBS §3); (Stage 386) or a process the whole bench's alone (acts on the
// world: K1, the simulation's lists of reactions), taken as the model's are
bool is_model(const Def &d);
bool is_model(std::string_view id);
// its group's id, or "" for a code of no group
std::string group_of(const Def &d);

// (Stage 271) a preset: knobs set off together (R5 §5), each a knob's id; what it is for; what the design adds to it later
struct Preset {
	std::string id, label, purpose, note;
	std::vector<std::string> off;
};
const std::vector<Preset> &presets();
const Preset *find_preset(std::string_view id);
// the panels' tab for the presets, beside the groups'
inline constexpr const char *PRESETS_TAB = "presets";

// A setting: each knob set, by id, on or off (what is not in it is on). A bench's holds only those off; an item's its
// own over its bench's (GAME_SPEC §13.19)
using Settings = std::map<std::string, bool, std::less<>>;
// `{"id": bool, ...}` read into `out`: false where it is not an object of known ids and true or false, with why
bool read(const nlohmann::json &j, Settings &out, std::string &why);
nlohmann::json to_json(const Settings &s);

} // namespace lab::knobs
