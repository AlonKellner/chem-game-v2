// chem_tool: the headless host -- the game without an engine, through the C API
// alone (GAME_SPEC §14). Stage 0: `version`. Stage 1: `tables`. Stage 2:
// `study` (study.cpp: a stage's physics alone, on the core directly). Stage 7:
// `run` and `bench` (run.cpp: a session played through the C API).
#include "chem_api.h"

#include <cstdio>
#include <cstring>

int run_study(const char *name); // study.cpp
int run_session(int argc, char **argv, bool bench); // run.cpp
int converge(int argc, char **argv); // converge.cpp (Stage 116)
int run_capture(int argc, char **argv); // capture.cpp (Stage 61)
int pace(int argc, char **argv); // pace.cpp (Stage 132)
int schema(int argc, char **argv); // schema.cpp (Stage 143)
int state(int argc, char **argv); // schema.cpp (Stage 177)
int record(int argc, char **argv); // replay.cpp (Stage 186)
int replay(int argc, char **argv); // replay.cpp (Stage 186)
int verify(int argc, char **argv); // verify.cpp (Stage 199)
int student_seed(int argc, char **argv); // verify.cpp (Stage 214)
int submit(int argc, char **argv); // submission.cpp (Stage 205)
int submission(int argc, char **argv); // submission.cpp (Stage 205)
int class_report(int argc, char **argv); // submission.cpp (Stage 211)
int trust(int argc, char **argv); // trust.cpp (Stage 223)

namespace {

int usage() {
	std::fprintf(stderr, "usage: chem_tool <command>\n"
						 "  version    the build's name and the C API version\n"
						 "  tables     the built-in species and reactions\n"
						 "  run SESSION [--record FILE | --check FILE] [--quiet] [--export DIR] [--bench FILE [--items]]\n"
						 "             a session script played through the C API, every invariant checked;\n"
						 "             --export: its notebook at the end, as JSON, CSV and wide CSV, into DIR\n"
						 "  bench SESSION [--record FILE | --check FILE]   the same with the checks off, timed (its digests the same)\n"
						 "  capture PICTURES BENCH...   the supplies' pictures built ahead (Stage 61), kept in PICTURES\n"
						 "  capture --keys BENCH...     each bench's supplies and their pictures' keys (Stage 93)\n"
						 "  capture --only ID OUT BENCH one supply's picture alone, into OUT (Stage 93)\n"
						 "  study cooling         a flask cooling in a room, against Newton's law\n"
						 "  study decomposition   malachite in a flask over a flame\n"
						 "  converge SESSION [STEP_S...]  the session at steps of each length, against the first: what instruments read\n"
						 "  study balloon         the same flask with a balloon on its mouth\n"
						 "  study distillation    water boiled through a condenser into a beaker\n"
						 "  study dissolution     copper oxide under sulfuric acid: still, stirred, warmed\n"
						 "  study crystals        the solution boiled down and left to cool\n"
						 "  study solution_heat   copper sulfate dissolved: the anhydrous salt warms the water, the pentahydrate cools it\n"
						 "  study neutralisation  a titration: sodium hydroxide into sulfuric acid, the pH and the warmth\n"
						 "  study precipitation   sodium hydroxide into copper sulfate: the hydroxide, the warmth, the pH; its half-lives as oxide\n"
						 "  study seed            a seed crystal in a supersaturated solution, still and stirred\n"
						 "  study conductivity    KCl, HCl and acetic acid against Onsager and what was measured; a conductometric titration\n"
						 "  study precipitates    silver chloride titrated, its solubility product; calcium hydroxide from 0 to 80 C\n"
						 "  study spectrum        how many spectral bands the renderer needs\n"
						 "  study tilt            what each vessel holds below its lip as it is turned, and what runs over it\n"
						 "  study vortex          a turning liquid's vortex against its energy, E = (M g / A) V\n"
						 "  study frames          the renderer's false positives and negatives, with and without band cuts\n"
						 "  study speed           what a frame of the screen costs the CPU at 1x, 60x and 600x, scene by scene\n"
						 "  pace EXPERIMENT [-v] [--to N]  the lab's seconds a second of the CPU through its tutorial, at the 10x step (Stage 132)\n"
						 "  schema [FORMAT]       the formats an author writes; one as JSON Schema 2020-12 (Stage 143)\n"
						 "  schema --write DIR    every format's JSON Schema, into DIR (data/schema)\n"
						 "  schema --check FORMAT FILE...  files checked against their format, each refusal named\n"
						 "  state                 the lab's state as declared: every record's fields, their members, their digest (Stage 177)\n"
						 "  state SAVE...         each save loaded, saved again and loaded again: the same lab (Stage 177)\n"
						 "  record BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]  a play through the screen, recorded as a journal (Stage 186)\n"
						 "  replay JOURNAL [--to N] [--check] [--save OUT]   a journal replayed, every record held (D5); 1 at a difference\n"
						 "  replay JOURNAL --screen [--catalogue EXPERIMENTS]  a screen's journal replayed through a screen (D9), and sought\n"
						 "  verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--unknowns] [--student ID] [--group ID] [--record DIR | --check DIR] [--times FILE | --times-check FILE] [--wait S] [--json]\n"
						 "             each experiment's files checked and opened, its tutorial played to its end in each mode (Stage 199);\n"
						 "             --unknowns: each unknown at its points, played strict (Stage 203);\n"
						 "             --record, --check DIR: the strict run's golden record, a step a line (Stage 204);\n"
						 "             --student ID: a per-student experiment as that student's bench (Stage 214)\n"
						 "             --group ID: a per-group experiment as that group's bench (Stage 229)\n"
						 "             --times FILE: each person run's time kept in FILE (chem-times/1); --times-check FILE: held to it (Stage 229)\n"
						 "  seed COURSE ASSIGNMENT STUDENT   a student's seed, as a per-student bench draws it (Stage 214)\n"
						 "  seed COURSE ASSIGNMENT GROUP --group   a group's seed, as a per-group bench draws it (Stage 229)\n"
						 "  submit BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]  a play through the screen, then the notebook's \"submit\": its bundle (Stage 205)\n"
						 "  submission BUNDLE [--catalogue EXPERIMENTS]   a submission verified: its manifest, its journal replayed, its files made again (D10)\n"
						 "  class FOLDER [--catalogue EXPERIMENTS] [--out DIR]  every submission in FOLDER verified and read by replay: class.html, class.csv, items.csv, mistakes.csv (D11, D15)\n"
						 "  trust [ID...] [--data DIR] [--format html|md|tex|docx] [--out DIR]  each experiment's trust page (all where none is named; Stage 223, D16)\n");
	return 2;
}

} // namespace

int main(int argc, char **argv) {
	if (argc < 2) {
		return usage();
	}
	if (std::strcmp(argv[1], "version") == 0) {
		std::printf("%s (C API %d)\n", cg_build_name(), cg_api_version());
		return 0;
	}
	if (std::strcmp(argv[1], "run") == 0 || std::strcmp(argv[1], "bench") == 0) {
		return run_session(argc - 2, argv + 2, std::strcmp(argv[1], "bench") == 0);
	}
	if (std::strcmp(argv[1], "converge") == 0) {
		return converge(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "capture") == 0) {
		return run_capture(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "pace") == 0) {
		return pace(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "schema") == 0) {
		return schema(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "state") == 0) {
		return state(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "record") == 0) {
		return record(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "verify") == 0) {
		return verify(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "seed") == 0) {
		return student_seed(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "submit") == 0) {
		return submit(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "trust") == 0) {
		return trust(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "class") == 0) {
		return class_report(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "submission") == 0) {
		return submission(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "replay") == 0) {
		return replay(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3) {
		return run_study(argv[2]);
	}
	if (std::strcmp(argv[1], "tables") == 0) {
		static const char *const PHASE[] = { "s", "l", "g", "aq" };
		std::printf("%-30s %-14s %-5s %6s %12s\n", "species", "formula", "phase", "charge", "g/mol");
		for (int32_t i = 0; i < cg_species_count(); ++i) {
			cg_species_info info;
			info.size = sizeof info;
			if (cg_species_get(i, &info) != CG_OK) {
				std::fprintf(stderr, "chem_tool: %s\n", cg_last_error());
				return 1;
			}
			std::printf("%-30s %-14s %-5s %6d %12.3f\n", info.id, info.formula, PHASE[info.phase], info.charge, info.molar_mass);
		}
		std::printf("\n%-30s %s\n", "reaction", "equation (balanced in every element and in charge)");
		for (int32_t i = 0; i < cg_reaction_count(); ++i) {
			std::printf("%-30s %s\n", cg_reaction_id(i), cg_reaction_equation(i));
		}
		return 0;
	}
	return usage();
}
