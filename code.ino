#include <ESP8266WiFi.h>
#include <DHT.h>
#include <UbidotsESPMQTT.h>

//================ WIFI ==================
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

//================ UBIDOTS ===============
#define TOKEN "YOUR_UBIDOTS_TOKEN"
Ubidots client(TOKEN);

//================ DHT ===================
#define DHTPIN D4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

//================ PINS ==================
#define SOIL_PIN A0
#define RAIN_PIN D5
#define RELAY_PIN D1
#define BUZZER_PIN D2

#define TRIG_PIN D6
#define ECHO_PIN D7

//================ THRESHOLDS ============
const int SoilLow = 30;
const int SoilHigh = 70;
const int TankMinLevel = 10;

//========================================

long duration;
float distance;

float readTankLevel()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH);

  distance = duration * 0.034 / 2;

  return distance;
}

void setup()
{
  Serial.begin(115200);

  pinMode(RAIN_PIN, INPUT);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(RELAY_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected");

  client.wifiConnection(WIFI_SSID, WIFI_PASS);
}

void loop()
{
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  int soilRaw = analogRead(SOIL_PIN);

  int soilMoisture =
      map(soilRaw, 1023, 300, 0, 100);

  soilMoisture = constrain(soilMoisture, 0, 100);

  int rain = digitalRead(RAIN_PIN);

  float tankLevel = readTankLevel();

  bool pumpState = false;

  //========== WATER LEVEL CHECK ==========
  if (tankLevel > TankMinLevel)
  {
    digitalWrite(RELAY_PIN, HIGH);

    tone(BUZZER_PIN, 1000);
    delay(300);
    noTone(BUZZER_PIN);

    Serial.println("LOW WATER LEVEL");
  }

  else
  {
    //========== RAIN CHECK ==========
    if (rain == LOW)
    {
      digitalWrite(RELAY_PIN, HIGH);

      tone(BUZZER_PIN, 2000);
      delay(300);
      noTone(BUZZER_PIN);

      Serial.println("RAIN DETECTED");
    }

    else
    {
      //========== SOIL CHECK ==========
      if (soilMoisture < SoilLow)
      {
        digitalWrite(RELAY_PIN, LOW);

        pumpState = true;

        Serial.println("PUMP ON");
      }

      if (soilMoisture >= SoilHigh)
      {
        digitalWrite(RELAY_PIN, HIGH);

        pumpState = false;

        Serial.println("PUMP OFF");
      }
    }
  }

  //========== SERIAL ==========
  Serial.println("------------------");
  Serial.print("Temperature: ");
  Serial.println(temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity);

  Serial.print("Soil Moisture: ");
  Serial.print(soilMoisture);
  Serial.println("%");

  Serial.print("Tank Level: ");
  Serial.println(tankLevel);

  //========== UBIDOTS ==========
  client.add("temperature", temperature);
  client.add("humidity", humidity);
  client.add("soil_moisture", soilMoisture);
  client.add("tank_level", tankLevel);
  client.add("pump", pumpState);

  client.ubidotsPublish("smart-irrigation");

  delay(5000);
}
