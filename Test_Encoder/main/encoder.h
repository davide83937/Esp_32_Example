#ifndef ENCODER_H
#define ENCODER_H

struct encoder_data{
   float w;
   int rpm;
};

extern QueueHandle_t data_encoder_queue;

void init_encoder(void);
void encoderTask(void *pvParameters);
void encoderSenderTask(void *pvParameters);

#endif