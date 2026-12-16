#include<WiFi.h>
#include<WiFiUdp.h> // Réseau UDP
#include<OSCMessage.h> // Protoco le OSC
#include<Wire.h> // Pour le MPU6500
#include <Adafruit_NeoPixel.h> // Pour les LEDs

// Pour le Wifi --------------------
const char hotspotName[] = "SWORD";
const char password[] = "Passworld"; // minimum de 8 char

int status = WL_IDLE_STATUS;
WiFiUDP Udp;
const IPAddress IP_ordinateur(192, 168, 4, 3); // adresse de l'ordi
const int localPort = 8000; // port écouté

// Pour le MPU6500 --------------------
const int MPU_addr=0x68;  // I2C address of the MPU-6050

int16_t AcX,AcY,AcZ,/*GyX,GyY,*/GyZ; // acceleration X, Y et Z et Gyro X, Y, Z
int16_t prevAcX,prevAcY,prevAcZ,prevGyZ;
int16_t idleCalibration = 500;

// LED state
bool ledState = false;
float lightIntensity = 0;
float mouvementAverage = 0;
int AcX_lightAverage = 0;
int AcY_lightAverage = 0;
int AcZ_lightAverage = 0;

// LEDs
int nbOfLeds = 10;
int pinLeds = 5;

Adafruit_NeoPixel stripLED(nbOfLeds, pinLeds, NEO_GRB + NEO_KHZ800);

// Scene control
int currentScene;
int prevScene;
int sceneStep = 0;

void setup() 
{
  connect_WiFi();
  setup_MPU6500();
  setup_leds();
  delay(10000);
}

void loop() 
{
  grab_MPU6500_data();
  ledControl();
  sceneTimer();
  sendData();
  delay(50);
}

void connect_WiFi() // Initialize le Wifi
{
  Serial.begin(115200);  // Initialize serial communication
  while (!Serial);       // Do nothing if no serial port is opened

  // Connect to WPA/WPA2 network. Change this line if using open or WEP network:
  status = WiFi.begin(hotspotName, password);  
  Udp.begin(localPort);
}

void setup_MPU6500() // Initialize le MPU6500
{
  Wire.begin(21,22);
  Wire.beginTransmission(MPU_addr);
  Wire.write(0x6B);  // PWR_MGMT_1 register
  Wire.write(0);     // set to zero (wakes up the MPU-6050)
  Wire.endTransmission(true);
  prevAcX,prevAcY,prevAcZ,prevGyZ = 0;
  currentScene = random(0,3);
  prevScene = currentScene;
}

void grab_MPU6500_data() // Collecte les valeurs MPU6500
{
  Wire.beginTransmission(MPU_addr);
  Wire.write(0x3B);  // starting with register 0x3B (ACCEL_XOUT_H)
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_addr,14,true);  // request a total of 14 registers
  
  AcX=Wire.read()<<8|Wire.read();  // 0x3B (ACCEL_XOUT_H) & 0x3C (ACCEL_XOUT_L)    
  AcY=Wire.read()<<8|Wire.read();  // 0x3D (ACCEL_YOUT_H) & 0x3E (ACCEL_YOUT_L)
  AcZ=Wire.read()<<8|Wire.read();  // 0x3F (ACCEL_ZOUT_H) & 0x40 (ACCEL_ZOUT_L)
  /*GyX=Wire.read()<<8|Wire.read();  // 0x43 (GYRO_XOUT_H) & 0x44 (GYRO_XOUT_L)
  GyY=Wire.read()<<8|Wire.read();*/  // 0x45 (GYRO_YOUT_H) & 0x46 (GYRO_YOUT_L)
  GyZ=Wire.read()<<8|Wire.read();  // 0x47 (GYRO_ZOUT_H) & 0x48 (GYRO_ZOUT_L)
}

void sendData() // Envoie les données en OSC
{
  // OSC Accel X --------------------
  if (AcX - prevAcX > idleCalibration || AcX - prevAcX < idleCalibration*-1)
  {
    OSCMessage msgAccelX("/accelX");
    msgAccelX.add(AcX); // Message "/accelX <int>"

    Udp.beginPacket(IP_ordinateur, localPort);
    msgAccelX.send(Udp);
    Udp.endPacket();
    msgAccelX.empty(); // On vide l'espace en mémoire
    prevAcX = AcX;
  }

  // OSC Accel Y --------------------
  if (AcY - prevAcY > idleCalibration || AcY - prevAcY < idleCalibration*-1)
  {
    OSCMessage msgAccelY("/accelY");
    msgAccelY.add(AcY); // Message "/accelY <int>"

    Udp.beginPacket(IP_ordinateur, localPort);
    msgAccelY.send(Udp);
    Udp.endPacket();
    msgAccelY.empty(); // On vide l'espace en mémoire
    prevAcY = AcY;
  }

  // OSC Accel Z --------------------
  if (AcZ - prevAcZ > idleCalibration || AcZ - prevAcZ < idleCalibration*-1)
  {
    OSCMessage msgAccelZ("/accelZ");
    msgAccelZ.add(AcZ); // Message "/accelZ <int>"

    Udp.beginPacket(IP_ordinateur, localPort);
    msgAccelZ.send(Udp);
    Udp.endPacket();
    msgAccelZ.empty(); // On vide l'espace en mémoire
    prevAcZ = AcZ;
  }

  // OSC Gyro X --------------------
  /*OSCMessage msgGyroX("/gyroX");
  msgGyroX.add(GyX); // Message "/gyroX <int>"

  Udp.beginPacket(IP_ordinateur, localPort);
  msgGyroX.send(Udp);
  Udp.endPacket();
  msgGyroX.empty(); // On vide l'espace en mémoire

  // OSC Accel Y --------------------
  OSCMessage msgGyroY("/gyroY");
  msgGyroY.add(GyY); // Message "/gyroY <int>"

  Udp.beginPacket(IP_ordinateur, localPort);
  msgGyroY.send(Udp);
  Udp.endPacket();
  msgGyroY.empty();*/ // On vide l'espace en mémoire

  // OSC Gyro Z --------------------
  if (GyZ - prevGyZ > 0 || GyZ - prevGyZ < -0)
  {
    OSCMessage msgGyroZ("/gyroZ");
    msgGyroZ.add(GyZ); // Message "/gyroZ <int>"

    Udp.beginPacket(IP_ordinateur, localPort);
    msgGyroZ.send(Udp);
    Udp.endPacket();
    msgGyroZ.empty(); // On vide l'espace en mémoire
    prevGyZ = GyZ;
  }

  // OSC ledState --------------------
  OSCMessage msgLed("/ledState");
  msgLed.add(ledState); // Message "/ledState <bool>"

  Udp.beginPacket(IP_ordinateur, localPort);
  msgLed.send(Udp);
  Udp.endPacket();
  msgLed.empty(); // On vide l'espace en mémoire

  lightCheck(); // Map l'accel à la puissance de la lumière.

  // OSC currentScene --------------------
  OSCMessage msgScene("/sceneID");
  msgScene.add(currentScene); // Message "/sceneID <int>"

  Udp.beginPacket(IP_ordinateur, localPort);
  msgScene.send(Udp);
  Udp.endPacket();
  msgScene.empty(); // On vide l'espace en mémoire

  Serial.println(AcX);
  OSCMessage msgIN;
  int size;
	if((size = Udp.parsePacket())>0){
		while(size--)
			msgIN.fill(Udp.read());
    if(!msgIN.hasError()){
			msgIN.dispatch("/cardScan", ledControl);
		}
  }
}

void ledControl(OSCMessage &msg)
{
  if (msg.isBoolean(0)){
		ledState = msg.getBoolean(0);
	}
  Serial.println(msg.getBoolean(0));
}

void lightCheck()
{
  if (ledState) {
    // Collecte les données X Y Z
    AcX_lightAverage = AcX;
    AcY_lightAverage = AcY;
    AcZ_lightAverage = AcZ;
    
    // Met les données en positif
    if (AcX_lightAverage < 0) {AcX_lightAverage*=-1;}
    if (AcY_lightAverage < 0) {AcY_lightAverage*=-1;}
    if (AcZ_lightAverage < 0) {AcZ_lightAverage*=-1;}

    mouvementAverage = (AcX_lightAverage + AcY_lightAverage + AcZ_lightAverage) / 3;
    lightIntensity = map(mouvementAverage, 0, 32768, 1, 12);
  } else {
    lightIntensity = 0;
  }
}

void setup_leds()
{
  stripLED.begin();
  stripLED.clear();
}

void ledControl()
{
  if (ledState) {
    for (int i = 0; i < nbOfLeds; i++) {
      if (currentScene == 0) { // Affiche rouge
        stripLED.setPixelColor(i,lightIntensity,0,0);
      } else if (currentScene == 1) { // Affiche vert
        stripLED.setPixelColor(i,0,lightIntensity,0);
      } else if (currentScene == 2) { // Affiche Bleu
        stripLED.setPixelColor(i,0,0,lightIntensity);
      }
    }
  } else {
    for (int i = 0; i < nbOfLeds; i++) {
      stripLED.setPixelColor(i,0,0,0);
    }
  }
  stripLED.show();
}

// Change la scene touch à chaque 1m30
void sceneTimer()
{
  sceneStep += 1;
  if (sceneStep >= 200)
  {
    while(prevScene == currentScene)
    {
      currentScene = random(0,3);
    }
    sceneStep = 0;
    prevScene = currentScene;
  }
}