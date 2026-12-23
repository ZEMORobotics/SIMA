#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "map.h"
#include "path_finder.h"
#include "inflation_layer.h"
#include "stepper_driver_setup.h"
#include "move.h"
#include "esp_log.h"
#include "path_follow.h"
#include "sensor.h"
#include "timing.h"
#include "cinc_util.h"

#define TAGM "main"

#define PATH_FIND_TEST

void app_main(void) {
    uint8_t ri, ci, re, ce;
    int16_t len = 0;

    map_init();
    apply_inflation(CONFIG_INFLATION_DEPTH);
    
    ci = 2, ri = 1;
    ce = 16, re = 37;

    set_init_num(ci, ri);
    set_end_num(ce, re);
    create_driver();
    setup_driver(driver_L_handle);
    setup_driver(driver_R_handle);
    create_sync_manager();
    set_up_pcnt();
#ifdef PATH_FIND_TEST
    setup_timers();
    setup_cinc();
#endif

    print_path(NULL, 0);
    //vTaskDelay(pdMS_TO_TICKS(5000));

    //translate_mm(50, 50, true, true);
    //rotate_deg(45, true, true);
    //rotate_deg(-180, true, false);
    //rotate_deg(90, false, false);
    //translate_mm(-200, -200, true, true);
    //rotate_deg(-10, false, false);
    //translate_mm(1500, 1500, false, false);

    int16_t pcnt_count = 0;

    while (1)
    {
        vTaskDelay(1);   
    }
}