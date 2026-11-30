#pragma once

#include "Config.h"
#include "LedStillAlive.h"
#include "Bouton.h"
#include "CapteurDHT.h"
#include "MqttManager.h"
#include "NetworkManager.h"

// -----------------------------------------------------------------------------
// Communication serie RS232 (115200 bauds)
// Protocole de test MQTT Publisher / Subscriber + diagnostic dispositif
// -----------------------------------------------------------------------------
String tamponSerie = "";
unsigned long dernierOctetSerieMs = 0;

void initSerie() {
  Serial.begin(SERIE_BAUDRATE);
  delay(100);
  Serial.println();
  Serial.println(F("=== Demarrage ESP-D1 - Projet Usine 4.0 (Etapes 1 a 4) ==="));
}

void afficherAideSerie() {
  Serial.println(F("Commandes RS232 disponibles (115200 bauds) :"));
  Serial.println(F("  ping                 -> repond pong"));
  Serial.println(F("  ETAT / ?             -> etat complet (mode, WiFi, MQTT, LED, capteurs)"));
  Serial.println(F("  TEMP / DHT           -> temperature et humidite (DHT11 D4)"));
  Serial.println(F("  BOUTON               -> etat du bouton sur D7"));
  Serial.println(F("  MODE 1 / SERIE       -> Etape 1 (Serie, LED rapide)"));
  Serial.println(F("  MODE 2 / AP          -> Etape 2 (Point d'acces + Web, LED moyen)"));
  Serial.println(F("  MODE 3 / HUB         -> Etape 3-4 (Hub WiFi + MQTT + Web, LED lent)"));
  Serial.println(F("  MQTT                 -> etat de la connexion MQTT"));
  Serial.println(F("  PUB <msg>            -> publie <msg> sur le topic actif"));
  Serial.println(F("  PUB <topic> | <msg>  -> publie <msg> sur un topic precis"));
  Serial.println(F("  SUB <topic>          -> abonne le Subscriber au <topic>"));
  Serial.println(F("  UNSUB <topic>        -> desabonne du <topic>"));
  Serial.println(F("  TOPIC <topic>        -> change le topic actif et s'y abonne"));
  Serial.println(F("  AIDE / HELP          -> affiche cette aide"));
}

void afficherDhtSerie() {
  if (dhtEstValide()) {
    Serial.print(F("DHT11 D4 | Temperature: "));
    Serial.print(lireTemperatureC(), 1);
    Serial.print(F(" C | Humidite: "));
    Serial.print(lireHumiditePct(), 1);
    Serial.print(F(" % | Indice chaleur: "));
    Serial.print(lireIndiceChaleurC(), 1);
    Serial.println(F(" C"));
  } else {
    Serial.println(F("DHT11 D4 | Aucune mesure valide disponible."));
  }
}

void afficherMqttSerie() {
  Serial.print(F("MQTT | Statut: "));
  Serial.print(mqttEstConnecte() ? F("CONNECTE") : F("DECONNECTE"));
  Serial.print(F(" | Broker: "));
  Serial.print(MQTT_BROKER_IP);
  Serial.print(F(":"));
  Serial.print(MQTT_PORT);
  Serial.print(F(" | User: "));
  Serial.print(MQTT_USER);
  Serial.print(F(" | ClientId: "));
  Serial.print(mqttClientIdActuel());
  Serial.print(F(" | Topic actif: "));
  Serial.print(mqttTopicActuel());
  if (mqttDernierMessage().length() > 0) {
    Serial.print(F(" | Dernier SUB ["));
    Serial.print(mqttDernierTopic());
    Serial.print(F("]: "));
    Serial.print(mqttDernierMessage());
  }
  Serial.println();
}

void afficherEtatSerie() {
  Serial.print(F("Etape "));
  Serial.print((int)modeActuel);
  Serial.print(F(" ("));
  Serial.print(nomMode(modeActuel));
  Serial.print(F(") | SSID: "));
  Serial.print(ssidActif());
  Serial.print(F(" | IP: "));
  Serial.print(ipActive());
  if (modeActuel == MODE_AP) {
    Serial.print(F(" | Clients: "));
    Serial.print(WiFi.softAPgetStationNum());
  } else if (modeActuel == MODE_HUB) {
    Serial.print(F(" | RSSI: "));
    Serial.print(WiFi.RSSI());
    Serial.print(F(" dBm | MQTT: "));
    Serial.print(mqttEstConnecte() ? F("OK") : F("KO"));
  }
  Serial.print(F(" | LED D5: "));
  Serial.print(vitesseLedLibelle());
  Serial.print(F(" ("));
  Serial.print(intervalMillisLed);
  Serial.print(F(" ms) | Bouton D7: "));
  Serial.print(boutonEstAppuye() ? F("APPUYE") : F("RELACHE"));
  Serial.print(F(" | DHT11 D4: "));
  if (dhtEstValide()) {
    Serial.print(lireTemperatureC(), 1);
    Serial.print(F(" C / "));
    Serial.print(lireHumiditePct(), 1);
    Serial.println(F(" %"));
  } else {
    Serial.println(F("N/A"));
  }
}

void traiterCommandePub(const String& arg) {
  if (arg.length() == 0) {
    Serial.println(F("Usage : PUB <message>  ou  PUB <topic> | <message>"));
    return;
  }

  int sep = arg.indexOf('|');
  if (sep > 0) {
    String topic = arg.substring(0, sep);
    String message = arg.substring(sep + 1);
    topic.trim();
    message.trim();
    if (topic.length() == 0 || message.length() == 0) {
      Serial.println(F("Usage : PUB <topic> | <message>"));
      return;
    }
    publierMqtt(topic, message);
  } else {
    publierMqttDefaut(arg);
  }
}

void executerCommandeSerie() {
  tamponSerie.trim();
  if (tamponSerie.length() == 0) {
    tamponSerie = "";
    return;
  }

  // Conserve la casse originale pour les topics/messages MQTT
  int espace = tamponSerie.indexOf(' ');
  String verbe = (espace == -1) ? tamponSerie : tamponSerie.substring(0, espace);
  String arg   = (espace == -1) ? "" : tamponSerie.substring(espace + 1);
  arg.trim();

  String cmdUpper = tamponSerie;
  cmdUpper.toUpperCase();
  verbe.toUpperCase();

  if (cmdUpper == "PING") {
    Serial.println(F("pong"));
  } else if (cmdUpper == "ETAT" || cmdUpper == "STATE" || cmdUpper == "?") {
    afficherEtatSerie();
  } else if (cmdUpper == "TEMP" || cmdUpper == "DHT") {
    afficherDhtSerie();
  } else if (cmdUpper == "BOUTON" || cmdUpper == "BTN") {
    Serial.print(F("Bouton D7 : "));
    Serial.print(boutonEstAppuye() ? F("APPUYE") : F("RELACHE"));
    Serial.print(F(" (GPIO="));
    Serial.print(digitalRead(PIN_BOUTON) == HIGH ? F("HIGH") : F("LOW"));
    Serial.println(F(")"));
  } else if (cmdUpper == "MODE 1" || cmdUpper == "SERIE") {
    activerModeSerie();
  } else if (cmdUpper == "MODE 2" || cmdUpper == "AP") {
    activerModeAP();
  } else if (cmdUpper == "MODE 3" || cmdUpper == "HUB") {
    activerModeHub();
  } else if (cmdUpper == "MQTT") {
    afficherMqttSerie();
  } else if (verbe == "PUB") {
    traiterCommandePub(arg);
  } else if (verbe == "SUB" || verbe == "TOPIC") {
    if (arg.length() == 0) {
      Serial.println(F("Usage : SUB <topic>  ou  TOPIC <topic>"));
    } else {
      abonnerTopicMqtt(arg);
    }
  } else if (verbe == "UNSUB") {
    if (arg.length() == 0) {
      Serial.println(F("Usage : UNSUB <topic>"));
    } else {
      desabonnerTopicMqtt(arg);
    }
  } else if (cmdUpper == "AIDE" || cmdUpper == "HELP") {
    afficherAideSerie();
  } else {
    Serial.println(F("Commande inconnue. Tapez AIDE pour la liste des commandes."));
  }

  tamponSerie = "";
}

void traiterSerie() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    dernierOctetSerieMs = millis();

    if (c == '\n' || c == '\r') {
      executerCommandeSerie();
    } else if (tamponSerie.length() < 128) {
      tamponSerie += c;
    }
  }

  // Fallback si le moniteur serie n'envoie pas de retour a la ligne
  if (tamponSerie.length() > 0 && (millis() - dernierOctetSerieMs) >= DELAI_FIN_TRAME_SERIE_MS) {
    executerCommandeSerie();
  }
}
