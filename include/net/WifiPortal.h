#pragma once
// The setup network ("access point") and its web page. It knows nothing about connection states or
// saved credentials: when the page submits a network it calls onSubmit, and for /status it calls statusJson.
// WifiManager owns it and fills in those three hooks.
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <functional>
#include "../app/app_config.h"
#include "WifiPortalPage.h"

class WifiPortal {
 public:
  // ---- hooks, set by WifiManager ----
  std::function<String(const String& ssid, const String& pass)> onSubmit;   // return "" = accepted, else the error text for the page
  std::function<String()> statusJson;                                      // body of GET /status
  std::function<bool()> busy;                                              // true while a connection test runs (no scanning then)

  bool active() const { return _up; }
  String ip() const { return WiFi.softAPIP().toString(); }
  int stations() const { return _up ? WiFi.softAPgetStationNum() : 0; }     // phones joined to the setup network

  void start() {
    WiFi.mode(WIFI_AP_STA);                         // AP for the phone, STA for scanning and test connections
    const char* pw = strlen(WIFI_AP_PASSWORD) >= 8 ? WIFI_AP_PASSWORD : nullptr;   // shorter = open network
    WiFi.softAP(WIFI_AP_SSID, pw);
    _dns.setErrorReplyCode(DNSReplyCode::NoError);
    _dns.start(53, "*", WiFi.softAPIP());           // every name leads here: the page opens by itself on most phones
    if (!_server) { _server = new WebServer(80); addRoutes(); }
    _server->begin();
    _up = true;
  }

  void stop() {
    if (_server) _server->stop();
    _dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);                            // keeps the station connection
    _up = false;
  }

  void loop() {                                     // call every loop; does nothing while the portal is off
    if (!_up) return;
    _dns.processNextRequest();
    _server->handleClient();
  }

  static String jsonEscape(const String& in) {
    String o;
    o.reserve(in.length() + 8);
    for (size_t i = 0; i < in.length(); i++) {
      char c = in[i];
      if (c == '"' || c == '\\') { o += '\\'; o += c; }
      else if ((uint8_t)c < 0x20) o += ' ';
      else o += c;
    }
    return o;
  }

 private:
  bool _up = false;
  WebServer* _server = nullptr;
  DNSServer _dns;

  void sendJson(const String& body) {
    _server->sendHeader("Cache-Control", "no-store");
    _server->send(200, "application/json", body);
  }

  void addRoutes() {
    _server->on("/", HTTP_GET, [this]() { _server->send_P(200, "text/html", wifiPortalPage()); });
    _server->on("/scan", HTTP_GET, [this]() { handleScan(); });
    _server->on("/save", HTTP_POST, [this]() { handleSave(); });
    _server->on("/status", HTTP_GET, [this]() { sendJson(statusJson ? statusJson() : String("{}")); });
    _server->onNotFound([this]() {                  // phones probe odd URLs to detect a login page: send them to ours
      _server->sendHeader("Location", String("http://") + ip() + "/");
      _server->send(302, "text/plain", "");
    });
  }

  // The scan runs in the background: the page asks again until "scanning" is false.
  void handleScan() {
    if (busy && busy()) { sendJson("{\"scanning\":false,\"list\":[]}"); return; }   // do not disturb a connection test
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_FAILED) { WiFi.scanNetworks(true); n = WIFI_SCAN_RUNNING; }
    if (n == WIFI_SCAN_RUNNING) { sendJson("{\"scanning\":true,\"list\":[]}"); return; }

    String out = "{\"scanning\":false,\"list\":[";
    bool first = true;
    for (int i = 0; i < n; i++) {
      if (WiFi.SSID(i).length() == 0) continue;     // hidden networks
      if (!first) out += ',';
      first = false;
      out += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
             ",\"open\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
    }
    out += "]}";
    WiFi.scanDelete();
    sendJson(out);
  }

  void handleSave() {
    String ssid = _server->arg("ssid"), pass = _server->arg("pass");
    if (ssid.length() < 1 || ssid.length() > 32) { _server->send(400, "text/plain", "The network name must be 1 to 32 characters."); return; }
    if (pass.length() != 0 && (pass.length() < 8 || pass.length() > 63)) { _server->send(400, "text/plain", "The password must be 8 to 63 characters."); return; }
    String err = onSubmit ? onSubmit(ssid, pass) : String("Not ready.");
    if (err.length()) { _server->send(409, "text/plain", err); return; }
    _server->send(200, "application/json", "{\"ok\":true}");
  }
};
