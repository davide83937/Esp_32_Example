#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

QueueHandle_t pwm_queue;

void init_motor()
{
    int init_pwm = 0;
    pwm_queue = xQueueCreate(1, sizeof(int));
    xQueueSend(pwm_queue, &init_pwm, 0);
}