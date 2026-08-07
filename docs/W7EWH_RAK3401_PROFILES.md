# W7EWH / David RAK3401 Shared Firmware Profiles

One shared MeshCore codebase with three PlatformIO build profiles for the same radio stack:

| Common hardware | Role |
|---|---|
| **RAK3401** WisBlock Core (nRF52840) | MCU + BLE |
| **RAK13302** 1 W LoRa booster (SX1262 + SKY66122) | LoRa RF |
| **RAK19007** WisBlock Base Board | Power / slots |

## Profiles

| Build env | Role | GNSS | Identity |
|---|---|---|---|
| `everett-companion-rak12500` | Companion (BLE) | RAK12500 | `W7EWH Companion` |
| `david-companion-rak12501` | Companion (BLE) | RAK12501 | `David Companion` |
| `david-repeater-rak12501` | Repeater | RAK12501 (fixed/low-duty default) | `David Repeater` |

See:

- [docs/HARDWARE_MATRIX.md](docs/HARDWARE_MATRIX.md)
- [docs/BUILD_AND_FLASH.md](docs/BUILD_AND_FLASH.md)
- [docs/UPSTREAM_VERSION.md](docs/UPSTREAM_VERSION.md)

## Quick build (all three)

```powershell
.\scripts\build-all-profiles.ps1
```

```bash
./scripts/build-all-profiles.sh
```

Binaries are copied to:

```
dist/everett-companion-rak12500/
dist/david-companion-rak12501/
dist/david-repeater-rak12501/
```

## Upstream

Firmware framework: **MeshCore** (`meshcore-dev/MeshCore`).

Official support for **RAK3401 + RAK13302** is present upstream (brownout/boot-voltage protection, SKY66122 FEM enable on IO3, SX1262 DIO2 RF switch, RX register patch). This repository tracks that support; do not use the older local PA-GPIO toggle approach.

## Important power notes (RAK13302)

- Connect a LoRa antenna before powering the radio.
- 1 W TX needs a stable battery / 5 V supply path for the RAK13302 PA (USB alone / 3V3 rail is not enough for full PA current).
- SX1262 `tx_power_dbm` is configurable at runtime; `22` ≈ ~30 dBm at the antenna with the SKY66122 FEM. Profiles do **not** hard-lock TX to 1 W.

## Verification (polish / robustness)

Hardware bring-up checklist: [docs/VERIFICATION_CHECKLIST.md](VERIFICATION_CHECKLIST.md)

GPIO ownership, power sequencing, and interrupt races: [docs/HARDWARE_GPIO_INTERACTIONS.md](HARDWARE_GPIO_INTERACTIONS.md)

Covers PA startup timing, brownout under repeated high-power TX, watchdog recovery, GPS (RAK12500/RAK12501), companion BLE, and David repeater mode.
