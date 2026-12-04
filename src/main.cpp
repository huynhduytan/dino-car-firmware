#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <MFRC522.h>
#include <Audio.h>
#include "pins.h"

MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
SPIClass sdSPI(HSPI); // microSD gets its own SPI bus, separate from RC522's VSPI
Audio audio;

// Temporary UID -> track map for B5 testing only. Real card data moves to cards.json in B6.
const char *UID_APPLE = "23:B4:A8:37";
const char *UID_BANANA = "33:A2:FB:33";

void listDir(File dir, int indent)
{
  while (File entry = dir.openNextFile())
  {
    for (int i = 0; i < indent; i++)
    {
      Serial.print("  ");
    }
    Serial.println(entry.name());
    if (entry.isDirectory())
    {
      listDir(entry, indent + 1);
    }
    entry.close();
  }
}

String uidToString(MFRC522::Uid uid)
{
  String s;
  for (uint8_t i = 0; i < uid.size; i++)
  {
    if (uid.uidByte[i] < 0x10)
    {
      s += "0";
    }
    s += String(uid.uidByte[i], HEX);
    if (i + 1 < uid.size)
    {
      s += ":";
    }
  }
  s.toUpperCase();
  return s;
}

void setup()
{
  Serial.begin(115200);

  SPI.begin(); // default VSPI pins: SCK 18, MISO 19, MOSI 23
  rfid.PCD_Init();
  rfid.PCD_DumpVersionToSerial(); // confirms RC522 wiring is correct before anything else

  sdSPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  if (!SD.begin(SD_CS_PIN, sdSPI))
  {
    Serial.println("[sd] WARNING: SD.begin() failed, is the microSD module properly connected?");
  }
  else
  {
    Serial.println("[sd] mounted OK, listing files:");
    File root = SD.open("/");
    listDir(root, 0);
    root.close();
  }

  audio.setPinout(I2S_BCLK_PIN, I2S_LRC_PIN, I2S_DIN_PIN);
  audio.setVolume(15); // 0-21, keep low for a toy aimed at a 3 year old

  Serial.println("B5 ready - dua the vao khe doc");
}

String lastUid = "";
unsigned long lastTriggerMs = 0;
const unsigned long RETRIGGER_COOLDOWN_MS = 3000; // same card held near reader won't replay for 3s

void loop()
{
  audio.loop(); // must be called often so playback doesn't stutter

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
  {
    return;
  }

  String uid = uidToString(rfid.uid);

  if (uid == lastUid && millis() - lastTriggerMs < RETRIGGER_COOLDOWN_MS)
  {
    rfid.PICC_HaltA();
    return; // same card still sitting on the reader, don't replay yet
  }
  lastUid = uid;
  lastTriggerMs = millis();

  Serial.print("[rfid] UID: ");
  Serial.println(uid);

  if (uid == UID_APPLE)
  {
    audio.connecttoFS(SD, "/mp3/0001.wav");
  }
  else if (uid == UID_BANANA)
  {
    audio.connecttoFS(SD, "/mp3/0002.wav");
  }
  else
  {
    Serial.println("[rfid] unknown card, no track mapped");
  }

  rfid.PICC_HaltA();
}

void audio_info(const char *info)
{
  Serial.print("[audio] ");
  Serial.println(info);
}
