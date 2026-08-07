#pragma once

#if defined(ENABLE_REPEATER_RELIABILITY)

#include <Arduino.h>
#include <stdint.h>

#ifndef REPEATER_WDT_TIMEOUT_SEC
#define REPEATER_WDT_TIMEOUT_SEC 60
#endif

// Persistent reboot counter path on InternalFS
#ifndef REBOOT_COUNTER_PATH
#define REBOOT_COUNTER_PATH "/reboot.cnt"
#endif

void repeaterReliabilityBegin();
void repeaterReliabilityLoop();
uint32_t repeaterReliabilityGetRebootCount();
bool repeaterReliabilityHandleCommand(const char* command, char* reply);

// Test helper: stop feeding WDT so recovery can be observed (serial CLI).
void repeaterReliabilityStopFeeding();

#endif
