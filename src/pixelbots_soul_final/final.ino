#include <WiFi.h>
#include <MQTT.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#include "perfect.h"
#include "normal.h"
#include "bad.h"

const char* WIFI_SSID = "...";
const char* WIFI_PASSWORD = "...";

const char* MQTT_BROKER = "...";
const int MQTT_PORT = ...;

const char* MQTT_USERNAME = "...";
const char* MQTT_PASSWORD = "...";

const char* TOPIC_TEMPERATURE =
  "pixelbot/temperature";

const char* TOPIC_HUMIDITY =
  "pixelbot/humidity";

const char* TOPIC_LIGHT =
  "pixelbot/light";

const char* TOPIC_AIRQUALITY =
  "pixelbot/airquality";

const char* TOPIC_STATE =
  "pixelbot/state";

const char* TOPIC_RECOMMENDATION =
  "pixelbot/recommendation";

const char* TOPIC_SLEEP =
  "pixelbot/sleep";

const unsigned long MQTT_PUBLISH_INTERVAL = 5000;

unsigned long lastMqttPublish = 0;

const unsigned long WIFI_RECONNECT_INTERVAL = 5000;
const unsigned long MQTT_RECONNECT_INTERVAL = 5000;

unsigned long lastWiFiReconnect = 0;
unsigned long lastMqttReconnect = 0;


WiFiClient net;
MQTTClient client(256);


#define DHT_PIN 4
#define DHT_TYPE DHT11

#define LDR_PIN 35
#define MQ135_PIN 34

#define RGB_RED 25
#define RGB_GREEN 26
#define RGB_BLUE 27

#define EYE_LEFT 32
#define EYE_RIGHT 33

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

TwoWire I2C_OLED1 = TwoWire(0);
TwoWire I2C_OLED2 = TwoWire(1);

Adafruit_SSD1306 display1(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &I2C_OLED1,
  -1
);

Adafruit_SSD1306 display2(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &I2C_OLED2,
  -1
);


DHT dht(DHT_PIN, DHT_TYPE);


enum PixelbotState {
  STATE_GOOD,
  STATE_OK,
  STATE_CRITICAL
};


enum RecommendationType {
  REC_NONE,
  REC_AIR_BAD,
  REC_HUMID_HIGH,
  REC_HUMID_LOW,
  REC_TEMP_HIGH,
  REC_TEMP_LOW,
  REC_TEMP_SLIGHT_HIGH,
  REC_TEMP_SLIGHT_LOW,
  REC_AIR_OK,
  REC_HUMID_OK_HIGH
};

RecommendationType recommendations[8];

int recommendationCount = 0;
int currentRecommendation = 0;

unsigned long lastRecommendationChange = 0;

const unsigned long RECOMMENDATION_INTERVAL = 4000;


bool sleepModeActive = false;

const int NIGHT_THRESHOLD = 700;


void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println();
  Serial.print("Verbinde mit WLAN: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}


void updateWiFiConnection() {

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long currentTime = millis();

  if (
    currentTime - lastWiFiReconnect
    >= WIFI_RECONNECT_INTERVAL
  ) {

    lastWiFiReconnect = currentTime;

    Serial.println("WLAN nicht verbunden...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}


void connectMQTT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (client.connected()) {
    return;
  }

  unsigned long currentTime = millis();

  if (
    currentTime - lastMqttReconnect
    < MQTT_RECONNECT_INTERVAL
  ) {
    return;
  }

  lastMqttReconnect = currentTime;

  Serial.print("Verbinde mit MQTT-Broker... ");

  // eindeutige Client-ID
  String clientID = "Pixelbot-";

  uint64_t chipID = ESP.getEfuseMac();

  clientID += String(
    (uint32_t)(chipID & 0xFFFFFFFF),
    HEX
  );

  if (
    client.connect(
      clientID.c_str(),
      MQTT_USERNAME,
      MQTT_PASSWORD
    )
  ) {

    Serial.println("verbunden!");

  }

  else {

    Serial.println("fehlgeschlagen.");
  }
}


PixelbotState evaluateTemperature(float temp) {

  if (temp >= 19 && temp <= 24) {
    return STATE_GOOD;
  }

  if (
    (temp >= 17 && temp < 19) ||
    (temp > 24 && temp <= 27)
  ) {
    return STATE_OK;
  }

  return STATE_CRITICAL;
}


PixelbotState evaluateHumidity(float humidity) {

  if (humidity >= 40 && humidity <= 60) {
    return STATE_GOOD;
  }

  if (
    (humidity >= 30 && humidity < 40) ||
    (humidity > 60 && humidity <= 70)
  ) {
    return STATE_OK;
  }

  return STATE_CRITICAL;
}


PixelbotState evaluateAirQuality(int mqValue) {

  if (mqValue < 950) {
    return STATE_GOOD;
  }

  if (mqValue <= 1100) {
    return STATE_OK;
  }

  return STATE_CRITICAL;
}

PixelbotState getOverallState(
  PixelbotState tempState,
  PixelbotState humidityState,
  PixelbotState airState
) {

  if (
    tempState == STATE_CRITICAL ||
    humidityState == STATE_CRITICAL ||
    airState == STATE_CRITICAL
  ) {

    return STATE_CRITICAL;
  }

  if (
    tempState == STATE_OK ||
    humidityState == STATE_OK ||
    airState == STATE_OK
  ) {

    return STATE_OK;
  }

  return STATE_GOOD;
}


const char* stateToText(
  PixelbotState state
) {

  if (state == STATE_GOOD) {
    return "GOOD";
  }

  if (state == STATE_OK) {
    return "OK";
  }

  return "CRITICAL";
}


void setRGB(
  PixelbotState state
) {

  digitalWrite(RGB_RED, LOW);
  digitalWrite(RGB_GREEN, LOW);
  digitalWrite(RGB_BLUE, LOW);

  if (state == STATE_GOOD) {

    // Grün
    digitalWrite(RGB_GREEN, HIGH);
  }

  else if (state == STATE_OK) {

    // Gelb = Rot + Grün
    digitalWrite(RGB_RED, HIGH);
    digitalWrite(RGB_GREEN, HIGH);
  }

  else {

    // Rot
    digitalWrite(RGB_RED, HIGH);
  }
}

void showMouth(
  PixelbotState state
) {

  display1.clearDisplay();

  const unsigned char* bitmap;

  if (state == STATE_GOOD) {

    bitmap = perfect;
  }

  else if (state == STATE_OK) {

    bitmap = normal;
  }

  else {

    bitmap = bad;
  }

  // Image2CPP SSD1306 vertical pages
  // direkt in den Displaybuffer kopieren
  memcpy_P(
    display1.getBuffer(),
    bitmap,
    128 * 64 / 8
  );

  display1.display();
}

void showMessageLarge(
  const char* line1,
  const char* line2
) {

  display2.clearDisplay();

  display2.setTextColor(SSD1306_WHITE);
  display2.setTextSize(2);

  display2.setCursor(0, 8);
  display2.println(line1);

  display2.setCursor(0, 36);
  display2.println(line2);

  display2.display();
}

void showMessageMedium(
  const char* line1,
  const char* line2,
  const char* line3
) {

  display2.clearDisplay();

  display2.setTextColor(SSD1306_WHITE);

  display2.setTextSize(1);
  display2.setCursor(0, 5);
  display2.println(line1);

  display2.setTextSize(2);
  display2.setCursor(0, 20);
  display2.println(line2);

  display2.setTextSize(1);
  display2.setCursor(0, 49);
  display2.println(line3);

  display2.display();
}

void showMessageSmall(
  const char* line1,
  const char* line2,
  const char* line3
) {

  display2.clearDisplay();

  display2.setTextColor(SSD1306_WHITE);
  display2.setTextSize(1);

  display2.setCursor(0, 10);
  display2.println(line1);

  display2.setCursor(0, 28);
  display2.println(line2);

  display2.setCursor(0, 46);
  display2.println(line3);

  display2.display();
}

void updateSleepMode(
  int ldrValue
) {

  bool shouldSleep =
    ldrValue < NIGHT_THRESHOLD;

  if (
    shouldSleep &&
    !sleepModeActive
  ) {

    sleepModeActive = true;

    // Augen aus
    digitalWrite(EYE_LEFT, LOW);
    digitalWrite(EYE_RIGHT, LOW);

    // RGB aus
    digitalWrite(RGB_RED, LOW);
    digitalWrite(RGB_GREEN, LOW);
    digitalWrite(RGB_BLUE, LOW);

    // OLEDs aus
    display1.ssd1306_command(
      SSD1306_DISPLAYOFF
    );

    display2.ssd1306_command(
      SSD1306_DISPLAYOFF
    );

    Serial.println(
      "Pixelbot: SLEEP MODE"
    );
  }

  else if (
    !shouldSleep &&
    sleepModeActive
  ) {

    sleepModeActive = false;

    // OLEDs einschalten
    display1.ssd1306_command(
      SSD1306_DISPLAYON
    );

    display2.ssd1306_command(
      SSD1306_DISPLAYON
    );

    // Augen einschalten
    digitalWrite(
      EYE_LEFT,
      HIGH
    );

    digitalWrite(
      EYE_RIGHT,
      HIGH
    );

    // Recomms wieder von vorne
    currentRecommendation = 0;

    lastRecommendationChange =
      millis();

    Serial.println(
      "Pixelbot: AUFGEWACHT"
    );
  }
}


void buildRecommendations(
  float temperature,
  float humidity,
  int mqValue
) {

  recommendationCount = 0;


  if (mqValue > 1100) {

    recommendations[
      recommendationCount++
    ] = REC_AIR_BAD;
  }

  else if (mqValue >= 950) {

    recommendations[
      recommendationCount++
    ] = REC_AIR_OK;
  }


  if (humidity > 70) {

    recommendations[
      recommendationCount++
    ] = REC_HUMID_HIGH;
  }

  else if (humidity > 60) {

    recommendations[
      recommendationCount++
    ] = REC_HUMID_OK_HIGH;
  }

  else if (humidity < 30) {

    recommendations[
      recommendationCount++
    ] = REC_HUMID_LOW;
  }

  if (temperature > 27) {

    recommendations[
      recommendationCount++
    ] = REC_TEMP_HIGH;
  }

  else if (temperature > 24) {

    recommendations[
      recommendationCount++
    ] = REC_TEMP_SLIGHT_HIGH;
  }

  else if (temperature < 17) {

    recommendations[
      recommendationCount++
    ] = REC_TEMP_LOW;
  }

  else if (temperature < 19) {

    recommendations[
      recommendationCount++
    ] = REC_TEMP_SLIGHT_LOW;
  }

  if (recommendationCount == 0) {

    recommendations[0] =
      REC_NONE;

    recommendationCount = 1;
  }

  if (
    currentRecommendation
    >= recommendationCount
  ) {

    currentRecommendation = 0;
  }
}

const char* recommendationToText(
  RecommendationType recommendation
) {

  switch (recommendation) {

    case REC_AIR_BAD:
      return "Bitte lueften";

    case REC_HUMID_HIGH:
      return "Feuchte zu hoch - Schimmelrisiko senken";

    case REC_HUMID_LOW:
      return "Luft sehr trocken - Feuchtigkeit erhoehen";

    case REC_TEMP_HIGH:
      return "Raum zu warm - bitte kuehlen";

    case REC_TEMP_LOW:
      return "Raum zu kalt - bitte heizen";

    case REC_TEMP_SLIGHT_HIGH:
      return "Raum etwas warm";

    case REC_TEMP_SLIGHT_LOW:
      return "Raum etwas kuehl";

    case REC_AIR_OK:
      return "Luft noch okay - lueften sinnvoll";

    case REC_HUMID_OK_HIGH:
      return "Feuchte erhoeht - lueften empfohlen";

    case REC_NONE:
    default:
      return "Alles super";
  }
}

void displayRecommendation(
  RecommendationType recommendation
) {

  switch (recommendation) {

    case REC_AIR_BAD:

      showMessageLarge(
        "BITTE",
        "LUEFTEN"
      );

      break;

    case REC_HUMID_HIGH:

      showMessageSmall(
        "Feuchte zu hoch",
        "Bitte lueften",
        "Schimmelrisiko senken"
      );

      break;

    case REC_HUMID_LOW:

      showMessageSmall(
        "Luft sehr trocken",
        "Feuchtigkeit",
        "erhoehen"
      );

      break;

    case REC_TEMP_HIGH:

      showMessageLarge(
        "ZU WARM",
        "KUEHLEN"
      );

      break;

    case REC_TEMP_LOW:

      showMessageLarge(
        "BITTE",
        "HEIZEN"
      );

      break;

    case REC_TEMP_SLIGHT_HIGH:

      showMessageMedium(
        "Raum etwas warm",
        "KUEHLEN?",
        "Temperatur beobachten"
      );

      break;

    case REC_TEMP_SLIGHT_LOW:

      showMessageMedium(
        "Raum etwas kuehl",
        "HEIZEN?",
        "Temperatur beobachten"
      );

      break;

    case REC_AIR_OK:

      showMessageMedium(
        "Luft noch okay",
        "LUEFTEN",
        "waere sinnvoll"
      );

      break;

    case REC_HUMID_OK_HIGH:

      showMessageMedium(
        "Feuchte erhoeht",
        "LUEFTEN",
        "empfohlen"
      );

      break;

    case REC_NONE:

    default:

      showMessageLarge(
        "ALLES",
        "SUPER!"
      );

      break;
  }
}

void updateRecommendationDisplay() {

  unsigned long currentTime =
    millis();

  if (
    currentTime -
    lastRecommendationChange
    >= RECOMMENDATION_INTERVAL
  ) {

    currentRecommendation++;

    if (
      currentRecommendation
      >= recommendationCount
    ) {

      currentRecommendation = 0;
    }

    lastRecommendationChange =
      currentTime;
  }

  displayRecommendation(
    recommendations[
      currentRecommendation
    ]
  );
}

void publishPixelbotData(
  float temperature,
  float humidity,
  int ldrValue,
  int mqValue,
  PixelbotState overallState
) {

  if (!client.connected()) {
    return;
  }

  unsigned long currentTime =
    millis();

  if (
    currentTime - lastMqttPublish
    < MQTT_PUBLISH_INTERVAL
  ) {
    return;
  }

  lastMqttPublish =
    currentTime;

  String temperatureText =
    String(temperature, 1);

  client.publish(
    TOPIC_TEMPERATURE,
    temperatureText
  );


  String humidityText =
    String(humidity, 1);

  client.publish(
    TOPIC_HUMIDITY,
    humidityText
  );

  String lightText =
    String(ldrValue);

  client.publish(
    TOPIC_LIGHT,
    lightText
  );

  String airText =
    String(mqValue);

  client.publish(
    TOPIC_AIRQUALITY,
    airText
  );

  client.publish(
    TOPIC_STATE,
    stateToText(overallState)
  );


  client.publish(
    TOPIC_RECOMMENDATION,
    recommendationToText(
      recommendations[
        currentRecommendation
      ]
    )
  );


  if (sleepModeActive) {

    client.publish(
      TOPIC_SLEEP,
      "ON"
    );
  }

  else {

    client.publish(
      TOPIC_SLEEP,
      "OFF"
    );
  }

  Serial.println(
    "MQTT Daten gesendet."
  );
}


void setup() {

  Serial.begin(9600);

  delay(1000);

  Serial.println();
  Serial.println(
    "Pixelbot startet..."
  );


  dht.begin();

  pinMode(
    RGB_RED,
    OUTPUT
  );

  pinMode(
    RGB_GREEN,
    OUTPUT
  );

  pinMode(
    RGB_BLUE,
    OUTPUT
  );

  digitalWrite(
    RGB_RED,
    LOW
  );

  digitalWrite(
    RGB_GREEN,
    LOW
  );

  digitalWrite(
    RGB_BLUE,
    LOW
  );

  pinMode(
    EYE_LEFT,
    OUTPUT
  );

  pinMode(
    EYE_RIGHT,
    OUTPUT
  );

  digitalWrite(
    EYE_LEFT,
    HIGH
  );

  digitalWrite(
    EYE_RIGHT,
    HIGH
  );

  I2C_OLED1.begin(
    21,
    22
  );

  if (
    !display1.begin(
      SSD1306_SWITCHCAPVCC,
      0x3C
    )
  ) {

    Serial.println(
      "OLED 1 Fehler"
    );
  }

  I2C_OLED2.begin(
    18,
    19
  );

  if (
    !display2.begin(
      SSD1306_SWITCHCAPVCC,
      0x3C
    )
  ) {

    Serial.println(
      "OLED 2 Fehler"
    );
  }

  display1.clearDisplay();
  display2.clearDisplay();


  WiFi.mode(
    WIFI_STA
  );

  connectWiFi();

  // WLAN kurz Zeit geben
  unsigned long wifiStart =
    millis();

  while (
    WiFi.status()
      != WL_CONNECTED
    &&
    millis() - wifiStart
      < 10000
  ) {

    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (
    WiFi.status()
    == WL_CONNECTED
  ) {

    Serial.println(
      "WLAN verbunden!"
    );

    Serial.print(
      "IP-Adresse: "
    );

    Serial.println(
      WiFi.localIP()
    );
  }

  else {

    Serial.println(
      "WLAN nicht verbunden."
    );

    Serial.println(
      "Pixelbot arbeitet lokal weiter."
    );
  }

  client.begin(
    MQTT_BROKER,
    MQTT_PORT,
    net
  );

  // Sofortigen MQTT Versuch erlauben
  lastMqttReconnect =
    millis()
    - MQTT_RECONNECT_INTERVAL;

  connectMQTT();

  Serial.println(
    "Pixelbot bereit."
  );
}


void loop() {

  updateWiFiConnection();

  connectMQTT();

  if (client.connected()) {
    client.loop();
  }

  float temperature =
    dht.readTemperature();

  float humidity =
    dht.readHumidity();

  int ldrValue =
    analogRead(LDR_PIN);

  int mqValue =
    analogRead(MQ135_PIN);

  if (
    isnan(temperature) ||
    isnan(humidity)
  ) {

    Serial.println(
      "DHT11 Lesefehler"
    );

    if (!sleepModeActive) {

      showMessageSmall(
        "Sensorfehler",
        "DHT11 pruefen",
        ""
      );
    }

    delay(500);

    return;
  }

  updateSleepMode(
    ldrValue
  );

  PixelbotState tempState =
    evaluateTemperature(
      temperature
    );

  PixelbotState humidityState =
    evaluateHumidity(
      humidity
    );

  PixelbotState airState =
    evaluateAirQuality(
      mqValue
    );

  PixelbotState overallState =
    getOverallState(
      tempState,
      humidityState,
      airState
    );

  buildRecommendations(
    temperature,
    humidity,
    mqValue
  );

  if (!sleepModeActive) {

    setRGB(
      overallState
    );

    showMouth(
      overallState
    );

    updateRecommendationDisplay();
  }

  publishPixelbotData(
    temperature,
    humidity,
    ldrValue,
    mqValue,
    overallState
  );

  Serial.println(
    "----------------------------"
  );

  Serial.print(
    "Temperatur: "
  );

  Serial.print(
    temperature
  );

  Serial.println(
    " C"
  );

  Serial.print(
    "Luftfeuchtigkeit: "
  );

  Serial.print(
    humidity
  );

  Serial.println(
    " %"
  );

  Serial.print(
    "LDR Rohwert: "
  );

  Serial.println(
    ldrValue
  );

  Serial.print(
    "MQ-135 Rohwert: "
  );

  Serial.println(
    mqValue
  );

  Serial.print(
    "Gesamtstatus: "
  );

  Serial.println(
    stateToText(
      overallState
    )
  );

  Serial.print(
    "Empfehlung: "
  );

  Serial.println(
    recommendationToText(
      recommendations[
        currentRecommendation
      ]
    )
  );

  Serial.print(
    "Sleep Mode: "
  );

  if (sleepModeActive) {

    Serial.println(
      "ON"
    );
  }

  else {

    Serial.println(
      "OFF"
    );
  }

  Serial.print(
    "WLAN: "
  );

  if (
    WiFi.status()
    == WL_CONNECTED
  ) {

    Serial.println(
      "verbunden"
    );
  }

  else {

    Serial.println(
      "getrennt"
    );
  }

  Serial.print(
    "MQTT: "
  );

  if (
    client.connected()
  ) {

    Serial.println(
      "verbunden"
    );
  }

  else {

    Serial.println(
      "getrennt"
    );
  }

  delay(500);
}