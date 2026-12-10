// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
// Коммерческое использование запрещено без письменного разрешения авторов.

// =============================================================
// Rotator WebSocket-Serial Bridge
// Usage: node server.js [COM_PORT] [BAUD] [HTTP_PORT]
// Example: node server.js COM3 9600 3000
// =============================================================

const express = require('express');
const http = require('http');
const { WebSocketServer } = require('ws');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');
const path = require('path');

const COM_PORT  = process.argv[2] || 'COM3';
const BAUD_RATE = parseInt(process.argv[3]) || 9600;
const HTTP_PORT = parseInt(process.argv[4]) || 3000;

// ======================== EXPRESS =============================
const app = express();
app.use(express.static(path.join(__dirname, '..', 'web')));

const server = http.createServer(app);

// ======================== WEBSOCKET ==========================
const wss = new WebSocketServer({ server, path: '/ws' });

let serialReady = false;
let port = null;
let parser = null;

// Current state (polled periodically)
let currentAz = 0;
let currentEl = 0;
let pollTimer = null;

// All connected WebSocket clients
function broadcast(data) {
  const msg = JSON.stringify(data);
  wss.clients.forEach(client => {
    if (client.readyState === 1) client.send(msg);
  });
}

// ======================== SERIAL PORT ========================
function openSerial() {
  console.log(`Opening ${COM_PORT} at ${BAUD_RATE} baud...`);

  port = new SerialPort({
    path: COM_PORT,
    baudRate: BAUD_RATE,
    dataBits: 8,
    parity: 'none',
    stopBits: 1,
  });

  parser = port.pipe(new ReadlineParser({ delimiter: '\r\n' }));

  port.on('open', () => {
    console.log(`Serial port ${COM_PORT} opened.`);
    serialReady = true;
    broadcast({ type: 'serial', status: 'connected', port: COM_PORT });
    startPolling();
  });

  parser.on('data', (line) => {
    line = line.trim();
    if (!line) return;

    // Parse GS-232A responses
    // +0xxx  or  AZ=xxx EL=yyy
    if (line.startsWith('+0')) {
      currentAz = parseInt(line.substring(2), 10) || 0;
      broadcast({ type: 'position', az: currentAz, el: currentEl });
    } else if (line.startsWith('AZ=')) {
      const m = line.match(/AZ=(\d+)\s*EL=(\d+)/);
      if (m) {
        currentAz = parseInt(m[1], 10);
        currentEl = parseInt(m[2], 10);
        broadcast({ type: 'position', az: currentAz, el: currentEl });
      }
    } else if (line === '?>') {
      broadcast({ type: 'error', message: 'Unknown command' });
    } else {
      broadcast({ type: 'raw', data: line });
    }
  });

  port.on('error', (err) => {
    console.error('Serial error:', err.message);
    serialReady = false;
    broadcast({ type: 'serial', status: 'error', message: err.message });
  });

  port.on('close', () => {
    console.log('Serial port closed.');
    serialReady = false;
    stopPolling();
    broadcast({ type: 'serial', status: 'disconnected' });
    // Reconnect after 3s
    setTimeout(openSerial, 3000);
  });
}

function sendCommand(cmd) {
  if (!serialReady || !port) return false;
  port.write(cmd + '\r');
  return true;
}

// Poll position every 500ms
function startPolling() {
  stopPolling();
  pollTimer = setInterval(() => {
    sendCommand('C2');
  }, 500);
}

function stopPolling() {
  if (pollTimer) {
    clearInterval(pollTimer);
    pollTimer = null;
  }
}

// ======================== WEBSOCKET HANDLERS =================
wss.on('connection', (ws) => {
  console.log('WebSocket client connected.');
  ws.send(JSON.stringify({
    type: 'serial',
    status: serialReady ? 'connected' : 'disconnected',
    port: COM_PORT
  }));
  // Send current position
  ws.send(JSON.stringify({ type: 'position', az: currentAz, el: currentEl }));

  ws.on('message', (data) => {
    let msg;
    try {
      msg = JSON.parse(data);
    } catch {
      return;
    }

    switch (msg.type) {
      case 'goto':
        // { type: 'goto', az: 180, el: 45 }
        if (msg.az !== undefined && msg.el !== undefined) {
          const az = String(Math.round(msg.az)).padStart(3, '0');
          const el = String(Math.round(msg.el)).padStart(3, '0');
          sendCommand(`W${az} ${el}`);
        } else if (msg.az !== undefined) {
          const az = String(Math.round(msg.az)).padStart(3, '0');
          sendCommand(`M${az}`);
        }
        break;

      case 'stop':
        if (msg.axis === 'az') sendCommand('SA');
        else if (msg.axis === 'el') sendCommand('SE');
        else sendCommand('S');
        break;

      case 'rotate':
        // { type: 'rotate', dir: 'cw'|'ccw'|'up'|'down' }
        const dirMap = { cw: 'R', ccw: 'L', up: 'U', down: 'D' };
        if (dirMap[msg.dir]) sendCommand(dirMap[msg.dir]);
        break;

      case 'query':
        sendCommand('C2');
        break;

      case 'raw':
        // Send raw GS-232A command
        if (msg.cmd) sendCommand(msg.cmd);
        break;
    }
  });

  ws.on('close', () => {
    console.log('WebSocket client disconnected.');
  });
});

// ======================== REST API (fallback) ================
app.get('/api/position', (req, res) => {
  res.json({ az: currentAz, el: currentEl });
});

app.post('/api/goto', express.json(), (req, res) => {
  const { az, el } = req.body;
  if (az !== undefined && el !== undefined) {
    sendCommand(`W${String(Math.round(az)).padStart(3,'0')} ${String(Math.round(el)).padStart(3,'0')}`);
    res.json({ ok: true });
  } else {
    res.status(400).json({ error: 'az and el required' });
  }
});

app.post('/api/stop', (req, res) => {
  sendCommand('S');
  res.json({ ok: true });
});

app.get('/api/ports', async (req, res) => {
  try {
    const ports = await SerialPort.list();
    res.json(ports.map(p => ({ path: p.path, manufacturer: p.manufacturer })));
  } catch (e) {
    res.status(500).json({ error: e.message });
  }
});

// ======================== START ==============================
server.listen(HTTP_PORT, () => {
  console.log(`HTTP server: http://localhost:${HTTP_PORT}`);
  console.log(`WebSocket:   ws://localhost:${HTTP_PORT}/ws`);
  openSerial();
});
