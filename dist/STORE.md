# Pebble Dev Dashboard Listing — Pebblescope

## App Metadata
- **Display Name:** Pebblescope
- **Author:** Byfield97
- **Type:** Watchface
- **Version:** 1.0.5
- **UUID:** `447db515-9493-4bef-97e7-6626a85c92e9`
- **Supported Platforms:** Pebble Time (`basalt`, 144×168), Pebble Time 2 (`emery`, 200×228)
- **PBW File:** `pebblescope.pbw`

## Short Description
Vintage Mint jump-hour and retrograde minute watchface inspired by classic dashboard gauges.

## Full Description
Pebblescope brings a retro-futuristic jump-hour and retrograde minute complication to Pebble Time and Pebble Time 2.

- **Retrograde Minute Hand:** Sweeps across a 270° speedometer-style arch from 00 to 60 and snaps back to 00 at the top of each hour.
- **Jump-Hour Porthole:** Recessed circular window displays the current hour in 12-hour format (1–12) by default, with a settings toggle in the Pebble app to switch between 12-hour and 24-hour (0–23) display.
- **Date Window:** Recessed rectangular date aperture centered between the minute pivot and jump-hour porthole displays the day of the month.
- **Vintage Mint Colorway:** Soft mint dial, dark forest green stadium arch and numerals, and vivid orange minute ticks and baton hand.
- **Battery Friendly:** Updates once per minute (`MINUTE_UNIT`), with only a brief 0.35s flyback sweep on hour rollovers.

## Release Notes (v1.0.5)
Added Pebble Weather Plugin support (`manifestVersion: 2`, `Location` permission, zero API keys needed) with two toggleable displays: a top-right rounded weather pill (Icon & Temp, Temp Only, or Off; automatically hidden when the Bluetooth disconnect alert dot is active) and a wrist-flick date window weather peek (`Weather, Battery & Steps` or `Weather Only`). Includes temperature unit override (`Auto`, `°F`, `°C`), vector condition icons, 3-hour flash cache, and Quick View minimum-size protection.

## Upload Checklist
1. **Release `.pbw`:** `dist/pebblescope.pbw`
2. **Basalt Screenshot (144×168):** `dist/screenshot_basalt.png`
3. **Emery Screenshot (200×228):** `dist/screenshot_emery.png`
4. **Icons (optional for watchfaces):** `dist/icon_80x80.png`, `dist/icon_144x144.png`
