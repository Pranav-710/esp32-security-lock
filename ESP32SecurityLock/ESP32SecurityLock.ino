#include <Keypad.h>
#include <LiquidCrystal.h>
#include <ESP32Servo.h>

#if __has_include("secrets.h")
#include "secrets.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#define ENABLE_BLYNK 1
#else
#define ENABLE_BLYNK 0
#endif

const int buzzerPin = 13;
const int servoPin = 15;
const int lockedAngle = 90;
const int unlockedAngle = 0;
const int maxAttempts = 5;

Servo servo;
LiquidCrystal lcd(23, 22, 21, 19, 4, 2);

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {16, 17, 5, 18};
byte colPins[COLS] = {33, 32, 0, 12};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

String password = "";
int failedAttempts = 0;

enum State { UNLOCKED, LOCKED, LOCKOUT };
State state = UNLOCKED;

bool alertPending = false;
unsigned long lastConnectAttempt = 0;

void serviceBlynk() {
#if ENABLE_BLYNK
  if (WiFi.status() != WL_CONNECTED) return;

  if (!Blynk.connected() && millis() - lastConnectAttempt >= 5000) {
    lastConnectAttempt = millis();
    Blynk.connect(100);
  }

  if (Blynk.connected()) {
    Blynk.run();

    if (alertPending) {
      Blynk.logEvent("security_alert", "Five incorrect password attempts");
      alertPending = false;
    }
  }
#endif
}

void waitMs(unsigned long duration) {
  unsigned long start = millis();
  while (millis() - start < duration) {
    serviceBlynk();
    delay(5);
  }
}

char readKey() {
  char key = NO_KEY;

  while (key == NO_KEY) {
    serviceBlynk();
    key = keypad.getKey();
    delay(5);
  }

  return key;
}

String readPassword() {
  String pin = "";

  lcd.setCursor(7, 2);
  lcd.print("[____]");

  while (pin.length() < 4) {
    char key = readKey();
    lcd.setCursor(8 + pin.length(), 2);
    lcd.print('*');
    pin += key;
  }

  return pin;
}

void moveServo(int target) {
  int pos = servo.read();

  while (pos != target) {
    pos += (target > pos) ? 1 : -1;
    servo.write(pos);
    delay(15);
  }
}

void lockDoor() {
  moveServo(lockedAngle);
  state = LOCKED;

  lcd.clear();
  lcd.setCursor(5, 1);
  lcd.print("# LOCKED #");
  waitMs(1000);
}

void setPassword() {
  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("Set New Password");

  password = readPassword();
  failedAttempts = 0;

  lcd.clear();
  lcd.setCursor(4, 2);
  lcd.print("PASSWORD SET");
  waitMs(500);

  lockDoor();
}

void unlockedMenu() {
  lcd.clear();
  lcd.setCursor(6, 0);
  lcd.print("UNLOCKED");
  lcd.setCursor(6, 1);
  lcd.print("Choice:");
  lcd.setCursor(2, 2);
  lcd.print("A : New password");
  lcd.setCursor(6, 3);
  lcd.print("# : Lock");

  char key = readKey();

  if (key == '#') {
    lockDoor();
  } else if (key == 'A') {
    setPassword();
  } else {
    lcd.clear();
    lcd.setCursor(3, 1);
    lcd.print("INVALID CHOICE");
    tone(buzzerPin, 262, 100);
    waitMs(1000);
  }
}

void checkPassword() {
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("Enter Password");

  if (readPassword() == password) {
    moveServo(unlockedAngle);
    failedAttempts = 0;
    state = UNLOCKED;
    return;
  }

  failedAttempts++;
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Incorrect Password");
  tone(buzzerPin, 262, 100);
  waitMs(1500);

  lcd.clear();
  lcd.setCursor(4, 1);
  lcd.print(maxAttempts - failedAttempts);
  lcd.print(" tries left");
  waitMs(1500);

  if (failedAttempts >= maxAttempts) {
    state = LOCKOUT;
    lcd.clear();
    lcd.setCursor(3, 2);
    lcd.print("SYSTEM LOCKED");
    alertPending = true;
    tone(buzzerPin, 262, 3000);
  }
}

void setup() {
  lcd.begin(20, 4);
  pinMode(buzzerPin, OUTPUT);

  servo.attach(servoPin, 500, 2400);
  servo.write(unlockedAngle);

#if ENABLE_BLYNK
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Blynk.config(BLYNK_AUTH_TOKEN);
#endif

  setPassword();
}

void loop() {
  serviceBlynk();

  if (state == LOCKED) {
    checkPassword();
  } else if (state == UNLOCKED) {
    unlockedMenu();
  } else {
    delay(10);
  }
}
