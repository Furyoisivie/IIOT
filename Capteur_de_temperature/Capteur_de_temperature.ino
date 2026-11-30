#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// -----------------------------------------------------------------------------
// Configuration du Point d'Accès (Mode AP)
// -----------------------------------------------------------------------------
const char* AP_SSID = "IIoT_Capteur_AP";
const char* AP_PASS = "12345678"; // Minimum 8 caracteres pour WPA2

// -----------------------------------------------------------------------------
// Configuration materielle (Wemos D1 mini - ESP8266)
// -----------------------------------------------------------------------------
const uint8_t PIN_BOUTON = D7;       // GPIO13 sur Wemos D1 mini
const uint8_t PIN_LED = LED_BUILTIN; // GPIO2 (D4), active a l'etat BAS (LOW)

// true  : bouton cable entre D7 et GND (utilise la resistance INPUT_PULLUP interne)
// false : bouton cable entre D7 et 3.3V avec resistance de pull-down externe
const bool BOUTON_ACTIF_BAS = true;

const unsigned long DELAI_ANTIREBOND_MS = 50;
const unsigned long LED_INTERVALLE_AP_MS = 500; // Clignotement moyen (Etape 2 - AP)

// -----------------------------------------------------------------------------
// Variables d'etat
// -----------------------------------------------------------------------------
ESP8266WebServer server(80);

bool etatBoutonStable = false;     // true = appuye, false = relache
bool derniereLectureBrute = false;
unsigned long dernierChangementBoutonMs = 0;

bool etatLed = false;
unsigned long dernierToggleLedMs = 0;

String tamponSerie = "";

// -----------------------------------------------------------------------------
// Page Web embarquee (stockee en memoire Flash, sans dependance externe)
// -----------------------------------------------------------------------------
const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IIoT Capteur - Mode AP</title>
  <style>
    body {
      font-family: system-ui, -apple-system, sans-serif;
      background: #0f172a;
      color: #f8fafc;
      margin: 0;
      padding: 24px;
      display: flex;
      justify-content: center;
    }
    .card {
      background: #1e293b;
      border-radius: 12px;
      padding: 24px;
      width: 100%;
      max-width: 420px;
      box-shadow: 0 8px 24px rgba(0, 0, 0, 0.35);
    }
    h1 {
      margin: 0 0 8px 0;
      font-size: 1.35rem;
    }
    .subtitle {
      color: #94a3b8;
      margin: 0 0 20px 0;
      font-size: 0.9rem;
    }
    .status {
      text-align: center;
      padding: 18px;
      border-radius: 10px;
      font-size: 1.4rem;
      font-weight: 700;
      letter-spacing: 0.05em;
      margin-bottom: 20px;
      background: #334155;
      color: #cbd5e1;
      transition: background 0.15s ease;
    }
    .status.pressed {
      background: #16a34a;
      color: #ffffff;
    }
    .info {
      display: grid;
      grid-template-columns: 1fr auto;
      gap: 10px 12px;
      font-size: 0.95rem;
      border-top: 1px solid #334155;
      padding-top: 16px;
    }
    .label { color: #94a3b8; }
    .value { font-weight: 600; text-align: right; }
  </style>
</head>
<body>
  <div class="card">
    <h1>IIoT Capteur (Wemos D1)</h1>
    <p class="subtitle">Mode Point d'Acces (AP) - Lecture bouton D7</p>
    <div id="etat" class="status">Chargement...</div>
    <div class="info">
      <span class="label">Broche</span><span id="pin" class="value">D7</span>
      <span class="label">Niveau GPIO</span><span id="brut" class="value">-</span>
      <span class="label">SSID AP</span><span id="ssid" class="value">-</span>
      <span class="label">Adresse IP</span><span id="ip" class="value">-</span>
      <span class="label">Clients connectes</span><span id="clients" class="value">-</span>
      <span class="label">Uptime</span><span id="uptime" class="value">-</span>
    </div>
  </div>
  <script>
    async function rafraichir() {
      try {
        const res = await fetch('/api/etat');
        const data = await res.json();
        const badge = document.getElementById('etat');
        badge.textContent = data.appuye ? 'BOUTON APPUYE' : 'BOUTON RELACHE';
        badge.className = 'status' + (data.appuye ? ' pressed' : '');
        document.getElementById('pin').textContent = data.pin;
        document.getElementById('brut').textContent = data.niveau_brut;
        document.getElementById('ssid').textContent = data.ssid;
        document.getElementById('ip').textContent = data.ip;
        document.getElementById('clients').textContent = data.clients;
        document.getElementById('uptime').textContent = Math.floor(data.uptime_ms / 1000) + ' s';
      } catch (e) {
        document.getElementById('etat').textContent = 'Hors ligne';
      }
    }
    rafraichir();
    setInterval(rafraichir, 300);
  </script>
</body>
</html>
)rawliteral";

// -----------------------------------------------------------------------------
// Fonctions utilitaires
// -----------------------------------------------------------------------------
bool lireBoutonBrut() {
  int niveau = digitalRead(PIN_BOUTON);
  return BOUTON_ACTIF_BAS ? (niveau == HIGH) : (niveau == LOW);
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

void mettreAJourLedStillAlive() {
  unsigned long maintenant = millis();
  if (maintenant - dernierToggleLedMs >= LED_INTERVALLE_AP_MS) {
    dernierToggleLedMs = maintenant;
    etatLed = !etatLed;
    digitalWrite(PIN_LED, etatLed ? LOW : HIGH);
  }
}

void afficherEtatSerie() {
  Serial.print(F("Mode: AP | SSID: "));
  Serial.print(AP_SSID);
  Serial.print(F(" | IP: "));
  Serial.print(WiFi.softAPIP());
  Serial.print(F(" | Clients: "));
  Serial.print(WiFi.softAPgetStationNum());
  Serial.print(F(" | Bouton D7: "));
  Serial.println(etatBoutonStable ? F("APPUYE") : F("RELACHE"));
}

void traiterSerie() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      tamponSerie.trim();
      if (tamponSerie.length() > 0) {
        tamponSerie.toUpperCase();
        if (tamponSerie == "ETAT" || tamponSerie == "STATE" || tamponSerie == "?") {
          afficherEtatSerie();
        } else {
          Serial.println(F("Commande inconnue. Commandes disponibles : ETAT, ?"));
        }
        tamponSerie = "";
      }
    } else if (tamponSerie.length() < 64) {
      tamponSerie += c;
    }
  }
}

// -----------------------------------------------------------------------------
// Gestionnaires HTTP
// -----------------------------------------------------------------------------
void handleRoot() {
  server.send_P(200, PSTR("text/html; charset=utf-8"), PAGE_HTML);
}

void handleEtatJson() {
  String json = "{";
  json += "\"pin\":\"D7\",";
  json += "\"appuye\":";
  json += etatBoutonStable ? "true" : "false";
  json += ",\"etat\":\"";
  json += etatBoutonStable ? "APPUYE" : "RELACHE";
  json += "\",\"niveau_brut\":\"";
  json += (digitalRead(PIN_BOUTON) == HIGH) ? "HIGH" : "LOW";
  json += "\",\"mode\":\"AP\",";
  json += "\"ssid\":\"";
  json += AP_SSID;
  json += "\",\"ip\":\"";
  json += WiFi.softAPIP().toString();
  json += "\",\"clients\":";
  json += String(WiFi.softAPgetStationNum());
  json += ",\"uptime_ms\":";
  json += String(millis());
  json += "}";

  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain; charset=utf-8", "404 - Route introuvable");
}

// -----------------------------------------------------------------------------
// Setup & Loop
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println();
  Serial.println(F("=== Demarrage Wemos D1 (Mode AP + Bouton D7) ==="));

  // Initialisation de la LED interne (active LOW)
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);

  // Initialisation du bouton sur D7
  pinMode(PIN_BOUTON, BOUTON_ACTIF_BAS ? INPUT_PULLUP : INPUT);
  etatBoutonStable = lireBoutonBrut();
  derniereLectureBrute = etatBoutonStable;

  // Demarrage du Point d'Acces WiFi
  WiFi.mode(WIFI_AP);
  bool apDemarre = WiFi.softAP(AP_SSID, AP_PASS);

  if (apDemarre) {
    Serial.println(F("Point d'acces WiFi demarre avec succes."));
    Serial.print(F("SSID       : "));
    Serial.println(AP_SSID);
    Serial.print(F("Mot de passe : "));
    Serial.println(AP_PASS);
    Serial.print(F("Adresse IP : "));
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println(F("ERREUR : echec du demarrage du point d'acces WiFi."));
  }

  // Demarrage du serveur Web
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/etat", HTTP_GET, handleEtatJson);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println(F("Serveur Web demarre sur le port 80."));
  Serial.println(F("Tapez ETAT dans le moniteur serie pour interroger le dispositif."));
}

void loop() {
  server.handleClient();
  mettreAJourBouton();
  mettreAJourLedStillAlive();
  traiterSerie();
}
