#include "controller.h"
#include "config.h"

Thresholds thresholds;

static bool       tempAlarm = false;      
static uint32_t   doorOpenSince = 0;
static bool       doorTiming = false;
static AlarmCause prevCause = CAUSE_NONE;

void controllerBegin() {
  thresholds = { DEFAULT_COOL_ON, DEFAULT_COOL_OFF, DEFAULT_TEMP_CRIT, DEFAULT_DOOR_MAX_S };
}

void controllerUpdate(const SensorData &d, SystemStatus &s) {
  uint32_t now = millis();

  if (d.doorOpen) {
    if (!doorTiming) { doorTiming = true; doorOpenSince = now; }
    s.doorOpenSec = (now - doorOpenSince) / 1000;
  } else {
    doorTiming = false;
    s.doorOpenSec = 0;
  }
  bool doorAlarm = d.doorOpen && s.doorOpenSec >= thresholds.doorMaxS;

  if (d.tempValid) {
    if (d.tempStorage >= thresholds.coolOn)       s.cooling = true;
    else if (d.tempStorage <= thresholds.coolOff) s.cooling = false;

    if (d.tempStorage > thresholds.tempCrit)                       tempAlarm = true;
    else if (d.tempStorage < thresholds.tempCrit - TEMP_CRIT_HYST) tempAlarm = false;
  } else {
    s.cooling = false;   
    tempAlarm = false;
  }

  bool sensorFault = !d.tempValid && millis() > SENSOR_GRACE_MS;
  if (sensorFault)     s.cause = CAUSE_SENSOR;
  else if (tempAlarm)  s.cause = CAUSE_TEMP;
  else if (doorAlarm)  s.cause = CAUSE_DOOR;
  else                 s.cause = CAUSE_NONE;

  if (s.cause != prevCause) { s.acked = false; s.ackedBy = 0; prevCause = s.cause; }

  if (s.cause != CAUSE_NONE) s.state = ST_ALARM;
  else if (d.doorOpen)       s.state = ST_DOOR_OPEN;
  else if (s.cooling)        s.state = ST_COOLING;
  else                       s.state = ST_NORMAL;
}

bool controllerAcknowledge(SystemStatus &s, uint8_t userId) {
  if (s.state == ST_ALARM && !s.acked) { s.acked = true; s.ackedBy = userId; return true; }
  return false;
}

const char *stateName(SystemState s) {
  switch (s) {
    case ST_NORMAL:    return "NORMAL";
    case ST_COOLING:   return "COOLING";
    case ST_DOOR_OPEN: return "DOOR_OPEN";
    default:           return "ALARM";
  }
}
const char *causeName(AlarmCause c) {
  switch (c) {
    case CAUSE_SENSOR: return "SENSOR";
    case CAUSE_TEMP:   return "TEMP";
    case CAUSE_DOOR:   return "DOOR";
    default:           return "-";
  }
}
