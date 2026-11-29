# CG42 flags and storage registers

CG42 uses the Free42 3.5.4 binary core. The flag numbers and register
operations below follow that core. The key sequences use CG42's keypad.

## Flags

Open **MENU → F3 (FLAGS)**. Select a command with **F1–F6**, then enter
a two-digit flag number from `00` to `99`.

| Softkey | Command | Effect |
| --- | --- | --- |
| F1 | SF | Set the flag. |
| F2 | CF | Clear the flag. |
| F3 | FS? | Test whether the flag is set. |
| F4 | FC? | Test whether the flag is clear. |
| F5 | FS?C | Test whether the flag is set, then clear it. |
| F6 | FC?C | Test whether the flag is clear, then clear it. |

A test shows **Yes** or **No** at the stack. In a running program, a
true test executes the next instruction and a false test skips it.
For example, **SF 01 → FS? 01** gives **Yes**. After **CF 01**,
the same test gives **No**.

- **00–35 and 81–99** accept direct set and clear operations. Use
  **00–10** or **81–99** for general program logic. **14, 17–20, and
  32** have no defined CG42 behavior.
- **36–80** can be tested with FS? and FC?. Direct changes with SF,
  CF, FS?C, and FC?C give **Restricted Operation**. Use the native
  mode commands to change settings where applicable.
- **RCLFLAG** packs the flag settings into a complex value. **STOFLAG**
  restores settings from that value. For a partial restore, put the
  saved value in Y and the range `first.last` in X, for example
  `28.29`. STOFLAG excludes virtual status flags and flag 80.
  Select **4STK** or **NSTK** to change the stack mode.

### Writable flags with assigned meanings

| Flag | Meaning |
| --- | --- |
| 11 | Free42's auto-execute flag. CG42's Casio launch and wake paths do not run Free42's auto-execute hook. |
| 12–13, 15–16, 21 | Double-width printing, lowercase printing, trace and normal print modes, and printer enable. CG42 has no print output. |
| 22–23 | Numeric and ALPHA data entry indicators, useful after a program input prompt. |
| 24 | Ignore range errors where the command supports it. Overflow can be limited to the largest representable magnitude. |
| 25 | Ignore the next eligible error and clear the flag when that error occurs. |
| 26 | Enables audio in the core. CG42's audio callback produces no sound. |
| 27 | Opens or closes CUSTOM. This flag reflects the native menu state. |
| 28–29 | Decimal point when 28 is set, decimal comma when clear. Flag 29 enables thousands separators. |
| 30 | Disable stack lift. Its state also changes as calculator commands execute. |
| 31 | DMY when set, MDY when clear, provided flag 67 is clear. Prefer the DMY, MDY, and YMD commands for mode changes. |
| 33 | Programmable-menu state flag. A normal key can clear it. Set it explicitly in a program if needed. |
| 34–35 | AGRAPH pixel operation. The two bits select OR, replace, clear, or XOR in that order. |

### Read-only flags in the FLAGS menu

| Flag | Meaning or setting |
| --- | --- |
| 36–39 | Display precision bits, from most significant to least significant. |
| 40–41 | Display mode. Both clear is SCI, 40 alone is FIX, 41 alone is ENG, and both set is ALL. |
| 42–43 | GRAD and RAD. Both clear is DEG. |
| 44–49 | Continuous-on setting, SOLVE active, INTEG active, variable menu active, ALPHA active, and low battery. Flag 44 reflects the core setting. CG42 currently reports flag 49 clear. |
| 50–54 | Message, two-line message, program mode, INPUT pending, and reserved. |
| 55 | Printer-present setting in the core. CG42 has no printer destination. |
| 56–60 | Linear, logarithmic, exponential, and power curve fits, then ALLΣ versus LINΣ. |
| 61–63 | Invalid-data indicators for logarithmic, exponential, and power fits. |
| 64–66 | Native shifted key event, matrix editor active, and matrix grow mode. Flag 64 describes events passed to Free42, including shifted menu actions. CG42 handles its physical SHIFT indicator separately. |
| 67 | YMD date mode. When set, it takes precedence over flag 31. |
| 68–71 | BASE mode bits, from least significant to most significant. The combined values are 0 for decimal, 1 for binary, 7 for octal, and 15 for hexadecimal. |
| 72–75 | Local alphabetic labels, polar complex mode, real-only results, and programmable menu active. |
| 76–79 | Matrix edge wrap, matrix end wrap, signed BASE arithmetic, and BASE overflow wrap. |
| 80 | Dynamic stack mode. Test with FS? or FC?, and select with NSTK or 4STK. |

## Numbered storage registers

A fresh session has **25 registers, 00–24**. The Free42 variable
`REGS` holds these values in a 25×1 real matrix. The numbered bank
is separate from the X/Y/Z/T stack and LAST X. Named variables such as
`RATE` or `MATR123` are also separate from the numbered bank.

Press **SHIFT**, then the physical **→** key, to open STO. **VARS** opens RCL. Direct entry takes two digits, **00–99**,
and the register must exist. To access register 100 or above, use an
indirect operand. This is also useful for looping over data.

### Resize and access an expanded bank

1. Open **MENU → F6 (MODES) → DOWN → F1 (SIZE)**. Enter a four-digit
   register **count**, such as **0120** for registers 00–119. Press
   **EXIT** twice to leave MODES and the launcher.
2. To store 42 in register 105, enter **105** and store it in register
   **00**. Enter **42**, open **STO**, then press **. → F1 (IND) → 00**.
3. Open **RCL** and press **. → F1 (IND) → 00** to recall 42. Register
   00 still holds the pointer value 105.

The SIZE keypad prompt accepts up to **9999 registers**, so an
allocation of that size ends at index **9998**. This is the command's
entry limit. Available RAM and the type and contents of REGS determine
what can actually be allocated. A real-matrix bank with 9999 entries
uses about 88 KiB for the numeric cells and type tags, plus allocation
overhead and any strings. Avoid reserving more registers than needed.

Growing REGS preserves existing entries when allocation succeeds.
Shrinking it discards entries beyond the new size. **SIZE 0000**
removes REGS and its contents. A numbered operand outside the allocated
range, or one used while REGS is missing, gives **Size Error**.

### Types of numbered values

| REGS type | Values held in a numbered register |
| --- | --- |
| Real matrix (default) | Real numbers or strings. |
| Complex matrix | Complex numbers. Plain STO of a real number supplies an imaginary part of zero. |
| List | Any calculator value supported by the core, including numbers, strings, matrices, and lists. |

For a new list-backed bank, run **NEWLIST**, store X in the named variable
`REGS`, then run **SIZE** with the desired count. Replacing REGS this
way discards the old bank. Save or copy values you need first. Some
Free42 programs access REGS directly and assume it is a matrix. Test
those programs before switching. [Free42 register FAQ](https://thomasokken.com/free42/#faq)

### Statistics share numbered storage

Statistics use consecutive cells in REGS. The default starting
register is **11**. **LINΣ** uses six cells and **ALLΣ**, the default,
uses thirteen. With the default starting register, these ranges are
**11–16** and **11–23**. Keep ordinary data out of the active range
when using statistics. Set the start with **ΣREG**, and use **ΣREG?**
to see it. Both are on the second STAT page with **CLΣ**.

Changing SIZE does not move the statistics start. If the bank is too
small, expand it or give statistics another valid range. **CLΣ** clears
the currently configured statistics cells.

A successful **EXIT** from the stack saves the bank and the flags in
the CG42 session. RAW program files carry instructions and do not
include the current register values or flag settings. See the
[user manual](cg42-user-manual.md#9-save-and-restore-a-session).

For Free42 extensions and command behavior, see
[Free42 documentation](https://thomasokken.com/free42/#doc).
