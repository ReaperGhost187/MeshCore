#if defined(ENABLE_REPEATER_RELIABILITY)

#include "RepeaterReliability.h"

#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>
#include <nrf.h>
#include "RAK3401Board.h"

using namespace Adafruit_LittleFS_Namespace;

extern RAK3401Board board;
#ifdef NRF52_POWER_MANAGEMENT
extern uint32_t g_nrf52_reset_reason;
#endif

static uint32_t g_reboot_count = 0;
static bool g_wdt_started = false;
static bool g_feed_enabled = true;
static bool g_last_reset_was_wdt = false;

static uint32_t loadRebootCount() {
  File file = InternalFS.open(REBOOT_COUNTER_PATH, FILE_O_READ);
  if (!file) {
    return 0;
  }
  uint32_t value = 0;
  size_t n = file.read((uint8_t *)&value, sizeof(value));
  file.close();
  return (n == sizeof(value)) ? value : 0;
}

static void saveRebootCount(uint32_t value) {
  InternalFS.remove(REBOOT_COUNTER_PATH);
  File file = InternalFS.open(REBOOT_COUNTER_PATH, FILE_O_WRITE);
  if (!file) {
    return;
  }
  file.write((uint8_t *)&value, sizeof(value));
  file.close();
}

static void startHardwareWatchdog() {
  // Direct WDT setup for hang recovery. CRV is 32768 Hz ticks; RR0 reloaded in loop.
  const uint32_t ticks = (uint32_t)REPEATER_WDT_TIMEOUT_SEC * 32768UL;
  NRF_WDT->CONFIG =
      (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos) |
      (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos);
  NRF_WDT->CRV = ticks;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
  g_wdt_started = true;
  g_feed_enabled = true;
}

static void feedHardwareWatchdog() {
  if (!g_wdt_started || !g_feed_enabled) {
    return;
  }
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
}

void repeaterReliabilityBegin() {
  // InternalFS must already be mounted by the repeater main().
  g_reboot_count = loadRebootCount() + 1;
  saveRebootCount(g_reboot_count);

#ifdef NRF52_POWER_MANAGEMENT
  // RESETREAS was captured before SystemInit; DOG bit => previous WDT recovery.
  extern uint32_t g_nrf52_reset_reason;
  g_last_reset_was_wdt = (g_nrf52_reset_reason & POWER_RESETREAS_DOG_Msk) != 0;
#else
  g_last_reset_was_wdt = (NRF_POWER->RESETREAS & POWER_RESETREAS_DOG_Msk) != 0;
#endif

  Serial.print("RELIABILITY: reboot_count=");
  Serial.println(g_reboot_count);
  Serial.print("RELIABILITY: last_reset_watchdog=");
  Serial.println(g_last_reset_was_wdt ? "yes" : "no");
#ifdef NRF52_POWER_MANAGEMENT
  Serial.print("RELIABILITY: boot_vbat_mv=");
  Serial.println(board.getBootVoltage());
#endif

  startHardwareWatchdog();
  feedHardwareWatchdog();

  Serial.print("RELIABILITY: watchdog enabled, timeout_sec=");
  Serial.println(REPEATER_WDT_TIMEOUT_SEC);
}

void repeaterReliabilityLoop() {
  feedHardwareWatchdog();
}

uint32_t repeaterReliabilityGetRebootCount() {
  return g_reboot_count;
}

void repeaterReliabilityStopFeeding() {
  g_feed_enabled = false;
  Serial.println("RELIABILITY: WDT feeding stopped — expect recovery reset");
}

bool repeaterReliabilityHandleCommand(const char* command, char* reply) {
  if (memcmp(command, "reliability", 11) == 0 && (command[11] == 0 || command[11] == ' ')) {
    sprintf(reply,
            "reboot_count=%lu wdt=%s last_wdt_reset=%s timeout_s=%u",
            (unsigned long)g_reboot_count,
            g_wdt_started ? (g_feed_enabled ? "armed" : "test-starve") : "off",
            g_last_reset_was_wdt ? "yes" : "no",
            (unsigned)REPEATER_WDT_TIMEOUT_SEC);
    return true;
  }
  if (memcmp(command, "wdt test", 8) == 0) {
    repeaterReliabilityStopFeeding();
    strcpy(reply, "OK - WDT feed stopped; wait for watchdog reset");
    return true;
  }
  return false;
}

#endif
