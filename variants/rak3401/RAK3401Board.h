#pragma once

#include <MeshCore.h>
#include <Arduino.h>
#include <helpers/NRF52Board.h>

// built-ins
#define  PIN_VBAT_READ    5
#ifndef ADC_MULTIPLIER
#define  ADC_MULTIPLIER   (3 * 1.73 * 1.187 * 1000)
#endif

#define PIN_3V3_EN (34)
#define WB_IO2 PIN_3V3_EN

#ifndef RAK13302_TX_WARN_MV
#define RAK13302_TX_WARN_MV 3600
#endif

class RAK3401Board : public NRF52BoardDCDC {
protected:
#ifdef NRF52_POWER_MANAGEMENT
  void initiateShutdown(uint8_t reason) override;
#endif
  uint16_t last_tx_vbat_mv = 0;
  unsigned long last_tx_voltage_warn_ms = 0;
public:
  RAK3401Board() : NRF52Board("RAK3401_OTA") {}
  void begin();

  #define BATTERY_SAMPLES 8

  uint16_t getBattMilliVolts() override {
    analogReadResolution(12);

    uint32_t raw = 0;
    for (int i = 0; i < BATTERY_SAMPLES; i++) {
      raw += analogRead(PIN_VBAT_READ);
    }
    raw = raw / BATTERY_SAMPLES;

    return (ADC_MULTIPLIER * raw) / 4096;
  }

  const char* getManufacturerName() const override {
    return "RAK 3401";
  }

  // Assert PA rails before TX; CTX still comes from SX1262 DIO2 (hardware-timed).
  void onBeforeTransmit() override;

  uint16_t getLastTxBattMilliVolts() const { return last_tx_vbat_mv; }
};
