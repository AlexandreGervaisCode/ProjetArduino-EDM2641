#include<WiFi.h>
#include<WiFiUdp.h> // Réseau UDP
#include<OSCMessage.h> // Protoco le OSC
#include <MFRC522v2.h> // Pour le Card scan
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>
#include <MFRC522Debug.h>

// Pour le Wifi --------------------
const char hotspotName[] = "SWORD";
const char password[] = "Passworld"; // minimum de 8 char

WiFiUDP Udp;
const IPAddress IP_ordinateur(192, 168, 4, 2); // adresse de l'ordi
const int outPort = 8000; // port écouté

// Pour la carte
// Learn more about using SPI/I2C or check the pin assigment for your board: https://github.com/OSSLibraries/Arduino_MFRC522v2#pin-layout
MFRC522DriverPinSimple ss_pin(5);

MFRC522DriverSPI driver{ss_pin}; // Create SPI driver
// MFRC522DriverI2C driver{};     // Create I2C driver
MFRC522 mfrc522{driver};         // Create MFRC522 instance

const int pinLED = 2;
bool ledState = 0;
bool isLightOn = true;
int cardScanAmount = 0;

void setup() 
{
  setup_WiFi();
  setup_card();
}

void loop() 
{
  grab_card_data();
  sendData();
  Serial.println(isLightOn);
  delay(30);
}

void setup_WiFi() // Initialize le Wifi
{
  WiFi.softAP(hotspotName, password); // Création du hotspot
  Udp.begin(outPort); // Start UDP
}

void setup_card() // Initialize le MFC522
{
  Serial.begin(115200);  // Initialize serial communication
  while (!Serial);       // Do nothing if no serial port is opened (added for Arduinos based on ATMEGA32U4).
  
  mfrc522.PCD_Init();    // Init MFRC522 board.
  MFRC522Debug::PCD_DumpVersionToSerial(mfrc522, Serial);	// Show details of PCD - MFRC522 Card Reader details.
  Serial.println(F("Scan PICC to see UID, SAK, type, and data blocks..."));

  pinMode(pinLED, OUTPUT);
  digitalWrite(pinLED, ledState);
}

void grab_card_data() // Collecte les données du MFC522
{
  if (!mfrc522.PICC_IsNewCardPresent()) {
		return;
	}

	// Select one of the cards.
	if (!mfrc522.PICC_ReadCardSerial()) {
    return;
	}

  Serial.print("Card UID: ");
  MFRC522Debug::PrintUID(Serial, (mfrc522.uid));
  Serial.println();

  // Save the UID on a String variable
  String uidString = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) {
      uidString += "0"; 

      ledState = !ledState;
      digitalWrite(pinLED, ledState);
      delay(100);
    }
    uidString += String(mfrc522.uid.uidByte[i], HEX);
  }
  Serial.println(uidString);
  cardScanAmount += 1;
  if (cardScanAmount % 2 == 0)
  {
    isLightOn = true;
  } else if (cardScanAmount % 2 == 1)
  {
    isLightOn = false;
  }
  sendData();
  delay(1000);
}

void sendData()
{
  // Card Scan --------------------
  OSCMessage msgCard("/cardScan");
  msgCard.add(isLightOn); // Message "/msgCard <bool>"

  Udp.beginPacket(IP_ordinateur, outPort);
  msgCard.send(Udp);
  Udp.endPacket();
  msgCard.empty(); // On vide l'espace en mémoire
}