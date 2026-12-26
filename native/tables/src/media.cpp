// A table set's media (GAME_SPEC §12.3 "A table's media"; Stage 478): data/optics/media.json and the tables it names,
// read into chem::optics::MediaDef. What chem_datagen computed and printed as switches over the species' indices
// (Stages 16 to 460), computed in the same order; its exponentials and logarithms chem::portable's since Stage 478.
#include "detail.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <sstream>
#include <tuple>

namespace chemdata::detail {

namespace {

using chem::optics::MediaDef;
using chem::optics::Spectrum;

int32_t add(MediaDef &def, const std::vector<double> &values) {
	Spectrum s{};
	for (size_t i = 0; i < s.size(); ++i) {
		s[i] = values[i];
	}
	def.spectra.push_back(s);
	return static_cast<int32_t>(def.spectra.size() - 1);
}

int32_t add_lwir(MediaDef &def, const std::vector<double> &values) {
	chem::optics::LwirSpectrum s{};
	for (size_t i = 0; i < s.size(); ++i) {
		s[i] = values[i];
	}
	def.lwir.push_back(s);
	return static_cast<int32_t>(def.lwir.size() - 1);
}

// a column of a table at 1 nm, 380 to 780 nm
Spectrum column_of(const Files &files, const std::string &file, size_t column) {
	std::istringstream in(text_of(files, "optics/" + file));
	std::vector<double> values;
	std::string line;
	while (std::getline(in, line)) {
		if (line.empty() || line[0] == '#') {
			continue;
		}
		std::vector<double> cells;
		std::stringstream row(line);
		std::string cell;
		while (std::getline(row, cell, ',')) {
			cells.push_back(number(cell));
		}
		if (cells.size() <= column || static_cast<size_t>(cells[0]) != 380 + values.size()) {
			fail(file, "is not a table at 1 nm from 380 nm");
		}
		values.push_back(cells[column]);
	}
	if (values.size() != 401) {
		fail(file, "does not run from 380 to 780 nm");
	}
	Spectrum s{};
	std::copy(values.begin(), values.end(), s.begin());
	return s;
}

} // namespace

chem::optics::MediaDef read_media(const Files &files, const TableSet &set) {
	const std::vector<SpeciesRow> &species = set.species;
	const std::optional<chem::SpeciesTable> &table = set.made;
	const std::string media_file = files.where + "optics/media.json";
	const json media = load(files, "optics/media.json", "chem-optics/1");
	MediaDef def;
	def.species.resize(species.size());
	std::map<int, std::vector<double>> absorbs; // (Stage 63) each absorber's spectrum, for the formula units of its ions
	std::map<int, json> metals; // (Stage 582) each metal's measured n + ik, as an nk_table, for a liquid this set made of it
	for (const auto &[name, m] : media.at("media").items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				index = static_cast<int>(i);
			}
		}
		if (index < 0) {
			fail(media_file, "\"" + name + "\" is not a species");
		}
		MediaDef::Species &of = def.species[static_cast<size_t>(index)];
		const std::string kind = m.at("kind").get<std::string>();
		// A measured table in data/optics (nm, then its values). An absorber's: coefficients per metre, summed,
		// over the concentration it has as a pure liquid (its mol_per_litre), as a molar absorptivity (decadic,
		// L/mol/cm); or, with "units": "L/mol/cm", the molar absorptivity itself. A reflector's: its diffuse
		// reflectance, a fraction (Stage 23).
		std::vector<std::pair<double, double>> measured;
		if (m.contains("nk")) {
			// (Stage 92) a metal's: its measured n + ik (nm, n, k), its reflectance at normal incidence by Fresnel,
			// R = ((n - 1)^2 + k^2) / ((n + 1)^2 + k^2), at each measured point
			const std::string file = m.at("nk").get<std::string>();
			std::string text;
			if (!files.read || !files.read("optics/" + file, text) || kind != "reflect" || m.contains("table")) {
				fail(media_file, "\"" + name + "\": an n + k table is a reflector's, in data/optics, in place of a table");
			}
			std::istringstream in(text);
			std::string line;
			while (std::getline(in, line)) {
				if (line.empty() || line[0] == '#') {
					continue;
				}
				std::vector<double> cells;
				std::stringstream row(line);
				std::string cell;
				while (std::getline(row, cell, ',')) {
					cells.push_back(number(cell));
				}
				if (cells.size() != 3 || !(cells[1] > 0.0) || !(cells[2] >= 0.0) || (!measured.empty() && cells[0] <= measured.back().first)) {
					fail(file, "is not a table of ascending wavelengths, each with n over 0 and k at least 0");
				}
				const double n = cells[1], k = cells[2];
				measured.emplace_back(cells[0], ((n - 1.0) * (n - 1.0) + k * k) / ((n + 1.0) * (n + 1.0) + k * k));
				metals[index].push_back(json::array({ cells[0], n, k }));
			}
			of.metal = true; // (Stage 589)
			if (measured.empty() || measured.front().first > 380.0 || measured.back().first < 780.0) {
				fail(file, "does not run from 380 to 780 nm");
			}
		}
		if (m.contains("fine")) {
			// (Stage 92) a solid that darkens as fine grains (a metal's spongy deposit): under `below_um`, its
			// reflectance times `factor`
			const json &f = m.at("fine");
			const double below = f.at("below_um").get<double>(), factor = f.at("factor").get<double>();
			if (kind != "reflect" || !(below > 0.0) || !(factor > 0.0 && factor <= 1.0)) {
				fail(media_file, "\"" + name + "\": a reflector's fine grains are under a size over 0, their factor over 0 and at most 1");
			}
			of.fines = true;
			of.fine = chem::optics::Fine{ below, factor };
		}
		if (m.contains("table")) {
			const std::string file = m.at("table").get<std::string>();
			std::string text;
			const bool there = files.read && files.read("optics/" + file, text);
			const std::string units = m.value("units", std::string(kind == "reflect" ? "fraction" : "per_metre"));
			const bool absorptivity = kind == "absorb" && units == "L/mol/cm", reflectance = kind == "reflect" && units == "fraction";
			if (!there || !(absorptivity || reflectance || (kind == "absorb" && units == "per_metre" && m.contains("mol_per_litre")))) {
				fail(media_file, "\"" + name + "\": a table is named in data/optics: an absorber's per metre with its mol_per_litre, or in L/mol/cm; a reflector's as a fraction");
			}
			std::istringstream in(text);
			std::string line;
			while (std::getline(in, line)) {
				if (line.empty() || line[0] == '#' || line[0] == 'n') {
					continue;
				}
				std::vector<double> cells;
				std::stringstream row(line);
				std::string cell;
				while (std::getline(row, cell, ',')) {
					cells.push_back(number(cell));
				}
				double sum = 0.0;
				for (size_t c = 1; c < cells.size(); ++c) {
					sum += cells[c];
				}
				if (cells.size() < 2 || (!measured.empty() && cells[0] <= measured.back().first)) {
					fail(file, "is not a table of ascending wavelengths");
				}
				measured.emplace_back(cells[0], absorptivity || reflectance ? sum : sum / 100.0 / chem::portable::log(10.0) / m.at("mol_per_litre").get<double>());
			}
			if (measured.empty() || measured.front().first > 380.0 || measured.back().first < 780.0) {
				fail(file, "does not run from 380 to 780 nm");
			}
		}
		std::vector<double> values(401, 0.0);
		for (size_t i = 0; i < values.size(); ++i) {
			const double nm = 380.0 + static_cast<double>(i);
			double v = m.value("base", 0.0);
			for (size_t k = 0; k + 1 < measured.size(); ++k) {
				if (nm >= measured[k].first && nm <= measured[k + 1].first) {
					v += measured[k].second + (measured[k + 1].second - measured[k].second) * (nm - measured[k].first) / (measured[k + 1].first - measured[k].first);
					break;
				}
			}
			if (kind == "absorb") {
				const double wavenumber = 1e7 / nm;
				for (const json &b : m.value("bands", json::array())) {
					const double d = (wavenumber - b.at("centre_cm1").get<double>()) / b.at("fwhm_cm1").get<double>();
					v += b.at("peak").get<double>() * chem::portable::exp(-4.0 * chem::portable::log(2.0) * d * d);
				}
			} else if (kind == "reflect") {
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * chem::portable::exp(-d * d);
				}
			} else if (kind == "transmit") {
				v += m.at("rise").get<double>() / (1.0 + chem::portable::exp(-(nm - m.at("edge_nm").get<double>()) / m.at("edge_width_nm").get<double>()));
			} else {
				fail(media_file, "\"" + name + "\": a kind is absorb, reflect or transmit");
			}
			if (v < 0.0 || (kind != "absorb" && v > 1.0)) {
				fail(media_file, "\"" + name + "\": a reflectance or a transmittance is between 0 and 1");
			}
			values[i] = v;
		}
		of.spectrum = add(def, values);
		// narrow lines are kept as lines: read where each point falls, never averaged over a nanometre
		for (const json &l : m.value("lines", json::array())) {
			if (kind != "absorb" || !(l.at("fwhm_nm").get<double>() > 0.0) || !(l.at("peak").get<double>() >= 0.0)) {
				fail(media_file, "\"" + name + "\": a line is an absorber's, with a width and a peak at least 0");
			}
			of.lines.push_back(chem::optics::Line{ l.at("centre_nm").get<double>(), l.at("fwhm_nm").get<double>(), l.at("peak").get<double>() });
		}
		of.kind = kind == "absorb" ? chem::optics::Kind::Absorb : kind == "reflect" ? chem::optics::Kind::Reflect : chem::optics::Kind::Transmit;
		if (kind == "absorb") {
			absorbs[index] = values;
		}
	}
	// (Stage 63) a retired formula unit absorbs as its ions together, each by its count (copper sulfate as its Cu2+):
	// a view or a scene that names one sees what its ions would
	for (size_t i = 0; i < species.size(); ++i) {
		if (!species[i].retired) {
			continue;
		}
		std::vector<double> sum(401, 0.0);
		bool any = false;
		for (const auto &[ion, count] : table->as_species(chem::SpeciesId{ static_cast<int32_t>(i) })) {
			const auto found = absorbs.find(ion.index);
			if (found == absorbs.end()) {
				continue;
			}
			any = true;
			for (size_t k = 0; k < sum.size(); ++k) {
				sum[k] += static_cast<double>(count) * found->second[k];
			}
		}
		if (any) {
			if (def.species[i].kind != chem::optics::Kind::None) {
				fail(media_file, "\"" + species[i].id + "\": a retired formula unit absorbs as its ions: it has no medium of its own");
			}
			def.species[i].spectrum = add(def, sum);
			def.species[i].kind = chem::optics::Kind::Absorb;
		}
	}
	// a refractive index at 1 nm from a Sellmeier formula (micrometres) or a table fitted by Cauchy's: a clear
	// dielectric's, k nought; or (Stage 78) a measured table of n and k, a metal's, read between its points linearly in
	// the dielectric function (n + ik)^2 against the photon's energy, as such sources tabulate it
	const auto index_of = [&](const std::string &name, const json &m, std::vector<double> &k_out) {
		std::vector<double> n(401, 0.0);
		k_out.assign(401, 0.0);
		if (m.contains("nk_table")) {
			std::vector<std::array<double, 3>> rows; // (eV, eps1, eps2), by energy
			for (const json &row : m.at("nk_table")) {
				const double nm = row.at(0).get<double>(), nn = row.at(1).get<double>(), kk = row.at(2).get<double>();
				if (!(nm > 0.0 && nn > 0.0 && kk >= 0.0)) {
					fail(media_file, "\"" + name + "\": an nk_table row needs a wavelength, n > 0 and k >= 0");
				}
				rows.push_back({ 1239.841984 / nm, nn * nn - kk * kk, 2.0 * nn * kk });
			}
			std::sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) { return a[0] < b[0]; });
			if (rows.size() < 2 || rows.front()[0] > 1239.841984 / 780.0 || rows.back()[0] < 1239.841984 / 380.0) {
				fail(media_file, "\"" + name + "\": an nk_table must span 380 to 780 nm (no extrapolation)");
			}
			for (size_t i = 0; i < n.size(); ++i) {
				const double ev = 1239.841984 / (380.0 + static_cast<double>(i));
				size_t j = 1;
				while (j + 1 < rows.size() && rows[j][0] < ev) {
					++j;
				}
				const double t = (ev - rows[j - 1][0]) / (rows[j][0] - rows[j - 1][0]);
				const double e1 = rows[j - 1][1] + t * (rows[j][1] - rows[j - 1][1]), e2 = rows[j - 1][2] + t * (rows[j][2] - rows[j - 1][2]);
				// n + ik = sqrt(e1 + i e2), the root with n and k both positive
				const double mod = std::sqrt(e1 * e1 + e2 * e2);
				n[i] = std::sqrt((mod + e1) / 2.0);
				k_out[i] = std::sqrt((mod - e1) / 2.0);
			}
			return n;
		}
		if (m.contains("sellmeier_um")) {
			for (size_t i = 0; i < n.size(); ++i) {
				const double um = (380.0 + static_cast<double>(i)) / 1000.0, l2 = um * um;
				double sum = 1.0;
				for (const json &term : m.at("sellmeier_um")) {
					sum += term.at(0).get<double>() * l2 / (l2 - term.at(1).get<double>());
				}
				n[i] = std::sqrt(sum);
			}
		} else if (m.contains("table")) {
			// least squares for n = A + B / l^2 + C / l^4 (l in micrometres): the normal equations, 3 x 3
			double a[3][4] = {};
			for (const json &row : m.at("table")) {
				const double um = row.at(0).get<double>() / 1000.0, x[3] = { 1.0, 1.0 / (um * um), 1.0 / (um * um * um * um) }, y = row.at(1).get<double>();
				for (int r = 0; r < 3; ++r) {
					for (int c = 0; c < 3; ++c) {
						a[r][c] += x[r] * x[c];
					}
					a[r][3] += x[r] * y;
				}
			}
			for (int k = 0; k < 3; ++k) {
				for (int r = k + 1; r < 3; ++r) {
					const double f = a[r][k] / a[k][k];
					for (int c = k; c < 4; ++c) {
						a[r][c] -= f * a[k][c];
					}
				}
			}
			double coef[3];
			for (int k = 2; k >= 0; --k) {
				double v = a[k][3];
				for (int c = k + 1; c < 3; ++c) {
					v -= a[k][c] * coef[c];
				}
				coef[k] = v / a[k][k];
			}
			const auto cauchy = [&](double nm) { const double um = nm / 1000.0; return coef[0] + coef[1] / (um * um) + coef[2] / (um * um * um * um); };
			for (const json &row : m.at("table")) {
				if (std::fabs(cauchy(row.at(0).get<double>()) - row.at(1).get<double>()) > 2e-4) {
					fail(media_file, "\"" + name + "\": the Cauchy fit misses its table by more than 2e-4");
				}
			}
			for (size_t i = 0; i < n.size(); ++i) {
				n[i] = cauchy(380.0 + static_cast<double>(i));
			}
		} else {
			fail(media_file, "\"" + name + "\": an index is a sellmeier_um formula, a table or an nk_table");
		}
		for (const double v : n) {
			if (!(v >= 1.0 && v < 3.0)) {
				fail(media_file, "\"" + name + "\": an index outside [1, 3)");
			}
		}
		return n;
	};
	// refractive indices at 1 nm, and the density of what has one (for a wall's thickness); a metal's k (Stage 78)
	const json index_entries = media.value("indices", json::object()); // held: items() of a temporary would dangle
	for (const auto &[name, m] : index_entries.items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				index = static_cast<int>(i);
			}
		}
		if (index < 0) {
			fail(media_file, "an index for \"" + name + "\", which is not a species");
		}
		std::vector<double> k;
		const std::vector<double> n = index_of(name, m, k);
		MediaDef::Species &of = def.species[static_cast<size_t>(index)];
		of.index = add(def, n);
		if (std::any_of(k.begin(), k.end(), [](double v) { return v > 0.0; })) {
			of.extinction = add(def, k);
			of.metal = of.metal || species[static_cast<size_t>(index)].phase->phase == chem::Phase::Liquid; // (Stage 589: mercury)
		}
		of.index_density = m.value("density_g_cm3", 0.0);
	}
	// (Stage 582) a liquid this set made of a solid, with no index of its own: a metal's (its solid reflects by a measured
	// n + ik) is its solid's, so it is seen as a liquid metal, as mercury is; its melt's own is not measured here
	for (size_t i = 0; i < species.size(); ++i) {
		MediaDef::Species &of = def.species[i];
		const auto solid = metals.find(species[i].made_from);
		if (species[i].made_from < 0 || species[i].phase->phase != chem::Phase::Liquid || of.index >= 0 || solid == metals.end()) {
			continue;
		}
		std::vector<double> k;
		const std::vector<double> n = index_of(species[i].id, json{ { "nk_table", solid->second } }, k);
		of.index = add(def, n);
		of.extinction = add(def, k);
		of.metal = true; // (Stage 589)
	}
	// (Stage 532) a solid this set made of a liquid, with no medium of its own: a metal's reflects as its liquid does at
	// normal incidence (Fresnel), any other's is white grains ("frozen"; a colourless liquid's crystals scatter all they get)
	for (size_t i = 0; i < species.size(); ++i) {
		MediaDef::Species &of = def.species[i];
		if (species[i].made_from < 0 || species[i].phase->phase != chem::Phase::Solid || of.kind != chem::optics::Kind::None) {
			continue;
		}
		const MediaDef::Species &liquid = def.species[static_cast<size_t>(species[i].made_from)];
		std::vector<double> values(401, media.contains("frozen") ? media.at("frozen").at("base").get<double>() : 0.5);
		if (liquid.extinction >= 0) {
			const auto &n = def.spectra[static_cast<size_t>(liquid.index)], &k = def.spectra[static_cast<size_t>(liquid.extinction)];
			for (size_t w = 0; w < values.size(); ++w) {
				values[w] = ((n[w] - 1.0) * (n[w] - 1.0) + k[w] * k[w]) / ((n[w] + 1.0) * (n[w] + 1.0) + k[w] * k[w]);
			}
		}
		of.spectrum = add(def, values);
		of.kind = chem::optics::Kind::Reflect;
		of.metal = liquid.metal; // (Stage 589: solid mercury)
	}
	// (Stage 460) a solute's molar refraction at the sodium D line, cm3/mol (Lorentz-Lorenz): what it adds to a solution's
	// index; a species, dissolved
	const json refraction_entries = media.value("refractions", json::object());
	for (const auto &[name, m] : refraction_entries.items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			index = species[i].id == name ? static_cast<int>(i) : index;
		}
		if (index < 0) {
			fail(media_file, "a refraction for \"" + name + "\", which is not a species");
		}
		const double r = m.at("cm3_mol").get<double>();
		if (!(r > -10.0 && r < 200.0)) { // (an ion's may be under nought: its split's share of the water it orders, Fajans')
			fail(media_file, "\"" + name + "\": a molar refraction is between -10 and 200 cm3/mol");
		}
		def.species[static_cast<size_t>(index)].refraction = r;
	}
	// optical materials that are no species: by name
	const json material_entries = media.value("materials", json::object());
	for (const auto &[name, m] : material_entries.items()) {
		std::vector<double> k; // (a material's k: none yet is a metal)
		const std::vector<double> n = index_of(name, m, k);
		if (std::any_of(k.begin(), k.end(), [](double v) { return v > 0.0; })) {
			fail(media_file, "\"" + name + "\": a material is a clear dielectric (a metal is a species, or a surface's)");
		}
		def.materials.push_back(MediaDef::Named{ name, add(def, n) });
	}
	// the lab's things that are no substance (Stage 22): what they reflect, and what they emit, by name
	for (const char *section : { "surfaces", "emitters" }) {
		const bool emits = std::string(section) == "emitters";
		const json entries = media.value(section, json::object());
		for (const auto &[name, m] : entries.items()) {
			// (Stage 498) measured light, its energy a nanometre (tools/flame_light.py), against the room's white
			std::vector<std::pair<double, Spectrum>> energies;
			Spectrum white{};
			const json measured = m.value("energy", json::object());
			if (!measured.empty()) {
				if (!emits) {
					fail(media_file, "\"" + name + "\": energy is an emitter's");
				}
				white = column_of(files, "d65.csv", 1);
				for (const auto &[file, share] : measured.items()) {
					energies.emplace_back(m.at("scale").get<double>() * share.get<double>(), column_of(files, file, 1));
				}
			}
			std::vector<double> values(401, 0.0);
			for (size_t i = 0; i < values.size(); ++i) {
				const double nm = 380.0 + static_cast<double>(i);
				double v = m.value("base", 0.0);
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * chem::portable::exp(-d * d);
				}
				if (m.contains("rise")) { // (Stage 1559) a pigment's edge: a logistic rise, as a transmitting medium's
					v += m.at("rise").get<double>() / (1.0 + chem::portable::exp(-(nm - m.at("edge_nm").get<double>()) / m.at("edge_width_nm").get<double>()));
				}
				for (const auto &[share, energy] : energies) {
					v += share * energy[i] / (white[i] / white[560 - 380]);
				}
				if (v < 0.0 || (!emits && v > 1.0)) {
					fail(media_file, "\"" + name + "\": a reflectance is between 0 and 1, and a light at least 0");
				}
				values[i] = v;
			}
			(emits ? def.emitters : def.surfaces).push_back(MediaDef::Named{ name, add(def, values) });
			// (Stage 584) its crystals' faces: their complex index (an nk_table), each face a mirror of it
			if (m.contains("faces")) {
				std::vector<double> k;
				const std::vector<double> n = index_of(name, m.at("faces"), k);
				if (emits || !m.at("faces").contains("nk_table")) {
					fail(media_file, "\"" + name + "\": a surface's faces are an nk_table");
				}
				def.faces_n.push_back(MediaDef::Named{ name, add(def, n) });
				def.faces_k.push_back(MediaDef::Named{ name, add(def, k) });
			}
		}
	}
	// ---- the long-wave infrared, 8-14 um (GAME_SPEC §12.1, Stage 46)
	const json lwir = media.value("lwir", json::object());
	const auto species_index = [&](const std::string &name) {
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				return static_cast<int>(i);
			}
		}
		return -1;
	};
	{
		const json response = lwir.at("response");
		if (response.at("first_nm").get<int>() != 8000 || response.at("last_nm").get<int>() != 14000) {
			fail(media_file, "the long-wave response is the band the tables cover, 8000 to 14000 nm");
		}
	}
	const json lwir_indices = lwir.value("indices", json::object());
	for (const auto &[name, m] : lwir_indices.items()) {
		const int index = species_index(name);
		if (index < 0) {
			fail(media_file, "a long-wave index for \"" + name + "\", which is not a species");
		}
		const std::string file = m.at("table").get<std::string>();
		std::string text;
		if (!files.read || !files.read("optics/" + file, text)) {
			fail(file, "is not in data/optics");
		}
		std::istringstream in(text);
		std::vector<std::array<double, 3>> rows;
		std::string line;
		while (std::getline(in, line)) {
			if (line.empty() || line[0] == '#' || line[0] == 'n') {
				continue;
			}
			std::array<double, 3> r{};
			std::stringstream row(line);
			std::string cell;
			for (double &v : r) {
				if (!std::getline(row, cell, ',')) {
					fail(file, "a row is nm, n, k");
				}
				v = number(cell);
			}
			if ((!rows.empty() && r[0] <= rows.back()[0]) || !(r[1] > 0.0) || r[2] < 0.0) {
				fail(file, "is not a table of ascending wavelengths with n > 0 and k >= 0");
			}
			rows.push_back(r);
		}
		if (rows.empty() || rows.front()[0] > 8000.0 || rows.back()[0] < 14000.0) {
			fail(file, "does not run from 8000 to 14000 nm");
		}
		std::vector<double> n(301), k(301);
		for (size_t i = 0; i < n.size(); ++i) {
			const double nm = 8000.0 + 20.0 * static_cast<double>(i);
			for (size_t j = 0; j + 1 < rows.size(); ++j) {
				if (nm >= rows[j][0] && nm <= rows[j + 1][0]) {
					const double f = (nm - rows[j][0]) / (rows[j + 1][0] - rows[j][0]);
					n[i] = rows[j][1] + (rows[j + 1][1] - rows[j][1]) * f;
					k[i] = rows[j][2] + (rows[j + 1][2] - rows[j][2]) * f;
					break;
				}
			}
		}
		def.species[static_cast<size_t>(index)].lwir_n = add_lwir(def, n);
		def.species[static_cast<size_t>(index)].lwir_k = add_lwir(def, k);
	}
	// grey values by name: a surface's or a solid species' emissivity, a wall's transmittance
	const auto by_name = [&](const char *section, std::vector<MediaDef::NamedValue> &out, bool positive) {
		const json entries = lwir.value(section, json::object());
		for (const auto &[name, v] : entries.items()) {
			const double x = v.get<double>();
			const bool known = media.value("surfaces", json::object()).contains(name) || species_index(name) >= 0;
			if (!known || !(x >= 0.0 && x <= 1.0) || (positive && !(x > 0.0))) {
				fail(media_file, "\"" + name + "\": a long-wave " + section + " is a surface's or a species', between 0 and 1");
			}
			out.push_back(MediaDef::NamedValue{ name, x });
		}
	};
	by_name("emissivity", def.emissivity, true);
	by_name("transmittance", def.transmittance, false);
	{
		const json flames = lwir.value("flames", json::object());
		for (const auto &[name, f] : flames.items()) {
			if (!media.value("emitters", json::object()).contains(name)) {
				fail(media_file, "\"" + name + "\": a long-wave flame is an emitter's");
			}
			const double gas = f.at("gas_per_cm").get<double>(), soot = f.at("soot_per_cm").get<double>();
			if (!(gas >= 0.0) || !(soot >= 0.0)) {
				fail(media_file, "\"" + name + "\": a flame's absorption is at least 0");
			}
			def.flames.push_back(MediaDef::NamedFlame{ name, chem::optics::LwirFlame{ gas, soot } });
		}
	}
	// what scatters in a liquid and is no species (Stage 45): its albedo at 1 nm, its efficiency and its asymmetry
	{
		const json scatterers = media.value("scatterers", json::object()); // (a value: items() of a temporary dangles)
		for (const auto &[name, m] : scatterers.items()) {
			if (m.value("kind", std::string()) != "scatter" || !(m.value("efficiency", 0.0) > 0.0) || !(m.value("asymmetry", 2.0) > -1.0 && m.value("asymmetry", 2.0) < 1.0)) {
				fail(media_file, "\"" + name + "\": a scatterer is of kind scatter, with an efficiency over 0 and an asymmetry in (-1, 1)");
			}
			std::vector<double> values(401, 0.0);
			for (size_t i = 0; i < values.size(); ++i) {
				const double nm = 380.0 + static_cast<double>(i);
				double v = m.value("base", 0.0);
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * chem::portable::exp(-d * d);
				}
				if (v < 0.0 || v > 1.0) {
					fail(media_file, "\"" + name + "\": an albedo is between 0 and 1");
				}
				values[i] = v;
			}
			def.scatterers.push_back(MediaDef::NamedScatterer{ name, add(def, values), m.at("efficiency").get<double>(), m.at("asymmetry").get<double>() });
		}
	}
	return def;
}

} // namespace chemdata::detail

namespace chemdata {

using detail::fail;

bool load_observer(const Files &files, Observer &out, std::string &why) {
	try {
		out.xbar = detail::column_of(files, "cie_1931_2deg.csv", 1);
		out.ybar = detail::column_of(files, "cie_1931_2deg.csv", 2);
		out.zbar = detail::column_of(files, "cie_1931_2deg.csv", 3);
		out.d65 = detail::column_of(files, "d65.csv", 1);
	} catch (const std::exception &e) {
		why = e.what();
		return false;
	}
	return true;
}

bool load_flow(const Files &files, chem::FlowLaw &out, bool &given, std::string &why) {
	given = detail::has(files, "flow.json");
	if (!given) {
		return true;
	}
	try {
		const std::string flow_file = files.where + "flow.json";
		const detail::json f = detail::load(files, "flow.json", "chem-flow/1");
		const detail::json &c = f.at("churchill"), &h = f.at("shah");
		const double numbers[] = { c.at("laminar").get<double>(), c.at("join").get<double>(), c.at("log").get<double>(), c.at("smooth").get<double>(),
			c.at("smooth_power").get<double>(), c.at("transition").get<double>(), c.at("power").get<double>(), h.at("entrance").get<double>(),
			h.at("excess").get<double>(), h.at("developed").get<double>(), h.at("c").get<double>(), f.at("contraction").at("loss").get<double>(),
			// (Stage 95) a curved pipe's friction over a straight one's: White's laminar, Ito's turbulent
			f.at("white").at("onset").get<double>(), f.at("white").at("power").get<double>(), f.at("ito").at("constant").get<double>(),
			f.at("ito").at("slope").get<double>(), f.at("ito").at("power").get<double>(), f.at("ito").at("onset").get<double>(), f.at("ito").at("straight").get<double>() };
		for (const double v : numbers) {
			if (!(v > 0.0) || v - v != 0.0) {
				fail(flow_file, "every number of the flow law is above 0");
			}
		}
		if (numbers[1] != std::floor(numbers[1]) || numbers[6] != std::floor(numbers[6])) {
			fail(flow_file, "Churchill's join and power are whole");
		}
		double *const plain[] = { &out.laminar, &out.join, &out.log, &out.smooth, &out.smooth_power, &out.transition, &out.power, &out.entrance, &out.excess,
			&out.developed, &out.c, &out.contraction, &out.dean_onset, &out.dean_power, &out.curved, &out.curved_slope, &out.curved_power, &out.curved_onset,
			&out.curved_straight };
		for (size_t i = 0; i < std::size(numbers); ++i) {
			*plain[i] = numbers[i];
		}
		// (Stage 98) a long bubble's rise: Viana's thirteen, the least that moves upright and aslant, the fit's width,
		// Zukoski's angle and curve, water's surface tension (some below 0: each as its source has it)
		std::vector<double> more;
		const detail::json &v = f.at("viana");
		for (const char *key : { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m" }) {
			more.push_back(v.at(key).get<double>());
		}
		more.push_back(f.at("bretherton").at("least").get<double>());
		for (const char *key : { "least", "angle", "square", "fourth" }) {
			more.push_back(f.at("marcotte").at(key).get<double>());
		}
		more.push_back(f.at("bubble_fade").at("width").get<double>());
		more.push_back(f.at("zukoski").at("from_degrees").get<double>());
		const detail::json &curve = f.at("zukoski").at("curve");
		if (!curve.is_array() || curve.size() != 10) {
			fail(flow_file, "Zukoski's curve is ten pairs of degrees and w");
		}
		double before = 0.0;
		for (const detail::json &pair : curve) {
			if (!pair.is_array() || pair.size() != 2 || !(pair.at(0).get<double>() > before)) {
				fail(flow_file, "Zukoski's curve rises in its degrees");
			}
			before = pair.at(0).get<double>();
			more.push_back(before);
			more.push_back(pair.at(1).get<double>());
		}
		for (const char *key : { "b_n_m", "b", "mu", "tc" }) {
			more.push_back(f.at("tension").at(key).get<double>());
		}
		// (Stage 697) Grenville and Nienow's blend time: its constant, and the homogeneity it is given to (a share under 1)
		const double blend = f.at("grenville").at("constant").get<double>(), homogeneity = f.at("grenville").at("homogeneity").get<double>();
		if (!(blend > 0.0) || !(homogeneity > 0.0) || !(homogeneity < 1.0)) {
			fail(flow_file, "Grenville's constant is above 0 and its homogeneity between 0 and 1");
		}
		// (Stage 1380) Kato and Nishiwaki's axial dispersion: its Peclet constant, its Froude constant and power
		const auto &kato = f.at("kato");
		const double kato_pe = kato.at("pe").get<double>(), kato_froude = kato.at("froude").get<double>(), kato_power = kato.at("power").get<double>();
		if (!(kato_pe > 0.0) || !(kato_froude >= 0.0) || !(kato_power > 0.0)) {
			fail(flow_file, "Kato and Nishiwaki's constants are above 0");
		}
		for (const double x : more) {
			if (x - x != 0.0) {
				fail(flow_file, "every number of the flow law is finite");
			}
		}
		size_t at = 0;
		for (double &x : out.viana) {
			x = more[at++];
		}
		out.bubble_least = more[at++];
		for (double &x : out.marcotte) {
			x = more[at++];
		}
		out.bubble_fade = more[at++];
		out.zukoski_from = more[at++];
		for (double &x : out.zukoski) {
			x = more[at++];
		}
		for (double &x : out.tension) {
			x = more[at++];
		}
		out.blend = blend;
		out.blend_homogeneity = homogeneity;
		out.dispersion = { kato_pe, kato_froude, kato_power };
	} catch (const std::exception &e) {
		why = e.what();
		return false;
	}
	return true;
}

} // namespace chemdata
