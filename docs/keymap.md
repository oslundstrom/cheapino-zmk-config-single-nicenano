# Cheapino keymap

36-key split layout used by both the wired `cheapinov2` build and the wireless split (the dongle includes the same keymap).
Source of truth: [`boards/shields/cheapinov2/cheapinov2.keymap`](../boards/shields/cheapinov2/cheapinov2.keymap) — update this page when it changes.

**Legend:** `●` key held to reach the layer · `▽` transparent (falls through to BASE, e.g. home-row mods) · blank = nothing

## Quick reference: flashing and reset

| Half | Hold (same hand) | Bootloader (UF2 mode) | Reset | Both halves off |
|---|---|---|---|---|
| Left | ESC | W | E | R |
| Right | ENTER | O | I | U |

Bootloader and reset run on the half whose key you press. **Off** powers down both halves (the dongle stays on); wake each half with any of its thumb keys. Halves also go to sleep by themselves after 15 minutes idle on battery and wake the same way. The dongle has no keys: use its RESET button (see README).

## BASE

Default layer. Home-row mods: hold the key for the modifier, tap for the letter.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│   Q   │   W   │   E   │   R   │   T   │   │   Y   │   U   │   I   │   O   │   P   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   A   │   S   │   D   │   F   │   G   │   │   H   │   J   │   K   │   L   │   ;   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   Z   │   X   │   C   │   V   │   B   │   │   N   │   M   │   ,   │   .   │   /   │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │  ESC  │ SPACE │  TAB  │   │ ENTER │  BKSP │  DEL  │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

**Home-row mods** (hold): `A` GUI · `S` Alt · `D` Ctrl · `F` Shift — `J` Shift · `K` Ctrl · `L` Alt · `;` GUI

**Thumb keys** (tap / hold):

| Key | Tap | Hold → layer |
|-----|-----|--------------|
| Left outer | ESC | MEDIA |
| Left middle | SPACE | NAV |
| Left inner | TAB | MOUSE |
| Right inner | ENTER | SYMBOL |
| Right middle | BACKSPACE | NUMPAD |
| Right outer | DELETE | FUNCTION |

## MEDIA

Hold **ESC** (left thumb). Also holds the left half's bootloader/reset keys.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│  Vol+ │  BOOT │ RESET │  OFF  │       │   │ BT CLR│  BT ← │  BT → │ Power │       │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│       │       │       │       │  Mute │   │       │   ▽   │   ▽   │   ▽   │   ▽   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│  Vol- │  Next │       │       │  Play │   │       │       │       │       │       │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   ●   │   ▽   │   ▽   │   │       │       │       │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

- `BOOT` = `&bootloader`, `RESET` = `&sys_reset`. Both act on the **left half** (the half the key is on). `BOOT` puts it in UF2 mode for flashing.
- `OFF` = `&halves_off`: powers down **both** halves; the dongle stays on. Wake with a thumb key.
- `BT CLR` clears **all** Bluetooth pairings, `BT ← / →` switch profile.

## NAV

Hold **SPACE** (left thumb). Vim-style arrows.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│       │       │       │       │       │   │       │       │       │       │       │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│       │       │       │       │       │   │   ←   │   ↓   │   ↑   │   →   │ CapsW │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│       │       │       │       │       │   │  Home │  PgDn │  PgUp │  End  │  Ins  │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   ▽   │   ●   │   ▽   │   │   ▽   │   ▽   │   ▽   │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

- `CapsW` = caps word (continues through `_`, `-` and backspace).

## MOUSE

Hold **TAB** (left thumb). Mouse buttons on the left, symbols on the right.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│       │       │       │       │       │   │   @   │   _   │   |   │   `   │   %   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   ▽   │   ▽   │   ▽   │       │       │   │   #   │  Tab  │   !   │   "   │   $   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│  MB4  │  MB3  │  MB2  │  MB1  │       │   │   ~²  │   '   │   \   │   /   │   &   │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   ▽   │   ▽   │   ●   │   │   ▽   │   ▽   │   ▽   │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

- `MB1`–`MB4` = mouse buttons (MB1 = left click).
- `~²` = `TILDE2` (non-US `#`/`~` key).

## SYMBOL

Hold **ENTER** (right thumb). Also holds the right half's bootloader/reset keys.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│   {   │   &   │   *   │   (   │   }   │   │       │  OFF  │ RESET │  BOOT │       │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   "   │   $   │   %   │   ^   │   +   │   │       │   ▽   │   ▽   │   ▽   │   ▽   │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   ~   │   !   │   @   │   #   │   |   │   │       │       │       │       │       │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   (   │   )   │   _   │   │   ●   │   ▽   │   ▽   │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

- `BOOT` / `RESET` act on the **right half**. `OFF` powers down both halves.

## NUMPAD

Hold **BACKSPACE** (right thumb). Numpad on the left hand, mods on the right home row.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│   [   │   7   │   8   │   9   │   ]   │   │       │       │       │       │       │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   '   │   4   │   5   │   6   │   =   │   │       │ Shift │  Ctrl │  Alt  │  GUI  │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   `   │   1   │   2   │   3   │   \   │   │       │       │       │       │       │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   .   │   0   │   -   │   │       │   ●   │       │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```

- Right home row holds plain modifiers (not mod-taps) on this layer.

## FUNCTION

Hold **DELETE** (right thumb). F-keys laid out like the numpad.

```
┌───────┬───────┬───────┬───────┬───────┐   ┌───────┬───────┬───────┬───────┬───────┐
│ Power │       │       │       │       │   │       │   F7  │   F8  │   F9  │  F10  │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│   ▽   │   ▽   │   ▽   │   ▽   │       │   │       │   F4  │   F5  │   F6  │  F11  │
├───────┼───────┼───────┼───────┼───────┤   ├───────┼───────┼───────┼───────┼───────┤
│       │       │       │       │       │   │       │   F1  │   F2  │   F3  │  F12  │
└───────┴───────┴───────┴───────┴───────┘   └───────┴───────┴───────┴───────┴───────┘
                ┌───────┬───────┬───────┐   ┌───────┬───────┬───────┐
                │   ▽   │   ▽   │   ▽   │   │   ▽   │   ▽   │   ●   │
                └───────┴───────┴───────┘   └───────┴───────┴───────┘
```
