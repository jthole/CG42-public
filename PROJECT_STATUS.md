# CG42 project status

**v0.3.7** (add-in version `00.03.0007`) is published in
[jthole/CG42-public](https://github.com/jthole/CG42-public/releases/tag/v0.3.7).
Commit `cb2474c` is on `main` and `dev`. The `dev` branch is the starting
point for the next stable release. See the
[v0.3.7 release notes](doc/release-notes-v0.3.7.md).

## v0.3.7 verification

The release binary was built on 2026-12-03. Its SHA-256 is
`208af3d669ec1fbc4a75ab2bb2ddbfe892484e6b072f95820a6d520a959646ed`.
A clean rebuild from the corresponding source reproduced the executable
payload byte for byte. The release includes only `CG42.g3a`. Internal
side-by-side add-ins and build sources are excluded from the release.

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

## GitHub publishing notes

GitHub publishing to `jthole/CG42-public` succeeded under the Sol model.
The Luna model encountered `EROFS` while creating `.git/index.lock` in the
sandbox. Outside the sandbox, the repository root filesystem was writable
and staging and pushing succeeded.

## Interim release v0.3.7-1

See [release notes](doc/release-notes-v0.3.7-1.md).

### Standby candidate

Candidate `00.03.0011` saves the session before
**SHIFT → AC/ON** suspends from inside CG42. It applies the fix suggested
by GitHub user `fxprgm` for C47. CG42 calls Casio OS syscall `0x1834`
before the timer handoff used by **SHIFT → EXIT**. Tested binary SHA-256:
`fc84b19733bcd70ac2b0a1acf9bc4be278a47b971322d8061feb0480e4a3f241`.

- **Physical fx-CG50, Casio OS v3.81.** On 2026-12-04, the user confirmed
  successful suspend and resume after about one minute and after more than
  120 minutes. The long trial ran from 10:16 to 14:23 local time, about
  4 hours 7 minutes. **AC/ON** returned to CG42 with `2, 3, 4, 4` on the
  stack. The first **SHIFT → EXIT** opened the Casio main menu and the user
  relaunched CG42. The user then set the stack to `4, 3, 2, 2`, exited again,
  and confirmed those values on the next launch. Hardware testing continues.
- **emuCasioCalc.** The stack matched before OFF, after simulated wake,
  and after a fresh launch. This emulator returns immediately from
  PowerOff and does not implement `0x1834`.

After the hardware trials, the menu handoff was simplified by removing
unused trace data. The local `CG42.g3a` was rebuilt with the same version
and has SHA-256
`e4abe564917b8db07aad9e8ea38b895aed81006339dc0cdca8a4f0a2edc42956`.
The user retested long standby and resume successfully on the fx-CG50.
The original candidate binary is preserved locally at `work/CG42-hardware-confirmed-00.03.0011.g3a`.

The standalone STBY-03 probe in `work/diags/gint-standby-03/` remains
available if the hardware result calls for a closer look. It compares
gint's normal handoff with CG42's timer handoff and samples the resume
flag around each attempt.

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
