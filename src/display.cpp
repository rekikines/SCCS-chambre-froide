#include "display.h"
#include "config.h"
#include "accessctl.h"
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
static uint32_t lastDraw = 0;

// Symbole degre (caractere personnalise, CGRAM emplacement 1) - cours LCD : createChar
static uint8_t degreeChar[8] = {0x06, 0x09, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00};
#define DEG "\x01"

static void printLine(uint8_t row, const char *txt) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", txt);   // complete avec des espaces
  lcd.setCursor(0, row);
  for (int i = 0; i < 16; i++) lcd.write((uint8_t)buf[i]);
}

void displayBegin() {
  lcd.init();
  lcd.backlight();
  lcd.createChar(1, degreeChar);
  printLine(0, "S.C.C.S. demarre");
  printLine(1, "ESP32 / Wokwi");
}

void displayUpdate(const SensorData &d, const SystemStatus &s) {
  if (millis() - lastDraw < PERIOD_DISPLAY_MS) return;
  lastDraw = millis();

  char l1[24], l2[24];
  float amb = isnan(d.tempAmb) ? 0.0f : d.tempAmb;
  float hum = isnan(d.humidity) ? 0.0f : d.humidity;

  if (d.tempValid) snprintf(l1, sizeof(l1), "S:%4.1f" DEG "C A:%3.0f" DEG "C", d.tempStorage, amb);
  else             snprintf(l1, sizeof(l1), millis() < SENSOR_GRACE_MS ? "S:--.-C  INIT..." : "S:--.-C CAPTEUR?");

  switch (s.state) {
    case ST_NORMAL:    snprintf(l2, sizeof(l2), "NORMAL  H:%2.0f%%", hum); break;
    case ST_COOLING:   snprintf(l2, sizeof(l2), "REFROIDISSEMENT"); break;
    case ST_DOOR_OPEN: snprintf(l2, sizeof(l2), "PORTE OUV. %lus", (unsigned long)s.doorOpenSec); break;
    default:
      if (s.cause == CAUSE_TEMP)       snprintf(l2, sizeof(l2), s.acked ? "ACQUITTE: TEMP"  : "ALARME:TEMP HAUT");
      else if (s.cause == CAUSE_DOOR)  snprintf(l2, sizeof(l2), s.acked ? "ACQUITTE: PORTE" : "ALARME: PORTE");
      else                             snprintf(l2, sizeof(l2), s.acked ? "ACQUITTE: CAPT." : "ALARME: CAPTEUR");
  }

  const char *m = accessMessage();      // message du lecteur RFID prioritaire sur la ligne 2
  printLine(0, l1);
  printLine(1, m ? m : l2);
}
