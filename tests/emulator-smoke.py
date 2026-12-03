"""Run the CG42 menu, ALPHA, and timeout smoke test in emuCasioCalc."""

import argparse
from io import BytesIO
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageSequence


ROOT = Path(__file__).resolve().parents[1]
TIME_MENU = "MENU,DOWN,F1"
HMS_PAGE = f"{TIME_MENU},DOWN"
UNITS = "MENU,UP,F2"
LENGTH = f"{UNITS},F1"
SPEED = f"{UNITS},F6"
VOLUME = f"{UNITS},F3"
MASS = f"{UNITS},F4"
TEMP = f"{UNITS},UP,F1"
EXIT_UNITS = "EXIT,EXIT,EXIT"
XEQ_PROGRAM = "XOT,F1"
BUILD_PROGRAM = (
    "SHIFT,VARS,XOT,ALPHA,ARROW,LOG,ARROW,EXE,wait 350ms,"
    "ALPHA,DIV,MULT,DIV,EXE,1,EXE,XOT,ALPHA,4,MULT,COS,EXE,"
    "2,EXE,XOT,ALPHA,6,DIV,8,EXE,SHIFT,VARS,SHIFT,EXIT"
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


def rows(screenshot, top, bottom):
    with Image.open(BytesIO(screenshot)) as display:
        scale = display.width // 396
        return display.crop((0, top * scale, display.width, bottom * scale)).tobytes()


def check_units(run, expect_equal):
    (categories, metres, yards, paged, miles, reset, converted, recalled) = run(
        f"5,{UNITS},shot categories.png,F1,F1,shot metres.png,DOWN,F5,shot yards.png,"
        "UP,shot paged.png,DOWN,F6,shot miles.png,7,shot reset.png,UP,F1,DOWN,F5,"
        f"{EXIT_UNITS},shot converted.png,SHIFT,EXE,shot recalled.png",
        "categories", "metres", "yards", "paged", "miles", "reset", "converted", "recalled",
    )
    (expected, lastx) = run(
        "7,EXE,DP,9,1,4,4,DIV,shot expected.png,AC,7,EXE,shot lastx.png",
        "expected", "lastx",
    )
    x_row = (106, 130)
    expect_equal(rows(yards, *x_row), rows(paged, *x_row), "UNITS keeps X and its suffix while paging")
    assert rows(metres, *x_row) != rows(yards, *x_row) != rows(miles, *x_row)
    assert rows(miles, 203, 224) == rows(reset, 203, 224), "new input must leave the page open"
    expect_equal(rows(converted, *x_row), rows(expected, *x_row), "new input starts a fresh conversion")
    expect_equal(rows(recalled, *x_row), rows(lastx, *x_row), "UNITS stores numeric LASTX")
    (after_source,) = run(f"5,{LENGTH},F1,7,F1,DOWN,F5,{EXIT_UNITS},shot after-source.png", "after-source")
    expect_equal(rows(after_source, *x_row), rows(expected, *x_row), "new digit starts fresh after source selection")
    (reopened,) = run(f"5,{LENGTH},F1,DOWN,F5,{EXIT_UNITS},{UNITS},shot reopened.png", "reopened")
    expect_equal(rows(reopened, 203, 224), rows(categories, 203, 224), "UNITS reopens at categories")

    # 1000 km to m and 1000 squared give exactly the same result. The
    # lower stack entries make an extra lift or drop observable.
    prefix = "7,EXE,8,EXE,9,EXE,1,0,0,0"
    tail = "shot stack.png,4,shot lift.png,SHIFT,EXE,shot lastx.png"
    expected = run(f"{prefix},SQUARE,{tail}", "stack", "lift", "lastx")
    actual = run(f"{prefix},{LENGTH},DOWN,F1,UP,F1,{EXIT_UNITS},{tail}", "stack", "lift", "lastx")
    expect_equal(actual, expected, "live UNITS conversion matches native unary stack and lift")

    for key, description in (("PLUS", "arithmetic"), ("LPAR", "stack swap"), ("VARS", "RCL")):
        # 1000 km converts to 1,000,000 m, which also equals 1000 squared.
        (expected,) = run(f"{prefix},SQUARE,{key},shot expected.png", "expected")
        (actual,) = run(f"{prefix},{LENGTH},DOWN,F1,UP,F1,{key},shot actual.png", "actual")
        expect_equal(actual, expected, f"{description} leaves UNITS and executes on the same press")

    (expected,) = run("4,5,0,0,EXE,1,7,6,0,DIV,shot expected.png", "expected")
    (actual,) = run(f"4,5,0,0,{LENGTH},DOWN,F5,F6,{EXIT_UNITS},shot actual.png", "actual")
    expect_equal(actual, expected, "4,500 international yards convert to miles")

    (expected,) = run("SHIFT,0,SHIFT,LPAR,shot expected.png", "expected")
    (actual,) = run(f"SHIFT,0,{LENGTH},F3,{EXIT_UNITS},shot actual.png", "actual")
    expect_equal(actual, expected, "UNITS rejects complex X with Free42's type error")

    prefix = "1,EXP,3,0,8"
    (expected,) = run(f"{prefix},SQUARE,shot expected.png", "expected")
    (actual,) = run(f"{prefix},{LENGTH},DOWN,F1,UP,F2,{EXIT_UNITS},shot actual.png", "actual")
    expect_equal(actual, expected, "UNITS overflow leaves X intact and reports Free42's range error")


def check_units_session(run, expect_equal, work):
    session = work / "units-session"
    session.mkdir()
    (expected, input_x) = run(
        "5,EXE,DP,9,1,4,4,DIV,shot yards-reference.png,AC,5,EXE,shot input-x.png",
        "yards-reference", "input-x",
    )
    (before, categories, untagged, resumed) = run(
        f"5,{LENGTH},F1,DOWN,F5,{EXIT_UNITS},shot before.png,{UNITS},shot categories.png,"
        f"F1,shot untagged.png,{EXIT_UNITS},SHIFT,EXIT,wait 400ms,shot resumed.png",
        "before", "categories", "untagged", "resumed", directory=session,
    )
    expect_equal(before, expected, "UNITS leaves the numeric yard result on the stack")
    expect_equal(resumed, before, "SHIFT+EXIT reloads the converted numeric X without a suffix")

    (reopened, new_categories, new_length, relabelled, recalled) = run(
        f"shot reopened.png,{UNITS},shot new-categories.png,F1,shot new-length.png,"
        f"F1,{EXIT_UNITS},shot relabelled.png,SHIFT,EXE,shot recalled.png",
        "reopened", "new-categories", "new-length", "relabelled", "recalled", directory=session,
    )
    expect_equal(reopened, before, "a fresh emulator process restores the converted stack")
    expect_equal(new_categories, categories, "UNITS starts at categories after session reload")
    expect_equal(new_length, untagged, "UNITS shows no source unit after session reload")
    expect_equal(relabelled, before, "the first unit key after reload only selects a source")
    expect_equal(rows(recalled, 106, 130), rows(input_x, 106, 130), "session reload preserves conversion LASTX")

    saves = session / "storage" / "fls0"
    primary = saves / "CG42.sav"
    original = primary.read_bytes()
    (changed, after_exit) = run(
        f"2,{LENGTH},F1,DOWN,F5,{EXIT_UNITS},shot changed.png,EXIT,EXIT,shot after-exit.png",
        "changed", "after-exit", directory=session,
    )
    assert changed != before, "The unsaved conversion should change X"
    expect_equal(after_exit, changed, "Idle EXIT leaves the unsaved conversion on the stack")
    assert primary.read_bytes() == original
    assert not (saves / "CG42.bak").exists()


def check_unit_categories(run, expect_equal):
    (speed, speed_paged, length, relabelled, lastx) = run(
        f"3,6,{SPEED},F3,F1,shot speed.png,DOWN,shot speed-paged.png,"
        f"EXIT,F1,shot length.png,F3,{EXIT_UNITS},shot relabelled.png,SHIFT,EXE,shot lastx.png",
        "speed", "speed-paged", "length", "relabelled", "lastx",
    )
    (expected, expected_length) = run(
        f"3,6,EXE,3,DP,6,DIV,shot expected.png,{LENGTH},shot expected-length.png",
        "expected", "expected-length",
    )
    (input_x,) = run("3,6,EXE,shot input-x.png", "input-x")
    expect_equal(rows(speed_paged, 106, 130), rows(speed, 106, 130),
                 "paging Speed keeps its selected unit")
    expect_equal(length, expected_length, "switching Speed to Length preserves X and clears its unit")
    expect_equal(relabelled, expected, "the first key in the new category only selects a source")
    expect_equal(rows(lastx, 106, 130), rows(input_x, 106, 130), "36 km/h to 10 m/s saves 36 in LASTX")

    fix9 = "SHIFT,5,F1,0,9,EXIT"
    # FIX 9 compares these bounded values to within display rounding rather
    # than requiring chained binary conversions to recover the same bits.
    cases = (
        ("1 US liquid gallon to litres", "1", VOLUME, "DOWN,F5,UP,F6", "3.785411784"),
        ("1 Imperial gallon to litres", "1", VOLUME, "DOWN,F6,UP,F6", "4.54609"),
        ("1 cubic metre to litres", "1", VOLUME, "F1,F6", "1000"),
        ("1 pound to grams", "1", MASS, "DOWN,F2,UP,F4", "453.59237"),
        ("1 ounce to grams", "1", MASS, "DOWN,F1,UP,F4", "28.349523125"),
        ("length round trip", "7", LENGTH, "F1,DOWN,F5,UP,F1", "7"),
        ("speed round trip", "7", SPEED, "F4,F2,F4", "7"),
        ("volume round trip", "7", VOLUME, "F6,DOWN,F6,UP,F6", "7"),
        ("mass round trip", "7", MASS, "F1,DOWN,F2,UP,F1", "7"),
    )
    for description, value, menu, units, result in cases:
        reference_keys = ",".join("DP" if char == "." else char for char in result)
        (reference,) = run(f"{fix9},{reference_keys},EXE,shot reference.png", "reference")
        (actual,) = run(f"{fix9},{value},{menu},{units},{EXIT_UNITS},shot actual.png", "actual")
        expect_equal(rows(actual, 106, 130), rows(reference, 106, 130), f"UNITS {description}")

    (source, identity, recalled) = run(
        f"3,SQUARE,7,{LENGTH},F3,shot source.png,F3,shot identity.png,"
        f"{EXIT_UNITS},SHIFT,EXE,shot recalled.png", "source", "identity", "recalled",
    )
    (seven,) = run("7,EXE,shot seven.png", "seven")
    expect_equal(identity, source, "UNITS identity conversion keeps X and its suffix")
    expect_equal(rows(recalled, 106, 130), rows(seven, 106, 130), "UNITS identity conversion updates LASTX")


def check_volume_paging(run, expect_equal):
    (litre, down, up, gallon, back, roundtrip, before_blank, blank) = run(
        f"1,{VOLUME},F6,shot litre.png,DOWN,shot down.png,"
        "UP,shot up.png,DOWN,F5,shot gallon.png,UP,shot back.png,F6,shot roundtrip.png,"
        f"{EXIT_UNITS},{TEMP},F1,shot before-blank.png,F6,shot blank.png",
        "litre", "down", "up", "gallon", "back", "roundtrip", "before-blank", "blank",
    )
    if rows(litre, 203, 224) == rows(down, 203, 224):
        raise AssertionError("Volume DOWN must open the gallon page")
    expect_equal(blank, before_blank, "a blank TEMP softkey leaves the source intact")
    expect_equal(rows(down, 106, 130), rows(litre, 106, 130), "Volume DOWN preserves litres in X")
    expect_equal(up, litre, "Volume UP returns to the metric page with the source intact")
    expect_equal(rows(back, 106, 130), rows(gallon, 106, 130), "Volume UP preserves US gallons in X")
    expect_equal(roundtrip, litre, "Volume converts from litres to US gallons and back across pages")


def check_full_catalogue(run, expect_equal):
    (one, two, three, wrapped, returned) = run(
        f"{UNITS},shot one.png,DOWN,shot two.png,DOWN,shot three.png,"
        "DOWN,shot wrapped.png,UP,F6,DOWN,EXIT,shot returned.png",
        "one", "two", "three", "wrapped", "returned",
    )
    assert len({rows(page, 203, 224) for page in (one, two, three)}) == 3
    expect_equal(wrapped, one, "three UNITS category pages wrap to page one")
    expect_equal(returned, three, "EXIT from FUEL returns to category page three")

    # Independent reference conversions for the new categories. After checking
    # the result, select the original unit again to exercise the reverse path.
    cases = (
        ("AREA acre to square metres", "", "2", "F2", "DOWN,F4", "UP,F1", "8093.7128448"),
        ("TIME week to seconds", "", "1", "F5", "DOWN,F2", "UP,F1", "604800"),
        ("ACCEL standard gravity to m/s²", "", "1", "DOWN,F1", "F4", "F1", "9.80665"),
        ("FORCE pound-force to newtons", "", "1", "DOWN,F2", "DOWN,F1", "UP,F1", "4.448221615"),
        ("PRESS Torr to pascals", "", "760", "DOWN,F3", "DOWN,F3", "UP,F1", "101325"),
        ("ENRGY BTU to joules", "", "1", "DOWN,F4", "UP,F3", "DOWN,F1", "1055.05585262"),
        ("POWER metric horsepower to watts", "", "1", "DOWN,F5", "DOWN,F1", "UP,F1", "735.49875"),
        ("TORQ pound-force foot to N·m", "", "1", "DOWN,F6", "F5", "F1", "1.355817948"),
        ("ANGLE degrees to radians in GRAD mode", "SHIFT,XOT,F3,EXIT,", "180",
         "UP,F2", "F2", "F1", "3.141592654"),
        ("FREQ rpm to hertz", "", "60", "UP,F3", "DOWN,F2", "UP,F1", "1"),
        ("DENS g/cm³ to kg/m³", "", "1", "UP,F4", "F2", "F1", "1000"),
        ("DATA KiB to bits", "", "1", "UP,F5,F2", "DOWN,F5", "UP,F1", "8192"),
        ("DATA kB to bits", "", "1", "UP,F5,F2", "F6", "F1", "8000"),
    )
    fix9 = "SHIFT,5,F1,0,9,EXIT"
    for name, mode, value, category, source, target, result in cases:
        value_keys = ",".join(value)
        result_keys = ",".join("DP" if char == "." else char for char in result)
        (before, reference) = run(
            f"{mode}{fix9},{value_keys},EXE,shot before.png,AC,{result_keys},EXE,shot reference.png",
            "before", "reference",
        )
        # The target is on the first list page in every case.
        (reverse,) = run(
            f"{mode}{fix9},{value_keys},{UNITS},{category},{source},{target},"
            f"{source},{EXIT_UNITS},shot reverse.png", "reverse",
        )
        # The converted X row has a suffix until leaving UNITS.
        (clean_forward,) = run(
            f"{mode}{fix9},{value_keys},{UNITS},{category},{source},{target},{EXIT_UNITS},"
            "shot clean-forward.png", "clean-forward",
        )
        expect_equal(rows(clean_forward, 106, 130), rows(reference, 106, 130), name)
        expect_equal(rows(reverse, 106, 130), rows(before, 106, 130), f"{name} round trip")
        if mode:
            expect_equal(rows(clean_forward, 0, 20), rows(before, 0, 20),
                         "ANGLE conversion preserves GRAD mode")


def numeric_keys(value):
    return ",".join(["DP" if char == "." else char for char in value.lstrip("-")]
                    + (["NEG"] if value.startswith("-") else []))


def check_fuel_and_data(run, expect_equal):
    fuel = f"{UNITS},UP,F6"
    data = f"{UNITS},UP,F5"
    fix7 = "SHIFT,5,F1,0,7,EXIT"

    # Values equivalent to 20 km/L, rounded for the reference display.
    equivalents = ("20", "5", "47.042916667", "56.496187266")
    for source, value in enumerate(equivalents, 1):
        for target, result in enumerate(equivalents, 1):
            if source == target:
                continue
            (actual, expected) = run(
                f"{fix7},{numeric_keys(value)},{fuel},F{source},F{target},{EXIT_UNITS},"
                f"shot actual.png,AC,{numeric_keys(result)},EXE,shot expected.png",
                "actual", "expected",
            )
            expect_equal(rows(actual, 106, 130), rows(expected, 106, 130),
                         f"FUEL F{source} to F{target}")

    for value in ("0", "1,NEG"):
        untagged, rejected = run(
            f"{value},EXE,{fuel},shot untagged.png,F1,shot rejected.png",
            "untagged", "rejected",
        )
        expect_equal(rows(rejected, 106, 130), rows(untagged, 106, 130),
                     "Invalid fuel source preserves X")
        assert rejected != untagged, "Invalid fuel source must show an error"

    (actual,) = run(f"SHIFT,0,{fuel},F1,{EXIT_UNITS},shot actual.png", "actual")
    (expected,) = run("SHIFT,0,SHIFT,LPAR,shot expected.png", "expected")
    expect_equal(actual, expected, "FUEL rejects complex X with Free42's type error")

    prefix = "1,EXP,3,0,8"
    (expected,) = run(f"{prefix},SQUARE,shot expected.png", "expected")
    (actual,) = run(f"{prefix},{fuel},F1,F4,{EXIT_UNITS},shot actual.png", "actual")
    expect_equal(actual, expected, "FUEL overflow keeps X and reports Free42's range error")

    groups, blank, trans, back_trans, stor, paged, back_stor, category = run(
        f"1,EXE,{data},shot groups.png,F6,shot blank.png,F1,F4,shot trans.png,EXIT,"
        "shot back-trans.png,F2,F6,shot stor.png,DOWN,shot paged.png,"
        "EXIT,shot back-stor.png,EXIT,shot category.png",
        "groups", "blank", "trans", "back-trans", "stor", "paged", "back-stor", "category",
    )
    expect_equal(blank, groups, "DATA ignores blank group keys")
    expect_equal(back_trans, groups, "EXIT clears TRANS source and returns to DATA")
    expect_equal(back_stor, groups, "EXIT clears STOR source and returns to DATA")
    assert rows(stor, 203, 224) != rows(paged, 203, 224)
    expect_equal(rows(stor, 106, 130), rows(paged, 106, 130), "STOR paging retains source")
    assert rows(trans, 203, 224) != rows(stor, 203, 224)
    (expected_category,) = run(f"1,EXE,{UNITS},UP,shot expected.png", "expected")
    expect_equal(category, expected_category, "EXIT from DATA returns to UNITS page three")

    for group, keys, result in (
        ("F1", "F4,F2", "1000000"),
        ("F2", "DOWN,F1,UP,F2", "8000"),
        ("F2", "DOWN,F6,F1", "1.048576"),
    ):
        actual, expected = run(
            f"{fix7},1,{data},{group},{keys},EXIT,{EXIT_UNITS},shot actual.png,"
            f"AC,{numeric_keys(result)},EXE,shot expected.png",
            "actual", "expected",
        )
        expect_equal(rows(actual, 106, 130), rows(expected, 106, 130), "DATA conversion")


def check_temperature(run, expect_equal):
    fix9 = "SHIFT,5,F1,0,9,EXIT"
    scales = (
        ("Celsius", "F2", "-273.15", "-273.150000001"),
        ("Fahrenheit", "F3", "-459.67", "-459.670000001"),
        ("Kelvin", "F1", "0", "-0.000000001"),
        ("Rankine", "F4", "0", "-0.000000001"),
    )
    for name, source, zero, below in scales:
        (reopened, rejected, retry) = run(
            f"{fix9},{numeric_keys(below)},EXE,{TEMP},shot reopened.png,"
            f"{source},shot rejected.png,{source},shot retry.png",
            "reopened", "rejected", "retry",
        )
        assert rows(rejected, 82, 106) != rows(reopened, 82, 106), f"{name} must show an error"
        expect_equal(rows(rejected, 106, 130), rows(reopened, 106, 130),
                     f"{name} rejects below absolute zero without labeling X")
        expect_equal(retry, rejected, f"{name} rejects a repeated invalid source selection")

        for target in ("F1", "F2"):
            result = "0" if target == "F1" else "-273.15"
            (reference,) = run(f"{fix9},{numeric_keys(result)},EXE,shot reference.png", "reference")
            (actual,) = run(
                f"{fix9},{numeric_keys(zero)},{TEMP},{source},{target},{EXIT_UNITS},shot actual.png",
                "actual",
            )
            expect_equal(rows(actual, 106, 130), rows(reference, 106, 130),
                         f"{name} absolute zero converts correctly via {target}")

    for value, keys, result in (("100", "F2,F3", "212"), ("32", "F3,F1", "273.15"),
                                ("300", "F1,F4", "540"), ("540", "F4,F1", "300")):
        (reference,) = run(f"{fix9},{numeric_keys(result)},EXE,shot reference.png", "reference")
        (actual,) = run(
            f"{fix9},{numeric_keys(value)},{TEMP},{keys},{EXIT_UNITS},shot actual.png", "actual",
        )
        expect_equal(rows(actual, 106, 130), rows(reference, 106, 130),
                     f"TEMP {value} converts to {result} via {keys}")


def check_exit_menus(run, expect_equal, work):
    for name, keys in (
        ("STAT sums", "MENU,F1,DOWN,F4"),
        ("PROB", "MENU,F2"),
        ("CONV", "MENU,F5"),
        ("TIME", HMS_PAGE),
        ("UNITS", LENGTH),
    ):
        directory = work / f"save-{name}"
        directory.mkdir()
        stack, menu, returned = run(
            f"2,EXE,3,EXE,4,EXE,shot stack.png,{keys},shot menu.png,"
            "SHIFT,EXIT,wait 400ms,shot returned.png",
            "stack", "menu", "returned", directory=directory,
        )
        assert menu != stack, f"{name} must be open before SHIFT+EXIT"
        expect_equal(returned, stack, f"SHIFT+EXIT from {name} redraws the full stack")
        (reopened,) = run("shot reopened.png", "reopened", directory=directory)
        expect_equal(reopened, stack, f"Fresh launch after saving from {name} restores the full stack")


def check_exit_entries(run, expect_equal, work):
    for name, setup, pending, reference in (
        ("numeric", "7,EXE", "4,5", "4,DEL"),
        ("fraction", "7,EXE", "FRAC,1", "FRAC,1,EXIT"),
        ("Alpha", "7,EXE,ALPHA,1,EXE", "ALPHA,2", "ALPHA,EXIT"),
    ):
        directory = work / f"exit-{name}"
        directory.mkdir()
        (expected,) = run(f"{setup},{reference},shot expected.png", "expected")
        run(f"{setup},{pending},SHIFT,EXIT,wait 400ms", directory=directory)
        (actual,) = run("shot actual.png", "actual", directory=directory)
        expect_equal(actual, expected, f"SHIFT+EXIT cancels unfinished {name} entry")
        if name == "Alpha":
            (expected_alpha,) = run(f"{setup},ALPHA,shot expected-alpha.png", "expected-alpha")
            (actual_alpha,) = run("ALPHA,shot actual-alpha.png", "actual-alpha", directory=directory)
            expect_equal(actual_alpha, expected_alpha, "SHIFT+EXIT restores the pre-entry Alpha register")

    blocked = work / "exit-blocked"
    blocked.mkdir()
    run("SHIFT,VARS,SHIFT,EXIT", directory=blocked)
    assert not list((blocked / "storage" / "fls0").glob("CG42.*"))
    print("PASS SHIFT+EXIT in program mode does not save", flush=True)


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

    check_units(run, expect_equal)
    check_units_session(run, expect_equal, work)
    check_unit_categories(run, expect_equal)
    check_volume_paging(run, expect_equal)
    check_temperature(run, expect_equal)
    check_full_catalogue(run, expect_equal)
    check_fuel_and_data(run, expect_equal)
    check_exit_menus(run, expect_equal, work)
    check_exit_entries(run, expect_equal, work)

    entry = "1,2,DP,5,DEL,7,NEG,EXP,2"
    for page in ("MENU", "MENU,DOWN", "MENU,UP"):
        (live_reference,) = run(f"2,EXE,{entry},{page},shot live-reference.png", "live-reference")
        (accepted_reference,) = run(
            f"2,EXE,{entry},EXE,{page},shot accepted-reference.png", "accepted-reference",
        )
        (live, accepted) = run(
            f"2,EXE,{page},{entry},shot live.png,EXE,shot accepted.png", "live", "accepted",
        )
        expect_equal(live, live_reference, f"number entry works with {page} open")
        expect_equal(accepted, accepted_reference, f"EXE accepts the entry with {page} open")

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
    (launcher_factorial,) = run(
        "MENU,2,3,F2,F3,shot launcher-factorial.png", "launcher-factorial",
    )
    expect_equal(launcher_factorial, factorial_reference, "PROB uses the value entered on the launcher")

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
    live, after_exit = run(
        "8,EXE,shot live.png,EXIT,EXIT,shot after-exit.png",
        "live", "after-exit", directory=session_work,
    )
    expect_equal(after_exit, live, "Repeated idle EXIT is silent")
    assert not list(saves.glob("CG42.*"))

    saved, reopened, modified, off_notice = run(
        f"7,EXE,shot saved.png,{LENGTH},SHIFT,EXIT,wait 400ms,shot reopened.png,"
        "8,EXE,shot modified.png,SHIFT,AC,wait 400ms,shot off-notice.png",
        "saved", "reopened", "modified", "off-notice", directory=session_work,
    )
    expect_equal(reopened, saved, "SHIFT+EXIT saves from nested UNITS and reloads")
    expect_equal(rows(off_notice, 106, 130), rows(modified, 106, 130),
                 "Disabled OFF preserves live X")
    assert rows(off_notice, 0, 20) != rows(modified, 0, 20)
    primary = saves / "CG42.sav"
    backup = saves / "CG42.bak"
    original = primary.read_bytes()

    staging = saves / "CG42.tmp"
    staging.mkdir()
    blocker = staging / "blocker"
    blocker.write_text("block staging")
    changed, failed = run(
        "8,EXE,shot changed.png,SHIFT,EXIT,wait 400ms,shot failed.png",
        "changed", "failed", directory=session_work,
    )
    expect_equal(rows(failed, 106, 130), rows(changed, 106, 130), "Save failure retains live X")
    assert failed != changed, "Save failure should display a notice"
    assert primary.read_bytes() == original
    assert not backup.exists()
    blocker.unlink()
    staging.rmdir()

    # Start an incomplete command, then save while cancelling the prompt.
    run("9,EXE,XOT,SHIFT,EXIT", directory=session_work)
    assert backup.read_bytes() == original, "SHIFT+EXIT rotates the previous save"
    (latest,) = run("shot latest.png", "latest", directory=session_work)
    (nine,) = run("9,EXE,shot nine.png", "nine")
    expect_equal(rows(latest, 106, 130), rows(nine, 106, 130), "Command entry is cancelled before saving")
    primary.write_bytes(b"invalid CG42 session")
    (recovered,) = run("shot recovered.png", "recovered", directory=session_work)
    expect_equal(rows(recovered, 106, 130), rows(saved, 106, 130), "Invalid primary restores backup X")
    assert recovered != saved, "Backup recovery should display a notice"
    assert backup.read_bytes() == original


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
