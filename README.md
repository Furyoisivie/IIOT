# IIOT — Projet Usine 4.0

Projet d'expertise IIoT (ESTIA, S9) autour d'une architecture **Usine 4.0** : deux IIoTs — un **Capteur** et un **Actionneur** — communiquent entre eux par **MQTT** et exposent leur état via un **serveur Web embarqué**, avec plusieurs modes de connectivité et une gestion des modes de défaillance.

## Objectifs

- Concevoir des IIoTs avec différents modes de connectivité :
  - **Réseau** (mode STA + serveur Web)
  - **Point d'accès** (mode AP + serveur Web)
  - **Série** (liaison USB + commandes)
- Mettre en place une **communication par messagerie (MQTT)** entre les IIoTs.

## Dispositif

Le dispositif complet est constitué de :

- un **Hub WiFi** (SSID `robotique`) représentant le réseau de l'entreprise
- un **serveur MQTT** pour les échanges entre IIoTs
- deux IIoTs :
  - **IIoT C** — *Sensor* (capteur)
  - **IIoT A** — *Actuator* (actionneur)
- un dispositif WiFi (PC ou téléphone) pour la supervision

```
         Sensor                                 Phone
           |                                      |
   PC —— IIoT C ((STA/AP))              ((STA/AP))
                         \              /
                       Hub WiFi — Serveur MQTT
                         /
                ((STA/AP))
   PC —— IIoT A
           |
        Actuator
```

En fonctionnement nominal, tous les équipements sont connectés au WiFi de l'entreprise.

## Plan d'action

Progression du plus simple (grade E/F) au plus complexe (grade A).

| Étape | Contenu | LED *Still Alive* |
|------:|---------|-------------------|
| 1 | Mise en œuvre du capteur / actionneur + communication série avec le PC (requête des états) | Clignotement **rapide** |
| 2 | Communication WiFi en **point d'accès** avec PC/téléphone + visualisation via serveur Web | Clignotement **moyen** |
| 3 | Communication WiFi en **Hub** avec PC/téléphone + visualisation via serveur Web | Clignotement **lent** |
| 4 | Communication WiFi en Hub avec le **serveur MQTT** + tests MQTT via liaison série + serveur Web | Clignotement **lent** |
| 5 | Messages MQTT sur **information capteur** + serveur Web | Clignotement **lent** |
| 6 | **Gestion des modes de défaillance** (voir ci-dessous) | — |

### Étape 6 — Modes de défaillance

| Condition | Mode | Communication |
|-----------|------|---------------|
| Réseau WiFi OK | **A** | WiFi en réseau — **A-1** MQTT / **A-2** serveur Web |
| Réseau WiFi KO | **B** | WiFi en point d'accès → serveur Web |
| Point d'accès KO | **C** | Liaison série point à point |

## Structure du dépôt

```
IIOT/
├── Capteur_de_temperature/
│   └── Capteur_de_temperature.ino   # Sketch Arduino du capteur
├── SujetProjet.pdf                  # Sujet original (Patrouix, ESTIA 2023)
└── README.md
```

## Contexte

Projet réalisé dans le cadre du module **Expertise IIoT** — ESTIA, 3A Semestre 9.
Sujet : *Projet Usine 4.0* — Patrouix, ESTIA 2023.
