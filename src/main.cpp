// S.C.C.S. - Smart Cold Chain & Storage Monitoring System
// Coordination : sensors -> controller -> access (RFID) -> journal -> alarm / display, + reseau (tache separee)
// Liaison serie : UART0 de l'ESP32 (115200 8N1), reliee au PC par le pont USB-UART.
#include <Arduino.h>
#include "config.h"
#include "sensors.h"
#include "controller.h"
#include "alarm.h"
#include "display.h"
#include "accessctl.h"
#include "alertlog.h"
#include "netlink.h"

static SensorData   data;
static SystemStatus status;
static SystemState  lastState = ST_NORMAL;
static AlarmCause   lastCause = CAUSE_NONE;
static uint32_t     lastLog = 0;

static void printStatus() {
  Serial.printf("[STA] etat=%s cause=%s froid=%d acq=%s porte=%s (%lus) wifi=%d mqtt=%d\r\n",
                stateName(status.state), causeName(status.cause), status.cooling,
                status.acked ? accessUserName(status.ackedBy) : "non",
                data.doorOpen ? "OUVERTE" : "fermee", (unsigned long)status.doorOpenSec,
                netWifiUp(), netMqttUp());
}

// Commandes serie : show | status | log | clearlog | on=6.5 | off=3.5 | crit=9 | door=20
static void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  if (cmd == "show") {
    Serial.printf("[CFG] on=%.1f off=%.1f crit=%.1f door=%lus\r\n", thresholds.coolOn,
                  thresholds.coolOff, thresholds.tempCrit, (unsigned long)thresholds.doorMaxS);
    return;
  }
  if (cmd == "status") { printStatus(); return; }
  if (cmd == "log") { logPrint(); return; }
  if (cmd == "clearlog") { logClear(); Serial.print("[LOG] journal efface\r\n"); return; }
  int eq = cmd.indexOf('=');
  if (eq < 0) { Serial.print("[CFG] commandes: show | status | log | clearlog | on= | off= | crit= | door=\r\n"); return; }
  String k = cmd.substring(0, eq);
  float v = cmd.substring(eq + 1).toFloat();
  if      (k == "on"   && v > thresholds.coolOff)  thresholds.coolOn = v;
  else if (k == "off"  && v < thresholds.coolOn)   thresholds.coolOff = v;
  else if (k == "crit" && v > thresholds.coolOn)   thresholds.tempCrit = v;
  else if (k == "door" && v >= 1)                  thresholds.doorMaxS = (uint32_t)v;
  else { Serial.print("[CFG] valeur refusee\r\n"); return; }
  Serial.print("[CFG] OK\r\n");
}

// Traitement d'un passage de badge
static void handleBadge(AccessEvent ev) {
  char detail[64];
  if (ev == ACC_GRANTED) {
    const char *who = accessUserName(accessLastUser());
    if (controllerAcknowledge(status, accessLastUser())) {
      Serial.printf("[ACC] alarme acquittee par %s (%s)\r\n", who, accessLastUid());
      snprintf(detail, sizeof(detail), "acquittee par %s", who);
      netEvent("alarm_ack", detail);
    } else {
      Serial.printf("[ACC] badge %s valide (aucune alarme a acquitter)\r\n", who);
      snprintf(detail, sizeof(detail), "badge %s", who);
      netEvent("access_ok", detail);
    }
  } else if (ev == ACC_DENIED) {
    Serial.printf("[ACC] badge inconnu %s : acces refuse\r\n", accessLastUid());
    snprintf(detail, sizeof(detail), "badge inconnu %s", accessLastUid());
    netEvent("access_denied", detail);
  } else if (ev == ACC_LOCKED) {
    Serial.print("[ACC] lecteur verrouille temporairement\r\n");
    netEvent("access_locked", "trop de badges refuses");
  }
}

void setup() {
  Serial.begin(115200);
  controllerBegin();
  sensorsBegin();
  alarmBegin();
  displayBegin();
  accessBegin();
  logBegin();
  logPrint();                                        
  netBegin();                                        
  Serial.print("[SCCS] demarrage\r\n");
}

void loop() {
  sensorsUpdate(data);
  controllerUpdate(data, status);

  AccessEvent ev = accessUpdate();             
  if (ev != ACC_NONE) handleBadge(ev);

  logUpdate(data, status);                          
  alarmUpdate(status);
  displayUpdate(data, status);
  netPublish(data, status);                          
  handleSerial();

 
  if (status.state != lastState || status.cause != lastCause || millis() - lastLog > 2000) {
    lastLog = millis();
    if (status.state != lastState || status.cause != lastCause) {
      Serial.printf("[EVT] %s -> %s (cause %s)\r\n", stateName(lastState), stateName(status.state), causeName(status.cause));
      char detail[64];
      snprintf(detail, sizeof(detail), "%s -> %s (%s)", stateName(lastState), stateName(status.state), causeName(status.cause));
      netEvent("state", detail);
    }
    Serial.printf("[MES] Tstock=%.1f Tamb=%.1f H=%.0f%% porte=%s lum=%d froid=%d\r\n",
                  data.tempStorage, data.tempAmb, data.humidity,
                  data.doorOpen ? "OUVERTE" : "fermee", data.light, status.cooling);
    lastState = status.state;
    lastCause = status.cause;
  }
}
