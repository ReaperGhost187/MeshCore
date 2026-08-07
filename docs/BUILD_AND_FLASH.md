# Build and Flash — W7EWH / David RAK3401 Profiles

## Prerequisites

- PlatformIO Core 6.x (`pio`)
- Python 3
- Git
- USB data cable
- Optional: [adafruit-nrfutil](https://github.com/adafruit/Adafruit_nRF52_nrfutil) / UF2 drag-drop for nRF52840

## Build all three profiles

From the repository root:

### Windows (PowerShell)

```powershell
.\scripts\build-all-profiles.ps1
```

### Linux / macOS / Git Bash

```bash
chmod +x scripts/build-all-profiles.sh
./scripts/build-all-profiles.sh
```

### Manual PlatformIO commands

```bash
pio run -e everett-companion-rak12500
pio run -e david-companion-rak12501
pio run -e david-repeater-rak12501
```

Artifacts land under `.pio/build/<env>/` and are copied by the scripts into:

```
dist/everett-companion-rak12500/
dist/david-companion-rak12501/
dist/david-repeater-rak12501/
```

Typical files:

| File | Use |
|---|---|
| `firmware.hex` | SoftDevice-aware flash tools / `adafruit-nrfutil` |
| `firmware.zip` | DFU package (when produced) |
| `firmware.elf` | Debug symbols |

## Flashing (do not auto-flash from CI)

**This project’s build scripts intentionally do not flash hardware.**

### Option A — UF2 (if bootloader presents a drive)

1. Double-tap RESET on the RAK3401 to enter bootloader.
2. Copy the UF2 (if your build/tooling produces one) or use the MeshCore / Adafruit DFU flow for your bootloader revision.
3. Board remounts / reboots when done.

### Option B — PlatformIO upload (local only)

With the board in bootloader / DFU mode and the correct COM port:

```bash
pio run -e everett-companion-rak12500 -t upload
pio run -e david-companion-rak12501 -t upload
pio run -e david-repeater-rak12501 -t upload
```

### Option C — MeshCore web / desktop flasher

Use the official MeshCore flasher with the matching `.hex` / DFU zip from `dist/<profile>/` if your toolchain expects those formats.

## Post-flash configuration tips

### Companions

- BLE name follows `ADVERT_NAME` (`W7EWH Companion` / `David Companion`).
- Pair with the MeshCore mobile app; default BLE PIN build flag is `123456` (randomize on devices with a display when using the stock companion logic).
- TX power: change in-app / CLI (`set tx` / radio TX commands) — range up to `MAX_LORA_TX_POWER=22` (≈1 W with RAK13302 FEM when supply allows).

### David repeater

- Identity: `David Repeater`
- Default GPS off; advert lat/lon start at `0.0` (set real fixed coordinates via CLI/prefs).
- For low-duty GNSS later: enable GPS and set `gps_interval` via MeshCore repeater prefs/CLI.
- Conservative airtime factor default: `3.0`
- Default SX1262 drive: `14` dBm (raise carefully toward 22 only with solid PA power)
- Serial boot log includes `RELIABILITY: reboot_count=...` and watchdog enable confirmation

## GitHub Actions

Workflow: `.github/workflows/build-w7ewh-profiles.yml`

Runs `scripts/build-all-profiles.sh` and uploads `dist/` as an artifact. It does **not** flash devices.
