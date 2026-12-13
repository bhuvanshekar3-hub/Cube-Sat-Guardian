#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include "config.h"
#include "fault_module.h"

static unsigned long recoveryStartTimestamp = 0;

void initStateMachine(TelemetryData &data) {
  data.currentState      = STATE_INIT;
  data.latchedFault      = FAULT_NONE;
  data.payloadActive     = false;
  data.recoveryElapsedMs = 0;
}

void enterSafeMode(TelemetryData &data, FaultCode fault) {
  data.currentState      = STATE_SAFE;
  data.latchedFault      = fault;       // Section 7.3: Latch fault cause
  data.payloadActive     = false;       // FR-07: Immediately shed non-essential load
  data.recoveryElapsedMs = 0;
  recoveryStartTimestamp = 0;
}

void enterRecoveryMode(TelemetryData &data) {
  data.currentState      = STATE_RECOVERY;
  data.payloadActive     = false;       // Keep payload shed until 5s stability passes
  recoveryStartTimestamp = millis();
  data.recoveryElapsedMs = 0;
}

void updateSatelliteState(TelemetryData &data) {
  FaultCode activeFault = evaluateCriticalFaults(data);

  // PRIORITY 1: Any critical fault immediately overrides ANY state (FR-06)
  if (activeFault != FAULT_NONE) {
    enterSafeMode(data, activeFault);
    return;
  }

  // PRIORITY 2-5: Normal, Eclipse, Safe, and Recovery transitions
  switch (data.currentState) {
    case STATE_INIT:
      // Initial sensor check passed -> transition to Eclipse or Normal
      data.currentState  = data.isEclipse ? STATE_ECLIPSE : STATE_NORMAL;
      data.payloadActive = true;
      break;

    case STATE_NORMAL:
      data.payloadActive = true;
      if (data.isEclipse) {
        data.currentState = STATE_ECLIPSE; // FR-04: Eclipse does NOT trigger Safe Mode
      }
      break;

    case STATE_ECLIPSE:
      data.payloadActive = true;
      if (!data.isEclipse) {
        data.currentState = STATE_NORMAL;
      }
      break;

    case STATE_SAFE:
      // Fault remains latched until parameters enter strict recovery band (Section 7.3)
      data.payloadActive = false;
      if (isWithinRecoveryLimits(data)) {
        enterRecoveryMode(data);
      }
      break;

    case STATE_RECOVERY:
      data.payloadActive = false;
      if (!isWithinRecoveryLimits(data)) {
        // Parameters drifted back out of recovery band before 5s finished -> re-latch SAFE
        enterSafeMode(data, data.latchedFault);
      } else {
        data.recoveryElapsedMs = millis() - recoveryStartTimestamp;
        if (data.recoveryElapsedMs >= RECOVERY_HOLD_MS) {
          // 5 seconds of continuous stability verified -> clear fault & restore mission
          data.latchedFault      = FAULT_NONE;
          data.recoveryElapsedMs = 0;
          data.payloadActive     = true;
          data.currentState      = data.isEclipse ? STATE_ECLIPSE : STATE_NORMAL;
        }
      }
      break;
  }
}

#endif