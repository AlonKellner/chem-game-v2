// (Stage 1768, Year1's finding 2026-12-30: a funnel standing on a flask showed none of its labels, a goal's among them, in only_red and
// who_goes_first; GAME_SPEC §13.10) a vessel wears its labels where it stands: on the bench, under something, or on a mouth.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <vector>

TEST_CASE("funnel labels: in every puzzle a funnel standing on a vessel wears its declared labels, at a person's pace: frames of 1/60 s (Stage 1768)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto data_file = [](const std::string &path) { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	std::set<std::string> names;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		names.insert(f.path().stem().string());
	}
	int funnels = 0, labelled = 0;
	for (const std::string &n : names) {
		if (!ui->choose(n, why)) {
			continue;
		}
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
		// a funnel is put on a flask of the puzzle, as the player would (a script's attach)
		for (const lab::ItemView &i : std::vector<lab::ItemView>(ui->lab().view().items)) {
			if (i.kind != "vessel" || i.glassware.find("funnel") == std::string::npos) {
				continue;
			}
			for (const lab::ItemView &o : std::vector<lab::ItemView>(ui->lab().view().items)) {
				std::string no;
				if (o.kind == "vessel" && o.glassware.find("flask") != std::string::npos && ui->lab().command("{\"do\": \"attach\", \"item\": \"" + i.id + "\", \"to\": \"" + o.id + "\"}", no)) {
					break;
				}
			}
		}
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
		const lab::LabView view = ui->lab().view(); // a copy
		const std::vector<lab::a11y::Element> tree = ui->elements();
		for (const lab::ItemView &i : view.items) {
			if (i.kind != "vessel" || i.glassware.find("funnel") == std::string::npos || i.place != "on") {
				continue;
			}
			++funnels;
			size_t worn = 0;
			for (const lab::a11y::Element &e : tree) {
				worn += e.name.rfind("label:" + i.id + ":", 0) == 0 ? 1 : 0;
			}
			if (!i.labels.empty()) {
				++labelled;
				CHECK_MESSAGE(worn >= i.labels.size(), n << ": the funnel " << i.id << " on a mouth declares " << i.labels.size() << " labels and wears " << worn);
			}
		}
	}
	CHECK(funnels >= 2);
	CHECK(labelled >= 1);
	MESSAGE(funnels << " funnels on a mouth, " << labelled << " with labels");
}
