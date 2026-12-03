#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522v2.h>
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>
#include <MFRC522Debug.h>
#include <LiquidCrystal_I2C.h>

// Note: On ESP32, prefer ESP32Servo if <Servo.h> does not compile for your board core.
#include <Servo.h>

#define LED_PIN 2
#define SERVO_PIN 13
#define RFID_SS_PIN 4

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo door_Servo;

const byte allowedUid[] = { 0x1B, 0x4F, 0xC0, 0x01 };
constexpr byte allowedUidSize = sizeof(allowedUid);

MFRC522DriverPinSimple ss_pin(RFID_SS_PIN);
MFRC522DriverSPI driver{ ss_pin };
MFRC522 mfrc522{ driver };

bool unlocked = false;
bool lastRenderedState = true; // Force initial LCD/servo sync in setup/first loop
unsigned long unlockTimestamp = 0;
constexpr unsigned long UNLOCK_DURATION_MS = 5000;

bool isAllowedCard(const MFRC522::Uid &uid) {
  if (uid.size != allowedUidSize) {
    return false;
  }
  return memcmp(uid.uidByte, allowedUid, allowedUidSize) == 0;
}

void applyGateState(bool isUnlocked) {
  lcd.setCursor(0, 0);
  if (isUnlocked) {
    lcd.print("Gate: UNLOCKED  ");
    door_Servo.write(0);
    Serial.println("Gate is unlocked");
  } else {
    lcd.print("Gate: LOCKED    ");
    door_Servo.write(90);
    Serial.println("Gate is locked");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);

  SPI.begin();
  mfrc522.PCD_Init();
  MFRC522Debug::PCD_DumpVersionToSerial(mfrc522, Serial);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  door_Servo.attach(SERVO_PIN);
  applyGateState(false);
  lastRenderedState = false;
}

void loop() {
  if (unlocked && (millis() - unlockTimestamp >= UNLOCK_DURATION_MS)) {
    unlocked = false;
  }

  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    digitalWrite(LED_PIN, LOW);
    MFRC522Debug::PrintUID(Serial, mfrc522.uid);

    if (isAllowedCard(mfrc522.uid)) {
      unlocked = true;
      unlockTimestamp = millis();
    } else {
      unlocked = false;
    }

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  } else {
    digitalWrite(LED_PIN, HIGH);
  }

  if (unlocked != lastRenderedState) {
    applyGateState(unlocked);
    lastRenderedState = unlocked;
  }
}