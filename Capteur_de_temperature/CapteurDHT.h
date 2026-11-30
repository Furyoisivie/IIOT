#pragma once

#include "Config.h"

// -----------------------------------------------------------------------------
// Capteur de temperature et d'humidite DHT11 sur D4 (lecture non bloquante)
// -----------------------------------------------------------------------------
DHT dht(DHT11, DHT_TYPE);

float temperatureC = NAN;
float humiditePct = NAN;
float indiceChaleurC = NAN;
bool dhtMesureValide = false;
unsigned long previousMillisDht = 0;

void initDHT() {
  dht.begin();
  previousMillisDht = 0;
}

void mettreAJourDHT() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillisDht >= INTERVALLE_DHT_MS) {
    previousMillisDht = currentMillis;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      dhtMesureValide = false;
      Serial.println(F("[DHT11 D4] Echec de lecture du capteur !"));
      return;
    }

    humiditePct = h;
    temperatureC = t;
    indiceChaleurC = dht.computeHeatIndex(t, h, false);
    dhtMesureValide = true;

    /*Serial.print(F("[DHT11 D4] Temperature: "));
    Serial.print(temperatureC, 1);
    Serial.print(F(" C | Humidite: "));
    Serial.print(humiditePct, 1);
    Serial.print(F(" % | Indice chaleur: "));
    Serial.print(indiceChaleurC, 1);
    Serial.println(F(" C"));*/
  }
}

bool dhtEstValide() {
  return dhtMesureValide;
}

float lireTemperatureC() {
  return temperatureC;
}

float lireHumiditePct() {
  return humiditePct;
}

float lireIndiceChaleurC() {
  return indiceChaleurC;
}
