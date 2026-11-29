"""Exercise the CG42 keypad and audit recorded menu and editor transitions."""

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory, mkdtemp

from PIL import Image, ImageSequence


ROOT = Path(__file__).resolve().parents[1]
KEYS = (
    "F1 F2 F3 F4 F5 F6 SHIFT OPTN VARS MENU ALPHA EXIT UP DOWN LEFT RIGHT "
    "XOT LOG LN SIN COS TAN SQUARE POWER FRAC FD LPAR RPAR COMMA ARROW "
    "0 1 2 3 4 5 6 7 8 9 DEL AC MULT DIV PLUS MINUS DP EXP NEG EXE"
).split()
STACK = "1,EXE,2,EXE,3,EXE,8,EXE"
PROGRAMS = "SHIFT,MENU,F2"
RAW = "RPNTEST.raw"


@dataclass(frozen=True)
class Transition:
    name: str
    setup: str
    key: str
    expect: str = "change"
    parent: str | None = None
    raw: bool = False
    audit: bool = True


def transitions():
    # Sweep every physical key in both layers. Context-specific actions below
    # give modal keys meaningful operands, even when they do nothing at idle.
    for layer, prefix in (("plain", ""), ("shift", ",SHIFT")):
        for key in KEYS:
            yield Transition(f"{layer}-{key}", STACK + prefix, key, "either",
                             audit=key != "EXIT" and (key, layer) != ("AC", "shift"))

    def menu(name, parent, entry, pages=1, forward="DOWN", back="UP"):
        setup = ",".join(filter(None, (parent, entry)))
        prefix, _, key = setup.rpartition(",")
        yield Transition(f"{name}-open", prefix, key)
        for page in range(pages):
            current = setup + ("," + forward) * page
            yield Transition(f"{name}-{page + 1}-exit", current, "EXIT", "parent", parent)
            if pages > 1:
                yield Transition(f"{name}-{page + 1}-next", current, forward)
                yield Transition(f"{name}-{page + 1}-previous", current, back)

    yield from menu("launcher", STACK, "MENU", 3)
    launcher = (
        ("STAT", "MENU", 1, 2), ("PROB", "MENU", 2, 1),
        ("FLAGS", "MENU", 3, 1), ("BASE", "MENU", 4, 5),
        ("CONV", "MENU", 5, 2), ("MODES", "MENU", 6, 4),
        ("TIME", "MENU,DOWN", 1, 2), ("PGM-FCN", "MENU,DOWN", 2, 4),
        ("CUSTOM", "MENU,DOWN", 3, 3), ("SOLVE", "MENU,DOWN", 4, 1),
        ("INTEG", "MENU,DOWN", 5, 1), ("ASSIGN", "MENU,DOWN", 6, 1),
        ("CPLX", "MENU,UP", 1, 2),
    )
    for name, path, slot, pages in launcher:
        yield from menu(name, f"{STACK},{path}", f"F{slot}", pages)

    nested = (
        ("stat-cfit", "MENU,F1", "F6", 1),
        ("stat-model", "MENU,F1,F6", "F6", 1),
        ("stat-sums", "MENU,F1,DOWN", "F4", 3),
        ("base-logic", "MENU,F4", "F6", 1),
        ("base-float", "MENU,F4,UP", "F4", 3),
        ("base-modes", "MENU,F4,UP", "F5", 1),
        ("base-disp", "MENU,F4,UP", "F6", 1),
        ("modes-menus", "MENU,F6,UP", "F6", 1),
        ("catalog-over-stat", "MENU,F1", "OPTN", 3),
        ("clear-over-stat", "MENU,F1", "SHIFT,DEL", 2),
        ("setup-clock", "SHIFT,MENU", "F1", 1),
        ("setup-programs", "SHIFT,MENU", "F2", 1),
        ("program-import-empty", PROGRAMS, "F1", 1),
        ("program-export-picker", PROGRAMS, "F2", 1),
    )
    for name, path, entry, pages in nested:
        yield from menu(name, f"{STACK},{path}", entry, pages)

    shortcuts = (
        ("catalog", "OPTN", 3), ("catalog-shift", "SHIFT,4", 3),
        ("format", "SHIFT,5", 1), ("clear", "SHIFT,DEL", 2),
        ("angle", "SHIFT,XOT", 1), ("matrix", "SHIFT,2", 3),
        ("alpha", "ALPHA", 2), ("xeq", "XOT", 1), ("recall", "VARS", 1),
        ("store", "SHIFT,ARROW", 1), ("setup", "SHIFT,MENU", 1),
        ("fraction", "FRAC", 1), ("mixed-fraction", "SHIFT,FRAC", 1),
    )
    for name, entry, pages in shortcuts:
        yield from menu(name, STACK, entry, pages)

    for page, groups in (("ALPHA", (2, 1, 1, 2, 2, 1)),
                         ("ALPHA,DOWN", (1, 1, 1, 1, 2, 2))):
        for slot, pages in enumerate(groups, 1):
            yield from menu(f"{page.lower()}-group-{slot}", f"{STACK},{page}", f"F{slot}", pages)

    for name, path, keys in (
        ("catalog-section", "OPTN", "F1 F2 F3 F4 F5"),
        ("catalog-extensions", "OPTN,DOWN", "F1 F2 F3 F4 F5 F6"),
        ("catalog-more", "OPTN,UP", "F1 F2"),
        ("format-prompt", "SHIFT,5", "F1 F2 F3"),
        ("flag-prompt", "MENU,F3", "F1 F2 F3 F4 F5 F6"),
        ("clock-cursor", "SHIFT,MENU,F1", "RIGHT 1"),
        ("clock-cursor-back", "SHIFT,MENU,F1,RIGHT", "LEFT"),
        ("number-entry", "1,2,DP,3", "DEL NEG"),
        ("exponent-entry", "2,EXP", "3 NEG"),
        ("fraction-field", "FRAC,3,RIGHT,4", "LEFT DEL NEG EXE"),
        ("matrix-cell", "2,EXE,2,SHIFT,2,F1,F6", "RIGHT DOWN"),
        ("matrix-page", "2,EXE,2,SHIFT,2,F1,F6,SHIFT", "DOWN UP"),
        ("list-catalog-page", "SHIFT,1", "DOWN UP"),
        ("list-editor", "1,EXE,2,EXE,2,SHIFT,1,DOWN,F1,XOT,ALPHA,COS,SIN,LPAR,DIV,EXE", "DOWN"),
        ("pgm-gto-prompt", "SHIFT,VARS,MENU,DOWN,F2,SHIFT", "F6"),
        ("angle-choice", "SHIFT,XOT", "F2 F3"),
        ("time-arithmetic", "MENU,DOWN,F1,2,EXE,3", "PLUS EXE"),
        ("cplx-arithmetic", "MENU,UP,F1,3,EXE,4", "F1"),
        ("program-browse", "SHIFT,VARS,2,EXE,3,PLUS", "UP DOWN"),
        ("program-page", "SHIFT,VARS,MENU,DOWN,F2", "DOWN"),
        ("program-browse-in-menu", "SHIFT,VARS,2,EXE,3,PLUS,MENU,DOWN,F2,SHIFT", "UP DOWN"),
        ("alpha-print", "ALPHA", "XOT LOG LN SIN COS TAN FRAC FD LPAR RPAR COMMA ARROW DP EXP 0 1 2 3 4 5 6 7 8 9 MULT DIV PLUS MINUS"),
        ("alpha-digit", "ALPHA,SHIFT,ALPHA", "0 1 2 3 4 5 6 7 8 9"),
    ):
        for key in keys.split():
            yield Transition(f"{name}-{key}", path, key)

    # emuCasioCalc's PowerOff syscall returns immediately. A second AC
    # would clear X because the emulator is already back in CG42.
    yield Transition("emulated-off-return", STACK + ",SHIFT", "AC",
                     "parent", STACK, audit=False)
    yield Transition("quit-restores-snapshot", STACK + ",EXIT,wait 400ms,9,SHIFT", "EXIT",
                     "parent", STACK, audit=False)
    yield Transition("alpha-digit-toggle", "ALPHA,SHIFT", "ALPHA")
    yield Transition("program-left-reserved", "SHIFT,VARS", "LEFT", "same")
    yield Transition("program-right-reserved", "SHIFT,VARS", "RIGHT", "same")
    yield Transition("program-import-picker", PROGRAMS, "F1", raw=True)
    yield Transition("program-import-confirm", f"{PROGRAMS},F1", "EXE", raw=True)
    yield Transition("program-export-name", f"{PROGRAMS},F1,EXE,EXE,EXE,EXIT,EXIT,{PROGRAMS},F2",
                     "EXE", raw=True)


def pixels(image):
    return image.convert("RGB").tobytes()


def check(case, emulator, addin, output, keep_all):
    with TemporaryDirectory(prefix="cg42-keyboard-") as directory:
        work = Path(directory)
        if case.raw:
            folder = work / "storage" / "fls0" / "CG42PROG"
            folder.mkdir(parents=True)
            shutil.copyfile(ROOT / "samples" / RAW, folder / RAW)

        steps = ["scale 2", "wait 300ms"]
        remainder = case.setup
        if case.parent is not None:
            remainder = case.setup[len(case.parent):].lstrip(",")
            steps.extend([case.parent, "wait 300ms", "shot parent.png"])
        steps.extend([remainder, "wait 500ms", "shot before.png", case.key,
                      "wait 500ms", "shot after.png"])
        script = ",".join(filter(None, steps))
        (work / "keys.txt").write_text(script + "\n")
        with (work / "emulator.log").open("w") as log:
            try:
                subprocess.run(
                    [str(emulator), "--headless", "--model", "cg50",
                     "--clock", "2026-05-06 12:34:00", "--keys", script,
                     "--record", "transition.gif", str(addin)],
                    cwd=work, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=20,
                )
                problems = inspect(case, work)
            except subprocess.TimeoutExpired:
                problems = ["emulator timed out"]
            except subprocess.CalledProcessError as exc:
                problems = [f"emulator exited with status {exc.returncode}"]
            except OSError as exc:
                problems = [str(exc)]

        if problems or keep_all:
            destination = output / re.sub(r"[^a-zA-Z0-9_-]", "-", case.name)
            destination.mkdir()
            for path in work.iterdir():
                if path.is_file():
                    shutil.copyfile(path, destination / path.name)
        return problems


def without_shift_annunciator(frame):
    # The 2x recording is RGB and the SHIFT label occupies the upper left.
    stride = 792 * 3
    width = 90 * 3
    height = 32
    return b"".join(frame[row + width:row + stride]
                    for row in range(0, stride * height, stride)) + frame[stride * height:]


def inspect(case, work):
    def screenshot(name):
        with Image.open(work / name) as image:
            return pixels(image)

    before, after = screenshot("before.png"), screenshot("after.png")
    problems = []
    if case.expect == "change" and before == after:
        problems.append("expected a visible change")
    if case.expect == "same" and before != after:
        problems.append("expected the screen to stay unchanged")
    if case.expect == "parent" and after != screenshot("parent.png"):
        problems.append("final screen differs from the captured parent")

    if case.audit:
        with Image.open(work / "transition.gif") as recording:
            frames = [(pixels(frame), frame.info.get("duration", 0))
                      for frame in ImageSequence.Iterator(recording)]
        # Look into the hold before the last key. The end of the recording
        # includes the key's 100 ms press and gap, our 500 ms wait, and
        # emuCasioCalc's 500 ms headless tail.
        boundary = sum(ms for _, ms in frames) - 1350
        elapsed = 0
        start = None
        for index, (frame, ms) in enumerate(frames):
            elapsed += ms
            if elapsed > boundary:
                if frame == before:
                    start = index
                break
        if start is None or frames[-1][0] != after:
            problems.append("could not align the recording with the screenshots")
        else:
            # The SHIFT annunciator may clear on key-down while Free42
            # completes the selected command on key-up.
            shifted = case.setup.endswith("SHIFT")
            body = without_shift_annunciator(before) if shifted else None
            changed = False
            for index, (frame, ms) in enumerate(frames[start + 1:], start + 1):
                if frame == after:
                    changed = True
                elif changed or (frame != before and
                                 (body is None or without_shift_annunciator(frame) != body)):
                    problems.append(f"unexpected frame {index} ({ms} ms in the recording)")
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emulator", type=Path, default=ROOT.parent / "emuCasioCalc/build/emucasiocalc")
    parser.add_argument("--addin", type=Path, default=ROOT / "CG42.g3a")
    parser.add_argument("--output", type=Path, help="parent directory for the run's artifacts")
    parser.add_argument("--keep-all", action="store_true", help="retain passing recordings too")
    parser.add_argument("--filter", default="", help="case-insensitive substring of a case name")
    parser.add_argument("--jobs", default=4, type=int)
    args = parser.parse_args()
    emulator, addin = args.emulator.resolve(), args.addin.resolve()
    for path in (emulator, addin):
        if not path.is_file():
            parser.error(f"file not found: {path}")
    cases = [case for case in transitions() if args.filter.lower() in case.name.lower()]
    if not cases or args.jobs < 1:
        parser.error("select at least one case and use a positive --jobs value")
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
    output = Path(mkdtemp(prefix="cg42-keyboard-results-", dir=args.output)).resolve()
    print(f"Running {len(cases)} cases. Recordings and logs: {output}", flush=True)

    def run(case):
        return check(case, emulator, addin, output, args.keep_all)

    failed = 0
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for case, problems in zip(cases, pool.map(run, cases)):
            if problems:
                failed += 1
                print(f"FAIL {case.name}: {', '.join(problems)}", flush=True)
    print(f"{len(cases) - failed} passed, {failed} failed", flush=True)
    return int(failed != 0)


if __name__ == "__main__":
    raise SystemExit(main())
