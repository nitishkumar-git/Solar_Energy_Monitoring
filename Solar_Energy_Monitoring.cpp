#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <ThingSpeak.h>
#include "DHT.h"

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- DHT11 ----------------
#define DHTPIN 14
#define DHTTYPE DHT11
DHT dHT(DHTPIN, DHTTYPE);

// ---------------- Sensor Pins ----------------
const int voltageSensor = 34;
const int currentPin    = 33;
const int ldrPin        = 32;

// ---------------- Voltage Divider ----------------
float R1 = 30000.0;
float R2 = 7500.0;

// ---------------- ACS712 (30A) ----------------
float sensitivity = 0.066;  
float offsetADC = 0;

// ---------------- WiFi + ThingSpeak ----------------
const char* ssid = "Nitish_Mehta";
const char* password = "niti$h392";

unsigned long channelID = 3185956;
const char* writeAPIKey = "5S63TQ0WVFIL1WJI";

WiFiClient client;

// ---------- averaging function ----------
float avgADC(int pin, int samples = 50) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delayMicroseconds(200);
  }
  return (float)sum / samples;
}

void setup() {
  Serial.begin(115200);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("7th Sem Project");
  lcd.setCursor(0,1);
  lcd.print("Solar Monitoring");
  delay(1500);
  lcd.clear();

  dHT.begin();

  analogSetPinAttenuation(voltageSensor, ADC_11db);
  analogSetPinAttenuation(currentPin, ADC_11db);

  // ---------------- ACS712 AUTO OFFSET CALIBRATION ----------------
  long sum = 0;
  for (int i = 0; i < 1000; i++) {
    sum += analogRead(currentPin);
    delay(1);
  }
  offsetADC = sum / 1000.0;

  // ---------------- WiFi ----------------
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
  }

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(600);
  lcd.clear();

  ThingSpeak.begin(client);
}

void loop() {

  // ---------------- Solar Voltage ----------------
  float rawV = avgADC(voltageSensor);
  float vOut = rawV * (3.3 / 4095.0);
  float solarVolt = vOut * ((R1 + R2) / R2);

  // ---------------- ACS712 Current ----------------
  float rawI = avgADC(currentPin);

  float vPin = rawI * (3.3 / 4095.0);
  float vOffset = offsetADC * (3.3 / 4095.0);

  float currentA = (vPin - vOffset) / sensitivity;
  currentA = abs(currentA);

  if (currentA < 0.10) currentA = 0;

  // ---------------- DHT11 ----------------
  float temperature = dHT.readTemperature();
  float humidity = dHT.readHumidity();
  if (isnan(temperature) || isnan(humidity)) {
    temperature = 0;
    humidity = 0;
  }

  // ---------------- LDR ----------------
  int ldrValue = analogRead(ldrPin);
  int ldrPercent = map(ldrValue, 0, 4095, 0, 100);

  // ---------------- LCD Display ----------------
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("V:");
  lcd.print(solarVolt,1);
  lcd.print(" I:");
  lcd.print(currentA,2);
  lcd.print("A");

  lcd.setCursor(0,1);
  lcd.print("T:");
  lcd.print(temperature,1);   // <<< temperature in decimal
  lcd.print("C ");
  lcd.print("H:");
  lcd.print(humidity,0);
  lcd.print("%");

  // ---------------- Serial Monitor ----------------
  Serial.print("Voltage: "); Serial.print(solarVolt);
  Serial.print(" V | Current: "); Serial.print(currentA);
  Serial.print(" A | Temp: "); Serial.print(temperature);
  Serial.print(" C | Hum: "); Serial.print(humidity);
  Serial.print(" % | LDR: "); Serial.print(ldrPercent);
  Serial.println(" %");

  // ---------------- ThingSpeak Upload ----------------
  ThingSpeak.setField(1, solarVolt);
  ThingSpeak.setField(2, currentA);
  ThingSpeak.setField(3, humidity);
  ThingSpeak.setField(4, temperature);
  ThingSpeak.setField(5, ldrPercent);

  int code = ThingSpeak.writeFields(channelID, writeAPIKey);
  Serial.print("ThingSpeak Response: ");
  Serial.println(code);

  delay(20000);
}
