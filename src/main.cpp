#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <time.h>    //telegram might require time for connection

// --- credentials passed using credentials.ini---

// --- Pin ---
#define PIR_PIN 15
#define LED_PIN 2

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

bool motionDetected = false;
unsigned long lastAlertTime = 0;
const unsigned long cooldown = 10000; // 10 sec between alerts

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
}


void syncTime() {
  Serial.println("Syncing time...");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  struct tm timeinfo;
  int retry = 0;
  while (!getLocalTime(&timeinfo) && retry < 10) {
    Serial.println("Waiting for time sync...");
    delay(1000);
    retry++;
  }
  Serial.println("Time synced!");
}


void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  
  connectWiFi();
  syncTime();        // ← sync time before Telegram
  client.setInsecure(); // Required for Telegram SSL

    // Blink LED 3 times to confirm system is ready
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
  
  delay(60000); // PIR warm-up
  Serial.println("Testing Telegram connection...");
  
  // Test message directly in setup
  bool result = bot.sendMessage(CHAT_ID, "Test message", "");
  if (result) {
    Serial.println("SUCCESS - Telegram works!");
  } else {
    Serial.println("FAILED - Telegram not responding");
    Serial.println("Check token and chat ID");
  }
  
  Serial.println("System ready. Monitoring for motion...");
}

void loop() {
  int state = digitalRead(PIR_PIN);
  
  //Serial.println(state);   //temp

  if (state == HIGH && !motionDetected) {
    motionDetected = true;
    unsigned long now = millis();

    if (now - lastAlertTime > cooldown) {
        for (int i = 0; i < 5; i++) {
            digitalWrite(LED_PIN, HIGH);
            delay(100);
            digitalWrite(LED_PIN, LOW);
            delay(100);
        }
        Serial.println("Motion detected! Sending alert...");
        bot.sendMessage(CHAT_ID, "🚨 Motion Detected!", "");
        lastAlertTime = now;
    }
  }

  if (state == LOW) {
    motionDetected = false;
    digitalWrite(LED_PIN, LOW);    // Make sure LED is off when no motion
  }

  delay(200);
}