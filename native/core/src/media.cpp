// (Stage 478, GAME_SPEC §12.3 "A table's media") What a table's species do to light, as one object: chem/optics.hpp's
// Media. Apart from the rest of the optics, so that what reads a table set at build (chem_datagen) links it alone.
#include "chem/optics.hpp"

namespace chem::optics {

namespace {

constexpr Spectrum ZEROS{};
constexpr Spectrum ONES = [] {
	Spectrum s{};
	for (double &v : s) {
		v = 1.0;
	}
	return s;
}();
const MediaDef::Species NO_SPECIES{};

} // namespace

Media::Media(MediaDef def) : def_(std::move(def)) {
	scatterers_.reserve(def_.scatterers.size());
	for (const MediaDef::NamedScatterer &s : def_.scatterers) {
		scatterers_.push_back(Scatterer{ &def_.spectra[static_cast<size_t>(s.albedo)], s.efficiency, s.asymmetry });
	}
}

const MediaDef::Species &Media::of(SpeciesId species) const {
	return species.index >= 0 && static_cast<size_t>(species.index) < def_.species.size() ? def_.species[static_cast<size_t>(species.index)] : NO_SPECIES;
}

const Spectrum &Media::spectrum(SpeciesId species) const {
	const MediaDef::Species &s = of(species);
	return s.spectrum >= 0 ? def_.spectra[static_cast<size_t>(s.spectrum)] : ZEROS;
}

const Spectrum &Media::refractive_index(SpeciesId species) const {
	const MediaDef::Species &s = of(species);
	return s.index >= 0 ? def_.spectra[static_cast<size_t>(s.index)] : ONES;
}

const Spectrum &Media::extinction_index(SpeciesId species) const {
	const MediaDef::Species &s = of(species);
	return s.extinction >= 0 ? def_.spectra[static_cast<size_t>(s.extinction)] : ZEROS;
}

const LwirSpectrum *Media::lwir_n(SpeciesId species) const {
	const MediaDef::Species &s = of(species);
	return s.lwir_n >= 0 ? &def_.lwir[static_cast<size_t>(s.lwir_n)] : nullptr;
}

const LwirSpectrum *Media::lwir_k(SpeciesId species) const {
	const MediaDef::Species &s = of(species);
	return s.lwir_k >= 0 ? &def_.lwir[static_cast<size_t>(s.lwir_k)] : nullptr;
}

const Spectrum *Media::named(const std::vector<MediaDef::Named> &list, std::string_view name) const {
	for (const MediaDef::Named &n : list) {
		if (n.name == name) {
			return &def_.spectra[static_cast<size_t>(n.spectrum)];
		}
	}
	return nullptr;
}

const Spectrum *Media::material_index(std::string_view name) const {
	return named(def_.materials, name);
}

const Spectrum *Media::surface(std::string_view name) const {
	return named(def_.surfaces, name);
}

std::pair<const Spectrum *, const Spectrum *> Media::faces(std::string_view name) const {
	return { named(def_.faces_n, name), named(def_.faces_k, name) };
}

const Spectrum *Media::emitter(std::string_view name) const {
	return named(def_.emitters, name);
}

const Scatterer *Media::scatterer(std::string_view name) const {
	for (size_t k = 0; k < def_.scatterers.size(); ++k) {
		if (def_.scatterers[k].name == name) {
			return &scatterers_[k];
		}
	}
	return nullptr;
}

std::optional<double> Media::lwir_emissivity(std::string_view name) const {
	for (const MediaDef::NamedValue &v : def_.emissivity) {
		if (v.name == name) {
			return v.value;
		}
	}
	return std::nullopt;
}

std::optional<double> Media::lwir_transmittance(std::string_view name) const {
	for (const MediaDef::NamedValue &v : def_.transmittance) {
		if (v.name == name) {
			return v.value;
		}
	}
	return std::nullopt;
}

const LwirFlame *Media::lwir_flame(std::string_view name) const {
	for (const MediaDef::NamedFlame &f : def_.flames) {
		if (f.name == name) {
			return &f.flame;
		}
	}
	return nullptr;
}

} // namespace chem::optics

namespace chem {

const optics::Media &SpeciesTable::media() const {
	static const optics::Media none;
	return media_ ? *media_ : none;
}

} // namespace chem
