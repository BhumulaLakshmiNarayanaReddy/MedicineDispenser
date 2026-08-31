#define BLYNK_TEMPLATE_ID "TMPL4I4W1Fq6p"
#define BLYNK_TEMPLATE_NAME "test"
#define BLYNK_AUTH_TOKEN "hog9tlylKbcX1w2Mo_P-Z3izGuSJaFdV"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include "time.h"
#include <LiquidCrystal_I2C.h>

// WiFi Credentials
char ssid[] = "qwertyud";
char pass[] = "123456789";

// NTP Configuration
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800;  // GMT+5:30 (India)
const int daylightOffset_sec = 0;

// Pin Definitions
#define TRIG_PIN 5
#define ECHO_PIN 18
#define SERVO_PIN_1 27
#define SERVO_PIN_2 26
#define SERVO_PIN_3 25
#define SERVO_PIN_4 33
#define BUZZER_PIN 2
#define LED1_PIN 23
#define LED2_PIN 4
#define LED3_PIN 15
#define LED4_PIN 19
#define BUTTON_PIN 32

// LCD Configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// System States
enum SystemState { IDLE, ACTIVATED, DETECTED, RESETTING };
SystemState currentStates[4] = {IDLE, IDLE, IDLE, IDLE};

// Time Targets
int targetHours[4] = {-1, -1, -1, -1};
int targetMinutes[4] = {-1, -1, -1, -1};
int targetSeconds[4] = {-1, -1, -1, -1};

// Components
Servo myServos[4];
String motorTexts[4] = {"Motor1", "Motor2", "Motor3", "Motor4"};
BlynkTimer timer;

// LCD lock
unsigned long lcdDisplayUntil = 0;
bool lcdLocked = false;

// For periodic serial printing
unsigned long lastSerialPrint = 0;
const unsigned long serialPrintInterval = 1000; // 1 second

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(LED1_PIN, OUTPUT); digitalWrite(LED1_PIN, LOW);
  pinMode(LED2_PIN, OUTPUT); digitalWrite(LED2_PIN, LOW);
  pinMode(LED3_PIN, OUTPUT); digitalWrite(LED3_PIN, LOW);
  pinMode(LED4_PIN, OUTPUT); digitalWrite(LED4_PIN, LOW);
  pinMode(TRIG_PIN, OUTPUT); digitalWrite(TRIG_PIN, LOW);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT); digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.print("Initializing...");

  // Attach servos to neutral position
  for(int i = 0; i < 4; i++) {
    myServos[i].attach(getServoPin(i));
    myServos[i].write(70);
    delay(100);
    myServos[i].detach();
  }

  // Connect WiFi
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  lcd.clear();
  lcd.print("WiFi Connected!");

  // Initialize Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();
  Serial.println("Connecting to Blynk...");

  // Sync time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  lcd.clear();
  lcd.print("Time Synced!");
  Serial.println("Time Synced!");

  // Setup timers
  timer.setInterval(1000L, checkTime);       // Check time every second
  timer.setInterval(200L, checkDistance);   // Check distance every 200ms
  timer.setInterval(1000L, updateLCD);      // Update LCD every second
}

void loop() {
  Blynk.run();
  timer.run();
  checkResetButton();
  
  // Print system status every second
  if (millis() - lastSerialPrint >= serialPrintInterval) {
    printSystemStatus();
    lastSerialPrint = millis();
  }
}

void printSystemStatus() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    return;
  }

  Serial.println("\n===== System Status =====");
  Serial.printf("Current Time: %02d:%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  
  Serial.println("Motor Status:");
  for(int i = 0; i < 4; i++) {
    String state;
    switch(currentStates[i]) {
      case IDLE: state = "IDLE"; break;
      case ACTIVATED: state = "ACTIVATED"; break;
      case DETECTED: state = "DETECTED"; break;
      case RESETTING: state = "RESETTING"; break;
    }
    
    Serial.printf("%s: %s", motorTexts[i].c_str(), state.c_str());
    if(targetHours[i] != -1) {
      Serial.printf(" (Set Time: %02d:%02d:%02d)", targetHours[i], targetMinutes[i], targetSeconds[i]);
    }
    Serial.println();
  }
  Serial.println("========================");
}

// Core Functions
void checkTime() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return;

  for(int i = 0; i < 4; i++) {
    if(timeinfo.tm_hour == targetHours[i] && 
       timeinfo.tm_min == targetMinutes[i] && 
       timeinfo.tm_sec == targetSeconds[i] &&
       currentStates[i] == IDLE) {
      activateSystem(i);
    }
  }
}

void checkDistance() {
  for(int i = 0; i < 4; i++) {
    if(currentStates[i] == ACTIVATED) {
      float distance = getDistance();
      if(distance > 0 && distance < 10) {
        objectDetected(i);
      }
    }
  }
}

void checkResetButton() {
  static bool lastState = HIGH;
  bool currentState = digitalRead(BUTTON_PIN);
  if(currentState == LOW && lastState == HIGH) {
    for(int i = 0; i < 4; i++) {
      if(currentStates[i] != IDLE) resetSystem(i);
    }
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("All systems reset via button press");
  }
  lastState = currentState;
}

// Helper Functions
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH);
  return duration * 0.034 / 2;
}

int getServoPin(int index) {
  const int pins[] = {SERVO_PIN_1, SERVO_PIN_2, SERVO_PIN_3, SERVO_PIN_4};
  return pins[index];
}

// System Operations
void activateSystem(int motorIndex) {
  currentStates[motorIndex] = ACTIVATED;
  digitalWrite(BUZZER_PIN, HIGH);
  digitalWrite(getLEDPin(motorIndex), HIGH);
  Serial.printf("%s activated at %02d:%02d:%02d\n", 
               motorTexts[motorIndex].c_str(), 
               targetHours[motorIndex], 
               targetMinutes[motorIndex], 
               targetSeconds[motorIndex]);
}

void objectDetected(int motorIndex) {
  currentStates[motorIndex] = DETECTED;
  digitalWrite(BUZZER_PIN, LOW);
  
  myServos[motorIndex].attach(getServoPin(motorIndex));
  for(int pos = 70; pos >= 0; pos--) {
    myServos[motorIndex].write(pos);
    delay(20);
  }

  lcdLocked = true;
  lcdDisplayUntil = millis() + 5000;
  lcd.clear();
  lcd.print(motorTexts[motorIndex]);
  Serial.printf("Object detected for %s! Servo activated.\n", motorTexts[motorIndex].c_str());
}

void resetSystem(int motorIndex) {
  if(myServos[motorIndex].attached()) {
    for(int pos = 0; pos <= 70; pos++) {
      myServos[motorIndex].write(pos);
      delay(20);
    }
    myServos[motorIndex].detach();
  }
  
  digitalWrite(getLEDPin(motorIndex), LOW);
  currentStates[motorIndex] = IDLE;
  Serial.printf("%s reset to idle state\n", motorTexts[motorIndex].c_str());
}

int getLEDPin(int index) {
  const int pins[] = {LED1_PIN, LED2_PIN, LED3_PIN, LED4_PIN};
  return pins[index];
}

void updateLCD() {
  if(lcdLocked && millis() < lcdDisplayUntil) return;
  lcdLocked = false;
  
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return;
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.printf("Time: %02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  
  lcd.setCursor(0, 1);
  int activeCount = 0;
  for(int i = 0; i < 4; i++) {
    if(currentStates[i] != IDLE) activeCount++;
  }
  lcd.printf("Active: %d/4", activeCount);
}

// Blynk Handlers
BLYNK_WRITE(V0) { 
  int s = param.asInt(); 
  targetHours[0] = s/3600; 
  targetMinutes[0] = (s%3600)/60; 
  targetSeconds[0] = s%60; 
  Serial.printf("Motor 1 time set to: %02d:%02d:%02d\n", targetHours[0], targetMinutes[0], targetSeconds[0]);
}

BLYNK_WRITE(V1) { 
  int s = param.asInt(); 
  targetHours[1] = s/3600; 
  targetMinutes[1] = (s%3600)/60; 
  targetSeconds[1] = s%60; 
  Serial.printf("Motor 2 time set to: %02d:%02d:%02d\n", targetHours[1], targetMinutes[1], targetSeconds[1]);
}

BLYNK_WRITE(V2) { 
  int s = param.asInt(); 
  targetHours[2] = s/3600; 
  targetMinutes[2] = (s%3600)/60; 
  targetSeconds[2] = s%60; 
  Serial.printf("Motor 3 time set to: %02d:%02d:%02d\n", targetHours[2], targetMinutes[2], targetSeconds[2]);
}

BLYNK_WRITE(V3) { 
  int s = param.asInt(); 
  targetHours[3] = s/3600; 
  targetMinutes[3] = (s%3600)/60; 
  targetSeconds[3] = s%60; 
  Serial.printf("Motor 4 time set to: %02d:%02d:%02d\n", targetHours[3], targetMinutes[3], targetSeconds[3]);
}

BLYNK_WRITE(V4) { 
  motorTexts[0] = param.asStr(); 
  Serial.print("Motor 1 text set to: ");
  Serial.println(motorTexts[0]);
}

BLYNK_WRITE(V5) { 
  motorTexts[1] = param.asStr(); 
  Serial.print("Motor 2 text set to: ");
  Serial.println(motorTexts[1]);
}

BLYNK_WRITE(V6) { 
  motorTexts[2] = param.asStr(); 
  Serial.print("Motor 3 text set to: ");
  Serial.println(motorTexts[2]);
}

BLYNK_WRITE(V7) { 
  motorTexts[3] = param.asStr(); 
  Serial.print("Motor 4 text set to: ");
  Serial.println(motorTexts[3]);
}

BLYNK_CONNECTED() {
  Serial.println("Blynk connected - syncing virtual pins");
  Blynk.syncVirtual(V0, V1, V2, V3, V4, V5, V6, V7);
}
