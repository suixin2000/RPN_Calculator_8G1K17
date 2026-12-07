# 8-Digit RPN Calculator — User Manual

Applies to: STC8G1K17 / 8-digit 7-segment display / 20-key RPN calculator
(`Firmware/fw.hex`, 2026-12-06 build).

---

## 1. What is RPN? A 30-second introduction

A normal calculator uses infix notation: press `2`, `+`, `3`, `=` and the machine
remembers "2 is waiting for 3". HP-12C style calculators use **RPN (Reverse Polish
Notation / postfix)**: **enter the operands first, then the operator**.

```
Infix:  2 + 3 =
RPN:    2 [ENTER] 3 [+]
```

Why the extra ENTER? RPN needs a stack to hold intermediate values. Think of it as
a stack of cards:

```
        ┌──────┐
   T    │      │   bottom (oldest value)
        ├──────┤
   Z    │      │
        ├──────┤
   Y    │  2   │   second operand
        ├──────┤
   X    │  3   │   current value / what you see
        └──────┘
```

Only three rules:

1. **Entering digits** writes X only; other levels are untouched.
2. **`=` (ENTER)** copies X into Y, shifting the old Y into Z and Z into T.
   **X itself is unchanged.** This is how you "save" the current number before
   typing the next one.
3. **An operator (`+ - × ÷`)** computes `Y op X` (**order matters**), stores the
   result in X, and drops the stack: `Y←Z`, `Z←T`.

That is why subtraction order matters:

```
5 [ENTER] 3 [-]   →  5 - 3 = 2     (the first number is in Y)
3 [ENTER] 5 [-]   →  3 - 5 = -2
```

The advantage of RPN is that **you do not need parentheses**: complex expressions
are entered left to right, and intermediate results stay on the stack.

---

## 2. Keyboard overview

```
   ┌──────────────────────────────────────────────┐
   │  ON/AC     power switch; short press = CLx   │
   ├──────┬──────┬──────┬──────┬──────┬───────────┤
   │  0   │  4   │ MODE │  .   │  5   │    √      │
   ├──────┼──────┼──────┼──────┼──────┼───────────┤
   │  =   │  6   │  BS  │  +   │  ×   │           │
   ├──────┼──────┼──────┼──────┼──────┼───────────┤
   │  1   │  7   │  2   │  8   │      │           │
   ├──────┼──────┼──────┼──────┼──────┼───────────┤
   │  3   │  9   │  -   │  ÷   │      │           │
   └──────┴──────┴──────┴──────┴──────┴───────────┘
```

Every key has a short-press and a 2nd function; some keys also have a long press.

| Key | Short press | Long press | 2nd + key |
|---|---|---|---|
| `0` | Enter 0 | — | **CHS**: change sign / exponent sign |
| `1` | Enter 1 | — | **1/X**: reciprocal |
| `2` | Enter 2 | — | **π**: 3.1415927 |
| `3` | Enter 3 | — | **e**: 2.7182818 |
| `4` | Enter 4 | — | **INT**: integer part |
| `5` | Enter 5 | — | **FRAC**: fractional part |
| `6` | Enter 6 | — | **R↓**: roll stack down X←Y←Z←T←X |
| `7` | Enter 7 | — | **%**: Y × X/100, Y preserved |
| `8` | Enter 8 | — | **X!**: factorial (0..69) |
| `9` | Enter 9 | — | **SWAP**: X↔Y |
| `.` | Decimal point | — | **Scientific notation input** |
| `+` | Y + X | — | **STO**: `Sto` stays lit, press 1–9; other keys cancel |
| `-` | Y − X | — | **RCL**: `rCL` stays lit, press 1–9; other keys cancel |
| `×` | Y × X | — | **Y^X**: integer power |
| `÷` | Y ÷ X | — | **Y^(1/X)**: X-th root |
| `=` | **ENTER**: copy X to Y (X unchanged) | — | **LASTX**: recall X before last operation |
| `√` | √X | — | **X²**: square |
| `BS` (backspace) | Delete one digit | 0.8 s **clear X/Y/Z/T and R1–R9** | **CLALL**: shows `CLALLSt` 700 ms, clears R1–R9 |
| `MODE` | **2nd**; pressed again in 2nd = **view stack** | 2 s **buzzer on/off** | View stack X→Y→Z→T |

> **`ON/AC`** is the hardware power switch. It is not in the key matrix; it is
> wired to P3.2 through D1, so the firmware can read it. Short press = CLx
> (clear X only).

---

## 3. Basic operation

### 3.1 Entering numbers

Press `0`–`9` digit by digit, and `.` for the decimal point. The number is shown
while you type and is committed when you press an operator or ENTER. Up to
8 significant digits.

Press **BS** to delete the last digit. **Hold BS for 0.8 s** to clear the whole
stack and R1–R9. To clear only X, short-press **ON/AC**.

### 3.2 Negative numbers

While typing, or after a result is displayed, press **2nd + `0`** to toggle
the sign (CHS).

```
5 [MODE] [0]      → -5
```

### 3.3 Four arithmetic operations (remember: Y op X)

| To compute | Key sequence |
|---|---|
| 2 + 3 | `2 [=] 3 [+]` → 5 |
| 5 − 3 | `5 [=] 3 [-]` → 2 |
| 3 − 5 | `3 [=] 5 [-]` → −2 |
| 6 × 7 | `6 [=] 7 [×]` → 42 |
| 8 ÷ 2 | `8 [=] 2 [÷]` → 4 |
| 1 ÷ 3 | `1 [=] 3 [÷]` → 0.3333333 |

**Division by zero** shows `Err`; press any digit or short-press `ON/AC` to clear.

### 3.4 Chained calculations and nesting

After a result is in X you can continue directly; no need to press `=`:

```
2 [=] 3 [+] 4 [+]   → 9
```

To keep an intermediate result and compute another part first, push it into Y
with `=`:

```
(3+4) × 2 = 14
   3 [=] 4 [+]  → 7
   [=]          → 7 is now in both X and Y
   2 [×]        → 14

3×4 + 5÷2 = 14.5
   3 [=] 4 [×] [=] 5 [=] 2 [÷] [+]
   equivalent to (3×4) + (5÷2)
```

### 3.5 Swap and recall

* **2nd + `9` (SWAP)**: exchange X and Y.

  ```
  2 [=] 3 [MODE] [9]   → X=2, Y=3
  then [-]             → 3 − 2 = 1
  ```

* **2nd + `6` (R↓)**: roll the whole stack down: X←Y, Y←Z, Z←T,
  T←the original X. Four presses return to the original order. This is the
  HP-12C `R↓` operation.

  ```
  2 [=] 3 [=] 4 [=] 5 [MODE] [6]
  → X=4, Y=3, Z=2, T=5
  ```

* **2nd + `=` (LASTX)**: recall the X value from before the last operation.
  Useful after pressing an operator by mistake.

  ```
  2 [=] 3 [+]        → 5
  [MODE] [=]         → 3   (X before the addition)
  ```

---

## 4. The 2nd key: second functions

First **short-press `MODE`**: the display starts blinking to indicate 2nd mode.
Then press a key to run its second function; 2nd mode exits automatically.
**It times out after 6 seconds.** Pressing `MODE` again while in 2nd mode does
not run a second function; it enters **view stack**.

### Math functions

| Operation | Effect | Example |
|---|---|---|
| 2nd `×` | `Y^X`; X must be an integer, \|X\|≤99; negative exponents allowed | `2 [=] 3 [MODE] [×]` → 8 |
| 2nd `÷` | `Y^(1/X)`; X is an integer 1..99 | `8 [=] 3 [MODE] [÷]` → 2 (∛8) |
| 2nd `√` | `X²` | `5 [MODE] [√]` → 25 |
| 2nd `1` | `1/X` | `4 [MODE] [1]` → 0.25 |
| 2nd `8` | `X!`; X is an integer 0..69 | `5 [MODE] [8]` → 120 |
| 2nd `7` | Percentage `Y × X/100`, Y preserved (HP-12C semantics) | `200 [=] 15 [MODE] [7]` → 30, Y stays 200 |
| 2nd `4` | `INT`, discard the fractional part | `3.14 [MODE] [4]` → 3 |
| 2nd `5` | `FRAC`, keep only the fractional part | `3.14 [MODE] [5]` → 0.14 |
| 2nd `2` | Constant π = 3.1415927 | `[MODE] [2]` |
| 2nd `3` | Constant e = 2.7182818 | `[MODE] [3]` |
| 2nd `9` | **SWAP**: exchange X and Y | `2 [=] 3 [MODE] [9]` → X=2, Y=3 |
| 2nd `6` | **R↓**: roll stack down X←Y←Z←T←X | `2 [=] 3 [=] 4 [=] 5 [MODE] [6]` → X=4 |
| 2nd `0` | **CHS**: change sign / exponent sign | `5 [MODE] [0]` → −5 |

### Storage registers R1–R9

There are **9** storage registers, R1–R9, selected by digit keys `1`–`9`.

| Operation | Effect |
|---|---|
| 2nd `+` | **STO**: `Sto` stays lit; press `1`–`9` to store X into that register |
| 2nd `-` | **RCL**: `rCL` stays lit; press `1`–`9` to recall it into X. The old X goes to LASTX |
| 2nd BS | **CLALL**: shows `CLALLSt` for about 700 ms and clears R1–R9 |

`Sto` / `rCL` stay **lit** until you press a digit. Any other key cancels the
operation immediately, so you cannot store by accident. Registers are written to
EEPROM on auto power-off and restored by the next ON press.

```
Store 42 in R1, then recall it:
  42 [MODE] [+] [1]    (R1 = 42, Sto disappears)
  [MODE] [-] [1]       → X = 42 (the old X goes to LASTX)

Clear all registers:
  [MODE] [BS]          → CLALLSt for about 0.7 s, R1–R9 cleared
```

### Scientific notation input

2nd + `.` enters exponent-entry mode. Then type 1–2 exponent digits. While
entering, press **2nd + `0`** to toggle the exponent sign. The exponent here means
"how many more places to shift the decimal point to the right".

```
1.2 × 10⁸:   1 [.] 2 [MODE] [.] 8
             while typing, mantissa `1.2` is on the left, exponent `08` on the right;
             after committing with an operator: 1.2000 08

1.2 × 10⁻⁸:  1 [.] 2 [MODE] [.] [MODE] [0] 8
             after committing: 1.2000-08
```

If a result does not fit the 8-digit fixed display, the calculator automatically
switches to the same scientific format: 5 mantissa digits + space + 2 exponent
digits, e.g. `1.2345 09` means 1.2345×10⁹. Values that fit in 8 fixed digits
(e.g. 1.2×10⁶ = 1200000) are still shown in fixed notation.

### Viewing the stack

In 2nd mode press `MODE` (or simply short-press `MODE` twice). The leftmost
digit shows `X → Y → Z → T` cyclically. **Any pending entry is committed before
viewing**, so a number typed without `=` is displayed correctly.

Because the 7-segment font is limited, `X` looks like `H`, and `Y` looks like `4`
with a bottom bar. Press any other key to return to normal display.

---

## 5. Display and indicators

| Display | Meaning |
|---|---|
| Right-aligned digits | Normal value, up to 8 digits |
| `-` left of the digits | Negative number |
| Dot under a digit | Decimal point position |
| `1.2345 09` | Scientific notation, 1.2345×10⁹ |
| `1.2345-08` | Scientific notation, 1.2345×10⁻⁸ |
| `Err` | Error: division by zero, out-of-range argument, exponent overflow, non-convergent root, etc. |
| Blinking display | In 2nd mode; exits after 6 seconds |
| `Sto` / `rCL` lit | Waiting for `1`–`9` to finish STO/RCL; any other key cancels |
| `CLALLSt` ~700 ms | R1–R9 were cleared |
| Leftmost `X/Y/Z/T` | Currently viewing that stack level |

* **Power-on**: a beep if the buzzer is enabled; silent if muted.
* **Sleep-style restore**: when the calculator auto-powers off after 60 seconds
  of inactivity, it saves `X/Y/Z/T`, `LASTX`, and `R1..R9`. The next press of ON
  restores them, **once only**; the following power-on starts clean.
  Short-press `ON/AC` or long-press BS to discard a pending snapshot.
  A half-typed number, 2nd mode, and the viewed stack level are not saved.
* **Clear everything**: **hold BS for 0.8 s** to clear `X/Y/Z/T` and `R1–R9`
  (LASTX is kept). It works in any state and also discards a pending restore
  snapshot.
* **Short-press `ON/AC`** performs CLx: clears the pending entry and X only;
  `Y/Z/T` and `R1–R9` are kept.
* **Hold `MODE` for 2 s** toggles the buzzer. Both directions beep once as
  confirmation. The setting is stored in EEPROM and survives auto power-off.
  A freshly flashed firmware defaults to buzzer on. If the calculator is silent,
  hold `MODE` for 2 seconds.

---

## 6. Complete examples

| Calculation | Key sequence | Result |
|---|---|---|
| 2 + 3 | `2 = 3 +` | 5 |
| 5 − 3 | `5 = 3 -` | 2 |
| 8 ÷ 2 | `8 = 2 ÷` | 4 |
| 1 ÷ 3 | `1 = 3 ÷` | 0.3333333 |
| √9 | `9 √` | 3 |
| (3+4)×2 | `3 = 4 + = 2 ×` | 14 |
| 2³ | `2 = 3 MODE ×` | 8 |
| ∛8 | `8 = 3 MODE ÷` | 2 |
| 5² | `5 MODE √` | 25 |
| 1/4 | `4 MODE 1` | 0.25 |
| 5! | `5 MODE 8` | 120 |
| 15% of 200 | `200 = 15 MODE 7` | 30 (Y stays 200) |
| π | `MODE 2` | 3.1415927 |
| Recall X before the last operation | `2 = 3 + MODE =` | 3 |
| Swap X/Y, then subtract | `2 = 3 MODE 9 -` | 1 |
| Roll stack down (R↓) | `2 = 3 = 4 = 5 MODE 6` | X=4, Y=3, Z=2, T=5 |
| Store 42 in R1, recall it | `4 2 MODE + 1 MODE - 1` | 42 |
| Clear all registers | `MODE BS` | R1–R9 = 0 |
| Integer part of 3.14 | `3 . 1 4 MODE 4` | 3 |
| Fractional part of 3.14 | `3 . 1 4 MODE 5` | 0.14 |

> `MODE` means a short press; `MODE 9` = SWAP, `MODE 6` = R↓,
> `MODE +` then a digit = STO, `MODE -` then a digit = RCL, `MODE BS` = CLALL;
> 2nd + `7` (%) preserves Y, like the HP-12C.

---

## 7. Specifications and notes

* **Precision**: 8 significant digits, BCD decimal floating point, displayed
  exponent range −99…+99 (internal −98…+100). Arithmetic is decimal, so there is
  no binary floating-point error accumulation such as 0.1 + 0.2 ≠ 0.3.
* **Stack depth**: 4 levels (X, Y, Z, T). When it overflows, the bottom T is lost.
* **Stack operations**: 2nd + `9` swaps X/Y (SWAP); 2nd + `6` rolls the stack
  down X←Y←Z←T←X (R↓).
* **Storage registers**: R1–R9; 2nd + `+` = STO, 2nd + `-` = RCL (old X to LASTX),
  2nd + BS = CLALL.
* **Percentage**: 2nd + `7` computes `Y × X/100` and preserves Y (HP-12C semantics).
* **Overflow**: exponent overflow in addition/subtraction/multiplication/division,
  or a non-convergent n-th root, now shows `Err` instead of a wrong number.
* **Scientific notation**: displayed exponent range is −99…+99, so `1 EEX 99`
  is exact; values such as `99.9 EEX 99` show `Err` instead of being silently
  scaled down. Extreme exp=100 values are truncated for display (e.g.
  `9.9999 99`) instead of showing a lone `E`.
* **View stack**: 2nd + MODE; the pending entry is committed first; any other
  key returns to X.
* **Operation order**: binary operations are always `Y op X`. For subtraction and
  division, enter the minuend/dividend first.
* **Error recovery**: after `Err`, press a digit to start a new entry; short-press
  `ON/AC` to clear X, or hold BS to clear the whole stack and R1–R9.
* **Short `ON/AC` = CLx**: clears only the pending entry and X; `Y/Z/T` and `R1–R9`
  are kept.
* **Hold BS 0.8 s = clear all**: clears `X/Y/Z/T` and `R1–R9`, keeps LASTX; works in
  any state.
* **Auto power-off**: 60 seconds; before shutting down it saves `X/Y/Z/T`, `LASTX`,
  and `R1..R9` as a snapshot, restored once by the next ON press.
* `ON/AC` is wired to P3.2 through D1 so the firmware can read it; the power
  latch itself is handled by the P3.7/Q3 circuit.
