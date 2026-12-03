# CG42 Free42 functionality roadmap

Reviewed 2026-11-28 against the Free42 3.5.4 core used by CG42. Save,
restore, and state interchange are outside this review. Priorities
put access to existing Free42 workflows first for new feature work.
Scientific keys in CG42 menus remain a requirement for v1.0. This is a
family-level source review. Individual command paths still need the
acceptance tests listed below.

CG42 already compiles Free42's calculation, programming, matrix, and
solver code. Scientific and complex arithmetic, stack operations,
statistics, probability, flags, base operations, and conversions have
core implementations and existing entry routes through the keypad,
menus, CATALOG, or XEQ. The work below concerns shell behavior,
discoverability, and verification. The upstream documentation identifies
which features are Free42 extensions to the HP-42S.
[Free42 documentation](https://thomasokken.com/free42/#doc)

## Priority 0 — Implemented and verified in emuCasioCalc

| Feature | Emulator verification | Physical CG50 check |
|---|---|---|
| DATE and TIME | Both commands read the emulated RTC. Verified the weekday and date across the December 31 to January 1 rollover and checked DDAYS. | DATE/TIME and Set Clock work on OS 3.81. The user verified clock retention through Casio OS OFF and AC/ON with batteries installed. |
| Program pauses and timed displays | A program resumed after PSE. R/S and EXIT stopped it during the pause. The MEM message cleared on its timeout. | Check the one-second pause, responsiveness near expiry, and timed-message clearing. |

## Priority 1 — Access to existing Free42 workflows

PGM.FCN, CUSTOM, ASSIGN, Mat/List, SOLVE, and INTEG now have direct
entry points. Verify them on hardware. Scientific-key handling and
program execution controls remain on the backlog.

| Feature | Current gap | Acceptance test |
|---|---|---|
| Program and custom menus | Implemented on MENU page two. The emulator verified program editing, a named program assignment, and plain and shifted CUSTOM shortcuts. | Check the same assignments and their use on a physical CG50. |
| Matrix and list editing | SHIFT+2 opens Mat and SHIFT+1 opens List. Physical arrows route to the native editor. The emulator verified a 2×2 determinant and editing a list element. | Verify cursor movement and menu paging on hardware. |
| SOLVE and INTEG | Implemented on MENU page two. The emulator solved the ROOT example for 2 and integrated it from 0 to 1 for −3.6667. | Repeat the worked example on hardware. |
| Scientific keys and page indicators | CG42 passes printed scientific keys and shifted functions through its calculator menus. Multi-page softkey menus show a shared page indicator. Emulator tests covered scientific operations across TIME, the launcher, DRG, and PGM.FCN. | Verify on hardware to confirm that the indicator is readable and the scientific keys keep the current menu open. |
| Program debugging and key repeat | UP/DOWN already browse the listing in program mode. Single-instruction execution from run mode has no dedicated CG42 binding, and the shell ignores core repeat requests. Give execution stepping a distinct route and honor the repeat settings Free42 supplies. Add a visible RUN indicator. | Browse CIRC with the stack intact, then execute it one instruction at a time and verify each stack change. Check hold-to-repeat in the listing, a scrollable menu, and DEL where the core requests it. |

## Priority 2 — Platform behavior and Free42 extensions

| Feature | Current gap | Acceptance test |
|---|---|---|
| OFF, wake, and battery status | CG42 leaves power control to Casio OS. SHIFT+AC/ON displays an OFF unavailable notice. An allowed programmable OFF stops the program and leaves CG42 open. The user verified the new EXIT and SHIFT+EXIT workflow on an fx-CG50 running Casio OS v3.81. Battery reporting remains open. | Check session reload after extended Casio OS standby and check battery indication when implemented. |
| Sound and memory reporting | BEEP and TONE have core handlers but the shell is silent. Free42's memory display receives a constant zero. Use a supported CG50 sound path if available and report a meaningful memory figure where the platform can provide one. | Verify tone output on hardware and that memory reporting responds plausibly to allocating and deleting a large object. |
| Clock and random support | The elapsed-time hook returns zero, and automatic random initialization uses a constant seed. Add monotonic timing and a platform seed while preserving explicitly seeded sequences. Review date and decimal formatting preferences when adding setup. | Verify timed indicators, check that automatic seeding varies across sessions, and confirm an explicit seed reproduces the same sequence. |
| NSTK (N Stack) and richer text entry | Free42's NSTK setting enables N Stack behavior; CG42 does not currently implement it. Big Stack and text operations are in the core, while CG42's stack display is designed around four rows and direct printed ALPHA covers selected prompts. Implement NSTK as a future compatibility enhancement, then verify Big Stack labels and access to deeper levels and expand text entry where it improves native workflows. | Enable NSTK, exercise stack operations beyond the four-level stack, and verify display, depth, and labels. Also enter a name and a string containing spaces and symbols. |

## Priority 3 — Optional compatibility

| Feature | Current gap | Direction |
|---|---|---|
| Printer and trace output | Shell printing is a stub. HP-42S print commands and Free42's printer emulation therefore lack a usable destination. | If useful, route program listings, variables, and trace output to an on-device viewer or export file. Include bitmap output only where a workflow needs it. |
| Text listings and clipboard workflows | RAW program transfer through Setup is implemented. CG42 lacks an editable text listing and broader copy/paste UI. | Assess demand for a text listing or clipboard workflow after USB RAW transfers are exercised on hardware. |
| Decimal build and mobile integrations | CG42 uses Free42 Binary. Decimal arithmetic and mobile sensor commands belong to other Free42 variants or platforms. | Revisit a decimal build only if accuracy requirements and CG50 resource measurements justify it. Keep mobile-only integrations low priority. |

The local source of truth for the gap assessment is the [CG42 key map](../src/keymap.cc),
[CG42 shell](../src/main.cc), and the local Free42 core's `core_main.h`,
`core_keydown.cc`, `core_display.cc`, and command tables. As features ship,
update [project status](../PROJECT_STATUS.md) and record each implemented
deviation in the [README](../README).
