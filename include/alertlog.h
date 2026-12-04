#pragma once
#include "controller.h"
#include "sensors.h"

void logBegin();                                          // charge le journal depuis la memoire NVS
void logUpdate(const SensorData &d, const SystemStatus &s); // ouvre/ferme les entrees selon les alarmes
void logPrint();                                          // affiche le journal sur la liaison serie
void logClear();                                          // efface le journal
