#!/usr/bin/env python3
"""Make a vertical animated Short from a scene written in C++. Run without arguments for the list of commands.

Everything a scene produces goes into the folder "out" next to the scene file:
  out/<scene>/stills/   single pictures and sheet_*.jpg     out/<scene>/shots/   one mp4 per shot
  out/<scene>/<scene>.mp4   the film                        out/<scene>/<scene>_preview.mp4   the same at half size
"""
import argparse, concurrent.futures, hashlib, os, platform, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

SKILL = Path(__file__).resolve().parent.parent
ENGINE = SKILL / "engine"
TEMPLATES = SKILL / "templates"
FLAGS = ["-std=c++20", "-O2", "-w"]
WINDOWS = os.name == "nt"
LIBS = ["-framework", "OpenGL", "-lz"] if sys.platform == "darwin" else ["-lopengl32", "-lgdi32", "-luser32", "-static"] if WINDOWS else ["-lEGL", "-lOpenGL", "-lz", "-lpthread"]
FPS = 30


def stop(text):
    sys.exit("\n" + text.strip() + "\n")


def run(cmd, **kw):
    if kw.get("text"):
        kw.update(encoding="utf-8", errors="replace")
    return subprocess.run([str(c) for c in cmd], **kw)


def scratch():
    """A temporary folder. A virus scanner may still hold a file in it at the end: that is no reason to stop."""
    return tempfile.TemporaryDirectory(**({"ignore_cleanup_errors": True} if sys.version_info >= (3, 10) else {}))


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def find_fresh_installs():
    """winget puts programs where only a newly opened terminal finds them. Look there too, so nobody has to restart."""
    base = Path(os.environ.get("LOCALAPPDATA", "")) / "Microsoft" / "WinGet"
    for folder in [base / "Links", *base.glob("Packages/*LLVM-MinGW*/*/bin"), *base.glob("Packages/*FFmpeg*/*/bin")]:
        if folder.is_dir() and str(folder) not in os.environ["PATH"]:
            os.environ["PATH"] += os.pathsep + str(folder)


# ---------------------------------------------------------------- set-up
def compiler():
    names = ["clang++", "g++", "c++"]
    if WINDOWS:  # the full name first: a plain clang++ may belong to Visual Studio and miss half of what is needed
        names.insert(0, ("aarch64" if platform.machine().lower() == "arm64" else "x86_64") + "-w64-mingw32-clang++")
    for name in (os.environ.get("CXX"), *names):
        if name and shutil.which(name):
            return name
    return None


def install_hint(what):
    """The command that installs a missing piece on this system."""
    if sys.platform == "darwin":
        return {"compiler": "xcode-select --install", "ffmpeg": "brew install ffmpeg      (brew itself: https://brew.sh)"}[what]
    if WINDOWS:
        return {"compiler": "winget install -e --id MartinStorsjo.LLVM-MinGW.UCRT", "ffmpeg": "winget install -e --id Gyan.FFmpeg"}[what]
    if shutil.which("apt"):
        return {"compiler": "sudo apt install clang libegl-dev libopengl-dev zlib1g-dev", "ffmpeg": "sudo apt install ffmpeg"}[what]
    if shutil.which("dnf"):
        return {"compiler": "sudo dnf install clang libglvnd-devel zlib-devel", "ffmpeg": "sudo dnf install ffmpeg"}[what]
    return {"compiler": "a C++20 compiler (clang or gcc) with the EGL, OpenGL and zlib development files", "ffmpeg": "https://ffmpeg.org/download.html"}[what]


def cmd_check(a):
    ok = True

    def line(good, name, text):
        nonlocal ok
        ok = ok and good
        print(f"  {'OK     ' if good else 'MISSING'}  {name:<12} {text}")

    print("\nWhat a film needs:")
    line(sys.version_info >= (3, 9), "Python", f"{platform.python_version()}" + ("" if sys.version_info >= (3, 9) else ": install 3.9 or newer"))
    cxx, compiled = compiler(), False
    with scratch() as tmp:
        if cxx:
            src = Path(tmp) / "t.cpp"
            src.write_text('#include "rk/gl.h"\n' + ("" if WINDOWS else "#include <zlib.h>\n") + '#include <optional>\n#include <cstdio>\nstruct A { int x = 0, y = 0; };\nint main() { A a{.y = 2}; if (!rk::makeContext()) return 1; printf("%s, OpenGL %s\\n", glGetString(GL_RENDERER), glGetString(GL_VERSION)); return a.y - 2; }\n')
            r = run([cxx, *FLAGS, "-I", ENGINE / "src", src, ENGINE / "src/rk/gl.cpp", *LIBS, "-o", Path(tmp) / "t.exe"], capture_output=True, text=True)
            compiled = r.returncode == 0
            line(compiled, "Compiler", cxx if compiled else f"{cxx} cannot build the engine's test program. Install: {install_hint('compiler')}\n{' ' * 25}It said: {(r.stderr.strip().splitlines() or ['nothing'])[0]}")
        else:
            line(False, "Compiler", f"it turns the scene into a program. Install: {install_hint('compiler')}")
        if compiled:
            r = run([Path(tmp) / "t.exe"], capture_output=True, text=True)
            line(r.returncode == 0, "Graphics", r.stdout.strip() if r.returncode == 0 else "no OpenGL 4.1 graphics found. Update the graphics driver and run this in a normal desktop session")
        else:
            print("  ...      Graphics     is checked once the compiler works")
    if shutil.which("ffmpeg") and shutil.which("ffprobe"):
        enc = run(["ffmpeg", "-hide_banner", "-encoders"], capture_output=True, text=True).stdout
        good = "libx264" in enc
        line(good, "FFmpeg", "writes the video files" if good else f"found, but without the libx264 encoder. Install the full version: {install_hint('ffmpeg')}")
    else:
        line(False, "FFmpeg", f"it writes the video files. Install: {install_hint('ffmpeg')}")
    free = shutil.disk_usage(Path.home()).free / 1e9
    line(free > 1, "Disk", f"{free:.0f} GB free, a film needs well under 1 GB")
    print("\nReady. Next: short.py new <template> <name>\n" if ok else "\nInstall what is missing, then run the check again.\n")
    sys.exit(0 if ok else 1)


# ---------------------------------------------------------------- building
def writable(folder):
    try:
        folder.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryFile(dir=folder):
            return True
    except OSError:
        return False


def ingredients(dep):
    """Fingerprint of everything an object file was made from, or None. It compares dates with themselves, never with the
    clock: a zip carries the time of another country, and its files may seem to come from the future."""
    if not dep.exists():
        return None
    names = re.sub(r"\\\n", " ", read(dep))
    names = re.split(r":\s", names, maxsplit=1)[-1]  # a colon with a blank behind it: C:/ has none
    h = hashlib.sha1()
    for name in re.split(r"(?<!\\)\s+", names.strip()):
        try:
            st = Path(name.replace("\\ ", " ").replace("$$", "$").replace("\\#", "#")).stat()
        except OSError:
            return None
        h.update(f"{name} {st.st_mtime_ns} {st.st_size}\n".encode())
    return h.hexdigest()


def fresh(obj, dep):
    """True when nothing the object file was made from has changed since."""
    mark = obj.with_suffix(".mark")
    return obj.exists() and mark.exists() and read(mark) == ingredients(dep)


def compile_all(sources, folder, cxx):
    jobs, objects = [], []
    for src in sources:
        tag = hashlib.sha1(str(src).encode()).hexdigest()[:8]
        obj, dep = folder / f"{src.stem}_{tag}.o", folder / f"{src.stem}_{tag}.d"
        objects.append(obj)
        if not fresh(obj, dep):
            jobs.append((src, obj, dep))

    def one(job):
        src, obj, dep = job
        part = obj.with_suffix(f".{os.getpid()}.tmp")  # renamed when complete, so an interrupted build leaves nothing half done
        r = run([cxx, *FLAGS, "-fdiagnostics-color=never", "-I", (ENGINE / "src").as_posix(), "-MMD", "-MF", dep.as_posix(), "-c", src.as_posix(), "-o", part.as_posix()], capture_output=True, text=True)
        if r.returncode == 0:
            os.replace(part, obj)
            obj.with_suffix(".mark").write_text(ingredients(dep) or "", encoding="utf-8")
        return src, r

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for src, r in pool.map(one, jobs):
            if r.returncode:
                lines = r.stderr.splitlines()
                keep = [l for l in lines if "error" in l][:8] or lines[:12]
                hint = "\nHint: a shot function has a name the system uses itself (wait, time, pause, signal, link ...). Let the names of shot functions end in Shot: waitShot.\n" if "joinShots" in r.stderr else ""
                stop(f"{src.name} does not compile yet:\n" + "\n".join("  " + l for l in keep) + "\n" + hint + "\nFull message:\n" + "\n".join(lines[:40]))
    return objects, len(jobs)


def name_card(folder, cxx):
    """Windows only: tells the system that the program reads file names as UTF-8, so a folder may be called Zoë or Łukasz."""
    out = folder / "utf8.res.o"
    tool = next((t for t in (cxx.replace("clang++", "windres"), "windres", "llvm-windres") if shutil.which(t)), None)
    if not out.exists() and tool:
        (folder / "utf8.manifest").write_text('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><assembly manifestVersion="1.0" xmlns="urn:schemas-microsoft-com:asm.v1"><application><windowsSettings><activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/WindowsSettings">UTF-8</activeCodePage></windowsSettings></application></assembly>', encoding="utf-8")
        (folder / "utf8.rc").write_text('1 24 "utf8.manifest"\n', encoding="utf-8")
        run([tool, "utf8.rc", "-O", "coff", "-o", out.name], cwd=folder, capture_output=True)
    return [out] if out.exists() else []


def build(scene):
    cxx = compiler() or stop(f"No C++ compiler found. Install: {install_hint('compiler')}")
    t0 = time.time()
    shelf = ENGINE / "build"
    if not writable(shelf):
        shelf = Path.home() / ".cache" / "cartoon-shorts"
    shelf = shelf / hashlib.sha1((cxx + " ".join(FLAGS) + str(ENGINE)).encode()).hexdigest()[:8]
    shelf.mkdir(parents=True, exist_ok=True)
    engine_src = sorted((ENGINE / "src").glob("rk/*.cpp")) + sorted((ENGINE / "src").glob("kit/*.cpp"))
    if not list(shelf.glob("*.o")):
        print("Building the engine. This happens once and takes a minute or two.", flush=True)
    objects, n1 = compile_all(engine_src, shelf, cxx)
    if WINDOWS:
        objects += name_card(shelf, cxx)
    # Everything named <scene>_something.cpp next to the scene belongs to it.
    own = [scene] + sorted(p for p in scene.parent.glob(scene.stem + "_*.cpp"))
    folder = scene.parent / "out" / ".build"
    folder.mkdir(parents=True, exist_ok=True)
    mine, n2 = compile_all(own, folder, cxx)
    binary = folder / (scene.stem + (".exe" if WINDOWS else ""))
    if n1 or n2 or not binary.exists() or any(o.stat().st_mtime > binary.stat().st_mtime for o in objects + mine):
        r = run([cxx, *objects, *mine, *LIBS, "-o", binary], capture_output=True, text=True)
        if r.returncode:
            stop("The scene compiled but could not be put together:\n" + r.stderr[:3000])
        print(f"Built {scene.stem} in {time.time() - t0:.0f} s.", flush=True)
    return binary


# ---------------------------------------------------------------- the engine program
class Scene:
    def __init__(self, path):
        p = Path(path).expanduser()
        if p.suffix != ".cpp":
            p = p.with_name(p.name + ".cpp")
        self.src = p.resolve()
        if not self.src.exists():
            stop(f"There is no scene file {self.src}\nMake one with: short.py new <template> <name>")
        self.binary = build(self.src)
        self.stem = self.src.stem
        self.out = self.src.parent / "out" / self.stem
        listed = [l.strip() for l in self.call(["list"], quiet=True).splitlines() if l.startswith("  ")]
        if not listed:
            stop(f"{self.src.name} holds no scene. It needs RK_SCENE({self.stem}) {{ ... }}")
        self.name = self.stem if self.stem in listed else listed[0]

    def call(self, args, quiet=False):
        env = dict(os.environ, RK_ROOT=str(ENGINE))
        r = run([self.binary, *args], cwd=ENGINE, env=env, capture_output=True, text=True)
        noise = [l for l in r.stderr.splitlines() if l.strip() and "| scene built in" not in l]
        if r.returncode:
            last = "\n".join("  " + l for l in noise[-12:]) or f"  it stopped with code {r.returncode} and no message"
            stop(f"The scene stopped with an error:\n{last}")
        if not quiet:
            for l in noise:
                if "error" in l.lower():
                    print("  note: " + l)
        return r.stdout

    def shots(self):
        """(name, from, to, speed) of every shot. A scene without cuts is one shot called film."""
        rows = [l.split() for l in self.call(["shots", self.name], quiet=True).splitlines() if l.strip()]
        return [(r[0], float(r[1]), float(r[2]), float(r[3])) for r in rows]


# ---------------------------------------------------------------- sheets of pictures
# 5 x 7 dot letters, one number per column, lowest bit on top. Enough for times and shot names.
DOTS = {" ": (0, 0, 0, 0, 0), ".": (0, 96, 96, 0, 0), ":": (0, 54, 54, 0, 0), "-": (8, 8, 8, 8, 8), "_": (64, 64, 64, 64, 64),
        "0": (62, 81, 73, 69, 62), "1": (0, 66, 127, 64, 0), "2": (66, 97, 81, 73, 70), "3": (33, 65, 69, 75, 49), "4": (24, 20, 18, 127, 16), "5": (39, 69, 69, 69, 57), "6": (60, 74, 73, 73, 48), "7": (1, 113, 9, 5, 3), "8": (54, 73, 73, 73, 54), "9": (6, 73, 73, 41, 30),
        "A": (126, 17, 17, 17, 126), "B": (127, 73, 73, 73, 54), "C": (62, 65, 65, 65, 34), "D": (127, 65, 65, 34, 28), "E": (127, 73, 73, 73, 65), "F": (127, 9, 9, 9, 1), "G": (62, 65, 73, 73, 122), "H": (127, 8, 8, 8, 127), "I": (0, 65, 127, 65, 0), "J": (32, 64, 65, 63, 1), "K": (127, 8, 20, 34, 65), "L": (127, 64, 64, 64, 64), "M": (127, 2, 12, 2, 127),
        "N": (127, 4, 8, 16, 127), "O": (62, 65, 65, 65, 62), "P": (127, 9, 9, 9, 6), "Q": (62, 65, 81, 33, 94), "R": (127, 9, 25, 41, 70), "S": (70, 73, 73, 73, 49), "T": (1, 1, 127, 1, 1), "U": (63, 64, 64, 64, 63), "V": (31, 32, 64, 32, 31), "W": (63, 64, 56, 64, 63), "X": (99, 20, 8, 20, 99), "Y": (7, 8, 112, 8, 7), "Z": (97, 81, 73, 69, 67)}
BAR, GAP, PAPER, LETTER = 22, 6, b"\x18\x18\x1c", b"\xf4\xf0\xe6"


def label_rows(text, width):
    """BAR rows of pixels, width wide, with the text on them."""
    rows = [bytearray(PAPER * width) for _ in range(BAR)]
    x = 4
    for ch in text.upper():
        cols = DOTS.get(ch, DOTS["-"])
        if x + 12 > width:
            break
        for cx, bits in enumerate(cols):
            for cy in range(7):
                if bits >> cy & 1:
                    for r in (0, 1):
                        rows[4 + cy * 2 + r][(x + cx * 2) * 3:(x + cx * 2 + 2) * 3] = LETTER * 2
        x += 12
    return rows


def write_sheet(frames, labels, width, height, cols, target):
    """frames: raw rgb pictures of width x height. Writes one labelled jpg."""
    cols = max(1, min(cols, len(frames)))
    W, blank = cols * (width + GAP) + GAP, None
    picture = bytearray()
    margin = PAPER * GAP
    for start in range(0, len(frames), cols):
        row, names = frames[start:start + cols], labels[start:start + cols]
        picture += PAPER * W * GAP
        tops = [label_rows(n, width) for n in names]
        fill = PAPER * ((cols - len(row)) * (width + GAP))
        for y in range(BAR):
            picture += margin + b"".join(bytes(t[y]) + margin for t in tops) + fill
        for y in range(height):
            picture += margin + b"".join(f[y * width * 3:(y + 1) * width * 3] + margin for f in row) + fill
    picture += PAPER * W * GAP
    H = len(picture) // (W * 3)
    target.parent.mkdir(parents=True, exist_ok=True)
    run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-i", "-", "-frames:v", "1", "-update", "1", "-q:v", "3", target], input=bytes(picture), check=True)


def raw_frames(args, width, height, filters=""):
    """Runs ffmpeg on an input and returns its pictures as raw rgb."""
    r = run(["ffmpeg", "-v", "error", *args, "-vf", f"{filters}setpts=N/{FPS}/TB,scale={width}:{height}:flags=lanczos", "-r", FPS, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True)
    if r.returncode:
        stop("FFmpeg could not read the pictures:\n" + r.stderr.decode(errors="replace")[:1500])
    size = width * height * 3
    return [r.stdout[k:k + size] for k in range(0, len(r.stdout) - size + 1, size)]


def film_time(scene, text, shots):
    """'1.5' or 'shot:0.4' -> (label, time as the engine reads it)."""
    text = text.strip()
    if ":" in text:
        name, t = text.split(":", 1)
        if name not in [s[0] for s in shots]:
            stop(f"{scene.stem} has no shot called {name}. It has: {', '.join(s[0] for s in shots) or 'no named shots'}")
        return f"{name} {float(t):g}", text
    return f"{float(text):g}", text


def take_stills(scene, times, labels, full, folder):
    """Renders pictures and returns their paths."""
    folder.mkdir(parents=True, exist_ok=True)
    with scratch() as tmp:
        scene.call(["still", scene.name, ",".join(times), os.path.join(tmp, "%04d.png")] + ([] if full else ["--half"]))
        made = []
        for k, label in enumerate(labels):
            target = folder / (re.sub(r"[^A-Za-z0-9.]+", "_", label) + ("_full" if full else "") + ".png")
            shutil.move(os.path.join(tmp, f"{k:04d}.png"), target)
            made.append(target)
    return made


def sheet_of(pictures, labels, cols, width, target):
    height = round(width * 16 / 9 / 2) * 2
    with scratch() as tmp:
        for k, p in enumerate(pictures):
            shutil.copyfile(p, os.path.join(tmp, f"{k:04d}.png"))
        frames = raw_frames(["-framerate", FPS, "-i", os.path.join(tmp, "%04d.png")], width, height)
    write_sheet(frames, labels, width, height, cols, target)


# ---------------------------------------------------------------- commands
def cmd_templates(a):
    print("\nTemplates:")
    for p in sorted(TEMPLATES.glob("*.cpp")):
        print(f"  {p.stem:<10} {read(p).splitlines()[0].lstrip('/ ')}")
    print()


def cmd_new(a):
    src = TEMPLATES / f"{a.template}.cpp"
    if not src.exists():
        stop(f"No template called {a.template}. There are: {', '.join(p.stem for p in sorted(TEMPLATES.glob('*.cpp')))}")
    name = re.sub(r"[^a-z0-9_]+", "_", re.sub(r"['\u2019]", "", a.name.lower())).strip("_")
    if not name or name[0].isdigit():
        name = "film_" + name
    folder = Path(a.to).expanduser().resolve() if a.to else Path.cwd() / name
    if SKILL in [folder, *folder.parents]:
        stop("Put the film in a folder of its own, outside the skill: --to <folder>")
    target = folder / f"{name}.cpp"
    if target.exists():
        stop(f"{target} is already there. Choose another name.")
    folder.mkdir(parents=True, exist_ok=True)
    target.write_text(read(src).replace(f"RK_SCENE({a.template})", f"RK_SCENE({name})").replace(f"{a.template}_timing.txt", f"{name}_timing.txt"), encoding="utf-8")
    print(f"\nScene:   {target}")
    timing = TEMPLATES / f"{a.template}_timing.txt"
    if timing.exists():
        (folder / f"{name}_timing.txt").write_text(read(timing).replace(f"{a.template}.cpp", f"{name}.cpp"), encoding="utf-8")
        print(f"Timing:  {folder / (name + '_timing.txt')}")
    print(f'\nFirst look: short.py sheet "{target}"\n')


def cmd_build(a):
    s = Scene(a.scene)
    print(f"{s.stem} is ready.")


def cmd_shots(a):
    s = Scene(a.scene)
    rows = s.shots()
    for name, t0, t1, speed in rows:
        print(f"  {name:<14} {t0:6.2f} to {t1:6.2f} s   {t1 - t0:5.2f} s long" + (f"   speed {speed:g}" if speed != 1 else ""))


def cmd_stills(a):
    s = Scene(a.scene)
    shots = s.shots()
    pairs = [film_time(s, t, shots) for t in a.times.split(",") if t.strip()]
    labels, times = [p[0] for p in pairs], [p[1] for p in pairs]
    made = take_stills(s, times, labels, a.full, s.out / "stills")
    for p in made:
        print(p)
    if len(made) > 1:
        target = s.out / "stills" / "sheet_stills.jpg"
        sheet_of(made, labels, a.cols, a.width, target)
        print(f"Side by side: {target}")


def cmd_sheet(a):
    p = Path(a.scene).expanduser()
    if p.suffix.lower() in (".mp4", ".mov", ".m4v"):  # from a finished film
        p = p.resolve()
        if not p.exists():
            stop(f"There is no film {p}")
        length = float(run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=duration", "-of", "csv=p=0", p], capture_output=True, text=True).stdout.strip().splitlines()[0].strip(","))
        step = max(1, round((a.every or max(0.2, length / 30)) * FPS))
        height = round(a.width * 16 / 9 / 2) * 2
        frames = raw_frames(["-i", p], a.width, height, f"select=not(mod(n\\,{step})),")
        target = p.with_name(p.stem + "_sheet.jpg")
        write_sheet(frames, [f"{k * step / FPS:.2f}" for k in range(len(frames))], a.width, height, a.cols, target)
        print(target)
        return
    s = Scene(a.scene)
    shots = s.shots()
    if a.shot:
        shots = [q for q in shots if q[0] == a.shot] or stop(f"{s.stem} has no shot called {a.shot}")
    total = sum(q[2] - q[1] for q in shots)
    every = a.every or max(0.1, round(total / 24, 1))
    times, labels = [], []
    for name, t0, t1, speed in shots:  # every shot shows its first and its last frame
        t = 0.0
        marks = []
        while t < t1 - t0 - 1 / FPS - every * 0.4:
            marks.append(t)
            t += every
        marks.append(max(0.0, t1 - t0 - 1 / FPS))
        for m in marks:
            times.append(f"{t0 + m + 1e-4:.4f}")
            labels.append(f"{name} {m * speed:.2f}".strip())
    with scratch() as tmp:
        made = take_stills(s, times, [f"{k:04d}" for k in range(len(times))], False, Path(tmp))
        target = s.out / "stills" / (f"sheet_{a.shot}.jpg" if a.shot else "sheet_film.jpg")
        sheet_of(made, labels, a.cols, a.width, target)
    print(f"{len(times)} pictures, times are seconds inside the shot.\n{target}")


def render(s, target, extra):
    """One mp4 from the engine. Written elsewhere first, so an interrupted run leaves no broken film."""
    target.parent.mkdir(parents=True, exist_ok=True)
    with scratch() as tmp:
        part = os.path.join(tmp, "part.mp4")
        t0 = time.time()
        s.call(["video", s.name, part, *extra])
        shutil.move(part, target)
    return time.time() - t0


def fingerprint(s, shot, half):
    h = hashlib.sha1(s.binary.read_bytes())
    h.update(repr((shot[0], round(shot[2] - shot[1], 4), shot[3], half)).encode())
    return h.hexdigest()


def render_shot(s, number, shot, half, again=False):
    name, t0, t1, speed = shot
    folder = s.out / ("shots_preview" if half else "shots")
    target = folder / f"{number:02d}_{name}.mp4"
    key = folder / ".keys" / f"{name}.txt"
    mark = fingerprint(s, shot, half)
    if key.exists() and key.read_text().split() == [mark]:
        old = next((p for p in folder.glob(f"[0-9][0-9]_{name}.mp4")), None)
        if old and not again:
            if old != target:
                old.replace(target)
            print(f"  {name:<14} unchanged, kept")
            return target
    for p in folder.glob(f"[0-9][0-9]_{name}.mp4"):
        p.unlink()
    took = render(s, target, ["--shot", name] + (["--half"] if half else []))
    key.parent.mkdir(parents=True, exist_ok=True)
    key.write_text(mark)
    print(f"  {name:<14} {t1 - t0:5.2f} s of film, rendered in {took:.0f} s", flush=True)
    return target


def duration(path):
    out = run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path], capture_output=True, text=True).stdout.strip()
    return float(out) if out else 0.0


def cmd_shot(a):
    s = Scene(a.scene)
    shots = s.shots()
    names = [q[0] for q in shots]
    if a.name not in names:
        stop(f"{s.stem} has no shot called {a.name}. It has: {', '.join(names) or 'no named shots'}")
    k = names.index(a.name)
    print(render_shot(s, k + 1, shots[k], a.half, again=True))


def make_film(a, half):
    s = Scene(a.scene)
    voice = Path(a.voice).expanduser().resolve() if a.voice else None
    if voice and not voice.exists():
        stop(f"There is no sound file {voice}")
    shots = s.shots()
    target = s.out / (s.stem + ("_preview" if half else "") + ".mp4")
    target.parent.mkdir(parents=True, exist_ok=True)
    print(f"{s.stem}: {'half size 540 x 960' if half else 'full size 1080 x 1920'}, 30 frames a second")
    with scratch() as tmp:
        silent = os.path.join(tmp, "film.mp4")
        folder = s.out / ("shots_preview" if half else "shots")
        files = [render_shot(s, k + 1, q, half) for k, q in enumerate(shots)]
        for p in folder.glob("[0-9][0-9]_*.mp4"):  # shots that are no longer in the film
            if p not in files:
                p.unlink()
        with open(os.path.join(tmp, "list.txt"), "w") as f:
            for k, p in enumerate(files):
                shutil.copyfile(p, os.path.join(tmp, f"{k:03d}.mp4"))
                f.write(f"file '{k:03d}.mp4'\n")
        r = run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", os.path.join(tmp, "list.txt"), "-c", "copy", "-movflags", "+faststart", silent], capture_output=True, text=True)
        if r.returncode:
            stop("The shots could not be joined:\n" + r.stderr[:1500])
        if voice:
            film, said = duration(silent), duration(voice)
            joined = os.path.join(tmp, "voiced.mp4")
            r = run(["ffmpeg", "-v", "error", "-y", "-i", silent, "-i", voice, "-map", "0:v", "-map", "1:a:0", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-af", "apad", "-t", f"{film:.4f}", "-movflags", "+faststart", joined], capture_output=True, text=True)
            if r.returncode:
                stop("The voice could not be added:\n" + r.stderr[:1500])
            silent = joined
            print(f"Voice {said:.2f} s, film {film:.2f} s." + (f" The last {said - film:.2f} s of the voice are cut off: make a shot longer in the timing file." if said > film + 0.05 else ""))
        shutil.move(silent, target)
    print(f"{duration(target):.2f} s, {target.stat().st_size / 1e6:.1f} MB\n{target}")


def main():
    p = argparse.ArgumentParser(prog="short.py", description="Make a vertical animated Short from a scene written in C++.", epilog="A time is a second of the film (1.5) or a second inside a shot (walk:0.4).")
    sub = p.add_subparsers(dest="cmd", metavar="command")

    def add(name, fn, text):
        q = sub.add_parser(name, help=text, description=text)
        q.set_defaults(fn=fn)
        return q

    add("check", cmd_check, "look whether everything a film needs is on this computer")
    add("templates", cmd_templates, "list the templates")
    q = add("new", cmd_new, "start a film from a template"); q.add_argument("template"); q.add_argument("name"); q.add_argument("--to", help="folder for the film (default: a new folder with the film's name, here)")
    q = add("build", cmd_build, "only compile a scene"); q.add_argument("scene")
    q = add("shots", cmd_shots, "list the shots with their place in the film"); q.add_argument("scene")
    q = add("stills", cmd_stills, "render single pictures"); q.add_argument("scene"); q.add_argument("times", help="0,0.5,walk:1.2"); q.add_argument("--full", action="store_true", help="1080 x 1920 instead of half size"); q.add_argument("--cols", type=int, default=5); q.add_argument("--width", type=int, default=360)
    q = add("sheet", cmd_sheet, "contact sheet of a scene, one shot or a finished mp4"); q.add_argument("scene"); q.add_argument("--shot"); q.add_argument("--every", type=float, help="seconds between two pictures"); q.add_argument("--cols", type=int, default=8); q.add_argument("--width", type=int, default=230)
    q = add("shot", cmd_shot, "render one shot as an mp4"); q.add_argument("scene"); q.add_argument("name"); q.add_argument("--half", action="store_true")
    q = add("preview", lambda a: make_film(a, True), "render the whole film at half size"); q.add_argument("scene"); q.add_argument("--voice", help="sound file to lay under the film")
    q = add("film", lambda a: make_film(a, False), "render the whole film at full size, one file per shot plus the joined film"); q.add_argument("scene"); q.add_argument("--voice", help="sound file to lay under the film")
    a = p.parse_args()
    if WINDOWS:
        find_fresh_installs()
        for out in (sys.stdout, sys.stderr):
            out.reconfigure(encoding="utf-8", errors="replace")
    if not a.cmd:
        p.print_help()
        return
    if a.cmd not in ("check", "templates", "new") and not shutil.which("ffmpeg"):
        stop(f"FFmpeg is missing. Install: {install_hint('ffmpeg')}")
    a.fn(a)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
