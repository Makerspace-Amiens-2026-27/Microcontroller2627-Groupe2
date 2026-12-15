#include <WiFi.h>
#include "web.h"
#include "config.h"

Web::Web(const WebConfig& config) : config(config) {}

void Web::begin() {
    WiFi.softAP(config.ssid, config.password);
    Serial.print("Accessing point ready: ");
    Serial.println(WiFi.softAPIP());
    server.on("/", [this]() { handleRoot(); });
    server.begin();
}

void Web::handleRoot() {
    server.send(200, "text/html", PAGE);
}

void Web::update() {
    server.handleClient();
}
