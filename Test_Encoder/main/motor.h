#ifndef MOTOR_H
#define MOTOR_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

extern QueueHandle_t pwm_queue;

void init_motor();

#endif