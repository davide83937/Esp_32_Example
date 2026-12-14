#ifndef HANDLERS_H
#define HANDLERS_H

#include "esp_http_server.h"

extern int target;
esp_err_t add_handler(httpd_req_t *req);
esp_err_t get_target(httpd_req_t *req);

#endif