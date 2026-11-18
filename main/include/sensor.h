#ifndef SENSOR_H
#define SENSOR_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

extern TaskHandle_t sensors_task_handle;

esp_err_t setup_sensors(void);
esp_err_t create_sensors_task(void);

#endif // SENSOR_H