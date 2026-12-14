#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "wifi.h"
#include <string.h> 


#define WIFI_SSIDold "TIM-72090767"
#define WIFI_PASSold "DU4kKSkPke25GHEU2bhSbzGH"

#define WIFI_SSID "DESKTOP-BCA6D00 7134"
#define WIFI_PASS "lX#22661"

static const char *TAG = "WIFI";



static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event =
            (ip_event_got_ip_t *)event_data;

        ESP_LOGI(
            TAG,
            "IP ottenuto: " IPSTR,
            IP2STR(&event->ip_info.ip)
        );
    }else if (
    event_base == WIFI_EVENT &&
    event_id == WIFI_EVENT_STA_DISCONNECTED
)
{
    wifi_event_sta_disconnected_t *event =
        (wifi_event_sta_disconnected_t *)event_data;

    ESP_LOGI(
        TAG,
        "WiFi disconnesso, reason=%d",
        event->reason
    );
    // FONDAMENTALE: Riprova a connettersi!
        esp_wifi_connect();
        ESP_LOGI(TAG, "Riprovo a connettermi...");
}
}


void wifi_init()
{
        ESP_LOGI(TAG, "1 - NVS");

    ESP_ERROR_CHECK(
        nvs_flash_init()
    );

    ESP_LOGI(TAG, "2 - NETIF");

    ESP_ERROR_CHECK(
        esp_netif_init()
    );

    ESP_LOGI(TAG, "3 - EVENT LOOP");

    ESP_ERROR_CHECK(
        esp_event_loop_create_default()
    );

    ESP_LOGI(TAG, "4 - CREATE WIFI");

    esp_netif_create_default_wifi_sta();

    ESP_LOGI(TAG, "5 - WIFI INIT");

    wifi_init_config_t cfg =
        WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(
        esp_wifi_init(&cfg)
    );

    ESP_LOGI(TAG, "6 - WIFI INIT OK");

    // Registra event handler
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


    wifi_config_t wifi_config = {};

    strcpy(
        (char*)wifi_config.sta.ssid,
        WIFI_SSID
    );

    strcpy(
        (char*)wifi_config.sta.password,
        WIFI_PASS
    );


    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA)
    );


    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config
        )
    );


    ESP_ERROR_CHECK(
        esp_wifi_start()
    );

    // FORZA L'ANTENNA SEMPRE ACCESA (Disabilita il risparmio energetico)
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_LOGI(TAG, "Connessione al WiFi...");

}