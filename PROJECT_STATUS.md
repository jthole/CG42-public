# CG42 project status

Version 0.3.5. Last updated 2026-11-29.

CG42 is a Free42-based RPN calculator for the Casio fx-CG50. Preserve
Free42 calculation and programming semantics where practical. Use the
CG50's printed legends, physical softkeys, and larger display where they
make the calculator easier to use. Record every implemented deviation
from the Free42 baseline in the [README deviation register](README).

## Build and source

- Build from the repository root with `fxsdk build-cg`. The add-in is
  `CG42.g3a`, and its Casio menu name is **CG42**.
  The **RPN** text icon has selected and unselected variants. The local
  v0.3 build links gint 2.11.0 with the newer-display fix, using the
  `CG42_GINT_LIBRARY` CMake setting. The user confirmed the combined
  CG42 build works on hardware.
- The baseline is the local Free42 3.5.4 export at
  `/home/jthole/dev/casio/free42-org/free42`. CMake uses that relative
  location by default and accepts `FREE42_SOURCE_DIR` as an override.
  CG42 compiles the binary core. Keep adaptations in the port and retain
  dated notices on generated copies of upstream sources.
- The [user manual](doc/cg42-user-manual.md) describes shipping behavior.
  The [keyboard design](doc/cg50-keyboard-design.md) records current
  bindings and proposals.

## 2026-11-29 review fixes

- Reproduced CLEAR softkeys flashing in the stack area on EXIT. The shell
  now waits for key release to redraw when EXIT changes the native menu.
  Emulator frame comparisons cover both CLEAR pages returning to the stack,
  CLEAR over STAT, and PROB returning to the launcher.

- An emulator recording of EXIT from PROB shows the child followed
  directly by the launcher. A direct OPTN shortcut that replaces PROB
  exits to the stack. Over STAT, the same shortcut preserves STAT.
- EXIT at a program INPUT prompt cancels input without saving or leaving
  CG42. The program-transfer regression uses a desktop-encoded INPUT 00.
- CBRT and XROOT with degree three use the math library cube root.
  The emulator accepts N! after either shortcut computes the cube root of 64.

## Programming regression sample

[The RPN sample](samples/README.md) includes a Free42 RAW program, its
FOCAL listing, and an index of 69 checks. The emulator completed the
suite on first run, on repeat, and after saving and relaunching.
An intentionally changed expectation reported the correct failing case.
The user confirmed all 69 cases passed on a physical fx-CG50.

## Keyboard and screen regression

The [emulator keyboard suite](tests/emulator-keyboard.py) runs 463 cases
including all 50 physical keys in both layers and all launcher entries.
It checks recorded transitions as well as the settled screens. On the
preceding build, opening CUSTOM from launcher page two briefly exposed
the bare stack for about 110 ms in emulated time. The user reproduced
the flash on the physical fx-CG50. In v0.3.5 the launcher stays visible
until F3 is released, then CG42 draws CUSTOM directly. All 463 cases
passed in the emulator, including CLEAR and PROB exits. The smoke and
RAW program-transfer suites passed as well.

## Implemented and verified

**Physical hardware verified.** The user tested CG42 on an fx-CG50
running Casio OS 3.81, including launch, repeated EXIT and relaunch,
stack and variable persistence, and SHIFT+AC/ON suspend and AC/ON wake.
The detailed emulator and hardware results are recorded below.

- The shell displays T, Z, Y, and X during normal calculation, including
  while a native calculator menu is open. The emulator confirmed that
  opening CATALOG preserves Y and that addition still uses it.
- The CG50 keypad provides native menu shortcuts, scientific actions,
  printed ALPHA for ordinary named STO/RCL, fraction entry and display,
  and basic program mode and run/stop bindings.
- X,T opens Free42 XEQ. Printed ALPHA works for command names, program
  labels, and the native alpha register. The emulator verified SQRT,
  FIX 02, and running programs by named and numeric labels.
- In program mode, UP and DOWN browse one line per press. The emulator
  verified forward and backward movement, wraparound at the end marker,
  unchanged stack values, CATALOG paging, and execution of CIRC after
  browsing. LEFT and RIGHT remain reserved in the program listing.
- Program browsing shows up to five lines with native Free42 formatting
  and bottom softkeys. Emulator checks covered short programs, CIRC
  scrolling and wraparound, live numeric and text entry, command
  prompts, and normal execution. Hardware scroll responsiveness
  remains to be checked.
- Overlapping calculator presses are processed in order. An emulator run
  with 50 ms of injected overlap matched sequential digit entry,
  arithmetic, and shifted square root. Idle EXIT still acts on release.
- Idle EXIT saves to `CG42.sav`; launch restores it or falls back to
  `CG42.bak`. The emulator verified the stack, a named variable, angle
  mode, display format, and a short program across process restarts. It
  also verified fallback for missing or damaged saves and that a blocked
  write leaves CG42 open.
- New saves carry a CRC-32 over the entire Free42 state payload. A
  flipped payload byte and a missing checksum both triggered backup
  recovery in the emulator. Older saves remain readable and are upgraded
  on save. Earlier CG42 builds require an older-format snapshot.

- Priority 0 is implemented and verified in emuCasioCalc. DATE and TIME
  read the RTC, including across the year boundary. PSE resumes on its
  timeout, R/S and EXIT stop a paused program, and the timed MEM display
  clears. Clock and timing checks on a physical CG50 are pending.

- MENU, DOWN, F1 opens the two-page TIME menu. All nine native commands,
  page navigation, and return to the launcher were verified in emuCasioCalc.
  Entering operands and pressing EXE work with either TIME page open.
- Softkey commands keep ordinary menus open until EXIT. Emulator
  verification covered repeated TIME and angle commands, the native TIME
  catalog, and the FIX precision prompt returning to the display menu.
- Swap and both rolls work with CG42's own menus open. Emulator tests
  compared all four registers with the no-menu result and confirmed that
  TIME, MENU, the angle selector, and native CATALOG stayed visible.
- XEQ temporarily takes over CG42 menu softkeys. Emulator tests verified
  restoration after cancellation, SQRT, FIX 02, and a program with PSE.
  A matrix EDIT command opened its native editor in place of TIME.
- Both TIME pages accept basic arithmetic and AC/ON. The repeatable
  [emulator smoke test](tests/emulator-smoke.py) checks these operations,
  XEQ cancellation, and PSE completion and interruption.

- The regular build showed a black screen on the physical fx-CG50
  with OS 3.81. The separate `CG42LCD.g3a` test build uses gint
  2.11.0 with upstream display fix `2700096`. It passed the emulator
  smoke test, and the user confirmed launch, program entry and execution,
  STO/RCL, angle modes, scientific functions, TIME paging, and DATE/TIME
  on hardware. Program arrows were reported unresponsive. The emulator
  reproduced a stall with a single-page native menu open. The revised
  LCD build browses in that case and supports SHIFT+UP/DOWN when a
  pageable menu is open. The user confirmed that program arrows now
  work on hardware and also verified basic arithmetic, fraction entry,
  and CATALOG.

- On OS 3.81, CG42 LCD returned immediately to the menu on its second
  launch. A battery reboot allowed it to restore the previously saved
  session. Both the no-storage CG42 build and a minimal gint-only add-in
  reproduced the failure. The revised LCD build enables gint's
  documented restart behavior after EXIT. Emulator smoke and save/restore
  checks passed. The user confirmed multiple consecutive EXIT and
  relaunch cycles through the physical Casio menu with the stack restored
  each time. They also confirmed that named variables and numbered
  registers survive a restart. The regular v0.3 build now includes both
  the display and restart fixes. Its save namespace remains CG42.sav,
  separate from the LCD test build's CG42LCD.sav.


- SHIFT+AC/ON now invokes the Casio suspend path. The emulator verified
  stack, menu and prompt preservation, plain AC/ON after return, and
  that OFF stopped a program during PSE. The user confirmed suspend
  and wake on the physical CG50. Stopping during PSE was tested in
  the emulator.

- New since v0.3, Setup → F1 opens Set Clock. Emulator checks covered
  invalid dates and times, cancellation, and rejected writes. An isolated
  emulator build that accepts RTC writes verified a leap-day set and
  DATE/TIME readback. The user confirmed Set Clock works on the
  physical CG50 and that the clock keeps time through Casio OS OFF
  and AC/ON. Other reset and power-loss scenarios remain unverified.

- New since v0.3, MENU page two opens native PGM.FCN, CUSTOM, SOLVE,
  INTEG, and ASSIGN alongside TIME. SHIFT+2 and SHIFT+1 open Mat and
  List. The native editors use the CG50 arrows, with SHIFT+UP/DOWN
  for editor paging. Emulator tests verified program insertion,
  CUSTOM assignments and execution, a matrix determinant, a list edit,
  a root solve, and an integral. Hardware checks are pending.

- New since v0.3, SHIFT+MENU opens Setup. F1 opens Clock and F2
  opens Programs. Programs adds USB file transfer in `/CG42PROG`.
  Free42 3.5.4 desktop tools and emuCasioCalc verified a two-program
  import, execution after relaunch, and byte-identical individual
  exports. Emulator tests also cover malformed files, duplicate label
  confirmation and rollback, and destination overwrite confirmation.
  Re-run with `python3 tests/emulator-program-transfer.py`.
  The user confirmed RAW import and export on the physical fx-CG50.
  Files transferred on hardware have yet to be checked with the Free42
  desktop utilities. Low-storage recovery on hardware is also unverified.

- The local build uses the dedicated symbol groups on ALPHA page 2.
  PUNC offers a literal period on F6 and MISC offers the double quote
  on F6. The emulator smoke suite covers consecutive periods and
  distinguishes A.B from AB in named storage.

- The local ALPHA shortcut now works at the ISG and DSE counter
  prompts. emuCasioCalc and Free42's RAW converter verified named
  operands for both commands and a numbered ISG operand.

- The binary keyboard parser now uses Free42's decimal-to-binary
  converter to avoid fxlibc rounding exact integers away from their
  intended value. The same issue is covered for plain integer program
  literals on RAW import and session restore. The emulator smoke
  suite checks that typing 23 and calculating 20 + 3 yield the same
  factorial.

- The local build uses the same page indicator for shell menus,
  native menu rings and catalogs. The emulator verified TIME, both
  launcher pages, PGM.FCN, CUSTOM, CATALOG, and matrix edit paging.
  The smoke suite checks square, shifted square root, logarithm,
  power, sine, and shifted cosine while retaining the active menu.

- SHIFT+ALPHA in the local build toggles digits during ALPHA and
  supported name prompts. The display shows ALPHA 123 in digit entry.
  New entries start in letter mode. Emulator checks cover mixed text,
  named storage and recall, and mixed program labels and literals.

- The local build uses Free42's compact glyphs for the calculator
  launcher, TIME, angle menu, and page indicators. Emulator
  screenshots confirmed the labels and verified that Setup still
  uses the system font.

- STAT page 2 now offers CLΣ on F3 in the local build. The emulator
  verified that it clears the statistics count and keeps STAT open.
  A RAW export also confirmed that program entry inserts native CLΣ.

- Launcher page 3 opens CPLX on F1 in the local build. Emulator
  checks verified combining 3 and 4 into a complex value, its argument
  and magnitude, paging, and RAW encoding of every menu command.

- The local build saves on EXIT and leaves without saving on
  SHIFT+EXIT. Both Casio menu return paths reload through the startup
  loader. The emulator checked fresh sessions without a save, unchanged
  snapshot files after QUIT, backup fallback, and live state across OFF.
  The user observed a slight save delay on the physical fx-CG50 and
  no perceptible reload delay in a session without a long program.
  Latency with larger sessions and the full hardware EXIT/QUIT/wake
  regression remain open.

- The local build returns from native launcher menus and prompts to
  their original launcher page on EXIT. The emulator verified all
  thirteen launcher entries and the STAT → CFIT submenu path.

## Next work

**Intermittent EXIT handoff.** In the earlier build, the user saw the
Casio battery icon briefly before CG42 returns to the stack with no
save error. The previous implementation used the gint restart loop.
The newer build opens the Casio main menu directly. The first
revision resumed the live session after reselection.
The user verified EXIT to the Casio menu and successful reselection
of CG42 on hardware with the revised build. The earlier diagnostic notice
appeared after reselection. The intermittent issue remains open. One
earlier occurrence followed several hours with the calculator put away. The power state
during that interval is unknown. The timing may be coincidental.

See the [Free42 functionality roadmap](doc/free42-functionality-roadmap.md)
for the remaining compatibility backlog. Earlier releases live in the
private repository. The public v0.3.5 release uses a separate source
snapshot to protect that history.

1. **Verify native workflow shortcuts on hardware.** Test PGM.FCN,
   CUSTOM assignments, both array editors, SOLVE and INTEG using the
   worked examples in the manual.
2. **Check Free42 interoperability with hardware files.** Import a RAW
   file generated by the Free42 desktop utilities into the fx-CG50, then
   verify a hardware export with those utilities.
3. **Improve execution controls and verify remaining hardware cases.**
   Add key repeat and execution stepping. Test OFF during PSE on hardware
   and check overlapping entry, low storage, and interrupted save
   recovery. Measure redraw cost before optimizing it.

Ans remains a proposal. Desktop state
interchange and editable text listings remain outside the current scope.

Update this file when behavior, priorities, or verification changes. Keep
test results explicit about the emulator or hardware used. Update the
manual for user-visible changes and the README for every new deviation.
