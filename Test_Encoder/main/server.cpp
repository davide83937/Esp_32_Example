#include "server.h"
#include "handlers.h"
#include "esp_http_server.h"
#include "esp_log.h"


static const char *TAG = "SERVER";



// Struttura che descrive l'endpoint
httpd_uri_t add_uri =
{
    .uri = "/add",

    .method = HTTP_GET,

    .handler = add_handler,

    .user_ctx = NULL
};



httpd_uri_t insert_in_queue =
{
    .uri = "/getp",

    .method = HTTP_GET,

    .handler = get_target,

    .user_ctx = NULL
};


void start_server()
{
    httpd_config_t config =
        HTTPD_DEFAULT_CONFIG();


    httpd_handle_t server = NULL;


    ESP_ERROR_CHECK(
        httpd_start(
            &server,
            &config
        )
    );


    ESP_ERROR_CHECK(
        httpd_register_uri_handler(
            server,
            &add_uri
        )
    );

    ESP_ERROR_CHECK(
        httpd_register_uri_handler(
            server,
            &insert_in_queue
        )
    );


    ESP_LOGI(
        TAG,
        "Server avviato"
    );
}