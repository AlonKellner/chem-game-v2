/* A C11 host compiles against chem_api.h and links the shared library (Stage 0). */
#include "chem_api.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int logged = 0;

static void on_log(void *user, const char *message) {
	(void)user;
	if (strcmp(message, "smoke") == 0) {
		logged++;
	}
}

int main(void) {
	if (cg_api_version() != CG_API_VERSION) {
		fprintf(stderr, "header and library disagree on the C API version\n");
		return 1;
	}
	if (strncmp(cg_build_name(), "chem-game-v2 ", 13) != 0) {
		fprintf(stderr, "unexpected build name: %s\n", cg_build_name());
		return 1;
	}
	if (strcmp(cg_engine_version(), "1.0") != 0) { /* (Stage 1225) the engine's version: moved only by a stage that says so (chem/version.hpp) */
		fprintf(stderr, "unexpected engine version: %s\n", cg_engine_version());
		return 1;
	}
	/* (Stage 1240) a string's width in the bundled font: its characters' advances, the bold face wider */
	if (!(cg_text_width("AV", 12.0f, 0) == cg_text_width("A", 12.0f, 0) + cg_text_width("V", 12.0f, 0) && cg_text_width("AV", 12.0f, 1) > cg_text_width("AV", 12.0f, 0) &&
				cg_text_width(NULL, 12.0f, 0) == 0.0)) {
		fprintf(stderr, "cg_text_width is not the sum of the advances\n");
		return 1;
	}
	if (cg_last_error()[0] != '\0') {
		fprintf(stderr, "an error before any call failed\n");
		return 1;
	}
	if (cg_debug_report(NULL) != CG_ERR_INVALID_ARGUMENT || strstr(cg_last_error(), "null") == NULL) {
		fprintf(stderr, "a null argument was not refused\n");
		return 1;
	}
	cg_set_log(on_log, NULL);
	if (cg_debug_report("smoke") != CG_ERR_INTERNAL || logged != 1 || strcmp(cg_last_error(), "smoke") != 0) {
		fprintf(stderr, "the log sink or the last error is not wired\n");
		return 1;
	}
	cg_set_log(NULL, NULL);

	/* Stage 1: the built-in tables */
	cg_species_info info;
	info.size = sizeof info;
	if (cg_species_count() < 1 || cg_species_get(0, &info) != CG_OK || strcmp(info.id, "malachite") != 0 ||
			strcmp(info.formula, "Cu2CO3(OH)2") != 0 || info.phase != CG_PHASE_SOLID || info.molar_mass < 221.113 || info.molar_mass > 221.115) {
		fprintf(stderr, "the first built-in species is not malachite at 221.114 g/mol\n");
		return 1;
	}
	if (cg_species_get(cg_species_count(), &info) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "a species index past the end was not refused\n");
		return 1;
	}
	info.size = 4;
	if (cg_species_get(0, &info) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "a struct without its size was not refused\n");
		return 1;
	}
	if (cg_reaction_count() < 1 || strcmp(cg_reaction_id(0), "malachite_decomposition") != 0 ||
			strcmp(cg_reaction_equation(0), "Cu2CO3(OH)2(s) -> 2 CuO(s) + CO2(g) + H2O(g)") != 0 || cg_reaction_equation(-1) != NULL) {
		fprintf(stderr, "the first built-in reaction is not the malachite decomposition\n");
		return 1;
	}
	/* Stage 7: a lab, a command, a report */
	if (cg_lab_open("not a bench") != NULL || cg_last_error()[0] == '\0') {
		fprintf(stderr, "a malformed bench was not refused\n");
		return 1;
	}
	cg_lab *lab = cg_lab_open("{\"format\": \"chem-bench/1\", \"room\": {\"celsius\": 20}, \"items\": ["
			"{\"id\": \"cup\", \"at\": [1, 0], \"kind\": \"vessel\", \"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}},"
			"{\"id\": \"flame\", \"at\": [2, 0], \"kind\": \"burner\", \"celsius\": 1900, \"conductance\": 0.2}]}");
	if (lab == NULL) {
		fprintf(stderr, "the lab did not open: %s\n", cg_last_error());
		return 1;
	}
	if (cg_lab_command(lab, "{\"do\": \"heat\", \"burner\": \"flame\", \"vessel\": \"cup\"}") != CG_OK) {
		fprintf(stderr, "the lab did not take a command: %s\n", cg_last_error());
		return 1;
	}
	/* Stage 198: the lab as a bench before it runs, the command in its setup; after a step, refused */
	const char *bench = cg_lab_bench(lab);
	if (bench == NULL || strstr(bench, "\"setup\"") == NULL || strstr(bench, "\"heat\"") == NULL) {
		fprintf(stderr, "the lab was not written as a bench: %s\n", cg_last_error());
		return 1;
	}
	/* Stage 220: its items form, the heat (no item's square) left in its setup */
	const char *items = cg_lab_bench_items(lab);
	if (items == NULL || strstr(items, "\"heat\"") == NULL) {
		fprintf(stderr, "the lab was not written as a bench's items: %s\n", cg_last_error());
		return 1;
	}
	if (cg_lab_command(lab, "{\"do\": \"valve\", \"burner\": \"flame\", \"to\": 1}") != CG_OK || cg_lab_advance(lab, 600) != CG_OK || cg_lab_step(lab) != 600) {
		fprintf(stderr, "the lab did not run: %s\n", cg_last_error());
		return 1;
	}
	if (cg_lab_bench(lab) != NULL || strstr(cg_last_error(), "time has passed") == NULL) {
		fprintf(stderr, "a lab that ran was written as a bench\n");
		return 1;
	}
	if (cg_lab_command(lab, "{\"do\": \"dance\"}") != CG_ERR_REFUSED || strstr(cg_last_error(), "is not one of a command's") == NULL) {
		fprintf(stderr, "an unknown command was not refused\n");
		return 1;
	}
	if (strstr(cg_lab_report(lab), "\"unchanged\":true") == NULL || strlen(cg_lab_digest(lab)) != 64) {
		fprintf(stderr, "the report or the digest is not what a lab gives\n");
		return 1;
	}
	/* Stage 145: the notebook exported, a written number in it; another format refused */
	if (cg_lab_command(lab, "{\"do\": \"note\", \"label\": \"mass\", \"value\": 1.5, \"unit\": \"g\"}") != CG_OK) {
		fprintf(stderr, "a number was not written in the notebook: %s\n", cg_last_error());
		return 1;
	}
	const char *notebook = cg_lab_notebook(lab, "csv");
	if (notebook == NULL || strncmp(notebook, "\xEF\xBB\xBFindex,step,seconds,", 22) != 0 || strstr(notebook, "mass,,,,1.5,1.5,g,written") == NULL ||
			cg_lab_notebook(lab, "wide") == NULL || strstr(cg_lab_notebook(lab, "json"), "chem-notebook/1") == NULL || cg_lab_notebook(lab, "xlsx") != NULL) {
		fprintf(stderr, "the notebook is not exported as CSV, wide CSV and JSON\n");
		return 1;
	}
	/* Stage 8: a saved lab, loaded, is the same lab */
	const char *digest = cg_lab_digest(lab);
	char before[65];
	strncpy(before, digest, sizeof before - 1);
	before[sizeof before - 1] = '\0';
	cg_lab *again = cg_lab_load(cg_lab_save(lab));
	if (again == NULL || strcmp(cg_lab_digest(again), before) != 0 || cg_lab_step(again) != cg_lab_step(lab)) {
		fprintf(stderr, "a saved lab did not load as itself: %s\n", cg_last_error());
		return 1;
	}
	if (cg_lab_load("{}") != NULL) {
		fprintf(stderr, "a save that is not one was not refused\n");
		return 1;
	}
	cg_lab_close(again);
	cg_lab_close(lab);
	/* Stage 199: a catalogue verified: an experiment with no tutorial opened; no such experiment refused */
	const char *catalogue = "{\"format\": \"chem-experiments/1\", \"experiments\": [{\"id\": \"cup\", \"title\": \"A cup\", \"summary\": \"water\", \"tutorial\": null, \"bench\": "
			"{\"format\": \"chem-bench/2\", \"grid\": [56, 30], \"room\": {\"celsius\": 20}, \"items\": [{\"id\": \"cup\", \"at\": [24, 19], \"kind\": \"vessel\", \"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}}]}}]}";
	const char *verified = cg_verify(catalogue, NULL, NULL, NULL, NULL);
	if (verified == NULL || strstr(verified, "\"ok\":true") == NULL || strstr(verified, "\"id\":\"cup\"") == NULL) {
		fprintf(stderr, "a catalogue was not verified: %s\n", verified != NULL ? verified : cg_last_error());
		return 1;
	}
	if (cg_verify(catalogue, NULL, NULL, "no_such", NULL) != NULL || strstr(cg_last_error(), "no experiment") == NULL) {
		fprintf(stderr, "an experiment the catalogue has not was verified\n");
		return 1;
	}
	/* Stages 9 and 10: the screen: a draw list in two parts, and the optical pass's table between them */
	cg_ui *ui = cg_ui_open("{\"format\": \"chem-bench/1\", \"room\": {\"celsius\": 20}, \"grid\": [4, 1], \"items\": ["
			"{\"id\": \"cup\", \"at\": [1, 0], \"kind\": \"vessel\", \"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}}]}");
	if (ui == NULL) {
		fprintf(stderr, "the screen did not open: %s\n", cg_last_error());
		return 1;
	}
	if (cg_ui_failure(ui)[0] != '\0' || cg_ui_failure(NULL)[0] != '\0') {
		fprintf(stderr, "a lab that runs names a failure: %s\n", cg_ui_failure(ui)); /* (Stage 822) */
		return 1;
	}
	{
		/* Stage 290: opened fitted to the cup; (Stage 1669, the user, play note 4, 2026-12-27) a bench opens on its grid whole, the
		   farthest view there is, so "whole" is not on the screen of one just opened (it went to 1x, the screen's whole room,
		   past the grid): where it is shown, pressed as a hand does, it is the same view */
		float wx = 0.0f, wy = 0.0f;
		if (cg_ui_locate(ui, "view:whole", &wx, &wy)) {
			cg_ui_pointer(ui, wx, wy, CG_POINTER_DOWN);
			cg_ui_pointer(ui, wx, wy, 0);
		}
	}
	cg_ui_frame(ui, 1.0 / 60.0);
	/* Stage 145: the bench's exports as a set of named files; none asked for by the button yet */
	cg_exports exported;
	exported.size = sizeof exported;
	if (cg_ui_exports(ui, &exported) != CG_OK || exported.count != 3 || strcmp(exported.files[0].name, "notebook.json") != 0 || exported.files[1].text_size <= 3 ||
			cg_ui_take_exports(ui, &exported) != CG_OK || exported.count != 0) {
		fprintf(stderr, "the screen's exports are not the notebook's three files\n");
		return 1;
	}
	exported.size = 0;
	if (cg_ui_exports(ui, &exported) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "an exports struct with no size was not refused\n");
		return 1;
	}
	/* Stage 186: the lab journal, recorded from now on; its text taken as written, a mark where it ends */
	if (cg_ui_take_journal(ui)[0] != '\0' || cg_ui_record(ui, "smoke") != CG_OK) {
		fprintf(stderr, "a screen that does not record gave a journal, or would not record\n");
		return 1;
	}
	cg_ui_frame(ui, 1.0 / 60.0);
	if (cg_ui_mark_journal(ui) != CG_OK || strncmp(cg_ui_take_journal(ui), "{\"arch\":", 8) != 0 || cg_ui_take_journal(ui)[0] != '\0') {
		fprintf(stderr, "the journal did not begin with its header, or was given twice\n");
		return 1;
	}
	/* Stage 196: where the game stands, kept and placed again; one of no format refused, the screen as it was */
	{
		const char *point = cg_ui_resume_point(ui);
		char *kept = point != NULL ? malloc(strlen(point) + 1) : NULL;
		if (kept != NULL) {
			memcpy(kept, point, strlen(point) + 1);
		}
		cg_ui *again = kept != NULL ? cg_ui_open(kept) : NULL;
		const int ok = kept != NULL && strstr(kept, "\"chem-resume/1\"") != NULL && cg_ui_resume(ui, kept) == CG_OK && cg_ui_resume(ui, "{}") == CG_ERR_INVALID_ARGUMENT && again != NULL &&
			strcmp(cg_ui_resume_point(again), kept) == 0;
		cg_ui_close(again);
		free(kept);
		if (!ok) {
			fprintf(stderr, "a resume point was not kept and placed again, or one of no format was taken\n");
			return 1;
		}
	}
	/* Stage 200: a session's journal, kept with the player's approval, then watched again on a screen of its own */
	{
		cg_ui *rec = cg_ui_open("{\"format\": \"chem-bench/1\", \"room\": {\"celsius\": 20}, \"grid\": [4, 1], \"items\": ["
				"{\"id\": \"cup\", \"at\": [1, 0], \"kind\": \"vessel\", \"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}}]}");
		size_t have = 0;
		char *text = calloc(1, 1);
		int ok = rec != NULL && cg_ui_record(rec, "smoke") == CG_OK;
		for (int i = 0; ok && i < 40; ++i) {
			cg_ui_pointer(rec, 600.0f + 10.0f * (float)i, 500.0f, i >= 10 && i < 20 ? CG_POINTER_DOWN : 0);
			cg_ui_frame(rec, 1.0 / 60.0);
			if (i == 39) {
				cg_ui_mark_journal(rec);
			}
			const char *part = cg_ui_take_journal(rec);
			char *grown = realloc(text, have + strlen(part) + 1);
			ok = grown != NULL;
			if (ok) {
				text = grown;
				memcpy(text + have, part, strlen(part) + 1);
				have += strlen(part);
			}
		}
		/* the closing question, answered by a click on "keep" */
		float kx = -1.0f, ky = -1.0f;
		cg_ui_ask_keep_journal(rec, "Keep this session's journal, to replay it?");
		ok = ok && cg_ui_take_keep_answer(rec)[0] == '\0' && cg_ui_locate(rec, "journal:keep", &kx, &ky) != 0;
		cg_ui_pointer(rec, kx, ky, CG_POINTER_DOWN);
		cg_ui_pointer(rec, kx, ky, 0);
		ok = ok && strcmp(cg_ui_take_keep_answer(rec), "keep") == 0 && cg_ui_take_keep_answer(rec)[0] == '\0';
		ok = ok && cg_ui_set_journals(rec, "[[\"a.jsonl\", \"today\"]]") == CG_OK && cg_ui_set_journals(rec, "{}") == CG_ERR_INVALID_ARGUMENT && cg_ui_take_replay_asked(rec)[0] == '\0';
		cg_ui_close(rec);
		/* the replay: its lab as recorded, line for line; drawn on as any screen */
		cg_replay *replay = ok ? cg_replay_open(text, NULL, NULL, NULL) : NULL;
		cg_replay_state state;
		state.size = sizeof state;
		ok = replay != NULL && cg_replay_open("{}", NULL, NULL, NULL) == NULL && cg_replay_state_of(replay, &state) == CG_OK && state.frames == 40 && state.frame == 0;
		cg_replay_set_playing(replay, 1);
		for (int i = 0; ok && i < 120; ++i) {
			cg_replay_watch(replay, 1.0 / 60.0);
		}
		cg_draw_list drawn;
		drawn.size = sizeof drawn;
		ok = ok && cg_replay_state_of(replay, &state) == CG_OK && state.over && state.difference[0] == '\0' && cg_ui_draw(cg_replay_ui(replay), &drawn) == CG_OK && drawn.command_count > 10;
		ok = ok && cg_replay_seek(replay, 5) == CG_OK && cg_replay_state_of(replay, &state) == CG_OK && state.frame == 5 && cg_ui_draw(cg_replay_ui(replay), &drawn) == CG_OK;
		cg_replay_close(replay);
		free(text);
		if (!ok) {
			fprintf(stderr, "a journal was not kept on the player's click, or was not watched again as recorded: %s\n", cg_last_error());
			return 1;
		}
	}
	/* Stage 205: the export panel's formats kept by the host; the lab report in a format (a submission's bundle and a
	 * class: retired in Stage 231) */
	{
		cg_ui *sub = cg_ui_open("{\"format\": \"chem-bench/1\", \"room\": {\"celsius\": 20}, \"grid\": [4, 1], \"items\": ["
				"{\"id\": \"cup\", \"at\": [1, 0], \"kind\": \"vessel\", \"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}}]}");
		int ok = sub != NULL && strcmp(cg_ui_export_formats(sub), "docx,html,md,tex,csv,json,svg") == 0 && cg_ui_set_export_formats(sub, "csv,pdf,tex") == CG_OK &&
				strcmp(cg_ui_export_formats(sub), "tex,csv") == 0 && strcmp(cg_ui_export_format_names(sub), "docx,html,md,tex,csv,json,svg") == 0;
		ok = ok && strncmp(cg_ui_lab_report(sub, "md"), "# A lab report", 14) == 0 && cg_ui_lab_report(sub, "pdf")[0] == '\0' && cg_ui_lab_report(sub, "docx")[0] == '\0';
		{ /* Stage 206: Word's bytes, a zip */
			const char *word = NULL;
			int64_t word_size = 0;
			ok = ok && cg_ui_lab_report_file(sub, "docx", &word, &word_size) == CG_OK && word_size > 1000 && memcmp(word, "PK\x03\x04", 4) == 0 &&
					cg_ui_lab_report_file(sub, "pdf", &word, &word_size) == CG_ERR_INVALID_ARGUMENT;
		}
		cg_ui_close(sub);
		if (!ok) {
			fprintf(stderr, "the export formats or the lab report were not as asked: %s\n", cg_last_error());
			return 1;
		}
	}
	cg_draw_list list;
	list.size = sizeof list;
	cg_optics optics;
	optics.size = sizeof optics;
	if (cg_ui_draw(ui, &list) != CG_OK || list.command_count < 10 || list.above <= 0 || list.above >= list.command_count) {
		fprintf(stderr, "the draw list is not in two parts around the optical pass\n");
		return 1;
	}
	if (cg_ui_optics(ui, &optics) != CG_OK || optics.vec_count != 12 + 8 * 7 /* (Stage 706: a source its tint; Stage 721: where its gas lands) */ + 256 * 13 /* (Stage 648: a flame's parts) */ + 48 * 27 * 8 /* (Stage 740: 31 bodies a square) */ + 4 /* (Stage 1241: and the slight move's wait before) */ + 2 * 256 / 4 /* (Stage 518: what moved) */ + 48 * 27 / 2 /* (Stage 550: the squares) */ + 2 * 256 / 4 /* (Stage 553: what lies in them moved) */ + 3 * 256 / 4 /* (Stage 564: what waits of a slight move) */ + 1 + 16 /* (Stage 578: the carries) */ || optics.table[0] < 1.0f || optics.revision == 0 || optics.row_count < 1 * 11 * (401 + 301) || optics.row_count % (11 * (401 + 301)) != 0 || /* (Stage 316: 12 vecs a body; Stage 382: 11 rows a set) */
			optics.line_count != 256 || optics.light_count != 2 * (4097 + 401) || optics.rows == NULL || optics.lights == NULL || optics.lights[4 * 4096 + 2] < 0.99f || optics.phase < 0.0f || optics.phase >= 64.0f || /* (Stage 233: the phase) */
			optics.carry_count != 0) { /* (Stage 578: nothing moved: no carry) */
		/* (Stage 246) the cup first; after it, the cabinet's parts' boxes as bodies (each with its spectra's rows) until
		 * their pictures are captured (capturing them all here would cost some 13 s of the CPU) */
		fprintf(stderr, "the optical pass's scene is not one vessel in its vectors, with its spectra, its lines and the room light's table (%d vectors, %g bodies, %d rows, phase %g): %s\n", optics.vec_count, (double)optics.table[0], optics.row_count, (double)optics.phase, cg_last_error());
		return 1;
	}
	/* Stage 20: the wall's table */
	if (optics.wall_count < 3003 || optics.wall == NULL || optics.wall_revision == 0) {
		fprintf(stderr, "the optical pass's scene has no table of the wall\n");
		return 1;
	}
	/* Stage 35: a pixel's own rays are traced in the pass, over the rectangle of each body that bends: the cup's, a
	 * little more than its rectangle (the scene's body 0: x, y, w, h); (Stage 246) the first, the cabinet's glass
	 * tubing's after it */
	const float *cup = optics.table + 4 * (12 + 8 * 7); /* (Stage 721: a source its seven vectors) */ /* (after the header: its twelve vec4s, Stage 78; Stage 290: ten and eleven; Stage 319: twelve; Stage 380: eight sources of heat, five each; Stage 706: six) */
	if (optics.rectangle_count < 1 || optics.rectangles == NULL || optics.rectangles[0] > cup[0] || optics.rectangles[1] > cup[1] || optics.rectangles[2] < cup[0] + cup[2] || optics.rectangles[3] < cup[1] + cup[3]) {
		fprintf(stderr, "TRACE rectangle_count %d rect0 (%g, %g, %g, %g) cup (%g, %g, %g, %g) view (%g, %g, %g) view_now (%g, %g, %g) room (%g, %g, %g, %g) body_count %g\n", (int)optics.rectangle_count,
				optics.rectangles != NULL ? optics.rectangles[0] : -1.0f, optics.rectangles != NULL ? optics.rectangles[1] : -1.0f, optics.rectangles != NULL ? optics.rectangles[2] : -1.0f, optics.rectangles != NULL ? optics.rectangles[3] : -1.0f,
				cup[0], cup[1], cup[2], cup[3], optics.view[0], optics.view[1], optics.view[2], optics.view_now[0], optics.view_now[1], optics.view_now[2], optics.room[0], optics.room[1], optics.room[2], optics.room[3], optics.table[0]);
		for (int k = 0; k < (int)optics.rectangle_count && k < 4; ++k) {
			fprintf(stderr, "TRACE rectangle %d (%g, %g, %g, %g)\n", k, optics.rectangles[4 * k], optics.rectangles[4 * k + 1], optics.rectangles[4 * k + 2], optics.rectangles[4 * k + 3]);
		}
		fprintf(stderr, "the optical pass's scene does not name the cup's rectangle for the pass over what bends\n");
		return 1;
	}
	optics.size = 0;
	if (cg_ui_optics(ui, &optics) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "a table with no size was not refused\n");
		return 1;
	}
	/* a picture of nothing differs from the reference wherever the cup is */
	static uint8_t picture[64 * 36 * 4];
	cg_optics_parity parity;
	parity.size = sizeof parity;
	if (cg_ui_optics_compare(ui, picture, 64, 36, &parity) != CG_OK || parity.covered != 0 || cg_ui_optics_compare(ui, NULL, 64, 36, &parity) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "the comparison did not find the corner of the screen empty\n");
		return 1;
	}
	/* (Stage 578) a host's frames held to the truth: a frame under a mark with nothing moved is given and counted, one
	 * under no mark needs no picture, a mark with no picture is refused; the rows as lines and as a record */
	const char *tear_lines = NULL, *tear_record = NULL;
	if (cg_ui_tear(ui, "a mark", picture, 64, 36, 6) != CG_OK || cg_ui_tear(ui, NULL, NULL, 0, 0, 6) != CG_OK || cg_ui_tear(ui, "a mark", NULL, 64, 36, 6) != CG_ERR_INVALID_ARGUMENT ||
			(tear_lines = cg_ui_tear_report(ui, "p", 0)) == NULL || strstr(tear_lines, "carry p a_mark frames 1 (moved in 0, judged 0)") == NULL || strstr(tear_lines, "carry p all frames 1 ") == NULL ||
			(tear_record = cg_ui_tear_report(ui, "p", 1)) == NULL || strstr(tear_record, "{\"format\": \"chem-carry/1\", \"play\": \"p\", \"step\": 6, \"marks\": {\"a_mark\": {\"judged\": 0, ") != tear_record) {
		fprintf(stderr, "a frame's tear was not counted under its mark: %s\n", tear_lines != NULL ? tear_lines : cg_last_error());
		return 1;
	}
	/* (Stage 517) a pass's own images: a settled pixel with less than no light is refused, said where */
	static const float history[8] = { 0.0f, 0.0f, 0.0f, 128.0f, -3.0f, -3.0f, -3.0f, 128.0f }, estimate[8] = { 0.7f, 0.7f, 0.7f, 0.0f, 0.7f, 0.7f, 0.7f, 0.0f };
	if (cg_optics_light(history, estimate, 1) != CG_OK || cg_optics_light(history, estimate, 2) != CG_ERR_INTERNAL || strstr(cg_last_error(), "pixel 1") == NULL || cg_optics_light(NULL, estimate, 1) != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "a picture's light was not held to O45: %s\n", cg_last_error());
		return 1;
	}
	/* Stage 13: signals with the pointer and the keys: a timer of 2 s out of the drawer, an alarm, a wire between them */
	float x = 0, y = 0, x1 = 0, y1 = 0;
	const char *drags[][2] = { { "drawer:timer", "square:2,0" }, { "drawer:alarm", "square:3,0" } }; /* (Stage 779: the two right of the Supplies card, 512 px wide, as a hand reveals it) */
	for (int i = 0; i < 2; ++i) {
		/* (Stage 679) the drawer's box in Supplies, shut behind its booknote: revealed as a hand reaches it */
		const int revealed = cg_ui_reveal(ui, drags[i][0], &x, &y), to = revealed && cg_ui_locate(ui, drags[i][1], &x1, &y1);
		if (!revealed || !to) {
			fprintf(stderr, "not on the screen: %s\n", !revealed ? drags[i][0] : drags[i][1]);
			return 1;
		}
		cg_ui_pointer(ui, x, y, CG_POINTER_DOWN);
		cg_ui_pointer(ui, x1, y1, CG_POINTER_DOWN);
		cg_ui_pointer(ui, x1, y1, 0);
		if (i == 0) { /* the timer's editor opens: its preset typed */
			if (!cg_ui_locate(ui, "edit:value", &x, &y)) {
				fprintf(stderr, "the timer's editor did not open\n");
				return 1;
			}
			cg_ui_pointer(ui, x, y, CG_POINTER_DOWN);
			cg_ui_pointer(ui, x, y, 0);
			cg_ui_key(ui, CG_KEY_TEXT, '2');
			cg_ui_key(ui, CG_KEY_ENTER, 0);
		}
	}
	if (!cg_ui_locate(ui, "port:timer1", &x, &y) || !cg_ui_locate(ui, "item:alarm1", &x1, &y1)) {
		fprintf(stderr, "the timer's port or the alarm is not on the screen\n");
		return 1;
	}
	cg_ui_pointer(ui, x, y, CG_POINTER_DOWN);
	cg_ui_pointer(ui, x1, y1, CG_POINTER_DOWN);
	cg_ui_pointer(ui, x1, y1, 0);
	cg_ui_frame(ui, 2.5);
	cg_signals signals;
	signals.size = sizeof signals;
	if (cg_ui_signals(ui, &signals) != CG_OK || signals.count != 2 || signals.wires != 1 || signals.ringing != 1 || signals.paused != 1 || strcmp(signals.parts[0].kind, "timer") != 0 ||
			signals.parts[0].out != 1) {
		fprintf(stderr, "the timer did not ring the alarm at 2 s and pause the clock: %s\n", cg_ui_message(ui));
		return 1;
	}
	/* Stage 12: a tutorial over the screen, passed by a drag */
	cg_tutorial tutorial;
	tutorial.size = sizeof tutorial;
	if (cg_ui_tutorial(ui, &tutorial) != CG_OK || tutorial.state != CG_TUTORIAL_NONE || cg_ui_tutor(ui, "{\"format\": \"chem-tutorial/1\", \"steps\": []}") != CG_ERR_INVALID_ARGUMENT) {
		fprintf(stderr, "a screen without a tutorial, or an empty tutorial, was not told apart\n");
		return 1;
	}
	if (cg_ui_tutor(ui, "{\"format\": \"chem-tutorial/1\", \"steps\": [{\"title\": \"move\", \"text\": \"the cup to the left\", "
					   "\"checks\": [{\"text\": \"in the first square\", \"when\": {\"item\": \"cup\", \"place\": \"bench\", \"not\": {\"item\": \"cup\", \"liquid_below_ml\": 1}}}]}]}") != CG_OK) {
		fprintf(stderr, "the tutorial was refused: %s\n", cg_last_error());
		return 1;
	}
	if (cg_ui_tutorial(ui, &tutorial) != CG_OK || tutorial.state != CG_TUTORIAL_COMPLETE || tutorial.step != 1 || tutorial.steps != 1) {
		fprintf(stderr, "the one-step tutorial, already done, is not complete\n");
		return 1;
	}
	/* Stage 41: strict as opened, free when set; a caller built before `strict` is still answered */
	if (tutorial.strict != 1) {
		fprintf(stderr, "the screen did not open strict\n");
		return 1;
	}
	cg_ui_set_strict(ui, 0);
	tutorial.strict = 7;
	if (cg_ui_tutorial(ui, &tutorial) != CG_OK || tutorial.strict != 0) {
		fprintf(stderr, "the screen was not made free\n");
		return 1;
	}
	tutorial.size = (uint32_t)offsetof(cg_tutorial, strict);
	tutorial.strict = 7;
	if (cg_ui_tutorial(ui, &tutorial) != CG_OK || tutorial.strict != 7 || tutorial.steps != 1) {
		fprintf(stderr, "a cg_tutorial without `strict` was refused, or written past its size\n");
		return 1;
	}
	/* Stage 41: the experiments: a catalogue of one, the bench as opened and no tutorial */
	if (cg_ui_experiments(ui, "{\"format\": \"chem-experiments/1\", \"experiments\": [{\"id\": \"cup\", \"title\": \"a cup\", \"tutorial\": null, \"bench\": "
							  "{\"format\": \"chem-bench/1\", \"room\": {\"celsius\": 20}, \"grid\": [4, 1], \"items\": [{\"id\": \"cup\", \"at\": [1, 0], \"kind\": \"vessel\", "
							  "\"volume_ml\": 100, \"wall\": \"glass\", \"wall_g\": 50, \"contents\": {\"water\": {\"g\": 20}}}]}}]}", NULL, NULL) != CG_OK ||
			cg_ui_experiments(ui, "{}", NULL, NULL) != CG_ERR_INVALID_ARGUMENT || cg_ui_choose(ui, "kettle") != CG_ERR_INVALID_ARGUMENT || cg_ui_choose(ui, "cup") != CG_OK ||
			strcmp(cg_ui_experiment(ui), "cup") != 0) {
		fprintf(stderr, "the experiments: %s\n", cg_last_error());
		return 1;
	}
	tutorial.size = sizeof tutorial;
	if (cg_ui_tutorial(ui, &tutorial) != CG_OK || tutorial.state != CG_TUTORIAL_NONE || tutorial.strict != 0) {
		fprintf(stderr, "the experiment chosen has a tutorial, or the mode did not stay\n");
		return 1;
	}
	/* Stage 220: the author mode: the cup's bench authored, nothing kept yet; an unknown one refused; the cup again */
	{
		cg_exports authored;
		authored.size = sizeof authored;
		if (cg_ui_authored(ui, "{\"format\": \"chem-experiments/1\", \"experiments\": []}", NULL, NULL) != CG_OK || cg_ui_author(ui, "cup") != CG_OK ||
				strstr(cg_ui_authored_bench(ui), "\"cup\"") == NULL || cg_ui_take_authored(ui, &authored) != CG_OK || authored.count != 0 ||
				cg_ui_author(ui, "kettle") != CG_ERR_REFUSED || cg_ui_choose(ui, "cup") != CG_OK) {
			fprintf(stderr, "the author mode: %s\n", cg_last_error());
			return 1;
		}
	}
	/* Stage 164: the lab's steps on their own thread: painted while a frame's steps run, collected by the next call */
	cg_ui_set_threaded(ui, 1, 6.0);
	signals.size = sizeof signals;
	if (cg_ui_signals(ui, &signals) == CG_OK && signals.paused != 0) { /* (the alarm's pause, kept by the screen: the clock set going) */
		if (!cg_ui_reveal(ui, "pause", &x, &y)) { /* (Stage 779: in the clock's menu, opened as a hand reaches it) */
			fprintf(stderr, "the pause button is not on the screen\n");
			return 1;
		}
		cg_ui_pointer(ui, x, y, CG_POINTER_DOWN);
		cg_ui_pointer(ui, x, y, 0);
	}
	const int64_t waited = cg_ui_waits(ui);
	cg_ui_frame(ui, 1.0 / 60.0);
	list.size = sizeof list;
	optics.size = sizeof optics;
	if (cg_ui_draw(ui, &list) != CG_OK || cg_ui_optics(ui, &optics) != CG_OK || cg_ui_playing(ui) != NULL || cg_ui_waits(ui) != waited) {
		fprintf(stderr, "painting waited for the frame's steps (%lld waits)\n", (long long)(cg_ui_waits(ui) - waited));
		return 1;
	}
	(void)cg_ui_message(ui);
	if (cg_ui_waits(ui) != waited + 1) {
		fprintf(stderr, "a call on the screen did not collect the frame's steps (%lld waits)\n", (long long)(cg_ui_waits(ui) - waited));
		return 1;
	}
	/* Stage 187: the frame's ray budget held to what a frame costs: off as opened, then two GPU-bound misses lower it */
	if (cg_ui_frame_cost(ui, 200.0, 2.0) != CG_OPTICS_RAY_POINTS || cg_ui_governor_lowered(ui)) {
		fprintf(stderr, "the governor is on as the screen is opened\n");
		return 1;
	}
	cg_ui_set_governor(ui, 1000.0 / 120.0, CG_OPTICS_RAY_POINTS);
	(void)cg_ui_frame_cost(ui, 40.0, 2.0);
	if (cg_ui_frame_cost(ui, 40.0, 2.0) >= CG_OPTICS_RAY_POINTS || !cg_ui_governor_lowered(ui)) {
		fprintf(stderr, "two frames of 40 ms did not lower the rays' budget\n");
		return 1;
	}
	cg_ui_frame(ui, 0.25); /* (Stage 580: a quarter second's quiet: no hand at work and the view at rest, or nothing is lifted) */
	/* Stage 484: the level of the rays' limits. Off with the governor: level 0, Stage 465's five, whatever the frames.
	 * On: kept frames lift it to the picture with none while the rays' budget is whole, in one lift on a light bench;
	 * a level's missed frames lower the level and leave the rays' budget and the tag; a size not its own is
	 * refused */
	{
		cg_ray_limits limits;
		int i, level = 0, lifted_at = -1;
		float first_share = 0.0f;
		limits.size = sizeof limits;
		cg_ui_set_governor(ui, 0.0, CG_OPTICS_RAY_POINTS);
		for (i = 0; i < 200; ++i) {
			level = cg_ui_frame_detail(ui, 1000.0 / 120.0, 2.0, 50000.0);
		}
		if (level != 0 || cg_ui_ray_limits(ui, &limits) != CG_OK || limits.level != 0 || limits.lifts != 0 || limits.tag != 0 || limits.legs != 2 || limits.wavelengths != 1 || limits.turns != 0 || limits.meetings != 4 || limits.one_way != 0) {
			fprintf(stderr, "the rays' limits are not level 0's with the governor off\n");
			return 1;
		}
		cg_ui_set_governor(ui, 1000.0 / 120.0, CG_OPTICS_RAY_POINTS);
		for (i = 0; i < 1200; ++i) {
			level = cg_ui_frame_detail(ui, 1000.0 / 120.0, 2.0, 50000.0);
			(void)cg_ui_frame_cost(ui, 1000.0 / 120.0, 2.0);
			/* (Stage 521: the lift is taken up by a share of the screen a frame, then by all of it) */
			if (cg_ui_ray_limits(ui, &limits) == CG_OK && limits.lifts == 1 && lifted_at < 0) {
				lifted_at = i;
				first_share = limits.lift_share;
			}
		}
		if (lifted_at < 0 || !(first_share > 0.0f && first_share < 0.5f) || cg_ui_ray_limits(ui, &limits) != CG_OK || limits.lift_share != 1.0f) {
			fprintf(stderr, "a lift is not taken up in turns (its first frame's share %g, at the end %g)\n", first_share, limits.lift_share);
			return 1;
		}
		if (level != CG_RAY_LEVELS - 1 || cg_ui_ray_limits(ui, &limits) != CG_OK || limits.level != level || limits.lifts != 1 || limits.tag != 1 || limits.legs != 3 || limits.wavelengths != 4 || limits.turns != 4 || limits.meetings != 16 || limits.one_way != 1) {
			fprintf(stderr, "ten seconds of kept frames did not lift the rays' limits to none (level %d)\n", level);
			return 1;
		}
		for (i = 0; i < 2; ++i) { /* (two misses in ten frames: a trend; from level 0 on they are the rays' governor's) */
			level = cg_ui_frame_detail(ui, 3000.0 / 120.0, 2.0, 50000.0);
			if (cg_ui_frame_cost(ui, 3000.0 / 120.0, 2.0) != CG_OPTICS_RAY_POINTS) {
				fprintf(stderr, "a level's missed frame lowered the rays' budget\n");
				return 1;
			}
		}
		if (level != 0 || cg_ui_ray_limits(ui, &limits) != CG_OK || limits.lifts != 1 || limits.tag != 1) {
			fprintf(stderr, "frames of three refreshes did not lower the rays' limits to level 0 (level %d), or the lowering was counted a lift\n", level);
			return 1;
		}
		/* (Stage 521: lifted again, a view come closer is at level 0 at once, its frames still kept) */
		for (i = 0; i < 1200 && level == 0; ++i) {
			level = cg_ui_frame_detail(ui, 1000.0 / 120.0, 2.0, 50000.0);
			(void)cg_ui_frame_cost(ui, 1000.0 / 120.0, 2.0);
		}
		for (i = 0; i < 4; ++i) { /* (the frames after a lift are not its level's) */
			(void)cg_ui_frame_detail(ui, 1000.0 / 120.0, 2.0, 50000.0);
		}
		if (level == 0 || cg_ui_frame_detail(ui, 1000.0 / 120.0, 2.0, 400000.0) != 0) {
			fprintf(stderr, "a view come closer is not at level 0 at once (lifted to %d before it)\n", level);
			return 1;
		}
		limits.size = 4;
		if (cg_ui_ray_limits(ui, &limits) != CG_ERR_INVALID_ARGUMENT || cg_ui_ray_limits(ui, NULL) != CG_ERR_INVALID_ARGUMENT) {
			fprintf(stderr, "cg_ui_ray_limits took a struct not its own\n");
			return 1;
		}
	}
	cg_ui_frame(ui, 1.0 / 60.0); /* (closed with a frame's steps in flight) */
	cg_ui_close(ui);

	/* Stage 478: a table set read in play. A host adds each file's text and loads; with none added the load is refused
	 * with the file it wanted, no lab opens on a set not loaded, and null is refused. (A whole set loaded and played:
	 * ctest chem_tool_tables_in_play.) */
	cg_tables *tables = cg_tables_new();
	if (tables == NULL || cg_tables_species_count(tables) != 0 || cg_tables_reaction_count(tables) != 0 || cg_tables_hash(tables) != NULL) {
		fprintf(stderr, "a table set not yet loaded holds something\n");
		return 1;
	}
	if (cg_tables_load(tables) != CG_ERR_INVALID_ARGUMENT || strstr(cg_last_error(), "elements.json") == NULL) {
		fprintf(stderr, "a table set with no file was loaded: %s\n", cg_last_error());
		return 1;
	}
	if (cg_lab_open_on(tables, "{}") != NULL || cg_lab_open_on(NULL, "{}") != NULL) {
		fprintf(stderr, "a lab opened on a table set that was not loaded\n");
		return 1;
	}
	if (cg_tables_add(NULL, "x.json", "{}", 2) != CG_ERR_INVALID_ARGUMENT || cg_tables_add(tables, NULL, "{}", 2) != CG_ERR_INVALID_ARGUMENT ||
			cg_tables_add(tables, "elements.json", "{", 1) != CG_OK || cg_tables_load(tables) != CG_ERR_INVALID_ARGUMENT ||
			strstr(cg_last_error(), "elements.json") == NULL) {
		fprintf(stderr, "a table set's bad file was not refused by its name: %s\n", cg_last_error());
		return 1;
	}
	cg_tables_free(tables);
	cg_tables_free(NULL);

	/* Stage 1391: the calculator's prediction, a job on a worker of its own: started, its result JSON once done; an unmet
	 * substance refused by its kind; an ask that is no ask refused at the start. */
	{
		cg_prediction *p = cg_predict_start("{\"a\": \"silver_nitrate_aq\", \"b\": \"sodium_chloride_aq\"}", NULL, NULL, NULL);
		const char *said = p != NULL ? cg_predict_result(p) : NULL;
		if (said == NULL || strstr(said, "\"kind\": \"reacts\"") == NULL || !cg_predict_done(p) || !(cg_predict_ms(p) > 0.0)) {
			fprintf(stderr, "the calculator did not see silver chloride fall: %s\n", said != NULL ? said : cg_last_error());
			return 1;
		}
		cg_predict_free(p);
		p = cg_predict_start("{\"a\": \"silver_nitrate_aq\", \"b\": \"sodium_chloride_aq\"}", NULL, "[\"silver_nitrate_aq\"]", NULL);
		said = p != NULL ? cg_predict_result(p) : NULL;
		if (said == NULL || strstr(said, "\"kind\": \"refused\"") == NULL || strstr(said, "sodium_chloride_aq") == NULL) {
			fprintf(stderr, "the calculator answered of a substance not met: %s\n", said != NULL ? said : cg_last_error());
			return 1;
		}
		cg_predict_free(p);
		if (cg_predict_start("{\"a\": 1}", NULL, NULL, NULL) != NULL || cg_predict_start(NULL, NULL, NULL, NULL) != NULL || cg_predict_result(NULL) != NULL) {
			fprintf(stderr, "the calculator took an ask that is none\n");
			return 1;
		}
		cg_predict_free(NULL);
	}
	printf("capi_c_smoke: %s\n", cg_build_name());
	return 0;
}
