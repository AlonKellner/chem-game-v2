// Stage 1964 (GAME_SPEC §13.33 "A hidden tile's hints"; the user, 2027-01-02T10:09:31Z: "yes to the hidden element hints"): what a hidden place of
// the periodic table lets one expect, each line with its reason from elements found, never a word of the hidden one itself.
#include "reference_hand.hpp"

#include "lab/compendium.hpp"
#include "lab/name_cards.hpp"
#include "lab/periodic_table.hpp"
#include "lab/tables.hpp"
#include "lab/text_metrics.hpp"
#include "look_b_read.hpp"

#include <filesystem>
#include <map>
#include <set>

namespace {

using namespace lab::ptable;
using refbody::Hand;
using Lines = std::vector<std::string>;

std::vector<Slot> with(const std::set<std::string> &symbols) {
	std::vector<Slot> out(SLOTS);
	for (int z = 1; z <= SLOTS; ++z) {
		out[static_cast<size_t>(z - 1)].z = z;
	}
	for (const std::string &symbol : symbols) {
		const lab::ElementFacts *e = lab::element_of(symbol);
		REQUIRE_MESSAGE(e != nullptr, symbol);
		out[static_cast<size_t>(e->z - 1)].element = e;
		out[static_cast<size_t>(e->z - 1)].open = true;
	}
	return out;
}

std::set<std::string> every() {
	std::set<std::string> out;
	for (const lab::ElementFacts &e : lab::element_facts()) {
		out.insert(e.symbol);
	}
	return out;
}

const Charges IONS{ { "H", { 1 } }, { "Na", { 1 } }, { "K", { 1 } }, { "Ca", { 2 } }, { "Ba", { 2 } }, { "Cl", { -1 } }, { "Pb", { 2 } }, { "Cu", { 1, 2 } }, { "Fe", { 2, 3 } } };
const std::set<std::string> SOME{ "C", "Na", "Cl", "Ca", "Co", "Cu", "Ba", "Pb" };
std::set<int> all_places() {
	std::set<int> out;
	for (int z = 1; z <= SLOTS; ++z) {
		out.insert(z);
	}
	return out;
}

std::string whole(const Told &t) {
	std::string out = t.title;
	for (const std::string &l : t.lines) {
		out += "; " + l;
	}
	return out;
}

// the tables' tab open on the elements, every element but HIDDEN found
void open_table(Hand &h, const std::set<std::string> &hidden) {
	std::vector<std::string> looked;
	for (const std::string &s : every()) {
		if (hidden.count(s) == 0) {
			looked.push_back(s);
		}
	}
	h.remember(refbody::progress_of({}, looked));
	h.press("booknote:tables");
	h.pause(0.8);
	h.press("tables:elements");
	h.pause(1.5); // (the slots' fade over)
}

} // namespace

TEST_CASE("sources: each element's kind and oxidation states are PubChem's periodic table's (Stage 1964)") {
	// PubChem's periodic table (PUG REST, periodictable/CSV, read 2027-01-02): GroupBlock and OxidationStates, written out
	using K = Kind;
	const std::map<std::string, std::pair<K, std::vector<int>>> pubchem{ { "H", { K::Nonmetal, { 1, -1 } } }, { "He", { K::Nonmetal, { 0 } } }, { "Li", { K::Metal, { 1 } } },
		{ "C", { K::Nonmetal, { 4, 2, -4 } } }, { "N", { K::Nonmetal, { 5, 4, 3, 2, 1, -1, -2, -3 } } }, { "O", { K::Nonmetal, { -2 } } }, { "Na", { K::Metal, { 1 } } },
		{ "Mg", { K::Metal, { 2 } } }, { "Al", { K::Metal, { 3 } } }, { "Si", { K::Between, { 4, 2, -4 } } }, { "P", { K::Nonmetal, { 5, 3, -3 } } }, { "S", { K::Nonmetal, { 6, 4, -2 } } },
		{ "Cl", { K::Nonmetal, { 7, 5, 1, -1 } } }, { "K", { K::Metal, { 1 } } }, { "Ca", { K::Metal, { 2 } } }, { "Cr", { K::Metal, { 6, 3, 2 } } }, { "Mn", { K::Metal, { 7, 4, 3, 2 } } },
		{ "Fe", { K::Metal, { 3, 2 } } }, { "Co", { K::Metal, { 3, 2 } } }, { "Ni", { K::Metal, { 3, 2 } } }, { "Cu", { K::Metal, { 2, 1 } } }, { "Zn", { K::Metal, { 2 } } },
		{ "Br", { K::Nonmetal, { 5, 1, -1 } } }, { "Sr", { K::Metal, { 2 } } }, { "Ag", { K::Metal, { 1 } } }, { "I", { K::Nonmetal, { 7, 5, 1, -1 } } }, { "Cs", { K::Metal, { 1 } } },
		{ "Ba", { K::Metal, { 2 } } }, { "Hg", { K::Metal, { 2, 1 } } }, { "Pb", { K::Metal, { 4, 2 } } } };
	CHECK(pubchem.size() == lab::element_facts().size());
	for (const lab::ElementFacts &e : lab::element_facts()) {
		const KindFacts *k = kind_of(e.symbol);
		REQUIRE_MESSAGE(k != nullptr, e.symbol);
		REQUIRE_MESSAGE(pubchem.count(e.symbol) == 1, e.symbol);
		CHECK_MESSAGE(k->kind == pubchem.at(e.symbol).first, e.symbol);
		CHECK_MESSAGE(k->states == pubchem.at(e.symbol).second, e.symbol);
	}
}

TEST_CASE("periodic hints: a hidden place tells its column, its weight, its ion and whether it is a metal, each with its reason (Stage 1964)") {
	const std::vector<Slot> slots = with(SOME);
	const std::set<int> reached = all_places();
	CHECK(hint(12, slots, IONS, reached).title == "Not found yet");
	CHECK(hint(12, slots, IONS, reached).lines == Lines{ "Column: alkaline earth metals", "Weight: likely 23 to 35.5 (sodium, chlorine)", "Ion: likely 2+ (calcium, barium)", "Metal: likely (calcium, barium)" });
	CHECK(hint(35, slots, IONS, reached).lines == Lines{ "Column: halogens", "Weight: likely 63.5 to 137 (copper, barium)", "Ion: perhaps 1- (chlorine)", "Metal: perhaps not (chlorine)" });
	CHECK(hint(14, slots, IONS, reached).lines == Lines{ "Column: carbon group", "Weight: likely 23 to 35.5 (sodium, chlorine)", "Metal: could be either (carbon, lead)" }); // (no ion of a column that turns to metal on its way down)
	CHECK(hint(18, slots, IONS, {}).lines == Lines{ "Column: noble gases", "Weight: likely 35.5 to 40.1 (chlorine, calcium)", "No experiment here reaches it yet" });
	CHECK(hint(28, slots, IONS, reached).lines == Lines{ "Column: group 10, transition elements", "Weight: likely 58.9 to 63.5 (cobalt, copper)", "Ion: several are usual here (cobalt, copper)" });
	CHECK(hint(11, slots, IONS, reached).title.empty()); // (an open one has no hints)
	// with nothing found, its column alone
	CHECK(hint(12, with({}), IONS, reached).lines == Lines{ "Column: alkaline earth metals" });
	CHECK(hint(14, with({}), IONS, reached).lines == Lines{ "Column: group 14" });
	// past the last one found, and before the first
	CHECK(hint(88, slots, IONS, reached).lines[1] == "Weight: perhaps over 207 (lead)");
	CHECK(hint(3, slots, IONS, reached).lines[1] == "Weight: perhaps under 12 (carbon)");
	// the two rows below are in no column
	CHECK(hint(60, slots, IONS, reached).lines == Lines{ "Row: lanthanides", "Weight: likely 137 to 207 (barium, lead)" });
	// an ion two of a column differ in
	CHECK(hint(38, with({ "Ca", "Ba" }), { { "Ca", { 2 } }, { "Ba", { 1 } } }, reached).lines[2] == "Ion: could be 2+ or 1+ (calcium, barium)");
	// among the transition elements, more with one state than with several say nothing
	CHECK(hint(47, with({ "Cu" }), IONS, reached).lines == Lines{ "Column: copper group, transition elements", "Weight: perhaps over 63.5 (copper)", "Metal: perhaps (copper)" });
	CHECK(hint(79, with({ "Hg" }), IONS, reached).lines == Lines{ "Column: group 11, transition elements", "Weight: perhaps under 201 (mercury)", "Ion: perhaps several (mercury)" });
}

TEST_CASE("periodic hints: hydrogen is no reason for its column, nor its column for it (Stage 1964)") {
	const std::set<int> reached = all_places();
	for (const std::string &line : hint(3, with({ "H" }), IONS, reached).lines) {
		CHECK_MESSAGE((line.find("Ion") == std::string::npos && line.find("Metal") == std::string::npos), line);
	}
	CHECK(hint(3, with({ "H", "Na" }), IONS, reached).lines[2] == "Ion: perhaps 1+ (sodium)");
	CHECK(hint(1, with({ "Na", "K" }), IONS, reached).lines == Lines{ "Column: over the alkali metals, but none of them", "Weight: perhaps under 23 (sodium)" });
}

TEST_CASE("periodic hints: an open tile whose weight is out of order with the one beside it says so, by the rule (Stage 1964)") {
	const std::vector<Slot> slots = with(every());
	CHECK(whole(order_told(28, slots)) == "Nickel; Lighter than cobalt before it: the order is by atomic number, not by weight.");
	CHECK(whole(order_told(27, slots)) == "Cobalt; Heavier than nickel after it: the order is by atomic number, not by weight.");
	for (int z = 1; z <= SLOTS; ++z) {
		CHECK_MESSAGE((z == 27 || z == 28) != order_told(z, slots).title.empty(), z);
	}
	CHECK(order_told(28, with({ "Ni" })).title.empty()); // (cobalt not found: nothing is said of it)
	CHECK(order_told(28, with({ "Co" })).title.empty());
}

TEST_CASE("periodic hints: PT1 holds of every place's hints and order with each element hidden in turn, alone and with all after it (Stage 1964)") {
	Charges ions;
	for (const std::string &s : every()) {
		ions[s] = { 1, 2 };
	}
	const std::vector<lab::ElementFacts> &facts = lab::element_facts();
	for (size_t k = 0; k < facts.size(); ++k) {
		for (const bool after : { false, true }) {
			std::set<std::string> rest = every();
			for (size_t j = k; j < (after ? facts.size() : k + 1); ++j) {
				rest.erase(facts[j].symbol);
			}
			const std::vector<Slot> slots = with(rest);
			std::vector<std::pair<int, std::string>> shown;
			for (int z = 1; z <= SLOTS; ++z) {
				for (size_t j = k; j < (after ? facts.size() : k + 1); ++j) {
					shown.emplace_back(facts[j].z, whole(hint(z, slots, ions, {})) + "; " + whole(order_told(z, slots)));
				}
			}
			CHECK_MESSAGE(check_PT1(slots, shown) == "", facts[k].symbol << (after ? " and all after it" : ""));
		}
	}
}

TEST_CASE("periodic hints: a place an experiment leads to is one the game's own benches hold a substance of, and no other (Stage 1964)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const std::set<int> reached = reachable(table);
	std::string benches;
	for (const char *folder : { "/data/benches", "/data/experiments", "/data/puzzles" }) {
		const std::string root = std::string(CHEM_REPO_ROOT) + folder;
		if (!std::filesystem::exists(root)) {
			continue;
		}
		for (const auto &f : std::filesystem::recursive_directory_iterator(root)) {
			if (f.path().extension() == ".json") {
				benches += pupil::read(std::filesystem::relative(f.path(), CHEM_REPO_ROOT).generic_string());
			}
		}
	}
	REQUIRE(benches.size() > 100000);
	std::set<int> held;
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (lab::compendium::keepable(table, s.id) && benches.find("\"" + std::string(s.id) + "\"") != std::string::npos) {
			for (const std::string &symbol : lab::elements_in(s.formula)) {
				held.insert(lab::element_of(symbol)->z);
			}
		}
	}
	CHECK(reached == held);
	CHECK(reached.count(18) == 0); // (argon)
	CHECK(reached.count(12) == 1);
}

TEST_CASE("periodic hints: a hand on a hidden tile reads its hints in the card, within it, and they are gone with the hand, a little each frame (Stage 1964)") {
	Hand h;
	const std::set<std::string> hidden{ "Mg", "Si", "Ni", "Br" };
	open_table(h, hidden);
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(h.seen("ptable:1", gx, gy));
	lab::DrawCommand panel{};
	for (const lab::DrawCommand &c : h.ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.color == lab::look_b::CARD && c.w > 300.0f && c.h > 60.0f && gx >= c.x && gx < c.x + c.w && gy >= c.y && gy < c.y + c.h) {
			panel = c;
		}
	}
	REQUIRE(panel.w > 0.0f);
	const auto find = [&](const std::string &words) {
		const lab::DrawList &d = h.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.x >= panel.x && c.x < panel.x + panel.w && std::string(d.text.c_str() + c.first) == words) {
				return c;
			}
		}
		return lab::DrawCommand{};
	};
	// the card: the outline under the table that holds its resting title
	const lab::DrawCommand rest = find("How to read it");
	REQUIRE(rest.h > 0.0f);
	for (const int z : { 12, 14, 28, 35, 37, 18 }) {
		const std::string name = "ptable:" + std::to_string(z);
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(h.seen(name, x, y), name);
		h.glide(x, y, 0.5);
		h.pause(0.6);
		const lab::DrawCommand title = find("Not found yet");
		REQUIRE_MESSAGE(title.h > 0.0f, name);
		CHECK_MESSAGE(find("How to read it").h == 0.0f, name);
		CHECK_MESSAGE((find("No experiment here reaches it yet").h > 0.0f) == (z == 37 || z == 18), name);
		// each of its lines in the tree, whole on one line of the card, and above the foot
		const std::vector<lab::a11y::Element> tree = h.ui->elements();
		const auto told = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == name; });
		REQUIRE_MESSAGE(told != tree.end(), name);
		const lab::DrawCommand foot = find("new, until you rest on it  \xC2\xB7  a press opens its page");
		REQUIRE(foot.h > 0.0f);
		int lines = 0;
		std::string rest_of = told->value;
		for (size_t at = rest_of.find("; "); at != std::string::npos; at = rest_of.find("; ")) {
			rest_of = rest_of.substr(at + 2);
			const std::string line = rest_of.substr(0, rest_of.find("; "));
			const lab::DrawCommand c = find(line);
			CHECK_MESSAGE(c.h > 0.0f, name << " does not show \"" << line << "\"");
			CHECK_MESSAGE(static_cast<float>(lab::typeset::width(line, c.h)) < panel.w - 40.0f, line);
			CHECK_MESSAGE(c.y + 3.0f < foot.y - foot.h, line << " runs into the foot");
			++lines;
		}
		CHECK_MESSAGE(lines >= 2, name << ": " << told->value);
		look_b_read::readable(h.ui->draw(), panel.x, panel.y, panel.w, name);
	}
	// an open tile out of order with its neighbour: nothing while nickel is hidden
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("ptable:27", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	CHECK(find("Cobalt").h == 0.0f);
	// on a hidden one again, then away: its words go a little each frame
	REQUIRE(h.seen("ptable:12", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	const auto alpha = [&](const std::string &words) { // (0 where it is not drawn)
		const lab::DrawCommand c = find(words);
		return c.h > 0.0f ? static_cast<int>(c.color & 0xffu) : 0;
	};
	int last = alpha("Not found yet");
	CHECK(last > 200);
	h.x = 700.0f;
	h.y = 900.0f;
	int most = 0;
	for (int k = 0; k < 40; ++k) {
		h.frame();
		const int now = alpha("Not found yet");
		most = std::max(most, std::abs(now - last));
		last = now;
	}
	CHECK(last == 0);
	CHECK(most < 60);
	CHECK(find("How to read it").h > 0.0f);
}

TEST_CASE("periodic hints: once found, nickel says that it is lighter than cobalt before it, where its hint had missed (Stage 1964)") {
	Hand h;
	open_table(h, {});
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.seen("ptable:28", x, y));
	h.glide(x, y, 0.5);
	h.pause(0.6);
	const lab::DrawList &d = h.ui->draw();
	bool said = false;
	for (const lab::DrawCommand &c : d.commands) {
		said = said || (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).rfind("Lighter than cobalt before it", 0) == 0);
	}
	CHECK(said);
}
