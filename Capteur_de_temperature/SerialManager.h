#pragma once

#include "Config.h"
#include "LedStillAlive.h"
#include "Bouton.h"
#include "NetworkManager.h"

// -----------------------------------------------------------------------------
// Communication serie RS232 (115200 bauds)
// -----------------------------------------------------------------------------
String tamponSerie = "";
unsigned long dernierOctetSerieMs = 0;

void initSerie() {
  Serial.begin(SERIE_BAUDRATE);
  delay(100);
  Serial.println();
  Serial.println(F("=== Demarrage ESP-D1 - Projet Usine 4.0 (Etapes 1, 2 et 3) ==="));
}

void afficherAideSerie() {
  Serial.println(F("Commandes RS232 disponibles (115200 bauds) :"));
  Serial.println(F("  ping           -> repond pong"));
  Serial.println(F("  ETAT / ?       -> affiche l'etat complet du dispositif"));
  Serial.println(F("  BOUTON         -> affiche l'etat du bouton sur D7"));
  Serial.println(F("  MODE 1 / SERIE -> Etape 1 (Serie, LED rapide)"));
  Serial.println(F("  MODE 2 / AP    -> Etape 2 (Point d'acces + Web, LED moyen)"));
  Serial.println(F("  MODE 3 / HUB   -> Etape 3 (Hub WiFi + Web, LED lent)"));
  Serial.println(F("  AIDE / HELP    -> affiche cette aide"));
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
    Serial.print(F(" dBm"));
  }
  Serial.print(F(" | LED D5: "));
  Serial.print(vitesseLedLibelle());
  Serial.print(F(" ("));
  Serial.print(intervalMillisLed);
  Serial.print(F(" ms) | Bouton D7: "));
  Serial.println(boutonEstAppuye() ? F("APPUYE") : F("RELACHE"));
}

void executerCommandeSerie() {
  tamponSerie.trim();
  if (tamponSerie.length() == 0) {
    tamponSerie = "";
    return;
  }

  String cmd = tamponSerie;
  cmd.toUpperCase();

  if (cmd == "PING") {
    Serial.println(F("pong"));
  } else if (cmd == "ETAT" || cmd == "STATE" || cmd == "?") {
    afficherEtatSerie();
  } else if (cmd == "BOUTON" || cmd == "BTN") {
    Serial.print(F("Bouton D7 : "));
    Serial.print(boutonEstAppuye() ? F("APPUYE") : F("RELACHE"));
    Serial.print(F(" (GPIO="));
    Serial.print(digitalRead(PIN_BOUTON) == HIGH ? F("HIGH") : F("LOW"));
    Serial.println(F(")"));
  } else if (cmd == "MODE 1" || cmd == "SERIE") {
    activerModeSerie();
  } else if (cmd == "MODE 2" || cmd == "AP") {
    activerModeAP();
  } else if (cmd == "MODE 3" || cmd == "HUB") {
    activerModeHub();
  } else if (cmd == "AIDE" || cmd == "HELP") {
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
    } else if (tamponSerie.length() < 64) {
      tamponSerie += c;
    }
  }

  // Fallback si le moniteur serie n'envoie pas de retour a la ligne
  if (tamponSerie.length() > 0 && (millis() - dernierOctetSerieMs) >= DELAI_FIN_TRAME_SERIE_MS) {
    executerCommandeSerie();
  }
}
