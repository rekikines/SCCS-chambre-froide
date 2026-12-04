#pragma once
#include "controller.h"

void alarmBegin();
void alarmUpdate(const SystemStatus &s);   // LEDs et buzzer, non bloquant
