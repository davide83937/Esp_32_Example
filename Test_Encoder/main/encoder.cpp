#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/ledc.h"
#include "driver/pulse_cnt.h"
#include "encoder.h"
#include "client.h"
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static const char *TAG = "ENCODER_APP";

// --- MAPPATURA PIN ---
// CLK e DT dell'encoder
#define ENCODER_GPIO_CLK    2
#define ENCODER_GPIO_DT     15

// Handle globale per l'unità PCNT
static pcnt_unit_handle_t pcnt_unit = NULL;
QueueHandle_t data_encoder_queue = NULL;

// -------------------------------------------------------------
// 1. INIZIALIZZAZIONE HARDWARE PCNT (QUADRATURA 4X)
// -------------------------------------------------------------
void init_encoder(void)
{

    data_encoder_queue = xQueueCreate(1, sizeof(encoder_data));

    // A. Configura l'unità accumulatore a 16 bit (-32768 a +32767)
    pcnt_unit_config_t unit_config = {
        .low_limit = -32768,
        .high_limit = 32767,
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &pcnt_unit));

    // B. Canale 0: CLK fa da Edge, DT fa da Level
    pcnt_chan_config_t chan_a_config = {
        .edge_gpio_num = ENCODER_GPIO_CLK,
        .level_gpio_num = ENCODER_GPIO_DT,
    };
    pcnt_channel_handle_t pcnt_chan_a = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_a_config, &pcnt_chan_a));

    // C. Canale 1: DT fa da Edge, CLK fa da Level (incrocio dei ruoli)
    pcnt_chan_config_t chan_b_config = {
        .edge_gpio_num = ENCODER_GPIO_DT,
        .level_gpio_num = ENCODER_GPIO_CLK,
    };
    pcnt_channel_handle_t pcnt_chan_b = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_b_config, &pcnt_chan_b));

    // D. Regole combinatorie per quadratura (Canale 0)
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(
        pcnt_chan_a, 
        PCNT_CHANNEL_EDGE_ACTION_DECREASE, // Fronte di salita
        PCNT_CHANNEL_EDGE_ACTION_INCREASE  // Fronte di discesa
    ));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(
        pcnt_chan_a, 
        PCNT_CHANNEL_LEVEL_ACTION_KEEP,    // Se DT è HIGH mantieni
        PCNT_CHANNEL_LEVEL_ACTION_INVERSE  // Se DT è LOW inverti
    ));

    // E. Regole combinatorie per quadratura (Canale 1)
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(
        pcnt_chan_b, 
        PCNT_CHANNEL_EDGE_ACTION_INCREASE, // Fronte di salita
        PCNT_CHANNEL_EDGE_ACTION_DECREASE  // Fronte di discesa
    ));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(
        pcnt_chan_b, 
        PCNT_CHANNEL_LEVEL_ACTION_KEEP,    // Se CLK è HIGH mantieni
        PCNT_CHANNEL_LEVEL_ACTION_INVERSE  // Se CLK è LOW inverti
    ));

    // F. Filtro anti-rimbalzo / glitch filter (opzionale ma consigliato: ignora impulsi < 1000 ns)
    pcnt_glitch_filter_config_t filter_config = {
        .max_glitch_ns = 1000,
    };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config));

    // G. Abilitazione e azzeramento contatore
    ESP_ERROR_CHECK(pcnt_unit_enable(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(pcnt_unit));

    ESP_LOGI(TAG, "PCNT inizializzato con successo");
}

// -------------------------------------------------------------
// 2. TASK FREERTOS: CAMPIONAMENTO E LETTURA DEL SEGNALE
// -------------------------------------------------------------
void encoderTask(void *pvParameters)
{
    int last_pulse_count = 0;
    const TickType_t xFrequency = pdMS_TO_TICKS(50);
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    // Accumulatore per media mobile (es. ultimi 4 campioni)
    const int num_samples = 15;
    int tick_history[num_samples] = {0};
    int history_index = 0;

    // f basato sul tempo TOTALE della finestra (4 campioni * 50ms = 200ms)
    float f = 80.0f * (0.05f * num_samples); 

    while (true)
    {
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
        
        int cur_pulse_count;
        ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit, &cur_pulse_count));

        int delta_ticks = cur_pulse_count - last_pulse_count;
        last_pulse_count = cur_pulse_count;

        // Aggiorna l'array storico
        tick_history[history_index] = delta_ticks;
        history_index = (history_index + 1) % num_samples;

        // Somma i tick totali della finestra
        int sum_ticks = 0;
        for (int i = 0; i < num_samples; i++) {
            sum_ticks += tick_history[i];
        }

        // Calcola la velocità sulla media espansa
        float rps = sum_ticks / f;
        float w = rps * 2.0f * 3.141592654f;
        int rpm = static_cast<int>(rps * 60.0f);

        encoder_data ec;
        ec.rpm = rpm;
        ec.w = w;
        xQueueOverwrite(data_encoder_queue, &ec);
    }
}


void encoderSenderTask(void *pvParameters){
    socklass *client = static_cast<socklass*>(pvParameters);
    encoder_data ec;
    while(true){
        if (xQueuePeek(data_encoder_queue, &ec, portMAX_DELAY) == pdTRUE)
        {
            // 2. Chiamata al metodo tramite l'operatore freccia ->
            client->send_data(ec);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    vTaskDelete(NULL);
}