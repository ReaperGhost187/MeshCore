# Verification Checklist — RAK3401 Shared Profiles

Hardware-on checks for polish/robustness. Build first (`scripts/build-all-profiles.ps1`), flash locally, then run each section. **Do not flash from CI.**

Common stack: RAK3401 + RAK13302 + RAK19007. Antenna attached before TX. Battery or EX_5V required for high PA power.

## 1. PA enable timing & safe startup

**Profiles:** any of the three

| Step | Action | Pass criteria |
|---|---|---|
| 1.1 | Cold boot with solid battery (>3.7 V) + antenna | Serial shows normal boot; radio init succeeds (no `radio init failed`) |
| 1.2 | Measure / observe boot order | `PIN_3V3_EN` high before FEM enable; FEM (`SX126X_POWER_EN` / IO3) high before first TX |
| 1.3 | Boot with USB only (no battery) if available | Boot may skip voltage lockout via VBUS; PA may be weak — no crash/boot-loop |
| 1.4 | Boot with battery below ~3.3 V (no USB) | Device enters boot-protect SYSTEMOFF (no flash thrash / boot loop) |
| 1.5 | First TX after boot (`advert` / app send) | Packet leaves air; no immediate brownout reset |

Firmware expectations (code-reviewed):

- `RAK3401Board::begin()`: 3V3_S/boost settle **20 ms** → FEM off during `checkBootVoltage` → FEM on + **5 ms** settle
- TX path asserts rails in `onBeforeTransmit()`; CTX remains SX1262 DIO2 hardware switch
- GPS probe **must not** drop `WB_IO2` or touch `WB_IO4`/`WB_IO5` on this stack

## 2. Brownout under repeated 1 W transmissions

**Profiles:** companions (TX 22) and/or repeater with `set tx 22`

| Step | Action | Pass criteria |
|---|---|---|
| 2.1 | Charge battery ≥4.0 V, set `set tx 22`, send repeated adverts/flood for ≥5 min | Node stays up; mesh peers hear traffic |
| 2.2 | Watch serial for `PWRMGT: TX warning VBAT=...` | Warnings acceptable under sag; no hard lockup |
| 2.3 | Repeat at lower state of charge (~3.6–3.7 V) | Prefer lower `set tx` if PA collapses; node should not corrupt FS |
| 2.4 | Confirm runtime TX still adjustable | `set tx 14` then `get tx` (or app equivalent) applies without rebuild |

Notes:

- Boot lockout threshold is **3300 mV** (`PWRMGT_VOLTAGE_BOOTLOCK`)
- TX warn threshold is **3600 mV** (`RAK13302_TX_WARN_MV`)
- Full ~30 dBm needs adequate pack / EX_5V; USB-only is not a 1 W test

## 3. Watchdog recovery (David repeater)

**Profile:** `david-repeater-rak12501`

| Step | Action | Pass criteria |
|---|---|---|
| 3.1 | Boot, serial: `reliability` | Shows `reboot_count`, `wdt=armed`, `timeout_s=60` |
| 3.2 | Note `reboot_count=N`, run `wdt test` | Reply confirms feed stopped |
| 3.3 | Wait ≤ ~60–70 s | Device resets; boot log `last_reset_watchdog=yes` |
| 3.4 | Run `reliability` again | `reboot_count=N+1` persisted across WDT reset |

## 4. GPS detection

### 4.1 Everett — RAK12500 (`everett-companion-rak12500`)

| Step | Action | Pass criteria |
|---|---|---|
| 4.1.1 | RAK12500 in Slot A, antenna outdoors/window | Boot detects GNSS (I2C u-blox preferred) |
| 4.1.2 | Companion app / UI GPS setting | GPS available; location updates when active |
| 4.1.3 | Confirm PA still works after GPS init | LoRa TX/RX still functions (IO2 never left low) |

### 4.2 David — RAK12501 (`david-companion-rak12501` / repeater)

| Step | Action | Pass criteria |
|---|---|---|
| 4.2.1 | RAK12501 in Slot A | Boot detects UART/NMEA (`Serial GPS / RAK12501`) |
| 4.2.2 | Companion: GPS on + sky view | Fix / coordinates appear |
| 4.2.3 | Repeater: default GPS off, fixed lat/lon | `gps` reports off; `set lat` / `set lon` (or prefs) used for advert location |
| 4.2.4 | Repeater optional low-duty | `gps on` + interval prefs work without killing PA rail |

## 5. BLE / companion behavior

**Profiles:** `everett-companion-rak12500`, `david-companion-rak12501`

| Step | Action | Pass criteria |
|---|---|---|
| 5.1 | Power on, scan BLE | Advertises as `W7EWH Companion` / `David Companion` |
| 5.2 | Pair with MeshCore app (PIN `123456` unless randomized with display) | Connect + sync contacts/channels |
| 5.3 | Send/receive message via LoRa through companion | End-to-end OK |
| 5.4 | Disconnect / reconnect BLE | Recovers without hard reset |
| 5.5 | Adjust TX from app | Power change sticks across reconnect |

## 6. Repeater mode (David)

**Profile:** `david-repeater-rak12501`

| Step | Action | Pass criteria |
|---|---|---|
| 6.1 | Boot serial shows identity / pubkey | Name defaults toward `David Repeater` |
| 6.2 | No continuous companion BLE UART service | Reduced BLE activity (OTA only if `start ota`) |
| 6.3 | `advert` / zero-hop advert | Neighbors see repeater |
| 6.4 | Two companions via repeater path | Multi-hop / repeat works |
| 6.5 | `get airtime` / duty settings | Conservative default (`DEFAULT_AIRTIME_FACTOR=3.0` on fresh prefs) |
| 6.6 | `set tx` 10–22 | Not hard-locked to 1 W; default build is 14 |

## Serial helpers (repeater)

```
reliability
wdt test
ver
advert
set tx 14
gps
```

## Code polish applied for this phase

1. PA-safe GPS probe on `RAK_3401` (Slot A / IO2 only; never IO4 RESET or IO5 BUSY)
2. Never drop IO2 for GPS sleep on RAK13302 stack
3. Longer UART NMEA wait for RAK12501
4. Safer FEM/boost startup timing + TX rail assert + VBAT warn
5. Watchdog status / starve test CLI + persistent reboot counter
