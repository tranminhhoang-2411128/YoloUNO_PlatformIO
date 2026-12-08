#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "temp_humi_monitor.h"
#include "global.h"
#include "mainserver.h"
#include <Adafruit_NeoPixel.h>

#define NEO_PIN 45
#define LED_COUNT 1

// CoreIOT (ThingsBoard) MQTT Configuration
#define MQTT_HOST "app.coreiot.io"
#define MQTT_PORT 1883
#define MQTT_TOKEN "vd6dh1lkbv0ing06yea2"
#define TELEMETRY_TOPIC "v1/devices/me/telemetry"
#define TELEMETRY_INTERVAL_MS 10000UL

void neo_pixel(void *pvParameters)
{
  Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
  strip.begin();
  strip.clear();
  strip.show();

  while (1)
  {
    if (xSemaphoreTake(xBinarySemaphoreNEO, portMAX_DELAY) == pdTRUE)
    {
      strip.setPixelColor(0, led2_state ? strip.Color(255, 0, 0) : 0);
      strip.show();
    }
  }
}

void internet_task(void *pvParameters)
{
  // MQTT client instances live strictly inside internet_task
  WiFiClient espClient;
  PubSubClient mqttClient(espClient);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);

  const unsigned long BACKOFF_MIN_MS = 1000UL;
  const unsigned long BACKOFF_MAX_MS = 30000UL;

  while (1)
  {
    // Block until main_server_task signals WL_CONNECTED
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE)
    {
      if (!isWifiConnected)
      {
        continue;
      }

      Serial.println("[NET] Internet ready, starting CoreIOT MQTT client...");

      unsigned long backoff_ms = BACKOFF_MIN_MS;
      unsigned long last_reconnect_ms = 0;
      unsigned long last_publish_ms = 0;
      bool first_attempt = true;

      while (isWifiConnected)
      {
        // 1. Handle broker connection with non-blocking exponential back-off
        if (!mqttClient.connected())
        {
          unsigned long now = millis();
          if (first_attempt || (now - last_reconnect_ms >= backoff_ms))
          {
            first_attempt = false;
            last_reconnect_ms = now;

            String clientId = "YoloUNO-" + String((uint32_t)ESP.getEfuseMac(), HEX);
            Serial.print("[MQTT] Connecting to CoreIOT... ");

            if (mqttClient.connect(clientId.c_str(), MQTT_TOKEN, NULL))
            {
              Serial.println("Connected!");
              backoff_ms = BACKOFF_MIN_MS;
              last_publish_ms = millis() - TELEMETRY_INTERVAL_MS;
            }
            else
            {
              Serial.print("Failed (rc=");
              Serial.print(mqttClient.state());
              Serial.print("). Retrying in ");
              Serial.print(backoff_ms / 1000);
              Serial.println("s");

              backoff_ms = min(backoff_ms * 2, BACKOFF_MAX_MS);
            }
          }
        }
        else
        {
          // 2. Process incoming MQTT packets / keep-alive
          mqttClient.loop();

          // 3. Publish telemetry every 10 seconds
          unsigned long now = millis();
          if (now - last_publish_ms >= TELEMETRY_INTERVAL_MS)
          {
            last_publish_ms = now;

            float t = 0.0f;
            float h = 0.0f;
            if (!getAverage(&t, &h))
            {
              t = glob_temperature;
              h = glob_humidity;
            }

            const char *t_lvl = "NULL";
            const char *h_lvl = humLevel(h);

            char payload[160];
            snprintf(payload, sizeof(payload),
                     "{\"temperature\":%.2f,\"humidity\":%.2f,\"temp_level\":\"%s\",\"hum_level\":\"%s\"}",
                     t, h, t_lvl, h_lvl);

            if (mqttClient.publish(TELEMETRY_TOPIC, payload))
            {
              Serial.print("[MQTT] Published: ");
              Serial.println(payload);
            }
            else
            {
              Serial.println("[MQTT] Publish failed");
            }
          }
        }

        // Short yield so isWifiConnected = false (BOOT press) is detected within 50ms
        vTaskDelay(pdMS_TO_TICKS(50));
      }

      // isWifiConnected became false -> tear down MQTT and wait on semaphore
      if (mqttClient.connected())
      {
        mqttClient.disconnect();
      }
      Serial.println("[NET] Wi-Fi disconnected (AP mode). MQTT stopped, waiting for semaphore...");
    }
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  // Create all synchronization primitives BEFORE starting tasks
  xSensorMutex = xSemaphoreCreateMutex();
  xBinarySemaphoreNEO = xSemaphoreCreateBinary();
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();

  xTaskCreate(neo_pixel,         "NEO Control",   2048, NULL, 2, NULL);
  xTaskCreate(temp_humi_monitor, "TEMP and HUMI", 4096, NULL, 2, NULL);
  xTaskCreate(main_server_task,  "server",        8192, NULL, 2, NULL);
  xTaskCreate(internet_task,     "internet",      8192, NULL, 1, NULL);
}

void loop(){
  
}