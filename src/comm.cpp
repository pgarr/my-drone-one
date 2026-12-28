#include "comm.h"
#include "secrets.h"

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

namespace
{
    constexpr int AP_CHANNEL = 6;

    AsyncWebServer server(80);
    AsyncWebSocket ws("/ws");

    void onWsEvent(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type,
                   void *, uint8_t *, size_t)
    {
        if (type == WS_EVT_CONNECT)
            Serial.printf("WS client %u connected\n", (unsigned)client->id());
        else if (type == WS_EVT_DISCONNECT)
            Serial.printf("WS client %u disconnected\n", (unsigned)client->id());
    }
}

void commBegin()
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    // last argument: max 1 connected station (only the pilot)
    if (!WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, 1))
    {
        Serial.println("AP start failed");
        return;
    }
    WiFi.setSleep(false);

    ws.onEvent(onWsEvent);
    server.addHandler(&ws);
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(200, "text/plain", "my-drone-one OK"); });
    server.begin();

    Serial.print("AP ready, IP: ");
    Serial.println(WiFi.softAPIP());
}

void commUpdate()
{
    ws.cleanupClients();
}