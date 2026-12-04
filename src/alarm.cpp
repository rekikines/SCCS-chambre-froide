#include "alarm.h"
#include "config.h"

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define CORE3 1
#else
  #define CORE3 0
#endif

static hw_timer_t *blinkTimer = nullptr;
static volatile bool blinkPhase = false;
static AlarmCause lastCause = CAUSE_NONE;

static void IRAM_ATTR onBlinkTimer() { blinkPhase = !blinkPhase; }  

static uint32_t blinkPeriod(AlarmCause c) {
  switch (c) {
    case CAUSE_TEMP:   return BLINK_TEMP_US;
    case CAUSE_SENSOR: return BLINK_SENSOR_US;
    default:           return BLINK_DOOR_US;
  }
}

static void setBlinkPeriod(uint32_t us) {
#if CORE3
  timerAlarm(blinkTimer, us, true, 0);
#else
  timerAlarmWrite(blinkTimer, us, true);
#endif
  timerWrite(blinkTimer, 0);
}

static void buzzer(bool on) {
#if CORE3
  ledcWriteTone(PIN_BUZZER, on ? 2000 : 0);
#else
  ledcWriteTone(CH_BUZZER, on ? 2000 : 0);
#endif
}

void alarmBegin() {
  pinMode(PIN_LED_OK, OUTPUT);
  pinMode(PIN_LED_ALARM, OUTPUT);
  pinMode(PIN_LED_COOL, OUTPUT);

#if CORE3
  ledcAttach(PIN_BUZZER, 2000, 8);
#else
  ledcSetup(CH_BUZZER, 2000, 8);
  ledcAttachPin(PIN_BUZZER, CH_BUZZER);
#endif
  buzzer(false);

#if CORE3
  blinkTimer = timerBegin(1000000);
  timerAttachInterrupt(blinkTimer, &onBlinkTimer);
  timerAlarm(blinkTimer, BLINK_DOOR_US, true, 0);
#else
  blinkTimer = timerBegin(0, 80, true);
  timerAttachInterrupt(blinkTimer, &onBlinkTimer, true);
  timerAlarmWrite(blinkTimer, BLINK_DOOR_US, true);
  timerAlarmEnable(blinkTimer);
#endif
}

void alarmUpdate(const SystemStatus &s) {
  if (s.cause != lastCause) {
    lastCause = s.cause;
    if (s.cause != CAUSE_NONE) setBlinkPeriod(blinkPeriod(s.cause));
  }

  digitalWrite(PIN_LED_OK, s.state == ST_NORMAL);
  digitalWrite(PIN_LED_COOL, s.cooling);                

  bool alarm = (s.state == ST_ALARM);
  digitalWrite(PIN_LED_ALARM, alarm ? blinkPhase : LOW);
  buzzer(alarm && !s.acked && blinkPhase);             
}
