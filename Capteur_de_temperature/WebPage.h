#pragma once

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Page Web embarquee (stockee en memoire Flash, sans dependance externe)
// -----------------------------------------------------------------------------
const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IIoT Capteur - Supervision</title>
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
      max-width: 440px;
      box-shadow: 0 8px 24px rgba(0, 0, 0, 0.35);
    }
    h1 {
      margin: 0 0 8px 0;
      font-size: 1.35rem;
    }
    .subtitle {
      color: #94a3b8;
      margin: 0 0 18px 0;
      font-size: 0.9rem;
    }
    .metrics {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
      margin-bottom: 16px;
    }
    .metric {
      background: #0f172a;
      border: 1px solid #334155;
      border-radius: 10px;
      padding: 14px;
      text-align: center;
    }
    .metric-label {
      font-size: 0.8rem;
      color: #94a3b8;
      margin-bottom: 6px;
    }
    .metric-value {
      font-size: 1.5rem;
      font-weight: 700;
      color: #38bdf8;
    }
    .metric-value.hum { color: #22d3ee; }
    .status {
      text-align: center;
      padding: 16px;
      border-radius: 10px;
      font-size: 1.25rem;
      font-weight: 700;
      letter-spacing: 0.05em;
      margin-bottom: 18px;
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
    <p id="soustitre" class="subtitle">Chargement du mode...</p>

    <div class="metrics">
      <div class="metric">
        <div class="metric-label">Temperature (D4)</div>
        <div id="temp" class="metric-value">--.- &deg;C</div>
      </div>
      <div class="metric">
        <div class="metric-label">Humidite (D4)</div>
        <div id="hum" class="metric-value hum">--.- %</div>
      </div>
    </div>

    <div id="etat" class="status">Chargement...</div>

    <div class="info">
      <span class="label">Etape / Mode</span><span id="mode" class="value">-</span>
      <span class="label">Indice de chaleur</span><span id="hic" class="value">-</span>
      <span class="label">Bouton (D7)</span><span id="brut" class="value">-</span>
      <span class="label">LED Still Alive (D5)</span><span id="led" class="value">-</span>
      <span class="label">Reseau WiFi (SSID)</span><span id="ssid" class="value">-</span>
      <span class="label">Adresse IP</span><span id="ip" class="value">-</span>
      <span id="detailLabel" class="label">Reseau</span><span id="detailVal" class="value">-</span>
      <span class="label">MQTT (192.168.1.21)</span><span id="mqtt" class="value">-</span>
      <span class="label">Topic MQTT</span><span id="mqttTopic" class="value">-</span>
      <span class="label">Dernier msg MQTT</span><span id="mqttMsg" class="value">-</span>
      <span class="label">Uptime</span><span id="uptime" class="value">-</span>
    </div>
  </div>
  <script>
    async function rafraichir() {
      try {
        const res = await fetch('/api/etat');
        const data = await res.json();

        if (data.dht_valide) {
          document.getElementById('temp').textContent = data.temperature_c.toFixed(1) + ' \u00B0C';
          document.getElementById('hum').textContent = data.humidite_pct.toFixed(1) + ' %';
          document.getElementById('hic').textContent = data.indice_chaleur_c.toFixed(1) + ' \u00B0C';
        } else {
          document.getElementById('temp').textContent = '--.- \u00B0C';
          document.getElementById('hum').textContent = '--.- %';
          document.getElementById('hic').textContent = 'En attente DHT11';
        }

        const badge = document.getElementById('etat');
        badge.textContent = data.appuye ? 'BOUTON APPUYE' : 'BOUTON RELACHE';
        badge.className = 'status' + (data.appuye ? ' pressed' : '');
        document.getElementById('soustitre').textContent =
          'Etape ' + data.etape + ' (' + data.mode + ') - DHT11 D4, Bouton D7 & LED D5';
        document.getElementById('mode').textContent = 'Etape ' + data.etape + ' - ' + data.mode;
        document.getElementById('brut').textContent = data.etat + ' (' + data.niveau_brut + ')';
        document.getElementById('led').textContent =
          data.led_vitesse + ' (' + data.led_periode_ms + ' ms)';
        document.getElementById('ssid').textContent = data.ssid;
        document.getElementById('ip').textContent = data.ip;
        document.getElementById('detailLabel').textContent = data.detail_reseau_label;
        document.getElementById('detailVal').textContent = data.detail_reseau_valeur;
        document.getElementById('mqtt').textContent = data.mqtt_connecte ? 'Connecte' : 'Deconnecte';
        document.getElementById('mqttTopic').textContent = data.mqtt_topic || '-';
        document.getElementById('mqttMsg').textContent = data.mqtt_dernier_msg || '-';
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
