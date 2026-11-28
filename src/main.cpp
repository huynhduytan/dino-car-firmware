#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include "pins.h"

MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);

void setup()
{
  Serial.begin(115200);
  SPI.begin(); // default VSPI pins: SCK 18, MISO 19, MOSI 23
  rfid.PCD_Init();
  rfid.PCD_DumpVersionToSerial(); // confirms SPI wiring is correct before anything else
  Serial.println("B4 ready - dua the vao khe doc");
}

void loop()
{
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial())
  {
    return;
  }

  Serial.print("[rfid] UID: ");
  for (byte i = 0; i < rfid.uid.size; i++)
  {
    Serial.printf("%02X", rfid.uid.uidByte[i]);
    if (i + 1 < rfid.uid.size)
    {
      Serial.print(":");
    }
  }
  Serial.println();

  rfid.PICC_HaltA();
}
