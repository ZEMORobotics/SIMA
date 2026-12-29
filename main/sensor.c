#include "map.h"
#include "inflation_layer.h"
#include "path_finder.h"
#include "path_follow.h"
#include "move.h"
#include "sensor.h"
#include "esp_intr_alloc.h"

#define TASK_STACK_DEPTH 2048

TaskHandle_t sensors_task_handle;
volatile SemaphoreHandle_t sensors_fired_sema = NULL;

void IRAM_ATTR sensor_intr_callback(void) {
  BaseType_t sensors_task_woken = pdFAIL;

  xSemaphoreGiveFromISR(sensors_fired_sema, &sensors_task_woken);

  if (sensors_task_woken == pdPASS)
    portYIELD_FROM_ISR();
}

void sensors_task(void *pvParams) {
  int steps_traveled = 0;

  for (; ; ) {

    if (xSemaphoreTake(sensors_fired_sema, portMAX_DELAY)) {
      stop_motors();
      pcnt_unit_stop(pcnt_unit);
      vTaskDelete(follow_path_handle);

      pcnt_unit_get_count(pcnt_unit, &steps_traveled);
      pcnt_unit_clear_count(pcnt_unit);

      if (abs(current_move.dir) == NWEST || abs(current_move.dir) == NEAST)
        current_node = current_move.start_node + (roundf(steps_traveled / MM_TO_STEPS(DIAG_LENTH_MM)) * current_move.dir);
      else
        current_node = current_move.start_node + (roundf(steps_traveled / MM_TO_STEPS(DIRECT_LENGTH_MM)) * current_move.dir);
      tmc2208_move_sync(&motor_cfg, -steps_traveled, -steps_traveled, false, false);

      inf_reset();
      set_element(current_node, ROBOT);
      apply_inflation(CONFIG_INFLATION_DEPTH);

      init_node = pmap[current_node].prev;
      create_follow_path_task();
      portYIELD();
    }
  }

}

esp_err_t setup_sensors(void) {
  gpio_config_t sensor_cfg = {
    .pin_bit_mask = (uint64_t) ((uint64_t) 1 << SENSOR_R_GPIO) | ((uint64_t) 1 << SENSOR_L_GPIO),
    .mode = GPIO_MODE_INPUT,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .intr_type = GPIO_INTR_POSEDGE
  };

  ESP_ERROR_CHECK(gpio_config(&sensor_cfg));
  ESP_ERROR_CHECK(gpio_intr_enable(SENSOR_L_GPIO));
  ESP_ERROR_CHECK(gpio_intr_enable(SENSOR_R_GPIO));
  ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_LOWMED | ESP_INTR_FLAG_EDGE | ESP_INTR_FLAG_IRAM));
  ESP_ERROR_CHECK(gpio_isr_handler_add(SENSOR_L_GPIO, (gpio_isr_t) sensor_intr_callback, NULL));
  ESP_ERROR_CHECK(gpio_isr_handler_add(SENSOR_R_GPIO, (gpio_isr_t) sensor_intr_callback, NULL));

  return ESP_OK;
}

esp_err_t create_sensors_task(void) {
  sensors_fired_sema = xSemaphoreCreateBinary();
  setup_sensors();

  BaseType_t creation_result;
  creation_result = xTaskCreate(
                              sensors_task,
                              "sensors_task",
                              TASK_STACK_DEPTH,
                              NULL,
                              3,
                              &sensors_task_handle
                              );

  if (creation_result == pdPASS)
    return ESP_OK;
  else
    return ESP_FAIL;
}

