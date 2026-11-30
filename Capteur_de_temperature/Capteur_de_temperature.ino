#include "Config.h"
#include "LedStillAlive.h"
#include "Bouton.h"
#include "CapteurDHT.h"
#include "MqttManager.h"
#include "NetworkManager.h"
#include "SerialManager.h"

void setup() {
  initLedStillAlive();
  initBouton();
  initDHT();
  initSerie();
  initMqtt();
  initServeurWeb();

  demarrerModeInitial();

  Serial.println();
  afficherAideSerie();
}

void loop() {
  mettreAJourLedStillAlive();
  traiterServeurWeb();
  mettreAJourBouton();
  mettreAJourDHT();
  traiterSerie();
  surveillerConnexionHub();
  mettreAJourMqtt(modeEstHubConnecte());
}
