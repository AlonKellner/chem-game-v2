// (Stage 1945, F12/F13; GAME_SPEC §13.10) a bench that keeps a vessel's volume (limits "secret", hides "volume") gives it away nowhere: not in the pour
// slider's words on the screen, nor in what the element tree speaks, with the vessel in the hand over another and the pour panel pinned.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/limits.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string figure(double ml, const char *fmt) {
	char buf[64];
	std::snprintf(buf, sizeof buf, fmt, ml);
	return std::string(buf) + " mL";
}

} // namespace

TEST_CASE("secret volume: no hidden figure in the drawn or the spoken words of a pour, in any puzzle that keeps a volume (Stage 1945, at a person's pace)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int benches = 0, held = 0;
	std::vector<std::string> leaks;
	for (const nlohmann::json &p : all["experiments"]) {
		const std::string bench_path = p["bench"].get<std::string>();
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + bench_path));
		if (!bench.contains("limits") || !bench["limits"].contains("secret")) {
			continue;
		}
		if (bench["limits"].value("readings", std::string()) == "instruments") {
			continue; // (the bench whose figures come from its instruments: they tell the volume they read, by design; TDD_1945 names them)
		}
		std::string why;
		auto ui = lab::Ui::open(pupil::read("data/" + bench_path), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		const lab::LabView v = ui->lab().view();
		++benches;
		for (const lab::ItemView &src : v.items) {
			if (src.kind != "vessel" || src.liquid_ml < 5.0 || !(v.secret && v.limits.hides(src.id, "volume"))) {
				continue;
			}
			int targets = 0; // (two targets a source: the pour's panel is the same over any; the whole walk was 12 min)
			for (const lab::ItemView &to : v.items) {
				if (to.id == src.id || to.kind != "vessel" || targets >= 2) {
					continue;
				}
				++targets;
				auto s = lab::Ui::open(pupil::read("data/" + bench_path), why);
				REQUIRE(s != nullptr);
				s->whole_view();
				for (int f = 0; f < 30; ++f) {
					s->frame(1.0 / 60.0);
				}
				const auto told = [&s]() {
					std::string t = s->draw().text;
					for (const lab::a11y::Element &e : s->elements()) {
						t += "\n" + e.label + " | " + e.value;
					}
					return t;
				};
				const std::string before = told(); // a figure the bench itself writes (a goal's text, a tag) is not the pour's
				float x = 0, y = 0, tx = 0, ty = 0;
				if (!s->locate("item:" + src.id, x, y) || !s->locate("item:" + to.id, tx, ty)) {
					continue;
				}
				s->pointer(x, y, false, 0);
				s->pointer(x, y, true, 0);
				s->pointer(x, y, false, 0);
				for (int f = 0; f < 30; ++f) {
					s->frame(1.0 / 60.0);
				}
				s->pointer(tx, ty, false, 0);
				for (int f = 0; f < 60; ++f) {
					s->frame(1.0 / 60.0);
					s->draw();
				}
				float sx = 0, sy = 0;
				if (s->locate("panel:slider@0.5", sx, sy)) {
					s->focus("panel:slider@0.5");
					s->key(lab::Ui::KeyRight);
					for (int f = 0; f < 30; ++f) {
						s->frame(1.0 / 60.0);
						s->draw();
					}
					++held;
				}
				const std::string said = told();
				for (const char *fmt : { "%.0f", "%.1f" }) {
					if (said.find(figure(src.liquid_ml, fmt)) != std::string::npos && before.find(figure(src.liquid_ml, fmt)) == std::string::npos) {
						leaks.push_back(p["id"].get<std::string>() + ": " + src.id + " over " + to.id + " tells " + figure(src.liquid_ml, fmt));
					}
				}
			}
		}
	}
	for (const std::string &l : leaks) {
		FAIL_CHECK(l);
	}
	CHECK_MESSAGE(benches >= 10, benches << " secret benches walked");
	CHECK_MESSAGE(held >= 5, held << " pinned pour panels read");
	MESSAGE("secret benches " << benches << ", pinned panels " << held);
}
