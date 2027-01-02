#include "chem_api.h"

#include "chem/error.hpp"
#include "chem/species.hpp"
#include "chem/version.hpp"
#include "chemdata/tables.hpp"
#include "lab/export.hpp"
#include "lab/governor.hpp"
#include "lab/lab.hpp"
#include "lab/prism_demo.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/predict.hpp"
#include "chemdata/provenance.hpp"
#include "lab/record.hpp"
#include "lab/screen_replay.hpp"
#include "lab/tables.hpp"
#include "lab/tear.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <algorithm>

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <memory>
#include <string>
#include <vector>

// (Stage 200) a screen the C API owns, or one it only shows (a replay's: cg_replay_ui)
struct UiDeleter {
	bool owned = true;
	UiDeleter() = default;
	UiDeleter(std::default_delete<lab::Ui>) {} // NOLINT(google-explicit-constructor): what lab::Ui::open gives
	void operator()(lab::Ui *ui) const {
		if (owned) {
			delete ui;
		}
	}
};

struct cg_ui {
	std::unique_ptr<lab::Ui, UiDeleter> ui;
	lab::Play play; // the gestures given before each frame, while it runs (Stage 33)
	bool playing = false;
	std::string text; // the last report handed out
	std::vector<cg_part> parts; // the last parts handed out, and their strings
	std::vector<std::string> part_text;
	std::vector<lab::exports::File> files; // (Stage 145) the last exports handed out, and their views
	std::vector<cg_export_file> file_views;
	lab::Governor governor{ lab::optics_layout::RAY_POINTS, 0.0 }; // (Stage 187) off as opened
	lab::Detail detail{ 0.0 }; // (Stage 484) the level of the rays' limits, off as opened
	lab::LiftTurns lift_turns{}; // (Stage 521) how much of the screen has taken its last lift up
	double load = 0.0; // (Stage 496) the last frame's load, as told with its detail
	double asked = -1.0; // (Stage 511) the points the pixels asked of the rays' budget, a few frames late
	bool arriving = false; // and whether that frame's pixels were still traced in turns, the view just come to rest
	bool detailed = false; // the frame just given to it was a level's over 0: not the rays' governor's
	std::unique_ptr<cg_ui> sides[2] = {}; // (Stage 250) side by side: each screen, borrowed (pointed at it as it is now)
	std::unique_ptr<lab::Tear> tear = nullptr; // (Stage 578) a host's frames held to the truth: the mark's measure, its rows
	std::string tear_mark = {};
	lab::TearMarks tear_marks = {};
	int tear_step = 0, tear_frame = 0;
	std::string failure = {}; // (Stage 822) the last failure handed out
	bool watched = false; // (Stage 1079) a person's window: idle counted, never while a play runs (last: the struct is made by its fields in order)
};

// the draw list crosses the boundary as it is
static_assert(sizeof(cg_draw_command) == sizeof(lab::DrawCommand));
static_assert(CG_OPTICS_KEPT_VECS == lab::optics_layout::KEPT_VECS);
static_assert(CG_OPTICS_RELAY_VECS == lab::optics_layout::RELAY_RECORD);
static_assert(CG_OPTICS_RAY_POINTS == lab::optics_layout::RAY_POINTS);
static_assert(CG_OPTICS_GLARE_HEAD == lab::OpticsGlare::HEAD && CG_OPTICS_GLARE_MOST == lab::OpticsGlare::MOST);
static_assert(CG_RAY_LEVELS == lab::Detail::LEVELS);
static_assert(offsetof(cg_draw_command, x) == offsetof(lab::DrawCommand, x));
static_assert(offsetof(cg_draw_command, first) == offsetof(lab::DrawCommand, first));

struct cg_demo {
	std::unique_ptr<lab::PrismDemo> prism;
};

struct cg_lab {
	std::unique_ptr<lab::Lab> lab;
	std::string text; // the last report or digest handed out
	std::shared_ptr<const chemdata::TableSet> tables; // (Stage 478) the set it was opened on, kept alive (none: the build's)
	~cg_lab() { lab.reset(); } // (the lab first: it points into its tables)
};

// (Stage 478) a table set in the making: the files' texts by name, and the set once loaded
struct cg_tables {
	std::map<std::string, std::string, std::less<>> files;
	std::shared_ptr<const chemdata::TableSet> set;
	std::string text; // the last hash handed out
};

namespace {

std::string &last_error() {
	thread_local std::string message;
	return message;
}

cg_status fail(cg_status status, const char *message) {
	last_error() = message;
	return status;
}

// the tables' strings, null-terminated, for the life of the library
struct TableText {
	std::vector<std::string> species_id, species_formula, reaction_id, reaction_equation;
};

const TableText &table_text() {
	static const TableText text = [] {
		static const char *const PHASE[] = { "s", "l", "g", "aq" };
		TableText t;
		const chem::SpeciesTable &table = chem::builtin_species();
		const auto key = [&table](chem::SpeciesId s) {
			const chem::SpeciesDef &def = table.species(s);
			return std::string(def.formula) + "(" + PHASE[static_cast<int>(def.phase)] + ")";
		};
		for (const chem::SpeciesDef &def : table.all_species()) {
			t.species_id.emplace_back(def.id);
			t.species_formula.emplace_back(def.formula);
		}
		for (const chem::Reaction &r : chem::builtin_reactions()) {
			t.reaction_id.emplace_back(r.id());
			std::string sides[2];
			for (const chem::Term &term : r.terms()) {
				std::string &side = sides[term.nu < 0 ? 0 : 1];
				const int count = term.nu < 0 ? -term.nu : term.nu;
				side += (side.empty() ? "" : " + ") + (count == 1 ? std::string() : std::to_string(count) + " ") + key(term.species);
			}
			t.reaction_equation.push_back(sides[0] + " -> " + sides[1]);
		}
		return t;
	}();
	return text;
}

} // namespace

extern "C" {

int32_t cg_api_version(void) {
	return CG_API_VERSION;
}

double cg_text_width(const char *utf8, float size, int32_t face) {
	return utf8 == nullptr ? 0.0 : lab::typeset::width(utf8, size, face == 1 ? lab::typeset::Face::Bold : lab::typeset::Face::Regular);
}

const char *cg_build_name(void) {
	thread_local std::string name;
	name = lab::build_name();
	return name.c_str();
}

const char *cg_engine_version(void) {
	return chem::ENGINE_VERSION; // (Stage 1225: chem/version.hpp, static)
}

const char *cg_last_error(void) {
	return last_error().c_str();
}

void cg_set_log(cg_log_fn fn, void *user) {
	if (fn == nullptr) {
		chem::set_error_sink(nullptr);
		return;
	}
	chem::set_error_sink([fn, user](const char *message) { fn(user, message); });
}

cg_status cg_debug_report(const char *message) {
	if (message == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_debug_report: null message");
	}
	chem::report_error(message);
	return fail(CG_ERR_INTERNAL, message);
}

int32_t cg_species_count(void) {
	return chem::builtin_species().species_count();
}

cg_status cg_species_get(int32_t index, cg_species_info *out) {
	if (out == nullptr || out->size < sizeof(cg_species_info)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_species_get: out is null or its size is not set");
	}
	const chem::SpeciesTable &table = chem::builtin_species();
	const chem::SpeciesId id{ index };
	if (!table.has(id)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_species_get: no such species");
	}
	const chem::SpeciesDef &def = table.species(id);
	const TableText &text = table_text();
	out->phase = static_cast<int32_t>(def.phase);
	out->charge = def.charge;
	out->id = text.species_id[static_cast<size_t>(index)].c_str();
	out->formula = text.species_formula[static_cast<size_t>(index)].c_str();
	out->molar_mass = static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
	return CG_OK;
}

int32_t cg_reaction_count(void) {
	return static_cast<int32_t>(chem::builtin_reactions().size());
}

const char *cg_reaction_id(int32_t index) {
	if (index < 0 || index >= cg_reaction_count()) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_reaction_id: no such reaction");
		return nullptr;
	}
	return table_text().reaction_id[static_cast<size_t>(index)].c_str();
}

const char *cg_reaction_equation(int32_t index) {
	if (index < 0 || index >= cg_reaction_count()) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_reaction_equation: no such reaction");
		return nullptr;
	}
	return table_text().reaction_equation[static_cast<size_t>(index)].c_str();
}

cg_lab *cg_lab_open(const char *bench_json) {
	if (bench_json == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_open: null bench");
		return nullptr;
	}
	try {
		std::string why;
		std::unique_ptr<lab::Lab> made = lab::Lab::open(bench_json, why);
		if (!made) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		return new cg_lab{ std::move(made), {}, {} };
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

// ---- a table set read in play (Stage 478)

cg_tables *cg_tables_new(void) {
	return new cg_tables{};
}

cg_status cg_tables_add(cg_tables *tables, const char *name, const char *text, uint64_t size) {
	if (tables == nullptr || name == nullptr || (text == nullptr && size > 0)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_tables_add: null tables, name or text");
	}
	try {
		tables->files[name] = text != nullptr ? std::string(text, static_cast<size_t>(size)) : std::string();
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_tables_load(cg_tables *tables) {
	if (tables == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_tables_load: null tables");
	}
	try {
		chemdata::Files files;
		files.read = [tables](std::string_view name, std::string &text) {
			const auto found = tables->files.find(name);
			if (found == tables->files.end()) {
				return false;
			}
			text = found->second;
			return true;
		};
		std::string why;
		std::shared_ptr<const chemdata::TableSet> set = chemdata::load_tables(files, why);
		if (!set) {
			return fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
		}
		tables->set = std::move(set);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

int32_t cg_tables_species_count(const cg_tables *tables) {
	return tables != nullptr && tables->set ? tables->set->table().species_count() : 0;
}

int32_t cg_tables_reaction_count(const cg_tables *tables) {
	return tables != nullptr && tables->set ? static_cast<int32_t>(tables->set->made_reactions().size()) : 0;
}

const char *cg_tables_hash(cg_tables *tables) {
	if (tables == nullptr || !tables->set) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_tables_hash: the tables are not loaded");
		return nullptr;
	}
	try {
		tables->text = lab::table_ids(lab::tables_of(*tables->set)).hash;
		return tables->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

void cg_tables_free(cg_tables *tables) {
	delete tables;
}

cg_lab *cg_lab_open_on(const cg_tables *tables, const char *bench_json) {
	if (tables == nullptr || !tables->set || bench_json == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_open_on: the tables are not loaded, or a null bench");
		return nullptr;
	}
	try {
		std::string why;
		std::unique_ptr<lab::Lab> made = lab::Lab::open(bench_json, why, lab::tables_of(*tables->set));
		if (!made) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		return new cg_lab{ std::move(made), {}, tables->set };
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

void cg_lab_close(cg_lab *lab) {
	delete lab;
}

// (Stage 1391, GAME_SPEC §13.32) a prediction on its worker: what it reads kept alive while it runs
struct cg_prediction {
	std::shared_ptr<const chemdata::TableSet> tables; // none: the build's
	std::shared_ptr<const chemdata::Sources> sources;
	std::unique_ptr<lab::predict::Job> job;
	std::string text;
	~cg_prediction() { job.reset(); } // (the job first: it reads the tables and the sources)
};

cg_prediction *cg_predict_start(const char *ask_json, const cg_tables *tables, const char *met_json, const char *sources_json) {
	if (ask_json == nullptr || (tables != nullptr && !tables->set)) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_predict_start: a null ask, or tables not loaded");
		return nullptr;
	}
	try {
		std::string why;
		lab::predict::Ask ask;
		if (!lab::predict::read_ask(ask_json, ask, why)) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		std::optional<lab::compendium::Memory> met;
		if (met_json != nullptr) {
			met.emplace();
			if (!lab::predict::read_met(met_json, *met, why)) {
				fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
				return nullptr;
			}
		}
		auto p = std::make_unique<cg_prediction>();
		if (tables != nullptr) {
			p->tables = tables->set;
		}
		if (sources_json != nullptr && !(p->sources = chemdata::read_sources(sources_json, chemdata::OFFICIAL, why))) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		p->job = std::make_unique<lab::predict::Job>(ask, p->tables ? lab::tables_of(*p->tables) : lab::builtin_tables(), std::move(met), p->sources.get());
		return p.release();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

int32_t cg_predict_done(const cg_prediction *prediction) {
	return prediction != nullptr && prediction->job && prediction->job->done() ? 1 : 0;
}

const char *cg_predict_result(cg_prediction *prediction) {
	if (prediction == nullptr || !prediction->job) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_predict_result: null prediction");
		return nullptr;
	}
	try {
		if (prediction->text.empty()) {
			prediction->text = lab::predict::to_json(prediction->job->result());
		}
		return prediction->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

double cg_predict_ms(const cg_prediction *prediction) {
	return prediction != nullptr && prediction->job ? prediction->job->ms() : 0.0;
}

void cg_predict_free(cg_prediction *prediction) {
	delete prediction;
}

cg_status cg_lab_command(cg_lab *lab, const char *command_json) {
	if (lab == nullptr || command_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_command: null argument");
	}
	try {
		std::string why;
		if (lab->lab->command(command_json, why)) {
			return CG_OK;
		}
		return fail(lab->lab->failed() ? CG_ERR_INVARIANT : CG_ERR_REFUSED, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_lab_advance(cg_lab *lab, int64_t steps) {
	if (lab == nullptr || steps < 0) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_advance: null lab or negative steps");
	}
	try {
		std::string why;
		if (lab->lab->advance(steps, why)) {
			return CG_OK;
		}
		return fail(CG_ERR_INVARIANT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_lab_set_checking(cg_lab *lab, int32_t on) {
	if (lab != nullptr) {
		lab->lab->set_checking(on != 0);
	}
}

int64_t cg_lab_step(const cg_lab *lab) {
	return lab != nullptr ? lab->lab->step() : 0;
}

int64_t cg_lab_ticks(const cg_lab *lab) {
	return lab != nullptr ? lab->lab->ticks() : 0;
}

const char *cg_lab_report(cg_lab *lab) {
	if (lab == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_report: null lab");
		return nullptr;
	}
	try {
		lab->text = lab->lab->report();
		return lab->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

const char *cg_lab_notebook(cg_lab *lab, const char *format) {
	if (lab == nullptr || format == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_notebook: null lab or format");
		return nullptr;
	}
	const std::string f(format);
	if (f != "json" && f != "csv" && f != "wide") {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_notebook: a format is json, csv or wide");
		return nullptr;
	}
	try {
		const lab::LabView view = lab->lab->view();
		lab->text = f == "json" ? lab::exports::notebook_json(view) : f == "csv" ? lab::exports::notebook_csv(view) : lab::exports::notebook_wide_csv(view);
		return lab->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

const char *cg_lab_readings(cg_lab *lab) {
	if (lab == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_readings: null lab");
		return nullptr;
	}
	try {
		lab->text = lab::record_readings_json(lab::record_readings(lab->lab->view()));
		return lab->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

const char *cg_lab_digest(cg_lab *lab) {
	if (lab == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_digest: null lab");
		return nullptr;
	}
	lab->text = lab->lab->digest();
	return lab->text.c_str();
}

const char *cg_lab_save(cg_lab *lab) {
	if (lab == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_save: null lab");
		return nullptr;
	}
	try {
		lab->text = lab->lab->save();
		return lab->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

static const char *written_bench(cg_lab *lab, lab::Lab::BenchForm form, const char *call) {
	if (lab == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, (std::string(call) + ": null lab").c_str());
		return nullptr;
	}
	try {
		std::string why;
		std::string written = lab->lab->bench(why, form);
		if (written.empty()) {
			fail(CG_ERR_REFUSED, why.c_str());
			return nullptr;
		}
		lab->text = std::move(written);
		return lab->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

const char *cg_lab_bench(cg_lab *lab) {
	return written_bench(lab, lab::Lab::BenchForm::commands, "cg_lab_bench");
}

// (Stage 220, GAME_SPEC §13.11) the items form
const char *cg_lab_bench_items(cg_lab *lab) {
	return written_bench(lab, lab::Lab::BenchForm::items, "cg_lab_bench_items");
}

cg_lab *cg_lab_load(const char *save_json) {
	if (save_json == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_lab_load: null save");
		return nullptr;
	}
	try {
		std::string why;
		std::unique_ptr<lab::Lab> made = lab::Lab::load(save_json, why);
		if (!made) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		return new cg_lab{ std::move(made), {}, {} };
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

cg_ui *cg_ui_open(const char *bench_json) {
	if (bench_json == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_open: null bench");
		return nullptr;
	}
	try {
		std::string why;
		std::unique_ptr<lab::Ui> made = lab::Ui::open(bench_json, why);
		if (!made) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		return new cg_ui{ std::move(made), {}, false, {}, {}, {}, {}, {} };
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

void cg_ui_close(cg_ui *ui) {
	delete ui;
}

void cg_ui_pointer(cg_ui *ui, float x, float y, int32_t down) { // down: the state
	if (ui == nullptr) {
		return;
	}
	try {
		const int mods = ((down & CG_POINTER_SHIFT) ? lab::Ui::ModShift : 0) | ((down & CG_POINTER_CTRL) ? lab::Ui::ModCtrl : 0) | ((down & CG_POINTER_META) ? lab::Ui::ModMeta : 0) |
				((down & CG_POINTER_RIGHT) ? lab::Ui::ModRight : 0);
		ui->ui->pointer(x, y, (down & CG_POINTER_DOWN) != 0, mods);
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_ui_set_budget(cg_ui *ui, double ms) {
	if (ui != nullptr) {
		ui->ui->set_budget(ms);
	}
}

void cg_ui_set_threaded(cg_ui *ui, int32_t on, double most_ms) {
	if (ui != nullptr) {
		ui->ui->set_threaded(on != 0, most_ms);
	}
}

void cg_ui_set_unwaited(cg_ui *ui, int32_t on) {
	if (ui != nullptr) {
		ui->ui->set_unwaited(on != 0);
	}
}

int64_t cg_ui_frames_kept(cg_ui *ui) {
	return ui != nullptr ? ui->ui->frames_kept() : 0;
}

int32_t cg_ui_steps_running(cg_ui *ui) {
	return ui != nullptr && ui->ui->steps_running() ? 1 : 0;
}

int64_t cg_ui_waits(cg_ui *ui) {
	return ui != nullptr ? ui->ui->waits() : 0;
}

int32_t cg_ui_command_running(cg_ui *ui) {
	if (ui == nullptr) {
		return 0;
	}
	try {
		return ui->ui->command_running() ? 1 : 0;
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return 0;
	}
}

void cg_ui_set_governor(cg_ui *ui, double target_ms, double ceiling) {
	if (ui != nullptr) {
		ui->governor = lab::Governor(ceiling > 0.0 ? ceiling : lab::optics_layout::RAY_POINTS, target_ms);
		ui->detail = lab::Detail(target_ms);
		ui->lift_turns = lab::LiftTurns();
		ui->detailed = false;
	}
}

void cg_ui_frame_note(cg_ui *ui, double ms, int32_t width, int32_t height, double scale, double load, double cpu_s) {
	if (ui != nullptr) {
		ui->ui->frame_note(lab::FrameSample{ ms, width, height, scale, load, cpu_s });
	}
}

void cg_ui_frame_log_dir(cg_ui *ui, const char *dir, const char *stamp) {
	if (ui != nullptr && dir != nullptr && stamp != nullptr) {
		ui->ui->set_frame_log_dir(dir, stamp);
	}
}

cg_status cg_ui_frame_log_write(cg_ui *ui, int32_t always) {
	if (ui == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_frame_log_write: null ui");
	}
	std::string path, why;
	if (!ui->ui->write_frame_log(path, why, always == 0)) {
		return always == 0 && (why == "no file asked for" || why == "nothing new to write") ? CG_OK : fail(CG_ERR_REFUSED, why.c_str());
	}
	return CG_OK;
}

double cg_ui_frame_cost(cg_ui *ui, double frame_ms, double cpu_ms) {
	if (ui == nullptr) {
		return lab::optics_layout::RAY_POINTS;
	}
	if (ui->detailed) {
		ui->detailed = false; // (Stage 484: a level's frame; a miss lowers the level first)
		return ui->governor.lifted(frame_ms, cpu_ms, ui->load, ui->asked);
	}
	return ui->governor.frame(frame_ms, cpu_ms, ui->load, ui->asked, ui->arriving || ui->lift_turns.share() < 1.0);
}

void cg_ui_set_rays_asked(cg_ui *ui, double points, int32_t arriving) {
	if (ui != nullptr) {
		ui->asked = points;
		ui->arriving = arriving != 0;
	}
}

int32_t cg_ui_frame_detail(cg_ui *ui, double frame_ms, double cpu_ms, double load) {
	if (ui == nullptr) {
		return 0;
	}
	ui->load = load; // (Stage 496: the rays' governor's too)
	const int before = ui->detail.level(), lifts = ui->detail.lifts();
	const bool lifting = ui->lift_turns.share() < 1.0; // (Stage 521)
	const int level = ui->detail.frame(frame_ms, cpu_ms, !ui->governor.lowered() || ui->governor.unspent(ui->asked), load, lifting || ui->arriving, !ui->governor.answered() && (!lifting || ui->lift_turns.slowest()), ui->ui->working()); // (Stage 580: a person at work)
	ui->detailed = (before > 0 || level > 0) && !ui->detail.settling(); // (Stage 521: a lift's settling is the rays' governor's)
	if (ui->detail.lifts() != lifts) {
		ui->lift_turns.begin(); // (Stage 521: taken up tile by tile, from the next frame)
		(void)ui->governor.lift();
	}
	(void)ui->lift_turns.frame(load, frame_ms <= std::max(ui->governor.target_ms(), cpu_ms) * lab::Governor::SLACK);
	return level;
}

cg_status cg_ui_ray_limits(cg_ui *ui, cg_ray_limits *out) {
	if (ui == nullptr || out == nullptr || out->size != sizeof(cg_ray_limits)) {
		return CG_ERR_INVALID_ARGUMENT;
	}
	const lab::RayLimits l = lab::Detail::limits(ui->detail.level());
	out->level = ui->detail.level();
	out->lifts = ui->detail.lifts();
	out->tag = ui->detail.tag();
	out->legs = l.legs;
	out->wavelengths = l.wavelengths;
	out->turns = l.turns;
	out->meetings = l.meetings;
	out->one_way = l.one_way;
	out->lift_share = static_cast<float>(ui->lift_turns.share());
	return CG_OK;
}

int32_t cg_ui_governor_lowered(cg_ui *ui) {
	return ui != nullptr && ui->governor.lowered() ? 1 : 0;
}

void cg_ui_set_flat(cg_ui *ui, int32_t flat) {
	if (ui != nullptr) {
		ui->ui->set_flat(flat != 0);
	}
}

void cg_ui_set_passes_ready(cg_ui *ui, int32_t rays, int32_t groups) {
	if (ui != nullptr) {
		ui->ui->set_passes_ready(rays != 0, groups != 0);
	}
}

void cg_ui_set_preparing(cg_ui *ui, int32_t ready, int32_t total) {
	if (ui != nullptr) {
		ui->ui->set_preparing(ready, total);
	}
}

void cg_ui_frame(cg_ui *ui, double seconds) {
	if (ui == nullptr) {
		return;
	}
	try {
		// (Stage 527: a play's gestures wait while a command of the screen's runs, as a person sees the pour go and waits)
		if (ui->playing && ui->ui->command_running()) {
			ui->play.held();
		} else if (ui->playing && !ui->play.next(*ui->ui, seconds)) { // (Stage 311: the frame's seconds, what a person step pays)
			ui->playing = false;
		}
		ui->ui->watch_idle(ui->watched && !ui->playing);
		ui->ui->frame(seconds);
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_play(cg_ui *ui, const char *play_json) {
	if (ui == nullptr || play_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_play: null argument");
	}
	try {
		std::string why;
		if (!lab::Play::read(play_json, ui->play, why)) {
			return fail(CG_ERR_INVALID_ARGUMENT, ("cg_ui_play: " + why).c_str());
		}
		ui->playing = true;
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_playing(cg_ui *ui) {
	return ui != nullptr && ui->playing ? ui->play.mark().c_str() : nullptr;
}

const char *cg_ui_play_shot(cg_ui *ui) {
	return ui != nullptr && ui->playing ? ui->play.shot().c_str() : nullptr;
}

static_assert(sizeof(cg_draw_image) == sizeof(lab::DrawImage) && offsetof(cg_draw_image, rgb) == offsetof(lab::DrawImage, rgb) && offsetof(cg_draw_image, hash) == offsetof(lab::DrawImage, hash),
		"a draw list's image is the screen's (Stage 61)");

cg_status cg_ui_draw(cg_ui *ui, cg_draw_list *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_draw_list)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_draw: null argument, or the list's size is not set");
	}
	try {
		const lab::DrawList &list = ui->ui->draw();
		out->command_count = static_cast<int32_t>(list.commands.size());
		out->commands = reinterpret_cast<const cg_draw_command *>(list.commands.data());
		out->point_count = static_cast<int32_t>(list.points.size() / 2);
		out->points = list.points.data();
		out->text_size = static_cast<int32_t>(list.text.size());
		out->text = list.text.c_str();
		out->above = list.above;
		out->image_count = static_cast<int32_t>(list.images.size());
		out->images = reinterpret_cast<const cg_draw_image *>(list.images.data());
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

namespace {

void fill_optics(const lab::OpticsScene &scene, cg_optics *out) {
	// (no view of a room unless the screen gives one: the scene as it is, still)
	const float whole[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	std::copy(whole, whole + 4, out->view);
	std::copy(whole, whole + 4, out->view_now);
	out->view_moving = 0;
	const lab::ViewRoom room = lab::Ui::view_room();
	out->room[0] = room.x;
	out->room[1] = room.y;
	out->room[2] = room.x + room.w;
	out->room[3] = room.y + room.h;
	out->relay_pool = scene.relay_pool;
	out->room_level = static_cast<float>(scene.lights_level); // (Stage 90) the room's lights the scene was made at
	out->groups = scene.groups ? 1 : 0; // (Stage 114)
	out->phase = scene.phase; // (Stage 233)
	out->phase_moved = scene.phase_moved ? 1 : 0;
	out->phase_span = scene.phase_span; // (Stage 314)
	out->rectangle_groups = scene.rectangle_groups.size() * 4 == scene.rectangles.size() && !scene.rectangle_groups.empty() ? scene.rectangle_groups.data() : nullptr;
	out->vec_count = static_cast<int32_t>(scene.table.size() / 4);
	out->table = scene.table.data();
	out->revision = scene.revision;
	out->row_count = static_cast<int32_t>(scene.rows.size());
	out->rows = scene.rows.data();
	out->line_count = static_cast<int32_t>(scene.lines.size() / 4);
	out->lines = scene.lines.data();
	out->light_count = static_cast<int32_t>(scene.lights.size() / 4);
	out->lights = scene.lights.data();
	out->wall_count = static_cast<int32_t>(scene.wall.size() / 4);
	out->wall = scene.wall.data();
	out->wall_revision = scene.wall_revision;
	out->wall_tiles_count = static_cast<int32_t>(scene.wall_tiles.size() / 4); // (Stage 333)
	out->wall_tiles = scene.wall_tiles.empty() ? nullptr : scene.wall_tiles.data();
	out->wall_tiles_revision = scene.wall_tiles_revision;
	out->cover_count = static_cast<int32_t>(scene.covers.size() / 4); // (Stage 549)
	out->covers = scene.covers.empty() ? nullptr : scene.covers.data();
	out->rectangle_count = static_cast<int32_t>(scene.rectangles.size() / 4);
	out->rectangles = scene.rectangles.empty() ? nullptr : scene.rectangles.data();
	out->shape_count = static_cast<int32_t>(scene.shapes.size() / 4);
	out->shapes = scene.shapes.data();
	out->shapes_revision = scene.shapes_revision;
	out->image_count = static_cast<int32_t>(scene.images.size() / 4);
	out->images = scene.images.empty() ? nullptr : scene.images.data();
	out->images_revision = scene.images_revision;
	out->squares_revision = scene.squares_revision; // (Stage 550)
	out->carry_count = scene.carry_count; // (Stage 578)
	out->carry_from = scene.carry_from;
	std::copy(scene.carry_box, scene.carry_box + 4, out->carry_box);
	out->eye_deg_per_px = 0.0f; // (Stage 1332: no glare unless the screen gives the eye's angle)
}

void fill_draw(const lab::DrawList &list, cg_draw_list *out) {
	out->command_count = static_cast<int32_t>(list.commands.size());
	out->commands = reinterpret_cast<const cg_draw_command *>(list.commands.data());
	out->point_count = static_cast<int32_t>(list.points.size() / 2);
	out->points = list.points.data();
	out->text_size = static_cast<int32_t>(list.text.size());
	out->text = list.text.c_str();
	out->above = list.above;
	out->image_count = static_cast<int32_t>(list.images.size());
	out->images = reinterpret_cast<const cg_draw_image *>(list.images.data());
}

} // namespace

cg_demo *cg_demo_open(const char *name) {
	if (name == nullptr || std::string(name) != "prism") {
		last_error() = "cg_demo_open: the only demo is \"prism\"";
		return nullptr;
	}
	try {
		auto demo = std::make_unique<cg_demo>();
		demo->prism = std::make_unique<lab::PrismDemo>();
		return demo.release();
	} catch (const std::exception &e) {
		last_error() = e.what();
		return nullptr;
	}
}

void cg_demo_close(cg_demo *demo) {
	delete demo;
}

void cg_demo_pointer(cg_demo *demo, float x, float y, int32_t down) {
	if (demo != nullptr) {
		demo->prism->pointer(x, y, down != 0);
	}
}

void cg_demo_turn(cg_demo *demo, float radians) {
	if (demo != nullptr) {
		demo->prism->turn(radians);
	}
}

cg_status cg_demo_draw(cg_demo *demo, cg_draw_list *out) {
	if (demo == nullptr || out == nullptr || out->size < sizeof(cg_draw_list)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_demo_draw: null argument, or the list's size is not set");
	}
	try {
		fill_draw(demo->prism->draw(), out);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_demo_optics(cg_demo *demo, cg_optics *out) {
	if (demo == nullptr || out == nullptr || out->size < sizeof(cg_optics)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_demo_optics: null argument, or the size is not set");
	}
	try {
		fill_optics(demo->prism->optics(), out);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_optics(cg_ui *ui, cg_optics *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_optics)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_optics: null argument, or the size is not set");
	}
	try {
		fill_optics(ui->ui->optics(), out);
		// (the views as the scene was made, just now)
		lab::view_affine(ui->ui->scene_view(), lab::Ui::view_room(), out->view);
		lab::view_affine(ui->ui->view(), lab::Ui::view_room(), out->view_now);
		// (Stage 255) at the pass's scale: its pixels the screen's times it
		const float s = ui->ui->pass_scale();
		for (int k = 0; k < 4; ++k) {
			out->room[k] *= s;
			if (k < 3) {
				out->view[k] *= s;
				out->view_now[k] *= s;
			}
		}
		out->view_moving = ui->ui->view_moving() ? 1 : 0;
		out->eye_deg_per_px = static_cast<float>(ui->ui->eye_deg_per_px()); // (Stage 1332)
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_optics_glare_head(float deg_per_px, int32_t width, int32_t height, float *head, int32_t count) {
	if (head == nullptr || count != CG_OPTICS_GLARE_HEAD || width <= 0 || height <= 0) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_optics_glare_head: no head, its size not CG_OPTICS_GLARE_HEAD, or no picture");
	}
	try {
		lab::optics_glare_head(lab::optics_glare_fit(deg_per_px, width, height), width, height, head);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_optics_glare_held(const float *excess, const float *veil, int32_t width, int32_t height, float deg_per_px, cg_optics_glare_check *out) {
	if (excess == nullptr || veil == nullptr || out == nullptr || out->size < sizeof(cg_optics_glare_check) || width <= 0 || height <= 0 || !(deg_per_px > 0.0f)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_optics_glare_held: null argument, no picture or angle, or the size is not set");
	}
	try {
		const size_t n = static_cast<size_t>(width) * static_cast<size_t>(height);
		// each pixel's light again from its excess (e = c (1 - 1 / b), b = 1 + e's brightest), for the reference
		std::vector<double> rgb(n * 3, 0.0);
		double most = 0.0;
		out->row = -1;
		out->edge = -1;
		for (size_t i = 0; i < n; ++i) {
			const double e = std::max({ excess[3 * i], excess[3 * i + 1], excess[3 * i + 2] });
			for (int c = 0; c < 3 && e > 0.0; ++c) {
				rgb[3 * i + static_cast<size_t>(c)] = excess[3 * i + static_cast<size_t>(c)] * (1.0 + e) / e;
			}
			if (e > most) {
				most = e;
				out->row = static_cast<int32_t>(i / static_cast<size_t>(width));
			}
		}
		out->worst = 0.0f;
		std::fill(out->drawn, out->drawn + 5, 0.0f);
		std::fill(out->reference, out->reference + 5, 0.0f);
		if (out->row < 0) {
			return CG_OK;
		}
		for (int x = 0; x < width && out->edge < 0; ++x) {
			const size_t i = static_cast<size_t>(out->row) * static_cast<size_t>(width) + static_cast<size_t>(x);
			out->edge = std::max({ excess[3 * i], excess[3 * i + 1], excess[3 * i + 2] }) > 0.0f ? x : -1;
		}
		const std::vector<double> ref = lab::optics_glare_veil(rgb, width, height, deg_per_px);
		const auto y_of = [](double r, double g, double b) { return 0.2126729 * r + 0.7151522 * g + 0.0721750 * b; };
		const double angles[5] = { 0.1, 0.3, 0.6, 1.0, 2.0 };
		for (int k = 0; k < 5; ++k) {
			const int x = out->edge - static_cast<int>(std::lround(angles[k] / deg_per_px));
			if (x < 0 || angles[k] / deg_per_px < 2.0) {
				continue;
			}
			const size_t i = 3 * (static_cast<size_t>(out->row) * static_cast<size_t>(width) + static_cast<size_t>(x));
			const double got = y_of(veil[i], veil[i + 1], veil[i + 2]), want = y_of(ref[i], ref[i + 1], ref[i + 2]);
			out->drawn[k] = static_cast<float>(got);
			out->reference[k] = static_cast<float>(want);
			if (want > 0.0) {
				out->worst = std::max(out->worst, static_cast<float>(std::abs(got - want) / want));
			}
		}
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_optics_compare(cg_ui *ui, const uint8_t *rgba, int32_t width, int32_t height, cg_optics_parity *out) {
	if (ui == nullptr || rgba == nullptr || out == nullptr || out->size < sizeof(cg_optics_parity) || width <= 0 || height <= 0) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_optics_compare: null argument, no picture, or the size is not set");
	}
	try {
		lab::OpticsParity parity;
		if (out->exposure > 0.0f && out->exposure != 1.0f) {
			lab::OpticsScene shown = ui->ui->optics(); // (Stage 90) the truth at the exposure the picture was shown at
			shown.exposure = out->exposure;
			parity = lab::optics_compare(shown, rgba, width, height);
		} else {
			parity = lab::optics_compare(ui->ui->optics(), rgba, width, height);
		}
		out->worst = static_cast<int32_t>(std::ceil(parity.worst));
		out->covered = parity.covered;
		out->over = parity.over;
		out->worst_x = parity.worst_x;
		out->worst_y = parity.worst_y;
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_tear(cg_ui *ui, const char *mark, const uint8_t *rgba, int32_t width, int32_t height, int32_t step) {
	const bool marked = mark != nullptr && mark[0] != '\0';
	if (ui == nullptr || step <= 0 || (marked && (rgba == nullptr || width <= 0 || height <= 0))) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_tear: null argument, no picture, or no step");
	}
	try {
		const int frame = ui->tear_frame++;
		const std::string name = marked ? mark : "";
		if (name.empty()) {
			return CG_OK; // (Stage 621) a frame no mark holds (a rest step's wait for the view to rest) ends no mark's measure
		}
		if (name != ui->tear_mark || step != ui->tear_step) {
			ui->tear.reset(); // (a mark's measure is its own: what moved under the mark before is not this one's)
			ui->tear_mark = name;
			ui->tear_step = step;
		}
		if (ui->tear == nullptr) {
			ui->tear = std::make_unique<lab::Tear>(step);
			const lab::ViewRoom room = lab::Ui::view_room();
			ui->tear->room(static_cast<int>(room.x), static_cast<int>(room.y), static_cast<int>(room.x + room.w), static_cast<int>(room.y + room.h));
		}
		const auto shown = [&](int x, int y, double out[4]) {
			const bool in = x >= 0 && y >= 0 && x < width && y < height;
			const uint8_t *px = in ? rgba + 4 * (static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)) : nullptr;
			for (int c = 0; c < 4; ++c) {
				out[c] = in ? px[c] / 255.0 : 0.0;
			}
		};
		const lab::TearFrame t = ui->tear->frame(ui->ui->optics_now(), shown); // (Stage 621: while the view moves, held to the view now)
		// (Stage 583) LAB_TEAR_FRAMES: each frame's counts, a line a frame (a study's: where in a move, and how long after it, the picture is torn)
		static const bool frames = std::getenv("LAB_TEAR_FRAMES") != nullptr;
		if (frames && t.judged) {
			std::printf("tear f%d %s%s: changed %lld of %lld, ghost %lld, hole %lld, lagging %lld, off %lld; over another: changed %lld, torn %lld, off %lld; jumps %lld (over another %lld)\n", frame, name.c_str(), t.moved ? " moved" : "", static_cast<long long>(t.changed),
					static_cast<long long>(t.pixels), static_cast<long long>(t.ghost), static_cast<long long>(t.hole), static_cast<long long>(t.lagging), static_cast<long long>(t.off), static_cast<long long>(t.over_changed),
					static_cast<long long>(t.over_torn), static_cast<long long>(t.over_off), static_cast<long long>(t.jumps), static_cast<long long>(t.over_jumps));
		}
		// (Stage 1737) LAB_TEAR_FILM=DIR: each judged frame of a mark whose name holds LAB_TEAR_FILM_MARK (any, unset) as a
		// picture for a person, shown | the truth | the kinds (tear_strip), DIR/f<frame>_<left>_<top>.ppm: a film of a move
		// at the game's own pace, the pass's own frames beside the truth (a study's: the truth read at every 2nd pixel)
		static const char *film = std::getenv("LAB_TEAR_FILM");
		static const char *film_mark = std::getenv("LAB_TEAR_FILM_MARK");
		if (film != nullptr && t.judged && (film_mark == nullptr || name.find(film_mark) != std::string::npos)) {
			const lab::Tear::Shot shot = ui->tear->shot(shown);
			int w = 0, h = 0;
			const std::vector<uint8_t> rgb = lab::tear_strip(ui->ui->optics_now(), shot, w, h);
			const std::string path = std::string(film) + "/f" + std::to_string(frame) + "_" + std::to_string(shot.box[0]) + "_" + std::to_string(shot.box[1]) + ".ppm";
			if (FILE *out = w > 0 ? std::fopen(path.c_str(), "wb") : nullptr; out != nullptr) {
				std::fprintf(out, "P6\n%d %d\n255\n", w, h);
				std::fwrite(rgb.data(), 1, rgb.size(), out);
				std::fclose(out);
			}
		}
		ui->tear_marks.add(name, frame, t);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_tear_report(cg_ui *ui, const char *id, int32_t record) {
	if (ui == nullptr || id == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_tear_report: null argument");
		return nullptr;
	}
	try {
		ui->text = record != 0 ? ui->tear_marks.record(id, ui->tear_step) : ui->tear_marks.lines(id);
		return ui->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

cg_status cg_optics_light(const float *history, const float *estimate, int64_t pixels) {
	if (history == nullptr || estimate == nullptr || pixels <= 0) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_optics_light: no images");
	}
	try {
		const std::string dark = lab::check_O45(history, estimate, static_cast<size_t>(pixels));
		return dark.empty() ? CG_OK : fail(CG_ERR_INTERNAL, dark.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_ui_zoom(cg_ui *ui, float x, float y, float factor) {
	if (ui != nullptr) {
		ui->ui->zoom(x, y, factor);
	}
}

void cg_ui_pan(cg_ui *ui, float dx, float dy) {
	if (ui != nullptr) {
		ui->ui->pan(dx, dy);
	}
}

void cg_ui_view(cg_ui *ui, float view[3]) {
	if (ui == nullptr || view == nullptr) {
		return;
	}
	const lab::View v = ui->ui->view();
	view[0] = v.scale;
	view[1] = v.x;
	view[2] = v.y;
}

void cg_ui_key(cg_ui *ui, int32_t key, uint32_t codepoint) {
	if (ui == nullptr || key < CG_KEY_TEXT || key > CG_KEY_REPORT) {
		return;
	}
	try {
		ui->ui->key(static_cast<lab::Ui::Key>(key), codepoint);
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_signals(cg_ui *ui, cg_signals *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_signals)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_signals: null argument, or the size is not set");
	}
	const lab::LabView view = ui->ui->lab().view();
	ui->part_text.clear();
	ui->parts.clear();
	for (const lab::ItemView &v : view.items) {
		if (v.kind == "timer" || v.kind == "monitor" || v.kind == "alarm") {
			ui->part_text.push_back(v.id);
			ui->part_text.push_back(v.kind);
			cg_part p{};
			p.col = v.col;
			p.row = v.row;
			p.out = v.part.out ? 1 : 0;
			p.ringing = v.part.ringing ? 1 : 0;
			p.left_s = v.kind == "timer" ? lab::seconds_of_ticks(v.part.left) : 0.0;
			ui->parts.push_back(p);
		}
	}
	for (size_t i = 0; i < ui->parts.size(); ++i) {
		ui->parts[i].id = ui->part_text[2 * i].c_str();
		ui->parts[i].kind = ui->part_text[2 * i + 1].c_str();
	}
	out->count = static_cast<int32_t>(ui->parts.size());
	out->parts = ui->parts.data();
	out->wires = static_cast<int32_t>(view.wires.size());
	out->rigs = static_cast<int32_t>(view.rigs.size());
	out->ringing = static_cast<int32_t>(view.ringing.size());
	out->paused = ui->ui->paused() ? 1 : 0;
	return CG_OK;
}

cg_status cg_ui_tutor(cg_ui *ui, const char *tutorial_json) {
	if (ui == nullptr || tutorial_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_tutor: null argument");
	}
	try {
		std::string why;
		return ui->ui->tutor(tutorial_json, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_tutorial(cg_ui *ui, cg_tutorial *out) {
	// a caller built before Stage 41 has no `strict`: its size ends at `steps`
	if (ui == nullptr || out == nullptr || out->size < offsetof(cg_tutorial, strict)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_tutorial: null argument, or the size is not set");
	}
	const lab::Tutorial *t = ui->ui->tutorial();
	out->state = t != nullptr ? static_cast<int32_t>(t->view().state) : CG_TUTORIAL_NONE;
	out->step = t != nullptr ? t->view().step : 0;
	out->steps = t != nullptr ? t->view().steps : 0;
	if (out->size >= offsetof(cg_tutorial, strict) + sizeof out->strict) {
		out->strict = ui->ui->strict() ? 1 : 0;
	}
	return CG_OK;
}

void cg_ui_set_strict(cg_ui *ui, int32_t strict) {
	if (ui != nullptr) {
		ui->ui->set_strict(strict != 0);
	}
}

cg_status cg_ui_add_pictures(cg_ui *ui, const char *pictures_json) {
	if (ui == nullptr || pictures_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_add_pictures: null argument");
	}
	std::string why;
	if (!ui->ui->add_pictures(pictures_json, why)) {
		return fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	}
	return CG_OK;
}

const char *cg_ui_pictures(cg_ui *ui) {
	if (ui == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_pictures: null screen");
		return nullptr;
	}
	ui->text = ui->ui->pictures();
	return ui->text.c_str();
}

int32_t cg_ui_pictures_changed(const cg_ui *ui) {
	return ui != nullptr && ui->ui->pictures_changed() ? 1 : 0;
}

void cg_ui_set_capture_ahead(cg_ui *ui, int32_t on) {
	if (ui != nullptr) {
		ui->ui->set_capture_ahead(on != 0);
	}
}

void cg_ui_capture_pictures(cg_ui *ui) {
	if (ui != nullptr) {
		ui->ui->capture_pictures();
	}
}

const char *cg_ui_picture_keys(cg_ui *ui) {
	if (ui == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_picture_keys: null screen");
		return nullptr;
	}
	ui->text = ui->ui->picture_keys();
	return ui->text.c_str();
}

cg_status cg_ui_capture_picture(cg_ui *ui, const char *supply) {
	if (ui == nullptr || supply == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_capture_picture: null argument");
	}
	if (!ui->ui->capture_picture(supply)) {
		return fail(CG_ERR_INVALID_ARGUMENT, (std::string("cg_ui_capture_picture: no supply ") + supply).c_str());
	}
	return CG_OK;
}

cg_status cg_ui_experiments(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user) {
	if (ui == nullptr || catalogue_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_experiments: null argument");
	}
	try {
		std::string why;
		std::function<std::optional<std::string>(const std::string &)> reader;
		if (read != nullptr) {
			// (Stage 1207) by value: the screen keeps it, to read a model's files when one is chosen
			reader = [read, user](const std::string &path) -> std::optional<std::string> {
				const char *text = read(user, path.c_str());
				return text != nullptr ? std::optional<std::string>(text) : std::nullopt;
			};
		}
		return ui->ui->experiments(catalogue_json, why, reader) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_puzzles(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user) {
	if (ui == nullptr || catalogue_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_puzzles: null argument");
	}
	try {
		std::string why;
		std::function<std::optional<std::string>(const std::string &)> reader;
		if (read != nullptr) {
			reader = [&](const std::string &path) -> std::optional<std::string> {
				const char *text = read(user, path.c_str());
				return text != nullptr ? std::optional<std::string>(text) : std::nullopt;
			};
		}
		return ui->ui->puzzles(catalogue_json, why, reader) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_verify(const char *catalogue_json, cg_read_file read, void *user, const char *id, const char *modes) {
	if (catalogue_json == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_verify: null catalogue");
		return nullptr;
	}
	try {
		std::function<std::optional<std::string>(const std::string &)> reader;
		if (read != nullptr) {
			reader = [&](const std::string &path) -> std::optional<std::string> {
				const char *text = read(user, path.c_str());
				return text != nullptr ? std::optional<std::string>(text) : std::nullopt;
			};
		}
		lab::VerifyOptions options;
		if (modes != nullptr) {
			options.modes.clear();
			std::string list = modes;
			for (size_t at = 0; at <= list.size();) {
				const size_t comma = std::min(list.find(',', at), list.size());
				const std::string mode = list.substr(at, comma - at);
				if (mode == "strict") {
					options.modes.push_back(lab::VerifyMode::Strict);
				} else if (mode == "person") {
					options.modes.push_back(lab::VerifyMode::Person);
				} else if (mode == "free") {
					options.modes.push_back(lab::VerifyMode::Free);
				} else if (mode == "keys") { // (Stage 288)
					options.modes.push_back(lab::VerifyMode::Keys);
				} else {
					fail(CG_ERR_INVALID_ARGUMENT, ("cg_verify: a mode is strict, person, free or keys, not \"" + mode + "\"").c_str());
					return nullptr;
				}
				at = comma + 1;
			}
		}
		std::vector<std::string> ids;
		if (id != nullptr) {
			ids.emplace_back(id);
		}
		std::vector<lab::Verified> verified;
		std::string why;
		if (!lab::verify(catalogue_json, reader, ids, options, verified, why)) {
			fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
			return nullptr;
		}
		thread_local std::string text;
		text = lab::verified_json(verified);
		return text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

cg_status cg_ui_choose(cg_ui *ui, const char *id) {
	if (ui == nullptr || id == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_choose: null argument");
	}
	try {
		std::string why;
		return ui->ui->choose(id, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_experiment(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->experiment();
	return ui->text.c_str();
}

const char *cg_ui_progress(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->progress();
	return ui->text.c_str();
}

cg_status cg_ui_set_progress(cg_ui *ui, const char *progress_json) {
	if (ui == nullptr || progress_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_set_progress: null argument");
	}
	try {
		std::string why;
		return ui->ui->set_progress(progress_json, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_message(cg_ui *ui) {
	return ui != nullptr ? ui->ui->message().c_str() : "";
}

const char *cg_ui_failure(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->failure = ui->ui->lab().failure();
	return ui->failure.c_str();
}

namespace {

cg_status hand_out(cg_ui *ui, std::vector<lab::exports::File> files, cg_exports *out) {
	ui->files = std::move(files);
	ui->file_views.clear();
	for (const lab::exports::File &f : ui->files) {
		ui->file_views.push_back(cg_export_file{ f.name.c_str(), f.text.c_str(), static_cast<int64_t>(f.text.size()) });
	}
	out->count = static_cast<int32_t>(ui->file_views.size());
	out->files = ui->file_views.empty() ? nullptr : ui->file_views.data();
	return CG_OK;
}

} // namespace

// (Stage 220, GAME_SPEC §13.11) the author mode
cg_status cg_ui_authored(cg_ui *ui, const char *catalogue_json, cg_read_file read, void *user) {
	if (ui == nullptr || catalogue_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_authored: null argument");
	}
	try {
		std::string why;
		std::function<std::optional<std::string>(const std::string &)> reader;
		if (read != nullptr) {
			reader = [&](const std::string &path) -> std::optional<std::string> {
				const char *text = read(user, path.c_str());
				return text != nullptr ? std::optional<std::string>(text) : std::nullopt;
			};
		}
		return ui->ui->authored(catalogue_json, why, reader) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_author(cg_ui *ui, const char *id) {
	if (ui == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_author: null ui");
	}
	try {
		std::string why;
		return ui->ui->author(id == nullptr ? "" : id, why) ? CG_OK : fail(CG_ERR_REFUSED, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

// (Stage 262, GAME_SPEC §13.18) accessibility
const char *cg_ui_elements(cg_ui *ui) {
	if (ui == nullptr) {
		return "[]";
	}
	try {
		ui->text = lab::a11y::to_json(ui->ui->elements());
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return "[]";
	}
	return ui->text.c_str();
}

void cg_ui_focus(cg_ui *ui, const char *name) {
	if (ui != nullptr && name != nullptr) {
		ui->ui->focus(name);
	}
}

int cg_ui_press_element(cg_ui *ui, const char *name, int menu) {
	return ui != nullptr && name != nullptr && ui->ui->press(name, menu != 0) ? 1 : 0;
}

const char *cg_ui_take_spoken(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_spoken();
	return ui->text.c_str();
}

int cg_ui_speak(cg_ui *ui) {
	return ui != nullptr && ui->ui->speak() ? 1 : 0;
}

int cg_ui_sound(cg_ui *ui, float *lr, int32_t frames, int32_t rate) {
	if (ui == nullptr || lr == nullptr || frames < 0 || rate <= 0) {
		return -1;
	}
	ui->ui->sound(lr, frames, rate); // (Stage 715)
	return 0;
}

void cg_ui_watch_idle(cg_ui *ui, int32_t on) {
	if (ui != nullptr) {
		ui->watched = on != 0; // (Stage 1079)
	}
}

void cg_ui_sleep(cg_ui *ui, int32_t on) {
	if (ui != nullptr) {
		ui->ui->sleep(on != 0);
	}
}

int cg_ui_asleep(cg_ui *ui) {
	return ui != nullptr && ui->ui->asleep() ? 1 : 0;
}

void cg_ui_minimised(cg_ui *ui, int32_t on) {
	if (ui != nullptr) {
		ui->ui->minimised(on != 0); // (Stage 1124)
	}
}

void cg_ui_paste(cg_ui *ui, const char *utf8) {
	if (ui == nullptr || utf8 == nullptr) {
		return;
	}
	try {
		ui->ui->paste(utf8); // (Stage 1861)
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_ui_window(cg_ui *ui, int32_t minimised, int32_t drawn) {
	if (ui != nullptr) {
		ui->ui->window(minimised != 0, drawn != 0); // (Stage 1193)
	}
}

int cg_ui_asking_minimised(cg_ui *ui) {
	return ui != nullptr && ui->ui->asking_minimised() ? 1 : 0;
}

const char *cg_ui_authored_bench(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->authored_bench();
	return ui->text.c_str();
}

cg_status cg_ui_take_authored(cg_ui *ui, cg_exports *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_exports)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_take_authored: null ui or out, or an out of another size");
	}
	return hand_out(ui, ui->ui->take_authored(), out);
}

// (Stage 245, GAME_SPEC §13.15) level packs
cg_status cg_ui_pack(cg_ui *ui, const char *name, const char *bytes, int64_t size) {
	if (ui == nullptr || name == nullptr || (bytes == nullptr && size != 0) || size < 0) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_pack: null ui, name or bytes, or a size below 0");
	}
	try {
		std::string why;
		return ui->ui->pack(name, std::string_view(bytes == nullptr ? "" : bytes, static_cast<size_t>(size)), why) ? CG_OK : fail(CG_ERR_REFUSED, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

int cg_ui_take_import_asked(cg_ui *ui) {
	return ui != nullptr && ui->ui->take_import_asked() ? 1 : 0;
}

const char *cg_ui_pack_journal(cg_ui *ui, const char *name) {
	if (ui == nullptr || name == nullptr) {
		return "";
	}
	const std::string_view text = ui->ui->pack_journal(name);
	return text.empty() ? "" : text.data(); // (a pack's file: a whole string, so ended by its NUL)
}

cg_status cg_ui_take_packs(cg_ui *ui, cg_exports *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_exports)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_take_packs: null ui or out, or an out of another size");
	}
	return hand_out(ui, ui->ui->take_packs(), out);
}


cg_status cg_ui_exports(cg_ui *ui, cg_exports *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_exports)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_exports: null ui or out, or an out of another size");
	}
	try {
		return hand_out(ui, ui->ui->exports(), out);
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_take_exports(cg_ui *ui, cg_exports *out) {
	if (ui == nullptr || out == nullptr || out->size < sizeof(cg_exports)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_take_exports: null ui or out, or an out of another size");
	}
	return hand_out(ui, ui->ui->take_exports(), out);
}

// (Stage 205, GAME_SPEC §13.9) the export panel's formats, the lab report
const char *cg_ui_export_formats(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text.clear();
	for (const std::string &f : ui->ui->export_formats()) {
		ui->text += (ui->text.empty() ? "" : ",") + f;
	}
	return ui->text.c_str();
}

const char *cg_ui_export_format_names(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text.clear();
	for (const std::string &f : lab::Ui::export_format_names()) {
		ui->text += (ui->text.empty() ? "" : ",") + f;
	}
	return ui->text.c_str();
}

cg_status cg_ui_set_export_formats(cg_ui *ui, const char *formats) {
	if (ui == nullptr || formats == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_set_export_formats: null argument");
	}
	std::vector<std::string> list;
	std::string_view rest(formats);
	while (!rest.empty()) {
		const size_t comma = rest.find(',');
		list.emplace_back(rest.substr(0, comma));
		rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
	}
	ui->ui->set_export_formats(list);
	return CG_OK;
}

// (Stage 238, GAME_SPEC §13.13) the player's preferences
const char *cg_ui_settings(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->settings();
	return ui->text.c_str();
}

cg_status cg_ui_set_smells(cg_ui *ui, const char *table_json) {
	if (ui == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_set_smells: null argument");
	}
	try {
		if (table_json == nullptr || *table_json == '\0') {
			ui->ui->set_smells(nullptr);
			return CG_OK;
		}
		std::string why;
		const auto smells = lab::Smells::read(table_json, why);
		if (smells == nullptr) {
			return fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
		}
		ui->ui->set_smells(smells);
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_ui_set_settings(cg_ui *ui, const char *settings_json) {
	if (ui == nullptr || settings_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_set_settings: null argument");
	}
	try {
		std::string why;
		return ui->ui->set_settings(settings_json, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

int32_t cg_ui_take_settings_changed(cg_ui *ui) {
	return ui != nullptr && ui->ui->take_settings_changed() ? 1 : 0;
}

const char *cg_ui_lab_report(cg_ui *ui, const char *format) {
	if (ui == nullptr || format == nullptr) {
		return "";
	}
	try {
		const std::string_view f(format);
		if (f != "html" && f != "md" && f != "tex") {
			return ""; // (the text formats': Word's is bytes, cg_ui_lab_report_file)
		}
		ui->text = lab::doc::written(ui->ui->lab_report(), f);
		return ui->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return "";
	}
}

cg_status cg_ui_lab_report_file(cg_ui *ui, const char *format, const char **bytes, int64_t *size) {
	if (ui == nullptr || format == nullptr || bytes == nullptr || size == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_lab_report_file: null argument");
	}
	try {
		const std::string_view f(format);
		if (std::find_if(std::begin(lab::doc::REPORT_FORMATS), std::end(lab::doc::REPORT_FORMATS), [&](const char *g) { return f == g; }) == std::end(lab::doc::REPORT_FORMATS)) {
			return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_lab_report_file: not a format of the lab report's (docx, html, md, tex)");
		}
		ui->text = lab::doc::written(ui->ui->lab_report(), f);
		*bytes = ui->text.data();
		*size = static_cast<int64_t>(ui->text.size());
		return CG_OK;
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_take_export(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_export();
	return ui->text.c_str();
}

const char *cg_ui_take_report(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	try {
		ui->text = ui->ui->take_report(); // (Stage 1870)
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		ui->ui->report_written("", e.what());
		ui->text.clear();
	}
	return ui->text.c_str();
}

void cg_ui_report_written(cg_ui *ui, const char *folder, const char *why) {
	if (ui != nullptr && folder != nullptr && why != nullptr) {
		ui->ui->report_written(folder, why);
	}
}

// (Stage 186, GAME_SPEC §13.9) the lab journal
cg_status cg_ui_record(cg_ui *ui, const char *host) {
	if (ui == nullptr || host == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_record: null ui or host");
	}
	ui->ui->record(host);
	return CG_OK;
}

const char *cg_ui_take_journal(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_journal();
	return ui->text.c_str();
}

cg_status cg_ui_mark_journal(cg_ui *ui) {
	if (ui == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_mark_journal: null ui");
	}
	ui->ui->mark_journal();
	return CG_OK;
}

// (Stage 196, GAME_SPEC §13.9) where the game stands, and the game resumed from it
const char *cg_ui_resume_point(cg_ui *ui) {
	if (ui == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_resume_point: null ui");
		return nullptr;
	}
	try {
		ui->text = ui->ui->resume_point();
		return ui->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

cg_status cg_ui_resume(cg_ui *ui, const char *resume_point) {
	if (ui == nullptr || resume_point == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_resume: null ui or resume point");
	}
	try {
		std::string why;
		return ui->ui->resume(resume_point, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

// (Stage 200, GAME_SPEC §13.9) a journal kept with the player's approval, and the kept ones' replays
void cg_ui_ask_keep_journal(cg_ui *ui, const char *question) {
	if (ui != nullptr && question != nullptr) {
		ui->ui->ask_keep_journal(question);
	}
}

const char *cg_ui_take_keep_answer(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_keep_answer();
	return ui->text.c_str();
}

cg_status cg_ui_set_journals(cg_ui *ui, const char *journals_json) {
	if (ui == nullptr || journals_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_set_journals: null argument");
	}
	try {
		std::string why;
		return ui->ui->set_journals(std::string_view(journals_json), why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

const char *cg_ui_take_replay_asked(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_replay_asked();
	return ui->text.c_str();
}

cg_status cg_ui_read_journal(cg_ui *ui, const char *name, const char *text) {
	if (ui == nullptr || name == nullptr || text == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_read_journal: null argument");
	}
	try {
		std::string why;
		return ui->ui->read_journal(name, text, why) ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

int64_t cg_ui_replay_asked_frame(cg_ui *ui) {
	return ui == nullptr ? -1 : ui->ui->replay_asked_frame();
}

int32_t cg_ui_take_replay_folder_asked(cg_ui *ui) {
	return ui != nullptr && ui->ui->take_replay_folder_asked() ? 1 : 0;
}

void cg_ui_add_replay_folder(cg_ui *ui, const char *path) {
	if (ui != nullptr && path != nullptr) {
		ui->ui->add_replay_folder(path);
	}
}

// what each screen the replay opens is given, as the recording screen was: the catalogue (its files read once, at
// the open) and the supplies' pictures
struct ReplayPrepared {
	std::string catalogue;
	std::map<std::string, std::string> files;
	std::vector<std::string> pictures;
	bool opening = true; // the read is the host's only while the replay opens
	std::string failed; // the catalogue a screen refused, at the open (the replay is not opened)
};

// (Stage 249: a comparison's screens too) the catalogue given each screen a replay opens
static lab::ScreenReplay::Prepare replay_prepare(const std::shared_ptr<ReplayPrepared> &prepared, cg_read_file read, void *user) {
	return [prepared, read, user](lab::Ui &ui) {
		for (const std::string &p : prepared->pictures) {
			std::string why;
			ui.add_pictures(p, why);
		}
		if (prepared->catalogue.empty()) {
			return;
		}
		std::string why;
		const bool live = prepared->opening;
		const bool ok = ui.experiments(prepared->catalogue, why, [prepared, live, read, user](const std::string &path) -> std::optional<std::string> { // (Stage 1207: kept by the screen)
			const auto kept = prepared->files.find(path);
			if (kept != prepared->files.end()) {
				return kept->second;
			}
			const char *text = live && read != nullptr ? read(user, path.c_str()) : nullptr;
			if (text == nullptr) {
				return std::nullopt;
			}
			return prepared->files[path] = text;
		});
		if (!ok && live) {
			prepared->failed = why;
		}
	};
}

// (Stage 250, GAME_SPEC §13.17) side by side: each screen, as a cg_ui that does not own it
cg_ui *cg_ui_side_screen(cg_ui *ui, int32_t run) {
	if (ui == nullptr || (run != 0 && run != 1)) {
		return nullptr;
	}
	lab::Ui *screen = ui->ui->side_screen(run);
	std::unique_ptr<cg_ui> &view = ui->sides[run];
	if (screen == nullptr) {
		view.reset();
		return nullptr;
	}
	if (!view) {
		view.reset(new cg_ui{ std::unique_ptr<lab::Ui, UiDeleter>(nullptr, UiDeleter{}), {}, false, {}, {}, {}, {}, {} });
		view->ui.get_deleter().owned = false;
	}
	if (view->ui.get() != screen) {
		view->ui.release();
		view->ui.reset(screen);
	}
	return view.get();
}

void cg_ui_set_pass_scale(cg_ui *ui, float scale) {
	if (ui != nullptr) {
		ui->ui->set_pass_scale(scale);
	}
}

void cg_ui_side_place(int32_t run, float *x, float *y, float *scale) {
	float px = 0, py = 0, ps = 1;
	lab::Ui::side_place(run, px, py, ps);
	if (x != nullptr) {
		*x = px;
	}
	if (y != nullptr) {
		*y = py;
	}
	if (scale != nullptr) {
		*scale = ps;
	}
}

// (Stage 249, GAME_SPEC §13.16) comparisons: the two rows chosen, and their journals read
const char *cg_ui_take_compare_asked(cg_ui *ui) {
	if (ui == nullptr) {
		return "";
	}
	ui->text = ui->ui->take_compare_asked();
	return ui->text.c_str();
}

cg_status cg_ui_open_comparison(cg_ui *ui, const char *journal_a, int32_t level_a, const char *journal_b, int32_t level_b, const char *catalogue_json, cg_read_file read, void *user) {
	if (ui == nullptr || journal_a == nullptr || journal_b == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_open_comparison: null argument");
	}
	try {
		auto prepared = std::make_shared<ReplayPrepared>();
		prepared->catalogue = catalogue_json != nullptr ? catalogue_json : "";
		std::string why;
		const bool ok = ui->ui->open_comparison(journal_a, level_a, journal_b, level_b, replay_prepare(prepared, read, user), why);
		prepared->opening = false; // (from here on the prepare reads only what it kept)
		if (!ok) {
			return fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
		}
		return prepared->failed.empty() ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, ("cg_ui_open_comparison: the catalogue: " + prepared->failed).c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

struct cg_replay {
	std::unique_ptr<lab::ScreenReplay> replay;
	std::shared_ptr<ReplayPrepared> prepared;
	cg_ui view; // the replaying screen, not owned: pointed at the replay's own after each call that may replace it
	std::string text;
	void show() {
		const lab::Ui *now = &replay->ui();
		if (view.ui.get() != now) {
			view.ui.release();
			view.ui.reset(&replay->ui());
		}
	}
};

cg_replay *cg_replay_open(const char *journal, const char *catalogue_json, cg_read_file read, void *user) {
	if (journal == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_replay_open: null journal");
		return nullptr;
	}
	try {
		auto prepared = std::make_shared<ReplayPrepared>();
		prepared->catalogue = catalogue_json != nullptr ? catalogue_json : "";
		auto prepare = replay_prepare(prepared, read, user);
		std::string why;
		std::unique_ptr<lab::ScreenReplay> made = lab::ScreenReplay::open(journal, why, prepare);
		prepared->opening = false; // (from here on the prepare reads only what it kept)
		if (!made || !prepared->failed.empty()) {
			fail(CG_ERR_INVALID_ARGUMENT, (made ? "cg_replay_open: the catalogue: " + prepared->failed : why).c_str());
			return nullptr;
		}
		auto *out = new cg_replay{ std::move(made), prepared, cg_ui{ std::unique_ptr<lab::Ui, UiDeleter>(nullptr, UiDeleter{}), {}, false, {}, {}, {}, {}, {} }, {} };
		out->view.ui.get_deleter().owned = false;
		out->show();
		return out;
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

void cg_replay_close(cg_replay *replay) {
	delete replay;
}

cg_ui *cg_replay_ui(cg_replay *replay) {
	return replay != nullptr ? &replay->view : nullptr;
}

cg_status cg_replay_add_pictures(cg_replay *replay, const char *pictures_json) {
	if (replay == nullptr || pictures_json == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_replay_add_pictures: null argument");
	}
	std::string why;
	if (!replay->replay->ui().add_pictures(pictures_json, why)) {
		return fail(CG_ERR_INVALID_ARGUMENT, why.c_str());
	}
	replay->prepared->pictures.emplace_back(pictures_json);
	return CG_OK;
}

void cg_replay_set_title(cg_replay *replay, const char *title) {
	if (replay != nullptr && title != nullptr) {
		replay->replay->set_title(title);
	}
}

void cg_replay_watch(cg_replay *replay, double seconds) {
	if (replay == nullptr) {
		return;
	}
	try {
		replay->replay->watch(seconds);
		replay->show();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_replay_pointer(cg_replay *replay, float x, float y, int32_t state) {
	if (replay == nullptr) {
		return;
	}
	try {
		replay->replay->pointer(x, y, (state & CG_POINTER_DOWN) != 0);
		replay->show();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
	}
}

void cg_replay_set_playing(cg_replay *replay, int32_t on) {
	if (replay != nullptr) {
		replay->replay->set_playing(on != 0);
	}
}

cg_status cg_replay_seek(cg_replay *replay, int64_t frame) {
	if (replay == nullptr) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_replay_seek: null replay");
	}
	try {
		const bool ok = replay->replay->seek(frame);
		replay->show();
		return ok || replay->replay->difference().empty() ? CG_OK : fail(CG_ERR_INVALID_ARGUMENT, replay->replay->difference().c_str());
	} catch (const std::exception &e) {
		return fail(CG_ERR_INTERNAL, e.what());
	}
}

cg_status cg_replay_state_of(cg_replay *replay, cg_replay_state *out) {
	if (replay == nullptr || out == nullptr || out->size < sizeof(cg_replay_state)) {
		return fail(CG_ERR_INVALID_ARGUMENT, "cg_replay_state_of: null argument, or the state's size is not set");
	}
	const lab::ScreenReplay &r = *replay->replay;
	replay->text = r.difference();
	out->frame = r.frame();
	out->frames = r.frames();
	out->seconds = r.seconds();
	out->length = r.length();
	out->speed = r.speed();
	out->playing = r.playing() ? 1 : 0;
	out->over = r.over() ? 1 : 0;
	out->back_asked = r.back_asked() ? 1 : 0;
	out->difference = replay->text.c_str();
	return CG_OK;
}

const char *cg_ui_report(cg_ui *ui) {
	if (ui == nullptr) {
		fail(CG_ERR_INVALID_ARGUMENT, "cg_ui_report: null ui");
		return nullptr;
	}
	try {
		ui->text = ui->ui->lab().report();
		return ui->text.c_str();
	} catch (const std::exception &e) {
		fail(CG_ERR_INTERNAL, e.what());
		return nullptr;
	}
}

int32_t cg_ui_locate(cg_ui *ui, const char *what, float *x, float *y) {
	if (ui == nullptr || what == nullptr || x == nullptr || y == nullptr) {
		return 0;
	}
	return ui->ui->locate(what, *x, *y) ? 1 : 0;
}

int32_t cg_ui_reveal(cg_ui *ui, const char *what, float *x, float *y) {
	if (ui == nullptr || what == nullptr || x == nullptr || y == nullptr) {
		return 0;
	}
	return lab::bring_into_sight(*ui->ui, what) && ui->ui->locate(what, *x, *y) ? 1 : 0; // (Stage 679: or from behind its booknote)
}

} // extern "C"
