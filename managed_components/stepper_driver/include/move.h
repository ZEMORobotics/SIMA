#ifndef MOVE_H
#define MOVE_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "move_util.h"

#define MM_TO_STEPS(x) ((int32_t) roundf(x / ((WHEEL_CIR) / STEPS_PER_REV)) * MICRO_PER_STEP)
#define STEPS_TO_MM(x) ((float) ((x * WHEEL_CIR) / (MICRO_PER_STEP * STEPS_PER_REV)))

extern TaskHandle_t motors_task_handle;

esp_err_t translate_mm(int16_t motor_l_mm, int16_t motor_r_mm, bool accel, bool decel);
esp_err_t rotate_deg(double deg, bool accel, bool decel);
esp_err_t stop_motors(void);

#endif // MOVE_H