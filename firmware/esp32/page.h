// Встроенная веб-страница пульта. Сгенерировано из software/web/rotator_ws.html
// Не редактировать вручную: правьте страницу и запускайте python tools/gen_page.py.
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="ru">
<head>
<!-- SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -->
<!-- Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея; Скляров А. М. (UD6ANF) — разработка. Коммерческое использование запрещено. -->

<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>АКАС-6 — пульт по WiFi</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Share+Tech+Mono&family=Orbitron:wght@400;600;900&family=Exo+2:wght@300;400;500;600&display=swap" rel="stylesheet">
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"/>
<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
<style>
:root {
  --bg:        #050c12;
  --bg2:       #080f18;
  --panel:     #0a141f;
  --panel2:    #0d1a28;
  --border:    #1a3050;
  --border2:   #0f2238;
  --glow:      #00d4ff;
  --glow2:     #0090cc;
  --green:     #00ff88;
  --green2:    #00cc6a;
  --red:       #ff3b4a;
  --red2:      #cc2030;
  --yellow:    #ffcc00;
  --orange:    #ff8c00;
  --text:      #c8e8ff;
  --text2:     #7aabcc;
  --text-dim:  #3a6080;
  --radar:     #00ff8820;
  --scan:      rgba(0,255,136,0.15);
}

* { box-sizing: border-box; margin: 0; padding: 0; }
html, body { height: 100%; overflow: hidden; background: var(--bg); color: var(--text); font-family: 'Exo 2', sans-serif; }

/* ── SCANLINE OVERLAY ── */
body::before {
  content: '';
  position: fixed; inset: 0; z-index: 9999; pointer-events: none;
  background: repeating-linear-gradient(0deg, transparent, transparent 2px, rgba(0,0,0,0.03) 2px, rgba(0,0,0,0.03) 4px);
}

/* ── LAYOUT ── */
.app {
  display: grid;
  grid-template-columns: 300px 1fr 300px;
  grid-template-rows: 56px 1fr 160px;
  height: 100vh;
  gap: 0;
}

/* ── HEADER ── */
.header {
  grid-column: 1 / -1;
  background: linear-gradient(90deg, #050c12 0%, #0a1f35 50%, #050c12 100%);
  border-bottom: 1px solid var(--border);
  display: flex; align-items: center; padding: 0 24px; gap: 20px;
  position: relative; overflow: hidden;
}
.header::after {
  content: '';
  position: absolute; bottom: 0; left: 50%; transform: translateX(-50%);
  width: 60%; height: 1px;
  background: linear-gradient(90deg, transparent, var(--glow), transparent);
}
.logo-text {
  font-family: 'Orbitron', sans-serif;
  font-size: 16px; font-weight: 900; letter-spacing: 0.2em;
  color: var(--glow);
  text-shadow: 0 0 20px var(--glow), 0 0 40px var(--glow2);
  text-transform: uppercase;
}
.header-sub {
  font-family: 'Share Tech Mono', monospace;
  font-size: 11px; color: var(--text-dim); letter-spacing: 0.1em;
}
.status-bar {
  margin-left: auto; display: flex; gap: 20px; align-items: center;
}
.status-dot {
  width: 8px; height: 8px; border-radius: 50%;
  background: var(--text-dim);
  transition: all .3s;
}
.status-dot.connected { background: var(--green); box-shadow: 0 0 8px var(--green); animation: blink 1.5s infinite; }
.status-dot.error { background: var(--red); box-shadow: 0 0 8px var(--red); }
@keyframes blink { 0%,100%{opacity:1} 50%{opacity:0.4} }

.header-time {
  font-family: 'Share Tech Mono', monospace;
  font-size: 14px; color: var(--glow); letter-spacing: 0.1em;
}

/* ── LEFT PANEL ── */
.left-panel {
  background: var(--panel);
  border-right: 1px solid var(--border);
  display: flex; flex-direction: column; overflow: hidden;
}

/* ── MAP ── */
.map-container {
  position: relative; overflow: hidden;
  border-right: 1px solid var(--border);
  border-left: 1px solid var(--border);
}
#map {
  width: 100%; height: 100%;
  filter: hue-rotate(190deg) saturate(0.6) brightness(0.4) contrast(1.2);
}
.map-overlay {
  position: absolute; inset: 0; pointer-events: none; z-index: 500;
  background: radial-gradient(ellipse at center, transparent 60%, rgba(5,12,18,0.7) 100%);
}
.map-grid {
  position: absolute; inset: 0; pointer-events: none; z-index: 499;
  background-image:
    linear-gradient(rgba(0,212,255,0.04) 1px, transparent 1px),
    linear-gradient(90deg, rgba(0,212,255,0.04) 1px, transparent 1px);
  background-size: 60px 60px;
}
.map-corner {
  position: absolute; z-index: 501; width: 20px; height: 20px;
  pointer-events: none;
}
.map-corner.tl { top: 12px; left: 12px; border-top: 2px solid var(--glow); border-left: 2px solid var(--glow); }
.map-corner.tr { top: 12px; right: 12px; border-top: 2px solid var(--glow); border-right: 2px solid var(--glow); }
.map-corner.bl { bottom: 12px; left: 12px; border-bottom: 2px solid var(--glow); border-left: 2px solid var(--glow); }
.map-corner.br { bottom: 12px; right: 12px; border-bottom: 2px solid var(--glow); border-right: 2px solid var(--glow); }

/* ── RIGHT PANEL ── */
.right-panel {
  background: var(--panel);
  border-left: 1px solid var(--border);
  display: flex; flex-direction: column; overflow: hidden;
}

/* ── BOTTOM BAR ── */
.bottom-bar {
  grid-column: 1 / -1;
  background: var(--panel);
  border-top: 1px solid var(--border);
  display: grid; grid-template-columns: 300px 1fr 300px;
}

/* ── PANEL SECTIONS ── */
.section {
  border-bottom: 1px solid var(--border2);
  padding: 14px 16px;
}
.section-title {
  font-family: 'Share Tech Mono', monospace;
  font-size: 9px; letter-spacing: 0.2em; text-transform: uppercase;
  color: var(--text-dim); margin-bottom: 12px;
  display: flex; align-items: center; gap: 8px;
}
.section-title::before {
  content: ''; flex: 1; height: 1px;
  background: linear-gradient(90deg, transparent, var(--border));
}
.section-title::after {
  content: ''; flex: 1; height: 1px;
  background: linear-gradient(90deg, var(--border), transparent);
}

/* ── RADAR DISPLAY ── */
.radar-wrap {
  display: flex; justify-content: center; align-items: center;
  padding: 16px;
}
.radar {
  width: 200px; height: 200px;
  border-radius: 50%;
  background: radial-gradient(circle, #001a0a 0%, #000d05 100%);
  border: 1px solid var(--green2);
  position: relative; overflow: hidden;
  box-shadow: 0 0 30px rgba(0,255,136,0.15), inset 0 0 30px rgba(0,255,136,0.05);
}
.radar-ring {
  position: absolute; border-radius: 50%; border: 1px solid rgba(0,255,136,0.15);
  top: 50%; left: 50%; transform: translate(-50%, -50%);
}
.radar-cross {
  position: absolute; inset: 0;
  background: linear-gradient(rgba(0,255,136,0.08) 1px, transparent 1px),
              linear-gradient(90deg, rgba(0,255,136,0.08) 1px, transparent 1px);
  background-size: 50% 50%; background-position: center center;
}
.radar-scan {
  position: absolute; top: 50%; left: 50%;
  width: 50%; height: 1px;
  transform-origin: left center;
  background: linear-gradient(90deg, rgba(0,255,136,0.9), transparent);
  animation: scan 3s linear infinite;
}
.radar-scan::after {
  content: ''; position: absolute;
  top: -30px; right: 0; bottom: -30px; left: 0;
  background: conic-gradient(from -20deg, rgba(0,255,136,0.2) 0deg, transparent 60deg);
  transform-origin: left center;
}
@keyframes scan { from{transform:rotate(0deg)} to{transform:rotate(360deg)} }
.radar-beam {
  position: absolute; top: 50%; left: 50%;
  width: 44%; height: 2px;
  transform-origin: left center;
  background: linear-gradient(90deg, rgba(0,212,255,0.9), rgba(0,212,255,0.3), transparent);
  transition: transform 1s ease;
  box-shadow: 0 0 6px var(--glow);
}
.radar-beam::after {
  content: ''; position: absolute;
  right: 0; top: -3px; width: 8px; height: 8px;
  border-radius: 50%; background: var(--glow);
  box-shadow: 0 0 8px var(--glow);
}
.radar-target {
  position: absolute; width: 6px; height: 6px;
  border-radius: 50%; background: var(--glow);
  transform: translate(-50%, -50%);
  box-shadow: 0 0 10px var(--glow);
  display: none;
  animation: ping 1s infinite;
}
@keyframes ping {
  0%{ box-shadow: 0 0 0 0 rgba(0,212,255,0.6); }
  100%{ box-shadow: 0 0 0 8px transparent; }
}

/* ── BIG DIGITS ── */
.big-display {
  display: grid; grid-template-columns: 1fr 1fr; gap: 8px; padding: 16px;
}
.digit-block {
  background: var(--bg2);
  border: 1px solid var(--border);
  border-radius: 6px; padding: 10px 12px;
  text-align: center; position: relative; overflow: hidden;
}
.digit-block::before {
  content: ''; position: absolute; top: 0; left: 0; right: 0; height: 1px;
  background: linear-gradient(90deg, transparent, var(--glow2), transparent);
}
.digit-label {
  font-family: 'Share Tech Mono', monospace;
  font-size: 9px; letter-spacing: 0.2em; color: var(--text-dim);
  text-transform: uppercase; margin-bottom: 4px;
}
.digit-value {
  font-family: 'Orbitron', monospace;
  font-size: 28px; font-weight: 900; color: var(--glow);
  text-shadow: 0 0 20px var(--glow2);
  letter-spacing: 0.05em; line-height: 1;
}
.digit-unit {
  font-family: 'Share Tech Mono', monospace;
  font-size: 10px; color: var(--text-dim); margin-top: 2px;
}

/* ── CONTROLS ── */
.joystick-pad {
  display: grid; grid-template-columns: 1fr 1fr 1fr; grid-template-rows: 1fr 1fr 1fr;
  gap: 5px; width: 150px; height: 150px; margin: 0 auto;
}
.joy-btn {
  background: var(--panel2); border: 1px solid var(--border);
  border-radius: 6px; display: flex; align-items: center; justify-content: center;
  font-size: 18px; cursor: pointer; transition: all .1s; color: var(--text2);
  user-select: none;
}
.joy-btn:active, .joy-btn.active {
  background: var(--glow2); border-color: var(--glow); color: #fff;
  box-shadow: 0 0 12px var(--glow2);
  transform: scale(0.95);
}
.joy-btn.center {
  background: var(--bg2); color: var(--text-dim);
  font-family: 'Share Tech Mono', monospace; font-size: 10px;
}
.joy-btn.empty { background: transparent; border: none; pointer-events: none; }

/* ── SERIAL CONNECT ── */
.connect-area { padding: 16px; display: flex; flex-direction: column; gap: 10px; }
.port-select {
  background: var(--bg2); border: 1px solid var(--border); color: var(--text);
  padding: 8px 12px; border-radius: 6px; font-family: 'Share Tech Mono', monospace;
  font-size: 12px; width: 100%; cursor: pointer; outline: none;
}
.port-select:focus { border-color: var(--glow2); }
.btn-row { display: flex; gap: 8px; }
.btn {
  flex: 1; padding: 9px 12px; border-radius: 6px; border: none; cursor: pointer;
  font-family: 'Share Tech Mono', monospace; font-size: 11px; letter-spacing: 0.1em;
  text-transform: uppercase; transition: all .15s; font-weight: 600;
}
.btn-connect {
  background: #003320; border: 1px solid var(--green2); color: var(--green);
}
.btn-connect:hover { background: #004d30; box-shadow: 0 0 12px rgba(0,255,136,0.2); }
.btn-connect.connected { background: #1a0010; border-color: var(--red2); color: var(--red); }
.btn-scan {
  background: var(--panel2); border: 1px solid var(--border); color: var(--text2);
}
.btn-scan:hover { border-color: var(--glow2); color: var(--glow); }
.btn-stop {
  background: #2a0010; border: 1px solid var(--red2); color: var(--red);
  flex: 1;
}
.btn-stop:hover { background: #3d0018; box-shadow: 0 0 12px rgba(255,59,74,0.3); }
.btn-go {
  background: #00190a; border: 1px solid var(--green2); color: var(--green);
  flex: 1;
}
.btn-go:hover { background: #002510; box-shadow: 0 0 12px rgba(0,255,136,0.2); }

/* ── TARGET INPUT ── */
.coord-row { display: flex; gap: 8px; align-items: center; }
.coord-input {
  background: var(--bg2); border: 1px solid var(--border); color: var(--glow);
  padding: 8px 10px; border-radius: 6px;
  font-family: 'Orbitron', monospace; font-size: 16px; font-weight: 600;
  width: 80px; text-align: center; outline: none;
}
.coord-input:focus { border-color: var(--glow2); box-shadow: 0 0 8px rgba(0,212,255,0.2); }
.coord-label {
  font-family: 'Share Tech Mono', monospace; font-size: 10px;
  color: var(--text-dim); text-transform: uppercase; letter-spacing: 0.1em;
  min-width: 20px;
}

/* ── LOG ── */
.log-area {
  flex: 1; overflow-y: auto; padding: 8px 16px;
  font-family: 'Share Tech Mono', monospace; font-size: 11px; line-height: 1.7;
  scrollbar-width: thin; scrollbar-color: var(--border) transparent;
}
.log-line { color: var(--text-dim); }
.log-line.tx { color: var(--yellow); }
.log-line.rx { color: var(--glow); }
.log-line.info { color: var(--green); }
.log-line.err { color: var(--red); }

/* ── MY POSITION ── */
.pos-inputs { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; padding: 0 16px 16px; }
.pos-field { display: flex; flex-direction: column; gap: 5px; }
.pos-label {
  font-family: 'Share Tech Mono', monospace; font-size: 9px;
  letter-spacing: 0.15em; color: var(--text-dim); text-transform: uppercase;
}
.pos-input {
  background: var(--bg2); border: 1px solid var(--border); color: var(--text);
  padding: 7px 10px; border-radius: 5px;
  font-family: 'Share Tech Mono', monospace; font-size: 12px; outline: none;
}
.pos-input:focus { border-color: var(--glow2); }

/* ── BOTTOM SECTIONS ── */
.bottom-left, .bottom-center, .bottom-right {
  padding: 12px 16px; border-right: 1px solid var(--border2);
  display: flex; flex-direction: column; justify-content: center; gap: 8px;
}
.bottom-right { border-right: none; }

/* ── BEARING COMPASS ── */
.compass-row {
  display: flex; align-items: center; gap: 16px; padding: 0 16px 16px;
}
.compass-mini {
  width: 70px; height: 70px; position: relative; flex-shrink: 0;
}
.compass-mini svg { width: 100%; height: 100%; }
.bearing-info { flex: 1; }
.bearing-num {
  font-family: 'Orbitron', monospace; font-size: 22px; font-weight: 900;
  color: var(--yellow); text-shadow: 0 0 15px rgba(255,204,0,0.5);
  line-height: 1;
}
.bearing-label {
  font-family: 'Share Tech Mono', monospace; font-size: 10px;
  color: var(--text-dim); margin-top: 3px;
}
.dist-val {
  font-family: 'Share Tech Mono', monospace; font-size: 12px; color: var(--text2);
  margin-top: 6px;
}

/* ── TARGET BLIP on MAP ── */
.leaflet-beam-line { pointer-events: none; }

/* ── NOTIFICATIONS ── */
.notif {
  position: fixed; bottom: 20px; right: 20px; z-index: 10000;
  background: var(--panel2); border: 1px solid var(--green2);
  border-left: 3px solid var(--green); border-radius: 8px;
  padding: 12px 18px; font-family: 'Share Tech Mono', monospace; font-size: 12px;
  color: var(--green); max-width: 300px;
  transform: translateX(120%); transition: transform .3s cubic-bezier(.34,1.56,.64,1);
  box-shadow: 0 0 20px rgba(0,255,136,0.15);
}
.notif.show { transform: translateX(0); }
.notif.error { border-color: var(--red2); border-left-color: var(--red); color: var(--red); }

/* ── SERIAL STATUS ── */
.serial-status {
  font-family: 'Share Tech Mono', monospace; font-size: 10px;
  color: var(--text-dim); text-align: center; padding: 4px 0;
}

/* ── MISC ── */
.sep { border: none; border-top: 1px solid var(--border2); margin: 4px 0; }
.flex-fill { flex: 1; }

/* LEAFLET OVERRIDES */
.leaflet-container { background: #050c12 !important; }
.leaflet-tile { filter: none; }
.leaflet-control-zoom a { background: var(--panel2) !important; color: var(--glow) !important; border-color: var(--border) !important; }
.leaflet-control-zoom a:hover { background: var(--panel) !important; }
.leaflet-control-attribution { background: rgba(5,12,18,0.7) !important; color: var(--text-dim) !important; font-size: 9px; }
.leaflet-control-attribution a { color: var(--text-dim) !important; }

/* Custom markers */
.my-marker { width: 16px; height: 16px; border-radius: 50%;
  background: var(--glow); border: 2px solid #fff;
  box-shadow: 0 0 0 3px rgba(0,212,255,0.3), 0 0 15px var(--glow); }
.target-marker { width: 12px; height: 12px; border-radius: 50%;
  background: var(--red); border: 2px solid #fff;
  box-shadow: 0 0 0 3px rgba(255,59,74,0.3), 0 0 12px var(--red); }

/* Web Serial not supported */
.no-serial {
  background: #1a0005; border: 1px solid var(--red2); border-radius: 6px;
  padding: 10px 12px; font-size: 11px; color: var(--red);
  font-family: 'Share Tech Mono', monospace; line-height: 1.6;
}
</style>
</head>
<body>
<div class="app">

  <!-- ═══ HEADER ═══ -->
  <header class="header">
    <div>
      <div class="logo-text">⚡ AKAS-6 · Antenna Rotator Control</div>
      <div class="header-sub">GS-232A · Двухосный ротатор · UB6A / UD6ANF · <a href="mailto:alexsandr23.83@mail.ru" style="color:inherit">alexsandr23.83@mail.ru</a></div>
    </div>
    <div class="status-bar">
      <div class="status-dot" id="serial-dot" title="Serial порт"></div>
      <span style="font-family:'Share Tech Mono',monospace;font-size:11px;color:var(--text-dim)" id="serial-label">НЕ ПОДКЛЮЧЁН</span>
      <div style="width:1px;height:20px;background:var(--border)"></div>
      <div class="header-time" id="clock">00:00:00</div>
    </div>
  </header>

  <!-- ═══ LEFT PANEL ═══ -->
  <div class="left-panel">

    <!-- Радар -->
    <div class="section-title" style="padding:12px 16px 0;margin-bottom:0">радар</div>
    <div class="radar-wrap">
      <div class="radar">
        <div class="radar-ring" style="width:33%;height:33%"></div>
        <div class="radar-ring" style="width:66%;height:66%"></div>
        <div class="radar-ring" style="width:98%;height:98%"></div>
        <div class="radar-cross"></div>
        <div class="radar-scan"></div>
        <div class="radar-beam" id="radar-beam"></div>
        <div class="radar-target" id="radar-target"></div>
      </div>
    </div>

    <!-- Показания -->
    <div class="big-display">
      <div class="digit-block">
        <div class="digit-label">Азимут</div>
        <div class="digit-value" id="az-current">---</div>
        <div class="digit-unit">градусов</div>
      </div>
      <div class="digit-block">
        <div class="digit-label">Элевация</div>
        <div class="digit-value" id="el-current" style="color:var(--green);text-shadow:0 0 20px var(--green2)">--</div>
        <div class="digit-unit">градусов</div>
      </div>
    </div>

    <!-- Пеленг на цель -->
    <div class="section-title" style="padding:0 16px;margin-bottom:0">пеленг на цель</div>
    <div class="compass-row">
      <div class="compass-mini">
        <svg viewBox="0 0 70 70" id="compass-svg">
          <circle cx="35" cy="35" r="33" fill="none" stroke="#1a3050" stroke-width="1"/>
          <circle cx="35" cy="35" r="25" fill="none" stroke="#0f2238" stroke-width="1" stroke-dasharray="3,6"/>
          <text x="35" y="8" fill="#3a6080" font-size="7" text-anchor="middle" font-family="Share Tech Mono">N</text>
          <text x="62" y="38" fill="#3a6080" font-size="7" text-anchor="middle" font-family="Share Tech Mono">E</text>
          <text x="35" y="67" fill="#3a6080" font-size="7" text-anchor="middle" font-family="Share Tech Mono">S</text>
          <text x="8" y="38" fill="#3a6080" font-size="7" text-anchor="middle" font-family="Share Tech Mono">W</text>
          <line id="compass-needle" x1="35" y1="35" x2="35" y2="8" stroke="#ffcc00" stroke-width="2" stroke-linecap="round"/>
          <circle cx="35" cy="35" r="3" fill="#ffcc00"/>
        </svg>
      </div>
      <div class="bearing-info">
        <div class="bearing-num" id="bearing-display">---°</div>
        <div class="bearing-label">Азимут цели</div>
        <div class="dist-val" id="dist-display">— км до цели</div>
      </div>
    </div>

    <!-- Моя позиция -->
    <div class="section-title" style="padding:0 16px;margin-bottom:8px">моя позиция</div>
    <div class="pos-inputs">
      <div class="pos-field">
        <div class="pos-label">Широта</div>
        <input class="pos-input" id="my-lat" type="number" value="55.7558" step="0.0001" onchange="updateMyPosition()">
      </div>
      <div class="pos-field">
        <div class="pos-label">Долгота</div>
        <input class="pos-input" id="my-lon" type="number" value="37.6173" step="0.0001" onchange="updateMyPosition()">
      </div>
    </div>
    <div style="padding:0 16px 12px;display:flex;gap:8px">
      <button class="btn btn-scan" style="flex:1" onclick="getGPS()">📍 GPS</button>
      <button class="btn btn-scan" style="flex:1" onclick="setMyPosFromMap()">🗺 На карте</button>
    </div>

    <div class="flex-fill"></div>
  </div>

  <!-- ═══ MAP ═══ -->
  <div class="map-container">
    <div id="map"></div>
    <div class="map-overlay"></div>
    <div class="map-grid"></div>
    <div class="map-corner tl"></div>
    <div class="map-corner tr"></div>
    <div class="map-corner bl"></div>
    <div class="map-corner br"></div>
  </div>

  <!-- ═══ RIGHT PANEL ═══ -->
  <div class="right-panel">

    <!-- Подключение -->
    <div class="section-title" style="padding:12px 16px 8px;margin-bottom:0">serial порт</div>
    <div class="connect-area">
      <div id="serial-support-area">
        <div class="btn-row">
          <button class="btn btn-connect" id="btn-connect" onclick="toggleConnect()">▶ Подключить</button>
          <button class="btn btn-scan" onclick="checkSerial()">↺ Найти</button>
        </div>
        <div class="serial-status" id="serial-status">Web Serial API · Chrome/Edge</div>
      </div>
    </div>

    <!-- Целевые координаты -->
    <div class="section-title" style="padding:0 16px 8px;margin-bottom:0">цель (ввод)</div>
    <div style="padding:0 16px 12px">
      <div class="coord-row" style="margin-bottom:8px">
        <span class="coord-label">AZ</span>
        <input class="coord-input" id="target-az" type="number" min="0" max="359" value="0">
        <span class="coord-label" style="color:var(--text-dim)">°</span>
        <span class="coord-label" style="margin-left:8px">EL</span>
        <input class="coord-input" id="target-el" type="number" min="0" max="90" value="0">
        <span class="coord-label" style="color:var(--text-dim)">°</span>
      </div>
      <div class="btn-row">
        <button class="btn btn-go" onclick="sendTarget()">▶▶ GO</button>
        <button class="btn btn-stop" onclick="sendStop()">■ STOP</button>
      </div>
    </div>

    <!-- Ручное управление -->
    <div class="section-title" style="padding:0 16px 8px;margin-bottom:0">ручное управление</div>
    <div style="padding:0 16px 16px">
      <div class="joystick-pad">
        <div class="joy-btn empty"></div>
        <div class="joy-btn" id="j-up" onmousedown="joyPress('U')" onmouseup="joyRelease('U')" ontouchstart="joyPress('U')" ontouchend="joyRelease('U')">▲</div>
        <div class="joy-btn empty"></div>
        <div class="joy-btn" id="j-left" onmousedown="joyPress('A')" onmouseup="joyRelease('A')" ontouchstart="joyPress('A')" ontouchend="joyRelease('A')">◀</div>
        <div class="joy-btn center" onclick="sendCmd('S')">STOP</div>
        <div class="joy-btn" id="j-right" onmousedown="joyPress('B')" onmouseup="joyRelease('B')" ontouchstart="joyPress('B')" ontouchend="joyRelease('B')">▶</div>
        <div class="joy-btn empty"></div>
        <div class="joy-btn" id="j-down" onmousedown="joyPress('D')" onmouseup="joyRelease('D')" ontouchstart="joyPress('D')" ontouchend="joyRelease('D')">▼</div>
        <div class="joy-btn empty"></div>
      </div>
      <div style="text-align:center;font-family:'Share Tech Mono',monospace;font-size:9px;color:var(--text-dim);margin-top:8px">
        ◀▶ АЗИМУТ &nbsp;·&nbsp; ▲▼ ЭЛЕВАЦИЯ
      </div>
    </div>

    <!-- Лог -->
    <div class="section-title" style="padding:0 16px 4px;margin-bottom:0">консоль</div>
    <div class="log-area" id="log-area">
      <div class="log-line info">[SYS] Антенный ротатор · GS-232A</div>
      <div class="log-line info">[SYS] Нажмите "Подключить" — связь по WebSocket /ws</div>
      <div class="log-line info">[MAP] Кликните по карте для наведения антенны</div>
    </div>
  </div>

  <!-- ═══ BOTTOM BAR ═══ -->
  <div class="bottom-bar">
    <!-- Быстрые команды -->
    <div class="bottom-left">
      <div style="font-family:'Share Tech Mono',monospace;font-size:9px;letter-spacing:0.2em;color:var(--text-dim);margin-bottom:6px">БЫСТРЫЕ КОМАНДЫ</div>
      <div style="display:flex;gap:6px;flex-wrap:wrap">
        <button class="btn btn-scan" style="padding:5px 10px;font-size:10px" onclick="sendCmd('C2')">C2 Позиция</button>
        <button class="btn btn-scan" style="padding:5px 10px;font-size:10px" onclick="parkAntenna()">⌂ Парковка</button>
        <button class="btn btn-scan" style="padding:5px 10px;font-size:10px" onclick="sendCmd('M180')">180° Юг</button>
        <button class="btn btn-scan" style="padding:5px 10px;font-size:10px" onclick="sendCmd('M000')">0° Север</button>
      </div>
    </div>
    <!-- Статус реле -->
    <div class="bottom-center">
      <div style="font-family:'Share Tech Mono',monospace;font-size:9px;letter-spacing:0.2em;color:var(--text-dim);margin-bottom:8px">СТАТУС ПРИВОДОВ</div>
      <div style="display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:8px">
        <div style="text-align:center">
          <div class="relay-led" id="rel-az-cw" style="width:12px;height:12px;border-radius:50%;background:var(--text-dim);margin:0 auto 4px;transition:all .3s"></div>
          <div style="font-family:'Share Tech Mono',monospace;font-size:9px;color:var(--text-dim)">AZ →</div>
        </div>
        <div style="text-align:center">
          <div class="relay-led" id="rel-az-ccw" style="width:12px;height:12px;border-radius:50%;background:var(--text-dim);margin:0 auto 4px;transition:all .3s"></div>
          <div style="font-family:'Share Tech Mono',monospace;font-size:9px;color:var(--text-dim)">AZ ←</div>
        </div>
        <div style="text-align:center">
          <div class="relay-led" id="rel-el-up" style="width:12px;height:12px;border-radius:50%;background:var(--text-dim);margin:0 auto 4px;transition:all .3s"></div>
          <div style="font-family:'Share Tech Mono',monospace;font-size:9px;color:var(--text-dim)">EL ↑</div>
        </div>
        <div style="text-align:center">
          <div class="relay-led" id="rel-el-dn" style="width:12px;height:12px;border-radius:50%;background:var(--text-dim);margin:0 auto 4px;transition:all .3s"></div>
          <div style="font-family:'Share Tech Mono',monospace;font-size:9px;color:var(--text-dim)">EL ↓</div>
        </div>
      </div>
    </div>
    <!-- Параметры -->
    <div class="bottom-right">
      <div style="font-family:'Share Tech Mono',monospace;font-size:9px;letter-spacing:0.2em;color:var(--text-dim);margin-bottom:6px">ПАРАМЕТРЫ</div>
      <div style="display:grid;grid-template-columns:1fr 1fr;gap:4px;font-family:'Share Tech Mono',monospace;font-size:11px">
        <span style="color:var(--text-dim)">Бод:</span><span style="color:var(--text)">9600</span>
        <span style="color:var(--text-dim)">Протокол:</span><span style="color:var(--glow)">GS-232A</span>
        <span style="color:var(--text-dim)">Опрос:</span><span style="color:var(--text)">1 сек</span>
        <span style="color:var(--text-dim)">Гистер.:</span><span id="hyst-display" style="color:var(--yellow)">1.5°</span>
      </div>
    </div>
  </div>
</div>

<!-- NOTIFICATION -->
<div class="notif" id="notif"></div>

<script>
// ══════════════════════════════════════════════════════════════
//  КАРТА LEAFLET
// ══════════════════════════════════════════════════════════════
let map = null;
try {
  map = L.map('map', { zoomControl: true, attributionControl: true }).setView([20, 0], 2);
} catch (e) {
  document.getElementById('map').innerHTML =
    '<div style="padding:24px;font-family:Share Tech Mono,monospace;color:#3a6080">' +
    'Карта недоступна без интернета.<br>Управление и радар работают.</div>';
}

L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
  attribution: '© OpenStreetMap',
  maxZoom: 12,
  className: 'map-tiles'
}).addTo(map);

// Маркеры
const myIcon = L.divIcon({ className: '', html: '<div class="my-marker"></div>', iconSize: [16,16], iconAnchor: [8,8] });
const targetIcon = L.divIcon({ className: '', html: '<div class="target-marker"></div>', iconSize: [12,12], iconAnchor: [6,6] });

let myMarker = null;
let targetMarker = null;
let beamLine = null;
let pickingMyPos = false;

// ────────────────────────────────────────────────────────────────
//  КОМАНДЫ GS-232A (формат согласован с pr2_clean.ino)
//  W принимается только как "Wxxx yyy" — 7 знаков плюс пробел,
//  прошивка отбрасывает строку короче 8 символов.
// ────────────────────────────────────────────────────────────────
const pad3    = n => String(n).padStart(3, '0');
const clampAz = a => Math.min(359, Math.max(0, Math.round(a) || 0));
const clampEl = e => Math.min(90,  Math.max(0, Math.round(e) || 0));
const wCmd    = (az, el) => 'W' + pad3(clampAz(az)) + ' ' + pad3(clampEl(el));

// Индикация реле по последней отправленной команде (обратной связи нет)
const RELAY_LEDS = { cw: 'rel-az-cw', ccw: 'rel-az-ccw', up: 'rel-el-up', down: 'rel-el-down' };
function setRelayIndicators(active) {
  Object.keys(RELAY_LEDS).forEach(k => {
    const led = document.getElementById(RELAY_LEDS[k]);
    if (!led) return;
    const lit = active.indexOf(k) !== -1;
    led.style.background = lit ? 'var(--green)' : 'var(--text-dim)';
    led.style.boxShadow  = lit ? '0 0 8px var(--green)' : 'none';
  });
}
function onCommandSent(cmd) {
  const c = (cmd || '').trim().toUpperCase();
  if (c === 'R')      setRelayIndicators(['cw']);
  else if (c === 'L') setRelayIndicators(['ccw']);
  else if (c === 'U') setRelayIndicators(['up']);
  else if (c === 'D') setRelayIndicators(['down']);
  else if (c.startsWith('S') || c.startsWith('M') || c.startsWith('W')) {
    setRelayIndicators([]);
  }
}

// Луч — линия от моей позиции к цели
function drawBeam(myLat, myLon, tLat, tLon) {
  if (beamLine) map.removeLayer(beamLine);
  if (tLat === null) return;
  beamLine = L.polyline([[myLat, myLon], [tLat, tLon]], {
    color: '#00d4ff', weight: 2, opacity: 0.7,
    dashArray: '8,6', className: 'leaflet-beam-line'
  }).addTo(map);
}

// Долгая линия за горизонт (луч в направлении азимута)
let azBeamLine = null;
function drawAzBeam(myLat, myLon, azDeg) {
  if (azBeamLine) map.removeLayer(azBeamLine);
  const endPt = destinationPoint(myLat, myLon, azDeg, 15000); // 15000 км
  azBeamLine = L.polyline([[myLat, myLon], [endPt.lat, endPt.lon]], {
    color: '#00ff88', weight: 1, opacity: 0.25,
    dashArray: '4,10'
  }).addTo(map);
}

// Клик по карте — наведение антенны
map.on('click', (e) => {
  if (pickingMyPos) {
    setMyPosition(e.latlng.lat, e.latlng.lng);
    pickingMyPos = false;
    map.getContainer().style.cursor = '';
    notify('Ваша позиция установлена');
    return;
  }
  const myLat = parseFloat(document.getElementById('my-lat').value);
  const myLon = parseFloat(document.getElementById('my-lon').value);
  const tLat = e.latlng.lat, tLon = e.latlng.lng;

  // Вычисляем азимут и расстояние
  const az = calcBearing(myLat, myLon, tLat, tLon);
  const dist = calcDistance(myLat, myLon, tLat, tLon);

  // Ставим маркер цели
  if (targetMarker) map.removeLayer(targetMarker);
  targetMarker = L.marker([tLat, tLon], { icon: targetIcon }).addTo(map);
  targetMarker.bindPopup(`<div style="font-family:Share Tech Mono,monospace;font-size:11px;background:#050c12;color:#c8e8ff;padding:8px;border:1px solid #1a3050">
    AZ: <b style="color:#00d4ff">${Math.round(az)}°</b><br>
    EL: <b style="color:#00ff88">0°</b><br>
    Расст: <b>${Math.round(dist)} км</b>
  </div>`, { className: 'custom-popup' });

  drawBeam(myLat, myLon, tLat, tLon);

  // Обновляем интерфейс
  document.getElementById('target-az').value = Math.round(az);
  document.getElementById('bearing-display').textContent = Math.round(az) + '°';
  document.getElementById('dist-display').textContent = Math.round(dist) + ' км до цели';
  updateCompassNeedle(az);
  updateRadarBeam(az);

  // Отправляем команду на ротатор
  const elVal = clampEl(parseInt(document.getElementById('target-el').value) || 0);
  const azVal = Math.round(az) % 360;
  document.getElementById('target-az').value = azVal;
  sendCmd(wCmd(azVal, elVal));
  logLine(`[MAP] Цель: AZ=${azVal}° EL=${elVal}° · ${Math.round(dist)} км`, 'info');
});

// ══════════════════════════════════════════════════════════════
//  ГЕОДЕЗИЧЕСКИЕ ВЫЧИСЛЕНИЯ
// ══════════════════════════════════════════════════════════════
function toRad(d) { return d * Math.PI / 180; }
function toDeg(r) { return r * 180 / Math.PI; }

function calcBearing(lat1, lon1, lat2, lon2) {
  const dLon = toRad(lon2 - lon1);
  const la1 = toRad(lat1), la2 = toRad(lat2);
  const y = Math.sin(dLon) * Math.cos(la2);
  const x = Math.cos(la1)*Math.sin(la2) - Math.sin(la1)*Math.cos(la2)*Math.cos(dLon);
  return (toDeg(Math.atan2(y, x)) + 360) % 360;
}

function calcDistance(lat1, lon1, lat2, lon2) {
  const R = 6371;
  const dLat = toRad(lat2-lat1), dLon = toRad(lon2-lon1);
  const a = Math.sin(dLat/2)**2 + Math.cos(toRad(lat1))*Math.cos(toRad(lat2))*Math.sin(dLon/2)**2;
  return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1-a));
}

function destinationPoint(lat, lon, bearing, distKm) {
  const R = 6371;
  const d = distKm / R;
  const brng = toRad(bearing);
  const la1 = toRad(lat), lo1 = toRad(lon);
  const la2 = Math.asin(Math.sin(la1)*Math.cos(d) + Math.cos(la1)*Math.sin(d)*Math.cos(brng));
  const lo2 = lo1 + Math.atan2(Math.sin(brng)*Math.sin(d)*Math.cos(la1), Math.cos(d)-Math.sin(la1)*Math.sin(la2));
  return { lat: toDeg(la2), lon: toDeg(lo2) };
}

// ══════════════════════════════════════════════════════════════
//  МОЯ ПОЗИЦИЯ
// ══════════════════════════════════════════════════════════════
function setMyPosition(lat, lon) {
  document.getElementById('my-lat').value = lat.toFixed(4);
  document.getElementById('my-lon').value = lon.toFixed(4);
  if (myMarker) map.removeLayer(myMarker);
  myMarker = L.marker([lat, lon], { icon: myIcon }).addTo(map);
  myMarker.bindTooltip('Я', { permanent: true, direction: 'top',
    className: 'my-tooltip',
    offset: [0, -8]
  });
  map.setView([lat, lon], Math.max(map.getZoom(), 4));
  if (targetMarker) {
    const tl = targetMarker.getLatLng();
    drawBeam(lat, lon, tl.lat, tl.lng);
  }
}

function updateMyPosition() {
  const lat = parseFloat(document.getElementById('my-lat').value);
  const lon = parseFloat(document.getElementById('my-lon').value);
  if (!isNaN(lat) && !isNaN(lon)) setMyPosition(lat, lon);
}

function getGPS() {
  if (!navigator.geolocation) { notify('GPS не доступен', true); return; }
  navigator.geolocation.getCurrentPosition(
    p => { setMyPosition(p.coords.latitude, p.coords.longitude); notify('GPS позиция получена'); },
    e => notify('Ошибка GPS: ' + e.message, true)
  );
}

function setMyPosFromMap() {
  pickingMyPos = true;
  map.getContainer().style.cursor = 'crosshair';
  notify('Кликните по карте чтобы установить свою позицию');
}

// Инициализация — Москва по умолчанию
setMyPosition(55.7558, 37.6173);

// ══════════════════════════════════════════════════════════════
//  РАДАР И КОМПАС
// ══════════════════════════════════════════════════════════════
function updateRadarBeam(azDeg) {
  // В радаре 0° = вверх, по часовой
  document.getElementById('radar-beam').style.transform = `rotate(${azDeg}deg)`;

  // Точка цели на радаре
  const el = parseInt(document.getElementById('el-current').textContent) || 0;
  const r = (1 - el / 90) * 44; // % от края
  const rad = toRad(azDeg - 90);
  const x = 50 + r * Math.cos(rad);
  const y = 50 + r * Math.sin(rad);
  const t = document.getElementById('radar-target');
  t.style.display = 'block';
  t.style.left = x + '%';
  t.style.top  = y + '%';
}

function updateCompassNeedle(azDeg) {
  const cx = 35, cy = 35, r = 27;
  const rad = toRad(azDeg - 90);
  const x2 = cx + r * Math.cos(rad);
  const y2 = cy + r * Math.sin(rad);
  const needle = document.getElementById('compass-needle');
  needle.setAttribute('x2', x2.toFixed(1));
  needle.setAttribute('y2', y2.toFixed(1));
}

// ══════════════════════════════════════════════════════════════
//  WEBSOCKET — страницу отдаёт сам ESP32 (или Node-сервер server.js)
//  Протокол совпадает с server.js: {type:goto|stop|rotate|query|raw}
// ══════════════════════════════════════════════════════════════
let ws = null;
let wsUp = false;
let wantConnection = false;
let reconnectTimer = null;
let pollInterval = null;
let rxTimer = null;
let lastRxAt = 0;
let currentAz = 0, currentEl = 0;

function wsUrl() {
  const proto = (location.protocol === 'https:') ? 'wss:' : 'ws:';
  const host = location.hostname;
  let port = location.port;
  if (!port) port = (location.protocol === 'https:') ? '443' : '80';
  // ESP32 отдаёт страницу на 80, а WebSocket держит на 81;
  // Node-сервер (server.js) отдаёт и то и другое на одном порту.
  const wsPort = (port === '80') ? '81' : port;
  return proto + '//' + host + ':' + wsPort + '/ws';
}

function toggleConnect() {
  if (wantConnection) disconnect(); else connect();
}

function connect() {
  wantConnection = true;
  openSocket();
}

function openSocket() {
  if (reconnectTimer) { clearTimeout(reconnectTimer); reconnectTimer = null; }
  try {
    ws = new WebSocket(wsUrl());
  } catch (e) {
    logLine('[ERR] ' + e.message, 'err');
    scheduleReconnect();
    return;
  }
  ws.onopen = () => {
    wsUp = true;
    lastRxAt = Date.now();
    setConnected(true);
    logLine('[SYS] WebSocket: ' + wsUrl(), 'info');
    startPolling();
    sendCmd('S', true);                       // страховка после подключения
    setTimeout(() => sendCmd('C2', true), 300);
  };
  ws.onmessage = (ev) => {
    let msg = null;
    try { msg = JSON.parse(ev.data); } catch (e) { msg = null; }
    if (!msg) { parseResponse(String(ev.data).trim()); return; }
    if (msg.type === 'position') parseResponse('AZ=' + msg.az + ' EL=' + msg.el);
    else if (msg.type === 'raw') { const l = msg.line || msg.msg || msg.data; if (l) parseResponse(String(l).trim()); }
    else if (msg.type === 'serial') setConnected(msg.status === 'connected');
    else if (msg.type === 'error') logLine('[WARN] ' + (msg.message || 'ошибка'), 'err');
  };
  ws.onclose = () => {
    wsUp = false;
    stopPolling();
    setConnected(false);
    logLine('[SYS] WebSocket закрыт', 'info');
    if (wantConnection) scheduleReconnect();
  };
  ws.onerror = () => logLine('[ERR] WebSocket: ошибка соединения', 'err');
}

function scheduleReconnect() {
  if (reconnectTimer) return;
  reconnectTimer = setTimeout(() => { reconnectTimer = null; if (wantConnection) openSocket(); }, 2000);
}

function disconnect() {
  wantConnection = false;
  stopPolling();
  if (reconnectTimer) { clearTimeout(reconnectTimer); reconnectTimer = null; }
  if (ws) {
    try { if (ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({ type: 'raw', cmd: 'S' })); } catch (e) {}
    try { ws.close(); } catch (e) {}
    ws = null;
  }
  wsUp = false;
  setConnected(false);
  logLine('[SYS] Отключено', 'info');
}

function setConnected(on) {
  const dot = document.getElementById('serial-dot');
  const lbl = document.getElementById('serial-label');
  const btn = document.getElementById('btn-connect');
  dot.className = 'status-dot' + (on ? ' connected' : '');
  lbl.textContent = on ? 'ПОДКЛЮЧЁН' : 'НЕ ПОДКЛЮЧЁН';
  btn.textContent = on ? '■ Отключить' : '▶ Подключить';
  btn.className = 'btn btn-connect' + (on ? ' connected' : '');
  document.getElementById('serial-status').textContent =
    on ? ('WebSocket · ' + location.host) : ('Ждём ' + wsUrl());
  if (!on) setRelayIndicators([]);
}

function sendCmd(cmd, silent = false) {
  if (!ws || ws.readyState !== WebSocket.OPEN) {
    if (!silent) logLine('[WARN] Нет соединения', 'err');
    return;
  }
  try {
    ws.send(JSON.stringify({ type: 'raw', cmd: cmd }));
    if (!silent) logLine('[TX] ' + cmd, 'tx');
    onCommandSent(cmd);
  } catch (e) { logLine('[ERR] ' + e.message, 'err'); }
}

function parseResponse(line) {
  if (!line) return;
  logLine('[RX] ' + line, 'rx');
  lastRxAt = Date.now();
  // C2 -> "AZ=123 EL=045"; C -> "+0123"; неизвестная команда -> "?>"
  let m = line.match(/AZ\s*=\s*(\d{1,3})\s*EL\s*=\s*(\d{1,3})/i);
  if (m) { updateCurrentPos(parseInt(m[1], 10), parseInt(m[2], 10)); return; }
  m = line.match(/\+0*(\d{1,3})\s*\+0*(\d{1,3})/);
  if (m) { updateCurrentPos(parseInt(m[1], 10), parseInt(m[2], 10)); return; }
  m = line.match(/^\+0*(\d{1,3})\s*$/);
  if (m) { updateCurrentPos(parseInt(m[1], 10), currentEl); return; }
  if (line.indexOf('?>') !== -1) logLine('[WARN] Прибор не понял команду', 'err');
}

function updateCurrentPos(az, el) {
  currentAz = az; currentEl = el;
  document.getElementById('az-current').textContent = String(az).padStart(3, '0');
  document.getElementById('el-current').textContent = String(el).padStart(2, '0');
  updateRadarBeam(az);
  updateCompassNeedle(az);
  document.getElementById('bearing-display').textContent = az + '°';
  const myLat = parseFloat(document.getElementById('my-lat').value);
  const myLon = parseFloat(document.getElementById('my-lon').value);
  drawAzBeam(myLat, myLon, az);
}

function startPolling() {
  stopPolling();
  pollInterval = setInterval(() => sendCmd('C2', true), 1000);
  rxTimer = setInterval(() => {
    if (!wsUp) return;
    const stale = Date.now() - lastRxAt > 4000;
    document.getElementById('serial-dot').className = 'status-dot' + (stale ? ' error' : ' connected');
    document.getElementById('serial-label').textContent = stale ? 'НЕТ ОТВЕТА' : 'ПОДКЛЮЧЁН';
  }, 1000);
}

function stopPolling() {
  if (pollInterval) { clearInterval(pollInterval); pollInterval = null; }
  if (rxTimer) { clearInterval(rxTimer); rxTimer = null; }
}

function checkSerial() {
  notify('Соединение по сети: ' + wsUrl());
}

// ══════════════════════════════════════════════════════════════
//  УПРАВЛЕНИЕ КНОПКАМИ
// ══════════════════════════════════════════════════════════════
let joyHolds = {};
// A/B — это только имена кнопок на странице; прошивка понимает L (влево) и R (вправо)
const JOY_CMD = { U: 'U', D: 'D', A: 'L', B: 'R' };
const JOY_ID  = { U: 'up', D: 'down', A: 'left', B: 'right' };

function joyPress(dir) {
  const el = document.getElementById('j-' + JOY_ID[dir]);
  if (el) el.classList.add('active');
  const cmd = JOY_CMD[dir];
  sendCmd(cmd);
  clearInterval(joyHolds[dir]);
  // Повтор не чаще 600 мс: в прошивке антидребезг реле 500 мс
  joyHolds[dir] = setInterval(() => sendCmd(cmd, true), 600);
}
function joyRelease(dir) {
  const el = document.getElementById('j-' + JOY_ID[dir]);
  if (el) el.classList.remove('active');
  clearInterval(joyHolds[dir]);
  delete joyHolds[dir];
  sendCmd('S');
}

function sendTarget() {
  const az = clampAz(parseInt(document.getElementById('target-az').value) || 0);
  const el = clampEl(parseInt(document.getElementById('target-el').value) || 0);
  document.getElementById('target-az').value = az;
  document.getElementById('target-el').value = el;
  sendCmd(wCmd(az, el));
  updateCompassNeedle(az);
  updateRadarBeam(az);
  document.getElementById('bearing-display').textContent = az + '°';

  // Рисуем луч в направлении
  const myLat = parseFloat(document.getElementById('my-lat').value);
  const myLon = parseFloat(document.getElementById('my-lon').value);
  drawAzBeam(myLat, myLon, az);
}

function sendStop() { sendCmd('S'); }
function parkAntenna() {
  document.getElementById('target-az').value = 0;
  document.getElementById('target-el').value = 0;
  sendCmd(wCmd(0, 0));
  notify('Парковка антенны → AZ=0° EL=0°');
}

// ══════════════════════════════════════════════════════════════
//  ЛОГ
// ══════════════════════════════════════════════════════════════
function logLine(text, cls='') {
  const area = document.getElementById('log-area');
  const now = new Date();
  const ts = now.toTimeString().slice(0,8);
  const div = document.createElement('div');
  div.className = 'log-line ' + cls;
  div.textContent = ts + ' ' + text;
  area.appendChild(div);
  // Ограничиваем лог 200 строками
  while (area.children.length > 200) area.removeChild(area.firstChild);
  area.scrollTop = area.scrollHeight;
}

// ══════════════════════════════════════════════════════════════
//  УВЕДОМЛЕНИЯ
// ══════════════════════════════════════════════════════════════
let notifTimer = null;
function notify(msg, isError=false) {
  const el = document.getElementById('notif');
  el.textContent = (isError ? '⚠ ' : '✓ ') + msg;
  el.className = 'notif' + (isError ? ' error' : '') + ' show';
  if (notifTimer) clearTimeout(notifTimer);
  notifTimer = setTimeout(() => el.classList.remove('show'), 3000);
}

// ══════════════════════════════════════════════════════════════
//  ЧАСЫ
// ══════════════════════════════════════════════════════════════
function updateClock() {
  const now = new Date();
  document.getElementById('clock').textContent =
    now.toUTCString().slice(17,25) + ' UTC';
}
updateClock();
setInterval(updateClock, 1000);

// ══════════════════════════════════════════════════════════════
//  КЛАВИАТУРНЫЕ SHORTCUTS
// ══════════════════════════════════════════════════════════════
document.addEventListener('keydown', e => {
  if (e.target.tagName === 'INPUT') return;
  switch(e.key) {
    case 'ArrowUp':    e.preventDefault(); joyPress('U'); break;
    case 'ArrowDown':  e.preventDefault(); joyPress('D'); break;
    case 'ArrowLeft':  e.preventDefault(); joyPress('A'); break;
    case 'ArrowRight': e.preventDefault(); joyPress('B'); break;
    case ' ':          e.preventDefault(); sendCmd('S');   break;
    case 'Enter':      sendTarget(); break;
  }
});
document.addEventListener('keyup', e => {
  if (e.target.tagName === 'INPUT') return;
  switch(e.key) {
    case 'ArrowUp':    joyRelease('U'); break;
    case 'ArrowDown':  joyRelease('D'); break;
    case 'ArrowLeft':  joyRelease('A'); break;
    case 'ArrowRight': joyRelease('B'); break;
  }
});

// Инициализация радара
updateCompassNeedle(0);
updateRadarBeam(0);

// Закрытие/уход со страницы: последний шанс погасить приводы (best effort)
window.addEventListener('pagehide', () => {
  try { if (ws && ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify({ type: 'raw', cmd: 'S' })); } catch(e) {}
});
</script>
</body>
</html>)HTML";

const unsigned int INDEX_HTML_LEN = sizeof(INDEX_HTML) - 1;
