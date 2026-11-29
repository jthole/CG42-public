# CG42 contributor instructions

Read [PROJECT_STATUS.md](PROJECT_STATUS.md) at the start of project work for
current behavior, verification, and priorities.
If present, read the Git-ignored `LOCAL_HANDOFF.md` for local session context.

## Product direction

- CG42 is a Free42-based RPN calculator for the Casio fx-CG50. Preserve
  Free42 calculation and programming semantics where practical. Use the
  CG50's printed legends, physical softkeys, and larger display where they
  improve usability.
- Favor changes that work on both physical fx-CG50 hardware and
  emuCasioCalc. Use the emulator to test what is available and identify
  behavior that still needs hardware verification.
- Defer display redraw optimization until the user can test on a physical
  CG50.

## Build and verification

- Build from the repository root with `fxsdk build-cg`. The output is
  `CG42.g3a`.
- The default Free42 source is `../free42-org/free42` (the local 3.5.4
  export). CMake accepts `FREE42_SOURCE_DIR` as an override. Keep the
  upstream export unchanged, preserve licensing and notices, and date
  build-generated adaptations to upstream sources.
- Exercise affected calculator workflows in emuCasioCalc where practical.
  Use a separate emulator working directory for tests that modify or
  corrupt session files. Report emulator and hardware results separately.

## Documentation

- Record every implemented deviation from Free42 in the [README](README).
  Include the date, baseline behavior, CG42 behavior and rationale, and
  any effects on programs or saved data.
- Update the [user manual](doc/cg42-user-manual.md) for changes to shipping
  behavior. Use the [keyboard design](doc/cg50-keyboard-design.md) for
  proposed bindings and mark implemented proposals accordingly.
- Keep [PROJECT_STATUS.md](PROJECT_STATUS.md) current when behavior,
  priorities, or verification changes so future sessions can resume from it.
