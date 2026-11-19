#ifndef SENSOR_H
#define SENSOR_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#define SENSOR_R_GPIO GPIO_NUM_23
#define SENSOR_L_GPIO GPIO_NUM_24

extern TaskHandle_t sensors_task_handle;

esp_err_t setup_sensors(void);
esp_err_t create_sensors_task(void);

#endif // SENSOR_H