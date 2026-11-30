#pragma once

#include "Config.h"

// -----------------------------------------------------------------------------
// Lecture du bouton sur D7 avec anti-rebond non bloquant
// -----------------------------------------------------------------------------
bool etatBoutonStable = false;     // true = appuye, false = relache
bool derniereLectureBrute = false;
unsigned long dernierChangementBoutonMs = 0;

bool lireBoutonBrut() {
  int niveau = digitalRead(PIN_BOUTON);
  return BOUTON_ACTIF_BAS ? (niveau == LOW) : (niveau == HIGH);
}

void initBouton() {
  pinMode(PIN_BOUTON, BOUTON_ACTIF_BAS ? INPUT_PULLUP : INPUT);
  etatBoutonStable = lireBoutonBrut();
  derniereLectureBrute = etatBoutonStable;
}

void mettreAJourBouton() {
  bool lectureActuelle = lireBoutonBrut();
  unsigned long maintenant = millis();

  if (lectureActuelle != derniereLectureBrute) {
    dernierChangementBoutonMs = maintenant;
    derniereLectureBrute = lectureActuelle;
  }

  if ((maintenant - dernierChangementBoutonMs) >= DELAI_ANTIREBOND_MS) {
    if (lectureActuelle != etatBoutonStable) {
      etatBoutonStable = lectureActuelle;
      Serial.print(F("[BOUTON D7] "));
      Serial.println(etatBoutonStable ? F("APPUYE") : F("RELACHE"));
    }
  }
}

bool boutonEstAppuye() {
  return etatBoutonStable;
}
