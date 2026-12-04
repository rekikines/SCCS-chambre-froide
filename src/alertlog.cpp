
#include "alertlog.h"
#include "config.h"
#include "accessctl.h"
#include <Preferences.h>

struct LogEntry {
  uint32_t seq;       
  uint32_t startSec;   
  uint32_t durSec;    
  float    value;     
  uint8_t  cause;      
  uint8_t  ackBy;      
  uint16_t boot;      
};

static Preferences prefs;
static LogEntry   entries[LOG_SIZE];
static uint8_t    head = 0, cnt = 0;    
static uint32_t   seqNo = 0;
static uint16_t   bootNo = 0;
static int        openIdx = -1;         
static AlarmCause prevCause = CAUSE_NONE;

static void save() {
  prefs.putBytes("log", entries, sizeof(entries));
  prefs.putUChar("head", head);
  prefs.putUChar("cnt", cnt);
  prefs.putULong("seq", seqNo);
}

void logBegin() {
  prefs.begin("sccs", false);
  bootNo = prefs.getUShort("boot", 0) + 1;
  prefs.putUShort("boot", bootNo);

  memset(entries, 0, sizeof(entries));
  head = prefs.getUChar("head", 0);
  cnt  = prefs.getUChar("cnt", 0);
  seqNo = prefs.getULong("seq", 0);
  bool ok = (prefs.getBytesLength("log") == sizeof(entries)) && head < LOG_SIZE && cnt <= LOG_SIZE;
  if (ok) prefs.getBytes("log", entries, sizeof(entries));
  else { head = 0; cnt = 0; seqNo = 0; }      
}

void logUpdate(const SensorData &d, const SystemStatus &s) {
  uint32_t nowS = millis() / 1000;

  if (s.cause != prevCause) {
    if (openIdx >= 0) {                       
      entries[openIdx].durSec = nowS - entries[openIdx].startSec;
      save();
      openIdx = -1;
    }
    if (s.cause != CAUSE_NONE) {              
      openIdx = head;
      entries[openIdx] = LogEntry{ ++seqNo, nowS, 0, 0.0f, (uint8_t)s.cause, 0, bootNo };
      head = (head + 1) % LOG_SIZE;
      if (cnt < LOG_SIZE) cnt++;
      save();
    }
    prevCause = s.cause;
  }

  if (openIdx >= 0) {                         
    LogEntry &e = entries[openIdx];
    if (s.cause == CAUSE_TEMP && d.tempValid && d.tempStorage > e.value) e.value = d.tempStorage;
    if (s.cause == CAUSE_DOOR) e.value = (float)s.doorOpenSec;
    if (s.acked && !e.ackBy) { e.ackBy = s.ackedBy ? s.ackedBy : 255; save(); }
  }
}

void logPrint() {
  Serial.printf("[LOG] %u alerte(s) en memoire (demarrage n%u)\r\n", cnt, bootNo);
  for (uint8_t i = 0; i < cnt; i++) {          
    int idx = (head + LOG_SIZE - 1 - i) % LOG_SIZE;
    const LogEntry &e = entries[idx];
    char extra[24] = "";
    if (e.cause == CAUSE_TEMP) snprintf(extra, sizeof(extra), "Tmax=%.1fC", e.value);
    if (e.cause == CAUSE_DOOR) snprintf(extra, sizeof(extra), "porte=%lus", (unsigned long)e.value);
    Serial.printf("[LOG] #%lu boot%u t=%lus cause=%s duree=%lus %s acq=%s%s\r\n",
                  (unsigned long)e.seq, e.boot, (unsigned long)e.startSec, causeName((AlarmCause)e.cause),
                  (unsigned long)e.durSec, extra, e.ackBy ? accessUserName(e.ackBy) : "non", (idx == openIdx) ? " (en cours)" : "");
  }
}

void logClear() {
  memset(entries, 0, sizeof(entries));
  head = 0; cnt = 0; seqNo = 0; openIdx = -1;
  save();
}
