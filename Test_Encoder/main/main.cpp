#include <stdio.h>
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "wifi.h"
#include "server.h"
#include "freertos/queue.h"
#include "motor.h"
#include "encoder.h"
#include "client.h"
#include "pid.h"
#include "handlers.h"



static const char *TAG = "WIFI";

ledc_timer_config_t timer =
{
    .speed_mode       = LEDC_LOW_SPEED_MODE,
    .duty_resolution  = LEDC_TIMER_10_BIT,
    .timer_num        = LEDC_TIMER_0,
    .freq_hz          = 20000,
    .clk_cfg          = LEDC_AUTO_CLK
};

ledc_channel_config_t channel = {
    .gpio_num       = 12,   // GPIO collegato alla base del transistor
    .speed_mode     = LEDC_LOW_SPEED_MODE,
    .channel        = LEDC_CHANNEL_0,
    .intr_type      = LEDC_INTR_DISABLE,
    .timer_sel      = LEDC_TIMER_0,
    .duty           = 0,
    .hpoint         = 0
};




void motorTask(void* parameters){
    uint32_t duty = 0; // circa 50%
    while(true){

        if(xQueueReceive(pwm_queue, &duty, portMAX_DELAY) == pdTRUE){
            ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
            ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
            vTaskDelay(
                pdMS_TO_TICKS(10)
            );
        }
    }
}

void pidTask(void* parameters){
    // 1. Cast del parametro all'oggetto PID
    PID* pid = static_cast<PID*>(parameters);
    encoder_data ec;
    socklass *sc = new socklass(12340, "192.168.1.4");
    // 2. Impostazione del tempo di campionamento (es. 50 ms)
    //const float dt = 0.05f; 
    const TickType_t xFrequency = pdMS_TO_TICKS(50);
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while(true){
        // Mantiene il loop strettamente sincronizzato a 50ms
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
        pid->target = target;
        // Usiamo timeout 0 su Peek: non vogliamo bloccare il task qui, 
        // l'attesa l'abbiamo già fatta con vTaskDelayUntil
        if (xQueuePeek(data_encoder_queue, &ec, 0) == pdTRUE)
        {
            // Valore attuale della velocità (es. RPM)
            float current_speed = static_cast<float>(-ec.rpm);
  
            // 3. Calcolo degli errori
            pid->evaluate_error(pid->target, current_speed);
            
            pid->evaluate_error_kp();
            
            pid->evaluate_error_ki(0.05f);
            // Fondamentale per i motori: Anti-Windup sull'integrale per non saturare
            pid->saturation_i(-1024.0f, 1024.0f); 
            
            //pid->evaluate_error_kd(dt);

            // 4. Somma delle componenti
            float raw_output = pid->evaluate_total_error();
            sc->send_data(pid->get_data_pid());
            // 5. Mappatura sul PWM (0 - 1024)
            int pwm_val = static_cast<int>(raw_output);
            
            // Assumendo che il motore giri solo in un verso (PWM non può essere negativo)
            if (pwm_val > 1024) pwm_val = 1024;
            if (pwm_val < 0) pwm_val = 0;

            // 6. Invia il nuovo duty cycle al task del motore
            // (Assicurati che pwm_queue sia accessibile o inclusa tramite extern)
            xQueueSend(pwm_queue, &pwm_val, 0); 
        }
    }
}


extern "C" void app_main()
{
    wifi_init();
    start_server();
    ESP_LOGI(TAG, "ESP32 attiva");
    init_motor();
    socklass *sc = new socklass(12345, "192.168.1.4");
    init_encoder();
    ledc_timer_config(&timer);
    ledc_channel_config(&channel);
    PID *pid = new PID(10.0f, 5.0f, 0.0f, 0.0f); 

    xTaskCreate(
        motorTask,
        "MotorTask",
        2048,
        NULL,
        1,
        NULL
    );

    xTaskCreate(
        encoderTask,
        "EncoderTask",
        2048,
        NULL,
        1,
        NULL
    );

    xTaskCreate(
        encoderSenderTask,       // Funzione del task
        "UdpSenderTask",     // Nome debug
        4096,                // Stack (aumentato un po' per gestione socket)
        sc,          // <--- QUI passi l'oggetto (arriva a void* parameters)
        1,                   // Priorità
        NULL                 // Handle
    );

    xTaskCreate(
        pidTask,       // Funzione del task
        "pidTask",     // Nome debug
        4096,                // Stack (aumentato un po' per gestione socket)
        pid,          // <--- QUI passi l'oggetto (arriva a void* parameters)
        1,                   // Priorità
        NULL                 // Handle
    );

    /*while(true)
    {
        ESP_LOGI(TAG, "ESP32 attiva");

        vTaskDelay(
            pdMS_TO_TICKS(5000)
        );
    }*/
}