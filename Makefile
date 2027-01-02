GODOT ?= $(if $(GODOT_BIN),$(GODOT_BIN),godot)
GODOT_PROJECT := engines/godot
CMAKE ?= cmake
CTEST ?= ctest
NCPU := $(shell sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
# compiles: (Stage 210) half the cores, each build and test run holding that many of the machine's slots
# (tools/slots.py: every worktree's runs share LOCAL_SLOTS, the cores less two; none waits past LOCAL_MOST_S, 300 s:
# what is longer runs on GitHub's runners, make remote-check); a cold godot-cpp build (about 1100 TUs; an unbounded -j
# swaps): 4 until its library exists
# (Stage 678) $(call text,NAME): what was given as NAME=, letter by letter, one word of the shell: "$(NAME)" lost the
# "$1" of "$10 a month" to make, and ran what stood between backquotes
# (Stage 1383) a line break too, from the environment (CHEM_NL): make ended the command at it, and the shell said
# "unexpected EOF while looking for matching `'", which read as the apostrophe's fault
define CHEM_NL


endef
export CHEM_NL
text = '$(subst $(CHEM_NL),'"$$CHEM_NL"',$(subst ','\'',$(value $(1))))'
JOBS ?= $(shell echo $$(( $(NCPU) / 2 )))
GODOTCPP_LIB := $(wildcard native/build/bin/libgodot-cpp*.a)
JOBS_EXT ?= $(if $(GODOTCPP_LIB),$(JOBS),4)
CTEST_JOBS ?= $(JOBS)
# (Stage 210) a run takes its slots first: SLOT, then --slots N --kind K --name NAME [--build DIR --targets T] [--hint H] --
# COMMAND (kinds: build, not refused on an estimate; test, refused when it would pass LOCAL_MOST_S; gate and quick,
# bounded by their own budgets; LOCAL=gpu, the Godot host's and the GPU's, never refused)
SLOT := python3 -I tools/slots.py run
# (Stage 224) the GPU alone: a windowed run that times or pictures the optical pass holds this machine's one GPU lock
# (Stage 641) GPU_MINUTES=m: its expected length declared (else its past runs'): the GPU's queue ranks by it
GPU = python3 -I tools/slots.py gpu --name "$@ ($(notdir $(CURDIR)))" $(if $(GPU_MINUTES),--minutes $(GPU_MINUTES)) --
# (Stage 286) a GPU run on a snapshot of the project, taken when it is asked for (tools/gpu_snapshot.py: GPU_PROJECT its
# path): the tree builds and edits on while it waits for the GPU and plays
SNAP = python3 -I tools/gpu_snapshot.py run --project $(GODOT_PROJECT) --
# CTEST_LOAD=n: no ctest entry started while the machine's load is over n (Stage 68). Off unless asked: ctest then
# starts none at all while another's run keeps the load up (a gate waited out another worktree's whole run)
CTEST_LOAD ?=
ctest_load = $(if $(CTEST_LOAD),--test-load $(CTEST_LOAD),)
# a tree configured for the first time gets Ninja when installed
NINJA := $(shell command -v ninja 2>/dev/null)
gen = $(if $(wildcard $(1)/CMakeCache.txt),,$(if $(NINJA),-G Ninja,))

# (Stage 118) the merge drivers .gitattributes names, registered in the clone's git config and kept current
# (tools/setup_git.sh: quiet unless it changes something; docs/WORKFLOW.md, "Merging main")
_setup_git := $(shell tools/setup_git.sh 1>&2)
# The banners, without being asked: (Stage 118) main's verification failed, until a fix lands (tools/verify_main.py);
# (Stage 277) this worktree's branch's land outcome, from the train (tools/train.py); (Stage 597) readings recorded
# beyond their resolution, until the user has looked (tools/approvals.py); (Stage 599) this worktree's sign-off
# request's verdict, from the inbox (tools/inbox.py). (Stage 601) Each line said once a worktree, again after an hour
# (SAID_S) or when it changes, not at every make (tools/said.py; BANNERS=all: every make)
# (Stage 1554) none before make claim: its first "Stage N" was the news's, and was taken for the number claimed
ifneq ($(MAKECMDGOALS),claim)
_banners := $(shell { python3 -I tools/verify_main.py banner; python3 -I tools/train.py banner; \
	python3 -I tools/approvals.py banner; python3 -I tools/inbox.py banner; } 2>&1 >/dev/null | python3 -I tools/said.py 1>&2)
endif

BUILD_CORE := native/build-core
BUILD_EXT := native/build
BUILD_ASAN := native/build-asan
# (Stage 1355) DEBUG_INFO=full: a debugger's variables too (-g); without it functions, files and lines alone, a third of the bytes
DEBUG_SET = -DCHEM_DEBUG_INFO=$(or $(DEBUG_INFO),lines)

.PHONY: glare-zoom glare-zoom-run alarms ci-reads approvals known-wrongs ask ask-wait inbox inbox-show inbox-decide inbox-filtered inbox-user inbox-verdicts web-serve pass-study pass-ab pass-cpu-profile pass-coverage shader-profile compile-cost pass-times local-waits remote remote-check remote-wait flame-fields flame-share ci-compare asan-run core-run core-config lab-tests chem-tests chem-tool chemsim land land-priority land-check land-status pre-land play-ready cov-build impact-map pictures pass-cost glare-check prism prism-shots core check quick gate-clear-cache native native-debug native-asan asan-build asan-gate ctest gates gate gates-full test run godot-data demo demo-bench sessions sessions-check verify-check verify-record times-record times-check estimates-record smooth-check smooth-record shares-record shares-check shares-pending shares-smoke records schema screenshots

# ---------------------------------------------------------------- native (C++)
# The three trees (docs/WORKFLOW.md):
#   build-core  the tests and chem_tool, no godot-cpp: the inner loop and every ctest gate
#   build       the GDExtension Godot loads (chem.gdextension -> engines/godot/bin), no tests
#   build-asan  the tests under ASan+UBSan, no godot-cpp

core: core-config
	$(SLOT) --slots $(JOBS) --kind build --name core --build $(BUILD_CORE) -- $(CMAKE) --build $(BUILD_CORE) -j $(JOBS)
core-config:
	@$(CMAKE) -S native -B $(BUILD_CORE) $(call gen,$(BUILD_CORE)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=ON > /dev/null
# (Stage 190) one binary of the tree, not every one: the inner loop's build (`make lab-tests`, then a filter)
lab-tests chem-tests chem-tool chemsim: core-config
	$(SLOT) --slots $(JOBS) --kind build --name $@ --build $(BUILD_CORE) --targets $(subst -,_,$@) -- \
		$(CMAKE) --build $(BUILD_CORE) -j $(JOBS) --target $(subst -,_,$@)
# (Stage 739, T-HEAD-6) chemsim's tarball from this build: build/chemsim/chemsim-<v>-<os>-<arch>.tar.gz, unpacked and
# used away from the repository (nothing published: tools/chemsim_dist.py)
.PHONY: chemsim-dist
chemsim-dist: chemsim
	@python3 -I tools/chemsim_dist.py --smoke

# (Stage 242, docs/WORKFLOW.md "The pass's digest") the optical pass's own frames through the plays, on the CPU: each
# mark's digest (every sampled pixel's bits, in double and in single precision) and the work its frames took
#   make pass-study [ONLY=bench]            # print them
#   make pass-ab BASE=main [ONLY=bench]     # the per-pixel source against BASE's: the same bits, or it fails
#   make pass-ab BASE=main PICTURE=1        # ... or the same picture (no pixel over WITHIN=1 on the eye metric)
#   make pass-ab BASE=main WHOLE=1          # BASE built whole (Stage 242 on), not its shader in this tree
pass-study: chem-tool
	@$(SLOT) --slots 6 --kind test --name "study pass$(ONLY_KEY)" -- $(BUILD_CORE)/chem_tool study pass $(if $(ONLY),--only $(ONLY),)
# (Stage 312) what composing the optical scene costs the CPU, a play's marks (a census play: build/census/plays/)
.PHONY: compose-study
compose-study: chem-tool
	@test -n "$(PLAY)" || { echo "make compose-study PLAY=build/census/plays/census_ksp.json"; exit 2; }
	@$(SLOT) --slots 1 --kind test --name "study compose $(notdir $(PLAY)) $(FRAMES)" -- $(BUILD_CORE)/chem_tool study compose --play $(CURDIR)/$(PLAY) $(if $(FRAMES),--frames $(FRAMES),) $(if $(filter 1,$(STILL)),--still,)
# (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is", §18 O50) how torn a play's moves are shown: each frame of a
# move held to its scene's truth, the pass's own frames stepped on the CPU as the GPU steps them (lab/tear.hpp, chem_tool
# study carry); CARRIED=play (data/plays/carried.json), MARKS=a,b the marks measured, STEP=n every n-th pixel's truth,
# TURNS=0 moved pixels traced at once, CARRY=0 a moved body's picture not carried (as before Stage 578), SHOTS=dir each
# mark's worst frame as a picture.
#   make carry-check    the play's marks against the record of what stands (bench/carry/, tools/carry_record.py): O50 in
#                       every move (its known-wrong frames let be), no mark worse than its row (ctest carry_record, the long tier)
#   make carry-record   the record written (APPROVED=1 where a row is worse, after the user's approval)
.PHONY: carry-study carry-check carry-record carry-gpu carry-gpu-record
CARRIED ?= data/plays/carried.json
CARRY_STEP := 6
# (Stage 1765) MARKS= the marks measured, RECORD= the record they are held to (bench/carry/<play>.json by default): poured's
# close-up marks have a record of their own (make carry-check CARRIED=data/plays/poured.json MARKS='tilt near,held near,upright
# near' RECORD=bench/carry/poured_near.json; the far marks alone: MARKS='tilt far,held far,upright far')
CARRY_RUN = build/carry/$(basename $(notdir $(if $(RECORD),$(RECORD),$(CARRIED)))).json
carry-study: chem-tool
	@$(SLOT) --slots 4 --kind test --name "study carry $(notdir $(CARRIED)) $(MARKS)" -- $(BUILD_CORE)/chem_tool study carry --play $(CARRIED) $(if $(MARKS),--marks "$(MARKS)",) $(if $(STEP),--step $(STEP),) $(if $(TURNS),--turns $(TURNS),) $(if $(CARRY),--carry $(CARRY),) $(if $(SHOTS),--shots $(SHOTS),) $(if $(JSON),--json $(JSON),)
carry-check carry-record: chem-tool
	@mkdir -p build/carry
	@LAB_THREADS=4 $(SLOT) --slots 4 --kind test --name "$@ $(notdir $(CARRIED))" -- $(BUILD_CORE)/chem_tool study carry --play $(CARRIED) $(if $(MARKS),--marks "$(MARKS)",) --step $(CARRY_STEP) --json $(CARRY_RUN)
	@python3 -I tools/carry_record.py $(if $(filter carry-record,$@),write,check) $(CARRY_RUN) $(if $(RECORD),--record $(RECORD),)
# (Stage 578) the same measure of the GPU's own frames: the play in the game, the governor off, each frame of a move as the
# pass shows it read back and held to the truth of its scene (LAB_TEAR: ChemLab::tear_frame), against the record of what
# stands on this machine (bench/carry/<play>_gpu.json; carry-gpu-record writes it). Headless first, then a window under a
# time limit. CARRY=0: a moved body's picture not carried, as before the stage. (Stage 649) Under the full ray limits, as
# make screenshots: the truth it is held to is the full picture, and the game's own limits (Stage 465) are the user's look,
# not a carry's (LAB_TRACE_TURNS=0 drew a meniscus 3 to 4 rows of yellow, read as lagging as a bottle rose).
#   make carry-gpu [CARRIED=data/plays/carried.json] [CARRY=0]
CARRY_GPU_RUN = build/carry/$(basename $(notdir $(CARRIED)))_gpu.json
carry-gpu carry-gpu-record: native
	@mkdir -p build/carry
	@rm -f $(CARRY_GPU_RUN)
	$(FULL_LIMITS) LAB_GOVERNOR=0 LAB_TEAR=$(CARRY_STEP) LAB_TEAR_JSON=$(CURDIR)/$(CARRY_GPU_RUN) $(if $(filter 0,$(CARRY)),LAB_NO_CARRY=1,) $(SNAP) sh -c 'perl -e "alarm 60; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/$(CARRIED) && \
		LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 900; exec @ARGV" $(GODOT) --disable-vsync --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/$(CARRIED)'
	@python3 -I tools/carry_record.py $(if $(filter carry-gpu-record,$@),write,check) $(CARRY_GPU_RUN)
pass-ab:
	@test -n "$(BASE)" || { echo "make pass-ab BASE=<commit>"; exit 2; }
	@python3 -I tools/pass_ab.py $(BASE) $(if $(ONLY),--only $(ONLY),) $(if $(filter 1,$(PICTURE)),--picture,) $(if $(filter 1,$(WHOLE)),--whole,) $(if $(WITHIN),--within $(WITHIN),)
# (Stage 247) where the pass's time goes on the CPU, by the source's functions: a tree of its own (native/build-prof)
# whose single-precision build keeps the source's functions as functions, the study played through it on one thread
# under the system's sampler, each sample given to the function of the source it is in (tools/pass_profile.py)
#   make pass-cpu-profile [ONLY=viewer] [TOP=25]
BUILD_PROF := native/build-prof
pass-cpu-profile: chem-tool
	@$(CMAKE) -S native -B $(BUILD_PROF) $(call gen,$(BUILD_PROF)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=OFF -DCHEM_PASS_PROFILE=ON > /dev/null
	$(SLOT) --slots $(JOBS) --kind build --name pass-cpu-profile --build $(BUILD_PROF) --targets chem_tool -- \
		$(CMAKE) --build $(BUILD_PROF) -j $(JOBS) --target chem_tool
	@$(SLOT) --slots 2 --kind test --name "pass cpu profile" -- python3 -I tools/pass_profile.py --tool $(BUILD_PROF)/chem_tool --plain $(BUILD_CORE)/chem_tool \
		$(if $(ONLY),--only $(ONLY),) $(if $(TOP),--top $(TOP),)
# (Stage 252) what of the per-pixel source the study's plays run, line by line (the coverage tree's chem_tool,
# tools/pass_coverage.py): the functions reached from the frames' entries that no play runs are what make pass-ab is
# blind to; TRY=data/plays/a.json,data/plays/b.json says what each further play would add
#   make pass-coverage [TRY=data/plays/tubing.json] [TOP=30]
pass-coverage:
	@$(CMAKE) -S native -B $(BUILD_COV) $(call gen,$(BUILD_COV)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=ON -DCHEM_COVERAGE=ON > /dev/null
	$(SLOT) --slots $(JOBS) --kind build --name pass-coverage --build $(BUILD_COV) --targets chem_tool -- \
		$(CMAKE) --build $(BUILD_COV) -j $(JOBS) --target chem_tool
	@python3 -I tools/pass_coverage.py --tool $(BUILD_COV)/chem_tool $(if $(TRY),--try $(TRY),) $(if $(TOP),--top $(TOP),)

# (Stage 259) every pass of the optical shader compiled off the GPU (glslang), as the Godot host assembles it: each
# pass's SPIR-V, its functions and instructions, its main with every call written out where it is made once constants
# are carried through (spirv-opt: what the device's compiler is left with; a pass's cold compile follows it), and
# under one pass's main the functions that come to most (tools/pass_compile.py; ctest shader_compiles holds the
# counts to tools/pass_budget.json)
#   make shader-profile [PASS=BEAMS_GROUPS] [WITH=1] [TOP=30] [STUB=f,g] [DEFINE=NAME[=V]]
shader-profile:
	@python3 -I tools/pass_compile.py --print --table $(or $(PASS),BEAMS_GROUPS) $(if $(filter 1,$(WITH)),--with,) $(if $(TOP),--top $(TOP),) $(if $(STUB),--stub $(STUB),) $(if $(DEFINE),--define $(DEFINE),)
# (Stage 259) what the device takes to compile each pass cold: the game opened once in a window with a source the
# device's cache has not, time-limited, alone on the GPU (some five minutes a run); BASE=<commit>: that commit's
# per-pixel source too; STUB=f,g: the tree's without those functions too (tools/compile_cost.py)
#   make compile-cost [BASE=main] [STUB=ray_met]
compile-cost: native
	@python3 -I tools/compile_cost.py --godot $(GODOT) --project $(CURDIR)/$(GODOT_PROJECT) $(if $(BASE),--base $(BASE),) $(if $(STUB),--stub $(STUB),)
# (Stage 272) each pass's milliseconds on the GPU by a play's mark: the play in a window, time-limited, alone on the
# GPU, the governor off, the host's list ended after each kind of pass and the device waited for; BASE=<commit>: that
# commit's per-pixel source too, turn about (TURNS, 3); STUB=f,g: the tree's without those functions too; WHOLE=1: the
# list waited for once a frame (the passes together); PLAIN=1: nothing waited for, the frame's own milliseconds alone;
# GOVERNED=1: that with the governor on, the frame a player has; RAYS=n: the rays' budget (tools/pass_times.py)
#   make pass-times [PLAY=data/plays/tubes.json] [BASE=main] [STUB=relay_step] [TURNS=3] [WHOLE=1|PLAIN=1|GOVERNED=1] [RAYS=30000] [FPS=33] [SECONDS=30]
# (Stage 429) SECONDS=S: the play shortened, no step over S seconds of the screen (a census's A/B: 30 of a person's 120)
# (Stage 465) WITH='LAB_NODES=1 LAB_LEGS=1,LAB_NODES=2': the tree's with a study's knobs set too, a version each (a
# limit on a ray: docs/TDD_465_ZOOM_MEASURED.md); SHOTS=dir: each version's pictures at the play's shots; OUT=name: the
# table's file named so (build/profile/pass_times_<name>.json), a study's many runs each their own
# (Stage 311) every experiment's frames as a person plays it, against 8.3 ms: each opened from the menu (fitted, strict),
# its tutorial played by verify's pupil at a person's pace for CENSUS_S (120) of the screen, governed, in a window, an
# experiment a run through the GPU's queue (tools/census.py; ONLY=a,b; READ=1: the tables from the kept logs)
#   make census [ONLY=capillary,lechatelier] [CENSUS_S=120] [READ=1]
# (Stage 537) CLOSE=1: each experiment's busiest vessel seen 2.4 and 6 times closer after a person's first minute
.PHONY: census
# (Stage 1079) the game asleep against awake: CPU, frames, and a key's waking (a window, silent, alone on the GPU)
.PHONY: sleep-cost
sleep-cost: native
	@python3 -I tools/sleep_cost.py --godot $(GODOT)
# (Stage 1193, GAME_SPEC §13.23) the game minimised, hidden (Cmd+H) and put behind another app in a window on macOS, what
# its host made of each held (tools/minimise_probe.py: two time-limited silent runs, a minute; System Events moves it).
# A ONE-OFF, never a gate's or the train's: its windows come to the front (the user, 2026-12-24); test_sleep.cpp holds it
.PHONY: minimise-probe
minimise-probe: native
	@python3 -I tools/slots.py run --slots 2 --kind gpu --name minimise-probe -- python3 -I tools/minimise_probe.py $(GODOT)
census: native
	@python3 -I tools/census.py --godot $(GODOT) $(if $(ONLY),--only $(ONLY),) $(if $(CENSUS_S),--seconds $(CENSUS_S),) $(if $(filter 1,$(READ)),--read,) $(if $(filter 1,$(CLOSE)),--close,) $(if $(filter 1,$(PACED)),--paced,)
pass-times: native
	@python3 -I tools/pass_times.py --godot $(GODOT) --project $(CURDIR)/$(GODOT_PROJECT) --play $(CURDIR)/$(PLAY) $(if $(BASE),--base $(BASE),) $(if $(STUB),--stub $(STUB),) \
		$(if $(TURNS),--turns $(TURNS),) $(if $(filter 1,$(WHOLE)),--whole,) $(if $(filter 1,$(PLAIN)),--plain,) $(if $(filter 1,$(GOVERNED)),--governed,) $(if $(RAYS),--rays $(RAYS),) $(if $(FPS),--fps $(FPS),) $(if $(SECONDS),--seconds $(SECONDS),) \
		$(foreach w,$(WITH),--with $(w)) $(if $(SHOTS),--shots $(SHOTS),) $(if $(OUT),--out $(OUT),)



# The inner loop: core, then the ctest entries of an area, or one doctest filter.
#   make check                      # every entry
#   make check AREA=core|lab        # chem_tests | lab_tests and the C API
#   make check TC="conservation*"   # chem_tests -tc=<filter> (--no-skip with SKIP=0)
#   make check LTC="journal*"       # (Stage 190) lab_tests -tc=<filter>; LSF="test_ui.cpp[,test_b.cpp]": its -sf=*<file>, each
# (Stage 190) a filter builds its binary alone (chem-tests, lab-tests), not the whole tree
AREA ?= all
TC ?=
LTC ?=
LSF ?=
check_re_all := .
check_re_core := ^chem_
check_re_lab := ^lab|^capi
# (Stage 210) each through this machine's slots: refused, with its remote run said, when its past runs say it would
# pass LOCAL_MOST_S here (make remote-check, the same arguments). (Stage 723) A filter's run of over a minute whose slots
# are full here: that remote run at once (LOCAL=here: it waits here)
check_hint = make remote-check $(if $(filter-out all,$(AREA)),AREA=$(AREA),)$(if $(TC), TC='$(TC)',)$(if $(LTC), LTC='$(LTC)',)$(if $(LSF), LSF='$(LSF)',)
check: $(if $(TC),chem-tests,$(if $(LTC)$(LSF),lab-tests,core))
ifneq ($(TC),)
	@[ -z "$(LTC)$(LSF)" ] || { echo "!! TC= filters chem_tests, LTC= and LSF= lab_tests: run them as two checks (Stage 1453)" >&2; exit 2; }
	@$(SLOT) --slots 2 --kind test --name "chem_tests -tc=$(TC)" --hint "$(check_hint)" --away "$(check_hint)" -- \
		tools/doctest_run.sh $(BUILD_CORE)/chem_tests -tc="$(TC)" $(if $(filter 0,$(SKIP)),--no-skip,)
else ifneq ($(LTC)$(LSF),)
	$(if $(LSF),@python3 -I tools/remote.py lsf "$(LSF)",)
	@$(SLOT) --slots 2 --kind test --name "lab_tests -tc=$(LTC) -sf=$(LSF)" --hint "$(check_hint)" --away "$(check_hint)" -- \
		tools/doctest_run.sh $(BUILD_CORE)/lab_tests $(if $(LTC),-tc="$(LTC)",) $(if $(LSF),-sf="*$(subst $(comma),$(comma)*,$(LSF))",) $(if $(filter 0,$(SKIP)),--no-skip,)
else
	@$(SLOT) --slots $(CTEST_JOBS) --kind test --name "check $(AREA)" --hint "$(check_hint)" -- \
		$(CTEST) --test-dir $(BUILD_CORE) -j $(CTEST_JOBS) $(ctest_load) --output-on-failure --no-tests=error -R '$(check_re_$(AREA))'
endif

# (Stage 210) the same on GitHub's runners instead of this machine (tools/remote.py; docs/WORKFLOW.md "Remote runs"):
# the worktree as it stands, every entry run (no result cache), the outcome and its files fetched to
# ~/Library/Caches/chem-game-v2/wip/remote/<run>/. On Linux alone (Stage 263: the Mac's digests left to this machine),
# ASAN=1 the sanitizers' tree, RE= a regex of entries, SPARSE=n, SHARDS=n, WAIT=0 to return once pushed.
#   make remote-check AREA=lab                 # every lab entry, long ones too
#   make remote-check LTC="journal*" ASAN=1    # one doctest filter under the sanitizers
#   make remote CMD='native/build-core/chem_tool verify {item}' ITEMS=@experiments   # a command per item, in shards
#   make remote-wait [RUN=ref|sha]             # a run's outcome (the newest of this worktree's)
remote_os = $(if $(OS),--os $(OS),) $(if $(SHARDS),--shards $(SHARDS),) $(if $(filter 0,$(WAIT)),--no-wait,)
# (Stage 417) with no filter, the branch's own commit gate waited for; THOROUGH=1: every entry at every sample, no cache
# (Stage 1481) the filters as written: make read RE='^a$|^b$' as '^a^b' ($| and $) are its variables), and the run judged
# something else; each by its raw value (text, Stage 1383)
remote-check:
	@REMOTE_THOROUGH=$(THOROUGH) python3 -I tools/remote.py check $(remote_os) $(if $(filter 1,$(ASAN)),--asan,) $(if $(filter-out all,$(AREA)),--area $(AREA),) \
		$(if $(RE),--regex $(call text,RE),) $(if $(TC),--tc $(call text,TC),) $(if $(LTC),--ltc $(call text,LTC),) $(if $(LSF),--lsf $(call text,LSF),) \
		$(if $(SPARSE),--sparse $(SPARSE),)
# (Stage 1599) a stage that changes native/core, before its ask: every puzzle's and experiment's test on the runners, the long
# ones too (a branch's gate leaves those over 10 s out); make ask names the run. On the commit asked, nothing uncommitted
.PHONY: kernel-check
kernel-check:
	@test -z "$$(git status --porcelain)" || { echo "kernel-check: commit first: the run counts for a commit"; exit 1; }
	@python3 -I tools/remote.py check $(remote_os) --regex "$$(python3 -I tools/kernel_run.py re)"
# (Stage 601) CMD as written, one word for the runner's shell: $OUT and a redirect are the runner's, not make's or this shell's
remote:
	@python3 -I tools/remote.py cmd $(remote_os) $(if $(BUILD),--build $(BUILD),) $(if $(ITEMS),--items '$(ITEMS)',) $(if $(AGAIN),--again $(call text,AGAIN),) -- '$(subst ','"'"',$(value CMD))'
# (Stage 481) the flame fields' rungs this machine's cache lacks (a change to the solver or its data), solved on GitHub's
# runners, a column a shard, and kept here, so the build solves nothing (WAIT=0: started; tools/flame_fields.py fetch RUN)
flame-fields: core-config
	$(SLOT) --slots 2 --kind build --name flamegen --build $(BUILD_CORE) --targets chem_flamegen -- \
		$(CMAKE) --build $(BUILD_CORE) -j 2 --target chem_flamegen
	@python3 -I tools/flame_fields.py $(if $(filter 0,$(WAIT)),--no-wait,)
# (Stage 505) this tree's rungs, those this machine's cache holds, into the store GitHub's builds take them from (asked by
# make remote-check, make remote and make land themselves where the solver or its data changed)
flame-share: core-config
	$(SLOT) --slots 2 --kind build --name flamegen --build $(BUILD_CORE) --targets chem_flamegen -- \
		$(CMAKE) --build $(BUILD_CORE) -j 2 --target chem_flamegen
	@python3 -I tools/flame_fields.py share
# (Stage 716) a drop's plumes' runs the same way (tools/flame_fields.py --kind plume): solved on the runners, a run a
# shard, kept here and shared
plume-fields: core-config
	$(SLOT) --slots 2 --kind build --name plumegen --build $(BUILD_CORE) --targets chem_plumegen -- \
		$(CMAKE) --build $(BUILD_CORE) -j 2 --target chem_plumegen
	@python3 -I tools/flame_fields.py --kind plume $(if $(filter 0,$(WAIT)),--no-wait,)
plume-share: core-config
	$(SLOT) --slots 2 --kind build --name plumegen --build $(BUILD_CORE) --targets chem_plumegen -- \
		$(CMAKE) --build $(BUILD_CORE) -j 2 --target chem_plumegen
	@python3 -I tools/flame_fields.py --kind plume share
remote-wait:
	@python3 -I tools/remote.py wait $(RUN)
# (Stage 210) every local run's wait and length by kind (HOURS, 24): those over LOCAL_MOST_S, the 90th percentile
local-waits:
	@python3 -I tools/slots.py report $(HOURS)

# Between commits: core, then every ctest entry a change can affect (the result
# cache, tools/gate_cache.py). (Stage 118) It and `make check`'s ctest run at once, niced below what the user waits
# on: only the full gates queue (tools/gate_queue.sh).
# (Stage 118) at the commit gate's sampling of the truth's comparisons (LAB_SPARSE, gates.sh's GATE_SPARSE): the
# cache keys every LAB_ variable, so a pass here is a pass for `make gate` and the other way round
GATE_SPARSE ?= 3
# (Stage 210) what fits LOCAL_MOST_S here (gate_cache --local), the rest named for GitHub's runners (LOCAL_REST=remote:
# sent there at once); LOCAL=only, everything here. The map of what each entry reaches, fetched first (impact.yml's)
LOCAL_MOST_S ?= 300
quick: core
	@python3 -I tools/impact.py fetch
	LAB_SPARSE=$(GATE_SPARSE) $(SLOT) --slots $(CTEST_JOBS) --kind quick --name quick -- python3 -I tools/gate_cache.py \
		ctest $(BUILD_CORE) --jobs $(CTEST_JOBS) $(if $(filter only,$(LOCAL)),,--local $(LOCAL_MOST_S))
gate-clear-cache:
	python3 -I tools/gate_cache.py clear

# The extension (RelWithDebInfo) loaded by Godot. The headless --import makes a
# headless Godot discover it (.godot/extension_list.cfg); it runs when that file
# is missing or older than chem.gdextension. PICTURES=0 leaves the supplies' pictures
# as they are (the gates: the Godot suite reads none, and the native tests hold the
# capture; Stage 84).
PICTURES ?= 1
native:
	$(CMAKE) -S native -B $(BUILD_EXT) $(call gen,$(BUILD_EXT)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=ON -DCHEM_BUILD_TESTS=OFF -DCHEM_EXTENSION_OUTPUT_DIR=$(CURDIR)/$(GODOT_PROJECT)/bin
	@touch $(BUILD_EXT)/.asked
	LOCAL=gpu $(SLOT) --slots $(JOBS_EXT) --kind build --name native --build $(BUILD_EXT) -- $(CMAKE) --build $(BUILD_EXT) -j $(JOBS_EXT)
	@python3 -I tools/gpu_snapshot.py built $(GODOT_PROJECT) $(BUILD_EXT)/.asked
	@$(MAKE) -s godot-data
	@if [ "$(PICTURES)" != 0 ]; then $(MAKE) -s pictures; fi
	@if [ ! -s $(GODOT_PROJECT)/.godot/extension_list.cfg ] || [ $(GODOT_PROJECT)/chem.gdextension -nt $(GODOT_PROJECT)/.godot/extension_list.cfg ]; then \
		$(GODOT) --headless --import --path $(GODOT_PROJECT); else echo "import: extension_list.cfg current"; fi

# The supplies' pictures (Stage 61), built ahead: every bench of data/ opened, each supply it gives captured once
# (of it alone in its box, by the renderer's own source on the CPU). (Stage 86) A picture's key holds the renderer's.
# (Stage 93) Kept in a store every worktree shares, by key (~/Library/Caches/chem-game-v2/pictures; PICTURES_STORE
# over it): a tree captures only what no tree has, each missing picture alone, side by side, and its file (gitignored,
# what the Godot host reads) is assembled from the store (tools/pictures.py). Only chem_tool is built for it.
# (Stage 373) Asked first on two slots with --stored (most runs find every picture stored and take a second or two);
# the six slots of a whole run only when a picture is missing.
PICTURES_FILE ?= $(GODOT_PROJECT)/pictures/supplies.json
PICTURE_BENCHES := $(wildcard data/benches/*.json)
pictures:
	$(CMAKE) -S native -B $(BUILD_CORE) $(call gen,$(BUILD_CORE)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=ON
	LOCAL=gpu $(SLOT) --slots $(JOBS) --kind build --name chem_tool --build $(BUILD_CORE) --targets chem_tool -- \
		$(CMAKE) --build $(BUILD_CORE) -j $(JOBS) --target chem_tool
	LOCAL=gpu $(SLOT) --slots 2 --kind pictures --name pictures-stored -- \
		python3 -I tools/pictures.py --stored --tool $(BUILD_CORE)/chem_tool --out $(PICTURES_FILE) --jobs 2 $(PICTURE_BENCHES) || \
	LOCAL=gpu $(SLOT) --slots $(JOBS) --kind pictures --name pictures -- \
		python3 -I tools/pictures.py --tool $(BUILD_CORE)/chem_tool --out $(PICTURES_FILE) --jobs $(JOBS) $(PICTURE_BENCHES)

# The Godot project reads only res://: the data is copied in (gitignored), and the
# per-pixel source.
godot-data:
	mkdir -p $(GODOT_PROJECT)/data
	rsync -a --delete data/ $(GODOT_PROJECT)/data/
	@# (Stage 212) the optics' tables are the build's (datagen), not Godot's: unimported (Godot took each CSV for a
	@# translation, and its parallel import of them corrupted the heap on Linux now and then)
	touch $(GODOT_PROJECT)/data/optics/.gdignore
	@# (Stage 273) the colour names' source tables likewise (the game reads data/colour_names.json, embedded)
	touch $(GODOT_PROJECT)/data/colour/.gdignore
	mkdir -p $(GODOT_PROJECT)/shaders
	cp native/game/shader/optics_pixel.glsl $(GODOT_PROJECT)/shaders/optics_pixel.glslinc

# Debug extension (CHEM_ASSERT aborts). Writes the same library name, so it
# replaces the RelWithDebInfo one until the next `make native`.
native-debug:
	$(CMAKE) -S native -B native/build-debug $(call gen,native/build-debug) -DCMAKE_BUILD_TYPE=Debug \
		-DCHEM_BUILD_EXTENSION=ON -DCHEM_BUILD_TESTS=OFF -DCHEM_EXTENSION_OUTPUT_DIR=$(CURDIR)/$(GODOT_PROJECT)/bin
	$(CMAKE) --build native/build-debug -j $(JOBS_EXT)
	@$(MAKE) -s godot-data
	$(GODOT) --headless --import --path $(GODOT_PROJECT)

# The tests under ASan+UBSan (no godot-cpp), Debug (assertions abort) at -O2: the
# instrumentation is the same, and the run 102 s against 237 s at -O1 (Stage 22).
# The conservation sweep runs ASAN_SWEEP_WORLDS random worlds here (the
# sanitizers want the code paths; the release ctest runs them all).
ASAN_SWEEP_WORLDS ?= 300
# and every third sample of the optics tests' heaviest comparisons against the truth (tests/support/sparse.hpp)
ASAN_SPARSE ?= 3
# and no lab checks an invariant (LAB_CHECK=0, Stage 68): the release ctest checks every one on the same steps (a lab's
# state is the same checked or not, D1); the sanitizers want the code's paths. chem_tests keeps every check, its
# self-tests and sweeps among them, so check_all itself still runs under the sanitizers.
ASAN_LAB_CHECK ?= 0
ASAN_ENV = CHEM_SWEEP_WORLDS=$(ASAN_SWEEP_WORLDS) LAB_SPARSE=$(ASAN_SPARSE) LAB_CHECK=$(ASAN_LAB_CHECK)
asan-build:
	$(CMAKE) -S native -B $(BUILD_ASAN) $(call gen,$(BUILD_ASAN)) -DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_CXX_FLAGS_DEBUG="-g -O2" -DCMAKE_C_FLAGS_DEBUG="-g -O2" \
		-DCHEM_SANITIZE=address,undefined -DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=ON
	$(SLOT) --slots $(JOBS) --kind build --name asan-build --build $(BUILD_ASAN) --hint "make remote-check ASAN=1 ..." -- \
		$(CMAKE) --build $(BUILD_ASAN) -j $(JOBS)
native-asan: asan-build
	$(ASAN_ENV) $(SLOT) --slots $(CTEST_JOBS) --kind test --name native-asan --hint "make remote-check ASAN=1" -- \
		$(CTEST) --test-dir $(BUILD_ASAN) -j $(CTEST_JOBS) $(ctest_load) --output-on-failure
# the gates' (gates.sh): the same through the result cache, at the gate's level (GATE_LEVEL); and (Stage 68) no entry
# that took more than ASAN_MOST_S seconds in the release tree, nor more than ASAN_OWN_MOST_S under the sanitizers
# (ctest's own measured costs; the sanitizers want the code's paths, which the short entries take, and the long ones
# play longer): make gates-full sets them to 0, every entry
ASAN_MOST_S ?= 30
ASAN_OWN_MOST_S ?= 20
# (by the trees' kinds: this worktree's measured costs and every other worktree's, Stage 70)
asan_limits = $(if $(filter-out 0,$(ASAN_MOST_S)),--limit build-core:$(ASAN_MOST_S),) \
	$(if $(filter-out 0,$(ASAN_OWN_MOST_S)),--limit build-asan:$(ASAN_OWN_MOST_S),)
# (Stage 191) the run alone, no build first: a CI shard runs a kit built elsewhere (GATE_ARGS: --plan-out, --plan and
# --index, --results-out; tools/gate_cache.py); the sanitizers' environment said once, here
asan-gate: asan-build
	@$(MAKE) --no-print-directory asan-run
asan-run:
	$(ASAN_ENV) python3 -I tools/gate_cache.py ctest $(BUILD_ASAN) --jobs $(CTEST_JOBS) $(asan_limits) $(if $(filter 1,$(GATE_ASAN_COVER)),--cover,) $(GATE_ARGS)
# (Stage 191) the release tree's run alone, as the commit gate runs it (gates.sh): LAB_SPARSE at the gate's sampling
core-run:
	LAB_SPARSE=$(GATE_SPARSE) python3 -I tools/gate_cache.py ctest $(BUILD_CORE) --jobs $(CTEST_JOBS) $(if $(filter 1,$(GATE_CORE_COVER)),--cover,) $(GATE_ARGS)

# the release ctest (build-core; `make core` first)
ctest:
	$(CTEST) --test-dir $(BUILD_CORE) -j $(CTEST_JOBS) $(ctest_load) --output-on-failure

gate_hint = commit and push, then make remote-check: CI's commit gate (stage.yml, asked: Stage 477) gates the commit (make gate again when the machine is free)
# Every gate before a merge or a stage close (gates.sh LEVEL=merge), with a timed
# summary; `make gate` is the commit gate (LEVEL=commit).
gates:
	LEVEL=merge $(SLOT) --slots $(JOBS) --kind gate --name gates -- ./gates.sh
# (Stage 283) documents alone since the gate last passed: nothing to gate, no slots taken (tools/docs_only.py); a gate
# refused for slots says how CI's commit gate takes it. (Stage 723) Slots full here: CI's commit gate on the worktree as
# it stands, waited for (tools/remote.py gate; LOCAL=here: it waits here)
gate:
	@python3 -I tools/docs_only.py || LEVEL=commit $(SLOT) --slots $(JOBS) --kind gate --name gate --hint "$(gate_hint)" \
		--away "python3 -I tools/remote.py gate" -- ./gates.sh
# (Stage 68) every sample of the truth's comparisons and every entry under the sanitizers: before a release, and when
# a change touches what only the long plays reach (docs/WORKFLOW.md)
gates-full:
	LEVEL=full $(SLOT) --slots $(JOBS) --kind test --name gates-full --hint "make remote-check; make remote-check ASAN=1" -- ./gates.sh

# (Stage 118) the coverage tree and the map of what each entry reaches (tools/impact.py): the result cache keys an
# entry by the files it reached; main's verification maps again after its full run
BUILD_COV := native/build-cov
cov-build:
	$(CMAKE) -S native -B $(BUILD_COV) $(call gen,$(BUILD_COV)) -DCMAKE_BUILD_TYPE=RelWithDebInfo $(DEBUG_SET) \
		-DCHEM_BUILD_EXTENSION=OFF -DCHEM_BUILD_TESTS=ON -DCHEM_COVERAGE=ON
	$(SLOT) --slots $(JOBS) --kind build --name cov-build --build $(BUILD_COV) -- $(CMAKE) --build $(BUILD_COV) -j $(JOBS)
# (Stage 189) the map in the utility class (tools/qos.sh): below every run a person waits on. (Stage 210) Made nightly
# on GitHub's runners (impact.yml) and fetched (tools/impact.py fetch, make quick): here only when asked
impact-map: cov-build
	$(SLOT) --slots $(CTEST_JOBS) --kind test --name impact-map --hint "gh workflow run impact.yml, then tools/impact.py fetch --force" -- \
		nice -n 15 tools/qos.sh utility python3 -I tools/impact.py map $(BUILD_COV) --jobs $(CTEST_JOBS) $(if $(IMPACT_RE),--regex $(call text,IMPACT_RE),) $(if $(filter 1,$(IMPACT_STALE)),--stale,)

# (Stage 118) landing a stage (tools/land.py, docs/WORKFLOW.md, "Landing"): what merging main would leave; main merged
# into a scratch copy and its fast tier run (in the background, while the user tests); at the sign-off, main
land-check:
	@python3 -I tools/land.py check
# (Stage 1479) the files a merge of any branch would leave in conflict, with main and with others merged before it; tried in
# no worktree and leaving no mark (never a bare git merge-tree: the drivers mark the git directory it runs in)
.PHONY: conflicts
conflicts:
	@python3 -I tools/land.py conflicts '$(B)' '$(ONTO)'
# (Stage 358) the shader's budgets written again on this tree's source (after a merge marked them: tools/merge_budget.sh);
# (Stage 1097) and data/CREDITS.md on its data; (Stage 1919) and docs/roadmap/PUZZLE_PLACES.md
.PHONY: budgets
budgets:
	@python3 -I tools/check_shader_budget.py --write && python3 -I tools/pass_compile.py --write && \
		python3 -I tools/credits.py --write && python3 -I tools/simplifications.py --write && \
		python3 -I tools/puzzle_places.py --write && tools/merge_budget.sh --clear
# (Stage 359) the experiments a merge marked (both sides made their records: tools/merge_records.py), their golden
# records (within their readings' resolutions), times and pace floors made again on this tree's build, the mark emptied
.PHONY: remake
remake:
	@python3 -I tools/land.py remake
# (Stage 277) the land queue, the train on its way, the last day's outcomes
land-status:
	@python3 -I tools/train.py queue
# (Stage 726) the remote's branches: those main holds that nothing uses (DELETE=1: deleted), those it does not (listed,
# never deleted: the user's); a land deletes its own (tools/branch_cleanup.py)
.PHONY: branches
branches:
	@python3 -I tools/branch_cleanup.py sweep $(if $(filter 1,$(DELETE)),--delete,)
# (Stage 628) the alarms that hold (main's known failures, branches out of the queue past their hours), their owners
alarms:
	@python3 -I tools/alarms.py $(if $(filter 1,$(CHECK)),check --force,list)
# (Stage 849) every open error (red, stuck or wasting), its owner, its age and what to do next (tools/errors.py);
# WAIT=1: until one asks for something (in the background; MOST= seconds)
.PHONY: errors
# (Stage 1450) what this branch changes in data/ against its merge base with main, and whether its sources.json entries
# say so (tools/check_source_changes.py; held in the commit gate's verdict job: BASE=rev to compare with another)
source-changes:
	@python3 -I tools/check_source_changes.py $(if $(BASE),--base $(BASE),)
.PHONY: source-changes
errors:
	@python3 -I tools/errors.py $(if $(filter 1,$(WAIT)),wait $(if $(MOST),--most $(MOST),),list)
# (Stage 1438) the screen's gestures a beginner has still to play (tools/gestures.py); PLAYED='a,b' RESULT=passed|failed
# NOTE='the finding (Stage N)' MAIN=sha: what was played; WHY='...' OWED='a,b': why they are owed still
.PHONY: gestures
gestures:
	@python3 -I tools/gestures.py $(if $(PLAYED),played '$(PLAYED)' $(RESULT) $(if $(MAIN),--main $(MAIN),) $(if $(NOTE),--note '$(NOTE)',),$(if $(OWED),why '$(OWED)' '$(WHY)',owed))
# (Stage 1706) what a player has still to play of what landed, and the weekly rounds (tools/plays.py); kept by: STAGE=n[,n] or
# PUZZLE='a,b' [HAND=1] or RUN=1, with PLAYER='haiku 2' RESULT=passed|failed|unseen [NOTE='what was found'] [MAIN=sha: what was played]
.PHONY: plays
plays:
	@python3 -I tools/plays.py $(if $(STAGE),stage $(call text,STAGE),$(if $(PUZZLE),puzzle $(call text,PUZZLE),$(if $(RUN),run))) $(if $(STAGE)$(PUZZLE)$(RUN),$(call text,PLAYER) $(call text,RESULT) $(if $(HAND),--hand) $(if $(MAIN),--main $(call text,MAIN)) $(if $(NOTE),--note $(call text,NOTE)))
# (Stage 448) what one session tells the others without a message (tools/peers.py): a stage number claimed (the next
# free, or N=; TOPIC=, WHO=), the numbers claimed, the lands (every make says those since its last)
.PHONY: claim claims news gpu-study
claim:
	@python3 -I tools/peers.py claim $(if $(TOPIC),--topic $(call text,TOPIC),) $(if $(N),--n $(N),) $(if $(WHO),--who $(call text,WHO),) $(if $(REPAIR),--repair $(call text,REPAIR),) $(if $(KIND),--kind $(call text,KIND),)
claims:
	@python3 -I tools/peers.py claims
news:
	@python3 -I tools/peers.py news $(if $(HOURS),--hours $(HOURS),)
# (Stage 448) a study of many GPU runs holding the GPU once: make gpu-study RUN='./study.sh' NAME='...' (MOST=7200 its
# limit, slots.py renew moves it; QUIET=90 its quiet start); the Makefile's GPU targets inside it pass straight through
# (Stage 641: GPU_MINUTES=m its expected length; past it, each of those runs gives the GPU first to whoever waits)
gpu-study:
	@test -n "$(RUN)" || (echo "make gpu-study RUN='COMMAND' [NAME=...] [GPU_MINUTES=m] [MOST=s] [QUIET=s]"; exit 2)
	python3 -I tools/slots.py gpu --class long --name "$(or $(NAME),study) ($(notdir $(CURDIR)))" $(if $(GPU_MINUTES),--minutes $(GPU_MINUTES)) --most $(or $(MOST),7200) --quiet $(or $(QUIET),90) -- sh -c $(call text,RUN)
# (Stage 361) the dev cycle's KPI: hours wasted per landed stage over the last HOURS (72), by part, recorded
# (make kpi-trend: its history); docs/TDD_361_DEV_KPI.md
.PHONY: kpi kpi-trend
kpi:
	@python3 -I tools/dev_kpi.py --hours $(or $(HOURS),72) --record
# (Stage 626) who on this machine asked GitHub how much (MINUTES=, 60): every question through one shared reader
ci-reads:
	@python3 -I tools/ci.py reads $(or $(MINUTES),60)
kpi-trend:
	@python3 -I tools/dev_kpi.py --trend
# (Stage 193) the slots are taken by land.py around its local tier alone: the wait for CI's full gate holds none
pre-land:
	JOBS=$(JOBS) python3 -I tools/land.py pre
land:
	@python3 -I tools/records_scope.py check
	JOBS=$(JOBS) LAND_PRIORITY=$(PRIORITY) LAND_LANE_OF=$(LANE) LAND_WITH=$(WITH) LAND_CARRIES=$(CARRIES) python3 -I tools/land.py land
# (Stage 371) a queued branch's priority, the user's say: the highest queued make the next train of their own
land-priority:
	@python3 -I tools/train.py priority $(B) $(P)
# (Stage 987) a queued branch out of the queue by its owner: make land-out B=stage-N WHY='...' [WHO=]; (Stage 1224) one
# the train put out (a conflict, a failure): withdrawn, its alarm ended
land-out:
	@test -n "$(B)" -a -n "$(WHY)" || { echo "land-out: B=stage-N WHY='...' (WHO= your session)"; exit 2; }
	@python3 -I tools/train.py out $(B) "$(or $(WHO),$(USER))" $(call text,WHY)
# (Stage 192) CI in shadow: each pre-land's local verdict beside CI's on the same merge, and main's (tools/ci.py)
ci-compare:
	@python3 -I tools/ci.py compare

# `schema` writes each format's JSON Schema into data/schema/ (Stage 143, GAME_SPEC §13.8) from lab/schema.hpp's
# tables: a changed format is reviewed as a golden is (lab_tests holds the files to the tables); (Stage 1675) chem_tool
# alone is built, not the tests' binaries with it
schema: chem-tool
	$(BUILD_CORE)/chem_tool schema --write data/schema

# ------------------------------------------------------------------ sessions
# The 3-stage demo (GAME_SPEC §17), headless, through the C API: every command,
# then what was measured and the conservation totals.
demo: core
	$(BUILD_CORE)/chem_tool run data/sessions/demo.json
demo-bench: core
	$(BUILD_CORE)/chem_tool bench data/sessions/demo.json
# The sessions' golden records (bench/sessions/*.jsonl: the state's digest after
# every command). `sessions-check` replays against them (in ctest: lab_tests.demo_record, pressure_session);
# `sessions` re-records them: a changed record is a behaviour change, to be shown
# and approved before it is committed.
# (Stage 604) a session not digest for digest fails (its exit was tail's: none ever failed); make sessions makes it again
sessions-check: core
	@for s in data/sessions/*.json; do n=$$(basename $$s .json); \
		$(BUILD_CORE)/chem_tool run $$s --quiet --check bench/sessions/$$n.jsonl > $(BUILD_CORE)/session_$$n.held.txt 2>&1; c=$$?; \
		tail -1 $(BUILD_CORE)/session_$$n.held.txt; \
		if [ $$c != 0 ]; then sed -n '/THE SESSION DIFFERS/,$$p' $(BUILD_CORE)/session_$$n.held.txt; \
			echo "!! $$n: not its record digest for digest ($$c): make sessions"; exit 1; fi; done
# (Stage 147, lab/record.hpp) A digest that moved with every reading within its instrument's resolution of the
# record's (bench/sessions/NAME.readings.jsonl) is re-recorded as it is, the readings that moved printed for the
# stage's TDD. A reading beyond its resolution is a change in behaviour: (Stage 597, the user) re-recorded and listed
# for the user (make approvals); APPROVED=0: refused, as before. One that cannot be compared still waits for APPROVED=1.
sessions: core
	@for s in data/sessions/*.json; do n=$$(basename $$s .json); \
		$(BUILD_CORE)/chem_tool bench $$s --check bench/sessions/$$n.jsonl > $(BUILD_CORE)/session_$$n.check.txt 2>&1; c=$$?; \
		if [ $$c != 0 ]; then sed -n '/THE SESSION DIFFERS/,$$p' $(BUILD_CORE)/session_$$n.check.txt; fi; \
		if [ $$c != 0 ] && [ $$c != 3 ] && [ "$(APPROVED)" != 1 ]; then \
			if [ "$(APPROVED)" != 0 ] && grep -q 'BEYOND their instrument' $(BUILD_CORE)/session_$$n.check.txt; then \
				sed -n '/BEYOND their instrument/,$$p' $(BUILD_CORE)/session_$$n.check.txt | python3 -I tools/approvals.py add "sessions ($$n) made again" || exit 1; \
			else echo "!! $$n: its readings cannot be compared with the record's (or APPROVED=0 and one moved beyond its resolution): make sessions APPROVED=1, only after the user approved the change in behaviour"; exit 1; fi; fi; \
		$(BUILD_CORE)/chem_tool run $$s --record bench/sessions/$$n.jsonl > $(BUILD_CORE)/session_$$n.txt || exit 1; \
		python3 -I tools/land.py results < $(BUILD_CORE)/session_$$n.txt > bench/sessions/$$n.results.txt || exit 1; \
		tail -1 $(BUILD_CORE)/session_$$n.txt; done
	@tools/merge_golden.sh --clear # (Stage 118: a merge's mark, its records made; each record's measured results
	# beside it, bench/sessions/NAME.results.txt, what a merge's re-record is held to, tools/land.py)
# (Stage 204, GAME_SPEC §13.7, A golden record) each experiment's strict run against its golden record
# (bench/verify/ID.jsonl, its readings beside it): a digest that moved with every reading within its resolution is the
# outcome as it was (it passes); a reading beyond it is a change in behaviour. In ctest: verify_golden.ID (long tier).
verify-check: core
	@$(SLOT) --slots 1 --kind test --name verify-check --hint "make remote CMD='make verify-check' OS=linux" -- \
		$(BUILD_CORE)/chem_tool verify --check bench/verify > $(BUILD_CORE)/verify_check.txt 2>&1; c=$$?; \
		grep -v '^ok ' $(BUILD_CORE)/verify_check.txt; [ $$c = 0 ] || [ $$c = 3 ]
# the records made again in one pass, each held to the one kept first: (Stage 597, the user) one moved beyond its
# readings' resolutions is made, its moved readings listed for the user (make approvals); APPROVED=1: not listed (the
# user approved it already), APPROVED=0: kept, as before Stage 597;
# an experiment with no record yet is recorded
# (Stage 458) the records made with the experiments side by side (tools/records_fan.py), RECORD_JOBS at a time: the same
# records as one run over the catalogue, in a fifth of the time
RECORD_JOBS ?= $(JOBS)
RECORDS_REMOTE ?= 1
# (Stage 1318) ONLY='a b' names the same as ID=a,b, as it does for pace-parts: it was ignored without a word, and every record made
empty :=
space := $(empty) $(empty)
RECORD_IDS = $(if $(strip $(ID)),$(ID),$(subst $(space),$(comma),$(strip $(ONLY))))
# (Stage 801; the user, 2026-12-22, inbox q371) on GitHub's runners by default, the records written back here (the lab is
# Linux's bit for bit, Stage 257); LOCAL=only: on this Mac, as before. Times and pace stay the Mac's
ifeq ($(if $(filter only,$(LOCAL)),,$(RECORDS_REMOTE)),1)
verify-record:
	@mkdir -p bench/verify; python3 -I tools/records_fan.py remote $(if $(RECORD_IDS),--ids $(RECORD_IDS)) $(if $(filter 1,$(APPROVED)),--approved,$(if $(filter 0,$(APPROVED)),,--later)) > $(BUILD_CORE)/verify_record.txt 2>&1; c=$$?; \
		grep -v '^ok \|(the same)$$' $(BUILD_CORE)/verify_record.txt; \
		if [ $$c != 0 ]; then echo "!! a run failed (or, with APPROVED=0, a reading moved beyond its resolution: kept); LOCAL=only: on this Mac"; exit 1; fi; \
		echo "verify-record: the digests made on the runners; a parted experiment's points are the Mac's: make records makes them here (LOCAL=only ID=...)"
else
verify-record: core
	@mkdir -p bench/verify; $(SLOT) --slots $(RECORD_JOBS) --kind test --name verify-record --hint "it writes records, the Mac's: LOCAL=only REASON='records' (Stage 263: no macOS runs on CI)" -- \
		python3 -I tools/records_fan.py record $(BUILD_CORE)/chem_tool --jobs $(RECORD_JOBS) $(if $(RECORD_IDS),--ids $(RECORD_IDS)) $(if $(filter 1,$(APPROVED)),--approved,$(if $(filter 0,$(APPROVED)),,--later)) > $(BUILD_CORE)/verify_record.txt; c=$$?; \
		grep -v '^ok \|(the same)$$' $(BUILD_CORE)/verify_record.txt; \
		if [ $$c != 0 ]; then echo "!! a run failed (or, with APPROVED=0, a reading moved beyond its resolution: kept)"; exit 1; fi
endif

# (Stage 229, GAME_SPEC §13.7) each experiment's time at a person's pace: its person run's (the screen's seconds, its
# cards' reading) kept in data/times.json, or held to it (the same minutes; within a tenth, 3). (Stage 1000) ID=a,b: those
# alone (make records: the stage's own, its tutorials', or every one where the screen's person run changed)
times-record: core
	@$(SLOT) --slots $(RECORD_JOBS) --kind test --name times-record --hint "it writes a record, the Mac's: LOCAL=only REASON='records' (Stage 263: no macOS runs on CI)" -- \
		python3 -I tools/records_fan.py times $(BUILD_CORE)/chem_tool --jobs $(RECORD_JOBS) $(if $(ID),--ids $(ID)) > $(BUILD_CORE)/times_record.txt; c=$$?; \
		grep -v '^ok \|(the same)$$' $(BUILD_CORE)/times_record.txt; [ $$c = 0 ]
# (Stage 519, GAME_SPEC §4.1 "Estimators") each estimator's hold-out on the data's own rows kept in bench/estimates/
# (ctest estimates_holdout holds it); a method gone worse than its record is refused until the user approved (APPROVED=1)
estimates-record: chem-tool
	@mkdir -p bench/estimates
	@$(BUILD_CORE)/chem_tool estimate --record bench/estimates/holdout.json $(if $(filter 1,$(APPROVED)),--approved) --data data
# (Stage 593, docs/roadmap/SMELL.md) the smell pipeline, tools/smell/: an interpreter of its own (uv, Python 3.12) in the
# cache every worktree shares, outside every gate. smell-env makes it from tools/smell/requirements.txt (COMPILE=1:
# resolves requirements.in into it again); smell-fetch downloads the ledger's sources (tools/smell/sources.json), each
# held to its hash (PIN=1: a new file's hash written); smell-check runs the pipeline's own tests. The environment is
# wheels alone (nothing compiled: a download, so it takes no slot); what computes takes its slots as any run does.
# A download is the standard library's, run by the machine's own python3 (it has the certificates)
SMELL_CACHE ?= $(HOME)/Library/Caches/chem-game-v2/smell
SMELL_PY := $(SMELL_CACHE)/venv/bin/python
SMELL := $(SMELL_PY) -I tools/smell/run.py
.PHONY: smell-row smell-table
.PHONY: smell-bake smell-review smell-knobs smell-middle smell-rest smell-store smell-env smell-fetch smell-check smell-e1 smell-remote smell-take smell-openpom smell-page smell-e0 smell-axes smell-cost smell-tables smell-rank smell-agree smell-dream smell-texts smell-learned smell-found smell-tell smell-relatives smell-told smell-procedural smell-speak smell-rendered smell-report smell-gallery smell-verdict smell-judge
smell-env:
	@mkdir -p $(SMELL_CACHE)
	$(if $(filter 1,$(COMPILE)),uv pip compile -q --python-version 3.12 tools/smell/requirements.in -o tools/smell/requirements.txt)
	@[ -x $(SMELL_PY) ] || uv venv -q --python 3.12 $(SMELL_CACHE)/venv
	uv pip install -q --only-binary :all: --python $(SMELL_PY) -r tools/smell/requirements.txt
smell-fetch:
	@python3 -I tools/smell/run.py fetch $(if $(filter 1,$(PIN)),--pin) $(SOURCES)
# E1 (SMELL.md §7): each model's hold-out by split, kept fold by fold in the cache (a run takes up where it stopped);
# MODELS=, SPLITS= some alone; RECORD=1 writes bench/smell/e1.json
smell-e1:
	@mkdir -p bench/smell
	$(SLOT) --slots 4 --kind test --name smell-e1 -- $(SMELL) e1 --jobs 4 $(if $(MODELS),--models $(MODELS)) $(if $(SPLITS),--splits $(SPLITS)) $(if $(filter 1,$(RECORD)),--record bench/smell/e1.json)
# (Stage 593) a command of the pipeline on GitHub's runners, what a run of over five minutes takes: WHAT='e1 --models
# forest --splits random'; then make smell-take DIR=<the run's fetched directory> brings its folds' predictions into
# this machine's cache, held to the same rows and folds
smell-remote:
	@python3 -I tools/remote.py cmd --build none -- bash tools/smell/remote.sh $(WHAT)
# (Stage 593) OpenPOM's published ensemble asked about every molecule of the rows, on a runner (DGL has no wheel for this
# Mac): its label probabilities and its 256-wide embedding come back as openpom.npz
smell-openpom:
	@python3 -I tools/remote.py cmd --build none -- bash tools/smell/openpom_remote.sh
# (Stage 598) the candidate looks on one page, their own GLSL in WebGL 2: build/smell/looks.html (open it in a browser)
smell-page:
	@$(SMELL) page --out build/smell/looks.html
# (Stage 598) E0, the go or no-go: does a picture's encoder carry any signal for a smell's words (ENCODERS= some alone;
# RECORD=1 writes bench/smell/e0.json); smell-axes: each look's parameters measured (LOOKS=V2,V3 some alone; ENCODER=clip_laion
# the second's; RECORD=1 writes bench/smell/axes.json). Offline: the encoders are read from the cache (make smell-fetch), nothing is fetched.
# (Stage 607) DEVICE=mps: on the GPU (held), what a larger encoder wants; RECORD=1 keeps the record's other encoders
smell-e0:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(if $(filter mps,$(DEVICE)),python3 -I tools/slots.py gpu --class long --name "smell-e0 ($(notdir $(CURDIR)))" --most 2400 --quiet 0 --,$(SLOT) --slots 4 --kind test --name smell-e0 --) $(SMELL) e0 --jobs 4 $(if $(DEVICE),--device $(DEVICE)) $(if $(ENCODERS),--encoders $(ENCODERS)) $(if $(filter 1,$(RECORD)),--record bench/smell/e0.json)
smell-axes:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(SLOT) --slots 4 --kind test --name smell-axes$(if $(LOOKS),-$(LOOKS)) -- $(SMELL) axes --jobs 4 $(if $(ENCODER),--encoder $(ENCODER)) $(if $(LOOKS),--looks $(LOOKS)) $(if $(filter 1,$(RECORD)),--record bench/smell/axes$(if $(ENCODER),_$(ENCODER)).json)
# each look's milliseconds a frame over a whole screen as a field, on this machine's GPU (held; RECORD=1 writes bench/smell/cost.json)
smell-cost:
	@mkdir -p bench/smell
	$(GPU) $(SMELL) cost $(if $(filter 1,$(RECORD)),--record bench/smell/cost.json)
# (Stage 602) each look's render table, on the GPU (held; some ten minutes for both encoders at N=2048; kept in the
# cache in chunks, so a run that stops goes on where it was). ENCODERS=, LOOKS=, N= some alone
smell-tables:
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-tables ($(notdir $(CURDIR)))" --most 2400 --quiet 0 -- $(SMELL) tables --device mps $(if $(ENCODERS),--encoders $(ENCODERS)) $(if $(LOOKS),--looks $(LOOKS)) $(if $(N),--n $(N))
# (Stage 602) the mappings by the looks, cross-validated (LOOKS=V2, MAPPINGS=M2,M5 some alone; each fold kept in the
# cache; RECORD=1 writes bench/smell/leaderboard.json; SPACE=S1|S2|S3: that smell space, on the molecules all three hold:
# bench/smell/spaces_<SPACE>.json; J=2: on two cores). Reads the tables and prompts of make smell-tables
smell-rank:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(SLOT) --slots $(or $(J),4) --kind test --name smell-rank$(if $(LOOKS),-$(LOOKS)) -- $(SMELL) rank --jobs $(or $(J),4) $(if $(ON),--on $(ON)) $(if $(BY),--by $(BY)) $(if $(LOOKS),--looks $(LOOKS)) $(if $(MAPPINGS),--mappings $(MAPPINGS)) $(if $(SPACE),--space $(SPACE) --common) $(if $(filter 1,$(RECORD)),--record bench/smell/$(if $(SPACE),spaces_$(SPACE),leaderboard).json)
# (Stage 607) ON=, BY=: the encoder the mappings are trained against and the one they are scored by (the ledger's
# names). smell-agree A= B=: each mapping trained against either, the two pictures of a held-out smell compared, the
# colour's and the shape's parameters apart (RECORD=1 writes bench/smell/agreement.json)
smell-agree:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(SLOT) --slots $(or $(J),4) --kind test --name smell-agree$(if $(LOOKS),-$(LOOKS)) -- $(SMELL) agree --a $(A) --b $(B) --jobs $(or $(J),4) $(if $(LOOKS),--looks $(LOOKS)) $(if $(MAPPINGS),--mappings $(MAPPINGS)) $(if $(filter 1,$(RECORD)),--record bench/smell/agreement.json)
# (Stage 619) what an encoder draws for a smell: pictures optimised by gradient against two encoders, on the GPU
# (held; kept in chunks), their sheets in build/smell/dream_<study>*.png, measured, and scored by a third encoder
# beside each look's best picture. STUDY=experience (real smells' families and qualities; the default), qualities,
# or things (the first study: source-led word lists); CUT=4: a mask of waves of at most so many cycles (0: every
# frequency); EDGE=0.01: what a picture width of a mask's edge costs (a budget on detail, no form given); REPEAT=1:
# what a mask that comes again is paid (a pattern, no motif given); PLAIN=1:
# without the term against depiction; COUNT=14, SECOND=0: a part (RECORD=1: bench/smell/dream.json)
smell-dream:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-dream ($(notdir $(CURDIR)))" --most $(or $(MOST),2400) --quiet 0 -- $(SMELL) dream --device mps $(if $(STUDY),--study $(STUDY)) $(if $(filter 1,$(PLAIN)),--plain) $(if $(MODES),--modes $(MODES)) $(if $(CUT),--cut $(CUT)) $(if $(COUNT),--count $(COUNT)) $(if $(SECOND),--second $(SECOND)) $(if $(EDGE),--edge $(EDGE)) $(if $(REPEAT),--repeat $(REPEAT)) $(if $(filter 1,$(RECORD)),--record bench/smell/dream.json)
# (Stage 619) every smell's prompt by each encoder's text side (ENCODERS=clip_laion,siglip2,clip_h14), kept in the
# cache: wanted once after what a prompt says changes (a smell's words of experience, without its things)
smell-texts:
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py run --slots 4 --kind test --name smell-texts -- $(SMELL) texts --jobs 4 $(if $(ENCODERS),--encoders $(ENCODERS))
# (Stage 619) a look that is learned: a mask between two colours drawn from a code (CODE=2; TWO=1: the background's
# colour too), trained with its mapping on four folds against ON (clip_laion) and scored on the fifth (FOLD=0) by BY;
# DEALT=1 the zero; on the GPU (held); its sheets in build/smell/ (RECORD=1 merges into bench/smell/learned.json)
# SPEND=600: the seconds a run may train (it stops there with what it has; the same command goes on from it), for a
# hold of the GPU no longer than MOST (seconds, 3600) while another session waits for it
# (Stage 639) TELL=1: the weight of a term that spreads looks as smells do (colourless pictures as far apart as their
# smells); SEVEN=1: the bands' direction and cover held, seven knobs mapped
smell-learned:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-learned ($(notdir $(CURDIR)))" --most $(or $(MOST),3600) --quiet 0 -- $(SMELL) learned --device mps $(if $(KIND),--kind $(KIND)) $(if $(SPACE),--space $(SPACE)) $(if $(filter 1,$(LINEAR)),--linear) $(if $(WARM),--warm $(WARM)) $(if $(TELL),--tell $(TELL)) $(if $(filter 1,$(SEVEN)),--seven) $(if $(SPEND),--spend $(SPEND)) $(if $(FOLD),--fold $(FOLD)) $(if $(CODE),--code $(CODE)) $(if $(filter 1,$(TWO)),--two) $(if $(STEPS),--steps $(STEPS)) $(if $(filter 1,$(DEALT)),--dealt) $(if $(GRID),--grid $(GRID)) $(if $(filter 1,$(PLAIN)),--plain) $(if $(ON),--on $(ON)) $(if $(BY),--by $(BY)) $(if $(filter 1,$(RECORD)),--record bench/smell/learned.json)
# (Stage 639) the lab's smells' looks found together through the encoders with no mapping, a table (NAME=lab; TELL=2
# the weight of the term that spreads looks as smells, 0 none; STEPS=240; WITHOUT=a,b: rows left out; ADD=a,b: those
# found against the kept table as it stands, no row of it moving; HOLD=direction: that knob held, the overlay draws one
# direction for the whole plane), on the GPU (held); then make smell-tell MODEL=table:lab
# (Stage 654) WIDE=1 NAME=wide: the wide table, a look for each distinct words of the lab's rows and of every compound
# the sources describe, a part at a time (PART=64) against the rows found before it, beginning from the lab's own
# kept table (FROM=lab_d8: none of its rows moves); kept after each part, so SPEND=780 (seconds: no part begun that
# would end after them) stops it within a hold and the same command goes on where it stopped
smell-found:
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-found ($(notdir $(CURDIR)))" --most $(or $(MOST),900) --quiet 0 -- $(SMELL) found --device mps $(if $(NAME),--name $(NAME)) $(if $(STEPS),--steps $(STEPS)) $(if $(TELL),--tell $(TELL)) $(if $(ON),--on $(ON)) $(if $(SEED),--seed $(SEED)) $(if $(ADD),--add '$(ADD)') $(if $(WITHOUT),--without '$(WITHOUT)') $(if $(HOLD),--hold $(HOLD)) $(if $(EDGE),--edge $(EDGE)) $(if $(START),--start $(START)) $(if $(RATE),--rate $(RATE)) $(if $(PIN),--pin '$(PIN)') $(if $(SIDE),--side $(SIDE)) $(if $(L1),--l1 $(L1)) $(if $(filter 1,$(WIDE)),--wide) $(if $(FROM),--source $(FROM)) $(if $(PART),--part $(PART)) $(if $(SPEND),--spend $(SPEND))
# (Stage 639) how relatives' smells differ, learned on four folds' rows and scored on the fifth's (FOLD=0): what a
# compound with no smell row is given (RECORD=1: bench/smell/relatives.json)
# (Stage 654) TABLE=wide: the rule on a kept table's rows' own numbers, every row in turn held out by fold and given
# its relatives' look, altered (BY=siglip2: the pictures scored by that encoder too, on the GPU; none: the eye's
# stand-in alone; RECORD=1: bench/smell/relatives_rows.json); the lab's rows as if they had none on a sheet
smell-relatives:
	@mkdir -p bench/smell
ifeq ($(TABLE),)
	HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-relatives -- $(SMELL) relatives $(if $(FOLD),--fold $(FOLD)) $(if $(SPACE),--space $(SPACE)) $(if $(filter 1,$(RECORD)),--record bench/smell/relatives.json)
else ifeq ($(BY),)
	HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-relatives -- $(SMELL) relatives --table $(TABLE) $(if $(STRENGTH),--strength $(STRENGTH)) $(if $(filter 1,$(RECORD)),--record bench/smell/relatives_rows.json)
else
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class short --name "smell-relatives ($(notdir $(CURDIR)))" --most $(or $(MOST),420) --quiet 0 -- $(SMELL) relatives --table $(TABLE) $(if $(STRENGTH),--strength $(STRENGTH)) --by $(BY) --device mps $(if $(filter 1,$(RECORD)),--record bench/smell/relatives_rows.json)
endif
# (Stage 639) whether smells are told apart by a kept mapping's looks (MODEL=its name, or several by commas): the lab's
# smells recognised among each other, pairs the same to the eye, as other eyes see them, mixtures, the pleasantness' tint; a fold's
# held-out smells for whether looking apart tracks smelling apart; on the GPU (a short hold); BY=none: only what needs
# no encoder, here; its sheet build/smell/<name>_lab.png (RECORD=1: bench/smell/tell.json). (Stage 658) SHARP=1: every
# picture with its edge a pixel wide, as the game draws it (the run <name>:sharp)
smell-tell:
	@test -n "$(MODEL)" || (echo "make smell-tell MODEL=<a kept mapping's name> [BY=siglip2|none] [RECORD=1]"; exit 2)
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(if $(filter none,$(BY)),$(SLOT) --slots 2 --kind test --name smell-tell --,python3 -I tools/slots.py gpu --class short --name "smell-tell ($(notdir $(CURDIR)))" --most $(or $(MOST),420) --quiet 0 --) $(SMELL) tell --model $(MODEL) $(if $(filter none,$(BY)),--by none,--device mps $(if $(BY),--by $(BY))) $(if $(FOLD),--fold $(FOLD)) $(if $(SPACE),--space $(SPACE)) $(if $(filter 1,$(SHARP)),--sharp) $(if $(filter 1,$(RECORD)),--record bench/smell/tell.json)
# (Stage 619) how much of each of the bands' parameters found for a smell's words alone (smell-learned WARM=) the
# smell's point tells, fold by fold, by SPACE (S1,S3); AGAIN=96: so many found a second time for the ceiling, on the GPU
# (a short hold); RECORD=1 merges into bench/smell/learned.json
smell-told:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 $(if $(AGAIN),python3 -I tools/slots.py gpu --class short --name "smell-told ($(notdir $(CURDIR)))" --most 420 --quiet 0 --,$(SLOT) --slots 4 --kind test --name smell-told --) $(SMELL) told $(if $(SPACE),--space $(SPACE)) $(if $(AGAIN),--again $(AGAIN) --device mps) $(if $(filter 1,$(RECORD)),--record bench/smell/learned.json)
# (Stage 619) a look of a few knobs (LOOK=bands) fitted to the gradient study's masks (EDGE=0.01 REPEAT= COUNT=14: which
# run's), target above fit in build/smell/; KNOBS=1: only the sheet of what each knob does; SCREEN=ammonia,vanillin,hexanal:
# one made-up screen of those smells' plumes three ways (every knob by the point, a field made for it, stamps) (RECORD=1:
# bench/smell/procedural.json)
smell-procedural:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py run --slots 4 --kind test --name smell-procedural -- $(SMELL) procedural --jobs 4 $(if $(LOOK),--look $(LOOK)) $(if $(STUDY),--study $(STUDY)) $(if $(EDGE),--edge $(EDGE)) $(if $(REPEAT),--repeat $(REPEAT)) $(if $(COUNT),--count $(COUNT)) $(if $(TABLE),--table $(TABLE)) $(if $(STEPS),--steps $(STEPS)) $(if $(filter 1,$(KNOBS)),--knobs) $(if $(SCREEN),--screen "$(SCREEN)") $(if $(filter 1,$(RECORD)),--record bench/smell/procedural.json)
# (Stage 619) the look's knobs found for each smell's words, not for a target, through the gradient study's encoders,
# on the GPU (held); its sheet build/smell/procedural_<look>_<study>_spoken.png
smell-speak:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-speak ($(notdir $(CURDIR)))" --most 1200 --quiet 0 -- $(SMELL) procedural --speak --device mps --jobs 4 $(if $(LOOK),--look $(LOOK)) $(if $(STUDY),--study $(STUDY)) $(if $(EDGE),--edge $(EDGE)) $(if $(REPEAT),--repeat $(REPEAT)) $(if $(COUNT),--count $(COUNT)) $(if $(TABLE),--table $(TABLE)) $(if $(STEPS),--steps $(STEPS)) $(if $(filter 1,$(KNOBS)),--knobs) $(if $(filter 1,$(RECORD)),--record bench/smell/procedural.json)
# (Stage 637) a compound's smell, the one procedure (tools/smell/README.md, "A compound's smell"): make smell-row
# ID=<a compound's name, or one of the game's species' ids> [SMILES='...' with its stereo marks] [CID=] [GROUP=]: what
# every source in the cache says of it, each statement with its reference, where else to look, and its row drafted in
# tools/smell/lab_smells.json (DRY=1: nothing written). The author settles the row; then make smell-table: refused
# while a row is not settled or one of the game's airborne species has none (RECORD=1: bench/smell/rows.json)
smell-row:
	@HF_HUB_OFFLINE=1 $(SMELL) row --id "$(ID)" $(if $(SMILES),--smiles '$(SMILES)') $(if $(CID),--cid $(CID)) $(if $(GROUP),--group $(GROUP)) $(if $(filter 1,$(DRY)),--dry)
smell-table:
	@mkdir -p bench/smell
	@HF_HUB_OFFLINE=1 $(SMELL) table $(if $(filter 1,$(RECORD)),--record bench/smell/rows.json)
# the funnel's second step: these combinations' held-out smells truly rendered and scored, on the GPU (held)
smell-rendered:
	@mkdir -p bench/smell
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class long --name "smell-rendered ($(notdir $(CURDIR)))" --most 2400 --quiet 0 -- $(SMELL) rank $(if $(ON),--on $(ON)) $(if $(BY),--by $(BY)) --rendered $(COMBOS) --device mps --record bench/smell/rendered.json
# the leaderboard as a page: build/smell/leaderboard.html
smell-report:
	@$(SMELL) report
# (Stage 603) the blind gallery: the finalists on the lab panel, their names hidden: build/smell/gallery.html; the
# choices saved there as a file are ranked by make smell-verdict FILE=<it>. CHECK=1: a headless Chrome walks the page
# (a minute at most), its choices read by the verdict
smell-gallery:
	@HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-gallery -- $(SMELL) gallery $(if $(filter 1,$(CHECK)),--selftest)
smell-verdict:
	@$(SMELL) verdict $(FILE)
# (Stage 658) the review page: every look drawn live by the bands' shader (the lab's rows, the wide table, mixtures,
# a compound with no row, the tint and its face, any zoom, three standard levels), a verdict and a note a row,
# nothing forced: build/smell/review.html. BACKDROP=<a picture of the game's screen> BOX=left,top,right,bottom: the
# bench the looks lie over (none: a wall and a bench). CHECK=1: a headless Chrome has the page check itself (a minute
# and a half at most). FILE=<the answers saved from it>: what they hold (RECORD=1: bench/smell/review.json)
# (Stage 659; the user, 2026-12-21: "an interactive panel where I can play with all knobs freely") every number of a
# look on a slider, drawn live by the shader, a kept table's rows to start from: build/smell/knobs.html.
# TABLES='name=label;name=label' (none: today's table); CHECK=1: a headless Chrome has it check itself
# (Stage 659) one table of several starts': each row from its most central start. OF=a,b,c: the kept tables;
# HOW=median: the plain middle (measured worse); AGAINST=<table>: how far it agrees with another
smell-middle:
	@test -n "$(OF)" -a -n "$(NAME)" || (echo "make smell-middle NAME=<kept as> OF=<start>,<start>,... [HOW=median] [AGAINST=<table>]"; exit 2)
	@HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-middle -- $(SMELL) middle --of "$(OF)" --name $(NAME) $(if $(HOW),--how $(HOW)) $(if $(AGAINST),--against $(AGAINST)) $(if $(OWN),--own $(OWN))
# (Stage 684) the table the game ships (data/smell/table.json, CC BY-NC 4.0), baked from the settled rows, the wide rows
# and a found table kept by words; ctest smell_rows holds the file to the rows and to the game's species
smell-bake:
	@test -n "$(NAME)" || (echo "make smell-bake NAME=<kept table by words> [OUT=file]"; exit 2)
	@HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-bake -- $(SMELL) bake --name $(NAME) $(if $(OUT),--out $(OUT))
	@python3 -I tools/smell_rows.py $(if $(OUT),--table $(OUT))
# (Stage 659) a kept table's numbers put at their nothing where the eye cannot tell and the recognition holds
# (KEEP=<name>: kept; MARGIN=: of the recognition, 0.01; SEEN=0.02,0.05,0.1: the share of pixels that may change, the first kept, the others reported;
# BY=: the encoder the recognition is held by: the finding's own, so the scoring encoder still takes no part in what it scores)
smell-rest:
	@test -n "$(NAME)" || (echo "make smell-rest NAME=<kept table> [KEEP=<kept as>] [MARGIN=0.01]"; exit 2)
	HF_HUB_OFFLINE=1 python3 -I tools/slots.py gpu --class short --name "smell-rest ($(notdir $(CURDIR)))" --most $(or $(MOST),420) --quiet 0 -- $(SMELL) rest --device mps --name $(NAME) $(if $(KEEP),--keep $(KEEP)) $(if $(KEEP_LAB),--keep-lab $(KEEP_LAB)) $(if $(MARGIN),--margin $(MARGIN)) $(if $(SEEN),--seen $(SEEN)) $(if $(filter 1,$(KIND)),--kind) $(if $(BY),--by $(BY)) $(if $(LOOSE),--loose '$(LOOSE)')
smell-knobs:
	@HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-knobs -- $(SMELL) review --knobs "$(TABLES)" $(if $(filter 1,$(CHECK)),--selftest)
smell-review:
	@mkdir -p bench/smell
ifeq ($(FILE),)
	@HF_HUB_OFFLINE=1 $(SLOT) --slots 2 --kind test --name smell-review -- $(SMELL) review $(if $(BACKDROP),--backdrop "$(BACKDROP)") $(if $(BOX),--box $(BOX)) $(if $(filter 1,$(CHECK)),--selftest)
else
	@$(SMELL) review --read "$(FILE)" $(if $(filter 1,$(RECORD)),--record bench/smell/review.json)
endif
# (Stage 658) the smell store (the cache: downloads, the interpreter, what the pipeline makes): its size by its parts.
# It is held to its most after every smell command (MOST_GB=, else SMELL_STORE_MOST_GB, else 12): past it, what is
# made and can be made again goes, oldest first; never a download or a kept model. DRY=1: only said
smell-store:
	@$(SMELL) store $(if $(MOST_GB),--most $(MOST_GB)) $(if $(filter 1,$(DRY)),--dry)
# (Stage 603) the independent judge (Claude, for evaluation only): STEP=estimate what it would cost, no network;
# STEP=sheet some trials' pictures in build/smell/judge; STEP=send YES=1 one paid batch (ONLY=n: the first n of each
# kind), only after the user heard the estimate; STEP=take its answers read (RECORD=1 writes bench/smell/judge.json).
# The key is the environment's (ant auth login, or ANTHROPIC_API_KEY), never a file's
smell-judge:
	@$(if $(filter send sheet,$(STEP)),$(GPU)) $(SMELL) judge $(or $(STEP),estimate) $(if $(ONLY),--only $(ONLY)) $(if $(filter 1,$(YES)),--yes) $(if $(filter 1,$(RECORD)),--record bench/smell/judge.json)
smell-take:
	@$(SMELL) take $(DIR)
smell-check:
	$(SLOT) --slots 2 --kind test --name smell-check -- $(SMELL_PY) -I -m pytest -q -p no:cacheprovider tools/smell/tests $(if $(K),-k '$(K)')
# (Stage 332, GAME_SPEC §13.7 Each reason's share) each experiment's report items measured with its reasons off in
# every combination, kept in data/shares.json (ID=a,b: those alone; an experiment kept with the same reasons keeps its
# players). Some hours of CPU for every experiment: on the runners, in shards (the files come back, merged here);
# LOCAL=only REASON='...' here. shares-check: measured again with the players kept and held to it.
shares-record: core
	@python3 -I tools/shares.py record $(if $(ID),--ids $(ID)) $(if $(filter only,$(LOCAL)),--local)
shares-check: core
	@python3 -I tools/shares.py check $(if $(ID),--ids $(ID)) $(if $(filter only,$(LOCAL)),--local)
# (Stage 416, docs/TDD_416_SHARES_AFTER_THE_LAND.md) the experiments whose golden record moved past their shares named
# in bench/verify/shares_pending.txt (ID=a,b: among those; ALL=1 every kept one, the default): measured again on main
# after the land (the conductor's follow-up, on the runners), ctest shares_drift holding them to D34 alone till then.
# shares-smoke: the pending ones measured once over on the runners (one player, a minute's budget; nothing kept): the
# measure played through on the branch's code
shares-pending: core
	@python3 -I tools/shares.py pending $(if $(ID),--ids $(ID))
shares-smoke: core
	@python3 -I tools/shares.py smoke $(if $(ID),--ids $(ID)) $(if $(filter only,$(LOCAL)),--local)
# (Stage 1591, docs/TDD_1591_REVIEW_GATE.md; the user, 2026-12-26) the review a cheaper model's stage needs before its ask: make
# review in its worktree, committed, in the background (some minutes; AGAIN=1: anew); make review-show [SHA=]; make review-check
# [B=stage-N] whether a sign-off would be refused for it. The inbox's own way past it: make inbox-decide ... REVIEW_OVERRIDE='why'
.PHONY: review review-show review-finals review-check review-audit review-card review-shadow review-landed
review:
	@python3 -I tools/review_gate.py run $(if $(filter 1,$(AGAIN)),--again) $(if $(WITHOUT_GATE),--without-gate "$(WITHOUT_GATE)") $(if $(WHY),--after-pass $(call text,WHY))
# (Stage 1767, docs/TDD_1767_A_PASS_ENDS_THE_ROUNDS.md) after two passes in a row a third read is refused but for WHY='...'; the open
# branches past 8 reviews or a day since their first
.PHONY: review-long
review-long:
	@python3 -I tools/review_gate.py long
# (Stage 1703) a refused place asked of the inbox once more, its mend made elsewhere in a later commit of the branch:
# PLACE=n[,n] MEND=file:line COMMIT=sha WHY='how it answers the refusal'
.PHONY: review-again
review-again:
	@python3 -I tools/review_gate.py again $(call text,PLACE) $(call text,MEND) $(call text,COMMIT) $(call text,WHY)
# (Stage 1697) the cases the branch adds or changes, run on the runners on main without it, before its review or its ask (some 15 min)
.PHONY: fail-first
fail-first:
	@python3 -I tools/fail_first.py $(if $(filter 1,$(SHOW)),show)
review-show:
	@python3 -I tools/review_gate.py show $(SHA) $(if $(filter 1,$(FINAL)),--final)
# (Stage 1734, docs/TDD_1734_FABLE_READS_THE_FINAL_VERSION.md) what Fable's read of each science stage's final version found (FINAL=1 above: one's)
review-finals:
	@python3 -I tools/review_gate.py finals
review-check:
	@python3 -I tools/review_gate.py check $(B)
# (Stage 1632, docs/TDD_1632_REVIEW_AUDIT.md) the reviews' audit by Fable, its request put in the inbox (in the background, some
# minutes; IF_DUE=1: once a day at most); make review-card: what the reviews cost and what they were worth, no model asked
review-audit:
	@python3 -I tools/review_audit.py run $(if $(filter 1,$(IF_DUE)),--if-due)
review-card:
	@python3 -I tools/review_audit.py card $(if $(HOURS),--hours $(HOURS))
# (Stage 1711, docs/TDD_1711_THE_TREND.md) the efficiency by day and the strategies begun, each with its figure before and since;
# make strategy WHAT='...' [BEGAN='2026-12-26 18:44' (UTC)] [FIGURE='asks a landing'] [BY='the user']; ENDED=1 or a time: it is over
.PHONY: trend strategy
trend:
	@python3 -I tools/review_audit.py trend
strategy:
	@python3 -I tools/review_audit.py strategy $(call text,WHAT) $(if $(BEGAN),--began $(call text,BEGAN)) $(if $(FIGURE),--figure $(call text,FIGURE)) \
		$(if $(BY),--by $(call text,BY)) $(if $(ENDED),--ended $(if $(filter 1,$(ENDED)),,$(call text,ENDED)))
# (Stage 1642, docs/TDD_1642_THE_SHADOW.md) Opus reads the unreviewed Opus stages landed since the last call, blocking nothing (SHOW=1: findings)
# (Stage 1788, docs/TDD_1788_THE_REVIEW_AFTER_LANDING.md) what landed read once main's full run and verify-main have reported, at most every 6 h;
# SHOW=1 the open findings (ALL=1 every one), NUMBERS=1 what the trial is judged by
review-landed:
	@python3 -I tools/review_landed.py $(if $(filter 1,$(SHOW)),show $(if $(filter 1,$(ALL)),--all),$(if $(filter 1,$(NUMBERS)),numbers,run))
review-shadow:
	@python3 -I tools/review_shadow.py $(if $(filter 1,$(SHOW)),show,run)
# (Stage 599, docs/TDD_599_INBOX.md; the user, 2026-12-19) a stage's sign-off asked of the inbox, not of the user
# in its session: make ask SUMMARY='...' [LOOK='cd ... && make run'] [QUESTION='...'] [EVIDENCE='a.png,b.png'], then
# make ask-wait in the background (exit 0: signed, then the sign-off commit and make land; 1: rejected, its why).
# The inbox session: make inbox (open requests), make inbox-show ID=, make inbox-decide ID= VERDICT=signed|rejected|
# escalated WHY='...', make inbox-filtered (what it brought to the user), make inbox-user ID= VERDICT=signed|rejected|
# note NOTE='...' (the user's own), make inbox-verdicts
ask:
	@$(if $(filter-out signoff,$(or $(KIND),signoff)),true,python3 -I tools/records_scope.py check) && $(if $(RUNS_SAID),RUNS_SAID=1 )python3 -I tools/inbox.py ask --summary $(call text,SUMMARY) --look $(call text,LOOK) --question $(call text,QUESTION) --evidence $(call text,EVIDENCE) --kind $(or $(KIND),signoff) $(if $(INCOMPLETE),--incomplete $(call text,INCOMPLETE))
# (Stage 609, docs/TDD_609_QUESTIONS_TO_THE_INBOX.md; the user, 2026-12-20) every question for the user is asked of the
# inbox first: make ask KIND=question SUMMARY='...' QUESTION='the options, your recommendation' [LOOK=], then make ask-wait
# ID=n (0: answered, its answer; one the inbox brings to the user is waited for: they answer through it, Stage 617)
# (Stage 864, docs/TDD_864_SIGNOFF_BY_THE_TOOL.md) COMMIT=1: signed, the sign-off commit made by the tool itself, and none
# otherwise: make ask-wait ID=n COMMIT=1 && make land, in the background (no pipe after the wait: it hides a rejection)
ask-wait:
	@python3 -I tools/inbox.py wait $(ID) $(if $(MOST_H),--most-h $(MOST_H)) $(if $(filter 1,$(COMMIT)),--commit)
# (Stage 629, docs/TDD_629_SESSION_STATUS.md) each session's one line (what it does, what it waits on, since when):
# make status DOING='...' WAITING='...' [WHO=<its name>] in its worktree; make sessions-status every one (ALL=1 older)
.PHONY: status status-clear sessions-status sessions-stuck
status:
	@python3 -I tools/status.py set --doing $(call text,DOING) --waiting $(call text,WAITING) --who $(call text,WHO)
status-clear:
	@python3 -I tools/status.py clear --who $(call text,WHO)
usage:
	@python3 -I tools/usage.py $(if $(TOP),--top $(TOP)) $(if $(SINCE),--since $(SINCE))
# (Stage 1009, docs/WORKFLOW.md "The target") landings per usage week, now: what every session maximises
efficiency:
	@python3 -I tools/efficiency.py
sessions-status:
	@python3 -I tools/status.py show $(if $(filter 1,$(ALL)),--all)
# (Stage 730) the idle sessions whose wait has ended (or that nothing would wake): for the Judge to wake them
sessions-stuck:
	@python3 -I tools/stuck.py
inbox:
	@python3 -I tools/inbox.py list $(if $(ALL),--all)
inbox-show:
	@python3 -I tools/inbox.py show $(ID)
inbox-decide:
	@python3 -I tools/inbox.py decide $(ID) $(VERDICT) --why $(call text,WHY) $(if $(PROVISIONAL),--provisional $(call text,PROVISIONAL)) $(if $(REVIEW_OVERRIDE),--review-override $(call text,REVIEW_OVERRIDE))
# (Stage 1696) a place that judges less, ruled on once: PLACE=n (or several under one ruling, 7,11-13: Stage 1748) RULING=allowed WORDS='the user's, as recorded', or RULING=refused WHY='...',
# or (Stage 1705) RULING=no_less WHY='what it checked, what it checks now, why nothing is lost': a test only moved or reworded; (Stage 1786) RULING=stricter WHY= the same three: made tighter;
# (Stage 1788) RULING=reasonable WHY='the old, the new, what no longer fails, why that is plain': made looser, never a record, a known wrong, a skip, measured data or an invariant
.PHONY: inbox-rule
inbox-rule:
	@python3 -I tools/inbox.py rule $(ID) $(RULING) --place $(call text,PLACE) $(if $(WORDS),--words $(call text,WORDS)) $(if $(WHY),--why $(call text,WHY))
inbox-filtered:
	@python3 -I tools/inbox.py filtered
# (Stage 1521) nothing signed by rule for MINUTES= (180 at most), WHY='...': each tooling ask waits for the inbox's hand;
# OFF=1 ends it; with neither, whether one holds
.PHONY: sign-pause
sign-pause:
	@python3 -I tools/auto_sign.py $(if $(OFF),resume,$(if $(MINUTES),pause '$(MINUTES)' $(call text,WHY),paused))
inbox-user:
	@python3 -I tools/inbox.py user $(ID) $(VERDICT) --note $(call text,NOTE)
inbox-verdicts:
	@python3 -I tools/inbox.py verdicts
# (Stage 1475, docs/TDD_1475_KNOWN_WRONGS.md) every known-wrong test with its id, owner, the user's word and what ends it
# (native/tests/known_wrongs.json); CHECK=1 the lint (ctest known_wrongs)
known-wrongs:
	@python3 -I tools/known_wrongs.py $(if $(filter 1,$(CHECK)),--check,)
# (Stage 597, docs/TDD_597_LAND_FIRST.md; the user, 2026-12-19) the readings recorded beyond their instrument's
# resolution, each stage gone on: listed for the user (DONE=1,2 or DONE=all: looked at and taken; one not taken is a
# fix-forward stage); (Stage 1474) one entry a move of main's record, a branch's lists from its land on (ALL=1: which
# wait; DROP=N WHY='...': a stage given up)
approvals:
	@python3 -I tools/approvals.py $(if $(DONE),done $(DONE),$(if $(DROP),drop $(DROP) $(call text,WHY),$(if $(BISECT),bisect $(BISECT),list $(if $(filter 1,$(FULL)),--full,) $(if $(filter 1,$(ALL)),--all,))))
# (Stage 416) a behaviour stage's records in one chain: the golden records (APPROVED=1 as verify-record's), pace's
# parts, the times, the shares named pending (measured after the land) and smoked on the runners (SMOKE=0: not)
records:
	@$(MAKE) -s verify-record $(if $(filter only,$(LOCAL)),LOCAL=only REASON='records') $(if $(APPROVED),APPROVED=$(APPROVED)) \
		&& python3 -I tools/records_scope.py keep \
		&& parted="$$(python3 -I tools/records_scope.py own --parted)" && { [ -z "$$parted" ] || [ "$(LOCAL)" = only ] || $(MAKE) -s verify-record LOCAL=only REASON='records: the points of parted experiments are the Mac s' ID="$$parted" $(if $(APPROVED),APPROVED=$(APPROVED)); } \
		&& ids="$$(python3 -I tools/records_scope.py own)" && { [ -z "$$ids" ] || $(MAKE) -s pace-parts LOCAL=only REASON='records' ONLY="$$ids"; } \
		&& times="$$(python3 -I tools/records_scope.py times)" && { [ -z "$$times" ] || $(MAKE) -s times-record LOCAL=only REASON='records' $$([ "$$times" = all ] || echo ID="$$times"); } \
		&& $(MAKE) -s shares-pending \
		&& $(if $(filter 0,$(SMOKE)),true,$(MAKE) -s shares-smoke)
# (Stage 545, GAME_SPEC §12.8, SM1) what changes at once in each experiment, walked on the runners (some 7 runner-hours
# for every one; ID=a,b: those) and held to the record of what stands (bench/smooth/), as smooth.yml does once a day on
# main; smooth-record writes it: a row gone is taken out, one new or worse is refused until the user approved (APPROVED=1).
# (Stage 724) A stage's second full walk is refused, naming what its changes since reach; AGAIN='why': walked again
smooth-check:
	@python3 -I tools/smooth_record.py walk $(if $(ID),--ids $(ID)) $(if $(AGAIN),--again $(call text,AGAIN))
smooth-record:
	@python3 -I tools/smooth_record.py walk $(if $(ID),--ids $(ID)) --write $(if $(filter 1,$(APPROVED)),--approved) $(if $(AGAIN),--again $(call text,AGAIN))
# (Stage 299) pace's parts of bench/verify/parts.json's experiments, each played from its points side by side and
# recorded in data/pace.json (after make verify-record: a record made again makes its points again)
comma := ,
# (Stage 940; the user's re-cut rule, inbox q529) RECUT=1 ONLY='ids' WHY='the user's words': a re-cut's part ceilings
# made again, each held to main's build played on this tree's cut (25 %), WHY written beside them; the whole judges it
# (Stage 1063; Playtest's 1039, the inbox: make pace-hold ONLY='hydrate fizz' was refused on the whole catalogue's 437 s)
# a run of some experiments alone is its own key in the slots' history, by how many it names: estimated as such runs
# are, not as the whole catalogue's (none yet: not refused on an estimate)
ONLY_KEY = $(if $(strip $(ONLY) $(ID)), [$(words $(ONLY) $(subst $(comma), ,$(ID))) only])
pace-parts: core
	@$(if $(filter 1,$(RECUT)),{ [ -n "$(ONLY)$(ID)" ] && [ -n "$(WHY)" ] || { echo "make pace-parts RECUT=1: ONLY='ids' and WHY='the user's words' both" >&2; exit 2; }; } \
		&& beside="$$(python3 -I tools/train.py main-parts $(ONLY) $(subst $(comma), ,$(ID)))" && [ -n "$$beside" ] &&) \
	$(SLOT) --slots 4 --kind test --name "pace-parts$(ONLY_KEY)" --hint "it writes a record, the Mac's: LOCAL=only REASON='records' (Stage 263: no macOS runs on CI)" -- \
		python3 -I tools/check_pace.py --make-parts $(BUILD_CORE)/chem_tool $(ONLY) $(subst $(comma), ,$(ID)) \
		$(if $(filter 1,$(RECUT)),--recut "$$beside" --why $(call text,WHY))
# (Stage 676, docs/TDD_676_PACE_IN_INSTRUCTIONS.md) an experiment's cost in instructions (data/pace.json, work_all and
# work_most; macOS counts them, the same within 0.3 % under any load). pace-hold: every short experiment's held to its
# ceiling, about a minute (ONLY='a b': those). pace-work: the ceilings written, a lower one as it is, a dearer one only
# with WHY='Stage N: what it pays for (the user, DATE)' (kept beside it; the user's alone to accept) or OWED='since Stage N; NAME owes the fix' (the ceiling stays)
# (Stage 1459) WHOLE=1: one in parts whose play is another than its record's, accepted dearer: its whole, then its parts
.PHONY: pace-hold pace-work
pace-hold: chem-tool
	@$(SLOT) --slots $$(python3 -I tools/check_pace.py --slots-for $(JOBS) $(ONLY)) --kind test --name "pace-hold$(ONLY_KEY)" \
		--hint "make pace-hold ONLY='hydrate fizz': some alone" -- python3 -I tools/check_pace.py --hold $(BUILD_CORE)/chem_tool $(ONLY)
pace-work: chem-tool
	@$(SLOT) --slots $(JOBS) --kind test --name "pace-work$(ONLY_KEY)" --hint "it writes a record, the Mac's: LOCAL=only REASON='records'" -- \
		python3 -I tools/check_pace.py --work $(BUILD_CORE)/chem_tool $(ONLY) $(if $(filter 1,$(WHOLE)),--whole) $(if $(WHY),--why $(call text,WHY)) $(if $(OWED),--owed $(call text,OWED)) $(if $(PAID),--paid-on $(PAID))
times-check: core
	@$(SLOT) --slots 1 --kind test --name times-check --hint "make remote CMD='make times-check' OS=linux" -- \
		$(BUILD_CORE)/chem_tool verify --times-check data/times.json > $(BUILD_CORE)/times_check.txt 2>&1; c=$$?; \
		grep -v '^ok \|^time ' $(BUILD_CORE)/times_check.txt; [ $$c = 0 ] || [ $$c = 3 ]

# ------------------------------------------------------------------ the Godot host
test: native
	SKIP_BUILD=1 ./run_tests_parallel.sh

# The prism demo (GAME_SPEC §12.3): a prism of flint glass before a slit of white light in a dark room
prism: native
	$(GODOT) --path $(GODOT_PROJECT) res://scenes/prism.tscn

# Three pictures of it -> build/screenshots/prism_*.png (headless first, then a window, time-limited)
prism-shots: native
	mkdir -p build/screenshots
	$(SNAP) sh -c 'perl -e "alarm 60; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/prism_shot.gd -- $(CURDIR)/build/screenshots && \
		LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 600; exec @ARGV" $(GODOT) --path "$$GPU_PROJECT" -s tools/prism_shot.gd -- $(CURDIR)/build/screenshots'

# The game.
# the game as the sources stand: the extension rebuilt as far as it changed, data/ copied again (a stale copy once
# played a tutorial already fixed)
# (Stage 118) at once when `make play-ready` built it from what the tree holds now (tools/play_ready.py's stamp),
# else built first
# (Stage 792) the user's own runs take the slots first, over the cap after SLOTS_FIRST_WAIT_S (10 s): never a wait on a build
run play-ready: export SLOTS_FIRST := 1
# (Stage 988) and every job it asks for, none other starting while it builds
run play-ready: export SLOTS_USER := 1
# (Stage 1797) while it sleeps nobody plays: it says so here (tools/playing.py)
run: export LAB_ASLEEP_DIR := $(HOME)/Library/Caches/chem-game-v2/asleep
run:
	@python3 -I tools/play_ready.py check || $(MAKE) -s play-ready
	$(GODOT) --path $(GODOT_PROJECT) $(RUN_ARGS)
# (Stage 244) RUN_ARGS: Godot's own arguments; FLAT=1 the room flat, as a machine without compute draws it
ifeq ($(FLAT),1)
RUN_ARGS += --rendering-method gl_compatibility
endif
# (Stage 465) FULL=1: the picture with no limit on a ray, the one the truth is (docs/TDD_465_ZOOM_MEASURED.md §10;
# Stage 484: the host's frames given none at every level, docs/TDD_484_LIMITS_BY_THE_FRAME.md), for a look or a timing
# beside the game's: make run FULL=1, make pass-times FULL=1. The screenshots' O4 holds the GPU to the truth, so it is
# always taken so
FULL_LIMITS := LAB_LEGS=3 LAB_NODES=4 LAB_TRACE_TURNS=4 LAB_TRACE_MOST=16 LAB_ONE_WAY=1
ifeq ($(FULL),1)
export LAB_LEGS := 3
export LAB_NODES := 4
export LAB_TRACE_TURNS := 4
export LAB_TRACE_MOST := 16
export LAB_ONE_WAY := 1
endif
# (Stage 251) the web's page (at OFF) in this machine's browser, served cross-origin isolated: WEB=<zip or folder>, or
# the newest release run's of this branch (gh workflow run release.yml --ref <branch> -f os=web)
web-serve:
	@python3 -I tools/package.py --serve "$(or $(WEB),latest)" --open
# (Stage 118) everything `make run` needs, ahead: started in the background before the user is asked to play, so the
# game opens at once (CLAUDE.md, the stage workflow's step 6)
play-ready: native
	@python3 -I tools/play_ready.py stamp
	@echo "play-ready: built; make run opens the game"
	@# (Stage 477) the branch's gate asked on its pushed tip (none runs on a push), beside the user's look
	@python3 -I tools/commit_gate.py ask --no-wait || true

# (Stage 1332) The eye's glare on the GPU held to the reference (data/plays/glare.json, LAB_GLARE_PROBE; tools/glare_check.py):
# under a plain flame lit the picture the same with it and without it, beside sodium's flame at 1 % the GPU's veil within a
# tenth of the reference's. Headless first (the play alone), then the GPU's window (never shown), time-limited.
glare-check: native
	mkdir -p build/glare
	$(SNAP) sh -c 'perl -e "alarm 60; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/data/plays/glare.json && \
		LAB_GLARE_PROBE=20 LAB_SHOTS=$(CURDIR)/build/glare LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 600; exec @ARGV" $(GODOT) --disable-vsync --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/data/plays/glare.json' 2>&1 | tee build/glare/run.log
	$(MAKE) -s glare-zoom-run
	python3 -I tools/glare_check.py build/glare/run.log build/glare/zoom.log
# (Stage 1751) the user's flame ghosts: a burner lit low, the view zoomed in at it and out again, then at rest: no more light
# past the white than before the zoom, within twice (data/plays/flame_zoom.json; glare-check runs it too)
glare-zoom: native
	$(MAKE) -s glare-zoom-run
	python3 -I tools/glare_check.py --zoom build/glare/zoom.log
glare-zoom-run:
	mkdir -p build/glare
	$(SNAP) sh -c 'perl -e "alarm 60; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/data/plays/flame_zoom.json && \
		LAB_GLARE_PROBE=20 LAB_SHOTS=$(CURDIR)/build/glare LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 300; exec @ARGV" $(GODOT) --disable-vsync --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/data/plays/flame_zoom.json' 2>&1 | tee build/glare/zoom.log

# The optical pass's cost on the GPU (Stage 33): a play (data/plays/cost.json: settled, a vessel carried, poured
# by hand, stirred), each mark's frames timed, then frames where every pixel's history starts again. Headless
# first (the play alone), then a window, time-limited.
PLAY ?= data/plays/cost.json
pass-cost: native
	$(SNAP) sh -c 'perl -e "alarm 60; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/$(PLAY) && \
		LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 600; exec @ARGV" $(GODOT) --disable-vsync --path "$$GPU_PROJECT" -s tools/play.gd -- $(CURDIR)/$(PLAY)'

# Fourteen screenshots of the host through the demo -> build/screenshots; at each,
# the GPU's optical pass against the reference renderer (O4), and the GPU's
# time for a frame. It opens a window for a few seconds (a headless Godot
# paints nothing), played headless first and under a time limit: a script on
# the engine's thread must never be able to hang a window.
# (Stage 442) O4 is held to a record of the pixels that stand off (bench/o4/screenshots.json, tools/o4_record.py): a
# run fails where a shot has more; O4_WRITE=1 writes the record from the run.
screenshots gpu-parity: native
	mkdir -p build/screenshots
	rm -f build/screenshots/run.status
	( $(SNAP) sh -c 'perl -e "alarm 120; exec @ARGV" $(GODOT) --headless --path "$$GPU_PROJECT" -s tools/screenshot.gd -- $(CURDIR)/build/screenshots && \
		$(FULL_LIMITS) LAB_COMPILE_WAIT=1 $(GPU) perl -e "alarm 600; exec @ARGV" $(GODOT) --disable-vsync --path "$$GPU_PROJECT" -s tools/screenshot.gd -- $(CURDIR)/build/screenshots'; \
		echo $$? > build/screenshots/run.status ) 2>&1 | tee build/screenshots/run.log
	python3 -I tools/o4_record.py $(if $(O4_WRITE),write,check) build/screenshots/run.log --status $$(cat build/screenshots/run.status)
