#ifndef PATH_FOLLOW_H
#define PATH_FOLLOW_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/pulse_cnt.h"

#define DIRECT_LENGTH_MM 50.0
#define DIAG_LENTH_MM 70.711

typedef enum direction {
  NORTH =  40,
  SOUTH = -40,
  EAST  =  -1,
  WEST  =   1,
  NEAST =  39,
  NWEST =  41,
  SEAST = -41,
  SWEST = -39
} direction_t;

typedef struct move_s
{
  int16_t move_length;
  int16_t move_angle;
  int16_t start_node;
  int16_t end_node;
  int16_t dir;
} move_t;

extern move_t *compressed_path;

extern volatile move_t current_move;
extern volatile int16_t current_node;
extern int16_t *path;
extern pcnt_unit_handle_t pcnt_unit;
extern TaskHandle_t follow_path_handle;

esp_err_t set_up_pcnt(void);
esp_err_t create_follow_path_task(void);

#endif // PATH_FOLLOW_H