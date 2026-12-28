#!/usr/bin/env python3
"""The inbox's efficiency monitor (the user, 2026-12-23: alert when efficiency drops; hourly, daily, weekly). The target
every session maximises: landings per usage week (docs/WORKFLOW.md, "The target"). (Stage 1009) in the repository, so
that every session reads the number: `make efficiency`.

  python3 -I tools/efficiency.py              # the number now, for any session: nothing written, usage as last measured
  python3 -I tools/efficiency.py --record [--usage]   # the inbox's hourly run: efficiency.log and efficiency.json written
                                              # (--usage asks `claude -p /usage` with haiku: about one small call)
Game stages: main's first-parent "Merge Stage" commits that changed the game's own files (tools/landing_kind.py, Stage 1674).
Thresholds were set before reading today's numbers: change them only on the user's word.
"""
import json, os, re, subprocess, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import landing_kind  # noqa: E402

HERE = os.path.expanduser("~/Library/Caches/chem-game-v2/inbox")  # (the inbox's state, shared by every worktree)
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WEEK = 7 * 86400
QUEUE = os.path.expanduser("~/Library/Caches/chem-game-v2/land/queue.json")
STATE = os.path.join(HERE, "efficiency.json")
LOG = os.path.join(HERE, "efficiency.log")
RESET_AT = 1798246800  # Sat 2026-12-26 01:00 UTC: a weekly reset; (Stage 1009) the next ones a week on each, by themselves
USER_RESET = 1798019400  # when usage was last set to 0 % by hand: the user's reset, 2026-12-23 09:50 UTC


def resets(now):
	"""(Stage 1009) The next weekly reset after NOW, and when this window began (the last reset, or the user's own)."""
	nxt = RESET_AT + max(0, -(-(now - RESET_AT) // WEEK)) * WEEK if now >= RESET_AT else RESET_AT
	return nxt, max(nxt - WEEK, USER_RESET)


RESET, WINDOW_START = resets(int(time.time()))
EXPECTED = ["Wall", "Screen", "Pack", "Torch", "Artifact", "Year1", "Sep", "Mishap", "Sound", "Flow",
            "Gate", "Chem", "Watch", "Puzzle", "Playtest"]  # sessions the user keeps open; edit when one is closed or created

# thresholds
GAME_6H_MIN = 6          # fewer game stages than this in 6 h: alert (under 1 an hour)
GAME_24H_DROP = 0.7      # the last 24 h under 70 % of the 24 h before: alert
QUEUE_OLDEST_H = 6       # a queued stage older than this: alert
USAGE_LOW = 85           # on pace for under this % at the reset: alert (the user wants about 100 %)
USAGE_HIGH = 100         # on pace past this before the reset: alert (100 % stops every session)



def sh(cmd, cwd=REPO, timeout=90):
	try:
		return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout).stdout
	except Exception:
		return ""


def landed(now):
	sh(["git", "fetch", "-q", "origin", "main"])
	out = sh(["git", "log", "origin/main", "--first-parent", "--merges", "--since=@%d" % min(now - 2 * 86400, WINDOW_START)]
	         + landing_kind.ARGS)
	kinds = landing_kind.rows(out)
	uniq = [(t, n, kind != "tooling") for t, n, kind in kinds]
	non_fix = lambda a, b: sum(1 for t, _, kind in kinds if a <= t < b and kind == "game")  # (Stage 1711: "game" below has the fixes in it)
	def count(a, b, game_only):
		return sum(1 for t, _, g in uniq if a <= t < b and (g or not game_only))
	return {"all_win": count(WINDOW_START, now + 1, False), "game_win": count(WINDOW_START, now + 1, True),
	        "all_6h": count(now - 6 * 3600, now + 1, False),
	        "game_1h": count(now - 3600, now + 1, True), "game_6h": count(now - 6 * 3600, now + 1, True),
	        "game_24h": count(now - 86400, now + 1, True), "game_prev24h": count(now - 2 * 86400, now - 86400, True),
	        "all_24h": count(now - 86400, now + 1, False), "non_fix_win": non_fix(WINDOW_START, now + 1),
	        "non_fix_6h": non_fix(now - 6 * 3600, now + 1), "non_fix_24h": non_fix(now - 86400, now + 1)}


def queue(now):
	try:
		q = json.load(open(QUEUE))
	except Exception:
		return {"queued": -1, "oldest_h": 0, "oldest": ""}
	if not q:
		return {"queued": 0, "oldest_h": 0, "oldest": ""}
	o = min(q, key=lambda e: e.get("at", now))
	return {"queued": len(q), "oldest_h": round((now - o.get("at", now)) / 3600, 1), "oldest": o.get("branch", "")}


def sessions():
	try:
		a = json.loads(sh([os.path.expanduser("~/.local/bin/claude"), "agents", "--json"], timeout=30) or "[]")
	except Exception:
		return None
	live = {x.get("name") for x in a}
	return [n for n in EXPECTED if n not in live]


def usage():
	out = sh([os.path.expanduser("~/.local/bin/claude"), "-p", "/usage", "--model", "haiku"],
	         cwd="/private/tmp/claude-501", timeout=90)
	m = re.search(r"Current week \(all models\):\s*(\d+)% used", out)
	return int(m.group(1)) if m else None


def to_migrate():
	"""(Stage 1040) data/references_todo.json's length on main: the entries whose works are not cited by id yet."""
	r = subprocess.run(["git", "show", "origin/main:data/references_todo.json"], cwd=REPO, capture_output=True, text=True)
	try:
		return len(json.loads(r.stdout)["entries"]) if r.returncode == 0 else None
	except (ValueError, KeyError):
		return None


def main():
	now = int(time.time())
	st = {}
	if os.path.exists(STATE):
		try:
			st = json.load(open(STATE))
		except Exception:
			st = {}
	L, Q = landed(now), queue(now)
	missing = sessions()
	alerts = []
	if L["game_6h"] < GAME_6H_MIN:
		alerts.append("game stages landed in 6 h: %d (under %d)" % (L["game_6h"], GAME_6H_MIN))
	if L["game_prev24h"] and L["game_24h"] < GAME_24H_DROP * L["game_prev24h"]:
		alerts.append("game stages in 24 h: %d, the 24 h before: %d" % (L["game_24h"], L["game_prev24h"]))
	if Q["oldest_h"] > QUEUE_OLDEST_H:
		alerts.append("oldest queued: %s, %.1f h" % (Q["oldest"], Q["oldest_h"]))
	if missing:
		alerts.append("sessions not running: " + ", ".join(missing))
	u = None
	record = "--record" in sys.argv
	if not record:  # (Stage 1009) a session's look: the usage as the inbox last measured it (within 3 h), nothing asked
		last = (st.get("usage") or [[0, None]])[-1]
		u = last[1] if now - last[0] <= 3 * 3600 else None
	if record and "--usage" in sys.argv:
		u = usage()
		if u is not None:
			hist = st.get("usage", [])
			hist.append([now, u])
			st["usage"] = hist[-200:]
			past = [h for h in hist if now - h[0] >= 3 * 3600 and h[1] <= u]
			if past:
				t0, u0 = past[-1]
				rate = (u - u0) / max(1, (now - t0) / 3600)
				at_reset = u + rate * max(0, RESET - now) / 3600
				st["usage_rate"] = rate
				if at_reset < USAGE_LOW:
					alerts.append("usage on pace for %.0f %% at the reset (%.2f %%/h): room for more work" % (at_reset, rate))
				if at_reset > USAGE_HIGH:
					alerts.append("usage on pace for %.0f %% at the reset (%.2f %%/h): over" % (at_reset, rate))
				if L["game_24h"] and rate > 0:
					st["game_per_pct"] = round(L["game_24h"] / (rate * 24), 2)
	# THE METRIC (the user, 2026-12-23): landings this usage week, projected. Two ceilings: the landing rate (last 6 h)
	# over the hours left, and the usage left at this window's landings per %. The lower one binds.
	hours_left = max(0, RESET - now) / 3600
	week = {}
	if u:
		for k, w, r6 in (("all", L["all_win"], L["all_6h"]), ("game", L["game_win"], L["game_6h"]), ("non_fix", L["non_fix_win"], L["non_fix_6h"])):
			by_rate = w + r6 / 6 * hours_left
			by_usage = w / u * 100
			week[k] = (round(min(by_rate, by_usage)), round(by_rate), round(by_usage), round(w / u, 2))
		st["week"] = week
		p, br, bu, per = week["all"]
		if br < bu * 0.85:
			alerts.append("usage-idle: at the last 6 h's landing rate the week ends at %d landings, while the usage left would carry %d: land faster (usage is not the limit)" % (br, bu))
		hist = st.get("week_hist", [])
		hist.append([now, week["all"][0], week["game"][0]])
		st["week_hist"] = hist[-300:]
		day = [h for h in hist if 20 * 3600 <= now - h[0] <= 28 * 3600]
		if day and week["all"][0] < 0.85 * day[0][1]:
			alerts.append("projected weekly landings %d, a day ago %d" % (week["all"][0], day[0][1]))
	line = "%s game with fixes 1h/6h/24h %d/%d/%d (prev 24h %d; non-fix 24h %d; all 24h %d), queue %s (oldest %s %.1f h)%s%s" % (
		time.strftime("%m-%d %H:%M", time.gmtime(now)), L["game_1h"], L["game_6h"], L["game_24h"], L["game_prev24h"],
		L["non_fix_24h"], L["all_24h"], Q["queued"], Q["oldest"], Q["oldest_h"],
		"" if u is None else ", usage %d %%" % u,
		"" if "game_per_pct" not in st else ", %.2f game stages with fixes per %%" % st["game_per_pct"])
	left = to_migrate()
	if left is not None:
		line += ", references to migrate %d" % left  # (Stage 1040: the citations' migration, seen to fall)
	if week:
		line = ("WEEK: projected %d landings (%d game with fixes, %d non-fix); by rate %d, by usage %d; %.2f landings per %% (%.2f game with fixes, %.2f non-fix) | " % (
			week["all"][0], week["game"][0], week["non_fix"][0], week["all"][1], week["all"][2], week["all"][3], week["game"][3], week["non_fix"][3])) + line
	if not record:
		print(line)
		for a in alerts:
			print("ALERT", a)
		return
	st["last"] = {"at": now, "line": line, "alerts": alerts}
	json.dump(st, open(STATE, "w"))
	with open(LOG, "a") as f:
		f.write(line + "".join("\n  ALERT " + a for a in alerts) + "\n")
	print(line)
	for a in alerts:
		print("ALERT", a)


def self_test():
	# (Stage 1009) the window moves a week on at each reset, by itself
	assert resets(RESET_AT - 3600) == (RESET_AT, USER_RESET)
	assert resets(RESET_AT) == (RESET_AT, USER_RESET)
	assert resets(RESET_AT + 1) == (RESET_AT + WEEK, RESET_AT)
	assert resets(RESET_AT + WEEK + 5) == (RESET_AT + 2 * WEEK, RESET_AT + WEEK)
	print("efficiency: self-test ok")
	return 0


if __name__ == "__main__":
	sys.exit(self_test()) if sys.argv[1:2] == ["--self-test"] else main()
