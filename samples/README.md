# CG42 programming regression sample

[RPNTEST.raw](RPNTEST.raw) imports as one program named `RPN`.
[RPNTEST.txt](RPNTEST.txt) is its numbered FOCAL listing. To rebuild the
RAW file after editing the listing, run Free42 3.5.4's
`txt2raw samples/RPNTEST.txt` from the repository root.

All 69 cases passed in emuCasioCalc and on the user's physical fx-CG50.

## Run on the fx-CG50

1. Start from a disposable calculator session or save a checkpoint before
   running. The suite modifies the stack, ALPHA, registers 00 and 01, the
   configured statistics registers, flag 00, the random sequence, display
   and calculation modes, and variables named `CGCASE`, `CGVAL`,
   `CGPTR`, `CGCTR`, `CGTXT`, and `CGMAT`. It expects at least two
   numbered registers and room for all 13 statistics registers at the
   current statistics offset. The default register layout works.
2. After importing, acknowledge the notice and press **EXIT** twice to
   return to the stack. Press **X,T → ALPHA → 6 → 4 → 8 → EXE**.
   The red letters on those keys spell **RPN**. Use normal letter mode.
3. Wait through the programmed pause. A successful run shows **PASS: 69 CASES**
   and **69** in X. An assertion failure shows **FAIL CASE n** and the
   case number in X. If Free42 stops with a calculator error, recall
   `CGCASE` to find the active case. Success leaves `CGCASE` at zero.

If you saved a checkpoint, use **SHIFT → EXIT (QUIT)** from the stack to
discard the run's changes. A checkpoint taken before import also discards
the imported sample when you next launch CG42.

## Case index

Every case runs in sequence and stops the suite at its first mismatch.
Numeric checks use exact equality or the absolute tolerance shown.
Branch checks succeed by reaching the next case. Date checks use fixed
Gregorian dates and the random check uses an explicit seed.

| Case | Coverage | Expected result |
| ---: | --- | --- |
| 1 | Arithmetic | 15 |
| 2 | Duplicate X | 14 |
| 3 | Swap | 5 |
| 4 | Roll down | 6 |
| 5 | Roll up | 2 |
| 6 | LASTX | 8 |
| 7 | Sign and magnitude | 15 |
| 8 | Square and square root | 13 |
| 9 | Reciprocal | 0.125 |
| 10 | Power | 1024 |
| 11 | Log and power of ten | 1000 ± 1e-7 |
| 12 | Natural log and exponential | 7 ± 1e-7 |
| 13 | Degree sine | 0.5 ± 1e-7 |
| 14 | Radian cosine | -1 ± 1e-7 |
| 15 | Inverse tangent | 45 ± 1e-7 |
| 16 | Integer part | -3 |
| 17 | Fractional part | -0.75 |
| 18 | Remainder | 2 |
| 19 | Percentage | 12 ± 1e-7 |
| 20 | Percent change | 25 ± 1e-7 |
| 21 | Factorial | 5040 ± 1e-7 |
| 22 | Combinations | 120 ± 1e-7 |
| 23 | Permutations | 720 ± 1e-7 |
| 24 | Numbered register | 73 |
| 25 | Register arithmetic | 26 |
| 26 | Indirect numbered register | 42 |
| 27 | Named variable arithmetic | 15 |
| 28 | Indirect named variable | 11 |
| 29 | Flags set and cleared | branch |
| 30 | Conditional skip and zero predicate | branch |
| 31 | Local subroutine | 81 |
| 32 | ISG sums one through five | 15 |
| 33 | DSE sums four down to one | 10 |
| 34 | ALPHA append and length | 5 |
| 35 | ALPHA store and recall | 82 |
| 36 | Complex magnitude | 5 ± 1e-7 |
| 37 | Complex conjugation and decomposition | -4 |
| 38 | Complex multiplication, imaginary part | 14 |
| 39 | Polar and rectangular round trip | 4 ± 1e-7 |
| 40 | Bitwise AND | 8 |
| 41 | Bitwise OR and XOR | 13 |
| 42 | Bit test in base 16 | branch |
| 43 | Base arithmetic | 16 |
| 44 | HMS addition | 2.25 ± 1e-7 |
| 45 | HMS conversion and subtraction | 1.75 ± 1e-7 |
| 46 | Leap-day difference | 2 |
| 47 | Leap-day addition | 2.292024 ± 1e-7 |
| 48 | Day of week for leap day | 4 |
| 49 | Statistics sum of X | 12 |
| 50 | Statistics mean of X | 4 ± 1e-7 |
| 51 | Statistics sample deviation of X | 2 ± 1e-7 |
| 52 | Regression slope | 2 ± 1e-7 |
| 53 | Regression intercept | 1 ± 1e-7 |
| 54 | Correlation | 1 ± 1e-7 |
| 55 | Matrix storage and determinant | 10 ± 1e-7 |
| 56 | Transpose and element recall | 2 |
| 57 | Determinant of inverse | 0.1 ± 1e-7 |
| 58 | Repeatable explicit random seed | branch |
| 59 | Program resumes after PSE | 316 |
| 60 | Matrix Frobenius norm | 10.24695076596 ± 1e-7 |
| 61 | New zero matrix determinant | 0 |
| 62 | Real part of complex product | 5 |
| 63 | Angle unit conversions | 180 ± 1e-7 |
| 64 | Tangent in degrees | 1 ± 1e-7 |
| 65 | Display precision rounding | 1.23 ± 1e-7 |
| 66 | Gamma at five | 24 ± 1e-7 |
| 67 | Sign of a negative number | -1 |
| 68 | Clear and begin a new ALPHA string | 0 |
| 69 | Conditional branch on real type | branch |

Cases 50–54 reuse the data from case 49. Cases 56, 57, and 60 reuse
the matrix created in case 55. Start at `LBL "RPN"` to run them in order.

The sample exercises the shared HP-42S and Free42 instruction set plus
selected Free42 extensions supported by CG42. Coverage spans arithmetic,
stack operations, scientific functions, flags, variables, loops, ALPHA,
complex numbers, bases, date and time conversions, statistics, matrices,
random numbers, and program pauses.
