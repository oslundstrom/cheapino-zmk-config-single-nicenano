# Cheapino v2 ZMK Config

[![.github/workflows/build.yml](https://github.com/oslundstrom/cheapino-zmk-config-single-nicenano/actions/workflows/build.yml/badge.svg)](https://github.com/oslundstrom/cheapino-zmk-config-single-nicenano/actions/workflows/build.yml)

ZMK firmware for the [Cheapino v2](https://github.com/tompi/cheapino) — a 36-key split keyboard.

## Current builds

| Board | Shield | Output |
|-------|--------|--------|
| nice!nano v2 (`nice_nano/nrf52840/zmk`) | `cheapinov2` | BLE + USB, `.hex` |
| RP2040 Zero (`rp2040_zero/rp2040/zmk`) | `cheapinov2` | USB, `.uf2` |

Push to `main` → GitHub Actions builds both and produces artifacts.

## Keymap

See [docs/keymap.md](docs/keymap.md) for all layers, including the per-half bootloader/reset keys.

## Wireless split

Two nice!nano v2 clone halves (BLE peripherals, 601230 LiPo each) and a Nordic nRF52840
USB-A dongle (PCA10059, BLE central → USB HID). Each nice!nano is socketed into the
Cheapino PCB's RP2040-Zero footprint; see CLAUDE.md for the pin mapping.

| Build | Board | Shield |
|-------|-------|--------|
| Left half | `nice_nano/nrf52840/zmk` | `cheapino_wireless_left` |
| Right half | `nice_nano/nrf52840/zmk` | `cheapino_wireless_right` |
| Dongle | `nrf52840dongle/nrf52840/zmk` | `cheapino_wireless_dongle` |

- **Sleep:** halves deep-sleep after 15 min idle (also while charging); hold ESC + R (or ENTER + U) to
  turn both halves off. Wake a half with any of its thumb keys.
- **Flashing:** `nix develop -c cheapino-flash left right dongle` downloads the latest CI
  firmware and flashes everything over USB: hold ESC+W (left) / ENTER+O (right) to put a half
  in its bootloader; the dongle needs its sideways RESET button. `--dev` flashes the dev
  variants (USB logging; halves then enter the bootloader on their own).
- **USB:** in production the dongle shows up only as a keyboard; the halves don't show up
  at all (USB only charges them).
- **Security:** the halves talk to the dongle over encrypted BLE (LE Secure Connections);
  pairing a computer to the dongle over Bluetooth requires a passkey.

**Remaining ideas:** OLED displays, battery-life measurements.

## Credits

- **[tompi](https://github.com/tompi)** — original ZMK config this repo is forked from ([tompi/cheapino-zmk-config-single-nicenano](https://github.com/tompi/cheapino-zmk-config-single-nicenano)), and designer of the [Cheapino v2](https://github.com/tompi/cheapino) keyboard hardware (CC-BY-4.0).
- **[ZMK Firmware](https://github.com/zmkfirmware/zmk)** — the open-source keyboard firmware this config targets.

## License

[MIT](LICENSE) © Oskar Lundstrom
