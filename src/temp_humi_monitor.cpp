#include "temp_humi_monitor.h"

DHT20 dht20;
LiquidCrystal_I2C lcd(33, 16, 2);

void temp_humi_monitor(void *pvParameters)
{
  Wire.begin(11, 12);
  dht20.begin();

  int sample_no = 0;
  while (1)
  {
    dht20.read();
    float temperature = dht20.getTemperature();
    float humidity = dht20.getHumidity();

    // Skip invalid reads so -1 is not pushed into the moving average
    if (isnan(temperature) || isnan(humidity))
    {
      Serial.println("Failed to read from DHT sensor!");
      vTaskDelay(pdMS_TO_TICKS(2000));
      continue;
    }

    // Update global variables for temperature and humidity
    glob_temperature = temperature;
    glob_humidity = humidity;

    addSample();

    float t_avg = 0.0f, h_avg = 0.0f;
    if (getAverage(&t_avg, &h_avg))
    {
      sample_no++;
      Serial.printf("[#%02d] Raw: T=%.2f C, H=%.2f %% | Avg(10): T=%.2f C, H=%.2f %%\n",
                    sample_no, glob_temperature, glob_humidity, t_avg, h_avg);
    }

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}