"""Run the CG42 menu, ALPHA, and timeout smoke test in emuCasioCalc."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageSequence


ROOT = Path(__file__).resolve().parents[1]
TIME_MENU = "MENU,DOWN,F1"
HMS_PAGE = f"{TIME_MENU},DOWN"
XEQ_PROGRAM = "XOT,F1"
BUILD_PROGRAM = (
    "SHIFT,VARS,XOT,ALPHA,ARROW,LOG,ARROW,EXE,wait 350ms,"
    "ALPHA,DIV,MULT,DIV,EXE,1,EXE,XOT,ALPHA,4,MULT,COS,EXE,"
    "2,EXE,XOT,ALPHA,6,DIV,8,EXE,SHIFT,VARS,EXIT"
)


def check_menu_exit_frames(emulator, addin, work):
    def pixels(frame):
        return frame.convert("L").point(lambda value: 255 if value > 128 else 0).tobytes()

    for parent, child in (("", "SHIFT,DEL"), ("", "SHIFT,DEL,DOWN"),
                          ("MENU,F1,", "SHIFT,DEL"), ("MENU,", "F2")):
        keys = (f"wait 300ms,1,EXE,{parent}shot parent.png,{child},shot child.png,"
                "wait 400ms,EXIT,wait 400ms,shot returned.png")
        subprocess.run([str(emulator), "--headless", "--keys", keys, "--record",
                        "transition.gif", str(addin)], cwd=work, check=True, timeout=30)
        with Image.open(work / "parent.png") as image:
            expected = pixels(image)
        with Image.open(work / "child.png") as image:
            before = pixels(image)
        with Image.open(work / "returned.png") as image:
            assert before != expected and pixels(image) == expected
        with Image.open(work / "transition.gif") as recording:
            frames = [pixels(frame) for frame in ImageSequence.Iterator(recording)]
        # Start at the last settled child frame, after any opening animation.
        last_child = max(i for i, frame in enumerate(frames) if frame == before)
        assert frames[last_child + 1:] and all(frame == expected for frame in frames[last_child + 1:]), (
            f"Unexpected frame on EXIT from {parent}{child}")
    print("PASS native menu EXIT redraws directly to stack, STAT or launcher", flush=True)


def run_smoke_test(emulator, addin, work):
    check_menu_exit_frames(emulator, addin, work)

    def run(keys, *shots, directory=work):
        screenshots = [directory / f"{shot}.png" for shot in shots]
        for screenshot in screenshots:
            screenshot.unlink(missing_ok=True)
        subprocess.run(
            [str(emulator), "--headless", "--clock", "2026-05-06 12:34:00",
             "--keys", f"wait 300ms,{keys},wait 200ms", str(addin)],
            cwd=directory, check=True, timeout=30,
        )
        return [screenshot.read_bytes() for screenshot in screenshots]

    def expect_equal(actual, expected, description):
        if actual != expected:
            raise AssertionError(description)
        print(f"PASS {description}", flush=True)

    # The keyboard used to parse 23 as the next double above 23,
    # causing Free42's integer check in N! to reject it.
    prob = "MENU,F2"
    (factorial_reference,) = run(
        f"2,0,EXE,3,PLUS,{prob},F3,shot factorial-reference.png",
        "factorial-reference",
    )
    (factorial_actual,) = run(
        f"{prob},2,3,F3,shot factorial.png", "factorial",
    )
    expect_equal(factorial_actual, factorial_reference, "N! accepts typed 23 exactly")

    factorial = "MENU,F2,F3"
    (four_factorial,) = run(f"4,{factorial},shot four-factorial.png", "four-factorial")
    for root in ("SHIFT,LPAR", "EXE,3,SHIFT,POWER"):
        (exact,) = run(f"6,4,{root},{factorial},shot exact-cube.png", "exact-cube")
        expect_equal(exact, four_factorial, f"Cube root of 64 supports N! via {root}")
        # The neighboring cubes' inputs must still give non-integral roots.
        for value in ("6,3", "6,5"):
            (actual,) = run(f"{value},{root},{factorial},shot noncube.png", "noncube")
            if actual == four_factorial:
                raise AssertionError(f"{root} rounded a neighboring non-cube to four")

    xtoa = "XOT,ALPHA,PLUS,DIV,9,XOT,EXE"
    (alpha_expected,) = run(
        f"4,6,EXE,{xtoa},{xtoa},ALPHA,EXE,shot periods-reference.png",
        "periods-reference",
    )
    (alpha_actual,) = run(
        "4,6,EXE,ALPHA,DOWN,F5,F6,F5,F6,UP,shot periods.png", "periods",
    )
    expect_equal(alpha_actual, alpha_expected, "ALPHA page two PUNC inserts literal periods")

    clst = "XOT,ALPHA,LN,ARROW,MULT,DIV,EXE"
    a_dot_b = "XOT,DOWN,F5,F6,UP,LOG"
    (ref_42, ref_73) = run(
        "0,EXE,4,2,PLUS,shot value42.png,"
        f"{clst},0,EXE,7,3,PLUS,shot value73.png",
        "value42", "value73",
    )
    if ref_42 == ref_73:
        raise AssertionError("Named operand reference values should be distinct")
    got_42, got_73 = run(
        f"4,2,EXE,SHIFT,ARROW,ALPHA,{a_dot_b},EXE,"
        f"7,3,EXE,SHIFT,ARROW,ALPHA,XOT,LOG,EXE,{clst},"
        f"VARS,ALPHA,{a_dot_b},EXE,shot recall-dot.png,{clst},"
        "VARS,ALPHA,XOT,LOG,EXE,shot recall-plain.png",
        "recall-dot", "recall-plain",
    )
    expect_equal(got_42, ref_42, "PUNC stores and recalls A.B")
    expect_equal(got_73, ref_73, "AB is distinct from A.B")

    letters = "7,XOT,DIV,6"  # MATR using the red legends.
    digits = "SHIFT,ALPHA,1,2,3"
    aip = "XOT,ALPHA,XOT,LPAR,4,EXE"
    (mixed_reference,) = run(
        f"1,2,3,EXE,ALPHA,{letters},ALPHA,{aip},ALPHA,EXE,LOG,shot mixed-reference.png",
        "mixed-reference",
    )
    mixed, reopened = run(
        f"1,2,3,EXE,ALPHA,{letters},{digits},SHIFT,ALPHA,LOG,shot mixed.png,"
        "SHIFT,ALPHA,ALPHA,ALPHA,1,shot alpha-reopened.png",
        "mixed", "alpha-reopened",
    )
    (letters_reference,) = run("1,2,3,EXE,ALPHA,1,shot letters.png", "letters")
    expect_equal(mixed, mixed_reference, "SHIFT+ALPHA enters mixed ALPHA text")
    expect_equal(reopened, letters_reference, "ALPHA reopens in letter mode")

    mixed_name = f"{letters},{digits}"
    (mixed_recall,) = run(
        f"4,2,EXE,SHIFT,ARROW,ALPHA,{mixed_name},EXE,{clst},"
        f"VARS,ALPHA,{mixed_name},EXE,shot mixed-recall.png",
        "mixed-recall",
    )
    expect_equal(mixed_recall, ref_42, "SHIFT+ALPHA stores and recalls MATR123")

    cases = (
        (TIME_MENU, "PLUS"), (TIME_MENU, "MINUS"),
        (HMS_PAGE, "MULT"), (HMS_PAGE, "DIV"),
    )
    for page, operator in cases:
        operands = f"2,EXE,3,{operator}"
        good, cleared = run(
            f"{operands},{page},shot expected.png,EXIT,EXIT,AC,{page},shot zero.png",
            "expected", "zero",
        )
        actual, actual_cleared = run(
            f"{page},{operands},shot arithmetic.png,AC,shot cleared.png",
            "arithmetic", "cleared",
        )
        if good == cleared:
            raise AssertionError(f"Arithmetic reference for {operator} has no visible result")
        expect_equal(actual, good, f"{operator} with TIME open")
        expect_equal(actual_cleared, cleared, "AC/ON clears X and keeps TIME open")

    science_cases = (
        (TIME_MENU, "3", "SQUARE"),
        (HMS_PAGE, "9", "SHIFT,SQUARE"),
        ("MENU", "1,0,0", "LOG"),
        ("MENU,DOWN", "2,EXE,3", "POWER"),
        ("SHIFT,XOT", "3,0", "SIN"),
        ("MENU,DOWN,F2", "0", "SHIFT,COS"),
    )
    for page, entry, operation in science_cases:
        (good,) = run(f"{entry},{operation},{page},shot science-reference.png", "science-reference")
        (actual,) = run(f"{entry},{page},{operation},shot science.png", "science")
        expect_equal(actual, good, f"{operation} works and keeps {page} open")

    complex_menu = "MENU,UP,F1"
    complex_xeq = "XOT,ALPHA,LN,9,7,4,ARROW,COS,PLUS,EXE"
    (combined_reference,) = run(
        f"3,EXE,4,{complex_xeq},{complex_menu},shot combined-reference.png",
        "combined-reference",
    )
    (combined,) = run(
        f"{complex_menu},3,EXE,4,F1,shot combined.png", "combined",
    )
    expect_equal(combined, combined_reference, "CPLX combines Y and X with the native COMPLEX command")

    (magnitude_reference,) = run(
        f"3,EXE,4,{complex_xeq},XOT,ALPHA,XOT,LOG,MULT,EXE,"
        f"{complex_menu},DOWN,shot magnitude-reference.png",
        "magnitude-reference",
    )
    (magnitude,) = run(
        f"{complex_menu},3,EXE,4,F1,DOWN,F1,shot magnitude.png", "magnitude",
    )
    expect_equal(magnitude, magnitude_reference, "CPLX ABS works and keeps page two open")

    launcher_cases = (
        ("MENU", ("STAT", "PROB", "FLAGS", "BASE", "CONV", "MODES")),
        ("MENU,DOWN", ("TIME", "PGM.FCN", "CUSTOM", "SOLVE", "INTEG", "ASSIGN")),
        ("MENU,UP", ("CPLX",)),
    )
    for launcher, menus in launcher_cases:
        for slot, name in enumerate(menus, 1):
            stack, parent, child, returned, final = run(
                f"1,EXE,shot menu-stack.png,{launcher},shot menu-parent.png,"
                f"F{slot},shot menu-child.png,EXIT,wait 80ms,shot menu-returned.png,"
                "EXIT,wait 80ms,shot menu-final.png",
                "menu-stack", "menu-parent", "menu-child", "menu-returned", "menu-final",
            )
            if child == parent:
                raise AssertionError(f"Launcher did not open {name}")
            expect_equal(returned, parent, f"EXIT from {name} returns to its launcher page")
            expect_equal(final, stack, f"EXIT from the launcher after {name} returns to the stack")

    stack, returned = run(
        "1,EXE,shot stack.png,MENU,F2,OPTN,EXIT,shot direct-back.png", "stack", "direct-back",
    )
    expect_equal(returned, stack, "Direct CATALOG replacement drops the PROB launcher parent")
    stat, overlay_back, parent = run(
        "1,EXE,MENU,F1,shot stat.png,OPTN,EXIT,shot overlay-back.png,EXIT,shot parent.png",
        "stat", "overlay-back", "parent",
    )
    expect_equal(overlay_back, stat, "Direct CATALOG overlay preserves STAT underneath")
    (launcher,) = run("1,EXE,MENU,shot launcher.png", "launcher")
    expect_equal(parent, launcher, "STAT retains its launcher parent after CATALOG")

    stat, stat_back = run(
        "1,EXE,MENU,F1,shot stat.png,F6,EXIT,wait 80ms,shot stat-back.png",
        "stat", "stat-back",
    )
    expect_equal(stat_back, stat, "EXIT from CFIT stays inside STAT")

    before, after = run(
        f"9,EXE,{HMS_PAGE},shot before.png,XOT,ALPHA,EXIT,shot cancelled.png",
        "before", "cancelled",
    )
    expect_equal(after, before, "XEQ cancellation returns to the same HMS page")

    stopped, resumed = run(
        f"1,EXE,{HMS_PAGE},shot one.png,EXIT,EXIT,2,EXE,{HMS_PAGE},shot two.png",
        "one", "two",
    )
    run(BUILD_PROGRAM)
    for key in ("EXIT", "ARROW"):
        (actual,) = run(
            f"{HMS_PAGE},{XEQ_PROGRAM},wait 150ms,{key},wait 1300ms,shot stop.png",
            "stop",
        )
        expect_equal(actual, stopped, f"{key} interrupts PSE and returns to HMS")

    (actual,) = run(f"{HMS_PAGE},{XEQ_PROGRAM},wait 1300ms,shot resume.png", "resume")
    expect_equal(actual, resumed, "PSE resumes and returns to HMS")


    session_work = work / "session"
    session_work.mkdir()
    saves = session_work / "storage" / "fls0"
    fresh, discarded = run(
        "shot fresh.png,8,EXE,SHIFT,EXIT,wait 400ms,shot discarded.png",
        "fresh", "discarded", directory=session_work,
    )
    expect_equal(discarded, fresh, "QUIT with no save reopens a fresh session")
    if list(saves.glob("CG42.*")):
        raise AssertionError("QUIT with no save created a session file")

    saved, reopened, modified, suspended = run(
        "7,EXE,shot saved.png,EXIT,wait 400ms,shot reopened.png,"
        "8,EXE,shot modified.png,SHIFT,AC,wait 400ms,shot suspended.png",
        "saved", "reopened", "modified", "suspended", directory=session_work,
    )
    expect_equal(reopened, saved, "EXIT saves and reloads on menu return")
    expect_equal(suspended, modified, "OFF preserves the live unsaved session")
    if modified == saved:
        raise AssertionError("Unsaved stack must differ from the saved stack")
    primary = saves / "CG42.sav"
    backup = saves / "CG42.bak"
    original = primary.read_bytes()
    (after_quit,) = run(
        "8,EXE,SHIFT,EXIT,wait 400ms,shot after-quit.png",
        "after-quit", directory=session_work,
    )
    expect_equal(after_quit, saved, "QUIT discards unsaved changes on menu return")
    if primary.read_bytes() != original or backup.exists():
        raise AssertionError("QUIT modified the session files")

    run("9,EXE,EXIT", directory=session_work)
    if backup.read_bytes() != original:
        raise AssertionError("EXIT should rotate the previous save into the backup")
    primary.write_bytes(b"invalid CG42 session")
    recovered, quit_recovered = run(
        "shot recovered.png,8,EXE,SHIFT,EXIT,wait 400ms,shot quit-recovered.png",
        "recovered", "quit-recovered", directory=session_work,
    )
    if recovered == saved:
        raise AssertionError("Backup recovery should display a notice")
    expect_equal(quit_recovered, recovered, "QUIT reloads the backup when the main save is invalid")
    if primary.read_bytes() != b"invalid CG42 session" or backup.read_bytes() != original:
        raise AssertionError("QUIT recovery modified a session file")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--emulator", type=Path,
        default=ROOT.parent / "emuCasioCalc/build/emucasiocalc",
    )
    parser.add_argument("--addin", type=Path, default=ROOT / "CG42.g3a")
    options = parser.parse_args()
    with TemporaryDirectory(prefix="cg42-smoke-") as work:
        run_smoke_test(options.emulator.resolve(), options.addin.resolve(), Path(work))


if __name__ == "__main__":
    main()
