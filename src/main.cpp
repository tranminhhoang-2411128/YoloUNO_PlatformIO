#include <Arduino.h>
#include "temp_humi_monitor.h"
#include "global.h"
#include "mainserver.h"
#include <Adafruit_NeoPixel.h>

#define NEO_PIN 45
#define LED_COUNT 1

void neo_pixel(void *pvParameters){

    Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
    strip.begin();
    strip.clear();
    strip.show();

    while(1) {                          
        if (xSemaphoreTake(xBinarySemaphoreNEO, portMAX_DELAY) == pdTRUE){
            strip.setPixelColor(0, led2_state ? strip.Color(255, 0, 0) : 0);
            strip.show();          
        }
    }
}  

void internet_task(void *pvParameters)
{
  while (1)
  {
    // Bị chặn ở đây đến khi main_server_task
    // gọi xSemaphoreGive()
    if (xSemaphoreTake(xBinarySemaphoreInternet,
                       portMAX_DELAY) == pdTRUE)
    {
      Serial.println("[NET] Internet ready");
      // kết nối CoreIOT (MQTT), NTP ...
    }
  }
}

Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  // put your setup code here, to run once for task creation
  //xTaskCreate(led_blinky, "LED Control", 2048, NULL, 2, NULL);
  xBinarySemaphoreNEO = xSemaphoreCreateBinary();
  xTaskCreate(neo_pixel, "NEO Control", 2048, NULL, 2, NULL);
  //xTaskCreate(temp_humi_monitor, "TEMP and HUMI", 2048, NULL, 2, NULL);
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();

  xTaskCreate(main_server_task, "server",   8192, NULL, 2, NULL);
  xTaskCreate(internet_task,    "internet", 4096, NULL, 1, NULL);


}

void loop() {

}