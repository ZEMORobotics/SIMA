#ifndef PATH_FOLLOW_H
#define PATH_FOLLOW_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/pulse_cnt.h"

typedef struct move_s
{
  int16_t move_length;
  int16_t move_angle;
} move_t;

extern volatile move_t current_move;
extern volatile int16_t current_node;
extern int16_t *path;
extern pcnt_unit_handle_t pcnt_unit;
extern TaskHandle_t follow_path_handle;

esp_err_t set_up_pcnt(void);
esp_err_t create_follow_path_task(void);

#endif // PATH_FOLLOW_H