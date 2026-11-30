#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>
#include <PubSubClient.h>

// Sauvegarde du type de capteur DHT11 (issu de DHT.h) avant le renommage de la broche D4 en "DHT11"
const uint8_t DHT_TYPE = DHT11;

#include "ESP-D1_GPIO.h"

// -----------------------------------------------------------------------------
// Modes de fonctionnement (Etapes 1, 2 et 3 du projet)
// -----------------------------------------------------------------------------
enum ModeFonctionnement {
  MODE_SERIE = 1, // Etape 1 : Liaison serie seule + LED rapide
  MODE_AP    = 2, // Etape 2 : Point d'acces WiFi + Serveur Web + LED moyen
  MODE_HUB   = 3  // Etape 3 : Hub WiFi (STA) + Serveur Web + LED lent
};

// Mode souhaite au demarrage (MODE_SERIE, MODE_AP ou MODE_HUB)
const ModeFonctionnement MODE_DEMARRAGE = MODE_HUB;

// Si true : en cas d'echec du Hub WiFi (Etape 3), bascule automatiquement en AP (Etape 2),
// puis en Serie (Etape 1) si l'AP echoue.
const bool FALLBACK_AUTO = true;

// -----------------------------------------------------------------------------
// Configuration reseau
// -----------------------------------------------------------------------------
// Etape 3-4 : Hub WiFi vers le serveur MQTT
const char* HUB_SSID = "IIoT_B";
const char* HUB_PASS = "IIoT_BS3"; // Renseigner ici le mot de passe du WiFi IIoT_B
const unsigned long TIMEOUT_CONNEXION_HUB_MS = 10000;
const unsigned long DELAI_PERTE_HUB_MS       = 10000;

// IP fixe attribuee a cette Wemos sur le Hub IIoT_B (noeud usr1)
const bool HUB_UTILISER_IP_FIXE = true;
const IPAddress HUB_IP_FIXE(192, 168, 1, 21);
const IPAddress HUB_GATEWAY(192, 168, 1, 1);
const IPAddress HUB_SUBNET(255, 255, 255, 0);

// Etape 2 : Point d'Acces (Mode AP)
const char* AP_SSID = "IIoT_Capteur_AP";
const char* AP_PASS = "12345678"; // Minimum 8 caracteres pour WPA2

// -----------------------------------------------------------------------------
// Configuration MQTT (Etape 4)
// -----------------------------------------------------------------------------
const char* MQTT_BROKER_IP        = "192.168.1.2";
const uint16_t MQTT_PORT          = 1883;
const char* MQTT_USER             = "usr1";
const char* MQTT_PASS             = "usr1";
const char* MQTT_CLIENT_PREFIX    = "Wemos_IIoT_";
const char* MQTT_TOPIC_DEFAUT     = "iiot/usr1/test";
const unsigned long INTERVALLE_RECONNEXION_MQTT_MS = 5000;
const uint8_t MQTT_MAX_TENTATIVES = 3; // Bascule en mode AP apres 3 echecs MQTT

// -----------------------------------------------------------------------------
// Configuration materielle (Wemos D1 mini / ESP-D1)
// -----------------------------------------------------------------------------
const int PIN_DHT             = DHT11;  // GPIO2 (ex D4)
const int PIN_LED_STILL_ALIVE = D5;     // GPIO14
const int PIN_BOUTON          = Bouton; // GPIO13 (ex D7)

const unsigned long INTERVALLE_DHT_MS = 3000; // Minimum 2000 ms pour le DHT11

// true  : bouton cable entre D7 et GND (utilise la resistance INPUT_PULLUP interne)
// false : bouton cable entre D7 et 3.3V avec resistance de pull-down externe
const bool BOUTON_ACTIF_BAS = true;

const unsigned long DELAI_ANTIREBOND_MS = 50;

// Periodes de clignotement de la LED "Still Alive" (50% duty cycle -> demi-periode = periode / 2)
const unsigned long LED_PERIODE_RAPIDE_MS = 250;  // Etape 1 : Serie
const unsigned long LED_PERIODE_MOYEN_MS  = 1000; // Etape 2 : Point d'acces (AP)
const unsigned long LED_PERIODE_LENT_MS   = 2000; // Etape 3 : Hub WiFi (STA)

// -----------------------------------------------------------------------------
// Configuration serie RS232
// -----------------------------------------------------------------------------
const unsigned long SERIE_BAUDRATE           = 115200;
const unsigned long DELAI_FIN_TRAME_SERIE_MS = 50;
