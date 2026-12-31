extends SceneTree

# Stills of a puzzle's opening view, and with the Supplies cabinet open (Stage 1781's ask): godot --path engines/godot -s tools/label_shots.gd -- <dir> <puzzle>
var _lab: ChemLab
var _view: SubViewport

func _shoot(dir: String, name: String) -> void:
	for i in 120:
		_lab.frame(1.0 / 60.0)
		await process_frame
	_view.get_texture().get_image().save_png(dir.path_join(name + ".png"))

func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	var dir: String = args[0]
	DirAccess.make_dir_recursive_absolute(dir)
	_view = SubViewport.new()
	_view.size = Vector2i(1920, 1080)
	_view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(_view)
	_lab = ChemLab.new(); _lab.progress_path = ""; _lab.packs_folder = ""; _lab.authored_folder = ""; _lab.pictures_path = ""
	_view.add_child(_lab)
	await process_frame
	_lab.choose(args[1])
	await _shoot(dir, args[1] + "_opening")
	var a := _lab.reveal("booknote:supplies")
	_lab.pointer(a.x, a.y, true); _lab.pointer(a.x, a.y, false)
	await _shoot(dir, args[1] + "_cabinet")
	quit(0)
