// Ui: opening, the pointer, keys, the frame, the draw list and every query of the screen (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include <array>
#include <limits>
#include "lab/drawable.hpp"
#include "lab/scan.hpp"
#include "ui_kinds.hpp"

#include <cstring>
#include <system_error>
#include "schema_check.hpp"

#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>
#define LAB_STEPPER_PTHREAD 1
#endif
#if defined(__APPLE__)
#include <pthread/qos.h>
#endif
#ifdef _WIN32
#include "os_windows.hpp"
#endif

namespace lab {

Ui::Ui(std::unique_ptr<Impl> impl) :
		impl_(std::move(impl)) {}
Ui::~Ui() = default;

// ---- the lab's steps on a thread of their own (Stage 164, GAME_SPEC §13.1) ----
//
// A frame's steps are asked of one thread, the stepper, and the frame returns: the screen is painted and its optical
// scene made while they run. Whatever is next asked of the screen that could read or change the lab collects them
// first (Impl::collect: the lab's every use from the screen's thread, and every method of Ui but its painting), so
// to its caller a frame has run its steps as it always did. The steps are the lab's own (Lab::run, whole steps), so
// they are the same steps (D1); which of them a frame holds is the clock's affair, as under a budget it always was.

namespace {

// whose steps this thread runs (the stepper's own mark: nothing it calls collects from itself)
thread_local const void *stepping_for = nullptr;

// The stepper's stack is a process's first thread's (8 MB), not a library's own for a thread it starts (half a
// megabyte on macOS): the lab's steps are the same code on either thread, written for the first.
constexpr size_t STEPPER_STACK = size_t{ 8 } << 20;

// past its budget, the most of the CPU's time in one piece of a batch's steps (what the screen waits at most), ms
constexpr double PIECE_MS = 1.0;

} // namespace

struct Ui::Impl::Stepper {
#ifdef LAB_STEPPER_PTHREAD
	pthread_t thread;
	explicit Stepper(Impl &of) {
		pthread_attr_t attr;
		pthread_attr_init(&attr);
		pthread_attr_setstacksize(&attr, STEPPER_STACK);
#if defined(__APPLE__)
		// (its work is the frame's own, as it was the screen's thread's: scheduled as that thread is, on the cores
		// that thread has, not as a library's background work)
		pthread_attr_set_qos_class_np(&attr, QOS_CLASS_USER_INTERACTIVE, 0);
#endif
		const int failed = pthread_create(
				&thread, &attr,
				[](void *impl) -> void * {
					static_cast<Impl *>(impl)->work();
					return nullptr;
				},
				&of);
		pthread_attr_destroy(&attr);
		if (failed != 0) {
			throw std::system_error(failed, std::generic_category(), "the lab's stepping thread");
		}
	}
	void join() { pthread_join(thread, nullptr); }
#elif defined(_WIN32)
	// (Stage 212) std::thread's stack on Windows is the executable's first thread's reserve, 1 MB: the stepper's own
	void *thread;
	explicit Stepper(Impl &of) :
			thread(os::thread_start(STEPPER_STACK, [](void *impl) { static_cast<Impl *>(impl)->work(); }, &of)) {
		if (thread == nullptr) {
			throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again), "the lab's stepping thread");
		}
	}
	void join() { os::thread_join(thread); }
#else
	std::thread thread;
	explicit Stepper(Impl &of) :
			thread([&of] { of.work(); }) {}
	void join() { thread.join(); }
#endif
};

Ui::Impl::Impl() = default;

Ui::Impl::~Impl() {
	alongside.later.clear(); // (Stage 527: a screen closed under a command: what waited for it goes with it)
	// (Stage 1712, the teardown mend left by Stage 1699's review) the predictions end BEFORE any member goes: the page trail owns jobs and
	// the members declared after it (the hold, the sources read) go first, so a job still reading them would read what is freed. The hold
	// is released (a held job can end by itself: it is never waited for while it cannot), then each job, the trail's, the current one and
	// the dropped, ends (a ~Job waits for its worker, which reads the sources and tables that are still here)
	pred_held.store(false, std::memory_order_release);
	{
		std::vector<std::unique_ptr<predict::Job>> ending;
		for (TrailStop &stop : page_trail) {
			if (stop.pred.job) {
				ending.push_back(std::move(stop.pred.job));
			}
		}
		if (pred_job) {
			ending.push_back(std::move(pred_job));
		}
		for (std::unique_ptr<predict::Job> &job : pred_dropped) {
			ending.push_back(std::move(job));
		}
		pred_dropped.clear();
		ending.clear();
	}
	collect();
	if (stepper) {
		{
			const std::lock_guard<std::mutex> lock(gate);
			stepper_quit = true;
		}
		woke.notify_all();
		stepper->join();
	}
}

void Ui::Impl::work() {
	stepping_for = this;
	std::unique_lock<std::mutex> lock(gate);
	for (;;) {
		woke.wait(lock, [&] { return batch_pending || stepper_quit; });
		if (stepper_quit) {
			return;
		}
		batch_pending = false;
		lock.unlock();
		if (alongside.on) {
			run_beside(); // (Stage 527)
		} else {
			step_batch();
		}
		lock.lock();
		batch_finished = true;
		woke.notify_all();
	}
}

void Ui::Impl::launch() {
	if (!stepper) {
		stepper = std::make_unique<Stepper>(*this);
	}
	yield.store(false);
	more_ticks.store(0);
	more_frames.store(0);
	kept_s = 0.0;
	{
		const std::lock_guard<std::mutex> lock(gate);
		batch_pending = true;
		batch_finished = false;
	}
	in_flight = true;
	woke.notify_all();
}

bool Ui::Impl::batch_done() {
	const std::lock_guard<std::mutex> lock(gate);
	return batch_finished && !steps_held;
}

bool Ui::Impl::at_rest() const {
	return !(down || drag >= 0 || carrying || putting_down || pouring || tap_fill >= 0 || tilt > 0.0 || eased > 0.0 || plunging >= 0 || back_since >= 0.0 || unfolding() || shaking.w_kg > 0.0 || shaking.key_left > 0.0 || view_moving() ||
		room_level != room_set || names_moving() || glows_moving() || signs_moving() || goal_strip_moving() || next_moving() || held_back_moving() || gear_hint_moving() || preview_moving() || // (Stage 1222: the lights following the dimmer; Stage 1254: a name rested on, or a card fading, counts its time each frame; Stage 1367: a sign fading)
		(comp_from != comp_to && a11y_clock - comp_since < 0.5) || a11y_clock - comp_swap_since < FOCUS_FADE_S || lists_moving() || // (Stage 1277: the compendium's rows scrolling; Stage 1173: the log's and the chart's lists easing)
		pred_moving() || bars_easing() || cards_sliding() || focus_moving()); // (Stage 1749: an outline on its way) (Stage 1714: a card on its way to its other side) (Stage 1685: a bar's slots or its target's crossing easing; Stage 1404: the calculator's job running, its answer easing in)
}

void Ui::Impl::collect() {
	if (stepping_for == this) {
		return;
	}
	if (alongside.on && alongside.approach >= 0.0) { // (Stage 557: asked for the lab as it goes there: given now)
		alongside.approach = -1.0;
		launch();
	}
	for (;;) {
		if (in_flight) {
			++waits;
			yield.store(true);
			{
				std::unique_lock<std::mutex> lock(gate);
				woke.wait(lock, [&] { return batch_finished; });
				batch_finished = false;
			}
			in_flight = false; // (the lab is the screen's thread's again)
			unfinished = true;
		}
		// (not under a painting: the view it reads stands until it is done)
		if (!unfinished || painting != 0) {
			return;
		}
		unfinished = false;
		if (!alongside.on) {
			finish_batch();
			return;
		}
		finish_beside(); // (Stage 527: what was kept for after it may give another)
	}
}

// On the stepping thread: the frame's steps, as Ui::frame runs them, and after each of a tutorial's pieces whether
// the tutorial would make anything of the lab as it stands (its step done, a failure): if so the batch ends there,
// for the screen's thread to follow it; if not, what it tracks of the view is kept for it.
void Ui::Impl::step_batch() {
	Batch &b = batch;
	Lab &l = *lab.held;
	bool &first = b.first;
	const double start = b.budget_ms > 0.0 ? clock_ms() : 0.0;
	const uint64_t stood = l.stamp();
	// Under a budget the steps have it whoever waits, as a frame's on the screen's own thread have (a screen that
	// asks at once, its frames one upon another, must not find fewer steps run than it would have run itself); past
	// it they go on while nobody waits for the lab, to the thread's most. Under none a frame holds its steps whoever
	// asks, as it always did.
	// (Stage 512) the thread's most holds the labs' views too, which are taken after the steps: as long as the last took
	const double most_ms = std::max(b.budget_ms, b.most_ms - view_ms);
	// (Stage 586) a frame that kept its time gave its ticks and its share of the thread to this batch
	const auto until = [&] { return yield.load() ? b.budget_ms : most_ms + b.most_ms * more_frames.load(); };
	const auto owed_now = [&] { return b.owed + more_ticks.load(); };
	// (Stage 1673) a pour's later turns, each said to the lab where its round begins among the steps: the steps run to it first
	const auto fire = [&](bool all) {
		while (b.next_mid < b.mids.size() && (all || b.done >= b.mids[b.next_mid].first)) {
			std::string said;
			if (!l.command(b.mids[b.next_mid++].second, said) && !said.empty()) {
				b.mid_why = said;
			}
		}
	};
	const auto bound = [&] { fire(false); return b.next_mid < b.mids.size() ? std::min(owed_now(), b.mids[b.next_mid].first) : owed_now(); };
	const auto spent = [&] { return b.budget_ms > 0.0 ? clock_ms() - start >= until() : b.steps >= 1200; };
	const auto fits = [&]() -> int64_t {
		if (!(b.budget_ms > 0.0)) {
			return 1200 - b.steps;
		}
		// (past the budget a piece is a millisecond's steps at most: the screen, when it asks, waits no longer)
		const double each = std::max((clock_ms() - start) / static_cast<double>(std::max<int64_t>(b.steps, 1)), 1e-6);
		const double left = until() - (clock_ms() - start), within = b.budget_ms - (clock_ms() - start);
		return std::clamp<int64_t>(static_cast<int64_t>((within > 0.0 ? within : std::min(left, PIECE_MS)) / each), 1, b.steps < 9 ? 8 : 1 << 20);
	};
	while (b.ok && b.done < owed_now() && !b.stopped && !(b.done > 0 && spent())) {
		const int64_t before = l.step();
		int64_t ran = 0;
		l.set_checking(first || b.check_all);
		Lab::RunOptions o;
		o.stop_on_ring = true;
		o.longest = b.longest;
		o.whole = true;
		o.most_steps = first && !b.check_all ? 1 : std::max<int64_t>(fits(), 1);
		if (b.guided && tutorial) {
			o.until = tutorial->watches(); // (Stage 404) a wait ends where what it waits for is met
		}
		b.ok = l.run(b.guided ? std::min(bound() - b.done, static_cast<int64_t>(TICKS_PER_SECOND)) : bound() - b.done, b.why, o, &ran);
		l.set_checking(false);
		first = false;
		b.done += ran;
		b.steps += l.step() - before;
		b.stopped = b.ok && l.rang();
		if (b.guided && b.ok && !b.stopped) {
			LabView now = l.view();
			const size_t own = now.items.size();
			now = composed(std::move(now), b.query, b.only, b.tab);
			TutorialScreen screen = b.screen;
			screen.broken = l.failed();
			const bool settled = tutorial->settled(now, screen);
			if (settled) {
				b.samples.push_back(tutorial->sampled(now));
			}
			// (Stage 512) kept for the screen, as the lab made it: the cabinet's are put after the lab's own items
			now.items.resize(own);
			b.taken[0].stamp = l.stamp();
			b.taken[0].view = std::move(now);
			if (!settled) {
				break;
			}
		}
	}
	fire(true);
	// (Stage 512) the views the screen will show, made here: while it paints, where the steps end before it asks
	if (l.stamp() == stood) {
		return; // (no step run: the screen has the lab's view)
	}
	const double stepped = b.budget_ms > 0.0 ? clock_ms() : 0.0;
	if (b.taken[0].stamp != l.stamp()) {
		b.taken[0].view = l.view();
		b.taken[0].stamp = l.stamp();
	}
	if (const Lab *ideal = l.ideal(); ideal != nullptr) {
		b.taken[1].view = ideal->view();
		b.taken[1].stamp = ideal->stamp();
	}
	view_ms = b.budget_ms > 0.0 ? clock_ms() - stepped : 0.0;
}

// On the screen's thread, the batch collected: what Ui::frame does after its steps. A tutorial's batch ends where the
// tutorial makes something of the lab; followed, where the frame's own loop would go straight on (its clock not
// held, nothing of a budget spent), the rest of the frame's steps are run at once, so a frame under no budget holds
// the steps it always held.
void Ui::Impl::finish_batch() {
	Batch &b = batch;
	b.owed += more_ticks.exchange(0); // (Stage 586: the frames that kept their time, one frame with this one)
	more_frames.store(0);
	if (b.ok && b.stopped) {
		ring();
	}
	if (!b.ok) {
		message = b.why; // (before the view and the tutorial's following, as a frame says it)
	} else if (!b.mid_why.empty()) {
		message = b.mid_why; // (Stage 1673: a turn's command the lab refused)
	}
	refresh();
	if (tutorial) {
		for (const std::vector<std::optional<double>> &sample : b.samples) {
			tutorial->merge(sample);
		}
	}
	b.samples.clear();
	follow();
	if (b.guided && tutorial && b.ok && !b.stopped && b.done < b.owed && !held() && !paused && !(b.budget_ms > 0.0) && b.steps < 1200) {
		b.screen = screen_now();
		launch();
		collect();
		return;
	}
	owed = std::min(owed - static_cast<double>(b.done), std::max(b.asked, 1.0));
	if (b.stopped || b.still) {
		owed = std::min(owed, 0.0);
	}
	achieved = 0.9 * achieved + 0.1 * (static_cast<double>(b.done) / TICKS_PER_SECOND / b.seconds);
	if (held() || paused) {
		owed = 0.0;
	}
	framed(b.seconds, b.ok && !b.stopped && b.done < b.owed ? b.done : -1); // (Stage 200)
}

void Ui::Impl::frame_threaded(int64_t owed_ticks, int64_t longest, double asked, double seconds) {
	if (tutorial && (held() || paused)) {
		// (its clock stands: nothing runs, as the frame's own loop finds)
		for (const Mid &mid : mids) {
			std::string said;
			lab->command(mid.text, said); // (Stage 1673: a later turn's tilt is said all the same)
		}
		owed = std::min(owed, std::max(asked, 1.0));
		achieved = 0.9 * achieved;
		owed = 0.0;
		framed(seconds, -1); // (Stage 200)
		return;
	}
	batch = Batch{};
	batch.owed = owed_ticks;
	batch.longest = longest;
	batch.still = replay_cut == 0;
	batch.check_all = check_every_step;
	batch.guided = tutorial != nullptr;
	batch.budget_ms = budget_ms;
	batch.most_ms = thread_most_ms;
	batch.asked = asked;
	batch.seconds = seconds;
	for (const Mid &mid : mids) {
		batch.mids.emplace_back(mid_ticks * mid.round / mid_rounds, mid.text); // (Stage 1673)
	}
	batch.query = supplies_query;
	batch.only = capture_only;
	batch.tab = cabinet_tab;
	if (tutorial) {
		batch.screen = screen_now();
	}
	launch();
}

// (Stage 586) a frame that finds the batch still running, nothing on the screen moving by itself: its time is the batch's,
// whose frame it becomes one with (its seconds, what it asked, its ticks: the same steps, D1), and the thread goes on
void Ui::Impl::keep_frame(double seconds) {
	kept_s += seconds;
	++kept_frames;
	const double asked = seconds * clock_speed() * TICKS_PER_SECOND;
	owed += asked;
	batch.seconds += seconds;
	batch.asked += asked;
	more_ticks.store(std::max<int64_t>(static_cast<int64_t>(std::floor(owed + 1e-3)) - batch.owed, 0));
	more_frames.fetch_add(1);
	clock += seconds;
}

// ---- (Stage 527, GAME_SPEC §13.1) a command that runs the lab's time itself, beside the frames

auto Ui::Impl::act_beside(const json &command, std::function<void(bool)> then) -> void {
	if (!threaded || !(thread_most_ms > 0.0) || replaying) {
		then(act(command)); // (no display waits for it: a script's press finds it done)
		return;
	}
	collect();
	alongside.command = command;
	alongside.then = std::move(then);
	alongside.why.clear();
	alongside.clock = clock;
	flows_found = flowing;
	other_face.flows_found = other_face.flowing;
	// (Stage 557) it goes to the other's mouth first, over HAND_S: there upright, its lip's tip over the middle
	alongside.approach = -1.0;
	alongside.over = Rect{};
	if (const int to_pour = drag, into = command.contains("to") ? item_index(command.at("to").get<std::string>()) : -1; to_pour >= 0 && into >= 0) {
		const Rect from_r = taken(drawn(to_pour)), mouth = rect(into); // (from where it is seen: risen, on its way to the hand)
		float lx = 0, ly = 0, tx = 0, ty = 0;
		if (lip_in(to_pour, mouth.cx() < rect(to_pour).cx() ? -1 : 1, lx, ly, tx, ty)) {
			alongside.over = Rect{ mouth.cx() - tx, mouth.y - LIP_GAP - ty, from_r.w, from_r.h };
			alongside.approach = clock + HAND_S;
			landings[id(to_pour)] = Landing{ from_r, clock, 0.0, true, {} };
		}
	}
	alongside.drag = std::exchange(drag, -1);
	alongside.carrying = std::exchange(carrying, false);
	alongside.panel = std::exchange(panel, false);
	alongside.seen = false;
	alongside.on_the_way[0].reset();
	alongside.on_the_way[1].reset();
	alongside.wanted.store(true);
	alongside.on = true;
	batch = Batch{};
	if (alongside.approach < 0.0) {
		launch();
	}
}

// On the stepping thread: the command, and after a step of it the lab's view where a frame has drawn the last.
void Ui::Impl::run_beside() {
	Lab &l = *lab.held;
	alongside.ok = l.command(alongside.command.dump(), alongside.why, [&](const Lab &now) {
		if (yield.load() || !alongside.wanted.load()) {
			return;
		}
		LabView on = now.view();
		const std::lock_guard<std::mutex> lock(gate);
		alongside.on_the_way[&now == &l ? 0 : 1] = std::move(on);
		alongside.wanted.store(false);
	});
	// (the views as it left them, as a batch's: Stage 512)
	batch.taken[0].view = l.view();
	batch.taken[0].stamp = l.stamp();
	if (const Lab *ideal = l.ideal(); ideal != nullptr) {
		batch.taken[1].view = ideal->view();
		batch.taken[1].stamp = ideal->stamp();
	}
}

// On the screen's thread, the command ended: the screen as its press found it, what the press does next, and then what
// was asked meanwhile, in its order, until it is done or gives another such command (the rest is then kept for that).
void Ui::Impl::finish_beside() {
	// (Stage 557) from where it is drawn pouring, turned as it is: it is set back from there (its way begins as the frames
	// of meanwhile, done again below as one, come to where they were)
	std::string poured;
	Landing way;
	if (const int i = alongside.drag; i >= 0 && alongside.seen && i < static_cast<int>(view.items.size())) {
		poured = id(i);
		way.from = landed(i, drawn(i));
		way.since = clock;
		float angle = 0.0f, pivot_x = 0.0f, pivot_y = 0.0f;
		int side = 1;
		way.turn = turn_drawn(i, way.from, angle, pivot_x, pivot_y, side) ? static_cast<double>(angle) : 0.0;
		landings.erase(poured);
	}
	alongside.on = false;
	clock = alongside.clock;
	flowing = std::move(flows_found);
	other_face.flowing = std::move(other_face.flows_found);
	drag = alongside.drag;
	carrying = alongside.carrying;
	panel = alongside.panel;
	if (alongside.seen) {
		viewed = 0; // (the view on the screen is one of the way's)
		other_face.viewed = 0;
	}
	const std::function<void(bool)> then = std::move(alongside.then);
	if (!alongside.ok) {
		keep_refusal(alongside.command); // (Stage 689)
	}
	then(acted(alongside.ok, alongside.why));
	if (const auto back = landings.find(poured); back != landings.end()) {
		back->second = way;
	}
	while (!alongside.on && !alongside.later.empty()) {
		const Beside::Later next = std::move(alongside.later.front());
		alongside.later.pop_front();
		if (next.what) {
			next.what();
			continue;
		}
		// (a frame of no steps, made here: nothing for the stepping thread)
		const bool asked = std::exchange(threaded, false);
		const int64_t cut = std::exchange(replay_cut, 0);
		// (put back whatever the frame does, a throw included)
		struct Back {
			Impl &m;
			bool asked;
			int64_t cut;
			~Back() {
				m.catching_up = false;
				m.threaded = asked;
				m.replay_cut = cut;
			}
		} back{ *this, asked, cut };
		catching_up = true;
		alongside.ui->frame(next.seconds);
	}
}

auto Ui::Impl::beside_running() -> bool {
	if (!alongside.on || stepping_for == this) {
		return false;
	}
	if (alongside.approach >= 0.0) {
		return true; // (Stage 557: on its way to its pouring place)
	}
	if (in_flight) {
		const std::lock_guard<std::mutex> lock(gate);
		if (!batch_finished) {
			return true;
		}
		batch_finished = false;
		in_flight = false;
		unfinished = true;
	}
	if (painting != 0) {
		return true;
	}
	unfinished = false;
	finish_beside();
	return alongside.on;
}

auto Ui::Impl::kept_for_later(std::function<void()> what) -> bool {
	if (!beside_running()) {
		return false;
	}
	alongside.later.push_back({ std::move(what), 0.0 });
	return true;
}

// A frame while a command runs: the picture's alone, of the last view made on the way. The lab's time is the
// command's; the frames' own, after it, is one frame of no steps between one thing asked of the screen and the next.
void Ui::Impl::frame_beside(Ui &ui, double seconds) {
	alongside.ui = &ui;
	std::optional<LabView> on[2];
	{
		const std::lock_guard<std::mutex> lock(gate);
		on[0] = std::exchange(alongside.on_the_way[0], std::nullopt);
		on[1] = std::exchange(alongside.on_the_way[1], std::nullopt);
	}
	for (int k = 0; k < 2; ++k) {
		const bool swaps = (k == 1) != ideal_shown; // (a pair's lab not shown: its face kept in step)
		if (!on[k] || (swaps && !faced)) {
			continue;
		}
		if (swaps) {
			swap_face();
		}
		lab_view = std::move(*on[k]);
		view = composed(lab_view, supplies_query, capture_only, tab_shown(cabinet_tab) ? cabinet_tab : static_cast<int>(themes::All));
		note_flows();
		if (k == 0) {
			see_reactions(); // (Stage 1173) the real lab's
		}
		if (swaps) {
			swap_face();
		}
		if (const int i = alongside.drag; !alongside.seen && i >= 0 && alongside.over.w > 0.0f) {
			landings[id(i)] = Landing{ alongside.over, clock, 0.0, true, {} }; // (Stage 557: and turns there, as it begins)
		}
		alongside.seen = true;
	}
	alongside.wanted.store(true);
	if (seconds > 0.0) {
		clock += seconds;
	}
	if (alongside.approach >= 0.0 && clock >= alongside.approach) {
		alongside.approach = -1.0;
		launch();
	}
	if (alongside.later.empty() || alongside.later.back().what) {
		alongside.later.push_back({});
	}
	alongside.later.back().seconds += seconds > 0.0 ? seconds : 0.0;
}

bool Ui::command_running() const {
	return impl_->beside_running();
}

void Ui::set_threaded(bool on, double most_ms) {
	impl_->collect();
	impl_->threaded = on;
	impl_->thread_most_ms = most_ms > 0.0 ? most_ms : 0.0;
}

void Ui::set_unwaited(bool on) {
	impl_->unwaited = on;
}

void Ui::hold_steps(bool on) {
	impl_->steps_held = on;
}

int64_t Ui::frames_kept() const {
	return impl_->kept_frames;
}

bool Ui::steps_running() {
	return impl_->in_flight && !impl_->batch_done();
}

bool Ui::threaded() const {
	return impl_->threaded;
}

int64_t Ui::waits() const {
	return impl_->waits;
}

int64_t Ui::balloon_solves() const {
	return impl_->balloon_solves;
}

void Ui::set_balloon_log(bool on) {
	impl_->balloon_log = on;
	impl_->balloon_states.clear();
}

std::vector<std::string> Ui::balloon_states() const {
	return { impl_->balloon_states.begin(), impl_->balloon_states.end() };
}

int64_t Ui::balloon_asks() const {
	return impl_->balloon_asks;
}

int64_t Ui::item_asks() const {
	return impl_->item_asks;
}

void Ui::set_balloon_hold_legacy(bool on) {
	impl_->balloon_hold_legacy = on;
	impl_->balloon_drawn.clear();
}

int64_t Ui::balloon_compares() const {
	return impl_->balloon_compares;
}

int64_t Ui::views_made() const {
	return impl_->views_made;
}

std::unique_ptr<Ui> Ui::open(std::string_view bench_json, std::string &why) {
	return open(bench_json, why, builtin_tables());
}

std::unique_ptr<Ui> Ui::open(std::string_view bench_json, std::string &why, const Tables &tables) {
	auto impl = std::make_unique<Impl>();
	// (Stage 71) a lab's save (the debug panel's export) opens as it was saved; a bench, at its start
	const nlohmann::json head = nlohmann::json::parse(bench_json, nullptr, false);
	const std::string format = head.is_object() ? head.value("format", "") : "";
	const bool saved = format == "chem-save/2" || format == "chem-save/1"; // (Stage 177: /2, or an older /1)
	// (Stage 196) a resume point: its lab, then its screen's work
	const bool resumed = format == "chem-resume/1";
	if (resumed && !schema::check(head.dump(), "chem-resume/1", why)) {
		why = "not a resume point: " + why;
		return nullptr;
	}
	impl->lab.of = impl.get();
	std::string told; // (Stage 544) what of an older save the tables differ from
	impl->lab = resumed ? Lab::load(head.at("save").get<std::string>(), why, tables, &told) : saved ? Lab::load(bench_json, why, tables, &told) : Lab::open(bench_json, why, tables);
	if (!impl->lab) {
		return nullptr;
	}
	impl->bench = std::string(bench_json);
	if (resumed && !impl->set_screen_work(head.at("screen"), nullptr, why)) {
		return nullptr;
	}
	// (Stage 164) LAB_THREADED=1 in the environment: every screen of the process steps its lab on its thread, for
	// running the screen's own tests so (a measuring aid: a host asks with set_threaded)
	if (const char *asked = std::getenv("LAB_THREADED")) {
		impl->threaded = std::strcmp(asked, "1") == 0;
	}
	impl->refresh();
	impl->tell_hand(); // (Stage 1803) a game saved with the hand full opens with this screen's hand empty, before its first picture
	if (!resumed) {
		impl->show_as_made(); // (Stage 302)
		impl->vw = impl->opening_view(); // (Stage 290) what is placed, in view from the first frame
	}
	impl->sound_opening = impl->opening_view().scale; // (Stage 978) the ears at ears_m at its opening view (a resumed one's too)
	if (!told.empty()) {
		impl->message = told;
	}
	return std::unique_ptr<Ui>(new Ui(std::move(impl)));
}

int64_t Ui::pointer_presses() const {
	return impl_->pointer_presses;
}

void Ui::hand_rests(double seconds) {
	impl_->recorded("h", { seconds }); // (a screen replay rests where it was recorded)
	impl_->booknotes_rest(seconds);
	impl_->panels_slide(1e300); // (a jump: no frames between, its panels drawn where they settle)
}

void Ui::pointer(float x, float y, bool down, int mods) {
	if ((mods & Impl::MOD_KEYS) != 0) { // (Stage 1745) a replay of a key's press: it is the keys' again (replay_keys, read by press_by_keys(); recorded again below)
		const bool was = std::exchange(impl_->replay_keys, true); // (not kb_pressing: the names, badges and cards read that with the keys' focus, which a journal does not keep)
		pointer(x, y, down, mods & ~Impl::MOD_KEYS);
		impl_->replay_keys = was;
		return;
	}
	if (impl_->woken(down)) {
		return; // (Stage 1079) it woke the screen, no more
	}
	if (impl_->kept_for_later([this, x, y, down, mods, keys = impl_->kb_pressing, replay = impl_->replay_keys] { // (Stage 527)
			const bool was = std::exchange(impl_->kb_pressing, keys);
			const bool was_replay = std::exchange(impl_->replay_keys, replay);
			pointer(x, y, down, mods);
			impl_->replay_keys = was_replay;
			impl_->kb_pressing = was;
		})) {
		return;
	}
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	if (m.press_by_keys() && m.slot_card.open) {
		m.slot_card.open = false; // (Stage 1798: a press by the keys goes straight to its place: a second card the pointer rested under holds no neighbour from it)
		m.slot_pend_item = -1;
	}
	// (Stage 1559) the lab told what is in the hand as the pointer leaves it, in the pointers' own order (a pointer kept
	// for later, beside a running command, tells it when it is done), not by the frames between
	struct TellHand {
		Impl &m;
		~TellHand() { m.tell_hand(); }
	} tell_hand{ m };
	// (Stage 301, GAME_SPEC §13.20) a pair side by side: a point of the window; over a half, the same point of the screen
	// in that half, the half the pointer is over the one shown (its lab's face). The keys' presses give the screen's own
	// point, and are recorded so (MOD_SCREEN), as a replay gives them back
	const bool screen_given = (mods & Impl::MOD_SCREEN) != 0 || m.kb_pressing;
	mods &= ~Impl::MOD_SCREEN;
	const float rec_x = x, rec_y = y; // (recorded as given)
	const int rec_mods = mods | (m.pair_sides && screen_given ? Impl::MOD_SCREEN : 0) | (m.press_by_keys() ? Impl::MOD_KEYS : 0);
	if (m.pair_sides && !screen_given) {
		int k = 0;
		if (!m.window_to_half(x, y, k)) {
			m.recorded("p", { rec_x, rec_y, down ? 1.0 : 0.0, static_cast<double>(rec_mods) }); // (over the frame: nothing of either half)
			m.pointer_half = -1;
			m.down = down;
			return;
		}
		if (k != m.pointer_half) {
			m.pointer_half = k;
			m.show_ideal(k == 1);
		}
		m.pointer_sx = x;
		m.pointer_sy = y;
	}
	if (down && !m.down && !m.kb_pressing) {
		m.kb_shown = false; // (Stage 262: a pointer's press: the keyboard's ring away until a key moves it)
		++m.pointer_presses; // (Stage 288)
	}
	// (Stage 679) a panel opened or shut by where the pointer is, before anything takes it; over an open panel, a point of
	// its space (on a booknote, the screen's: a press there pins its panel)
	// (Stage 738) the pair's chips over everything: a point on one is theirs, not an open panel's under it (a person's way
	// to the menu about an element near Supplies crossed its booknote, and the press went to the cabinet)
	if (m.menu_opened.w > 0.0f && !down && !m.down) {
		// (Stage 779) the clock's menu, a panel of its own chosen there: where that panel lies under the menu's card, the
		// hand moved onto it shuts the menu (the panel is what it went for; not at the click's release, the choice's own).
		// Back on the pill, or the menu shut, as before
		if (Impl::booknote_rect(Impl::Drawer::Menu).has(x, y) || m.right_notes.hover != Impl::Drawer::Menu) {
			m.menu_opened = Rect{};
		} else if (m.menu_opened.has(x, y)) {
			if (m.right_notes.pinned != Impl::Drawer::Menu) {
				m.right_notes.hover = Impl::Drawer::None;
			}
			m.menu_opened = Rect{};
		}
	}
	m.label_leave(x, y); // (Stage 1246)
	const float unpanelled_x = x; // (Stage 779: a drag begun in a panel follows the screen's point when it leaves it)
	if (!down) {
		m.held_in_menu = false;
	}
	float names_x = x, names_y = y; // (Stage 1254) the names' cards are the screen's (the keys' press at a panel's name: its point there)
	m.from_panel(names_x, names_y);
	m.names_pointer(names_x, names_y);
	if (!((m.panel || m.hovering_chips()) && m.chip_at(x, y)) && !m.label_at(x, y)) {
		if (!(down && m.held_in_menu)) { // (Stage 779) a press begun in the clock's menu, held: the menu stays while it is dragged
			m.booknotes_hover(x, y);
		}
		m.to_panel(x, y, true); // (Stage 1191: the right button's details, still held, cover nothing: what lies under them is the press's)
	}
	if (m.tutor_rec) {
		m.tutor_rec->pointer(x, y, down, (mods & ModRight) != 0); // (Stage 234) named before the screen takes it
	}
	{
		const bool viewed = m.zoomed() && Impl::in_view(x, y); // (Stage 647: the hand's point, the room's wherever the view is)
		m.hand_px = viewed ? layout_x(m.vw, Impl::VIEW_ROOM, x) : x;
		m.hand_py = viewed ? layout_y(m.vw, Impl::VIEW_ROOM, y) : y;
	}
	[&] {
		if (m.mini_press(x, y, down)) {
			return; // (Stage 1124: the question of the window minimised takes every press while it stands, and records none)
		}
		if (m.spoil_press(x, y, down)) {
			return; // (Stage 1209: a spoilt bench's card takes every press while it stands, and records none)
		}
		if (m.keep_press(x, y, down)) {
			return; // (Stage 200: the closing question takes every press while it stands, and records none)
		}
		if (m.side_by && m.side_pointer(x, y, down)) { // (Stage 250) side by side: its own presses, none recorded
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		m.recorded("p", { rec_x, rec_y, down ? 1.0 : 0.0, static_cast<double>(rec_mods) }); // (Stage 200)
		// the experiments' list (Stage 78), the screen's own and never the room's view: while it is open it takes every
		// press, and its bar held follows the pointer until it is let go
		if (m.menu_scrolling) {
			m.down = down;
			m.px = x;
			m.py = y;
			if (down) {
				m.menu_scroll_to(y);
			} else {
				m.menu_scrolling = false;
			}
			return;
		}
		if (m.compare_sliding) { // (Stage 249) the comparison's moment held, until it is let go
			m.down = down;
			m.px = x;
			m.py = y;
			if (down) {
				m.compare_slide(x);
			} else {
				m.compare_sliding = false;
			}
			return;
		}
		if (m.menu && down && !m.down && m.menu_press(x, y)) {
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		if (m.shown_scene) {
			// a scene of the optics alone: a press on the experiments is theirs, every other its own
			const bool pressed = down && !m.down;
			m.down = down;
			m.px = x;
			m.py = y;
			if (pressed && m.menu_press(x, y)) {
				return;
			}
			if (m.shown_scene) {
				m.shown_scene->pointer(x, y, down);
			}
			return;
		}
		if (down && !m.down && m.drag < 0 && m.booknote_press(x, y)) { // (Stage 679) a booknote pressed: its panel pinned, or let go
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		if (down && !m.down && m.drag < 0 && m.next_press(x, y)) { // (Stage 1670) a solved puzzle's "next puzzle"
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		if (const Goal *again = down && !m.down && m.drag < 0 ? m.sort_again_shown() : nullptr; again != nullptr && m.sort_again_rect(*again).has(x, y) && !m.label_covered(Rect{ x, y, 1.0f, 1.0f })) { // (Stage 1825; Stage 1882: where a panel lies over it, the press is the panel's)
			m.spoil_release = true; // (the release that follows is this press's, not the fresh bench's)
			m.reset_bench();
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		if (down && !m.down && m.drag < 0 && m.goal_strip_press(x, y)) { // (Stage 1513) a goal's chip: Storage at its slot
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		m.mods = mods; // (the review: the press's own buttons, read by slot_card_press)
		if (down && !m.down && m.drag < 0 && !m.menu && (m.slot_card_press(names_x, names_y) || m.parts_card_press(names_x, names_y))) { // (Stage 1773) a compound on the second card: its page
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		// (Stage 1254, §13.26) a press on a name or its card pins the card; anywhere else lets the cards go and goes on
		if (down && !m.down && m.names_press(names_x, names_y, m.drag < 0 && !m.menu)) {
			m.down = down;
			m.px = x;
			m.py = y;
			return;
		}
		// over the room, a point of the view: where it is in the room's layout (Stage 42; at 1x, itself)
		const float screen_y = y; // (Stage 345: the pour bar is the screen's, unzoomed)
		const float screen_x = x; // (Stage 738: the chips are the screen's)
		// (Stage 779, inbox request 673: the cards, their bars and a burner's knobs are the screen's, unzoomed; a zoomed view's
		// pointer, taken for the room's layout, missed them all in the game, whose experiments open zoomed to fit)
		m.screen_px = screen_x;
		m.screen_py = screen_y;
		const bool of_room = m.room_at(x, y);
		if (m.zoomed() && of_room) {
			x = layout_x(m.vw, Impl::VIEW_ROOM, x);
			y = layout_y(m.vw, Impl::VIEW_ROOM, y);
		}
		if (!m.panel && m.tap_fill < 0) { // (Stage 1398: nor held under a tap)
			if (std::exchange(m.home_after, false) && m.hand_held && m.drag >= 0 && !m.pouring) {
				m.put_back(); // (Stage 1803) the chips shut with nothing chosen: where it was
			}
			m.hand_held = false; // (Stage 647: the panel closed)
		}
		const bool pressed = down && !m.down, released = !down && m.down;
		m.mods = mods;
		if (pressed) {
			m.press_x = x;
			m.press_y = y;
		}
		if (m.brushing) { // (Stage 360, GAME_SPEC §13.19) an area being drawn takes every press and let-go
			m.px = x;
			m.py = y;
			m.down = down;
			m.brush_pointer(x, y, pressed, released);
			return;
		}
		if (m.drag >= 0 && !m.carrying && down && (std::fabs(x - m.press_x) > 4 || std::fabs(y - m.press_y) > 4)) {
			m.moved = true; // a drag, not a click: a hand shakes a little
			if (!(mods & ModAny)) {
				// (Stage 1248; the user, 2026-12-24, q1182: "a drag carries too") pressed on an item and moved, it is carried as a
				// click carries it, and its release puts it down where it is let go: onto a vessel, what to pour asked
				if (!m.chosen(m.drag) || !m.carrying_group_of(m.drag)) {
					m.choose_only(m.drag);
				}
				m.carrying = true;
				m.putting_down = true;
			}
		}
		m.ptr_x = x;
		m.ptr_y = y;
		m.px = x + m.hold_ox; // (Stage 1745: the cup stays over its target while the pointer is on the faint pair)
		m.py = y + m.hold_oy;
		m.down = down;
		if (!down) {
			m.chips_hover(screen_x, screen_y, x, y); // (Stage 738) the pair's chips, under something carried
		}
		const float was_y = m.pointer_screen_y, was_x = m.pointer_screen_x;
		m.pointer_screen_y = screen_y;
		m.pointer_screen_x = screen_x;
		if (!m.pouring && m.faint_bars()) {
			m.faint_follow(); // (Stage 1757: the faint pair's nearest column by the pointer itself, as it moves: a press with no frame between, and a replay that draws none, take that side)
		}
		bool crossed = false; // (Stage 1678: across to the other column at one height; a sideways pixel within a column moves nothing, as before)
		if (m.pouring && m.tap_fill < 0 && m.bar_on) {
			crossed = m.side_follow(); // (Stage 1685: a pour's pairs cross at the centre line, with play)
		} else if (screen_x != was_x && (m.pouring || m.tap_fill >= 0) && m.bar_on) {
			for (const std::optional<Impl::Bar> &b : { m.pour_bar(), m.into_bar(), m.tap_bar() }) {
				const float rx = b ? b->left + Impl::BAR_W + Impl::BAR_SIDE_GAP : 0.0f, lo = rx - 0.5f * Impl::BAR_SIDE_GAP, hi = rx + Impl::BAR_W + 0.5f * Impl::BAR_SIDE_GAP;
				crossed = crossed || (b && ((was_x >= lo && was_x <= hi) != (screen_x >= lo && screen_x <= hi)));
			}
		}
		if ((m.pouring || m.tap_fill >= 0) && m.bar_on && down && (screen_y != was_y || crossed)) { // (Stage 1398: or a tap's fill)
			m.bar_follow(screen_y, crossed); // (Stage 345) a hand's pour: the bar's target at the pointer's height on the screen, as it moves
		}
		if (pressed) {
			const bool in_menu = m.drawer_in(x) == Impl::Drawer::Menu && m.right_notes.pinned != Impl::Drawer::Menu;
			const std::array<bool, 3> was{ m.notices_open, m.notebook_open, m.debug_open }; // (the experiments' list: the menu's own)
			m.held_in_menu = m.drawer_in(x) == Impl::Drawer::Menu;
			m.press_on_chip = false;
			m.press(x, y);
			if (m.lights_drag) {
				m.lights_from_x = unpanelled_x; // (Stage 779: the dimmer's drag measured on the screen, in its menu or out of it)
			}
			if (in_menu && !was[0] && m.notices_open) {
				m.menu_opened = NOTICES; // (Stage 779: the one the menu's card lies over; the notebook and debug open apart from it)
			} else if (in_menu && !was[1] && m.notebook_open) {
				m.menu_opened = NOTEBOOK;
			} else if (in_menu && !was[2] && m.debug_open) {
				m.menu_opened = DEBUG;
			}
		} else if (down) {
			if (m.storage_scrolling) {
				m.storage_scroll_to(x);
				return;
			}
			if (m.cabinet_scrolling) {
				m.cabinet_scroll_to(y);
			} else if (m.slider_drag) {
				m.slide(x);
			} else if (m.speed_drag) {
				m.set_speed(x);
			} else if (m.valve_drag >= 0 && m.knob_turning) {
				m.turn_knob(screen_x, screen_y); // (Stage 779: the screen's, as its card is)
			} else if (m.lights_drag) {
				m.lights_slide(unpanelled_x); // (Stage 1222; Stage 779: the screen's point, as its press's)
			} else if (m.valve_drag >= 0) {
				m.turn(x);
			} else if (m.plunging >= 0) {
				m.plunge(y);
			}
		} else if (released) {
			if (!m.chip_held.empty()) {
				m.chip_let_go(); // (Stage 738) a chip let go in time: a click
				return;
			}
			if (m.storage_scrolling) {
				m.storage_scrolling = false;
				return;
			}
			if (m.hit_open(Impl::Drawer::Tables).has(m.screen_px, m.screen_py) && !m.press_on_chip && !m.pouring && m.tap_fill < 0 &&
					(m.drag >= 0 || m.framing >= 0 || m.probing >= 0 || m.making >= 0 || m.wiring >= 0 || m.sensing >= 0 || m.draining >= 0)) {
				// (Stage 1712, the Judge's rule) a release over the open panel never reaches the bench under it: what was held goes back where it was taken
				// from (a supply is simply let go), no menu opens; decided here, in screen positions, before any tool of the bench sees the release
				if (m.carrying) {
					m.lands();
				}
				m.carrying = m.putting_down = false;
				m.drag = m.framing = m.probing = m.making = m.wiring = m.sensing = m.draining = -1;
				m.frame_in_hand = m.probe_in_hand = m.making_carried = m.line_in_hand = false;
				m.message = "the tables' panel is no place to set a thing down: it is back where it was";
				m.follow(); // (a supply's copy taken in at the press goes now, as the normal drop's)
				return;
			}
			if (m.cabinet_scrolling) {
				m.cabinet_scrolling = false;
			} else if (m.pressing_button >= 0) {
				// (Stage 608) a safety burner's button let go; (Stage 613) the keyboard's press latches it: held until pressed again
				const int at = m.pressing_button;
				m.pressing_button = -1;
				if (!m.kb_pressing) {
					m.act({ { "do", "button" }, { "burner", m.id(at) }, { "held", false } });
				}
			} else if (m.plunging >= 0) {
				// (Stage 79) the handle let go: the plunger free
				const int at = m.plunging;
				m.plunging = -1;
				m.act({ { "do", "plunger" }, { "item", m.id(at) }, { "free", true } });
			} else if (m.framing >= 0 && !m.frame_in_hand) {
				// a camera's frame (Stage 48): pressed and let go where it was, it is in hand, and the next press puts it
				// down; pressed and moved, it goes where the button is let go
				if (std::fabs(x - m.press_x) > 4 || std::fabs(y - m.press_y) > 4) {
					m.drop_frame(m.framing, x, y);
				} else {
					m.frame_in_hand = true;
				}
			} else if (m.probing >= 0 && !m.probe_in_hand) {
				// a probe (Stage 42): pressed and let go where it was, it is in hand, and the next press puts it down;
				// pressed and moved, it goes where the button is let go
				if (std::fabs(x - m.press_x) > 4 || std::fabs(y - m.press_y) > 4) {
					m.drop_probing(m.probing, x, y);
				} else {
					m.probe_in_hand = true;
				}
			} else if (m.making >= 0 && !m.making_carried && CABINET.has(x, y)) {
				// pressed and let go in the cabinet (Stage 34; Stage 241: its box there, the drawer's until then): the part
				// is in hand, as a supply taken is, and the next press puts it down. (Pressed and dragged out, it goes where
				// the button is let go.)
				m.making_carried = true;
			} else if (m.making >= 0) {
				const int kind = m.making;
				m.making = -1;
				m.making_carried = false;
				m.drop_making(kind, x, y);
			} else if ((m.wiring >= 0 || m.sensing >= 0 || m.draining >= 0) && !m.line_in_hand && std::fabs(x - m.press_x) <= 4 && std::fabs(y - m.press_y) <= 4) {
				// (Stage 278, GAME_SPEC §13.18; Stage 134 a click on the item until then) a handle pressed and let go where
				// it was: its line in hand, drawn to the pointer, until the next press ends it there
				m.line_in_hand = true;
			} else if (m.wiring >= 0) {
				const int from = m.wiring;
				m.wiring = -1;
				m.drop_wiring(from, x, y);
			} else if (m.sensing >= 0) {
				const int from = m.sensing;
				m.sensing = -1;
				m.drop_sensing(from, x, y);
			} else if (m.draining >= 0) {
				const int from = m.draining;
				m.draining = -1;
				m.drop_draining(from, x, y);
			} else if (m.drag >= 0 && m.carrying) {
				// carried (Stage 27): let go, a pour by hand turns back upright (Stage 31: the frames bring it back, and
				// it ends in the hand); a click puts it down, on its own place too
				if (m.pouring) {
				} else if (m.tap_fill >= 0) {
					m.end_tap_fill(); // (Stage 1398) let go under the tap: shut, and back to the hand
				} else if (m.putting_down) {
					m.putting_down = false;
					m.lands(); // (Stage 547)
					const int index = m.drag;
					const bool several = m.carrying_group();
					m.carrying = false;
					m.drag = -1;
					if (several && !m.own_place(index, x, y)) { // (Stage 102: a group put back on its own place, as one is: no move)
						m.drop_group(index, x, y);
					} else if (!several && !m.own_place(index, x, y)) {
						m.drop(index, x, y);
					}
				}
			} else if (m.drag >= 0 && m.moved) {
				m.lands(); // (Stage 547)
				m.drag = -1; // (with a modifier: the selection's gesture) a drag over an item moves nothing
			} else if (m.drag >= 0) {
				// a click on it picks it up, and chooses it (§13.1, Stage 27); with a modifier, adds it to the
				// selection, or takes it away
				if (mods & ModAny) {
					m.lands(); // (Stage 547)
					m.toggle(m.drag);
					m.drag = -1;
				} else {
					if (!m.chosen(m.drag) || !m.carrying_group_of(m.drag)) {
						m.choose_only(m.drag);
					}
					// (Stage 1199, GAME_SPEC §13.10) a clamped vessel is chosen, never picked up: it stays where it stands
					m.carrying = !m.view.items[static_cast<size_t>(m.drag)].clamped;
					m.drag = m.carrying ? m.drag : -1;
				}
			} else if (m.marquee) {
				if (std::fabs(x - m.press_x) > 3 || std::fabs(y - m.press_y) > 3) {
					m.take_marquee();
				} else if (!(mods & ModAny)) {
					m.choose_only(-1); // a click on nothing lets go of the selection
				}
			}
			m.marquee = false;
			if (!m.carrying) {
				m.drag = -1;
			}
			m.valve_drag = -1;
			m.knob_turning = false;
			m.slider_drag = false;
			m.speed_drag = false;
			m.lights_let_go(); // (Stage 1222: let go where it was pressed, a click)
		}
		if (!down) {
			const bool on_tables = m.on_tables(screen_x, screen_y); // (Stage 1714: resting on the tables' panel is on nothing under it)
			const int at = on_tables ? -1 : m.item_at(x, y);
			if (at >= 0) {
				m.hover = at;
			}
			m.hud_hover_follow(screen_x, screen_y, x, y); // (Stage 779: the cards the screen's, the room's things its layout's)
			m.hover_area = on_tables ? -1 : m.area_edge_at(x, y); // (Stage 360) an area's outline under the pointer
		}
		if (m.alongside.on) { // (Stage 527) the press gave a command that runs beside the frames: its end, once that has ended
			m.alongside.later.push_front({ [&m] {
				m.follow();
				if (m.tutor_rec) {
					m.tutor_rec->held(m.carrying);
				}
			}, 0.0 });
			return;
		}
		m.follow();
	}();
	if (m.tutor_rec && !m.alongside.on) {
		m.tutor_rec->held(m.carrying);
	}
}

namespace {

// (Stage 61) a picture's bytes as text, and back
const char *const BASE64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
std::string to_base64(const std::vector<uint8_t> &in) {
	std::string out;
	out.reserve((in.size() + 2) / 3 * 4);
	for (size_t i = 0; i < in.size(); i += 3) {
		const uint32_t n = (static_cast<uint32_t>(in[i]) << 16) | (i + 1 < in.size() ? static_cast<uint32_t>(in[i + 1]) << 8 : 0u) | (i + 2 < in.size() ? in[i + 2] : 0u);
		out += BASE64[(n >> 18) & 63];
		out += BASE64[(n >> 12) & 63];
		out += i + 1 < in.size() ? BASE64[(n >> 6) & 63] : '=';
		out += i + 2 < in.size() ? BASE64[n & 63] : '=';
	}
	return out;
}
bool from_base64(const std::string &in, std::vector<uint8_t> &out) {
	out.clear();
	uint32_t n = 0;
	int bits = 0;
	for (const char c : in) {
		if (c == '=') {
			break;
		}
		const char *at = std::strchr(BASE64, c);
		if (at == nullptr || c == 0) {
			return false;
		}
		n = (n << 6) | static_cast<uint32_t>(at - BASE64);
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			out.push_back(static_cast<uint8_t>((n >> bits) & 0xff));
		}
	}
	return true;
}

} // namespace

bool Ui::add_pictures(std::string_view text, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	json j;
	try {
		j = json::parse(text);
		if (!j.is_object() || j.value("format", "") != "chem-pictures/1") {
			why = "the pictures are not \"chem-pictures/1\"";
			return false;
		}
		if (j.value("renderer", "") != renderer_key()) {
			return true; // (Stage 86) another renderer's pictures (or a file older than the key): none is this one's
		}
		for (const json &p : j.at("pictures")) {
			Picture pic;
			pic.w = p.at("w").get<int>();
			pic.h = p.at("h").get<int>();
			if (!from_base64(p.at("rgb").get<std::string>(), pic.rgb) || pic.w <= 0 || pic.h <= 0 || pic.rgb.size() != static_cast<size_t>(pic.w) * static_cast<size_t>(pic.h) * 3) {
				why = "a picture's pixels are not its size";
				return false;
			}
			uint64_t h = 1469598103934665603ull;
			for (const uint8_t b : pic.rgb) {
				h = (h ^ b) * 1099511628211ull;
			}
			pic.hash = h;
			impl_->pictures[p.at("key").get<std::string>()] = std::move(pic);
		}
	} catch (const std::exception &e) {
		why = std::string("the pictures are malformed: ") + e.what();
		return false;
	}
	return true;
}

std::string Ui::pictures() {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	json list = json::array();
	for (const auto &[key, p] : impl_->pictures) {
		list.push_back({ { "key", key }, { "w", p.w }, { "h", p.h }, { "rgb", to_base64(p.rgb) } });
	}
	impl_->pictures_new = false;
	return json{ { "format", "chem-pictures/1" }, { "renderer", renderer_key() }, { "pictures", list } }.dump();
}

bool Ui::pictures_changed() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->pictures_new;
}

void Ui::capture_pictures() {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	if (m.capturing.valid()) {
		m.pictures[m.capturing_key] = m.capturing.get();
		m.pictures_new = true;
	}
	for (const ItemView &s : std::vector<ItemView>(m.view.supplies)) {
		if (m.pictures.find(m.picture_key(s)) == m.pictures.end()) {
			m.capture_one(s.id, true);
		}
	}
	for (int k = 0; k <= DRAWN_KINDS; ++k) { // (Stage 246) the parts' boxes
		if (m.pictures.find(m.part_picture_key(k)) == m.pictures.end()) {
			m.capture_one(Impl::part_entry(k), true);
		}
	}
}

std::string Ui::picture_keys() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	json list = json::array();
	for (const ItemView &s : impl_->view.supplies) {
		list.push_back({ { "id", s.id }, { "key", impl_->picture_key(s) } });
	}
	for (int k = 0; k <= DRAWN_KINDS; ++k) { // (Stage 246) the parts' boxes, by their entries' names (part:<kind>)
		list.push_back({ { "id", Impl::part_entry(k) }, { "key", impl_->part_picture_key(k) } });
	}
	return json{ { "format", "chem-picture-keys/1" }, { "renderer", renderer_key() }, { "supplies", list } }.dump();
}

bool Ui::capture_picture(const std::string &supply) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	for (const ItemView &s : std::vector<ItemView>(m.view.supplies)) {
		if (s.id == supply) {
			m.capture_one(s.id, true);
			return true;
		}
	}
	if (Impl::part_of_entry(supply) >= 0) { // (Stage 246) a part's box
		m.capture_one(supply, true);
		return true;
	}
	return false;
}

void Ui::set_capture_ahead(bool on) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->capture_ahead = on;
}

void Ui::record(std::string_view host) {
	Impl &m = *impl_;
	if (m.journal || !m.lab) {
		return;
	}
	m.collect();
	m.journal = std::make_unique<Journal>(host, *m.lab.held, m.player); // (Stage 238: the player's name)
	m.journal->set_digest_every(Impl::DIGEST_EVERY_TICKS);
	m.journal->opened(*m.lab.held, "open");
	m.journal->screen(m.screen_work().dump(), m.frame_debt().dump()); // (Stage 200: where a screen replay begins)
	m.lab.held->set_journal(m.journal.get());
	m.checkpointed = m.clock;
}

bool Ui::recording() const {
	return impl_->journal != nullptr;
}

std::string Ui::take_journal() {
	return impl_->journal ? impl_->journal->take() : std::string();
}

void Ui::mark_journal() {
	Impl &m = *impl_;
	if (m.journal) {
		m.collect();
		if (m.lab && !m.shown_scene) {
			m.journal->screen(m.screen_work().dump(), std::string_view()); // (Stage 243: how it stands at the end; the mark flushes here)
		}
		m.journal->mark(*m.lab.held);
	}
}

void Ui::frame(double seconds) {
	Impl &m = *impl_;
	m.budget_used_ms = 0.0; // (Stage 1673: what this frame's steps took of the budget)
	// (Stage 1673) the speed kept to is a ratio to the clock's speed: when a pour doubles the clock (or its end halves it) what was kept to
	// is rescaled with the pour's pace alone (not with the speed slider: held back at 600x and let to 1x, it is not "keeping 1/10x"),
	// so that the warning of a budget's hold-back does not flash at every pour
	const double pace = m.hand_working() ? m.dry_pace() * (m.legacy_pour ? 2.0 : 1.0) : 1.0; // (Stage 1754: no pace of a hand's pour, but a dry powder's: Impl::dry_pace)
	if (m.achieved_for > 0.0 && pace != m.achieved_for) {
		m.achieved *= pace / m.achieved_for;
	}
	m.achieved_for = pace;
	m.frame_log_said_s = std::max(0.0, m.frame_log_said_s - seconds); // (Stage 1653)
	if (m.sleep_frame(seconds)) {
		return; // (Stage 1079) asleep: nothing runs, the lab's clock stands
	}
	++m.frames_made; // (Stage 244)
	m.hud_hover_settle(); // (Stage 779) a pointer at rest: its card follows it with every frame, painted or not (a text player's)
	m.smell_frame(seconds); // (Stage 1992) the smell at the pointer, by the host's seconds
	if (!m.catching_up) {
		m.focus_follow(seconds); // (Stage 1749) the outlines ease with every frame, kept or not (SM1)
	}
	m.booknotes_rest(seconds); // (Stage 1326) a booknote rested on opens its panel, whatever the frame does after
	m.lights_ease(seconds); // (Stage 1222) the room's lights follow the dimmer
	if (m.beside_running()) { // (Stage 527) a command that runs the lab's time, beside the frames
		m.frame_beside(*this, seconds);
		return;
	}
	// (Stage 586) the last batch still with the thread, nothing on the screen moving by itself: this frame's time is that
	// batch's, and nothing waits (isopycnic's step outlasts a frame: every other frame waited some 10 ms for it)
	if (m.unwaited && m.threaded && m.in_flight && !m.alongside.on && !m.replaying && !m.side_by && m.lab && !m.shown_scene && !m.paused && m.clock_speed() == m.owed_speed && seconds > 0.0 && m.kept_s + seconds <= Impl::KEPT_MOST_S && m.at_rest() && !m.batch_done() && !m.view_owed.any()) { // (Stage 1669: a view that is owed is paid by a frame that runs, not kept)
		m.keep_frame(seconds);
		return;
	}
	m.collect(); // (Stage 164: the last frame's steps, if a thread ran them)
	if (m.lab && !m.shown_scene && m.seen().stamp() != m.viewed) {
		m.refresh(); // (Stage 547) the lab changed behind the screen: seen before the frame, its steps on a thread or not
	}
	m.tell_hand(); // (Stage 1559) the lab told what is in the hand (lift, set_down)
	m.sink_hold_frame(); // (Stage 1844)
	m.chip_hold_frame(); // (Stage 738) a chip held: a hand's pour
	m.chips_rest_frame(); // (Stage 738) the hand rested on an element: its chips
	m.hand_follow(); // (Stage 547) what begins to unfold does at this frame's clock
	m.supports_follow();
	m.compare_work(0.012); // (Stage 249) two runs compared: read a little each frame, about 12 ms of this machine's time
	if (m.side_by) {
		m.side_by->watch(seconds); // (Stage 250) side by side: their transport
	}
	m.say_settled(seconds); // (Stage 273) a focused reading said once it holds
	m.follow_signs(); // (Stage 1367) each vessel's reaction signs to its badges, faded
	m.names_follow(); // (Stage 1254) a name rested on opens its card; left, it goes
	m.pred_follow(); // (Stage 1404) the calculator's answer taken as it comes, its height eased
	m.meet_frame(); // (Stage 1277) what a handled vessel holds, met
	m.say_step(); // (Stage 685) and a tutorial's step as it comes
	m.ease_lists(seconds); // (Stage 1173) the notebook's log and chart scrolled, eased
	m.ease_next(seconds); // (Stage 1670) a solved puzzle's "next puzzle", faded in
	m.ease_goal_strip(seconds); // (Stage 1513) the goal strip's chips to their goals, eased
	m.ease_gear_hint(seconds); // (Stage 1713) the ring on a piece of gear a goal asks worn
	m.ease_held_back(seconds); // (Stage 1663) the line of what the lab held back of a command it took, eased
	// (Stage 186) a checkpoint every five minutes of the screen's clock, between frames; (Stage 200) at a quiet moment,
	// with what the frames owe: a screen replay seeks from it
	if (m.journal && m.lab && m.screen_due) {
		m.screen_due = false; // (Stage 243) a level placed: its screen's work, where the placing flushed the journal
		m.journal->screen(m.screen_work().dump(), std::string_view());
		m.left_step = m.left_state = -1;
	}
	if (m.journal && m.lab && m.clock - m.checkpointed >= m.checkpoint_seconds && m.quiet()) {
		m.checkpointed = m.clock;
		m.journal->checkpoint(*m.lab.held, m.screen_work().dump(), m.frame_debt().dump()); // (Stage 196: with the screen's work)
		if (m.replaying) {
			m.checkpoint_copy = m.lab->copy(); // (Stage 200: where a replay seeks to it from)
		}
	}
	if (m.shown_scene) { // a scene of the optics alone: no clock, no lab
		m.clock += seconds > 0.0 ? seconds : 0.0;
		m.framed(seconds, -1);
		return;
	}
	m.follow_pictures(); // (Stage 61)
	m.author_settle(); // (Stage 220) a gesture done while authoring: the file written from it, the lab opened from that
	m.record_follow(); // (Stage 234) a recording's playback, once its verdict is in
	m.test_follow(); // (Stage 237) the author's test: its verdict once in; stopped where its files changed
	m.mids.clear();
	m.steps_share = 1.0;
	if (m.pouring && m.drag >= 0 && seconds > 0.0) {
		// A pour by hand (Stage 27; Stage 31): to the pouring place, then tilting further while the button is held;
		// let go, upright again, then back to the hand, where it ends (Stage 174: its four moves, Impl::hand_frame)
		// (Stage 1673; the user, 2026-12-27, play note 8) a frame holds one turn of the hand, each
		// the turn a frame was (its lab seconds as before); the first by the lab as it stands, the next by the state carried
		// forward from the turn before (Impl::carry_ml), its command at its round's place among the frame's steps (`mids`): one batch,
		// one wait a frame. A frame whose plan has less to pour than its rounds mean to is one round, the rest of its ticks not run
		const int rounds = m.paused || !m.legacy_pour ? 1 : 2; // (Stage 1754: one turn a frame, but for a vessel with solid in it: Stage 1673's two)
		m.mid_rounds = rounds;
		const bool let_go_frame = (!m.down && m.prev_down) || (m.pour_next >= 0 && m.prev_next < 0); // (the first frame with the button up, or held over another vessel)
		m.carry_ml = 0.0;
		m.carry_flow = -1.0;
		for (int r = 0; r < rounds && m.pouring && m.drag >= 0; ++r) {
			if (r > 0) {
				const double flow_ml = m.turn_flow * m.turn_lab_s;
				const ItemView *held = m.drag < static_cast<int>(m.view.items.size()) ? &m.view.items[static_cast<size_t>(m.drag)] : nullptr;
				const double left = held != nullptr ? held->held_ml() - m.carry_ml - m.pour_to : 0.0; // (nothing left to pour: both rounds run, nothing pours in either)
				if (let_go_frame || (m.hand == Impl::Hand::Pours && left > 0.0 && left < 2.0 * flow_ml)) {
					m.steps_share = static_cast<double>(r) / rounds; // (the let-go's own frame, or a pour with less to pour than two rounds mean to: one at a time, as exact as ever; every other frame runs both)
					break;
				}
				m.carry_ml += flow_ml;
				m.carry_flow = m.turn_flow;
			}
			const double before = m.tilt;
			m.hand_frame(seconds / rounds);
			const bool planned = !m.legacy_pour && ((m.hand == Impl::Hand::Waits && m.wait_flow >= 0.0) || (m.hand == Impl::Hand::Pours && (m.turn_flow > 0.0 || m.plan_t0 >= 0.0))); // (its end is told too: flow 0 with the line) // (Stage 1754: the flow the plan means, which the lab moves over the lip)
			if (m.tilt != before || planned) {
				json pour = { { "do", "pour" }, { "from", m.id(m.drag) }, { "rate", m.tilt } };
				if (planned) {
					pour["flow"] = m.turn_flow;
				}
				if ((planned || m.hand == Impl::Hand::Waits) && m.pour_to > 0.0) {
					pour["keep"] = m.pour_to; // (the line: no step of the lab takes more than is above it; Stage 1754: told while it waits too, a wait that leaks takes no more than the line)
				}
				if (r == 0) {
					m.act(pour);
				} else {
					m.mids.push_back({ r, pour.dump() });
				}
			}
			if (!m.down) {
				m.pour_next = -1; // (Stage 1338: let go before it was back: nothing poured where the hand went)
			}
			if ((!m.down || m.pour_next >= 0) && !(m.tilt > 0.0) && !(m.eased > 0.0)) {
				// back in the hand; (Stage 1338) held over another vessel meanwhile: it pours there from the hand, if the hand
				// is over it still
				const int next = m.pour_next;
				for (const Impl::Mid &mid : m.mids) {
					m.act(json::parse(mid.text)); // (a turn queued for the steps is said before the unpour, which it would follow into a refusal)
				}
				m.mids.clear();
				m.stop_pouring();
				if (next >= 0 && m.down && m.item_at(m.px, m.py, m.drag, true) == next && m.pours_into(m.drag, next)) {
					m.begin_pour(next);
				}
			}
		}
		m.carry_ml = 0.0;
		m.carry_flow = -1.0;
	}
	m.prev_down = m.down;
	m.prev_next = m.pour_next;
	m.tap_fill_frame(seconds); // (Stage 1398)
	m.tap_stand_frame(seconds); // (Stage 1400)
	m.shake_frame(seconds); // (Stage 560)
	int64_t cut = -1; // (Stage 200) the ticks run, where the frame was cut short of what it owed
	if ((m.paused || m.lab->failed() || m.held()) && seconds > 0.0) {
		m.paused_s += seconds; // (Stage 764) the lab standing: what changed at once eases by the screen's time
	}
	if (!m.paused && !m.lab->failed() && seconds > 0.0) {
		// (Stage 117, GAME_SPEC §3, The step's length) the frame's span of the clock at its speed, in steps the lab
		// chooses (Lab::run), each no longer than a frame's span at the speed (1/60 s at 1x; slowed, the speed's share of
		// it, so a frame takes a step at any slowing), and taken whole: the steps are the same however the frames fall
		// (D1), what a frame overran owed back. What the budget leaves is owed, a frame's worth at most.
		const double speed = m.clock_speed();
		const int64_t longest = std::max<int64_t>(1, std::llround(speed * static_cast<double>(STEP_TICKS)));
		const double asked = seconds * m.steps_share * speed * TICKS_PER_SECOND; // (Stage 1673: a pour's frame near its mark runs one round of it)
		if (speed != m.owed_speed) { // what is owed (or overrun) is the speed's that ran it
			m.owed = 0.0;
			m.owed_speed = speed;
		}
		m.owed += asked;
		if (m.pouring && m.hand == Impl::Hand::Pours) { // (Stage 1754; the user: 1x or lower while pouring) a hitch is repaid by one step (1/240 s) the next frame at most, the rest dropped: the pour is then slower
			m.owed = std::min(m.owed, asked + static_cast<double>(STEP_TICKS / 4));
		}
		// (Stage 200) a replay's frame that was cut short runs the ticks it ran
		m.mid_ticks = static_cast<int64_t>(std::floor(m.owed + 1e-3)); // (Stage 1673: a later turn's place is of the ticks owed, not of those a cut frame ran: the replay's too)
		const auto owed = std::min(m.mid_ticks, m.replay_cut >= 0 ? m.replay_cut : INT64_MAX); // (a frame of 1/60 s at 1x: a million ticks, however rounded)
		if (m.threaded) {
			// (Stage 164) the steps asked of the stepping thread: collected, with what the screen makes of them, at the
			// next thing asked of the screen. The picture made meanwhile is of the lab as these steps began: its view
			// made again first where the lab was changed behind the screen (a command given to lab() itself)
			if (m.seen().stamp() != m.viewed) {
				m.refresh();
			}
			m.frame_threaded(owed, longest, asked, seconds);
			m.clock += seconds;
			m.view_owed_pay(); // (Stage 1669) what the view owes is paid here too: the Godot host's frames all come this way
			if (!m.in_flight) {
				m.refresh();
				m.follow();
			}
			return;
		}
		std::string why;
		bool ok = true, first = true, stopped = false;
		int64_t done = 0, steps = 0;
		// (Stage 1673) a clock read that throws among the steps (the host catches it and goes on): what ran is taken off what is owed as at the frame's
		// end, so the lab time of the frame is neither lost nor run again
		struct Settle {
			std::remove_reference_t<decltype(m)> &screen;
			const int64_t &ran;
			double asked;
			int unwinding = std::uncaught_exceptions();
			~Settle() {
				if (std::uncaught_exceptions() > unwinding) {
					screen.owed = std::min(screen.owed - static_cast<double>(ran), std::max(asked, 1.0));
				}
			}
		} settle{ m, done, asked };
		// one step of every frame against every invariant; all of them when asked; and the lab stops at the end of
		// a step in which an alarm rang (§13.3)
		const auto run = [&](int64_t ticks, int64_t most) {
			const int64_t before = m.lab->step();
			int64_t ran = 0;
			m.lab->set_checking(first || m.check_every_step);
			Lab::RunOptions o;
			o.stop_on_ring = true;
			o.longest = longest;
			o.whole = true;
			o.most_steps = first && !m.check_every_step ? 1 : std::max<int64_t>(most, 1);
			if (m.tutorial) {
				o.until = m.tutorial->watches(); // (Stage 404) a wait ends where what it waits for is met
			}
			ok = m.lab->run(ticks, why, o, &ran);
			m.lab->set_checking(false);
			first = false;
			done += ran;
			steps += m.lab->step() - before;
			if (ok && m.lab->rang()) {
				stopped = true;
				m.ring();
			}
		};
		// Under a budget (Stage 36) the steps are run in pieces, each as many as the time left is likely to hold at
		// what the steps so far have cost, until it is spent: at least one step a frame. With none, no more than
		// 1200 steps a frame (beyond them the clock runs slow, never the picture)
		const double start = m.budget_ms > 0.0 ? m.clock_ms() : 0.0;
		const auto spent = [&] { return m.budget_ms > 0.0 ? m.clock_ms() - start >= m.budget_ms : steps >= 1200; };
		const auto fits = [&]() -> int64_t {
			if (!(m.budget_ms > 0.0)) {
				return 1200 - steps;
			}
			// as many steps as the time left holds at what the steps so far cost; eight at most until nine have run
			// (the first, checked, says too much of a step's cost: Stage 39)
			const double each = std::max((m.clock_ms() - start) / static_cast<double>(std::max<int64_t>(steps, 1)), 1e-6);
			return std::clamp<int64_t>(static_cast<int64_t>((m.budget_ms - (m.clock_ms() - start)) / each), 1, steps < 9 ? 8 : 1 << 20);
		};
		// (Stage 1673) a pour's later turns, each said to the lab where its round begins among the steps: the steps run to it first
		size_t next = 0;
		const auto at = [&](size_t k) { return m.mid_ticks * m.mids[k].round / m.mid_rounds; };
		const auto fire = [&](bool all) {
			while (next < m.mids.size() && (all || done >= at(next))) {
				std::string said;
				if (!m.lab->command(m.mids[next++].text, said) && !said.empty()) {
					why = said;
					ok = false;
				}
			}
		};
		const auto bound = [&] { fire(false); return next < m.mids.size() ? std::min(owed, at(next)) : owed; };
		if (!m.tutorial) {
			while (ok && done < owed && !stopped && !(done > 0 && spent())) {
				run(bound() - done, fits());
			}
		} else {
			// a tutorial's clock stands while its step asks for a gesture (§13.2): the lab advances a second at a time,
			// and stops in the second where a wait ends
			while (ok && done < owed && !m.held() && !m.paused && !stopped && !(done > 0 && spent())) {
				run(std::min(bound() - done, static_cast<int64_t>(TICKS_PER_SECOND)), fits());
				m.refresh();
				m.follow();
			}
		}
		fire(true); // (what the frame's budget did not reach: the lab has it still, for the next frame's steps)
		if (m.budget_ms > 0.0) {
			m.budget_used_ms += m.clock_ms() - start; // (Stage 1673: what the frame's steps took of its budget)
		}
		// what was not run is carried, no more than one frame's worth (beyond it the clock runs slow); what a whole step
		// overran, owed back
		const double rest = m.owed - static_cast<double>(done), kept_cap = std::max(asked, 1.0);
		m.lab_kept = asked > 0.0 && rest > kept_cap + 1.5 ? std::max(1.0 - (rest - kept_cap) / asked, 0.0) : 1.0; // (Stage 1754) what the lab dropped of the time it was asked (what a whole step overran is carried, not lost): a hand's plan counts what it ran
		m.owed = std::min(rest, kept_cap);
		if (stopped) {
			m.owed = std::min(m.owed, 0.0); // (stopped by an alarm: the frame's rest is not owed)
		}
		if (m.replay_cut == 0) {
			m.owed = std::min(m.owed, 0.0); // (Stage 527: a frame of no steps, drawn while a command ran the lab's time, owes none)
		}
		m.achieved = 0.9 * m.achieved + 0.1 * (static_cast<double>(done) / TICKS_PER_SECOND / seconds);
		if (m.held() || m.paused) {
			m.owed = 0.0;
		}
		if (!ok) {
			m.message = why;
		}
		// (Stage 1663) what the lab HELD BACK of a command it took is picked up in refresh_face(), where the view is
		// already made and where the threaded and unthreaded ways both pass. It was here at first, after the
		// `if (m.threaded) { ...; return; }` above -- so it never ran in the real game, the Godot host putting the
		// lab on its own thread, while lab_tests, which run unthreaded, passed. Watch found that by reading.
		cut = ok && !stopped && (done < owed || m.replay_cut == 0) ? done : -1;
	} else if (m.paused) {
		m.achieved = 0.0;
	}
	m.clock += seconds > 0.0 ? seconds : 0.0;
	m.view_owed_pay(); // (Stage 1669) the screen's clock, not the lab's
	m.refresh();
	m.follow();
	m.framed(seconds, cut); // (Stage 200)
}

std::string Ui::take_export() {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	std::string out;
	out.swap(impl_->exported);
	return out;
}

std::string Ui::take_report() {
	if (!impl_->report_asked) {
		return {};
	}
	impl_->report_asked = false;
	return resume_point();
}

void Ui::report_written(std::string_view folder, std::string_view why) {
	impl_->frame_log_said = why.empty() ? "situation saved: " + std::string(folder) : "situation not saved: " + std::string(why); // (the corner the frame log's file is said in)
	impl_->frame_log_said_s = 8.0;
}

std::vector<exports::File> Ui::exports() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->make_exports();
}

std::vector<exports::File> Ui::take_exports() {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	std::vector<exports::File> out;
	out.swap(impl_->asked_exports);
	return out;
}

const DrawList &Ui::draw() {
	const DrawList &list = drawn_list();
	if (std::string fault = impl_->drawable_told ? std::string() : check_DL1(list); !fault.empty()) { // (Stage 1778, §18 DL1)
		impl_->drawable_told = true; // (once a screen: a fault drawn stands for many frames)
		tell_drawable_fault(fault);
	}
	return list;
}

const DrawList &Ui::drawn_list() {
	Impl &m = *impl_;
	if (m.face_parent != nullptr) { // (Stage 301) a half of a pair side by side: its screen's draw, its face swapped in
		const Impl::Painting painting(*m.face_parent);
		return m.face_parent->onto_screen(m.face_parent->draw_face(m.face_k, m.flat)); // (Stage 679)
	}
	const Impl::Painting painting(m); // (Stage 164: the view stands while it is painted)
	if (m.side_by) {
		m.paint_side(); // (Stage 250) the frame around two replays' screens, which the host paints
		return m.list;
	}
	if (m.pair_sides) { // (Stage 301) the frame around a pair's two halves, which the host paints (the faces keep `list`)
		std::swap(m.list, m.sides_list);
		m.paint_sides();
		std::swap(m.list, m.sides_list);
		return m.sides_list;
	}
	m.draw_lab();
	m.onto_screen(m.list); // (Stage 679: the panels where they are open)
	m.paint_sleep(m.shown_list); // (Stage 1079) and the veil of sleep over it all
	return m.shown_list;
}

void Ui::Impl::draw_lab() {
	Impl &m = *this;
	m.name_spots.clear(); // (Stage 1254) the names as this frame paints them
	m.tutor_plain.clear();
	if (m.shown_scene) {
		// the scene's own picture, and over it the experiments' button and list
		m.list = m.shown_scene->draw();
		m.paint_menu();
		m.paint_replay(); // (Stage 200)
		m.paint_keep();
		m.paint_minimised(); // (Stage 1124)
		m.paint_preparing(); // (Stage 197)
		m.paint_frame_log(); // (Stage 1653)
		m.paint_focus(); // (Stage 262)
		return;
	}
	if (m.flat && m.flat_composed != m.frames_made) { // (Stage 244) no pass: the room composed here (the probes read), once a frame
		m.compose();
		m.flat_composed = m.frames_made;
	}
	m.paint();
	m.rays_flat_count = 0;
	m.flat_painted.clear();
	if (m.flat) {
		m.paint_flat();
	} else if (m.rays_unready()) { // (Stage 349) the pass leaves its rectangles plain: their bodies flat over it
		m.paint_flat(true);
	}
	m.paint_spoilt(); // (Stage 1209)
	m.paint_shown_text(); // (Stage 1240)
	m.paint_name_cards(); // (Stage 1254) the names' cards, over the panels
	m.paint_smell(); // (Stage 1992)
	m.forget_glows(); // (Stage 1846)
	m.paint_preview(); // (Stage 1691) a page's preview, over them
	m.paint_minimised(); // (Stage 1124)
	m.paint_preparing(); // (Stage 197)
	m.paint_frame_log(); // (Stage 1653)
	m.paint_focus(); // (Stage 262: over everything)
}

std::vector<FallingDrop> Ui::falling_drops() const {
	const Impl &m = *impl_;
	std::vector<FallingDrop> out = m.falls;
	for (FallingDrop &d : out) {
		if (m.in_view(d.x, d.y)) {
			const float k = m.sx(d.x + 1.0f) - m.sx(d.x);
			d.x = m.sx(d.x), d.y = m.sy(d.y), d.tail_x = m.sx(d.tail_x), d.tail_y = m.sy(d.tail_y);
			d.r *= k;
		}
	}
	return out;
}

std::size_t Ui::focus_rings_made() const {
	return impl_->focus_rings_made;
}

float Ui::joined_level_most() const {
	float most = 0.0f;
	for (const auto &[i, level] : impl_->joined_level) {
		most = std::max(most, level);
	}
	return most;
}

std::size_t Ui::focus_mask_cells() const {
	return impl_->focus_mask_cells;
}

const OpticsScene &Ui::optics() {
	if (impl_->face_parent != nullptr) { // (Stage 301) a half's: its screen's scene, its face swapped in
		const Impl::Painting painting(*impl_->face_parent);
		return impl_->face_parent->optics_face(impl_->face_k, impl_->flat);
	}
	const Impl::Painting painting(*impl_); // (Stage 164: the view stands while the scene is made of it)
	if (impl_->side_by || impl_->pair_sides) {
		static const OpticsScene none; // (Stage 250: the two screens' passes are theirs; Stage 301: a pair's halves')
		return none;
	}
	if (impl_->shown_scene) {
		return impl_->shown_scene->optics();
	}
	impl_->compose();
	optics_leave_out(impl_->scene, impl_->covers()); // (Stage 549)
	return impl_->scene;
}

const OpticsScene &Ui::optics_now() {
	const OpticsScene &made = optics();
	Impl &m = *impl_;
	if (m.face_parent != nullptr || m.side_by || m.pair_sides || m.shown_scene || m.flat || !m.view_moving()) {
		return made;
	}
	const Impl::Painting painting(m);
	OpticsScene kept = m.scene;
	const View at = m.composed_at;
	const std::vector<OpticsBody> flat_kept = m.flat_bodies;
	m.compose_now = true;
	m.compose();
	m.compose_now = false;
	optics_leave_out(m.scene, m.covers());
	m.scene_now = std::move(m.scene);
	m.scene = std::move(kept);
	m.composed_at = at;
	m.flat_bodies = flat_kept;
	return m.scene_now;
}

Lab &Ui::lab() {
	return *impl_->lab; // (collected first: Impl::Held)
}

const Spectrometer *Ui::probe(std::string_view viewer) const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	const auto found = impl_->viewers.find(std::string(viewer));
	return found == impl_->viewers.end() ? nullptr : &found->second.probe;
}

const Picture *Ui::screen(std::string_view viewer) const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	const auto found = impl_->viewers.find(std::string(viewer));
	return found == impl_->viewers.end() || !found->second.plotted ? nullptr : &found->second.picture;
}

bool Ui::tutor(std::string_view tutorial_json, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	Limits more;
	if (!limits_of(json::parse(tutorial_json, nullptr, false), more, why)) {
		why = "the tutorial's " + why;
		return false;
	}
	if (strictest(more, m.lab_view.limits) != m.lab_view.limits) {
		// (Stage 214, GAME_SPEC §13.10) a tutorial that limits more than its bench: the bench opened again under them
		const std::string text = bench_limited(m.bench, more, why);
		std::unique_ptr<Lab> again = text.empty() ? nullptr : Lab::open(text, why, m.lab->tables());
		if (!again) {
			why = "the tutorial's limits: its bench cannot be opened again under them: " + why;
			return false;
		}
		m.bench = text;
		m.begin(std::move(again), "choose");
	}
	std::unique_ptr<Tutorial> t = Tutorial::open(tutorial_json, m.view, why);
	if (!t) {
		return false;
	}
	m.tutorial = std::move(t);
	m.clear_report(); // (Stage 54)
	m.tutorial_json = std::string(tutorial_json);
	m.shown_k = m.shown_now();
	m.follow();
	return true;
}

void Ui::set_flat(bool flat) {
	impl_->flat = flat;
	impl_->flat_composed = ~0ull;
	if (!flat) {
		impl_->flat_bodies.clear();
	}
}

bool Ui::flat() const {
	return impl_->flat;
}

void Ui::set_passes_ready(bool rays, bool groups) {
	impl_->rays_ready = rays;
	impl_->groups_ready = groups;
	if (rays && groups && !impl_->flat) {
		impl_->flat_bodies.clear();
	}
}

int32_t Ui::rays_flat() const {
	return impl_->rays_flat_count;
}

const std::vector<int32_t> &Ui::flat_painted() const {
	return impl_->flat_painted;
}

// (Stage 349) as the host's pass decides that its rectangles are left to the screen's pass (OpticsCompute::run's
// `plain`): any rectangle whose passes are not ready, with groups where a body stands in another and it may reach one
bool Ui::Impl::rays_unready() const {
	if (flat || (rays_ready && groups_ready)) {
		return false;
	}
	for (size_t i = 0; i < scene.rectangle_bodies.size(); ++i) {
		const bool grouped = scene.groups && i < scene.rectangle_groups.size() && scene.rectangle_groups[i] != 0;
		if (!(grouped ? groups_ready : rays_ready)) {
			return true;
		}
	}
	return false;
}

void Ui::set_preparing(int32_t ready, int32_t total) {
	impl_->preparing_ready = std::max<int32_t>(0, ready);
	impl_->preparing_total = std::max<int32_t>(0, total);
}

void Ui::set_strict(bool strict) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->strict = strict;
}

bool Ui::strict() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->strict;
}

bool Ui::clock_held() const {
	impl_->collect();
	return impl_->held();
}

std::optional<doc::Document> Ui::trust_page(std::string_view id, std::string &why) const {
	const Impl &m = *impl_;
	if (m.trust_data.simplifications.empty()) {
		why = "the catalogue was given without data/simplifications.json";
		return std::nullopt;
	}
	for (const Impl::Experiment &e : m.catalogue) {
		if (e.id == id) {
			trust::Experiment x{ e.id, e.title, e.summary, e.bench, e.tutorial, e.scene, e.bench_path, e.tutorial_path };
			doc::Document d;
			if (!trust::page(x, m.trust_data, m.lab.held->tables(), d, why)) {
				return std::nullopt;
			}
			return d;
		}
	}
	why = "no experiment " + std::string(id) + " in the catalogue";
	return std::nullopt;
}

// (Stage 41; Stage 220: the game's or the author's own) a catalogue's entries, each opened: one that cannot be is
// refused, and the catalogue with it
bool Ui::Impl::parse_catalogue(const json &doc, bool own, const std::function<std::optional<std::string>(const std::string &)> &read, std::vector<Experiment> &out, std::string &why) {
	Impl &m = *this;
	for (const json &e : doc["experiments"]) {
		if (!e.is_object() || !e.contains("id") || !e["id"].is_string() || !e.contains("title") || !e["title"].is_string() || (!e.contains("bench") && !e.contains("scene"))) {
			why = "experiments: each needs an id, a title and its bench (or its scene)";
			return false;
		}
		Impl::Experiment x;
		x.yours = own;
		x.id = e["id"].get<std::string>();
		x.title = e["title"].get<std::string>();
		x.summary = e.value("summary", "");
		// (Stage 78) what the list's search matches: its id, title and summary, and its keywords if it has any
		for (const std::string &t : { x.id, x.title, x.summary }) {
			for (std::string &w : lab::search::words(t)) {
				x.words.push_back(std::move(w));
			}
		}
		if (e.contains("keywords")) {
			if (!e["keywords"].is_array()) {
				why = "experiment " + x.id + ": its keywords are a list of words";
				return false;
			}
			for (const json &k : e["keywords"]) {
				if (!k.is_string()) {
					why = "experiment " + x.id + ": its keywords are a list of words";
					return false;
				}
				for (std::string &w : lab::search::words(k.get<std::string>())) {
					x.words.push_back(std::move(w));
				}
			}
		}
		// a bench or a tutorial inlined, or its path, read by the host's `read`
		const auto text_of_entry = [&](const json &v, std::string &out) {
			if (v.is_object()) {
				out = v.dump();
				return true;
			}
			if (!v.is_string() || !read) {
				why = "experiment " + x.id + ": a bench or a tutorial is inlined, or a path a reader is given for";
				return false;
			}
			const std::optional<std::string> text = read(v.get<std::string>());
			if (!text) {
				why = "experiment " + x.id + ": cannot read " + v.get<std::string>();
				return false;
			}
			out = *text;
			return true;
		};
		if (e.contains("scene")) {
			// a scene of the optics alone (Stage 47): the prism and the grating; (Stage 96) glass tubing
			if (!e["scene"].is_string() || (e["scene"].get<std::string>() != "prism" && e["scene"].get<std::string>() != "tubes") || e.contains("bench") || e.contains("tutorial")) {
				why = "experiment " + x.id + ": a scene is \"prism\" or \"tubes\", with no bench and no tutorial";
				return false;
			}
			x.scene = e["scene"].get<std::string>();
		} else if (!text_of_entry(e["bench"], x.bench) || (e.contains("tutorial") && !e["tutorial"].is_null() && !text_of_entry(e["tutorial"], x.tutorial))) {
			return false;
		} else {
			x.bench_path = e["bench"].is_string() ? e["bench"].get<std::string>() : std::string(); // (Stage 223)
			x.tutorial_path = e.contains("tutorial") && e["tutorial"].is_string() ? e["tutorial"].get<std::string>() : std::string();
		}
		for (const Impl::Experiment &y : out) {
			if (y.id == x.id) {
				why = "experiments: two are named " + x.id;
				return false;
			}
		}
		// (Stage 1174, §13.7 Puzzles) a puzzle's kind, section, hints and walk-through (the schema checked their forms)
		x.kind = e.value("kind", "");
		x.section = e.value("section", "");
		x.explain = e.value("explain", "");
		// (Stage 1365) its number in the walk-throughs; (Stage 1648, the user 2026-12-27: "the index should be the actual index along
		// the sequence") only the docs' label now: the screen numbers a puzzle by its place in the list (Ui::puzzles), so none is
		// skipped and none is lettered
		if (e.contains("number")) {
			// (Stage 1470) or digits and one lower-case letter ("19a"): a puzzle put between two, in the docs
			std::string n = e.at("number").is_string() ? e.at("number").get<std::string>() : std::to_string(e.at("number").get<int64_t>());
			const bool lettered = n.size() >= 2 && n.back() >= 'a' && n.back() <= 'z';
			if (n.empty() || !std::all_of(n.begin(), n.end() - (lettered ? 1 : 0), [](char c) { return c >= '0' && c <= '9'; }) || (e.at("number").is_string() && !lettered)) {
				why = "experiment " + x.id + ": a number is a whole number, or its digits and one lower-case letter (\"19a\")";
				return false;
			}
		}
		for (const json &h : e.value("hints", json::array())) {
			x.hints.push_back(h.get<std::string>());
		}
		// each is opened now: a catalogue with one that cannot be is refused whole
		if (!x.scene.empty()) {
			out.push_back(std::move(x));
			continue;
		}
		// (Stage 214, GAME_SPEC §13.10) the entry's and its tutorial's limits joined into its bench, the strictest held by
		// the lab it opens
		x.entry = e; // (Stage 245)
		x.bench_file = x.bench;
		x.bench = entry_bench(e, x.bench, x.tutorial, why);
		if (x.bench.empty()) {
			why = "experiment " + x.id + ": " + why;
			return false;
		}
		std::unique_ptr<Lab> trial_lab = Lab::open(x.bench, why, m.lab->tables()); // (Stage 148: on the screen's lab's tables)
		if (!trial_lab) {
			why = "experiment " + x.id + ": " + why;
			return false;
		}
		if (!x.tutorial.empty() && !Tutorial::open(x.tutorial, trial_lab->view(), why)) {
			why = "experiment " + x.id + ": " + why;
			return false;
		}
		x.sha256 = level_sha256(x.bench, x.tutorial); // (Stage 236, §13.12)
		if (!x.section.empty()) { // (Stage 1860) a puzzle is found by what stands on its bench, but for what it keeps secret
			const LabView &bench_view = trial_lab->view();
			x.holds = lab::search::bench_words(json::parse(x.bench), bench_view.limits, table_of(bench_view.table));
		}
		if (e.contains("from")) {
			x.from_id = e["from"].value("id", "");
			x.from_sha256 = e["from"].value("sha256", "");
		}
		out.push_back(std::move(x));
	}
	return true;
}

// (Stage 1174, GAME_SPEC §13.7 Puzzles; puzzle system 1) the puzzles' catalogue: its own list, every entry a puzzle of a
// kind in one of its sections, each opened as an experiment is
bool Ui::puzzles(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	const json doc = json::parse(catalogue_json, nullptr, false);
	if (doc.is_discarded() || !doc.is_object() || doc.value("format", "") != "chem-experiments/1" || !doc.contains("experiments") ||
			!doc.at("experiments").is_array() || doc.at("experiments").empty() || !doc.contains("sections")) {
		why = "puzzles: not a chem-experiments/1 catalogue with its sections and a list of puzzles";
		return false;
	}
	if (!schema::check(doc, *schema::table("chem-experiments/1"), why)) {
		why = "puzzles: " + why;
		return false;
	}
	std::vector<SectionView> sections;
	for (const json &s : doc.at("sections")) {
		SectionView v{ s.at("id").get<std::string>(), s.at("title").get<std::string>(), s.value("summary", ""), s.value("explain", "") };
		if (std::any_of(sections.begin(), sections.end(), [&](const SectionView &o) { return o.id == v.id; })) {
			why = "puzzles: two sections are named " + v.id;
			return false;
		}
		sections.push_back(std::move(v));
	}
	std::vector<Impl::Experiment> out;
	if (!m.parse_catalogue(doc, false, read, out, why)) {
		why = "puzzles: " + why;
		return false;
	}
	for (const Impl::Experiment &x : out) {
		if (x.kind.empty() || std::none_of(sections.begin(), sections.end(), [&](const SectionView &o) { return o.id == x.section; })) {
			why = "puzzles: puzzle " + x.id + " has a \"kind\" and a \"section\" the catalogue has";
			return false;
		}
	}
	for (Impl::Experiment &x : out) { // (Stage 1860) and by its section's title
		for (const SectionView &s : sections) {
			if (s.id == x.section) {
				const std::vector<std::string> title = lab::search::words(s.title);
				x.words.insert(x.words.end(), title.begin(), title.end());
			}
		}
	}
	int place = 0;
	for (Impl::Experiment &x : out) {
		x.puzzle = true; // (Stage 1180)
		x.title = std::to_string(++place) + ". " + x.title; // (Stage 1648) its place in the sequence, kept so by the list itself
	}
	m.puzzles = std::move(out);
	m.sections = std::move(sections);
	m.join_catalogue(); // (Stage 1180) the list's: in their own, after the experiments
	return true;
}

std::vector<SectionView> Ui::sections() const {
	return impl_->sections;
}

std::vector<PuzzleView> Ui::puzzle_list() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	std::vector<PuzzleView> out;
	for (const Impl::Experiment &x : impl_->puzzles) {
		out.push_back(PuzzleView{ x.id, x.title, x.summary, x.kind, x.section, x.hints, x.explain, impl_->done.count(x.id) > 0 });
		const auto k = std::find_if(impl_->catalogue.begin(), impl_->catalogue.end(), [&](const Impl::Experiment &c) { return c.puzzle && c.id == x.id; });
		out.back().open = k == impl_->catalogue.end() || impl_->puzzle_lock(static_cast<int>(k - impl_->catalogue.begin())).empty(); // (Stage 1435)
	}
	return out;
}

// (Stage 220) the game's catalogue and then the author's, but for an authored entry the game's names already
void Ui::Impl::join_catalogue() {
	catalogue = builtin;
	for (const Experiment &e : yours) {
		if (std::none_of(builtin.begin(), builtin.end(), [&](const Experiment &b) { return b.id == e.id; })) {
			catalogue.push_back(e);
		}
	}
	for (const auto &[name, levels] : packed) { // (Stage 245) then each pack's, in its name's order
		catalogue.insert(catalogue.end(), levels.begin(), levels.end());
	}
	catalogue.insert(catalogue.end(), puzzles.begin(), puzzles.end()); // (Stage 1180) the puzzles' own list
	set_menu(false);
	shown_k = shown_now();
}

bool Ui::experiments(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	const json doc = json::parse(catalogue_json, nullptr, false);
	if (doc.is_discarded() || !doc.is_object() || !doc.contains("format") || doc.at("format") != "chem-experiments/1" || !doc.contains("experiments") ||
			!doc["experiments"].is_array() || doc["experiments"].empty()) {
		why = "experiments: not a chem-experiments/1 catalogue with a list of experiments";
		return false;
	}
	// (Stage 143, GAME_SPEC §13.8) of its format, or refused before anything of it is read
	if (!schema::check(doc, *schema::table("chem-experiments/1"), why)) {
		why = "experiments: " + why;
		return false;
	}
	std::vector<Impl::Experiment> out;
	if (!m.parse_catalogue(doc, false, read, out, why)) {
		return false;
	}
	m.builtin = std::move(out);
	m.read_models(doc, read); // (Stage 1207) the models it names, and its reader kept to read one chosen
	// (Stage 223) what the trust page reads beside the game's catalogue, where the reader has it
	m.trust_data = trust::Data{};
	m.sources_read.reset();
	m.references_text.clear(); // (Stage 1295, §13.28) and the works the sources cite, for a page's source markers
	m.works_read.reset();
	m.page_kept.key.clear();
	if (read) {
		if (const std::optional<std::string> text = read("references.json")) {
			m.references_text = *text;
		}
		for (auto [name, into] : { std::pair{ "simplifications.json", &m.trust_data.simplifications }, std::pair{ "sources.json", &m.trust_data.sources },
				 std::pair{ "instruments.json", &m.trust_data.instruments }, std::pair{ "times.json", &m.trust_data.times },
				 std::pair{ "shares.json", &m.trust_data.shares } }) { // (Stage 332: shares)
			if (const std::optional<std::string> text = read(name)) {
				*into = *text;
			}
		}
	}
	m.experiment_minutes.clear(); // (Stage 229)
	std::map<std::string, ExperimentTime> times;
	std::string no_times;
	if (!m.trust_data.times.empty() && read_times(m.trust_data.times, times, no_times)) {
		for (const auto &[id, t] : times) {
			m.experiment_minutes[id] = t.minutes();
		}
	}
	m.join_catalogue();
	return true;
}

std::string Ui::model() const {
	return impl_->models[static_cast<size_t>(impl_->model_k)].model.id;
}

// (Stage 220, GAME_SPEC §13.11) the author's own catalogue (user://authored/experiments.json): listed after the game's
// under "Yours"; an entry the game's catalogue names already is left out
bool Ui::authored(std::string_view catalogue_json, std::string &why, const std::function<std::optional<std::string>(const std::string &path)> &read) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	const json doc = json::parse(catalogue_json, nullptr, false);
	if (doc.is_discarded() || !doc.is_object() || doc.value("format", "") != "chem-experiments/1" || !doc.contains("experiments") || !doc.at("experiments").is_array()) {
		why = "authored: not a chem-experiments/1 catalogue";
		return false;
	}
	if (doc.at("experiments").empty()) {
		m.yours.clear();
		m.authored = doc;
		m.join_catalogue();
		return true;
	}
	if (!schema::check(doc, *schema::table("chem-experiments/1"), why)) {
		why = "authored: " + why;
		return false;
	}
	std::vector<Impl::Experiment> out;
	if (!m.parse_catalogue(doc, true, read, out, why)) {
		why = "authored: " + why;
		return false;
	}
	m.yours = std::move(out);
	m.authored = doc;
	m.join_catalogue();
	return true;
}

// (Stage 245, GAME_SPEC §13.15) a pack: read, its catalogue's levels each opened from its files, named by it; one of
// the same name replaced; refused whole
bool Ui::pack(std::string_view name, std::string_view bytes, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	const bool listed = impl_->pack_list(name, bytes, why);
	impl_->message = listed ? "pack " + std::string(name) + ": its levels listed" : why;
	return listed;
}

auto Ui::Impl::pack_list(std::string_view name, std::string_view bytes, std::string &why) -> bool {
	Impl &m = *this;
	Pack p;
	if (!read_pack(name, bytes, p, why)) {
		return false;
	}
	std::vector<Impl::Experiment> out;
	const auto read = [&p](const std::string &path) -> std::optional<std::string> {
		const auto at = p.files.find(path);
		return at == p.files.end() ? std::nullopt : std::optional<std::string>(at->second);
	};
	if (!m.parse_catalogue(p.catalogue, false, read, out, why)) {
		why = p.name + ".zip: " + why;
		return false;
	}
	for (Impl::Experiment &x : out) {
		x.id = pack_id(p.name, x.id);
		x.pack = p.name;
		for (std::string &w : lab::search::words(p.name)) {
			x.words.push_back(std::move(w));
		}
	}
	// (245.4) its replays, for the library: a pack of the same name's forgotten; one that does not read is listed by its
	// name alone, as a journal of the player's is
	std::erase_if(m.pack_summaries, [&](const auto &kept) { return kept.first.rfind(Impl::pack_journal_name(p.name, ""), 0) == 0; });
	for (const std::string &path : p.replays) {
		ReplaySummary s;
		std::string unread;
		if (summarize_journal(p.files.at(path), s, unread)) {
			m.pack_summaries[Impl::pack_journal_name(p.name, path)] = std::move(s);
		}
	}
	m.packed[p.name] = std::move(out);
	m.packs_read[p.name] = std::move(p);
	const bool was = m.menu, packs = m.menu_packs;
	m.join_catalogue();
	m.menu = was; // (the list as it was: a pack made from its panel is shown there)
	m.menu_packs = packs;
	return true;
}

bool Ui::take_import_asked() {
	impl_->collect();
	const bool asked = impl_->import_asked;
	impl_->import_asked = false;
	return asked;
}

std::vector<exports::File> Ui::take_packs() {
	impl_->collect();
	std::vector<exports::File> out = std::move(impl_->packs_made);
	impl_->packs_made.clear();
	return out;
}

std::string_view Ui::pack_journal(std::string_view name) const {
	for (const auto &[pack, p] : impl_->packs_read) {
		const std::string head = Impl::pack_journal_name(pack, "");
		if (name.substr(0, head.size()) == head) {
			const auto at = p.files.find(std::string(name.substr(head.size())));
			return at == p.files.end() || at->first.rfind("replays/", 0) != 0 ? std::string_view() : std::string_view(at->second);
		}
	}
	return {};
}

std::vector<std::string> Ui::packs() const {
	std::vector<std::string> out;
	for (const auto &[name, levels] : impl_->packed) {
		out.push_back(name);
	}
	return out;
}

// (Stage 220, GAME_SPEC §13.11) the author mode
bool Ui::author(std::string_view id, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	if (id.empty()) {
		return m.author_open(empty_bench(), std::string(), why);
	}
	for (const Impl::Experiment &e : m.catalogue) {
		if (e.id == id) {
			if (!e.scene.empty()) {
				why = "\"" + e.title + "\" is a scene: it has no bench";
				return false;
			}
			const json file = json::parse(e.bench, nullptr, false);
			// (Stage 234) its tutorial too; (Stage 236) a published level's: a copy carries it
			if (file.is_discarded() || !m.author_open(file, e.yours ? e.id : std::string(), why, e.tutorial)) {
				return false;
			}
			m.author.from = m.author_from(e); // (Stage 236)
			return true;
		}
	}
	why = "no experiment is named " + std::string(id);
	return false;
}

bool Ui::authoring() const {
	impl_->collect();
	return impl_->author.on;
}

std::string Ui::authored_bench() const {
	impl_->collect();
	return impl_->author.on ? impl_->author.file.dump(1, '\t') : std::string();
}

std::string Ui::authored_tutorial() const {
	impl_->collect();
	return impl_->author.on && impl_->author.tutorial.is_object() ? impl_->author.tutorial.dump(1, '\t') : std::string();
}

std::vector<exports::File> Ui::take_authored() {
	impl_->collect();
	std::vector<exports::File> out = std::move(impl_->authored_files);
	impl_->authored_files.clear();
	return out;
}

bool Ui::choose(std::string_view id, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	for (int k = 0; k < static_cast<int>(m.catalogue.size()); ++k) {
		if (m.catalogue[static_cast<size_t>(k)].id == id) {
			return m.open_experiment(k, why);
		}
	}
	why = "no experiment is named " + std::string(id);
	return false;
}

std::string Ui::experiment() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->shown_k >= 0 ? impl_->catalogue[static_cast<size_t>(impl_->shown_k)].id : std::string();
}

std::string Ui::progress() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	nlohmann::json done = nlohmann::json::array();
	for (const std::string &id : impl_->done) {
		done.push_back(id);
	}
	nlohmann::json out{ { "format", "chem-progress/1" }, { "done", done } };
	if (impl_->puzzles_in_order) {
		out["in_order"] = true; // (Stage 1435) the puzzles in sequence, and where the player was let in
	}
	if (!impl_->sequence_reached.empty()) {
		out["reached"] = impl_->sequence_reached;
	}
	// (Stage 1173, GAME_SPEC §13.29) the reaction log, only where it holds a row: an old file is written back as it was
	if (!impl_->reaction_log.rows.empty()) {
		out["reactions"] = log_json(impl_->reaction_log);
	}
	// (Stage 1277, §13.27) the compendium's memory, each field only once it holds one: a file of an older game, or of one
	// that met nothing, is as it was
	const compendium::Memory &mem = impl_->memory;
	if (!mem.met.empty()) {
		out["met"] = mem.met;
	}
	if (!mem.met_mixtures.empty()) { // (Stage 1704, additive: an older file has none, and an older game reads this one's, its "met" unchanged)
		out["met_mixtures"] = mem.met_mixtures;
	}
	if (!mem.looked.empty()) {
		nlohmann::json looked = nlohmann::json::array(), fresh = nlohmann::json::array();
		for (const auto &[symbol, is_new] : mem.looked) {
			looked.push_back(symbol);
			if (is_new) {
				fresh.push_back(symbol);
			}
		}
		out["looked"] = looked;
		if (!fresh.empty()) {
			out["looked_new"] = fresh;
		}
	}
	return out.dump();
}

bool Ui::set_progress(std::string_view progress_json, std::string &why) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	const nlohmann::json j = nlohmann::json::parse(progress_json, nullptr, false);
	if (j.is_discarded() || !j.is_object() || j.value("format", "") != "chem-progress/1" || !j.contains("done") || !j.at("done").is_array()) {
		why = "progress is {\"format\": \"chem-progress/1\", \"done\": [ids]}";
		return false;
	}
	std::set<std::string> done;
	for (const nlohmann::json &id : j.at("done")) {
		if (!id.is_string()) {
			why = "progress's \"done\" holds experiments' ids";
			return false;
		}
		done.insert(id.get<std::string>()); // (an id the catalogue has not is kept: another catalogue may)
	}
	ReactionLog log; // (Stage 1173, §13.29)
	if (j.contains("reactions") && !log_from_json(j.at("reactions"), log, why)) {
		return false;
	}
	// (Stage 1277, §13.27) the compendium's memory, where the file has it (an older one has not: nothing met); an id the
	// table has not is kept, as a done one is (another table may)
	compendium::Memory memory;
	for (const char *key : { "met", "looked", "looked_new" }) {
		if (!j.contains(key)) {
			continue;
		}
		if (!j.at(key).is_array() || !std::all_of(j.at(key).begin(), j.at(key).end(), [](const nlohmann::json &v) { return v.is_string(); })) {
			why = std::string("progress's \"") + key + "\" holds " + (key[0] == 'm' ? "species' ids" : "elements' symbols");
			return false;
		}
		for (const nlohmann::json &v : j.at(key)) {
			if (key[0] == 'm') {
				memory.met.insert(v.get<std::string>());
			} else {
				memory.looked[v.get<std::string>()] = std::string_view(key) == "looked_new" || memory.looked[v.get<std::string>()];
			}
		}
	}
	if (j.contains("met_mixtures")) { // (Stage 1704) ids of data/mixtures.json's rows; one the file lacks is kept, as a species' the table lacks is (another build may)
		if (!j.at("met_mixtures").is_array() || !std::all_of(j.at("met_mixtures").begin(), j.at("met_mixtures").end(), [](const nlohmann::json &v) { return v.is_string(); })) {
			why = "progress's \"met_mixtures\" holds mixtures' ids";
			return false;
		}
		for (const nlohmann::json &v : j.at("met_mixtures")) {
			memory.met_mixtures.insert(v.get<std::string>());
		}
	}
	// (Stage 1435) the puzzles in sequence, and a puzzle the player was let in up to (an id the catalogue has not: none)
	if ((j.contains("in_order") && !j.at("in_order").is_boolean()) || (j.contains("reached") && !j.at("reached").is_string())) {
		why = "progress's \"in_order\" is true or false, its \"reached\" a puzzle's id";
		return false;
	}
	impl_->puzzles_in_order = j.value("in_order", false);
	impl_->sequence_reached = j.value("reached", std::string());
	impl_->done = std::move(done);
	impl_->memory = std::move(memory);
	++impl_->memory_stamp;
	impl_->mixtures_forgotten(); // (Stage 1730, CV3)
	if (log.rows.size() != impl_->reaction_log.rows.size()) {
		impl_->log_h.clear(); // (Stage 1488) another log: its rows shown at their heights; the same rows, solved, ease
	}
	impl_->reaction_log = std::move(log); // (Stage 1173)
	impl_->log_scroll = impl_->chart_scroll = impl_->acid_scroll = Impl::Scrolled{};
	return true;
}

const Tutorial *Ui::tutorial() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->tutorial.get();
}

std::string Ui::selected() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->selected >= 0 ? impl_->id(impl_->selected) : std::string();
}

std::vector<std::string> Ui::selection() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	std::vector<std::string> out;
	for (const int i : impl_->group) {
		out.push_back(impl_->id(i));
	}
	return out;
}

void Ui::key(Key key, uint32_t codepoint) {
	if (impl_->woken()) {
		return; // (Stage 1079)
	}
	if (impl_->kept_for_later([this, key, codepoint] { this->key(key, codepoint); })) { // (Stage 527)
		return;
	}
	if (key == KeyFrameLog || key == KeyFrameLogSave) { // (Stage 1653) a view of the host's frames: no lab action, recorded nowhere
		if (key == KeyFrameLog) {
			impl_->frame_log_on = !impl_->frame_log_on;
			impl_->frame_log_used = true;
		}
		if (key == KeyFrameLogSave || !impl_->frame_log_on) { // (the file: F4 now, F3 as it goes off; said in the corner for 3 s)
			std::string path, why;
			write_frame_log(path, why);
		}
		return;
	}
	if (key == KeyReport) { // (Stage 1870) the lab is read, nothing of it changed: recorded nowhere
		impl_->report_asked = true;
		return;
	}
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	if (impl_->side_by) { // (Stage 250) side by side takes every key, recording none: Escape back to the comparison
		if (key == KeyEscape) {
			impl_->side_by.reset();
		}
		return;
	}
	if (key == KeyView) {
		reset_view();
		return;
	}
	if (impl_->mini_asking) { // (Stage 1124) its question by keys: Y, N, and the space bar for its box
		Impl &m = *impl_;
		if (codepoint == ' ') {
			m.mini_never = !m.mini_never;
		} else if (codepoint == 'y' || codepoint == 'Y' || codepoint == 'n' || codepoint == 'N') {
			const bool yes = codepoint == 'y' || codepoint == 'Y';
			if (m.mini_never) {
				m.pref_minimised = yes ? "pause" : "run";
				m.settings_changed = true;
			}
			m.mini_asking = false;
		}
		return;
	}
	if (!impl_->keep_question.empty()) {
		return; // (Stage 200: no key while the closing question stands)
	}
	if (impl_->stand_keyed() && (key == KeyEnter || (key == KeyText && codepoint == ' '))) {
		// (Stage 1400) a standing vessel's fill bar, its keys' stop: Enter fills it to its line (recorded, as the arrows are)
		impl_->recorded("k", { static_cast<double>(key), static_cast<double>(codepoint) });
		impl_->stand_fill(impl_->stand_running ? 0.0 : impl_->bar_ml); // (Screen: while it runs, Enter stops it)
		return;
	}
	if ((((impl_->pouring || impl_->tap_fill >= 0) && impl_->bar_on) || impl_->stand_keyed()) && (key == KeyUp || key == KeyDown)) { // (Stage 1398, 1400: or a tap's)
		// (Stage 345) a hand's pour bar: its target a mark up or down, its second again (recorded: a replay's pour is it)
		impl_->recorded("k", { static_cast<double>(key), static_cast<double>(codepoint) });
		impl_->bar_step(key == KeyUp ? 1 : -1);
		return;
	}
	if (key == KeyEscape && impl_->names_unpin()) {
		impl_->recorded("k", { static_cast<double>(key), static_cast<double>(codepoint) }); // (Stage 1254) a pinned card let go
		return;
	}
	if (impl_->a11y_key(*this, key, codepoint)) {
		return; // (Stage 262) the keyboard's focus moved, or pressed (its press the pointer's, and recorded as it)
	}
	if (key == KeyEscape && impl_->tables_escape()) {
		impl_->recorded("k", { static_cast<double>(key), static_cast<double>(codepoint) }); // (Stage 1712) the tables' panel shut: kept in the journal, as a pinned card's let go is
		return;
	}
	impl_->recorded("k", { static_cast<double>(key), static_cast<double>(codepoint) }); // (Stage 200)
	if (impl_->tutor_rec) {
		// (Stage 234) as a typing writes it: text, and Enter, Backspace and Escape as "\n", "\b", "\x1b"
		impl_->tutor_rec->typed(key == KeyText ? utf8_text(codepoint) : key == KeyEnter ? "\n" : key == KeyBackspace ? "\b" : key == KeyEscape ? "\x1b" : "");
	}
	impl_->type(key, codepoint);
	const auto typed = [impl = impl_.get()] {
		if (impl->tutor_rec) {
			impl->tutor_rec->held(impl->carrying);
		}
		impl->follow();
	};
	if (impl_->alongside.on) { // (Stage 527: Enter in the pour panel)
		impl_->alongside.later.push_front({ typed, 0.0 });
		return;
	}
	typed();
}

void Ui::record_tutorial(bool on) {
	impl_->collect();
	Impl &m = *impl_;
	m.tutor_rec = on ? m.make_recorder() : nullptr;
}

std::vector<TutorialGesture> Ui::tutorial_recorded() const {
	impl_->collect();
	return impl_->tutor_rec ? impl_->tutor_rec->gestures() : std::vector<TutorialGesture>{};
}

void Ui::zoom(float x, float y, float factor) {
	if (impl_->woken()) {
		return; // (Stage 1079)
	}
	if (impl_->kept_for_later([this, x, y, factor] { zoom(x, y, factor); })) { // (Stage 527)
		return;
	}
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->recorded("z", { x, y, factor }); // (Stage 200)
	if (int k = 0; impl_->pair_sides && !impl_->window_to_half(x, y, k)) { // (Stage 301) side by side: a half's point, or none
		return;
	}
	if (impl_->menu) { // the experiments' list, while it is open (Stage 78): the wheel scrolls it, a row a notch
		if (factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
			impl_->menu_scroll(factor > 1.0f ? -1 : 1);
		}
		return;
	}
	if (impl_->shown_scene) { // in a scene of the optics alone the wheel turns what it shows
		impl_->shown_scene->turn(factor > 1.0f ? 0.05 : factor < 1.0f ? -0.05 : 0.0);
		return;
	}
	Impl &m = *impl_;
	if (RefMap host; m.ref_host_at(x, y, host) != nullptr) { // (Stage 1649) the compendium's body, in the notebook or the reference tab: the point in its design
		const Impl::RefScope scope(m, &host);
		const float dx = host.ux(x), dy = host.uy(y);
		if (m.page_shown() && m.page_view().has(dx, dy)) { // (Stage 1295) a page: the wheel scrolls it, from where it is
			if (factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
				m.page_scroll_by(factor > 1.0f ? -40.0f : 40.0f);
			}
			return;
		}
		if (m.compendium_shown() && m.comp_list().has(dx, dy)) { // (Stage 1277) the compendium's rows: the wheel scrolls them, a row a notch
			if (factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
				m.comp_scroll_by(factor > 1.0f ? -Impl::COMP_ROW : Impl::COMP_ROW);
			}
			return;
		}
		if (m.tables_hosting && ((m.ref_table_shown() && m.ref_list().has(dx, dy)) || m.reference_page == 2 || m.reference_page == Impl::MIXTURES_PAGE)) { // (Stage 1712) the panel's tables and reactions
			if (factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
				m.ref_scroll_by(factor > 1.0f ? -Impl::REF_ROW : Impl::REF_ROW);
			}
			return;
		}
	}
	if (m.notebook_open && m.notebook_tab == 2 && m.ref_table_shown() && m.ref_list().has(x, y)) { // (Stage 1486) a table's rows: the same scroller, a row a notch
		if (factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
			m.ref_scroll_by(factor > 1.0f ? -Impl::REF_ROW : Impl::REF_ROW);
		}
		return;
	}
	m.booknotes_hover(x, y); // (Stage 679: the wheel's point is the pointer's)
	m.to_panel(x, y);
	if (factor > 0.0f && factor != 1.0f && std::isfinite(factor) && m.lists_wheel(x, y, factor > 1.0f ? -1.0 : 1.0)) {
		return; // (Stage 1173) over the notebook's reaction log or metal chart: it scrolls, eased
	}
	if (CABINET.has(x, y) && factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
		m.cabinet_scroll(factor > 1.0f ? -1 : 1); // the wheel over the cabinet scrolls it, a row a notch (Stage 48)
		return;
	}
	if (OUTBOX.has(x, y) && factor > 0.0f && factor != 1.0f && std::isfinite(factor)) {
		m.storage_scroll(factor > 1.0f ? -1 : 1); // and over Storage, a slot a notch (Stage 61)
		return;
	}
	if (!(factor > 0.0f) || !std::isfinite(factor) || !m.room_at(x, y)) {
		return; // (over a panel, the screen's own: not the room's)
	}
	// (Stage 1669) the scale answers the wheel; a zoom out's pull onto the grid is owed and paid over the frames after, a zoom in
	// (or a pan) drops what is owed: the hand wins
	ViewOwed owed = factor < 1.0f ? m.view_owed : ViewOwed{};
	if (owed.ds != 0.0f) {
		owed = ViewOwed{}; // (a "fit" still gliding is the wheel's to answer: its scale and its place both; a pull has no scale owed)
	}
	View pull = view_owed_left(owed); // (in: what is owed already; out: what this zoom adds)
	const View zoomed = view_zoomed(m.vw, Impl::VIEW_ROOM, x, y, factor, m.view_limit(), &pull);
	m.set_view(zoomed);
	if (factor < 1.0f) {
		m.view_owed = owed;
		if (pull.x != 0.0f || pull.y != 0.0f) {
			view_owe(m.view_owed, pull, m.screen_ms());
		}
	}
}

void Ui::pan(float dx, float dy) {
	if (impl_->woken()) {
		return; // (Stage 1079)
	}
	if (impl_->kept_for_later([this, dx, dy] { pan(dx, dy); })) { // (Stage 527)
		return;
	}
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Impl &m = *impl_;
	m.recorded("v", { dx, dy }); // (Stage 200)
	if (m.menu) { // and a trackpad's two fingers scroll it (Stage 78)
		if (std::isfinite(dy)) {
			m.menu_panned(dy);
		}
		return;
	}
	if (RefMap host; m.ref_host_at(m.name_px, m.name_py, host) != nullptr) { // (Stage 1649) as the wheel's: the body's host, its design
		const Impl::RefScope scope(m, &host);
		const float px = host.ux(m.name_px), py = host.uy(m.name_py);
		if (m.page_shown() && m.page_view().has(px, py)) { // (Stage 1295) and a trackpad's two fingers
			if (std::isfinite(dy)) {
				m.page_scroll_by(-dy / host.s);
			}
			return;
		}
		if (m.compendium_shown() && m.comp_list().has(px, py)) { // (Stage 1277) and a trackpad's two fingers
			if (std::isfinite(dy)) {
				m.comp_scroll_by(-dy / host.s);
			}
			return;
		}
		if (m.tables_hosting && ((m.ref_table_shown() && m.ref_list().has(px, py)) || m.reference_page == 2 || m.reference_page == Impl::MIXTURES_PAGE)) { // (Stage 1712)
			if (std::isfinite(dy)) {
				m.ref_scroll_by(-dy / host.s);
			}
			return;
		}
	}
	if (m.notebook_open && m.notebook_tab == 2 && m.ref_table_shown() && m.ref_list().has(m.name_px, m.name_py)) { // (Stage 1486) and a table's
		if (std::isfinite(dy)) {
			m.ref_scroll_by(-dy);
		}
		return;
	}
	if (m.pair_sides) { // (Stage 301) side by side: the window's pixels, a half's at half the size
		dx /= Impl::SIDE_SCALE;
		dy /= Impl::SIDE_SCALE;
	}
	if (std::isfinite(dx) && std::isfinite(dy)) {
		m.set_view(view_panned_limited(m.vw, Impl::VIEW_ROOM, dx, dy, m.view_limit()));
	}
}

void Ui::set_whole_room(bool on) {
	impl_->whole_room = on;
}

void Ui::reset_view() {
	if (impl_->kept_for_later([this] { reset_view(); })) { // (Stage 527)
		return;
	}
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->recorded("o", {}); // (Stage 200)
	impl_->set_view(impl_->opening_view()); // (Stage 1669: a puzzle's is the fit; Stage 290: what is placed, fitted; the room whole is whole_view's)
}

void Ui::whole_view() {
	if (impl_->kept_for_later([this] { whole_view(); })) { // (Stage 527)
		return;
	}
	impl_->collect();
	impl_->recorded("w", {}); // (Stage 290)
	impl_->set_view(view_whole(Impl::VIEW_ROOM));
}

View Ui::view() const {
	return impl_->face_parent != nullptr ? impl_->face_parent->vw : impl_->vw; // (Stage 301: a half's, its screen's)
}

bool Ui::view_moving() const {
	const Impl &m = impl_->face_parent != nullptr ? *impl_->face_parent : *impl_; // (Stage 301: a half's, its screen's)
	return m.view_moving();
}

View Ui::scene_view() const {
	if (const Impl *of = impl_->face_parent; of != nullptr) { // (Stage 301) a half's: as its face's scene was made
		return (impl_->face_k == 1) == of->ideal_shown || !of->faced ? of->composed_at : of->other_face.composed_at;
	}
	return impl_->composed_at;
}

ViewRoom Ui::view_room() {
	return Impl::VIEW_ROOM;
}

void Ui::set_pass_scale(float s) {
	impl_->pass_scale = std::clamp(s, 0.125f, 1.0f); // (the next scene made is at it)
}

double Ui::eye_deg_per_px() const {
	if (impl_->infrared) {
		return 0.0; // (Stage 1743: a camera's false colours, not a light an eye is dazzled by)
	}
	return optics_eye_deg_per_px(impl_->glass_px_per_cm() * scene_view().scale * pass_scale());
}

float Ui::pass_scale() const {
	return impl_->face_parent != nullptr ? impl_->face_parent->pass_scale : impl_->pass_scale; // (Stage 301: a half's, its screen's)
}

const std::string &Ui::message() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->message;
}

bool Ui::thermal(std::string_view camera, ThermalShown &out) const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	const auto found = impl_->cameras.find(std::string(camera));
	if (found == impl_->cameras.end() || !found->second.last.done) {
		return false;
	}
	const Impl::CameraState &st = found->second;
	out = ThermalShown{ st.hottest_c, st.coldest_c, st.centre_c, st.last.hottest.x, st.last.hottest.y, st.last.coldest.x, st.last.coldest.y, st.span.low_c, st.span.high_c, st.span.gain, st.span.over };
	return true;
}

void Ui::set_infrared(bool on) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->infrared = on;
}

void Ui::set_card_facts(bool on) {
	impl_->collect();
	impl_->card_facts = on;
}

std::string Ui::vessel_title(std::string_view id) const {
	impl_->collect();
	for (const ItemView &v : impl_->view.items) {
		if (v.id == id && v.kind == "vessel") {
			return impl_->vessel_title(v).words();
		}
	}
	return std::string();
}

bool Ui::infrared() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->infrared;
}

double Ui::room_level() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->room_set; // (Stage 1222: where the dimmer is set; the room drawn follows it, optics().lights_level)
}

void Ui::set_pour_plan_for_test(double plan_seconds, double pace) {
	impl_->plan_len = plan_seconds > 0.0 ? plan_seconds : Impl::PLAN_S;
	impl_->test_pace = pace > 0.0 ? pace : 1.0;
}

void Ui::set_budget(double ms) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	impl_->budget_ms = ms > 0.0 ? ms : 0.0;
}

void Ui::set_clock(std::function<double()> ms_now) {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	if (ms_now) {
		impl_->clock_ms = std::move(ms_now);
	}
}

double Ui::budget_used_ms() const {
	return impl_->budget_used_ms; // (Stage 1673: what the last frame's steps took of the budget)
}

uint64_t Ui::frames_made() const {
	return impl_->frames_made; // (Stage 244; Stage 1673: a hand's pour frame is one frame, its rounds one batch)
}

double Ui::achieved() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->achieved;
}

bool Ui::hand_busy() const {
	impl_->collect();
	impl_->hand_follow();
	impl_->supports_follow(); // (Stage 547: a stand that a gesture just now called for is on its way)
	const Impl &m = *impl_;
	return m.down || m.drag >= 0 || m.carrying || m.putting_down || m.pouring || m.tap_fill >= 0 || m.tilt > 0.0 || m.eased > 0.0 || m.plunging >= 0 || m.back_since >= 0.0 || m.unfolding();
}

bool Ui::working() const {
	const Impl &m = *impl_;
	return m.down || m.drag >= 0 || m.carrying || m.putting_down || m.pouring || m.tap_fill >= 0 || m.tilt > 0.0 || m.eased > 0.0 || m.plunging >= 0 || m.back_since >= 0.0 || m.unfolding() || view_moving();
}

double Ui::speed() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->speed_now(); // (Stage 214: no faster than the open file allows)
}

bool Ui::paused() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->paused;
}

bool Ui::Impl::gas_fractions(float x, float y, float radius, std::vector<double> &at) const {
	// (Stage 813, T-SMELL-6) the room's air's fractions, and every mouth's share of its excess (lab/gas_share.hpp)
	if (view.table == nullptr) {
		return false;
	}
	const chem::SpeciesTable &t = *view.table;
	double total = 0.0;
	for (const auto &[species, mol] : view.air_mol) {
		total += mol;
	}
	std::vector<double> room(static_cast<size_t>(t.species_count()), 0.0);
	for (const auto &[species, mol] : view.air_mol) {
		if (const chem::SpeciesId id = t.find(species); t.has(id) && total > 0.0) {
			room[static_cast<size_t>(id.index)] = mol / total;
		}
	}
	const float px_m = gas_px_m > 0.0f ? gas_px_m : GLASS_PX_PER_CM * 100.0f;
	gas_share::fractions_at(room, gas_emitters, x / px_m, -y / px_m, radius / px_m, at);
	return true;
}

std::map<std::string, double> Ui::gases_at(float x, float y, float radius) const {
	std::map<std::string, double> out;
	std::vector<double> at;
	if (!impl_->gas_fractions(x, y, radius, at)) {
		return out;
	}
	const chem::SpeciesTable &t = *impl_->view.table;
	for (size_t s = 0; s < at.size(); ++s) {
		if (at[s] > 0.0) {
			out[std::string(t.species(chem::SpeciesId{ static_cast<int32_t>(s) }).id)] = at[s];
		}
	}
	return out;
}

smell::Point Ui::smell_at(float x, float y, float radius, const Smells *smells) const {
	return smell::of_air(gases_at(x, y, radius), smells);
}

bool Ui::locate(std::string_view what, float &x, float &y) const {
	if (!locate_screen(what, x, y)) {
		return false;
	}
	if (impl_->pair_sides) {
		Impl::half_to_window(impl_->ideal_shown ? 1 : 0, x, y); // (Stage 301) side by side: in the half last pointed at
	}
	return true;
}

bool Ui::locate_screen(std::string_view what, float &x, float &y) const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	Rect area{};
	if (!impl_->locate_area(what, x, y, &area)) {
		return false;
	}
	if (impl_->room_name(what)) {
		const bool by_view = Impl::in_view(x, y);
		impl_->to_screen(x, y); // where the view shows it (Stage 42; Stage 290: a panel's as it is)
		if (by_view && !Impl::in_view(x, y)) {
			return false; // (Stage 290) the bench's, past the view's part of the screen: not on the screen
		}
		if (impl_->under_panel(x, y, false)) {
			return false; // (Stage 679) under an open panel, or a booknote: not on the screen (Stage 1028: not the right button's details)
		}
		// (Stage 1191) under the right button's held details, or (Stage 1254, Screen's review) a name's open card, or (Stage
		// 1525) a reaction sign's badge over a vessel beside its own: a part of it they leave seen, as a hand goes for (the
		// nearest of a few across it), and none, not on the screen (a press there would be theirs)
		const auto covered = [&](float px, float py) { return impl_->right_holds(px, py) || impl_->card_covers(px, py) || impl_->badge_covers(px, py); };
		if (covered(x, y)) {
			if (!impl_->part_seen(what, area, x, y, covered)) {
				return false;
			}
		} else if (impl_->name_at(x, y, {}).rfind("booknote:", 0) == 0) {
			// (Stage 779) a booknote named at its middle (its tab at the screen's edge over a part of it): a part named it; none
			// such, its middle as before
			impl_->part_seen(what, area, x, y, covered);
		}
	}
	return impl_->from_panel(x, y); // (Stage 679) a panel's: where it is open; shut, not on the screen
}

bool Ui::flame_floor(std::string_view burner, double &gap_m, int &over) const {
	const int i = impl_->item_index(std::string(burner));
	if (i < 0 || impl_->view.items[static_cast<size_t>(i)].kind != "burner") {
		return false;
	}
	gap_m = impl_->flame_gap_m(i);
	over = impl_->flame_over(i);
	return true;
}

bool Ui::place_of(std::string_view what, float &x, float &y) const {
	impl_->collect();
	return impl_->locate(what, x, y);
}

bool Ui::past_view(std::string_view what) const {
	impl_->collect();
	float x = 0.0f, y = 0.0f;
	if (!impl_->room_name(what) || !impl_->locate(what, x, y) || !Impl::in_view(x, y)) {
		return false;
	}
	impl_->to_screen(x, y);
	return !Impl::in_view(x, y);
}

std::string Ui::name_at(float x, float y, std::string_view from) const {
	impl_->collect();
	if (impl_->pair_sides) { // (Stage 301) side by side: a point of the half last pointed at
		float ox = 0, oy = 0, scale = 1;
		side_place(impl_->ideal_shown ? 1 : 0, ox, oy, scale);
		x = (x - ox) / scale;
		y = (y - oy) / scale;
	}
	return impl_->name_at(x, y, from);
}

bool Ui::Impl::locate(std::string_view what, float &x, float &y) const {
	return locate_area(what, x, y, nullptr);
}

// (Stage 234) where a name is, and the area it covers (`area`, where asked: a rectangle's whole; a point's, what a press
// on it means; none set, a point's alone): what Ui::name_at reads back
bool Ui::Impl::locate_area(std::string_view what, float &x, float &y, Rect *area) const {
	const Impl &m = *this;
	const auto centre = [&](const Rect &r) {
		x = r.cx();
		y = r.cy();
		if (area != nullptr) {
			*area = r;
		}
		return true;
	};
	const auto covers = [&](const Rect &r) { // (a point's branch: the area a press there means)
		if (area != nullptr) {
			*area = r;
		}
	};
	const auto index_of = [&](std::string_view name) {
		for (int i = 0; i < static_cast<int>(m.view.items.size()); ++i) {
			if (m.view.items[static_cast<size_t>(i)].id == name) {
				return i;
			}
		}
		return -1;
	};
	const auto after = [&](std::string_view prefix, std::string_view &rest) {
		if (what.substr(0, prefix.size()) != prefix) {
			return false;
		}
		rest = what.substr(prefix.size());
		return true;
	};
	if (what.rfind("clip:", 0) == 0) { // (Stage 110) where a lead clips onto an electrode: its rod's top
		const int at = m.item_index(std::string(what.substr(5)));
		if (at < 0 || !rod_kind(m.view.items[static_cast<size_t>(at)].kind)) {
			return false;
		}
		const Rect r = m.rect(at);
		x = r.cx();
		y = r.y + 0.06f * r.h;
		covers(Rect{ r.x, r.y, r.w, 0.12f * r.h });
		return true;
	}
	if (what.rfind("jack:", 0) == 0) { // (Stage 110) an instrument's jack: "jack:meter.com" (Stage 151: "jack:psu.pos")
		const std::string name(what.substr(5));
		const size_t dot = name.rfind('.');
		const int at = dot == std::string::npos ? -1 : m.item_index(name.substr(0, dot));
		Jack j;
		if (at < 0 || !Impl::jack_at(m.view.items[static_cast<size_t>(at)].kind, m.rect(at), std::string_view(name).substr(dot + 1), j)) {
			return false;
		}
		return centre(j.r);
	}
	for (const typeset::Laid &l : m.shown_text.laid) { // (Stage 1240, §13.25) a hover run of Ui::show_text's: its box
		if (!l.run.hover.empty() && l.run.hover == what) {
			const typeset::Box b = typeset::box_of(l.run, l.at);
			return centre(Rect{ b.x, b.y, b.w, b.h });
		}
	}
	if (what.starts_with("name:") || what.starts_with("element:") || what.starts_with("mixture:")) { // (Stage 1254, §13.26) a name painted: a panel's text's, in its space
		for (const NameSpot &s : m.name_spots) {
			if (s.name == what) {
				return centre(s.box);
			}
		}
		for (const NameSpot &s : m.names_shown()) { // (a card's, on the screen)
			if (s.level == 1 && s.name == what) {
				return centre(s.box);
			}
		}
	}
	if (what.starts_with("card:structure:")) { // (Stage 1423, §13.26) an open card's structure picture
		const Impl::NameCard *c = m.card_of_structure(what.substr(15));
		if (c == nullptr) {
			return false;
		}
		cards::Content content;
		cards::content_of(c->name, table_of(m.view.table), content);
		const Impl::CardLaid laid = m.card_laid(content, c->at.x, c->at.y, c->at.w);
		return laid.structure != nullptr && centre(laid.picture);
	}
	if (what.starts_with("sign:")) { // (Stage 1367, §13.24) a vessel's reaction sign: its badge, the screen's own
		const SignBadge *b = m.sign_badge(what);
		return b != nullptr && b->takes() && centre(b->box);
	}
	if (what.starts_with("card:")) { // (Stage 1254) a name's card, open
		for (const NameCard &c : m.name_cards) {
			if (c.open && "card:" + c.name == what) {
				return centre(c.at);
			}
		}
		return false;
	}
	std::string_view rest;
	if (after("booknote:", rest)) { // (Stage 679) a panel's booknote, on the screen's edge
		if (Rect r; rest == "help") {
			return m.help_rect(what, r) && centre(r); // (Stage 1382) the puzzle's help card's tab
		}
		for (const Impl::Drawer d : { Impl::Drawer::Supplies, Impl::Drawer::Storage, Impl::Drawer::Details, Impl::Drawer::Menu, Impl::Drawer::Tables }) {
			if (rest == Impl::booknote_name(d)) {
				return centre(Impl::booknote_rect(d));
			}
		}
		return false;
	}
	if (what == "cabinet") {
		x = CABINET.cx();
		y = TRASH.y - 30; // (over the trash, Stage 34)
		covers(CABINET);
		return true;
	}
	if (what == "cabinet:scroll") { // (where the wheel scrolls the cabinet's rows: lab::scroll_to)
		if (m.menu || m.shown_scene) {
			return false;
		}
		x = CABINET.cx();
		y = CABINET.cy();
		return true;
	}
	if (what == "search:supplies" || what == "search:storage") { // (Stage 61)
		return centre(Impl::search_rect(what == "search:supplies" ? 1 : 2));
	}
	if (after("tab:", rest)) { // (Stage 241) the cabinet's tab, while shown
		const int theme = themes::find(rest);
		return theme >= 0 && m.tab_shown(theme) && centre(Impl::tab_rect(theme));
	}
	if (what == "trash") {
		x = TRASH.cx();
		y = TRASH.y + 30;
		covers(TRASH);
		return true;
	}
	if (what == "trash:empty") { // its button, while something is in it (Stage 38)
		if (view.trash.empty()) {
			return false;
		}
		return centre(empty_rect());
	}
	if (what == "outbox") { // where a hand-in with no slot goes: the first free one, without a goal first
		const Rect r = m.slot_rect(m.free_slot());
		x = r.cx();
		y = r.y + r.h - 60;
		covers(OUTBOX);
		return true;
	}
	if (what == "clock") {
		return centre(CLOCK_PILL); // (Stage 1570) the clock's pill, the person's pills left of it
	}
	if (what == "pause") {
		return !m.author.on && centre(Impl::pause_rect()); // (Stage 220: the author's bar in its place)
	}
	if (what == "check") {
		return !m.author.on && centre(Impl::check_rect()); // (Stage 220: the author's bar in its place)
	}
	if (what == "reset") {
		return !m.author.on && centre(Impl::reset_rect()); // (Stage 220: the author's bar in its place)
	}
	if (what == "safety:room") { // (Stage 1220) the room's bar; (Stage 1570) in its own pill
		return !m.author.on && centre(Impl::safety_bar(true));
	}
	if (what == "safety:caution") { // (Stage 1874) under the air
		return !m.author.on && centre(Impl::caution_rect());
	}
	for (int k = 0; k < 4; ++k) { // (Stage 1570) the person's four bars, and the gear beside each
		if (what == std::string("safety:") + Impl::GEAR[k].part) {
			return !m.author.on && centre(Impl::person_bar(k));
		}
		if (what == std::string("gear:") + Impl::GEAR[k].piece) {
			return !m.author.on && centre(Impl::gear_rect(k));
		}
	}
	if (what == "shadow:real" || what == "shadow:ideal" || what == "shadow:both") { // (Stage 300) a pair's toggle; (Stage 301) "both"
		return m.lab->ideal() != nullptr && centre(Impl::shadow_rect(what == "shadow:both" ? 2 : what == "shadow:ideal" ? 1 : 0));
	}
	if (what == "view:whole") { // (Stage 290) the view's buttons, in its corner: the screen's own
		return m.view_button_shown() && centre(Impl::view_rect());
	}
	if (what == "view:middle") { // (Stage 537) the middle of the part of the screen the room's view is in
		return centre(Impl::VIEWED);
	}
	if (what == "view:fit") {
		return m.fit_button_shown() && centre(Impl::fit_rect());
	}
	if (what.substr(0, 9) == "tutorial:" && what != "tutorial:strict") { // (Stage 685) its card, and its words by their parts
		const std::vector<std::string> names = m.tutor_names();
		if (std::find(names.begin(), names.end(), what) == names.end()) {
			return false;
		}
		covers(TUTOR);
		return centre(TUTOR);
	}
	if (what.substr(0, 5) == "card:") { // (Stage 779) an item's card, where it is drawn
		for (const auto &[i, r] : m.hud_cards) {
			if (i >= 0 && i < static_cast<int>(m.view.items.size()) && m.view.items[static_cast<size_t>(i)].id == what.substr(5)) {
				covers(r);
				return centre(r);
			}
		}
		return false;
	}
	if (what == "tutorial:strict") {
		return m.strict_shown() && centre(Impl::strict_rect());
	}
	if (after("fill:", rest)) { // (Stage 1400) a standing vessel's fill bar, its keys' stop; (Stage 1412) `fill:<id>@<mL>` a height on it, by its marks
		const size_t at = rest.find('@');
		const std::string_view vessel = rest.substr(0, at);
		const std::optional<Impl::Bar> bar = m.tap_fill < 0 && m.stand_vessel >= 0 && m.id(m.stand_vessel) == vessel ? m.tap_bar() : std::nullopt;
		if (!bar) {
			return false;
		}
		covers(bar->box());
		if (at != std::string_view::npos) {
			const double ml = std::atof(std::string(rest.substr(at + 1)).c_str()) / bar->scale;
			x = bar->box().cx();
			y = bar->y_of(std::clamp(ml, 0.0, bar->capacity));
			return true;
		}
		return centre(bar->box());
	}
	if (what == "bar:pour" || what == "bar:into" || what == "bar:tap") { // (Stage 1231) a pour's bars, while a hand pours; (Stage 1398) a tap's
		const std::optional<Impl::Bar> bar = what == "bar:into" ? m.into_bar() : what == "bar:tap" ? m.tap_bar() : m.tap_fill < 0 ? m.pour_bar() : std::nullopt;
		if (!bar) {
			return false;
		}
		covers(bar->box());
		return centre(bar->box());
	}
	if (what == "puzzle:name") { // (Stage 1859)
		return m.goal_strip_told() && !m.strip_title().empty() && centre(m.title_rect(m.title_grown()));
	}
	if (what == "puzzle:next_solved") { // (Stage 1670: before the card's own "puzzle:" names)
		return m.next_told() && centre(m.next_rect());
	}
	if (what == "hint" || what == "walkthrough" || what.substr(0, 5) == "hint:" || what.substr(0, 12) == "walkthrough:" || what.substr(0, 8) == "summary:" || what.substr(0, 7) == "puzzle:" || what.substr(0, 6) == "given:") { // (Stage 1435: next, previous)
		Rect r; // (Stage 1171) the puzzles' help
		return m.help_rect(what, r) && centre(r);
	}
	if (what == "readout:rows") { // (Stage 1028) what the details read, the region of their rows
		covers(READOUT);
		return centre(READOUT);
	}
	// (Stage 220, GAME_SPEC §13.11) the author mode: the list's "author a new bench" and a row's "author"; the author's bar
	if (what == "menu:author:new") {
		return m.menu && centre(Impl::author_new_button());
	}
	if (after("menu:author:", rest)) {
		for (int j = 0; m.menu && !m.menu_replays && j < static_cast<int>(m.menu_shown.size()); ++j) {
			const Impl::Experiment &e = m.catalogue[static_cast<size_t>(m.menu_shown[static_cast<size_t>(j)])];
			if (e.id == rest && e.scene.empty()) {
				const std::optional<Rect> row = m.menu_row(j);
				return row && centre(Impl::author_row_button(*row));
			}
		}
		return false;
	}
	if (what == "author:test" || what == "test:close") { // (Stage 237) the author's test
		Rect r;
		return m.test_rect(what, r) && centre(r);
	}
	if (what == "author:tutorial") { // (Stage 237) the tutorial's texts
		return m.author.on && centre(Impl::tutor_button_rect());
	}
	if (what.rfind("tutor:", 0) == 0) {
		Rect r;
		return m.tutor_rect(what, r) && centre(r);
	}
	if (what.rfind("inspect:", 0) == 0) { // (Stage 227) the author's inspector
		Rect r;
		return m.inspect_rect(what, r) && centre(r);
	}
	if (what == "author:record" || what.rfind("recorder:", 0) == 0) { // (Stage 234) the tutorial recorder's
		Rect r;
		return m.recorder_locate(what, r) && centre(r);
	}
	if (what == "author:student") {
		return m.author.on && centre(Impl::author_student_rect()); // (Stage 230)
	}
	if (what == "author:name" || what == "author:keep" || what == "author:leave") {
		return m.author.on && centre(what == "author:name" ? Impl::author_name_rect() : what == "author:keep" ? Impl::author_keep_rect() : Impl::author_leave_rect());
	}
	if (what == "menu:experiments") {
		// (Stage 200: or the replays; Stage 779: in the clock's menu, where it is drawn only while that menu is open)
		return !(m.catalogue.empty() && m.journals_listed.empty()) && m.drawer_shown(Impl::Drawer::Menu) && centre(Impl::menu_button());
	}
	// (Stage 200) the closing question's answers; the list's replays, and each kept journal in it; a replay's bar
	if (what == "journal:keep" || what == "journal:discard") {
		return !m.keep_question.empty() && centre(Impl::keep_button(what == "journal:keep"));
	}
	if (what == "frame_log") { // (Stage 1653)
		return m.frame_log_on && centre(Impl::frame_log_card());
	}
	if (what == "spoilt:card") { // (Stage 1438)
		return m.spoil_shown() != nullptr && centre(Impl::spoil_card());
	}
	if (what.substr(0, 6) == "goals:") { // (Stage 1513) a goal's chip on the strip
		Rect r;
		return m.goal_chip_of(std::string(what), r) != nullptr && centre(r);
	}
	if (what.substr(0, 10) == "goalplate:") { // (Stage 1850) a goal's plate that hangs on no vessel
		Rect r;
		return m.goal_plate_of(std::string(what), r) != nullptr && centre(r);
	}
	if (what == "sorted:again") { // (Stage 1825)
		const Goal *again = m.sort_again_shown();
		if (again == nullptr) {
			return false;
		}
		const Rect r = m.sort_again_rect(*again);
		return !m.label_covered(Rect{ r.cx(), r.cy(), 1.0f, 1.0f }) && centre(r); // (Stage 1882) not where a panel lies over it
	}
	if (what == "spoilt:again" || what == "spoilt:on") { // (Stage 1209)
		return m.spoil_shown() != nullptr && centre(Impl::spoil_button(what == "spoilt:again"));
	}
	if (what == "minimised:yes" || what == "minimised:no" || what == "minimised:never") { // (Stage 1124)
		return m.mini_asking && centre(what == "minimised:never" ? Impl::mini_box() : Impl::mini_button(what == "minimised:yes"));
	}
	if (what == "menu:replays") {
		return m.menu && !m.catalogue.empty() && centre(Impl::replays_button());
	}
	if (what == "menu:models" || what.rfind("models:", 0) == 0) { // (Stage 1207, §13.7 "A model") the list's models panel
		Rect r;
		return m.models_rect(what, r) && centre(r);
	}
	if (what == "menu:puzzles:order") { // (Stage 1435) the puzzles in sequence, or all open
		return m.menu && m.menu_puzzles && !m.puzzles.empty() && !m.menu_replays && !m.menu_settings && !m.menu_packs && !m.menu_models && centre(Impl::order_button());
	}
	if (what == "menu:puzzles") { // (Stage 1180) the list's puzzles, or back to the experiments
		return m.menu && !m.puzzles.empty() && centre(Impl::puzzles_button());
	}
	if (what == "menu:list") { // (Stage 1865) the experiments' tab
		return m.menu && !m.catalogue.empty() && centre(Impl::list_button());
	}
	if (what == "menu:packs" || what.rfind("packs:", 0) == 0) { // (Stage 245, §13.15) the list's packs panel
		Rect r;
		return m.packs_rect(what, r) && centre(r);
	}
	// (Stage 238, GAME_SPEC §13.13) the settings: their button in the list, and each of the panel's controls
	if (what == "menu:settings") {
		return m.menu && centre(Impl::settings_button());
	}
	if (after("settings:", rest)) {
		const Rect r = m.settings_rect(std::string(what));
		return m.menu && m.menu_settings && r.w > 0.0f && centre(r);
	}
	if (after("side:", rest)) { // (Stage 250) side by side's transport
		const Rect r = m.side_rect("side:" + std::string(rest));
		return r.w > 0.0f && centre(r);
	}
	if (after("compare:", rest)) { // (Stage 249) the comparison's controls
		const Rect r = m.compare_rect("compare:" + std::string(rest));
		return m.menu && m.menu_replays && r.w > 0.0f && centre(r);
	}
	if (after("library:", rest)) { // (Stage 243) the replay library's controls
		const Rect r = m.library_rect(std::string(what));
		return m.menu && m.menu_replays && r.w > 0.0f && centre(r);
	}
	if (after("replay:", rest)) {
		if (rest == "play" || rest == "speed" || rest == "back" || rest == "track" || rest == "next") {
			return m.replaying && centre(Impl::replay_control(std::string(rest).c_str()));
		}
		// a journal's first row on the library's page (Stage 243: the library's rows)
		if (m.menu && m.menu_replays && m.library_chapters_of.empty() && !m.comparing) {
			const std::vector<Impl::LibraryRow> rows = m.library_rows();
			for (int j = 0; j < Impl::LIBRARY_ROWS; ++j) {
				const size_t at = static_cast<size_t>(m.library_page * Impl::LIBRARY_ROWS + j);
				if (at < rows.size() && rows[at].name == rest) {
					return centre(Impl::library_row(j));
				}
			}
		}
		return false;
	}
	if (after("trust:", rest)) { // (Stage 223) a row's "how far to trust it"
		for (int j = 0; m.menu && !m.menu_replays && !m.trust_data.simplifications.empty() && j < static_cast<int>(m.menu_shown.size()); ++j) {
			if (m.catalogue[static_cast<size_t>(m.menu_shown[static_cast<size_t>(j)])].id == rest) {
				const std::optional<Rect> row = m.menu_row(j);
				return row && centre(Impl::trust_button(*row));
			}
		}
		return false;
	}
	if (after("experiment:", rest)) { // (Stage 78: a row the search leaves and in sight)
		for (int j = 0; m.menu && j < static_cast<int>(m.menu_shown.size()); ++j) {
			if (m.catalogue[static_cast<size_t>(m.menu_shown[static_cast<size_t>(j)])].id == rest) {
				const std::optional<Rect> row = m.menu_row(j);
				return row && centre(*row);
			}
		}
		return false;
	}
	// the experiments' list (Stage 78), while it is open: its search field, where the wheel scrolls it, its bar's thumb
	// (while not every row left is in sight) and a place on its track
	if (what == "experiments:search") {
		return m.menu && centre(Impl::menu_field());
	}
	if (what == "experiments:scroll") {
		const Rect r = Impl::menu_rect();
		return m.menu && centre(Rect{ r.x + 16, r.y + Impl::MENU_TOP, r.w - 44, Impl::MENU_ROW * Impl::MENU_ROWS });
	}
	if (what == "experiments:bar") {
		return m.menu && m.menu_most_from() > 0 && centre(m.menu_thumb());
	}
	if (after("experiments:bar@", rest)) {
		const double u = std::atof(std::string(rest).c_str());
		if (!m.menu || m.menu_most_from() <= 0 || !(u >= 0.0 && u <= 1.0)) {
			return false;
		}
		const Rect t = Impl::menu_track();
		x = t.cx();
		y = t.y + t.h * static_cast<float>(u);
		return true;
	}
	if (after("speed:", rest)) { // (Stage 115) the slider's place of a speed: "speed:600", "speed:0.001"
		char *end = nullptr;
		const std::string s(rest);
		const double v = std::strtod(s.c_str(), &end);
		if (s.empty() || end == nullptr || *end != '\0' || !(v >= SPEED_LEAST && v <= SPEED_MOST)) {
			return false;
		}
		x = speed_x(v);
		y = m.speed_rect().cy();
		covers(m.speed_rect());
		return true;
	}
	// the spectral viewer (Stage 42): its probe's disc, its holder, a place of its screen; a place of an item in its
	// own frame (item:<id>@u,v); the readout's button that sends the probe home
	const auto at_uv = [&](std::string_view s, std::string &name, double &u, double &v) {
		const size_t a = s.find('@');
		if (a == std::string_view::npos) {
			name = std::string(s);
			return false;
		}
		name = std::string(s.substr(0, a));
		const std::string rest_uv(s.substr(a + 1));
		return std::sscanf(rest_uv.c_str(), "%lf,%lf", &u, &v) == 2;
	};
	if (after("frame:", rest) || after("lens:", rest)) {
		// a thermal camera's frame's handle (Stage 48); or the middle of its frame
		const bool handle = after("frame:", rest);
		const int i = index_of(rest);
		if (i < 0 || !kind_takes(m.view.items[static_cast<size_t>(i)].kind, "frame") || m.view.items[static_cast<size_t>(i)].place != "bench" || !m.visible(i)) { // (Stage 185: by its lab entry's commands)
			return false;
		}
		return centre(handle ? m.frame_handle(i) : m.camera_frame(i));
	}
	if (after("probe:", rest)) {
		const int i = index_of(rest);
		if (i < 0 || !kind_takes(m.view.items[static_cast<size_t>(i)].kind, "probe") || !m.visible(i)) {
			return false;
		}
		m.probe_point(i, x, y);
		return true;
	}
	if (after("flame:", rest)) { // (Stage 90) a lit burner's flame, its middle
		const int i = index_of(rest);
		const ItemView *b = i < 0 ? nullptr : &m.view.items[static_cast<size_t>(i)];
		if (b == nullptr || b->kind != "burner" || !b->flame_shows() || !m.visible(i)) {
			return false;
		}
		const Rect f = m.flame_open(i); // (Stage 124: a spirit burner's too; Stage 313: below what stands over it)
		if (!(f.h > 0.0f)) {
			return false;
		}
		x = f.cx();
		y = f.y + 0.6f * f.h;
		covers(f);
		return true;
	}
	if (after("holder:", rest)) {
		const int i = index_of(rest);
		if (i < 0 || !kind_takes(m.view.items[static_cast<size_t>(i)].kind, "probe") || !m.visible(i)) {
			return false;
		}
		viewer_rest(m.drawn(i), x, y);
		return true;
	}
	if (after("screen:", rest)) {
		std::string name;
		double u = 0.5, v = 0.5;
		at_uv(rest, name, u, v);
		const int i = index_of(name);
		const UiKind *kind = i < 0 ? nullptr : ui_kind(m.view.items[static_cast<size_t>(i)].kind);
		if (kind == nullptr || kind->screen == nullptr || !m.visible(i)) {
			return false;
		}
		// (a viewer's screen, or a thermal camera's: Stage 48; Stage 185 its entry's)
		const Rect sc = kind->screen(m.drawn(i)), r = m.drawn(i);
		m.place_on(i, (sc.x + u * sc.w - r.x) / r.w, (sc.y + v * sc.h - r.y) / r.h, x, y);
		return true;
	}
	if (after("readout:camera:", rest)) {
		// a thermal camera's control (Stage 48), while it is selected on the bench
		if (m.selected < 0) {
			return false;
		}
		for (const Impl::CameraButton &b : m.camera_buttons(m.selected)) {
			if (b.name == rest) {
				return centre(b.r);
			}
		}
		return false;
	}
	if (what == "readout:probe:holder") {
		Rect r;
		return m.selected >= 0 && m.probe_home_rect(m.selected, r) && centre(r);
	}
	if (after("item:", rest) && rest.find('@') != std::string_view::npos) {
		std::string name;
		double u = 0.5, v = 0.5;
		if (!at_uv(rest, name, u, v)) {
			return false;
		}
		const int i = index_of(name);
		if (i < 0 || !m.visible(i)) {
			return false;
		}
		m.place_on(i, u, v, x, y);
		return true;
	}
	if (after("supply:", rest)) { // (Stage 1206) a supply in the cabinet, where a copy on the bench bears its id
		for (int i = m.supply_base; i < static_cast<int>(m.view.items.size()); ++i) {
			if (m.view.items[static_cast<size_t>(i)].id == rest) {
				return m.visible(i) && !m.hidden(i) && centre(m.rect(i));
			}
		}
		return false;
	}
	if (after("held:", rest)) { // (Stage 1398) the item in hand where it is drawn now, on its way and held (SM1's tests)
		const int i = index_of(rest);
		return i >= 0 && i == m.drag && centre(m.drawn(i));
	}
	if (after("seen:", rest)) { // (Stage 1812) the item where it is seen now, in the hand or not
		const int i = index_of(rest);
		return i >= 0 && centre(m.on_screen(m.seen_now(i)));
	}
	if (after("item:", rest)) {
		const int i = index_of(rest);
		return i >= 0 && m.view.items[static_cast<size_t>(i)].kind != "tray" && m.visible(i) && !m.hidden(i) && centre(m.rect(i)); // (not scrolled out of the cabinet's sight: Stage 48)
	}
	if (what == "notices") {
		return centre(Impl::notices_button());
	}
	if (what == "situation") { // (Stage 1870)
		return centre(Impl::situation_button());
	}
	if (what == "debug") {
		return m.lab_view.debug_allowed() && centre(Impl::debug_button()); // (Stage 214: none while a file withholds it)
	}
	if (what == "lights") { // (Stage 90)
		return centre(Impl::lights_button());
	}
	if (after("debug:", rest)) {
		for (int k = 0; k < Impl::DEBUG_BUTTON_COUNT; ++k) {
			if (rest == Impl::DEBUG_BUTTONS[k]) {
				return m.debug_shown() && centre(Impl::debug_rect(k));
			}
		}
		return false;
	}
	if (what == "notices:close") {
		return m.notices_open && centre(Impl::notices_close());
	}
	if (after("notices:", rest)) {
		lab::Notice::Level level = lab::Notice::Detail;
		return m.notices_open && level_of(rest, level) && centre(Impl::hear_rect(static_cast<int>(level)));
	}
	if (what == "circuit:create") {
		return !m.circuit_parts().empty() && centre(Impl::create_circuit_rect());
	}
	if (what == "circuit:close" || what == "circuit:up") {
		return !m.opened.empty() && (what == "circuit:close" || !m.view.items[static_cast<size_t>(m.opened_index())].part.in.empty()) &&
				centre(what == "circuit:close" ? m.circuit_close() : m.circuit_up());
	}
	if (after("inner:", rest)) {
		const size_t comma = rest.find(',');
		if (m.opened.empty() || comma == std::string_view::npos) {
			return false;
		}
		const int col = std::atoi(std::string(rest.substr(0, comma)).c_str()), row = std::atoi(std::string(rest.substr(comma + 1)).c_str());
		const Part &k = m.view.items[static_cast<size_t>(m.opened_index())].part;
		if (col < 0 || row < 0 || col >= k.inner_w || row >= k.inner_h) {
			return false;
		}
		const Rect g = m.circuit_grid();
		return centre(Rect{ g.x + static_cast<float>(col) * 40, g.y + static_cast<float>(row) * 40, 40, 40 });
	}
	if (after("square:", rest)) {
		const size_t comma = rest.find(',');
		if (comma == std::string_view::npos) {
			return false;
		}
		const int col = std::atoi(std::string(rest.substr(0, comma)).c_str()), row = std::atoi(std::string(rest.substr(comma + 1)).c_str());
		if (col < 0 || col >= m.view.cols || row < 0 || row >= m.view.rows) {
			return false;
		}
		return centre(m.square_rect(col, row));
	}
	if (after("depth:", rest)) { // (Stage 508) "depth:<vessel>:<mm>": a height over its floor; for a pipette in hand, where the hand puts its tip there
		const size_t colon = rest.rfind(':');
		const int i = colon == std::string_view::npos ? -1 : index_of(rest.substr(0, colon));
		float tip_y = 0.0f;
		if (i < 0 || !m.visible(i) || !m.height_y(i, std::atof(std::string(rest.substr(colon + 1)).c_str()), tip_y)) {
			return false;
		}
		x = m.rect(i).cx();
		y = tip_y;
		if (m.drag >= 0 && m.drag != i) {
			const Rect held = m.rect(m.drag);
			x += m.grab_x - held.w / 2;
			y += m.grab_y - held.h;
		}
		covers(Rect{ m.rect(i).x, tip_y - 4, m.rect(i).w, 8 }); // (a line across it: what a card's guide marks)
		return true;
	}
	if (after("plunger:", rest)) {
		// (Stage 79) a syringe's plunger's handle: "plunger:<id>" where it is, "plunger:<id>@<ml>" where it would be at ml
		const size_t at = rest.find('@');
		const int i = index_of(rest.substr(0, at));
		if (i < 0) {
			return false;
		}
		const double ml = at == std::string_view::npos ? m.view.items[static_cast<size_t>(i)].plunger_ml : std::atof(std::string(rest.substr(at + 1)).c_str());
		Rect h;
		if (!m.plunger_handle(i, ml, h)) {
			return false;
		}
		return centre(h);
	}
	if (after("valve:", rest) || after("cap:", rest)) {
		const size_t at = rest.find('@');
		const int i = index_of(rest.substr(0, at));
		Rect r;
		if (i < 0 || at == std::string_view::npos || !m.valve_rect(i, r)) {
			return false;
		}
		const double open = std::atof(std::string(rest.substr(at + 1)).c_str());
		x = r.x + r.w * static_cast<float>(open);
		y = r.cy();
		covers(r);
		return true;
	}
	if (after("vessel-title:", rest)) { // (Stage 1812) a vessel's title as drawn this frame, its middle
		const int i = index_of(rest);
		for (const auto &[k, r] : m.title_rects) {
			if (k == i) {
				x = r.cx();
				y = r.cy();
				covers(r);
				return true;
			}
		}
		return false;
	}
	if (after("parts-card:", rest)) { // (Stage 1812) the parts card: "parts-card:card" its middle, "parts-card:<n>" its nth part's row
		if (!m.parts_card.open) {
			return false;
		}
		if (rest == "card") {
			x = m.parts_card.at.cx();
			y = m.parts_card.at.cy();
			covers(m.parts_card.at);
			return true;
		}
		const size_t n = static_cast<size_t>(std::atoi(std::string(rest).c_str()));
		if (n >= m.parts_card.rows.size()) {
			return false;
		}
		x = m.parts_card.rows[n].second.cx();
		y = m.parts_card.rows[n].second.cy();
		covers(m.parts_card.rows[n].second);
		return true;
	}
	if (what == "smell:card") { // (Stage 1992) the smell's card, where drawn
		const Impl::SmellCard &c = m.smell_card;
		if (c.level <= 0.0) {
			return false;
		}
		x = c.x + 0.5f * c.w;
		y = c.y + 0.5f * c.h;
		covers(Rect{ c.x, c.y, c.w, c.h });
		return true;
	}
	if (what == "hand:settings" || what == "hand:plate") { // (Stage 1808 A) the mouse outline's plate and its "settings", where drawn
		const Rect &r = what == "hand:settings" ? m.hand_settings : m.hand_plate;
		if (r.w <= 0.0f) {
			return false;
		}
		x = r.cx();
		y = r.cy();
		covers(r);
		return true;
	}
	if (after("slot-card:", rest)) { // (Stage 1773) the second card: "slot-card:card" its middle, "slot-card:<n>" its nth compound's row, where drawn
		if (!m.slot_card.open) {
			return false;
		}
		if (rest == "card") {
			x = m.slot_card.at.cx();
			y = m.slot_card.at.cy();
			covers(m.slot_card.at);
			return true;
		}
		const size_t n = static_cast<size_t>(std::atoi(std::string(rest).c_str()));
		if (n >= m.slot_card.rows.size()) {
			return false;
		}
		const Rect &r = m.slot_card.rows[n].second;
		x = r.cx();
		y = r.cy();
		covers(r);
		return true;
	}
	if (after("card-bar:", rest)) { // (Stage 779) a card's bar: "card-bar:<id>@<share>", that share of its height up from its foot
		const size_t at = rest.find('@');
		const int i = index_of(rest.substr(0, at));
		for (const auto &[k, bar] : m.hud_bars) {
			if (k == i && i >= 0 && at != std::string_view::npos) {
				x = bar.left + 0.5f * bar.w();
				y = bar.foot - bar.px * static_cast<float>(std::clamp(std::atof(std::string(rest.substr(at + 1)).c_str()), 0.0, 1.0));
				covers(bar.box());
				return true;
			}
		}
		return false;
	}
	if (after("card-zone:", rest)) { // (Stage 1798) what a card's bar and its titles really cover: x its left side, y its right side
		const int i = index_of(rest);
		for (const auto &[k, bar] : m.hud_bars) {
			if (k == i && i >= 0) {
				const Rect z = bar.zone();
				x = z.x;
				y = z.x + z.w;
				covers(z);
				return true;
			}
		}
		return false;
	}
	if (after("card-layer:", rest)) { // (Stage 779) a layer on a card's bar, its middle: "card-layer:<id>@<k>", k from the top
		const size_t at = rest.find('@');
		const int i = index_of(rest.substr(0, at));
		const int want = at == std::string_view::npos ? -1 : std::atoi(std::string(rest.substr(at + 1)).c_str());
		for (const auto &[k, bar] : m.hud_bars) {
			if (k != i || i < 0 || want < 0) {
				continue;
			}
			const ItemView &v = m.view.items[static_cast<size_t>(i)];
			const double held = v.held_ml();
			double whole = 0.0;
			for (const LayerView &l : v.layers) {
				whole += std::max(l.solution_ml(), 0.0) + std::max(l.solid_ml, 0.0);
			}
			double lo = 0.0, hi = held;
			if (v.layers.size() > 1 && whole > 0.0) { // (as layer_at_ml reads them: from the bottom up, each its share of what it holds)
				if (want >= static_cast<int>(v.layers.size())) {
					return false;
				}
				double under = 0.0;
				for (size_t j = v.layers.size(); j-- > 0;) {
					const LayerView &l = v.layers[j];
					const double its = (std::max(l.solution_ml(), 0.0) + std::max(l.solid_ml, 0.0)) * held / whole;
					if (static_cast<int>(j) == want) {
						lo = under;
						hi = under + its;
					}
					under += its;
				}
			} else if (want > 0) {
				return false;
			}
			x = bar.left + 0.5f * bar.w();
			y = bar.y_of(0.5 * (lo + hi));
			covers(bar.box());
			return true;
		}
		return false;
	}
	if (after("knob:", rest)) { // (Stage 779) a burner card's knob: "knob:gas:<id>@<share>" or "knob:air:<id>@<share>", on its ring
		const bool air = rest.rfind("air:", 0) == 0;
		if (!air && rest.rfind("gas:", 0) != 0) {
			return false;
		}
		const std::string_view of = rest.substr(4);
		const size_t at = of.find('@');
		const int i = index_of(of.substr(0, at));
		Impl::BurnerCard c;
		const std::vector<int> cards = m.hud_items();
		if (i < 0 || at == std::string_view::npos || std::none_of(cards.begin(), cards.end(), [&](int k) { return m.burner_card(k, c) && c.burner == i; }) || c.burner != i || (air && !m.view.items[static_cast<size_t>(i)].gas)) {
			return false;
		}
		const double share = std::clamp(std::atof(std::string(of.substr(at + 1)).c_str()), 0.0, 1.0);
		const double a = (225.0 - 270.0 * share) * Impl::STREAM_PI / 180.0;
		x = (air ? c.air_x : c.gas_x) + Impl::KNOB_RING * static_cast<float>(chem::portable::cos(a));
		y = c.knob_y - Impl::KNOB_RING * static_cast<float>(chem::portable::sin(a));
		covers(Rect{ (air ? c.air_x : c.gas_x) - Impl::KNOB_REACH, c.knob_y - Impl::KNOB_REACH, 2.0f * Impl::KNOB_REACH, 2.0f * Impl::KNOB_REACH });
		return true;
	}
	if (after("collar:", rest)) { // (Stage 523) a Bunsen's air: "collar:<id>@<share>" on its slider, "collar:<id>:follow" its button
		const size_t at = rest.find('@'), by = rest.rfind(":follow");
		const int i = index_of(rest.substr(0, at != std::string_view::npos ? at : by));
		Rect r;
		if (i < 0 || (at == std::string_view::npos && by == std::string_view::npos)) {
			return false;
		}
		if (at == std::string_view::npos) {
			return m.collar_follow_rect(i, r) && centre(r);
		}
		if (!m.collar_rect(i, r)) {
			return false;
		}
		x = r.x + r.w * static_cast<float>(std::atof(std::string(rest.substr(at + 1)).c_str()));
		y = r.cy();
		covers(r);
		return true;
	}
	if (after("nm:", rest)) {
		// (Stage 55) a spectrophotometer's wavelength: "nm:<id>@<nm>" on its slider, "nm:<id>:+" or ":-" its buttons
		const size_t at = rest.find('@'), by = rest.find(':');
		const int i = index_of(rest.substr(0, std::min(at, by)));
		Rect r;
		if (i < 0 || !m.valve_rect(i, r)) {
			return false;
		}
		if (at != std::string_view::npos) {
			x = r.x + r.w * static_cast<float>(m.nm_share(std::atof(std::string(rest.substr(at + 1)).c_str())));
			y = r.cy();
			covers(r);
			return true;
		}
		for (const auto &[name, b] : m.spectro_buttons(i)) {
			if (by != std::string_view::npos && rest.substr(by + 1) == name) {
				return centre(b);
			}
		}
		return false;
	}
	if (after("cell:", rest)) {
		// (Stage 56) a spectrophotometer's cell holder: "cell:<id>" its switch, ":-" or ":+" 5 C down or up
		const size_t by = rest.find(':');
		const int i = index_of(rest.substr(0, by));
		if (i < 0) {
			return false;
		}
		const std::string want = by == std::string_view::npos ? "holder" : rest.substr(by + 1) == "-" ? "h-" : "h+";
		for (const auto &[name, b] : m.spectro_buttons(i)) {
			if (name == want) {
				return centre(b);
			}
		}
		return false;
	}
	if (after("blank:", rest)) {
		const int i = index_of(rest);
		if (i >= 0) {
			for (const auto &[name, b] : m.spectro_buttons(i)) {
				if (name == "blank") {
					return centre(b);
				}
			}
		}
		return false;
	}
	if (after("divider:", rest)) {
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.divider_rect(i, r) && centre(r);
	}
	if (after("stir:", rest)) {
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.stir_rect(i, r) && centre(r);
	}
	if (after("lock:", rest)) {
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.lock_rect(i, r) && centre(r);
	}
	if (after("screw:", rest)) {
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.screw_rect(i, r) && centre(r);
	}
	if (after("pump:", rest)) { // (Stage 101)
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.pump_rect(i, r) && centre(r);
	}
	if (after("hold:", rest) || after("free:", rest)) { // (Stage 278) a syringe's plunger held at a typed volume, let go
		const bool holds = what.substr(0, 5) == "hold:";
		const int i = index_of(rest);
		Rect h, f;
		return i >= 0 && m.hold_rects(i, h, f) && (holds || m.view.items[static_cast<size_t>(i)].plunger_held) && centre(holds ? h : f);
	}
	if (after("volts:", rest) || after("amps:", rest)) { // (Stage 151) a supply's set buttons
		const bool volts = what.substr(0, 6) == "volts:";
		const int i = index_of(rest);
		Rect v, a;
		return i >= 0 && m.supply_rects(i, v, a) && centre(volts ? v : a);
	}
	if (after("button:", rest)) { // (Stage 608) a safety burner's button
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.safety_button_rect(i, r) && centre(r);
	}
	if (after("light:", rest) || after("snuff:", rest)) { // (Stage 124) a spirit burner's buttons
		const bool lights = what.substr(0, 6) == "light:";
		const int i = index_of(rest);
		Rect light, snuff;
		return i >= 0 && m.spirit_rects(i, light, snuff) && centre(lights ? light : snuff);
	}
	for (const char *f : { "lid:", "spin:", "unload:", "rpm:", "timer:" }) { // (Stage 468) a centrifuge's controls
		if (after(f, rest)) {
			const bool minus = rest.size() > 2 && rest.substr(rest.size() - 2) == ":-", plus = rest.size() > 2 && rest.substr(rest.size() - 2) == ":+";
			const int i = index_of(minus || plus ? rest.substr(0, rest.size() - 2) : rest);
			Ui::Impl::SpinControls c;
			if (i < 0 || !m.spin_rects(i, c)) {
				return false;
			}
			const std::string_view which(f);
			return centre(which == "lid:" ? c.lid : which == "spin:" ? c.start : which == "unload:" ? c.unload : which == "rpm:" ? (minus ? c.slower : c.faster) : (minus ? c.shorter : c.longer));
		}
	}
	for (const char *f : { "beam:", "scan:" }) {
		// (Stage 546) an analytical ultracentrifuge's scan: "beam:<id>:-" or ":+" its wavelength, "scan:<id>:-" or ":+" its
		// cursor, "scan:<id>@<mm>" the cursor put there on the plot
		if (after(f, rest)) {
			const size_t at = rest.find('@');
			const bool minus = rest.size() > 2 && rest.substr(rest.size() - 2) == ":-", plus = rest.size() > 2 && rest.substr(rest.size() - 2) == ":+";
			const int i = index_of(at != std::string_view::npos ? rest.substr(0, at) : minus || plus ? rest.substr(0, rest.size() - 2) : rest);
			Ui::Impl::ScanControls c;
			if (i < 0 || !m.scan_rects(i, c)) {
				return false;
			}
			const bool beam = std::string_view(f) == "beam:";
			if (minus || plus) {
				return centre(beam ? (minus ? c.shorter : c.longer) : (minus ? c.inner : c.outer));
			}
			if (beam || at == std::string_view::npos) {
				return false;
			}
			const scan::Model &s = scan::model();
			x = c.plot.x + c.plot.w * static_cast<float>((std::atof(std::string(rest.substr(at + 1)).c_str()) - s.inner_mm) / (s.outer_mm - s.inner_mm));
			y = c.plot.cy();
			covers(c.plot);
			return true;
		}
	}
	if (after("wipe:", rest)) { // (Stage 474)
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.wipe_rect(i, r) && centre(r);
	}
	if (what.substr(0, 6) == "label:") { // (Stage 1245) a vessel's HUD label: the screen's own, at no view
		if (const std::optional<Rect> chip = m.ring_chip(what)) { // (Stage 1246)
			return centre(*chip);
		}
		const Impl::HudLabel *l = m.hud_label(what);
		return l != nullptr && centre(l->rect());
	}
	if (after("relabel:", rest)) { // (Stage 1170) the chosen vessel's "label" button, its field while typed
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.relabel_rect(i, r) && centre(r);
	}
	if (after("tare:", rest)) { // (Stage 50)
		const int i = index_of(rest);
		Rect r;
		return i >= 0 && m.tare_rect(i, r) && centre(r);
	}
	if (after("report:", rest)) { // (Stage 54)
		if (!m.report_active()) {
			return false;
		}
		if (rest == "check") {
			return centre(m.report_check());
		}
		const int k = std::atoi(std::string(rest).c_str());
		if (k < 0 || k >= static_cast<int>(m.tutorial->report().size())) {
			return false;
		}
		if (const size_t colon = rest.find(':'); colon != std::string_view::npos) {
			// (Stage 85) "report:K:I", a choice's chip
			const int i = std::atoi(std::string(rest.substr(colon + 1)).c_str());
			return i >= 0 && i < static_cast<int>(m.tutorial->report()[static_cast<size_t>(k)].choices.size()) && centre(m.report_chip(k, i));
		}
		return centre(m.report_field(k));
	}
	if (after("predict:", rest)) { // (Stage 55) a prediction's field, by its order among them; "make"
		if (!m.predict_shown()) {
			return false;
		}
		if (rest == "make") {
			return centre(m.guess_make());
		}
		const int n = std::atoi(std::string(rest).c_str());
		return n >= 0 && n < static_cast<int>(m.predicted_items().size()) && centre(Impl::guess_field(n));
	}
	if (what.starts_with("reference:")) { // (Stage 1486) a table's row, its source marker and box, its "why", while its page is shown
		Rect r;
		if (m.notebook_open && m.notebook_tab == 2 && m.ref_locate(what, r)) {
			return centre(r);
		}
		for (const RefMap &host : m.ref_hosts()) { // (Stage 1712) the panel's page, in its host
			const Impl::RefScope scope(m, &host);
			if (!host.notebook && m.tables_hosting && m.ref_locate(what, r)) {
				return centre(host.to_host(r));
			}
		}
		return false;
	}
	if (what.starts_with("ptable:") || what.starts_with("compendium:") || what.starts_with("mixtures:") || what.starts_with("page:")) {
		// (Stage 1649) the compendium's body, in the host that shows it (the notebook's first, then the reference tab): where it is shown on the screen
		std::vector<RefMap> hosts = m.ref_hosts();
		if (what.starts_with("mixtures:") && m.notebook_open && m.notebook_tab == 2) { // (Stage 1730: the notebook shows that list too, its body or not)
			hosts.insert(hosts.begin(), ref_map_of(REF_DESIGN, true));
		}
		for (const RefMap &host : hosts) {
			const Impl::RefScope scope(m, &host);
			if (Rect r; m.body_locate(what, r)) {
				return centre(host.to_host(r));
			}
		}
		return false;
	}
	if (what.starts_with("tables:")) { // (Stage 1712) a button of the tables' panel, while it is shown
		Rect r;
		return m.tables_rect(what, r) && centre(r);
	}
	if (what == "notebook") { // (Stage 54)
		return centre(Impl::notebook_button());
	}
	if (after("notebook:", rest)) {
		// (Stage 58) on the tab that shows it: the calculator's, the reference's, the notebook's own
		const std::string name(rest);
		if (name.rfind("reaction:", 0) == 0 || name.rfind("metal:", 0) == 0 || name.rfind("acid:", 0) == 0 || name == "list") { // (Stage 1173) a row wholly in sight; the list (Stage 1368: the acids' too)
			Rect row_box;
			return m.notebook_open && m.list_rect(name, row_box) && centre(row_box);
		}
		if (name.rfind("ref:", 0) == 0) { // (Stage 1486) a page's button in the strip: only the pages this bench gives
			for (int k = 0; k < Impl::PAGE_COUNT; ++k) {
				if (name.substr(4) == Impl::PAGES[k]) {
					Rect strip;
					return m.notebook_open && m.notebook_tab == 2 && m.ref_button(k, strip) && centre(strip);
				}
			}
			return false;
		}
		const int tab = name.rfind("calc:", 0) == 0 ? 1 : name.rfind("ref:", 0) == 0 ? 2 : name.rfind("plan:", 0) == 0 ? 3 : name.rfind("tab:", 0) == 0 || name == "close" ? m.notebook_tab : 0;
		if (name.rfind("plan:", 0) == 0 && name.find_first_of("0123456789") != std::string::npos && std::atoi(name.c_str() + name.rfind(':') + 1) >= static_cast<int>(m.plan_reactions.size())) {
			return false;
		}
		if (name.rfind("calc:field:", 0) == 0 && std::atoi(name.c_str() + 11) >= static_cast<int>(m.calc_fields_of().size())) {
			return false;
		}
		if ((name.rfind("format:", 0) == 0 || name == "save" || name == "export:panel") && !m.export_open) {
			return false; // (Stage 205) the export panel's, while it is open
		}
		if ((name.rfind("log:", 0) == 0 || name == "unlog") && std::none_of(m.view.notebook.begin(), m.view.notebook.end(), [](const NoteEntry &e) { return !e.quantity.item.empty(); })) {
			return false; // (Stage 1462) the log's buttons, drawn only once a reading is recorded: none, nowhere (as its press does)
		}
		return m.notebook_open && m.notebook_tab == tab && centre(Impl::notebook_rect(name));
	}
	if (after("record:", rest)) {
		const size_t colon = rest.find(':');
		if (colon == std::string_view::npos || m.selected < 0 || m.id(m.selected) != rest.substr(0, colon)) {
			return false;
		}
		for (const auto &[w, r] : m.record_buttons()) {
			if (w == rest.substr(colon + 1)) {
				return centre(r);
			}
		}
		return false;
	}
	Rect signal;
	if (m.signal_rect(what, signal)) {
		return centre(signal);
	}
	if (!m.chips_shown()) {
		return false; // (Stage 738: pinned, or the hovered pair's)
	}
	// (Stage 686) each found where paint_panel draws it: no button of the menu's unseen in the element tree; and, with no
	// liquid left, where the tutorial's step asks for it ("pour it all again": the press sets the vessel back, Stage 256)
	const ItemView &source = m.view.items[static_cast<size_t>(m.pair_from())];
	const bool pours = source.kind != "burner" && !m.has_chip("drop") && source.liquid_ml > 0.0; /* (Stage 1664: nor a dropper's, which lets drops go: no slider) */ // (Stage 783: a burner's fuel is not poured)
	const auto pours_or_asked = [&](const char *click) { return pours || (m.tutorial && m.asks_click(click)); };
	if (what == "panel:zone:tl" || what == "panel:zone:br" || what == "panel:pair:tl" || what == "panel:pair:br") { // (Stage 1745: the hover zone's corners, as main holds the chips by it, and joined with the faint pair)
		const Rect z = what.rfind("panel:zone", 0) == 0 ? m.chip_ring().zone : m.pair_zone();
		x = what.back() == 'l' ? z.x : z.x + z.w;
		y = what.back() == 'l' ? z.y : z.y + z.h;
		return true;
	}
	if (what == "panel:head") { // (Stage 1745: where the grey card stands or stood: while the faint pair stands, a press there is the pair's)
		return centre(m.chip_ring().head);
	}
	if (what == "panel:pour") {
		return pours_or_asked("panel:pour") && centre(m.pour_button());
	}
	if (what == "panel:gentle") {
		return pours_or_asked("panel:gentle") && centre(m.gentle_button());
	}
	if (what == "panel:invert") {
		return m.has_chip("invert") && centre(m.invert_button()); // (Stage 738: the chips hide it in a guided step that does not ask)
	}
	if (what == "panel:cancel") {
		return centre(m.cancel_button());
	}
	if (what == "panel:mark") { // (Stage 52)
		return pours && Impl::has_mark(m.view.items[static_cast<size_t>(m.pair_to())]) && !Impl::has_mark(m.view.items[static_cast<size_t>(m.pair_from())]) && centre(m.mark_button());
	}
	if (what == "panel:tube" || what == "panel:attach") { // (Stage 79)
		return m.could_join() && (m.view.items[static_cast<size_t>(m.pair_to())].syringe == (what == "panel:tube")) && centre(m.join_button());
	}
	if (what == "panel:bridge") { // (Stage 110)
		return m.could_bridge() && centre(m.bridge_button());
	}
	if (what == "panel:stand") { // (Stage 71)
		return m.could_stand() && centre(m.stand_button());
	}
	if (what == "panel:drop") { // (Stage 1664)
		return m.has_chip("drop") && centre(m.chip_rect("drop"));
	}
	if (what == "panel:heat") { // (Stage 783)
		return m.has_chip("heat") && centre(m.chip_rect("heat"));
	}
	if (what == "panel:amount") { // (Stage 50)
		return m.panel && m.view.items[static_cast<size_t>(m.pair_from())].kind != "burner" && !m.has_chip("drop") && centre(m.amount_field());
	}
	if (pours_or_asked("panel:slider@") && after("panel:slider@", rest)) {
		const Rect r = m.pour_slider();
		// (Stage 572) a share of the track; its end the track's last pixel, the slider's "all of it" (one past it is off the track)
		x = std::min(r.x + r.w * static_cast<float>(std::atof(std::string(rest).c_str())), r.x + r.w - 0.5f);
		y = r.cy();
		covers(r);
		return true;
	}
	if (after("panel:tip:", rest)) {
		for (const auto &[species, r] : m.tip_buttons()) {
			if (species == rest) {
				return centre(r);
			}
		}
	}
	return false;
}

} // namespace lab
