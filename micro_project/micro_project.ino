#include <Servo.h>
#define LED_PIN 2
#define CORRECT_UID 12


#include <MFRC522v2.h>
#include <MFRC522DriverSPI.h>
//#include <MFRC522DriverI2C.h>
#include <MFRC522DriverPinSimple.h>
#include <MFRC522Debug.h>

#include <LiquidCrystal_I2C.h>


LiquidCrystal_I2C lcd(0x27,16,2);  // set the LCD address to 0x27 for a 16 chars and 2 line display
bool unlocked = false;



Servo door_Servo;  // create Servo object to control a servo

const byte allowedUid[] = { 0x1B, 0x4F, 0xC0, 0x01};
constexpr byte allowedUidSize = sizeof(allowedUid);

MFRC522DriverPinSimple ss_pin(21); // Configurable, see typical pin layout above.

MFRC522DriverSPI driver{ss_pin}; // Create SPI driver.
//MFRC522DriverI2C driver{}; // Create I2C driver.
MFRC522 mfrc522{driver};  // Create MFRC522 instance.

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);  // Initialize serial communications with the PC for debugging.
  pinMode(LED_PIN,OUTPUT);



  mfrc522.PCD_Init();  // Init MFRC522 board.
  MFRC522Debug::PCD_DumpVersionToSerial(mfrc522, Serial);	// Show details of PCD - MFRC522 Card Reader details.

  lcd.init();                      // initialize the lcd 
  lcd.backlight();
  lcd.setCursor(1,0);
  door_Servo.attach(13);


}

void loop() {

	if (!mfrc522.PICC_ReadCardSerial()) {
		digitalWrite(LED_PIN,HIGH);
	}
  else{
    		digitalWrite(LED_PIN,LOW);

    MFRC522Debug::PrintUID(Serial, mfrc522.uid);

    
    if (isAllowedCard(mfrc522.uid)){
      unlocked = true;
    }
    else{
      unlocked = false;

    }
  }


 // --------------------------------------------------------------------------------
  if (unlocked){
    lcd.print("gate is unlocked");
    door_Servo.write(0);
    Serial.println("gate is unlocked");
  }
  else{
      lcd.print("gate is locked");
      door_Servo.write(90);
      Serial.println("gate is locked");

  }
}


bool isAllowedCard(const MFRC522::Uid &uid) {
  if (uid.size != allowedUidSize) {
    return false;
  }
  return memcmp(uid.uidByte, allowedUid, allowedUidSize) == 0;
}



