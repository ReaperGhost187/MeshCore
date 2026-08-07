# Hardware GPIO & Interaction Map — RAK3401 Stack

Target hardware: **RAK3401** + **RAK13302** + **RAK19007** (+ RAK12500 or RAK12501 in Slot A).

Contract source: `variants/rak3401/GpioOwnership.h`.

## GPIO ownership (one primary owner)

| GPIO (Arduino #) | Port | Primary owner | Also named / aliased | Shared? |
|---|---|---|---|---|
| 3 | P0.03 | LoRa SPI1 SCK | `PIN_QSPI_SCK` (unused flash template) | Alias only — LoRa owns |
| 4 | P0.04 | **LoRa RESET** | `WB_IO4` | **YES — do not use as WisBlock IO** |
| 5 | P0.05 | VBAT ADC | LPCOMP AIN3 (SYSTEMOFF wake only) | **Time-mux** ADC↔LPCOMP |
| 9 | P0.09 | **LoRa BUSY** | `WB_IO5`, `NFC1` | **YES — LoRa only** |
| 10 | P0.10 | **LoRa DIO1 IRQ** | `NFC2` | **YES — LoRa IRQ only** |
| 13 | P0.13 | I2C SDA | GNSS I2C (RAK12500), OLED, RTC | Shared bus, multi-drop OK |
| 14 | P0.14 | I2C SCL | same | Shared bus |
| 15 | P0.15 | GPS UART RX | Serial1 | GPS |
| 16 | P0.16 | GPS UART TX | Serial1 | GPS |
| 17 | P0.17 | GPS PPS in | WB_IO1 | GPS input |
| 21 | P0.21 | **FEM CSD/CPS** | `SX126X_POWER_EN`, WB_IO3 | PA/FEM |
| 26 | P0.26 | LoRa NSS/CS | `PIN_QSPI_CS` | Alias only — LoRa owns |
| 29 | P0.29 | LoRa SPI1 MISO | QSPI/A3 aliases | LoRa |
| 30 | P0.30 | LoRa SPI1 MOSI | QSPI/A4 aliases | LoRa |
| 31 | P0.31 | Companion UI btn | `PIN_A1`/`PIN_A5`/`PIN_USER_BTN_ANA` | UI when enabled |
| 34 | P0.34 | **3V3_S + PA 5V boost** | `PIN_3V3_EN`, `WB_IO2` | **YES — power rail; GPS must not drive LOW** |
| 35 | P1.03 | LED1 | | LED |
| 36 | P1.04 | LED2 | | LED |

SX1262 **DIO2→CTX** is an on-module RF connection (not a host GPIO). Host must not bit-bang PA TX/RX.

## Interaction diagram

```mermaid
flowchart TB
  subgraph MCU["RAK3401 nRF52840"]
    CPU[CPU / SoftDevice]
    WDT[App WDT - repeater]
    ADC[ADC VBAT P0.05]
    LPCOMP[LPCOMP AIN3 - SYSTEMOFF wake]
    SPI1[SPI1]
    I2C[I2C0]
    UART1[Serial1]
    GPIO[GPIO]
  end

  subgraph LORA["RAK13302 LoRa"]
    SX[SX1262]
    FEM[SKY66122 FEM]
    BOOST[5V boost U5]
  end

  subgraph GPSBOX["Slot A GNSS"]
    GPS12500[RAK12500 I2C+UART]
    GPS12501[RAK12501 UART]
  end

  subgraph BASE["RAK19007"]
    RAIL[3V3_S rail]
  end

  CPU --> SPI1
  SPI1 -->|SCK 3 MOSI 30 MISO 29 NSS 26| SX
  GPIO -->|RESET 4| SX
  GPIO -->|BUSY 9| SX
  GPIO -->|DIO1 IRQ 10| SX
  SX -->|DIO2 CTX on-module| FEM
  GPIO -->|IO3 / P0.21 FEM enable| FEM
  GPIO -->|IO2 / P0.34| RAIL
  RAIL --> BOOST
  BOOST --> FEM
  RAIL --> GPS12500
  RAIL --> GPS12501
  I2C -->|0x42| GPS12500
  UART1 -->|15/16| GPS12500
  UART1 -->|15/16| GPS12501
  ADC --> CPU
  LPCOMP -.->|only after brownout shutdown| CPU
  WDT --> CPU
  CPU -->|BLE SoftDevice - companions| BLE[BLE radio]
```

## Power sequencing

### Boot (safe order)

1. `initVariant()` — LED off, **IO2/3V3_S HIGH**
2. `RAK3401Board::begin()`
   - DCDC enable
   - I2C begin
   - Assert **IO2** HIGH, settle **20 ms** (boost + 3V3_S)
   - FEM pin OUTPUT **LOW**
   - `checkBootVoltage()` (may SYSTEMOFF if VBAT &lt; 3300 mV and no VBUS)
   - FEM **HIGH**, settle **5 ms**
3. `radio_init()` — SX1262 SPI + DIO1 ISR attach
4. Filesystem / mesh prefs
5. **GPS/sensors** (companions: before BLE; repeater: before WDT)
6. BLE SoftDevice (companions only)
7. Watchdog arm (David repeater only)

### Radio TX

1. `onBeforeTransmit()` re-asserts IO2 + FEM HIGH
2. Optional VBAT warn if &lt; 3600 mV
3. SX1262 TX; **DIO2→CTX** switches FEM path in hardware
4. `onAfterTransmit()` — no host PA GPIO toggle required

### GPS

- Probe **Slot A / IO2 only** on this stack
- Never drive IO2 LOW (would kill PA boost)
- Never probe IO4/IO5 (RESET/BUSY)

### Brownout / sleep / wake

| Mode | Behavior |
|---|---|
| Boot protect | FEM off path → IO2 low → LPCOMP+VBUS wake → SYSTEMOFF |
| Runtime sleep (nRF idle) | `sd_app_evt_wait` / WFE; LoRa IRQ or BLE can wake |
| Wake from boot-protect | LPCOMP up or VBUS |

### Shutdown order

1. FEM CSD LOW  
2. Short delay  
3. IO2 / 3V3_S LOW  
4. LPCOMP arm if voltage reason  
5. SYSTEMOFF  

## Interrupt / startup race analysis

| Actors | Risk | Mitigation |
|---|---|---|
| LoRa DIO1 ISR vs main loop | Flag-only ISR (`setFlag`) | Keep ISR minimal (already) |
| GPS Serial1/I2C probe vs BLE SoftDevice | Probe delays during advertising | Companions now start **sensors before BLE** |
| GPS vs LoRa | Shared IO2 historically | PA-safe GPS policy; IO2 stays HIGH |
| WDT vs BLE | Companion BLE + app WDT | WDT **only** on repeater build (no companion BLE stack) |
| WDT vs GPS | Long NMEA wait | WDT armed **after** GPS init on repeater |
| ADC vs LPCOMP on P0.05 | Dual use | ADC while running; LPCOMP only in SYSTEMOFF config |
| SoftDevice vs raw WDT | Possible coexistence issues | Repeater avoids BLE; feed WDT in main loop |

## Static analysis

- Global MeshCore `arduino_base` uses `-w` (warnings off).
- RAK3401 profiles **`build_unflags = -w`** and enable `-Wall -Wextra -Wpointer-arith -Werror=return-type -Werror=uninitialized`. Framework-noisy checks (`-Wshadow`, `-Wundef`, `-Wsign-compare`, `-Wreorder`) are suppressed as not practical on Arduino/nRF52.
- Real issues fixed under these flags:
  - `PIN_GPS_RX`/`PIN_GPS_TX` redefine overwriting MeshCore UART mapping
  - `ADC_MULTIPLIER` conflict (`1.73` in `variant.h` vs board mV formula)
  - `RAK12035_SoilMoisture::sensor_on()` missing `return true` (`-Werror=return-type`)
  - `MicroNMEALocationProvider` ctor member init order
- `clang-tidy` is **not installed** on this build host; rely on GCC warnings + GPIO `static_assert`s in `GpioOwnership.h`.

## Related docs

- [HARDWARE_MATRIX.md](HARDWARE_MATRIX.md)
- [VERIFICATION_CHECKLIST.md](VERIFICATION_CHECKLIST.md)
- [nrf52_power_management.md](nrf52_power_management.md)
