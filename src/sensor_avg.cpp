#include "sensor_avg.h"

#define AVG_N 10
static float temp_buf[AVG_N], hum_buf[AVG_N];
static int buf_idx = 0, buf_count = 0;
SemaphoreHandle_t xSensorMutex = NULL; // tạo trong setup()

void addSample()
{
  // TODO 1: lấy (take) xSensorMutex
  if (xSemaphoreTake(xSensorMutex, portMAX_DELAY) == pdTRUE)
  {
    // TODO 2: lưu glob_temperature và glob_humidity tại buf_idx, tăng buf_idx quay vòng, tăng buf_count tối đa đến AVG_N
    temp_buf[buf_idx] = glob_temperature;
    hum_buf[buf_idx]  = glob_humidity;
    buf_idx = (buf_idx + 1) % AVG_N;
    if (buf_count < AVG_N)
    {
      buf_count++;
    }

    // TODO 3: trả (give) xSensorMutex
    xSemaphoreGive(xSensorMutex);
  }
}

bool getAverage(float *glob_temperature_avg, float *glob_humidity_avg)
{
  // TODO 4 & 5: trong vùng giữ mutex, kiểm tra buf_count == 0, rồi tính trung bình buf_count mẫu đầu
  if (xSemaphoreTake(xSensorMutex, portMAX_DELAY) == pdTRUE)
  {
    if (buf_count == 0)
    {
      xSemaphoreGive(xSensorMutex);
      return false;
    }

    float glob_temperature_sum = 0.0f, glob_humidity_sum = 0.0f;
    for (int i = 0; i < buf_count; i++)
    {
      glob_temperature_sum += temp_buf[i];
      glob_humidity_sum += hum_buf[i];
    }
    *glob_temperature_avg = glob_temperature_sum / buf_count;
    *glob_humidity_avg = glob_humidity_sum / buf_count;

    xSemaphoreGive(xSensorMutex);
    return true;
  }
  return false;
}

// ========== Exercise 3: Humidity level with 1% hysteresis ==========
static const float H_DRY    = 30.0f;
static const float H_HUMID  = 60.0f;
static const float H_DANGER = 70.0f;
static const float H_HYST   = 1.0f;

enum HumState { HS_OK, HS_DRY, HS_HUMID, HS_DANGER };

static const char *humStateToStr(HumState s)
{
  switch (s)
  {
    case HS_DRY:    return "dry";
    case HS_HUMID:  return "humid";
    case HS_DANGER: return "danger";
    default:        return "ok";
  }
}

const char *humLevel(float glob_humidity)
{
  static bool initialized = false;
  static HumState current = HS_OK;
  HumState next = current;

  if (!initialized)
  {
    if (glob_humidity < H_DRY)          next = HS_DRY;
    else if (glob_humidity >= H_DANGER) next = HS_DANGER;
    else if (glob_humidity >= H_HUMID)  next = HS_HUMID;
    else                    next = HS_OK;
    initialized = true;
    current = next;
    return humStateToStr(current);
  }

  switch (current)
  {
    case HS_DRY:
      if (glob_humidity >= H_DANGER)            next = HS_DANGER;
      else if (glob_humidity >= H_HUMID)        next = HS_HUMID;
      else if (glob_humidity >= H_DRY + H_HYST) next = HS_OK;
      break;

    case HS_OK:
      if (glob_humidity < H_DRY)                next = HS_DRY;
      else if (glob_humidity >= H_DANGER)       next = HS_DANGER;
      else if (glob_humidity >= H_HUMID)        next = HS_HUMID;
      break;

    case HS_HUMID:
      if (glob_humidity >= H_DANGER)              next = HS_DANGER;
      else if (glob_humidity < H_DRY)             next = HS_DRY;
      else if (glob_humidity < H_HUMID - H_HYST)  next = HS_OK;
      break;

    case HS_DANGER:
      if (glob_humidity < H_DRY)                  next = HS_DRY;
      else if (glob_humidity < H_HUMID - H_HYST)  next = HS_OK;
      else if (glob_humidity < H_DANGER - H_HYST) next = HS_HUMID;
      break;
  }

  if (next != current)
  {
    Serial.printf("[HUM] level %s -> %s (%.1f %%)\n",
                  humStateToStr(current), humStateToStr(next), glob_humidity);
    current = next;
  }

  return humStateToStr(current);
}