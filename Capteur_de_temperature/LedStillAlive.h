#pragma once

#include "Config.h"

// -----------------------------------------------------------------------------
// LED Still Alive sur D5 (clignotement non bloquant, 50% duty cycle)
// -----------------------------------------------------------------------------
int stateLedD5 = HIGH;
unsigned long previousMillisD5 = 0;
unsigned long intervalMillisLed = LED_PERIODE_RAPIDE_MS;

void initLedStillAlive() {
  pinMode(PIN_LED_STILL_ALIVE, OUTPUT);
  digitalWrite(PIN_LED_STILL_ALIVE, stateLedD5);
}

void definirPeriodeLed(unsigned long periodeMs) {
  intervalMillisLed = periodeMs;
}

const char* vitesseLedLibelle() {
  if (intervalMillisLed <= LED_PERIODE_RAPIDE_MS) return "rapide";
  if (intervalMillisLed <= LED_PERIODE_MOYEN_MS)  return "moyen";
  return "lent";
}

// intervalMillis correspond a la demi-periode (50% duty cycle)
void BlinkLed(int gpio, int *stateGpio, unsigned long *previousMillis, unsigned long intervalMillis) {
  unsigned long currentMillis = millis();

  if (currentMillis - *previousMillis >= intervalMillis) {
    *previousMillis = currentMillis;
    *stateGpio = (*stateGpio == HIGH) ? LOW : HIGH;
    digitalWrite(gpio, *stateGpio);
  }
}

void mettreAJourLedStillAlive() {
  BlinkLed(PIN_LED_STILL_ALIVE, &stateLedD5, &previousMillisD5, intervalMillisLed / 2);
}
