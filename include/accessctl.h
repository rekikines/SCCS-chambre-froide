#pragma once
#include <Arduino.h>

enum AccessEvent { ACC_NONE, ACC_GRANTED, ACC_DENIED, ACC_LOCKED };

void accessBegin();
AccessEvent accessUpdate();              // scrute le lecteur RFID (non bloquant)
uint8_t accessLastUser();                // 1..n si le dernier badge est autorise, 0 sinon
const char *accessLastUid();             // UID du dernier badge, ex. "01:02:03:04"
const char *accessUserName(uint8_t id);  // nom associe a un numero d'utilisateur
const char *accessMessage();             // message a afficher sur le LCD (ou nullptr)
