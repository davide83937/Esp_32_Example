#include "handlers.h"
#include <stdio.h>
#include <stdlib.h>
#include "freertos/queue.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "motor.h"


static const char *TAG = "HANDLERS";

int target = 0;

esp_err_t get_target(httpd_req_t *req)
{
    char query[40];

    if(httpd_req_get_url_query_str(
            req,
            query,
            sizeof(query)
        ) == ESP_OK)
    {
        
        char p[10];


        httpd_query_key_value(
            query,
            "target",
            p,
            sizeof(p)
        );

        target = atoi(p);
        char resp[32];
        snprintf(resp, sizeof(resp), "Il target è %d", target);
        
        httpd_resp_send(
            req,
            resp,
            HTTPD_RESP_USE_STRLEN
        );
    
    }
   return ESP_OK;

}


esp_err_t add_handler(httpd_req_t *req)
{
    char query[100];

    if(httpd_req_get_url_query_str(
            req,
            query,
            sizeof(query)
        ) == ESP_OK)
    {

        char a_str[10];
        char b_str[10];


        httpd_query_key_value(
            query,
            "a",
            a_str,
            sizeof(a_str)
        );


        httpd_query_key_value(
            query,
            "b",
            b_str,
            sizeof(b_str)
        );


        int a = atoi(a_str);
        int b = atoi(b_str);


        int risultato = a + b;


        char response[50];

        sprintf(
            response,
            "%d",
            risultato
        );


        httpd_resp_send(
            req,
            response,
            HTTPD_RESP_USE_STRLEN
        );
    }


    return ESP_OK;
}