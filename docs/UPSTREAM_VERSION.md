# Upstream firmware / version record

## Framework

| Item | Value |
|---|---|
| Upstream project | [meshcore-dev/MeshCore](https://github.com/meshcore-dev/MeshCore) |
| Upstream commit (merged) | `03b6ef4b0de98fc70b49ef10a6d0d61f8381fb7a` |
| Upstream commit date | 2026-07-28 15:41:48 +1200 |
| Upstream subject | Merge pull request #3047 from dg1tal/codex/docs-3044-group-privacy |
| `library.json` version field | `1.10.0` |
| PlatformIO | 6.1.19 (local build host) |

## Hardware support verdict

**Safe to proceed:** upstream MeshCore **does** support **RAK3401 + RAK13302** with:

- Dedicated `variants/rak3401` + `boards/rak3401.json`
- `NRF52_POWER_MANAGEMENT` brownout / boot-voltage protection
- SKY66122 FEM enable on `SX126X_POWER_EN` (IO3 / P0.21)
- SX1262 DIO2-as-RF-switch (no invented PA GPIO toggle)
- `SX126X_REGISTER_PATCH` for SKY66122 RX behavior

This private repo was fast-forwarded to the upstream commit above before adding the three shared profiles.

## GNSS support

| Module | Official hardware | MeshCore handling |
|---|---|---|
| RAK12500 | Yes (u-blox, I2C+UART) | `RAK_BOARD` WisBlock GPS probe (I2C SparkFun u-blox @ 0x42, UART fallback) |
| RAK12501 | Yes (Quectel L76K, UART) | Same probe; UART NMEA path |

## Exact build commands used

```powershell
pio run -e everett-companion-rak12500
pio run -e david-companion-rak12501
pio run -e david-repeater-rak12501
```

Or:

```powershell
.\scripts\build-all-profiles.ps1
```

```bash
./scripts/build-all-profiles.sh
```

Build outputs are copied to `dist/<profile>/`.

Local build completed successfully for all three targets (hex/elf/zip). Binaries were produced from this upstream commit plus the shared-profile changes in `variants/rak3401/`, `RepeaterReliability.*`, repeater reliability hooks, and docs/scripts.
