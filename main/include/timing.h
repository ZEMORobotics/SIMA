#ifndef TIMING_H
#define TIMING_H

#include "esp_err.h"
#include "esp_timer.h"

#define IDLE_TIME_us 85000000
#define ACTIVE_TIME_us 14500000

extern esp_timer_handle_t idle_timer_handle;
extern esp_timer_handle_t active_timer_handle;

esp_err_t setup_timers(void);

#endif // TIMING_H