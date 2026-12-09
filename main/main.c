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

void app_main(void) {
    uint8_t ri, ci, re, ce;
    int16_t len = 0;

    map_init();
    apply_inflation(CONFIG_INFLATION_DEPTH);

    srand(time(0));
    do {
        ri = rand() % NUMBER_OF_ROWS;
        ci = rand() % ROW_SIZE;
        re = rand() % NUMBER_OF_ROWS;
        ce = rand() % ROW_SIZE;
    } while (is_obstacle(XY_TO_NODE(ci, ri)) || is_obstacle(XY_TO_NODE(ce, re)));

    set_init_num(ci, ri);
    set_end_num(ce, re);
    create_driver();
    setup_driver(driver_L_handle);
    setup_driver(driver_R_handle);
    create_sync_manager();
    set_up_pcnt();
    setup_timers();
    setup_cinc();

    print_path(NULL, 0);

    
    /*
    printf("\n\n\n");
    for (int16_t i = MAP_SIZE - 1; i >= 0; --i)
    {
        printf("%d ", pinf[i]);   
        if (!(i % ROW_SIZE))
            printf("\n");
    }
    set_element(1350, ROBOT);
    printf("\n\n\n");
    print_path(NULL, 0);
    inf_reset();
    apply_inflation(CONFIG_INFLATION_DEPTH);
    printf("\n\n\n");
    for (int16_t i = MAP_SIZE - 1; i >= 0; --i)
    {
        printf("%d ", pinf[i]);   
        if (!(i % ROW_SIZE))
            printf("\n");
    }*/

    /*
    if (create_driver() != ESP_OK) {
        printf("Driver creation failed!\n");
    }

    if (setup_driver(driver_L_handle) == ESP_OK && setup_driver(driver_R_handle) == ESP_OK) {
        printf("OK bajo imamo nesto!\n");
    }
    else
        printf("Vise srece drugi put\n");

    if (create_sync_manager() != ESP_OK) 
        printf("Error creating sync\n");
    
    stepper_driver_dump_register_pwmconf(driver_R_handle);
    stepper_driver_dump_register_chopconf(driver_R_handle);

    set_up_pcnt();
    */

    int16_t pcnt_count = 0;

    while (1)
    {
        //ri = rand() % NUMBER_OF_ROWS;
        //ci = rand() % ROW_SIZE;
        //re = rand() % NUMBER_OF_ROWS;
        //ce = rand() % ROW_SIZE;
        //vTaskDelay(250 / portTICK_PERIOD_MS);
        //set_init_num(ci, ri);
        //set_end_num(ce, re);
        vTaskDelay(1);
        //if (path_find() >= 0)
        //{
            //printf("Found something for now. Start node %d, end node %d\n", XY_TO_NODE(ci, ri), XY_TO_NODE(ce, re));
            //vTaskDelay(5000 / portTICK_PERIOD_MS);
            //path = reconstruct_path(&len);
            //if (path != NULL)
            //{
                //print_path(path, &len);
                //for (--len; len >= 0; --len)
                    //printf("%d\n", path[len]);

                //free(path);
                //path = NULL;

                //ESP_LOGI(TAG, "Odmah pre ponovnog kretanja");
                //if (tmc2208_move_enable(driver_L_handle, &motor_cfg) == ESP_OK) {
                    //vTaskDelay(pdMS_TO_TICKS(1000));
                    //tmc2208_move_steps(driver_L_handle, &motor_cfg, 4400, true, true);
                    //tmc2208_move_steps(driver_L_handle, &motor_cfg, -4400, true, true);
                    //tmc2208_move_sync(&motor_cfg, 4400, -4400, true, true);
                    /*
                    ESP_ERROR_CHECK(pcnt_unit_start(pcnt_unit));
                    translate_mm(100*M_PI, 100*M_PI, false, false);
                    ESP_ERROR_CHECK(pcnt_unit_stop(pcnt_unit));
                    ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit, (int *) &pcnt_count));
                    ESP_LOGI(TAGM, "pcnt count: %d", pcnt_count);
                    ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));
                    */
                   /*
                    if (stepper_driver_read_register_drv_status(driver_L_handle) & ((uint32_t) 1 << 8) ||
                        stepper_driver_read_register_drv_status(driver_R_handle) & ((uint32_t) 1 << 8))
                    {
                        ESP_LOGI(TAGM, "OT active");
                        stop_motors();
                        abort();
                    }
                    else
                        translate_mm(500*M_PI, 500*M_PI, false, false);
                    */
                    //rotate_deg(-90, false, false);
                    //ESP_LOGI(TAG, "MSCNT: %ld", stepper_driver_read_register_mscntd(driver_L_handle));
                    //tmc2208_uniform_sync_move(&motor_cfg, 4400, 4400);
                    //tmc2208_move_steps(driver_L_handle, &motor_cfg, 4400, true, true);
                //}
            //}
        //}
        //else
        //{
            //printf("Too long\n");
        //}
        
    }
}