#include "cinc_util.h"
#include "esp_log.h"
#include "esp_attr.h"
#include "driver/gpio.h"
#include "timing.h"
#include "freertos/semphr.h"

#define TAG "cinc"

#define CINC_GPIO GPIO_NUM_15
#define TASK_STACK_DEPTH 2048

TaskHandle_t cinc_task_handle = NULL;
static SemaphoreHandle_t cinc_sema = NULL;

void IRAM_ATTR cinc_intr_callback(void) {
  BaseType_t cinc_task_woken = pdFAIL;

  xSemaphoreGiveFromISR(cinc_sema, &cinc_task_woken);

  if (cinc_task_woken == pdPASS)
    portYIELD_FROM_ISR();
}

static void cinc_task(void *pvParam) {

  for (;;) {
    if (xSemaphoreTake(cinc_sema, portMAX_DELAY)) {
      esp_timer_start_once(idle_timer_handle, IDLE_TIME_us);
      gpio_intr_disable(CINC_GPIO);
      gpio_isr_handler_remove(CINC_GPIO);
      gpio_uninstall_isr_service();
      cinc_task_handle = NULL;
      vTaskDelete(cinc_task_handle);
    }
  }
}

esp_err_t create_cinc_task(void) {
  cinc_sema = xSemaphoreCreateBinary();

  BaseType_t creation_result;
  creation_result = xTaskCreate(
                              cinc_task,
                              "cinc_task",
                              TASK_STACK_DEPTH,
                              NULL,
                              3,
                              &cinc_task_handle
                              );

  if (creation_result == pdPASS)
    return ESP_OK;
  else
    return ESP_FAIL;
}

esp_err_t setup_cinc(void) {

  gpio_config_t cinc_cfg = {
    .pin_bit_mask = ((uint64_t) 1 << CINC_GPIO),
    .mode = GPIO_MODE_INPUT,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .intr_type = GPIO_INTR_LOW_LEVEL
  };  

  ESP_ERROR_CHECK(gpio_config(&cinc_cfg));
  ESP_ERROR_CHECK(gpio_intr_enable(CINC_GPIO));
  ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_LOWMED));
  ESP_ERROR_CHECK(gpio_isr_handler_add(CINC_GPIO, (gpio_isr_t) cinc_intr_callback, NULL));
  ESP_ERROR_CHECK(create_cinc_task());

  return ESP_OK;
}