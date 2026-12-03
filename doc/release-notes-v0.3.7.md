# CG42 v0.3.7

CG42 is a Free42 3.5.4-based RPN calculator for the Casio fx-CG50.

## Saving, exiting, and power

- **EXIT** backs out of the current menu or cancels an entry as appropriate.
  On the idle stack it does nothing and leaves the state file alone.
- **SHIFT → EXIT** always saves the session to `CG42.sav` before returning
  to the Casio main menu. The previous good save is kept as `CG42.bak`.
  This shortcut replaces the old quit-without-saving action. If saving
  fails, CG42 stays open so you can retry.
- **SHIFT → EXIT** cancels unfinished entry and closes open menus before
  saving. Stop running or paused programs and close active editors before
  leaving. CG42 restores the saved session and opens at the main stack.
- **Turn the calculator off and on from the Casio menu.** Use
  **SHIFT → EXIT** to save and return there, then use the Casio power
  keys. Select CG42 again after turning the calculator on. Inside CG42,
  **SHIFT → AC/ON** displays an OFF unavailable notice.

## UNITS

Open UNITS with **MENU → UP → F2** from the decimal stack.

- **FUEL** replaces **LIGHT** and converts among km/L, L/100km, US mpg,
  and UK mpg.
- **DATA → TRANS** adds bit rates from bps to Tbps. **DATA → STOR**
  contains the existing bit, byte, decimal, and binary storage units.

Existing CG42 sessions and Free42 RAW programs remain compatible.

## Install

Back up `CG42.sav`, `CG42.bak`, and the `CG42PROG` folder if present.
Copy `CG42.g3a` to the calculator storage root over USB. Disconnect
USB storage, then select **CG42** with the **RPN** icon from the Casio
main menu.

## Verification

- **Physical fx-CG50, Casio OS v3.81.** The user verified UNITS, EXIT,
  and SHIFT → EXIT on the candidate build before release packaging.
- **emuCasioCalc.** The v0.3.7 binary passed the smoke suite, RAW program
  transfer suite, and all 463 keyboard cases.

## Source and licenses

`CG42-v0.3.7-source.tar.gz` contains the CG42 source, Free42 3.5.4
core, patched gint source, dependency sources, and build instructions.
See `COPYING` and `THIRD-PARTY-NOTICES.txt` for licensing and
`SHA256SUMS` to verify the downloads.
