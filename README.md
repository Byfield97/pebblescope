# Pebblescope

A Vintage Mint jump-hour and 270° retrograde minute watchface for **Pebble Time** (`basalt`, 144×168) and **Pebble Time 2** (`emery`, 200×228).

Install from the Pebble App Store: https://apps.rePebble.com/9b33988dc2d34979a8e408c7

## Screenshots

| Pebble Time (`basalt`) | Pebble Time 2 (`emery`) |
| :---: | :---: |
| ![Pebblescope on Pebble Time](screenshot_basalt.png) | ![Pebblescope on Pebble Time 2](screenshot_emery.png) |

## Features

- **270° Retrograde Minute Hand:** Sweeps smoothly from `00` to `60` along a stadium-aligned tick track and performs a brief flyback sweep at the top of each hour.
- **Jump-Hour Porthole:** Recessed circular window defaulting to 12-hour format (`1`–`12`), with a Pebble app settings toggle for 24-hour format (`0`–`23`).
- **Date Window with Wrist-Flick Peek:** Recessed aperture between the pivot and hour porthole displays the day of the month. Flick your wrist to cycle through battery % and daily step count (auto-reverts after 3.5s, with `10k+` formatted compactly as `12k`).
- **Toggleable Complications:**
  - Day of week (bottom-left)
  - 4-segment battery gauge with low-battery color shift and charging indicator (bottom-right)
  - AM/PM pill in 12-hour mode (top-left)
  - Bluetooth disconnect alert dot (top-right, hidden while connected) with quiet-time-aware vibration (`vibes_double_pulse()`)
- **Quick View Support:** Automatically rescales and repositions above Pebble Timeline Quick View banners.
- **Battery Efficient:** Updates on `MINUTE_UNIT`, precomputes static tick geometry and caches fonts, dynamically subscribes only to enabled services, and avoids redundant startup Bluetooth wakeups.

## Build & Install

Requires the Pebble SDK and `pebble` CLI tool.

```bash
pebble build
pebble install --emulator basalt
pebble install --emulator emery
```

To inspect or test the settings page in the emulator:

```bash
pebble emu-app-config --emulator basalt
```

## License

Built by Byfield97.
