extends GutTest

# The Godot host (native/hosts/godot: ChemLab, the game on the C API alone): it
# loads a bench, forwards the pointer, advances frames and paints the draw list.
# The game and its screen are tested natively (make check); this is the wiring.

var _lab: ChemLab

func before_each() -> void:
	_lab = ChemLab.new()
	_lab.tutorial_path = "" # the wiring alone: a tutorial holds the clock while it asks for a gesture
	# and no catalogue (Stage 68: opening every experiment's bench was most of the suite's time; the tests that list
	# them make their own ChemLab), nor the player's progress read or written
	_lab.experiments_path = ""
	_lab.progress_path = ""
	# nor the supplies' pictures captured as it runs (Stage 84: the suite reads none; the native tests hold the capture)
	_lab.capture_pictures = false
	add_child_autofree(_lab)
	await wait_process_frames(2)

func _item(id: String) -> Dictionary:
	var report: Dictionary = JSON.parse_string(_lab.report())
	for item in report["items"]:
		if item["id"] == id:
			return item
	return {}

func _supplied(id: String) -> bool: # (Stage 61) a supply of the bench's, whether or not a copy of it is out
	for supply in JSON.parse_string(_lab.report())["supplies"]:
		if supply["id"] == id:
			return true
	return false

func _drag(what: String, to: String) -> void:
	_lab.reveal(to) # (Stage 290: where it goes first: a square past the fitted view, "whole" pressed, as a hand does)
	var a := _lab.reveal(what) # (Stage 241: a part's box in the cabinet's parts tab; Stage 679: its panel opened by its booknote)
	assert_ne(a, Vector2(-1, -1), what + " is on the screen")
	var carried := what.begins_with("item:")
	_lab.pointer(a.x, a.y, true)
	if carried: # carried (Stage 27): a click picks it up, and a click puts it down
		_lab.pointer(a.x, a.y, false)
	var b := _lab.locate(to)
	if b == Vector2(-1, -1): # (Stage 679) under the panel it came from: the hand off the panels first, and the panel shuts
		_lab.pointer(1450, 32, not carried)
		b = _lab.locate(to)
	assert_ne(b, Vector2(-1, -1), to + " is on the screen")
	if not carried:
		_lab.pointer((a.x + b.x) / 2, (a.y + b.y) / 2, true)
	_lab.pointer(b.x, b.y, true)
	_lab.pointer(b.x, b.y, false)

func test_the_extension_registers_the_host_node() -> void:
	assert_true(ClassDB.class_exists("ChemLab"))
	assert_true(_lab.build_name().begins_with("chem-game-v2 "))

func test_the_main_scene_is_the_host() -> void:
	var scene: PackedScene = load("res://scenes/main.tscn")
	var node := scene.instantiate()
	# (Stage 196) it keeps where the game stands; the player's own resume point neither read nor written here
	assert_eq(node.resume_path, "user://resume.json")
	node.resume_path = ""
	add_child(node)
	assert_true(node is ChemLab)
	# (Stage 186) it records the lab journal: its file taken away with it; (Stage 200) as .part, kept only with the
	# player's approval
	var journal: String = node.journal_path()
	assert_string_starts_with(journal, "user://journals/")
	assert_string_ends_with(journal, ".jsonl.part")
	remove_child(node)
	node.free()
	DirAccess.remove_absolute(journal)

func test_the_lab_journal_is_written_as_it_is_played() -> void:
	# (Stage 186, GAME_SPEC §13.9) a file a run, from the first frame: its header, the lab opened, what was done, and
	# its mark where it ends (the host freed)
	var lab := ChemLab.new()
	lab.tutorial_path = ""
	lab.experiments_path = ""
	lab.progress_path = ""
	lab.capture_pictures = false
	lab.journals_folder = "user://journals-test"
	add_child(lab)
	await wait_process_frames(2)
	var path := lab.journal_path()
	assert_string_starts_with(path, "user://journals-test/")
	assert_string_ends_with(path, ".jsonl.part") # (Stage 200: freed unasked, it stays .part)
	lab.frame(1.0 / 60.0)
	remove_child(lab)
	lab.free()
	var lines := FileAccess.get_file_as_string(path).strip_edges().split("\n")
	assert_gt(lines.size(), 2)
	assert_eq(JSON.parse_string(lines[0])["format"], "chem-journal/1")
	assert_eq(JSON.parse_string(lines[0])["host"], "godot")
	assert_eq(JSON.parse_string(lines[1])["r"], "open")
	assert_eq(JSON.parse_string(lines[lines.size() - 1])["r"], "mark")
	DirAccess.remove_absolute(path)
	DirAccess.remove_absolute("user://journals-test")

func _journalling(folder: String, settings := "", experiments := "", packs := "") -> ChemLab:
	var lab := ChemLab.new()
	if packs != "":
		lab.packs_folder = packs # (Stage 255: read as it is readied)
	lab.settings_path = settings # (Stage 205: read as it is readied)
	lab.dialogs = false
	lab.tutorial_path = ""
	lab.experiments_path = experiments # (Stage 238: the list, and its settings, with one)
	lab.progress_path = ""
	lab.capture_pictures = false
	lab.resume_path = ""
	lab.journals_folder = folder
	add_child(lab)
	return lab

func _click_on(lab: ChemLab, what: String) -> void:
	var at := lab.reveal(what) # (Stage 679: from behind its booknote)
	assert_ne(at, Vector2(-1, -1), what + " is on the screen")
	lab.pointer(at.x, at.y, true)
	lab.pointer(at.x, at.y, false)

func _crc32(bytes: PackedByteArray) -> int:
	var c := 0xFFFFFFFF
	for b in bytes:
		c ^= b
		for i in 8:
			c = (c >> 1) ^ (0xEDB88320 if c & 1 else 0)
	return c ^ 0xFFFFFFFF

func _stored_zip(path: String, entries: Dictionary) -> void: # (a pack is zipped stored: ZIPPacker deflates even at level 0)
	var body := StreamPeerBuffer.new()
	var central := StreamPeerBuffer.new()
	for name in entries:
		var data: PackedByteArray = entries[name]
		var crc := _crc32(data)
		var offset := body.get_position()
		var bytes: PackedByteArray = name.to_utf8_buffer()
		body.put_u32(0x04034b50); body.put_u16(20); body.put_u16(0); body.put_u16(0); body.put_u16(0); body.put_u16(0x21)
		body.put_u32(crc); body.put_u32(data.size()); body.put_u32(data.size()); body.put_u16(bytes.size()); body.put_u16(0)
		body.put_data(bytes); body.put_data(data)
		central.put_u32(0x02014b50); central.put_u16(20); central.put_u16(20); central.put_u16(0); central.put_u16(0); central.put_u16(0); central.put_u16(0x21)
		central.put_u32(crc); central.put_u32(data.size()); central.put_u32(data.size()); central.put_u16(bytes.size()); central.put_u16(0); central.put_u16(0)
		central.put_u16(0); central.put_u16(0); central.put_u32(0); central.put_u32(offset); central.put_data(bytes)
	var at := body.get_position()
	body.put_data(central.data_array)
	body.put_u32(0x06054b50); body.put_u16(0); body.put_u16(0); body.put_u16(entries.size()); body.put_u16(entries.size())
	body.put_u32(central.data_array.size()); body.put_u32(at); body.put_u16(0)
	var out := FileAccess.open(path, FileAccess.WRITE)
	out.store_buffer(body.data_array)
	out.close()

func _clear(folder: String) -> void:
	if DirAccess.dir_exists_absolute(folder):
		for name in DirAccess.get_files_at(folder):
			DirAccess.remove_absolute(folder.path_join(name))
		DirAccess.remove_absolute(folder)

func _done_something(lab: ChemLab) -> void: # a flask out on the bench: a command in the journal
	lab.reveal("square:25,27") # (Stage 290: past the fitted view, "whole" pressed first, as a hand does)
	var a := lab.reveal("item:flask") # (Stage 679: Supplies opened by its booknote)
	lab.pointer(a.x, a.y, true)
	lab.pointer(a.x, a.y, false)
	var b := lab.reveal("square:25,27") # (the hand off the panel: it shuts)
	lab.pointer(b.x, b.y, true)
	lab.pointer(b.x, b.y, false)
	for i in 20:
		lab.frame(1.0 / 60.0)

func test_the_export_panels_formats_are_remembered() -> void:
	# (Stage 205, GAME_SPEC §13.9) the export panel's formats kept in the settings (the submission: retired in Stage 231)
	var folder := "user://journals-formats-test"
	var settings := "user://settings-test.json"
	_clear(folder)
	DirAccess.remove_absolute(settings)
	var lab := _journalling(folder, settings)
	await wait_process_frames(2)
	_done_something(lab)
	for what in ["notebook", "notebook:export", "notebook:format:tex", "notebook:save"]:
		_click_on(lab, what)
		lab.frame(1.0 / 60.0)
	var kept: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(settings))
	assert_eq(kept["export_formats_off"], ["tex"], "LaTeX unticked, and remembered (Stage 206: what was turned off; Stage 238: chem-settings/1)")
	var saved := lab.exports_folder()
	for name in ["lab-report.docx", "lab-report.html", "lab-report.md", "notebook.csv"]:
		assert_true(FileAccess.file_exists(saved.path_join(name)), name + " saved")
	assert_false(FileAccess.file_exists(saved.path_join("lab-report.tex")), "not the format unticked")
	remove_child(lab)
	lab.free()
	# a host opened again saves the formats the player left
	var again := _journalling("", settings)
	await wait_process_frames(2)
	for what in ["notebook", "notebook:export", "notebook:save"]:
		_click_on(again, what)
	again.frame(1.0 / 60.0)
	var later := again.exports_folder()
	assert_ne(later, saved)
	assert_true(FileAccess.file_exists(later.path_join("lab-report.html")))
	assert_false(FileAccess.file_exists(later.path_join("lab-report.tex")), "LaTeX still unticked")
	remove_child(again)
	again.free()
	_clear(folder)
	_clear(saved)
	_clear(later)
	DirAccess.remove_absolute(settings)

func test_the_settings_panel_is_kept_and_answers_the_journals_question() -> void:
	# (Stage 238, GAME_SPEC §13.13) the player's name and "always kept" set in the panel, kept as chem-settings/1;
	# a file of Stage 206's read as before; the close keeps the journal unasked
	var folder := "user://journals-settings-test"
	var settings := "user://settings-panel-test.json"
	_clear(folder)
	var old := FileAccess.open(settings, FileAccess.WRITE)
	old.store_string(JSON.stringify({"export_formats_off": "tex", "folder": "user://somewhere"}))
	old = null
	var lab := _journalling(folder, settings, "res://data/experiments.json")
	await wait_process_frames(2)
	_done_something(lab)
	for what in ["menu:experiments", "menu:settings", "settings:name"]:
		_click_on(lab, what)
		lab.frame(1.0 / 60.0)
	for c in "Ada":
		lab.key(0, c.unicode_at(0)) # (CG_KEY_TEXT)
	lab.key(2, 0) # (CG_KEY_ENTER)
	_click_on(lab, "settings:journals")
	lab.frame(1.0 / 60.0)
	var kept: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(settings))
	assert_eq(kept["format"], "chem-settings/1")
	assert_eq(kept["player"], "Ada")
	assert_eq(kept["journals"], "always")
	assert_eq(kept["export_formats_off"], ["tex"], "the old file's formats carried over")
	assert_eq(kept["folder"], "user://somewhere")
	lab.key(3, 0) # (CG_KEY_ESCAPE: the list closed)
	lab.close_asked()
	assert_false(lab.asking(), "not asked: always kept")
	assert_string_ends_with(lab.journal_path(), ".jsonl")
	assert_true(FileAccess.file_exists(lab.journal_path()))
	remove_child(lab)
	lab.free()
	# the next launch reads them back: its journal opens with the player's name, and is kept unasked
	var again := _journalling(folder, settings)
	await wait_process_frames(2)
	_done_something(again)
	again.close_asked()
	assert_false(again.asking(), "not asked: always kept, read back")
	var journal := again.journal_path()
	assert_true(FileAccess.file_exists(journal))
	var header: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(journal).split("\n")[0])
	assert_eq(header.get("player", ""), "Ada", "the player's name in the journal's header")
	remove_child(again)
	again.free()
	_clear(folder)
	DirAccess.remove_absolute(settings)

func test_the_replay_library_lists_a_folder_of_others_and_opens_one() -> void:
	# (Stage 243, GAME_SPEC §13.14) a journal kept, copied into a friend's folder; another player's game adds the folder:
	# its row in the library, opened, and "next step"
	var mine := "user://journals-library-test"
	var friends := "user://friends-library-test"
	var theirs := "user://journals-library-test-2"
	var settings := "user://settings-library-test.json"
	for f in [mine, friends, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)
	var lab := _journalling(mine)
	await wait_process_frames(2)
	_done_something(lab)
	lab.close_asked()
	_click_on(lab, "journal:keep")
	await wait_process_frames(2)
	var kept := lab.journal_path()
	remove_child(lab)
	lab.free()
	DirAccess.make_dir_recursive_absolute(friends)
	DirAccess.copy_absolute(kept, friends.path_join("from-a-friend.jsonl"))
	var other := _journalling(theirs, settings, "res://data/experiments.json")
	await wait_process_frames(2)
	other.add_replay_folder(ProjectSettings.globalize_path(friends))
	var saved: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(settings))
	assert_eq(saved["replay_folders"], [ProjectSettings.globalize_path(friends)], "the folder kept in the settings")
	_click_on(other, "menu:experiments")
	if other.locate("library:filter") == Vector2(-1, -1):
		_click_on(other, "menu:replays")
	other.frame(1.0 / 60.0)
	_click_on(other, "library:row:0")
	await wait_process_frames(2)
	assert_true(other.replaying(), "the friend's replay opened")
	_click_on(other, "replay:next")
	for i in 30:
		other.frame(1.0 / 30.0)
	assert_eq(other.replay_difference(), "", "played as it was recorded")
	remove_child(other)
	other.free()
	for f in [mine, friends, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)

func test_two_replays_of_a_friends_folder_are_compared_and_watched_side_by_side() -> void:
	# (Stage 249, GAME_SPEC §13.16) a journal kept, copied twice into a friend's folder: the two rows compared, the host
	# reading both journals for the screen, which reads each by playing it
	var mine := "user://journals-compare-test"
	var friends := "user://friends-compare-test"
	var theirs := "user://journals-compare-test-2"
	var settings := "user://settings-compare-test.json"
	for f in [mine, friends, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)
	var lab := _journalling(mine)
	await wait_process_frames(2)
	_done_something(lab)
	lab.close_asked()
	_click_on(lab, "journal:keep")
	await wait_process_frames(2)
	var kept := lab.journal_path()
	remove_child(lab)
	lab.free()
	DirAccess.make_dir_recursive_absolute(friends)
	DirAccess.copy_absolute(kept, friends.path_join("first.jsonl"))
	DirAccess.copy_absolute(kept, friends.path_join("second.jsonl"))
	var other := _journalling(theirs, settings, "res://data/experiments.json")
	await wait_process_frames(2)
	other.add_replay_folder(ProjectSettings.globalize_path(friends))
	_click_on(other, "menu:experiments")
	if other.locate("library:filter") == Vector2(-1, -1):
		_click_on(other, "menu:replays")
	other.frame(1.0 / 60.0)
	_click_on(other, "library:compare:0")
	other.frame(1.0 / 60.0)
	_click_on(other, "library:compare:1")
	other.frame(1.0 / 60.0)
	assert_ne(other.locate("compare:back"), Vector2(-1, -1), "the comparison in the library's place")
	for i in 600:
		if other.locate("compare:clock") != Vector2(-1, -1):
			break
		other.frame(1.0 / 60.0)
	assert_ne(other.locate("compare:clock"), Vector2(-1, -1), "both read: the moment's slider shown")
	# (Stage 250) watched side by side: the two screens over the frame, their transport the screen's; back
	_click_on(other, "compare:side")
	for i in 10:
		other.frame(1.0 / 60.0)
	assert_ne(other.locate("side:play"), Vector2(-1, -1), "side by side, its transport shown")
	_click_on(other, "side:back")
	other.frame(1.0 / 60.0)
	assert_eq(other.locate("side:play"), Vector2(-1, -1), "back to the comparison")
	remove_child(other)
	other.free()
	for f in [mine, friends, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)

func test_two_replays_of_a_level_pack_are_compared_and_watched_side_by_side() -> void:
	# (Stage 255) a pack's replays (Stage 245: rows named "pack:<pack>/replays/<file>") compared as a folder's are: their
	# journals the pack's, as a replay of one opens
	var mine := "user://journals-pack-compare-test"
	var packs := "user://packs-compare-test"
	var theirs := "user://journals-pack-compare-test-2"
	var settings := "user://settings-pack-compare-test.json"
	for f in [mine, packs, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)
	var lab := _journalling(mine)
	await wait_process_frames(2)
	_done_something(lab)
	lab.close_asked()
	_click_on(lab, "journal:keep")
	await wait_process_frames(2)
	var kept := FileAccess.get_file_as_string(lab.journal_path())
	remove_child(lab)
	lab.free()
	DirAccess.make_dir_recursive_absolute(packs)
	var sample := ZIPReader.new()
	assert_eq(sample.open("res://tests/fixtures/sample.zip"), OK)
	var entries := {}
	for name in sample.get_files():
		entries[name] = sample.read_file(name)
	sample.close()
	for name in ["replays/first.jsonl", "replays/second.jsonl"]:
		entries[name] = kept.to_utf8_buffer()
	_stored_zip(packs.path_join("sample.zip"), entries)
	var other := _journalling(theirs, settings, "res://data/experiments.json", packs)
	await wait_process_frames(2)
	_click_on(other, "menu:experiments")
	if other.locate("library:filter") == Vector2(-1, -1):
		_click_on(other, "menu:replays")
	other.frame(1.0 / 60.0)
	_click_on(other, "library:compare:0")
	other.frame(1.0 / 60.0)
	_click_on(other, "library:compare:1")
	other.frame(1.0 / 60.0)
	for i in 600:
		if other.locate("compare:clock") != Vector2(-1, -1):
			break
		other.frame(1.0 / 60.0)
	assert_ne(other.locate("compare:clock"), Vector2(-1, -1), "both of the pack's replays read")
	_click_on(other, "compare:side")
	for i in 10:
		other.frame(1.0 / 60.0)
	assert_ne(other.locate("side:play"), Vector2(-1, -1), "side by side")
	remove_child(other)
	other.free()
	for f in [mine, packs, theirs]:
		_clear(f)
	DirAccess.remove_absolute(settings)

func test_a_journal_is_kept_only_with_the_players_approval_and_watched_again() -> void:
	# (Stage 200, GAME_SPEC §13.9) a run in which nothing was done: not asked about, its journal discarded
	var folder := "user://journals-keep-test"
	_clear(folder)
	var lab := _journalling(folder)
	await wait_process_frames(2)
	lab.close_asked()
	assert_false(lab.asking())
	assert_eq(DirAccess.get_files_at(folder).size(), 0, "nothing kept")
	remove_child(lab)
	lab.free()
	# something done: asked as it closes, and kept on "keep"
	lab = _journalling(folder)
	await wait_process_frames(2)
	_done_something(lab)
	lab.close_asked()
	assert_true(lab.asking())
	_click_on(lab, "journal:keep")
	await wait_process_frames(2)
	assert_false(lab.asking())
	var kept := lab.journal_path()
	assert_string_ends_with(kept, ".jsonl")
	assert_true(FileAccess.file_exists(kept))
	assert_false(FileAccess.file_exists(kept + ".part"))
	# the replays: the one kept, chosen from the menu, watched on the screen as it was played, then back to the lab
	_click_on(lab, "menu:experiments")
	_click_on(lab, "replay:" + kept.get_file())
	await wait_process_frames(2)
	assert_true(lab.replaying())
	assert_ne(lab.locate("replay:back"), Vector2(-1, -1), "the replay's bar")
	for i in 120:
		lab.frame(1.0 / 30.0)
	assert_eq(lab.replay_difference(), "", "the lab as it was recorded")
	_click_on(lab, "replay:back")
	await wait_process_frames(2)
	assert_false(lab.replaying())
	assert_eq(lab.locate("replay:back"), Vector2(-1, -1))
	remove_child(lab)
	lab.free()
	_clear(folder)

func test_the_last_ten_games_journals_stay_without_asking_beside_the_kept_ones() -> void:
	# (Stage 1942, GAME_SPEC §13.9) discarded: among the last ten games'; the kept ones, and a file the game did not name, untouched
	var folder := "user://journals-recent-test"
	var recent := folder.path_join("recent")
	_clear(recent)
	_clear(folder)
	DirAccess.make_dir_recursive_absolute(recent)
	for k in 10:
		FileAccess.open(recent.path_join("2026-01-%02d_00-00-00.jsonl" % (k + 1)), FileAccess.WRITE).store_string("old")
	FileAccess.open(recent.path_join("a note.txt"), FileAccess.WRITE).store_string("mine")
	FileAccess.open(folder.path_join("2025-12-01_00-00-00.jsonl"), FileAccess.WRITE).store_string("kept")
	var lab := _journalling(folder)
	await wait_process_frames(2)
	_done_something(lab)
	lab.close_asked()
	assert_true(lab.asking(), "asked as before")
	var name := lab.journal_path().get_file().trim_suffix(".part")
	_click_on(lab, "journal:discard")
	await wait_process_frames(2)
	assert_false(lab.asking())
	assert_eq(lab.journal_path(), "", "not among the kept")
	assert_eq(DirAccess.get_files_at(folder), PackedStringArray(["2025-12-01_00-00-00.jsonl"]), "the kept one alone, and no .part")
	assert_eq(FileAccess.get_file_as_string(folder.path_join("2025-12-01_00-00-00.jsonl")), "kept")
	var games := DirAccess.get_files_at(recent)
	assert_eq(games.size(), 11, "ten games and the note")
	assert_true(games.has(name) and games.has("a note.txt") and games.has("2026-01-02_00-00-00.jsonl"))
	assert_false(games.has("2026-01-01_00-00-00.jsonl"), "the oldest gone")
	assert_string_contains(FileAccess.get_file_as_string(recent.path_join(name)), '"r":"cmd"')
	remove_child(lab)
	lab.free()
	# a player whose setting is never to keep one: none
	var settings := "user://settings-recent-test.json"
	FileAccess.open(settings, FileAccess.WRITE).store_string('{"format": "chem-settings/1", "journals": "never"}')
	DirAccess.copy_absolute(recent.path_join(name), folder.path_join("2025-12-01_00-00-00.jsonl")) # (one with frames: what the library lists)
	lab = _journalling(folder, settings, "res://data/experiments.json")
	await wait_process_frames(2)
	_click_on(lab, "menu:experiments")
	if lab.locate("library:filter") == Vector2(-1, -1):
		_click_on(lab, "menu:replays")
	lab.frame(1.0 / 60.0)
	assert_ne(lab.locate("library:row:0"), Vector2(-1, -1), "the library lists the kept one")
	assert_eq(lab.locate("library:row:1"), Vector2(-1, -1), "and none of the last ten, though one has the same frames")
	_done_something(lab)
	lab.close_asked()
	assert_false(lab.asking())
	assert_eq(DirAccess.get_files_at(recent).size(), 11, "nothing more")
	assert_eq(DirAccess.get_files_at(folder).size(), 1)
	remove_child(lab)
	lab.free()
	DirAccess.remove_absolute(settings)
	_clear(recent)
	_clear(folder)

func test_f5_writes_the_situation_into_a_folder_of_its_own_and_the_last_ten_stay() -> void:
	# (Stage 1870, GAME_SPEC §13.9 "A report") the state and the journal so far; no picture is taken headless, and it says so
	var folder := "user://journals-report-test"
	var reports := "user://reports-test"
	_clear(folder)
	DirAccess.make_dir_recursive_absolute(reports.path_join("mine")) # (no report: it stays, and is none of the ten)
	for name in DirAccess.get_directories_at(reports): # (what a run before left)
		if name != "mine":
			_clear(reports.path_join(name))
	for k in 11:
		DirAccess.make_dir_recursive_absolute(reports.path_join("2026-01-%02d_00-00-00.000" % (k + 1)))
		FileAccess.open(reports.path_join("2026-01-%02d_00-00-00.000/about.txt" % (k + 1)), FileAccess.WRITE).store_string("old")
	var lab := _journalling(folder)
	lab.reports_folder = reports
	await wait_process_frames(2)
	_done_something(lab)
	lab.key(15, 0) # (CG_KEY_REPORT, F5's; not pushed to the viewport: the suite's other lab would write one too)
	for i in 30:
		lab.frame(1.0 / 60.0)
	var made := DirAccess.get_directories_at(reports)
	assert_eq(made.size(), 11, "ten reports and what is none")
	assert_true(made.has("mine"))
	assert_false(made.has("2026-01-02_00-00-00.000"))
	var newest := ""
	for name in made:
		if name != "mine" and name > newest:
			newest = name
	var state = JSON.parse_string(FileAccess.get_file_as_string(reports.path_join(newest).path_join("lab.json")))
	assert_eq(state["format"], "chem-resume/1")
	assert_string_contains(FileAccess.get_file_as_string(reports.path_join(newest).path_join("journal.jsonl")), "\"r\":\"cmd\"")
	assert_string_contains(FileAccess.get_file_as_string(reports.path_join(newest).path_join("about.txt")), "no picture could be taken")
	assert_false(lab.asking(), "no question")
	remove_child(lab)
	lab.free()
	for name in DirAccess.get_directories_at(reports):
		_clear(reports.path_join(name))
	DirAccess.remove_absolute(reports)
	_clear(folder)

func test_a_journal_a_run_left_unasked_is_asked_about_at_the_next_launch() -> void:
	# (Stage 200) freed without the question (as a run that ends badly): asked about at the next launch, discarded
	# on "discard"; one with nothing done in it discarded unasked
	var folder := "user://journals-left-test"
	_clear(folder)
	var lab := _journalling(folder)
	await wait_process_frames(2)
	_done_something(lab)
	var left := lab.journal_path()
	remove_child(lab)
	lab.free()
	assert_true(FileAccess.file_exists(left))
	var again := _journalling(folder)
	await wait_process_frames(2)
	assert_true(again.asking())
	_click_on(again, "journal:discard")
	await wait_process_frames(2)
	assert_false(again.asking())
	assert_false(FileAccess.file_exists(left))
	var this_run := again.journal_path()
	remove_child(again)
	again.free()
	var third := _journalling(folder) # (the second run did nothing: its .part discarded unasked)
	await wait_process_frames(2)
	assert_false(third.asking())
	assert_false(FileAccess.file_exists(this_run))
	remove_child(third)
	third.free()
	_clear(folder)

func _resuming(path: String) -> ChemLab:
	var lab := ChemLab.new()
	lab.tutorial_path = ""
	lab.experiments_path = ""
	lab.progress_path = ""
	lab.capture_pictures = false
	lab.resume_path = path
	add_child(lab)
	return lab

func test_the_game_resumes_where_it_was_left() -> void:
	# (Stage 196, GAME_SPEC §13.9) kept as the node goes: the lab's save and the screen's work (the notebook left
	# open); the next opens there, the notebook's tabs on the screen
	var path := "user://resume-test/resume.json"
	var lab := _resuming(path)
	await wait_process_frames(2)
	var at := lab.reveal("notebook") # (Stage 779: in the clock's menu)
	lab.pointer(at.x, at.y, true)
	lab.pointer(at.x, at.y, false)
	lab.frame(1.0 / 60.0)
	assert_ne(lab.locate("notebook:tab:calculator"), Vector2(-1, -1), "the notebook is open")
	remove_child(lab)
	lab.free()
	var kept: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(path))
	assert_eq(kept["format"], "chem-resume/1")
	assert_true(kept["screen"]["panels"]["notebook"])
	var again := _resuming(path)
	await wait_process_frames(2)
	assert_ne(again.locate("notebook:tab:calculator"), Vector2(-1, -1), "the notebook is open again")
	remove_child(again)
	again.free()
	# one that does not open: set aside as .bad, the bench as it opens
	var broken := FileAccess.open(path, FileAccess.WRITE)
	broken.store_string("{\"format\": \"chem-resume/1\"}")
	broken.close()
	var fresh := _resuming(path)
	await wait_process_frames(2)
	assert_true(FileAccess.file_exists(path + ".bad"))
	assert_eq(fresh.locate("notebook:tab:calculator"), Vector2(-1, -1), "the bench as it opens")
	remove_child(fresh)
	fresh.free()
	for name in ["resume.json", "resume.json.bad"]:
		DirAccess.remove_absolute("user://resume-test/" + name)
	DirAccess.remove_absolute("user://resume-test")

func test_it_opens_the_bench_with_everything_in_supplies() -> void:
	# (Stage 61) what the bench gives without a square is a supply, no item until a copy of it is taken out
	assert_true(_supplied("flask"))
	assert_true(_supplied("burner"))
	assert_eq(_item("flask"), {})
	assert_eq(_lab.message(), "")

func test_dragging_puts_equipment_on_the_bench_and_together() -> void:
	_drag("item:flask", "square:25,27")
	assert_eq(_item("flask")["place"], "bench")
	_drag("item:burner", "item:flask")
	assert_eq(_item("burner")["under"], "flask")
	_drag("item:balloon", "item:flask")
	assert_eq(_item("balloon")["on"], "flask")
	_drag("item:condenser", "item:flask")
	assert_string_contains(_lab.message(), "taken")

func test_reveal_finds_what_is_on_the_screen_and_nothing_that_is_nowhere() -> void:
	# (Stage 101) locate after scrolling it into sight, as a hand turns the wheel (cg_ui_reveal: screenshot.gd's clicks)
	assert_eq(_lab.reveal("item:flask"), _lab.locate("item:flask"), "what is in sight, where it is")
	assert_ne(_lab.reveal("item:flask"), Vector2(-1, -1))
	assert_eq(_lab.reveal("item:nothing"), Vector2(-1, -1), "what is nowhere: none, and the search ends")

func test_it_opens_with_the_tutorial_and_follows_it() -> void:
	assert_eq(_lab.tutorial(), PackedInt32Array([-1, 0, 0, 1]), "none when its path is empty; strict as opened")
	_lab = ChemLab.new()
	assert_true(_lab.capture_pictures, "as opened, it captures the supplies' pictures it lacks (Stage 84)")
	_lab.capture_pictures = false # (what this asks of it reads none)
	add_child_autofree(_lab)
	await wait_process_frames(2)
	assert_eq(_lab.tutorial_path, "res://data/tutorials/demo.json")
	var t := _lab.tutorial()
	assert_eq(t.size(), 4)
	assert_eq(t[3], 1, "strict")
	assert_eq(t[0], 0, "running")
	assert_eq(t[1], 0, "at its first step")
	assert_gt(t[2], 20)
	_lab.frame(1.0)
	assert_eq(int(JSON.parse_string(_lab.report())["step"]), 0, "the clock waits while it asks for a gesture")
	_drag("item:burner", "square:25,27")
	assert_string_contains(_lab.message(), "Not now", "anything but the step's gesture is refused")
	_drag("item:flask", "square:25,27")
	assert_eq(_lab.tutorial()[1], 1, "the flask on the bench passes the first step")

func test_it_lists_the_experiments_and_a_free_tutorial_takes_any_gesture() -> void:
	_lab = ChemLab.new()
	_lab.capture_pictures = false # (Stage 84: what this asks of it reads none)
	add_child_autofree(_lab)
	await wait_process_frames(2)
	assert_eq(_lab.experiments_path, "res://data/experiments.json")
	assert_eq(_lab.experiment(), "demo", "the demo, as opened, is the catalogue's first")
	_lab.set_strict(false)
	assert_eq(_lab.tutorial()[3], 0, "free")
	_drag("item:burner", "square:33,27")
	assert_eq(_lab.message(), "", "free: a gesture the step does not ask for is taken")
	assert_eq(_item("burner")["place"], "bench")
	assert_true(_lab.choose("vacuum"), "an experiment opened by its id")
	assert_eq(_lab.experiment(), "vacuum")
	assert_eq(_item("flask")["place"], "bench", "the vacuum's bench")
	assert_eq(_lab.tutorial()[3], 0, "the mode stays")
	assert_false(_lab.choose("kettle"))

func _click(what: String) -> void:
	var a := _lab.reveal(what) # (Stage 679: from behind its booknote)
	assert_ne(a, Vector2(-1, -1), what + " is on the screen")
	_lab.pointer(a.x, a.y, false)
	_lab.pointer(a.x, a.y, true)
	_lab.pointer(a.x, a.y, false)

func test_a_timer_typed_in_rings_an_alarm_and_pauses_the_clock() -> void:
	_drag("drawer:timer", "square:15,16")
	_click("edit:value")
	# (Stage 1861) Ctrl+V asks for the clipboard (none, headless) and types no "v"
	var ask := InputEventKey.new()
	ask.pressed = true
	ask.ctrl_pressed = true
	ask.keycode = KEY_V
	ask.unicode = "v".unicode_at(0)
	get_viewport().push_input(ask, true)
	assert_eq(_lab.message(), "the clipboard holds no text")
	# the engine's own key events reach the editor's field
	for c in "3":
		var press := InputEventKey.new()
		press.pressed = true
		press.unicode = c.unicode_at(0)
		get_viewport().push_input(press, true)
	var enter := InputEventKey.new()
	enter.pressed = true
	enter.keycode = KEY_ENTER
	get_viewport().push_input(enter, true)
	await wait_process_frames(2)
	_drag("drawer:alarm", "square:17,16")
	_drag("port:timer1", "item:alarm1")
	assert_eq(_lab.signals().size(), 2, "a timer and an alarm")
	assert_false(_lab.paused(), "the clock plays on once the timer is set")
	# frames as a display gives them, a sixtieth of a second each, until it rings (at most ten seconds of them: a
	# single frame of seconds runs under the frame's budget and carries the rest, Stage 36)
	for i in 600:
		_lab.frame(1.0 / 60.0)
		if _lab.signals()[1]["ringing"]:
			break
	var alarm: Dictionary = _lab.signals()[1]
	assert_true(alarm["ringing"], "the alarm rang when the timer reached zero")
	assert_true(_lab.paused(), "the clock stopped when it rang")

func test_frames_advance_the_clock_and_keep_every_total() -> void:
	var before: int = JSON.parse_string(_lab.report())["step"]
	_lab.frame(1.0)
	var report: Dictionary = JSON.parse_string(_lab.report())
	# 60 steps, and the step the engine's own earlier frames may have left owing (a fraction carried just under one)
	assert_between(int(report["step"]) - before, 60, 61)
	assert_true(report["conserved"]["unchanged"])
	# the engine's own frames advance it too, and paint it (Stage 246: until a step is made, at most 2 s of frames: a
	# headless runner's frames can come faster than a step, three of them under 1/60 s, and a threaded step lands later)
	var waited := 0
	while int(JSON.parse_string(_lab.report())["step"]) <= int(report["step"]) and waited < 120:
		await wait_seconds(1.0 / 60.0)
		waited += 1
	assert_gt(int(JSON.parse_string(_lab.report())["step"]), int(report["step"]))

func test_the_engines_mouse_reaches_the_screen() -> void:
	var at := _lab.reveal("pause") # (Stage 779: in the clock's menu, opened from its pill)
	var press := InputEventMouseButton.new()
	press.button_index = MOUSE_BUTTON_LEFT
	press.pressed = true
	press.position = at
	press.global_position = at
	# in the viewport's own coordinates: a headless window has no size to scale them by
	get_viewport().push_input(press, true)
	var release := press.duplicate()
	release.pressed = false
	get_viewport().push_input(release, true)
	await wait_process_frames(2)
	var paused_at: int = JSON.parse_string(_lab.report())["step"]
	await wait_process_frames(5)
	assert_eq(int(JSON.parse_string(_lab.report())["step"]), paused_at, "paused: the clock stands")

func test_the_wheel_a_pinch_and_a_key_reach_the_rooms_view() -> void:
	# (Stage 42: the wheel zooms the room about the pointer, a pinch too; Stage 290: Home back to the first view)
	var at := _lab.locate("square:24,21")
	var first: float = _lab.get_view_scale()
	var wheel := InputEventMouseButton.new()
	wheel.button_index = MOUSE_BUTTON_WHEEL_UP
	wheel.pressed = true
	wheel.factor = 1.0
	wheel.position = at
	wheel.global_position = at
	get_viewport().push_input(wheel, true)
	assert_almost_eq(_lab.get_view_scale(), 1.25 * first, 0.001, "a notch of the wheel: a quarter closer")
	var pinch := InputEventMagnifyGesture.new()
	pinch.factor = 2.0
	pinch.position = at
	get_viewport().push_input(pinch, true)
	assert_almost_eq(_lab.get_view_scale(), 2.5 * first, 0.001, "a pinch")
	var home := InputEventKey.new()
	home.pressed = true
	home.keycode = KEY_HOME
	get_viewport().push_input(home, true)
	assert_eq(_lab.get_view_scale(), first, "the first view again")

func test_the_optical_pass_lies_between_the_two_flat_layers() -> void:
	# (GAME_SPEC §12.2: a compute shader over the whole screen, which needs a GPU: headless it is
	# off and says why; its settled picture against the truth: make screenshots)
	# (Stage 250) the pass, the two screens side by side (hidden until two replays are), the overlay; (Stage 715) the
	# lab's sound, played through a generator
	assert_eq(_lab.get_child_count(), 5)
	assert_true(_lab.get_child(4) is AudioStreamPlayer, "the lab's sound")
	for k in [1, 2]:
		assert_false((_lab.get_child(k) as Node2D).visible, "no replays side by side")
	var optics := _lab.get_child(0) as TextureRect
	assert_not_null(optics, "the optical pass is the first child")
	assert_eq(optics.size, Vector2(1920, 1080))
	if _lab.optics_running():
		assert_not_null(optics.texture, "it shows what the pass computes")
	else:
		assert_ne(_lab.optics_why(), "", "off, and it says why")
	assert_eq(_lab.optics_budget, 16.0, "at most 16 points a pixel a frame, by default")
	_lab.optics_budget = 4.0
	assert_eq(_lab.optics_budget, 4.0, "a setting: accuracy for speed")
	assert_eq(_lab.optics_parity(PackedByteArray()).size(), 0, "a picture of the wrong size is not compared")

func test_the_debug_panels_export_is_written_to_user_saves() -> void:
	for what in ["debug", "debug:export"]:
		var at := _lab.reveal(what) # (Stage 679: from behind its booknote)
		assert_ne(at, Vector2(-1, -1), what + " is on the screen")
		_lab.pointer(at.x, at.y, true)
		_lab.pointer(at.x, at.y, false)
	_lab.frame(0.0)
	var path := _lab.exported()
	assert_string_starts_with(path, "user://saves/")
	var saved: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(path))
	assert_eq(saved["format"], "chem-resume/1") # (Stage 196: the lab's save and the screen's work)
	assert_eq(JSON.parse_string(saved["save"])["format"], "chem-save/2") # (Stage 177)
	DirAccess.remove_absolute(path)

func test_the_notebooks_export_is_written_to_a_folder_of_its_own() -> void:
	# (Stage 145, GAME_SPEC §13.9) the notebook's three files at least, as the game gave them (a byte-order mark first);
	# (Stage 205) the formats chosen in its panel, then "save to..." (no dialog here: a folder of user://)
	for what in ["notebook", "notebook:export", "notebook:save"]:
		var at := _lab.reveal(what) # (Stage 679: from behind its booknote)
		assert_ne(at, Vector2(-1, -1), what + " is on the screen")
		_lab.pointer(at.x, at.y, true)
		_lab.pointer(at.x, at.y, false)
	_lab.frame(0.0)
	var folder := _lab.exports_folder()
	assert_string_starts_with(folder, "user://exports/")
	for name in ["notebook.json", "notebook.csv", "notebook-wide.csv"]:
		assert_true(FileAccess.file_exists(folder + "/" + name), name + " written")
	var csv := FileAccess.get_file_as_bytes(folder + "/notebook.csv")
	assert_eq(csv.slice(0, 3), PackedByteArray([0xEF, 0xBB, 0xBF]), "UTF-8 with its byte-order mark")
	var notebook: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(folder + "/notebook.json"))
	assert_eq(notebook["format"], "chem-notebook/1")
	for name in DirAccess.get_files_at(folder):
		DirAccess.remove_absolute(folder + "/" + name)
	DirAccess.remove_absolute(folder)

func test_a_thermal_camera_its_frame_carried_and_the_cabinet_scrolled_by_the_wheel() -> void:
	# (Stage 48) taken from Supplies (Stage 61); its frame's handle dragged onto the room: fixed there
	_drag("item:camera", "square:30,17")
	assert_eq(_item("camera")["place"], "bench")
	assert_eq(_item("camera")["frame"], "home", "its frame over its own screen at first")
	_drag("frame:camera", "square:18,23")
	assert_true(_item("camera")["frame"] is Dictionary, "its frame on the room")
	# the wheel over Supplies scrolls them: the room's view stays as it was (Stage 679: Supplies opened by its booknote)
	var note := _lab.locate("booknote:supplies")
	_lab.pointer(note.x, note.y, false)
	_lab.frame(0.2) # (Stage 1326: rested on, as a hand rests, it opens)
	var before: float = _lab.get_view_scale()
	var wheel := InputEventMouseButton.new()
	wheel.button_index = MOUSE_BUTTON_WHEEL_DOWN
	wheel.pressed = true
	wheel.factor = 1.0
	wheel.position = Vector2(note.x + 90, note.y)
	wheel.global_position = wheel.position
	get_viewport().push_input(wheel, true)
	assert_eq(_lab.get_view_scale(), before, "the wheel over Supplies is not the room's")

func test_a_level_pack_in_its_folder_is_listed_named_by_it() -> void: # (Stage 245, GAME_SPEC §13.15)
	var folder := "user://test_packs"
	DirAccess.make_dir_recursive_absolute(folder)
	assert_eq(DirAccess.copy_absolute("res://tests/fixtures/sample.zip", folder.path_join("sample.zip")), OK)
	_lab = ChemLab.new()
	_lab.capture_pictures = false
	_lab.progress_path = ""
	_lab.packs_folder = folder
	add_child_autofree(_lab)
	await wait_process_frames(2)
	assert_true(_lab.choose("sample/dilution"), "a pack's level, named by its pack")
	assert_eq(_lab.experiment(), "sample/dilution")
	assert_false(_lab.choose("sample/kettle"))
	DirAccess.remove_absolute(folder.path_join("sample.zip"))

func test_tab_moves_the_keyboards_focus_and_the_tree_is_published() -> void: # (Stage 262, GAME_SPEC §13.18)
	var tree: Array = _lab.elements()
	assert_gt(tree.size(), 4, "the screen's elements") # (Stage 779: the bar's controls in the clock's menu, shut)
	var tab := InputEventKey.new()
	tab.pressed = true
	tab.keycode = KEY_TAB
	get_viewport().push_input(tab, true)
	await wait_process_frames(2)
	var focused := 0
	for e in _lab.elements():
		if (e["state"] as Array).has("focused"):
			focused += 1
	assert_eq(focused, 1, "Tab: one element focused")
	_lab.publish_always = true
	await wait_process_frames(30)
	if _lab.get_accessibility_element().is_valid():
		assert_gt(_lab.published(), 10, "the tree as the platform's accessibility nodes")
	_lab.publish_always = false

func test_what_a_frames_pixels_asked_comes_back_to_a_lab_freed_meanwhile() -> void: # (Stage 511)
	# the pass's totals are read without waiting, and may come after the lab they were asked for is gone: told by the
	# object's id and the method's name, which are looked up then (through a kept pointer the engine crashed)
	var lab := ChemLab.new()
	var told := Callable(lab, "rays_told")
	assert_true(told.is_valid(), "the totals' bytes are told to the lab by its method's name")
	told.call(PackedByteArray())
	lab.free()
	assert_false(told.is_valid(), "and to nobody once it is freed")

# (Stage 779; the user, 2026-12-23, inbox request 673: "21 Texture RIDs, 2112 ShapedTextDataAdvanced RIDs, 2 FontAdvanced
# RIDs, 2176 ObjectDB instances leaked" at exit) a vessel hovered: its card painted, its bold texts and rounded looks with
# it, a frame at a time; the suite's exit is held to leaving nothing (run_tests_parallel.sh)
func test_a_hovered_vessels_card_is_painted_and_nothing_of_it_is_left_at_exit() -> void:
	_done_something(_lab) # (a flask out of Supplies, on the bench: a supply's box has no card)
	var at := _lab.reveal("item:flask") # (in sight first, as a hand brings it: Stage 290)
	assert_ne(at, Vector2(-1, -1), "the flask on the screen")
	for i in 12: # (the pointer brought over it, as a hand does, a frame a step)
		_lab.pointer(960.0 + (at.x - 960.0) * i / 11.0, 140.0 + (at.y - 140.0) * i / 11.0, false)
		await wait_process_frames(1)
	await wait_seconds(0.7) # (a person's pause on it, past the card's half second of rest: the card shows once the pointer has stayed, by the clock, not frames)
	await wait_process_frames(2)
	assert_ne(_lab.locate("card-bar:flask@0.5"), Vector2(-1, -1), "its card painted, its bar on it")

# (Stage 1079, GAME_SPEC §13.23) asleep: Z puts the screen to sleep; dozed, the host rests in Godot's low-processor
# mode (nothing drawn new, input still taken at once); a key wakes it, and the host is as it was
func test_asleep_the_host_rests_and_a_key_wakes_it() -> void:
	var was := OS.low_processor_usage_mode
	_lab.key(0, 122) # Z (CG_KEY_TEXT)
	await wait_seconds(1.0)
	assert_true(_lab.asleep(), "asleep after its doze")
	assert_true(OS.low_processor_usage_mode, "the host rests")
	_lab.key(0, 97) # a key: it wakes, and is not typed
	await wait_process_frames(2)
	assert_false(_lab.asleep(), "awake")
	assert_eq(OS.low_processor_usage_mode, was, "the host as it was")

# (Stage 1731) the player's own files: at the defaults where the game has kept them since Stages 55, 61, 220 and 245; with
# "" nothing is read or written, though a supply's picture is captured and an authored bench kept (a tool's run)
func _keeping(folder: String, bench: String) -> ChemLab:
	var lab := ChemLab.new()
	lab.bench_path = bench
	lab.tutorial_path = ""
	lab.progress_path = ""
	lab.packs_folder = ""
	lab.authored_folder = folder
	lab.pictures_path = folder.path_join("pictures.json") if folder != "" else ""
	add_child(lab)
	return lab

func test_a_lab_with_no_folder_of_the_players_keeps_nothing_and_warns_of_nothing() -> void:
	var usual := ChemLab.new()
	assert_eq([usual.progress_path, usual.packs_folder, usual.authored_folder, usual.pictures_path],
			["user://progress.json", "user://packs", "user://authored", "user://pictures.json"], "the game's own")
	usual.free()
	var own := "user://keeping-test"
	_clear(own.path_join("mine"))
	_clear(own)
	DirAccess.make_dir_recursive_absolute(own)
	# a bench whose one supply holds what no bench of the game's does: its picture is in no file built ahead
	var bench := own.path_join("bench.json")
	var made := FileAccess.open(bench, FileAccess.WRITE)
	made.store_string(JSON.stringify({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
			"items": [{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 73.0 + 0.001 * (Time.get_ticks_usec() % 1000)}}}]}))
	made.close()
	var took := 0
	for folder in [own, ""]: # (first with a folder: the same gestures do write, and how long the capture takes)
		var before := DirAccess.get_files_at("user://")
		var folders := DirAccess.get_directories_at("user://")
		var began := Time.get_ticks_msec()
		_lab = _keeping(folder, bench)
		await wait_process_frames(2)
		_click("menu:experiments")
		await wait_process_frames(10)
		_click("menu:author:new")
		await wait_process_frames(3)
		_click("author:keep")
		await wait_process_frames(6)
		for c in "mine":
			_lab.key(0, c.unicode_at(0))
			await wait_process_frames(4)
		_lab.key(2, 0) # (CG_KEY_ENTER)
		if folder != "":
			await wait_until(func() -> bool: return FileAccess.file_exists(own.path_join("pictures.json")), 60.0)
			took = Time.get_ticks_msec() - began
			assert_true(FileAccess.file_exists(own.path_join("pictures.json")), "a picture captured is kept there")
			assert_true(FileAccess.file_exists(own.path_join("mine/bench.json")), "and the bench")
			remove_child(_lab) # (it goes on capturing, and keeping, until it is freed)
			_lab.free()
			_clear(own.path_join("mine"))
			DirAccess.remove_absolute(own.path_join("pictures.json"))
			DirAccess.remove_absolute(own.path_join("experiments.json"))
		else:
			await wait_seconds(maxf(0.5, 0.001 * (1.5 * took - (Time.get_ticks_msec() - began)))) # (half as long again as the capture took)
			assert_eq(DirAccess.get_files_at("user://"), before, "no file")
			assert_eq(DirAccess.get_directories_at("user://"), folders, "no folder")
			assert_eq(Array(DirAccess.get_files_at(own)), ["bench.json"], "nor there")
			assert_false(FileAccess.file_exists("experiments.json"), "nor in the working folder")
			assert_false(FileAccess.file_exists("mine/bench.json"))
			remove_child(_lab)
			_lab.free()
	assert_push_warning_count(0)
	assert_push_error_count(0)
	assert_engine_error_count(0)
	_clear(own)
