# Hardware Matrix — RAK3401 Shared Stack

## Common stack (all three targets)

| Module | Part | Notes | Upstream support |
|---|---|---|---|
| Core | **RAK3401** | nRF52840 WisBlock Core (no onboard LoRa) | MeshCore `variants/rak3401` + `boards/rak3401.json` |
| LoRa | **RAK13302** | SX1262 + SKY66122 1 W FEM | MeshCore RAK3401 variant (`SX126X_POWER_EN` on IO3 / P0.21, DIO2 RF switch, `SX126X_REGISTER_PATCH`) |
| Base | **RAK19007** | WisBlock Base; Slot A UART1 / IO2 = 3V3_S | GPS power rail + Serial1 mapping used by MeshCore WisBlock GPS probe |

Pin / FEM control used by MeshCore (do not invent alternate mappings):

| Signal | WisBlock / GPIO | Purpose |
|---|---|---|
| `PIN_3V3_EN` / `WB_IO2` | P0.34 | 3V3_S peripherals **and** RAK13302 5 V boost enable — must stay HIGH while radio runs |
| `SX126X_POWER_EN` | P0.21 (IO3) | SKY66122 CSD+CPS FEM enable |
| SX1262 DIO2 | RF switch / CTX | Hardware TX/RX switch (no software PA GPIO toggle) |
| LoRa SPI | SPI1 (SCK 3, MISO 29, MOSI 30), NSS 26 | Radio SPI |
| DIO1 / BUSY / RESET | 10 / 9 / 4 | Radio IRQ / busy / reset |
| GNSS UART | Serial1 RX15 / TX16 | Slot A UART on RAK19007 |
| GNSS I2C | Wire SDA13 / SCL14 @ `0x42` | RAK12500 u-blox path |

## Per-target GNSS

| Target | GNSS module | Chip / interface | MeshCore path |
|---|---|---|---|
| `everett-companion-rak12500` | **RAK12500** | u-blox ZOE-M8Q — I2C + UART | `RAK_BOARD` enables WisBlock probe: I2C u-blox first, UART fallback |
| `david-companion-rak12501` | **RAK12501** | Quectel L76K — **UART only** | Same WisBlock probe; I2C fails, Serial1 NMEA used |
| `david-repeater-rak12501` | **RAK12501** | UART; default GPS **off** / fixed advert lat/lon | Supports GNSS hardware but defaults to fixed position (`ADVERT_LAT/LON=0.0`) and `gps_enabled=0` until configured; optional low-duty via `gps_interval` CLI prefs |

### Official product notes

- RAK12500 and RAK12501 are both official WisBlock GNSS modules.
- RAK12501 is UART-only (Quectel L76K). Custom I2C GNSS code will not talk to RAK12501.
- MeshCore’s `EnvironmentSensorManager::rakGPSInit()` probes I2C then UART when `-D RAK_BOARD` is set.
- On **RAK3401 + RAK13302**, GPS probe is restricted to **Slot A / WB_IO2** only. IO4 is SX126X_RESET and IO5 is SX126X_BUSY — probing them is unsafe. IO2 is never driven low for GPS sleep because it also enables the RAK13302 5 V PA boost.

## Feature matrix

| Feature | Everett companion | David companion | David repeater |
|---|---|---|---|
| Firmware role | Companion BLE | Companion BLE | Repeater |
| BLE companion UI link | Yes | Yes | No (reduced BLE; OTA only if started) |
| GPS default | On (`FORCE_GPS_ALIVE` / `PERSISTANT_GPS`) | On | Off / fixed position (low duty optional) |
| Default SX1262 TX (`LORA_TX_POWER`) | 22 dBm default (runtime adjustable ≤22) | 22 dBm default (runtime adjustable ≤22) | **14 dBm** default (runtime adjustable ≤22; not locked to 1 W) |
| Brownout-safe boot | Yes (`NRF52_POWER_MANAGEMENT`) | Yes | Yes |
| Hardware watchdog | — | — | Yes (`ENABLE_REPEATER_RELIABILITY`, 60 s) |
| Persistent reboot counter | — | — | Yes (`/reboot.cnt` on InternalFS) |
| Duty cycle default | Companion defaults | Companion defaults | Conservative `DEFAULT_AIRTIME_FACTOR=3.0` (~25% airtime budget) |
| Advert identity | `W7EWH Companion` | `David Companion` | `David Repeater` |

## Regulatory / RF safety

- Always attach the LoRa antenna before TX.
- Full ~30 dBm PA output requires adequate battery / 5 V supply on the RAK13302 path.
- Prefer lower `tx_power_dbm` when supply is marginal; MeshCore CLI/app can change TX power without rebuilding.
