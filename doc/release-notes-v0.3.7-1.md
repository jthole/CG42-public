# CG42 v0.3.7-1

Interim release for the Casio fx-CG50. The calculator reports add-in
version `00.03.0011`.

- **SHIFT → AC/ON** saves the session and suspends CG42. Press **AC/ON**
  to wake with the stack intact. If saving fails, CG42 stays open.
- **SHIFT → EXIT** saves and returns to the Casio main menu. This release
  addresses the first menu handoff after long standby using a Casio OS
  call suggested by GitHub user `fxprgm` for C47.
- Existing saves and Free42 RAW programs remain compatible. Programmable
  **OFF** still stops the program and leaves CG42 open.

Back up your session files and the `CG42PROG` folder before replacing
`CG42.g3a` in the calculator storage root.

## Verification

The preceding candidate passed standby and resume after about one minute
and 4 hours 7 minutes on an fx-CG50 running Casio OS 3.81. The first
SHIFT → EXIT after the long trial opened the Casio menu, and a later
save and relaunch preserved the updated stack. The interim rebuild
includes subsequent code cleanup and passed the user’s long standby and
resume retest on the fx-CG50.
emuCasioCalc checked session handling on the candidate and cannot model
the Casio OS standby fix.
