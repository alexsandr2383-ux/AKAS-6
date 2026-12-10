// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Кошевой А. Н. (UB6A) — идея, конструкция; Скляров А. М. (UD6ANF) — разработка
// Коммерческое использование запрещено без письменного разрешения авторов.

// ============================================================================
//  Минимальный WebSocket-сервер (RFC 6455, только текстовые кадры)
//  Без внешних библиотек: Wi-Fi + mbedtls (уже есть в ESP32)
//  Поддерживает до WS_MAX_CLIENTS клиентов, пинг/понг, закрытие.
// ============================================================================
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <mbedtls/sha1.h>
#include <mbedtls/base64.h>

#ifndef WS_MAX_CLIENTS
#define WS_MAX_CLIENTS 4
#endif

class WsServer {
public:
  using TextHandler  = void (*)(uint8_t idx, const String& msg);
  using EventHandler = void (*)(uint8_t idx, bool connected);

  explicit WsServer(uint16_t port = 81) : port_(port) {}

  void begin() {
    srv_.begin();
    srv_.setNoDelay(true);
    Serial.printf("[WS] WebSocket на порту %u\n", port_);
  }

  void onText(TextHandler h)  { text_ = h; }
  void onEvent(EventHandler h) { ev_ = h; }

  void loop() {
    WiFiClient fresh = srv_.available();
    if (fresh) accept(fresh);

    for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
      if (!cli_[i]) continue;
      if (!cli_[i].connected()) { closeClient(i); continue; }
      while (cli_[i].available()) {
        int b = cli_[i].read();
        if (b < 0) break;
        rx_[i] += (char)b;
        if (rx_[i].length() > 8192) {          // защита от мусора
          rx_[i] = "";
          closeClient(i);
          break;
        }
      }
      parse(i);
    }
  }

  void sendAll(const String& s) {
    for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++)
      if (cli_[i]) send(i, s);
  }

  void send(uint8_t i, const String& s) {
    if (cli_[i]) frame(i, 0x1, s.c_str(), s.length());
  }

  int count() {
    int n = 0;
    for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) if (cli_[i]) n++;
    return n;
  }

private:
  WiFiServer srv_;
  WiFiClient cli_[WS_MAX_CLIENTS];
  String     rx_[WS_MAX_CLIENTS];
  uint16_t   port_;
  TextHandler  text_ = nullptr;
  EventHandler ev_   = nullptr;

  static String acceptKey(const String& key) {
    static const char* GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    String src = key + GUID;
    unsigned char digest[20];
    mbedtls_sha1((const unsigned char*)src.c_str(), src.length(), digest);
    unsigned char b64[64];
    size_t n = 0;
    mbedtls_base64_encode(b64, sizeof(b64), &n, digest, 20);
    return String((char*)b64, n);
  }

  void accept(WiFiClient c) {
    c.setTimeout(1);
    String req;
    uint32_t t0 = millis();
    while (millis() - t0 < 1500) {
      while (c.available()) req += (char)c.read();
      if (req.indexOf("\r\n\r\n") >= 0) break;
      delay(2);
    }
    int k = req.indexOf("Sec-WebSocket-Key:");
    if (k < 0) { c.stop(); return; }
    int e = req.indexOf("\r\n", k);
    String key = req.substring(k + 18, e);
    key.trim();
    if (!key.length()) { c.stop(); return; }

    c.print("HTTP/1.1 101 Switching Protocols\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            "Sec-WebSocket-Accept: " + acceptKey(key) + "\r\n\r\n");

    int slot = -1;
    for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++)
      if (!cli_[i]) { slot = i; break; }
    if (slot < 0) { c.stop(); return; }

    cli_[slot] = c;
    int body = req.indexOf("\r\n\r\n") + 4;
    // если клиент успел прислать кадр вместе с рукопожатием — не теряем его
    rx_[slot] = (body > 0 && body < (int)req.length()) ? req.substring(body) : "";
    Serial.printf("[WS] клиент %d подключился\n", slot);
    if (ev_) ev_((uint8_t)slot, true);
  }

  void closeClient(uint8_t i) {
    if (!cli_[i]) return;
    frame(i, 0x8, nullptr, 0);
    cli_[i].stop();
    cli_[i] = WiFiClient();
    rx_[i]  = "";
    Serial.printf("[WS] клиент %u отключился\n", i);
    if (ev_) ev_(i, false);
  }

  void frame(uint8_t i, uint8_t op, const char* data, size_t n) {
    uint8_t hdr[10];
    size_t  h = 0;
    hdr[h++] = 0x80 | op;
    if (n < 126) {
      hdr[h++] = (uint8_t)n;
    } else if (n < 65536) {
      hdr[h++] = 126;
      hdr[h++] = (uint8_t)(n >> 8);
      hdr[h++] = (uint8_t)(n & 0xFF);
    } else {
      hdr[h++] = 127;
      for (int k = 7; k >= 0; k--) hdr[h++] = (uint8_t)((n >> (8 * k)) & 0xFF);
    }
    cli_[i].write(hdr, h);
    if (n && data) cli_[i].write((const uint8_t*)data, n);
  }

  void parse(uint8_t i) {
    while (true) {
      String& b = rx_[i];
      if (b.length() < 2) return;

      uint8_t  b0     = (uint8_t)b[0];
      uint8_t  b1     = (uint8_t)b[1];
      uint8_t  op     = b0 & 0x0F;
      bool     masked = (b1 & 0x80) != 0;
      uint32_t len    = b1 & 0x7F;
      uint32_t off    = 2;

      if (len == 126) {
        if (b.length() < 4) return;
        len = ((uint32_t)(uint8_t)b[2] << 8) | (uint8_t)b[3];
        off = 4;
      } else if (len == 127) {
        if (b.length() < 10) return;
        len = 0;
        for (int k = 2; k < 10; k++) len = (len << 8) | (uint8_t)b[k];
        off = 10;
      }

      uint8_t mask[4] = {0, 0, 0, 0};
      if (masked) {
        if (b.length() < off + 4) return;
        for (int k = 0; k < 4; k++) mask[k] = (uint8_t)b[off + k];
        off += 4;
      }
      if (b.length() < off + len) return;

      String payload;
      payload.reserve(len);
      for (uint32_t k = 0; k < len; k++)
        payload += (char)((uint8_t)b[off + k] ^ (masked ? mask[k & 3] : 0));

      b.remove(0, off + len);

      if (op == 0x8) { closeClient(i); return; }          // close
      if (op == 0x9) { frame(i, 0xA, payload.c_str(), payload.length()); continue; }  // ping→pong
      if (op == 0x1 || op == 0x0) {                       // text / continuation
        if (text_ && payload.length()) text_(i, payload);
      }
    }
  }
};
