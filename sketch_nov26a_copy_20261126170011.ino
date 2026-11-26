#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <DHT.h>

// WiFi Details
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// Telegram Details
#define BOT_TOKEN "YOUR_BOT_TOKEN"
#define CHAT_ID "YOUR_CHAT_ID"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// Sensor Pins
#define SOIL1 34
#define SOIL2 35
#define RAIN 27
#define WATER_LEVEL 32
#define DHTPIN 4
#define VIBRATION 26

// Output Pins
#define PUMP 18
#define DRAIN_PUMP 19
#define BUZZER 25

#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Threshold Values
int soilThreshold = 2500;
int waterThreshold = 2500;

bool emergencyAlertSent = false;

void setup() {

  Serial.begin(115200);

  pinMode(RAIN, INPUT);
  pinMode(VIBRATION, INPUT);

  pinMode(PUMP, OUTPUT);
  pinMode(DRAIN_PUMP, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // Assuming active LOW relay modules
  digitalWrite(PUMP, HIGH);
  digitalWrite(DRAIN_PUMP, HIGH);
  digitalWrite(BUZZER, LOW);

  dht.begin();

  // Connect WiFi
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");

  client.setInsecure();

  bot.sendMessage(
    CHAT_ID,
    "Smart Irrigation System Started!",
    ""
  );
}

void loop() {

  // Step 1: Read Soil Moisture
  int soil1 = analogRead(SOIL1);
  int soil2 = analogRead(SOIL2);

  // Step 2: Read Rain Sensor
  bool raining = (digitalRead(RAIN) == LOW);

  // Step 3: Read Water Level
  int water = analogRead(WATER_LEVEL);

  // Step 4: Read Temperature and Humidity
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // Step 5: Read Vibration Sensor
  bool vibration = (digitalRead(VIBRATION) == HIGH);

  // Display Sensor Values
  Serial.println("----- SMART IRRIGATION -----");

  Serial.print("Soil 1: ");
  Serial.println(soil1);

  Serial.print("Soil 2: ");
  Serial.println(soil2);

  Serial.print("Water Level: ");
  Serial.println(water);

  Serial.print("Rain: ");
  Serial.println(raining ? "YES" : "NO");

  if (!isnan(temperature) && !isnan(humidity)) {
    Serial.print("Temperature: ");
    Serial.println(temperature);

    Serial.print("Humidity: ");
    Serial.println(humidity);
  }

  // Step 6: Automatic Irrigation

  bool dry1 = soil1 > soilThreshold;
  bool dry2 = soil2 > soilThreshold;

  bool emergency = false;

  // Check for heavy rain
  if (raining) {
    Serial.println("Rain Detected!");
  }

  // Start irrigation only when soil is dry,
  // rain is absent and sufficient water is available.
  if ((dry1 || dry2) && !raining && water > waterThreshold) {

    digitalWrite(PUMP, LOW);

    Serial.println("Water Pump ON");

  } else {

    digitalWrite(PUMP, HIGH);

    Serial.println("Water Pump OFF");
  }

  // Step 7: Excess Water Detection

  if (water < 1000) {

    digitalWrite(PUMP, HIGH);
    digitalWrite(DRAIN_PUMP, LOW);

    Serial.println("Excess Water Detected!");
    Serial.println("Drainage Pump ON");

    emergency = true;

  } else {

    digitalWrite(DRAIN_PUMP, HIGH);
  }

  // Step 8: Emergency Monitoring

  if (raining || vibration ||
      (water < 1000 && water > 0)) {

    emergency = true;
  }

  // Step 9: Temperature Monitoring

  if (!isnan(temperature) && temperature > 40) {

    emergency = true;
    Serial.println("High Temperature Alert!");
  }

  // Step 10: Buzzer and Farmer Alert

  if (emergency) {

    digitalWrite(BUZZER, HIGH);

    if (!emergencyAlertSent) {

      bot.sendMessage(
        CHAT_ID,
        "WARNING! Smart Irrigation Emergency Alert!\n"
        "Please check your agricultural field.",
        ""
      );

      emergencyAlertSent = true;
    }

  } else {

    digitalWrite(BUZZER, LOW);
    emergencyAlertSent = false;
  }

  // Step 11: Send System Status

  Serial.println("Monitoring Continues...");

  delay(3000);
}
Ai ta check kor
