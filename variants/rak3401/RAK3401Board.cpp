#include <Arduino.h>
#include <Wire.h>

#include "RAK3401Board.h"

#ifdef NRF52_POWER_MANAGEMENT
// Static configuration for power management
// Values set in variant.h defines
const PowerMgtConfig power_config = {
  .lpcomp_ain_channel = PWRMGT_LPCOMP_AIN,
  .lpcomp_refsel = PWRMGT_LPCOMP_REFSEL,
  .voltage_bootlock = PWRMGT_VOLTAGE_BOOTLOCK
};

void RAK3401Board::initiateShutdown(uint8_t reason) {
  // Shutdown order (interrupt / rail safety):
  // 1) Drop FEM first so PA cannot transmit while rails collapse
  // 2) Drop 3V3_S / 5V boost (GPS + PA supply)
  // 3) Optionally arm LPCOMP/VBUS wake, then SYSTEMOFF
  // SoftDevice/BLE and GPS must already be quiescent; callers should not
  // start BLE OTA or GPS probe during this path.
  digitalWrite(SX126X_POWER_EN, LOW);
  delay(1);
  digitalWrite(PIN_3V3_EN, LOW);

  if (reason == SHUTDOWN_REASON_LOW_VOLTAGE ||
      reason == SHUTDOWN_REASON_BOOT_PROTECT) {
    configureVoltageWake(power_config.lpcomp_ain_channel, power_config.lpcomp_refsel);
  }

  enterSystemOff(reason);
}
#endif

void RAK3401Board::begin() {
  NRF52BoardDCDC::begin();
  pinMode(PIN_VBAT_READ, INPUT);
#ifdef PIN_USER_BTN
  pinMode(PIN_USER_BTN, INPUT_PULLUP);
#endif

#ifdef PIN_USER_BTN_ANA
  pinMode(PIN_USER_BTN_ANA, INPUT_PULLUP);
#endif

#if defined(PIN_BOARD_SDA) && defined(PIN_BOARD_SCL)
  Wire.setPins(PIN_BOARD_SDA, PIN_BOARD_SCL);
#endif

  Wire.begin();

  // PIN_3V3_EN (WB_IO2, P0.34) controls the 3V3_S switched peripheral rail
  // AND the 5V boost regulator (U5) on the RAK13302 that powers the SKY66122 PA.
  // Must stay HIGH during radio operation — do not toggle for power saving.
  pinMode(PIN_3V3_EN, OUTPUT);
  digitalWrite(PIN_3V3_EN, HIGH);
  delay(20);  // allow 5V boost / 3V3_S rail to settle before enabling FEM

  // Enable SKY66122-11 FEM on the RAK13302 module.
  // CSD and CPS are tied together on the RAK13302 PCB, routed to IO3 (P0.21).
  // HIGH = FEM active (LNA for RX, PA path available for TX).
  // TX/RX switching (CTX) is handled by SX1262 DIO2 via SetDIO2AsRfSwitchCtrl.
  pinMode(SX126X_POWER_EN, OUTPUT);
  digitalWrite(SX126X_POWER_EN, LOW);  // known-safe state during boot voltage check
#ifdef NRF52_POWER_MANAGEMENT
  // Boot voltage protection check (may not return if voltage too low)
  // Configure FEM pin as output first, but keep FEM off until voltage is OK.
  checkBootVoltage(&power_config);
#endif
  digitalWrite(SX126X_POWER_EN, HIGH);
  delay(5);  // SKY66122 turn-on margin (tON ~3us typ; bias/rail settle)
}

void RAK3401Board::onBeforeTransmit() {
  // Keep rails asserted; DIO2 still handles CTX TX/RX switching in hardware.
  digitalWrite(PIN_3V3_EN, HIGH);
  digitalWrite(SX126X_POWER_EN, HIGH);

#ifdef NRF52_POWER_MANAGEMENT
  // Runtime brownout awareness for repeated high-power TX (RAK13302 ~1W class).
  // Community testing shows PA path collapses when pack sags near ~3.6V under load.
  const uint16_t mv = getBattMilliVolts();
  last_tx_vbat_mv = mv;
  if (!isExternalPowered() && mv > 1000 && mv < RAK13302_TX_WARN_MV) {
    const unsigned long now = millis();
    if ((now - last_tx_voltage_warn_ms) > 5000UL) {
      last_tx_voltage_warn_ms = now;
      Serial.print("PWRMGT: TX warning VBAT=");
      Serial.print(mv);
      Serial.println(" mV (PA may collapse under 1W load)");
    }
  }
#endif
}
