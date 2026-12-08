#ifndef CINC_UTIL_H
#define CINC_UTIL_H

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern TaskHandle_t cinc_task_handle;

esp_err_t setup_cinc(void);

#endif // CINC_UTIL_H