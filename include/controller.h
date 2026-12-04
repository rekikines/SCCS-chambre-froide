#pragma once
#include "sensors.h"

enum SystemState { ST_NORMAL, ST_COOLING, ST_DOOR_OPEN, ST_ALARM };
enum AlarmCause  { CAUSE_NONE, CAUSE_SENSOR, CAUSE_TEMP, CAUSE_DOOR };

struct Thresholds {
  float coolOn, coolOff, tempCrit;
  uint32_t doorMaxS;
};

struct SystemStatus {
  SystemState state = ST_NORMAL;
  AlarmCause  cause = CAUSE_NONE;
  bool        cooling = false;     
  bool        acked = false;       
  uint8_t     ackedBy = 0;         
  uint32_t    doorOpenSec = 0;     
};
extern Thresholds thresholds;

void controllerBegin();
void controllerUpdate(const SensorData &d, SystemStatus &s);
bool controllerAcknowledge(SystemStatus &s, uint8_t userId);   
const char *stateName(SystemState s);
const char *causeName(AlarmCause c);
