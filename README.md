# IIOT - Projet Usine 4.0

![ESTIA](https://img.shields.io/badge/ESTIA-Expertise%20IIoT%20(S9)-1E3A8A?style=flat-square)
![Usine 4.0](https://img.shields.io/badge/Projet-Usine%204.0-2E7D32?style=flat-square)
![ESP8266](https://img.shields.io/badge/Board-Wemos%20D1%20(ESP8266)-E7352C?style=flat-square&logo=espressif&logoColor=white)
![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D?style=flat-square&logo=arduino&logoColor=white)
![MQTT](https://img.shields.io/badge/Protocole-MQTT-660066?style=flat-square&logo=mqtt&logoColor=white)
![Connectivité](https://img.shields.io/badge/Connectivit%C3%A9-WiFi%20STA%2FAP%20%7C%20S%C3%A9rie-0284C7?style=flat-square)

Projet d'expertise IIoT (ESTIA, S9) autour d'une architecture **Usine 4.0** : deux IIoTs (un **Capteur** et un **Actionneur**) communiquent entre eux par **MQTT** et exposent leur état via un **serveur Web embarqué**, avec plusieurs modes de connectivité et une gestion des modes de défaillance.

## Objectifs

- Concevoir des IIoTs avec différents modes de connectivité :
  - **Réseau** (mode STA + serveur Web)
  - **Point d'accès** (mode AP + serveur Web)
  - **Série** (liaison USB + commandes)
- Mettre en place une **communication par messagerie (MQTT)** entre les IIoTs.

## Dispositif

Le dispositif complet est constitué de :

- un **Hub WiFi** (SSID `IIoT_B`) représentant le réseau de l'entreprise vers le serveur MQTT (`192.168.1.2:1883`, Wemos `usr1` en IP fixe `192.168.1.21`)
- un **serveur MQTT** pour les échanges entre IIoTs
- deux IIoTs :
  - **IIoT C** : *Sensor* (capteur)
  - **IIoT A** : *Actuator* (actionneur)
- un dispositif WiFi (PC ou téléphone) pour la supervision

![Architecture animée du projet IIoT Usine 4.0](assets/architecture-iiot.svg)

En fonctionnement nominal, tous les équipements sont connectés au WiFi de l'entreprise.

## Plan d'action

Progression du plus simple (grade E/F) au plus complexe (grade A).

| Étape | Contenu | LED *Still Alive* (`D5`) | Statut |
|------:|---------|--------------------------|--------|
| 1 | Mise en œuvre du capteur / actionneur + communication série avec le PC (requête des états) | Clignotement **rapide** (`250 ms`) | Implémenté |
| 2 | Communication WiFi en **point d'accès** avec PC/téléphone + visualisation via serveur Web | Clignotement **moyen** (`1000 ms`) | Implémenté |
| 3 | Communication WiFi en **Hub** avec PC/téléphone + visualisation via serveur Web | Clignotement **lent** (`2000 ms`) | Implémenté |
| 4 | Communication WiFi en Hub avec le **serveur MQTT** + tests MQTT via liaison série + serveur Web | Clignotement **lent** (`2000 ms`) | Implémenté |
| 5 | Messages MQTT sur **information capteur** + serveur Web | Clignotement **lent** (`2000 ms`) | À venir |
| 6 | **Gestion des modes de défaillance** (voir ci-dessous) | - | Partiel (fallback Hub -> AP -> Série) |

### Étape 6 : Modes de défaillance

| Condition | Mode | Communication |
|-----------|------|---------------|
| Réseau WiFi OK | **A** | WiFi en réseau : **A-1** MQTT / **A-2** serveur Web |
| Réseau WiFi KO | **B** | WiFi en point d'accès → serveur Web |
| Point d'accès KO | **C** | Liaison série point à point |

## Structure du dépôt

Le sketch Arduino du capteur est découpé en modules `.h` pour faciliter la lecture et la maintenance :

```
IIOT/
├── assets/
│   └── architecture-iiot.svg        # Schéma animé de l'architecture et des modes
├── Capteur_de_temperature/
│   ├── Capteur_de_temperature.ino   # Point d'entrée (setup et loop)
│   ├── Config.h                     # Configuration globale (modes, WiFi, broches, délais)
│   ├── ESP-D1_GPIO.h                # Mapping des broches Wemos D1 / ESP-D1
│   ├── LedStillAlive.h              # Clignotement non bloquant de la LED Still Alive (D5)
│   ├── Bouton.h                     # Lecture et anti-rebond du bouton (D7)
│   ├── CapteurDHT.h                 # Lecture température / humidité via DHT11 (D4)
│   ├── MqttManager.h                # Client MQTT Publisher/Subscriber (PubSubClient)
│   ├── WebPage.h                    # Page HTML/CSS/JS embarquée en Flash (PROGMEM)
│   ├── NetworkManager.h             # Modes Série / AP / Hub (STA), fallback et serveur Web
│   └── SerialManager.h              # Communication RS232 (115200 bauds) et commandes série
├── SujetProjet.pdf                  # Sujet original (Patrouix, ESTIA 2023)
└── README.md
```

## Câblage et utilisation (Wemos D1 mini / ESP8266)

### Brochage

| Composant | Broche Wemos | GPIO | Remarque |
|-----------|--------------|------|----------|
| Capteur DHT11 | `D4` | `GPIO2` | Température, humidité et indice de chaleur (lecture toutes les `3 s`) |
| LED *Still Alive* | `D5` | `GPIO14` | Sortie clignotante (rapide / moyen / lent) |
| Bouton | `D7` | `GPIO13` | `INPUT_PULLUP` (câblé entre `D7` et `GND`) |

### Compilation et téléversement

1. Dans l'IDE Arduino, installer le paquet de cartes **esp8266** (`ESP8266WiFi.h` et `ESP8266WebServer.h` sont inclus dedans).
2. Dans le Gestionnaire de bibliothèques, installer :
   - **DHT sensor library** (par Adafruit) + **Adafruit Unified Sensor**
   - **PubSubClient** (par Nick O'Leary) pour le client MQTT
3. Sélectionner la carte **LOLIN(WEMOS) D1 R2 & mini**.
4. Ajuster si besoin `HUB_PASS`, `MODE_DEMARRAGE` ou `BOUTON_ACTIF_BAS` dans [Config.h](Capteur_de_temperature/Config.h).
5. Téléverser [Capteur_de_temperature.ino](Capteur_de_temperature/Capteur_de_temperature.ino).

### Commandes RS232 (`115200` bauds)

| Commande | Effet |
|----------|-------|
| `ping` | Répond `pong` |
| `ETAT` ou `?` | Affiche l'étape active, le réseau, l'IP, la LED `D5`, le bouton `D7` et le DHT11 `D4` |
| `TEMP` ou `DHT` | Affiche la température, l'humidité et l'indice de chaleur du DHT11 (`D4`) |
| `BOUTON` | Affiche l'état du bouton `D7` et le niveau GPIO brut |
| `MODE 1` ou `SERIE` | Active l'Étape 1 (mode Série, LED rapide) |
| `MODE 2` ou `AP` | Active l'Étape 2 (mode Point d'accès `IIoT_Capteur_AP` + serveur Web, LED moyen) |
| `MODE 3` ou `HUB` | Active l'Étape 3-4 (mode Hub WiFi `IIoT_B` + MQTT + serveur Web, LED lent) |
| `MQTT` | Affiche l'état MQTT (broker `192.168.1.2:1883`, clientId, topic actif, dernier message) |
| `PUB <msg>` | Publie `<msg>` sur le topic actif (`iiot/usr1/test` par défaut) |
| `PUB <topic> \| <msg>` | Publie `<msg>` sur un topic précis |
| `SUB <topic>` | Abonne le Subscriber à `<topic>` (affiche `[MQTT SUB]` sur la série à chaque réception) |
| `UNSUB <topic>` | Désabonne le Subscriber de `<topic>` |
| `TOPIC <topic>` | Change le topic actif par défaut et s'y abonne |
| `AIDE` ou `HELP` | Affiche la liste des commandes |

### Serveur Web embarqué (Étapes 2 et 3)

- `/` : page de supervision temps réel (température, humidité, indice de chaleur, bouton `D7`, mode actif, vitesse LED `D5`, SSID, IP, clients AP ou RSSI Hub).
- `/api/etat` : endpoint JSON consommé par la page Web (rafraîchissement toutes les `300 ms`).

## Contexte

Projet réalisé dans le cadre du module **Expertise IIoT** (ESTIA, 3A Semestre 9).
Sujet : *Projet Usine 4.0* (Patrouix, ESTIA 2023).
