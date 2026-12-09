#include "timing.h"
#include "move.h"
#include "path_follow.h"
#include "sensor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"

#define TAG "timing"

esp_timer_handle_t idle_timer_handle = NULL;
esp_timer_handle_t active_timer_handle = NULL;

// Ako ovo ne prodje, pravi callback task-ove

void IRAM_ATTR idle_timer_callback(void *args) {
  ESP_LOGI(TAG, "idle");
  esp_timer_stop(idle_timer_handle);
  esp_timer_start_once(active_timer_handle, ACTIVE_TIME_us);
  create_follow_path_task();
  create_sensors_task();
  esp_timer_delete(idle_timer_handle);
}

void IRAM_ATTR active_timer_callback(void *args) {
  ESP_LOGI(TAG, "active");
  esp_timer_stop(active_timer_handle);
  stop_motors();
  gpio_intr_disable(SENSOR_R_GPIO);
  gpio_intr_disable(SENSOR_L_GPIO);
  vTaskDelete(sensors_task_handle);
  if (follow_path_handle != NULL)
    vTaskDelete(follow_path_handle);
  pcnt_unit_stop(pcnt_unit);
  esp_timer_delete(active_timer_handle);
}

esp_err_t setup_timers(void) {
  esp_timer_create_args_t idle_timer_args = {
    .arg = NULL,
    .callback = idle_timer_callback,
    .dispatch_method = ESP_TIMER_TASK,
    .name = "idle_timer"
  };

  esp_timer_create_args_t active_timer_args = {
    .arg = NULL,
    .callback = active_timer_callback,
    .dispatch_method = ESP_TIMER_TASK,
    .name = "active_timer"
  };

  ESP_ERROR_CHECK(esp_timer_create(&idle_timer_args, &idle_timer_handle));
  ESP_ERROR_CHECK(esp_timer_create(&active_timer_args, &active_timer_handle));

  return ESP_OK;
}