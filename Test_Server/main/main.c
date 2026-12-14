
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_timer.h"

#include "lwip/sockets.h"
#include "lwip/inet.h"

#include "driver/gpio.h"

// ---------------- CONFIGURAZIONE ----------------

// WiFi del PC
#define WIFI_SSID       "DESKTOP-BCA6D00 7134"
#define WIFI_PASSWORD   "lX#22661"

// IP del PC collegato all'hotspot Windows
#define PC_IP           "192.168.1.2"
#define PC_PORT         5005

// Pin encoder
#define ENCODER_GPIO    GPIO_NUM_13

// Intervallo di misurazione
#define SAMPLE_TIME_MS  250

// Impulsi per giro dell'albero monitorato
// Da verificare in base al tuo encoder.
#define PULSES_PER_REV  20

// ------------------------------------------------

static const char *TAG = "ENCODER";

static EventGroupHandle_t wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0

static volatile uint32_t pulse_count = 0;
static portMUX_TYPE pulse_mux = portMUX_INITIALIZER_UNLOCKED;


// Interrupt encoder
static void IRAM_ATTR encoder_isr(void *arg)
{
    portENTER_CRITICAL_ISR(&pulse_mux);
    pulse_count++;
    portEXIT_CRITICAL_ISR(&pulse_mux);
}


// Configurazione GPIO
static void encoder_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << ENCODER_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_POSEDGE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));

    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));

    ESP_ERROR_CHECK(
        gpio_isr_handler_add(
            ENCODER_GPIO,
            encoder_isr,
            NULL
        )
    );
}


// Gestione eventi WiFi
static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGW(TAG, "WiFi disconnesso, riconnessione...");
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP)
    {
        ESP_LOGI(TAG, "WiFi connesso!");
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    }
}


// Inizializzazione WiFi
static void wifi_init(void)
{
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            &wifi_event_handler,
            NULL
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            &wifi_event_handler,
            NULL
        )
    );

    wifi_config_t wifi_config = {0};

    strcpy((char *)wifi_config.sta.ssid, WIFI_SSID);
    strcpy((char *)wifi_config.sta.password, WIFI_PASSWORD);

    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config)
    );

    ESP_ERROR_CHECK(esp_wifi_start());

    xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        portMAX_DELAY
    );
}


// Task di lettura e trasmissione
static void encoder_task(void *arg)
{
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);

    if (sock < 0) {
        ESP_LOGE(TAG, "Errore creazione socket");
        vTaskDelete(NULL);
        return;
    }

    struct sockaddr_in destination = {0};

    destination.sin_family = AF_INET;
    destination.sin_port = htons(PC_PORT);
    destination.sin_addr.s_addr = inet_addr(PC_IP);

    ESP_LOGI(TAG, "Invio dati al PC...");

    int64_t last_time = esp_timer_get_time();

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_TIME_MS));

        // Prelievo atomico degli impulsi
        uint32_t pulses;

        portENTER_CRITICAL(&pulse_mux);
        pulses = pulse_count;
        pulse_count = 0;
        portEXIT_CRITICAL(&pulse_mux);

        // Tempo effettivamente trascorso
        int64_t current_time = esp_timer_get_time();

        float dt = (current_time - last_time) / 1000000.0f;
        last_time = current_time;

        // Frequenza impulsi
        float pulse_hz = pulses / dt;

        // Velocità in RPM
        float rpm = (pulse_hz * 60.0f) / PULSES_PER_REV;

        char message[128];

        snprintf(
            message,
            sizeof(message),
            "%lu,%.2f,%.2f\n",
            (unsigned long)pulses,
            pulse_hz,
            rpm
        );

        int result = sendto(
            sock,
            message,
            strlen(message),
            0,
            (struct sockaddr *)&destination,
            sizeof(destination)
        );

        if (result < 0) {
            ESP_LOGE(TAG, "Errore invio UDP");
        }
    }

    close(sock);
}


// Main
void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    encoder_init();

    wifi_init();

    xTaskCreate(
        encoder_task,
        "encoder_task",
        4096,
        NULL,
        5,
        NULL
    );
}
