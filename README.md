# RPN_Calculator_8G1K17

A simple RPN calculator firmware for STC_8G1K17 chip

The hardware was purchased from Taobao:
[https://item.taobao.com/item.htm?id=899835634930](https://item.taobao.com/item.htm?id=899835634930&mi_id=0000EApOgVAK4zzjz_Pjdns5xSwsHXdLrVRVAx6evmOAylU&spm=tbpc.boughtlist.suborder_itemtitle.1.679d2e8dFqOXpO)

I just use AI to write a simple RPN firmware for this calculator with STC_8G1K17 chip.

Calculator Manual as follow:

- [English Manual](MANUAL_EN.md)
- [中文说明书](MANUAL_ZH.md)

---

## Features

- 4-level RPN stack (X / Y / Z / T), 8-digit BCD decimal floating point
- Basic arithmetic, square root, powers and integer roots
- Constants π / e, factorial, percentage, reciprocal, INT / FRAC
- One memory register M (M+ / M− / MR / MC)
- 20-key keyboard with short press, long press and 2nd functions
- Auto power-off after 60 seconds
- Sleep-style snapshot: `X/Y/Z/T`, `M`, `LASTX` are saved before auto power-off
  and restored once on the next power-on
- Buzzer setting and snapshot stored in the on-chip EEPROM
- `ON/AC` read through P3.2 (shared with the power latch network)
- Hold BS for 0.8 s to clear the whole stack and M

## Repository layout

```
Firmware/            SDCC source, build script and prebuilt fw.hex
Firmware/MANUAL.md   Chinese manual (also copied to MANUAL_ZH.md)
MANUAL_EN.md         English manual
MANUAL_ZH.md         Chinese manual
Graphic/             keycap artwork sources
LICENSE              MIT
```

## Build

Requirements: SDCC 4.5.0 (`sdcc`, `sdas8051`, `packihx` on `PATH`).

```bat
cd Firmware
build.bat
```

The build uses:

```
--model-medium --opt-code-size --code-size 16384
```

and produces `Firmware/build/fw.hex`.

## Flash

The firmware expects a 1 KB EEPROM partition so that the last flash sector with
the factory calibration values is never erased:

```bat
python -m stcgal -P stc8g -p COM9 -b 9600 -o program_eeprom_split=16384 Firmware/fw.hex
```

Power-cycle the chip after starting `stcgal` (STC cold-start handshake).
If `-t` causes repeated `pulse timeout`, omit it; the internal RC is about
12 MHz already.

## License

MIT — see [LICENSE](LICENSE).
