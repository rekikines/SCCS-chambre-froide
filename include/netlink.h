#pragma once
#include "sensors.h"
#include "controller.h"

void netBegin();                                              // lance la tache reseau (WiFi, MQTT, ThingSpeak)
void netPublish(const SensorData &d, const SystemStatus &s);  // copie l'etat courant (non bloquant)
void netEvent(const char *type, const char *detail);          // met un evenement en file d'envoi
bool netWifiUp();
bool netMqttUp();
