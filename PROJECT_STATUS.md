# CG42 project status

Release 0.3.6. Published version 0.3.5. Last updated 2026-12-01.

CG42 is a Free42-based RPN calculator for the Casio fx-CG50. Preserve
Free42 calculation and programming semantics where practical. Use the
CG50's printed legends, physical softkeys, and larger display where they
make the calculator easier to use. Record every implemented deviation
from the Free42 baseline in the [README deviation register](README).

## CG42 0.3.6 release

[release package](dist/v0.3.6/CG42.g3a) carries version `00.03.0006` and uses the existing
`CG42.sav`, `CG42.bak`, and `CG42.tmp` session paths. Its SHA-256 is
`a922887335f688600439c6b72f62b42ec82d5baaa8c558e16ed782f402a32eba`.
It was built with `fxsdk build-cg`; emulator suites have not been rerun on
this release build. **MENU → UP → F2**
opens UNITS, with 189 units in 18 categories. F1 on each first unit
page is the SI reference unit, or bit in DATA. SI multiples and
submultiples come before other metric or conventional units and then
customary units. Page 3 F6 opens [LIGHT](work/units-light.md), with one
SI-first list each for illuminance, luminous intensity, luminous flux
and luminance.
**SHIFT → AC/ON** shows the OFF unavailable notice. An allowed
programmable OFF stops the program and leaves CG42 open. Save with EXIT
or leave without saving with SHIFT+EXIT, then power off from the Casio menu.

**Prior emuCasioCalc verification.** The [smoke suite](tests/emulator-smoke.py), all
[463 keyboard cases](tests/emulator-keyboard.py), and the
[RAW transfer suite](tests/emulator-program-transfer.py) passed on the 0.3.8 predecessor build. The 0.3.6 release build has not
been run through these suites. The UNITS checks cover all three category pages, wraparound,
return to the originating category page, and source retention across
unit pages. Representative conversions cover all 18 categories, including
round trips, the absolute-zero boundary in each temperature scale, angle
conversion in GRAD mode, and decimal kB versus binary KiB. LIGHT checks
cover all 13 conversions from the other units to their group's canonical
unit and back, plus group navigation and source clearing. The suite also
checks stack lift, LAST X, complex inputs, overflow, and numeric session
restore. It verifies that disabled OFF preserves X and that EXIT and QUIT
follow the save and discard paths. The RAW suite verifies that an imported
OFF instruction stops its program and leaves the calculator responsive.

**Physical fx-CG50.** The user tested the UNITS feature and tested exiting
with EXIT from the main screen. EXIT from other screens and the broader
calculator regression remain unverified on this release. Earlier hardware
results are recorded below.

## Latest hardware test

On the physical fx-CG50, all three short checks passed with **CG42 NS
`00.03.0601`**. Plain EXIT saved **X = 789** and deliberate reselection
restored it. With **X = 456**, SHIFT → AC/ON displayed the OFF
unavailable notice and preserved X. SHIFT → EXIT discarded the change.
After powering off from the Casio menu, waking, and reselecting CG42 NS,
**X = 789** was restored and one plain EXIT kept the Casio menu open.
For a standby-duration check, the user confirmed **789 EXE** on the
stack, exited CG42 NS, and powered off from the Casio menu at **17:32**.
Wake is planned for **18:35 or later**, after at least **63 minutes**.
They will check that CG42 NS restores X = 789 and that one EXIT press
opens the Casio menu. This check is pending.

### Earlier standby diagnostics

On the physical fx-CG50 with Casio OS 3.81 and **CG42 Timer
`00.03.0503`**, the user verified saved **X = 789**, entered
**456 EXE**, and suspended with **SHIFT → AC/ON (OFF)** at **07:52
CET on 2026-12-01**. At **11:05 CET**, after **3 hours 13 minutes**,
AC/ON brought up the full CG42 screen with **X = 789**. F6 confirmed
a fresh launch that loaded the saved session. The live X = 456 was lost.

The first plain EXIT showed a busy icon for about one second and
returned to CG42 without deliberate reselection. The F6 photo confirms
one EXIT, key release, a completed save, timer install 5 and start 0,
MENU callback fired with PutKeyCode 1, native key wait 2, and saved
session reloaded.

The second plain EXIT in the same awake session kept the Casio
menu open. After deliberate reselection, the battery icon appeared
and the left part of the CG42 screen was clipped. The screen fully
redrew after about one second with **X = 789**. The user transcribed
EXIT count **2** and the same timer, key-wait, key-posting, and
reload values as on the first attempt. The trace records the MENU
post and wait result. Whether the OS actually switched menus on
the first attempt remains unknown.

In the follow-up on the same build, the user suspended for about
10 seconds. AC/ON returned to CG42, and the first plain EXIT kept
the Casio menu open. Deliberate reselection briefly showed the
battery icon and clipped screen. F6 reported **resumed (1)** and
**EXIT count 1**. The other trace fields were unreported.

After a rear RESTART, the same build reported **fresh launch**,
**EXIT count 0**, and **X = 789**. Its first plain EXIT with no
standby kept the Casio menu open. Deliberate reselection briefly
showed the battery icon and clipped screen. F6 still reported a
fresh launch, now with **EXIT count 1** and the same timer fields.

The local [GINT TIMER control](work/diags/gint-timer-control/GNTTIMER.g3a)
uses the same timer handoff and one-second native wait without
Free42 or session storage. The build and emuCasioCalc display and
counter checks passed. On hardware, GINT TIMER was launched fresh
with EXIT count 0 and the Timer menu selected. The user suspended
at **11:35 CET on 2026-12-01**. Wake at **13:34 CET** was about
**1 hour 59 minutes** later. Before any keypress, the screen showed
**Wake path: fresh launch** and **EXIT presses 0**. One plain EXIT
returned to GINT TIMER without showing the Casio menu. Its trace showed
**Menu Call Returned**, timer install **5**, timer start **0**, native
key wait **2**, MENU callback fired, and `PutKeyCode` returned **1**.
The second plain EXIT in the same awake session opened the Casio menu.
Deliberate reselection showed **Wake path: fresh launch** with **EXIT
presses 2**, confirming that the existing run continued.
The standalone control reproduced both the first failure and the
successful retry seen in CG42 Timer, without Free42 or session storage.
The **3-hour-16-minute** comparison ended at **17:00 CET on
2026-12-01**. GINT TIMER again woke as a **fresh launch** with EXIT
count **0**. Its first plain EXIT returned immediately to the add-in.
The trace again showed MENU callback fired, `PutKeyCode` **1**, timer
install **5**, timer start **0**, and native key wait **2**. This
reproduces the first-EXIT failure after extended standby in a second
standalone run. A second plain EXIT in that same awake session opened
the Casio menu and it stayed open. Both standalone runs therefore
showed a successful retry. Whether the OS processed the first MENU request remains
unknown; the trace records delivery by the callback. The hypothesis
that the CG50 enters deeper sleep after about 60 minutes remains
unproven.
[Standalone control procedure](LOCAL_HANDOFF.md#standalone-gint-timer-control)

## Session preference

On 2026-12-01, the user reported nearing their weekly model usage limit.
Use Luna for routine hardware test instructions and recording results.
When the user is on Luna, explicitly recommend switching to Sol if the
next step calls for tracing the gint and Casio OS handoff across code
paths or designing a diagnostic to distinguish competing causes.
The current next step is a routine hardware check and can use Luna.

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

## UNITS catalogue

The [catalogue](work/units-categories.md) and
[design](work/units-design.md) define the 18 categories. The
[conversion data](src/units.cc) records the canonical definitions,
with source and precision notes for the conventional mercury pressure
units and definitions for the photometric groups. The [manual](doc/cg42-user-manual.md#units) lists
the implemented keys and display labels. Source-unit context is
transient and conversions are ordinary Free42 numeric operations.

## Existing UNITS v1 prototype

**Earlier candidate.** CG42 NS `00.03.0601` includes the original
four-category UNITS v1 menu.
The user manually confirmed in
emuCasioCalc that the current unit stays visible when paging through
the Volume submenu.

The [UNITS test build](work/diags/units-v1/CG42.g3a) offers Length, Speed,
Volume and Mass at **MENU → UP → F2 (UNITS)**. At that stage the root build
held the earlier length-only standby diagnostic. Choose a source
unit for X, then select a target to convert immediately. Length and
Volume have two pages. Paging retains the suffix. Changing categories
or typing a new value clears it. Arithmetic, RCL and stack operations
leave UNITS on the same keypress. Successful conversions save numeric
LAST X and keep the rest of the stack. There is no new program
instruction, RAW opcode, or save field. The existing CONV menu is
available as before.

The emuCasioCalc smoke test compares the prototype's live-entry,
LAST X and stack lift behavior against `X²`. It also covers paging,
new input, same-key arithmetic, swap and RCL, complex input rejection,
and overflow. The smoke suite, all 463 keyboard cases, and the RAW
program-transfer suite passed.

An isolated emuCasioCalc session test on the EXIT diagnostic build
confirmed that a saved length conversion restores numeric X and LAST X
after EXIT and a fresh launch. UNITS reopens at categories with no source
unit selected. SHIFT+EXIT discarded a subsequent conversion and left
the session files intact.

The emulator also verified the Speed-to-Length transition, both gallon
definitions, reference conversions and round trips in all four
categories, and same-unit conversion with LAST X. The user's manual
emulator checks on the original prototype covered `cm → in → ft → cm`
and `m → yd → m`. See the [manual](doc/cg42-user-manual.md#units) for
the full key sequence and examples.

The emulator Volume check verified that litres stay visible after DOWN
opens the gallon page, and US gallons stay visible after UP returns to
the metric page. It also checked a blank softkey and a cross-page round
trip. The separate EXIT standby investigation remains open.

## Programming regression sample

[The RPN sample](samples/README.md) includes a Free42 RAW program, its
FOCAL listing, and an index of 69 checks. The emulator completed the
suite on first run, on repeat, and after saving and relaunching.
An intentionally changed expectation reported the correct failing case.
The user confirmed all 69 cases passed on a physical fx-CG50.

## Keyboard and screen regression

Number entry now works on all three MENU launcher pages from the stack.
emuCasioCalc verified digits, decimal point, delete, sign, exponent and
EXE, then confirmed that PROB uses the operand entered on the launcher.
That diagnostic build contained both the launcher fix and the temporary
EXIT trace. The keyboard suite now gives the QUIT snapshot case
3.2 seconds for the diagnostic to clear. All 463 cases passed on the
UNITS v1 test build.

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


- Earlier builds used SHIFT+AC/ON to invoke the Casio suspend path. The emulator verified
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

The earlier local [CG42 NS standby candidate](work/diags/no-suspend/CG42NS.g3a)
(`00.03.0601`) includes UNITS v1 and disables SHIFT+AC/ON inside
CG42. It uses `CG42NS.sav`, `CG42NS.bak`, and `CG42NS.tmp`.
The original menu handoff and session format are retained. The
temporary EXIT trace screen was removed. The short hardware checks for
EXIT, QUIT, and power-off from the Casio menu passed. The next check
repeats the Casio menu power-off route after extended standby.
The emuCasioCalc smoke suite and the focused OFF and QUIT keyboard
cases passed on this candidate. The smoke suite covers UNITS, fresh
process restore, EXIT save, QUIT discard, backup recovery, and
preserving X when the disabled OFF shortcut is pressed.

**Next action after publication.** Update project documentation to use a
consistent release-versioning scheme, including internal diagnostic builds.

**Release gate.** Verify the 0.3.6 catalogue and plain EXIT and
QUIT after extended standby from the Casio menu on the physical fx-CG50.
On fresh launch and after deliberate reselection, load the saved
session. Verify that plain stack EXIT commits the current state and
SHIFT+EXIT leaves the saved state intact. Check backup recovery and
confirm that a failed save keeps the live session available.

**Handoff code review.** The current CG42 path calls `gint_osmenu()`
after any required save, then reloads the session when the call returns.
Both failure and deliberate reselection can return through that path.
The standalone timer variant uses a zero-delay MENU timer inside an OS
key wait with a one-second timeout. The trace has no OS menu-entry
signal, so matching timer and wait results cannot distinguish the two
outcomes. Automatic retry on return could open the menu again after
the user deliberately reselects the add-in. The earlier OFF path
called `gint_poweroff(true)` and kept the live session if the call
returned. A fresh launch loaded the saved session from disk.

**Intermittent EXIT handoff.** In the earlier build, the user saw the
Casio battery icon briefly before CG42 returns to the stack with no
save error. The previous implementation used the gint restart loop.
The newer build opens the Casio main menu directly. The first
revision resumed the live session after reselection.
The user verified EXIT to the Casio menu and successful reselection
of CG42 on hardware with the revised build. The earlier diagnostic notice
appeared after reselection. On OS 3.81, the current diagnostic build
reproduced the failure after manual OFF and AC/ON wake from extended
standby. Plain EXIT displayed the marker immediately after
`gint_osmenu()` and returned to the stack without reselection. An
earlier SHIFT+EXIT attempt reproduced the symptom while skipping the
save. The reason for the unexpected return remains open.

The standalone GINT EXIT control on OS 3.81 showed **Fresh launch**
immediately on AC/ON after about seven hours, with both counters
at zero. The next manual suspend, lasting about ten seconds, resumed
with one wake and zero handoff returns. A single EXIT then returned to
GINT EXIT immediately without reselection, with one wake and one
handoff return. This reproduces the failure without Free42 or session
storage I/O. A second EXIT without another suspend also returned to
GINT EXIT, with one wake and two handoff returns. GINT EXIT did not
record which menu path ran.
After a rear RESTART, the user confirmed that both CG42 EXIT and QUIT
returned normally to the Casio menu on the physical calculator.

The follow-up **GINT PATHS** control reports the selected path and can
request the direct OS call or timer-based MENU fallback independently.
emuCasioCalc verified the controls, wake counter, and timer reporting.
The direct path was unavailable in the emulator. On physical OS 3.81,
automatic EXIT kept the Casio menu open both before and after a manual
suspend of at least ten seconds. Deliberate reselection confirmed
**Last path: Direct**, with one wake and two handoff returns. This
successful short-suspend run followed a rear restart.

After more than three hours in suspend, **GINT PATHS** showed
**Fresh launch** on AC/ON, with both counters at zero. A 10-second
suspend then resumed with one wake and zero handoff returns. On the
first plain EXIT, the battery icon flashed and GINT PATHS returned on
its own with **MENU CALL RETURNED**, **Last path: Direct**, one wake,
and one handoff return. The F2 timer fallback in the same run kept the
Casio main menu open for more than five seconds. Deliberate reselection
showed **Last path: Timer**, one wake, two handoff returns, and
**Timer 5 / Start 0 / Wait 1 / Fired yes**. A subsequent plain EXIT
in the same run also left the Casio menu open. Its path was not read
because GINT PATHS was left at the Casio menu. The Direct failure was
reproduced without Free42 or session storage I/O. The timer fallback
passed once after that failure. Its reliability remains open.

In the 2026-11-30 **Timer-first** run on physical OS 3.81, the user
launched GINT PATHS and suspended from inside it with SHIFT → AC/ON
(OFF) at 15:42 local time. After 1 hour 21 minutes, they pressed
AC/ON at 17:03. The first screen on wake was **GINT MENU PATHS**
showing **Fresh launch**, zero wakes, zero handoff returns, and
**Last path: No attempt yet**, before any further key or menu
selection. A follow-up
10-second suspend showed **Woke from suspend**, one wake, zero
handoff returns, and **Last path: No attempt yet**.

The first F2 press had no visible effect. The second opened the Casio
main menu, which stayed open. Deliberate reselection showed **MENU
CALL RETURNED**, one wake, one handoff return, **Last path: Timer**,
and **Timer 5 / Start 0 / Wait 1 / Fired yes**. In the same awake
run, one plain EXIT press kept the Casio main menu open for at least
one minute. Deliberate reselection showed **MENU CALL RETURNED**,
one wake, three handoff returns, and **Last path: Direct**. The
diagnostic increments the counter once per returned menu call, so
the increase from one to three after one reported EXIT press remains
unexplained. This run confirmed Timer as the first recorded handoff
after the short wake and a later successful Direct handoff. The
intermittent failure remains open.

The user observes a difference between short standby (minutes) and
long standby (hours). Two standalone GINT TIMER runs after roughly two
and three hours woke as **Fresh launch** and both failed on first EXIT
with the same trace; the second EXIT succeeded in the first run. This
reproduces the timer handoff symptom without Free42 or session storage.
The effect of standby duration alone remains unverified because both
extended wakes were fresh launches. The competing GINT PATHS results
also show Direct can fail after extended standby while Timer succeeded
in separate tests, and both paths have succeeded in other runs.

A separate **CG42 Timer** test build from v0.3.5 uses the timer-based
menu handoff for stack EXIT and SHIFT+EXIT. It is available locally at
`work/diags/timer-handoff-test/CG42TMR.g3a` and uses the `CG42TMR` session
basename. The emuCasioCalc smoke suite passed, including EXIT save and
reload, QUIT discard, and backup recovery. On physical OS 3.81, EXIT
restored the saved stack and QUIT discarded the unsaved change.
After reselection following either action, the Casio battery icon
remained visible and the display was incomplete until another
key press. The user reports immediate redraw on earlier CG42 builds.
The first EXIT after extended standby remains to be tested on
this build.

A follow-up redraw build at `work/diags/timer-redraw-test/CG42TMR.g3a`
sets a one-second timeout on the OS key wait to test whether that
allows a full redraw without another key after reselection. It
uses the same CG42 Timer add-in identity and session basename.
The emuCasioCalc smoke suite passed. On physical OS 3.81, the user
retested both EXIT and QUIT. After reselection, the Casio battery
icon stayed visible for about one second and CG42 then redrew
correctly without a keypress.

On the physical fx-CG50 (OS 3.81), redraw build `00.03.0501` was
suspended with OFF at **17:35** on **2026-11-30** and woke on one AC/ON
press at **18:43** (Europe/Amsterdam), after **1 hour 8 minutes**.
The screen redrew correctly on wake with no visible battery icon.
X on wake and the actual pre-suspend saved and live X were unreported.
The first plain EXIT left CG42 Timer on screen. The user later
confirmed they skipped EXE before OFF and attributed the first
EXIT to ending active X entry. The second EXIT opened the
Casio main menu and it stayed open. After deliberate reselection,
the battery icon stayed visible for about one second before the
screen redrew on its own with X = 789. After a subsequent QUIT and
reselection, the battery icon and unsaved X = 7,890 were briefly
visible. After about one second, the screen redrew on its own with
the saved X = 789. The wake path and effect of the first EXIT on X
entry remain unconfirmed.
[Hardware results and procedure](LOCAL_HANDOFF.md#resume-the-cg42-timer-extended-standby-test)

The `00.03.0501` shell accepts plain EXIT from the ordinary stack
during digit entry. In emuCasioCalc, typing 789 without EXE and
pressing EXIT once created a save, both directly and after a
simulated OFF. The emulator did not reproduce the first physical
EXIT behavior.

The Timer handoff copies the last submitted CG42 frame to the Casio
display buffer before its native key wait. This explains how a
discarded stack can remain visible until the saved session redraws.
The separate [QUIT redraw test build `00.03.0502`](work/diags/timer-quit-redraw-test/CG42TMR.g3a)
submits a blank frame before QUIT hands off. The emuCasioCalc smoke
suite passed. A focused recording showed the blank frame and confirmed
the saved stack was restored. On the physical fx-CG50 (OS 3.81),
deliberate reselection after QUIT showed the battery icon over an
otherwise blank screen for about one second. The display then redrew
with saved X = 789. The unsaved X = 7,890 was no longer visible during
reselection.

On the same physical build, plain EXIT opened the Casio menu, which
stayed open for 10 seconds until deliberate reselection. The battery
icon and a partial stack appeared first, with the left portion of
the T, Z, Y, and X rows missing. CG42 drew the full screen on its own
after about one second, and the stack looked correct. Whether this
EXIT followed extended standby was unreported.

In the controlled repeat on physical fx-CG50 (OS 3.81) with
`00.03.0502`, the user entered **456 EXE** and pressed OFF at **19:03
on 2026-11-30** (Europe/Amsterdam). At **22:59**, after **3 hours 56
minutes**, CG42 Timer returned normally with X = 789, matching the
expected saved X. The unsaved X = 456 did not survive. Wake icon and
redraw timing were unreported, and the exact wake path is unverified.
The first plain EXIT showed a brief busy icon and left CG42 Timer on
screen. This reproduces the visible first-EXIT symptom with entry
committed before OFF. Save completion and Timer handoff on that press
remain unverified. A second plain EXIT in the same awake session opened
the Casio menu, which stayed open until deliberate reselection. On
reselection, the battery icon appeared and the left portion of the T,
Z, Y, and X rows was cut off. CG42 Timer redrew the full screen after
about one second and showed X = 789.
[Hardware result and repeat procedure](LOCAL_HANDOFF.md#resume-the-cg42-timer-extended-standby-test)

The [CG42 Timer EXIT trace build `00.03.0503`](work/diags/timer-exit-trace-test/CG42TMR.g3a)
keeps the `00.03.0502` handoff and session format. F6 from the stack
shows the wake path and last EXIT route, save, timer, key-wait,
and reload results. The emuCasioCalc smoke suite passed. Focused
checks verified the trace on fresh launch, simulated OFF resume,
EXIT and reload, QUIT, and a blocked save.
An extended-standby run on physical OS 3.81 began at **23:13 on
2026-11-30** (CET) after **789 EXE**. On December 1, the first plain
EXIT briefly showed the busy icon and left CG42 Timer on screen.
The second EXIT opened the Casio main menu. On deliberate reselection,
the battery icon and a clipped left edge remained visible for about
one second before the full redraw. EXIT closed the F6 trace back to
the stack, and the next plain EXIT opened the Casio menu again.

The F6 photo after reselection counts two EXIT key-down events and
retains only the second route. It reports fresh launch, new session at
startup, save completed, Timer install 5 and start 0, MENU callback
fired with PutKeyCode 1, native key wait 2, and saved session reloaded.
The startup loader reported both snapshot candidates missing, despite
the expected saved X of 789. The first EXIT's save and handoff results
are unknown. The two screenshots contain the same F6 photo, timestamped
07:36:37 CET on December 1. The elapsed time to the photo was about
8 hours 24 minutes. The exact wake time, first wake frame and X, wait
after first EXIT, and final X are unconfirmed.

The [latest hardware test](#latest-hardware-test) captured the first
failed EXIT after a confirmed fresh launch, followed by a successful
retry in the same awake session. Both attempts reported identical
handoff fields. Verify any resulting fix with repeated
first EXIT attempts after short and extended standby on OS 3.81,
including deliberate reselection, EXIT persistence, and QUIT discard.
[Hardware results and repeat procedure](LOCAL_HANDOFF.md#cg42-timer-exit-trace-build)

The diagnostic binary and source are local and Git-ignored. The
local handoff has the build details and full sequence.
See [LOCAL_HANDOFF.md](LOCAL_HANDOFF.md#resume-the-gint-paths-hardware-test)
when present.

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
