#include "comm.h"
#include "secrets.h"

#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>

namespace
{
    constexpr int AP_CHANNEL = 6;

    AsyncWebServer server(80);
    AsyncWebSocket ws("/ws");

    ControlState control = {};
    uint32_t activeClient = 0; // only the newest connection may control
    uint32_t maxRxGap = 0;
    portMUX_TYPE controlMux = portMUX_INITIALIZER_UNLOCKED;

    void countBad()
    {
        portENTER_CRITICAL(&controlMux);
        control.rxBad++;
        portEXIT_CRITICAL(&controlMux);
    }

    // frame: "seq,throttle,roll,pitch,yaw,arm"
    void handleFrame(uint32_t clientId, const uint8_t *data, size_t len)
    {
        char buf[64];
        if (clientId != activeClient || len >= sizeof(buf))
            return countBad();
        memcpy(buf, data, len);
        buf[len] = '\0';

        unsigned long seq;
        int thr, roll, pitch, yaw, arm;
        if (sscanf(buf, "%lu,%d,%d,%d,%d,%d", &seq, &thr, &roll, &pitch, &yaw, &arm) != 6 ||
            thr < 0 || thr > 1000 || abs(roll) > 500 || abs(pitch) > 500 || abs(yaw) > 500 ||
            (arm != 0 && arm != 1))
            return countBad();

        portENTER_CRITICAL(&controlMux);
        if (control.valid && seq <= control.seq)
        {
            control.rxBad++;
        }
        else
        {
            uint32_t now = millis();
            if (control.valid && now - control.lastRxMs > maxRxGap)
                maxRxGap = now - control.lastRxMs;
            control.seq = seq;
            control.throttle = thr;
            control.roll = roll;
            control.pitch = pitch;
            control.yaw = yaw;
            control.arm = arm;
            control.valid = true;
            control.lastRxMs = now;
            control.rxOk++;
        }
        portEXIT_CRITICAL(&controlMux);
    }

    void invalidate()
    {
        portENTER_CRITICAL(&controlMux);
        control.valid = false;
        control.arm = false;
        control.throttle = 0;
        portEXIT_CRITICAL(&controlMux);
    }

    void onWsEvent(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type,
                   void *arg, uint8_t *data, size_t len)
    {
        if (type == WS_EVT_CONNECT)
        {
            activeClient = client->id();
            invalidate(); // new client starts its own sequence
            Serial.printf("WS client %u connected\n", (unsigned)client->id());
        }
        else if (type == WS_EVT_DISCONNECT)
        {
            if (client->id() == activeClient)
                invalidate(); // immediate failsafe
            Serial.printf("WS client %u disconnected\n", (unsigned)client->id());
        }
        else if (type == WS_EVT_DATA)
        {
            AwsFrameInfo *info = static_cast<AwsFrameInfo *>(arg);
            if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
                handleFrame(client->id(), data, len);
            else
                countBad();
        }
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
    if (LittleFS.begin())
        server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html").setCacheControl("no-cache");
    else
        Serial.println("LittleFS mount failed (run: pio run -t uploadfs)");
    server.begin();

    Serial.print("AP ready, IP: ");
    Serial.println(WiFi.softAPIP());
}

uint32_t commTakeMaxRxGap()
{
    portENTER_CRITICAL(&controlMux);
    uint32_t gap = maxRxGap;
    maxRxGap = 0;
    portEXIT_CRITICAL(&controlMux);
    return gap;
}

void commUpdate()
{
    ws.cleanupClients();
}

ControlState commGetControl()
{
    portENTER_CRITICAL(&controlMux);
    ControlState c = control;
    portEXIT_CRITICAL(&controlMux);
    return c;
}