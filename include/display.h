#pragma once
#include "sensors.h"
#include "controller.h"

void displayBegin();
void displayUpdate(const SensorData &d, const SystemStatus &s);
