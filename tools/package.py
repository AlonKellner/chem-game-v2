#!/usr/bin/env python3
"""(Stage 239, T-COM-DEPLOY) The game as a player installs it: Godot's export of engines/godot for one platform,
packaged, and the packaged game started once to show it opens its lab.

    tools/package.py --os macos|windows|linux|web --godot GODOT [--out build/package] [--no-smoke]
    tools/package.py --serve FOLDER|ZIP|latest [--port N] [--open]
    tools/package.py --self-test

The extension (a template_release build in engines/godot/bin) and the supplies' pictures (engines/godot/pictures)
are made before; this copies the data and the shader in (make godot-data's steps, without rsync: Windows has none),
fetches the platform's export template once (the whole archive is about a gigabyte: only the platform's files are
kept, in TEMPLATES or the cache), stamps GAME_SPEC's version into the presets for the export and puts them back.

    macos    chem-game-<v>-macos.dmg                 (ad-hoc signed: unsigned for Gatekeeper, docs/WORKFLOW.md)
    windows  chem-game-<v>-windows-x86_64.zip, .msi  (the C++ runtime's DLLs beside the game; the .msi by WiX 5)
    linux    chem-game-<v>-linux-x86_64.tar.gz
    web      chem-game-<v>-web.zip                   (Stage 251: the page, at OFF; served cross-origin isolated)

(Stage 674) Each carries the licences beside the game (NOTICES): the code's, the data's with its credits, the
third-party code's, and what Godot itself takes from others (its release's COPYRIGHT.txt, fetched once).

The web's game (Stage 251) runs threads, so its page must be cross-origin isolated: `--serve` serves an export (its
folder or its .zip) on this machine with those headers; a host that cannot set them has the page's own service
worker (the preset's progressive_web_app/ensure_cross_origin_isolation_headers). Its smoke opens the page in a
headless Chromium (playwright) with `-- --smoke` and reads the console.
"""
import argparse
import glob
import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.request
import uuid
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from own_user import own_user # noqa: E402
PROJECT = os.path.join(ROOT, "engines", "godot")
PRESETS = os.path.join(PROJECT, "export_presets.cfg")
NAME = "chem-game"
TITLE = "Chem Game"
# the MSI's upgrade code: one for every version, so an install replaces the one before (never change it)
UPGRADE_CODE = "{6F2E8C1D-3B7A-4C55-9E21-4A0D8F3B7C62}"
PRESET = {"macos": "macOS", "windows": "Windows Desktop", "linux": "Linux", "web": "Web"}
# what each platform's export reads of the templates' archive
TEMPLATE_FILES = {
	"macos": ["macos.zip"],
	"windows": ["windows_release_x86_64.exe", "windows_release_x86_64_console.exe"],
	"linux": ["linux_release.x86_64"],
	"web": ["web_dlink_release.zip"],  # (Stage 251) threads, and a side module's loading (the extension)
}
def windows_system(name):
	"""A DLL Windows itself has (in System32), the C++ runtime's apart: a player's machine may not have that."""
	return not CRT.match(name) and (name.lower().startswith(("api-ms-win-", "ext-ms-"))
			or os.path.exists(os.path.join(os.environ.get("SystemRoot", "C:/Windows"), "System32", name)))


CRT = re.compile(r"^(msvcp140.*|vcruntime140.*|concrt140)\.dll$", re.I)


def version():
	"""GAME_SPEC's version (line 3: `Version x.y.z`)."""
	with open(os.path.join(ROOT, "GAME_SPEC.md"), encoding="utf-8") as f:
		for line in f:
			m = re.match(r"Version (\d+)\.(\d+)\.(\d+)", line)
			if m:
				return m.group(0).split()[1]
	raise SystemExit("package: no Version line in GAME_SPEC.md")


def msi_version(v):
	"""An MSI's version holds 255.255.65535: x.y.z as x.(y // 100).((y % 100) * 100 + z), so 0.239.1 is 0.2.3901
	and the order holds while z < 100."""
	x, y, z = (int(p) for p in v.split("."))
	if z >= 100 or x > 255 or y // 100 > 255:
		raise SystemExit(f"package: {v} does not fit an MSI's version")
	return f"{x}.{y // 100}.{(y % 100) * 100 + z}"


def godot_version(godot):
	"""`4.7.stable.official.<hash>` -> ("4.7.stable", "4.7-stable"): the templates' folder and the release's tag."""
	out = subprocess.run([godot, "--version"], capture_output=True, text=True).stdout.strip().splitlines()[-1]
	m = re.match(r"(\d+\.\d+(?:\.\d+)?)\.([a-z]+\d*)", out)
	if not m:
		raise SystemExit(f"package: cannot read Godot's version from {out!r}")
	return f"{m.group(1)}.{m.group(2)}", f"{m.group(1)}-{m.group(2)}"


def templates_dir(folder):
	"""Where Godot looks for its export templates on this machine."""
	if sys.platform == "darwin":
		base = os.path.expanduser("~/Library/Application Support/Godot")
	elif os.name == "nt":
		base = os.path.join(os.environ["APPDATA"], "Godot")
	else:
		base = os.path.join(os.environ.get("XDG_DATA_HOME", os.path.expanduser("~/.local/share")), "godot")
	return os.path.join(base, "export_templates", folder)


def cache_dir():
	if sys.platform == "darwin":
		return os.path.expanduser("~/Library/Caches/chem-game-v2/godot-templates")
	return os.path.expanduser("~/.cache/chem-game-v2/godot-templates")


def fetch_templates(os_name, godot):
	"""The platform's templates in Godot's folder: from the cache, or out of the release's archive (fetched once)."""
	folder, tag = godot_version(godot)
	dest = templates_dir(folder)
	need = TEMPLATE_FILES[os_name]
	if all(os.path.exists(os.path.join(dest, f)) for f in need):
		return dest
	cache = os.path.join(cache_dir(), folder)
	os.makedirs(cache, exist_ok=True)
	if not all(os.path.exists(os.path.join(cache, f)) for f in need):
		tpz = os.path.join(cache, "templates.tpz")
		if not os.path.exists(tpz):
			url = f"https://github.com/godotengine/godot/releases/download/{tag}/Godot_v{tag}_export_templates.tpz"
			print(f"package: fetching {url}", flush=True)
			urllib.request.urlretrieve(url, tpz + ".part")
			os.replace(tpz + ".part", tpz)
		with zipfile.ZipFile(tpz) as z:
			for f in need + ["version.txt"]:
				with z.open("templates/" + f) as src, open(os.path.join(cache, f), "wb") as out:
					shutil.copyfileobj(src, out)
		os.remove(tpz)  # a gigabyte, of which the platform's files are kept
	os.makedirs(dest, exist_ok=True)
	for f in need + ["version.txt"]:
		shutil.copy2(os.path.join(cache, f), os.path.join(dest, f))
	return dest


# (Stage 674) what a package carries beside the game: its name there, and where the repository has it
NOTICES = {"LICENSE.txt": "LICENSE", "THIRD_PARTY.md": "THIRD_PARTY.md", "DATA_LICENSE.md": "data/LICENSE.md", "DATA_CREDITS.md": "data/CREDITS.md",
	"FONT_LICENSE.txt": "data/fonts/OFL.txt"}  # (Stage 1240: the screen's font's, Open Sans, the SIL OFL 1.1)
GODOT_NOTICE = "GODOT_COPYRIGHT.txt"
# (Stage 684) and of the smell table, a part under a licence of its own, where this copy has it
PART_NOTICES = {"SMELL_LICENSE.md": "data/smell/LICENSE.md", "SMELL_CREDITS.md": "data/smell/CREDITS.md"}


def notices():
	"""The licences a package carries: a part's own where the copy has the part."""
	return {**NOTICES, **{n: of for n, of in PART_NOTICES.items() if os.path.exists(os.path.join(ROOT, *of.split("/")))}}


def godot_copyright(godot):
	"""Godot's own COPYRIGHT.txt (its licence and what it takes from others), of the release the game runs in: cached."""
	folder, tag = godot_version(godot)
	kept = os.path.join(cache_dir(), folder, GODOT_NOTICE)
	if not os.path.exists(kept):
		os.makedirs(os.path.dirname(kept), exist_ok=True)
		url = f"https://raw.githubusercontent.com/godotengine/godot/{tag}/COPYRIGHT.txt"
		print(f"package: fetching {url}", flush=True)
		urllib.request.urlretrieve(url, kept + ".part")
		os.replace(kept + ".part", kept)
	return kept


def put_notices(folder, godot_notice):
	"""The licences and the credits into a package's folder."""
	for name, of in notices().items():
		shutil.copy2(os.path.join(ROOT, *of.split("/")), os.path.join(folder, name))
	shutil.copy2(godot_notice, os.path.join(folder, GODOT_NOTICE))


def dmg_with_notices(dmg, stage, godot_notice):
	"""Godot's disk image made again with the licences beside the app (what it holds copied as it is, signature and all)."""
	mount, folder = os.path.join(stage, "exported"), os.path.join(stage, "image")
	run(["hdiutil", "attach", dmg, "-nobrowse", "-readonly", "-mountpoint", mount], check=True)
	try:
		run(["ditto", mount, folder], check=True)
	finally:
		run(["hdiutil", "detach", mount, "-force"])
	put_notices(folder, godot_notice)
	run(["hdiutil", "create", "-volname", TITLE, "-srcfolder", folder, "-ov", "-format", "UDZO", dmg], check=True)


def copy_data():
	"""make godot-data's steps: data/ into the project, its optics' tables unimported, the per-pixel source."""
	dest = os.path.join(PROJECT, "data")
	shutil.rmtree(dest, ignore_errors=True)
	shutil.copytree(os.path.join(ROOT, "data"), dest)
	open(os.path.join(dest, "optics", ".gdignore"), "w").close()
	os.makedirs(os.path.join(PROJECT, "shaders"), exist_ok=True)
	shutil.copy2(os.path.join(ROOT, "native", "game", "shader", "optics_pixel.glsl"), os.path.join(PROJECT, "shaders", "optics_pixel.glslinc"))


def stamped(text, v):
	"""The presets with the version in: the Mac's x.y.z, Windows' x.y.z.0."""
	text = re.sub(r'^(application/(?:short_version|version))="[^"]*"', rf'\1="{v}"', text, flags=re.M)
	return re.sub(r'^(application/(?:file_version|product_version))="[^"]*"', rf'\1="{v}.0"', text, flags=re.M)


def run(cmd, **kw):
	print("package: " + " ".join(f'"{c}"' if " " in c else c for c in cmd), flush=True)
	return subprocess.run(cmd, **kw)


def export(os_name, godot, path, v):
	"""Godot's export of the preset, with the version stamped in the presets for its length."""
	with open(PRESETS, encoding="utf-8") as f:
		kept = f.read()
	try:
		with open(PRESETS, "w", encoding="utf-8") as f:
			f.write(stamped(kept, v))
		run([godot, "--headless", "--path", PROJECT, "--import"], check=True, timeout=1800)
		r = run([godot, "--headless", "--path", PROJECT, "--export-release", PRESET[os_name], path], timeout=1800)
	finally:
		with open(PRESETS, "w", encoding="utf-8") as f:
			f.write(kept)
	if r.returncode != 0 or not os.path.exists(path):
		raise SystemExit(f"package: the export of {PRESET[os_name]} failed (exit {r.returncode})")


def windows_dependencies(binary):
	"""The DLLs a Windows binary names (llvm-objdump's import table)."""
	out = subprocess.run(["llvm-objdump", "-p", binary], capture_output=True, text=True).stdout
	return re.findall(r"DLL Name: (\S+)", out)


def windows_runtime():
	"""The C++ runtime's DLLs from Visual Studio's redistributable folder (app-local, as Microsoft allows)."""
	pattern = "C:/Program Files*/Microsoft Visual Studio/*/*/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT/*.dll"
	found = sorted(glob.glob(pattern))
	if not found:
		raise SystemExit(f"package: no C++ runtime under {pattern}")
	folder = os.path.dirname(found[-1])
	return [os.path.join(folder, f) for f in os.listdir(folder) if CRT.match(f)]


def wxs(files, v):
	"""The installer's description (WiX 5): per machine, into Program Files, a Start menu entry, an upgrade replacing
	the one before. Each file a component of its own, its GUID fixed by its name."""
	exe = next(os.path.basename(f) for f in files if f.endswith(".exe"))
	guid = lambda what: "{" + str(uuid.uuid5(uuid.NAMESPACE_URL, "chem-game/" + what)).upper() + "}"
	comps = "\n".join(f'      <Component Guid="{guid(os.path.basename(f))}"><File Source="{f}" /></Component>' for f in files)
	return f"""<Wix xmlns="http://wixtoolset.org/schemas/v4/wxs">
  <Package Name="{TITLE}" Manufacturer="{TITLE}" Version="{msi_version(v)}" UpgradeCode="{UPGRADE_CODE}" Scope="perMachine">
    <MajorUpgrade DowngradeErrorMessage="A newer {TITLE} is already installed." />
    <MediaTemplate EmbedCab="yes" />
    <StandardDirectory Id="ProgramFiles64Folder">
      <Directory Id="INSTALLFOLDER" Name="{TITLE}" />
    </StandardDirectory>
    <ComponentGroup Id="Game" Directory="INSTALLFOLDER">
{comps}
    </ComponentGroup>
    <StandardDirectory Id="ProgramMenuFolder">
      <Component Id="StartMenu" Guid="{guid('start-menu')}">
        <Shortcut Id="StartMenuShortcut" Name="{TITLE}" Target="[INSTALLFOLDER]{exe}" WorkingDirectory="INSTALLFOLDER" />
        <RegistryValue Root="HKLM" Key="Software\\{TITLE}" Name="installed" Type="integer" Value="1" KeyPath="yes" />
      </Component>
    </StandardDirectory>
    <Feature Id="Main">
      <ComponentGroupRef Id="Game" />
      <ComponentRef Id="StartMenu" />
    </Feature>
  </Package>
</Wix>
"""


def msi(folder, out, v):
	"""The .msi of the game's folder by WiX 5 (`wix`, a dotnet tool)."""
	files = sorted(os.path.join(folder, f) for f in os.listdir(folder))
	src = os.path.join(os.path.dirname(out), "chem-game.wxs")
	with open(src, "w", encoding="utf-8") as f:
		f.write(wxs(files, v))
	run(["wix", "build", "-arch", "x64", src, "-o", out], check=True, timeout=900)


def smoke(binary, out_dir):
	"""The packaged game started headless with `-- --smoke`: it says the lab opened and quits (chem_lab.cpp)."""
	log = os.path.join(out_dir, "smoke.log")
	if os.path.exists(log):
		os.remove(log)
	# (a game whose lab did not open never quits: three minutes, then what it said)
	try:
		with own_user() as own: # (Stage 1733: never the folder of who plays the game here)
			r = run([binary, "--headless", "--log-file", log, "--", "--smoke"], capture_output=True, text=True, timeout=180, env=own.env)
		code, said_out = r.returncode, r.stdout + r.stderr
	except subprocess.TimeoutExpired as e:
		code, said_out = "timed out", (e.stdout or b"").decode(errors="replace") + (e.stderr or b"").decode(errors="replace")
	text = (open(log, encoding="utf-8", errors="replace").read() if os.path.exists(log) else "") + said_out
	said = [l for l in text.splitlines() if "ChemLab: smoke:" in l]
	# (the smoke's own line names the refusal it caught, a parse error: not one)
	errors = [l for l in text.splitlines() if "ChemLab: smoke:" not in l and re.search(r"\bERROR\b|Can't open dynamic library|GDExtension.*(fail|error)", l, re.I)]
	for l in said[:1] + errors[:20]:
		print("smoke: " + l)
	if code != 0 or not said or errors:
		print(text[-4000:])
		raise SystemExit(f"package: the packaged game did not open its lab (exit {code})")


def wasm_symbols(path):
	"""A wasm module's imports ((module, name)) and exports (names): its import and export sections read."""
	with open(path, "rb") as f:
		d = f.read()

	def leb(i):
		r = shift = 0
		while True:
			b = d[i]
			i += 1
			r |= (b & 0x7F) << shift
			shift += 7
			if b < 0x80:
				return r, i

	def name(i):
		n, i = leb(i)
		return d[i:i + n].decode(), i + n

	imports, exports = [], []
	i = 8
	while i < len(d):
		section = d[i]
		size, i = leb(i + 1)
		end = i + size
		if section == 2:
			count, j = leb(i)
			for _ in range(count):
				module, j = name(j)
				field, j = name(j)
				kind = d[j]
				j += 1
				if kind == 0:  # a function: its type
					_, j = leb(j)
				elif kind in (1, 2):  # a table (its element type first) or a memory: limits, a maximum when flagged
					j += 1 if kind == 1 else 0
					flags = d[j]
					_, j = leb(j + 1)
					if flags & 1:
						_, j = leb(j)
				elif kind == 3:  # a global: its type and mutability
					j += 2
				elif kind == 4:  # a tag: its attribute and type
					_, j = leb(j + 1)
				imports.append((module, field))
		elif section == 7:
			count, j = leb(i)
			for _ in range(count):
				field, j = name(j)
				_, j = leb(j + 1)
				exports.append(field)
		i = end
	return imports, exports


# what Emscripten's loader gives every side module itself
LOADER_GIVES = {"memory", "__memory_base", "__table_base", "__stack_pointer", "__indirect_function_table", "__c_longjmp", "__cpp_exception"}


def web_unresolved(folder):
	"""(Stage 251) The extension's imports that neither the template's modules nor itself export: a page would stop
	at the first call to one ("resolved is not a function": Emscripten's lazy stub finding nothing)."""
	ext = glob.glob(os.path.join(folder, "libchem_gd*.wasm"))
	if not ext:
		raise SystemExit("package: the web export has no libchem_gd*.wasm")
	have = set(LOADER_GIVES)
	for module in [ext[0]] + glob.glob(os.path.join(folder, "index*.wasm")):
		have |= set(wasm_symbols(module)[1])
	return sorted(f"{m}.{n}" for m, n in wasm_symbols(ext[0])[0] if m in ("env", "GOT.func", "GOT.mem") and n not in have)


def fetch_web():
	"""(Stage 251) The newest release run's web page of this branch (its artifact chem-game-web), into build/web."""
	branch = subprocess.run(["git", "-C", ROOT, "branch", "--show-current"], capture_output=True, text=True).stdout.strip()
	runs = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), "gh", "run", "list", "--workflow", "release.yml", "--branch", branch, "--limit", "20", "--json", "databaseId,createdAt",
			"--jq", ".[].databaseId"], capture_output=True, text=True, cwd=ROOT).stdout.split()
	dest = os.path.join(ROOT, "build", "web")
	for run_id in runs:
		shutil.rmtree(dest, ignore_errors=True)
		if subprocess.run(["gh", "run", "download", run_id, "-n", "chem-game-web", "-D", dest], capture_output=True, cwd=ROOT).returncode == 0:
			zips = glob.glob(os.path.join(dest, "*.zip"))
			if zips:
				print(f"package: the web page of run {run_id}: {os.path.basename(zips[0])}", flush=True)
				return zips[0]
	raise SystemExit(f"package: no release run of {branch} has a web page (gh workflow run release.yml --ref {branch} -f os=web)")


def serve(folder, port=0):
	"""(Stage 251) An export's folder over HTTP on this machine, cross-origin isolated (a threaded page's need):
	the server (serving on a thread of its own) and its address."""
	import functools
	import http.server
	import threading

	class Isolated(http.server.SimpleHTTPRequestHandler):
		extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm", ".js": "text/javascript", ".pck": "application/octet-stream"}

		def end_headers(self):
			self.send_header("Cross-Origin-Opener-Policy", "same-origin")
			self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
			self.send_header("Cache-Control", "no-store")
			super().end_headers()

		def log_message(self, *args):
			pass

	server = http.server.ThreadingHTTPServer(("127.0.0.1", port), functools.partial(Isolated, directory=folder))
	threading.Thread(target=server.serve_forever, daemon=True).start()
	return server, f"http://127.0.0.1:{server.server_address[1]}/"


def smoke_web(folder, out_dir):
	"""(Stage 251) The exported page in a headless Chromium (playwright), the game given `-- --smoke`: what its
	console says. Its WebGL 2 is SwiftShader's (the runner has no GPU), as a machine without one would have it."""
	from playwright.sync_api import sync_playwright
	with open(os.path.join(folder, "index.html"), encoding="utf-8") as f:
		page = f.read()
	given = re.sub(r"(const GODOT_CONFIG = .*?;)\n", lambda m: m.group(1) + '\nGODOT_CONFIG.args = ["--", "--smoke"];\n', page, count=1, flags=re.S)
	if given == page:
		raise SystemExit("package: the exported page has no GODOT_CONFIG to give --smoke")
	smoke_page = os.path.join(folder, "smoke.html")
	with open(smoke_page, "w", encoding="utf-8") as f:
		f.write(given)
	lines = []
	server, url = serve(folder)
	try:
		with sync_playwright() as p:
			browser = p.chromium.launch(args=["--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"])
			tab = browser.new_page(viewport={"width": 1920, "height": 1080})
			tab.on("console", lambda m: lines.append(f"{m.type}: {m.text}"))
			tab.on("pageerror", lambda e: lines.append(f"pageerror: {e}\n{getattr(e, 'stack', '') or ''}"))
			tab.goto(url + "smoke.html")
			deadline = time.time() + 300  # (a page whose lab did not open says nothing more: five minutes)
			while time.time() < deadline and not any("ChemLab: smoke:" in l for l in lines):
				tab.wait_for_timeout(1000)
			isolated = tab.evaluate("self.crossOriginIsolated")
			if any("ChemLab: smoke:" in l for l in lines):  # (what the page shows, as the artifact's picture)
				tab.screenshot(path=os.path.join(out_dir, "smoke.png"))
			browser.close()
	finally:
		server.shutdown()
		os.remove(smoke_page)
	text = "\n".join(lines)
	with open(os.path.join(out_dir, "smoke.log"), "w", encoding="utf-8") as f:
		f.write(text)
	said = [l for l in lines if "ChemLab: smoke:" in l]
	errors = [l for l in lines if l.startswith("pageerror") or ("ChemLab: smoke:" not in l and re.search(r"\bERROR\b|Can't open dynamic library|GDExtension.*(fail|error)|Aborted", l, re.I))]
	print(f"smoke: the page cross-origin isolated: {isolated}")
	for l in said[:1] + errors[:20]:
		print("smoke: " + l)
	if not said or errors:
		print(text[-6000:])
		raise SystemExit("package: the exported page did not open its lab")


def package(args):
	v = version()
	out = os.path.abspath(args.out)
	os.makedirs(out, exist_ok=True)
	bins = glob.glob(os.path.join(PROJECT, "bin", "*template_release*"))
	if not bins:
		raise SystemExit("package: no template_release extension in engines/godot/bin (build it with GODOTCPP_TARGET=template_release)")
	if not os.path.exists(os.path.join(PROJECT, "pictures", "supplies.json")):
		raise SystemExit("package: no engines/godot/pictures/supplies.json (make pictures)")
	copy_data()
	fetch_templates(args.os, args.godot)
	godot_notice = godot_copyright(args.godot)
	stage = tempfile.mkdtemp(prefix="chem-package-")
	made = []
	if args.os == "macos":
		dmg = os.path.join(out, f"{NAME}-{v}-macos.dmg")
		export("macos", args.godot, dmg, v)
		dmg_with_notices(dmg, stage, godot_notice)
		made.append(dmg)
		if not args.no_smoke:
			mount = os.path.join(stage, "mount")
			run(["hdiutil", "attach", dmg, "-nobrowse", "-readonly", "-mountpoint", mount], check=True)
			try:
				app = glob.glob(os.path.join(mount, "*.app"))[0]
				smoke(glob.glob(os.path.join(app, "Contents", "MacOS", "*"))[0], out)
			finally:
				run(["hdiutil", "detach", mount, "-force"])
	elif args.os == "windows":
		folder = os.path.join(stage, TITLE)
		os.makedirs(folder)
		exe = os.path.join(folder, f"{NAME}.exe")
		export("windows", args.godot, exe, v)
		for dll in glob.glob(os.path.join(folder, "*.dll")):
			names = windows_dependencies(dll)
			print(f"package: {os.path.basename(dll)} names " + ", ".join(names))
		for f in windows_runtime():
			shutil.copy2(f, folder)
		put_notices(folder, godot_notice)
		have = {f.lower() for f in os.listdir(folder)}
		missing = sorted({n for dll in glob.glob(os.path.join(folder, "*.dll")) + [exe] for n in windows_dependencies(dll)
				if not windows_system(n) and n.lower() not in have})
		if missing:
			raise SystemExit("package: the game names DLLs it does not carry: " + ", ".join(missing))
		if not args.no_smoke:
			smoke(exe, out)
		z = os.path.join(out, f"{NAME}-{v}-windows-x86_64.zip")
		with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED) as zf:
			for f in sorted(os.listdir(folder)):
				zf.write(os.path.join(folder, f), os.path.join(TITLE, f))
		made.append(z)
		if shutil.which("wix"):
			m = os.path.join(out, f"{NAME}-{v}-windows-x86_64.msi")
			msi(folder, m, v)
			made.append(m)
		else:
			print("package: no `wix` (dotnet tool install --global wix --version 5.0.2): no .msi")
	elif args.os == "web":
		folder = os.path.join(stage, f"{NAME}-{v}-web")
		os.makedirs(folder)
		export("web", args.godot, os.path.join(folder, "index.html"), v)
		put_notices(folder, godot_notice)
		z = os.path.join(out, f"{NAME}-{v}-web.zip")
		with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED) as zf:
			for f in sorted(os.listdir(folder)):
				zf.write(os.path.join(folder, f), f)
		made.append(z)
		missing = web_unresolved(folder)
		if missing:
			raise SystemExit("package: the extension imports what the web template has not: " + ", ".join(missing[:40]))
		if not args.no_smoke:  # (after the zip: a page that fails is kept to be looked at)
			smoke_web(folder, out)
	else:
		folder = os.path.join(stage, f"{NAME}-{v}")
		os.makedirs(folder)
		binary = os.path.join(folder, f"{NAME}.x86_64")
		export("linux", args.godot, binary, v)
		put_notices(folder, godot_notice)
		if not args.no_smoke:
			smoke(binary, out)
		t = os.path.join(out, f"{NAME}-{v}-linux-x86_64.tar.gz")
		with tarfile.open(t, "w:gz") as tf:
			tf.add(folder, arcname=os.path.basename(folder))
		made.append(t)
	shutil.rmtree(stage, ignore_errors=True)
	for m in made:
		with open(m, "rb") as f:
			digest = hashlib.sha256(f.read()).hexdigest()
		print(f"package: {os.path.basename(m)} {os.path.getsize(m) / 1e6:.1f} MB sha256 {digest}")


# ------------------------------------------------------------------------------------------------ self-test
def presets():
	"""export_presets.cfg as {name: {key: value}}, each preset's options with it."""
	out, cur = {}, None
	sections = {}
	with open(PRESETS, encoding="utf-8") as f:
		for line in f:
			line = line.strip()
			m = re.match(r"\[(preset\.\d+)(\.options)?\]$", line)
			if m:
				cur = sections.setdefault(m.group(1), {})
				continue
			m = re.match(r'([\w/]+)=(.*)$', line)
			if m and cur is not None:
				cur[m.group(1)] = m.group(2).strip('"')
	for s in sections.values():
		out[s["name"]] = s
	return out


def matches(path, patterns):
	import fnmatch
	return any(fnmatch.fnmatch(path, p.strip()) for p in patterns.split(",") if p.strip())


def self_test():
	assert msi_version("0.239.0") == "0.2.3900", msi_version("0.239.0")
	assert msi_version("0.239.1") < msi_version("0.240.0") and msi_version("0.99.5") == "0.0.9905"
	assert msi_version("1.0.0") == "1.0.0"
	text = 'application/short_version="0.0.0"\napplication/version="0.0.0"\napplication/file_version="0.0.0.0"\n'
	assert stamped(text, "0.239.0") == 'application/short_version="0.239.0"\napplication/version="0.239.0"\napplication/file_version="0.239.0.0"\n'
	w = wxs(["C:/x/chem-game.exe", "C:/x/libchem_gd.dll"], "0.239.0")
	assert 'Version="0.2.3900"' in w and w.count("<File ") == 2 and 'Target="[INSTALLFOLDER]chem-game.exe"' in w
	assert w == wxs(["C:/x/chem-game.exe", "C:/x/libchem_gd.dll"], "0.239.0"), "the component GUIDs move"
	p = presets()
	assert set(PRESET.values()) <= set(p), sorted(p)
	# every file the host and the scenes read from res:// that Godot does not import is in each export
	used = set()
	for folder in (os.path.join(ROOT, "native", "hosts", "godot"), os.path.join(PROJECT, "scenes")):
		for f in os.listdir(folder):
			with open(os.path.join(folder, f), encoding="utf-8", errors="replace") as fh:
				used |= set(re.findall(r'res://([\w./-]+\.(?:json|glslinc|jsonl|csv|txt))', fh.read()))
	assert used, "no res:// files found"
	with open(os.path.join(PROJECT, "chem.gdextension"), encoding="utf-8") as f:
		ext = f.read()
	arch = {"macOS": "macos", "Windows Desktop": "windows", "Linux": "linux", "Web": "web"}
	for name, s in p.items():
		for u in sorted(used):
			assert matches(u, s["include_filter"]), f"{name}: res://{u} is not in its include_filter"
		for kept_out in ("tests/test_x.gd", "addons/gut/gut.gd", "tools/play.gd"):
			assert matches(kept_out, s["exclude_filter"]), f"{name}: {kept_out} is exported"
		# (the Mac's template is universal only: one universal library, `macos.release`, for both architectures)
		a = s.get("binary_format/architecture")
		# (Stage 251) the web's: the threaded template's, wasm32
		a = "threads.wasm32" if name == "Web" else a
		entry = f"{arch[name]}.release = " if a == "universal" else f"{arch[name]}.release.{a} = "
		assert entry in ext and (a != "universal" or ".universal.dylib" in ext), f"{name}: chem.gdextension has no {entry.strip(' =')}"
	assert p["macOS"]["application/bundle_identifier"], "the Mac needs a bundle identifier"
	web = p["Web"]
	assert web.get("variant/extensions_support") == "true" and web.get("variant/thread_support") == "true", "the web's preset: extensions and threads"
	assert web.get("progressive_web_app/ensure_cross_origin_isolation_headers") == "true", "the web's page isolated where its host cannot say so"
	# (Stage 674) the licences are each there to pack, the third parties' naming all that is vendored
	with tempfile.TemporaryDirectory() as t:
		put_notices(t, os.path.join(ROOT, "LICENSE"))  # (any file in Godot's place: its own is fetched)
		assert sorted(os.listdir(t)) == sorted([*notices(), GODOT_NOTICE]), os.listdir(t)
	with open(os.path.join(ROOT, "THIRD_PARTY.md"), encoding="utf-8") as f:
		third = f.read()
	for d in os.listdir(os.path.join(ROOT, "native", "extern")):
		assert d == "README.md" or f"native/extern/{d}`" in third, f"THIRD_PARTY.md does not name native/extern/{d}"
	page = 'x\nconst GODOT_CONFIG = {"args":[],"executable":"index"};\nconst e = 1;\n'
	given = re.sub(r"(const GODOT_CONFIG = .*?;)\n", lambda m: m.group(1) + '\nGODOT_CONFIG.args = ["--", "--smoke"];\n', page, count=1, flags=re.S)
	assert 'GODOT_CONFIG.args = ["--", "--smoke"];\nconst e' in given, given
	# a module importing env.f and env.memory (shared, 1 to 2 pages) and exporting g, read back
	def vec(items):
		return bytes([len(items)]) + b"".join(items)

	def s_(text):
		return bytes([len(text)]) + text.encode()

	types = b"\x01" + bytes([4]) + vec([b"\x60\x00\x00"])
	imports = vec([s_("env") + s_("f") + b"\x00\x00", s_("env") + s_("memory") + b"\x02\x03\x01\x02"])
	funcs = vec([b"\x00"])
	exports = vec([s_("g") + b"\x00\x01"])
	code = vec([b"\x02\x00\x0b"])
	module = b"\x00asm\x01\x00\x00\x00" + types + b"\x02" + bytes([len(imports)]) + imports + b"\x03" + bytes([len(funcs)]) + funcs \
		+ b"\x07" + bytes([len(exports)]) + exports + b"\x0a" + bytes([len(code)]) + code
	with tempfile.TemporaryDirectory() as t:
		with open(os.path.join(t, "m.wasm"), "wb") as f:
			f.write(module)
		assert wasm_symbols(os.path.join(t, "m.wasm")) == ([("env", "f"), ("env", "memory")], ["g"]), wasm_symbols(os.path.join(t, "m.wasm"))
	print(f"package self-test: ok ({len(used)} res:// files in every preset's export)")


def main():
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument("--os", choices=sorted(PRESET), default={"Darwin": "macos", "Windows": "windows"}.get(platform.system(), "linux"))
	ap.add_argument("--godot", default=os.environ.get("GODOT", "godot"))
	ap.add_argument("--out", default=os.path.join(ROOT, "build", "package"))
	ap.add_argument("--no-smoke", action="store_true")
	ap.add_argument("--self-test", action="store_true")
	ap.add_argument("--serve", metavar="FOLDER|ZIP", help="(Stage 251) a web export served on this machine, cross-origin isolated")
	ap.add_argument("--port", type=int, default=8060)
	ap.add_argument("--open", action="store_true", help="open the page in the browser")
	args = ap.parse_args()
	if args.self_test:
		self_test()
	elif args.serve:
		folder = args.serve
		if folder == "latest":
			folder = fetch_web()
		if folder.endswith(".zip"):
			folder = tempfile.mkdtemp(prefix="chem-web-")
			with zipfile.ZipFile(args.serve) as zf:
				zf.extractall(folder)
		server, url = serve(os.path.abspath(folder), args.port)
		print(f"package: {url} (Ctrl+C stops it)", flush=True)
		if args.open:
			subprocess.run(["open" if sys.platform == "darwin" else "xdg-open", url])
		try:
			while True:
				time.sleep(3600)
		except KeyboardInterrupt:
			server.shutdown()
	else:
		package(args)


if __name__ == "__main__":
	main()
