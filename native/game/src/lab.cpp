// Lab: opening a bench, the small API (advance, stamps, steps and ticks), the view; build_name, levels (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "kinds.hpp"
#include "schema_check.hpp"
#include "lab/label_types.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/grades.hpp"
#include "chem/math.hpp"

#include <algorithm>

namespace lab {

namespace {

// (Stage 1722) a text's length in characters (UTF-8 lead bytes), for a goal label's 40
size_t chars_of(const std::string &s) {
	size_t n = 0;
	for (const char c : s) {
		n += (static_cast<unsigned char>(c) & 0xc0u) != 0x80u ? 1 : 0;
	}
	return n;
}

// (Stage 830) the oxygen a kilogram of water holds under `pa` of it at `kelvin`, mol/kg: Henry's constant by the two species' own rows (GAME_SPEC §9)
double air_oxygen(const SpeciesTable &table, SpeciesId gas, SpeciesId dissolved, double kelvin, double pa) {
	const SpeciesDef &g = table.species(gas), &d = table.species(dissolved);
	const double cp = d.cp - g.cp, h = d.hf - g.hf + cp * (kelvin - T0), s = d.s0 - g.s0 + cp * chem::portable::log(kelvin / T0);
	return pa > 0.0 ? chem::portable::exp(-(h - kelvin * s) / (GAS_CONSTANT * kelvin)) * pa * 1e-5 : 0.0;
}

} // namespace

inline namespace lab_impl {

chem::CellMeta::Divider porous_divider(const chem::SpeciesTable &table, double kelvin) {
	const walls::Divider &d = walls::divider();
	return chem::CellMeta::Divider{ d.thickness_m, d.formation,
		walls::bed_conductivity(chem::solvent_at(table, kelvin).k, table.species(chem::builtin::glass).conductivity, d.porosity, walls::SPHERES) };
}

} // namespace lab_impl

// (Stage 110) a rod's loss to a still room's air by natural convection from its side, W/(m^2 K) (design: some 10 about a
// thin rod)

std::string build_name() {
	return std::string("chem-game-v2 ") + chem::SPEC_VERSION;
}

const char *level_name(Notice::Level level) {
	static const char *const NAMES[] = { "detail", "event", "warning", "danger" };
	return NAMES[static_cast<int>(level) & 3];
}

bool level_of(std::string_view name, Notice::Level &level) {
	for (int k = 0; k < 4; ++k) {
		if (name == level_name(static_cast<Notice::Level>(k))) {
			level = static_cast<Notice::Level>(k);
			return true;
		}
	}
	return false;
}

namespace {

// (Stage 1029) where a notice's count of how often it was told begins (" (N times)" at its end), or npos
size_t times_at(std::string_view says) {
	constexpr std::string_view TAIL = " times)";
	if (says.size() < TAIL.size() + 3 || says.substr(says.size() - TAIL.size()) != TAIL) {
		return std::string_view::npos;
	}
	size_t k = says.size() - TAIL.size();
	const size_t digits_end = k;
	while (k > 0 && says[k - 1] >= '0' && says[k - 1] <= '9') {
		--k;
	}
	return k < digits_end && k >= 2 && says[k - 1] == '(' && says[k - 2] == ' ' ? k - 2 : std::string_view::npos;
}

// (Stage 1245, GAME_SPEC §13.10) an item's "labels": a vessel's, each of a type an item may name, with its text of 1 to
// TEXT_MOST characters, and "right" only where its type asks
bool labels_from(const nlohmann::json &j, const std::string &kind, std::vector<VesselLabel> &out, std::string &why) {
	if (kind != "vessel" || !j.is_array()) {
		why = "\"labels\" are a list, on a vessel";
		return false;
	}
	for (const nlohmann::json &l : j) {
		if (!l.is_object() || !l.contains("type") || !l.at("type").is_string() || !l.contains("text") || !l.at("text").is_string()) {
			why = "a label has a \"type\" and a \"text\"";
			return false;
		}
		VesselLabel made{ l.at("type").get<std::string>(), l.at("text").get<std::string>(), false };
		const int at = labels::index_of(made.type);
		if (at < 0 || !labels::TYPES[static_cast<size_t>(at)].declared) {
			why = "a label of an unknown type \"" + made.type + "\": it is";
			for (const labels::Type &t : labels::TYPES) {
				if (t.declared) {
					why += " " + std::string(t.name);
				}
			}
			return false;
		}
		const auto characters = std::count_if(made.text.begin(), made.text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xc0) != 0x80; });
		if (characters < 1 || static_cast<size_t>(characters) > labels::TEXT_MOST) {
			why = "a label's text is 1 to " + std::to_string(labels::TEXT_MOST) + " characters";
			return false;
		}
		if (l.contains("right")) {
			if (!labels::TYPES[static_cast<size_t>(at)].asks || !l.at("right").is_boolean()) {
				why = "\"right\" is true or false, of a mystery label";
				return false;
			}
			made.right = l.at("right").get<bool>();
		}
		out.push_back(std::move(made));
	}
	return true;
}

} // namespace

std::string notice_kind(std::string_view says) {
	const size_t at = times_at(says);
	const std::string_view words = at == std::string_view::npos ? says : says.substr(0, at);
	std::string out;
	out.reserve(words.size());
	for (size_t k = 0; k < words.size(); ++k) {
		const char c = words[k];
		const bool digit = c >= '0' && c <= '9';
		// (a figure: its digits, and a point or sign within it, one '#')
		const bool within = (c == '.' || c == ',') && !out.empty() && out.back() == '#' && k + 1 < words.size() && words[k + 1] >= '0' && words[k + 1] <= '9';
		if (digit || within) {
			if (out.empty() || out.back() != '#') {
				out.push_back('#');
			}
			continue;
		}
		out.push_back(c);
	}
	return out;
}

int notice_times(std::string_view says) {
	const size_t at = times_at(says);
	if (at == std::string_view::npos) {
		return 1;
	}
	int n = 0;
	for (size_t k = at + 2; k < says.size() && says[k] >= '0' && says[k] <= '9'; ++k) {
		n = std::min(n * 10 + (says[k] - '0'), 1000000000);
	}
	return std::max(n, 1);
}

Lab::Lab(std::unique_ptr<Impl> impl) :
		impl_(std::move(impl)) {}
Lab::~Lab() = default;

// (Stage 522, GAME_SPEC §9 Sizes) a solid set out in several sizes, each so wide and so much of it by weight: its classes put
// in `into`, as the kernel keeps them (those alike one); why not, or nothing
static std::string sizes_set(CellState &into, const SpeciesTable &table, SpeciesId id, int64_t quanta, const json &spec) {
	const SpeciesDef &def = table.species(id);
	if (def.phase != Phase::Solid || def.wall) {
		return "only a solid is set out in sizes";
	}
	if (spec.contains("particles")) {
		return "how many particles it is in, or its sizes, not both";
	}
	const json &sizes = spec.at("sizes");
	if (!sizes.is_array() || sizes.empty() || sizes.size() > GRADES_MOST) {
		return "\"sizes\" is a list of one to " + std::to_string(GRADES_MOST) + " sizes";
	}
	double shares = 0.0;
	for (const json &size : sizes) {
		const double um = number(size, "um", 0.0), share = number(size, "share", 0.0);
		if (!(um > 0.0) || !(share > 0.0) || !(um < 1e5) || !(share < 1e9)) {
			return "each of its sizes is so many um across and a share of it, both more than none";
		}
		shares += share;
	}
	Grades classes;
	for (const json &size : sizes) {
		const double of = static_cast<double>(quanta) * number(size, "share", 0.0) / shares, m = number(size, "um", 0.0) * 1e-6;
		const double grain = 3.14159265358979323846 / 6.0 * m * m * m / (def.molar_volume * MOL_PER_QUANTUM), count = std::round(of / grain);
		classes.push_back({ id.index, count < 1.0 ? 1 : count < 1e17 ? static_cast<int64_t>(count) : static_cast<int64_t>(100000000000000000), of });
	}
	into.amount[static_cast<size_t>(id.index)] = quanta;
	put_grades(into, id, std::move(classes));
	return "";
}

// (Stage 148, GAME_SPEC §13, A lab's tables) what a lab is opened on, taken: its reactions copied in their order
auto Lab::Impl::take_tables(const Tables &given, std::string &why) -> bool {
	if (given.species == nullptr) {
		why = "a lab is opened on a species table";
		return false;
	}
	for (const Reaction &r : given.reactions) {
		if (r.table() != given.species) {
			why = "the reaction \"" + std::string(r.id()) + "\" is of another species table than the lab's";
			return false;
		}
	}
	if (!begins_as_builtin(*given.species, why)) { // (Stage 478: until roles name them, T-FND-4)
		return false;
	}
	own_table = opened_table = given.species;
	opened_model = given.model; // (Stage 1225)
	take_reactions(std::vector<Reaction>(given.reactions.begin(), given.reactions.end()));
	opened_reactions = own_reactions;
	for (const Reaction &r : opened_reactions) { // (Stage 425) the gases that settle on a cold wall, each with its solid there
		if (r.kinetics().walls) {
			SpeciesId vapour, solid;
			for (const Term &t : r.terms()) {
				(t.nu > 0 ? vapour : solid) = t.species;
			}
			deposits_of.resize(static_cast<size_t>(given.species->species_count()));
			for (const SpeciesId s : { vapour, solid }) {
				deposits_of[static_cast<size_t>(s.index)].push_back(static_cast<int32_t>(deposits.size()));
			}
			deposits.emplace_back(vapour, solid);
		}
	}
	return true;
}

Tables Lab::tables() const {
	return impl_->tables();
}

Tables Lab::model_tables() const {
	return impl_->run_tables();
}

std::unique_ptr<Lab> Lab::open(std::string_view bench_json, std::string &why) {
	return open(bench_json, why, builtin_tables());
}

std::unique_ptr<Lab> Lab::open(std::string_view bench_json, std::string &why, const Tables &tables) {
	// (Stage 143, GAME_SPEC §13.8) an author's bench: of its format, or refused before anything of it is read
	json bench;
	try {
		bench = json::parse(bench_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the bench is not JSON: ") + e.what();
		return nullptr;
	}
	const json format = bench.is_object() && bench.contains("format") ? bench.at("format") : json();
	if (format != "chem-bench/1" && format != "chem-bench/2") {
		why = "the bench's \"format\" is not \"chem-bench/2\" (or \"chem-bench/1\")";
		return nullptr;
	}
	if (!schema::check(bench, *schema::table("chem-bench/2"), why)) {
		why = "the bench's " + why;
		return nullptr;
	}
	return build(bench_json, why, tables);
}

std::unique_ptr<Lab> Lab::build(std::string_view bench_json, std::string &why, const Tables &tables) {
	json bench;
	try {
		bench = json::parse(bench_json, nullptr, true, true);
	} catch (const std::exception &e) {
		why = std::string("the bench is not JSON: ") + e.what();
		return nullptr;
	}
	const std::string format = bench.is_object() ? bench.value("format", "") : "";
	if (format != "chem-bench/1" && format != "chem-bench/2") {
		why = "the bench's \"format\" is not \"chem-bench/2\" (or \"chem-bench/1\")";
		return nullptr;
	}
	// chem-bench/1: a grid of cells, every item on one; /2: squares, an item on a footprint of them
	const bool squares = format == "chem-bench/2";
	auto impl = std::make_unique<Impl>();
	if (!impl->take_tables(tables, why)) { // (Stage 148)
		return nullptr;
	}
	if (!squares) {
		impl->cols = 12;
		impl->rows = 4;
	}
	// (Stage 362, GAME_SPEC §13.19 "Model knobs") the bench's model knobs off: its world built, and settled, on their
	// model's tables (what `knobs` reads below holds them)
	if (bench.contains("laws")) { // (Stage 386, GAME_SPEC §7) each reaction's law where the bench sets it, as `law` sets it
		const json &laws = bench.at("laws");
		for (auto it = laws.is_object() ? laws.begin() : laws.end(); it != laws.end(); ++it) {
			const std::string bad = "the bench's \"laws\": \"" + it.key() + "\" is no reaction of its tables given \"rated\", \"instant\" or \"inert\"";
			const std::optional<Lab::Impl::Law> law = it->is_string() ? Lab::Impl::law_of(it->get<std::string>()) : std::nullopt;
			const auto r = std::find_if(impl->opened_reactions.begin(), impl->opened_reactions.end(), [&](const Reaction &one) { return one.id() == it.key(); });
			if (!law || r == impl->opened_reactions.end() ||
				(*law == Lab::Impl::Law::Rated && (r->kinetics().law == chem::Kinetics::Law::Equilibrium || r->kinetics().law == chem::Kinetics::Law::None))) {
				why = bad;
				return nullptr;
			}
			impl->laws[it.key()] = *law;
		}
	}
	{
		const json k = bench.contains("knobs") && bench.at("knobs").is_object() ? bench.at("knobs") : json::object();
		const auto off = [&](const char *id) { return k.contains(id) && k.at(id).is_boolean() && !k.at(id).get<bool>(); };
		impl->retable(Lab::Impl::ideal_parts(off), off(knobs::id_of(knobs::Knob::Instant)));
	}
	const SpeciesTable &table = impl->table();
	World::Builder b(table);
	bool ok = true;
	const auto amount = [&ok](double mol) {
		bool fits = false;
		const Amount a = amount_from_mol(mol, fits);
		ok = ok && fits;
		return a;
	};
	try {
		const json &room = bench.at("room");
		const double room_kelvin = room.at("celsius").get<double>() + 273.15;
		// (Stage 101, GAME_SPEC §6, The room's pressure) where the laboratory is: its room's pressure, fixed (`kpa`; one
		// atmosphere unless the bench says)
		const double room_pa = number(room, "kpa", P_ATMOSPHERE / 1000.0) * 1000.0;
		if (!(room_pa >= 1.0e3 && room_pa <= 1.0e6)) {
			why = "a room's kpa is from 1 to 1000";
			return nullptr;
		}
		b.set_room_pressure(room_pa);
		impl->room = b.add_reservoir("room", room_kelvin);
		impl->air = b.add_cell("air");
		const double air_mol = number(room, "air_mol", 1000.0);
		// (Stage 65) the room's carbon dioxide, a share of its air by moles (`co2_ppm`): today's atmosphere's unless a
		// bench says otherwise (0: none)
		const double co2 = number(room, "co2_ppm", ROOM_CO2_PPM) * 1e-6;
		if (!(co2 >= 0.0 && co2 <= 0.5)) { // (Stage 770: to half its air, a room a flame goes out in)
			why = "a room's co2_ppm is from 0 to 500000";
			return nullptr;
		}
		// (Stage 256, GAME_SPEC §6, The room's water) its air's water vapour, a share of it by moles: the relative
		// humidity (`humidity_pct`; ROOM_HUMIDITY_PCT unless the bench says, 0: dry) of the table's own saturation at the
		// room's temperature, under its pressure
		const double humidity = number(room, "humidity_pct", ROOM_HUMIDITY_PCT) / 100.0;
		if (!(humidity >= 0.0 && humidity <= 1.0)) {
			why = "a room's humidity_pct is from 0 to 100";
			return nullptr;
		}
		const double vapour = humidity * bubbles::saturation_pressure(room_kelvin, &table) / room_pa;
		if (!(vapour < 0.5)) {
			why = "a room's water vapour would be half its air or more: too hot a room for its pressure";
			return nullptr;
		}
		// air of its nitrogen, oxygen and carbon dioxide (none: the two alone, as they always were) and its water vapour
		// (Stage 256), added to what the cell holds of each already (`held`: a bench's own carbon dioxide in a vessel,
		// its quanta by species)
		const auto air_of = [&](CellId cell, double mol, const std::map<int32_t, int64_t> *held = nullptr) {
			const auto with = [&](SpeciesId s, double air_mol) {
				int64_t base = 0;
				if (held != nullptr) {
					const auto found = held->find(s.index);
					base = found == held->end() ? 0 : found->second;
				}
				b.set_amount(cell, s, Amount{ base + amount(air_mol).quanta });
			};
			const double dry = (1.0 - vapour) * mol;
			if (co2 > 0.0) {
				with(builtin::nitrogen, 0.79 * (1.0 - co2) * dry);
				with(builtin::oxygen, 0.21 * (1.0 - co2) * dry);
				with(builtin::carbon_dioxide, co2 * dry);
			} else {
				with(builtin::nitrogen, 0.79 * dry);
				with(builtin::oxygen, 0.21 * dry);
			}
			if (vapour > 0.0) {
				with(builtin::steam, vapour * mol);
			}
		};
		air_of(impl->air, air_mol);
		b.set_temperature(impl->air, room_kelvin);
		b.add_edge(impl->air, impl->room, PHASES_NONE, 1000.0);

		if (bench.contains("readings")) { // (Stage 50)
			const json &r = bench.at("readings");
			if (!r.is_string() || (r.get<std::string>() != "truth" && r.get<std::string>() != "instruments")) {
				why = "a bench's readings are \"truth\" or \"instruments\"";
				return nullptr;
			}
			impl->instruments = r.get<std::string>() == "instruments";
		}
		if (bench.contains("products_hidden")) { // (Stage 1367, §13.24) a puzzle's: its signs hide what forms
			if (!bench.at("products_hidden").is_boolean()) {
				why = "a bench's products_hidden is true or false";
				return nullptr;
			}
			impl->products_hidden = bench.at("products_hidden").get<bool>();
		}
		if (bench.contains("seed")) {
			if (!bench.at("seed").is_number_unsigned()) {
				why = "a bench's seed is a whole number, 0 or more";
				return nullptr;
			}
			impl->seed = bench.at("seed").get<uint64_t>();
		}
		if (bench.contains("knobs")) { // (Stage 269, GAME_SPEC §13.19) only those off are kept: on is every knob's default
			knobs::Settings set;
			if (!knobs::read(bench.at("knobs"), set, why)) {
				why = "the bench's " + why;
				return nullptr;
			}
			for (const auto &[id, on] : set) {
				if (!on) {
					impl->knobs[id] = false;
				}
			}
		}
		if (bench.contains("limits")) { // (Stage 214, GAME_SPEC §13.10) what the files it is opened from keep from view
			if (!limits_from(bench.at("limits"), impl->limits, why)) {
				return nullptr;
			}
			impl->instruments = impl->instruments || impl->limits.instruments; // (a file's readings, as the bench's own)
		}
		// (Stage 1550) the safety gear this bench ASKS at a hazardous hold (hold_asks). What may be worn is not its to say
		// (Stage 1957): all four pieces can be, on every bench.
		if (bench.contains("gear")) {
			for (const auto &g : bench.at("gear")) {
				if (g.is_string()) {
					impl->gear.insert(g.get<std::string>());
				}
			}
		}
		if (bench.contains("grid")) {
			impl->cols = bench.at("grid").at(0).get<int>();
			impl->rows = bench.at("grid").at(1).get<int>();
			if (impl->cols < 1 || impl->rows < 1) {
				why = "the bench's grid has at least one column and one row";
				return nullptr;
			}
		}
		if (bench.contains("areas")) { // (Stage 360, GAME_SPEC §13.19) its areas, each as the command `area` makes it
			for (const json &a : bench.at("areas")) {
				if (!impl->cmd_area(a, why)) {
					why = "the bench's area: " + why;
					return nullptr;
				}
			}
		}
		for (const json &j : bench.at("items")) {
			Item item;
			item.id = j.at("id").get<std::string>();
			// unique among the items, and among the supplies; (Stage 220, GAME_SPEC §13.11) an item may bear a supply's
			// name, as the first copy taken out of it does (a lab written back as items)
			if (item.id.empty() || (j.contains("at") ? impl->find(item.id) >= 0 : impl->find_supply(item.id) >= 0)) {
				why = "an item's id is empty or used twice: \"" + item.id + "\"";
				return nullptr;
			}
			const std::string kind = j.at("kind").get<std::string>();
			if (!j.contains("at")) {
				// a supply (GAME_SPEC §13, Stage 61): a template, made below in a world of its own, no part of this one
				const auto &only = impl->limits.supplies; // (Stage 214) a file's limits: the cabinet only these
				if (only && std::find(only->begin(), only->end(), item.id) == only->end()) {
					continue;
				}
				Impl::Supply s;
				s.id = item.id;
				s.spec = j;
				if (j.contains("stock")) { // (Stage 1206) how many copies the bench gives
					if (!j.at("stock").is_number_integer() || j.at("stock").get<int64_t>() < 0 || j.at("stock").get<int64_t>() > 1000000) {
						why = "the supply \"" + item.id + "\": a stock is a whole number of copies, 0 or more";
						return nullptr;
					}
					s.stock = j.at("stock").get<int>();
					s.spec.erase("stock"); // (its template is a bench of one thing on a square)
				}
				impl->supplies.push_back(std::move(s));
				continue;
			}
			if (squares) {
				default_size(kind, number(j, "volume_ml", 0.0), j.contains("coolant"), item.w, item.h, j.value("glassware", ""));
			}
			if (squares && j.contains("size")) {
				item.w = j.at("size").at(0).get<int>();
				item.h = j.at("size").at(1).get<int>();
				if (item.w < 1 || item.h < 1) {
					why = "item \"" + item.id + "\": a size is at least one square each way";
					return nullptr;
				}
			}
			if (j.contains("at")) {
				item.place = Place::Bench;
				item.col = j.at("at").at(0).get<int>();
				item.row = j.at("at").at(1).get<int>();
				if (kind == "water_tap") { // (Stage 1386) a bench from before: its spout where it was
					item.col += j.value("hangs", false) ? 0 : Impl::tap_shift_squares();
					item.hangs = true;
				}
				if (!impl->on_grid(item.col, item.row, item.w, item.h) || (kind != "mark" && impl->standing_in(item.col, item.row, item.w, item.h) >= 0)) { // (Stage 1559: anything may stand over a mark, listed before it or after)
					why = "item \"" + item.id + "\" stands off the bench's grid, or where something else stands";
					return nullptr;
				}
			}
			if (j.contains("knobs")) { // (Stage 269, GAME_SPEC §13.19) its own, over its bench's: one on where the bench's is too, left out
				knobs::Settings set;
				if (!knobs::read(j.at("knobs"), set, why)) {
					why = "item \"" + item.id + "\": " + why;
					return nullptr;
				}
				for (const auto &[id, on] : set) {
					if (knobs::is_model(id)) { // (Stage 362) the model's knobs are the bench's alone
						why = "item \"" + item.id + "\": the knob \"" + id + "\" is the model's, the whole bench's: not an item's";
						return nullptr;
					}
					if (!on || impl->off_anywhere(id)) { // (Stage 360: an area's off too)
						item.knobs[id] = on;
					}
				}
			}
			// (Stage 71) a vessel brought at a temperature of its own (a jar of ice from the freezer): its contents and its
			// glass at it, the room's otherwise
			const double item_kelvin = kind == "vessel" && j.contains("celsius") ? j.at("celsius").get<double>() + 273.15 : room_kelvin;
			if (!(item_kelvin > 0.0) || !(item_kelvin < 5000.0)) {
				why = "item \"" + item.id + "\": its temperature is above absolute zero";
				return nullptr;
			}
			if (kind == "lamp") {
				// (Stage 85) a discharge lamp: a burner that heats nothing (at the room's temperature, no conductance), its
				// valve its power, its light its gas's lines (lab/lamps.hpp)
				const std::string gas = j.value("gas", std::string());
				if (!lamps::has(gas)) {
					why = "item \"" + item.id + "\": a lamp's gas is one data/lamps.json has lines for (H, He, Hg, Ne)";
					return nullptr;
				}
				item.kind = Kind::Burner;
				item.lamp = gas;
				item.cell = b.add_reservoir(item.id, room_kelvin);
				item.full = 0.0;
				item.valve = j.value("on", false) ? 1.0 : 0.0;
				impl->items.push_back(item);
				continue;
			}
			if (kind == "oven") {
				// (Stage 85) a drying oven: a reservoir at its temperature and its conductance to what stands in it, no flame
				item.kind = Kind::Burner;
				item.oven = true;
				item.cell = b.add_reservoir(item.id, j.value("celsius", 110.0) + 273.15);
				item.full = j.value("conductance", 0.3);
				item.valve = j.value("on", true) ? 1.0 : 0.0;
				impl->items.push_back(item);
				continue;
			}
			if (kind == "spirit_burner") {
				// (Stage 124) a spirit burner: its flame's zone, its wick's top and its bottle, rigid cells at the room's
				// temperature (the zone and the wick's top of the room's air, the bottle its fuel and the air over it), and
				// their edges (lab/flame.hpp); unlit, its wick fed nothing
				// (Stage 587) its fuel: ethanol unless named (a liquid the data gives a spirit burner's burning); its wick's height
				const std::string fuel_name = j.value("fuel", std::string("ethanol"));
				const flame::Spirit *of = flame::spirit_of(fuel_name);
				const SpeciesId liquid = table.find(fuel_name);
				if (of == nullptr || liquid.index < 0 || table.species(liquid).phase != Phase::Liquid) {
					why = "item \"" + item.id + "\": a spirit burner's fuel is ethanol, methanol or isopropanol";
					return nullptr;
				}
				const flame::Spirit &s = *of;
				item.spirit.fuel_name = fuel_name == "ethanol" ? std::string() : fuel_name;
				if (j.contains("wick_mm")) {
					item.spirit.wick_mm = number(j, "wick_mm", s.wick_mm);
					if (!(item.spirit.wick_mm >= s.wick_least_mm && item.spirit.wick_mm <= s.wick_most_mm)) {
						why = "item \"" + item.id + "\": a spirit burner's wick_mm is from " + std::to_string(static_cast<int>(s.wick_least_mm)) + " to " + std::to_string(static_cast<int>(s.wick_most_mm));
						return nullptr;
					}
				}
				const double fuel_mol = number(j, "fuel_g", 30.0) / (static_cast<double>(table.molar_mass_ug(liquid)) * 1e-6);
				const double fuel_m3 = fuel_mol * table.species(liquid).molar_volume;
				if (!(fuel_mol >= 0.0) || !(fuel_m3 < 0.9 * s.bottle_volume)) {
					why = "item \"" + item.id + "\": a spirit burner's fuel_g fits its bottle (" + std::to_string(static_cast<int>(0.9 * s.bottle_volume / table.species(liquid).molar_volume * static_cast<double>(table.molar_mass_ug(liquid)) * 1e-6)) + " g at most)";
					return nullptr;
				}
				const auto air_in = [&](double m3) { return room_pa * m3 / (GAS_CONSTANT * room_kelvin); };
				item.kind = Kind::Burner;
				item.spirit.on = true;
				item.spirit.glass_g = number(j, "glass_g", s.glass_g);
				item.spirit.radiant_fraction = number(j, "radiant_fraction", s.radiant_fraction);
				item.cell = b.add_rigid_cell(item.id, s.zone_volume);
				air_of(item.cell, air_in(s.zone_volume));
				b.set_temperature(item.cell, room_kelvin);
				item.spirit.wick = b.add_rigid_cell(item.id + ".wick", s.wick_volume);
				air_of(item.spirit.wick, air_in(s.wick_volume));
				b.set_temperature(item.spirit.wick, room_kelvin);
				item.spirit.fuel = b.add_rigid_cell(item.id + ".fuel", s.bottle_volume);
				b.set_amount(item.spirit.fuel, liquid, amount(fuel_mol));
				air_of(item.spirit.fuel, air_in(s.bottle_volume - fuel_m3));
				b.set_temperature(item.spirit.fuel, room_kelvin);
				Edge air;
				air.a = item.cell;
				air.b = impl->air;
				air.phases = PHASES_GAS;
				air.exchange = s.air_exchange;
				item.spirit.air = b.add_edge_as(air);
				item.spirit.plume = b.add_edge(item.cell, impl->air, PHASES_NONE, s.plume_mol_s * impl->plume_cp());
				item.spirit.radiates = b.add_edge(item.cell, impl->room, PHASES_NONE, 0.0);
				b.add_edge(item.spirit.wick, item.cell, PHASES_GAS, s.wick_w_k); // its vapour into the zone; the zone's heat boils it
				// (Stage 483) its zone and its wick's top are what its fuel passes through, the wick fed its step's fuel at
				// once and the zone taking it as vapour: what they hold as a step ends is the flow of the steps, a state of
				// the step's length (a wick 739 K at steps of 1/240 s, 594 K at 1/60 s), not of their own. The step's guide
				// does not measure them (CellMeta::passing); what they heat and what they burn it does
				b.set_passing(item.cell);
				b.set_passing(item.spirit.wick);
				b.add_edge(item.spirit.fuel, impl->air, PHASES_GAS); // the bottle's vent
				Edge feed;
				feed.a = item.spirit.fuel;
				feed.b = item.spirit.wick;
				feed.drain = true;
				feed.rate = 0.0;
				item.spirit.feed = b.add_edge_as(feed);
				impl->items.push_back(item);
				continue;
			}
			if (kind == "burner") {
				item.kind = Kind::Burner;
				item.full = j.at("conductance").get<double>();
				// (Stage 514) its flame's zone, its main's gas and what its flame is with its gas's burning off (H11), each
				// joined as GasFed says; its feed shut until its valve opens
				// (Stage 565) its make: a Bunsen on the bench's gas main, or a cartridge burner on its can of liquid fuel
				const std::string made = j.value("make", std::string("bunsen"));
				const flame::Bunsen *of = flame::gas_burner(made);
				if (of == nullptr) {
					why = "item \"" + item.id + "\": a burner's make is bunsen, cartridge or meker";
					return nullptr;
				}
				const flame::Bunsen &make = *of;
				item.gas.make = made == "bunsen" ? std::string() : made;
				item.gas.on = true;
				item.gas.ml_min = number(j, "gas_ml_min", make.gas_ml_min);
				if (!(item.gas.ml_min > 0.0) || item.gas.ml_min > 1e5) {
					why = "item \"" + item.id + "\": a burner's gas_ml_min is more than nothing, 100000 at most";
					return nullptr;
				}
				item.collar = number(j, "collar", -1.0); // (Stage 523)
				if (j.contains("collar") && !(item.collar >= 0.0 && item.collar <= 1.0)) {
					why = "item \"" + item.id + "\": a burner's collar is from 0 to 1";
					return nullptr;
				}
				item.safety.fitted = j.value("safety", false); // (Stage 608) a flame-failure device: its tip at the room's temperature
				item.safety.tip_k = room_kelvin;
				item.cell = b.add_cell(item.id);
				air_of(item.cell, make.zone_mol);
				b.set_temperature(item.cell, room_kelvin);
				b.set_passing(item.cell); // (what it holds as a step ends is its flow's, as a spirit burner's zone)
				if (!(make.can_volume > 0.0)) { // (on the bench's gas main: a Bunsen's, Stage 595 a Meker's)
					item.gas.main = b.add_cell(item.id + ".main");
					b.set_amount(item.gas.main, builtin::methane, amount(make.main_mol));
				} else {
					// (Stage 565) a cartridge: a rigid can of its fuel's liquid and its vapour over it, at the pressure the
					// liquid's vapour has at the room's temperature (its first steps make it so), its heat to the room's air
					const SpeciesId gas = flame::fuel_gas(table, make.fuel), liquid = gas.index >= 0 ? table.liquid_of(gas) : SpeciesId{};
					if (liquid.index < 0) {
						why = "item \"" + item.id + "\": a cartridge's fuel " + make.fuel + " has no liquid in the species table";
						return nullptr;
					}
					const double fuel_mol = number(j, "fuel_g", make.fuel_g) / (static_cast<double>(table.molar_mass_ug(liquid)) * 1e-6);
					const double fuel_m3 = fuel_mol * table.species(liquid).molar_volume;
					if (!(fuel_mol >= 0.0) || !(fuel_m3 < 0.9 * make.can_volume)) {
						why = "item \"" + item.id + "\": a cartridge's fuel_g fits its can (" + std::to_string(static_cast<int>(0.9 * make.can_volume / table.species(liquid).molar_volume * static_cast<double>(table.molar_mass_ug(liquid)) * 1e-6)) + " g at most)";
						return nullptr;
					}
					item.gas.main = b.add_rigid_cell(item.id + ".main", make.can_volume);
					b.set_amount(item.gas.main, liquid, amount(fuel_mol));
					b.set_amount(item.gas.main, gas, amount((make.rated_pa + room_pa) * (make.can_volume - fuel_m3) / (GAS_CONSTANT * room_kelvin)));
					b.add_edge(item.gas.main, impl->air, PHASES_NONE, make.can_w_k);
				}
				b.set_temperature(item.gas.main, room_kelvin);
				item.gas.ideal = b.add_reservoir(item.id + ".ideal", j.at("celsius").get<double>() + 273.15);
				item.gas.air = b.add_edge(item.cell, impl->air, PHASES_GAS);
				item.gas.plume = b.add_edge(item.cell, impl->air, PHASES_NONE, 0.0);
				item.gas.radiates = b.add_edge(item.cell, impl->room, PHASES_NONE, 0.0);
				Edge feed;
				feed.a = item.gas.main;
				feed.b = item.cell;
				feed.phases = PHASES_NONE;
				feed.feeds = true;
				feed.feed_air = item.gas.air.index;
				item.gas.feed = b.add_edge_as(feed);
				impl->items.push_back(item);
				continue;
			}
			if (const KindDef *k = kind_def(kind); k != nullptr && k->build != nullptr) {
				// (Stage 182) a kind written as its components: built by its entry (Stage 184: the viewer, a camera, a
				// balance, a spectrophotometer too)
				item.kind = k->kind;
				KindBuild with{ b, table, room_kelvin };
				if (!k->build(*impl, j, item, with, why)) {
					return nullptr;
				}
				impl->items.push_back(item);
				continue;
			}
			if (kind != "vessel" && kind != "balloon" && kind != "stopper") {
				why = "item \"" + item.id + "\": a kind is vessel, balloon, stopper, burner, viewer, thermal, balance, spectrophotometer, electrode, multimeter, supply, led, resistor, rack, centrifuge, refractometer, density_meter, black_card or water_tap";
				return nullptr;
			}
			if (j.contains("label") && !j.at("label").is_string()) {
				why = "item \"" + item.id + "\": a label is text";
				return nullptr;
			}
			if (j.contains("stock")) { // (Stage 1206) a stock is a supply's
				why = "item \"" + item.id + "\": a stock is a supply's (a thing with no square)";
				return nullptr;
			}
			item.label = j.value("label", ""); // what it is called on its glass (Stage 50)
			if (j.contains("labels") && !labels_from(j.at("labels"), kind, item.labels, why)) { // (Stage 1245)
				why = "item \"" + item.id + "\": " + why;
				return nullptr;
			}
			if (j.contains("clamped") && (!j.at("clamped").is_boolean() || !j.contains("at"))) { // (Stage 1199)
				why = "item \"" + item.id + "\": \"clamped\" is true or false, of a thing on the bench";
				return nullptr;
			}
			item.clamped = j.value("clamped", false);
			item.kind = kind == "vessel" ? Kind::Vessel : kind == "stopper" ? Kind::Stopper : Kind::Bag;
			item.hold_n = item.kind == Kind::Stopper ? number(j, "hold_n", 30.0) : 0.0;
			item.bore_mm = item.kind == Kind::Stopper ? number(j, "bore_mm", 0.0) : 0.0; // (Stage 108)
			item.bore_length_mm = item.kind == Kind::Stopper ? number(j, "bore_length_mm", 30.0) : 0.0;
			item.lid_mm = item.kind == Kind::Stopper ? number(j, "lid_mm", 0.0) : 0.0; // (Stage 111)
			if (!(item.lid_mm >= 0.0)) {
				why = "item \"" + item.id + "\": a lid's width is not negative";
				return nullptr;
			}
			if (!(item.bore_mm >= 0.0) || (item.bore_mm > 0.0 && !(item.bore_length_mm > 0.0))) {
				why = "item \"" + item.id + "\": a stopper's bore and its length are not negative, a bore's length over nought";
				return nullptr;
			}
			item.capacity = item.kind == Kind::Bag ? number(j, "capacity_ml", 3000.0) * 1e-6 : 0.0;
			double volume = item.kind == Kind::Vessel ? j.at("volume_ml").get<double>() * 1e-6 : 0.0;
			item.nominal_ml = item.kind == Kind::Vessel ? j.at("volume_ml").get<double>() : 0.0;
			const glass::Vessel *made = nullptr;
			if (item.kind == Kind::Vessel && j.contains("glassware")) {
				// GAME_SPEC §12.3, Stage 24: its standard's shape, and what that shape holds to the brim (Stage 68:
				// each shape made once a process, as the view's own glass::find has it)
				item.glassware = j.at("glassware").get<std::string>();
				made = glass::find(item.glassware, item.nominal_ml);
				if (made == nullptr) {
					std::string no;
					glass::make(item.glassware, item.nominal_ml, no); // why it is not
					why = "item \"" + item.id + "\": " + no;
					return nullptr;
				}
				if (j.contains("wall_mm") || j.contains("floor_mm")) {
					why = "item \"" + item.id + "\": its glassware gives its wall and floor";
					return nullptr;
				}
				volume = made->capacity() * 1e-6;
				// (Stage 900) a membrane tied over its mouth, by its name (data/walls.json's membranes)
				if (j.contains("membrane")) {
					item.membrane = j.at("membrane").is_string() ? j.at("membrane").get<std::string>() : std::string();
					if (walls::membrane(item.membrane) == nullptr || made->syringe || made->thermometer || made->chamber || made->outlet || j.contains("sides")) {
						why = "item \"" + item.id + "\": no membrane is named " + j.at("membrane").dump() + ", or it is tied over no plain glassware's mouth";
						return nullptr;
					}
				}
				if (made->thermometer) {
					// (Stage 100) a thermometer: its bulb as its glass is at its temperature, and brim-full of mercury
					if (j.contains("contents") || j.contains("layers") || j.contains("sides") || j.contains("one_of")) {
						why = "item \"" + item.id + "\": a thermometer comes filled";
						return nullptr;
					}
					volume = impl->bulb_m3(*made, item_kelvin);
				}
				if (made->syringe) {
					// (Stage 79) a gas syringe: its column up to its plunger, which stands as the bench says (mL on its scale)
					const double ml = number(j, "plunger_ml", 0.0);
					if (!(ml >= 0.0 && ml <= made->nominal_ml)) {
						why = "item \"" + item.id + "\": its plunger stands from 0 to " + text_of("%.0f mL", made->nominal_ml);
						return nullptr;
					}
					volume = (made->volume_below(made->plunger_least) + ml) * 1e-6;
					item.screwed = j.value("capped", false); // its nozzle capped
					// (Stage 780) a pinhole plate on its nozzle, and a weight on its plunger
					item.pinhole = j.value("pinhole", std::string());
					item.weight_g = number(j, "weight_g", 0.0);
					if (!item.pinhole.empty() && glass::pinhole(item.pinhole) == nullptr) {
						why = "item \"" + item.id + "\": no pinhole \"" + item.pinhole + "\" (data/glassware.json: pinholes)";
						return nullptr;
					}
					if (!(item.weight_g >= 0.0 && item.weight_g <= 1.0e5)) {
						why = "item \"" + item.id + "\": its plunger's weight is from 0 to 100 kg";
						return nullptr;
					}
				}
				if (made->chamber) {
					item.screwed = j.value("capped", false); // (Stage 101) a bell jar's stopcock shut
				}
			}
			item.cell = item.kind == Kind::Vessel ? b.add_rigid_cell(item.id, volume) : b.add_cell(item.id);
			std::vector<CellId> built; // its column's layers, as many as its bench lists (Stage 47)
			std::vector<CellId> sided_left, sided_right; // (Stage 112) a split one's sides
			if (made) {
				// its column: no layer until it is layered (they are made as it needs them); its cross-section its floor's
				const double r = made->radius_inside(made->floor + 1e-3) * 1e-2;
				b.set_column(item.cell, 3.14159265358979323846 * r * r, made->syringe || made->thermometer ? volume : 0.0);
				// its shape (Stage 51): the inside's volume at heights over its floor, to its brim (a conical flask
				// narrows as it rises)
				constexpr int POINTS = 64;
				const double rise_cm = (made->height - made->floor) / (POINTS - 1);
				std::vector<double> shape(POINTS);
				for (int k = 0; k < POINTS; ++k) {
					shape[static_cast<size_t>(k)] = made->volume_below(made->floor + k * rise_cm) * 1e-6;
				}
				b.set_column_shape(item.cell, rise_cm * 1e-2, std::move(shape));
				if (j.contains("layers") && j.at("layers").is_array()) {
					CellId over = item.cell;
					for (size_t k = 1; k < j.at("layers").size(); ++k) {
						const CellId layer = b.add_layer_cell(item.id + ".layer" + std::to_string(k));
						b.add_column_edge(layer, over);
						built.push_back(layer);
						over = layer;
					}
				}
				// (Stage 112, GAME_SPEC §6, Side by side) set out split: a left and a right column under its top, the left's
				// share of the cross-section, each side's layers from the top down; held apart, or one again once alike
				if (j.contains("sides")) {
					const json &sides = j.at("sides");
					const double share = sides.is_object() ? number(sides, "share", 0.5) : 0.0;
					if (!sides.is_object() || j.contains("layers") || !(share > 0.0 && share < 1.0) || made->syringe) {
						why = "item \"" + item.id + "\": its sides are {share (0 to 1, the left's), left and right (what each layer of each holds, from the top down)}, and no layers beside";
						return nullptr;
					}
					for (int side = 0; side < 2; ++side) {
						const char *name = side == 0 ? "left" : "right";
						if (!sides.contains(name) || !sides.at(name).is_array() || sides.at(name).empty()) {
							why = "item \"" + item.id + "\": its " + name + " side is a list of what each of its layers holds, from the top down";
							return nullptr;
						}
						CellId over = item.cell;
						for (size_t k = 0; k < sides.at(name).size(); ++k) {
							const CellId layer = b.add_layer_cell(item.id + "." + name + std::to_string(k + 1));
							b.add_column_edge(layer, over);
							// (a porous divider between them, or (Stage 785) a membrane by its name: held apart)
							const walls::Membrane *membrane = sides.contains("membrane") ? walls::membrane(sides.at("membrane").get<std::string>()) : nullptr;
							if (sides.contains("membrane") && membrane == nullptr) {
								why = "item \"" + item.id + "\": no membrane is named " + sides.at("membrane").dump();
								return nullptr;
							}
							const bool divided = sides.value("divider", false) || membrane != nullptr;
							b.set_side(layer, side == 0 ? share : 1.0 - share, static_cast<uint8_t>(side), sides.value("held", false) || divided);
							if (divided) {
								b.set_divider(layer, membrane != nullptr ? membrane_divider(table, room_kelvin, *membrane) : porous_divider(table, room_kelvin));
							}
							built.push_back(layer);
							(side == 0 ? sided_left : sided_right).push_back(layer);
							over = layer;
						}
					}
				}
			}
			const SpeciesId wall = table.find(j.at("wall").get<std::string>());
			if (!table.has(wall) || !table.species(wall).wall) {
				why = "item \"" + item.id + "\": its wall is not a wall species";
				return nullptr;
			}
			const double wall_mol = j.at("wall_g").get<double>() / (static_cast<double>(table.molar_mass_ug(wall)) * 1e-6);
			if (made && item.kind == Kind::Vessel) {
				// its wall as rings (Stage 53): each its share of the glass by the glass it holds, its share of the loss to
				// the room by the outside it has; along the wall, conduction through the glass between their middles;
				// and each to every cell of its column, by what it touches there (its conductances set every step).
				// (Stage 591, GAME_SPEC §6 "The wall") Three: its floor, its wet wall and its dry wall, split at its liquid's
				// level (built dry: the first step moves the glass to the level, set_walls)
				const std::vector<walls::Ring> rings = walls::rings_at(*made, made->floor);
				double glass = 0.0, outside = 0.0;
				for (const walls::Ring &r : rings) {
					glass += r.glass_cm3;
					outside += r.outside_cm2;
				}
				const double conductivity = table.species(wall).conductivity;
				// (Stage 53) a wall of a known conductivity and emittance loses by its own outside, set each step; one
				// without either keeps the bench's loss, shared by the outsides
				const bool own = owns_outside(table.species(wall), room_kelvin);
				if (own && j.contains("loss")) {
					why = "item \"" + item.id + "\": its " + std::string(table.species(wall).id) + " loses to the room by its own outside (Stage 53): no \"loss\"";
					return nullptr;
				}
				const double loss = number(j, "loss", 0.5);
				for (size_t k = 0; k < rings.size(); ++k) {
					const CellId ring = b.add_cell(item.id + (k == 0 ? std::string(".floor") : (k == 1 ? std::string(".wet") : std::string(".dry"))));
					b.set_amount(ring, wall, amount(wall_mol * rings[k].glass_cm3 / glass)).set_temperature(ring, item_kelvin);
					item.outside.push_back(b.add_edge(ring, impl->room, PHASES_NONE, own ? outside_of(rings[k], *made, table.species(wall), room_kelvin, room_kelvin) : loss * rings[k].outside_cm2 / outside));
					if (k > 0 && conductivity > 0.0) {
						const double dz = 0.5 * ((rings[k].to - rings[k].from) + (rings[k - 1].to - rings[k - 1].from)) * 1e-2;
						b.add_edge(item.rings.back(), ring, PHASES_NONE, conductivity * rings[k - 1].across_cm2 * 1e-4 / dz);
					}
					item.rings.push_back(ring);
				}
				std::vector<CellId> column{ item.cell };
				column.insert(column.end(), built.begin(), built.end());
				for (size_t k = 0; k < item.rings.size(); ++k) {
					for (const CellId c : column) {
						item.contacts.push_back(Item::Contact{ k, c, b.add_edge(item.rings[k], c, PHASES_NONE, 0.0) });
					}
				}
			} else {
				b.set_amount(item.cell, wall, amount(wall_mol));
			}
			item.wall_mm = made ? made->wall * 10.0 : number(j, "wall_mm", 0.0);
			item.floor_mm = made ? made->floor * 10.0 : number(j, "floor_mm", 0.0);
			if (!(item.wall_mm >= 0.0) || !(item.floor_mm >= 0.0)) {
				why = "item \"" + item.id + "\": a wall is no thinner than nothing, nor a floor";
				return nullptr;
			}
			double condensed = 0.0;
			// what it holds; or, layered (Stage 47), what each layer holds from the top down, the first its own cell's
			std::vector<std::pair<CellId, const json *>> holds;
			json filled; // (Stage 100: what a thermometer comes filled with)
			if (j.contains("layers")) {
				if (j.contains("contents") || !j.at("layers").is_array() || j.at("layers").empty() || j.at("layers").size() > built.size() + 1) {
					why = "item \"" + item.id + "\": its layers are a list of what each holds, from the top down (a vessel of a standard shape), and no contents beside";
					return nullptr;
				}
				for (size_t k = 0; k < j.at("layers").size(); ++k) {
					holds.push_back({ k == 0 ? item.cell : built[k - 1], &j.at("layers")[k] });
				}
			} else if (j.contains("sides") && !sided_left.empty()) {
				// (Stage 112) its top's own (a film of the surface, over both), then each side's layers
				if (j.contains("contents")) {
					holds.push_back({ item.cell, &j.at("contents") });
				}
				for (size_t k = 0; k < sided_left.size(); ++k) {
					holds.push_back({ sided_left[k], &j.at("sides").at("left")[k] });
				}
				for (size_t k = 0; k < sided_right.size(); ++k) {
					holds.push_back({ sided_right[k], &j.at("sides").at("right")[k] });
				}
			} else if (made != nullptr && made->thermometer) {
				// (a part in a thousand million under its brim: a rigid cell is made with what fits in it, and a quantum
				// more does not; its stem's thread makes up what its filling asks)
				filled = json{ { "mercury", { { "mol", (1.0 - 1e-9) * volume / molar_volume_at(table, table.species(builtin::mercury), item_kelvin) } } } };
				holds.push_back({ item.cell, &filled });
			} else if (j.contains("contents")) {
				if (j.contains("one_of")) {
					why = "item \"" + item.id + "\": its contents, or one of a list (an unknown), not both";
					return nullptr;
				}
				holds.push_back({ item.cell, &j.at("contents") });
			} else if (j.contains("one_of")) {
				// (Stage 85) an unknown drawn from a list: one of these contents, chosen once by the bench's seed
				const json &list = j.at("one_of");
				if (!list.is_array() || list.empty()) {
					why = "item \"" + item.id + "\": \"one_of\" is a list of what it may hold";
					return nullptr;
				}
				for (const json &c : list) {
					if (!c.is_object()) {
						why = "item \"" + item.id + "\": each of \"one_of\" is what it may hold, as \"contents\" is";
						return nullptr;
					}
				}
				const size_t pick = rolled_pick(list.size(), impl->seed, item.id); // (Stage 230: the pick named, lab/unknowns.hpp)
				holds.push_back({ item.cell, &list.at(pick) });
			}
			const bool boiled_out = j.value("boiled_out", false);
			std::map<int32_t, int64_t> own; // what its own cell holds, by species: its air is added to it (Stage 65)
			std::map<int32_t, int64_t> all; // (Stage 1292) what it holds in all its cells, as declared: no air
			for (const auto &[into, what] : holds) {
				std::map<int32_t, int64_t> taken; // (Stage 63) each species' quanta, a retired formula unit's as its ions (exact)
				CellState sized; // (Stage 522, GAME_SPEC §9 Sizes) its solids set in several sizes: their classes, as the kernel keeps them
				sized.amount.assign(static_cast<size_t>(table.species_count()), 0);
				sized.particles.assign(static_cast<size_t>(table.species_count()), 0);
				for (const auto &[name, spec] : what->items()) {
					const SpeciesId id = table.find(name);
					if (!table.has(id) || table.species(id).wall) {
						why = "item \"" + item.id + "\": there is no species \"" + name + "\" to put in it";
						return nullptr;
					}
					if (into != item.cell && table.species(id).phase == Phase::Gas) {
						why = "item \"" + item.id + "\": a layer under its top holds no gas";
						return nullptr;
					}
					const double mol = mol_of(table, id, spec, impl->seed, item.id + ":" + name); // (an unknown's range, Stage 54)
					const int64_t quanta = amount(mol).quanta;
					for (const auto &[as, count] : table.as_species(id)) {
						taken[as.index] += quanta * count;
					}
					if (spec.contains("particles")) {
						b.set_particles(into, id, spec.at("particles").get<int64_t>());
					}
					const SpeciesDef &def = table.species(id);
					if (spec.contains("sizes")) {
						why = sizes_set(sized, table, id, quanta, spec);
						if (!why.empty()) {
							why = "item \"" + item.id + "\": " + name + ": " + why;
							return nullptr;
						}
						b.set_particles(into, id, sized.particles[static_cast<size_t>(id.index)]);
					}
					if (def.phase == Phase::Liquid || def.phase == Phase::Solid) {
						condensed += mol * molar_volume_at(table, def, item_kelvin); // at its temperature, as it is set (Stage 67)
					}
				}
				// (Stage 830, GAME_SPEC §6 Gases dissolve) its water has stood in the room's air: it begins with the oxygen that air gives
				// it, unless its item says `boiled_out`, or its own contents say how much
				const SpeciesId o2 = table.find("oxygen"), o2_aq = table.find("oxygen_aq");
				bool aired = false;
				if (const auto wet = taken.find(builtin::water.index); wet != taken.end() && wet->second > 0 && table.has(o2) && table.has(o2_aq) && !taken.contains(o2_aq.index) && !boiled_out) {
					const double mol = air_oxygen(table, o2, o2_aq, item_kelvin, 0.21 * (1.0 - co2) * (room_pa - bubbles::saturation_pressure(item_kelvin, &table))) * static_cast<double>(wet->second) *
							MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(builtin::water)) * 1e-9;
					if (mol > 0.0) {
						taken[o2_aq.index] = amount(mol).quanta;
						aired = true;
					}
				}
				for (const auto &[index, quanta] : taken) {
					b.set_amount(into, SpeciesId{ index }, Amount{ quanta });
					if (!aired || index != o2_aq.index) { // (Stage 1292's answer: what the bench put in, not its air's oxygen)
						all[index] += quanta;
					}
				}
				if (!sized.grades.empty()) {
					b.set_grades(into, sized.grades);
				}
				if (into == item.cell) {
					own = taken;
				}
				if (into != item.cell) {
					b.set_temperature(into, item_kelvin);
				}
			}
			// (Stage 1292, GAME_SPEC §13.10) a mystery's answer tells what its vessel held as the bench was opened
			if (std::any_of(item.labels.begin(), item.labels.end(), [](const VesselLabel &l) { return labels::TYPES[static_cast<size_t>(labels::index_of(l.type))].asks; })) {
				for (const auto &[index, quanta] : all) {
					item.started.push_back({ std::string(table.species(SpeciesId{ index }).id), static_cast<double>(quanta) * MOL_PER_QUANTUM });
				}
			}
			if (item.kind == Kind::Vessel) {
				// open to the room: air fills what its contents leave
				const bool closed = made != nullptr && made->thermometer; // (Stage 100: sealed glass, no air in it, no mouth)
				const double air = room_pa * (volume - condensed) / (GAS_CONSTANT * item_kelvin);
				if (air > 0.0 && !closed && j.contains("fill")) {
					// (Stage 780) filled with a gas of its own rather than the room's air (a syringe filled from a cylinder):
					// its species by their mole fractions, at the room's pressure
					double sum = 0.0;
					for (const auto &[name, share] : j.at("fill").items()) {
						const SpeciesId s = table.find(name);
						if (!table.has(s) || table.species(s).phase != Phase::Gas || !share.is_number() || !(share.get<double>() > 0.0)) {
							why = "item \"" + item.id + "\": its fill: \"" + name + "\" is no gas of the table's at a share above nought";
							return nullptr;
						}
						sum += share.get<double>();
					}
					for (const auto &[name, share] : j.at("fill").items()) {
						const SpeciesId s = table.find(name);
						const auto found = own.find(s.index);
						b.set_amount(item.cell, s, Amount{ (found == own.end() ? 0 : found->second) + amount(air * share.get<double>() / sum).quanta });
					}
				} else if (air > 0.0 && !closed) {
					air_of(item.cell, air, &own);
				}
				if (!item.screwed && !closed && (made == nullptr || !made->chamber)) { // (Stage 79: a syringe's nozzle capped seals it; Stage 101: a bell jar's stopcock, made below)
					item.mouth = b.add_edge(item.cell, impl->air, PHASES_GAS);
				}
			}
			b.set_temperature(item.cell, item_kelvin);
			if (item.rings.empty()) { // (a vessel with rings loses heat through them: Stage 53)
				b.add_edge(item.cell, impl->room, PHASES_NONE, number(j, "loss", 0.5));
			}
			if (j.contains("coolant")) {
				const json &coolant = j.at("coolant");
				const CellId cold = b.add_reservoir(item.id + ".coolant", coolant.at("celsius").get<double>() + 273.15);
				b.add_edge(item.cell, cold, PHASES_NONE, coolant.at("conductance").get<double>());
			}
			impl->items.push_back(item);
		}
		// the tray under everything: where what overflows goes
		Item tray;
		tray.id = "tray";
		tray.kind = Kind::Tray;
		tray.place = Place::Bench;
		if (impl->find(tray.id) >= 0) {
			why = "\"tray\" is the bench's own";
			return nullptr;
		}
		tray.cell = b.add_cell("tray");
		b.set_amount(tray.cell, builtin::glass, amount(300.0 / 60.083)).set_temperature(tray.cell, room_kelvin);
		b.add_edge(tray.cell, impl->room, PHASES_NONE, 2.0);
		b.set_spill(tray.cell);
		impl->items.push_back(tray);
		// the mains (Stage 32): what does the stirrers' work, along an edge to every vessel (no heat, no matter)
		impl->mains = b.add_reservoir("mains", WORK_KELVIN);
		for (Item &item : impl->items) {
			if (item.kind == Kind::Vessel) {
				item.stirs = b.add_edge(impl->mains, item.cell, PHASES_NONE, 0.0);
			}
			if (syringe_of(item) != nullptr || thermometer_of(item) != nullptr) { // (Stage 79) its plunger's hand's work; (Stage 100) a thermometer's glass's
				item.plunges = b.add_edge(impl->mains, item.cell, PHASES_NONE, 0.0);
			}
			if (const KindDef *k = kind_def(item.kind); k != nullptr && k->rod) {
				// (Stage 151) a supply's work, into the rod's metal; and the circuit's heat to the room (its energy's way: no
				// conduction along it, the rod's heat goes to the air)
				b.add_edge(impl->mains, item.cell, PHASES_NONE, 0.0);
				b.add_edge(item.cell, impl->room, PHASES_NONE, 0.0);
			}
			if (item.spirit.on) { // (Stage 124) a spirit burner's match
				item.spirit.match = b.add_edge(impl->mains, item.cell, PHASES_NONE, 0.0);
			}
			if (chamber_of(item) != nullptr) { // (Stage 101) a bell jar's pump, blowing into the room's air, its work the mains'
				item.pump = b.add_edge(item.cell, impl->air, PHASES_NONE, 0.0);
				item.pump_work = b.add_edge(impl->mains, impl->air, PHASES_NONE, 0.0);
			}
		}
	} catch (const std::exception &e) {
		why = std::string("the bench is malformed: ") + e.what();
		return nullptr;
	}
	if (!ok) {
		why = "an amount on the bench does not fit the integer range";
		return nullptr;
	}
	// (Stage 64) every vessel at its fast equilibria at the temperature the bench states (its acid's bisulfate formed)
	std::optional<World> world = build_settled(b, impl->reactions(), &why);
	if (!world) {
		why = "the bench cannot be built: " + why;
		return nullptr;
	}
	impl->sim.emplace(std::move(*world), impl->own_reactions); // (a copy: the lab keeps its own, in their order)
	impl->sim->set_guiding(true); // (Stage 117)
	impl->sim->set_checking(false); // the lab checks, and reports through its own status
	impl->sim->set_solving(solve_asked()); // (Stage 158)
	scale_guide(*impl->sim); // (Stage 161)
	for (Item &item : impl->items) {
		if (syringe_of(item) != nullptr && !impl->fit_piston(item)) { // (Stage 79) its plunger free
			why = "item \"" + item.id + "\": its plunger cannot stand where it is";
			return nullptr;
		}
		if (syringe_of(item) != nullptr && !item.pinhole.empty() && item.mouth.index >= 0 &&
				impl->world().set_conduit(item.mouth, nozzle_alone(*syringe_of(item), item), 1) != Refusal::None) { // (Stage 780) its pinhole
			why = "item \"" + item.id + "\": its pinhole cannot be fitted";
			return nullptr;
		}
		if (chamber_of(item) != nullptr) { // (Stage 101) a bell jar's stopcock (open unless the bench says "capped") and its pump, off
			if (!item.screwed) {
				impl->open_mouth(item);
			}
			if (!impl->set_pumping(item, false)) {
				why = "item \"" + item.id + "\": its pump cannot be made";
				return nullptr;
			}
		}
	}
	impl->repoint_mouths(); // (Stage 101: what a bench stands under a bell jar opens to its air)
	// (Stage 100) each thermometer's glass fitted and its stem made (a supply's template is its bulb alone: its stem is
	// made where it is taken to)
	for (size_t k = 0; k < impl->items.size(); ++k) {
		if (thermometer_of(impl->items[k]) == nullptr) {
			continue;
		}
		if (!impl->fit_glass(impl->items[k]) || (!bench.value("template", false) && !impl->lay_stem(static_cast<int>(k), false, why))) {
			why = why.empty() ? "item \"" + impl->items[k].id + "\": its glass cannot be fitted" : why;
			return nullptr;
		}
	}
	impl->genesis = totals(table, impl->world().snapshot());
	// each supply's template (Stage 61): a bench of it alone, in the same room, built as the bench would build it
	// (Stage 188: once in the process, while a lab holds it)
	const std::string pattern_key = impl->supplies.empty() ? std::string() : impl->tables_key();
	for (Impl::Supply &s : impl->supplies) {
		json alone = json::object();
		alone["format"] = format;
		alone["room"] = bench.at("room");
		for (const char *key : { "readings", "seed" }) {
			if (bench.contains(key)) {
				alone[key] = bench.at(key);
			}
		}
		json entry = s.spec;
		entry["at"] = { 0, 0 };
		alone["template"] = true; // (Stage 100)
		if (squares) {
			alone["grid"] = { 60, 40 };
		}
		alone["items"] = json::array({ entry });
		std::string no;
		s.alone = alone;
		s.made = impl->pattern_of(alone, pattern_key, no); // (Stage 148: a supply's lab on the lab's own tables)
		if (!s.made) {
			why = "the supply \"" + s.id + "\": " + no;
			return nullptr;
		}
	}
	// the game's goals (§13.5): locked
	if (bench.contains("goals")) {
		if (!bench.at("goals").is_array()) {
			why = "the bench's \"goals\" are a list";
			return nullptr;
		}
		for (const json &j : bench.at("goals")) {
			Goal g;
			g.game = true;
			if (!j.is_object() || !j.contains("id") || !j.at("id").is_string() || j.at("id").get<std::string>().empty() || !j.contains("name") || !j.at("name").is_string()) {
				why = "a goal of the bench has an \"id\" and a \"name\"";
				return nullptr;
			}
			g.id = j.at("id").get<std::string>();
			g.name = j.at("name").get<std::string>();
			// (Stage 1713) a goal with no "slot" and no "item" is the person's own (what they wear): no home in the outbox
			const bool of_person = !j.contains("slot") && !j.contains("item");
			if (of_person) {
				g.slot = 0;
			}
			const bool sorts = j.contains("sort"); // (Stage 1825) vessels put in a rectangle: no terms, no slot, no item
			if (sorts && (!of_person || j.contains("terms") || j.contains("for_s"))) {
				why = "the bench's goal \"" + g.id + "\": one with a \"sort\" has no \"terms\", \"slot\", \"item\" or \"for_s\"";
				return nullptr;
			}
			if ((!of_person && !Impl::slot_of(j, g.slot, why)) || !(sorts ? impl->sort_from(j.at("sort"), g.sort, why) : impl->terms_from(j.value("terms", json()), g.terms, why))) {
				why = "the bench's goal \"" + g.id + "\": " + why;
				return nullptr;
			}
			if (of_person && std::any_of(g.terms.begin(), g.terms.end(), [&](const GoalTerm &t) { return t.quantity.measure != "g" && impl->table().has(impl->table().find(t.quantity.what)); })) { // (Stage 1783)
				why = "the bench's goal \"" + g.id + "\": a goal of the level (no \"slot\", no \"item\") reads a substance in \"g\"";
				return nullptr;
			}
			// (Stage 1169) a vessel of the bench judged where it stands, and a time its terms must hold; (Stage 1327) or a
			// balloon, by what it holds (gas_ml)
			if (j.contains("item")) {
				const int at = j.at("item").is_string() ? impl->find(j.at("item").get<std::string>()) : -1;
				if (at < 0 || (impl->items[static_cast<size_t>(at)].kind != Kind::Vessel && impl->items[static_cast<size_t>(at)].kind != Kind::Bag && impl->items[static_cast<size_t>(at)].kind != Kind::WaterTap)) { // (Stage 1682: or a water tap, by what its sink and drain hold)
					why = "the bench's goal \"" + g.id + "\": its \"item\" is a vessel, a balloon or a water tap of the bench";
					return nullptr;
				}
				g.item = j.at("item").get<std::string>();
			}
			if (j.contains("for_s")) {
				if (!j.at("for_s").is_number() || !(j.at("for_s").get<double>() >= 0.0) || j.at("for_s").get<double>() > 1.0e7) {
					why = "the bench's goal \"" + g.id + "\": its \"for_s\" is a time in seconds, 0 or more";
					return nullptr;
				}
				g.for_s = j.at("for_s").get<double>();
			}
			if (j.contains("kept")) { // (Stage 1802) once met it stays met
				if (!j.at("kept").is_boolean()) {
					why = "the bench's goal \"" + g.id + "\": its \"kept\" is true or false";
					return nullptr;
				}
				g.kept = j.at("kept").get<bool>();
			}
			if (j.contains("after")) { // (Stage 1829) its turn comes once that goal has been reached
				const int before = j.at("after").is_string() ? impl->find_goal(j.at("after").get<std::string>()) : -1;
				if (before < 0 || !impl->goals[static_cast<size_t>(before)].kept) {
					why = "the bench's goal \"" + g.id + "\": its \"after\" is the id of a goal listed before it that is \"kept\"";
					return nullptr;
				}
				g.after = j.at("after").get<std::string>();
			}
			if (j.contains("label")) { // (Stage 1722) the goal list's row
				if (!j.at("label").is_string() || j.at("label").get<std::string>().empty() || chars_of(j.at("label").get<std::string>()) > 40) {
					why = "the bench's goal \"" + g.id + "\": its \"label\" is words of at most 40 characters";
					return nullptr;
				}
				g.label = j.at("label").get<std::string>();
			}
			if (j.contains("shown")) { // (Stage 1513) how the goal strip shows its way
				if (!j.at("shown").is_string() || (j.at("shown") != "bar" && j.at("shown") != "box")) {
					why = "the bench's goal \"" + g.id + "\": its \"shown\" is \"bar\" or \"box\"";
					return nullptr;
				}
				g.shown = j.at("shown").get<std::string>();
			}
			if (impl->find_goal(g.id) >= 0 || (g.slot > 0 && impl->goal_in(g.slot) >= 0) || // (Stage 1713: goals of the person have no slot, and may be many)
			     impl->find(g.id) >= 0) {
				why = "the bench's goal \"" + g.id + "\" shares its id or its slot";
				return nullptr;
			}
			impl->goals.push_back(g);
		}
	}
	// (Stage 1209, GAME_SPEC §13.5 "A spoilt bench") the mistakes the bench declares: a goal's terms, item and time, no slot,
	// and the hint it offers when it spoils the bench
	if (bench.contains("spoils")) {
		if (!bench.at("spoils").is_array()) {
			why = "the bench's \"spoils\" are a list";
			return nullptr;
		}
		for (const json &j : bench.at("spoils")) {
			Goal g;
			g.game = true;
			g.slot = 0;
			if (!j.is_object() || !j.contains("id") || !j.at("id").is_string() || j.at("id").get<std::string>().empty() || !j.contains("name") || !j.at("name").is_string() ||
				!j.contains("hint") || !j.at("hint").is_string() || j.at("hint").get<std::string>().empty()) {
				why = "a spoil of the bench has an \"id\", a \"name\" and a \"hint\"";
				return nullptr;
			}
			g.id = j.at("id").get<std::string>();
			g.name = j.at("name").get<std::string>();
			g.hint = j.at("hint").get<std::string>();
			if (!impl->terms_from(j.value("terms", json()), g.terms, why, true)) {
				why = "the bench's spoil \"" + g.id + "\": " + why;
				return nullptr;
			}
			if (j.contains("item")) {
				const int at = j.at("item").is_string() ? impl->find(j.at("item").get<std::string>()) : -1;
				if (j.at("item") != Impl::ANY_VESSEL && (at < 0 || (impl->items[static_cast<size_t>(at)].kind != Kind::Vessel && impl->items[static_cast<size_t>(at)].kind != Kind::WaterTap))) { // (Stage 1854: or a water tap, by what its sink and drain hold)
					why = "the bench's spoil \"" + g.id + "\": its \"item\" is a vessel or a water tap of the bench, or \"any\"";
					return nullptr;
				}
				g.item = j.at("item").get<std::string>();
			}
			if (j.contains("for_s")) {
				if (!j.at("for_s").is_number() || !(j.at("for_s").get<double>() >= 0.0) || j.at("for_s").get<double>() > 1.0e7) {
					why = "the bench's spoil \"" + g.id + "\": its \"for_s\" is a time in seconds, 0 or more";
					return nullptr;
				}
				g.for_s = j.at("for_s").get<double>();
			}
			const bool taken = std::any_of(impl->spoils.begin(), impl->spoils.end(), [&](const Goal &x) { return x.id == g.id; });
			if (taken || impl->find_goal(g.id) >= 0 || impl->find(g.id) >= 0) {
				why = "the bench's spoil \"" + g.id + "\" shares its id";
				return nullptr;
			}
			impl->spoils.push_back(g);
		}
	}
	impl->detect(true); // what is there from the start is not news
	// (Stage 1292, GAME_SPEC §13.10) a mystery label on a bench that is not secret never resolves, its vessel's contents
	// being told anyway: warned of, the bench opened all the same
	for (const Item &x : impl->items) {
		const bool asks = std::any_of(x.labels.begin(), x.labels.end(), [](const VesselLabel &l) { return labels::TYPES[static_cast<size_t>(labels::index_of(l.type))].asks; });
		if (asks && !impl->limits.secret) {
			impl->note(Notice::Warning, x.id, x.id + ": its mystery label will never be checked, as this bench is not secret");
		}
	}
	std::unique_ptr<Lab> made(new Lab(std::move(impl)));
	// (Stage 79) how the bench is set out before anyone acts: commands, as a player's, between no steps (two syringes
	// tubed, one on a flask)
	if (bench.contains("setup")) {
		if (!bench.at("setup").is_array()) {
			why = "the bench's \"setup\" is a list of commands";
			return nullptr;
		}
		for (const json &c : bench.at("setup")) {
			std::string no;
			if (!made->command(c.dump(), no)) {
				why = "the bench's setup " + c.dump() + ": " + no;
				return nullptr;
			}
		}
		made->impl_->detect(true);
	}
	// (Stage 300, GAME_SPEC §13.20) a bench that begins as a pair: its ideal lab made once its setup has run
	if (bench.contains("shadow") && !made->impl_->cmd_shadow(bench.at("shadow"), why)) {
		why = "the bench's shadow: " + why;
		return nullptr;
	}
	// (Stage 198, GAME_SPEC §13, A bench written back) the bench as it was opened, its setup run: what Lab::bench
	// writes, with the commands taken from here while no time passes
	made->impl_->opened = std::move(bench);
	made->impl_->arranged.clear();
	made->impl_->arranged_made.clear();
	return made;
}

bool Lab::run(int64_t ticks, std::string &why, const RunOptions &options, int64_t *done) {
	impl_->stamp = next_stamp();
	int64_t ran = 0;
	bool ok = false;
	if (impl_->broken) {
		why = "an invariant failed earlier: the lab takes no more commands";
	} else {
		RunOptions o = options;
		o.longest = std::max<int64_t>(1, o.longest);
		ok = impl_->run_for(ticks, o, why, ran);
		if (ok && impl_->shadow.lab) {
			ok = impl_->pair_clock(o, why); // (Stage 300, D32) the ideal lab run to this one's clock
		}
		if (impl_->journal != nullptr) { // (Stage 186)
			impl_->journal->ran(ticks, o, ran);
			if (!ok && impl_->broken) {
				impl_->journal->failed(why);
			}
		}
	}
	if (done != nullptr) {
		*done = ran;
	}
	return ok;
}

int64_t Lab::guide() const {
	return impl_->guide;
}

uint64_t Lab::closure_halvings() const {
	return impl_->sim->closure_halved();
}

// (Stage 149) a step's cost by its parts: the core's, then the lab's own
void Lab::set_cost_clock(double (*clock)()) {
	impl_->cost_clock = clock;
	impl_->sim->set_cost_clock(clock);
}

std::vector<std::pair<std::string, double>> Lab::costs() const {
	std::vector<std::pair<std::string, double>> out;
	const std::array<double, chem::COSTS> &core = impl_->sim->costs();
	for (size_t k = 0; k < core.size(); ++k) {
		out.emplace_back(chem::cost_name(static_cast<chem::Cost>(k)), core[k]);
	}
	out.emplace_back("check", impl_->cost_check);
	out.emplace_back("lab", impl_->cost_lab);
	return out;
}

void Lab::clear_costs() {
	impl_->sim->clear_costs();
	impl_->cost_lab = impl_->cost_check = 0.0;
}

void Lab::set_settle_observer(std::function<void(const chem::Settled &)> observer) {
	impl_->sim->set_settle_observer(std::move(observer));
}

std::string Lab::guide_reason(double *share) const {
	const chem::Simulation::Change &c = impl_->sim->changed();
	if (share != nullptr) {
		*share = c.share;
	}
	if (!(c.share > 0.0) || c.cell < 0) {
		return "";
	}
	const std::string what = c.species >= 0 ? std::string(impl_->table().species(chem::SpeciesId{ c.species }).id) : c.species == -1 ? "T" : c.species == -3 ? "pinned" : "hidden";
	return impl_->world().cell_name(chem::CellId{ c.cell }) + " " + what;
}

void Lab::set_guide_limits(double kelvin, double hidden, double share, double hidden_share, double hidden_joules, double apart, int gas_of_whole, double rate, double measured,
		double pinned, double gas) {
	if (impl_->journal != nullptr) { // (Stage 186)
		impl_->journal->guided({ kelvin, hidden, share, hidden_share, hidden_joules, apart, static_cast<double>(gas_of_whole), rate, measured, pinned }, gas);
	}
	if (impl_->shadow.lab) { // (Stage 300) a pair's, both
		impl_->shadow.lab->set_guide_limits(kelvin, hidden, share, hidden_share, hidden_joules, apart, gas_of_whole, rate, measured, pinned, gas);
	}
	impl_->sim->set_guide_limits(Simulation::GuideLimits{ kelvin, hidden, share, hidden_share, hidden_joules >= 0.0 ? hidden_joules : chem::GUIDE_HIDDEN_JOULES,
			apart >= 0.0 ? apart : chem::GUIDE_APART, rate >= 0.0 ? rate : chem::GUIDE_RATE, measured >= 0.0 ? measured : chem::GUIDE_MEASURED,
			pinned >= 0.0 ? pinned : chem::GUIDE_PINNED, gas >= 0.0 ? gas : share * (chem::GUIDE_GAS / chem::GUIDE_SHARE), gas_of_whole < 0 ? Simulation::GuideLimits{}.gas_of_whole : gas_of_whole != 0,
			share * (chem::GUIDE_DISSOLVED_GAS / chem::GUIDE_SHARE) });
}

bool Lab::advance(int64_t steps, std::string &why, bool stop_on_ring) {
	impl_->stamp = next_stamp();
	if (impl_->broken) {
		why = "an invariant failed earlier: the lab takes no more commands";
		return false;
	}
	// (Stage 186) the steps that ran, for a journal
	int64_t ran = 0;
	const auto told = [&](bool ok) {
		if (impl_->journal != nullptr) {
			if (ran > 0) {
				impl_->journal->advanced(ran);
			}
			if (!ok && impl_->broken) {
				impl_->journal->failed(why);
			}
		}
		return ok;
	};
	for (int64_t i = 0; i < steps; ++i) {
		if (!impl_->step_once(why)) {
			return told(false);
		}
		++ran;
		if (stop_on_ring && impl_->rang) {
			break;
		}
	}
	if (impl_->shadow.lab && !impl_->pair_clock(RunOptions{}, why)) { // (Stage 300, D32)
		return told(false);
	}
	return told(true);
}

void Lab::set_checking(bool on) {
	impl_->check = on && checks_allowed() && !impl_->unchecked;
	if (impl_->shadow.lab) {
		impl_->shadow.lab->set_checking(on); // (Stage 300) a pair's, both
	}
}

void Lab::set_unchecked(bool on) {
	impl_->unchecked = on;
	impl_->check = impl_->check && !on;
	if (impl_->shadow.lab) {
		impl_->shadow.lab->set_unchecked(on); // (a pair's, both)
	}
}

uint64_t Lab::stamp() const {
	return impl_->stamp;
}

bool Lab::failed() const {
	return impl_->broken;
}

std::string Lab::failure() const {
	return impl_->failure.is_null() ? std::string{} : impl_->failure.dump();
}

bool Lab::rang() const {
	return impl_->rang;
}

int64_t Lab::step() const {
	return static_cast<int64_t>(impl_->world().step());
}

void Lab::set_step_ticks(int64_t ticks) {
	impl_->sim->set_step_ticks(ticks);
	if (impl_->shadow.lab) {
		impl_->shadow.lab->set_step_ticks(ticks); // (Stage 300) a pair's, both
	}
	if (impl_->journal != nullptr) { // (Stage 186)
		impl_->journal->paced(ticks);
	}
}

void Lab::set_journal(Journal *journal) {
	impl_->journal = journal;
}

int64_t Lab::step_ticks() const {
	return impl_->sim->step_ticks();
}

int64_t Lab::ticks() const {
	return impl_->world().ticks();
}

LabView Lab::view() const {
	const Impl &m = *impl_;
	const SpeciesTable &table = m.table();
	LabView out;
	out.table = &table; // (Stage 148)
	out.step = step();
	out.ticks = m.world().ticks();
	out.cols = m.cols;
	out.rows = m.rows;
	for (const Item &item : m.items) {
		out.items.push_back(m.item_view(item));
		const Lab::Impl::CarryWarns warns = m.carry_warns(item, m.worn), undressed = m.carry_warns(item, {}); // (Stage 1952; here, not in item_view: its pH is read through one)
		out.items.back().burns_bare = warns.heat;
		out.items.back().corrodes_bare = warns.corrosive;
		out.items.back().burns_ungeared = undressed.heat;
		out.items.back().corrodes_ungeared = undressed.corrosive;
		if (item.retired) {
			out.items.back().place = "retired"; // (Stage 61: left the world; kept so that indices stand)
		}
	}
	for (const Impl::Supply &s : m.supplies) { // (Stage 61) each supply as a copy of it is when taken out
		const Impl &t = *s.made->lab->impl_;
		ItemView v;
		{
			const std::lock_guard<std::mutex> viewing(s.made->viewing); // (Stage 188: a shared template's caches)
			if (!s.made->viewed || s.made->viewed->id != s.id) { // (Stage 512: once, the template never changed)
				const int at = t.find(s.id);
				v = at >= 0 ? t.item_view(t.items[static_cast<size_t>(at)]) : ItemView{};
				if (const Item *item = at >= 0 ? &t.items[static_cast<size_t>(at)] : nullptr; item != nullptr && item->kind == Kind::Vessel && !v.ph) {
					v.ph_in_water = t.ph_in_water(*item, t.world().snapshot_cell(item->cell)); // (Stage 246: once, its template's)
				}
				v.id = s.id;
				s.made->viewed = v;
			} else {
				v = *s.made->viewed;
			}
		}
		v.id = s.id;
		v.place = "supplies";
		v.col = v.row = -1;
		v.left = s.stock >= 0 ? std::max(s.stock - s.copies, 0) : -1; // (Stage 1206)
		out.supplies.push_back(std::move(v));
		out.copies.push_back(s.copies);
	}
	for (const Lab::Impl::Lead &l : m.leads) { // (Stage 110)
		out.leads.push_back({ l.a, l.b });
	}
	m.puddle_views(out); // (Stage 265) the floor's puddles, and the merges drawn still
	for (const Impl::Tubing &t : m.tubings) { // (Stage 97) the glass tubing laid
		if (!t.off) {
			out.tubings.push_back(m.tubing_view(t));
			if (t.stem) {
				continue; // (a thermometer's stem: what it shows is its thermometer's reading)
			}
			// (Stage 100) how its liquid stands: its length along it, and its end over the liquid around the end that dips
			TubingView &v = out.tubings.back();
			double from = 0.0;
			for (const TubingView::Slug &slug : v.slugs) {
				v.column_cm += slug.liquid ? slug.to_cm - from : 0.0;
				from = slug.to_cm;
			}
			const chem::Path &path = m.world().tubes()[static_cast<size_t>(t.tube)].path;
			// (Stage 102) one column of liquid, gas or a void on each side of it: its surfaces' heights apart
			int first_liquid = -1, last_liquid = -1, runs = 0;
			for (size_t k = 0; k < v.slugs.size(); ++k) {
				if (v.slugs[k].liquid) {
					runs += first_liquid < 0 || last_liquid != static_cast<int>(k) - 1 ? 1 : 0;
					first_liquid = first_liquid < 0 ? static_cast<int>(k) : first_liquid;
					last_liquid = static_cast<int>(k);
				}
			}
			if (runs == 1 && first_liquid > 0 && last_liquid + 1 < static_cast<int>(v.slugs.size())) {
				const double s_a = v.slugs[static_cast<size_t>(first_liquid - 1)].to_cm, s_b = v.slugs[static_cast<size_t>(last_liquid)].to_cm;
				v.head_cm = 100.0 * (path.height(s_b * 0.01) - path.height(s_a * 0.01));
				v.headed = true;
			}
			for (const bool end_b : { false, true }) {
				const TubingView::End &e = end_b ? v.b : v.a;
				if (e.item < 0 || static_cast<size_t>(e.item) >= out.items.size() || v.slugs.empty() || v.dips) {
					continue;
				}
				const ItemView &in = out.items[static_cast<size_t>(e.item)];
				const glass::Vessel *g = glass::find(in.glassware, in.nominal_ml);
				if (g == nullptr) {
					continue;
				}
				const double surface = g->level(in.condensed_ml + in.displaced_ml) - g->floor; // over its inside's floor, cm
				const double s_end = end_b ? v.length_cm : 0.0;
				const TubingView::Slug &first = end_b ? v.slugs.back() : v.slugs.front();
				const double s_front = !first.liquid ? s_end : end_b ? (v.slugs.size() > 1 ? v.slugs[v.slugs.size() - 2].to_cm : 0.0) : first.to_cm;
				v.rise_cm = 100.0 * (path.height(s_front * 0.01) - path.height(s_end * 0.01)) + e.port_cm - surface;
				v.dips = true;
			}
		}
	}
	for (const Part &p : m.parts) {
		ItemView v;
		v.id = p.id;
		v.kind = part_kind_name(p.kind);
		v.place = p.in.empty() ? "bench" : "circuit";
		v.col = p.col;
		v.row = p.row;
		v.part = p;
		out.items.push_back(v);
		if (p.ringing) {
			out.ringing.push_back(p.id);
		}
	}
	// the trash (Stage 34): its parts after the lab's, with what circuits among them hold; its history, oldest first
	for (const Part &p : m.binned) {
		ItemView v;
		v.id = p.id;
		v.kind = part_kind_name(p.kind);
		v.place = "trash";
		v.col = p.col;
		v.row = p.row;
		v.part = p;
		out.items.push_back(v);
	}
	for (const Binned &b : m.trash) {
		out.trash.push_back(b.part ? static_cast<int>(m.items.size() + m.parts.size()) + m.find_binned(b.id) : m.find(b.id));
	}
	out.wires = m.wires;
	out.rigs = m.rigs;
	out.controls = m.controls;
	out.notices = m.notices;
	out.goals = m.goals;
	out.spoils = m.spoils; // (Stage 1209)
	for (Goal &g : out.goals) {
		g.met = m.goal_met(g); // live
	}
	const Totals now = totals(table, m.world().snapshot());
	out.conserved = check_C9(m.genesis, m.supplied, m.retired, now).empty(); // (Stage 61: across the boundary)
	// (Stage 1663) and what it is holding back of a command it took: the first vessel whose tilt its own solids cap,
	// in the player's words. It stands while the cap stands, so the screen can show it as a refusal's reason is shown.
	out.person_said = m.person_said;
	out.person_said_n = m.person_said_n;
	out.held_back.clear();
	for (const Item &x : m.items) {
		if (x.swell_capped) {
			// its GLASSWARE, not its id: the id is a bench's own word for it ("ice", "bath"), and "the solids stay
			// packed in ice" reads as solids packed inside ice. Where a bench gives no glassware the id is all there
			// is. With two beakers on a bench "the beaker" does not say which, and that is a real limit of this line:
			// it is named in the TDD rather than papered over, and wants whatever the labels stage settles on.
			std::string called = x.glassware.empty() ? x.id : x.glassware;
			std::replace(called.begin(), called.end(), '_', ' '); // (a glassware id is "measuring_cylinder": spaced, as lab_save.cpp:436 and lab_step.cpp:234 do)
			out.held_back = "the solids stay packed in the " + called;
			break;
		}
	}
	out.room_celsius = m.world().meta(m.room).reservoir_temperature - 273.15; // GAME_SPEC §12.4 (Stage 46)
	out.instruments = m.instruments; // (Stage 50)
	out.products_hidden = m.products_hidden; // (Stage 1367)
	out.notebook = m.notebook; // (Stage 54)
	out.loggers = m.loggers;
	out.seed = m.seed;
	out.limits = m.limits; // (Stage 214)
	out.secret = m.secret_now(); // (Stage 1170)
	out.solved = m.secret_solved; // (Stage 1246)
	out.knobs = std::map<std::string, bool>(m.knobs.begin(), m.knobs.end()); // (Stage 269)
	for (const Lab::Impl::Area &a : m.areas) { // (Stage 360)
		out.areas.push_back(LabView::AreaView{ a.col, a.row, a.w, a.h, std::map<std::string, bool>(a.knobs.begin(), a.knobs.end()) });
	}
	for (const auto &[id, law] : m.laws) { // (Stage 386)
		out.laws[id] = Lab::Impl::law_name(law);
	}
	const bool instant = m.knobs.count(knobs::id_of(knobs::Knob::Instant)) != 0;
	const std::string of = m.own_laws + (instant ? "+" : "-");
	std::shared_ptr<std::vector<LabView::LawView>> laws = m.laws_view && m.laws_view_of == of ? nullptr : std::make_shared<std::vector<LabView::LawView>>();
	for (size_t k = 0; laws && k < m.opened_reactions.size(); ++k) { // (Stage 386) each as it runs: its letter in own_laws
		const Reaction &r = m.opened_reactions[k];
		const bool rated = r.kinetics().law != chem::Kinetics::Law::Equilibrium && r.kinetics().law != chem::Kinetics::Law::None;
		const char letter = k < m.own_laws.size() ? m.own_laws[k] : '.';
		const bool k1 = instant && Lab::Impl::crystallizes(r);
		laws->push_back(LabView::LawView{ std::string(r.id()), letter == 'x' ? "inert" : letter == 'i' || !rated ? "instant" : "rated", rated && !k1 ? "rated" : "instant", rated });
	}
	if (laws) {
		m.laws_view = std::move(laws);
		m.laws_view_of = of;
	}
	out.reaction_laws = m.laws_view;
	out.air_kg_m3 = m.air_density();
	out.lungs = m.lungs; // (Stage 1220) the person at the bench
	double breathed_harm = 0.0; // (its harm is the step's, not the view's)
	out.room_air = m.breathed_air(breathed_harm);
	// (Stage 1550) the person's other three bars and what they are wearing
	out.eyes = m.eyes_bar;
	out.body = m.body_bar;
	out.hands = m.hands_bar;
	out.caution = m.caution_bar;
	out.worn.assign(m.worn.begin(), m.worn.end());
	out.gear.assign(m.gear.begin(), m.gear.end());
	out.unsafe = m.unsafe();
	{
		const chem::CellState &air = m.world().snapshot_cell(m.air);
		for (size_t s = air.amount.first(); s < air.amount.size(); s = air.amount.after(s)) {
			if (air.amount[s] > 0) {
				out.air_mol[std::string(m.table().species(chem::SpeciesId{ static_cast<int32_t>(s) }).id)] = static_cast<double>(air.amount[s]) * chem::MOL_PER_QUANTUM;
			}
		}
	}
	out.mass_g = now.mass.grams();
	out.energy_j = static_cast<double>(now.energy) * JOULE_PER_QUANTUM;
	for (const Event &e : m.events) {
		char when[48];
		std::snprintf(when, sizeof when, " at %.1f s", seconds_of_ticks(e.ticks));
		out.events.push_back("the " + e.item + (e.what == "burst" ? " burst" : " " + e.what) + when);
	}
	// (Stage 148) every item of the view names the lab's table: a part's and a supply's as an item's own
	for (ItemView &v : out.items) {
		v.table = &table;
	}
	for (ItemView &v : out.supplies) {
		v.table = &table;
	}
	if (const Lab *i = ideal(); i != nullptr) { // (Stage 302) a pair's ideal lab, as a report reads it
		out.ideal = std::make_shared<const LabView>(i->view());
	}
	return out;
}

} // namespace lab
