# CG42 user manual

CG42 is a Free42-based RPN calculator for the Casio fx-CG50. It uses the CG50's printed keys and a four-register stack display. This manual describes the current build. The companion [keyboard design](cg50-keyboard-design.md) includes proposals for later versions.

## 1. Get started

This manual describes CG42 **v0.3.7-1**. In emuCasioCalc, use **File → Open** to load `CG42.g3a`. A fresh session may show **Memory Clear**. **EXIT** backs out one menu level and does nothing on the idle stack. **SHIFT → EXIT** saves and requests the Casio menu. It cancels unfinished entry before saving.

The examples use CG50 key labels. A sequence such as **SHIFT → 5** means tap and release **SHIFT**, then press **5**. The **SHIFT** indicator shows that the next key will use its secondary action. In the store and run instructions, **the → key** means the physical arrow key to the right of the comma.

![CG50 keys in emuCasioCalc](cg50-emulator-keys.png)

### First run on an fx-CG50

1. Connect the calculator to your computer and choose USB Flash on the calculator. Copy `CG42.g3a` to the top level of the mounted calculator drive. Eject the drive, disconnect the cable, and launch the add-in from the Casio main menu. Check that all four rows **T, Z, Y, X** are readable.
2. Press **2 EXE 3 +**. X should show **5**.
3. Press **SHIFT**, then **x²**. X should show approximately **2.2361** in the default format, and the SHIFT indicator should clear. Press **OPTN** and confirm the bottom labels align with **F1–F6**. Press **F1** to select **FCN**, then use **EXIT** until the stack is visible again.
4. Press **1 a b/c 3 EXE**, then **F↔D**. X should show **1/3**. Follow the [named STO/RCL example](#6-store-and-recall-values) to store and recall **42** as **RATE**.
5. Press **SHIFT → EXIT**. Confirm you return to the Casio main menu, then relaunch the add-in and check that the stack is restored and **RATE** still recalls 42.

If the add-in fails to launch or the arithmetic in step 2 gives an unexpected result, stop there and note which keys you pressed and exactly what the screen showed. A photo of the screen is useful.

## 2. Enter numbers and calculate

CG42 uses reverse Polish notation. Enter the operands first, then press the operation. **X** is the current value and **Y** is the next value down the stack. A two-operand operation uses Y and X and puts the result in X.

| To calculate | Press | Result |
|---|---|---|
| 2 + 3 | **2**, **EXE**, **3**, **+** | 5 |
| 8 − 3 | **8**, **EXE**, **3**, **−** | 5 |
| 20 ÷ 4 | **2**, **0**, **EXE**, **4**, **÷** | 5 |
| 2 × 10³ | **2**, **×10^**, **3**, **EXE** | 2000 |

The stack appears from top to bottom as **T, Z, Y, X**. **EXE** accepts the entered number and duplicates it on the stack so you can type the next operand. An operation such as addition also accepts any number you are still typing. While entering a number, **DEL** removes the last character and **(−)** changes the sign. After you enter an exponent, **(−)** changes the exponent sign. **AC/ON** clears X.

| Stack action | Key |
|---|---|
| Exchange X and Y | **(** |
| Roll down | **)** |
| Roll up | **,** |
| Recall LAST X | **SHIFT**, then **EXE** |

LAST X recalls the previous X operand for operations that save it. After **2 EXE 3 +**, the answer is **5** and LAST X recalls **3**. The printed **Ans** shortcut is unassigned in this build.

## 3. Scientific functions and angle units

| Key | Plain press | After SHIFT |
|---|---|---|
| **x²** | Square X | Square root of X |
| **^** | Y raised to X | Xth root of Y |
| **log** | Base-10 logarithm | 10 raised to X |
| **ln** | Natural logarithm | e raised to X |
| **sin**, **cos**, **tan** | Trigonometric functions | Inverse trigonometric functions |
| **(** | Exchange X and Y | Cube root of X |
| **)** | Roll down | Reciprocal of X |
| **×10^** | Exponent entry | Push π |
| **0** | Digit zero | Push the complex value i |

For an nth root, put the radicand in Y and the degree in X. For example, **2 7 EXE 3 SHIFT ^** gives **3**. The nth-root command accepts real operands. A negative radicand requires an odd integer degree. Cube root also accepts negative real values.

To change the angle unit, press **SHIFT**, then **X,T (ang)**. Choose **F1** for degrees, **F2** for radians, or **F3** for gradians. The selector stays open after a choice. Press **EXIT** to close it. The current unit is shown above the stack and applies to trig and inverse trig. For example, select **DEG**, then press **3 0 sin** to get **0.5**.

## 4. Menus and number format

| Open | Key |
|---|---|
| CATALOG, for browsing functions and objects | **OPTN** or **SHIFT**, then **4 (CATLG)** |
| Free42 menu launcher | **MENU** |
| Display format | **SHIFT**, then **5 (FRMT)** |
| CLEAR | **SHIFT**, then **DEL** |

Read the labels along the bottom and press the corresponding **F1–F6**
key. Multi-page menus show the current page and total at the upper
right, for example **UP/DOWN 2/4**. Use the indicated keys to change
pages and **EXIT** to back out. Matrix and list editors show
**SHIFT+UP/DOWN** when their arrows are used to move the cursor.

Scientific keys and their shifted functions work while calculator
menus are open. For example, **LOG** calculates a logarithm and **F4**
selects the fourth softkey. ALPHA and active argument prompts keep
their text and argument entry behavior.

Calculator softkeys and page indicators use Free42's compact
HP-style font. Setup, Clock, and Programs use the add-in's system font.

The stack keys **(**, **)**, and **,** also work while a calculator
menu is visible. They leave the menu open.

The **MENU** launcher offers these softkeys. Use **UP/DOWN** to switch
pages and **EXIT** to dismiss the launcher. You can also open it from the
program listing. From the stack, you can type, edit, and accept a number
while any launcher page remains open.

| Page | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| 1 | STAT | PROB | FLAGS | BASE | CONV | MODES |
| 2 | [TIME](#time-menu) | PGM.FCN | CUSTOM | SOLVE | INTEG | ASSIGN |
| 3 | [CPLX](#complex-numbers) | [UNITS](#units) | | | | |


After you run an ordinary softkey command, its menu stays open so you can
choose another command. **EXIT** backs out one level. For example,
after **MENU → STAT → CFIT**, the first **EXIT** returns to STAT,
the second returns to the launcher page, and the third returns to the
stack. The same rule applies to other menus opened through the launcher.
A menu opened directly from the stack, such as **OPTN (CATALOG)**,
returns to the stack when its top level closes. A prompt or editor
handles its own **EXIT** action before returning to a parent menu.
For example, **OPTN** replaces PROB with CATALOG, so closing CATALOG
returns to the stack. Over STAT, CATALOG opens on top, so closing it
reveals STAT again.

To clear accumulated statistics, open **MENU → F1 (STAT) → DOWN**
and press **F3 (CLΣ)**. This clears the configured statistics registers
immediately and leaves STAT on page 2.

**SHIFT+DEL** opens Free42’s CLEAR menu. The CG50 prints **UNDO** on this key. Opening CLEAR leaves stored values intact. Use **UP/DOWN** to page, **F1–F6** to choose an action, or **EXIT** to leave the menu. Free42 prompts for confirmation where required.

In the format menu, **FIX** sets a fixed number of decimal places, **SCI** uses scientific notation, **ENG** uses engineering notation, and **ALL** displays available digits up to the display's capacity. To display two decimal places, press **SHIFT 5**, select **FIX** with **F1**, then enter **0 2**. Formatting changes what you see on screen. Calculations use the stored value.

### Complex numbers

Press **MENU → UP → F1 (CPLX)**. From the first launcher page,
**UP** wraps directly to page 3. Use **UP/DOWN** to change pages
within CPLX.

| Page | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| 1 | COMPLEX | RE | IM | →REC | →POL | ARG |
| 2 | ABS | CONJ | RECT | POLAR | | |

In **RECT** mode, enter **3 EXE 4**, then press **F1 (COMPLEX)** on
page 1 to combine Y and X into `3 + 4i`. Press **COMPLEX** again to
split a complex X into two real stack values. In **POLAR** mode,
COMPLEX takes or returns magnitude and angle instead. Angle operations
use the current degree, radian, or grad setting.

**RE** and **IM** extract components, **ARG** gives the phase,
**ABS** gives the magnitude, and **CONJ** conjugates the value.
**→REC** and **→POL** convert coordinate values. **RECT** and
**POLAR** select how complex numbers are displayed and how COMPLEX
interprets pairs. CPLX stays open during ordinary calculations, and
**EXIT** returns to launcher page 3.

## 5. Fractions

### Enter a simple fraction

Press **a b/c**. Type the numerator, press **RIGHT**, type the denominator, and press **EXE** to put the result in X. If you are already typing an integer that fits, **a b/c** uses it as the numerator and moves directly to the denominator. For example, **1 a b/c 3 EXE** enters one third.

### Enter a mixed number

Press **SHIFT**, then **a b/c**. Enter the whole part, numerator, and denominator, using **RIGHT** between fields. For example, **SHIFT a b/c 2 RIGHT 1 RIGHT 3 EXE** enters two and one third.

**LEFT/RIGHT** move between fields. **DEL** removes a digit and **(−)** toggles the sign of the whole fraction. The whole part and numerator can each have up to six digits, and the denominator up to four. If the denominator is zero, correct it before pressing **EXE** again. **EXIT** cancels the fraction editor and restores the previous display, including any number you were typing.

### Show a fraction

Press **F↔D** to toggle X between its native display and a fraction. Press **SHIFT**, then **F↔D (frac)** to request an improper fraction. For example, two and one third can be shown as **2 1/3** or **7/3**. The fraction view ends when X changes. A tilde (**~**) marks a reconstructed approximation. If there is no close fraction with a denominator of **9999** or less, or X is complex, CG42 keeps the native display.

Fraction entry stores an ordinary binary real, so calculations use Free42's floating-point arithmetic. Changing the fraction display never changes the stored value.

## 6. Store and recall values

See the [flags and storage register reference](cg42-flags-and-registers.md)
for flag numbers, SIZE, and indirect access to registers above 99.

**SHIFT**, then **the → key** opens STO. **VARS** opens RCL.

- **Numbered register:** To store 7 in register 01, press **7**, **SHIFT**, **the → key**, **0**, **1**. Then press **AC/ON**, **VARS**, **0**, **1** to clear X and recall 7.
- **Named variable:** To store 42 under **RATE**, enter **42**, open STO, and press **ALPHA** at the empty prompt. Type the red letters **R A T E** by pressing the physical keys **6**, **X,T**, **÷**, **cos**. Press **EXE** to store. After clearing X, press **VARS**, **ALPHA**, the same name, and **EXE** to recall 42. A name already offered as a softkey can be selected directly from the prompt.

When **ALPHA** is visible, the printed red letters type into the name. Use **DEL** to edit and **EXIT** to cancel. Tap **ALPHA** again at an empty name prompt to return to numbered entry. Ordinary STO/RCL prompts use the same printed-letter layer as XEQ and program labels.

## 7. Execute a command or program

Press **X,T** to open Free42's **XEQ** prompt. Enter a numeric label or
choose an offered program with a softkey. To type a command or named label,
press **ALPHA**, enter the name with the printed red keys, then press
**EXE**. **DEL** edits and **EXIT** backs out. Free42 resolves the name
and opens any further argument prompt the command needs.

You can also press **X,T** while a CG42 menu is open. XEQ temporarily
takes over the softkeys so you can choose a program or type its name.
**EXIT** cancels the prompt and returns to the same menu page. After
execution, the page returns unless the command opened another menu or
editor.

For example, enter **9 EXE**, then press **X,T**, **ALPHA**, the red
letters **S Q R T** (physical **×**, **5**, **6**, **÷**), and **EXE**.
X shows **3**. **SHIFT+X,T** still opens the angle selector.

In program mode, use **XEQ** to insert a command or a call. To start a
separate program, open **MENU → DOWN → F2 (PGM.FCN)**. On the first
page, press **SHIFT → F6**, then press the decimal key twice at the
**GTO** prompt. This executes **GTO ..** and takes you to line 00 of
an empty program at the end of program memory.

To name the new program, enter **LBL** through XEQ, press **ALPHA**
at the LBL prompt, type the label, then press **EXE**. For a numeric
label, enter its digits at the LBL prompt.

**ISG** and **DSE** take a loop counter as their operand. At the
prompt, enter a numbered register or press **ALPHA** to type a named
counter such as `COUNT`, then press **EXE**. The operand names the
counter. Use a separate **GTO** instruction for the branch target.

Program mode shows up to five lines at once. The selected line is
marked with an arrow, and softkeys stay along the bottom. Live number
and text entry, command prompts, and messages use the native display.

With the program listing visible, press **UP** or **DOWN** to highlight
the previous or next line. Browsing leaves the stack and program
instructions intact. **DOWN** from the end marker wraps to line 00, and
**UP** from line 00 wraps to the end marker. With a pageable menu
open, plain arrows page the menu and **SHIFT+UP/DOWN** browse the
program. Plain arrows browse when the open menu has no pages. Each press moves one line, and
holding an arrow has no repeat action. **LEFT/RIGHT** remain available
for other editors, including the fraction fields.

From the stack, **ALPHA** opens Free42's alpha register. Type with the
printed red keys and press **ALPHA** again to close it. In program mode
the same key opens Free42's text entry for a program line.

To mix letters and digits, press **SHIFT → ALPHA** while ALPHA is
active. The top of the screen shows **ALPHA 123**. The physical
**0–9** keys now type digits, and the other letter keys still use
their red legends. Press **SHIFT → ALPHA** again to return the digit
keys to their red-letter assignments. A new ALPHA entry starts in
letter mode.

For example, type the red letters **M A T R** with **7**, **X,T**,
**÷**, and **6**. Press **SHIFT → ALPHA**, then **1 2 3** to enter
`MATR123`. This works in the ALPHA register, in quoted program lines,
and in name prompts that accept CG42's ALPHA layer, such as STO, RCL,
XEQ, and LBL. In a name prompt, press **EXE** to accept the name.
Free42's normal name and text length limits apply.

From the main ALPHA page, press **DOWN** to reach the dedicated symbol
groups. **F1–F6** open brackets, arrows, comparisons, **MATH**,
**PUNC**, and **MISC**, respectively. Use **UP/DOWN** to page within a
group when a page indicator appears. Selecting a symbol returns to the
main symbols page.

- For a period, press **DOWN → F5 (PUNC) → F6** from the main ALPHA
  page. PUNC also contains comma, semicolon, colon, and other punctuation.
- **MISC** contains characters such as `$`, `#`, `/`, and the double
  quote on **F6**. The physical decimal key types a space in ALPHA.

A **PSE** instruction pauses a running program for about one second and
then continues. Press **R/S** (the physical **→** key) or **EXIT** during
the pause to stop the program.

Run **DATE** or **TIME** through **XEQ** to read the calculator's clock.
Each command displays the reading and pushes its numeric value to X. In
emuCasioCalc, these commands use the emulator's clock.

### UNITS

From the decimal stack, type a number and press **MENU → UP → F2
(UNITS)**. Use **UP/DOWN** to switch category pages.

| Page | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| 1 | LENG | AREA | VOL | MASS | TIME | SPEED |
| 2 | ACCEL | FORCE | PRESS | ENRGY | POWER | TORQ |
| 3 | TEMP | ANGLE | FREQ | DENS | DATA | FUEL |

Open a category. F1 on the first unit page is the SI reference unit where one applies. SI multiples and submultiples come next where available, then other metric or conventional units, then customary units. DATA opens TRANS and STOR groups. TRANS uses bit/s as its reference, while STOR uses bit.

The first unit key you press labels X. Each following unit key
converts X immediately and becomes the source for the next conversion.
Use **UP/DOWN** to page through units. The X-unit label stays visible
across pages. From a single-quantity category, **EXIT** goes back to
the same category page and clears the unit label. **EXIT** from the
category list returns to the MENU launcher.

- **Length.** With 5 in X, open **LENG** and press **F1 (m) → DOWN →
  F5 (yd)**. In FIX 4, X shows approximately 5.4681 yd.
- **Volume.** With 1 in X, open **VOL** and press **DOWN → F5 (galUS) →
  UP → F6 (L)** for 3.785411784 L. Page 2 **F6 (galUK)** selects the
  Imperial gallon, which is 4.54609 L. The US and Imperial quarts,
  pints and fluid ounces use the corresponding US and UK labels.
- **Temperature.** With 32 in X, open **TEMP** on category page 3 and
  press **F3 (degF) → F1 (K)** for 273.15 K. The lowest accepted values
  are −273.15 °C, −459.67 °F, 0 K and 0 °R. A lower value displays
  **Invalid Data** and leaves X as entered.
- **Angle.** With 180 in X, open **ANGLE** on category page 3 and press
  **F2 (deg) → F1 (rad)** for π rad. The active DEG, RAD or GRAD mode
  stays in effect for trigonometric functions.
- **Data.** With 1 in X, open **DATA** on category page 3 and press
  **DOWN → F5 (KiB) → UP → F5 (B)** for 1024 bytes. Page 1 **F6 (kB)**
  selects the decimal kilobyte of 1000 bytes.

The following labels are in softkey order. The **→** symbol separates unit pages. On the display, `u` means micro,
`Ang` means ångström, and the power marker indicates squared or cubed units.

| Category | Unit pages in F1–F6 order |
|---|---|
| LENG | m, nm, um, mm, cm, dm → km, Ang, in, ft, yd, mi → nmi, mil |
| AREA | m², mm², cm², km², ha, in² → ft², yd², mi², acre |
| VOL | m³, mm³, cm³, uL, mL, L → hL, in³, ft³, yd³, galUS, galUK → qtUS, qtUK, ptUS, ptUK, ozUS, ozUK |
| MASS | kg, ug, mg, g, t, ct → oz, lb, st, tonUS, tonUK, ozt → gr |
| TIME | s, ns, us, ms, min, h → d, wk |
| SPEED | m/s, cm/s, km/h, ft/s, ft/min, mph → kn |
| ACCEL | m/s², cm/s², Gal, g0, ft/s² |
| FORCE | N, mN, kN, MN, dyn, kgf → lbf, ozf, pdl |
| PRESS | Pa, hPa, kPa, MPa, GPa, mbar → bar, atm, Torr, mmHg, inHg, psi → ksi |
| ENRGY | J, mJ, kJ, MJ, GJ, Wh → kWh, MWh, cal, kcal, eV, keV → MeV, erg, BTU, ft-lbf |
| POWER | W, uW, mW, kW, MW, GW → PS, hp, BTU/h, ft-lbf/s |
| TORQ | N-m, mN-m, kN-m, kgf-m, lbf-ft, lbf-in → ozf-in |
| TEMP | K, degC, degF, degR |
| ANGLE | rad, deg, arcmin, arcsec, grad, rev |
| FREQ | Hz, mHz, kHz, MHz, GHz, THz → rps, rpm |
| DENS | kg/m³, g/cm³, g/L, kg/L, g/mL, lb/ft³ → lb/in³, lb/galUS, lb/galUK |
| DATA | Select TRANS or STOR |
| FUEL | km/L, L/100km, mpgUS, mpgUK |

DATA opens two groups. Select **TRANS** for transfer rates or **STOR**
for storage sizes. In either group, select a source unit, then select a
target unit to convert X. **EXIT** from a unit list clears the source and
returns to the group selector. A second **EXIT** returns to the category
list.

| Group | Units in F1–F6 order |
|---|---|
| TRANS | bps, kbps, Mbps, Gbps, Tbps |
| STOR | bit, kbit, Mbit, Gbit, B, kB → MB, GB, TB, PB, KiB, MiB → GiB, TiB, PiB |

With 1 in X, select **DATA → TRANS → F4 (Gbps) → F2 (kbps)** for
1,000,000 kbps. In **STOR**, 1 MB equals 8,000 kbit and 1 MiB equals
1.048576 MB. TRANS uses decimal rate prefixes. STOR includes both
decimal byte sizes and binary IEC sizes.

### Fuel consumption

Select **FUEL** on category page 3. The four units are **km/L**,
**L/100km**, **mpgUS**, and **mpgUK**. The mpg labels distinguish the US
and Imperial gallons. Select a source unit, then a target unit to convert
X. Fuel values must be positive. Zero and negative inputs display
**Invalid Data** and remain unchanged.

With 10 in X, select **FUEL → F1 (km/L) → F2 (L/100km)** for 10 L/100km.
With 1 in X, select **FUEL → F3 (mpgUS) → F4 (mpgUK)** for approximately
1.20095 mpgUK. EXIT returns to the category list.

The conventional mmHg and inHg factors use seven significant digits
from NIST. BTU is the International Table unit, cal
is thermochemical, hp is mechanical horsepower, and PS is metric
horsepower. [NIST conversion factors](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b8) · [SI definitions](https://www.bipm.org/en/publications/si-brochure) · [IEC binary prefixes](https://pml.nist.gov/cuu/Units/binary.html) · [UK capacity definitions](https://www.legislation.gov.uk/ukpga/1985/72/schedule/1)

Successive conversions can accumulate rounding error. Typing a new number
clears the unit label. A successful conversion saves the previous X in
LAST X, including when you select the current unit again. Arithmetic,
RCL and stack operations leave UNITS and run on the same keypress.
UNITS is interactive. Stack values and saved variables are ordinary numbers.

### TIME menu

From the stack, press **MENU → DOWN → F1 (TIME)**. Press **UP** or
**DOWN** to switch between the two pages.

| Page | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | DATE | DATE+ | DDAYS | DOW | TIME |
| 2 | →HR | →HMS | HMS+ | HMS− | |

You can enter and edit operands with either TIME page open. Use **EXE**
between two operands. The four arithmetic keys and **AC/ON** work on
the stack while the menu stays visible. Selecting a command runs it and keeps the
current page visible. **EXIT** backs out to the launcher and leaves any entered values on the
stack. The conversion **→HR** changes hours, minutes, and seconds
to decimal hours. For example, enter **1.30** and choose **→HR** to get
**1.5**. Choose **→HMS** to convert it back.

### Set the calculator clock

From the normal stack display, press **SHIFT → MENU (SETUP)**, then **F1 (Clock)**.
Use **LEFT/RIGHT** to move between digits and **0–9** to replace the
highlighted digit. The editor uses **YYYY-MM-DD HH:MM:SS** with a
24-hour clock. Press **EXE** to set the clock or **EXIT** to cancel.
Run **DATE** or **TIME** to check the result.

This sets the shared fx-CG50 hardware clock. Other add-ins that read
it will see the change. CG42 reads the clock afresh after relaunch.
If the clock loses power and resets, set it again. emuCasioCalc's
standard build reads the host clock and ignores attempts to set it.

### Change the date format

From the stack, press **X,T**, then **ALPHA**. Type one of these command
names with the printed red letters and press **EXE**.

| Format | Command | Physical keys for the letters | Example from DATE |
|---|---|---|---|
| Day–month–year | **DMY** | **sin**, **7**, **−** | **06.05.2026 WED** |
| Month–day–year | **MDY** | **7**, **sin**, **−** | **05/06/2026 WED** |

Use the subtraction key **−** for red **Y**. Run **DATE** again to see
the selected format. Date calculations also interpret numeric date
arguments in the selected order. **SHIFT → EXIT** saves the preference
with the session.

## 8. Program menus, matrices, and lists

### PGM.FCN and CUSTOM

From the stack or program listing, press **MENU → DOWN → F2** for
**PGM.FCN**. Use **UP/DOWN** to page through commands such as **LBL**,
**RTN**, **PSE**, and **MVAR**. In program mode a softkey inserts the
command or opens its argument prompt. On the first page, **F6**
shows **XEQ**. **SHIFT+F6** opens **GTO**. The softkey row shows the
unshifted labels only.

**GTO** also appears in the native **FCN** catalog between **GROW**
and **HEXM**. To open its prompt directly, press **X,T → ALPHA**,
type **G T O** with the physical **fraction**, **÷**, and **9** keys,
then press **EXE**.

Press **MENU → DOWN → F3** to open **CUSTOM**. From the stack, the
launcher stays visible until you release **F3**. To add a shortcut, use
**MENU → DOWN → F6 (ASSIGN)** from the stack. Pick a command or program
from CATALOG, or press **ALPHA**, type its name, then **EXE**. Choose
a destination on the CUSTOM pages using **F1–F6** for a regular slot or
**SHIFT+F1–F6** for a shifted slot. For example, assign **SQRT** to F1,
enter **9**, and press that CUSTOM key to get **3**.

### Mat and List

**SHIFT+2 (Mat)** opens Free42's matrix menu. Enter row and column
counts in Y and X, then choose **NEW** to create a matrix. For example,
**2 EXE 2 SHIFT 2 F1** creates a 2×2 matrix. With a matrix in X, choose
**EDIT**. Press the physical arrows to move between cells. Moving
commits the current cell's value through Free42's editor. Use
**SHIFT+UP/DOWN** to change editor softkey pages.

**SHIFT+1 (List)** opens the list operations in Free42's STR catalog.
The first page reached by this shortcut offers **NEWLIST**, **APPEND**,
and **EXTEND**. The next page offers **→LIST** and **LIST→**. For
example, **1 EXE 2 EXE 2 SHIFT 1 DOWN F1** builds a two-element list.
Run **EDIT** through XEQ with the list in X. **UP/DOWN** move between
elements, and **LEFT/RIGHT** use Free42's list navigation for nested
objects. You can also use XEQ **EDITN** to edit an existing named matrix
or list. Press **ALPHA** for typed names when the prompt shows a catalog.

### SOLVE and INTEG

Press **MENU → DOWN → F4 (SOLVE)** or **F5 (INTEG)** from the stack.
Choose a program with an **MVAR** declaration. Its variables appear on
the softkeys. In SOLVE, enter an initial guess and press the variable
key to store it. Enter a second guess the same way, then press the
variable key again to solve. In INTEG, select the integration variable,
enter the lower and upper limits using **LLIM** and **ULIM**, then
press the integration softkey **F6**.

For a test, enter a program consisting of **LBL "ROOT"**, **MVAR "XX"**,
**RCL "XX"**, **X²**, **4**, **−**, **RTN**. In SOLVE, select ROOT and use
guesses **1** and **3** for XX. The result is **2**. In INTEG, select ROOT
and XX, then use limits **0** and **1**. The integral is approximately
**−3.6667**.

## 9. Save and restore a session

CG42 maintains **one calculator session**. There is no in-app
**Save As**, state-file picker, or Free42 desktop state import. Use
[RAW transfer](#10-transfer-programs-with-free42) to import and export
programs. RAW transfers carry program instructions.

From the ordinary stack or an eligible nested menu, press **SHIFT**, then
**EXIT** to save the stack, registers, named variables, programs, and
Free42 settings, then request the Casio menu. Every successful exit saves the session.
SHIFT+EXIT closes any open
Free42 or CG42 menu before saving. Whenever CG42 starts or restarts,
including after **SHIFT → EXIT**, it opens at the main screen with all
menus closed. Any unfinished numeric, Alpha, fraction, or command entry is
cancelled before saving. Programs,
paused programs, INPUT prompts, and active matrix or list editors must
be stopped or closed first.

Plain **EXIT** backs out one level at a time. From the idle stack it does
nothing and creates no save. Use it to close nested menus, then use
**SHIFT → EXIT** when you are ready to commit the session and leave.

The session files live in the root of calculator storage:

| File | Purpose |
| --- | --- |
| `CG42.sav` | The current saved session. Both **SHIFT → EXIT** and **SHIFT → AC/ON** update this file after a successful save. |
| `CG42.bak` | The previous good save, used automatically if the main save cannot be loaded. |
| `CG42.tmp` | A staging file used during a save. The loader skips it. |

Every time you open CG42 from the Casio menu, CG42 tries `CG42.sav`
first and then `CG42.bak`, even if Casio kept the add-in loaded.
**Restored previous session** means the backup was used. With no save
files CG42 starts fresh. If files are present but neither can be loaded,
CG42 reports **Saved session unavailable** and starts fresh.

If saving fails, CG42 stays open and displays the failed save step.
Use **SHIFT → EXIT** again to retry. Closing the emulator directly can
lose changes since the last successful save. The emulator stores
these files under `storage/fls0/` in its working directory.

### Turn the calculator off and on

Press **SHIFT → AC/ON (OFF)** to save your session and suspend CG42.
The same entry and editor rules apply as for **SHIFT → EXIT**. If saving
fails, CG42 stays open and displays the reason. Press **AC/ON** to wake
with the saved stack intact. If Casio starts the add-in again, CG42 loads
the saved session. Use **SHIFT → EXIT** to return to the Casio menu,
including after extended standby.

Plain **AC/ON** while CG42 is awake clears X. A program that reaches
**OFF** stops and leaves CG42 open.

## 10. Transfer programs with Free42

From the normal stack display, press **SHIFT → MENU (SETUP) → F2
(Programs)**. Opening Import or saving an export creates the
`CG42PROG` folder in the root of the calculator's storage memory.
Use the Casio USB flash drive connection to copy files between that
folder and your computer. Disconnect USB storage before using CG42.

**Import.** Export one or more programs as a `.raw` file in Free42
and copy it into `CG42PROG`. In Programs, press **F1 (Import)**,
select the file with **UP/DOWN**, and press **EXE**. Confirm again
with **EXE** to append its programs. The file extension is
case-insensitive. If a global label already exists or appears twice
in the file, **EXE** keeps the import and **EXIT** undoes it. Free42's
lookup uses the last occurrence of a duplicate global label. CG42
restores the original session if the import is incomplete. Press
**EXIT** twice from Programs to return to the stack. Press
**SHIFT → EXIT** to save your calculator session and leave.

**Export.** In Programs, press **F2 (Export)**. Select one program
with **UP/DOWN**, then press **EXE**. The initial filename comes from
the first global label or defaults to `PROGRAM`. Press **EXE** to
accept it. The first typed character replaces the suggestion. Use
the printed **A–Z** keys for letters, **ALPHA** to switch between
letters and digits, and **DEL** to erase. Names use up to eight
letters or digits plus `.raw`. CG42 asks before replacing an
existing file. Copy the resulting `.raw` file to your computer and
import it in Free42 using its program import option.

RAW files carry program instructions. Session data such as variables,
registers, the stack, and CUSTOM assignments stays in the calculator
session. If a program calls other programs or expects particular
variables, transfer or recreate those separately. CG42 checks for
complete program boundaries and readable instructions. RAW has no
checksum to detect every change in otherwise valid program bytes.

If CG42 reports a leftover recovery file after an interrupted or
failed transfer, copy it to your computer before clearing it.
`IMPORT.BAK` is the pre-import CG42 session. For manual recovery over
USB, leave CG42 and back up your current `CG42.sav`. Copy `IMPORT.BAK` to
`CG42.sav` in the storage root. `EXPORT.BAK` contains the previous
contents of the export destination. Copy it back to its original
filename if needed. These backup files are reserved for transfers.

## 11. Current scope

- **SHIFT+VARS** toggles Free42 program mode, and the plain **→** key is **R/S**. See the XEQ section for entering and running named programs.
- **SHIFT+MENU** opens Setup from the normal stack display, with Clock and Programs.
- CG42 uses the Free42 3.5.4 binary core. For build instructions, source references, and recorded CG50 deviations, see the [CG42 deviation register and build instructions](../README).
