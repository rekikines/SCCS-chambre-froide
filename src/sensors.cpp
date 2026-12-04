#include "sensors.h"
#include "config.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>

static OneWire oneWire(PIN_DS18B20);
static DallasTemperature ds18(&oneWire);
static DHT dht(PIN_DHT22, DHT22);

static uint32_t lastTempReq = 0, lastDht = 0;
static bool     convPending = false;

// --- Porte : interruption externe (cours "Interruptions") ---
// Variables partagees avec l'ISR : declarees volatile.
static volatile bool     doorEdge = false;
static volatile uint32_t doorEdgeTime = 0;
static bool              doorState = false;

// ISR courte : elle note seulement l'evenement ; le filtrage est fait dans la boucle.
static void IRAM_ATTR isrDoor() {
  doorEdgeTime = millis();
  doorEdge = true;
}

void sensorsBegin() {
  pinMode(PIN_DOOR, INPUT_PULLUP);
  pinMode(PIN_LDR, INPUT);
  doorState = (digitalRead(PIN_DOOR) == HIGH);
  attachInterrupt(digitalPinToInterrupt(PIN_DOOR), isrDoor, CHANGE);
  ds18.begin();
  ds18.setWaitForConversion(false);   // lecture asynchrone : pas de blocage
  dht.begin();
}

void sensorsUpdate(SensorData &d) {
  uint32_t now = millis();

  // --- DS18B20 : demande puis lecture 800 ms plus tard ---
  if (!convPending && now - lastTempReq >= PERIOD_TEMP_MS) {
    ds18.requestTemperatures();
    lastTempReq = now;
    convPending = true;
  } else if (convPending && now - lastTempReq >= 800) {
    float t = ds18.getTempCByIndex(0);
    // DEVICE_DISCONNECTED_C = -127 ; plage plausible -55..125
    d.tempValid = (t != DEVICE_DISCONNECTED_C && t > -55.0f && t < 125.0f);
    d.tempStorage = d.tempValid ? t : NAN;
    convPending = false;
  }

  // --- DHT22 ---
  if (now - lastDht >= PERIOD_DHT_MS) {
    lastDht = now;
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(t)) d.tempAmb = t;
    if (!isnan(h)) d.humidity = h;
  }

  // --- Porte : apres une interruption, on attend la fin des rebonds puis on relit la broche ---
  if (doorEdge && (now - doorEdgeTime >= DEBOUNCE_MS)) {
    doorEdge = false;
    doorState = (digitalRead(PIN_DOOR) == HIGH);   // HIGH = contact ouvert = porte ouverte
  }
  d.doorOpen = doorState;

  // --- Luminosite ---
  d.light   = analogRead(PIN_LDR);
  d.lightOn = d.light > LIGHT_ON_THRESHOLD;
}
