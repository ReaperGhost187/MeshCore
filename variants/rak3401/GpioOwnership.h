#pragma once

/**
 * RAK3401 + RAK13302 + RAK19007 GPIO ownership contract.
 *
 * Rule: each physical pin has exactly one primary owner at runtime.
 * Shared aliases are documented below and must not be driven by a second subsystem.
 */

#include <stdint.h>

// ---- Primary ownership (Arduino pin numbers / P0/P1 indices) ----

// LoRa SX1262 (RAK13302 SPI1)
#ifndef RAK_GPIO_LORA_SCK
#define RAK_GPIO_LORA_SCK   3    // P0.03 — SPI1 SCK  (also aliased as PIN_QSPI_SCK in BSP template)
#endif
#ifndef RAK_GPIO_LORA_MISO
#define RAK_GPIO_LORA_MISO  29   // P0.29 — SPI1 MISO (also PIN_QSPI_IO1 / PIN_A3)
#endif
#ifndef RAK_GPIO_LORA_MOSI
#define RAK_GPIO_LORA_MOSI  30   // P0.30 — SPI1 MOSI (also PIN_QSPI_IO0 / PIN_A4)
#endif
#ifndef RAK_GPIO_LORA_NSS
#define RAK_GPIO_LORA_NSS   26   // P0.26 — SX126X_CS (also PIN_QSPI_CS)
#endif
#ifndef RAK_GPIO_LORA_RESET
#define RAK_GPIO_LORA_RESET 4    // P0.04 — SX126X_RESET == historical WB_IO4 (UNAVAILABLE as WisBlock IO)
#endif
#ifndef RAK_GPIO_LORA_BUSY
#define RAK_GPIO_LORA_BUSY  9    // P0.09 — SX126X_BUSY == WB_IO5/NFC1 (UNAVAILABLE as WisBlock IO)
#endif
#ifndef RAK_GPIO_LORA_DIO1
#define RAK_GPIO_LORA_DIO1  10   // P0.10 — SX126X_DIO1 IRQ == NFC2
#endif

// PA / FEM (RAK13302)
#ifndef RAK_GPIO_FEM_CSD
#define RAK_GPIO_FEM_CSD    21   // P0.21 — WB_IO3 / SX126X_POWER_EN (SKY66122 CSD+CPS)
#endif
#ifndef RAK_GPIO_3V3S_PA
#define RAK_GPIO_3V3S_PA    34   // P0.34 — WB_IO2 / PIN_3V3_EN (3V3_S + RAK13302 5V boost)
#endif

// GNSS (Slot A on RAK19007)
#ifndef RAK_GPIO_GPS_RX
#define RAK_GPIO_GPS_RX     15   // P0.15 — Serial1 RX
#endif
#ifndef RAK_GPIO_GPS_TX
#define RAK_GPIO_GPS_TX     16   // P0.16 — Serial1 TX
#endif
#ifndef RAK_GPIO_GPS_PPS
#define RAK_GPIO_GPS_PPS    17   // P0.17 — WB_IO1 PPS (input only)
#endif

// Board buses / UI
#ifndef RAK_GPIO_I2C_SDA
#define RAK_GPIO_I2C_SDA    13   // P0.13
#endif
#ifndef RAK_GPIO_I2C_SCL
#define RAK_GPIO_I2C_SCL    14   // P0.14
#endif
#ifndef RAK_GPIO_VBAT
#define RAK_GPIO_VBAT       5    // P0.05 — ADC + LPCOMP AIN3 (time-multiplexed)
#endif
#ifndef RAK_GPIO_LED1
#define RAK_GPIO_LED1       35
#endif
#ifndef RAK_GPIO_LED2
#define RAK_GPIO_LED2       36
#endif
#ifndef RAK_GPIO_USER_BTN_ANA
#define RAK_GPIO_USER_BTN_ANA 31 // P0.31 — companion UI analog button (also PIN_A1/A5 alias)
#endif

#if defined(__cplusplus)
static_assert(RAK_GPIO_LORA_RESET == 4, "LoRa RESET ownership");
static_assert(RAK_GPIO_LORA_BUSY == 9, "LoRa BUSY ownership");
static_assert(RAK_GPIO_LORA_DIO1 == 10, "LoRa DIO1 ownership");
static_assert(RAK_GPIO_FEM_CSD == 21, "FEM CSD ownership");
static_assert(RAK_GPIO_3V3S_PA == 34, "3V3_S/PA boost ownership");
static_assert(RAK_GPIO_VBAT == 5, "VBAT sense ownership");

// Compile-time conflict detectors for this hardware stack
static_assert(RAK_GPIO_LORA_RESET != RAK_GPIO_FEM_CSD, "RESET/FEM collision");
static_assert(RAK_GPIO_LORA_BUSY != RAK_GPIO_FEM_CSD, "BUSY/FEM collision");
static_assert(RAK_GPIO_3V3S_PA != RAK_GPIO_LORA_RESET, "PA boost/RESET collision");
static_assert(RAK_GPIO_GPS_RX != RAK_GPIO_LORA_DIO1, "GPS/LoRa IRQ collision");
#endif

/**
 * Shared / aliased pins (FLAGGED — not exclusive logical names):
 *
 * | Pin | Owners / aliases | Policy |
 * |-----|------------------|--------|
 * | 4   | SX126X_RESET, WB_IO4 | LoRa only — do not use as WisBlock IO |
 * | 9   | SX126X_BUSY, WB_IO5, NFC1 | LoRa only |
 * | 10  | SX126X_DIO1, NFC2 | LoRa IRQ only |
 * | 26  | SX126X_CS, PIN_QSPI_CS | LoRa CS only (no QSPI flash on RAK3401) |
 * | 3/29/30 | SPI1 + QSPI template aliases | LoRa SPI1 only |
 * | 34  | PIN_3V3_EN, WB_IO2, GPS rail, PA 5V boost | Power rail owner = board/PA; GPS must not drive low |
 * | 5   | VBAT ADC, LPCOMP AIN3 | ADC at runtime; LPCOMP only in SYSTEMOFF wake config |
 * | 31  | PIN_A1, PIN_A5, PIN_USER_BTN_ANA | UI button when companion UI enabled |
 */
