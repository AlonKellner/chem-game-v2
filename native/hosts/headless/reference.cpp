// chem_tool reference (Stage 1433, GAME_SPEC §13.35): a reference table as the game makes it, from the build's tables and
// the data's sources (lab/reference_tables.hpp), printed with each number's source; with a bench, as that bench gives it
// in a puzzle (only the rows it names; a table it does not give is said so, and fails). Held to RT1 as it is printed.
//
//   reference densities|solubility|dyes|metals [--bench FILE] [--data DIR]
#include "lab/reference_tables.hpp"
#include "lab/tables.hpp"

#include "chemdata/provenance.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

bool read(const std::filesystem::path &path, std::string &text) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	std::ostringstream out;
	out << in.rdbuf();
	text = out.str();
	return true;
}

int usage() {
	std::fprintf(stderr, "usage: chem_tool reference densities|solubility|dyes|metals [--bench FILE] [--data DIR]\n"
						 "  a reference table made from the data and the model, each number with its source; --bench: as that bench gives\n"
						 "  it in a puzzle (the rows it names); --data: the data whose sources.json and references.json name the sources (data)\n");
	return 2;
}

} // namespace

int reference(int argc, char **argv) {
	if (argc < 1 || argv[0][0] == '-') {
		return usage();
	}
	lab::reftab::Table which{};
	if (!lab::reftab::table_named(argv[0], which)) {
		std::fprintf(stderr, "chem_tool reference: no table \"%s\"\n", argv[0]);
		return usage();
	}
	std::filesystem::path data = "data";
	std::string bench_path;
	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
			data = argv[++i];
		} else if (std::strcmp(argv[i], "--bench") == 0 && i + 1 < argc) {
			bench_path = argv[++i];
		} else {
			return usage();
		}
	}
	std::string text, why;
	if (!read(data / "sources.json", text)) {
		std::fprintf(stderr, "chem_tool reference: %s cannot be read\n", (data / "sources.json").string().c_str());
		return 2;
	}
	const std::shared_ptr<const chemdata::Sources> sources = chemdata::read_sources(text, chemdata::OFFICIAL, why);
	lab::page::Works works;
	if (sources == nullptr || !read(data / "references.json", text) || !lab::page::read_works(text, works, why)) {
		std::fprintf(stderr, "chem_tool reference: %s\n", why.empty() ? "references.json cannot be read" : why.c_str());
		return 2;
	}
	const lab::Tables tables = lab::builtin_tables();
	lab::reftab::RefTable table = lab::reftab::make(which, tables, sources.get(), works);
	std::vector<std::string> vessels;
	const lab::reftab::Given::Named *named = nullptr;
	lab::reftab::Given given;
	if (!bench_path.empty()) {
		std::string bench;
		if (!read(bench_path, bench)) {
			std::fprintf(stderr, "chem_tool reference: %s cannot be read\n", bench_path.c_str());
			return 2;
		}
		given = lab::reftab::given(bench, lab::reftab::Where::puzzle);
		named = given.table(which);
		if (named == nullptr) {
			std::printf("%s gives no table of %s\n", bench_path.c_str(), argv[0]);
			return 1;
		}
		if (const std::string unknown = lab::reftab::unknown_rows(table, named->rows); !unknown.empty()) {
			std::fprintf(stderr, "chem_tool reference: %s names rows the table has not: %s\n", bench_path.c_str(), unknown.c_str());
			return 1;
		}
		if (!named->all) {
			table = lab::reftab::given_rows(std::move(table), named->rows);
		}
		vessels = lab::reftab::vessels_of(bench);
	}
	std::printf("%s", lab::reftab::printed(table, works).c_str());
	const std::string rt1 = lab::reftab::check_RT1(table, *tables.species, works, named != nullptr && !named->all ? &named->rows : nullptr, vessels);
	if (!rt1.empty()) {
		std::fprintf(stderr, "chem_tool reference: %s\n", rt1.c_str());
		return 1;
	}
	return 0;
}
