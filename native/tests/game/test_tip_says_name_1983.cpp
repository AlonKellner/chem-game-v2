// The tip's chip says a solid by its name (Stage 1983, GAME_SPEC §13.3 "What the pair can do"): the everyday name its card
// says ("tip in the blue crystals"), never the data's ("copper_sulfate_pentahydrate"); and where a bench keeps a secret, "the
// solid" alone, whatever the vessel holds. What is drawn is what is spoken: the chip's label in the element tree.
#include "lab/actions.hpp"
#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Ui> bench(const std::string &json_text) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(json_text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}

// every puzzle's and every experiment's bench, by its id
std::map<std::string, std::string> benches() {
	std::map<std::string, std::string> out;
	for (const char *list : { "data/puzzles.json", "data/experiments.json" }) {
		const nlohmann::json all = nlohmann::json::parse(pupil::read(list));
		for (const nlohmann::json &e : all.at("experiments")) {
			if (e.contains("bench") && e.at("bench").is_string()) {
				out[e.at("id").get<std::string>()] = pupil::read("data/" + e.at("bench").get<std::string>());
			}
		}
	}
	return out;
}

std::string beaker_and_flask(const std::string &species) {
	nlohmann::json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 } } } };
	b["items"] = nlohmann::json::array();
	b["items"].push_back({ { "id", "jar" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 10, 22 } }, { "contents", { { species, { { "g", 3 } } } } } });
	b["items"].push_back({ { "id", "flask" }, { "kind", "vessel" }, { "glassware", "conical_flask" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 28, 22 } } });
	return b.dump();
}

// a hand's glide to a name over half a second, every frame drawn, and a press there
void press(lab::Ui &ui, const std::string &what, bool right = false) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), "not on the screen: " << what);
	for (int f = 30; f >= 0; --f) {
		ui.pointer(x + 4.0f * static_cast<float>(f), y, false);
		ui.frame(1.0 / 60.0);
	}
	const int mods = right ? lab::Ui::ModRight : 0;
	ui.pointer(x, y, false, mods);
	ui.pointer(x, y, true, mods);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false, mods);
	for (int f = 0; f < 10; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

struct Chip {
	std::string name, label;
	float w = 0.0f;
};
std::vector<Chip> tips(lab::Ui &ui) {
	std::vector<Chip> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("panel:tip:", 0) == 0) {
			out.push_back({ e.name, e.label, e.w });
		}
	}
	return out;
}

} // namespace

TEST_CASE("tip says name: every solid any puzzle or experiment sets out is tipped by the name its card says, never the data's, its words whole in the chip (Stage 1983)") {
	std::set<std::string> solids;
	for (const auto &[id, text] : benches()) {
		std::string why;
		const std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, id << ": " << why);
		for (const lab::ItemView &v : ui->lab().view().items) {
			for (const lab::SubstanceView &s : v.contents) {
				if (s.phase == 's' && !s.wall) {
					solids.insert(s.species);
				}
			}
		}
	}
	CHECK(solids.size() > 25);
	CHECK(solids.count("copper_sulfate_pentahydrate") == 1);
	int mixes = 0;
	for (const std::string &species : solids) {
		INFO(species);
		const lab::SubstanceName *named = lab::name_of(species);
		REQUIRE(named != nullptr);
		std::unique_ptr<lab::Ui> ui = bench(beaker_and_flask(species));
		press(*ui, "item:jar");
		press(*ui, "item:flask", true);
		std::vector<Chip> shown = tips(*ui);
		REQUIRE(shown.size() == 1);
		// (a hydroxide takes up the air's carbon dioxide as it stands: a trace of its carbonate is in it, a mix, tipped as one (Stage 1511))
		size_t kinds = 0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			kinds += v.id != "jar" ? 0 : static_cast<size_t>(std::count_if(v.contents.begin(), v.contents.end(), [](const lab::SubstanceView &s) { return s.phase == 's' && !s.wall; }));
		}
		const std::string said = kinds > 1 ? "solid" : named->first();
		mixes += kinds > 1 ? 1 : 0;
		CHECK((kinds == 1 || species.find("hydroxide") != std::string::npos));
		CHECK(shown[0].name == "panel:tip:" + (kinds > 1 ? std::string("solid") : species)); // (what a lesson and a script call it stays)
		CHECK(shown[0].label == "tip in the " + said);
		CHECK(shown[0].label.find('_') == std::string::npos);
		for (const char c : { '1', '.', '2', '5' }) { // (an amount typed: its longest words)
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			ui->frame(1.0 / 60.0);
		}
		shown = tips(*ui);
		REQUIRE(shown.size() == 1);
		CHECK(shown[0].label == "tip 1.25 g of the " + said);
		CHECK(shown[0].w >= 8.4f * static_cast<float>(shown[0].label.size()) + 20.0f);
	}
	MESSAGE(solids.size() << " solids, " << mixes << " of them with a trace of another as they stand");
}

TEST_CASE("tip says name: where a bench keeps a secret the chip says \"the solid\" and no name, of every vessel with a solid in it (Stage 1983)") {
	int secret = 0, pairs = 0;
	for (const auto &[id, text] : benches()) {
		std::unique_ptr<lab::Ui> ui = bench(text);
		if (!ui->lab().view().secret) {
			continue;
		}
		++secret;
		const std::vector<lab::ItemView> items = ui->lab().view().items;
		for (const lab::ItemView &v : items) {
			const bool solid = std::any_of(v.contents.begin(), v.contents.end(), [](const lab::SubstanceView &s) { return s.phase == 's' && !s.wall; });
			if (!solid || v.kind != "vessel" || v.place != "bench") {
				continue;
			}
			const auto onto = std::find_if(items.begin(), items.end(), [&](const lab::ItemView &t) {
				const std::vector<lab::PairAction> all = t.id == v.id || t.place != "bench" ? std::vector<lab::PairAction>{} : lab::actions(v, t, true);
				return std::any_of(all.begin(), all.end(), [](const lab::PairAction &a) { return a.name.rfind("tip:", 0) == 0; });
			});
			if (onto == items.end()) {
				continue;
			}
			INFO(id << ": " << v.id << " over " << onto->id);
			std::unique_ptr<lab::Ui> now = bench(text); // (each pair on a bench as it opens)
			press(*now, "item:" + v.id);
			press(*now, "item:" + onto->id, true);
			const std::vector<Chip> shown = tips(*now);
			REQUIRE(shown.size() == 1);
			CHECK(shown[0].name == "panel:tip:solid");
			CHECK(shown[0].label == "tip in the solid");
			++pairs;
		}
	}
	MESSAGE(secret << " benches keep a secret; " << pairs << " of their vessels hold a solid a hand can tip");
	CHECK(secret > 10);
	CHECK(pairs > 10);
}
