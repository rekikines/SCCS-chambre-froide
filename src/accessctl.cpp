// Controle d'acces par badge RFID (lecteur MFRC522 en SPI).
// Un badge autorise permet d'acquitter l'alarme ; l'identite est tracee dans le journal.
#include "accessctl.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>

static MFRC522 rfid(RFID_SS, RFID_RST);

struct User { const char *name; byte uid[4]; };
static const User users[] = {
  { "Responsable", {0x01, 0x02, 0x03, 0x04} },   // "Blue Card" du simulateur Wokwi
  { "Technicien",  {0x11, 0x22, 0x33, 0x44} },   // "Green Card"
};                                                // tout autre badge (ex. Red Card) est refuse
static const uint8_t NUSERS = sizeof(users) / sizeof(users[0]);

static uint8_t  lastUser = 0;
static char     lastUid[24] = "";
static uint8_t  fails = 0;
static uint32_t lockUntil = 0, msgUntil = 0, lastPoll = 0;
static char     msg[20] = "";

static void setMsg(const char *t) {
  snprintf(msg, sizeof(msg), "%s", t);
  msgUntil = millis() + ACCESS_MSG_MS;
}

void accessBegin() {
  SPI.begin();
  rfid.PCD_Init();
}

AccessEvent accessUpdate() {
  uint32_t now = millis();
  if (now - lastPoll < RFID_POLL_MS) return ACC_NONE;       // scrutation periodique
  lastPoll = now;

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return ACC_NONE;

  // UID sous forme de texte
  lastUid[0] = 0;
  for (byte i = 0; i < rfid.uid.size && i < 7; i++) {
    char b[4];
    snprintf(b, sizeof(b), "%s%02X", i ? ":" : "", rfid.uid.uidByte[i]);
    strncat(lastUid, b, sizeof(lastUid) - strlen(lastUid) - 1);
  }

  // Identification dans la liste des badges autorises
  lastUser = 0;
  if (rfid.uid.size == 4) {
    for (uint8_t i = 0; i < NUSERS; i++)
      if (memcmp(rfid.uid.uidByte, users[i].uid, 4) == 0) lastUser = i + 1;
  }
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  if (now < lockUntil) { setMsg("VERROUILLE"); return ACC_LOCKED; }

  if (lastUser) {
    fails = 0;
    char buf[20];
    snprintf(buf, sizeof(buf), "OK: %s", users[lastUser - 1].name);
    setMsg(buf);
    return ACC_GRANTED;
  }
  if (++fails >= ACCESS_MAX_FAILS) {                        // trop de badges inconnus
    fails = 0;
    lockUntil = now + ACCESS_LOCK_MS;
    setMsg("VERROUILLE 10s");
    return ACC_LOCKED;
  }
  setMsg("ACCES REFUSE");
  return ACC_DENIED;
}

uint8_t accessLastUser() { return lastUser; }
const char *accessLastUid() { return lastUid; }
const char *accessUserName(uint8_t id) {
  if (id == 0) return "-";
  if (id <= NUSERS) return users[id - 1].name;
  return "?";
}
const char *accessMessage() { return (millis() < msgUntil) ? msg : nullptr; }
