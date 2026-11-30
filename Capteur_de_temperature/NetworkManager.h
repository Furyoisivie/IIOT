#pragma once

#include "Config.h"
#include "LedStillAlive.h"
#include "Bouton.h"
#include "CapteurDHT.h"
#include "MqttManager.h"
#include "WebPage.h"

// -----------------------------------------------------------------------------
// Gestion reseau (Etapes 1, 2, 3) et serveur Web embarque
// -----------------------------------------------------------------------------
ESP8266WebServer server(80);
bool serveurActif = false;

ModeFonctionnement modeActuel = MODE_SERIE;
unsigned long debutPerteHubMs = 0;

// Utilitaires reseau
const char* nomMode(int mode) {
  switch (mode) {
    case MODE_SERIE: return "SERIE";
    case MODE_AP:    return "AP";
    case MODE_HUB:   return "HUB";
    default:         return "INCONNU";
  }
}

String ssidActif() {
  if (modeActuel == MODE_AP)  return String(AP_SSID);
  if (modeActuel == MODE_HUB) return String(HUB_SSID);
  return String("-");
}

String ipActive() {
  if (modeActuel == MODE_AP)  return WiFi.softAPIP().toString();
  if (modeActuel == MODE_HUB) return WiFi.localIP().toString();
  return String("-");
}

bool modeEstHubConnecte() {
  return (modeActuel == MODE_HUB && WiFi.status() == WL_CONNECTED);
}

String echapperJson(const String& texte) {
  String out;
  out.reserve(texte.length() + 8);
  for (unsigned int i = 0; i < texte.length(); i++) {
    char c = texte[i];
    if (c == '"')       out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else                out += c;
  }
  return out;
}

// -----------------------------------------------------------------------------
// Serveur Web
// -----------------------------------------------------------------------------
void handleRoot() {
  server.send_P(200, PSTR("text/html; charset=utf-8"), PAGE_HTML);
}

void handleEtatJson() {
  String detailLabel = "Connexion";
  String detailValeur = "-";

  if (modeActuel == MODE_AP) {
    detailLabel = "Clients connectes";
    detailValeur = String(WiFi.softAPgetStationNum());
  } else if (modeActuel == MODE_HUB) {
    detailLabel = "Signal WiFi";
    detailValeur = String(WiFi.RSSI()) + " dBm";
  }

  String json = "{";
  json += "\"etape\":" + String((int)modeActuel) + ",";
  json += "\"mode\":\"" + String(nomMode(modeActuel)) + "\",";
  json += "\"dht_pin\":\"D4\",";
  json += "\"dht_valide\":" + String(dhtEstValide() ? "true" : "false") + ",";
  if (dhtEstValide()) {
    json += "\"temperature_c\":" + String(lireTemperatureC(), 1) + ",";
    json += "\"humidite_pct\":" + String(lireHumiditePct(), 1) + ",";
    json += "\"indice_chaleur_c\":" + String(lireIndiceChaleurC(), 1) + ",";
  } else {
    json += "\"temperature_c\":null,";
    json += "\"humidite_pct\":null,";
    json += "\"indice_chaleur_c\":null,";
  }
  json += "\"pin\":\"D7\",";
  json += "\"appuye\":" + String(boutonEstAppuye() ? "true" : "false") + ",";
  json += "\"etat\":\"" + String(boutonEstAppuye() ? "APPUYE" : "RELACHE") + "\",";
  json += "\"niveau_brut\":\"" + String((digitalRead(Bouton) == HIGH) ? "HIGH" : "LOW") + "\",";
  json += "\"led_pin\":\"D5\",";
  json += "\"led_etat\":\"" + String((stateLedD5 == HIGH) ? "HIGH" : "LOW") + "\",";
  json += "\"led_vitesse\":\"" + String(vitesseLedLibelle()) + "\",";
  json += "\"led_periode_ms\":" + String(intervalMillisLed) + ",";
  json += "\"ssid\":\"" + ssidActif() + "\",";
  json += "\"ip\":\"" + ipActive() + "\",";
  json += "\"detail_reseau_label\":\"" + detailLabel + "\",";
  json += "\"detail_reseau_valeur\":\"" + detailValeur + "\",";
  json += "\"mqtt_connecte\":" + String(mqttEstConnecte() ? "true" : "false") + ",";
  json += "\"mqtt_broker\":\"" + String(MQTT_BROKER_IP) + ":" + String(MQTT_PORT) + "\",";
  json += "\"mqtt_topic\":\"" + echapperJson(mqttTopicActuel()) + "\",";
  json += "\"mqtt_dernier_msg\":\"" + echapperJson(mqttDernierMessage()) + "\",";
  json += "\"uptime_ms\":" + String(millis());
  json += "}";

  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain; charset=utf-8", "404 - Route introuvable");
}

void initServeurWeb() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/etat", HTTP_GET, handleEtatJson);
  server.onNotFound(handleNotFound);
}

void demarrerServeurWeb() {
  if (!serveurActif) {
    server.begin();
    serveurActif = true;
  }
}

void arreterServeurWeb() {
  if (serveurActif) {
    server.stop();
    serveurActif = false;
  }
}

void traiterServeurWeb() {
  if (serveurActif) {
    server.handleClient();
  }
}

// -----------------------------------------------------------------------------
// Activation des modes (Etapes 1, 2 et 3)
// -----------------------------------------------------------------------------
void activerModeSerie() {
  arreterMqtt();
  arreterServeurWeb();
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  modeActuel = MODE_SERIE;
  definirPeriodeLed(LED_PERIODE_RAPIDE_MS);
  debutPerteHubMs = 0;

  Serial.println(F("\n--- [ETAPE 1] Mode SERIE actif ---"));
  Serial.println(F("WiFi desactive | LED Still Alive (D5) : clignotement RAPIDE (250 ms)"));
}

bool activerModeAP() {
  arreterMqtt();
  arreterServeurWeb();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);

  bool apDemarre = WiFi.softAP(AP_SSID, AP_PASS);
  if (!apDemarre) {
    Serial.println(F("ERREUR : echec du demarrage du point d'acces WiFi."));
    if (FALLBACK_AUTO) {
      activerModeSerie();
    }
    return false;
  }

  demarrerServeurWeb();
  modeActuel = MODE_AP;
  definirPeriodeLed(LED_PERIODE_MOYEN_MS);
  debutPerteHubMs = 0;

  Serial.println(F("\n--- [ETAPE 2] Mode POINT D'ACCES (AP) actif ---"));
  Serial.print(F("SSID         : "));
  Serial.println(AP_SSID);
  Serial.print(F("Mot de passe : "));
  Serial.println(AP_PASS);
  Serial.print(F("Serveur Web  : http://"));
  Serial.println(WiFi.softAPIP());
  Serial.println(F("LED Still Alive (D5) : clignotement MOYEN (1000 ms)"));
  return true;
}

bool activerModeHub() {
  arreterServeurWeb();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);

  if (HUB_UTILISER_IP_FIXE) {
    WiFi.config(HUB_IP_FIXE, HUB_GATEWAY, HUB_SUBNET);
  }

  Serial.println(F("\n--- [ETAPE 3] Connexion au Hub WiFi ---"));
  Serial.print(F("Connexion a \""));
  Serial.print(HUB_SSID);
  Serial.print(F("\""));

  if (strlen(HUB_PASS) > 0) {
    WiFi.begin(HUB_SSID, HUB_PASS);
  } else {
    WiFi.begin(HUB_SSID);
  }

  unsigned long debut = millis();
  unsigned long dernierPoint = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - debut) < TIMEOUT_CONNEXION_HUB_MS) {
    BlinkLed(PIN_LED_STILL_ALIVE, &stateLedD5, &previousMillisD5, LED_PERIODE_RAPIDE_MS / 2);
    mettreAJourBouton();
    if (millis() - dernierPoint >= 500) {
      dernierPoint = millis();
      Serial.print('.');
    }
    delay(10);
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    demarrerServeurWeb();
    modeActuel = MODE_HUB;
    definirPeriodeLed(LED_PERIODE_LENT_MS);
    debutPerteHubMs = 0;

    Serial.println(F("--- [ETAPE 3] Mode HUB WiFi actif ---"));
    Serial.print(F("SSID         : "));
    Serial.println(HUB_SSID);
    Serial.print(F("Serveur Web  : http://"));
    Serial.println(WiFi.localIP());
    Serial.print(F("Signal RSSI  : "));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
    Serial.println(F("LED Still Alive (D5) : clignotement LENT (2000 ms)"));

    // Etape 4 : connexion immediate au broker MQTT (3 tentatives max avant bascule AP)
    reinitialiserTentativesMqtt();
    derniereTentativeMqttMs = millis();
    connecterMqtt();
    return true;
  }

  Serial.print(F("ECHEC : impossible de joindre le Hub WiFi \""));
  Serial.print(HUB_SSID);
  Serial.println(F("\"."));

  if (FALLBACK_AUTO) {
    Serial.println(F("Bascule automatique vers l'Etape 2 (Point d'acces)..."));
    activerModeAP();
  } else {
    activerModeSerie();
  }
  return false;
}

void demarrerModeInitial() {
  switch (MODE_DEMARRAGE) {
    case MODE_SERIE:
      activerModeSerie();
      break;
    case MODE_AP:
      activerModeAP();
      break;
    case MODE_HUB:
    default:
      activerModeHub();
      break;
  }
}

void surveillerConnexionHub() {
  if (modeActuel != MODE_HUB || !FALLBACK_AUTO) {
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (debutPerteHubMs == 0) {
      debutPerteHubMs = millis();
      Serial.println(F("[HUB] Connexion WiFi perdue, attente de reconnexion..."));
    } else if (millis() - debutPerteHubMs >= DELAI_PERTE_HUB_MS) {
      Serial.println(F("[HUB] Delai depasse -> bascule en Mode AP (Etape 2)."));
      activerModeAP();
    }
    return;
  }

  if (debutPerteHubMs != 0) {
    debutPerteHubMs = 0;
    Serial.print(F("[HUB] Reconnecte ! IP : "));
    Serial.println(WiFi.localIP());
  }

  if (mqttEchecMaxAtteint()) {
    Serial.print(F("[MQTT] "));
    Serial.print(MQTT_MAX_TENTATIVES);
    Serial.println(F(" tentatives echouees -> bascule automatique en Mode AP (Etape 2)."));
    activerModeAP();
  }
}
