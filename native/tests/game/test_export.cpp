// Exports (Stage 145, GAME_SPEC §13.9): what each instrument states of a reading, held to the readings the lab makes;
// the notebook, the plot, the report and a spectrum as files another program reads
#include "lab/lab.hpp"
#include "lab/notebook.hpp"

#include "part.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string text_of(const std::filesystem::path &file) {
	std::ifstream in(file);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// A reading, what its instrument follows, and the quantity it is of
struct Followed {
	std::string what;
	double reading = 0.0, follows = 0.0;
};

// Every instrument's reading an item shows, with what it follows: its thermometer the temperature it lags to, its
// meters their truths, its marks or scale their volume, a balance its load's conventional mass less its tare
std::vector<Followed> readings_of(const lab::ItemView &v) {
	std::vector<Followed> out;
	if (v.kind == "vessel") {
		if (v.read_c) {
			out.push_back({ "celsius", *v.read_c, v.celsius + v.read_lag_k });
		}
		if (v.read_ph && v.ph) {
			out.push_back({ "ph", *v.read_ph, *v.ph });
		}
		if (v.read_us_cm && v.us_cm) {
			out.push_back({ "us_cm", *v.read_us_cm, *v.us_cm });
		}
		if (v.read_kpa) {
			out.push_back({ "kpa", *v.read_kpa, v.pressure_kpa });
		}
		if (v.read_ml) {
			if (v.scale_ml) {
				out.push_back({ "scale_ml", *v.read_ml, *v.scale_ml });
			} else if (v.syringe) {
				out.push_back({ "plunger_ml", *v.read_ml, v.plunger_ml });
			} else if (v.tolerance_ml > 0.0 && v.graduation_ml > 0.0) {
				out.push_back({ "liquid_ml", *v.read_ml, v.condensed_ml }); // a graduated cylinder reads what it holds
			} else {
				out.push_back({ "liquid_ml", *v.read_ml, v.liquid_ml });
			}
		}
	}
	if (v.kind == "balance" && v.display_g) {
		out.push_back({ "reads_g", *v.display_g, v.gross_g - v.tare_g });
	}
	return out;
}

} // namespace

// ctest: parts 4
TEST_CASE("exports: what an instrument states holds every reading it makes, on every shipped bench (Stage 145)") {
	// GAME_SPEC §13.9: a reading within its instrument's stated error and half its resolution of what it follows, so
	// the uncertainty an export gives is the one the readings keep to (as I1, §18)
	std::vector<std::filesystem::path> benches;
	for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::path(CHEM_REPO_ROOT) / "data" / "benches")) {
		if (entry.path().extension() == ".json") {
			benches.push_back(entry.path());
		}
	}
	std::sort(benches.begin(), benches.end());
	REQUIRE(benches.size() > 50);
	int held = 0;
	double closest = 0.0; // the largest share of its statement a reading came to
	std::vector<std::string> kinds;
	for (size_t b = 0; b < benches.size(); ++b) {
		if (!part().mine(b)) {
			continue;
		}
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(text_of(benches[b]), why);
		INFO(benches[b].filename().string() << ": " << why);
		REQUIRE(l != nullptr);
		for (int moment = 0; moment < 2; ++moment) {
			if (moment == 1) {
				REQUIRE(l->advance(120, why)); // and once its things have warmed, mixed and settled a little
			}
			const lab::LabView view = l->view();
			for (const lab::ItemView &v : view.items) {
				for (const Followed &f : readings_of(v)) {
					const std::optional<lab::Stated> s = lab::stated(view, lab::Quantity{ v.id, f.what, "g" }, f.reading);
					INFO(v.id << "." << f.what << ": " << f.reading << " of " << f.follows);
					REQUIRE(s.has_value());
					CHECK(std::fabs(f.reading - f.follows) <= s->error + 0.5 * s->resolution + 1e-9 * std::max(1.0, std::fabs(f.follows)));
					CHECK(s->resolution > 0.0);
					closest = std::max(closest, std::fabs(f.reading - f.follows) / (s->error + 0.5 * s->resolution));
					if (std::find(kinds.begin(), kinds.end(), s->instrument) == kinds.end()) {
						kinds.push_back(s->instrument);
					}
					++held;
				}
			}
		}
	}
	MESSAGE(held << " readings held, by " << kinds.size() << " instruments; the closest " << closest << " of its statement");
	CHECK(held > 20 / part().count);
	CHECK(closest > 0.5); // and no statement loose: the offsets drawn come near their bounds
}

TEST_CASE("exports: a stated uncertainty is GUM's type B, and a reading past its statement is seen (Stage 145)") {
	// u = sqrt(a^2 / 3 + r^2 / 12): a thermometer's 0.2 and 0.1 C, 0.1190
	const lab::Stated t{ "thermometer", 0.2, 0.1 };
	CHECK(t.uncertainty() == doctest::Approx(std::sqrt(0.04 / 3.0 + 0.01 / 12.0)));
	CHECK(lab::Stated{ "written", 0.0, 0.0 }.uncertainty() == 0.0);
	// the check above fires on a reading drawn past its error (the self-test of what it holds)
	const double reading = 25.0 + t.error + t.resolution;
	CHECK_FALSE(std::fabs(reading - 25.0) <= t.error + 0.5 * t.resolution);
}
