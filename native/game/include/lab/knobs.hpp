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
};
inline constexpr size_t KNOBS = 6;
inline constexpr const char *KNOB_IDS[KNOBS] = { "loss.room", "stir.heat", "exchange.diffusion", "exchange.buoyancy", "pump.efficiency", "safety.burst" };
inline constexpr const char *id_of(Knob k) { return KNOB_IDS[static_cast<size_t>(k)]; }

// one entry of the catalogue
struct Def {
	std::string id, code, kind, when, acts_on, label, off;
};
const std::vector<Def> &catalogue();
// a knob's entry, or null
const Def *find(std::string_view id);

// A setting: each knob set, by id, on or off (what is not in it is on). A bench's holds only those off; an item's its
// own over its bench's (GAME_SPEC §13.19)
using Settings = std::map<std::string, bool, std::less<>>;
// `{"id": bool, ...}` read into `out`: false where it is not an object of known ids and true or false, with why
bool read(const nlohmann::json &j, Settings &out, std::string &why);
nlohmann::json to_json(const Settings &s);

} // namespace lab::knobs
