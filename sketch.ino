#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define LED_VERTE 2
#define LED_ROUGE 5
#define BOUTON 15

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
const char* MQTT_TOPIC = "iotmonitor/boudebza-oumayma/temperature";
const char* DEVICE_ID = "esp32-labo-01";

const float SEUIL_BAS = 20.0;
const float SEUIL_HAUT = 30.0;
const float TEMP_TEST = 35.0;

WiFiClient espClient;
PubSubClient mqtt(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

bool modeTest = false;
bool dernierEtatBouton = HIGH;
unsigned long dernierAppui = 0;
unsigned long dernierCycle = 0;

void connecterWiFi() {
  Serial.print("Connexion Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Wi-Fi connecte");
}

void connecterMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connexion MQTT");
    String clientId = "esp32-" + String(random(0, 9999));
    if (mqtt.connect(clientId.c_str())) {
      Serial.println();
      Serial.println("MQTT connecte");
    } else {
      Serial.print(" echec, code : ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void gererBouton() {
  bool etat = digitalRead(BOUTON);
  if (etat == LOW && dernierEtatBouton == HIGH && millis() - dernierAppui > 200) {
    modeTest = !modeTest;
    dernierAppui = millis();
    Serial.print("Mode : ");
    Serial.println(modeTest ? "TEST ALERTE" : "SIMULATION NORMALE");
  }
  dernierEtatBouton = etat;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);
  dht.begin();
  connecterWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!mqtt.connected()) {
    connecterMQTT();
  }
  mqtt.loop();
  gererBouton();

  if (millis() - dernierCycle >= 2000) {
    dernierCycle = millis();

    float temperature = dht.readTemperature();
    float humidite = dht.readHumidity();

    if (isnan(temperature) || isnan(humidite)) {
      Serial.println("Erreur de lecture du capteur DHT22");
      return;
    }

    if (modeTest) temperature = TEMP_TEST;

    bool alerte = temperature > SEUIL_HAUT;
    bool normal = (temperature >= SEUIL_BAS && temperature <= SEUIL_HAUT);

    digitalWrite(LED_VERTE, normal ? HIGH : LOW);
    digitalWrite(LED_ROUGE, alerte ? HIGH : LOW);

    Serial.print("Temperature : ");
    Serial.print(temperature);
    Serial.println(" C");
    Serial.print("Humidite : ");
    Serial.print(humidite);
    Serial.println(" %");
    if (alerte) {
      Serial.println("ALERTE : temperature superieure a 30 C !");
    }

    String message = "{\"deviceId\":\"" + String(DEVICE_ID) + "\"," +
                     "\"temperature\":" + String(temperature) + "," +
                     "\"humidity\":" + String(humidite) + "," +
                     "\"unit\":\"C\"," +
                     "\"alert\":" + (alerte ? "true" : "false") + "}";

    mqtt.publish(MQTT_TOPIC, message.c_str());
    Serial.print("Publie sur ");
    Serial.print(MQTT_TOPIC);
    Serial.print(" : ");
    Serial.println(message);
  }
}
