# CG42 keyboard and functionality design

CG42 should be usable from the CG50's printed legends and the six on-screen softkeys. Use Free42's RPN semantics as the baseline, and define a CG50-specific action where a printed Casio legend suggests something useful with different semantics.

![CG50 keyboard as shown in emuCasioCalc](cg50-emulator-keys.png)

Reference points are the screenprint, [current key map](../src/keymap.cc), [shell input and display code](../src/main.cc), and [project README](../README). **Current** means the binding exists. **Agreed** means the direction was already accepted and work remains. **Proposed** marks a new assignment for review.

## Core layout

| Physical key | Plain action | After SHIFT | Status and rationale |
|---|---|---|---|
| F1–F6 | Select the corresponding displayed menu slot | Reserved | **Current.** Leave them idle with no menu. Scientific keys never select a softkey. Keep labels aligned along the bottom edge. Ordinary command selections keep the menu visible until EXIT. |
| OPTN | CATALOG | Reserved | **Current.** Main discovery route for functions without a printed key. |
| MENU | Three-page launcher including TIME, PGM.FCN, CUSTOM, SOLVE, INTEG, ASSIGN, CPLX, and UNITS | Setup | **Current.** UP from page 1 wraps to CPLX (F1) and UNITS (F2). UNITS opens from the decimal stack and offers 18 categories across three pages. Each list starts at F1 with its SI reference unit, or bit in DATA. Page 3 F6 opens LIGHT with four photometric groups, each starting with its SI unit. EXIT from a launched menu returns to its launcher page. SETUP from the stack opens Clock (F1) and Programs (F2). |
| VARS | RCL | PRGM | **Current.** VARS is where to look up a stored variable. Shifted VARS follows the printed PRGM label. |
| → | R/S | STO | **Current.** One-press stop remains reachable with a soft menu open. The arrow cues writing a value to a destination. |
| SHIFT | Toggle the one-shot shifted layer | | **Current.** Keep the indicator visible while armed. |
| ALPHA | Toggle the printed-letter layer where text is accepted | Toggle digit entry while ALPHA is active | **Current** for STO/RCL, XEQ, GTO, LBL, MVAR, EDITN, ASSIGN, and the native ALPHA menu. |
| EXIT | Back or cancel. At the stack, save and leave | QUIT without saving from the stack | **Current.** Opening CG42 from the Casio menu reloads the last usable save after either action. |
| UP / DOWN | Browse program lines, or page a menu that supports it | Browse program lines in program mode | **Current.** Multi-page softkey menus show their page number and paging keys. Plain arrows still browse with a single-page menu open. Idle stack arrows remain unassigned. |
| LEFT / RIGHT | Move between fraction fields | Reserved | **Current / proposed.** Also move within native matrix and list editors and Set Clock. The program listing uses only UP/DOWN. |
| AC/ON | CLX | OFF unavailable | **Current.** SHIFT+AC/ON displays a notice. Leave CG42 and power off from the Casio menu. |
| DEL | Free42 backspace | CLEAR | **Current.** Use Free42’s shifted backspace shortcut. The CG50 legend reads UNDO. |
| EXE | ENTER or accept the current entry | LAST X | **Current.** In text entry, use EXE to accept the field. Reserve the printed CR action for a future multiline editor if one needs it. |
| X,T | XEQ | DEG / RAD / GRAD selector | **Current.** XEQ opens native command and program entry. An open CG42 menu yields to XEQ and returns after cancellation or ordinary execution. The shifted key opens the angle selector. |

The normal display shows **T, Z, Y, X**. LAST X is available on demand. This proposal keeps the add-in independent of Simple RPN.

## Scientific and stack keys

| Physical key | Plain action | After SHIFT | Status |
|---|---|---|---|
| x² | Square | Square root | **Current** |
| ^ | Y raised to X | Xth root of Y | **Current** |
| log, ln | Base-10 and natural logarithms | 10ˣ, eˣ | **Current** |
| sin, cos, tan | Trig in the active angle mode | Inverse trig | **Current** |
| Left parenthesis | Exchange X and Y | Cube root | **Current** |
| Right parenthesis | Roll down | Reciprocal | **Current** |
| Comma | Roll up | Reserved | **Current** |
| ×10ˣ | Exponent entry | π | **Current** |
| 0 | Digit zero | Push imaginary unit i | **Current.** ALPHA+0 types the printed Z in named STO/RCL prompts. |
| Digits, decimal, arithmetic, (−) | Enter digits, calculate, or change sign | Only the secondary actions explicitly defined here | **Current** |
| a b/c | Enter a simple fraction | Enter a mixed fraction | **Current.** A dedicated entry field matches the printed fraction keys. |
| F↔D | Toggle decimal or fraction view of X | Show X as an improper fraction | **Current.** Change presentation while retaining the same stored value. |

The existing nth-root, cube-root, and imaginary-unit shortcuts are CG50 extensions without program opcodes. The angle selector changes the native Free42 angle mode.

### Fractions adapted to RPN

- **a b/c** opens numerator and denominator fields. **SHIFT+a b/c** adds a whole-part field. Use arrows to move between fields, DEL to edit, EXE to insert one value, and EXIT to cancel. Do not consume any stack register until confirmation. Insert the result with the normal stack-lift behavior.
- Store the quotient as a Free42 binary real. Fraction entry gives a convenient input format. Subsequent arithmetic keeps the port's existing floating-point semantics.
- **F↔D** toggles the presentation of X. Use a bounded denominator and a tilde (~) approximation marker when reconstructing a fraction from a numeric result. Leave the decimal visible when no useful candidate exists or X is complex. Reset the fraction view when the current X changes. A second F↔D press returns to decimal.
- **SHIFT+F↔D** requests an improper fraction, making the printed frac action distinct from the toggle. If X already supports both forms, the default fractional view can show mixed numbers where useful.

## Other printed legends

| Yellow legend | Proposed action | Trade-off or limit |
|---|---|---|
| CATLG on 4 | **Current.** Alias for OPTN → CATALOG | Existing muscle memory and the printed shortcut can coexist. The red P belongs to ALPHA. |
| FRMT on 5 | **Current.** Free42 number-format menu for FIX, SCI, ENG, and ALL | Numeric presentation belongs here. Future add-in controls stay under SETUP. |
| List on 1 | **Current.** Open the native STR catalog on its list page | Use native list operations and EDIT or EDITN. |
| Mat on 2 | **Current.** Open Free42's matrix menu | Physical arrows navigate cells, and SHIFT+UP/DOWN page editor softkeys. |
| Ans on (−) | Reserve for possible previous-result recall | After 2 EXE 3 +, Ans would recall 5 and LAST X would recall 3. Enabling Ans requires a rule for which operations replace the saved answer and what happens on errors. |
| UNDO on DEL | Open Free42’s CLEAR menu | **Current.** Opening CLEAR leaves values intact. A clearing action must be selected separately. |
| CAPT, CLIP, PASTE on 7–9 | Reserved | There is no established capture or clipboard workflow in this add-in. |
| =, brackets, braces | Reserved in calculation mode | These marks belong to Casio's expression workflow. Add punctuation in ALPHA where Free42 accepts it. |

Avoid assigning spare combinations just because they are available. SHIFT+→ for STO is a deliberate exception because it keeps R/S accessible and uses the arrow as a storage cue.

## Direct ALPHA

Start with named STO/RCL to make the printed red letters useful in everyday calculation.

1. In a prompt that accepts a name, tap ALPHA and show an ALPHA indicator. Red printed letters type directly. Use Free42's native name validation. The printed space and quote should insert those characters only in fields that accept them.
2. EXE accepts, DEL edits, and EXIT backs out. Tap ALPHA again at an empty name prompt to return to numeric entry. For example, store 42 under RATE with SHIFT+→, ALPHA, and the printed R, A, T, and E keys. Recall it with VARS and the same name.
3. F1–F6 still own on-screen choices, including any native symbol picker. The red legend takes priority over the scientific action only while the text layer is active. Use dedicated symbol groups on ALPHA page 2 for punctuation, arrows, and math symbols. SHIFT+ALPHA toggles digit entry and shows ALPHA 123.
4. At the stack, ALPHA opens the native alpha register. XEQ, GTO, and LBL can use the printed letters in their name prompts. Numeric labels remain available through the native prompts.

## Suggested implementation order

1. **Session persistence and exit.** Save on EXIT and restore on launch
   are implemented and exercised in emuCasioCalc. On hardware, verify
   relaunch, low storage, and recovery after an interrupted write.
   SHIFT+EXIT returns to the Casio menu without saving.
2. **Command discovery and named execution.** XEQ on X,T and printed
   ALPHA entry are implemented. The emulator verified typed command
   names, numeric arguments, and named and numbered program labels.
3. **Native program and calculator menus.** PGM.FCN, CUSTOM, ASSIGN,
   SOLVE, INTEG, and the printed List and Mat shortcuts are implemented.
   Physical arrows navigate the native array editor.
4. **Programming and platform timing.** Add key repeat and execution
   stepping. Use the Casio menu to power off. Check EXIT and
   QUIT after extended standby from that menu on hardware.
5. **Additional shell features.** Add setup controls when there are actual
   preferences to expose. Define what updates Ans and how it interacts with
   LAST X before assigning the printed shortcut.

Record every implemented deviation in the [CG42 deviation register](../README)
and retain dated notices on modified upstream sources.
