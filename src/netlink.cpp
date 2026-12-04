// Transmission des donnees : MQTT (broker public) et ThingSpeak (HTTP).
// Tout le reseau tourne dans une tache FreeRTOS separee (coeur 0) : une connexion lente ou
// un broker injoignable ne bloque donc jamais la boucle principale (mesures, alarmes, LCD).
#include "netlink.h"
#include "config.h"
#include "accessctl.h"

#if NET_ENABLED

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <esp_system.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <HTTPClient.h>

struct Snap {
  float tStock, tAmb, hum;
  bool  tValid, door, cooling, acked;
  int   light;
  uint8_t state, cause, ackBy;
  uint32_t doorSec;
};
struct EvMsg { char txt[140]; };

static Snap              snap = {};
static SemaphoreHandle_t snapMtx = nullptr;
static QueueHandle_t     evQueue = nullptr;
static volatile bool     wifiUp = false, mqttUp = false;
static WiFiClient        wifiClient;
static PubSubClient      mqtt(wifiClient);
static char topicStatus[96], topicEvent[96], topicOnline[96];

bool netWifiUp() { return wifiUp; }
bool netMqttUp() { return mqttUp; }

void netPublish(const SensorData &d, const SystemStatus &s) {
  if (!snapMtx || xSemaphoreTake(snapMtx, 0) != pdTRUE) return;   // jamais bloquant
  snap.tStock = d.tempStorage; snap.tAmb = d.tempAmb; snap.hum = d.humidity;
  snap.tValid = d.tempValid; snap.door = d.doorOpen; snap.light = d.light;
  snap.state = (uint8_t)s.state; snap.cause = (uint8_t)s.cause;
  snap.cooling = s.cooling; snap.acked = s.acked; snap.ackBy = s.ackedBy;
  snap.doorSec = s.doorOpenSec;
  xSemaphoreGive(snapMtx);
}

void netEvent(const char *type, const char *detail) {
  if (!evQueue) return;
  EvMsg m;
  snprintf(m.txt, sizeof(m.txt), "{\"event\":\"%s\",\"detail\":\"%s\",\"up\":%lu}",
           type, detail, (unsigned long)(millis() / 1000));
  xQueueSend(evQueue, &m, 0);                                      // file pleine : evenement ignore
}

static bool takeSnap(Snap &out) {
  if (xSemaphoreTake(snapMtx, pdMS_TO_TICKS(50)) != pdTRUE) return false;
  out = snap;
  xSemaphoreGive(snapMtx);
  return true;
}

static void publishStatus() {
  Snap s;
  if (!takeSnap(s)) return;
  char t[16], ta[16], h[16];
  if (s.tValid) snprintf(t, sizeof(t), "%.1f", s.tStock); else strcpy(t, "null");
  if (isnan(s.tAmb)) strcpy(ta, "null"); else snprintf(ta, sizeof(ta), "%.1f", s.tAmb);
  if (isnan(s.hum))  strcpy(h, "null");  else snprintf(h, sizeof(h), "%.0f", s.hum);
  char json[360];
  snprintf(json, sizeof(json),
    "{\"t\":%s,\"ta\":%s,\"h\":%s,\"door\":%d,\"light\":%d,\"state\":\"%s\",\"cause\":\"%s\","
    "\"cool\":%d,\"ack\":%d,\"by\":\"%s\",\"doorSec\":%lu,\"up\":%lu}",
    t, ta, h, s.door, s.light, stateName((SystemState)s.state), causeName((AlarmCause)s.cause),
    s.cooling, s.acked, accessUserName(s.ackBy), (unsigned long)s.doorSec, (unsigned long)(millis() / 1000));
  mqtt.publish(topicStatus, json, false);
}

static void sendThingSpeak() {
  Snap s;
  if (!takeSnap(s)) return;
  char url[260];
  int n = snprintf(url, sizeof(url), "http://api.thingspeak.com/update?api_key=%s", THINGSPEAK_KEY);
  if (s.tValid)       n += snprintf(url + n, sizeof(url) - n, "&field1=%.1f", s.tStock);
  if (!isnan(s.tAmb)) n += snprintf(url + n, sizeof(url) - n, "&field2=%.1f", s.tAmb);
  if (!isnan(s.hum))  n += snprintf(url + n, sizeof(url) - n, "&field3=%.0f", s.hum);
  n += snprintf(url + n, sizeof(url) - n, "&field4=%d&field5=%d&field6=%d", s.door, s.state, s.cooling);
  HTTPClient http;
  http.setTimeout(4000);
  http.begin(String(url));
  int code = http.GET();
  Serial.printf("[NET] ThingSpeak code=%d\r\n", code);
  http.end();
}

static void netTask(void *) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(512);
  uint32_t lastMqtt = 0, lastPub = 0, lastTs = 0, lastWifi = 0;
  bool wasWifi = false, triedMqtt = false;

  for (;;) {
    uint32_t now = millis();
    wifiUp = (WiFi.status() == WL_CONNECTED);
    if (wifiUp && !wasWifi) Serial.printf("[NET] WiFi connecte, IP %s\r\n", WiFi.localIP().toString().c_str());
    wasWifi = wifiUp;

    if (!wifiUp) {
      mqttUp = false;
      if (now - lastWifi > 15000) { lastWifi = now; WiFi.reconnect(); }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }

    if (!mqtt.connected()) {
      mqttUp = false;
      if (!triedMqtt || now - lastMqtt > 5000) {
        triedMqtt = true; lastMqtt = now;
        char cid[32];
        snprintf(cid, sizeof(cid), "sccs-%08X", (unsigned)esp_random());
        if (mqtt.connect(cid, nullptr, nullptr, topicOnline, 0, true, "offline")) {
          mqtt.publish(topicOnline, "online", true);
          mqttUp = true;
          Serial.printf("[NET] MQTT connecte (%s)\r\n", MQTT_BROKER);
        } else {
          Serial.printf("[NET] MQTT echec, code=%d\r\n", mqtt.state());
        }
      }
    } else {
      mqttUp = true;
      mqtt.loop();
      EvMsg m;
      while (xQueueReceive(evQueue, &m, 0) == pdTRUE) mqtt.publish(topicEvent, m.txt, false);
      if (now - lastPub >= NET_PUBLISH_MS) { lastPub = now; publishStatus(); }
    }

    if (THINGSPEAK_KEY[0] != 0 && now - lastTs >= THINGSPEAK_MS) { lastTs = now; sendThingSpeak(); }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void netBegin() {
  snapMtx = xSemaphoreCreateMutex();
  evQueue = xQueueCreate(8, sizeof(EvMsg));
  snprintf(topicStatus, sizeof(topicStatus), "%s/status", MQTT_TOPIC_BASE);
  snprintf(topicEvent,  sizeof(topicEvent),  "%s/event",  MQTT_TOPIC_BASE);
  snprintf(topicOnline, sizeof(topicOnline), "%s/online", MQTT_TOPIC_BASE);
  xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);
}

#else   // reseau desactive : fonctions vides

void netBegin() {}
void netPublish(const SensorData &, const SystemStatus &) {}
void netEvent(const char *, const char *) {}
bool netWifiUp() { return false; }
bool netMqttUp() { return false; }

#endif
