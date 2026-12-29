extends SceneTree

# Screenshots of the host at moments of the demo (make screenshots -> build/screenshots/*.png), played with
# the pointer as tests/test_host_smoke.gd plays. At each the optical pass alone, settled, is held to what each
# pixel should show (GAME_SPEC §18: O4). (The pass's cost: tools/play.gd.)
#   godot --path engines/godot -s tools/screenshot.gd -- <output directory>

var _lab: ChemLab
var _view: SubViewport # the game's own 1920 x 1080, whatever the window is
var _failed := false

func _drag(what: String, to: String, menu := false) -> void: # an item: a click picks it up, a click (right: the menu) puts it down
	var a := _lab.reveal(what) # (Stage 101: scrolled into sight first: an item the cabinet holds out of sight)
	_lab.pointer(a.x, a.y, false); _lab.pointer(a.x, a.y, true) # (over it first, as a hand is: Stage 116, as the tests' Pupil does)
	_lab.pointer(a.x, a.y, not what.begins_with("item:")); var b := _lab.reveal(to)
	if what.begins_with("item:"): _lab.pointer(b.x, b.y, false, 16 if menu else 0) # (an item carried over first: else a press there pours by hand)
	_lab.pointer(b.x, b.y, true, 16 if menu else 0) # (anything else moved there held: a hover would let it go, and the press be a stray click)
	_lab.pointer(b.x, b.y, false, 16 if menu else 0)

func _click(what: String) -> void:
	if (what.begins_with("valve:") or what.begins_with("stir:")) and _lab.locate(what) == Vector2(-1, -1):
		_click("item:" + what.get_slice(":", 1).get_slice("@", 0)) # its controls show for the item chosen
	var a := _lab.reveal(what) # (Stage 101: scrolled into sight first: an item the cabinet holds out of sight)
	_lab.pointer(a.x, a.y, true, 16 if what.begins_with("item:") else 0) # an item is chosen by the right button (Stage 27)
	_lab.pointer(a.x, a.y, false, 16 if what.begins_with("item:") else 0)

func _of(id: String, species := "") -> float: # an item's grams of a species; with none, its temperature
	for item in JSON.parse_string(_lab.report())["items"]:
		if item["id"] == id:
			if species == "": return item["celsius"]
			for row in item.get("contents", []):
				if row["species"] == species: return row["g"]
	return 0.0

func _watch(done: Callable, what: String, most: int = 2000) -> bool:
	_lab.set_step_budget(0.0) # (a wait takes no picture: the lab's steps unbudgeted, at the speed's own pace)
	for i in most:
		if done.call():
			_lab.set_step_budget(-1.0); return true
		_lab.frame(1.0 / 60.0)
	_failed = true; push_error("screenshot.gd: gave up waiting for " + what); return false

func _shoot(dir: String, name: String) -> void:
	# the game is paused: the optical pass settles (each pixel's history), until its frames ask for nothing more (Stage
	# 442; 240 frames before, Stage 37), in a bounded number of frames
	for i in 480:
		await process_frame
		if _lab.optics_settled(): break
	if DisplayServer.get_name() == "headless": return # it paints nothing
	var image := _view.get_texture().get_image()
	image.save_png(dir.path_join(name + ".png"))
	if not _lab.optics_running(): return # (Stage 244) flat, no pass: no truth to hold it to
	_lab.set_flat_visible(false)
	await process_frame
	await process_frame
	var alone := _view.get_texture().get_image()
	alone.convert(Image.FORMAT_RGBA8)
	var parity := _lab.optics_parity(alone.get_data())
	_lab.set_flat_visible(true)
	if parity.size() != 5 or parity[0] == 0: # (Stage 442) the pixels visibly off: held to their record by tools/o4_record.py
		_failed = true
		push_error("screenshot.gd: O4: no comparison of the GPU's settled picture with the truth at " + name)
	if parity.size() == 5:
		print("O4 %s: %d pixels in bodies, the largest difference %d on the eye metric (at %d, %d), %d visible" % [name, parity[0], parity[1], parity[3], parity[4], parity[2]])
		if parity[2] > 0: alone.save_png(dir.path_join(name + "_optics_alone.png"))

func _infrared(dir: String, name: String) -> void: # the moment as an 8-14 um camera sees it (Stage 46), held to O4
	for what in ["debug", "debug:infrared"]: _click(what)
	await _shoot(dir, name)
	for what in ["debug:infrared", "debug"]: _click(what)

func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	var dir: String = args[0] if args.size() > 0 else "user://"
	DirAccess.make_dir_recursive_absolute(dir)
	_view = SubViewport.new()
	_view.size = Vector2i(1920, 1080)
	_view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(_view)
	_lab = ChemLab.new(); _lab.progress_path = ""; _lab.packs_folder = ""; _lab.authored_folder = ""; _lab.pictures_path = "" # (Stage 1731) the player's own files are not a tool's
	_view.add_child(_lab)
	var shown := TextureRect.new()
	shown.texture = _view.get_texture()
	shown.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	shown.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.add_child(shown)
	await process_frame
	await _play(dir)
	print("screenshot.gd: done, at step ", JSON.parse_string(_lab.report())["step"])
	quit(1 if _failed else 0)

func _play(dir: String) -> void:
	_click("pause")
	_drag("item:flask", "square:25,27")
	_drag("item:burner", "item:flask")
	_drag("item:jar", "square:18,28")
	_drag("item:jar", "item:flask", true)
	_click("panel:tip:malachite")
	_drag("item:balloon", "item:flask")
	_click("valve:burner@1")
	await _shoot(dir, "1_set_up")
	_click("speed:600")
	if not _watch(func(): return _of("flask", "malachite") < 2.0, "the malachite to decompose"):
		return
	_click("pause")
	await _shoot(dir, "2_decomposing")
	_click("speed:600")
	if not _watch(func(): return _of("flask", "malachite") < 0.005, "the malachite to be gone"):
		return
	_drag("item:balloon", "slot:1") # its goal (GAME_SPEC §13.5)
	_click("valve:burner@0")
	if not _watch(func(): return _of("flask") < 30.0, "the flask to cool"):
		return
	_click("pause")
	_drag("item:acid", "square:21,27")
	_drag("item:acid", "item:flask", true)
	await _shoot(dir, "3_pour_panel") # nothing is clicked while the panel is open: a click outside it closes it
	_click("panel:pour"); _click("stir:flask")
	_click("valve:burner@0.2"); _click("collar:burner@1"); _click("speed:600") # (Stage 538: its air open, a blue flame)
	var waiting: int = _lab.tutorial()[1] # (the tutorial's own check, under 0.1 g since Stage 441, and its step gone on: Stage 134)
	if _watch(func(): return _of("flask") > 95.0, "the solution to heat"): _click("valve:burner@0") # (as data/sessions/demo.json, Stage 514: boiled on, its water goes to the room)
	if not _watch(func(): return _of("flask", "copper_oxide") < 0.1 and _lab.tutorial()[1] != waiting, "the oxide to dissolve"):
		return
	_click("stir:flask")
	_drag("item:condenser", "item:flask")
	_drag("item:beaker", "square:33,27")
	_drag("outlet:condenser", "item:beaker") # its outlet led by a line dragged from its end (Stage 34)
	_drag("drawer:monitor", "square:15,16") # a monitor on the flask's water, rigged to the valve and wired to an alarm (§13.3)
	_drag("sense:monitor1", "item:flask") # what it senses (Stage 26): its settings open
	for what in ["edit:kind:material", "edit:material:water", "edit:measure:g", "edit:compare:below", "edit:value:0"]:
		_click(what)
	for c in "12":
		_lab.key(0, c.unicode_at(0))
	await _shoot(dir, "6_monitor_editor")
	_click("edit:set")
	_drag("port:monitor1", "item:burner")
	_click("edit:on:value")
	_lab.key(0, "0".unicode_at(0))
	_click("edit:set")
	_drag("drawer:alarm", "square:17,16")
	_drag("port:monitor1", "item:alarm1")
	_click("valve:burner@1")
	# (Stage 1743) the demo's own steps since Stage 773: an ice bath, and the wash water into it; its clock waits for them
	_drag("item:bath", "square:45,27")
	_drag("item:wash", "square:50,27")
	_drag("item:wash", "item:bath", true)
	_click("panel:stand")
	if not _watch(func(): return _of("flask", "water") < 30.0, "the solution to boil down"):
		return
	_click("pause")
	await _shoot(dir, "4_boiling")
	await _infrared(dir, "4_infrared") # (the solution boiling, the condenser cool)
	_click("speed:600")
	if not _watch(func(): return _of("flask", "water") < 12.0, "the solution to boil down"):
		return
	if _lab.paused(): # the alarm stopped the clock at 12 g, and the rig closed the valve
		_click("pause")
	if not _watch(func(): return _of("flask") < 30.0, "the flask to cool", 12000): # (Stage 53: its own outside, slow; crystals by 30 C)
		return
	for i in 90:
		_lab.frame(1.0 / 60.0)
	_click("pause")
	await _shoot(dir, "5_crystals")
	_click("notices") # what the lab told of the demo (GAME_SPEC §13.4)
	await _shoot(dir, "10_notices")
	_click("notices")
	_click("item:flask") # chosen, it is looked inside (GAME_SPEC §13.6)
	_click("debug")
	await _shoot(dir, "13_debug")
	_click("debug")
	_click("item:flask") # let go of
	# Stage 21, 22: the beaker held over the flask's foot and the burner: what stands is seen through it (§12.3)
	var from := _lab.locate("item:beaker")
	var over := _lab.locate("item:flask")
	_lab.pointer(from.x, from.y, true)
	_lab.pointer(from.x, from.y, false) # picked up (Stage 27)
	for i in 12: # a few moves, as a hand makes
		_lab.pointer(lerpf(from.x, over.x - 12.0, (i + 1) / 12.0), lerpf(from.y, over.y + 35.0, (i + 1) / 12.0), false) # (at the bench's half scale: Stage 134)
	await _shoot(dir, "14_held")
	_lab.key(3, 0) # put back where it stood (CG_KEY_ESCAPE)
	# Stage 14: signals and a circuit, on a bench of its own, without the tutorial
	_lab.queue_free()
	await process_frame
	_lab = ChemLab.new(); _lab.progress_path = ""; _lab.packs_folder = ""; _lab.authored_folder = ""; _lab.pictures_path = "" # (Stage 1731) the player's own files are not a tool's
	_lab.tutorial_path = ""
	_view.add_child(_lab)
	await process_frame
	_click("pause")
	_drag("item:flask", "square:25,27")
	_drag("item:burner", "item:flask")
	for made in [["timer", "square:16,16"], ["monitor", "square:18,17"], ["alarm", "square:20,16"]]:
		_drag("drawer:" + made[0], made[1])
		if _lab.locate("edit:cancel") != Vector2(-1, -1):
			_click("edit:cancel")
	_drag("port:timer1", "item:monitor1")
	_drag("port:monitor1", "item:alarm1")
	_drag("port:monitor1", "item:burner")
	_click("edit:set")
	_click("item:timer1")
	var at := _lab.locate("item:monitor1")
	_lab.pointer(at.x, at.y, true, 2) # with Shift (CG_POINTER_SHIFT): added to the selection
	_lab.pointer(at.x, at.y, false, 2)
	await _shoot(dir, "7_chosen")
	_click("circuit:create")
	await _shoot(dir, "8_circuit")
	_click("part:open")
	await _shoot(dir, "9_circuit_open")
	_click("circuit:close")
	# Stage 16: a writer, its words being typed (GAME_SPEC §13.4)
	_drag("drawer:writer", "square:16,19")
	_click("edit:level:warning")
	_click("edit:says")
	for c in "the flask is nearly dry":
		_lab.key(0, c.unicode_at(0))
	await _shoot(dir, "11_writer")
	_click("edit:cancel")
	# Stage 17: a goal of the player's, in the editor (GAME_SPEC §13.5)
	_click("goal:4")
	_click("edit:name")
	for c in "blue liquor":
		_lab.key(0, c.unicode_at(0))
	_click("edit:term:0:what")
	_click("edit:pick:copper_sulfate_aq")
	_click("edit:term:add")
	_click("edit:term:1:measure")
	await _shoot(dir, "12_goal_editor")
