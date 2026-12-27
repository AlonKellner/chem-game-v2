// chem_tool: the headless host -- the game without an engine, through the C API
// alone (GAME_SPEC §14). Stage 0: `version`. Stage 1: `tables`. Stage 2:
// `study` (study.cpp: a stage's physics alone, on the core directly). Stage 7:
// `run` and `bench` (run.cpp: a session played through the C API).
#include "chem_api.h"

#include <cstdio>
#include <cstring>

int run_study(const char *name); // study.cpp
int pass_study(int argc, char **argv); // pass.cpp
int smooth(int argc, char **argv); // smooth.cpp
int compose_study(int argc, char **argv); // compose.cpp (Stage 312)
int retrace_study(int argc, char **argv); // retrace.cpp (Stage 347)
int carry_study(int argc, char **argv); // carry.cpp (Stage 578)
int run_session(int argc, char **argv, bool bench); // run.cpp
int converge(int argc, char **argv); // converge.cpp (Stage 116)
int run_capture(int argc, char **argv); // capture.cpp (Stage 61)
int pace(int argc, char **argv); // pace.cpp (Stage 132)
int schema(int argc, char **argv); // schema.cpp (Stage 143)
int state(int argc, char **argv); // schema.cpp (Stage 177)
int record(int argc, char **argv); // replay.cpp (Stage 186)
int replay(int argc, char **argv); // replay.cpp (Stage 186)
int verify(int argc, char **argv); // verify.cpp (Stage 199)
int skips(int argc, char **argv); // skips.cpp (Stage 689)
int play(int argc, char **argv);
int gestures(int argc, char **argv); // gestures.cpp (Stage 1438)
int trust(int argc, char **argv); // trust.cpp (Stage 223)
int provenance(int argc, char **argv); // provenance.cpp (Stage 510)
int estimate(int argc, char **argv); // estimate.cpp (Stage 519)
int shares(int argc, char **argv); // shares.cpp (Stage 332)
int smell(int argc, char **argv); // smell.cpp (Stage 684)
int sound(int argc, char **argv); // sound.cpp (Stage 715)
int glass_modes(int argc, char **argv); // glass_modes.cpp (Stage 745)
int structures(int argc, char **argv); // structures.cpp (Stage 1423)
int metal_chart(int argc, char **argv); // metal_chart.cpp (Stage 1173)
int acid_chart(int argc, char **argv); // acid_chart.cpp (Stage 1368)
int levels(int argc, char **argv); // levels.cpp (Stage 236)
int pack(int argc, char **argv); // pack.cpp (Stage 245)
int predict(int argc, char **argv); // predict.cpp (Stage 1391)
int reference(int argc, char **argv); // reference.cpp (Stage 1433)
int calc(int argc, char **argv); // calc.cpp (Stage 1432)

namespace {

int usage() {
	std::fprintf(stderr, "usage: chem_tool <command>\n"
						 "  version    the build's name and the C API version\n"
						 "  tables     the built-in species and reactions\n"
						 "  tables --provenance [ID...] [--paths] [--data DIR]  where every value of the data comes from: its class, source, pack and terms (Stage 510)\n"
						 "  estimate [ID...] [--missing] [--check FILE | --record FILE [--approved]] [--data DIR]  the general laws' estimators on the data's own rows, each value left out in turn (Stage 519)\n"
						 "  sound SCENES.json OUT.wav [--rate HZ]  the lab's sound of scenes given as key frames, through the game's mixer, as a WAV (Stage 715)\n"
						 "  glass-modes --write PATH | --check PATH  every glassware size's shell modes, the table data/glass_modes.json (Stage 745)\n"
						 "  structures --write PATH | --check PATH | --print [--data DIR]  each substance's structure picture laid out from its SMILES, data/structure_pictures.json (Stage 1423)\n"
						 "  metal-chart --write PATH | --check PATH | --print  the notebook's metal chart by the engine's speciation, data/metal_chart.json (Stage 1173)\n"
						 "  acid-chart --write PATH | --check PATH | --print  the notebook's acid chart from the engine's equilibria, data/acid_chart.json (Stage 1368)\n"
						 "  smell [SPECIES|NAME...] [--table FILE]  how a compound smells, from data/smell/table.json, a file beside the game; every species that can be in the air has a row (Stage 684)\n"
						 "  run SESSION [--record FILE | --check FILE] [--quiet] [--export DIR] [--bench FILE [--items]] [--save-at N FILE]\n"
						 "             a session script played through the C API, every invariant checked;\n"
						 "             --export: its notebook at the end, as JSON, CSV and wide CSV, into DIR;\n"
						 "             --save-at N FILE: the lab's save after command N (-1: as opened), into FILE (Stage 254)\n"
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
						 "  study pass            the optical pass's digest and work, play by play and mark by mark (--dump, --against, --fresh, --build, --play)\n"
						 "  study compose --play FILE  what composing the optical scene costs the CPU, mark by mark (Stage 312)\n"
						 "  study retrace --experiment ID  why its census play's pixels are traced again, mark by mark (Stage 347)\n"
						 "  study carry --play FILE  how torn a play's moves are shown, each frame held to its scene's truth (Stage 578)\n"
						 "  pace EXPERIMENT [-v] [--to N]  the lab's seconds a second of the CPU through its tutorial, at the 10x step (Stage 132)\n"
						 "  schema [FORMAT]       the formats an author writes; one as JSON Schema 2020-12 (Stage 143)\n"
						 "  schema --write DIR    every format's JSON Schema, into DIR (data/schema)\n"
						 "  schema --check FORMAT FILE...  files checked against their format, each refusal named\n"
						 "  state                 the lab's state as declared: every record's fields, their members, their digest (Stage 177)\n"
						 "  state SAVE...         each save loaded, saved again and loaded again: the same lab (Stage 177)\n"
						 "  record BENCH PLAY OUT [--catalogue EXPERIMENTS] [--frames N]  a play through the screen, recorded as a journal (Stage 186)\n"
						 "  replay JOURNAL [--to N] [--check] [--save OUT]   a journal replayed, every record held (D5); 1 at a difference, 3 played and not compared (another model)\n"
						 "  replay JOURNAL --screen [--catalogue EXPERIMENTS]  a screen's journal replayed through a screen (D9), and sought\n"
						 "  skips [ID...] [--catalogue FILE] [--steps A-B] [--all]   the steps that pass with a gesture left out, and where the play is then stuck\n"
						 "  play EXPERIMENT [--actions N] [--script FILE] [--journal OUT] [--report OUT]  the game played by text: a line in, what the screen shows out (Stage 686)\n"
						 "  verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--unknowns] [--record DIR | --check DIR] [--times FILE | --times-check FILE] [--wait S] [--json]\n"
						 "             each experiment's files checked and opened, its tutorial played to its end in each mode (Stage 199);\n"
						 "             --unknowns: each unknown at its points, played strict (Stage 203);\n"
						 "             --record, --check DIR: the strict run's golden record, a step a line (Stage 204);\n"
						 "             --times FILE: each person run's time kept in FILE (chem-times/1); --times-check FILE: held to it (Stage 229)\n"
						 "  gestures [ID...] [--say] [--at EXPERIMENT --script FILE]  each gesture's script (data/gestures.json) played by hand, and what of the screen no row has (Stage 1438)\n"
						 "  trust [ID...] [--data DIR] [--format html|md|tex|docx] [--out DIR]  each experiment's trust page (all where none is named; Stage 223, D16)\n"
						 "  smooth ID... [--frames N] [--shots DIR] [--json]  an experiment played as a person plays it (one with no tutorial watched, left to itself: Stage 695) and walked for what changes at once (SM1; Stage 526, GAME_SPEC 12.8)\n"
						 "  shares [ID...] [--data DIR] [--record|--check|--drift FILE] [--golden DIR] [--jobs N] [--budget S]  each reason's share of each experiment's report items (Stage 332, D34)\n"
						 "  levels [--data DIR]  each level's id, identity (SHA-256 of its files as played) and title (Stage 236, D20)\n"
						 "  predict A B [--T C] [--mol-a MOL] [--mol-b MOL] [--water G] [--seconds S] [--add acid|base] [--add-mol MOL] [--data DIR]\n"
						 "             what the bench does with two substances, in the calculator's hidden test tube (Stage 1391)\n"
						 "  reference densities|solubility|dyes|metals [--bench FILE] [--data DIR]  a reference table, each number with its source; --bench: as that bench gives it (Stage 1433)\n"
						 "  calc --file FILE [--calc NAME] | --given [NAME] | --formula TEXT [--unit U], [--set 'NAME=VALUE UNIT']...\n"
						 "             a calculator in the one JSON form, evaluated, each result in its unit and held by CA1; or a formula (Stage 1432)\n"
						 "  pack make DIR NAME [ID ...]  NAME.zip, a level pack of DIR's catalogue; pack check FILE.zip  each level as the game reads it (Stage 245, D24)\n");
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
	if (std::strcmp(argv[1], "smooth") == 0) {
		return smooth(argc - 2, argv + 2);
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
	if (std::strcmp(argv[1], "skips") == 0) {
		return skips(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "verify") == 0) {
		return verify(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "play") == 0) {
		return play(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "gestures") == 0) {
		return gestures(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "trust") == 0) {
		return trust(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "shares") == 0) {
		return shares(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "levels") == 0) {
		return levels(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "pack") == 0) {
		return pack(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "replay") == 0) {
		return replay(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3 && std::strcmp(argv[2], "pass") == 0) {
		return pass_study(argc - 3, argv + 3);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3 && std::strcmp(argv[2], "compose") == 0) {
		return compose_study(argc - 3, argv + 3);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3 && std::strcmp(argv[2], "retrace") == 0) {
		return retrace_study(argc - 3, argv + 3);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3 && std::strcmp(argv[2], "carry") == 0) {
		return carry_study(argc - 3, argv + 3);
	}
	if (std::strcmp(argv[1], "study") == 0 && argc >= 3) {
		return run_study(argv[2]);
	}
	if (std::strcmp(argv[1], "tables") == 0 && argc >= 3 && std::strcmp(argv[2], "--provenance") == 0) {
		return provenance(argc - 3, argv + 3);
	}
	if (std::strcmp(argv[1], "sound") == 0) {
		return sound(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "glass-modes") == 0) {
		return glass_modes(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "structures") == 0) {
		return structures(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "metal-chart") == 0) {
		return metal_chart(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "acid-chart") == 0) {
		return acid_chart(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "smell") == 0) {
		return smell(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "predict") == 0) {
		return predict(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "reference") == 0) {
		return reference(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "calc") == 0) {
		return calc(argc - 2, argv + 2);
	}
	if (std::strcmp(argv[1], "estimate") == 0) {
		return estimate(argc - 2, argv + 2);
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
