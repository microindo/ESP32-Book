#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

const int ledPin = 13;
const int btnPin = 15;
const int servoPin = 12;
const int lockAngle = 0;
const int unlockAngle = 90;

Servo doorLock;
bool isLocked = true;
bool lastBtnState = HIGH;

void unlockDoor() {
  doorLock.write(unlockAngle);
  digitalWrite(ledPin, HIGH);
  isLocked = false;
  Blynk.virtualWrite(V1, 1);
  Serial.println("Pintu Terbuka");
}

void lockDoor() {
  doorLock.write(lockAngle);
  digitalWrite(ledPin, LOW);
  isLocked = true;
  Blynk.virtualWrite(V1, 0);
  Serial.println("Pintu Terkunci");
}

void handleManualButton() {
  bool btnState = digitalRead(btnPin);
  if (btnState == LOW && lastBtnState == HIGH) {
    delay(50);
    if (digitalRead(btnPin) == LOW) {
      if (isLocked) {
        unlockDoor();
      } else {
        lockDoor();
      }
    }
  }
  lastBtnState = btnState;
}

BLYNK_WRITE(V0) {
  int value = param.asInt();
  if (value == 1) {
    unlockDoor();
  } else {
    lockDoor();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  pinMode(btnPin, INPUT_PULLUP);
  doorLock.attach(servoPin);
  doorLock.write(lockAngle);
  Blynk.begin(auth, ssid, pass);
}

void loop() {
  Blynk.run();
  handleManualButton();
}
