#!/usr/bin/env python3
"""chemsim as a tarball a person unpacks and runs (Stage 739, T-HEAD-6; docs/TDD_739_CHEMSIM_MANUAL.md).

  chemsim_dist.py [--bin BINARY] [--out DIR] [--smoke]
      chemsim-<version>-<os>-<arch>.tar.gz into DIR (build/chemsim):
        chemsim-<version>/bin/chemsim                       the binary, its symbols stripped
        chemsim-<version>/share/man/man1/chemsim.1          its manual (chemsim help --man: the help's own table)
        chemsim-<version>/share/chemsim/completions/        chemsim.bash, _chemsim (zsh), chemsim.fish
        chemsim-<version>/README.md                         what it is, how to start
        chemsim-<version>/LICENSE.txt, THIRD_PARTY.md, DATA_LICENSE.md, DATA_CREDITS.md (and the smell table's, where
                                                            this copy has it: its data is built in)
      --smoke: the tarball unpacked in an empty folder, away from the repository, and run as a person would: its
      version, a lab folder from a template and its script run there, the manual's page read.
  chemsim_dist.py --self-test

Nothing is published (the user decides a release: T-HEAD-6, publishing asked first). The Mac's binary needs a macOS
as new as the one that built it (no deployment target is set yet: the release's own build will).
"""
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NOTICES = {"LICENSE.txt": "LICENSE", "THIRD_PARTY.md": "THIRD_PARTY.md", "DATA_LICENSE.md": "data/LICENSE.md",
           "DATA_CREDITS.md": "data/CREDITS.md"}
PART_NOTICES = {"SMELL_LICENSE.md": "data/smell/LICENSE.md", "SMELL_CREDITS.md": "data/smell/CREDITS.md"}
README = """# chemsim {version}

A chemistry lab from a shell: a bench, commands done to it, time, and what the instruments read. The lab follows
mechanical, physical and chemical laws, with the conservation laws held as invariants; the same inputs give the same
lab, digest and all, on every machine.

    bin/chemsim help                       the verbs
    bin/chemsim init mylab --template demo  a lab folder to start from
    cd mylab && ../bin/chemsim run scripts/demo.json
    bin/chemsim help --man | man -l -       (or: man share/man/man1/chemsim.1)

Completion: `source share/chemsim/completions/chemsim.bash` (bash), `_chemsim` on zsh's fpath, `chemsim.fish` in
fish's completions folder.

The code is under the MIT licence (LICENSE.txt); the data built into the binary under CC BY 4.0 but for the parts
DATA_LICENSE.md names (DATA_CREDITS.md credits every source); third parties' code: THIRD_PARTY.md.
"""


def version():
    with open(os.path.join(ROOT, "GAME_SPEC.md"), encoding="utf-8") as f:
        for line in f:
            m = re.match(r"Version (\d+\.\d+\.\d+)", line)
            if m:
                return m.group(1)
    raise SystemExit("chemsim_dist: no Version line in GAME_SPEC.md")


def target():
    """(os, arch) as the tarball's name says them."""
    os_ = {"darwin": "macos", "linux": "linux", "win32": "windows"}.get(sys.platform, sys.platform)
    arch = {"x86_64": "x86_64", "amd64": "x86_64", "arm64": "arm64", "aarch64": "arm64"}.get(platform.machine().lower(), platform.machine())
    return os_, arch


def notices(root=ROOT):
    """The notices a tarball carries: a part's own where this copy has the part."""
    out = dict(NOTICES)
    out.update({k: v for k, v in PART_NOTICES.items() if os.path.exists(os.path.join(root, v))})
    return out


def out_of(binary, *args):
    done = subprocess.run([binary, *args], capture_output=True, text=True)
    if done.returncode != 0:
        raise SystemExit(f"chemsim_dist: {os.path.basename(binary)} {' '.join(args)}: exit {done.returncode}: {done.stderr.strip()[:300]}")
    return done.stdout


def make(binary, out):
    v = version()
    os_, arch = target()
    name = f"chemsim-{v}"
    os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        top = os.path.join(d, name)
        for sub in ("bin", "share/man/man1", "share/chemsim/completions"):
            os.makedirs(os.path.join(top, sub))
        exe = os.path.join(top, "bin", "chemsim" + (".exe" if os_ == "windows" else ""))
        shutil.copy2(binary, exe)
        if os_ != "windows" and shutil.which("strip"):
            subprocess.run(["strip", "-S" if os_ == "macos" else "--strip-debug", exe], check=True)
        files = {"share/man/man1/chemsim.1": out_of(binary, "help", "--man"),
                 "share/chemsim/completions/chemsim.bash": out_of(binary, "completion", "bash"),
                 "share/chemsim/completions/_chemsim": out_of(binary, "completion", "zsh"),
                 "share/chemsim/completions/chemsim.fish": out_of(binary, "completion", "fish"),
                 "README.md": README.format(version=v)}
        for path, text in files.items():
            with open(os.path.join(top, path), "w", encoding="utf-8") as f:
                f.write(text)
        for there, here in notices().items():
            shutil.copy2(os.path.join(ROOT, here), os.path.join(top, there))
        tarball = os.path.join(out, f"{name}-{os_}-{arch}.tar.gz")
        with tarfile.open(tarball, "w:gz") as t:
            t.add(top, arcname=name, filter=lambda i: setattr(i, "uname", "") or setattr(i, "gname", "") or setattr(i, "uid", 0)
                  or setattr(i, "gid", 0) or i)
    return tarball


def smoke(tarball):
    """The tarball unpacked in an empty folder, away from the repository, and used as a person would."""
    with tempfile.TemporaryDirectory() as d:
        with tarfile.open(tarball) as t:
            t.extractall(d, filter="data")
        top = os.path.join(d, os.listdir(d)[0])
        exe = os.path.join(top, "bin", "chemsim" + (".exe" if sys.platform == "win32" else ""))
        env = dict(os.environ, XDG_CONFIG_HOME=os.path.join(d, "xdg"), HOME=d)
        env.pop("CHEMSIM_DATA", None)
        env.pop("CHEMSIM_NOTEBOOK", None)
        lab = os.path.join(d, "lab")

        def run(*args, cwd=d):
            done = subprocess.run([exe, *args], cwd=cwd, env=env, capture_output=True, text=True)
            if done.returncode != 0:
                raise SystemExit(f"chemsim_dist: smoke: chemsim {' '.join(args)}: exit {done.returncode}: {done.stderr.strip()[:300]}")
            return done.stdout
        assert "species" in run("version"), "smoke: version"
        run("init", lab, "--template", "titration")
        run("-q", "run", "scripts/titration.chem", cwd=lab)
        assert len(os.listdir(os.path.join(lab, "runs"))) == 1, "smoke: the run not kept in runs/"
        assert run("help", "--man").startswith(".TH CHEMSIM 1"), "smoke: the manual"
        for f in ("LICENSE.txt", "DATA_LICENSE.md", "README.md", "share/man/man1/chemsim.1", "share/chemsim/completions/chemsim.bash"):
            assert os.path.exists(os.path.join(top, f)), f"smoke: no {f}"
    print(f"chemsim_dist: smoke: {os.path.basename(tarball)} unpacked and run away from the repository: ok")


def self_test():
    os_, arch = target()
    assert os_ in ("macos", "linux", "windows") or os_, os_
    assert re.fullmatch(r"\d+\.\d+\.\d+", version())
    n = notices()
    assert all(os.path.exists(os.path.join(ROOT, p)) for p in n.values()), n
    with tempfile.TemporaryDirectory() as d:
        for p in NOTICES.values():
            os.makedirs(os.path.dirname(os.path.join(d, p)) or d, exist_ok=True)
            open(os.path.join(d, p), "w").close()
        assert set(notices(d)) == set(NOTICES)  # (no smell table in this copy: its notices not asked for)
    print("chemsim_dist: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    opts = {"--bin": os.path.join(ROOT, "native", "build-core", "chemsim"), "--out": os.path.join(ROOT, "build", "chemsim")}
    smoke_too, i = False, 0
    while i < len(argv):
        if argv[i] in opts and i + 1 < len(argv):
            opts[argv[i]] = argv[i + 1]
            i += 2
        elif argv[i] == "--smoke":
            smoke_too, i = True, i + 1
        else:
            print(__doc__)
            return 2
    if not os.path.isfile(opts["--bin"]):
        print(f"chemsim_dist: no binary at {opts['--bin']} (make chemsim)")
        return 2
    tarball = make(opts["--bin"], opts["--out"])
    print(f"chemsim_dist: {tarball} ({os.path.getsize(tarball) >> 10} KB)")
    if smoke_too:
        smoke(tarball)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
