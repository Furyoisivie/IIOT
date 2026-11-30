#pragma once

#include "Config.h"

// -----------------------------------------------------------------------------
// Gestion du client MQTT (Etape 4 : Publisher / Subscriber via liaison serie)
// Broker : 192.168.1.21:1883 | Auth : usr1 / usr1
// -----------------------------------------------------------------------------
WiFiClient wifiClientMqtt;
PubSubClient mqttClient(wifiClientMqtt);

String mqttClientId = "";
String topicMqttActuel = MQTT_TOPIC_DEFAUT;
String dernierTopicMqttRecu = "";
String dernierMessageMqttRecu = "";
unsigned long derniereTentativeMqttMs = 0;

// -----------------------------------------------------------------------------
// Callback Subscriber : affiche sur la liaison serie tout message recu en MQTT
// -----------------------------------------------------------------------------
void callbackMqtt(char* topic, byte* payload, unsigned int length) {
  String message;
  message.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  dernierTopicMqttRecu = String(topic);
  dernierMessageMqttRecu = message;

  Serial.print(F("[MQTT SUB] Topic: "));
  Serial.print(dernierTopicMqttRecu);
  Serial.print(F(" | Message: "));
  Serial.println(dernierMessageMqttRecu);
}

void initMqtt() {
  mqttClientId = String(MQTT_CLIENT_PREFIX) + String(ESP.getChipId(), HEX);
  mqttClient.setServer(MQTT_BROKER_IP, MQTT_PORT);
  mqttClient.setCallback(callbackMqtt);
}

bool mqttEstConnecte() {
  return mqttClient.connected();
}

const String& mqttClientIdActuel() {
  return mqttClientId;
}

const String& mqttTopicActuel() {
  return topicMqttActuel;
}

const String& mqttDernierTopic() {
  return dernierTopicMqttRecu;
}

const String& mqttDernierMessage() {
  return dernierMessageMqttRecu;
}

void arreterMqtt() {
  if (mqttClient.connected()) {
    mqttClient.disconnect();
    Serial.println(F("[MQTT] Deconnecte du broker."));
  }
}

bool connecterMqtt() {
  if (mqttClient.connected()) {
    return true;
  }

  Serial.print(F("[MQTT] Connexion a "));
  Serial.print(MQTT_BROKER_IP);
  Serial.print(F(":"));
  Serial.print(MQTT_PORT);
  Serial.print(F(" (id="));
  Serial.print(mqttClientId);
  Serial.print(F(", user="));
  Serial.print(MQTT_USER);
  Serial.print(F(")... "));

  bool ok = mqttClient.connect(mqttClientId.c_str(), MQTT_USER, MQTT_PASS);
  if (ok) {
    Serial.println(F("OK"));
    if (mqttClient.subscribe(topicMqttActuel.c_str())) {
      Serial.print(F("[MQTT SUB] Abonne au topic : "));
      Serial.println(topicMqttActuel);
    }
    return true;
  }

  Serial.print(F("ECHEC (code="));
  Serial.print(mqttClient.state());
  Serial.println(F(")"));
  return false;
}

// A appeler dans loop() : gere les messages entrants et la reconnexion non bloquante
void mettreAJourMqtt(bool reseauHubDisponible) {
  if (!reseauHubDisponible) {
    if (mqttClient.connected()) {
      mqttClient.disconnect();
    }
    return;
  }

  if (mqttClient.connected()) {
    mqttClient.loop();
    return;
  }

  unsigned long maintenant = millis();
  if (derniereTentativeMqttMs == 0 || (maintenant - derniereTentativeMqttMs) >= INTERVALLE_RECONNEXION_MQTT_MS) {
    derniereTentativeMqttMs = maintenant;
    connecterMqtt();
  }
}

// Publisher : publie un message sur un topic donne
bool publierMqtt(const String& topic, const String& message) {
  if (!mqttClient.connected()) {
    Serial.println(F("[MQTT PUB] Impossible de publier : client non connecte au broker."));
    return false;
  }

  bool ok = mqttClient.publish(topic.c_str(), message.c_str());
  if (ok) {
    Serial.print(F("[MQTT PUB] Topic: "));
    Serial.print(topic);
    Serial.print(F(" | Message: "));
    Serial.println(message);
  } else {
    Serial.println(F("[MQTT PUB] Echec de publication."));
  }
  return ok;
}

// Publisher sur le topic actif par defaut
bool publierMqttDefaut(const String& message) {
  return publierMqtt(topicMqttActuel, message);
}

// Subscriber : abonne le client a un topic
bool abonnerTopicMqtt(const String& topic) {
  if (topic.length() == 0) {
    return false;
  }

  topicMqttActuel = topic;

  if (!mqttClient.connected()) {
    Serial.print(F("[MQTT SUB] Topic enregistre (abonnement a la connexion) : "));
    Serial.println(topicMqttActuel);
    return true;
  }

  bool ok = mqttClient.subscribe(topicMqttActuel.c_str());
  if (ok) {
    Serial.print(F("[MQTT SUB] Abonne au topic : "));
    Serial.println(topicMqttActuel);
  } else {
    Serial.print(F("[MQTT SUB] Echec d'abonnement au topic : "));
    Serial.println(topicMqttActuel);
  }
  return ok;
}

// Desabonnement d'un topic
bool desabonnerTopicMqtt(const String& topic) {
  if (!mqttClient.connected() || topic.length() == 0) {
    return false;
  }

  bool ok = mqttClient.unsubscribe(topic.c_str());
  if (ok) {
    Serial.print(F("[MQTT SUB] Desabonne du topic : "));
    Serial.println(topic);
  }
  return ok;
}
