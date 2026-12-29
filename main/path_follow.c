#include "path_follow.h"
#include "path_finder.h"
#include "esp_log.h"
#include "move.h"
#include "stepper_driver_setup.h"

#include "map.h"

#define TAG "path_follow"
#define DEBUG

#define TASK_STACK_DEPTH 2048

static int16_t path_len = 0;
static int16_t cpath_len = 0;
move_t *compressed_path = NULL;

volatile move_t current_move = {
  .move_angle = 90,
  .move_length = DIRECT_LENGTH_MM
};
volatile int16_t current_node;
int16_t *path = NULL;
pcnt_unit_handle_t pcnt_unit = NULL;
TaskHandle_t follow_path_handle = NULL;

volatile int16_t prev_angle;

static int16_t get_direction_angle(int16_t dir) {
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

static int16_t normalize_dir(int16_t dir) {
  if (dir > 0) {
    if (!(dir % NORTH))
      return NORTH;
    else if (!(dir % NEAST))
      return NEAST;
    else if (!(dir % NWEST))
      return NWEST;
    else if (!(dir % WEST))
      return WEST;
    else
      return ESP_FAIL;
  } else {
    if (!(dir % SOUTH))
      return SOUTH;
    else if (!(dir % SEAST))
      return SEAST;
    else if (!(dir % SWEST))
      return SWEST;
    else if (!(dir % EAST))
      return EAST;
    else
      return ESP_FAIL;
  }
}

static esp_err_t move_decode(move_t *current_move) {
  int16_t node_diff = current_move->end_node - current_move->start_node;
  int16_t next_dir = normalize_dir(node_diff);
  current_move->dir = next_dir;
  int16_t next_angle = get_direction_angle(next_dir) - prev_angle;

  if (next_angle > 180)
    next_angle -= 360;
  else if (next_angle < -180)
    next_angle += 360;

  if (abs(next_dir) == NWEST || abs(next_dir) == NEAST)
    current_move->move_length = roundf((node_diff / next_dir) * DIAG_LENTH_MM);
  else
    current_move->move_length = roundf((node_diff / next_dir) * DIRECT_LENGTH_MM);
  printf("next_angle: %d, next_dir: %d, node_diff: %d, move_len: %d, cur_ma: %d\n", next_angle, next_dir, node_diff, current_move->move_length, prev_angle);

  if (next_angle != 0) 
    rotate_deg(next_angle, true, true);
  
  prev_angle = get_direction_angle(next_dir);
  if (current_move->end_node == end_node)
    translate_mm(current_move->move_length, current_move->move_length, false, true);
  else if (current_move->start_node == init_node)
    translate_mm(current_move->move_length, current_move->move_length, true, false);
  else
    translate_mm(current_move->move_length, current_move->move_length, false, false);    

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
  int16_t i = 0;
  for (; ; ) {
    
    for (i = 0; i <= cpath_len; ++i) {
      ESP_LOGI(TAG, "current node = %d", compressed_path[i].start_node);
      current_node = compressed_path[i].start_node;
      current_move = compressed_path[i];
      pcnt_unit_start(pcnt_unit);
      move_decode(&compressed_path[i]);
      pcnt_unit_stop(pcnt_unit);
      pcnt_unit_clear_count(pcnt_unit);
    }

    if (!path_len || i >= cpath_len) {
      stop_motors();
      free(path);
      free(compressed_path);
      compressed_path = NULL;
      path = NULL;
      follow_path_handle = NULL;
      vTaskDelete(follow_path_handle);
    }
  }
}

static move_t *compress_path(int16_t *path) {
  move_t *tmp = (move_t *) malloc(sizeof(move_t));
  int16_t i = path_len - 1;
  int16_t diff = 0;

  tmp[cpath_len].start_node = path[i];

  while (i > 0) {
    diff = path[i - 1] - path[i];
    do
    {
      --i;
    } while ((path[i - 1] - path[i]) == diff && i > 0);
    
    tmp[cpath_len].end_node = path[i];
    
    if (i > 0) {
      cpath_len++;
      tmp = (move_t *) realloc(tmp, (cpath_len + 1) * sizeof(move_t)); // mozda dodati error handling
      tmp[cpath_len].start_node = path[i];
    }
  }

  return tmp;
}

// Prvi put se pravi u tajmeru, a po potrebi unutar taska koji ce
// biti aktiviran semaforom koji daje senzorski ISR
esp_err_t create_follow_path_task(void) {
  if (path_find() >= 0) // U task-u za senzore se postavlja novi init_node = current_node;
    path = reconstruct_path(&path_len);

  compressed_path = compress_path(path);
  if (compressed_path == NULL)
    ESP_LOGE(TAG, "Error compressing path");

  compressed_path[0].move_angle = 90;
  compressed_path[0].move_length = DIRECT_LENGTH_MM;
  prev_angle = 90; 

#ifdef DEBUG
  for (int i = 0; i <= cpath_len; i++)
    printf("%d %d\n", compressed_path[i].start_node, compressed_path[i].end_node);
  print_path(path, &path_len);
    for (int16_t i = path_len-1; i >= 0; --i)
      printf("%d\n", path[i]);
#endif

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