#include "path_follow.h"
#include "path_finder.h"
#include "esp_log.h"
#include "move.h"
#include "stepper_driver_setup.h"

#include "map.h"

#define TAG "path_follow"

#define TASK_STACK_DEPTH 2048

#define DIRECT_LENGTH_MM 50.0
#define DIAG_LENTH_MM 70.711

static int16_t path_len = 0;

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

volatile move_t current_move = {
  .move_angle = 90,
  .move_length = DIRECT_LENGTH_MM
};
volatile int16_t current_node = -1;
int16_t *path = NULL;
pcnt_unit_handle_t pcnt_unit = NULL;
TaskHandle_t follow_path_handle = NULL;

static int16_t get_direction_angle(direction_t dir) {
  switch (dir)
  {
    case NORTH:
      return 90;
    case SOUTH:
      return -90;
    case EAST:
      return 0;
    case WEST:
      return 180;
    case NEAST:
      return 45;
    case NWEST:
      return 135;
    case SEAST:
      return -45;
    case SWEST:
      return -135;
    default:
      return ESP_FAIL;
  }
}

static esp_err_t move_decode(int16_t current_node, int16_t next_node) {

  direction_t next_dir = next_node - current_node;
  int16_t next_angle = get_direction_angle(next_dir) - current_move.move_angle;

  if (next_angle > 180)
    next_angle -= 360;
  else if (next_angle < -180)
    next_angle += 360;

  if (abs(next_dir) == NWEST || abs(next_dir) == NEAST)
    current_move.move_length = DIAG_LENTH_MM;
  else
    current_move.move_length = DIRECT_LENGTH_MM;
  current_move.move_angle = get_direction_angle(next_dir);

  if (next_angle != 0) 
    rotate_deg(next_angle, true, true);
  
  if (next_node == end_node)
    translate_mm(current_move.move_length, current_move.move_length, false, true);
  else if (current_node == init_node)
    translate_mm(current_move.move_length, current_move.move_length, true, false);
  else
    translate_mm(current_move.move_length, current_move.move_length, false, false);    

  return ESP_OK;
}

esp_err_t set_up_pcnt(void) {

  pcnt_unit_config_t pcnt_cfg = {
        .low_limit = SHRT_MIN,
        .high_limit = SHRT_MAX
    };
  ESP_ERROR_CHECK(pcnt_new_unit(&pcnt_cfg, &pcnt_unit));

  pcnt_glitch_filter_config_t filter_config = {
      .max_glitch_ns = 1000,
  };
  ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config));

  pcnt_chan_config_t pcnt_chan_cfg = {
      .edge_gpio_num = GPIO_NUM_3
  };
  pcnt_channel_handle_t pcnt_chan_rmt;
  ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &pcnt_chan_cfg, &pcnt_chan_rmt));

  ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_chan_rmt, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD));

  ESP_LOGI(TAG, "enable pcnt unit");
  ESP_ERROR_CHECK(pcnt_unit_enable(pcnt_unit));
  ESP_LOGI(TAG, "clear pcnt unit");
  ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));

  return ESP_OK;
}

void follow_path_task(void *pvParams) {

  for (; ; ) {
    
    for (--path_len; path_len > 0; --path_len) {
      ESP_LOGI(TAG, "current node = %d", path[path_len]);
      current_node = path[path_len - 1];
      pcnt_unit_start(pcnt_unit);
      move_decode(path[path_len], path[path_len - 1]);
      pcnt_unit_stop(pcnt_unit);
      pcnt_unit_clear_count(pcnt_unit);
    }

    if (!path_len) {
      free(path);
      path = NULL;
      follow_path_handle = NULL;
      vTaskDelete(follow_path_handle);
    }
  }
}

// Prvi put se pravi u tajmeru, a po potrebi unutar taska koji ce
// biti aktiviran semaforom koji daje senzorski ISR
esp_err_t create_follow_path_task(void) {

  if (path_find() >= 0) // U task-u za senzore se postavlja novi init_node = current_node;
    path = reconstruct_path(&path_len);

  print_path(path, &path_len);
    for (int16_t i = path_len-1; i >= 0; --i)
      printf("%d\n", path[i]);

  BaseType_t creation_result;
  creation_result = xTaskCreate(
                              follow_path_task,
                              "follow_path_task",
                              TASK_STACK_DEPTH,
                              NULL,  // Ovo mozda bude problem, nadam se da prolazi
                              2,
                              &follow_path_handle
                              );

  if (creation_result == pdPASS)
    return ESP_OK;
  else
    return ESP_FAIL;
}