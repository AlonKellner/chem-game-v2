// The first year's experiments' tests share these (Stage 836): each experiment's tests are in a file of its own,
// test_first_year_<id>.cpp, so stages that add experiments do not meet in one file.
#pragma once

#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace first_year {

using lab::TutorialView;
using pupil::Pupil;


inline void completed(Pupil &p) {
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
}

inline double value_of(Pupil &p, const std::string &expression) {
	double v = 0.0;
	std::string why;
	REQUIRE_MESSAGE(lab::evaluate(expression, p.ui->lab().view(), v, why), why);
	return v;
}

// what the pupil's own readings work out to, for each number of the report, and each within its tolerance of the truth
inline std::vector<double> worked_out(Pupil &p) {
	std::vector<double> all;
	for (const auto &item : p.ui->tutorial()->report()) {
		if (!item.choices.empty()) {
			all.push_back(std::nan(""));
			continue;
		}
		const double truth = value_of(p, item.truth), mine = value_of(p, item.answer);
		MESSAGE(item.label, ": ", mine, " against ", truth);
		CHECK(std::abs(mine - truth) <= item.tolerance * (item.relative ? std::abs(truth) : 1.0));
		all.push_back(mine);
	}
	return all;
}

// typed on the card, the choices left, and checked
inline void report(Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		if (std::isnan(typed[k])) {
			continue;
		}
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.4g", typed[k]);
		p.type(number);
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
}


} // namespace first_year
