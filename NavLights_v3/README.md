# NavLights v3 - V1772 (WCH CH32V003F4P6)

Port of NavLights v2 to the **V1772** development board with **CH32V003F4P6**
(48 MHz, RISC-V, 16 KB flash, 2 KB RAM). Verified on hardware.

## Hardware

- **Board:** V1772 (silkscreen on bottom)
- **MCU:** WCH CH32V003F4P6 (TSSOP20)
- **Programmer:** WCH-LinkE, firmware 2.16
- **MASTER RGB LEDs:** measured output reached **1128 lx**

## Programming

### Wiring (WCH-LinkE → V1772)

| WCH-LinkE | V1772 pad |
|---|---|
| GND | **G** |
| 3V3 | **V** |
| SWDIO | **SWD** |

The three pads are next to the USB-C connector on the bottom side.

**Critical:**
- **GND must be connected.** A floating ground causes `nothing connected to linker` / `link error`.
- **Disconnect USB-C** on V1772 when powering from the programmer.
- Green LED on V1772 should light when 3V3 is enabled.

### Tools

Use **`wlink`** (nightly build for macOS arm64):

```sh
curl -L -o wlink.tar.gz https://github.com/ch32-rs/wlink/releases/download/nightly/wlink-macos-arm64.tar.gz
tar -xzf wlink.tar.gz
chmod +x wlink-macos-arm64/wlink
```

### Commands

Run from any directory. These are the exact commands used on this machine:

```sh
# 1. Check SWD connection
/tmp/wlink-macos-arm64/wlink status --chip CH32V003 --speed low

# 2. Compile firmware
arduino-cli compile --fqbn WCH:ch32v:CH32V00x_EVT \
  --build-path /tmp/navlights_v3_build --export-binaries \
  /Users/jhs/CascadeProjects/attiny85_navlights/NavLights_v3

# 3. Flash firmware to the CH32V003
/tmp/wlink-macos-arm64/wlink flash --chip CH32V003 --speed low \
  -e -a 0x08000000 /tmp/navlights_v3_build/NavLights_v3.ino.bin

# 4. Verify the first 32 bytes (optional)
/tmp/wlink-macos-arm64/wlink dump --chip CH32V003 --speed low \
  -o /tmp/dump.bin 0x08000000 32
xxd /tmp/dump.bin
xxd -l 32 /tmp/navlights_v3_build/NavLights_v3.ino.bin
```

## Pinout on V1772

| Pin | Signal |
|---|---|
| PC1 | TM1814 left position |
| PC2 | TM1814 right position |
| PC3 | TM1814 tail beacon |
| PC4 | TM1814 down beacon |
| PD2 | Switch A – position lights (GPIO, HIGH = OFF, LOW/floating = ON) |
| PD3 | Switch B – strobe/beacon (GPIO, HIGH = OFF, LOW/floating = ON) |
| PC0 | Onboard BOOT button → MODE (active HIGH, external 10k pull-down) |
| PD1 | SWIO – programming only, **not used by firmware** (SWD always available) |
| PD5, PD6 | USB-C D+/D- (no USB hardware) |
| PD7 | NRST (reset, unchanged) |
| PD4 | unused (alternative for an external mode button, `BTN_ACTIVE_HIGH 0`) |

Switches are **fail-safe**: the external device holds the pin **HIGH = OFF**.
LOW, or an unconnected pin / dead device (internal pull-down), = **ON**.

## ⚠️ Voltage levels – read before wiring

**V1772 has no voltage regulator: the V pad and USB-C 5 V go straight to the
MCU supply (VDD).** The CH32V003 runs at whatever it gets (2.7–5.5 V):
USB-C → 5 V, WCH-LinkE 3V3 → 3.3 V.

Rule: **no pin may ever be above VDD + 0.3 V.** Higher voltage pushes current
through the internal protection diodes into VDD → latch-up or a dead chip.
**Two boards were destroyed this way** (5 V on PD1/SWD and PD2/PD3 while the
chip ran on 3.3 V or was unpowered: one with both LEDs stuck on, one with a
permanent VDD–GND short).

- **Run the system at 5 V** (USB-C or 5 V BEC). Then 5 V signals on PD2/PD3 are
  within spec and TM1814 gets 5 V data levels.
- **Never connect USB-C and WCH-LinkE 3V3 at the same time:** without a
  regulator that puts 5 V straight onto the programmer's 3V3 output.
- **Programming with the board on USB-C:** connect only GND + SWDIO (leave 3V3 open).
- **Programming from WCH-LinkE 3V3:** disconnect USB-C *and* every 5 V signal
  (PD2/PD3 devices, TM1814 supply) first.
- **PD1 (SWD pad):** only WCH-LinkE SWDIO. Never connect 5V or 3V3 to it.
- **Unpowered board:** do not drive any input while VDD is off.
- Recommended: a fixed, keyed programming cable with a **220–470 Ω series resistor
  in SWDIO** (works at `--speed low`) and a 10 kΩ series resistor on PD2/PD3.
  A wiring mistake then costs a few mA, not the chip. The WCH-LinkE 5V, 3V3 and
  SWDIO pins are next to each other.

## Modes

Each press of the BOOT button (PC0) selects the next mode:

`AIRMOBIS → BOEING → AIRBUS → FIGHTER → LANDING → TEST → OFF → AIRMOBIS …`

- Presets use switches A/B to enable their layers.
- **TEST** ignores the switches and loops the self-test sequence (as `NavLights_test`):
  chains light up blue one by one (PC1 → PC4), 3× blue, 3× green, 3× red,
  white strobe 1.5 s; 5.2 s per loop. The button stays responsive.
- **OFF** blanks all chains.
- Self-test sequence runs once at power-up; mode starts at AIRMOBIS.

### Mode indication (on the TM1814 lights)

After every mode change (and once after the power-up self-test) the lights show
which mode is active, then the mode starts:

| Mode | Indication |
|---|---|
| Preset 1–5 | all chains blink blue 1–5× (200 ms on / 250 ms off), 600 ms dark, then the preset runs |
| TEST | starts the looped self-test immediately |
| OFF | goes dark immediately |

Colour and timing: `IND_*` in `v1772.h`. Pressing the button during the
indication jumps to the next mode and restarts it.

## Configuration

- `config.h` – **generated** by `configurator_v2.html` with *Board / chip* = **WCH CH32V003**:
  current, chips per output, presets, colour order (`OUT_CHMAP`). Do not edit by hand.
- `v1772.h` – fixed board wiring and behaviour (pins, debounce, mode indication `IND_*`).
- Chains may have different lengths: every chain gets data for the longest one;
  a TM1814 passes unused data on, so shorter chains just ignore it.

## Firmware notes

- TM1814 driver (`outputs.h`): 4 chains in parallel via **TIM1 + DMA1** (CH5/CH2/CH3),
  zero CPU while shifting.
  - Non-blocking: `outShow()` starts a frame and returns; it never busy-waits for the
    300 µs reset gap.
  - Frames are sent only when the colours change, plus a 100 ms keep-alive.
  - 1 byte per bit slot (DMA byte→halfword), so the buffer is half the size of v3.0.
  - Bit transposition for all 4 chains in one pass; LED data replicated per chain by `memcpy`.
- Main loop evaluates effects once per ms (RV32EC has no hardware divide).
- Flash usage: **8 548 B (52 %)**, RAM **620 B (30 %)**.

## Timing (for logic analyzer check)

- TIM2 free-runs at 1 MHz for frame/reset timing.
- TM1814 frame: 64 + 32·N bits (128 at N=2), 1.25 µs per bit
  (LOW 0.35 µs = 0, 0.73 µs = 1), idle HIGH ≥ 300 µs between frames.
- Current setting: 38 mA → four `0x3F` bytes + four `0xC0` bytes.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Both LEDs (green + red) stay on, SWD never answers, even right after power-up | Pin driven above VDD (5 V on PD1/PD2/PD3 at 3.3 V VDD) → chip damaged. Check if the MCU gets warm; replace CH32V003F4P6 |
| Permanent short V–G (≈ 0 Ω, power off) | MCU destroyed (internal VDD–GND short). Replace CH32V003F4P6 |


| Problem | Cause | Fix |
|---|---|---|
| `nothing connected to linker` | Missing GND or no power | Check G→GND, V→3V3, SWD→SWDIO; verify green LED |
| `link error` / `protocol error 0x55` | Same as above | Re-check wiring and power |
| Board not in `ioreg` | CH32V003 has no USB hardware | Normal – use programmer only |
| Firmware bricked | PD1 used as GPIO | `wlink erase --method power-off` or connect NRST and use `--method pin-rst` |
