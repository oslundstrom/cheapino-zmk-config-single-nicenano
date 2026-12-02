# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repo is

ZMK firmware configuration for the **Cheapino v2** — a custom 36-key single-PCB keyboard. Two MCU targets are supported: **nice!nano v2** (BLE + USB) and **RP2040 Zero** (USB only). A **wireless split variant** with two independent halves and a USB dongle is planned (see below).

## Flashing (wireless split)

CI builds two variants of each wireless device:
- **Production** (default artifacts): no USB serial/logging anywhere. The dongle presents only
  the HID keyboard (`CONFIG_BOARD_SERIAL_BACKEND_CDC_ACM=n` drops the nrf52840dongle board's
  default CDC console); the halves have no USB stack at all (`USB_DEVICE_STACK=n`, else ZMK's
  usb.c enumerates an empty device), so they also sleep while charging (charger is separate HW).
- **Dev** (`*-dev` artifacts, snippet `snippets/cheapino-dev`): USB logging on all three; on
  the halves this also provides the USB serial port for the 1200-baud bootloader trigger
  (`src/usb_1200_bootloader.c`, compiled only when `USB_CDC_ACM` is on).

`nix develop` provides `cheapino-flash [--dev] left right dongle` (any subset): downloads the
latest successful CI run's firmware (or `--run ID` / `--dir DIR`) and flashes each device,
identified by USB serial (`scripts/devices.env`). Dev halves enter UF2 by themselves (1200-baud
touch); production halves need hold ESC+W / ENTER+O (or double-tap reset). The dongle (PCA10059)
always needs its sideways RESET button: its stock bootloader only enters DFU on a pin reset
(GPREGRET 0xB1 was tested and is ignored); `cheapino-flash` prompts for it.

## Power: sleep, soft-off, wake (wireless halves)

- Halves deep-sleep after 15 min idle (`CONFIG_ZMK_SLEEP`; also on USB in production, since
  ZMK can only detect USB power with the USB stack on) and on
  `&halves_off` (left: hold ESC + R, right: hold ENTER + U; dongle stays on).
- Wake: the three thumb keys of each half. `zmk,gpio-key-wakeup-trigger` nodes in the half
  overlays hold the thumb-column pin (kscan index 5) high and arm the three row pins (0–2).
- Both paths go through `cheapino_soft_off()` (`src/cheapino_soft_off.c`), not ZMK's
  `zmk_pm_soft_off()`, because of two upstream problems found on hardware (2026-12-02):
  1. ZMK's idle-sleep path powers off without arming soft-off wakers → `src/sleep_soft_off.c`
     hooks `ZMK_ACTIVITY_SLEEP` and calls our soft-off instead.
  2. `kscan_charlieplex_pm_action()` SUSPEND calls `interrupt_configure()` even without
     `interrupt-gpios` → NULL GPIO port deref → hard fault → halted half that looks off but
     can't be woken (not even by VBUS). Our soft-off stops the kscan via its API and
     disconnects its pins instead of PM-suspending it.
- If a device refuses suspend, or on any fatal error, the half records it in `__noinit` RAM,
  reboots, and logs `soft-off failed before reboot: ...` on the next boot.
- Split behaviors are sent to peripherals by device name truncated to 8 chars, so custom
  behavior nodes need short names (`&halves_off` lives at node `z_hv_off`).

## Building

Firmware is built via GitHub Actions — push to `main`. No local build. Both targets are defined in `build.yaml`:

```yaml
- board: nice_nano/nrf52840/zmk   → shield: cheapinov2
- board: rp2040_zero/rp2040/zmk  → shield: cheapinov2
```

## Shield structure

```
boards/shields/cheapinov2/
├── cheapinov2.keymap          ← all layer/binding edits go here
├── cheapinov2.dtsi            ← matrix transform + physical layout (board-agnostic)
├── cheapinov2-layout.dtsi     ← physical key positions for ZMK Studio
├── cheapinov2.conf            ← shield Kconfig (mouse, battery reporting)
├── cheapinov2.zmk.yml         ← shield metadata
└── boards/
    ├── nice_nano_nrf52840_zmk.overlay   ← &pro_micro charlieplex GPIO pins
    └── rp2040_zero_rp2040_zmk.overlay   ← &gpio0 charlieplex GPIO pins

(rp2040_zero/rp2040/zmk comes from ZMK upstream: app/boards/waveshare/rp2040_zero.
 Do not add a local copy — a duplicate "zmk" variant breaks the build.)

config/cheapinov2.conf         ← ZMK Studio + USB logging flags
zephyr/module.yml              ← board_root: . (exposes boards/ to ZMK)
```

To add a third MCU: create `boards/shields/cheapinov2/boards/<board_id>.overlay` with the kscan node.

## Keymap

7 layers accessed via `lt` thumb keys. From left to right on each thumb cluster:

| Left thumb | Layer | Right thumb | Layer |
|------------|-------|-------------|-------|
| `lt 1 ESC` | MEDIA | `lt 4 ENTER` | SYMBOL |
| `lt 2 SPACE` | NAV | `lt 6 BACKSPACE` | NUMPAD |
| `lt 3 TAB` | MOUSE | `lt 5 DELETE` | FUNCTION |

Human-readable layer diagrams live in `docs/keymap.md` — update them whenever the keymap changes.

HOME-ROW MODS on BASE layer: `&mt` with `tap-preferred`, 150ms tapping term, `require-prior-idle-ms = 150`.

## Charlieplex matrix

12 GPIO pins total (6 per side). The matrix transform encodes each key as `RC(driver_pin, reader_pin)`. Pin ordering: left rows 0-2, left cols 3-5, right rows 6-8, right cols 9-11. The nice!nano PCB has right-side rows 1+2 swapped in routing — compensated by the pin order in the overlay.

## ZMK Studio

`CONFIG_ZMK_STUDIO=y` — live keymap editing without reflashing works on both targets.

---

## Wireless split variant

Target architecture: two BLE peripheral halves + one USB central dongle. Implemented in `boards/shields/cheapino_wireless/`.

**Shield files:**
```
boards/shields/cheapino_wireless/
├── cheapino_wireless_left.overlay    ← kscan + transform for left half
├── cheapino_wireless_right.overlay   ← kscan + transform for right half (pins TBD)
├── cheapino_wireless_dongle.overlay  ← mock kscan, central role, physical layout
├── Kconfig.shield
├── Kconfig.defconfig
├── cheapino_wireless_{left,right,dongle}.zmk.yml
└── boards/
    └── nice_nano_nrf52840_zmk.overlay  ← CDC ACM uart + zephyr,console for USB logging
```

**Build targets:**
```yaml
- board: nice_nano/nrf52840/zmk        shield: cheapino_wireless_left
- board: nice_nano/nrf52840/zmk        shield: cheapino_wireless_right
- board: nice_nano/nrf52840/zmk        shield: cheapino_wireless_dongle
- board: nrf52840dongle/nrf52840/zmk   shield: cheapino_wireless_dongle
```

**USB logging:** only in the dev variants (snippet `cheapino-dev`, see Flashing). The nice!nano ZMK variant lacks the
`zephyr,cdc-acm-uart` DT node — added via `boards/nice_nano_nrf52840_zmk.overlay`.
### Left half GPIO pin mapping (nice!nano v2)

The nice!nano is socketed into the RP2040-Zero footprint, USB-C forward, using its
`017…106` header row (only data pins have headers). Labels below are the nano's
silkscreen (nRF pin numbers). Index order follows the empirically verified transform.

| Index | Role | nano pin | RP2040-Zero socket |
|-------|------|----------|--------------------|
| 0 | Row (bottom in transform) | 017 (P0.17) | GP29 |
| 1 | Middle row | 020 (P0.20) | GP28 |
| 2 | Row (top in transform) | 022 (P0.22) | GP27 |
| 3 | Rightmost col (R/F/V + T/G/B) | 011 (P0.11) | GP14 |
| 4 | Middle col (W/E + S/D + X/C) | 100 (P1.00) | GP15 |
| 5 | Leftmost + thumb col (Q/A/Z + thumbs) | 024 (P0.24) | GP26 |

Previous mounting (USB-C backward, `009…031` row): 111, 113, 115, 031, 029, 002 for the same indices.

### Right half GPIO pin mapping (nice!nano v2)

Same PCB flipped, so the same RP2040-Zero sockets are used but the footprint is mirrored:
with USB-C forward the nano's `031…009` header row sits over the GP29…GP14 sockets.
The nano is shifted **two** holes toward the USB end (one on the left) because its 031 header
pin is broken; 031 sits unused over the 3V3 socket.
The right transform is the left one mirrored horizontally, with `row-offset`/`col-offset = 6`
so it emits global positions 18–35 (peripheral transforms decide the positions the dongle receives).

| Index | Role | nano pin | RP2040-Zero socket |
|-------|------|----------|--------------------|
| 0 | Row (bottom in transform) | 029 (P0.29) | GP29 |
| 1 | Middle row | 002 (P0.02) | GP28 |
| 2 | Row (top in transform) | 115 (P1.15) | GP27 |
| 3 | Inner col | 010 (P0.10, NFC pin → `&uicr { nfct-pins-as-gpios; }`) | GP14 |
| 4 | Middle col | 111 (P1.11) | GP15 |
| 5 | Outer + thumb col | 113 (P1.13) | GP26 |

All 18 keys verified on hardware (2026-12-02).
