#include "Config.h"
#include "LedStillAlive.h"
#include "Bouton.h"
#include "NetworkManager.h"
#include "SerialManager.h"

void setup() {
  initLedStillAlive();
  initBouton();
  initSerie();
  initServeurWeb();

  demarrerModeInitial();

  Serial.println();
  afficherAideSerie();
}

void loop() {
  mettreAJourLedStillAlive();
  traiterServeurWeb();
  mettreAJourBouton();
  traiterSerie();
  surveillerConnexionHub();
}
