#include "cinc_util.h"
#include "esp_attr.h"
#include "driver/gpio.h"
#include "timing.h"

#define CINC_GPIO GPIO_NUM_15

void IRAM_ATTR cinc_intr_callback(void) {

  esp_timer_start_once(idle_timer_handle, IDLE_TIME_us);
  gpio_intr_disable(CINC_GPIO);
  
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
  ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_LOWMED | ESP_INTR_FLAG_IRAM));
  ESP_ERROR_CHECK(gpio_isr_handler_add(CINC_GPIO, (gpio_isr_t) cinc_intr_callback, NULL));

  return ESP_OK;
}