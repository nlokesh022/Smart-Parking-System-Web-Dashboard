#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>

/* ------------ WiFi ------------ */
const char* ssid = "Lokiii";
const char* password = "0987654321";

/* ------------ ThingSpeak ------------ */
String apiKey = "P7NJXGZU9F9TVZLW";
const char* server = "http://api.thingspeak.com/update";

/* ------------ LCD ------------ */
LiquidCrystal_I2C lcd(0x27, 16, 2);

/* ------------ Servo ------------ */
Servo gateServo;
#define servoPin 19

/* ------------ Ultrasonic ------------ */
#define trigEntry 5
#define echoEntry 18
#define trigExit  12
#define echoExit  13

/* ------------ Parking ------------ */
const int TOTAL_SLOTS = 4;
int slots[TOTAL_SLOTS] = {0, 0, 0, 0};
int availableSlots = TOTAL_SLOTS;

/* ------------ Flags ------------ */
bool entryFlag = false;
bool exitFlag  = false;
bool gateOpen  = false;

/* ------------ Timing ------------ */
unsigned long lastUpload = 0;
const unsigned long uploadInterval = 15000;

/* ------------ Distance Function ------------ */
int getDistance(int trigPin, int echoPin)
{
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 100;

  return duration * 0.034 / 2;
}

void setup()
{
  Serial.begin(115200);

  pinMode(trigEntry, OUTPUT);
  pinMode(echoEntry, INPUT);
  pinMode(trigExit, OUTPUT);
  pinMode(echoExit, INPUT);

  /* ✅ FIXED SERVO FOR ESP32 */
  gateServo.setPeriodHertz(50);
  gateServo.attach(servoPin, 500, 2400);
  gateServo.write(0);

  lcd.init();
  lcd.backlight();
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(1500);
  lcd.clear();
}

void loop()
{
  int entryDist = getDistance(trigEntry, echoEntry);
  int exitDist  = getDistance(trigExit, echoExit);

  /* ------------ ENTRY ------------ */
  if (entryDist < 10 && !entryFlag && availableSlots > 0)
  {
    entryFlag = true;

    for (int i = 0; i < TOTAL_SLOTS; i++)
    {
      if (slots[i] == 0)
      {
        slots[i] = 1;
        availableSlots--;
        break;
      }
    }

    gateOpen = true;
    gateServo.write(90);
    delay(2000);
    gateServo.write(0);
    gateOpen = false;
  }

  /* ------------ EXIT ------------ */
  if (exitDist < 10 && !exitFlag && availableSlots < TOTAL_SLOTS)
  {
    exitFlag = true;

    for (int i = TOTAL_SLOTS - 1; i >= 0; i--)
    {
      if (slots[i] == 1)
      {
        slots[i] = 0;
        availableSlots++;
        break;
      }
    }

    gateOpen = true;
    gateServo.write(90);
    delay(2000);
    gateServo.write(0);
    gateOpen = false;
  }

  if (entryDist > 15) entryFlag = false;
  if (exitDist > 15)  exitFlag  = false;

  /* ------------ LCD ------------ */
  lcd.clear();
  if (availableSlots > 0)
  {
    lcd.setCursor(0, 0);
    lcd.print("  WELCOME");
    lcd.setCursor(0, 1);
    lcd.print("AvailableSlots:");
    lcd.print(availableSlots);
  }
  else
  {
    lcd.setCursor(0, 0);
    lcd.print("PARKING FULL");
  }

  /* ------------ ThingSpeak ------------ */
  if (millis() - lastUpload > uploadInterval)
  {
    if (WiFi.status() == WL_CONNECTED)
    {
      HTTPClient http;

      String url = String(server) +
        "?api_key=" + apiKey +
        "&field1=" + String(slots[0]) +
        "&field2=" + String(slots[1]) +
        "&field3=" + String(slots[2]) +
        "&field4=" + String(slots[3]) +
        "&field5=" + String(gateOpen) +
        "&field6=" + String(availableSlots);

      http.begin(url);
      http.GET();
      http.end();

      Serial.println("ThingSpeak Updated");
    }
    lastUpload = millis();
  }

  /* ------------ Serial ------------ */
  Serial.print("Slots: ");
  for (int i = 0; i < TOTAL_SLOTS; i++)
  {
    Serial.print(slots[i]);
    Serial.print(" ");
  }
  Serial.print(" | Available: ");
  Serial.println(availableSlots);

  delay(300);
}