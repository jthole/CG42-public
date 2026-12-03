# CG42 project status

**v0.3.7** (add-in version `00.03.0007`) is prepared locally for
[CG42-public](https://github.com/fxprgm/CG42-public), where v0.3.6 was
the previous release. See the [v0.3.7 release notes](doc/release-notes-v0.3.7.md).

## v0.3.7 verification

The release binary was built on 2026-12-03. Its SHA-256 is
`208af3d669ec1fbc4a75ab2bb2ddbfe892484e6b072f95820a6d520a959646ed`.
A clean rebuild from the corresponding source reproduced the executable
payload byte for byte.

- **Physical fx-CG50, Casio OS v3.81.** The user verified UNITS, EXIT,
  and SHIFT+EXIT on candidate `00.03.0009` before release packaging.
- **emuCasioCalc.** The v0.3.7 binary passed the smoke suite, RAW program
  transfer suite, and all 463 keyboard cases. Smoke coverage includes
  idle EXIT, saving from nested menus, cancelling pending entry, relaunch,
  save failure, and backup recovery.

## Physical CG50 transition timing

The following observations were extracted by the user from
`work/IMG_0205.mov`, sampled at 250 ms and 500 ms intervals. Times are
relative to the recording start; response estimates are approximate.

| Operation | Key press | Screen drawn | Estimated latency |
|---|---:|---:|---:|
| Initial CG42 launch | 4.00 s | 6.50 s | 2,250–2,500 ms |
| Open application menu | 8.00 s | 8.25 s | ≤250 ms |
| Open STAT menu | 8.75 s | 9.00 s | ≤250 ms |
| STAT submenu navigation | 13–17 s | — | Not reliably isolated |
| TIME menu navigation | 18–20.5 s | — | Not reliably isolated |
| Time operation | 21.00 s | 21.25 s | ≤250 ms |
| Date operation | 22.00 s | 22.25 s | ≤250 ms |
| Open UNITS menu | 27–27.5 s | 27.50 s | Uncertain |
| Unit category selection | 28.25 s | 28.50 s | ≤250 ms |
| Unit submenu selection | 29.25 s | 29.50 s | ≤250 ms |
| Unit conversion operations | 34–40 s | — | Not reliably isolated |
| SHIFT+EXIT to Casio menu | 43.00 s | 43.50 s | 250–500 ms |
| Relaunch CG42 | 46.50 s | 49.00 s | 2,250–2,500 ms |
| Further calculator operations | 50–59 s | — | Not reliably isolated |

Treat these as coarse visual estimates, not precise key-to-frame latency.
The unstabilized video shows the user's keypresses and menu area. For more
detailed analysis, inspect startup, event dispatch, menu drawing, screen
refresh, SHIFT+EXIT saving/handoff, and fresh-launch initialization in the
CG42 and Free42 code. Correlate likely code paths with the measured spans;
do not infer exact redraw cost from the video alone. Keep emulator and
hardware observations distinct.

These observations were recorded before v0.3.7 packaging.

## Next work

### Restore the last open menu on launch

When CG42 reopens after a successful SHIFT+EXIT, restore the last open
menu and page, whether it belongs to Free42 or CG42.

### Future Free42 compatibility: NSTK

Implement Free42's NSTK (N Stack) behavior, which CG42 does not currently
support. This is a future enhancement tracked in the
[compatibility roadmap](doc/free42-functionality-roadmap.md).

## Project conventions

CG42 is a Free42-based RPN calculator for the Casio fx-CG50. Preserve
Free42 calculation and programming semantics where practical. Use the
CG50's printed legends, physical softkeys, and larger display where they
improve usability. Record implemented deviations from Free42 in the
[README deviation register](README).

Read [AGENTS.md](AGENTS.md) for build, verification, and documentation
instructions. Report emulator and physical hardware results separately.
