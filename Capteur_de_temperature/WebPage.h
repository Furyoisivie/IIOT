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
    <p id="soustitre" class="subtitle">Chargement du mode...</p>
    <div id="etat" class="status">Chargement...</div>
    <div class="info">
      <span class="label">Etape / Mode</span><span id="mode" class="value">-</span>
      <span class="label">Broche bouton</span><span id="pin" class="value">D7</span>
      <span class="label">Niveau GPIO</span><span id="brut" class="value">-</span>
      <span class="label">LED Still Alive (D5)</span><span id="led" class="value">-</span>
      <span class="label">Reseau WiFi (SSID)</span><span id="ssid" class="value">-</span>
      <span class="label">Adresse IP</span><span id="ip" class="value">-</span>
      <span id="detailLabel" class="label">Reseau</span><span id="detailVal" class="value">-</span>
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
        document.getElementById('soustitre').textContent =
          'Etape ' + data.etape + ' (' + data.mode + ') - Bouton D7 & LED Still Alive D5';
        document.getElementById('mode').textContent = 'Etape ' + data.etape + ' - ' + data.mode;
        document.getElementById('pin').textContent = data.pin;
        document.getElementById('brut').textContent = data.niveau_brut;
        document.getElementById('led').textContent =
          data.led_vitesse + ' (' + data.led_periode_ms + ' ms)';
        document.getElementById('ssid').textContent = data.ssid;
        document.getElementById('ip').textContent = data.ip;
        document.getElementById('detailLabel').textContent = data.detail_reseau_label;
        document.getElementById('detailVal').textContent = data.detail_reseau_valeur;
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
